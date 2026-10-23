"""x87 helper generator (``python -m gp4re.lift.x87 [gen|check] [--all]``), LIFT_DESIGN.md section 4.

The lifted program keeps the guest's x87 state in the real FPU for the whole run. Each x87
instruction of GP4.exe becomes one call to a naked ``__fastcall`` helper that executes exactly
that instruction and returns: the effective address is computed in C and arrives in ``ecx``.

    x87_fild_m32(0x00603020u + ecx * 4u);   /* helper: fild dword ptr [ecx]; ret */
    eax = x87_fnstsw_ax(eax);               /* helper: mov eax, ecx; fnstsw ax; ret */

This module

  * holds the x87 opcode map (Intel SDM vol. 2, "FPU instruction opcodes"): every documented
    D8-DF encoding plus ``9B`` (fwait), each mapped to one helper *form* (name, Intel text,
    calling kind);
  * scans GP4.exe's lift bodies (the catalog's own descent, gp4re.lift.catalog) and finds the
    forms they contain - register forms keep their st(i) index, memory forms their operand
    size, so a form is exactly one encoding modulo the address;
  * writes ``build/lift/gen/x87_ops.c`` (the helpers, section ``.gp4x87``), ``x87_ops.h`` (their
    prototypes plus the hand-written base in ``port/rt/x87_hw.asm``) and ``x87_forms.json`` (the
    manifest: one record per helper with its site count, regions and first sites);
  * checks the result (``check``): compiles the helpers with MSVC, assembles x87_hw.asm, and reads
    ``dumpbin /disasm /headers``. Every helper must be exactly its expected bytes - the glue
    below plus one x87 instruction whose opcode (and ModRM.reg, or whole ModRM for a register
    form) equals the GP4 encoding of that form, addressing ``[ecx]`` - with nothing else in the
    objects, no relocations, and all code in ``.gp4x87``. Then it builds and runs the native
    hand test tests/native/test_lift_x87.cpp (helpers vs the same sequence as inline asm,
    compared as FNSAVE images).

No GP4.exe byte is copied. A helper is written as its Intel mnemonic and operand text with an
``[ecx]`` memory operand and assembled by MSVC's inline assembler. The one exception is the
two-operand arithmetic forms whose operands are both st(0) (12 in the map, 4 of them in GP4.exe):
``fadd st(0), st(0)`` has a D8 and a DC encoding and the assembler always picks DC, so these are
spelled with ``_emit`` from this module's own opcode map and keep the guest's encoding (FOP
records it). The check proves either way that the helper is the guest's encoding.

Helper kinds (the C contract other lifter pieces rely on; see ``KINDS``):

  mem         void     __fastcall x87_<mn>_m<bits>(uint32_t ea)    ea = host address of the operand
  none        void     __fastcall x87_<mn>[_st<i>[_st<j>]](void)
  ax          uint32_t __fastcall x87_fnstsw_ax(uint32_t eax)      returns eax with ax = status word
  eflags_out  uint32_t __fastcall x87_f[u]comi[p]_st0_st<i>(void)  returns EFLAGS after the compare
  eflags_in   void     __fastcall x87_fcmov<cc>_st0_st<i>(uint32_t eflags)  guest CF/PF/ZF select

The output holds helper names, Intel opcode notation and guest addresses only; it lives under
build/, which is git-ignored.
"""
from __future__ import annotations

import argparse
import collections
import hashlib
import json
import re
import subprocess
import sys
from dataclasses import dataclass, field
from pathlib import Path

from ..paths import REPO, build_dir

VERSION = 1
SECTION = ".gp4x87"
GEN_DIR_NAME = "gen"                 # build/lift/gen
OBJ_DIR_NAME = "x87_obj"             # check: helper objects and the native test exe, under gen
HEADER = "x87_ops.h"
SOURCE = "x87_ops.c"
MANIFEST = "x87_forms.json"
HW_ASM = REPO / "port" / "rt" / "x87_hw.asm"
NATIVE_TEST = REPO / "tests" / "native" / "test_lift_x87.cpp"

# The hand-written base in port/rt/x87_hw.asm: (undecorated name, C prototype, purpose).
HW_FUNCS = (
    ("gp4l_x87_depth", "uint32_t __fastcall gp4l_x87_depth(void)",
     "x87 registers in use (tag != empty), 0..8; FPU state unchanged"),
    ("gp4l_x87_save", "void __fastcall gp4l_x87_save(void* img108)",
     "108-byte FNSAVE image of the current state; FPU state unchanged"),
    ("gp4l_x87_load", "void __fastcall gp4l_x87_load(const void* img108)",
     "FRSTOR a 108-byte image"),
    ("gp4l_x87_sw", "uint32_t __fastcall gp4l_x87_sw(void)", "status word, zero-extended"),
    ("gp4l_x87_cw", "uint32_t __fastcall gp4l_x87_cw(void)", "control word, zero-extended"),
)

KINDS = {
    # kind: (C return type, C parameter list, glue before the instruction, glue after it)
    "mem": ("void", "uint32_t ea", (), ()),
    "none": ("void", "void", (), ()),
    "ax": ("uint32_t", "uint32_t eax", ("mov eax, ecx",), ()),
    "eflags_out": ("uint32_t", "void", (), ("pushfd", "pop eax")),
    # the guest's arithmetic flags select the move; host EFLAGS are restored before returning
    "eflags_in": ("void", "uint32_t eflags", ("pushfd", "and ecx, 0x8D5", "push ecx", "popfd"), ("popfd",)),
}
# Encodings of the glue instructions, used to check the compiled helpers byte for byte.
GLUE_BYTES = {
    "mov eax, ecx": bytes([0x8B, 0xC1]),
    "pushfd": bytes([0x9C]),
    "pop eax": bytes([0x58]),
    "and ecx, 0x8D5": bytes([0x81, 0xE1, 0xD5, 0x08, 0x00, 0x00]),
    "push ecx": bytes([0x51]),
    "popfd": bytes([0x9D]),
    "ret": bytes([0xC3]),
}

