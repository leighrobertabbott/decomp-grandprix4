"""Differential emulation oracle (verification tier T1).

Maps GP4.exe *and* the freshly built reconstruction DLL into one Unicorn x86-32
address space, then for N generated input cases:

  1. runs the ORIGINAL function at its GP4 address,
  2. resets memory, runs the RECONSTRUCTION with identical inputs,
  3. compares return values / declared register + x87 outputs / flags and every
     byte of memory either run touched (GP4 globals, argument buffers).

Reconstructions call not-yet-reconstructed GP4 functions through their original
addresses, so partial reconstructions are testable from day one. Calls into the
Windows API land on trap stubs and make a case *external* (inconclusive): such
functions get ``emu=skip`` and are verified in-process by the hook DLL instead.

Only in-scope GP4 code ever executes here.
"""
from __future__ import annotations

import hashlib
import json
import math
import random
import re
import struct
import time
from dataclasses import dataclass, field
from pathlib import Path

from unicorn import (UC_ARCH_X86, UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_UNMAPPED, UC_HOOK_MEM_WRITE,
                     UC_MODE_32, UC_PROT_ALL, Uc, UcError)
from unicorn import x86_const as X

from .binary import Binary
from .spec import FLAG_BITS, GPRS, Arg, ArgType, Spec
from . import com
from .stubs import HEAP_BASE, HEAP_SIZE, VALLOC_BASE, VALLOC_SIZE, ImportStubs, Unsupported, first_difference

PAGE = 0x1000
STACK_LO, STACK_SIZE = 0x0E000000, 0x00200000
SCRATCH, SCRATCH_SIZE = 0x20000000, 0x01000000
REGS_ADDR = 0x2FFF0000          # gp4::Regs block for regs-convention reconstructions
TRAP, TRAP_SIZE = 0x7FF00000, 0x00010000
SENTINEL = TRAP                 # final stop address
STUB = TRAP + 0x100
CW_SLOT = TRAP + 0x0F00
ST_IN = TRAP + 0x0800
ST_OUT = TRAP + 0x0900
ST_EXT_OUT = TRAP + 0x0B00
FRSTOR_SLOT = TRAP + 0x0C00          # [capture-replay patch] replay: a captured 108-byte FNSAVE image
FLAGS_SLOT = TRAP + 0x0A00
IMPORT_TRAPS = TRAP + 0x1000
GDT_ADDR, TIB_ADDR = 0x7FFC0000, 0x7FFD0000
REGS_SIZE = 0x110
CANARY = {r: 0xC0DE0000 | (i << 8) for i, r in enumerate(GPRS)}
GPR_ID = {"eax": X.UC_X86_REG_EAX, "ebx": X.UC_X86_REG_EBX, "ecx": X.UC_X86_REG_ECX,
          "edx": X.UC_X86_REG_EDX, "esi": X.UC_X86_REG_ESI, "edi": X.UC_X86_REG_EDI,
          "ebp": X.UC_X86_REG_EBP}
LAYOUT_DIR = Path(__file__).resolve().parent.parent / "specs" / "layouts"


NARROW_RET = {"u8": (0xFF, "al"), "i8": (0xFF, "al"), "u16": (0xFFFF, "ax"), "i16": (0xFFFF, "ax")}


_REP_SITE = re.compile(b"(?:" + re.escape(bytes([0x66])) + b")?[" + bytes([0xF2, 0xF3]) + b"](?:" + re.escape(bytes([0x66])) + b")?[" + bytes([0xA4, 0xA5, 0xAA, 0xAB, 0xAC, 0xAD]) + b"]")
def _rep_string_sites(binaries) -> frozenset:
    """Addresses of rep/repne-prefixed movs/stos/lods in executable sections (flag-preserving
    string ops). A regex scan: about 0.03 s for GP4.exe, so no cache (synthetic test images
    share names and sizes)."""
    sites: set[int] = set()
    for b in binaries:
        for sec in b.sections:
            if sec.executable:
                data = bytes(b.read(sec.va, sec.vsize))
                sites.update(sec.va + m.start() for m in _REP_SITE.finditer(data))
    return frozenset(sites)


def _align(n: int, a: int = PAGE) -> int:
    return (n + a - 1) & ~(a - 1)


@dataclass
class Impl:
    addr: int
    impl: int
    name: str
    spec: str


def read_registry(dll: Binary) -> list[Impl]:
    """Parse the .gp4reg section written by GP4_IMPL(...) records."""
    sec = dll.section(".gp4reg")
    if not sec:
        return []
    raw = dll.read(sec.va, sec.vsize)
    out = []
    for o in range(0, len(raw) - 15, 4):
        addr, impl, name_p, spec_p = struct.unpack_from("<IIII", raw, o)
        if addr and dll.in_image(impl) and dll.in_image(name_p) and dll.in_image(spec_p) and 0x400000 <= addr < 0x10000000:
            out.append(Impl(addr, impl, _cstr(dll, name_p), _cstr(dll, spec_p)))
    # records are 16 bytes but the linker may pad; de-duplicate by addr
    seen, uniq = set(), []
    for r in out:
        if r.addr not in seen:
            seen.add(r.addr)
            uniq.append(r)
    return uniq


def _cstr(b: Binary, va: int, limit: int = 8192) -> str:
    """NUL-terminated string from the DLL image (spec strings can be long layout compositions)."""
    size = 512
    while True:
        raw = b.read(va, size)
        end = raw.find(bytes(1))
        if end >= 0:
            return raw[:end].decode("latin1")
        if size >= limit:
            raise ValueError(f"string at {va:#x} is not NUL-terminated within {limit} bytes")
        size *= 2


@dataclass
class RunResult:
    status: str                      # ok | fault | external | timeout | error
    detail: str = ""
    regs: dict = field(default_factory=dict)
    st: list = field(default_factory=list)
    st_bits: list[bytes] = field(default_factory=list)
    st_extended: list[bytes] = field(default_factory=list)
    flags: int = 0
    esp: int = 0
    stack_delta: int = 0
    caller_stack: bytes = b""
    caller_stack_before: bytes = b""
    st_depth: int = 0
    site: int = 0                    # eip where an invalid run stopped (fault / timeout)
    stub_log: list = field(default_factory=list)   # modelled import calls (gp4re/stubs.py), in order
    fpucw: int = 0
    dirty: dict = field(default_factory=dict)   # page -> bytes
    imports: list = field(default_factory=list)
    insns: int = 0
    blocks: set[int] = field(default_factory=set)
    branches: set[tuple[int, bool]] = field(default_factory=set)
    entry_esp: int = 0               # esp when the stub called the target, minus nothing (the stack block)


@dataclass
class Coverage:
    """Static target-body obligations; callees are never coverage credit."""
    insns: set[int]
    blocks: set[int]
    branches: dict[int, tuple[int, int]]  # conditional address -> (taken, fallthrough)
    constants: list[int] = field(default_factory=list)
    # branchless conditionals (setcc/cmovcc) -> condition code: both outcomes are obligations like
    # branch directions (true counts as "taken"), so a constant-result reconstruction cannot pass
    conds: dict[int, str] = field(default_factory=dict)
    # blocks no completing run can execute: an assertion trap (int3/ud2/hlt) or a 'jmp $' hang
    # loop. A case reaching one is invalid for the original, so they are never obligations.
    traps: set[int] = field(default_factory=set)


_CC = {"o": lambda f: f >> 11 & 1, "no": lambda f: not f >> 11 & 1,
       "b": lambda f: f & 1, "c": lambda f: f & 1, "nae": lambda f: f & 1,
       "ae": lambda f: not f & 1, "nb": lambda f: not f & 1, "nc": lambda f: not f & 1,
       "e": lambda f: f >> 6 & 1, "z": lambda f: f >> 6 & 1, "ne": lambda f: not f >> 6 & 1, "nz": lambda f: not f >> 6 & 1,
       "be": lambda f: (f & 1) or (f >> 6 & 1), "na": lambda f: (f & 1) or (f >> 6 & 1),
       "a": lambda f: not ((f & 1) or (f >> 6 & 1)), "nbe": lambda f: not ((f & 1) or (f >> 6 & 1)),
       "s": lambda f: f >> 7 & 1, "ns": lambda f: not f >> 7 & 1,
       "p": lambda f: f >> 2 & 1, "pe": lambda f: f >> 2 & 1, "np": lambda f: not f >> 2 & 1, "po": lambda f: not f >> 2 & 1,
       "l": lambda f: (f >> 7 & 1) != (f >> 11 & 1), "nge": lambda f: (f >> 7 & 1) != (f >> 11 & 1),
       "ge": lambda f: (f >> 7 & 1) == (f >> 11 & 1), "nl": lambda f: (f >> 7 & 1) == (f >> 11 & 1),
       "le": lambda f: (f >> 6 & 1) or (f >> 7 & 1) != (f >> 11 & 1), "ng": lambda f: (f >> 6 & 1) or (f >> 7 & 1) != (f >> 11 & 1),
       "g": lambda f: not (f >> 6 & 1) and (f >> 7 & 1) == (f >> 11 & 1),
       "nle": lambda f: not (f >> 6 & 1) and (f >> 7 & 1) == (f >> 11 & 1)}


def target_coverage(gp4: Binary, addr: int, function_starts: set[int] | None = None) -> Coverage:
    from .analyze import Analyzer, COND_EXTRA, TERMINATORS, _int
    analyzer = Analyzer(gp4, log=lambda *x: None)
    analyzer.starts = function_starts or set()
    body = analyzer.explore(addr)
    if body.invalid or not body.insns:
        raise ValueError("target body cannot be decoded completely for coverage")
    blocks, branches, constants, conds = {addr}, {}, set(), {}
    for va, ins in body.insns.items():
        nxt, dest = va + ins.size, _int(ins.ops)
        conditional = (ins.mn.startswith("j") and ins.mn != "jmp") or ins.mn in COND_EXTRA
        if conditional:
            if dest is None:
                raise ValueError(f"conditional target unresolved at {va:#x}")
            branches[va] = (dest, nxt)
        if conditional or ins.mn == "jmp":
            blocks.update(v for v in (dest, nxt) if v in body.insns)
        if ins.mn in TERMINATORS and nxt in body.insns:
            blocks.add(nxt)
        for prefix in ("set", "cmov"):
            if ins.mn.startswith(prefix) and ins.mn[len(prefix):] in _CC:
                conds[va] = ins.mn[len(prefix):]
        if ins.mn == "cmp":
            imm = _int(ins.ops.rsplit(",", 1)[-1].strip())
            if imm is not None:
                constants.update((imm - 1, imm, imm + 1))
    for table, count in body.jtables:
        blocks.update(gp4.u32(table + 4 * k) for k in range(count)
                      if gp4.u32(table + 4 * k) in body.insns)
    traps = {b for b in blocks if b != addr and (body.insns[b].mn in ("int3", "ud2", "hlt")
                                                or body.insns[b].mn == "jmp" and _int(body.insns[b].ops) == b)}
    return Coverage(set(body.insns), blocks, branches, sorted(constants), conds, traps)


