"""Lift catalog (``python -m gp4re.lift.catalog [--out build/lift/catalog.json]``).

Everything a whole-binary lifter has to know about GP4.exe before it emits a line of C, read
from the ledger (read-only) and the sha-checked exe. For every code entry the lift must cover -
game functions, excluded library/CRT/compiler code, all of R1-R6, never the non-standard stxt*
wrapper sections - it records extent, region, ledger state and track, and catalog-wide:

  (a) jump and call tables and their targets, including tables in .data the analyzer never
      resolved (0x601270, reached by ``jmp [eax*4+0x601270]`` in 0x4452f1) and R3's
      ``shl idx,2 / add reg,T / call [reg]`` handler tables (the frame loop's 0x531d74); the
      slot range comes from what bounds the index on every path into the dispatch
  (b) code addresses held in data sections (vtables, function-pointer and callback tables)
  (c) code addresses used as immediates, and the import/function/register they are handed to,
      including COM method calls on objects a system DLL created (IDirectInput8::EnumDevices)
  (d) every indirect call/jmp site, classified; ret-based dispatch
  (e) non-local control: esp saved to / loaded from memory, jmp_buf savers and restorers
      (_setjmp3/longjmp, _CallSETranslator's guard record) with their landings, SEH frames
      (fs:[0] writes, and frames linked by __EH_prolog) with their handlers, C++ EH FuncInfo
      (unwind funclets, catch handlers and their continuations), stack-discipline breaks (popal
      across the return slot, return-slot reads/writes/pops, ret or tail exit with a non-zero
      stack delta)
  (f) overlapping code: entries that start inside another instruction, bodies that share
      instructions, fall-through into another entry, direct branches into instructions
  (g) the instruction-form census: a form is mnemonic + prefixes + operand kinds and sizes
      (r8/r16/r32, m8..m128, imm8/16/32, st, mm, xmm, sreg); per region, with the smallest set
      of forms covering 99% / 100% of R1 and of the whole binary
  (h) MMX/SSE/3DNow sites  (i) x87/SSE control-word writes  (j) writes into .text
  (k) per-function flags summary: status flags read before the function sets them (input) and
      flags a caller reads after the call returns (output), solved interprocedurally

Function bodies are the analyzer's own recursive descent (gp4re.analyze.Analyzer.explore)
seeded with the ledger's starts, so the catalog sees exactly the instructions behind the
ledger's extents; capstone in detail mode supplies operands, prefixes and EFLAGS effects.
The output holds addresses and derived facts only (no code bytes); it lives under build/,
which is git-ignored.
"""
from __future__ import annotations

import argparse
import bisect
import collections
import datetime as _dt
import gc
import hashlib
import json
import os
import sqlite3
import struct
import sys
import time
from pathlib import Path

from capstone import CS_ARCH_X86, CS_MODE_32, Cs
from capstone import x86_const as X

from ..analyze import COND_EXTRA, NORETURN_IMPORTS, REG32, Analyzer
from ..binary import Binary
from ..paths import build_dir, db_path, find_exe

VERSION = 1
# Ledger rows that are not code: triaged padding/junk/mid-instruction rows ("data") and the
# analyzer's own false starts ("analysis"). Everything else is a lift entry.
NON_CODE_KINDS = ("data", "analysis")


def hx(a: int | None) -> str | None:
    return None if a is None else f"0x{a:08x}"


def _s32(v: int) -> int:
    return v - (1 << 32) if v & 0x80000000 else v


# --------------------------------------------------------------------------- EFLAGS model
CF, PF, AF, ZF, SF, OF, DF = 1, 2, 4, 8, 16, 32, 64
STATUS = CF | PF | AF | ZF | SF | OF
ALL_FLAGS = STATUS | DF
_FLAG_NAMES = (("cf", CF), ("pf", PF), ("af", AF), ("zf", ZF), ("sf", SF), ("of", OF), ("df", DF))


def flag_names(mask: int) -> str:
    return ",".join(n for n, m in _FLAG_NAMES if mask & m)


_EF_BITS = []
for _n, _m in (("CF", CF), ("PF", PF), ("AF", AF), ("ZF", ZF), ("SF", SF), ("OF", OF), ("DF", DF)):
    for _k in ("TEST", "MODIFY", "RESET", "SET", "UNDEFINED"):
        _c = getattr(X, f"X86_EFLAGS_{_k}_{_n}", None)
        if _c:
            _EF_BITS.append((_c, _k, _m))
# capstone keeps x87 status-word effects in the same union as EFLAGS, so x87 instructions are
# modelled by hand: only the fcomi family writes EFLAGS and only fcmovcc reads them.
_FCOMI = {"fcomi", "fcompi", "fucomi", "fucompi", "fcomip", "fucomip"}
_FCMOV = {"fcmovb": CF, "fcmovnb": CF, "fcmovae": CF, "fcmove": ZF, "fcmovne": ZF, "fcmovbe": CF | ZF,
          "fcmovnbe": CF | ZF, "fcmova": CF | ZF, "fcmovu": PF, "fcmovnu": PF}
_SHIFTS = {"shl", "sal", "shr", "sar", "rol", "ror", "rcl", "rcr", "shld", "shrd"}
# Win32 calls that take a code address (directly or inside a structure): the lifted program
# hands them a host thunk, so every code address that reaches one is a callback entry
CALLBACK_APIS = {"RegisterClassA", "RegisterClassExA", "RegisterClassW", "RegisterClassExW", "SetWindowLongA",
                 "SetWindowLongW", "CallWindowProcA", "CreateDialogParamA", "DialogBoxParamA",
                 "CreateDialogIndirectParamA", "DialogBoxIndirectParamA", "SetTimer", "timeSetEvent",
                 "CreateThread", "SetWindowsHookExA", "EnumWindows", "EnumChildWindows", "EnumFontFamiliesA",
                 "EnumFontFamiliesExA", "EnumFontsA", "SetUnhandledExceptionFilter", "EnumSystemLocalesA",
                 "SetConsoleCtrlHandler", "RtlUnwind", "#2", "#1"}
# instructions that compiled or hand-written GP4 code does not use: one in a body is a sign that
# data was decoded as code (a false start)
DATA_LIKE = {"in", "out", "insb", "insd", "insw", "outsb", "outsd", "outsw", "arpl", "bound", "les", "lds",
             "hlt", "into", "aam", "aad", "salc", "cli", "sti", "iretd", "retf", "lcall", "ljmp", "sldt", "str",
             "lar", "lsl", "fbstp", "fbld", "das", "daa", "aaa", "aas", "icebp", "int1"}
_COPIES = {"pushfd", "pushf", "pushfw", "lahf"}     # read every flag only to store them
# instructions that write general registers capstone does not list as operands
_IMPLICIT_WRITES = {"popal", "popad", "popa", "cdq", "cwd", "cwde", "cbw", "mul", "div", "idiv", "cpuid",
                    "rdtsc", "xlatb", "lahf", "in", "loop", "loope", "loopne", "enter", "leave", "cmpxchg",
                    "lodsb", "lodsw", "lodsd", "stosb", "stosw", "stosd", "movsb", "movsw", "movsd",
                    "cmpsb", "cmpsw", "cmpsd", "scasb", "scasw", "scasd", "xchg"}
_X87_STORES = {"fst", "fstp", "fist", "fistp", "fisttp", "fbstp", "fnstcw", "fstcw", "fnstsw", "fstsw",
               "fnstenv", "fstenv", "fnsave", "fsave", "fxsave"}
# flag reads capstone 5.0.7 leaves out (checked one by one against the SDM; see
# tests/test_lift_catalog.py): rotate-through-carry, cmc, the BCD adjusts, salc, into, and DF
# for the string compares/scans and ins (movs/stos/lods/outs are right). Keyed on the base
# mnemonic, so "repne scasb" is covered; never applied to an instruction with xmm operands
# (SSE2's cmpsd/movsd share the string mnemonics).
_USE_FIX = {"rcl": CF, "rcr": CF, "cmc": CF, "daa": AF | CF, "das": AF | CF, "aaa": AF, "aas": AF,
            "salc": CF, "into": OF, "cmpsb": DF, "cmpsw": DF, "cmpsd": DF, "scasb": DF, "scasw": DF,
            "scasd": DF, "insb": DF, "insw": DF, "insd": DF}
_EF_CACHE: dict[tuple, tuple[int, int, int]] = {}


def _flag_effects(mn: str, ef: int, fpu: bool) -> tuple[int, int, int]:
    """(use, def, undefined) EFLAGS masks of one instruction (before operand-dependent fixes)."""
    key = (mn, ef, fpu)
    hit = _EF_CACHE.get(key)
    if hit is not None:
        return hit
    use = d = u = 0
    if fpu:
        if mn in _FCOMI:
            d = STATUS
        else:
            use = _FCMOV.get(mn, 0)
    elif mn in ("pushfd", "pushf", "pushfw"):
        use = ALL_FLAGS
    elif mn in ("popfd", "popf", "popfw"):
        d = ALL_FLAGS
    elif mn == "lahf":
        use = SF | ZF | AF | PF | CF
    else:
        for bit, kind, m in _EF_BITS:
            if ef & bit:
                if kind == "TEST":
                    use |= m
                else:
                    d |= m
                    if kind == "UNDEFINED":
                        u |= m
    _EF_CACHE[key] = (use, d, u)
    return use, d, u


def consumes_flags(mn: str) -> bool:
    """A conditional consumer: its result depends on the flag values (pushfd/lahf only copy)."""
    return ((mn.startswith("j") and mn != "jmp" and mn not in ("jecxz", "jcxz")) or mn.startswith("set")
            or mn.startswith("cmov") or mn.startswith("fcmov") or mn in ("adc", "sbb", "rcl", "rcr", "cmc",
            "loope", "loopne", "into", "salc", "aaa", "aas", "daa", "das"))


# --------------------------------------------------------------------------- decoded instructions
G_CALL, G_JUMP, G_RET, G_FPU, G_MMX, G_SSE, G_3DNOW = 1, 2, 4, 8, 16, 32, 64
_GROUPS = {X.X86_GRP_CALL: G_CALL, X.X86_GRP_JUMP: G_JUMP, X.X86_GRP_RET: G_RET, X.X86_GRP_FPU: G_FPU,
           X.X86_GRP_MMX: G_MMX, X.X86_GRP_3DNOW: G_3DNOW}
for _g in ("X86_GRP_SSE1", "X86_GRP_SSE2", "X86_GRP_SSE3", "X86_GRP_SSSE3", "X86_GRP_SSE41",
           "X86_GRP_SSE42", "X86_GRP_SSE4A"):
    _GROUPS[getattr(X, _g)] = G_SSE
_SEGS = {0x26: "es", 0x2E: "cs", 0x36: "ss", 0x3E: "ds", 0x64: "fs", 0x65: "gs"}
_R32 = {"eax", "ebx", "ecx", "edx", "esi", "edi", "ebp", "esp"}
_R16 = {"ax", "bx", "cx", "dx", "si", "di", "bp", "sp"}
_R8 = {"al", "ah", "bl", "bh", "cl", "ch", "dl", "dh"}
_SREG = {"cs", "ds", "es", "fs", "gs", "ss"}


def _reg_kind(name: str) -> str:
    if name in _R32:
        return "r32"
    if name in _R16:
        return "r16"
    if name in _R8:
        return "r8"
    if name.startswith("st"):
        return "st"
    if name.startswith("xmm"):
        return "xmm"
    if name.startswith("mm"):
        return "mm"
    if name in _SREG:
        return "sreg"
    if name.startswith("cr") or name.startswith("dr"):
        return name[:2]
    return name


class Ins:
    """One decoded instruction. Operands are tuples:
    ("r", size, access, name) | ("i", size, access, value) |
    ("m", size, access, segment, base, index, scale, disp) - names are capstone register
    names or None, values and disp are unsigned 32-bit, access is capstone's 1=read 2=write."""
    __slots__ = ("va", "size", "mn", "text", "pfx", "ops", "grp", "use", "mdef", "ydef", "undef", "form", "lform")

    def target(self) -> int | None:
        """Direct branch/call target, or None."""
        if self.ops and self.ops[0][0] == "i" and (self.grp & (G_CALL | G_JUMP) or self.mn in COND_EXTRA):
            return self.ops[0][3]
        return None

    def writes_reg(self, reg: str) -> bool:
        return any(o[0] == "r" and o[2] & 2 and REG32.get(o[3]) == REG32.get(reg, reg) for o in self.ops)

    def __getstate__(self):                 # compact pickling for the decode workers
        return tuple(getattr(self, k) for k in Ins.__slots__)

    def __setstate__(self, st):
        for k, v in zip(Ins.__slots__, st):
            setattr(self, k, v)


def make_ins(i) -> Ins:
    x = Ins()
    x.va, x.size, x.mn = i.address, i.size, i.mnemonic
    x.text = f"{i.mnemonic} {i.op_str}".strip()
    x.pfx = tuple(i.prefix)
    grp = 0
    for g in i.groups:
        grp |= _GROUPS.get(g, 0)
    x.grp = grp
    ops = []
    for o in i.operands:
        if o.type == X.X86_OP_REG:
            ops.append(("r", o.size, o.access, i.reg_name(o.reg)))
        elif o.type == X.X86_OP_IMM:
            ops.append(("i", o.size, o.access, o.imm & 0xFFFFFFFF))
        elif o.type == X.X86_OP_MEM:
            m = o.mem
            ops.append(("m", o.size, o.access, i.reg_name(m.segment) if m.segment else None,
                        i.reg_name(m.base) if m.base else None, i.reg_name(m.index) if m.index else None,
                        m.scale, m.disp & 0xFFFFFFFF))
    if x.mn.startswith("f") or grp & G_FPU:
        # x87 memory operands: capstone's access bits are unreliable here
        acc = 2 if x.mn in _X87_STORES else 1
        ops = [o[:2] + (acc,) + o[3:] if o[0] == "m" else o for o in ops]
    x.ops = tuple(ops)
    mn = x.mn
    use, d, u = _flag_effects(mn, i.eflags, mn.startswith("f") or bool(grp & G_FPU))
    base = mn.split()[-1]               # capstone folds rep/repe/repne into the mnemonic
    if any(o[0] == "r" and o[3].startswith("xmm") for o in ops):
        # capstone 5.0.7 gives SSE movss/movsd a DF read and the SSE compares (cmpeqsd,
        # cmpltss, ...) the EFLAGS writes of the string cmpsd; neither touches EFLAGS
        if base in ("movss", "movsd"):
            use &= ~DF
        if base.startswith("cmp"):
            d = u = 0
    else:
        use |= _USE_FIX.get(base, 0)
    if mn == "test" and not d:          # capstone 5.0.7: test r/m, reg (84/85) has no EFLAGS
        d, u = STATUS, AF
    mdef = d
    if mn in _SHIFTS and ops:
        cnt = ops[-1]
        if cnt[0] == "r":            # count in cl: a zero count leaves every flag alone
            mdef = 0
        elif cnt[0] == "i" and (cnt[3] & 0x1F) == 0:
            use = d = mdef = u = 0
    x.use, x.mdef, x.ydef, x.undef = use, mdef, d, u
    # instruction form: mnemonic + prefixes + operand kinds/sizes
    toks = []
    p0 = x.pfx[0]
    if p0 == 0xF0 and not mn.startswith("lock"):
        toks.append("lock")
    elif p0 in (0xF2, 0xF3) and not mn.startswith("rep"):
        toks.append("rep" if p0 == 0xF3 else "repne")
    if x.pfx[1]:
        toks.append(_SEGS.get(x.pfx[1], hex(x.pfx[1])))
    if x.pfx[2] == 0x66:
        toks.append("o16")
    if x.pfx[3] == 0x67:
        toks.append("a16")
    kinds = []
    for o in ops:
        if o[0] == "r":
            kinds.append(_reg_kind(o[3]))
        elif o[0] == "i":
            kinds.append(f"imm{o[1] * 8}")
        else:
            kinds.append(f"m{o[1] * 8}" if o[1] else "m")
    x.form = mn + ("{" + ",".join(toks) + "}" if toks else "") + (" " + ",".join(kinds) if kinds else "")
    # the plan's earlier census key (build/research/recomp/forms.py): mnemonic, r/i/m kinds, sizes
    x.lform = mn + "|" + "".join(o[0] for o in ops) + "|" + ",".join(str(o[1]) for o in ops)
    return x


_W: tuple | None = None


def _worker_init(text: bytes, t0: int) -> None:
    global _W
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    md.detail = True
    _W = (md, text, t0)


def _worker_decode(runs: list[tuple[int, int]]) -> list[Ins]:
    md, text, t0 = _W
    out = []
    for a, e in runs:
        out.extend(make_ins(i) for i in md.disasm(text[a - t0:e - t0], a))
    return out