# ----------------------------------------------------------------------------- the opcode map
# Memory forms: escape byte -> (mnemonic, operand bytes) for ModRM.reg 0..7 (None: not an x87 form).
MEM_MAP: dict[int, list[tuple[str, int] | None]] = {
    0xD8: [("fadd", 4), ("fmul", 4), ("fcom", 4), ("fcomp", 4), ("fsub", 4), ("fsubr", 4), ("fdiv", 4), ("fdivr", 4)],
    0xD9: [("fld", 4), None, ("fst", 4), ("fstp", 4), ("fldenv", 28), ("fldcw", 2), ("fnstenv", 28), ("fnstcw", 2)],
    0xDA: [("fiadd", 4), ("fimul", 4), ("ficom", 4), ("ficomp", 4), ("fisub", 4), ("fisubr", 4), ("fidiv", 4),
           ("fidivr", 4)],
    0xDB: [("fild", 4), ("fisttp", 4), ("fist", 4), ("fistp", 4), None, ("fld", 10), None, ("fstp", 10)],
    0xDC: [("fadd", 8), ("fmul", 8), ("fcom", 8), ("fcomp", 8), ("fsub", 8), ("fsubr", 8), ("fdiv", 8), ("fdivr", 8)],
    0xDD: [("fld", 8), ("fisttp", 8), ("fst", 8), ("fstp", 8), ("frstor", 108), None, ("fnsave", 108), ("fnstsw", 2)],
    0xDE: [("fiadd", 2), ("fimul", 2), ("ficom", 2), ("ficomp", 2), ("fisub", 2), ("fisubr", 2), ("fidiv", 2),
           ("fidivr", 2)],
    0xDF: [("fild", 2), ("fisttp", 2), ("fist", 2), ("fistp", 2), ("fbld", 10), ("fild", 8), ("fbstp", 10), ("fistp", 8)],
}
# Register families: (escape, ModRM base) -> (mnemonic, operands) for ModRM base+0..base+7.
# Operands: "st0,sti" = st(0), st(i); "sti,st0" = st(i), st(0); "sti" = st(i) alone.
REG_FAMILIES: dict[tuple[int, int], tuple[str, str]] = {
    (0xD8, 0xC0): ("fadd", "st0,sti"), (0xD8, 0xC8): ("fmul", "st0,sti"), (0xD8, 0xD0): ("fcom", "sti"),
    (0xD8, 0xD8): ("fcomp", "sti"), (0xD8, 0xE0): ("fsub", "st0,sti"), (0xD8, 0xE8): ("fsubr", "st0,sti"),
    (0xD8, 0xF0): ("fdiv", "st0,sti"), (0xD8, 0xF8): ("fdivr", "st0,sti"),
    (0xD9, 0xC0): ("fld", "sti"), (0xD9, 0xC8): ("fxch", "sti"),
    (0xDA, 0xC0): ("fcmovb", "st0,sti"), (0xDA, 0xC8): ("fcmove", "st0,sti"), (0xDA, 0xD0): ("fcmovbe", "st0,sti"),
    (0xDA, 0xD8): ("fcmovu", "st0,sti"),
    (0xDB, 0xC0): ("fcmovnb", "st0,sti"), (0xDB, 0xC8): ("fcmovne", "st0,sti"), (0xDB, 0xD0): ("fcmovnbe", "st0,sti"),
    (0xDB, 0xD8): ("fcmovnu", "st0,sti"), (0xDB, 0xE8): ("fucomi", "st0,sti"), (0xDB, 0xF0): ("fcomi", "st0,sti"),
    (0xDC, 0xC0): ("fadd", "sti,st0"), (0xDC, 0xC8): ("fmul", "sti,st0"), (0xDC, 0xE0): ("fsubr", "sti,st0"),
    (0xDC, 0xE8): ("fsub", "sti,st0"), (0xDC, 0xF0): ("fdivr", "sti,st0"), (0xDC, 0xF8): ("fdiv", "sti,st0"),
    (0xDD, 0xC0): ("ffree", "sti"), (0xDD, 0xD0): ("fst", "sti"), (0xDD, 0xD8): ("fstp", "sti"),
    (0xDD, 0xE0): ("fucom", "sti"), (0xDD, 0xE8): ("fucomp", "sti"),
    (0xDE, 0xC0): ("faddp", "sti,st0"), (0xDE, 0xC8): ("fmulp", "sti,st0"), (0xDE, 0xE0): ("fsubrp", "sti,st0"),
    (0xDE, 0xE8): ("fsubp", "sti,st0"), (0xDE, 0xF0): ("fdivrp", "sti,st0"), (0xDE, 0xF8): ("fdivp", "sti,st0"),
    (0xDF, 0xE8): ("fucomip", "st0,sti"), (0xDF, 0xF0): ("fcomip", "st0,sti"),
}
# Register forms without a register operand: (escape, ModRM) -> mnemonic.
REG_FIXED: dict[tuple[int, int], str] = {
    (0xD9, 0xD0): "fnop", (0xD9, 0xE0): "fchs", (0xD9, 0xE1): "fabs", (0xD9, 0xE4): "ftst", (0xD9, 0xE5): "fxam",
    (0xD9, 0xE8): "fld1", (0xD9, 0xE9): "fldl2t", (0xD9, 0xEA): "fldl2e", (0xD9, 0xEB): "fldpi",
    (0xD9, 0xEC): "fldlg2", (0xD9, 0xED): "fldln2", (0xD9, 0xEE): "fldz",
    (0xD9, 0xF0): "f2xm1", (0xD9, 0xF1): "fyl2x", (0xD9, 0xF2): "fptan", (0xD9, 0xF3): "fpatan",
    (0xD9, 0xF4): "fxtract", (0xD9, 0xF5): "fprem1", (0xD9, 0xF6): "fdecstp", (0xD9, 0xF7): "fincstp",
    (0xD9, 0xF8): "fprem", (0xD9, 0xF9): "fyl2xp1", (0xD9, 0xFA): "fsqrt", (0xD9, 0xFB): "fsincos",
    (0xD9, 0xFC): "frndint", (0xD9, 0xFD): "fscale", (0xD9, 0xFE): "fsin", (0xD9, 0xFF): "fcos",
    (0xDA, 0xE9): "fucompp", (0xDB, 0xE2): "fnclex", (0xDB, 0xE3): "fninit", (0xDE, 0xD9): "fcompp",
    (0xDF, 0xE0): "fnstsw ax",
}
FWAIT = 0x9B
_PTR = {2: "word ptr", 4: "dword ptr", 8: "qword ptr", 10: "tbyte ptr"}
_PREFIXES = {0x26, 0x2E, 0x36, 0x3E, 0x64, 0x65, 0x66, 0x67, 0xF0, 0xF2, 0xF3}