class Machine:
    def __init__(self, gp4: Binary, dll: Binary | None, fpucw: int = 0x027F):
        self.gp4, self.dll = gp4, dll
        self.uc = uc = Uc(UC_ARCH_X86, UC_MODE_32)
        self.regions: list[tuple[int, int]] = []
        self._map(gp4.base, gp4.image)
        if dll:
            self._map(dll.base, dll.image)
        self._map(STACK_LO, bytes(STACK_SIZE))
        self._map(SCRATCH, bytes(SCRATCH_SIZE))
        self._map(REGS_ADDR & ~0xFFFF, bytes(0x10000))
        self._map(TRAP, b"\xF4" * TRAP_SIZE)
        for va, data in com.vtable_image():          # synthetic COM vtables (gp4re/com.py)
            uc.mem_write(va, data)
        self._map(HEAP_BASE, bytes(HEAP_SIZE))      # the modelled process heap (gp4re/stubs.py)
        self._map(VALLOC_BASE, bytes(VALLOC_SIZE))  # VirtualAlloc'd pages (CRT small-block heap)
        self.import_names: dict[int, str] = {}
        for i, (slot, name) in enumerate(sorted(gp4.imports.items())):
            t = IMPORT_TRAPS + 4 * i
            self.import_names[t] = name
            uc.mem_write(slot, struct.pack("<I", t))
        self._setup_fs()
        self.pristine = {a: bytes(uc.mem_read(a, n)) for a, n in self.regions}
        self.dirty: set[int] = set()
        self.stubs = ImportStubs(uc, lambda a, n: self.dirty.update(range(a & ~(PAGE - 1), _align(a + n), PAGE)),
                                 (STACK_LO, STACK_LO + STACK_SIZE))
        self.fault: str | None = None
        self.external: list[str] = []
        self.fpucw = fpucw
        self.coverage: Coverage | None = None
        self.trace_original = False
        self.stub_returns: dict[int, int] = {}    # address -> stack bytes its ret pops (replay stubs)
        self.stubbed_calls = 0
        # left out of a bridge call's memory digest: stacks, the regs block, the harness (replay sets the case's)
        self.digest_excl = [(STACK_LO, STACK_LO + STACK_SIZE), (REGS_ADDR & ~0xFFFF, (REGS_ADDR & ~0xFFFF) + 0x10000),
                            (TRAP, TRAP + TRAP_SIZE)]
        self.trace_blocks: set[int] = set()
        self.trace_branches: set[tuple[int, bool]] = set()
        self.pending_branch: tuple[int, int, int] | None = None
        self.insns = 0
        self.return_pc: int | None = None
        self.return_fp: tuple[int, int] | None = None
        self.excluded_code = [(s.va, s.end) for s in gp4.sections if s.executable and not s.in_scope]
        self.rep_sites = _rep_string_sites([gp4] + ([dll] if dll else []))
        self.rep_flags, self.rep_addr = 0, None
        uc.hook_add(UC_HOOK_MEM_WRITE, self._on_write)
        uc.hook_add(UC_HOOK_MEM_UNMAPPED, self._on_unmapped)
        uc.hook_add(UC_HOOK_CODE, self._on_import, begin=IMPORT_TRAPS, end=TRAP + TRAP_SIZE - 1)
        self._code_hook = uc.hook_add(UC_HOOK_CODE, self._on_code)
        self._fast_hooks: list = []
        # Bytes of GP4's writable data the original reads before writing them:
        # its data inputs. Reported when no case varied them (static-image proof).
        self.data_reads: set[int] = set()
        self.run_written: set[int] = set()
        self._data_hooks: list = []
        for s in gp4.sections:
            if s.writable and s.in_scope:
                self._data_hooks.append(uc.hook_add(UC_HOOK_MEM_READ, self._on_data_read, begin=s.va, end=s.end - 1))
                self._data_hooks.append(uc.hook_add(UC_HOOK_MEM_WRITE, self._on_data_write, begin=s.va, end=s.end - 1))

    def drop_data_input_tracking(self) -> None:
        """For replay: real captured states are not varied, so the data-input record (only used
        for the unvaried-inputs warning of generated cases) is a per-read cost with no use."""
        for h in self._data_hooks:
            self.uc.hook_del(h)
        self._data_hooks = []

    def run_init(self, addrs: list[int]) -> list[str]:
        """Run GP4's own initialisers once and make the result the pristine state."""
        problems = []
        for a in addrs:
            r = self.call(a, regs={}, stack=b"", st_in=[], n_st_out=0, capture_flags=False, maxinsn=2_000_000)
            if r.status != "ok":
                problems.append(f"init {a:#x}: {r.status} {r.detail}")
            s = self.stubs            # what an initialiser allocated is part of every case's start state
            s.floor, s.floor_blocks, s.floor_valloc = s.heap_next, dict(s.blocks), s.valloc_next
        self.pristine = {a: bytes(self.uc.mem_read(a, n)) for a, n in self.regions}
        self.dirty.clear()
        self.fault, self.external = None, []
        return problems

    # ------------------------------------------------------------ setup
    def _map(self, base: int, data: bytes | bytearray):
        size = _align(len(data))
        self.uc.mem_map(base, size, UC_PROT_ALL)
        self.uc.mem_write(base, bytes(data))
        self.regions.append((base, size))

    def _setup_fs(self):
        uc = self.uc
        uc.mem_map(GDT_ADDR, PAGE, UC_PROT_ALL)
        uc.mem_map(TIB_ADDR, PAGE, UC_PROT_ALL)
        tib = struct.pack("<IIIIIII", 0xFFFFFFFF, STACK_LO + STACK_SIZE, STACK_LO, 0, 0, 0, TIB_ADDR)
        uc.mem_write(TIB_ADDR, tib)
        self.regions += [(GDT_ADDR, PAGE), (TIB_ADDR, PAGE)]

        def desc(base, limit, access, flags):
            return (limit & 0xFFFF) | ((base & 0xFFFFFF) << 16) | (access << 40) | \
                (((limit >> 16) & 0xF) << 48) | (flags << 52) | (((base >> 24) & 0xFF) << 56)
        gdt = [0, desc(0, 0xFFFFF, 0x9A, 0xC), desc(0, 0xFFFFF, 0x92, 0xC), desc(TIB_ADDR, 0xFFF, 0xF2, 0x4)]
        uc.mem_write(GDT_ADDR, b"".join(struct.pack("<Q", d) for d in gdt))
        uc.reg_write(X.UC_X86_REG_GDTR, (0, GDT_ADDR, len(gdt) * 8 - 1, 0))
        # flat 32-bit code/data/stack segments; FS -> a fake TIB (SEH frames read fs:[0])
        for reg, sel in ((X.UC_X86_REG_CS, 1 << 3), (X.UC_X86_REG_DS, 2 << 3), (X.UC_X86_REG_ES, 2 << 3),
                         (X.UC_X86_REG_SS, 2 << 3)):
            uc.reg_write(reg, sel)
        try:
            uc.reg_write(X.UC_X86_REG_FS, (3 << 3) | 3)
            self.fs_ok = True
        except UcError:
            self.fs_ok = False

    # ------------------------------------------------------------ hooks
    def _on_write(self, uc, access, address, size, value, user):
        self.dirty.add(address & ~(PAGE - 1))
        if (address + size - 1) & ~(PAGE - 1) != address & ~(PAGE - 1):
            self.dirty.add((address + size - 1) & ~(PAGE - 1))

    def _on_data_read(self, uc, access, address, size, value, user):
        if self.trace_original:
            self.data_reads.update(a for a in range(address, address + size) if a not in self.run_written)

    def _on_data_write(self, uc, access, address, size, value, user):
        if self.trace_original:
            self.run_written.update(range(address, address + size))

    def _on_unmapped(self, uc, access, address, size, value, user):
        self.fault = f"unmapped access at {address:#010x} (eip={uc.reg_read(X.UC_X86_REG_EIP):#010x})"
        # the write hook already marked the page dirty: an unmapped page must not be restored later
        for pg in {address & ~(PAGE - 1), (address + max(size, 1) - 1) & ~(PAGE - 1)}:
            try:
                uc.mem_read(pg, 1)
            except UcError:
                self.dirty.discard(pg)
        return False

    def _on_import(self, uc, address, size, user):
        if com.COM_TRAPS <= address < com.COM_VTABLES:
            try:
                self.stubs.com.call(address)   # a modelled COM method: logged, returns to the caller
                return
            except Unsupported as e:
                found = com.method_at(address)
                self.external.append(f"{found[0]}::{found[1].name} ({e})" if found else str(e))
                uc.emu_stop()
                return
        if address in self.import_names:
            name = self.import_names[address]
            if self.stubs.handles(name):
                try:
                    self.stubs.call(name)      # returns to the caller; the call is logged
                    return
                except Unsupported as e:
                    name = f"{name} ({e})"
            self.external.append(name)
            uc.emu_stop()

    def _on_code(self, uc, address, size, user):
        self.insns += 1
        pop = self.stub_returns.get(address)
        if pop is not None:      # replay: a bridge returns at once (ret N), both runs alike
            esp = uc.reg_read(X.UC_X86_REG_ESP)
            ret = struct.unpack("<I", bytes(uc.mem_read(esp, 4)))[0]
            flags = uc.reg_read(X.UC_X86_REG_EFLAGS)
            # An observed event like an import call: which bridge, its register inputs and arithmetic
            # flags, and the memory written so far outside the stack (what the real bridge would read),
            # so the original and the reconstruction must make the same bridge calls in the same order.
            regs = tuple(uc.reg_read(GPR_ID[r]) for r in ("eax", "ecx", "edx", "ebx", "ebp", "esi", "edi"))
            mem = hashlib.sha1()
            for pg in sorted(self.dirty):
                if not any(a <= pg < b for a, b in self.digest_excl):
                    cur = bytes(uc.mem_read(pg, PAGE))
                    if cur != self._baseline_page(pg):
                        mem.update(pg.to_bytes(4, "little") + cur)
            # entry flags are not an input: every stubbed bridge starts pushal + a flag writer
            self.stubs.log.append(("bridge", address) + regs + (int(mem.hexdigest()[:15], 16),))
            # The real bridges (pushal; call ...; popal; ret) keep the registers but return the flags their
            # subsystem leaves: return fixed scrambled flags, so code that must take them from the call
            # (not keep its own) is told apart. Same value in both runs for the same call.
            k = hashlib.sha1(f"{address:x}/{self.stubbed_calls}".encode()).digest()[0]
            arith = ((k & 1) | (k & 2) << 1 | (k & 4) << 2 | (k & 8) << 3 | (k & 16) << 3 | (k & 32) << 6) & 0x8D5
            uc.reg_write(X.UC_X86_REG_EFLAGS, (flags & ~0x8D5) | arith)
            uc.reg_write(X.UC_X86_REG_ESP, esp + 4 + pop)
            uc.reg_write(X.UC_X86_REG_EIP, ret)
            self.stubbed_calls += 1
            return
        if address == self.return_pc:
            tag = uc.reg_read(X.UC_X86_REG_FPTAG)
            self.return_fp = (sum(((tag >> (2 * k)) & 3) != 3 for k in range(8)),
                              uc.reg_read(X.UC_X86_REG_FPCW))
        if any(a <= address < b for a, b in self.excluded_code):
            self.fault = f"out-of-scope executable section at {address:#010x}"
            uc.emu_stop()
            return
        # rep movs/stos/lods never write flags, but Unicorn (2.1.x, with these hooks installed)
        # can return CF/AF corrupted after one: keep the flags from before the instruction.
        if self.rep_addr is not None and address != self.rep_addr:
            uc.reg_write(X.UC_X86_REG_EFLAGS,
                         (uc.reg_read(X.UC_X86_REG_EFLAGS) & ~0x8D5) | (self.rep_flags & 0x8D5))
            self.rep_addr = None
        if address in self.rep_sites and address != self.rep_addr:
            self.rep_flags, self.rep_addr = uc.reg_read(X.UC_X86_REG_EFLAGS), address
        cov = self.coverage if self.trace_original else None
        if cov is None:
            return
        if self.pending_branch is not None:
            va, taken, fallthrough = self.pending_branch
            if address == taken:
                self.trace_branches.add((va, True))
                if taken == fallthrough:    # both directions land on the next insn: indistinguishable
                    self.trace_branches.add((va, False))
            elif address == fallthrough:
                self.trace_branches.add((va, False))
            self.pending_branch = None
        if address in cov.blocks:
            self.trace_blocks.add(address)
        if address in cov.conds:    # outcome of a setcc/cmovcc, from the flags it is about to read
            self.trace_branches.add((address, bool(_CC[cov.conds[address]](uc.reg_read(X.UC_X86_REG_EFLAGS)))))
        if address in cov.branches:
            taken, fallthrough = cov.branches[address]
            self.pending_branch = (address, taken, fallthrough)

    def _baseline_page(self, pg: int) -> bytes | None:
        """A page as the case started: the applied capture state (replay) or the pristine image."""
        ap = getattr(self, "applied_pages", None)
        if ap is not None and pg in ap:
            return ap[pg]
        for a, n in self.regions:
            if a <= pg < a + n:
                return self.pristine[a][pg - a: pg - a + PAGE]
        return None

    def set_fast(self, on: bool) -> None:
        """Without the per-instruction hook (no coverage, no rep-flag repair, no instruction count).
        NOT equivalent to a normal run: Unicorn 2.1.x corrupts CF/OF/AF after a rep string op that
        directly follows a flag writer while the memory-write hook is installed, and only the
        per-instruction hook repairs it (oracle review 2026-10-23). For measurements only: no run
        whose result is compared, recorded or derived from may use it."""
        uc = self.uc
        if on and self._code_hook is not None:
            uc.hook_del(self._code_hook)
            self._code_hook = None
            for a in self.stub_returns:
                self._fast_hooks.append(uc.hook_add(UC_HOOK_CODE, self._on_code, begin=a, end=a))
            for lo, hi in self.excluded_code:
                self._fast_hooks.append(uc.hook_add(UC_HOOK_CODE, self._on_code, begin=lo, end=hi - 1))
            self._fast_hooks.append(uc.hook_add(UC_HOOK_CODE, self._on_code, begin=STUB, end=STUB + 0x2FF))
        elif not on and self._code_hook is None:
            for h in self._fast_hooks:
                uc.hook_del(h)
            self._fast_hooks = []
            self._code_hook = uc.hook_add(UC_HOOK_CODE, self._on_code)

    # ------------------------------------------------------------ run
    def reset(self):
        for page in self.dirty:
            for a, n in self.regions:
                if a <= page < a + n:
                    o = page - a
                    self.uc.mem_write(page, self.pristine[a][o: o + PAGE])
                    break
        self.dirty.clear()
        self.fault = None
        self.external = []

    def call(self, target: int, *, regs: dict[str, int], stack: bytes, st_in: list[float],
             n_st_out: int, capture_flags: bool, maxinsn: int, input_flags: int = 0x202,
             stack_noise: bytes | None = None, esp_at: int | None = None,
             frstor: bytes | None = None, stack_top: int | None = None,
             fpucw_override: int | None = None) -> RunResult:   # [capture-replay patch]
        """esp_at: place the stack block at this address (regs stack arguments: the reconstruction's
        arguments sit at the same absolute addresses as the original's)."""
        uc = self.uc
        self.stubs.reset()                                    # same model state for every run of a case
        self.fault, self.external, self.stubbed_calls = None, [], 0   # no run inherits the last one's status
        self.rep_addr, self.pending_branch = None, None
        stack_top = STACK_LO + STACK_SIZE if stack_top is None else stack_top   # [capture-replay patch]
        code = bytearray()
        if frstor is not None:                                # [capture-replay patch] replay x87 state
            self.uc.mem_write(FRSTOR_SLOT, bytes(frstor))
            code += b"\xDD\x25" + struct.pack("<I", FRSTOR_SLOT)   # frstor [image]
        else:
            code += b"\xDB\xE3"                                   # fninit
            code += b"\xD9\x2D" + struct.pack("<I", CW_SLOT)      # fldcw [cw]
            for k in reversed(range(len(st_in))):                 # st(n-1) first, st0 last
                code += b"\xDD\x05" + struct.pack("<I", ST_IN + 8 * k)
        call_at = STUB + len(code)
        code += b"\xE8" + struct.pack("<i", target - (call_at + 5))
        self.return_pc, self.return_fp = call_at + 5, None
        if capture_flags:
            code += b"\x9C" + b"\x8F\x05" + struct.pack("<I", FLAGS_SLOT)   # pushfd; pop [slot]
        for k in range(n_st_out):
            code += b"\xDB\x3D" + struct.pack("<I", ST_EXT_OUT + 16 * k)  # fstp tbyte [raw]
            code += b"\xDB\x2D" + struct.pack("<I", ST_EXT_OUT + 16 * k)  # fld tbyte [raw]
            code += b"\xDD\x1D" + struct.pack("<I", ST_OUT + 8 * k)      # fstp qword [slot]
        jmp_at = STUB + len(code)
        code += b"\xE9" + struct.pack("<i", SENTINEL - (jmp_at + 5))
        uc.mem_write(STUB, bytes(code))
        uc.ctl_remove_cache(STUB, STUB + 0x300)   # up to eight raw x87 outputs
        uc.mem_write(CW_SLOT, struct.pack("<H", self.fpucw if fpucw_override is None else fpucw_override))   # [capture-replay patch]
        for k, v in enumerate(st_in):
            uc.mem_write(ST_IN + 8 * k, struct.pack("<d", v))
        esp = stack_top - 0x1000 - _align(len(stack), 16) if esp_at is None else esp_at   # [capture-replay patch]
        if stack_noise is not None:
            # Vary undeclared caller-stack slots and uninitialised locals while
            # retaining the supplied arguments and the stub's return address.
            lo = esp - PAGE   # [capture-replay patch]
            uc.mem_write(lo, stack_noise[: stack_top - lo])
            self.dirty.update(range(lo & ~(PAGE - 1), stack_top, PAGE))
        uc.mem_write(esp, stack)
        caller_stack_before = bytes(uc.mem_read(esp, stack_top - esp))   # [capture-replay patch]
        for r in GPRS:
            uc.reg_write(GPR_ID[r], regs.get(r, CANARY[r]))
        uc.reg_write(X.UC_X86_REG_ESP, esp)
        uc.reg_write(X.UC_X86_REG_EFLAGS, input_flags)
        self.trace_blocks, self.trace_branches = set(), set()
        self.pending_branch, self.insns = None, 0
        self.run_written = set()
        self.dirty.update(range(esp & ~(PAGE - 1), stack_top, PAGE))   # [capture-replay patch]
        res = RunResult(status="ok", entry_esp=esp)
        try:
            uc.emu_start(STUB, SENTINEL, count=maxinsn)
        except UcError as e:
            res.status, res.detail = "fault", self.fault or str(e)
        eip = uc.reg_read(X.UC_X86_REG_EIP)
        res.site = eip
        m_eip = re.search(r"eip=(0x[0-9a-fA-F]+)", self.fault or "")
        if m_eip:
            res.site = int(m_eip.group(1), 16)
        if self.fault:
            res.status, res.detail = "fault", self.fault
        elif res.status == "ok" and self.external:
            res.status, res.detail = "external", self.external[0]
        elif res.status == "ok" and eip != SENTINEL:
            res.status, res.detail = "timeout", f"stopped at {eip:#010x} after instruction budget"
        if self.fault and res.status == "ok":
            res.status, res.detail = "fault", self.fault
        res.regs = {r: uc.reg_read(GPR_ID[r]) for r in GPRS}
        res.st_bits = [bytes(uc.mem_read(ST_OUT + 8 * k, 8)) for k in range(n_st_out)]
        res.st_extended = [bytes(uc.mem_read(ST_EXT_OUT + 16 * k, 10)) for k in range(n_st_out)]
        res.st = [struct.unpack("<d", v)[0] for v in res.st_bits]
        res.esp = uc.reg_read(X.UC_X86_REG_ESP)
        res.stack_delta = res.esp - esp
        if self.return_fp is not None:
            res.st_depth, res.fpucw = self.return_fp
        if esp <= res.esp <= stack_top:   # [capture-replay patch]
            res.caller_stack = bytes(uc.mem_read(res.esp, stack_top - res.esp))
            res.caller_stack_before = caller_stack_before[res.stack_delta:]
        if capture_flags:
            res.flags = struct.unpack("<I", bytes(uc.mem_read(FLAGS_SLOT, 4)))[0]
        res.imports = list(self.external)
        res.stub_log = list(self.stubs.log)
        res.insns = self.insns
        res.blocks, res.branches = self.trace_blocks.copy(), self.trace_branches.copy()
        return res

    def snapshot_dirty(self, exclude: list[tuple[int, int]]) -> dict[int, bytes]:
        out = {}
        for p in self.dirty:
            if any(a <= p < b for a, b in exclude):
                continue
            out[p] = bytes(self.uc.mem_read(p, PAGE))
        return out