def _decode_runs(text: bytes, t0: int, runs: list[tuple[int, int]], jobs: int) -> list[Ins]:
    """Linear-decode each (start, end) run of .text with capstone detail on."""
    main = sys.modules.get("__main__")
    if jobs <= 1 or not getattr(main, "__file__", None):
        # spawned workers re-import __main__; a script read from stdin or a REPL cannot be
        # re-imported (the pool would hang), so decode in this process instead
        _worker_init(text, t0)
        return _worker_decode(runs)
    import concurrent.futures as cf
    import multiprocessing as mp
    n = max(1, len(runs) // (jobs * 4))
    chunks = [runs[k:k + n] for k in range(0, len(runs), n)]
    out: list[Ins] = []
    with cf.ProcessPoolExecutor(jobs, mp_context=mp.get_context("spawn"), initializer=_worker_init,
                                initargs=(text, t0)) as ex:
        for part in ex.map(_worker_decode, chunks):
            out.extend(part)
    return out


class _NoAddTables(Analyzer):
    """The analyzer without its ``add reg,T; jmp [reg]`` switch support, as the ledger's first
    analysis ran (used only to explain size differences)."""

    def _add_table(self, f, jmp, reg):
        return []


class Flow:
    """Instruction-level CFG of one function. ``succ[k]`` are intra-function successors (indices
    into ``vas``); ``exits[k]`` are (kind, target) leaving the body: ret, tail (jmp/jcc to another
    entry), fall (falls through into another entry), import (jmp [IAT]), indirect (unresolved
    jmp), noreturn (call that never returns), stop (hlt/int3/ud2). ``calls[k]`` describes a call:
    ("fn", [entries]) | ("imp", name) | ("ind", None)."""
    __slots__ = ("start", "vas", "idx", "succ", "exits", "calls", "entry")


# --------------------------------------------------------------------------- the catalog
class Catalog:
    def __init__(self, b: Binary, con: sqlite3.Connection, log=print, jobs: int = 0):
        self.b, self.con, self.log = b, con, log
        self.jobs = jobs or min(8, os.cpu_count() or 1)
        text = b.section(".text")
        self.t0, self.t1 = text.va, text.va + text.vsize
        self.data_secs = b.data_sections()
        self.oos = [s for s in b.sections if not s.in_scope]
        self.notes: dict[int, set[str]] = collections.defaultdict(set)
        self.hard: list[dict] = []
        self.nonlocal_cont: set[int] = set()      # C++ catch continuations (filled by _seh)
        self.extended: list[dict] = []            # bodies grown through table targets
        self._ext_tried: set[tuple[int, int]] = set()
        self.byte_table_sites: set[int] = set()   # byte-table loads of two-level switches
        self.md = Cs(CS_ARCH_X86, CS_MODE_32)
        self.md.detail = True

    # ------------------------------------------------------------------ helpers
    def in_text(self, va: int) -> bool:
        return self.t0 <= va < self.t1

    def in_data(self, va: int) -> bool:
        return any(s.va <= va < s.end for s in self.data_secs)

    def in_image(self, va: int) -> bool:
        return self.in_text(va) or self.in_data(va)

    def section_name(self, va: int) -> str | None:
        s = self.b.section_of(va)
        return s.name if s else None

    def region_of(self, va: int) -> str | None:
        k = bisect.bisect_right(self._rstarts, va) - 1
        if k >= 0 and va < self.regions[k][1]:
            return self.regions[k][2]
        return None

    def short_region(self, va: int) -> str:
        r = self.region_of(va)
        return r.split("-")[0] if r else "?"

    def name(self, a: int) -> str:
        return self.names.get(a) or f"FUN_{a:08x}"

    def covering(self, t: int) -> Ins | None:
        """A decoded instruction that contains t strictly inside it (overlapping decode)."""
        for back in range(1, 16):
            i = self.D.get(t - back)
            if i is not None and t < i.va + i.size:
                return i
        return None

    def code_class(self, t: int) -> str:
        if t in self.entry_set:
            return "entry"
        if t in self.D:
            return "internal"
        if not self.in_text(t):
            return "outside"
        if self.covering(t):
            return "mid-insn"
        return "unexplored"

    def hard_case(self, cat: str, addr: int | None, detail: str, **extra) -> None:
        self.hard.append({"category": cat, "addr": hx(addr), "detail": detail, **extra})

    # ------------------------------------------------------------------ load
    def load(self) -> None:
        con = self.con
        con.row_factory = sqlite3.Row
        meta = {r["key"]: json.loads(r["value"]) for r in con.execute("SELECT key, value FROM meta")}
        sha = hashlib.sha256(self.b.data).hexdigest()
        if meta.get("binary", {}).get("sha256") not in (None, sha):
            raise SystemExit("the ledger was analysed from a different GP4.exe; run gp4re analyze first")
        self.sha = sha
        self.analyzed_at = meta.get("analyzed_at")
        self.noreturn_db = set(meta.get("analysis_stats", {}).get("noreturn", []))
        self.rows = {r["addr"]: dict(r) for r in con.execute(
            "SELECT f.addr, f.end_addr, f.size, f.n_insn, f.kind, f.kind_evidence, f.region, f.style, "
            "f.source, f.flags_in, f.ret_pop, l.state, l.track, l.why "
            "FROM functions f LEFT JOIN ledger l USING(addr)")}
        self.entries = sorted(a for a, r in self.rows.items() if r["kind"] not in NON_CODE_KINDS)
        self.entry_set = set(self.entries)
        self.noncode = sorted(a for a in self.rows if a not in self.entry_set)
        self.regions = [(r["start"], r["end_addr"], r["label"]) for r in
                        con.execute("SELECT start, end_addr, label FROM regions ORDER BY start")]
        self._rstarts = [r[0] for r in self.regions]
        self.names = {r["addr"]: r["name"] for r in con.execute("SELECT addr, name FROM names")}
        self.db_jtables = {(r["addr"], r["table_addr"]): r["n"] for r in
                           con.execute("SELECT addr, table_addr, n FROM jtables")}
        self.log(f"  ledger: {len(self.rows)} rows, {len(self.entries)} code entries, "
                 f"{len(self.noncode)} non-code rows")

    # ------------------------------------------------------------------ bodies
    def explore(self) -> None:
        """Re-run the analyzer's descent from every code entry. Only code entries are stops: a
        row the triage re-labelled as data ("fragment: interior of FUN_x", junk, padding) no
        longer cuts the body that flows into it, so its instructions are lifted as part of that
        body (the ledger's own extents still stop there, hence some size differences). Every
        non-code row that ends up inside a body is reported with the absorbing entry."""
        a = Analyzer(self.b, log=lambda *x: None)
        a.starts = set(self.entry_set)
        a.noreturn = set(self.noreturn_db)
        self.an = a
        self.bodies = {s: a.explore(s, self.rows[s]["source"] or "") for s in self.entries}
        mism = [s for s in self.entries if self.bodies[s].size != self.rows[s]["size"]]
        self.size_mismatch = mism
        self.size_causes = self._size_causes(mism)
        if mism:
            self.log(f"  note: {len(mism)} entries explore to a size different from the ledger's: "
                     + ", ".join(f"{k} {len(v)}" for k, v in self.size_causes.items()))

    def _size_causes(self, mism: list[int]) -> dict[str, list[int]]:
        """Why an explored body differs from the ledger's functions.size, by re-exploring it
        the way the ledger's extent was made:
          non-code-stops        every ledger row a stop (data/analysis rows too): a row the
                                triage re-labelled as data no longer cuts the body here
          add-reg-switch-cases  without the analyzer's ``add reg,T; jmp [reg]`` tables: the
                                extent predates that support (tools/fix_switches.py merged the
                                case bodies' edges into the parent but kept its extent)
          starts-added-later    without one (or all) of the entries the body now stops at,
                                optionally also without add-reg tables: a start registered
                                after the extent was computed cuts the body (tools/add_starts.py)
          other                 none of these reproduces the ledger's size"""
        if not mism:
            return {}

        def mk(cls, starts):
            x = cls(self.b, log=lambda *_: None)
            x.starts = set(starts)
            x.noreturn = set(self.noreturn_db)
            return x

        rows_all = mk(Analyzer, self.rows)
        no_add = mk(_NoAddTables, self.entry_set)
        out: dict[str, list[int]] = collections.defaultdict(list)
        for s in mism:
            led, src = self.rows[s]["size"], self.rows[s]["source"] or ""
            if rows_all.explore(s, src).size == led:
                out["non-code-stops"].append(s)
                continue
            if no_add.explore(s, src).size == led:
                out["add-reg-switch-cases"].append(s)
                continue
            cause = "other"
            end = self.rows[s]["end_addr"] or s
            for cls, tag in ((Analyzer, ""), (_NoAddTables, "+add-reg-switch-cases")):
                tails = sorted(mk(cls, self.entry_set).explore(s, src).tails & self.entry_set)
                trials = [{t} for t in tails] + ([set(tails)] if len(tails) > 1 else [])
                inside: set[int] = set()        # every stop inside the ledger's extent, repeatedly
                for _ in range(8):
                    more = {t for t in mk(cls, self.entry_set - inside).explore(s, src).tails
                            if s < t < end and t in self.entry_set} - inside
                    if not more:
                        break
                    inside |= more
                if inside:
                    trials.append(inside)
                for drop in trials:
                    if mk(cls, self.entry_set - drop).explore(s, src).size == led:
                        cause = "starts-added-later" + tag
                        break
                if cause != "other":
                    break
            out[cause].append(s)
        return dict(out)

    def decode(self) -> None:
        """Detail-decode every instruction of every body once. The work runs in worker processes:
        capstone's detail decoding slows down 2-3x in a process that already holds the explored
        bodies (measured: 0.29 s -> 0.8 s per 22k instructions), and the runs are independent."""
        sizes: dict[int, int] = {}
        for f in self.bodies.values():
            for va, i in f.insns.items():
                sizes[va] = i.size
        runs: list[tuple[int, int]] = []
        for va in sorted(sizes):
            if runs and runs[-1][1] == va:
                runs[-1] = (runs[-1][0], va + sizes[va])
            else:
                runs.append((va, va + sizes[va]))
        D: dict[int, Ins] = {}
        for i in _decode_runs(self.b.read(self.t0, self.t1 - self.t0), self.t0, runs, self.jobs):
            if i.va in sizes:
                D[i.va] = i
        for va in sizes.keys() - D.keys():          # should not happen: decode it alone
            for i in self.md.disasm(self.b.read(va, 16), va, 1):
                D[va] = make_ins(i)
        self.D = D
        # owners, per-function address order and index
        self.owner: dict[int, int] = {}
        self.shared: dict[int, set[int]] = collections.defaultdict(set)
        self.vas: dict[int, list[int]] = {}
        for s in self.entries:
            vas = sorted(self.bodies[s].insns)
            self.vas[s] = vas
            for va in vas:
                o = self.owner.setdefault(va, s)
                if o != s:
                    self.shared[va].update((o, s))
        self.log(f"  decoded {len(D)} unique instructions")

    # ------------------------------------------------------------------ (a) jump tables
    def jump_tables(self) -> None:
        """Every table dispatch: ``jmp/call [idx*4+T]``, ``jmp reg`` after ``mov reg,[idx*4+T]``,
        and the scaled-register forms of the hand-written R3 code, ``shl idx,2 / add reg,T /
        call|jmp [reg]`` (``imul idx,idx,k`` for a table of k-byte records, ``lea reg,[idx*4+T]``,
        ``shl reg,2 / call [reg+T]``), with T in .text or a data section. The slot range comes
        from what bounds the index on every path into the dispatch (_index_range): ``cmp idx,N``
        with ja/jae/jb/jbe, ``and idx,mask``, a clamp ``mov idx,N``, ``sub idx,K; jb`` (index
        -K..-1, CRT memcpy's ByteCopyUp), a byte table of a two-level switch. A table whose
        range cannot be found and whose first slot is not code is recorded with n=0 and stays
        an unresolved dispatch (a hard case), never a resolved table."""
        self.tables: list[dict] = []
        self.jt_site: dict[int, list[int]] = {}
        self.ct_site: dict[int, list[int]] = {}
        self.table_addrs: set[int] = set()
        self.table_slots: list[tuple[int, int, int]] = []     # (first slot, end, stride)
        self._pred_cache: dict[int, dict] = {}                 # bodies may have grown since
        self.table_unresolved: dict[int, dict] = {}            # dispatch site -> record with n=0
        seen = set()
        for s in self.entries:
            f = self.bodies[s]
            explored = dict(f.jtables)
            vas = self.vas[s]
            for k, va in enumerate(vas):
                ins = self.D[va]
                if ins.mn not in ("jmp", "call") or not ins.ops or ins.ops[0][0] == "i":
                    continue
                t = self._table_of(vas, k, ins)
                if not t or (va, t[0]) in seen:
                    continue
                seen.add((va, t[0]))
                disp, idx, kidx, stride, how = t
                # the index's range on every path into the dispatch wins; the analyzer's count
                # (which reads on through adjacent tables when it finds no bound) comes next
                lo, hi, bound = self._table_range(s, vas, kidx, idx, disp, stride)
                if bound == "heuristic" and disp in explored and ins.mn == "jmp" and stride == 4:
                    lo, hi, bound = 0, explored[disp], "analyzer"
                table = disp + stride * lo
                n = hi - lo
                targets = [self.b.u32(table + stride * j) for j in range(n)]
                cls = [self.code_class(x) for x in targets]
                classes = collections.Counter(cls)
                rec = {"site": hx(va), "func": hx(s), "region": self.short_region(va), "kind": ins.mn,
                       "form": how, "table": hx(table), "section": self.section_name(table), "n": n,
                       "stride": stride, "index": idx, "index_range": [lo, hi], "bound": bound,
                       "in_ledger": (s, table) in self.db_jtables or (s, disp) in self.db_jtables,
                       "target_classes": dict(classes), "targets": [hx(x) for x in targets],
                       "non_code_slots": [j for j, c in enumerate(cls) if c in ("outside", "unexplored", "mid-insn")]}
                if lo:
                    rec["disp"] = hx(disp)
                self.tables.append(rec)
                if not n:
                    self.table_unresolved[va] = rec  # no successors, an indirect exit, a hard case
                    continue
                self.table_addrs.add(table)
                self.table_slots.append((table, table + stride * n, stride))
                (self.jt_site if ins.mn == "jmp" else self.ct_site)[va] = targets
                if not self.in_text(table):
                    self.notes[s].add("data-table")
        mine = set()
        for r in self.tables:
            mine.add(int(r["table"], 16))
            if "disp" in r:
                mine.add(int(r["disp"], 16))
        self.ledger_tables_missed = sorted({(a, t) for a, t in self.db_jtables if t not in mine})

    def _table_of(self, vas: list[int], k: int, ins: Ins):
        """(T, index register, position, stride, form) of a table dispatch at vas[k], or None.
        The index register holds the slot number just before vas[position]."""
        op = ins.ops[0]
        D = self.D
        if op[0] == "m":
            base, index, scale, disp = op[4], op[5], op[6], op[7]
            if index and scale == 4 and base is None and self.in_image(disp):
                return disp, index, k, 4, "indexed"
            if base and not index and base != "esp":
                return self._scaled_base(vas, k, base, disp, ins.mn)
            return None
        if op[0] == "r":
            reg = op[3]
            for j in range(k - 1, max(-1, k - 6), -1):
                p = D[vas[j]]
                if vas[j] + p.size != vas[j + 1] or p.grp & (G_CALL | G_JUMP | G_RET):
                    break
                if p.writes_reg(reg):
                    if p.mn == "mov" and len(p.ops) == 2 and p.ops[1][0] == "m":
                        m = p.ops[1]
                        if m[5] and m[6] == 4 and m[4] is None and self.in_image(m[7]):
                            return m[7], m[5], j, 4, "via-reg"
                    return None
        return None

    def _scaled_base(self, vas: list[int], k: int, reg: str, disp: int, mn: str):
        """``[reg+disp]`` where straight-line code just before formed reg = idx*stride + T:
        ``shl reg,2 / add reg,T`` (R3's form, e.g. the frame-loop dispatcher's ``call cs:[eax]``
        at 0x531fbc over the 139-slot table 0x531d74), ``imul reg,reg,k / add reg,T``,
        ``lea reg,[idx*4+T]``, or ``shl reg,2`` with T as the displacement. A ``jmp`` with only
        ``add reg,T`` (T in .text) is kept as before: the analyzer's legacy switch form."""
        D = self.D
        table = None
        for j in range(k - 1, max(-1, k - 8), -1):
            p = D[vas[j]]
            if vas[j] + p.size != vas[j + 1] or p.grp & (G_CALL | G_JUMP | G_RET) or p.mn.startswith("j"):
                break
            if not p.writes_reg(reg):
                continue
            ops = p.ops
            dst = len(ops) >= 2 and ops[0][0] == "r" and ops[0][3] == reg
            if not dst or reg not in _R32:
                break
            if table is None:
                if p.mn == "add" and len(ops) == 2 and ops[1][0] == "i" and self.in_image((ops[1][3] + disp) & 0xFFFFFFFF):
                    table = (ops[1][3] + disp) & 0xFFFFFFFF
                    continue
                if (p.mn == "lea" and ops[1][0] == "m" and ops[1][4] is None and ops[1][5] and ops[1][6] == 4
                        and self.in_image((ops[1][7] + disp) & 0xFFFFFFFF)):
                    return (ops[1][7] + disp) & 0xFFFFFFFF, ops[1][5], j, 4, "lea-reg"
                if p.mn == "shl" and ops[1][0] == "i" and ops[1][3] == 2 and disp and self.in_image(disp):
                    return disp, reg, j, 4, "shl-disp"
                break
            if p.mn == "shl" and ops[1][0] == "i" and ops[1][3] == 2:
                return table, reg, j, 4, "add-reg"
            if p.mn == "imul" and ops[-1][0] == "i" and 4 <= ops[-1][3] <= 64 and \
                    (len(ops) == 2 or (ops[1][0] == "r" and ops[1][3] == reg)):
                return table, reg, j, ops[-1][3], "add-reg"
            if p.mn == "lea" and ops[1][0] == "m" and ops[1][4] is None and ops[1][5] and ops[1][6] == 4 and not ops[1][7]:
                return table, ops[1][5], j, 4, "add-reg"
            break
        if table is not None and mn == "jmp" and self.in_text(table) and D[vas[k - 1]].mn == "add":
            return table, None, None, 4, "add-reg"
        return None

    def _table_range(self, s: int, vas: list[int], kidx: int | None, idx: str | None, table: int,
                     stride: int) -> tuple[int, int, str]:
        """[lo, hi) of the slot index: from _index_range on the CFG, then from the straight-line
        ``_index_bound``, else by reading slots while they hold code addresses."""
        if idx is not None and kidx is not None:
            r = self._index_range(s, vas[kidx], idx)
            if r is not None and r[0] < r[1] and r[1] - r[0] <= 4096 and r[0] >= -64:
                return r[0], r[1], "cfg"           # bounded on every path into the dispatch
            bound, how = self._index_bound(vas, kidx, idx)
            if bound is not None and 0 < bound <= 4096:
                return 0, bound, how
        n = 0
        while n < 1024:
            a = table + stride * n
            if n and (a in self.D or a in self.table_addrs):
                break
            v = self.b.u32(a)
            if self.code_class(v) not in ("entry", "internal"):
                break
            n += 1
        return 0, n, "heuristic"

    # unsigned conditions after ``cmp idx, N``: (taken?, condition) -> range of idx on that edge
    _JCC_RANGE = {("ja", False): lambda n: (0, n + 1), ("jbe", True): lambda n: (0, n + 1),
                  ("jae", False): lambda n: (0, n), ("jb", True): lambda n: (0, n),
                  ("je", True): lambda n: (n, n + 1), ("jne", False): lambda n: (n, n + 1)}

    def _preds(self, s: int) -> dict[int, list[tuple[int | None, bool]]]:
        """Predecessors (site, taken?) of every instruction of s, from fall-through and direct
        branches; targets of the analyzer's jump tables get an unknown predecessor (None)."""
        P = self._pred_cache.get(s)
        if P is not None:
            return P
        D, vas = self.D, self.vas[s]
        body = self.bodies[s].insns
        P = collections.defaultdict(list)
        for va in vas:
            i = D[va]
            mn, nxt, t = i.mn, va + i.size, i.target()
            if i.grp & G_RET or mn in ("ret", "retf", "iretd", "hlt", "int3", "ud2"):
                continue
            if mn == "jmp":
                if t is not None and t in body:
                    P[t].append((va, True))
                continue
            if t is not None and t in body:
                P[t].append((va, True))
            if nxt in body:
                P[nxt].append((va, False))
        for table, n in self.bodies[s].jtables:
            for j in range(n):
                P[self.b.u32(table + 4 * j)].append((None, True))
        self._pred_cache[s] = P
        return P

    def _index_range(self, s: int, va: int, reg: str, memo: dict | None = None, depth: int = 0):
        """[lo, hi) of reg just before va, joined over every path into va, or None. A path is
        bounded by a ``cmp reg,N`` feeding an unsigned jcc on that edge, ``and reg,mask``,
        ``mov reg,imm``, ``sub reg,K; jb`` (taken: -K..-1), a zero-extension or copy from
        another register (followed), or a byte load ``movzx reg, byte [r+B]`` (1 + the largest
        byte of B over r's range: a two-level switch). Calls, loops and anything else that
        writes reg leave it unbounded."""
        if memo is None:
            memo = {}
        key = (va, reg)
        if key in memo:
            return memo[key]
        memo[key] = None                       # a loop back to here is unbounded
        if depth > 48 or va == s:              # the entry: the caller's value
            return None
        preds = self._preds(s).get(va)
        if not preds:
            return None
        lo = hi = None
        for p, taken in preds:
            r = None if p is None else self._edge_range(s, p, taken, reg, memo, depth + 1)
            if r is None:
                return None
            lo = r[0] if lo is None else min(lo, r[0])
            hi = r[1] if hi is None else max(hi, r[1])
        memo[key] = (lo, hi)
        return lo, hi

    def _edge_range(self, s: int, p: int, taken: bool, reg: str, memo: dict, depth: int):
        D = self.D
        i = D[p]
        alias = REG32.get(reg, reg)
        if i.mn in ("jb", "ja", "jae", "jbe", "je", "jne"):
            c = self._flag_producer(s, p, reg)
            if c is not None and len(c.ops) == 2 and c.ops[0][0] == "r" and c.ops[0][3] == reg:
                if c.mn == "cmp" and c.ops[1][0] == "i":
                    f = self._JCC_RANGE.get((i.mn, taken))
                    if f:
                        return f(_s32(c.ops[1][3]) if c.ops[0][1] == 4 else c.ops[1][3])
                if c.mn == "sub" and c.ops[1][0] == "i" and i.mn == "jb" and taken:
                    return -c.ops[1][3], 0
            return self._index_range(s, p, reg, memo, depth)
        if i.grp & G_CALL or i.mn.split()[-1] in _IMPLICIT_WRITES or (i.mn == "imul" and len(i.ops) == 1):
            return None
        if not any(o[0] == "r" and o[2] & 2 and REG32.get(o[3], o[3]) == alias for o in i.ops):
            return self._index_range(s, p, reg, memo, depth)
        ops = i.ops
        if not (ops and ops[0][0] == "r" and ops[0][3] == reg):
            return None                        # a partial or implicit write
        src = ops[1] if len(ops) == 2 else None
        if src is None:
            return None
        if i.mn == "mov" and src[0] == "i":
            v = _s32(src[3]) if ops[0][1] == 4 else src[3]
            return v, v + 1
        if i.mn == "and" and src[0] == "i" and src[3] < 0x10000:
            return 0, src[3] + 1
        if i.mn == "mov" and src[0] == "r" and src[1] == ops[0][1]:
            return self._index_range(s, p, src[3], memo, depth)
        if i.mn == "movzx" and src[0] == "r":
            r = self._index_range(s, p, src[3], memo, depth)
            if r is not None and r[0] >= 0:
                return r
            return None                        # only the source width: not a useful bound
        if i.mn in ("movzx", "mov") and src[0] == "m" and src[1] == 1 and src[3] is None and \
                (src[4] is None) != (src[5] is None) and self.in_image(src[7]):
            inner = src[4] or src[5]
            r = self._index_range(s, p, inner, memo, depth)
            if r is not None and r[0] >= 0 and r[1] <= 4096 and (i.mn == "movzx" or ops[0][1] == 1):
                self.byte_table_sites.add(p)
                return 0, max(self.b.read(src[7] + r[0], r[1] - r[0])) + 1
        return None

    def _flag_producer(self, s: int, va: int, reg: str) -> Ins | None:
        """The instruction whose flags the jcc at va tests: the nearest one before it in the
        same straight-line run that may write a status flag (0x4855fc ``cmp eax,4`` is followed
        by three flag-neutral stores before its ``ja``), provided reg is not written after it."""
        alias = REG32.get(reg, reg)
        p = va
        for _ in range(8):
            p = self._prev_va(s, p)
            if p is None:
                return None
            c = self.D[p]
            if c.ydef & STATUS:
                return c
            if c.grp & (G_CALL | G_JUMP | G_RET) or c.mn.split()[-1] in _IMPLICIT_WRITES or \
                    any(o[0] == "r" and o[2] & 2 and REG32.get(o[3], o[3]) == alias for o in c.ops):
                return None
        return None

    def _prev_va(self, s: int, va: int) -> int | None:
        """The instruction of s just before va in address order, if it falls into va."""
        vas = self.vas[s]
        k = bisect.bisect_left(vas, va) - 1
        if k >= 0 and vas[k] + self.D[vas[k]].size == va:
            return vas[k]
        return None

    def _index_bound(self, vas: list[int], k: int, idx: str, depth: int = 0) -> tuple[int | None, str]:
        """Number of values idx can take at vas[k]: ``cmp idx,N; ja`` (N+1), ``and idx,mask``
        (mask+1), or for a two-level switch ``movzx idx, byte [r+T]`` (or ``xor idx,idx; mov
        idx8, byte [r+T]``): 1 + the largest byte in T[0 .. bound(r)), MSVC's byte-indexed switch."""
        D = self.D
        alias = REG32.get(idx, idx)
        for j in range(k - 1, max(-1, k - 12), -1):
            p = D[vas[j]]
            if vas[j] + p.size != vas[j + 1]:
                break
            full = len(p.ops) == 2 and p.ops[0][0] == "r" and REG32.get(p.ops[0][3]) == alias
            if full and p.ops[0][3] in _R32:
                src = p.ops[1]
                if p.mn == "cmp" and src[0] == "i":
                    nxt = D.get(vas[j + 1])
                    inclusive = nxt is None or nxt.mn not in ("jae", "jge", "jnb")
                    return src[3] + (1 if inclusive else 0), "cmp"
                if p.mn == "and" and src[0] == "i":
                    return src[3] + 1, "and"
                if p.mn == "xor" and src[0] == "r" and src[3] == p.ops[0][3]:
                    continue           # xor eax,eax before a byte load into al
            if p.writes_reg(idx):
                src = p.ops[1] if len(p.ops) == 2 else None
                if (depth == 0 and p.mn in ("movzx", "mov") and src and src[0] == "m" and src[1] == 1
                        and src[3] is None and self.in_image(src[7])):
                    inner = src[4] if src[5] is None else (src[5] if src[4] is None else None)
                    if inner:
                        nb, _ = self._index_bound(vas, j, inner, 1)
                        if nb and 0 < nb <= 4096:
                            self.byte_table_sites.add(vas[j])
                            return max(self.b.read(src[7], nb)) + 1, "byte-table"
                return None, "heuristic"
            if p.grp & (G_CALL | G_RET):
                break
        return None, "heuristic"

    def extend_bodies(self) -> None:
        """Bodies the analyzer cut short: a resolved table whose targets are not decoded (the
        analyzer found no bound and gave up, e.g. CRT memcpy's TrailUpVec) or decoded only as
        part of an overlapping false start. Explore each such target, merge it into the
        dispatching body, decode the new instructions and resolve tables again."""
        for _ in range(4):
            todo = collections.defaultdict(set)
            for r in self.tables:
                if r["kind"] != "jmp":
                    continue                # a call table's targets are functions: discover_entries
                s = int(r["func"], 16)
                for t in r["targets"]:
                    a = int(t, 16)
                    if (self.in_text(a) and a not in self.bodies[s].insns and a not in self.entry_set
                            and (s, a) not in self._ext_tried and self.code_class(a) in ("unexplored", "mid-insn")):
                        todo[s].add(a)
                        self._ext_tried.add((s, a))
            if not todo:
                return
            new: dict[int, int] = {}
            for s, seeds in todo.items():
                f = self.bodies[s]
                before = len(f.insns)
                for a in sorted(seeds):
                    if a in f.insns:
                        continue
                    sub = self.an.explore(a)
                    for va, i in sub.insns.items():
                        if va not in f.insns:
                            f.insns[va] = i
                            if va not in self.D:
                                new[va] = i.size
                    f.calls |= sub.calls
                    f.tails |= sub.tails - {s}
                    f.imports |= sub.imports
                    f.jtables.extend(sub.jtables)
                    f.ret_pops |= sub.ret_pops
                self.extended.append({"func": hx(s), "seeds": [hx(a) for a in sorted(seeds)],
                                      "insns_added": len(f.insns) - before})
            runs = [(va, va + n) for va, n in sorted(new.items())]
            for i in _decode_runs(self.b.read(self.t0, self.t1 - self.t0), self.t0, runs, 1):
                self.D.setdefault(i.va, i)
            for s in todo:
                vas = sorted(self.bodies[s].insns)
                self.vas[s] = vas
                for va in vas:
                    o = self.owner.setdefault(va, s)
                    if o != s:
                        self.shared[va].update((o, s))
            self.jump_tables()
            self.log(f"  extended {len(todo)} bodies through table targets (+{len(new)} instructions)")

    def discover_entries(self) -> list[int]:
        """Code that no body covers but that control reaches through a pointer: an immediate
        stored to a global that some ``jmp/call [G]`` uses (0x53740d's escape address
        0x53742d, used by seven ``jmp [0x8334d7]``), an immediate loaded into a register that
        is then called/jumped through, or a slot of a bounded call table (0x54a426's table
        0x833211 calls 0x54a47d, 0x54a499 and 0x54a4a7; the frame loop's 0x531d74 calls
        0x532e51, which the triage took for data). The ledger's descent lost such code when a
        call before it turned out not to return (0x51e4fb ends in ``jmp $``) or when no tool
        resolved the table (tools/fix_switches.py handles tables in .text only)."""
        used = set()
        for va, i in self.D.items():
            if i.mn in ("call", "jmp") and i.ops and i.ops[0][0] == "m" and i.ops[0][4] is None \
                    and i.ops[0][5] is None and self.in_data(i.ops[0][7]):
                used.add(i.ops[0][7])
        found = {}
        for r in self.tables:
            if r["kind"] != "call" or r["bound"] == "heuristic":
                continue
            for j, t in enumerate(r["targets"]):
                v = int(t, 16)
                if v not in found and self.code_class(v) == "unexplored":
                    found[v] = f"call table {r['table']} slot {j} (dispatch at {r['site']})"
        for x in self.imms:
            v = int(x["value"], 16)
            if x["target"] != "unexplored" or v in found:
                continue
            if x.get("use") == "store-global" and int(x["slot"], 16) in used:
                found[v] = f"global function pointer {x['slot']} (stored at {x['site']})"
            elif x.get("passed_to") == "called-via-reg":
                found[v] = f"register call at {x['call_site']} (loaded at {x['site']})"
        new = [v for v in sorted(found) if self.decode_ok(v)]
        for v in new:
            self.found_via[v] = found[v]
        return new

    def decode_ok(self, va: int) -> bool:
        f = self.an.explore(va)
        return not f.invalid and len(f.insns) >= 2

    def add_entries(self, new: list[int]) -> None:
        for v in new:
            old = self.rows.get(v)              # a non-code ledger row the triage took for data
            self.rows[v] = {"addr": v, "end_addr": None, "size": None, "n_insn": None, "kind": "unlisted",
                            "kind_evidence": self.found_via[v], "region": self.region_of(v), "style": None,
                            "source": "catalog", "flags_in": None, "ret_pop": None,
                            "state": old["state"] if old else None, "track": old["track"] if old else None,
                            "why": old["why"] if old else None, "ledger_kind": old["kind"] if old else None}
            if old:
                self.noncode.remove(v)
            self.entry_set.add(v)
        self.entries = sorted(self.entry_set)
        self.an.starts = set(self.entry_set)
        sizes = {}
        for v in new:
            f = self.an.explore(v, "catalog")
            self.bodies[v] = f
            self.rows[v]["end_addr"], self.rows[v]["size"] = f.end, f.size
            for va, i in f.insns.items():
                if va not in self.D:
                    sizes[va] = i.size
            self.discovered.append({"entry": hx(v), "via": self.found_via[v], "n_insn": len(f.insns),
                                    "ledger_row": ({"kind": self.rows[v]["ledger_kind"], "state": self.rows[v]["state"],
                                                    "why": (self.rows[v]["why"] or "")[:120]}
                                                   if self.rows[v]["ledger_kind"] else None)})
        runs = [(va, va + n) for va, n in sorted(sizes.items())]
        for i in _decode_runs(self.b.read(self.t0, self.t1 - self.t0), self.t0, runs, 1):
            self.D.setdefault(i.va, i)
        for v in new:
            vas = sorted(self.bodies[v].insns)
            self.vas[v] = vas
            for va in vas:
                o = self.owner.setdefault(va, v)
                if o != v:
                    self.shared[va].update((o, v))

    def _discover_loop(self) -> None:
        self.discovered: list[dict] = []
        self.found_via: dict[int, str] = {}
        for _ in range(4):
            new = self.discover_entries()
            if not new:
                return
            self.add_entries(new)
            self.log(f"  added {len(new)} unlisted entries: {', '.join(hx(v) for v in new)}")
            for fn in (self.jump_tables, self.extend_bodies, self.flows, self.data_pointers, self.code_immediates):
                fn()

    # ------------------------------------------------------------------ CFG per function
    def flows(self) -> None:
        self.flow: dict[int, Flow] = {}
        self.ret_pop: dict[int, int | None] = {}
        self.thunk_import: dict[int, str] = {}
        self.fall_into: list[tuple[int, int, int]] = []    # (from entry, site, into entry)
        self.cond_tails: list[tuple[int, int, int]] = []   # (from entry, jcc site, target entry)
        for s in self.entries:
            f = self.bodies[s]
            pops = sorted(f.ret_pops)
            self.ret_pop[s] = pops[0] if len(pops) == 1 else (None if not pops else -1)
            if len(f.insns) == 1:
                ins = self.D[s]
                if ins.mn == "jmp" and ins.ops and ins.ops[0][0] == "m" and ins.ops[0][7] in self.b.imports \
                        and ins.ops[0][4] is None and ins.ops[0][5] is None:
                    self.thunk_import[s] = self.b.imports[ins.ops[0][7]]
        for s in self.entries:
            self.flow[s] = self._flow(s)

    def _flow(self, s: int) -> Flow:
        D, vas = self.D, self.vas[s]
        idx = {va: k for k, va in enumerate(vas)}
        succ: list[list[int]] = [[] for _ in vas]
        exits: dict[int, list] = {}
        calls: dict[int, tuple] = {}

        def go(k: int, t: int, kind: str) -> None:
            if t in idx:
                succ[k].append(idx[t])
            else:
                exits.setdefault(k, []).append((kind, t))

        for k, va in enumerate(vas):
            ins = D[va]
            mn = ins.mn
            nxt = va + ins.size
            t = ins.target()
            if ins.grp & G_RET or mn in ("ret", "retf", "iret", "iretd"):
                exits[k] = [("ret", None)]
            elif mn in ("hlt", "int3", "ud2"):
                exits[k] = [("stop", None)]
            elif mn == "jmp":
                if t is not None:
                    go(k, t, "tail")
                elif va in self.jt_site:
                    for x in dict.fromkeys(self.jt_site[va]):
                        go(k, x, "tail")
                else:
                    imp = self._iat_name(ins.ops[0])
                    exits[k] = [("import", imp)] if imp else [("indirect", None)]
            elif mn.startswith("j") or mn in COND_EXTRA:
                if t is not None:
                    go(k, t, "tail")
                    if t not in idx and t in self.entry_set:
                        self.cond_tails.append((s, va, t))
                go(k, nxt, "fall")
            elif mn == "call":
                if t is not None:
                    calls[k] = ("fn", [t]) if t not in self.thunk_import else ("imp", self.thunk_import[t])
                    if t in self.an.noreturn or self.thunk_import.get(t) in NORETURN_IMPORTS:
                        exits[k] = [("noreturn", t)]
                        continue
                else:
                    imp = self._iat_name(ins.ops[0])
                    if imp:
                        calls[k] = ("imp", imp)
                        if imp in NORETURN_IMPORTS:
                            exits[k] = [("noreturn", None)]
                            continue
                    elif va in self.ct_site:
                        # slots that are not code are never taken; an internal label stays in
                        # the list (no summary: the flags solve treats it as unresolved)
                        tg = [x for x in dict.fromkeys(self.ct_site[va])
                              if x in self.entry_set or x in self.D]
                        calls[k] = ("fn", tg) if tg else ("ind", None)
                    else:
                        calls[k] = ("ind", None)
                if nxt in idx:
                    succ[k].append(idx[nxt])
                elif nxt in self.entry_set:
                    exits.setdefault(k, []).append(("fall", nxt))
                    self.fall_into.append((s, va, nxt))
                else:
                    exits.setdefault(k, []).append(("noreturn", None))
            else:
                if nxt in idx:
                    succ[k].append(idx[nxt])
                elif nxt in self.entry_set:
                    exits.setdefault(k, []).append(("fall", nxt))
                    self.fall_into.append((s, va, nxt))
                else:
                    exits.setdefault(k, []).append(("stop", None))
        fl = Flow()
        fl.start, fl.vas, fl.idx, fl.succ, fl.exits, fl.calls = s, vas, idx, succ, exits, calls
        fl.entry = idx[s]
        return fl

    def _iat_name(self, op) -> str | None:
        if op[0] == "m" and op[4] is None and op[5] is None and op[7] in self.b.imports:
            return self.b.imports[op[7]]
        return None

    # ------------------------------------------------------------------ (b) code pointers in data
    def data_pointers(self) -> None:
        aligned = []           # (va, value, class)
        text_ints = collections.Counter()
        unaligned = []
        for sec in self.data_secs:
            raw = self.b.read(sec.va, sec.raw_size)
            n4 = len(raw) // 4 * 4
            for k, (v,) in enumerate(struct.iter_unpack("<I", raw[:n4])):
                if self.t0 <= v < self.t1:
                    c = self.code_class(v)
                    if c in ("entry", "internal"):
                        aligned.append((sec.va + 4 * k, v, c, sec.name))
                    else:
                        text_ints[c] += 1
            for sh in (1, 2, 3):
                m = (len(raw) - sh) // 4 * 4
                for k, (v,) in enumerate(struct.iter_unpack("<I", raw[sh:sh + m])):
                    if v in self.entry_set:
                        unaligned.append((sec.va + sh + 4 * k, v))
        # runs of consecutive pointer slots = tables
        runs: list[list] = []
        for va, v, c, sec in aligned:
            if runs and runs[-1][-1][0] + 4 == va and runs[-1][-1][3] == sec:
                runs[-1].append((va, v, c, sec))
            else:
                runs.append([(va, v, c, sec)])
        self.ptr_runs = runs
        self.ptr_aligned = aligned
        self.ptr_unaligned = unaligned
        self.ptr_text_ints = text_ints
        self.data_ptr_targets = collections.defaultdict(list)
        for va, v, c, sec in aligned:
            self.data_ptr_targets[v].append(va)

    def _in_table(self, a: int) -> bool:
        """a lies within a code-referenced table's slots (e.g. the unaligned 0x833211)."""
        return any(t0 <= a < t1 and (a - t0) % st == 0 for t0, t1, st in self.table_slots)

    def _classify_runs(self) -> list[dict]:
        """Name each pointer run by how code references it (needs the reference index)."""
        out = []
        starts = [r[0][0] for r in self.ptr_runs]
        refs = collections.defaultdict(list)       # run index -> (site, how)
        for va, ins in self.D.items():
            for o in ins.ops:
                if o[0] == "i":
                    x, how = o[3], "imm"
                elif o[0] == "m" and o[7] and o[3] is None:
                    x, how = o[7], ("indexed" if o[5] else ("based" if o[4] else "direct"))
                else:
                    continue
                if not self.in_data(x):
                    continue
                r = bisect.bisect_right(starts, x) - 1
                if r >= 0 and x < self.ptr_runs[r][-1][0] + 4:
                    refs[r].append((va, how, x, ins))
                    continue
                r += 1                          # a structure base just before a run
                if r < len(starts) and starts[r] - x <= 64:
                    refs[r].append((va, how, x, ins))
        self.ptr_run_refs = refs
        for r, run in enumerate(self.ptr_runs):
            first = run[0][0]
            rr = refs.get(r, [])
            kinds = set()
            for va, how, x, ins in rr:
                if how == "indexed":
                    kinds.add("jump-table" if ins.mn == "jmp" else ("call-table" if ins.mn == "call" else "indexed"))
                elif how == "imm" and ins.mn == "mov" and ins.ops[0][0] == "m" and ins.ops[0][4] and x == first:
                    kinds.add("vtable")
                elif how == "direct" and ins.mn in ("call", "jmp"):
                    kinds.add("global-fnptr")
                else:
                    kinds.add("struct")
            for k in ("jump-table", "call-table", "vtable", "indexed", "global-fnptr", "struct"):
                if k in kinds:
                    cls = k
                    break
            else:
                cls = "unreferenced"
            out.append({"addr": hx(first), "section": run[0][3], "n": len(run), "class": cls,
                        "targets": [hx(v) for _, v, _, _ in run],
                        "internal_targets": sum(1 for _, _, c, _ in run if c == "internal"),
                        "refs": sorted({hx(va) for va, *_ in rr})[:8]})
        return out

    # ------------------------------------------------------------------ (c) code immediates
    def code_immediates(self) -> None:
        self.imms: list[dict] = []
        self.gptr_stores: dict[int, set[int]] = collections.defaultdict(set)   # global -> code values
        for va in sorted(self.D):
            ins = self.D[va]
            if ins.target() is not None:
                continue
            for pos, o in enumerate(ins.ops):
                if o[0] != "i" or not self.in_text(o[3]) or o[3] == self.t0:
                    continue
                v = o[3]
                s = self.owner[va]
                rec = {"site": hx(va), "func": hx(s), "region": self.short_region(va), "value": hx(v),
                       "target": self.code_class(v), "insn": ins.text}
                rec.update(self._imm_use(s, va, ins, v))
                self.imms.append(rec)

    def _imm_use(self, s: int, va: int, ins: Ins, v: int) -> dict:
        """How an immediate code address is used: pushed as an argument (to which callee,
        which position), held in a register into a call, stored to a global or a structure."""
        mn, ops = ins.mn, ins.ops
        vas = self.vas[s]
        k = self.flow[s].idx[va]
        if mn == "push":
            return {"use": "push", **self._arg_of(vas, k + 1, 0)}
        if mn == "mov" and ops[0][0] == "r":
            return {"use": "reg", **self._follow_reg(s, vas, k + 1, ops[0][3], v)}
        if mn == "mov" and ops[0][0] == "m":
            m = ops[0]
            if m[4] is None and m[5] is None:
                self.gptr_stores[m[7]].add(v)
                return {"use": "store-global", "slot": hx(m[7]), **self._struct_to_call(vas, k + 1, m[7])}
            if m[4] == "esp" and m[5] is None:
                return {"use": "store-stack-arg", **self._arg_of(vas, k + 1, None, _s32(m[7]) // 4)}
            return {"use": "store-field", **self._struct_to_call(vas, k + 1)}
        if mn in ("cmp", "test", "sub", "add", "and", "or", "xor"):
            return {"use": "arith"}
        return {"use": mn}

    def _callee_desc(self, s: int, va: int, ins: Ins) -> dict:
        t = ins.target()
        if t is not None:
            if t in self.thunk_import:
                return {"to": "import", "callee": self.thunk_import[t], "call_site": hx(va)}
            r = self.rows.get(t)
            return {"to": "function", "callee": hx(t), "callee_kind": r["kind"] if r else None,
                    "call_site": hx(va)}
        imp = self._iat_name(ins.ops[0])
        if imp is None and ins.ops[0][0] == "r":
            imp = self._reg_from_iat(s, va, ins.ops[0][3])
        if imp:
            return {"to": "import", "callee": imp, "call_site": hx(va)}
        return {"to": "indirect", "callee": ins.text, "call_site": hx(va)}

    def _arg_of(self, vas: list[int], k: int, depth: int | None, slot: int | None = None) -> dict:
        """Walk forward through straight-line code to the next call; the value pushed at depth
        0 (or stored at [esp+4*slot]) is argument #depth of that call."""
        D = self.D
        s = self.owner[vas[k - 1]]
        for j in range(k, min(len(vas), k + 48)):
            i = D[vas[j]]
            if vas[j - 1] + D[vas[j - 1]].size != vas[j]:
                break
            if i.mn == "call":
                pos = depth if depth is not None else slot
                if pos is None or pos < 0:
                    return {"passed_to": None}
                return {"arg": pos, **self._callee_desc(s, vas[j], i)}
            if i.grp & (G_JUMP | G_RET) or i.mn.startswith("j"):
                break
            if any(o[0] == "m" and o[3] == "fs" for o in i.ops):
                return {"passed_to": "seh-frame"}
            if depth is not None:
                if i.mn == "push":
                    depth += 1
                elif i.mn == "pop":
                    depth -= 1
                    if depth < 0:
                        return {"passed_to": "popped"}
                elif i.mn in ("add", "sub") and i.ops[0][0] == "r" and i.ops[0][3] == "esp" and i.ops[1][0] == "i":
                    depth += (i.ops[1][3] // 4) * (1 if i.mn == "sub" else -1)
                    if depth < 0:
                        return {"passed_to": "discarded"}
            elif i.mn == "push":
                slot += 1
        return {"passed_to": None}

    def _follow_reg(self, s: int, vas: list[int], k: int, reg: str, v: int) -> dict:
        D = self.D
        for j in range(k, min(len(vas), k + 32)):
            if vas[j - 1] + D[vas[j - 1]].size != vas[j]:
                break
            i = D[vas[j]]
            if i.mn == "push" and i.ops and i.ops[0][0] == "r" and i.ops[0][3] == reg:
                return {"via": "push " + reg, **self._arg_of(vas, j + 1, 0)}
            if i.mn == "call":
                if i.ops[0][0] == "r" and i.ops[0][3] == reg:
                    return {"passed_to": "called-via-reg", "call_site": hx(vas[j])}
                return {"passed_to": "reg-arg", "reg": reg, **self._callee_desc(s, vas[j], i)}
            if i.mn == "mov" and len(i.ops) == 2 and i.ops[1][0] == "r" and i.ops[1][3] == reg and i.ops[0][0] == "m":
                m = i.ops[0]
                if m[4] is None and m[5] is None:
                    self.gptr_stores[m[7]].add(v)
                    return {"passed_to": "store-global", "slot": hx(m[7])}
                return {"passed_to": "store-field", **self._struct_to_call(vas, j + 1)}
            if i.writes_reg(reg) or i.grp & (G_JUMP | G_RET):
                break
        return {"passed_to": None}

    def _struct_to_call(self, vas: list[int], k: int, slot: int | None = None) -> dict:
        """A code address stored into a structure (a global or a field): the consumer is a later
        import call that takes code (CALLBACK_APIS, e.g. RegisterClassExA with the WNDCLASSEX at
        0xb1c814 whose lpfnWndProc 0x509250 is stored at 0x509108), or - weaker - one whose
        pushed argument points at most 0x40 bytes below the stored slot."""
        D = self.D
        s = self.owner[vas[k - 1]]
        near = None
        last_push = None
        for j in range(k, min(len(vas), k + 64)):
            i = D[vas[j]]
            if i.mn == "push" and i.ops and i.ops[0][0] == "i":
                last_push = i.ops[0][3]
            if i.mn == "call":
                d = self._callee_desc(s, vas[j], i)
                if d["to"] == "import":
                    if d["callee"].split("!")[1] in CALLBACK_APIS:
                        return {"consumer": d["callee"], "call_site": d["call_site"]}
                    if slot is not None and last_push is not None and 0 <= slot - last_push <= 0x40 and near is None:
                        near = {"consumer": d["callee"], "call_site": d["call_site"], "evidence": "struct base pushed"}
        return near or {}

    def _reg_from_iat(self, s: int, va: int, reg: str) -> str | None:
        vas = self.vas[s]
        k = self.flow[s].idx[va]
        for j in range(k - 1, max(-1, k - 24), -1):
            i = self.D[vas[j]]
            if i.writes_reg(reg):
                if i.mn == "mov" and len(i.ops) == 2:
                    return self._iat_name(i.ops[1]) if i.ops[1][0] == "m" else None
                return None
        return None

    # ------------------------------------------------------------------ (c) COM-method callbacks
    def com_callbacks(self) -> dict:
        """Code immediates pushed into a method call ``call [vtbl+disp]`` on an object (COM:
        ``mov vtbl,[obj]; push obj; call [vtbl+disp]``). When the object is one a system DLL
        created, the system calls the address back (IDirectInput8::EnumDevices at 0x505e45
        gets 0x506390 from DInput_Init): the lifted program must hand it a host thunk, like the
        callbacks given to imports. The object's provenance is traced to a global (or global
        array) and that is system-created when its address is an out-argument of an import
        (DirectInput8Create, CoCreateInstance, ...), an import's return value is stored to it,
        or its address is an out-argument of a method of another system object (CreateDevice)."""
        sysg = self._system_objects()
        out = []
        for x in self.imms:
            if x.get("to") != "indirect" or x["target"] not in ("entry", "internal") or x.get("use") != "push":
                continue
            cs = int(x["call_site"], 16)
            op = self.D[cs].ops[0]
            if not (op[0] == "m" and op[4] and op[5] is None):
                continue
            kind, g = self._vcall_object(self.owner[cs], cs)
            created = self._sys_of(kind, g, sysg)
            out.append({"site": x["site"], "func": x["func"], "region": x["region"], "value": x["value"],
                        "target": x["target"], "call_site": x["call_site"], "method_offset": hx(op[7]),
                        "slot": op[7] // 4, "arg": x.get("arg"), "object": kind, "object_addr": hx(g),
                        "system_object": created is not None, "created_by": created})
        return {"callbacks": out, "n": len(out), "system": sum(1 for c in out if c["system_object"]),
                "system_object_globals": len(sysg)}

    def _vcall_object(self, s: int, va: int) -> tuple[str, int | None]:
        """Where the object of ``call [vtbl+disp]`` at va comes from: ("global", G),
        ("global-array", T) for ``[idx*4+T]``, ("local", None), ("pointer", None), ("unknown", None)."""
        D, vas = self.D, self.vas[s]
        k = self.flow[s].idx[va]
        reg, obj = D[va].ops[0][4], None
        for j in range(k - 1, max(-1, k - 16), -1):
            i = D[vas[j]]
            if vas[j] + i.size != vas[j + 1] or i.grp & (G_CALL | G_JUMP | G_RET):
                break
            if obj is None:
                if i.writes_reg(reg):
                    src = i.ops[1] if i.mn == "mov" and len(i.ops) == 2 else None
                    if src and src[0] == "m" and src[4] and src[5] is None and src[7] == 0:
                        obj = src[4]
                        continue
                    break
            elif i.writes_reg(obj):
                src = i.ops[1] if i.mn == "mov" and len(i.ops) == 2 else None
                if src and src[0] == "m" and src[3] is None:
                    if src[4] is None and src[5] is None:
                        return "global", src[7]
                    if src[4] is None and src[5]:
                        return "global-array", src[7]
                    if src[4] in ("esp", "ebp"):
                        return "local", None
                    return "pointer", None
                break
        return "unknown", None

    def _sys_of(self, kind: str, g: int | None, sysg: dict[int, str]) -> str | None:
        if g is None:
            return None
        if kind == "global":
            return sysg.get(g)
        if kind == "global-array":                  # any element of [T, T+0x100), dword-aligned
            return next((v for a, v in sorted(sysg.items()) if g <= a < g + 0x100 and (a - g) % 4 == 0), None)
        return None

    def _system_objects(self) -> dict[int, str]:
        """Globals that hold an object a system DLL created -> how (see com_callbacks). An
        out-argument is ``push G``, ``lea r,[G]`` / ``lea r,[idx*4+G]`` then ``push r``, or
        ``mov r,G`` then ``push r`` later in the same straight-line code (DInput_Init walks
        its device array 0xae69a4 with ebp). Seeds come only from imports that create objects
        (a name with "Create", CoGetClassObject); methods of their objects then propagate."""
        D = self.D
        sysg: dict[int, str] = {}
        pending = []                                   # (global, method call site, argument)

        def creator(name: str) -> bool:
            fn = name.split("!")[-1]
            return "Create" in fn or fn == "CoGetClassObject"

        for s in self.entries:
            vas = self.vas[s]
            for k, va in enumerate(vas):
                i = D[va]
                g, nxt = None, None
                if i.mn == "push" and i.ops and i.ops[0][0] == "i" and self.in_data(i.ops[0][3]):
                    g, nxt = i.ops[0][3], k + 1
                elif (i.mn in ("lea", "mov") and len(i.ops) == 2 and i.ops[0][0] == "r" and i.ops[0][3] in _R32
                        and ((i.mn == "lea" and i.ops[1][0] == "m" and i.ops[1][4] is None and self.in_data(i.ops[1][7]))
                             or (i.mn == "mov" and i.ops[1][0] == "i" and self.in_data(i.ops[1][3])))):
                    reg = i.ops[0][3]
                    for j in range(k + 1, min(len(vas), k + 24)):
                        q = D[vas[j]]
                        if vas[j - 1] + D[vas[j - 1]].size != vas[j] or q.grp & (G_CALL | G_JUMP | G_RET):
                            break
                        if q.mn == "push" and q.ops and q.ops[0][0] == "r" and q.ops[0][3] == reg:
                            g, nxt = (i.ops[1][7] if i.mn == "lea" else i.ops[1][3]), j + 1
                            break
                        if q.writes_reg(reg):
                            break
                elif i.mn == "call" and k + 1 < len(vas):
                    c = self._callee_desc(s, va, i) if i.target() is None or i.target() in self.thunk_import else None
                    p = D[vas[k + 1]]
                    if (c and c["to"] == "import" and creator(c["callee"]) and p.mn == "mov" and p.ops[0][0] == "m"
                            and p.ops[0][4] is None and p.ops[0][5] is None and p.ops[1][0] == "r"
                            and p.ops[1][3] == "eax"):
                        sysg.setdefault(p.ops[0][7], f"{c['callee']} result")
                if g is None or nxt is None or nxt >= len(vas):
                    continue
                d = self._arg_of(vas, nxt, 0)
                if d.get("to") == "import" and creator(d["callee"]):
                    sysg.setdefault(g, f"{d['callee']} arg {d['arg']}")
                elif d.get("to") == "indirect":
                    pending.append((g, int(d["call_site"], 16), d["arg"]))
        changed = True
        while changed:
            changed = False
            for g, cs, arg in pending:
                if g in sysg:
                    continue
                op = D[cs].ops[0]
                if not (op[0] == "m" and op[4] and op[5] is None):
                    continue
                kind, a = self._vcall_object(self.owner[cs], cs)
                how = self._sys_of(kind, a, sysg)
                if how:
                    sysg[g] = f"method +{op[7]:#x} (arg {arg}) of {kind} {hx(a)}, itself from {how}"
                    changed = True
        return sysg

    # ------------------------------------------------------------------ (d) indirect sites
    def indirect_sites(self) -> None:
        self.indirect: list[dict] = []
        D = self.D
        for va in sorted(D):
            ins = D[va]
            s = self.owner[va]
            if ins.mn not in ("call", "jmp") or not ins.ops or ins.ops[0][0] == "i":
                continue
            cls, detail, targets = self._classify_indirect(s, va, ins)
            self.indirect.append({"site": hx(va), "func": hx(s), "region": self.short_region(va),
                                  "kind": ins.mn, "class": cls, "insn": ins.text, "detail": detail,
                                  "targets": [hx(t) for t in targets] if targets else None})
        # ret-based dispatch: push X; ret
        for s in self.entries:
            vas = self.vas[s]
            for k in range(1, len(vas)):
                i = D[vas[k]]
                p = D[vas[k - 1]]
                if i.mn == "ret" and p.mn == "push" and vas[k - 1] + p.size == vas[k]:
                    o = p.ops[0]
                    tg = [o[3]] if o[0] == "i" else None
                    self.indirect.append({"site": hx(vas[k]), "func": hx(s), "region": self.short_region(vas[k]),
                                          "kind": "ret", "class": "ret-dispatch", "insn": f"{p.text}; ret",
                                          "detail": None, "targets": [hx(t) for t in tg] if tg else None})
                    self.notes[s].add("ret-dispatch")
                    self.hard_case("ret-dispatch", vas[k], f"{p.text}; ret in {hx(s)}")

    def _classify_indirect(self, s: int, va: int, ins: Ins):
        op = ins.ops[0]
        if va in self.jt_site:
            return "jump-table", None, self.jt_site[va]
        if va in self.ct_site:
            return "call-table", None, self.ct_site[va]
        if va in self.table_unresolved:
            return "table-unresolved", self.table_unresolved[va]["table"], None
        if va in self.longjmp_sites:
            return "longjmp", None, self.longjmp_sites[va]
        imp = self._iat_name(op)
        if imp:
            return "import", imp, None
        if op[0] == "r":
            imp = self._reg_from_iat(s, va, op[3])
            if imp:
                return "import-reg", imp, None
            src = self._reg_source(s, va, op[3])
            if src and src[0] == "imm":
                return "reg-const", None, [src[1]]
            if src and src[0] == "global":
                return "reg-global", hx(src[1]), sorted(self._global_targets(src[1])) or None
            return "reg", src[1] if src else None, None
        if op[0] == "m":
            base, index, disp = op[4], op[5], op[7]
            if base is None and index is None:
                if self.in_data(disp):
                    return "global-ptr", hx(disp), sorted(self._global_targets(disp)) or None
                return "other", None, None
            if base and not index:
                src = self._reg_source(s, va, base)
                if src and src[0] == "load":
                    return "vtable", f"[{base}+{disp:#x}]", None
                return "mem-reg", f"[{base}+{disp:#x}]", None
        return "other", None, None

    def _reg_source(self, s: int, va: int, reg: str):
        """What last wrote reg in the straight-line code before va: ("imm", v), ("global", a),
        ("load", text) for a load through another register (a vtable fetch), ("other", text)."""
        vas = self.vas[s]
        k = self.flow[s].idx[va]
        for j in range(k - 1, max(-1, k - 12), -1):
            if vas[j] + self.D[vas[j]].size != vas[j + 1]:
                return None
            i = self.D[vas[j]]
            if i.writes_reg(reg):
                if i.mn == "mov" and len(i.ops) == 2:
                    src = i.ops[1]
                    if src[0] == "i":
                        return ("imm", src[3])
                    if src[0] == "m" and src[4] is None and src[5] is None:
                        return ("global", src[7])
                    if src[0] == "m" and src[4]:
                        return ("load", i.text)
                return ("other", i.text)
        return None

    def regarg_stores(self) -> None:
        """``mov [G], r`` in F where F's callers pass a code immediate in r: G may hold that
        address (weak: r is not proven unchanged between F's entry and the store). R1's
        0x424462 hands 0x42429d/0x42430b to 0x421a06 in eax/edx, which stores them to
        [0x607fb0]/[0x607fb4] and calls through them."""
        passed = collections.defaultdict(set)          # (callee, reg) -> code values
        for x in self.imms:
            if x.get("passed_to") == "reg-arg" and x.get("to") == "function" and x["target"] == "entry":
                passed[(int(x["callee"], 16), REG32.get(x["reg"], x["reg"]))].add(int(x["value"], 16))
        self.gptr_weak: dict[int, set[int]] = collections.defaultdict(set)
        for (f, reg), vals in passed.items():
            for va in self.vas.get(f, ()):
                i = self.D[va]
                if (i.mn == "mov" and len(i.ops) == 2 and i.ops[0][0] == "m" and i.ops[0][4] is None
                        and i.ops[0][5] is None and i.ops[1][0] == "r" and i.ops[1][3] == reg):
                    self.gptr_weak[i.ops[0][7]] |= vals
        for g, vals in self.gptr_weak.items():
            self.gptr_stores[g] |= vals

    # ------------------------------------------------------------------ (e) jmp_buf, __EH_prolog
    def jmpbufs(self) -> None:
        """Non-local jumps through a saved esp: a restorer loads esp from a record and jumps
        through the record slot beside it (``mov esp,[r+e]; ... jmp [r+t]``). Two kinds of saver
        fill such records:
          setjmp-like (the CRT's _setjmp3 0x5de26c, restored by longjmp 0x5de1f0): in its entry
            block it loads its first argument (``mov r,[esp+4]``) and stores esp and its own
            return address (``mov x,[esp]``) into that buffer; every return address of a call
            to it is a landing (setjmp returns twice). Pairs by the absolute slots (e, t).
          record-like (the CRT's _CallSETranslator 0x5dac23, restored by its guard handler
            0x5dacd9): stores esp and a code address side by side into a record, usually in its
            frame (``mov [ebp-0xc],esp`` / ``mov [ebp-0x10],0x5dacab``); the code address is
            the landing. Pairs by the slot difference t - e.
        Landings are dispatcher targets: the lifted program resumes there from elsewhere."""
        D = self.D
        self.setjmps: dict[int, dict] = {}
        for s in self.entries:
            vas = self.vas[s]
            arg = ret = esp_slot = ret_slot = None
            for k, va in enumerate(vas[:24]):
                if k and vas[k - 1] + D[vas[k - 1]].size != va:
                    break
                i = D[va]
                if i.grp & (G_CALL | G_JUMP | G_RET) or i.mn.startswith("j") or i.mn.startswith("push") \
                        or i.mn.startswith("pop") or any(o[0] == "r" and o[3] == "esp" and o[2] & 2 for o in i.ops):
                    break                       # esp moved: [esp] is no longer the return slot
                dst, src = i.ops if len(i.ops) == 2 else (None, None)
                if i.mn == "mov" and dst and dst[0] == "r" and src[0] == "m" and src[4] == "esp" and src[5] is None:
                    if src[7] == 4 and arg is None:
                        arg = dst[3]
                        continue
                    if src[7] == 0:
                        ret = dst[3]
                        continue
                if i.mn == "mov" and dst and dst[0] == "m" and arg and dst[4] == arg and dst[5] is None and src[0] == "r":
                    if src[3] == "esp" and esp_slot is None:
                        esp_slot = dst[7]
                    elif src[3] == ret and ret_slot is None:
                        ret_slot = dst[7]
                if ret and i.writes_reg(ret):
                    ret = None                  # no longer the return address
                if arg and i.writes_reg(arg):
                    arg = None
            if esp_slot is not None and ret_slot is not None:
                self.setjmps[s] = {"func": hx(s), "name": self.names.get(s), "kind": "setjmp",
                                   "esp_slot": esp_slot, "ret_slot": ret_slot}
                self.notes[s].add("setjmp-like")
        landing: dict[int, list[int]] = collections.defaultdict(list)
        for va, i in D.items():
            if i.mn == "call" and i.target() in self.setjmps:
                landing[i.target()].append(va + i.size)
                self.notes[self.owner[va]].add("calls-setjmp")
        # record savers: esp and a code address stored at nearby offsets of one base register
        self.record_saves: list[dict] = []
        for va in sorted(D):
            i = D[va]
            if not (i.mn == "mov" and len(i.ops) == 2 and i.ops[0][0] == "m" and i.ops[0][4] and i.ops[0][5] is None
                    and i.ops[0][3] != "fs" and i.ops[1][0] == "r" and i.ops[1][3] == "esp"):
                continue
            s, base, k1 = self.owner[va], i.ops[0][4], _s32(i.ops[0][7])
            for v in self.vas[s]:
                j = D[v]
                if (j.mn == "mov" and len(j.ops) == 2 and j.ops[0][0] == "m" and j.ops[0][4] == base
                        and j.ops[0][5] is None and j.ops[1][0] == "i" and self.in_text(j.ops[1][3])
                        and 0 < abs(_s32(j.ops[0][7]) - k1) <= 0x20):
                    self.record_saves.append({"func": s, "site": va, "store": v, "base": base,
                                              "esp_off": k1, "code_off": _s32(j.ops[0][7]), "landing": j.ops[1][3]})
        self.longjmp_sites: dict[int, list[int]] = {}
        self.longjmps: list[dict] = []
        for va in sorted(D):
            i = D[va]
            if not (i.mn == "mov" and len(i.ops) == 2 and i.ops[0][0] == "r" and i.ops[0][3] == "esp"
                    and i.ops[1][0] == "m" and i.ops[1][4] not in (None, "esp", "ebp") and i.ops[1][5] is None):
                continue
            r, e = i.ops[1][4], _s32(i.ops[1][7])
            s = self.owner[va]
            vas = self.vas[s]
            k = self.flow[s].idx[va]
            for j in range(k + 1, min(len(vas), k + 6)):
                p = D[vas[j]]
                if vas[j - 1] + D[vas[j - 1]].size != vas[j]:
                    break
                if p.mn == "jmp" and p.ops and p.ops[0][0] == "m" and p.ops[0][4] == r and p.ops[0][5] is None:
                    t = _s32(p.ops[0][7])
                    pair = sorted(f for f, rec in self.setjmps.items() if (rec["esp_slot"], rec["ret_slot"]) == (e, t))
                    lands = {x for f in pair for x in landing[f]}
                    recs = [x for x in self.record_saves if x["code_off"] - x["esp_off"] == t - e]
                    lands |= {x["landing"] for x in recs}
                    pair += sorted({x["func"] for x in recs})
                    self.longjmp_sites[vas[j]] = sorted(lands)
                    self.longjmps.append({"site": hx(vas[j]), "esp_load": hx(va), "func": hx(s), "name": self.names.get(s),
                                          "esp_slot": e, "ret_slot": t, "pairs_with": [hx(f) for f in pair],
                                          "landings": [hx(x) for x in sorted(lands)]})
                    self.notes[s].add("longjmp-like")
                    for x in recs:
                        self.notes[x["func"]].add("setjmp-like")
                        self.setjmps.setdefault(x["func"], {"func": hx(x["func"]), "name": self.names.get(x["func"]),
                                                            "kind": "record", "esp_slot": x["esp_off"],
                                                            "ret_slot": x["code_off"], "base": x["base"]})
                        landing[x["func"]].append(x["landing"])
                    break
                if p.writes_reg(r) or p.grp & (G_CALL | G_JUMP | G_RET):
                    break
        for f, rec in self.setjmps.items():
            rec["landings"] = [{"addr": hx(x), "func": hx(self.owner.get(x)), "class": self.code_class(x)}
                               for x in sorted(set(landing[f]))]
        self.setjmp_landings = {x: f for f in self.setjmps for x in landing[f]}

    def find_eh_prologs(self) -> None:
        """VC6's __EH_prolog (0x5de018): ``push -1; push eax; mov eax,fs:[0]; push eax; ...;
        mov fs:[0],esp; ...; push eax; ret``. Its callers hand it their C++ EH handler in eax
        (``mov eax, H; call __EH_prolog``) and it links their frame: after the call esp is 16
        bytes lower and ebp points at the saved ebp, as after the inline prologue."""
        want = ["push -1", "push eax", "mov eax, dword ptr fs:[0]", "push eax"]
        self.eh_prolog = {s for s in self.entries if [self.D[v].text for v in self.vas[s][:4]] == want}
        for s in self.eh_prolog:
            self.notes[s].add("eh-prolog")

    def _global_targets(self, g: int) -> set[int]:
        out = set(self.gptr_stores.get(g, ()))
        v = self.b.u32(g) if self.in_data(g) else 0
        if self.in_text(v):
            out.add(v)
        return out

    # ------------------------------------------------------------------ (e) stack discipline
    def stack_events(self) -> None:
        """Abstract esp tracking per function (delta from the entry esp, and ebp when it holds a
        known delta). Reports: popal/pop/popfd that consume the return slot or caller frame,
        reads/writes of the return slot, ret or tail exits with a non-zero delta, esp loaded
        from memory or a register (longjmp-like), and inconsistent deltas at merges. Callee
        stack pops come from the callee's ret N; after an import or indirect call the delta is
        unknown unless an add esp follows (cdecl), until mov esp,ebp / leave restores it."""
        self.stack: dict[int, list] = {}
        self.stack_unknown: set[int] = set()     # delta lost after a call with an unknown pop
        # VC6 __chkstk/_alloca_probe: push ecx; cmp eax,0x1000; lea ecx,[esp+8] ... mov esp,eax/ecx
        self.stack_probes = {s for s in self.entries if len(self.vas[s]) >= 3
                             and [self.D[v].text for v in self.vas[s][:3]] ==
                             ["push ecx", "cmp eax, 0x1000", "lea ecx, [esp + 8]"]}
        for s in self.entries:
            ev = self._stack_walk(s)
            if ev:
                self.stack[s] = ev

    def _callee_pop(self, t: int, depth: int = 0):
        rp = self.ret_pop.get(t)
        if rp is not None:
            return None if rp < 0 else rp
        if t in self.thunk_import:
            return "est"
        f = self.bodies.get(t)
        if f is not None and len(f.tails) == 1 and not f.ret_pops and depth < 4:
            return self._callee_pop(next(iter(f.tails)), depth + 1)
        return None

    def _stack_walk(self, s: int) -> list:
        fl, D = self.flow[s], self.D
        vas = fl.vas
        st: list = [None] * len(vas)
        st[fl.entry] = (0, None)
        work = [fl.entry]
        events: dict[tuple, dict] = {}

        def ev(va, kind, **kw):
            events.setdefault((va, kind), {"site": hx(va), "event": kind, **kw})

        while work:
            k = work.pop()
            d, bp = st[k]
            ins = D[vas[k]]
            d2, bp2 = self._stack_step(s, fl, k, ins, d, bp, ev)
            for kind, t in fl.exits.get(k, ()):
                if kind in ("tail", "fall") and d2 not in (None, 0):
                    ev(vas[k], "exit-with-delta", delta=d2, to=hx(t))
            new = (d2, bp2)
            for j in fl.succ[k]:
                old = st[j]
                if old is None:
                    st[j] = new
                    work.append(j)
                elif old != new:
                    merged = (old[0] if old[0] == d2 else None, old[1] if old[1] == bp2 else None)
                    if old[0] is not None and d2 is not None and old[0] != d2:
                        ev(vas[j], "merge-conflict", deltas=sorted({old[0], d2}))
                    if merged != old:
                        st[j] = merged
                        work.append(j)
        return list(events.values())

    def _stack_step(self, s, fl, k, ins: Ins, d, bp, ev):
        mn, ops, va = ins.mn, ins.ops, ins.va
        size = 2 if ins.pfx[2] == 0x66 else 4
        # memory operands that touch the return slot (offsets relative to the entry esp)
        if mn not in ("lea", "nop") and not mn.startswith("prefetch"):
            for o in ops:
                if o[0] != "m" or o[5] is not None:
                    continue
                off = None
                if o[4] == "esp" and d is not None:
                    off = d + _s32(o[7]) + (size if mn == "pop" else 0)
                elif o[4] == "ebp" and bp is not None:
                    off = bp + _s32(o[7])
                if off is not None and off < 4 and off + max(o[1], 1) > 0:
                    ev(va, "write-ret-slot" if o[2] & 2 else "read-ret-slot", insn=ins.text)
        if mn == "lea" and ops[1][0] == "m" and ops[1][4] == "esp" and ops[1][5] is None and d is not None \
                and d + _s32(ops[1][7]) == 0 and ops[0][3] != "esp":
            ev(va, "addr-of-ret-slot", insn=ins.text)
        if mn == "push":
            return (None if d is None else d - size), bp
        if mn == "pop":
            if d is not None and d >= 0:
                ev(va, "pop-ret-slot", delta=d, insn=ins.text)
            nd = None if d is None else d + size
            if ops and ops[0][0] == "r":
                if ops[0][3] == "esp":
                    ev(va, "esp-load", insn=ins.text)
                    return None, bp
                if ops[0][3] == "ebp":
                    bp = None
            return nd, bp
        if mn in ("pushal", "pushad", "pusha"):
            return (None if d is None else d - 8 * size), bp
        if mn in ("popal", "popad", "popa"):
            if d is not None and d > -8 * size:
                ev(va, "popal-across-ret-slot", delta=d)
            return (None if d is None else d + 8 * size), None
        if mn in ("pushfd", "pushf"):
            return (None if d is None else d - size), bp
        if mn in ("popfd", "popf"):
            if d is not None and d >= 0:
                ev(va, "pop-ret-slot", delta=d, insn=ins.text)
            return (None if d is None else d + size), bp
        if mn == "call":
            if k in fl.exits and fl.exits[k][0][0] == "noreturn":
                return d, bp
            c = fl.calls.get(k)
            pop = None
            if c and c[0] == "fn" and len(c[1]) == 1 and c[1][0] in self.eh_prolog:
                # __EH_prolog leaves state, handler and the previous link pushed (-16, its own
                # return slot re-used for the saved ebp) and ebp pointing at the saved ebp
                return (None if d is None else d - 16), (None if d is None else d - 4)
            if c and c[0] == "fn" and len(c[1]) == 1 and c[1][0] in self.stack_probes:
                p = self.D.get(fl.vas[k - 1]) if k else None
                pop = (-p.ops[1][3] if p is not None and p.mn == "mov" and p.ops[0][0] == "r"
                       and p.ops[0][3] == "eax" and p.ops[1][0] == "i" else None)
            elif c and c[0] == "fn" and len(c[1]) == 1:
                pop = self._callee_pop(c[1][0])
            elif c and c[0] == "fn":
                pops = {self._callee_pop(t) for t in c[1]}
                pop = pops.pop() if len(pops) == 1 else None
            else:
                pop = "est"
            if pop == "est":
                # import or indirect callee: cdecl when the caller cleans up right after the
                # call; otherwise the callee's pop is unknown and so is the delta (until a
                # frame-pointer restore makes it known again). Guessing from the pushes
                # before the call miscounts saved registers as arguments.
                nxt = self.D.get(fl.vas[k + 1]) if k + 1 < len(fl.vas) else None
                if nxt is not None and nxt.mn == "add" and nxt.ops[0][0] == "r" and nxt.ops[0][3] == "esp":
                    pop = 0
                else:
                    pop = None
            if pop is None and d is not None:
                self.stack_unknown.add(s)
            return (None if d is None or pop is None else d + pop), bp
        if mn in ("ret", "retf"):
            if d not in (None, 0):
                ev(va, "ret-with-delta", delta=d)
            return d, bp
        if mn == "enter":
            nd = None if d is None else d - 4
            return (None if nd is None else nd - ops[0][3]), nd
        if mn == "leave":
            return (None if bp is None else bp + 4), None
        esp_w = any(o[0] == "r" and o[3] == "esp" and o[2] & 2 for o in ops)
        ebp_w = any(o[0] == "r" and o[3] == "ebp" and o[2] & 2 for o in ops)
        if esp_w:
            src = ops[1] if len(ops) > 1 else None
            if mn in ("add", "sub") and src and src[0] == "i" and ops[0][3] == "esp":
                return (None if d is None else d + (src[3] if mn == "add" else -src[3])), bp
            if mn == "mov" and src and src[0] == "r" and src[3] == "ebp":
                return bp, bp
            if mn == "lea" and src and src[0] == "m" and src[5] is None and src[4] in ("ebp", "esp"):
                ref = bp if src[4] == "ebp" else d
                return (None if ref is None else ref + _s32(src[7])), bp
            if mn == "and":
                ev(va, "esp-align", insn=ins.text)
                return None, bp
            ev(va, "esp-load", insn=ins.text)
            return None, (None if ebp_w else bp)
        if ebp_w:
            if mn == "mov" and len(ops) == 2 and ops[1][0] == "r" and ops[1][3] == "esp":
                return d, d
            return d, None
        return d, bp

    # ------------------------------------------------------------------ (e) non-local control
    def nonlocal_control(self) -> dict:
        D = self.D
        out: dict = {}
        # esp stored to memory (setjmp-like saves; VC6 EH frames keep esp at [ebp-0x10])
        saves = []
        for va in sorted(D):
            i = D[va]
            if (i.mn == "mov" and len(i.ops) == 2 and i.ops[0][0] == "m" and i.ops[1][0] == "r"
                    and i.ops[1][3] == "esp" and i.ops[0][3] != "fs"):
                m = i.ops[0]
                where = ("global" if m[4] is None and m[5] is None else
                         "frame" if m[4] in ("esp", "ebp") else "buffer")
                saves.append({"site": hx(va), "func": hx(self.owner[va]), "region": self.short_region(va),
                              "insn": i.text, "where": where, "slot": hx(m[7]) if where == "global" else None})
        out["esp_saves"] = saves
        # esp loaded from memory/registers (longjmp-like), with the transfer that follows
        loads = []
        for s, evs in self.stack.items():
            for e in evs:
                if e["event"] != "esp-load":
                    continue
                va = int(e["site"], 16)
                i = D[va]
                src = next((o for o in i.ops[1:] if o[0] == "m"), None) if len(i.ops) > 1 else None
                slot = src[7] if src and src[4] is None and src[5] is None else None
                loads.append({"site": e["site"], "func": hx(s), "region": self.short_region(va), "insn": i.text,
                              "slot": hx(slot), "then": self._transfer_after(s, va)})
        out["esp_loads"] = loads
        global_saves = {int(x["slot"], 16) for x in saves if x["slot"]}
        readers = collections.defaultdict(list)
        for va, i in D.items():
            for o in i.ops:
                if o[0] == "m" and o[4] is None and o[5] is None and o[7] in global_saves and not o[2] & 2:
                    readers[o[7]].append(hx(va))
        for x in saves:
            if x["slot"]:
                x["readers"] = readers.get(int(x["slot"], 16), [])
                if not x["readers"]:
                    self.hard_case("esp-save-never-read", int(x["site"], 16),
                                   f"{x['insn']} in {x['func']}: no instruction in any body reads {x['slot']}")
        for l in loads:
            if l["slot"] and int(l["slot"], 16) in global_saves:
                l["pairs_with_save"] = True
                self.notes[int(l["func"], 16)].add("longjmp-like")
                self.hard_case("nonlocal-jump", int(l["site"], 16),
                               f"{l['insn']} then {l['then']} (esp saved to {l['slot']} by "
                               + ", ".join(x["site"] for x in saves if x["slot"] == l["slot"]) + ")")
        for x in saves:
            if x["slot"]:
                self.notes[int(x["func"], 16)].add("setjmp-like")
        # jmp_buf savers and restorers (CRT _setjmp3 / longjmp): see jmpbufs()
        jl = {x["esp_load"] for x in self.longjmps}
        for l in loads:
            if l["site"] in jl:
                l["longjmp"] = True
        for x in saves:
            x["jmpbuf_saver"] = int(x["func"], 16) in self.setjmps and x["where"] != "global"
        out["jmpbuf"] = {"savers": list(self.setjmps.values()), "restorers": self.longjmps}
        for rec in self.setjmps.values():
            where = ("its return address at +{:#x} of the buffer in its first argument; returns twice at "
                     .format(rec["ret_slot"]) if rec["kind"] == "setjmp" else
                     "a resume address at {}{:+#x} of a record; resumes at ".format(rec["base"], rec["ret_slot"]))
            self.hard_case("setjmp-saver", int(rec["func"], 16),
                           f"saves esp at {rec.get('base', '')}{rec['esp_slot']:+#x} and " + where
                           + (", ".join(f"{x['addr']} (in {x['func']}, {x['class']})" for x in rec["landings"])
                              or "no call site"))
        for rec in self.longjmps:
            self.hard_case("nonlocal-jump", int(rec["site"], 16),
                           f"longjmp-like in {rec['func']}: esp from [r+{rec['esp_slot']:#x}] ({rec['esp_load']}), jmp "
                           f"[r+{rec['ret_slot']:#x}]; pairs with {', '.join(rec['pairs_with']) or 'no saver'}; lands at "
                           f"{', '.join(rec['landings']) or 'unknown'}")
        # SEH / C++ EH
        out["seh"] = self._seh()
        # stack-discipline events, grouped
        groups = collections.defaultdict(list)
        for s, evs in self.stack.items():
            for e in evs:
                groups[e["event"]].append({"func": hx(s), **e})
        out["stack_events"] = {k: v for k, v in sorted(groups.items())}
        for kind in ("popal-across-ret-slot", "pop-ret-slot", "write-ret-slot", "ret-with-delta",
                     "exit-with-delta", "addr-of-ret-slot"):
            for e in groups.get(kind, []):
                s = int(e["func"], 16)
                self.notes[s].add(kind)
        out["functions_with_delta_lost_after_call"] = len(self.stack_unknown)
        return out

    def _transfer_after(self, s: int, va: int) -> str | None:
        vas = self.vas[s]
        k = self.flow[s].idx[va]
        for j in range(k + 1, min(len(vas), k + 10)):
            i = self.D[vas[j]]
            if i.grp & (G_CALL | G_JUMP | G_RET) or i.mn.startswith("j"):
                tg = ""
                if i.ops and i.ops[0][0] == "m" and i.ops[0][4] is None and i.ops[0][5] is None:
                    t = sorted(self._global_targets(i.ops[0][7]))
                    tg = " -> " + ",".join(hx(x) for x in t) if t else ""
                return f"{hx(vas[j])}: {i.text}{tg}"
        return None

    def _seh(self) -> dict:
        D = self.D
        links, unlinks, reads = [], [], []
        handlers = collections.Counter()
        frame_handler = collections.Counter()
        scopes: dict[int, list[int]] = {}
        for va in sorted(D):
            i = D[va]
            for o in i.ops:
                if o[0] == "m" and o[3] == "fs" and o[4] is None and o[5] is None and o[7] == 0:
                    s = self.owner[va]
                    if o[2] & 2:
                        src = i.ops[1] if len(i.ops) > 1 else None
                        if src and src[0] == "r" and src[3] == "esp" and s in self.eh_prolog:
                            pass                # linked on behalf of each caller (below)
                        elif src and src[0] == "r" and src[3] == "esp":
                            h, scope = self._seh_handler(s, va)
                            links.append({"site": hx(va), "func": hx(s), "handler": hx(h), "scopetable": hx(scope)})
                            if h:
                                handlers[h] += 1
                                if scope:
                                    scopes.setdefault(h, []).append(scope)
                        else:
                            unlinks.append(hx(va))
                        self.notes[s].add("seh")
                    else:
                        reads.append(hx(va))
            # ``mov eax, H; call __EH_prolog``: the caller's frame, linked inside the helper
            t = i.target() if i.mn == "call" else None
            if t in self.eh_prolog:
                s = self.owner[va]
                h = self._eax_before(s, va)
                links.append({"site": hx(va), "func": hx(s), "handler": hx(h), "scopetable": None,
                              "via": f"__EH_prolog {hx(t)}"})
                if h:
                    handlers[h] += 1
                self.notes[s].add("seh")
        # handler shapes: C++ EH (mov eax, FuncInfo; jmp __CxxFrameHandler), SEH3 (scopetable)
        cxx, seh3, other = [], [], []
        funclets: dict[int, str] = {}
        continuations: dict[int, int] = {}          # continuation -> catch funclet
        stub_fi: dict[int, int] = {}                # C++ EH stub -> FuncInfo
        for h, n in sorted(handlers.items()):
            st = self._cxx_stub(h)
            if st:
                fi_addr, fh = st
                frame_handler[fh] += 1
                stub_fi[h] = fi_addr
                fi = self._funcinfo(fi_addr)
                cxx.append({"handler": hx(h), "links": n, "funcinfo": hx(fi_addr),
                            **({k: v for k, v in fi.items() if k in ("max_state", "n_try")} if fi else {"funcinfo_valid": False})})
            elif h in scopes:
                for sc in scopes[h]:
                    for flt, hnd in self._scopetable(sc):
                        if flt:
                            funclets[flt] = "seh-filter"
                        funclets[hnd] = "seh-handler"
                seh3.append({"handler": hx(h), "links": n, "scopetables": len(set(scopes[h]))})
            else:
                other.append({"handler": hx(h), "links": n})
        # every FuncInfo stub in the code, linked or not: one no frame links is a frame this
        # scan misses (its funclets are counted all the same)
        unlinked = []
        for va in sorted(D):
            if va in stub_fi:
                continue
            st = self._cxx_stub(va)
            if st and st[1] in frame_handler and self._funcinfo(st[0]):
                stub_fi[va] = st[0]
                unlinked.append(va)
                self.hard_case("eh-stub-unlinked", va, f"C++ EH stub (FuncInfo {hx(st[0])}) that no frame "
                               f"link found by the catalog uses")
        n_actions = n_catch_slots = 0
        tries = []
        for h, fi_addr in sorted(stub_fi.items()):
            fi = self._funcinfo(fi_addr)
            if not fi:
                continue
            n_actions += len(fi["unwind_actions"])
            for a in fi["unwind_actions"]:
                funclets.setdefault(a, "unwind")
            for c in fi["catch_handlers"]:
                n_catch_slots += 1
                funclets[c] = "catch"
                for x in self._catch_continuations(c):
                    continuations[x] = c
            if fi["n_try"]:
                users = sorted({l["func"] for l in links if l["handler"] == hx(h)})
                tries.append({"stub": hx(h), "funcinfo": hx(fi_addr), "func": ", ".join(users) or None,
                              "n_try": fi["n_try"], "catch_handlers": [hx(c) for c in fi["catch_handlers"]]})
        self.nonlocal_cont = set(continuations)
        missing = sorted(a for a in funclets if a not in self.entry_set)
        for a in missing:
            self.hard_case("eh-funclet-not-entry", a, f"{funclets[a]} funclet is not a ledger entry ({self.code_class(a)})")
        for c, f in sorted(continuations.items()):
            self.hard_case("catch-continuation", c, f"catch funclet {hx(f)} resumes here ({self.code_class(c)} "
                           f"of {hx(self.owner.get(c))}): a non-local landing")
        cont_cls = collections.Counter(self.code_class(c) for c in continuations)
        return {"links": len(links), "unlinks": len(unlinks), "reads": len(reads),
                "functions_with_frames": len({l["func"] for l in links}),
                "links_via_eh_prolog": sum(1 for l in links if l.get("via")),
                "eh_prolog_helpers": [hx(a) for a in sorted(self.eh_prolog)],
                "cxx_handlers": len(cxx), "cxx_stubs_total": len(stub_fi), "cxx_stubs_unlinked": [hx(a) for a in unlinked],
                "seh3_handlers": len(seh3), "other_handlers": other,
                "frame_handlers": {hx(a): n for a, n in frame_handler.items()},
                "funclets": {"unwind": sum(1 for v in funclets.values() if v == "unwind"),
                             "unwind_actions": n_actions,
                             "catch": sum(1 for v in funclets.values() if v == "catch"),
                             "catch_slots": n_catch_slots,
                             "seh_filter": sum(1 for v in funclets.values() if v == "seh-filter"),
                             "seh_handler": sum(1 for v in funclets.values() if v == "seh-handler"),
                             "not_entries": [hx(a) for a in missing]},
                "try_blocks": tries,
                "catch_continuations": {"n": len(continuations), "classes": dict(cont_cls),
                                        "addrs": [hx(c) for c in sorted(continuations)],
                                        "by_catch": {hx(c): hx(f) for c, f in sorted(continuations.items())}},
                "link_sites": links}

    def _cxx_stub(self, h: int) -> tuple[int, int] | None:
        """(FuncInfo, frame handler) of a C++ EH stub ``mov eax, FuncInfo; jmp __CxxFrameHandler``."""
        i0 = self.D.get(h) or self._decode1(h)
        i1 = self._decode1(h + i0.size) if i0 else None
        if (i0 and i1 and i0.mn == "mov" and len(i0.ops) == 2 and i0.ops[0][0] == "r" and i0.ops[0][3] == "eax"
                and i0.ops[1][0] == "i" and i1.mn == "jmp" and i1.target()):
            return i0.ops[1][3], i1.target()
        return None

    def _eax_before(self, s: int, va: int) -> int | None:
        """The code address loaded by ``mov eax, imm`` in the straight-line code just before va."""
        vas = self.vas[s]
        k = self.flow[s].idx[va]
        for j in range(k - 1, max(-1, k - 5), -1):
            i = self.D[vas[j]]
            if vas[j] + i.size != vas[j + 1]:
                return None
            if i.writes_reg("eax"):
                if i.mn == "mov" and i.ops[1][0] == "i" and self.in_text(i.ops[1][3]):
                    return i.ops[1][3]
                return None
        return None

    def _decode1(self, va: int) -> Ins | None:
        if va in self.D:
            return self.D[va]
        if not self.in_text(va):
            return None
        for i in self.md.disasm(self.b.read(va, 16), va, 1):
            return make_ins(i)
        return None

    def _seh_handler(self, s: int, va: int) -> tuple[int | None, int | None]:
        """The handler pushed in the prologue before ``mov fs:[0], esp`` (and the SEH3 scope
        table pushed just before it)."""
        vas = self.vas[s]
        k = self.flow[s].idx[va]
        pushes = []
        for j in range(k - 1, max(-1, k - 10), -1):
            i = self.D[vas[j]]
            if i.mn == "push" and i.ops and i.ops[0][0] == "i":
                pushes.append(i.ops[0][3])
        code = [p for p in pushes if self.in_text(p)]
        if not code:
            return None, None
        h = code[0]
        after = pushes[pushes.index(h) + 1:]
        scope = after[0] if after and self.in_data(after[0]) else None
        return h, scope

    def _funcinfo(self, fi: int) -> dict | None:
        b = self.b
        if not self.in_data(fi) or b.u32(fi) != 0x19930520:
            return None
        max_state, p_unwind, n_try, p_try = b.u32(fi + 4), b.u32(fi + 8), b.u32(fi + 12), b.u32(fi + 16)
        if max_state > 4096 or n_try > 1024:
            return None
        acts = []
        for k in range(max_state):
            a = b.u32(p_unwind + 8 * k + 4)
            if a and self.in_text(a):
                acts.append(a)
        catches = []
        for t in range(n_try):
            base = p_try + 20 * t
            n_c, p_h = b.u32(base + 12), b.u32(base + 16)
            for c in range(min(n_c, 64)):
                a = b.u32(p_h + 16 * c + 12)
                if self.in_text(a):
                    catches.append(a)
        return {"max_state": max_state, "n_try": n_try, "unwind_actions": acts, "catch_handlers": catches}

    def _catch_continuations(self, h: int) -> set[int]:
        """A VC6 catch funclet returns the address to resume at: ``mov eax, imm; ret``."""
        f = self.bodies.get(h) or self.an.explore(h)
        out = set()
        for va in sorted(f.insns):
            i = self.D.get(va) or self._decode1(va)
            if i and i.mn == "mov" and len(i.ops) == 2 and i.ops[0][0] == "r" and i.ops[0][3] == "eax" \
                    and i.ops[1][0] == "i" and self.in_text(i.ops[1][3]):
                nx = self.D.get(va + i.size) or self._decode1(va + i.size)
                if nx and nx.mn == "ret":
                    out.add(i.ops[1][3])
        return out

    def _scopetable(self, st: int) -> list[tuple[int, int]]:
        out = []
        for k in range(32):
            prev, flt, hnd = self.b.u32(st + 12 * k), self.b.u32(st + 12 * k + 4), self.b.u32(st + 12 * k + 8)
            if not (prev == 0xFFFFFFFF or prev < k) or not self.in_text(hnd) or (flt and not self.in_text(flt)):
                break
            out.append((flt, hnd))
        return out

    # ------------------------------------------------------------------ (f) overlap
    def overlaps(self) -> dict:
        D = self.D
        mid_entries = []
        for s in self.entries:
            c = self.covering(s)
            if c is not None:
                mid_entries.append({"entry": hx(s), "inside": hx(c.va), "insn": c.text, "owner": hx(self.owner[c.va]),
                                    "kind": self.rows[s]["kind"], "state": self.rows[s]["state"],
                                    "source": self.rows[s]["source"]})
                self.notes[s].add("mid-insn-entry")
        pairs = collections.defaultdict(list)
        for va, owners in self.shared.items():
            pairs[tuple(sorted(owners))].append(va)
        shared = [{"funcs": [hx(a) for a in k], "n_insn": len(v), "first": hx(min(v)), "last": hx(max(v))}
                  for k, v in sorted(pairs.items(), key=lambda kv: -len(kv[1]))]
        for k in pairs:
            for a in k:
                self.notes[a].add("shared-code")
        # direct branches whose target is not an instruction boundary
        into_insn = []
        for va, i in D.items():
            t = i.target()
            if t is not None and self.in_text(t) and t not in D:
                c = self.covering(t)
                if c is not None:
                    into_insn.append({"site": hx(va), "target": hx(t), "inside": hx(c.va), "insn": c.text})
        # references from in-scope code to the out-of-scope wrapper sections
        oos_refs = []
        for va, i in D.items():
            for o in i.ops:
                x = o[3] if o[0] == "i" else (o[7] if o[0] == "m" else None)
                if x and any(sec.va <= x < sec.end for sec in self.oos):
                    oos_refs.append({"site": hx(va), "insn": i.text})
        return {"mid_insn_entries": mid_entries, "off_linear_decode_entries": self.off_linear_entries(),
                "shared": shared,
                "shared_insns": len(self.shared),
                "fall_into_entry": [{"from": hx(a), "site": hx(b), "into": hx(c)} for a, b, c in self.fall_into],
                "cond_tail_into_entry": len(self.cond_tails),
                "noncode_rows_in_bodies": self._absorbed(),
                "branch_into_insn": into_insn, "refs_to_out_of_scope_sections": oos_refs}

    def off_linear_entries(self) -> list[dict]:
        """Pointer- or gap-seeded entries that a linear decode from the closest decoded
        instruction before them steps over mid-instruction: likely false starts in dead code
        (0x43021c sits inside ``cmp ax, 0x400`` at 0x43021b, in code 0x42ff39 never reaches;
        its "pop of its own return slot" is the second of two balanced pops)."""
        out = []
        starts = sorted(self.D)
        tables = sorted((int(r["table"], 16), int(r["table"], 16) + 4 * r["n"]) for r in self.tables
                        if r["section"] == ".text")
        for s in self.entries:
            if self.rows[s]["source"] not in ("data-ptr", "imm-ptr", "gap") or s % 16 == 0:
                continue                    # a 16-aligned start is the compiler's: trust it
            k = bisect.bisect_left(starts, s) - 1
            if k < 0 or s - starts[k] > 256:
                continue
            a = starts[k]
            if any(t0 < s and t1 > a for t0, t1 in tables):
                continue                    # a switch table lies in between: linear decode is meaningless
            for i in self.md.disasm(self.b.read(a, s - a + 16), a):
                if i.address == s:
                    break
                if i.address < s < i.address + i.size:
                    out.append({"entry": hx(s), "inside": hx(i.address), "insn": f"{i.mnemonic} {i.op_str}",
                                "decoded_from": hx(a), "source": self.rows[s]["source"],
                                "state": self.rows[s]["state"], "refs": dict(self.refs.get(s, {}))})
                    self.notes[s].add("off-linear-decode")
                    break
                if i.address > s:
                    break
        return out

    def _absorbed(self) -> list[dict]:
        """Non-code ledger rows whose start is an instruction of some code body. "fragment:
        interior of FUN_x" rows absorbed by x are expected; junk/padding rows reached from a
        referenced function contradict the triage."""
        out = []
        for a in self.noncode:
            if a not in self.D:
                continue
            owner = self.owner[a]
            why = self.rows[a]["why"] or ""
            out.append({"row": hx(a), "kind": self.rows[a]["kind"], "absorbed_by": hx(owner),
                        "owner_kind": self.rows[owner]["kind"], "owner_state": self.rows[owner]["state"],
                        "owner_source": self.rows[owner]["source"],
                        "owner_referenced": bool(self.refs.get(owner)),
                        # the triage names the body it belongs to ("inside reachable fn 45fb70",
                        # "case body of the switch at .. in 0x528971", "interior of FUN_..")
                        "expected": "interior of" in why or f"{owner:x}" in why.lower(),
                        "why": why[:110]})
        return out

    # ------------------------------------------------------------------ (g) form census
    def census(self) -> dict:
        D = self.D
        by_region: dict[str, collections.Counter] = collections.defaultdict(collections.Counter)
        legacy: dict[str, collections.Counter] = collections.defaultdict(collections.Counter)
        for va, i in D.items():
            r = self.short_region(va)
            by_region[r][i.form] += 1
            legacy[r][i.lform] += 1
        whole = collections.Counter()
        whole_l = collections.Counter()
        for r in by_region:
            whole.update(by_region[r])
            whole_l.update(legacy[r])

        def cover(c: collections.Counter) -> dict:
            tot = sum(c.values())
            acc, k99 = 0, None
            ranked = c.most_common()
            for k, (_, n) in enumerate(ranked, 1):
                acc += n
                if k99 is None and acc >= 0.99 * tot:
                    k99 = k
            return {"instructions": tot, "forms": len(c), "forms_99": k99, "forms_100": len(c)}

        regions = {r: cover(c) for r, c in sorted(by_region.items())}
        return {
            "definition": "mnemonic (capstone, incl. rep/repne) + prefix tokens {lock,rep,seg,o16,a16} + operand "
                          "kinds/sizes: r8/r16/r32, m8..m128 (m = unsized), imm<bits> (capstone's operand "
                          "size, i.e. after sign extension), st, mm, xmm, sreg",
            "whole": cover(whole), "R1": regions.get("R1"), "by_region": regions,
            "legacy_key": {"definition": "build/research/recomp/forms.py key: (mnemonic, r/i/m kinds, sizes)",
                           "whole": cover(whole_l), "R1": cover(legacy.get("R1", collections.Counter()))},
            "forms_R1": [[f, n] for f, n in by_region.get("R1", collections.Counter()).most_common()],
            "forms_whole": [[f, n] for f, n in whole.most_common()],
            "only_outside_R1": sorted(set(whole) - set(by_region.get("R1", ()))),
        }

    # ------------------------------------------------------------------ (h) (i) (j)
    def special_sites(self) -> dict:
        D = self.D
        simd = collections.defaultdict(lambda: collections.Counter())
        fpu_ctl, text_rw, cpuid = [], [], []
        mem_writes: list[tuple[int, int, int]] = []    # (absolute address, size, writer site)
        for va in sorted(D):
            i = D[va]
            mn = i.mn
            regs = {o[3][:2] if o[3].startswith("mm") else o[3][:3] for o in i.ops if o[0] == "r"}
            kind = None
            if i.grp & G_3DNOW or mn in ("femms", "prefetch", "prefetchw"):
                kind = "3dnow"
            elif "xmm" in regs or mn in ("ldmxcsr", "stmxcsr", "sfence", "lfence", "mfence") or mn.startswith("prefetcht") \
                    or mn == "prefetchnta" or (i.grp & G_SSE and "mm" not in regs):
                kind = "sse"
            elif "mm" in regs or i.grp & G_MMX or mn == "emms":
                kind = "mmx"
            elif mn in ("fxsave", "fxrstor"):
                kind = "fxsr"
            if kind:
                simd[self.owner[va]][kind] += 1
            if mn == "cpuid":
                cpuid.append(hx(va))
            if mn in ("fldcw", "fldenv", "frstor", "fxrstor", "fninit", "finit", "ldmxcsr"):
                o = i.ops[0] if i.ops else None
                static = o[7] if o and o[0] == "m" and o[4] is None and o[5] is None else None
                fpu_ctl.append({"site": hx(va), "func": hx(self.owner[va]), "region": self.short_region(va),
                                "insn": i.text, "slot": hx(static),
                                "file_value": (f"0x{struct.unpack('<H', self.b.read(static, 2))[0]:04x}"
                                               if static and mn == "fldcw" and self.in_image(static) else None)})
                self.notes[self.owner[va]].add("fpu-control")
            for o in i.ops:
                if o[0] != "m" or mn in ("lea", "nop") or mn.startswith("prefetch"):
                    continue
                if o[4] is None and o[5] is None and o[2] & 2:
                    mem_writes.append((o[7], max(o[1], 1), va))
                if o[3] is None and self.in_text(o[7]):
                    w = bool(o[2] & 2) and mn not in ("frstor", "fldenv", "fxrstor")
                    switch = va in self.jt_site or va in self.ct_site or va in self.byte_table_sites
                    text_rw.append({"site": hx(va), "func": hx(self.owner[va]), "region": self.short_region(va),
                                    "insn": i.text, "addr": hx(o[7]), "access": "write" if w else "read",
                                    "addressing": "absolute" if o[4] is None and o[5] is None else "indexed",
                                    "use": "switch-table" if switch else "data"})
        for f in fpu_ctl:
            if f["slot"]:
                a = int(f["slot"], 16)
                f["writers"] = [hx(w) for b0, n, w in mem_writes if b0 <= a < b0 + n][:12]
        # immediates pointing into .text that are not code (data-in-text bases: e.g. 0x5111c0)
        text_data_imms = [x for x in self.imms if x["target"] in ("unexplored", "mid-insn")]
        writes = [x for x in text_rw if x["access"] == "write"]
        for w in writes:
            self.hard_case("text-write", int(w["site"], 16), f"{w['insn']} writes .text at {w['addr']}")
        smc_imports = sorted({i for f in self.bodies.values() for i in f.imports
                              if i.split("!")[1] in ("VirtualProtect", "VirtualProtectEx", "WriteProcessMemory",
                                                     "FlushInstructionCache", "VirtualAlloc")})
        simd_funcs = {hx(s): dict(c) for s, c in sorted(simd.items())}
        for s in simd:
            self.notes[s].add("simd")
        return {
            "simd": {"functions": simd_funcs, "n_functions": len(simd),
                     "sites": {k: sum(c[k] for c in simd.values()) for k in ("mmx", "sse", "3dnow", "fxsr")},
                     "by_region": dict(collections.Counter(self.short_region(s) for s in simd)),
                     "cpuid_sites": cpuid},
            "fpu_control": fpu_ctl,
            "text_access": {"reads": [x for x in text_rw if x["access"] == "read"], "writes": writes,
                            "data_reads_by_address": self._text_data_tables(text_rw),
                            "imm_data_pointers": text_data_imms, "memory_imports": smc_imports},
        }

    def _text_data_tables(self, text_rw: list[dict]) -> list[dict]:
        """Data kept in .text and read at run time (not switch tables): the port must extract
        these as constants, since no .text bytes exist in it."""
        by = collections.defaultdict(list)
        for x in text_rw:
            if x["access"] == "read" and x["use"] == "data":
                by[x["addr"]].append(x["site"])
        return [{"addr": a, "region": self.short_region(int(a, 16)), "sites": v,
                 "decoded_as": self.code_class(int(a, 16))} for a, v in sorted(by.items())]

    # ------------------------------------------------------------------ (k) flags liveness
    def flags(self) -> dict:
        """Solve twice: ``copies=True`` counts every read (pushfd/lahf copy the flags somewhere,
        so the lifted code must materialise them), ``copies=False`` only conditional consumers
        (jcc/setcc/cmovcc/adc/sbb/...): the hazards are judged on the second."""
        full = self._flags(copies=True)
        self.fsum_all = self.fsum
        cond = self._flags(copies=False)
        self.fsum_cond = self.fsum
        # outputs again without propagating through call tables: a table's dispatcher passes the
        # liveness of all its callers to every slot, though a caller may select one slot only
        direct = self._flags(copies=False, tables=False)
        self.fsum_direct = self.fsum
        self.fsum = self.fsum_all
        for key in ("reads_after_import_call", "reads_after_unresolved_indirect_call"):
            seen = {x["site"] for x in direct[key]}
            for x in cond[key]:
                x["via_call_table_only"] = x["site"] not in seen
        cond_keys = ("functions_with_flags_in", "functions_with_flags_out", "flags_in_by_region",
                     "flags_out_by_region", "in_by_flag", "out_by_flag", "reads_after_import_call",
                     "reads_after_unresolved_indirect_call")
        full["conditional_only"] = {k: cond[k] for k in cond_keys}
        full["conditional_only"]["functions_with_flags_out_without_call_tables"] = direct["functions_with_flags_out"]
        full["note"] = ("top level counts every read of a flag, including pushfd/lahf copies; "
                        "conditional_only counts jcc/setcc/cmovcc/adc/sbb/rcl/rcr/fcmov consumers")
        return full

    def _flags(self, copies: bool, tables: bool = True) -> dict:
        """Interprocedural EFLAGS summaries.

        must[F]: flags F defines on every path to its returns; may[F]: flags it may define;
        fin[F]: flags read before F (or its callees) define them, with nothing live at F's
        returns (flags as an INPUT); out[F]: flags some caller reads after F returns, restricted
        to flags F may define (flags as an OUTPUT). Calls to imports and unresolved indirect calls
        clobber every flag; resolved call tables use their targets (``tables=False``: outputs are
        not passed into call-table targets). DF is tracked but reported separately: compiled
        code relies on the ABI's DF=0 instead of setting it."""
        E = self.entries
        must = {s: ALL_FLAGS for s in E}
        may = {s: 0 for s in E}
        fin = {s: 0 for s in E}
        callers = collections.defaultdict(set)
        for s in E:
            fl = self.flow[s]
            for c in fl.calls.values():
                if c[0] == "fn":
                    for t in c[1]:
                        if t in self.entry_set:
                            callers[t].add(s)
            for xs in fl.exits.values():
                for kind, t in xs:
                    if kind in ("tail", "fall") and t in self.entry_set:
                        callers[t].add(s)
        self.flag_callers = callers
        # phase A: callee summaries, worklist bottom-up
        work = collections.deque(reversed(E))
        queued = set(E)
        rounds = 0
        while work:
            s = work.popleft()
            queued.discard(s)
            rounds += 1
            m, y = self._must_may(s, must, may)
            live = self._liveness(s, 0, must, fin, copies)
            i = live[self.flow[s].entry]
            if (m, y, i) != (must[s], may[s], fin[s]):
                must[s], may[s], fin[s] = m, y, i
                for c in callers[s]:
                    if c not in queued:
                        queued.add(c)
                        work.append(c)
        # phase B: outputs, top-down
        out = {s: 0 for s in E}
        evidence = collections.defaultdict(list)        # callee -> [(site, flags)]
        after_import, after_indirect = [], []
        work = collections.deque(E)
        queued = set(E)
        while work:
            s = work.popleft()
            queued.discard(s)
            fl = self.flow[s]
            live = self._liveness(s, out[s], must, fin, copies)
            push = []
            for k, c in fl.calls.items():
                after = 0
                for j in fl.succ[k]:
                    after |= live[j]
                for kind, t in fl.exits.get(k, ()):
                    if kind == "fall" and t in self.entry_set:
                        after |= fin[t] | (out[s] & ~must[t])
                if not after & STATUS:
                    continue
                if c[0] == "fn" and not tables and fl.vas[k] in self.ct_site:
                    continue
                if c[0] == "fn":
                    for t in c[1]:
                        if t not in self.entry_set:
                            continue
                        add = after & may[t] & STATUS
                        if add:
                            if len(evidence[t]) < 6 and (fl.vas[k], add) not in evidence[t]:
                                evidence[t].append((fl.vas[k], add))
                            if add & ~out[t]:
                                out[t] |= add
                                push.append(t)
                elif c[0] == "imp":
                    after_import.append((fl.vas[k], c[1], after & STATUS))
                else:
                    after_indirect.append((fl.vas[k], after & STATUS))
            for k, xs in fl.exits.items():
                for kind, t in xs:
                    if kind in ("tail", "fall") and t in self.entry_set:
                        add = out[s] & may[t] & STATUS
                        if add & ~out[t]:
                            out[t] |= add
                            push.append(t)
            for t in push:
                if t not in queued:
                    queued.add(t)
                    work.append(t)
        # phase C: conditional reads of flags left undefined (intra-procedural)
        undef_reads = []
        if copies:
            for s in E:
                undef_reads.extend(self._undefined_reads(s))
        self.fsum = {"must": must, "may": may, "in": fin, "out": out, "evidence": evidence}
        n_in = sum(1 for s in E if fin[s] & STATUS)
        n_out = sum(1 for s in E if out[s])
        by_region_in = collections.Counter(self.short_region(s) for s in E if fin[s] & STATUS)
        by_region_out = collections.Counter(self.short_region(s) for s in E if out[s])
        dedupe = {}
        for va, imp, m in after_import:
            dedupe[va] = (imp, m)
        return {
            "phase_a_evaluations": rounds,
            "functions_with_flags_in": n_in, "functions_with_flags_out": n_out,
            "flags_in_by_region": dict(by_region_in), "flags_out_by_region": dict(by_region_out),
            "functions_reading_df_unset": sum(1 for s in E if fin[s] & DF),
            "functions_setting_df": [hx(s) for s in E if any(self.D[v].mn == "std" for v in self.vas[s])],
            "in_by_flag": {n: sum(1 for s in E if fin[s] & m) for n, m in _FLAG_NAMES},
            "out_by_flag": {n: sum(1 for s in E if out[s] & m) for n, m in _FLAG_NAMES},
            "reads_after_import_call": [{"site": hx(v), "import": i, "flags": flag_names(m)} for v, (i, m) in dedupe.items()],
            "reads_after_unresolved_indirect_call": [{"site": hx(v), "flags": flag_names(m)} for v, m in after_indirect],
            "undefined_flag_reads": undef_reads,
        }

    def _call_effect(self, c, must, fin):
        if c[0] == "fn" and c[1]:
            ts = [t for t in c[1] if t in self.entry_set]
            if ts:
                u, kill = 0, ALL_FLAGS
                for t in ts:
                    u |= fin[t]
                    kill &= must[t]
                return u, kill
        return 0, ALL_FLAGS

    def _call_kill(self, c, must) -> int:
        if c[0] == "fn":
            ts = [t for t in c[1] if t in self.entry_set]
            if ts:
                k = ALL_FLAGS
                for t in ts:
                    k &= must[t]
                return k
        return ALL_FLAGS

    def _must_may(self, s: int, must: dict, may: dict) -> tuple[int, int]:
        fl, D = self.flow[s], self.D
        n = len(fl.vas)
        IN: list = [None] * n
        IN[fl.entry] = 0
        work = [fl.entry]
        at_exit = []
        y = 0
        while work:
            k = work.pop()
            c = fl.calls.get(k)
            if c:
                gen = self._call_kill(c, must)
            else:
                gen = D[fl.vas[k]].mdef
            o = IN[k] | gen
            for kind, t in fl.exits.get(k, ()):
                if kind == "ret":
                    at_exit.append(o)
                elif kind in ("tail", "fall") and t in self.entry_set:
                    at_exit.append(o | must[t])
                elif kind == "import":
                    at_exit.append(ALL_FLAGS)
            for j in fl.succ[k]:
                v = o if IN[j] is None else IN[j] & o
                if v != IN[j]:
                    IN[j] = v
                    work.append(j)
        for k, va in enumerate(fl.vas):
            if IN[k] is None:
                continue
            c = fl.calls.get(k)
            if c:
                if c[0] == "fn" and c[1]:
                    for t in c[1]:
                        y |= may.get(t, ALL_FLAGS)
                else:
                    y |= ALL_FLAGS
            else:
                y |= D[va].ydef
            for kind, t in fl.exits.get(k, ()):
                if kind in ("tail", "fall") and t in self.entry_set:
                    y |= may[t]
                elif kind == "import":
                    y |= ALL_FLAGS
        m = ALL_FLAGS
        for v in at_exit:
            m &= v
        return m, y

    def _liveness(self, s: int, ret_live: int, must: dict, fin: dict, copies: bool = True) -> list[int]:
        fl, D = self.flow[s], self.D
        n = len(fl.vas)
        live = [0] * n
        eff = []
        for k in range(n):
            c = fl.calls.get(k)
            if c:
                eff.append(self._call_effect(c, must, fin))
            else:
                i = D[fl.vas[k]]
                eff.append((0 if not copies and i.mn in _COPIES else i.use, i.mdef))
        exit_live = [0] * n
        for k, xs in fl.exits.items():
            v = 0
            for kind, t in xs:
                if kind == "ret":
                    v |= ret_live
                elif kind in ("tail", "fall") and t in self.entry_set:
                    v |= fin[t] | (ret_live & ~must[t])
            exit_live[k] = v
        changed = True
        while changed:
            changed = False
            for k in range(n - 1, -1, -1):
                o = exit_live[k]
                for j in fl.succ[k]:
                    o |= live[j]
                u, kill = eff[k]
                v = u | (o & ~kill)
                if v != live[k]:
                    live[k] = v
                    changed = True
        return live

    def _undefined_reads(self, s: int) -> list[dict]:
        fl, D = self.flow[s], self.D
        n = len(fl.vas)
        U: list = [None] * n
        U[fl.entry] = 0
        work = [fl.entry]
        hits = {}
        while work:
            k = work.pop()
            i = D[fl.vas[k]]
            u_in = U[k]
            if consumes_flags(i.mn) and i.use & u_in & STATUS:
                hits[fl.vas[k]] = i.use & u_in & STATUS
            if k in fl.calls:
                o = 0
            else:
                o = (u_in & ~(i.mdef & ~i.undef)) | i.undef
            for j in fl.succ[k]:
                v = o if U[j] is None else U[j] | o
                if v != U[j]:
                    U[j] = v
                    work.append(j)
        out = []
        for va, m in sorted(hits.items()):
            src = self._undef_source(fl, fl.idx[va], m)
            out.append({"site": hx(va), "func": hx(s), "region": self.short_region(va), "insn": D[va].text,
                        "flags": flag_names(m), "set_undefined_by": src})
        return out

    def _undef_source(self, fl: Flow, k: int, m: int) -> str | None:
        vas = fl.vas
        for j in range(k - 1, max(-1, k - 12), -1):
            i = self.D[vas[j]]
            if i.undef & m:
                return f"{hx(vas[j])}: {i.text}"
            if i.mdef & m:
                return None
        return None

    # ------------------------------------------------------------------ refs per entry
    def entry_refs(self) -> dict[int, collections.Counter]:
        refs: dict[int, collections.Counter] = collections.defaultdict(collections.Counter)
        for va, i in self.D.items():
            t = i.target()
            if t is not None and t in self.entry_set and t != self.owner[va]:
                refs[t]["call" if i.mn == "call" else ("jmp" if i.mn == "jmp" else "jcc")] += 1
        for a, site, t in self.fall_into:
            refs[t]["fall"] += 1
        for t, sites in self.data_ptr_targets.items():
            if t in self.entry_set:
                refs[t]["data"] += len(sites)
        for x in self.imms:
            t = int(x["value"], 16)
            if t in self.entry_set:
                refs[t]["imm"] += 1
        for r in self.tables:
            for t in r["targets"]:
                a = int(t, 16)
                if a in self.entry_set:
                    refs[a]["table"] += 1
        return refs

    # ------------------------------------------------------------------ driver
    def build(self) -> dict:
        # ~600k small objects that live for the whole run: the cyclic GC would rescan them
        # thousands of times (4x slower decoding); nothing here builds reference cycles.
        enabled = gc.isenabled()
        gc.disable()
        try:
            return self._build()
        finally:
            if enabled:
                gc.enable()

    def _build(self) -> dict:
        t = time.time()
        steps = [("load", self.load), ("explore", self.explore), ("decode", self.decode),
                 ("jump tables", self.jump_tables), ("extend", self.extend_bodies), ("cfg", self.flows), ("data pointers", self.data_pointers),
                 ("immediates", self.code_immediates), ("discover", self._discover_loop),
                 ("register-argument pointers", self.regarg_stores), ("jmp_buf", self.jmpbufs),
                 ("eh prolog", self.find_eh_prologs), ("indirect sites", self.indirect_sites),
                 ("stack", self.stack_events)]
        for name, fn in steps:
            t1 = time.time()
            fn()
            self.log(f"  {name}: {time.time() - t1:.1f}s")
        self.refs = self.entry_refs()
        t1 = time.time()
        runs = self._classify_runs()
        nonlocal_ = self.nonlocal_control()
        overlap = self.overlaps()
        census = self.census()
        special = self.special_sites()
        self.com = self.com_callbacks()
        self.log(f"  sections b/c/e/f/g/h-j: {time.time() - t1:.1f}s")
        t1 = time.time()
        flags = self.flags()
        self.log(f"  flags: {time.time() - t1:.1f}s")
        cat = self._assemble(runs, nonlocal_, overlap, census, special, flags, self.refs)
        cat["r1"] = region_profile(cat, "R1")
        cat["meta"]["build_seconds"] = round(time.time() - t, 1)
        return cat

    def _assemble(self, runs, nonlocal_, overlap, census, special, flags, refs) -> dict:
        fs = self.fsum
        entries = []
        for s in self.entries:
            if any(self.D[v].mn in DATA_LIKE for v in self.vas[s]):
                self.notes[s].add("data-like-insns")
        for s in self.entries:
            r = self.rows[s]
            rf = refs.get(s, collections.Counter())
            if not rf and s != self.b.entry:
                self.notes[s].add("unreferenced")
            rec = {"entry": hx(s), "end": hx(r["end_addr"]), "size": r["size"], "n_insn": len(self.vas[s]),
                   "region": (r["region"] or "?").split("-")[0], "kind": r["kind"], "state": r["state"],
                   "track": r["track"], "style": r["style"], "source": r["source"],
                   "ret_pop": self.ret_pop[s], "refs": dict(rf),
                   "flags_in": flag_names(fs["in"][s] & STATUS), "flags_out": flag_names(fs["out"][s]),
                   "flags_in_cond": flag_names(self.fsum_cond["in"][s] & STATUS),
                   "flags_out_cond": flag_names(self.fsum_cond["out"][s]),
                   "flags_must_def": flag_names(fs["must"][s] & STATUS),
                   "flags_may_def": flag_names(fs["may"][s] & STATUS),
                   "df_in": bool(fs["in"][s] & DF)}
            if s in self.names:
                rec["name"] = self.names[s]
            if r.get("ledger_kind"):
                rec["ledger_kind"] = r["ledger_kind"]
            if fs["evidence"].get(s):
                rec["flags_read_after_call_at"] = [f"{hx(v)}:{flag_names(m)}" for v, m in fs["evidence"][s]]
            if s in self.stack:
                rec["stack_events"] = self.stack[s]
            if self.notes.get(s):
                rec["notes"] = sorted(self.notes[s])
            entries.append(rec)
        noncode = [{"addr": hx(a), "kind": self.rows[a]["kind"], "region": (self.rows[a]["region"] or "?").split("-")[0],
                    "why": (self.rows[a]["why"] or "")[:120]} for a in self.noncode]
        self._collect_hard_cases(nonlocal_, overlap, special, flags, runs)
        counts = self._counts(entries, runs, nonlocal_, overlap, census, special, flags)
        return {
            "meta": {"tool": "gp4re.lift.catalog", "version": VERSION, "exe_sha256": self.sha,
                     "ledger_analyzed_at": self.analyzed_at,
                     "generated": _dt.datetime.now(_dt.timezone.utc).isoformat(timespec="seconds"),
                     "text": [hx(self.t0), hx(self.t1)],
                     "out_of_scope_sections": [s.name for s in self.oos],
                     "entry_point": hx(self.b.entry)},
            "counts": counts,
            "entries": entries,
            "non_code_rows": noncode,
            "size_mismatch_causes": {k: [hx(a) for a in v] for k, v in self.size_causes.items()},
            "jump_tables": self.tables,
            "bodies_extended_through_tables": self.extended,
            "unlisted_entries": self.discovered,
            "data_code_pointers": {"tables": runs, "aligned": len(self.ptr_aligned),
                                   "text_range_integers": dict(self.ptr_text_ints),
                                   "unaligned_entry_values": [{"at": hx(a), "value": hx(v)} for a, v in self.ptr_unaligned]},
            "code_immediates": self.imms,
            "com_method_callbacks": self.com,
            "indirect_sites": self.indirect,
            "nonlocal": nonlocal_,
            "overlap": overlap,
            "forms": census,
            "simd": special["simd"],
            "fpu_control": special["fpu_control"],
            "text_access": special["text_access"],
            "flags": flags,
            "indirect_targets": self._indirect_targets(),
            "hard_cases": self.hard,
        }

    def _indirect_targets(self) -> dict:
        """Every code address control can reach other than by a direct branch: the lifted
        program's dispatcher must map each of them. Non-entry targets need their own entry."""
        src = collections.defaultdict(set)
        for va, v, c, sec in self.ptr_aligned:
            src[v].add("data")
        for x in self.imms:
            if x["use"] not in ("arith",) and x["target"] in ("entry", "internal"):
                src[int(x["value"], 16)].add("imm")
        cases = set()
        for r in self.tables:
            s = int(r["func"], 16)
            for t in r["targets"]:
                a = int(t, 16)
                if r["kind"] == "jmp" and a in self.bodies[s].insns:
                    cases.add(a)            # a switch case of the dispatching body: lifted as a switch
                else:
                    src[a].add(r["kind"] + "-table")
        for c in self.nonlocal_cont:
            src[c].add("catch-continuation")
        for c in self.setjmp_landings:
            src[c].add("setjmp-landing")
        for g, vals in self.gptr_stores.items():
            for v in vals:
                src[v].add("global-fnptr")
        cls = collections.Counter()
        non_entry = []
        for t, ss in sorted(src.items()):
            k = self.code_class(t)
            cls[k] += 1
            if k != "entry":
                non_entry.append({"addr": hx(t), "class": k, "via": sorted(ss), "owner": hx(self.owner.get(t))})
        return {"n": len(src), "classes": dict(cls), "switch_cases": len(cases),
                "note": "data pointers and immediates include coincidental integers; 'internal' targets "
                        "reached from data need a mid-function entry in the lifted program",
                "non_entry": non_entry}

    def _collect_hard_cases(self, nonlocal_, overlap, special, flags, runs) -> None:
        for r in self.tables:
            if not r["n"]:
                self.hard_case("table-unresolved", int(r["site"], 16),
                               f"{r['kind']} through table {r['table']} in {r['func']}: no bound on the index and "
                               f"its first slot is not code; the dispatch stays unresolved")
            elif r["non_code_slots"]:
                bad = {c: n for c, n in r["target_classes"].items() if c not in ("entry", "internal")}
                self.hard_case("table-slot-not-code", int(r["site"], 16),
                               f"{r['kind']} table {r['table']} (n={r['n']}, bound {r['bound']}): slots "
                               f"{r['non_code_slots']} are {bad}; the index never takes those values or the bound is wrong")
        for a, t in self.ledger_tables_missed:
            what = f"an instruction of {hx(self.owner[t])}" if t in self.D else self.code_class(t)
            self.hard_case("ledger-table-unmatched", a, f"ledger jtable {hx(t)} (n={self.db_jtables[(a, t)]}) is "
                           f"not used by any indirect jmp/call; the address is {what}")
        for d in self.discovered:
            lr = d["ledger_row"]
            self.hard_case("unlisted-entry", int(d["entry"], 16),
                           (f"ledger row of kind {lr['kind']} ({lr['state']}: {lr['why']}) is code" if lr else
                            "code with no ledger row") + f", reached via {d['via']}; added as a lift entry "
                           f"({d['n_insn']} instructions)")
        for e in overlap["mid_insn_entries"]:
            self.hard_case("mid-insn-entry", int(e["entry"], 16),
                           f"entry starts inside {e['insn']} at {e['inside']} (owner {e['owner']}); "
                           f"kind={e['kind']} state={e['state']} source={e['source']}")
        for e in overlap["off_linear_decode_entries"]:
            self.hard_case("hint-off-linear-decode-entry", int(e["entry"], 16),
                           f"{e['source']}-seeded entry ({e['state']}, refs {e['refs'] or 'none'}) lies inside "
                           f"`{e['insn']}` at {e['inside']} when decoding linearly from {e['decoded_from']}: "
                           f"likely a false start")
        for e in overlap["noncode_rows_in_bodies"]:
            if not e["expected"]:
                # an unreferenced gap-seeded entry absorbing junk is junk itself (the triage left
                # the entry in); a referenced owner means the row really is reachable code
                cat = "noncode-row-is-code" if e["owner_referenced"] else "junk-entry-into-noncode-row"
                self.hard_case(cat, int(e["row"], 16),
                               f"ledger row ({e['kind']}) is an instruction of {e['absorbed_by']} "
                               f"({e['owner_kind']}, {e['owner_state']}, source {e['owner_source']}): {e['why']}")
        for e in overlap["branch_into_insn"]:
            o = self.owner[int(e["site"], 16)]
            self.hard_case("branch-into-insn", int(e["site"], 16),
                           f"in {hx(o)} ({self.rows[o]['kind']}, source {self.rows[o]['source']}, "
                           f"refs {dict(self.refs.get(o, {}))}): target {e['target']} inside {e['insn']} at {e['inside']}")
        for e in overlap["refs_to_out_of_scope_sections"]:
            self.hard_case("out-of-scope-ref", int(e["site"], 16), e["insn"])
        for kind in ("popal-across-ret-slot", "pop-ret-slot", "write-ret-slot", "ret-with-delta",
                     "exit-with-delta", "addr-of-ret-slot"):
            for e in nonlocal_["stack_events"].get(kind, []):
                s = int(e["func"], 16)
                self.hard_case(kind, int(e["site"], 16),
                               f"in {e['func']} ({self.rows[s]['kind']}, {self.rows[s]['state']}, source "
                               f"{self.rows[s]['source']}, refs {dict(self.refs.get(s, {})) or 'none'}): "
                               + ", ".join(f"{k}={v}" for k, v in e.items() if k not in ("site", "event", "func")))
        for e in nonlocal_["stack_events"].get("esp-load", []):
            self.hard_case("esp-load", int(e["site"], 16), f"in {e['func']}: {e.get('insn')}")
        for x in self.indirect:
            if x["class"] in ("reg", "other") and x["kind"] == "jmp":
                self.hard_case("unresolved-indirect-jmp", int(x["site"], 16), f"{x['insn']} in {x['func']}")
        tbl = " (only through a call table, whose dispatcher passes every caller's liveness to every slot: "               "possible, not proven)"
        for x in flags["conditional_only"]["reads_after_import_call"]:
            self.hard_case("flags-after-import" + ("-via-call-table" if x["via_call_table_only"] else ""),
                           int(x["site"], 16), f"{x['import']}: a conditional later reads {x['flags']} with no "
                           f"redefinition in between" + (tbl if x["via_call_table_only"] else ""))
        for x in flags["conditional_only"]["reads_after_unresolved_indirect_call"]:
            self.hard_case("flags-after-indirect-call" + ("-via-call-table" if x["via_call_table_only"] else ""),
                           int(x["site"], 16), f"a conditional reads {x['flags']} produced by an unresolved "
                           f"indirect callee" + (tbl if x["via_call_table_only"] else ""))

    def _counts(self, entries, runs, nonlocal_, overlap, census, special, flags) -> dict:
        by_region = collections.Counter(e["region"] for e in entries)
        by_kind = collections.Counter(e["kind"] for e in entries)
        by_state = collections.Counter(e["state"] for e in entries)
        ind = collections.Counter((x["kind"], x["class"]) for x in self.indirect)
        imm_use = collections.Counter(x["use"] for x in self.imms if x["target"] in ("entry", "internal"))
        code_imms = [x for x in self.imms if x["target"] in ("entry", "internal")]
        # only APIs that take code count as callbacks; a code-valued argument to anything else is a
        # coincidental integer (CreatePen's COLORREF 0x404040 equals the R1 entry 0x404040)
        to_imp = [x.get("callee") for x in code_imms if x.get("to") == "import"]
        to_imp += [x["consumer"] for x in code_imms if x.get("consumer")]
        imp_cb = collections.Counter(n for n in to_imp if n.split("!")[1] in CALLBACK_APIS)
        imp_other = collections.Counter(n for n in to_imp if n.split("!")[1] not in CALLBACK_APIS)
        fn_cb = collections.Counter(f"{x['callee']} ({x.get('callee_kind')})" for x in code_imms
                                    if x.get("to") == "function" and x.get("use") == "push")
        return {
            "entries": len(entries), "entries_by_region": dict(sorted(by_region.items())),
            "unlisted_entries_added": len(self.discovered),
            "entries_by_kind": dict(by_kind.most_common()), "entries_by_state": dict(by_state.most_common()),
            "entry_bytes": sum(e["size"] for e in entries), "non_code_rows": len(self.noncode),
            "instructions": len(self.D),
            "instructions_by_region": {r: v["instructions"] for r, v in census["by_region"].items()},
            "size_mismatch_vs_ledger": len(self.size_mismatch),
            "size_mismatch_causes": {k: len(v) for k, v in self.size_causes.items()},
            "jump_tables": sum(1 for r in self.tables if r["n"]),
            "jump_tables_jmp": sum(1 for r in self.tables if r["kind"] == "jmp" and r["n"]),
            "call_tables": sum(1 for r in self.tables if r["kind"] == "call" and r["n"]),
            "tables_unresolved": sum(1 for r in self.tables if not r["n"]),
            "jump_table_targets": sum(r["n"] for r in self.tables if r["kind"] == "jmp"),
            "call_table_targets": sum(r["n"] for r in self.tables if r["kind"] == "call"),
            "tables_by_bound": dict(collections.Counter(r["bound"] for r in self.tables if r["n"]).most_common()),
            "tables_in_data": sum(1 for r in self.tables if r["section"] != ".text" and r["n"]),
            "ledger_jtables": len(self.db_jtables), "ledger_jtables_unmatched": len(self.ledger_tables_missed),
            "data_code_pointers": len(self.ptr_aligned),
            "data_pointer_runs": len(runs),
            "data_pointer_runs_by_class": dict(collections.Counter(r["class"] for r in runs).most_common()),
            "data_pointers_to_internal_labels": sum(1 for x in self.ptr_aligned if x[2] == "internal"),
            "unaligned_entry_values": len(self.ptr_unaligned),
            "unaligned_entry_values_in_tables": sum(1 for a, _ in self.ptr_unaligned if self._in_table(a)),
            "code_immediates": len(self.imms),
            "code_immediates_by_use": dict(imm_use.most_common()),
            "code_immediates_by_target": dict(collections.Counter(x["target"] for x in self.imms).most_common()),
            "callbacks_to_imports": dict(imp_cb.most_common()),
            "code_valued_args_to_other_imports": dict(imp_other.most_common()),
            "callbacks_to_functions": dict(fn_cb.most_common(12)),
            "callbacks_to_com_methods": self.com["n"], "callbacks_to_system_com_methods": self.com["system"],
            "indirect_sites": len(self.indirect),
            "indirect_by_class": {f"{k}:{c}": n for (k, c), n in sorted(ind.items())},
            "esp_saves": len(nonlocal_["esp_saves"]), "esp_loads": len(nonlocal_["esp_loads"]),
            "setjmp_savers": len(self.setjmps), "setjmp_landings": len(self.setjmp_landings),
            "longjmp_restorers": len(self.longjmps),
            "seh_links": nonlocal_["seh"]["links"], "seh_functions": nonlocal_["seh"]["functions_with_frames"],
            "eh_funclets": nonlocal_["seh"]["funclets"],
            "stack_events": {k: len(v) for k, v in nonlocal_["stack_events"].items()},
            "mid_insn_entries": len(overlap["mid_insn_entries"]), "shared_insns": overlap["shared_insns"],
            "off_linear_decode_entries": len(overlap["off_linear_decode_entries"]),
            "shared_groups": len(overlap["shared"]), "fall_into_entry": len(overlap["fall_into_entry"]),
            "cond_tail_into_entry": overlap["cond_tail_into_entry"],
            "noncode_rows_in_bodies": len(overlap["noncode_rows_in_bodies"]),
            "noncode_rows_in_bodies_unexpected": sum(1 for e in overlap["noncode_rows_in_bodies"] if not e["expected"]),
            "branch_into_insn": len(overlap["branch_into_insn"]),
            "refs_to_out_of_scope_sections": len(overlap["refs_to_out_of_scope_sections"]),
            "forms_whole": census["whole"], "forms_R1": census["R1"], "forms_legacy_key": census["legacy_key"],
            "simd_functions": special["simd"]["n_functions"], "simd_sites": special["simd"]["sites"],
            "fpu_control_sites": dict(collections.Counter(x["insn"].split()[0] for x in special["fpu_control"])),
            "text_writes": len(special["text_access"]["writes"]), "text_reads": len(special["text_access"]["reads"]),
            "flags_in_functions": flags["functions_with_flags_in"],
            "flags_out_functions": flags["functions_with_flags_out"],
            "flags_in_functions_cond": flags["conditional_only"]["functions_with_flags_in"],
            "flags_out_functions_cond": flags["conditional_only"]["functions_with_flags_out"],
            "undefined_flag_reads": len(flags["undefined_flag_reads"]),
            "unreferenced_entries": sum(1 for e in entries if "unreferenced" in e.get("notes", ())),
            "hard_cases": dict(collections.Counter(h["category"] for h in self.hard).most_common()),
        }


# --------------------------------------------------------------------------- summary
PLAN_FORMS = (647, 309, 174)     # build/research/fast_path_plan.md: forms overall, in R1, for 99% of R1


def region_profile(cat: dict, region: str = "R1") -> dict:
    """Per-region slice of the catalog (R1 is M1's scope: the simulation core)."""
    ents = [e for e in cat["entries"] if e["region"] == region]
    names = {e["entry"] for e in ents}
    ind = collections.Counter(f"{x['kind']}:{x['class']}" for x in cat["indirect_sites"] if x["region"] == region)
    ev = collections.Counter(e["event"] for x in ents for e in x.get("stack_events", ()))
    return {
        "entries": len(ents), "bytes": sum(e["size"] or 0 for e in ents),
        "instructions": cat["forms"]["by_region"].get(region, {}).get("instructions"),
        "by_state": dict(collections.Counter(e["state"] for e in ents).most_common()),
        "by_track": dict(collections.Counter(e["track"] for e in ents).most_common()),
        "jump_tables": [t["table"] for t in cat["jump_tables"] if t["region"] == region],
        "indirect_sites": dict(ind),
        "code_immediates": sum(1 for x in cat["code_immediates"] if x["region"] == region
                               and x["target"] in ("entry", "internal") and x["use"] != "arith"),
        "data_pointers_into_region": sum(1 for r in cat["data_code_pointers"]["tables"]
                                         for t in r["targets"] if t in names),
        "stack_events": dict(ev),
        "flags_in": sorted(e["entry"] for e in ents if e["flags_in"]),
        "flags_in_cond": sorted(e["entry"] for e in ents if e["flags_in_cond"]),
        "flags_out": sum(1 for e in ents if e["flags_out"]),
        "flags_out_cond": sum(1 for e in ents if e["flags_out_cond"]),
        "flags_out_cond_by_flag": dict(collections.Counter(f for e in ents for f in e["flags_out_cond"].split(",") if f)),
        "df_in": sum(1 for e in ents if e["df_in"]),
        "fpu_control": dict(collections.Counter(x["insn"] for x in cat["fpu_control"] if x["region"] == region)),
        "simd_functions": sum(1 for e in ents if "simd" in e.get("notes", ())),
        "seh_functions": sum(1 for e in ents if "seh" in e.get("notes", ())),
        "mid_insn_entries": sorted(e["entry"] for e in ents if "mid-insn-entry" in e.get("notes", ())),
        "shared_code_entries": sum(1 for e in ents if "shared-code" in e.get("notes", ())),
        "unreferenced": sorted(e["entry"] for e in ents if "unreferenced" in e.get("notes", ())),
        "imports": sorted({x["detail"] for x in cat["indirect_sites"] if x["region"] == region
                           and x["class"] in ("import", "import-reg")}),
    }


def summary_md(cat: dict) -> str:
    c = cat["counts"]
    L: list[str] = []
    w = L.append

    def kv(d: dict) -> str:
        return ", ".join(f"{k} {v}" for k, v in d.items()) or "none"

    w("# Lift catalog summary\n")
    w(f"Generated {cat['meta']['generated']} by `python -m gp4re.lift.catalog` in {cat['meta']['build_seconds']} s, "
      f"from GP4.exe sha256 `{cat['meta']['exe_sha256'][:16]}...` and the ledger (read-only). Full data: "
      f"build/lift/catalog.json. Addresses only, no code bytes.\n")
    w("## Entries the lift must cover\n")
    w(f"- **{c['entries']} code entries**, {c['entry_bytes']:,} B, {c['instructions']:,} distinct instructions. "
      f"{c['non_code_rows']} ledger rows are not code (kinds data/analysis) and are left out; "
      f"{c['unlisted_entries_added']} entries had no ledger row and were added by the catalog "
      + "(" + ", ".join(f"{d['entry']} via {d['via']}" for d in cat["unlisted_entries"]) + ").")
    w(f"- By region: {kv(c['entries_by_region'])}.")
    w(f"- By kind: {kv(c['entries_by_kind'])}.")
    w(f"- By ledger state: {kv(c['entries_by_state'])}.")
    sc = cat["size_mismatch_causes"]
    w(f"- Bodies are the analyzer's descent with only code entries as stops. {c['size_mismatch_vs_ledger']} entries "
      f"differ in size from the ledger's functions.size; re-exploring each the way its extent was made gives the "
      f"cause: " + "; ".join(f"{k} {len(v)} ({', '.join(v[:4])}{' ...' if len(v) > 4 else ''})" for k, v in sc.items())
      + ". non-code-stops: a row the triage re-labelled as data cut the ledger's body; add-reg-switch-cases: the "
      "extent predates the analyzer's `add reg,T; jmp [reg]` tables (tools/fix_switches.py merged the case "
      "edges but kept the extent); starts-added-later: an entry registered after the extent was computed now "
      f"cuts the body. {len(cat['bodies_extended_through_tables'])} bodies were extended through jump-table "
      f"targets the analyzer never followed (CRT memcpy/memmove: "
      + ", ".join(f"{x['func']} +{x['insns_added']}" for x in cat["bodies_extended_through_tables"]) + ").")
    w(f"- {c['unreferenced_entries']} entries have no reference at all (no branch, pointer, immediate or table).\n")

    r1 = cat["r1"]
    w("## R1 (simulation core, M1 scope)\n")
    w(f"- {r1['entries']} entries, {r1['bytes']:,} B, {r1['instructions']:,} instructions; states {kv(r1['by_state'])}; "
      f"tracks {kv(r1['by_track'])}.")
    w(f"- Imports used: {', '.join(r1['imports']) or 'none'}. Indirect sites: {kv(r1['indirect_sites'])}; jump tables "
      f"{', '.join(r1['jump_tables']) or 'none'}.")
    r1i = [x for x in cat["indirect_sites"] if x["region"] == "R1"]
    for x in r1i:
        tg = x["targets"] or ["unresolved"]
        shown = ", ".join(tg) if len(tg) <= 4 else f"{len(tg)} targets {tg[0]} .. {tg[-1]}"
        w(f"  - {x['site']} `{x['insn']}` in {x['func']} -> {shown}")
    w(f"- Code addresses used as immediates in R1: {r1['code_immediates']}; data slots pointing at R1 entries: "
      f"{r1['data_pointers_into_region']}.")
    w(f"- Stack events: {kv(r1['stack_events'])}. SIMD functions: {r1['simd_functions']}; SEH frames: {r1['seh_functions']}.")
    w(f"- Flags: {r1['flags_out_cond']} functions return a flag that a caller tests ({kv(r1['flags_out_cond_by_flag'])}); "
      f"{r1['flags_out']} counting pushfd copies. Status-flag inputs: {', '.join(r1['flags_in']) or 'none'} "
      f"(conditional: {', '.join(r1['flags_in_cond']) or 'none'}). {r1['df_in']} functions use string instructions "
      f"with the ABI's DF=0.")
    w(f"- x87 control: {kv(r1['fpu_control'])}.")
    w(f"- Mid-instruction entries: {', '.join(r1['mid_insn_entries']) or 'none'}; unreferenced entries: "
      f"{len(r1['unreferenced'])} ({', '.join(r1['unreferenced'][:12])}{' ...' if len(r1['unreferenced']) > 12 else ''}).\n")

    w("## Control transfers (a-d)\n")
    w(f"- (a) {c['jump_tables_jmp']} jump tables ({c['jump_table_targets']} slots) and {c['call_tables']} call tables "
      f"({c['call_table_targets']} slots); {c['tables_unresolved']} table dispatches stay unresolved; slot ranges by "
      f"{kv(c['tables_by_bound'])}. {c['tables_in_data']} live in data sections ("
      + ", ".join(f"{t['table']} {t['region']} {t['kind']} n={t['n']}" for t in cat["jump_tables"]
                  if t["section"] != ".text" and t["n"])
      + "). The ledger's "
      f"jtables table has {c['ledger_jtables']} (function, table) pairs; {c['ledger_jtables_unmatched']} are not "
      f"used by any indirect site.")
    for t in cat["jump_tables"]:
        if t["kind"] == "call" and t["n"]:
            w(f"  - call table {t['table']} ({t['section']}, stride {t['stride']}, index {t['index']} in "
              f"[{t['index_range'][0]}, {t['index_range'][1]}) by {t['bound']}) at {t['site']} in {t['func']} "
              f"({t['region']}): {kv(t['target_classes'])}")
        elif "disp" in t:
            w(f"  - {t['kind']} {t['site']} `[{t['index']}*4+{t['disp']}]` with {t['index']} in "
              f"[{t['index_range'][0]}, {t['index_range'][1]}): slots {t['table']}.. -> {', '.join(t['targets'])}")
    w(f"- (b) {c['data_code_pointers']} aligned data slots hold code addresses, in {c['data_pointer_runs']} runs "
      f"({kv(c['data_pointer_runs_by_class'])}); {c['data_pointers_to_internal_labels']} point at internal labels. "
      f"{c['unaligned_entry_values']} unaligned dwords equal an entry address; {c['unaligned_entry_values_in_tables']} "
      f"of them are slots of a code-referenced table (e.g. 0x833211), the rest are probably coincidental.")
    w(f"- (c) {c['code_immediates']} immediates hold a .text address (by use: {kv(c['code_immediates_by_use'])}; "
      f"by target: {kv(c['code_immediates_by_target'])}).")
    w(f"  - handed to callback-taking imports: {kv(c['callbacks_to_imports'])} (dsound #2 is DirectSoundEnumerateA); "
      f"code-valued arguments to other imports, i.e. coincidental numbers: {kv(c['code_valued_args_to_other_imports'])}")
    w(f"  - pushed to functions (CRT atexit/vector iterators and the like): {kv(c['callbacks_to_functions'])}")
    cm = cat["com_method_callbacks"]
    w(f"  - pushed into COM method calls `call [vtbl+disp]`: {cm['n']}, {cm['system']} on objects a system DLL "
      f"created (the system calls them back: they need host thunks like the import callbacks):")
    for x in cm["callbacks"]:
        w(f"    - {x['site']} {x['value']} -> method +{x['method_offset']} (arg {x['arg']}) at {x['call_site']} in "
          f"{x['func']}; object {x['object']} {x['object_addr'] or ''} "
          + (f"created by {x['created_by']}" if x["system_object"] else "(creator not traced)"))
    w(f"- (d) {c['indirect_sites']} indirect sites: {kv(c['indirect_by_class'])}.")
    it = cat["indirect_targets"]
    w(f"- Dispatcher targets (data pointers, code immediates, call/out-of-body tables, global function pointers, "
      f"catch continuations): {it['n']} ({kv(it['classes'])}); plus {it['switch_cases']} switch cases that stay "
      f"inside their bodies. {it['note']}.\n")

    w("## Non-local control and stack discipline (e)\n")
    nl = cat["nonlocal"]
    w(f"- esp stored to memory at {c['esp_saves']} sites (SEH links excluded), loaded at {c['esp_loads']}.")
    for x in nl["jmpbuf"]["savers"]:
        what = (f"esp to buffer{x['esp_slot']:+#x}, its return address to {x['ret_slot']:+#x}; returns twice at "
                if x["kind"] == "setjmp" else
                f"esp to {x['base']}{x['esp_slot']:+#x}, a resume address to {x['base']}{x['ret_slot']:+#x}; resumes at ")
        w(f"  - {x['kind']} saver {x['func']} ({x['name'] or 'unnamed'}): " + what
          + (", ".join(f"{l['addr']} ({l['func']}, {l['class']})" for l in x["landings"]) or "no call site"))
    for x in nl["jmpbuf"]["restorers"]:
        w(f"  - longjmp-like {x['func']} ({x['name'] or 'unnamed'}): {x['esp_load']} loads esp, {x['site']} jumps to "
          f"the address saved beside it (pairs with {', '.join(x['pairs_with']) or 'no saver'}): "
          f"{', '.join(x['landings']) or 'unknown'}")
    for x in nl["esp_saves"]:
        if x["slot"]:
            w(f"  - save {x['site']} in {x['func']}: `{x['insn']}`; readers: {', '.join(x['readers']) or 'NONE'}")
    for l in nl["esp_loads"]:
        if l.get("pairs_with_save"):
            w(f"  - restore {l['site']} in {l['func']}: `{l['insn']}`, then {l['then']}")
    s = nl["seh"]
    w(f"- SEH: {s['links']} frame links in {s['functions_with_frames']} functions ({s['links_via_eh_prolog']} through "
      f"__EH_prolog {', '.join(s['eh_prolog_helpers'])}, handler in eax at the call): {s['cxx_handlers']} C++ EH "
      f"(frame handler {kv(s['frame_handlers'])}), {s['seh3_handlers']} SEH3 handler, other {s['other_handlers']}. "
      f"C++ EH stubs in the code: {s['cxx_stubs_total']}, {len(s['cxx_stubs_unlinked'])} with no frame found. "
      f"Funclets: {kv({k: v for k, v in s['funclets'].items() if k != 'not_entries'})}; not ledger entries: "
      f"{', '.join(s['funclets']['not_entries']) or 'none'}.")
    for t in s["try_blocks"]:
        w(f"  - try block(s) in {t['func']} (FuncInfo {t['funcinfo']}): {t['n_try']}, catch funclets "
          f"{', '.join(t['catch_handlers'])}, resuming at "
          + ", ".join(f"{a} (after {f})" for a, f in s["catch_continuations"]["by_catch"].items()))
    w(f"- Stack events (only where the esp delta is known; it is lost after {nl['functions_with_delta_lost_after_call']} "
      f"import/indirect calls without a following add esp): {kv(c['stack_events'])}.\n")

    w("## Overlap (f)\n")
    w(f"- {c['mid_insn_entries']} entries start inside another decoded instruction, and "
      f"{c['off_linear_decode_entries']} pointer/gap-seeded entries lie mid-instruction in a linear decode of the "
      f"bytes before them (likely false starts); {c['shared_insns']} instructions belong "
      f"to more than one body ({c['shared_groups']} groups); {c['fall_into_entry']} bodies fall through into another "
      f"entry; {c['cond_tail_into_entry']} conditional jumps target another entry; {c['branch_into_insn']} direct "
      f"branches land inside an instruction; {c['noncode_rows_in_bodies']} non-code rows are instructions of a body "
      f"({c['noncode_rows_in_bodies_unexpected']} not explained by the triage text); "
      f"{c['refs_to_out_of_scope_sections']} references to the stxt* sections.\n")

    w("## Instruction forms (g)\n")
    f = cat["forms"]
    w(f"Form = {f['definition']}.\n")
    w("| population | instructions | forms | forms for 99% | forms for 100% |")
    w("|---|---|---|---|---|")
    for k, v in [("whole binary", f["whole"])] + list(f["by_region"].items()):
        w(f"| {k} | {v['instructions']:,} | {v['forms']} | {v['forms_99']} | {v['forms_100']} |")
    lk = f["legacy_key"]
    pw, pr, p99 = PLAN_FORMS
    r1ok = (f["R1"]["forms"], f["R1"]["forms_99"]) == (pr, p99) and (lk["R1"]["forms"], lk["R1"]["forms_99"]) == (pr, p99)
    w(f"\nThe plan's figures ({pw} overall, {pr} in R1, {p99} for 99% of R1) came from build/research/recomp/forms.py: "
      f"key mnemonic + r/i/m kinds + sizes, over a linear decode of each ledger [start, end) range. That key over the "
      f"explored bodies gives whole {lk['whole']['forms']} ({lk['whole']['forms_99']} for 99%) and R1 "
      f"{lk['R1']['forms']} ({lk['R1']['forms_99']} for 99%) over {lk['R1']['instructions']:,} R1 instructions. "
      + (f"R1 is confirmed ({pr} / {p99}) under both keys. " if r1ok else
         f"R1 differs from the plan: {f['R1']['forms']} / {f['R1']['forms_99']} with this key. ")
      + f"Whole binary: {f['whole']['forms']} forms with prefixes and register classes"
      + (f", not {pw}: the linear decode also counted bytes no body reaches.\n" if f["whole"]["forms"] != pw
         else ", as planned.\n"))

    w("## SIMD, FPU control, .text writes (h-j)\n")
    sm = cat["simd"]
    w(f"- SIMD: {c['simd_functions']} functions, by region {kv(sm['by_region'])}; sites {kv(sm['sites'])}. "
      f"cpuid at {', '.join(sm['cpuid_sites'])}.")
    w(f"- Control-word writes: {kv(c['fpu_control_sites'])}; by region "
      f"{kv(collections.Counter(x['region'] for x in cat['fpu_control']))}.")
    seen = set()
    for x in cat["fpu_control"]:
        if x["slot"] and x["slot"] not in seen and x["region"] in ("R1", "R2", "R3", "R5"):
            seen.add(x["slot"])
            n = sum(1 for y in cat["fpu_control"] if y["slot"] == x["slot"])
            w(f"  - `{x['insn']}` at {n} sites (first {x['site']}), file value {x['file_value']}, written at "
              f"{', '.join(x.get('writers', [])[:6]) or 'no static writer'}")
    ta = cat["text_access"]
    dr = ta["data_reads_by_address"]
    w(f"- Writes into .text: {c['text_writes']}{' (no self-modifying code found)' if not c['text_writes'] else ''}. "
      f"Reads of .text: {c['text_reads']} sites, of which "
      f"{sum(1 for x in ta['reads'] if x['use'] == 'switch-table')} are switch dispatches/byte tables and "
      f"{sum(len(x['sites']) for x in dr)} read data at {len(dr)} addresses: "
      + ", ".join(f"{x['addr']} ({x['region']}, {len(x['sites'])})" for x in dr) + ". "
      f"Immediates pointing at non-code .text (table bases such as 0x5111c0, or plain numbers): "
      f"{len(ta['imm_data_pointers'])}. Memory-protection imports: {ta['memory_imports'] or 'none'}.\n")

    w("## Flags (k)\n")
    fl = cat["flags"]
    co = fl["conditional_only"]
    w(f"- Inputs (a status flag read before the function sets it): {c['flags_in_functions_cond']} functions with a "
      f"conditional consumer ({kv(co['flags_in_by_region'])}), {c['flags_in_functions']} counting pushfd/lahf.")
    w(f"- Outputs (a caller reads the flag after the call returns): {c['flags_out_functions_cond']} functions with a "
      f"conditional consumer ({kv(co['flags_out_by_region'])}; by flag {kv(co['out_by_flag'])}), "
      f"{c['flags_out_functions']} counting pushfd copies. Call tables pass their dispatcher's liveness to every "
      f"slot; without that, {co['functions_with_flags_out_without_call_tables']} functions have a conditional "
      f"output (the difference are table handlers whose callers may or may not test the flag).")
    w(f"- DF: {fl['functions_reading_df_unset']} functions use string instructions relying on DF=0; std appears in "
      f"{', '.join(fl['functions_setting_df'])}.")
    w(f"- Conditional reads of a flag the previous writer left undefined: {c['undefined_flag_reads']}: "
      + "; ".join(f"{x['site']} `{x['insn']}` after {x['set_undefined_by']}" for x in fl["undefined_flag_reads"]) + ".")
    w(f"- EFLAGS come from capstone 5.0.7 with corrections: x87 instructions modelled by hand (fcomi family, "
      f"fcmovcc), shifts by cl treated as may-define, `test r/m,reg` and the CF/AF/OF reads of rcl/rcr/cmc/BCD/"
      f"salc/into added, the DF reads of cmps/scas/ins added (rep forms included), and the DF read capstone gives "
      f"SSE movss/movsd and the EFLAGS writes it gives the SSE compares removed.\n")

    w("## Hard cases\n")
    w("Counts: " + kv(c["hard_cases"]) + "\n")
    byc = collections.defaultdict(list)
    for h in cat["hard_cases"]:
        byc[h["category"]].append(h)
    for k, hs in byc.items():
        w(f"### {k} ({len(hs)})\n")
        for h in hs[:20]:
            w(f"- {h['addr']}: {h['detail']}")
        if len(hs) > 20:
            w(f"- ... {len(hs) - 20} more in catalog.json")
        w("")
    return "\n".join(L) + "\n"


def open_ledger_ro(path: Path | None = None) -> sqlite3.Connection:
    p = Path(path or db_path()).resolve()
    if not p.exists():
        raise SystemExit(f"{p} not found: run python -m gp4re analyze")
    return sqlite3.connect(f"file:{p.as_posix()}?mode=ro", uri=True)


def build(exe: Path | None = None, ledger: Path | None = None, log=print, jobs: int = 0) -> dict:
    b = Binary.load(exe or find_exe())
    con = open_ledger_ro(ledger)
    try:
        return Catalog(b, con, log=log, jobs=jobs).build()
    finally:
        con.close()


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(prog="python -m gp4re.lift.catalog", description=__doc__.split("\n\n")[0])
    ap.add_argument("--out", type=Path, default=None, help="catalog JSON (default build/lift/catalog.json)")
    ap.add_argument("--summary", type=Path, default=None, help="markdown summary (default next to --out)")
    ap.add_argument("--exe", type=Path, default=None)
    ap.add_argument("--ledger", type=Path, default=None, help="state/gp4re.sqlite (opened read-only)")
    ap.add_argument("--jobs", type=int, default=0, help="decode worker processes (default min(8, cpus); 1 = none)")
    a = ap.parse_args(argv)
    out = a.out or build_dir() / "lift" / "catalog.json"
    summ = a.summary or out.with_name(out.stem + "_summary.md")
    cat = build(a.exe, a.ledger, jobs=a.jobs)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(cat, indent=1))
    summ.write_text(summary_md(cat))
    c = cat["counts"]
    print(f"wrote {out} ({out.stat().st_size // 1024} KB) and {summ}")
    print(f"  {c['entries']} entries, {c['instructions']} instructions, {c['jump_tables']} tables, "
          f"{c['indirect_sites']} indirect sites, forms whole {c['forms_whole']['forms']} "
          f"(99%: {c['forms_whole']['forms_99']}), R1 {c['forms_R1']['forms']} (99%: {c['forms_R1']['forms_99']})")
    print(f"  hard cases: {c['hard_cases']}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