_CATEGORY = {}
for _c, _mns in {
    "load": "fld fild fbld fld1 fldl2t fldl2e fldpi fldlg2 fldln2 fldz",
    "store": "fst fstp fist fistp fisttp fbstp",
    "arith": "fadd faddp fiadd fsub fsubp fisub fsubr fsubrp fisubr fmul fmulp fimul fdiv fdivp fidiv fdivr "
             "fdivrp fidivr fchs fabs fsqrt frndint fscale fprem fprem1 fxtract",
    "transcendental": "fsin fcos fsincos fptan fpatan f2xm1 fyl2x fyl2xp1",
    "compare": "fcom fcomp fcompp ficom ficomp fucom fucomp fucompp ftst fxam fcomi fcomip fucomi fucomip",
    "move": "fcmovb fcmove fcmovbe fcmovu fcmovnb fcmovne fcmovnbe fcmovnu",
    "stack": "fxch ffree fdecstp fincstp fnop",
    "control": "fldcw fnstcw fnstsw fninit fnclex fldenv fnstenv fnsave frstor fwait",
}.items():
    for _m in _mns.split():
        _CATEGORY[_m] = _c


class X87Unsupported(ValueError):
    """An x87 escape the helper model does not cover (a prefix, or a reserved/undocumented alias)."""


@dataclass(frozen=True)
class X87Form:
    """One helper: exactly one x87 encoding, modulo the memory address.

    ``name`` is the undecorated C symbol; MSVC decorates it ``@name@0`` / ``@name@4``.
    ``asm`` is the Intel text the helper executes (memory operand ``[ecx]``). ``opcode`` is Intel
    notation of the encoding (``"DB /0"``, ``"DE E9"``, ``"9B"``). ``size`` is the memory operand
    size in bytes (0 for register forms). ``explicit`` marks a helper spelled with ``_emit``
    because the assembler cannot choose its encoding from the text."""
    name: str
    mnemonic: str
    asm: str
    kind: str
    size: int
    opcode: str
    category: str
    explicit: bool = False
    _enc: tuple = field(default=(), repr=False, compare=False)

    @property
    def symbol(self) -> str:
        """The COFF symbol MSVC gives the __fastcall helper."""
        return f"@{self.name}@{0 if KINDS[self.kind][1] == 'void' else 4}"

    @property
    def prototype(self) -> str:
        ret, params = KINDS[self.kind][0], KINDS[self.kind][1]
        return f"{ret} __fastcall {self.name}({params})"

    def insn_bytes(self) -> bytes:
        """The instruction as the helper encodes it: memory forms address [ecx] (mod 00, rm 001)."""
        if self.opcode == "9B":
            return bytes([FWAIT])
        esc, b = self._enc
        return bytes([esc, b])

    def helper_bytes(self) -> bytes:
        """The whole helper body, glue + instruction + ret, as the check expects it in the object."""
        pre, post = KINDS[self.kind][2], KINDS[self.kind][3]
        return (b"".join(GLUE_BYTES[g] for g in pre) + self.insn_bytes()
                + b"".join(GLUE_BYTES[g] for g in post) + GLUE_BYTES["ret"])

    def call(self, ea: str | None = None, arg: str | None = None) -> str:
        """The C call expression for lifted code: ``ea`` for mem helpers (a uint32_t host address
        expression), ``arg`` for the ax kind (guest eax) and the eflags_in kind (guest EFLAGS)."""
        if self.kind == "mem":
            if ea is None:
                raise ValueError(f"{self.name} needs an effective address")
            return f"{self.name}({ea})"
        if self.kind in ("ax", "eflags_in"):
            if arg is None:
                raise ValueError(f"{self.name} needs its {'eax' if self.kind == 'ax' else 'eflags'} argument")
            return f"{self.name}({arg})"
        return f"{self.name}()"