# ---------------------------------------------------------------- input generation
class CaseGen:
    def __init__(self, spec: Spec, seed: int):
        self.spec = spec
        self.rng = random.Random(seed)
        self.next_buf = SCRATCH
        self.buffers: list[tuple[int, bytes]] = []
        self.constants: list[int] = []

    def alloc(self, data: bytes) -> int:
        a = self.next_buf
        self.next_buf = _align(a + len(data) + PAGE)  # guard gap between buffers
        refs = getattr(data, "self_refs", ())
        if refs:                                      # layout "self" fields: this buffer's own address
            data = bytearray(data)
            for off, bias in refs:
                struct.pack_into("<I", data, off, (a + bias) & 0xFFFFFFFF)
            data = bytes(data)
        self.buffers.append((a, data))
        return a

    def scalar(self, t: ArgType):
        r = self.rng
        if t.kind in ("f32", "f64"):
            if t.lo is not None:
                return r.uniform(t.lo, t.hi)
            return r.choice([0.0, 1.0, -1.0, 0.5, r.uniform(-1, 1), r.uniform(-1, 1), r.uniform(-1000, 1000),
                             r.uniform(-1e6, 1e6), r.uniform(-1, 1) * 1e-6])
        bits = {"i8": 8, "u8": 8, "i16": 16, "u16": 16, "i32": 32, "u32": 32}[t.kind]
        if getattr(t, "choices", ()) and (getattr(t, "exclusive", False) or r.randrange(4)):
            v = r.choice(t.choices)
            return v & ((1 << bits) - 1) if t.kind.startswith("u") else v
        low = int(t.lo) if t.lo is not None else (0 if t.kind.startswith("u") else -(1 << (bits - 1)))
        high = int(t.hi) if t.hi is not None else ((1 << bits) - 1 if t.kind.startswith("u") else (1 << (bits - 1)) - 1)
        directed = [v for v in self.constants if low <= v <= high]
        if directed and r.randrange(2):
            v = r.choice(directed)
        elif t.lo is not None:
            edges = sorted({low, high} | {v for v in (-1, 0, 1) if low <= v <= high})
            v = r.choice(edges) if r.randrange(3) == 0 else r.randint(low, high)
        else:
            v = r.choice([0, 1, -1, 2, r.randint(-100, 100), r.randint(0, 255), r.randint(-2 ** 15, 2 ** 15),
                          r.getrandbits(bits)])
        return v & ((1 << bits) - 1) if t.kind.startswith("u") else v

    def fill(self, size: int, fill: str) -> bytes:
        r = self.rng
        if fill == "zero":
            return bytes(size)
        if fill == "bytes":
            return r.randbytes(size)
        if fill == "f32":
            return b"".join(struct.pack("<f", r.uniform(-100, 100)) for _ in range(size // 4)).ljust(size, b"\0")
        if fill == "f64":
            return b"".join(struct.pack("<d", r.uniform(-100, 100)) for _ in range(size // 8)).ljust(size, b"\0")
        if fill == "i32":
            return b"".join(struct.pack("<i", r.randint(-1000, 1000)) for _ in range(size // 4)).ljust(size, b"\0")
        if fill.startswith("layout="):
            return self.layout(fill.split("=", 1)[1], size)
        if fill.startswith("{"):        # inline buffer (spec.struct_fill): typed fields, nested pointers
            from .spec import _width, struct_fill
            background, fields = struct_fill(fill)
            buf = bytearray(r.randbytes(size) if background == "bytes" else bytes(size))
            for off, count, stride, t in fields:
                for k in range(count):
                    kind, v = self.value(Arg(t))
                    o = off + k * stride
                    if kind == "f32":
                        struct.pack_into("<f", buf, o, v)
                    elif kind == "f64":
                        struct.pack_into("<d", buf, o, v)
                    else:
                        buf[o: o + _width(t)] = (v & 0xFFFFFFFF).to_bytes(4, "little")[: _width(t)]
            return bytes(buf)
        if fill.startswith("com="):     # a COM object: first dword = that interface's synthetic vtable
            return struct.pack("<I", com.vtable(fill.split("=", 1)[1])) + bytes(max(0, size - 4))
        if "[" in fill or "{" in fill:   # typed range / value-set fill, e.g. i16[-32767..32767], u8{0x20,0x22}
            from .spec import _type
            t = _type(fill)
            width = {"i8": 1, "u8": 1, "i16": 2, "u16": 2, "i32": 4, "u32": 4, "f32": 4, "f64": 8}[t.kind]
            out = bytearray()
            for _ in range(size // width):
                v = self.scalar(t)
                if t.kind in ("f32", "f64"):
                    out += struct.pack("<f" if t.kind == "f32" else "<d", v)
                else:
                    out += (int(v) & ((1 << (8 * width)) - 1)).to_bytes(width, "little")
            return bytes(out.ljust(size, bytes(1)))
        raise ValueError(fill)

    def layout(self, name: str, size: int) -> bytes:
        if "+" in name:   # a+b: the first layout sets size and background, later ones overlay their fields
            names = name.split("+")
            specs = [json.loads((LAYOUT_DIR / f"{n}.json").read_text()) for n in names]
            size = max([size] + [sp.get("size", 0) for sp in specs])
            first = self.layout(names[0], size)
            buf, refs = bytearray(first), list(first.self_refs)
            for n in names[1:]:
                self._apply_fields(n, json.loads((LAYOUT_DIR / f"{n}.json").read_text()), buf, refs)
            return _Buf(buf, refs)
        spec = json.loads((LAYOUT_DIR / f"{name}.json").read_text())
        n_bytes = max(size, spec.get("size", 0))
        background = spec.get("fill", "zero")   # unlisted bytes: zero (default) or random "bytes"
        if background not in ("zero", "bytes"):
            raise ValueError(f"layout {name}: fill must be zero or bytes")
        buf = bytearray(self.rng.randbytes(n_bytes) if background == "bytes" else bytes(n_bytes))
        refs: list[tuple[int, int]] = []
        self._apply_fields(name, spec, buf, refs)
        return _Buf(buf, refs)

    def _apply_fields(self, name: str, spec: dict, buf: bytearray, refs: list | None = None) -> None:
        num = lambda v: int(v, 0) if isinstance(v, str) else int(v)
        for f in spec["fields"]:
            ty = f["type"]
            n = {"i8": 1, "u8": 1, "i16": 2, "u16": 2, "i32": 4, "u32": 4, "f32": 4, "f64": 8, "ptr": 4, "self": 4}[ty]
            if ty == "self":   # dword = this buffer's own address + bias (patched by alloc): a cyclic node
                if refs is None:
                    raise ValueError(f"layout {name}: self fields need an allocated buffer (not a fixed global)")
                count, stride = num(f.get("count", 1)), num(f.get("stride", 4))
                for k in range(count):
                    off = num(f["off"]) + k * stride
                    if off + 4 > len(buf):
                        raise ValueError(f"layout {name}: field at {off:#x} outside the {len(buf):#x}-byte buffer")
                    refs[:] = [r for r in refs if r[0] != off] + [(off, num(f.get("bias", 0)))]
                continue
            if refs is not None:   # a later field overwrites an earlier self field at the same offset
                count0, stride0 = num(f.get("count", 1)), num(f.get("stride", n))
                hit = {num(f["off"]) + k * stride0 for k in range(count0)}
                refs[:] = [r for r in refs if not any(h <= r[0] < h + n or r[0] <= h < r[0] + 4 for h in hit)]
            bound = lambda v: None if v is None else (float(v) if ty in ("f32", "f64") else num(v))  # hex strings too
            t = ArgType(ty, bound(f.get("lo")), bound(f.get("hi")), num(f.get("size", 0)), f.get("fill", "bytes"))
            choices = [num(v) for v in f["values"]] if "values" in f else None
            into = f.get("points_into")   # a record address inside a fixed game array: base + k*stride
            if into is not None:
                if ty not in ("u32", "i32"):
                    raise ValueError(f"layout {name}: points_into needs a u32 field")
                into = tuple(num(into[k]) for k in ("base", "stride", "lo", "hi"))
            count, stride = num(f.get("count", 1)), num(f.get("stride", n))
            for k in range(count):          # repeated records: off + k*stride
                off = num(f["off"]) + k * stride
                if off + n > len(buf):
                    raise ValueError(f"layout {name}: field at {off:#x} outside the {len(buf):#x}-byte buffer")
                if choices is not None:
                    buf[off: off + n] = (self.rng.choice(choices) & ((1 << (8 * n)) - 1)).to_bytes(n, "little")
                elif into is not None:
                    if f.get("nullable") and self.rng.randrange(4) == 0:
                        value = 0
                    else:
                        value = (into[0] + self.rng.randint(into[2], into[3]) * into[1]) & 0xFFFFFFFF
                    struct.pack_into("<I", buf, off, value)
                elif ty == "ptr":
                    if f.get("nullable") and self.rng.randrange(4) == 0:
                        value = 0
                    else:
                        value = self.alloc(self.fill(t.size, t.fill)) + num(f.get("bias", 0))
                    struct.pack_into("<I", buf, off, value)
                elif ty == "f32":
                    struct.pack_into("<f", buf, off, self.scalar(t))
                elif ty == "f64":
                    struct.pack_into("<d", buf, off, self.scalar(t))
                else:
                    buf[off: off + n] = (self.scalar(t) & ((1 << (8 * n)) - 1)).to_bytes(n, "little")

    def value(self, a: Arg):
        """Return ('int', u32) | ('f32', float) | ('f64', float)."""
        t = a.t
        if t.kind == "rec":
            return ("int", (t.base + self.rng.randint(int(t.lo), int(t.hi)) * t.stride) & 0xFFFFFFFF)
        if t.kind == "ptr":
            if t.nullable and self.rng.randrange(4) == 0:
                return ("int", 0)
            return ("int", self.alloc(self.fill(t.size, t.fill)) + t.bias)
        v = self.scalar(t)
        if t.kind in ("f32", "f64"):
            return (t.kind, v)
        return ("int", v & 0xFFFFFFFF)


class _Buf(bytes):
    """Layout bytes plus the offsets of its "self" fields (patched with the buffer address on alloc)."""
    def __new__(cls, data, refs=()):
        obj = super().__new__(cls, bytes(data))
        obj.self_refs = list(refs)
        return obj


def _push(vals) -> bytes:
    out = b""
    for kind, v in vals:
        if kind == "int":
            out += struct.pack("<I", v)
        elif kind == "f32":
            out += struct.pack("<f", v)
        else:
            out += struct.pack("<d", v)
    return out


# ---------------------------------------------------------------- comparison
def _close(a: float, b: float, tol: float) -> bool:
    if a == b:
        return True
    return tol > 0 and abs(a - b) <= tol * max(1.0, abs(a), abs(b))


def _float_bits(raw: bytes, width: int = 8) -> bytes:
    if width == 8:
        return raw
    value = struct.unpack("<d", raw)[0]
    try:
        return struct.pack("<f", value)
    except OverflowError:
        return struct.pack("<f", float("-inf") if value < 0 else float("inf"))


def _float_equal(a: bytes, b: bytes, tol: float, width: int = 8) -> bool:
    a, b = _float_bits(a, width), _float_bits(b, width)
    if a == b:
        return True
    if tol == 0:
        return False
    fmt = "<f" if width == 4 else "<d"
    left, right = struct.unpack(fmt, a)[0], struct.unpack(fmt, b)[0]
    if (left == 0 and right == 0) or not math.isfinite(left) or not math.isfinite(right):
        return False
    return _close(left, right, tol)


def _double_extended(raw: bytes) -> bytes:
    """Exact x87 extended representation of a binary64 encoding."""
    bits = struct.unpack("<Q", raw)[0]
    sign, exponent, fraction = bits >> 63, (bits >> 52) & 0x7FF, bits & ((1 << 52) - 1)
    if exponent == 0x7FF:
        extended_exponent, significand = 0x7FFF, (1 << 63) | (fraction << 11)
    elif exponent:
        extended_exponent, significand = exponent - 1023 + 16383, (1 << 63) | (fraction << 11)
    elif fraction:
        shift = 64 - fraction.bit_length()
        extended_exponent, significand = 15372 - shift, fraction << shift
    else:
        extended_exponent, significand = 0, 0
    return struct.pack("<QH", significand, (sign << 15) | extended_exponent)


def _f32(x: float) -> float:
    try:
        return struct.unpack("<f", struct.pack("<f", x))[0]
    except OverflowError:
        return x


def _fmt(b8: bytes) -> str:
    """Show an 8-byte slot as hex plus its plausible float/int readings."""
    d = struct.unpack("<d", b8)[0]
    f0, f1 = struct.unpack("<ff", b8)
    i0, i1 = struct.unpack("<ii", b8)
    return f"{b8.hex()} (f64 {d:.9g} | f32 {f0:.7g},{f1:.7g} | i32 {i0},{i1})"


_MEMORY_EXEMPT: list[tuple[int, int]] | None = None


def _memory_exempt() -> list[tuple[int, int]]:
    """specs/memory_exempt.json: write-only bytes no game code reads (debugger notification data
    such as the CRT's __NLG_Destination, which holds a frame pointer); never compared. Evidence
    per range."""
    global _MEMORY_EXEMPT
    if _MEMORY_EXEMPT is None:
        path = Path(__file__).resolve().parent.parent / "specs" / "memory_exempt.json"
        try:
            ranges = json.loads(path.read_text()).get("ranges", [])
        except (OSError, ValueError):
            ranges = []
        _MEMORY_EXEMPT = [(int(r["lo"], 16), int(r["hi"], 16)) for r in ranges if r.get("evidence")]
    return _MEMORY_EXEMPT


def _mask_exempt(page: int, data: bytes) -> bytes:
    hits = [(max(lo, page), min(hi, page + PAGE)) for lo, hi in _memory_exempt() if lo < page + PAGE and hi > page]
    if not hits:
        return data
    buf = bytearray(data)
    for lo, hi in hits:
        buf[lo - page: hi - page] = bytes(hi - lo)
    return bytes(buf)


def compare_pages(a: dict[int, bytes], b: dict[int, bytes], pristine_of, tol: float) -> list[str]:
    diffs = []
    for p in sorted(set(a) | set(b)):
        pa = _mask_exempt(p, a.get(p) or pristine_of(p))
        pb = _mask_exempt(p, b.get(p) or pristine_of(p))
        if pa == pb:
            continue
        for o in range(0, PAGE, 8):
            qa, qb = pa[o: o + 8], pb[o: o + 8]
            if qa == qb:
                continue
            # Memory is untyped here. Reinterpreting arbitrary integers/pointers
            # as tiny floats used to hide changes whenever tol was enabled.
            # Tolerance is therefore restricted to explicit floating outputs.
            diffs.append(f"mem {p + o:#010x}: original {_fmt(qa)} vs reconstruction {_fmt(qb)}")
            if len(diffs) >= 8:
                return diffs
    return diffs


# ---------------------------------------------------------------- driver
def _ignored_flags(addr: int) -> set[str]:
    """specs/flag_exempt.json: regs-convention flags the oracle does not compare for one function
    (stack-address-dependent garbage from a compiled-C callee that no caller reads; lead evidence)."""
    path = Path(__file__).resolve().parent.parent / "specs" / "flag_exempt.json"
    try:
        entry = json.loads(path.read_text()).get(f"{addr:#010x}")
    except (OSError, ValueError):
        return set()
    if not entry or not entry.get("evidence"):
        return set()
    return {f for f in entry.get("flags", []) if f in FLAG_BITS}


def _heavy(addr: int) -> dict | None:
    """specs/heavy.json: lead-proven fixed-work functions (every loop count a constant, inputs
    only data) whose single run is too long for the default case count: run `cases` cases and
    `ni_cases` hidden-input checks instead (lead evidence required)."""
    path = Path(__file__).resolve().parent.parent / "specs" / "heavy.json"
    try:
        entry = json.loads(path.read_text()).get(f"{addr:#010x}")
    except (OSError, ValueError):
        return None
    if not entry or not entry.get("evidence") or int(entry.get("cases", 0)) < 1:
        return None
    return entry


SKIP_PROBE_WALL = 120.0   # s: comparison run of an emu=skip spec (cases that avoid the skipped API)

_CONSTANTS: list[tuple[int, int]] | None = None


def _is_constant(addr: int) -> bool:
    """specs/constants.json: never-written data ranges that fuzzing must not overwrite."""
    global _CONSTANTS
    if _CONSTANTS is None:
        path = Path(__file__).resolve().parent.parent / "specs" / "constants.json"
        try:
            ranges = json.loads(path.read_text()).get("ranges", [])
            _CONSTANTS = [(int(r["lo"], 16), int(r["hi"], 16)) for r in ranges if r.get("evidence")]
        except (OSError, ValueError, KeyError):
            _CONSTANTS = []
    return any(lo <= addr < hi for lo, hi in _CONSTANTS)


def obligation_entry(addr: int) -> dict:
    """specs/coverage_obligations.json: paths only a game mode reaches (e.g. network play), computed
    by tools/mode_obligations.py. Not dead code: left out of the coverage threshold but reported as
    open on every verdict and accept."""
    path = Path(__file__).resolve().parent.parent / "specs" / "coverage_obligations.json"
    if not path.exists():
        return {}
    entry = json.loads(path.read_text()).get(f"{addr:#010x}") or {}
    if entry and not str(entry.get("evidence", "")).strip():
        raise ValueError(f"coverage obligation for {addr:#010x} has no evidence")
    return entry


def _exemption_entry(addr: int) -> dict:
    """Lead-proven dead paths (specs/coverage_exempt.json) plus the mode obligations: both leave the
    coverage threshold; only the exemptions are claimed dead."""
    path = Path(__file__).resolve().parent.parent / "specs" / "coverage_exempt.json"
    entry = {}
    if path.exists():
        entry = json.loads(path.read_text()).get(f"{addr:#010x}") or {}
        if entry and not str(entry.get("evidence", "")).strip():
            raise ValueError(f"coverage exemption for {addr:#010x} has no evidence")
    ob = obligation_entry(addr)
    if ob:
        entry = {**entry, "blocks": list(entry.get("blocks", [])) + list(ob.get("blocks", [])),
                 "branches": list(entry.get("branches", [])) + list(ob.get("branches", []))}
    return entry


def _coverage_exemptions(addr: int) -> set[int]:
    """Lead-proven dead blocks (specs/coverage_exempt.json); each entry carries its proof."""
    return {int(b, 16) for b in _exemption_entry(addr).get("blocks", [])}


def _dead_directions(addr: int) -> set[tuple[int, bool]]:
    """Lead-proven dead branch directions, e.g. "0x00418c9e:taken"."""
    out = set()
    for d in _exemption_entry(addr).get("branches", []):
        va, _, direction = d.partition(":")
        if direction not in ("taken", "fallthrough"):
            raise ValueError(f"bad exempt branch direction {d!r}")
        out.add((int(va, 16), direction == "taken"))
    return out


def _byte_ranges(addresses: set[int]) -> list[tuple[int, int]]:
    out: list[tuple[int, int]] = []
    for a in sorted(addresses):
        if out and out[-1][0] + out[-1][1] == a:
            out[-1] = (out[-1][0], out[-1][1] + 1)
        else:
            out.append((a, 1))
    return out


# Hand-written code (R1 asm core; R3 GP3-heritage Watcom-style C/asm): its callers may rely on
# registers surviving a call, unlike VC6-compiled code (progress/regions.json).
ASM_REGIONS = [(0x401000, 0x446160), (0x510000, 0x560000)]


def differential(gp4: Binary, dll: Binary, rec: Impl, spec: Spec, *, fpucw: int, globals_info: list[int] | None = None,
                 cases: int | None = None, function_starts: set[int] | None = None,
                 _wall: float | None = None, original_only: bool = False) -> dict:
    """original_only (gp4re work probe): run only the original on the spec's cases - validity,
    invalid-input sites, hidden inputs, coverage - with no reconstruction run or comparison."""
    m = Machine(gp4, dll, fpucw=spec.fpucw if spec.fpucw is not None else fpucw)
    m.stubs.com.failures = spec.comfail
    from .config import oracle
    init_problems = m.run_init(list(oracle("init_calls")))
    if init_problems:
        return {"gate": "emu", "status": "fail", "reason": "initialization failed", "problems": init_problems}
    if spec.emu_skip and not original_only:
        # A runtime-only exception still runs the comparison on every case that never reaches
        # the unmodelled API: a mismatch (or hidden input) there fails the function; cases the
        # original cannot finish (external, fault, timeout) leave it pending the in-game check.
        import dataclasses
        probe = differential(gp4, dll, rec, dataclasses.replace(spec, emu_skip=None), fpucw=fpucw,
                             globals_info=globals_info, cases=min(cases or spec.cases, 64),
                             function_starts=function_starts, _wall=SKIP_PROBE_WALL)
        if probe.get("status") == "fail":
            return probe
        # The skip explains only cases that stop at an unmodelled API. A probe case where the
        # original itself faults or runs out of instructions means the spec's inputs are invalid,
        # so nothing was compared on it: the skip must not turn that into accepted-runtime.
        stuck = {k: v for k, v in (probe.get("invalid_reasons") or {}).items() if not k.startswith("external")}
        if stuck:
            return {"gate": "emu", "status": "fail",
                    "reason": "emu=skip, but the original also faults or times out on probe cases the skip does not "
                              f"explain ({stuck}; sites {probe.get('invalid_sites')}): fix the input domain so the "
                              "original only stops at the unmodelled API",
                    "probe": {k: probe.get(k) for k in ("passed", "invalid", "invalid_reasons", "invalid_sites")}}
        note = ({"note": "every probe case passed: the skip is unnecessary - remove it for a full T1 run"}
                if probe.get("status") == "pass" else {})
        return {"gate": "emu", "status": "skipped", "reason": spec.emu_skip, **note,
                "probe": {k: probe.get(k) for k in ("passed", "invalid", "invalid_reasons", "reason")}}
    narrow_unchecked: list[str] = []
    if spec.ret == "void" and spec.conv != "regs":   # eax not compared: no direct caller may read it
        from .retwidth import check as _retwidth
        starts = sorted(function_starts or ())
        import bisect
        def _owner(va):
            k = bisect.bisect_right(starts, va) - 1
            return starts[k] if k >= 0 else None
        violations, _ = _retwidth(gp4, rec.addr, 0, _owner)
        if violations:
            return {"gate": "emu", "status": "fail",
                    "reason": "return type void, but a caller of the original reads eax after the call: declare "
                              "the return (i32/u32, or u8/u16 when only al/ax is read)", "callers": violations[:6]}
    if spec.ret in NARROW_RET:     # only al/ax compared: every direct caller must ignore the rest of eax
        from .retwidth import check as _retwidth
        starts = sorted(function_starts or ())
        import bisect
        def _owner(va):
            k = bisect.bisect_right(starts, va) - 1
            return starts[k] if k >= 0 else None
        violations, narrow_unchecked = _retwidth(gp4, rec.addr, 1 if spec.ret in ("u8", "i8") else 2, _owner)
        if violations:
            return {"gate": "emu", "status": "fail",
                    "reason": f"return type {spec.ret} compares only {NARROW_RET[spec.ret][1]}, but a caller of the "
                              f"original reads more of eax: declare i32/u32", "callers": violations[:6]}
    if spec.conv != "regs":
        # ecx/edx are not compared for compiled conventions (a compiled function may clobber them),
        # so no hand-written caller may read them after the call: those callers rely on the original
        # preserving (or producing) them, which only the regs convention checks.
        from .retwidth import check as _retwidth
        starts = sorted(function_starts or ())
        import bisect
        def _owner(va):
            k = bisect.bisect_right(starts, va) - 1
            return starts[k] if k >= 0 else None
        for reg in ("ecx",) + (() if spec.ret == "i64" else ("edx",)):
            violations, _ = _retwidth(gp4, rec.addr, 0, _owner, reg=reg, asm_only=ASM_REGIONS)
            if violations:
                return {"gate": "emu", "status": "fail",
                        "reason": f"a hand-written caller of the original reads {reg} after the call, which a "
                                  f"compiled {spec.conv} reconstruction may clobber: write it as regs and "
                                  f"reproduce {reg}", "callers": violations[:6]}
    try:
        cov = target_coverage(gp4, rec.addr, function_starts)
    except (ValueError, SystemExit) as e:
        return {"gate": "emu", "status": "inconclusive", "reason": f"coverage unavailable: {e}"}
    exempt = (_coverage_exemptions(rec.addr) | cov.traps) & cov.blocks
    if exempt:
        starts = sorted(cov.blocks)
        def _block_of(va):
            prior = [b for b in starts if b <= va]
            return prior[-1] if prior else None
        dead_branches = {va for va in list(cov.branches) + list(cov.conds) if _block_of(va) in exempt}
        cov = Coverage(cov.insns, cov.blocks - exempt, cov.branches, cov.constants, cov.conds)
    m.coverage = cov
    n = spec.cases if cases is None else cases
    if n < 1:
        return {"gate": "emu", "status": "fail", "reason": "case count must be positive"}
    limit = max(n, int(oracle("max_cases")))
    phase2_budget = float(oracle("time_budget_s"))   # the extra coverage search; starts after the n cases
    heavy = _heavy(rec.addr)
    if heavy:                                       # lead-listed fixed-work routine: few long cases
        n = limit = int(heavy["cases"])
    deadline = None
    exclude = [(STACK_LO, STACK_LO + STACK_SIZE), (REGS_ADDR & ~0xFFFF, (REGS_ADDR & ~0xFFFF) + 0x10000),
               (TRAP, TRAP + TRAP_SIZE)]
    pristine = {}
    for a, sz in m.regions:
        pristine[a] = (sz, m.pristine[a])

    baseline_pages: dict[int, bytes] = {}

    def pristine_of(p):
        if p in baseline_pages:
            return baseline_pages[p]
        for a, (sz, data) in pristine.items():
            if a <= p < a + sz:
                return data[p - a: p - a + PAGE]
        return bytes(PAGE)

    ret_float = spec.ret in ("f32", "f64")
    n_st_out = 1 if ret_float else len(spec.st_outputs)
    capture_flags = spec.conv == "regs"
    passed = invalid = 0
    invalid_reasons: dict[str, int] = {}
    invalid_sites: dict[str, int] = {}
    warnings: set[str] = set()
    if narrow_unchecked:
        warnings.add(f"return type {spec.ret}: {len(narrow_unchecked)} caller path(s) could not be checked statically "
                     f"(e.g. {narrow_unchecked[0]})")
    if heavy:
        warnings.add(f"heavy fixed-work routine: {n} cases, {heavy.get('ni_cases', 1)} hidden-input checks (specs/heavy.json)")
    seen_blocks: set[int] = set()
    seen_branches: set[tuple[int, bool]] = set()
    dead_dirs = {d for d in _dead_directions(rec.addr) if d[0] in cov.branches or d[0] in cov.conds}
    seen_branches |= dead_dirs
    if exempt:   # directions into, or branches inside, lead-proven dead blocks are not obligations
        for va, (taken, fall) in cov.branches.items():
            for direction, target in ((True, taken), (False, fall)):
                if va in dead_branches or target in exempt:
                    seen_branches.add((va, direction))
        for va in cov.conds:
            if va in dead_branches:
                seen_branches |= {(va, True), (va, False)}
    ignored_flags = _ignored_flags(rec.addr)
    ni_checked = 0
    ni_target = max(0, int(oracle("ni_cases")))
    if heavy:
        ni_target = max(1, int(heavy.get("ni_cases", 1)))
    varied: set[int] = set()
    m.data_reads = set()
    attempted = 0
    import_models: dict[str, int] = {}   # modelled import calls made by passing cases (gp4re/stubs.py)

    n_points = len(cov.branches) + len(cov.conds)     # branches plus branchless conditionals

    def coverage_ok():
        return (len(seen_blocks) / len(cov.blocks) >= float(oracle("min_block_coverage")) and
                (not n_points or len(seen_branches) / (2 * n_points) >= float(oracle("min_branch_coverage"))))

    try:
        wall_cap = float(oracle("max_wall_s"))
    except KeyError:
        wall_cap = 300.0
    wall_cap = max(wall_cap, float(getattr(spec, "wall", 0) or 0))   # spec wall=<s> for heavy routines
    if _wall is not None:
        wall_cap = _wall
    started = time.monotonic()
    for i in range(limit):
        if i >= n:
            if deadline is None:   # measured from here so a loaded machine still searches as long
                deadline = time.monotonic() + phase2_budget
            if coverage_ok() or time.monotonic() >= deadline:
                break
        if time.monotonic() - started > wall_cap:
            return {"gate": "emu", "status": "inconclusive", "cases": attempted, "passed": passed, "invalid": invalid,
                    "invalid_reasons": invalid_reasons, "invalid_sites": invalid_sites,
                    "reason": f"emulation exceeded {wall_cap:.0f}s wall clock (likely an unbounded loop on generated "
                              f"inputs): bound the loop counts/pointers with a layout"}
        attempted += 1
        seed = (spec.seed * 1_000_003 + rec.addr * 7919 + i) & 0xFFFFFFFF
        g = CaseGen(spec, seed)
        m.stubs.seed = seed   # modelled imports: identical state for the original and reconstruction runs
        if i >= n:
            g.constants = cov.constants
        flags = 0x202
        if spec.conv == "regs":
            regs, st_in, desc, stack_vals = {}, [], {}, []
            for a in spec.args:
                if a.t.kind == "rel":   # tied to an earlier register: ref + k*stride
                    kind, v = "int", (regs[a.t.ref] + g.rng.randint(int(a.t.lo), int(a.t.hi)) * a.t.stride) & 0xFFFFFFFF
                else:
                    kind, v = g.value(a)
                if a.reg.startswith("st"):
                    continue   # load the sorted contiguous stack below
                elif a.reg.startswith("arg"):
                    stack_vals.append((kind, v))
                elif a.reg in FLAG_BITS:
                    flags = (flags & ~(1 << FLAG_BITS[a.reg])) | ((v & 1) << FLAG_BITS[a.reg])
                else:
                    regs[a.reg] = v & 0xFFFFFFFF if kind == "int" else struct.unpack("<I", struct.pack("<f", v))[0]
                desc[a.reg] = v if kind != "int" else hex(v)
            for a in spec.st_inputs:
                kind, v = g.value(a)
                st_in.append(float(v))
                desc[a.reg] = v
            stack_o = _push(stack_vals)
        else:
            vals = [g.value(a) for a in spec.args]
            desc = {f"arg{k}": (hex(v) if kind == "int" else v) for k, (kind, v) in enumerate(vals)}
            regs = {}
            stack_vals = list(vals)
            if spec.conv == "thiscall":
                regs["ecx"] = stack_vals.pop(0)[1]
            elif spec.conv == "fastcall":
                for r in ("ecx", "edx"):
                    if stack_vals and stack_vals[0][0] == "int":
                        regs[r] = stack_vals.pop(0)[1]
            stack_o = _push(stack_vals)
            st_in = []
        if spec.globals.startswith("fuzz"):
            fuzz_part, _, layout_part = spec.globals.partition("+layout=")
        else:
            fuzz_part, layout_part = "", spec.globals[len("layout="):] if spec.globals.startswith("layout=") else ""
        if spec.globals.startswith("fuzz") and globals_info:
            kind = fuzz_part.split(":", 1)[1] if ":" in fuzz_part else "f32"
            for gaddr in globals_info:
                if _is_constant(gaddr):   # lead-proven constant tables keep their image values
                    continue
                v = g.scalar(ArgType(kind))
                data = struct.pack("<I", v & 0xFFFFFFFF) if kind == "i32" else struct.pack({"f32": "<f", "f64": "<d"}[kind], v)
                g.buffers.append((gaddr, data))
        if layout_part:
            from .input_layouts import global_buffers
            try:
                for layout_name in layout_part.split("+"):   # applied after any fuzz: later fields win on overlap
                    g.buffers.extend(global_buffers(g, layout_name, gp4, regs=regs))
            except (ValueError, KeyError, OSError, struct.error) as e:
                return {"gate": "emu", "status": "inconclusive", "reason": f"invalid global input layout: {e}"}
        if spec.gfields:   # inline fixed-address fields (spec gfields=): applied last, so they win on overlap
            from .spec import _width
            for addr, count, stride, t in spec.gfields:
                for k in range(count):
                    a = addr + k * stride
                    sec = gp4.section_of(a)
                    if not sec or not sec.in_scope or not sec.writable or a + _width(t) > sec.end:
                        return {"gate": "emu", "status": "inconclusive",
                                "reason": f"gfields address {a:#x} is outside GP4's writable in-scope data"}
                    kind, v = g.value(Arg(t))
                    if kind == "f32":
                        data = struct.pack("<f", v)
                    elif kind == "f64":
                        data = struct.pack("<d", v)
                    else:
                        data = (v & 0xFFFFFFFF).to_bytes(4, "little")[: _width(t)]
                    g.buffers.append((a, data))
        bufs = list(g.buffers)
        for a, data in bufs:
            varied.update(range(a, a + len(data)))

        def load_inputs():
            for a, data in bufs:
                m.uc.mem_write(a, data)
                m.dirty.update(range(a & ~(PAGE - 1), _align(a + len(data)), PAGE))

        # ---- original
        m.reset()
        load_inputs()
        baseline_pages = m.snapshot_dirty(exclude)
        m.trace_original = True
        orig = m.call(rec.addr, regs=regs, stack=stack_o, st_in=st_in, n_st_out=n_st_out,
                      capture_flags=capture_flags, maxinsn=spec.maxinsn, input_flags=flags)
        if orig.status != "ok":
            invalid += 1
            key = orig.status + (": " + orig.detail if orig.status == "external" else "")
            invalid_reasons[key] = invalid_reasons.get(key, 0) + 1
            if orig.status in ("fault", "timeout"):   # where the ORIGINAL stopped: points at the callee to bound
                site_key = f"{orig.status}@{orig.site:#010x}"
                invalid_sites[site_key] = invalid_sites.get(site_key, 0) + 1
            if invalid >= 8 and invalid >= passed:
                break   # PASS needs every case valid: stop early, report the invalid-input reasons
            continue
        orig.dirty = m.snapshot_dirty(exclude)
        if orig.st_depth != n_st_out:
            return _fail(rec, i, desc, f"x87 output contract declares {n_st_out} values but original returns {orig.st_depth}", passed, invalid)
        if spec.conv == "regs" and orig.fpucw != m.fpucw:
            return {"gate": "emu", "status": "inconclusive", "reason": "original changes x87 control word, unsupported by gp4::Regs",
                    "case": i, "passed": passed, "invalid": invalid,
                    "fpucw_in": hex(m.fpucw), "fpucw_out": hex(orig.fpucw)}
        new_path = bool(set(orig.blocks) - seen_blocks) or bool(set(orig.branches) - seen_branches)
        seen_blocks.update(orig.blocks)
        seen_branches.update(orig.branches)

        # Missing inputs are tested on the ORIGINAL, independently of whether
        # the reconstruction happens to repeat the same fixed-canary result: on the
        # first ni_cases valid cases and on every case that reaches new code (bounded),
        # so an input read only on a rare path (an early exit returning eax) is found too.
        if ni_checked < ni_target or (new_path and ni_checked < ni_target + 48):
            entry = {r: regs.get(r, CANARY[r]) for r in GPRS}
            declared_flags = {a.reg for a in spec.args if a.reg in FLAG_BITS}
            noise_rng = random.Random(seed ^ 0x4E494348)
            variations = [(r, {**regs, r: noise_rng.getrandbits(32)}, flags, None)
                          for r in GPRS if r not in regs]
            variations += [(o, regs, flags ^ (1 << bit), None)
                           for o, bit in FLAG_BITS.items() if o not in declared_flags]
            variations.append(("undeclared stack", regs, flags, noise_rng.randbytes(4 * PAGE)))
            for label, vregs, vflags, noise in variations:
                m.reset()
                load_inputs()
                variant = m.call(rec.addr, regs=vregs, stack=stack_o, st_in=st_in, n_st_out=n_st_out,
                                 capture_flags=capture_flags, maxinsn=spec.maxinsn,
                                 input_flags=vflags, stack_noise=noise)
                if variant.status != "ok":
                    return _fail(rec, i, desc, f"hidden input {label}: varying it makes original {variant.status}: {variant.detail}", passed, invalid)
                variant.dirty = m.snapshot_dirty(exclude)
                ventry = {r: vregs.get(r, CANARY[r]) for r in GPRS}
                dependencies = _ni_problems(orig, variant, spec, entry, ventry, flags, vflags)
                dependencies += compare_pages(orig.dirty, variant.dirty, pristine_of, 0)
                calls_differ = first_difference(orig.stub_log, variant.stub_log)
                if calls_differ:
                    dependencies.append(calls_differ)
                if dependencies:
                    return _fail(rec, i, desc, f"hidden input {label}: " + "; ".join(dependencies[:8]), passed, invalid)
            ni_checked += 1
        if original_only:
            passed += 1
            continue

        # ---- reconstruction
        m.reset()
        load_inputs()
        m.trace_original = False
        if spec.conv == "regs":
            block = bytearray(REGS_SIZE)
            for k, r in enumerate(GPRS):
                struct.pack_into("<I", block, 4 * k, regs.get(r, CANARY[r]))
            struct.pack_into("<I", block, 0x1C, flags)
            for k, v in enumerate(st_in):
                struct.pack_into("<d", block, 0x20 + 8 * k, v)
                block[0x68 + 10 * k: 0x72 + 10 * k] = _double_extended(struct.pack("<d", v))
            struct.pack_into("<ii", block, 0x60, len(st_in), len(spec.st_outputs))
            struct.pack_into("<II", block, 0x108, (1 << len(st_in)) - 1, 0)   # st_xin_mask, st_xout_mask
            m.uc.mem_write(REGS_ADDR, bytes(block))
            m.dirty.add(REGS_ADDR & ~(PAGE - 1))
            # __cdecl(gp4::Regs*, arg0, ...): the arguments at the original's addresses, Regs* below them
            recon = m.call(rec.impl, regs={}, stack=struct.pack("<I", REGS_ADDR) + stack_o, st_in=[], n_st_out=0,
                           capture_flags=False, maxinsn=spec.maxinsn * 16, input_flags=flags,
                           esp_at=orig.entry_esp - 4 if stack_o else None)
            out_block = bytes(m.uc.mem_read(REGS_ADDR, REGS_SIZE))
        else:
            recon = m.call(rec.impl, regs=regs, stack=stack_o, st_in=[], n_st_out=n_st_out,
                           capture_flags=False, maxinsn=spec.maxinsn * 16, input_flags=flags)
        if recon.status != "ok":
            return _fail(rec, i, desc, f"reconstruction {recon.status}: {recon.detail}", passed, invalid)
        recon.dirty = m.snapshot_dirty(exclude)

        # ---- compare
        problems = []
        if spec.conv == "regs":
            for k, r in enumerate(GPRS):
                rv = struct.unpack_from("<I", out_block, 4 * k)[0]
                if rv != orig.regs[r]:
                    problems.append(f"{r}: original {orig.regs[r]:#010x} vs reconstruction {rv:#010x}")
            xout_mask = struct.unpack_from("<I", out_block, 0x10C)[0]
            for k, o in enumerate(spec.st_outputs):
                if (xout_mask >> k) & 1:      # reconstruction returned the full 80-bit value
                    ext = out_block[0xB8 + 10 * k: 0xC2 + 10 * k]
                    if ext != orig.st_extended[k]:
                        problems.append(f"{o}: original 80-bit {orig.st_extended[k][::-1].hex()} "
                                        f"({orig.st[k]!r}) vs reconstruction {ext[::-1].hex()}")
                    continue
                if orig.st_extended[k] != _double_extended(orig.st_bits[k]):
                    return {"gate": "emu", "status": "inconclusive",
                            "reason": f"original {o} is an 80-bit value a double cannot hold: return it with "
                                      f"gp4::x87::set_out_st(r, {k}, Ext)",
                            "case": i, "inputs": desc, "passed": passed, "invalid": invalid,
                            "st_extended": [v.hex() for v in orig.st_extended], "st_binary64": [v.hex() for v in orig.st_bits]}
                raw = out_block[0x20 + 8 * k: 0x28 + 8 * k]
                rv = struct.unpack("<d", raw)[0]
                if not _float_equal(orig.st_bits[k], raw, spec.tol):
                    problems.append(f"{o}: original {orig.st[k]!r} vs reconstruction {rv!r}")
            rflags = struct.unpack_from("<I", out_block, 0x1C)[0]
            for o, bit in FLAG_BITS.items():
                if o in ignored_flags:   # lead-proven stack-address-dependent flags no caller reads
                    continue
                if ((orig.flags >> bit) & 1) != ((rflags >> bit) & 1):
                    problems.append(f"{o}: original {(orig.flags >> bit) & 1} vs reconstruction {(rflags >> bit) & 1}")
        elif spec.ret in ("i32", "u32"):
            if orig.regs["eax"] != recon.regs["eax"]:
                problems.append(f"return eax: original {orig.regs['eax']:#010x} vs reconstruction {recon.regs['eax']:#010x}")
        elif spec.ret in NARROW_RET:
            mask, reg = NARROW_RET[spec.ret]
            if orig.regs["eax"] & mask != recon.regs["eax"] & mask:
                problems.append(f"return {reg}: original {orig.regs['eax'] & mask:#x} vs reconstruction "
                                f"{recon.regs['eax'] & mask:#x}")
        elif spec.ret == "i64":
            if (orig.regs["eax"], orig.regs["edx"]) != (recon.regs["eax"], recon.regs["edx"]):
                problems.append("return edx:eax differs")
        elif ret_float:
            a, b = orig.st[0], recon.st[0]
            equal = (orig.st_extended[0] == recon.st_extended[0] if spec.tol == 0 else
                     _float_equal(orig.st_bits[0], recon.st_bits[0], spec.tol, 4 if spec.ret == "f32" else 8))
            if not equal:
                problems.append(f"return st0: original {a!r} vs reconstruction {b!r}")
        if spec.conv != "regs":
            if orig.st_depth != recon.st_depth:
                problems.append(f"x87 stack depth: original {orig.st_depth} vs reconstruction {recon.st_depth}")
            if orig.fpucw != recon.fpucw:
                problems.append(f"x87 control word: original {orig.fpucw:#x} vs reconstruction {recon.fpucw:#x}")
            for r in ("ebx", "esi", "edi", "ebp"):
                if orig.regs[r] != recon.regs[r]:
                    problems.append(f"callee-saved {r}: original {orig.regs[r]:#010x} vs reconstruction {recon.regs[r]:#010x}")
        if spec.conv == "regs" and (stack_o or spec.pop):
            if orig.stack_delta != spec.pop:
                problems.append(f"stack balance: the original pops {orig.stack_delta} bytes but the spec declares "
                                f"pop={spec.pop}")
            if recon.stack_delta != 0:
                problems.append(f"stack balance: the reconstruction must be __cdecl (ESP delta {recon.stack_delta})")
        elif orig.stack_delta != recon.stack_delta:
            problems.append(f"stack balance: original ESP delta {orig.stack_delta} vs reconstruction {recon.stack_delta}")
        if spec.conv == "regs":
            # The C wrapper has one extra stack argument below the original's
            # caller-owned interval; compare the same absolute live addresses.
            live_recon = bytes(m.uc.mem_read(orig.esp, len(orig.caller_stack)))
        else:
            live_recon = recon.caller_stack
        if orig.caller_stack != live_recon:
            problems.append("caller-owned stack memory differs")
        problems += compare_pages(orig.dirty, recon.dirty, pristine_of, spec.tol)
        calls_differ = first_difference(orig.stub_log, recon.stub_log)
        if calls_differ:
            problems.insert(0, calls_differ)
        if problems:
            return _fail(rec, i, desc, "; ".join(problems[:12]), passed, invalid)
        for call_entry in orig.stub_log:
            import_models[call_entry[0]] = import_models.get(call_entry[0], 0) + 1
        passed += 1

    status = "pass" if passed and invalid == 0 and coverage_ok() and ni_checked >= min(ni_target, passed) else "inconclusive"
    if passed == 0:
        status = "inconclusive"
    if original_only:
        status = "probe"
    unvaried = _byte_ranges(m.data_reads - varied)
    if unvaried:
        total = sum(n for _, n in unvaried)
        shown = ", ".join(f"{a:#010x}+{n}" for a, n in unvaried[:8]) + (" ..." if len(unvaried) > 8 else "")
        warnings.add(f"unvaried data inputs: {total} bytes of game data read by the original were never varied "
                     f"({shown}); the pass rests on their static values - state needs a layout, constant tables are fine")
    coverage = {"blocks_hit": len(seen_blocks), "blocks_total": len(cov.blocks),
                "block_fraction": len(seen_blocks) / len(cov.blocks),
                "branch_directions_hit": len(seen_branches), "branch_directions_total": 2 * n_points,
                "branch_fraction": len(seen_branches) / (2 * n_points) if n_points else 1.0,
                "missing_blocks": [hex(a) for a in sorted(cov.blocks - seen_blocks)][:20],
                "missing_branch_directions": [f"{va:#x}:{'taken' if taken else 'fallthrough'}"
                                              for va in sorted(set(cov.branches) | set(cov.conds))
                                              for taken in (False, True) if (va, taken) not in seen_branches][:20],
                **({"exempt_blocks": [hex(a) for a in sorted(exempt)]} if exempt else {}),
                **({"exempt_branches": [f"{va:#x}:{'taken' if t else 'fallthrough'}" for va, t in sorted(dead_dirs)]}
                   if dead_dirs else {})}
    return {"gate": "emu", "status": status, "cases": attempted, "requested_cases": n,
            "passed": passed, "invalid": invalid, "coverage": coverage, "ni_checked": ni_checked,
            "invalid_reasons": invalid_reasons, "invalid_sites": invalid_sites, "warnings": sorted(warnings), "fs_ok": m.fs_ok,
            "unvaried_inputs": [[hex(a), n] for a, n in unvaried],
            **({"import_models": import_models} if import_models else {}),
            **({"reason": "insufficient target-body coverage"} if not coverage_ok() else {}),
            "_seen": {"blocks": sorted(seen_blocks & cov.blocks), "branches": sorted(seen_branches),
                      "n_blocks": len(cov.blocks), "n_points": n_points}}


def _ni_problems(base: RunResult, variant: RunResult, spec: Spec, entry: dict, ventry: dict,
                 flags: int, vflags: int) -> list[str]:
    problems = []
    if spec.conv == "regs":
        for r in GPRS:
            # A preserved register may naturally reflect its changed entry
            # value; a value computed from another omitted input may not.
            if base.regs[r] == entry[r] and variant.regs[r] == ventry[r]:
                continue
            if base.regs[r] != variant.regs[r]:
                problems.append(f"output {r} changes")
        for o, bit in FLAG_BITS.items():
            a, b = (base.flags >> bit) & 1, (variant.flags >> bit) & 1
            if a == ((flags >> bit) & 1) and b == ((vflags >> bit) & 1):
                continue
            if a != b:
                problems.append(f"output {o} changes")
    else:
        ret_regs = ("eax", "edx") if spec.ret == "i64" else (("eax",) if spec.ret in ("i32", "u32") else ())
        for r in ret_regs:
            if base.regs[r] != variant.regs[r]:
                problems.append(f"return {r} changes")
        if spec.ret in NARROW_RET:
            mask, reg = NARROW_RET[spec.ret]
            if base.regs["eax"] & mask != variant.regs["eax"] & mask:
                problems.append(f"return {reg} changes")
        for r in ("ebx", "esi", "edi", "ebp"):
            if base.regs[r] == entry[r] and variant.regs[r] == ventry[r]:
                continue
            if base.regs[r] != variant.regs[r]:
                problems.append(f"callee-saved {r} changes")
    for k, (a, b) in enumerate(zip(base.st_extended, variant.st_extended)):
        if a != b:
            problems.append(f"output st{k} changes")
    if base.stack_delta != variant.stack_delta:
        problems.append("stack balance changes")
    if base.st_depth != variant.st_depth or base.fpucw != variant.fpucw:
        problems.append("x87 state changes")
    if len(base.caller_stack) == len(variant.caller_stack):
        for k, (a, b) in enumerate(zip(base.caller_stack, variant.caller_stack)):
            changed = (a != base.caller_stack_before[k] or b != variant.caller_stack_before[k])
            if changed and a != b:
                problems.append(f"caller-stack effect at +{k:#x} changes")
                break
    return problems


def _fail(rec: Impl, case: int, desc: dict, why: str, passed: int, invalid: int) -> dict:
    return {"gate": "emu", "status": "fail", "case": case, "inputs": desc, "mismatch": why,
            "passed_before_failure": passed, "invalid": invalid}
