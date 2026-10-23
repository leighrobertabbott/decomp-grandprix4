"""Static check behind the narrow return types ``u8``/``i8`` (al), ``u16``/``i16`` (ax) and ``void``.

A compiled ``bool``/``char`` function returns in al and leaves the upper bits of eax as
whatever its last computation put there. A spec that compares only al is sound only if no
caller reads more than al before overwriting eax. From every direct ``call`` site of the
original this walks forward (both directions of conditional branches, direct jumps, up to
64 instructions per site): a read of eax/ax/ah beyond the declared width is a violation; a
full write of eax (or a call, which clobbers it) ends the path; a ``ret`` returns the value to
the containing function's callers, which are checked the same way (up to ``depth`` levels).
Tail jumps to the function, data references (vtables, handler tables) and indirect jumps are
reported as unchecked: the gate passes them with a warning, never silently. Width 0 is the
``void`` check: a caller that reads any part of eax after the call consumes a return value the
spec does not compare (a constructor returning ``this``, a setter returning its argument).
With ``reg="ecx"``/``"edx"`` the same walk checks the scratch registers a compiled function may
clobber: a caller that reads them after the call (hand-written asm relying on a routine that
preserves them, or consuming them as an extra output) needs the ``regs`` convention.
"""
from __future__ import annotations

import struct

import capstone
from capstone import x86_const as X

TEXT_LO = 0x401000
_FULL = {X.X86_REG_EAX}
_WORD = {X.X86_REG_AX}
_HIGH = {X.X86_REG_AH}
_LOW = {X.X86_REG_AL}
_BYTES = {X.X86_REG_AL: {0}, X.X86_REG_AH: {1}, X.X86_REG_AX: {0, 1}, X.X86_REG_EAX: {0, 1, 2}}
_FAMILY = {
    "eax": _BYTES,
    "ecx": {X.X86_REG_CL: {0}, X.X86_REG_CH: {1}, X.X86_REG_CX: {0, 1}, X.X86_REG_ECX: {0, 1, 2}},
    "edx": {X.X86_REG_DL: {0}, X.X86_REG_DH: {1}, X.X86_REG_DX: {0, 1}, X.X86_REG_EDX: {0, 1, 2}},
}
_WIDE = {"eax": X.X86_REG_EAX, "ecx": X.X86_REG_ECX, "edx": X.X86_REG_EDX}


_SITES: dict[int, tuple[dict, dict]] = {}


def _site_index(binary, text_lo: int, text: bytes) -> tuple[dict, dict]:
    """Every rel32 call/jmp in .text by target (byte-granular, like the scan it replaces), once per binary."""
    key = id(binary)
    if key not in _SITES:
        calls: dict[int, list[int]] = {}
        jumps: dict[int, list[int]] = {}
        for op, into in ((0xE8, calls), (0xE9, jumps)):
            i = text.find(op)
            while 0 <= i < len(text) - 4:
                dst = (text_lo + i + 5 + struct.unpack_from("<i", text, i + 1)[0]) & 0xFFFFFFFF
                into.setdefault(dst, []).append(text_lo + i)
                i = text.find(op, i + 1)
        _SITES.clear()
        _SITES[key] = (calls, jumps)
    return _SITES[key]