def _mem_form(esc: int, digit: int) -> X87Form | None:
    e = MEM_MAP[esc][digit]
    if e is None:
        return None
    mn, size = e
    if size in _PTR:
        name, asm = f"x87_{mn}_m{size * 8}", f"{mn} {_PTR[size]} [ecx]"
    else:                                    # environment (28) / state image (108): one size each
        name, asm = f"x87_{mn}_m", f"{mn} [ecx]"
    return X87Form(name, mn, asm, "mem", size, f"{esc:02X} /{digit}", _CATEGORY[mn],
                   _enc=(esc, (digit << 3) | 1))


def _reg_form(esc: int, modrm: int) -> X87Form | None:
    fixed = REG_FIXED.get((esc, modrm))
    if fixed:
        mn = fixed.split()[0]
        kind = "ax" if fixed == "fnstsw ax" else "none"
        name = "x87_" + fixed.replace(" ", "_")
        return X87Form(name, mn, fixed, kind, 0, f"{esc:02X} {modrm:02X}", _CATEGORY[mn], _enc=(esc, modrm))
    fam = REG_FAMILIES.get((esc, modrm & 0xF8))
    if fam is None:
        return None
    mn, ops = fam
    i = modrm & 7
    if ops == "sti":
        name, asm = f"x87_{mn}_st{i}", f"{mn} st({i})"
    elif ops == "st0,sti":
        name, asm = f"x87_{mn}_st0_st{i}", f"{mn} st(0), st({i})"
    else:
        name, asm = f"x87_{mn}_st{i}_st0", f"{mn} st({i}), st(0)"
    # D8 C0+0 and DC C0+0 are both "fadd st(0), st(0)": the assembler picks DC, and FOP records
    # which one ran. Spell both encodings out and keep their names apart.
    explicit = esc in (0xD8, 0xDC) and ops != "sti" and i == 0
    if explicit and esc == 0xDC:
        name += "_dc"
    if mn in ("fcomi", "fcomip", "fucomi", "fucomip"):
        kind = "eflags_out"
    elif mn.startswith("fcmov"):
        kind = "eflags_in"
    else:
        kind = "none"
    return X87Form(name, mn, asm, kind, 0, f"{esc:02X} {modrm:02X}", _CATEGORY[mn], explicit, _enc=(esc, modrm))


_FWAIT_FORM = X87Form("x87_fwait", "fwait", "fwait", "none", 0, "9B", "control")


def classify(code: bytes) -> X87Form | None:
    """The helper form of one decoded instruction (its bytes, as read from the binary).

    None when the instruction is not x87 (3DNow ``femms`` is SIMD: gp4re/lift/simd.py). Raises
    X87Unsupported for an x87 escape with a prefix or a reserved/undocumented encoding (the
    D9 D8+i ``fstp1`` style aliases): the lifter must stop there, not guess."""
    k = 0
    while k < len(code) and code[k] in _PREFIXES:
        k += 1
    if k >= len(code):
        return None
    op = code[k]
    if op == FWAIT:
        if k:
            raise X87Unsupported(f"prefixed fwait {code[:k].hex()}")
        return _FWAIT_FORM
    if not 0xD8 <= op <= 0xDF:
        return None
    if k:
        raise X87Unsupported(f"x87 instruction with prefix {code[:k].hex()}")
    if k + 1 >= len(code):
        raise X87Unsupported("truncated x87 instruction")
    modrm = code[k + 1]
    f = _mem_form(op, (modrm >> 3) & 7) if modrm < 0xC0 else _reg_form(op, modrm)
    if f is None:
        raise X87Unsupported(f"reserved x87 encoding {op:02X} {modrm:02X}")
    return f


def all_forms() -> list[X87Form]:
    """Every documented x87 form, in opcode order (the ``--all`` helper set)."""
    out = [_FWAIT_FORM]
    for esc in range(0xD8, 0xE0):
        for d in range(8):
            f = _mem_form(esc, d)
            if f:
                out.append(f)
        for m in range(0xC0, 0x100):
            f = _reg_form(esc, m)
            if f:
                out.append(f)
    return out


def _order(f: X87Form) -> tuple:
    return (0, 0, 0) if f.opcode == "9B" else (f._enc[0], 0 if f.kind == "mem" else 1, f._enc[1])


# ----------------------------------------------------------------------------- scan GP4.exe
@dataclass
class Scan:
    forms: dict[str, X87Form]                       # name -> form
    count: collections.Counter                      # name -> instructions
    regions: dict[str, collections.Counter]         # name -> region -> instructions
    sites: dict[str, list[int]]                     # name -> sorted guest addresses
    capstone: dict[str, str]                        # name -> capstone's mnemonic for one site
    instructions: int = 0                           # x87 instructions in the lift bodies
    body_instructions: int = 0                      # all instructions in the lift bodies
    excluded: collections.Counter = field(default_factory=collections.Counter)   # e.g. femms (3DNow)
    unsupported: list[tuple[int, str]] = field(default_factory=list)
    exe_sha256: str = ""


def scan(exe: Path | None = None, ledger: Path | None = None, catalog_json: Path | None = None,
         log=print) -> Scan:
    """Find the x87 forms of every lift body. Bodies are the catalog's (gp4re.lift.catalog): the
    analyzer's descent from every code entry of the read-only ledger; the catalog's unlisted
    entries and table-extended bodies are added from catalog.json when it exists."""
    from capstone import CS_ARCH_X86, CS_MODE_32, Cs

    from ..binary import Binary
    from ..paths import find_exe
    from .catalog import Catalog, open_ledger_ro

    b = Binary.load(exe or find_exe())
    con = open_ledger_ro(ledger)
    try:
        cat = Catalog(b, con, log=lambda *a: None)
        cat.load()
        cat.explore()
    finally:
        con.close()
    insns: dict[int, int] = {}
    for f in cat.bodies.values():
        for va, i in f.insns.items():
            insns[va] = i.size
    cj = catalog_json or build_dir() / "lift" / "catalog.json"
    if cj.exists():
        c = json.loads(cj.read_text())
        seeds = [int(d["entry"], 16) for d in c.get("unlisted_entries", [])]
        seeds += [int(a, 16) for d in c.get("bodies_extended_through_tables", []) for a in d["seeds"]]
        for s in seeds:
            for va, i in cat.an.explore(s).insns.items():
                insns.setdefault(va, i.size)
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    sc = Scan({}, collections.Counter(), collections.defaultdict(collections.Counter),
              collections.defaultdict(list), {}, body_instructions=len(insns), exe_sha256=cat.sha)
    for va in sorted(insns):
        code = b.read(va, insns[va])
        try:
            f = classify(code)
        except X87Unsupported as e:
            sc.unsupported.append((va, str(e)))
            continue
        if f is None:
            if code[:2] == b"\x0f\x0e":
                sc.excluded["femms (3DNow, simd.py)"] += 1
            continue
        sc.instructions += 1
        sc.forms[f.name] = f
        sc.count[f.name] += 1
        sc.regions[f.name][cat.short_region(va)] += 1
        sc.sites[f.name].append(va)
        if f.name not in sc.capstone:
            ins = next(md.disasm(code, va), None)
            sc.capstone[f.name] = ins.mnemonic if ins else "?"
    log(f"  x87 scan: {sc.instructions} x87 instructions in {len(sc.forms)} forms over "
        f"{sc.body_instructions} body instructions; excluded {dict(sc.excluded)}; "
        f"unsupported {len(sc.unsupported)}")
    return sc


_CS_ALIASES = {"fcompi": "fcomip", "fucompi": "fucomip", "wait": "fwait"}


def capstone_name(mn: str) -> str:
    """capstone's mnemonic in this module's (Intel SDM) spelling."""
    return _CS_ALIASES.get(mn, mn)


# ----------------------------------------------------------------------------- emit
def _c_body(f: X87Form) -> str:
    pre, post = KINDS[f.kind][2], KINDS[f.kind][3]
    if f.explicit:
        b = f.insn_bytes()
        insn = f"__asm _emit 0x{b[0]:02X} __asm _emit 0x{b[1]:02X}"
    else:
        insn = f"__asm {f.asm}"
    parts = [f"__asm {g}" for g in pre] + [insn] + [f"__asm {g}" for g in post] + ["__asm ret"]
    return " ".join(parts)


def _provenance(meta: dict) -> str:
    if meta["mode"] == "all":
        return "every documented x87 form (--all)"
    return (f"the x87 forms of GP4.exe's lift bodies (sha256 {meta['exe_sha256'][:16]}...): "
            f"{meta['instructions']} instructions")


def render_c(forms: list[X87Form], stats: dict, meta: dict) -> str:
    lines = [
        f"/* {SOURCE} - generated by gp4re/lift/x87.py (version {VERSION}); do not edit.",
        f"   {len(forms)} naked __fastcall helpers, one per x87 form: {_provenance(meta)}.",
        "   Each executes exactly its instruction on the real FPU and returns (LIFT_DESIGN.md section 4);",
        "   the effective address arrives in ecx. Written as Intel text, assembled by MSVC; the forms",
        "   marked _emit are encoded from gp4re/lift/x87.py's opcode map (see there). No GP4.exe bytes. */",
        f'#include "{HEADER}"',
        "",
        f'#pragma code_seg("{SECTION}")',
        "#pragma warning(disable: 4100)   /* naked helpers take their argument in ecx, not by name */",
        "",
    ]
    for f in forms:
        st = stats.get(f.name)
        note = f"  {st['count']} sites, first {st['sites'][0]}" if st else ""
        extra = "  (_emit: D8 and DC both encode this text)" if f.explicit else ""
        lines.append(f"/* {f.opcode:<8} {f.asm}{note}{extra} */")
        lines.append(f"__declspec(naked) {f.prototype} {{ {_c_body(f)} }}")
    lines.append("")
    lines.append("#pragma code_seg()")
    return "\n".join(lines) + "\n"