class _Walk:
    def __init__(self, binary, owner_of, width: int, depth: int = 3, reg: str = "eax",
                 asm_only: list[tuple[int, int]] | None = None):
        self.reg = reg
        self.bytes_of = _FAMILY[reg]
        low = reg[1] + "l"                                 # al / cl / dl
        self.zero_ops = (f"{reg}, {reg}", f"{reg[1:]}, {reg[1:]}", f"{low}, {low}")
        self.full_writes = {("or", f"{reg}, 0xffffffff"), ("and", f"{reg}, 0")}
        self.asm_only = asm_only          # reads count only at sites inside these ranges
        self.b = binary
        self.owner_of = owner_of          # va -> start of the function containing it (or None)
        self.width = width                # 0 (void: no part of eax), 1 (al) or 2 (ax)
        self.depth = depth
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.md.detail = True
        text = next(s for s in binary.sections if s.executable and s.va <= TEXT_LO < s.end)
        self.text_lo, self.text = text.va, binary.read(text.va, text.end - text.va)
        data = [s for s in binary.sections if not s.executable]
        self.data = [(s.va, binary.read(s.va, s.end - s.va)) for s in data]
        self.violations: list[str] = []
        self.unchecked: list[str] = []
        self.seen_fn: set[int] = set()

    def sites(self, target: int) -> tuple[list[int], list[int]]:
        calls, jumps = _site_index(self.b, self.text_lo, self.text)
        return calls.get(target, []), jumps.get(target, [])

    def data_refs(self, target: int) -> list[int]:
        pat, out = struct.pack("<I", target), []
        for va, d in self.data:
            k = d.find(pat)
            while k >= 0 and len(out) < 8:
                out.append(va + k)
                k = d.find(pat, k + 1)
        return out

    def function(self, fn: int, level: int, chain: str) -> None:
        if fn in self.seen_fn:
            return
        self.seen_fn.add(fn)
        calls, jumps = self.sites(fn)
        refs = self.data_refs(fn)
        if refs:
            self.unchecked.append(f"{chain}{fn:#x} is referenced as data at {', '.join(hex(r) for r in refs[:4])}")
        for j in jumps:
            owner = self.owner_of(j)
            if owner is None or level >= self.depth:
                self.unchecked.append(f"{chain}tail jump at {j:#x}")
            else:
                self.function(owner, level + 1, chain + f"{fn:#x} <-jmp {j:#x} | ")
        for c in calls:
            self.path(c + 5, level, chain + f"{fn:#x} <- {c:#x}")

    def path(self, start: int, level: int, chain: str) -> None:
        # Per path: which bytes of eax the caller has overwritten since the call (0 = al, 1 = ah,
        # 2 = the upper 16 bits). A read only consumes the callee's result where it touches a byte
        # the callee still owns beyond the declared width (`mov al, [x]; test al, al` is fine).
        beyond = {0: {0, 1, 2}, 1: {1, 2}, 2: {2}}[self.width]
        todo, seen, budget = [(start, frozenset())], set(), 64
        while todo and budget > 0:
            va, mine = todo.pop()
            while budget > 0:
                if (va, mine) in seen:
                    break
                seen.add((va, mine))
                budget -= 1
                ins = next(self.md.disasm(self.b.read(va, 16), va), None)
                if ins is None:
                    self.unchecked.append(f"{chain}: undecodable at {va:#x}")
                    break
                read, written = (set(r) for r in ins.regs_access())
                mn = ins.mnemonic
                fam = self.bytes_of
                zero_idiom = mn in ("xor", "sub") and ins.op_str in self.zero_ops
                needed = set().union(*(fam[r] for r in read if r in fam)) if read else set()
                if self.reg != "eax" and mn == "push" and ins.op_str == self.reg and self._slot_store(va + ins.size):
                    needed = set()           # VC6 `push ecx` reserving a stack slot the next store fills
                if (mn, ins.op_str) in self.full_writes:
                    needed, written = set(), written | {_WIDE[self.reg]}   # or r,-1 / and r,0: a constant
                if needed and self.asm_only is not None and not any(lo <= va < hi for lo, hi in self.asm_only):
                    break                    # compiled code never relies on a scratch register across a call
                if needed and self.reg != "eax" and mn in ("pushal", "pushad"):
                    self.unchecked.append(f"{chain}: {va:#x} pushal saves {self.reg} (a later popal may restore it)")
                    break
                if not zero_idiom and (needed - mine) & beyond:
                    self.violations.append(f"{chain}: {va:#x} {mn} {ins.op_str} reads "
                                           + (self.reg if self.width == 0 else
                                              f"beyond {'al' if self.width == 1 else 'ax'}"))
                    return
                if zero_idiom:
                    written |= {_WIDE[self.reg]}
                mine = mine | frozenset(set().union(*(fam[r] for r in written if r in fam)) if written else set())
                if mn == "call" or {0, 1, 2} <= mine:
                    break                                  # eax overwritten: this path is fine
                if mn in ("ret", "retf"):
                    fn = self.owner_of(va)
                    if fn is None or level >= self.depth:
                        self.unchecked.append(f"{chain}: value returned at {va:#x} (depth limit or unknown function)")
                    elif not (beyond - mine):
                        pass                               # every byte beyond the width is the caller's own
                    else:
                        self.function(fn, level + 1, chain + f" | ret {va:#x} of ")
                    break
                if mn == "jmp":
                    if ins.op_str.startswith("0x"):
                        va = int(ins.op_str, 16)
                        continue
                    self.unchecked.append(f"{chain}: indirect jmp at {va:#x}")
                    break
                if mn.startswith("j") or mn.startswith("loop"):
                    if ins.op_str.startswith("0x"):
                        todo.append((int(ins.op_str, 16), mine))
                va += ins.size
        if budget <= 0:
            self.unchecked.append(f"{chain}: no write of {self.reg} within 64 instructions")

    def _slot_store(self, va: int) -> bool:
        """The instruction at va overwrites the dword at [esp] (fstp/fst/mov dword ptr [esp], ...)."""
        ins = next(self.md.disasm(self.b.read(va, 16), va), None)
        return bool(ins) and ins.mnemonic in ("fstp", "fst", "fistp", "fist", "mov") \
            and ins.op_str.startswith("dword ptr [esp]")

def check(binary, target: int, width: int, owner_of, reg: str = "eax",
          asm_only: list[tuple[int, int]] | None = None) -> tuple[list[str], list[str]]:
    """Return (violations, unchecked) for a function whose result is declared width bytes wide
    (in eax), or for a scratch register (reg ecx/edx, width 0) the reconstruction may clobber;
    asm_only limits the reads that count to hand-written code."""
    w = _Walk(binary, owner_of, width, reg=reg, asm_only=asm_only)
    w.function(target, 0, "")
    return w.violations, w.unchecked