def render_h(forms: list[X87Form], meta: dict) -> str:
    lines = [
        f"/* {HEADER} - generated by gp4re/lift/x87.py (version {VERSION}); do not edit.",
        f"   The x87 helper interface of the lifted program: {_provenance(meta)}.",
        "   Helpers live in section .gp4x87 ({src} and port/rt/x87_hw.asm); nothing else in the".format(src=SOURCE),
        "   port may contain an x87/MMX/SSE opcode (LIFT_DESIGN.md I3).",
        "",
        "   Kinds:  mem         void     x87_<mn>_m<bits>(uint32_t ea)    ea = host address of the operand",
        "           none        void     x87_<mn>[_st<i>[_st<j>]](void)",
        "           ax          uint32_t x87_fnstsw_ax(uint32_t eax)      returns eax with ax = status word",
        "           eflags_out  uint32_t x87_f[u]comi[p]_st0_st<i>(void)  EFLAGS after the compare: ZF/PF/CF",
        "                                                                  are the result, OF/SF/AF are 0",
        "           eflags_in   void     x87_fcmov<cc>_st0_st<i>(uint32_t eflags)  guest CF/PF/ZF select",
        "   Helpers change no register except eax (ax, eflags_out) and ecx (eflags_in), and no EFLAGS",
        "   bit except as the instruction itself defines (eflags_out). _dc names: the DC encoding of a",
        "   two-operand form whose operands are both st(0). */",
        "#ifndef GP4_X87_OPS_H",
        "#define GP4_X87_OPS_H",
        "#include <stdint.h>",
        "#ifdef __cplusplus",
        'extern "C" {',
        "#endif",
        "",
        f"#define GP4L_X87_HELPERS {len(forms)}",
        *(["#define GP4L_X87_ALL 1                 /* every documented form, not only GP4.exe's */"]
          if meta["mode"] == "all" else []),
        "",
        "/* port/rt/x87_hw.asm: the hand-written base (runtime primitives, not guest instructions);",
        "   each may change eax, ecx, edx and EFLAGS. */",
    ]
    for _, proto, why in HW_FUNCS:
        lines.append(f"{proto + ';':<58} /* {why} */")
    lines.append("")
    lines.append(f"/* {SOURCE}: one helper per form */")
    for f in forms:
        lines.append(f"{f.prototype + ';':<58} /* {f.opcode:<8} {f.asm} */")
    lines += ["", "#ifdef __cplusplus", "}", "#endif", "#endif", ""]
    return "\n".join(lines)


def generate(out_dir: Path | None = None, mode: str = "gp4", sc: Scan | None = None, log=print) -> dict:
    """Write x87_ops.c, x87_ops.h and x87_forms.json. mode "gp4" emits the forms GP4.exe's lift
    bodies contain (scanned unless ``sc`` is given); "all" emits every documented form."""
    out = Path(out_dir or build_dir() / "lift" / GEN_DIR_NAME).resolve()
    out.mkdir(parents=True, exist_ok=True)
    stats: dict[str, dict] = {}
    if mode == "all":
        forms = all_forms()
        meta = {"mode": "all", "exe_sha256": "", "instructions": 0}
    else:
        sc = sc or scan(log=log)
        if sc.unsupported:
            raise X87Unsupported(f"{len(sc.unsupported)} x87 instructions have no helper form, e.g. "
                                 + ", ".join(f"0x{va:08x}: {why}" for va, why in sc.unsupported[:5]))
        forms = list(sc.forms.values())
        meta = {"mode": "gp4", "exe_sha256": sc.exe_sha256, "instructions": sc.instructions}
        for n in sc.forms:
            stats[n] = {"count": sc.count[n], "regions": dict(sorted(sc.regions[n].items())),
                        "sites": [f"0x{a:08x}" for a in sc.sites[n][:4]], "capstone": sc.capstone[n]}
    forms.sort(key=_order)
    names = [f.name for f in forms]
    dup = [n for n, k in collections.Counter(names).items() if k > 1]
    if dup:
        raise AssertionError(f"helper name collision: {dup}")
    (out / SOURCE).write_text(render_c(forms, stats, meta), newline="\n")
    (out / HEADER).write_text(render_h(forms, meta), newline="\n")
    man = {
        "tool": "gp4re.lift.x87", "version": VERSION, **meta,
        "section": SECTION, "header": HEADER, "source": SOURCE,
        "kinds": {k: {"returns": v[0], "params": v[1]} for k, v in KINDS.items()},
        "hw_base": [{"name": n, "prototype": p, "purpose": w} for n, p, w in HW_FUNCS],
        "helpers": [{"name": f.name, "symbol": f.symbol, "asm": f.asm, "kind": f.kind, "size": f.size,
                     "opcode": f.opcode, "category": f.category, "explicit": f.explicit, **stats.get(f.name, {})}
                    for f in forms],
    }
    if sc is not None and mode != "all":
        man["body_instructions"] = sc.body_instructions
        man["excluded"] = dict(sc.excluded)
    (out / MANIFEST).write_text(json.dumps(man, indent=1), newline="\n")
    by_cat = collections.Counter(f.category for f in forms)
    log(f"  wrote {out / SOURCE}, {HEADER}, {MANIFEST}: {len(forms)} helpers ({dict(sorted(by_cat.items()))})")
    return {"out": str(out), "helpers": len(forms), "forms": forms, "stats": stats, "meta": meta}


# ----------------------------------------------------------------------------- check
_SYM_RE = re.compile(r"^(\S+):\s*$")
_INS_RE = re.compile(r"^\s+([0-9A-F]{8}): ((?:[0-9A-F]{2} )+)\s*(.*)$")
_CONT_RE = re.compile(r"^\s+((?:[0-9A-F]{2} ?)+)\s*$")
_SIMD_MN = {"emms", "femms", "ldmxcsr", "stmxcsr", "fxsave", "fxrstor"}
_SIMD_REG = re.compile(r"\b(x?mm\d)\b")


def is_x87(code: bytes) -> bool:
    """An x87 opcode (D8-DF escape, or fwait) at the start of an instruction without prefixes."""
    return bool(code) and (0xD8 <= code[0] <= 0xDF or code[0] == FWAIT)


def is_simd(text: str) -> bool:
    """An MMX/SSE/3DNow instruction in dumpbin's text (mnemonic, or an mm/xmm register operand)."""
    mn = text.split()[0] if text.split() else ""
    return mn in _SIMD_MN or bool(_SIMD_REG.search(text))


def parse_disasm(text: str) -> dict[str, list[tuple[int, bytes, str]]]:
    """dumpbin /disasm of an object -> {symbol: [(offset, bytes, text), ...]}."""
    out: dict[str, list] = {}
    cur = None
    for line in text.splitlines():
        if line.strip().startswith("Summary"):
            break
        m = _SYM_RE.match(line)
        if m and not line.startswith(" "):
            if m.group(1) in ("File Type", "Dump of file"):
                continue
            cur = out.setdefault(m.group(1), [])
            continue
        m = _INS_RE.match(line)
        if m and cur is not None:
            cur.append([int(m.group(1), 16), bytes.fromhex(m.group(2)), m.group(3).strip()])
            continue
        m = _CONT_RE.match(line)
        if m and cur:
            cur[-1][1] += bytes.fromhex(m.group(1))
    return {k: [(o, bytes(b), t) for o, b, t in v] for k, v in out.items()}


def parse_sections(text: str) -> list[dict]:
    """dumpbin /headers of an object -> [{name, size, relocs, code}] per section header."""
    secs = []
    for block in re.split(r"\nSECTION HEADER #\w+\n", text)[1:]:
        lines = block.splitlines()
        name = lines[0].strip().rsplit(" name", 1)[0].strip()
        size = re.search(r"^\s*([0-9A-F]+) size of raw data", block, re.M)
        rel = re.search(r"^\s*([0-9A-F]+) number of relocations", block, re.M)
        secs.append({"name": name, "size": int(size.group(1), 16) if size else 0,
                     "relocs": int(rel.group(1), 16) if rel else 0,
                     "code": bool(re.search(r"^\s+Code\s*$", block, re.M))})
    return secs


def _tools():
    from .. import msvc
    return msvc, msvc.msvc_env()


CL_FLAGS = ["/nologo", "/c", "/O2", "/arch:IA32", "/GS-", "/Zl", "/W4", "/WX", "/TC"]


def compile_helpers(gen_dir: Path, obj_dir: Path) -> tuple[Path, Path]:
    """cl the generated x87_ops.c and ml port/rt/x87_hw.asm into obj_dir."""
    msvc, env = _tools()
    obj_dir.mkdir(parents=True, exist_ok=True)
    ops = obj_dir / "x87_ops.obj"
    hw = obj_dir / "x87_hw.obj"
    rc, out = msvc._run(["cl", *CL_FLAGS, f"/Fo{ops}", str(gen_dir / SOURCE)], env, gen_dir)
    if rc:
        raise RuntimeError(f"cl {SOURCE} failed:\n{out[-3000:]}")
    rc, out = msvc._run(["ml", "/nologo", "/c", "/coff", "/W3", "/WX", f"/Fo{hw}", str(HW_ASM)], env, obj_dir)
    if rc:
        raise RuntimeError(f"ml x87_hw.asm failed:\n{out[-3000:]}")
    return ops, hw


def dumpbin(obj: Path, *opts: str) -> str:
    msvc, env = _tools()
    rc, out = msvc._run(["dumpbin", *opts, str(obj)], env, obj.parent)
    if rc:
        raise RuntimeError(f"dumpbin {' '.join(opts)} {obj} failed:\n{out[-2000:]}")
    return out


def check_object(obj: Path, forms: list[X87Form] | None, hw: bool = False) -> dict:
    """Verify one helper object from its dumpbin /disasm and /headers.

    forms given (x87_ops.obj): the object's symbols are exactly the helpers and each one is
    exactly ``helper_bytes()``. hw (x87_hw.obj): every HW_FUNCS symbol is present. Both: all code
    is in .gp4x87, no code section carries a relocation, nothing is MMX/SSE, and every
    instruction is x87 or listed glue (helpers) / integer (base)."""
    dis = parse_disasm(dumpbin(obj, "/disasm"))
    secs = parse_sections(dumpbin(obj, "/headers"))
    errors: list[str] = []
    for s in secs:
        if s["code"] and s["size"] and s["name"] != SECTION:
            errors.append(f"code outside {SECTION}: section {s['name']} ({s['size']} bytes)")
        if s["code"] and s["relocs"]:
            errors.append(f"code section {s['name']} has {s['relocs']} relocations")
    n_insn = n_x87 = 0
    x87_ops: collections.Counter = collections.Counter()
    for sym, ins in dis.items():
        for _, code, text in ins:
            n_insn += 1
            if is_simd(text):
                errors.append(f"{sym}: SIMD instruction {text}")
            if is_x87(code):
                n_x87 += 1
                x87_ops[text.split()[0]] += 1
    if forms is not None:
        want = {f.symbol: f for f in forms}
        if set(dis) != set(want):
            errors.append(f"symbols differ: missing {sorted(set(want) - set(dis))[:8]}, "
                          f"unexpected {sorted(set(dis) - set(want))[:8]}")
        glue = set(GLUE_BYTES.values())
        for sym, f in want.items():
            ins = dis.get(sym)
            if ins is None:
                continue
            got = b"".join(c for _, c, _ in ins)
            if got != f.helper_bytes():
                errors.append(f"{f.name}: bytes {got.hex(' ')} != expected {f.helper_bytes().hex(' ')} ({f.asm})")
            for _, code, text in ins:
                if not is_x87(code) and code not in glue:
                    errors.append(f"{f.name}: unexpected instruction {text}")
            if sum(1 for _, c, _ in ins if is_x87(c)) != 1:
                errors.append(f"{f.name}: not exactly one x87 instruction")
    if hw:
        want_hw = {f"@{n}@{0 if '(void)' in p else 4}" for n, p, _ in HW_FUNCS}
        missing = want_hw - set(dis)
        if missing:
            errors.append(f"x87_hw: missing {sorted(missing)}")
    code_bytes = sum(s["size"] for s in secs if s["code"])
    return {"object": str(obj), "symbols": len(dis), "instructions": n_insn, "x87": n_x87,
            "x87_mnemonics": dict(sorted(x87_ops.items())), "code_bytes": code_bytes,
            "sections": sorted({s["name"] for s in secs if s["code"] and s["size"]}),
            "errors": errors, "ok": not errors}


def run_native_test(gen_dir: Path, obj_dir: Path, ops_obj: Path, hw_obj: Path) -> tuple[bool, str]:
    """Build tests/native/test_lift_x87.cpp against the helper objects and run it."""
    msvc, env = _tools()
    exe = obj_dir / "test_lift_x87.exe"
    rc, out = msvc._run(["cl", "/nologo", "/O2", "/arch:IA32", "/MT", "/EHsc", "/std:c++17", "/W3",
                         f"/I{gen_dir}", f"/Fe{exe}", f"/Fo{obj_dir}\\", str(NATIVE_TEST), str(ops_obj),
                         str(hw_obj)], env, obj_dir)
    if rc:
        return False, f"build failed:\n{out[-3000:]}"
    r = subprocess.run([str(exe)], capture_output=True, text=True, timeout=120)
    return r.returncode == 0 and "ALL PASS" in r.stdout, r.stdout + r.stderr


def check(out_dir: Path | None = None, mode: str = "gp4", native: bool = True, log=print) -> dict:
    """Generate, compile, verify both objects, run the native hand test; return the numbers."""
    gen_dir = Path(out_dir or build_dir() / "lift" / GEN_DIR_NAME).resolve()
    g = generate(gen_dir, mode, log=log)
    forms = g["forms"]
    obj_dir = gen_dir / OBJ_DIR_NAME
    ops, hw = compile_helpers(gen_dir, obj_dir)
    r_ops = check_object(ops, forms)
    r_hw = check_object(hw, None, hw=True)
    res = {"helpers": len(forms), "mode": mode, "x87_ops": r_ops, "x87_hw": r_hw,
           "explicit": [f.name for f in forms if f.explicit]}
    if mode == "gp4":
        st = g["stats"]
        total = g["meta"]["instructions"]
        covered = sum(s["count"] for s in st.values())
        res["coverage"] = {"instructions": total, "covered": covered, "forms": len(st),
                           "forms_with_helper": sum(1 for f in forms if f.name in st)}
        mism = {f.name: st[f.name]["capstone"] for f in forms
                if f.name in st and capstone_name(st[f.name]["capstone"]) != f.mnemonic}
        res["capstone_mnemonic_mismatches"] = mism
    log(f"  x87_ops.obj: {r_ops['symbols']} helpers, {r_ops['instructions']} instructions, {r_ops['x87']} x87, "
        f"{r_ops['code_bytes']} code bytes in {r_ops['sections']}: {'OK' if r_ops['ok'] else r_ops['errors'][:6]}")
    log(f"  x87_hw.obj:  {r_hw['symbols']} functions, {r_hw['instructions']} instructions, {r_hw['x87']} x87 "
        f"{r_hw['x87_mnemonics']}, in {r_hw['sections']}: {'OK' if r_hw['ok'] else r_hw['errors'][:6]}")
    if native:
        ok, out = run_native_test(gen_dir, obj_dir, ops, hw)
        res["native"] = {"ok": ok, "output": out.strip()}
        log("  native hand test: " + ("PASS" if ok else "FAIL") + "\n    " + out.strip().replace("\n", "\n    "))
    res["ok"] = r_ops["ok"] and r_hw["ok"] and res.get("native", {"ok": True})["ok"]
    return res


def source_hash(gen_dir: Path) -> str:
    """Content hash of the generated helper sources (for build.py's incremental rebuilds)."""
    h = hashlib.sha256()
    for n in (SOURCE, HEADER):
        h.update((gen_dir / n).read_bytes())
    h.update(HW_ASM.read_bytes())
    return h.hexdigest()[:16]


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(prog="python -m gp4re.lift.x87", description=__doc__.split("\n\n")[0])
    ap.add_argument("cmd", nargs="?", default="gen", choices=("gen", "check"))
    ap.add_argument("--all", action="store_true", help="every documented x87 form, not GP4.exe's set")
    ap.add_argument("--out", type=Path, default=None, help="output directory (default build/lift/gen)")
    ap.add_argument("--no-native", action="store_true", help="check: skip the native hand test")
    a = ap.parse_args(argv)
    mode = "all" if a.all else "gp4"
    if a.cmd == "gen":
        generate(a.out, mode)
        return 0
    res = check(a.out, mode, native=not a.no_native)
    if "coverage" in res:
        c = res["coverage"]
        print(f"  coverage: {c['covered']}/{c['instructions']} x87 instructions, "
              f"{c['forms_with_helper']}/{c['forms']} forms; capstone mnemonic mismatches "
              f"{res['capstone_mnemonic_mismatches'] or 'none'}")
    print(f"  {res['helpers']} helpers ({len(res['explicit'])} spelled with _emit: {', '.join(res['explicit'])}); "
          + ("ALL CHECKS PASS" if res["ok"] else "CHECK FAILED"))
    return 0 if res["ok"] else 1


if __name__ == "__main__":
    sys.exit(main())
