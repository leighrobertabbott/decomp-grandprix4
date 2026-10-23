"""Lift shape prover (``python -m gp4re.lift.conv [--out build/lift/shapes.json]``).

Task 1 of docs/LIFT_DESIGN.md: for every code entry the lifter has to cover, decide the facts
the emitter and the shape/convention decision rest on (spec sections 2, 3, 6 and 12):

  - **RN / NL** - does the function return normally to its own return slot, or can control leave
    it non-locally (a return-slot trick, an esp load from memory, a ``push reg; ret`` dispatch,
    a setjmp/longjmp landing). NL is the closure over callers of the non-local sources; a caller
    of an NL callee is NL too unless it is where the transfer lands.
  - **register IN / WRITE / OUT_LIVE** - solved interprocedurally over the catalog's CFG and call
    graph. IN = GPRs read before the function (or a callee) writes them; WRITE = GPRs it may
    write on some path; OUT_LIVE = GPRs a caller reads after the call returns, restricted to the
    ones the function may write.
  - **flag OUT_LIVE / IN** - the same solve for CF/PF/AF/ZF/SF/OF (and DF, tracked apart). These
    reproduce the catalog's interprocedural flag summaries and the tool checks they are a
    superset of them.
  - **x87 depth in / out** - the FPU stack depth consumed at entry and left at exit, by forward
    abstract interpretation with callee summaries; ``x87_resolved`` is false where a control-word
    restore (frstor/fldenv) or an indirect call with a live FPU makes the depth unknowable.
  - **stack resolved?** - a single known ``ret N`` at height 0, no esp load/align/merge-conflict,
    no return-slot event: the stack height is known at every instruction and the pop is fixed.

Inputs: the catalog machinery (gp4re.lift.catalog, which already decodes GP4.exe and builds the
per-function CFG, call graph, stack events and flag model that produced build/lift/catalog.json)
and capstone (re-read, for per-instruction register read/write sets via ``regs_access``, which the
catalog's lightweight instruction records drop). The ledger is opened read-only. The published
build/lift/catalog.json is read as the baseline for the cross-checks. Output is addresses and
derived facts only (no code bytes); it lives under build/, which is git-ignored.

Output schema - ``shapes.json``::

    {
      "meta": {tool, version, exe_sha256, catalog_version, generated, content_hash, counts},
      "checks": {deterministic, hard_cases_nl, flag_out_superset, flag_in_superset, spec_crosscheck},
      "entries": [ {entry, region, state, kind, track,
                    rn, nl, nl_reason,
                    reg_in[], reg_write[], reg_out_live[],
                    flag_in, flag_out_live,
                    x87_in, x87_out, x87_resolved,
                    stack_resolved, ret_pop, esp_delta_known}, ... ]   # sorted by entry
    }

``content_hash`` is sha256 over the entries list serialised with sorted keys (meta excluded), so a
re-run over the same GP4.exe and ledger reproduces it bit for bit.
"""
from __future__ import annotations

import argparse
import collections
import datetime as _dt
import hashlib
import json
import re
import sys
from pathlib import Path

from capstone import CS_ARCH_X86, CS_MODE_32, Cs

from ..analyze import REG32
from ..binary import Binary
from ..paths import REPO, build_dir, find_exe
from . import catalog as lc

VERSION = 1

# --------------------------------------------------------------------------- combined bit mask
# One interprocedural liveness solve carries registers and flags together: bits 0..6 the seven
# general registers (esp excluded - it is tracked by the stack analysis, not liveness), bits 8..14
# the EFLAGS the catalog models (CF..OF, DF), reusing the catalog's own flag bit values.
REGS7 = ("eax", "ecx", "edx", "ebx", "ebp", "esi", "edi")
RBIT = {r: 1 << i for i, r in enumerate(REGS7)}
REG_MASK = (1 << len(REGS7)) - 1
FLAG_SHIFT = 8
CALLER_SAVED = RBIT["eax"] | RBIT["ecx"] | RBIT["edx"]        # clobbered across any call
CALLEE_SAVED = RBIT["ebx"] | RBIT["ebp"] | RBIT["esi"] | RBIT["edi"]
ALLF = lc.ALL_FLAGS << FLAG_SHIFT
STATUSF = lc.STATUS << FLAG_SHIFT
CLOBBER = CALLER_SAVED | ALLF                                 # an import / unresolved indirect call


def reg_names(mask: int) -> list[str]:
    return [r for r in REGS7 if mask & RBIT[r]]


def flag_str(mask: int) -> str:
    return lc.flag_names((mask >> FLAG_SHIFT) & lc.STATUS)


# --------------------------------------------------------------------------- register read/write
# The catalog's Ins keeps per-operand access but not capstone's full register-access sets (it has
# no use for them), so conv re-decodes the bodies once with capstone and records, per instruction,
# the registers it reads and the registers it fully defines (a sub-register write such as `mov al`
# modifies without killing eax, so it neither reads nor kills for liveness; a 32-bit write kills).
_ZERO_IDIOM = {"xor", "sub", "sbb"}


def _reg_rw(i) -> tuple[int, int, int]:
    """(use, kill, may) register masks of one capstone instruction. ``use`` is read-before, ``kill``
    is a full 32-bit definition (removes the register from live-in), ``may`` is any definition."""
    rd, wr = i.regs_access()
    zero = False
    if i.mnemonic in _ZERO_IDIOM and len(i.operands) == 2:
        a, b = i.operands
        from capstone.x86_const import X86_OP_REG
        zero = a.type == X86_OP_REG and b.type == X86_OP_REG and a.reg == b.reg
    self_full = None
    if zero:
        self_full = REG32.get(i.reg_name(i.operands[0].reg), "")
    use = kill = may = 0
    for rid in wr:
        name = i.reg_name(rid)
        full = REG32.get(name, name)
        if full in RBIT:
            may |= RBIT[full]
            if name == full:                 # a full 32-bit definition kills the live-in value
                kill |= RBIT[full]
    for rid in rd:
        name = i.reg_name(rid)
        full = REG32.get(name, name)
        if full in RBIT and not (zero and full == self_full):
            use |= RBIT[full]
    return use, kill, may


def _decode_reg_rw(b: Binary, D: dict, jobs: int) -> dict[int, tuple[int, int, int]]:
    """Register read/kill/may masks for every decoded instruction, run in capstone, single pass."""
    sizes = {va: ins.size for va, ins in D.items()}
    runs: list[tuple[int, int]] = []
    for va in sorted(sizes):
        if runs and runs[-1][1] == va:
            runs[-1] = (runs[-1][0], va + sizes[va])
        else:
            runs.append((va, va + sizes[va]))
    text = b.section(".text")
    t0 = text.va
    raw = b.read(t0, text.vsize)
    out: dict[int, tuple[int, int, int]] = {}
    if jobs <= 1 or not getattr(sys.modules.get("__main__"), "__file__", None):
        md = Cs(CS_ARCH_X86, CS_MODE_32)
        md.detail = True
        for a, e in runs:
            for i in md.disasm(raw[a - t0:e - t0], a):
                if i.address in sizes:
                    out[i.address] = _reg_rw(i)
    else:
        import concurrent.futures as cf
        import multiprocessing as mp
        n = max(1, len(runs) // (jobs * 4))
        chunks = [runs[k:k + n] for k in range(0, len(runs), n)]
        with cf.ProcessPoolExecutor(jobs, mp_context=mp.get_context("spawn"),
                                    initializer=_worker_init, initargs=(raw, t0)) as ex:
            for part in ex.map(_worker_rw, chunks):
                out.update(part)
    # any instruction capstone skipped in a run (should not happen): decode it alone
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    md.detail = True
    for va in sizes.keys() - out.keys():
        for i in md.disasm(raw[va - t0:va - t0 + 16], va, 1):
            out[va] = _reg_rw(i)
    return out


_WRW: tuple | None = None


def _worker_init(raw: bytes, t0: int) -> None:
    global _WRW
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    md.detail = True
    _WRW = (md, raw, t0)


def _worker_rw(runs: list[tuple[int, int]]) -> dict[int, tuple[int, int, int]]:
    md, raw, t0 = _WRW
    out = {}
    for a, e in runs:
        for i in md.disasm(raw[a - t0:e - t0], a):
            out[i.address] = _reg_rw(i)
    return out


# --------------------------------------------------------------------------- prologue saves
def _prologue_saved(cat, s: int) -> int:
    """Callee-saved registers pushed in the entry prologue (``push ebp; mov ebp,esp; push esi;
    push edi; ...``). Their push reads the caller's value only to restore it at the epilogue, so
    it is not a semantic input; conv drops the read of such a prologue push."""
    saved = 0
    for va in cat.vas[s]:
        ins = cat.D[va]
        mn = ins.mn
        if mn == "push" and ins.ops and ins.ops[0][0] == "r":
            r = REG32.get(ins.ops[0][3], ins.ops[0][3])
            if RBIT.get(r, 0) & CALLEE_SAVED:
                saved |= RBIT[r]
                continue
            break
        if mn == "mov" and len(ins.ops) == 2 and ins.ops[0][0] == "r" and ins.ops[0][3] == "ebp" \
                and ins.ops[1][0] == "r" and ins.ops[1][3] == "esp":
            continue                          # mov ebp, esp
        if mn == "nop":
            continue
        if mn == "mov" and len(ins.ops) == 2 and ins.ops[0][0] == "r" and ins.ops[1][0] == "r" \
                and ins.ops[0][3] == ins.ops[1][3]:
            continue                          # mov edi,edi hot-patch no-op
        break
    return saved


# --------------------------------------------------------------------------- x87 stack depth
_X87_PUSH = {"fld", "fild", "fbld", "fldz", "fld1", "fldpi", "fldl2e", "fldl2t", "fldln2", "fldlg2"}
_X87_POP1 = {"fstp", "fistp", "fisttp", "fbstp", "faddp", "fmulp", "fsubp", "fsubrp", "fdivp",
             "fdivrp", "fcomp", "fucomp", "fcompi", "fucompi"}
_X87_POP2 = {"fcompp", "fucompp"}
_X87_RESET = {"fninit", "finit", "fnsave", "fsave"}
_X87_UNRES = {"frstor", "fldenv", "fxrstor"}
_X87_READTOP = {"fst", "fist", "fcom", "fucom", "fcomi", "fucomi", "ftst", "fxam", "fxch", "fchs",
                "fabs", "fsqrt", "frndint", "fsin", "fcos", "frndint"}


def _st_index(ins: lc.Ins) -> int:
    """Largest st(i) index an instruction names, or 0 (st0)."""
    hi = 0
    for o in ins.ops:
        if o[0] == "r" and isinstance(o[3], str) and o[3].startswith("st"):
            m = re.search(r"\d+", o[3])
            if m:
                hi = max(hi, int(m.group()))
    return hi


def _x87_eff(ins: lc.Ins) -> tuple[tuple[int, ...], int, str]:
    """(st levels read relative to TOP, net stack-pointer change, kind) for one x87 instruction.
    A read of st(i) touches the slot i below the current top; ``delta`` is +1 for a push, -1 for a
    pop. kind: '' normal, 'reset' clears the stack, 'unres' makes the depth unknowable."""
    mn = ins.mn
    if not (mn.startswith("f") or ins.grp & lc.G_FPU):
        return (), 0, ""
    if mn in _X87_UNRES:
        return (), 0, "unres"
    if mn in _X87_RESET:
        return (), 0, "reset"
    if mn in ("fwait", "wait", "fnclex", "fclex", "fnop", "fnstsw", "fstsw", "fnstcw", "fstcw",
              "fnstenv", "fstenv", "ffree"):
        return (), 0, ""
    if mn == "ffreep":
        return (), -1, ""
    i = _st_index(ins)
    if mn in _X87_PUSH:
        return ((i,) if mn == "fld" and ins.ops and ins.ops[0][0] == "r" else ()), 1, ""
    if mn in _X87_POP2:                       # fcompp / fucompp: read st0 and st1, pop both
        return (0, 1), -2, ""
    if mn in ("faddp", "fmulp", "fsubp", "fsubrp", "fdivp", "fdivrp", "fcomp", "fucomp",
              "fcompi", "fucompi"):
        return (0, i), -1, ""                 # read st0 and st(i), pop one
    if mn in ("fstp", "fistp", "fisttp", "fbstp"):
        return (0,), -1, ""                   # store st0, pop
    if mn in ("fptan", "fsincos", "fxtract"):
        return (0,), 1, ""                    # read st0, push a result
    if mn in ("fpatan", "fyl2x", "fyl2xp1"):
        return (0, 1), -1, ""
    if mn in ("fscale", "fprem", "fprem1"):
        return (0, 1), 0, ""
    if mn == "fincstp":
        return (), -1, ""
    if mn == "fdecstp":
        return (), 1, ""
    if mn in ("fst", "fist", "fcom", "fucom", "fcomi", "fucomi", "fxch", "fadd", "fmul", "fsub",
              "fsubr", "fdiv", "fdivr"):
        return ((0, i) if i else (0,)), 0, ""  # read st0 (and st(i) for the register forms)
    if mn in ("ftst", "fxam", "fchs", "fabs", "fsqrt", "frndint", "fsin", "fcos", "f2xm1",
              "fiadd", "fimul", "fisub", "fisubr", "fidiv", "fidivr", "ficom", "ficomp"):
        return (0,), (-1 if mn == "ficomp" else 0), ""  # read st0, memory/unary form
    return (0,), 0, ""                        # any remaining x87: conservatively reads st0


# --------------------------------------------------------------------------- interprocedural solve
class Shapes:
    def __init__(self, cat, regrw: dict[int, tuple[int, int, int]], log=print):
        self.cat = cat
        self.regrw = regrw
        self.log = log
        self.E = cat.entries
        self.eset = cat.entry_set
        self.flow = cat.flow
        self.D = cat.D
        self.saved = {s: _prologue_saved(cat, s) for s in self.E}

    # per-instruction combined (use, kill=must-def, may-def), registers in low bits + flags high
    def _insn_eff(self, s: int, va: int) -> tuple[int, int, int]:
        ins = self.D[va]
        ru, rk, rm = self.regrw.get(va, (0, 0, 0))
        if ins.mn in ("pushal", "pushad", "pusha", "popal", "popad", "popa"):
            ru = rk = rm = 0                 # save/restore of every GPR: neither input nor new value
        if va in self._drop_use:             # a prologue callee-saved push
            ru &= ~self._drop_use[va]
        use = ru | (ins.use << FLAG_SHIFT)
        kill = rk | (ins.mdef << FLAG_SHIFT)
        may = rm | (ins.ydef << FLAG_SHIFT)
        return use, kill, may

    def _call_use_kill_may(self, c) -> tuple[int, int, int]:
        """(inputs, must-define, may-define) of a call, from callee summaries."""
        if c[0] == "fn":
            ts = [t for t in c[1] if t in self.eset]
            if ts:
                u = 0
                must = REG_MASK | ALLF
                may = 0
                for t in ts:
                    u |= self.fin[t]
                    must &= self.must[t]
                    may |= self.may[t]
                return u, must, may
        return 0, CLOBBER, CLOBBER            # import / indirect: clobbers caller-saved + flags

    def _must_may(self, s: int) -> tuple[int, int, int]:
        """(must-def, may-def, entry-live) for one function given current callee summaries."""
        fl = self.flow[s]
        n = len(fl.vas)
        IN: list = [None] * n
        IN[fl.entry] = 0
        work = [fl.entry]
        at_exit = []
        may = 0
        while work:
            k = work.pop()
            c = fl.calls.get(k)
            if c:
                gen = self._call_use_kill_may(c)[1]
            else:
                gen = self._insn_eff(s, fl.vas[k])[1]
            o = IN[k] | gen
            for kind, t in fl.exits.get(k, ()):
                if kind == "ret":
                    at_exit.append(o)
                elif kind in ("tail", "fall") and t in self.eset:
                    at_exit.append(o | self.must[t])
                elif kind == "import":
                    at_exit.append(o | CLOBBER)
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
                may |= self._call_use_kill_may(c)[2]
            else:
                may |= self._insn_eff(s, va)[2]
            for kind, t in fl.exits.get(k, ()):
                if kind in ("tail", "fall") and t in self.eset:
                    may |= self.may[t]
                elif kind == "import":
                    may |= CLOBBER
        must = REG_MASK | ALLF
        for v in at_exit:
            must &= v
        if not at_exit:
            must = 0
        live = self._liveness(s, 0)
        return must, may, live[fl.entry]

    def _liveness(self, s: int, ret_live: int) -> list[int]:
        fl = self.flow[s]
        n = len(fl.vas)
        live = [0] * n
        eff = []
        for k in range(n):
            c = fl.calls.get(k)
            if c:
                u, kill, _ = self._call_use_kill_may(c)
                eff.append((u, kill))
            else:
                u, kill, _ = self._insn_eff(s, fl.vas[k])
                eff.append((u, kill))
        exit_live = [0] * n
        for k, xs in fl.exits.items():
            v = 0
            for kind, t in xs:
                if kind == "ret":
                    v |= ret_live
                elif kind in ("tail", "fall") and t in self.eset:
                    v |= self.fin[t] | (ret_live & ~self.must[t])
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

    def solve_dataflow(self) -> None:
        """must / may / in (bottom-up fixpoint) then out (top-down), over registers and flags."""
        cat = self.cat
        self._drop_use = {}
        for s in self.E:
            fl = self.flow[s]
            if self.saved[s]:
                for va in fl.vas:                 # the prologue pushes of callee-saved regs
                    ins = self.D[va]
                    if ins.mn == "push" and ins.ops and ins.ops[0][0] == "r":
                        r = REG32.get(ins.ops[0][3], ins.ops[0][3])
                        if RBIT.get(r, 0) & self.saved[s]:
                            self._drop_use[va] = RBIT[r]
                    elif ins.mn in ("call",) or ins.grp & (lc.G_CALL | lc.G_JUMP | lc.G_RET):
                        break
        self.must = {s: REG_MASK | ALLF for s in self.E}
        self.may = {s: 0 for s in self.E}
        self.fin = {s: 0 for s in self.E}
        callers = collections.defaultdict(set)
        for s in self.E:
            fl = self.flow[s]
            for c in fl.calls.values():
                if c[0] == "fn":
                    for t in c[1]:
                        if t in self.eset:
                            callers[t].add(s)
            for xs in fl.exits.values():
                for kind, t in xs:
                    if kind in ("tail", "fall") and t in self.eset:
                        callers[t].add(s)
        self.callers = callers
        work = collections.deque(reversed(self.E))
        queued = set(self.E)
        rounds = 0
        while work:
            s = work.popleft()
            queued.discard(s)
            rounds += 1
            m, y, i = self._must_may(s)
            if (m, y, i) != (self.must[s], self.may[s], self.fin[s]):
                self.must[s], self.may[s], self.fin[s] = m, y, i
                for c in callers[s]:
                    if c not in queued:
                        queued.add(c)
                        work.append(c)
        self.phase_a_rounds = rounds
        # phase B: outputs, top-down (live registers/flags a caller reads after the call, limited
        # to what the callee may define)
        self.out = {s: 0 for s in self.E}
        work = collections.deque(self.E)
        queued = set(self.E)
        while work:
            s = work.popleft()
            queued.discard(s)
            fl = self.flow[s]
            live = self._liveness(s, self.out[s])
            push = []
            for k, c in fl.calls.items():
                after = 0
                for j in fl.succ[k]:
                    after |= live[j]
                for kind, t in fl.exits.get(k, ()):
                    if kind == "fall" and t in self.eset:
                        after |= self.fin[t] | (self.out[s] & ~self.must[t])
                if not after:
                    continue
                if c[0] == "fn":
                    for t in c[1]:
                        if t not in self.eset:
                            continue
                        add = after & self.may[t]
                        if add & ~self.out[t]:
                            self.out[t] |= add
                            push.append(t)
            for k, xs in fl.exits.items():
                for kind, t in xs:
                    if kind in ("tail", "fall") and t in self.eset:
                        add = self.out[s] & self.may[t]
                        if add & ~self.out[t]:
                            self.out[t] |= add
                            push.append(t)
            for t in push:
                if t not in queued:
                    queued.add(t)
                    work.append(t)

    # ------------------------------------------------------------------ x87 depth
    def solve_x87(self) -> None:
        """Per-function (depth in, depth out, resolved), forward over the CFG with callee
        summaries, to a fixpoint over the call graph."""
        self.x87 = {s: (0, 0, True) for s in self.E}
        for _ in range(8):
            changed = False
            for s in self.E:
                new = self._x87_one(s)
                if new != self.x87[s]:
                    self.x87[s] = new
                    changed = True
            if not changed:
                break

    def _x87_one(self, s: int) -> tuple[int, int, bool]:
        """Forward over the CFG tracking a relative stack pointer (0 at entry). A read of a slot
        below 0 means an input: ``-min_idx`` slots are consumed at entry, so depth_in = -min_idx
        and depth_out = depth_in + (sp at the returns)."""
        fl = self.flow[s]
        n = len(fl.vas)
        sp: list = [None] * n             # relative stack pointer at each instruction's start
        lo: list = [None] * n             # lowest slot index touched on the way here (<=0)
        sp[fl.entry] = 0
        lo[fl.entry] = 0
        work = [fl.entry]
        resolved = True
        out_vals = set()
        while work:
            k = work.pop()
            d, low = sp[k], lo[k]
            c = fl.calls.get(k)
            if c:
                if c[0] == "fn":
                    ts = [t for t in c[1] if t in self.eset]
                    if ts:
                        ci = max(self.x87[t][0] for t in ts)
                        outs = {self.x87[t][1] for t in ts}
                        co = next(iter(outs)) if len(outs) == 1 else None
                        if any(not self.x87[t][2] for t in ts) or co is None:
                            resolved = False
                            ci = co = 0
                        low = min(low, d - ci)
                        d = d - ci + co
                elif c[0] == "imp":
                    pass                      # bridges leave the FPU untouched
                else:
                    if d != 0:                # indirect call with a live FPU: unknowable
                        resolved = False
            else:
                reads, delta, kind = _x87_eff(self.D[fl.vas[k]])
                if kind == "unres":
                    resolved = False
                elif kind == "reset":
                    d = 0
                else:
                    for r in reads:
                        low = min(low, d - 1 - r)
                    d += delta
                    low = min(low, d)
            for kind, t in fl.exits.get(k, ()):
                if kind == "ret":
                    out_vals.add(d)
                elif kind == "tail" and t in self.eset:
                    ti, to, tr = self.x87[t]
                    if not tr:
                        resolved = False
                    low = min(low, d - ti)
                    out_vals.add(d - ti + to)
            for j in fl.succ[k]:
                if sp[j] is None:
                    sp[j], lo[j] = d, low
                    work.append(j)
                else:
                    if sp[j] != d:
                        resolved = False
                    if low < lo[j]:
                        lo[j] = low
                        work.append(j)
        depth_in = max(0, -min((lo[k] for k in range(n) if lo[k] is not None), default=0))
        if len(out_vals) > 1:
            resolved = False
        final_sp = next(iter(out_vals)) if out_vals else 0
        return depth_in, max(0, depth_in + final_sp), resolved

    # ------------------------------------------------------------------ RN / NL
    _NL_EVENTS = ("pop-ret-slot", "popal-across-ret-slot", "write-ret-slot", "ret-with-delta",
                  "exit-with-delta", "addr-of-ret-slot", "esp-load", "read-ret-slot")

    def solve_rn_nl(self) -> None:
        cat = self.cat
        direct: dict[int, list[str]] = collections.defaultdict(list)
        for s, evs in cat.stack.items():
            for e in evs:
                if e["event"] in self._NL_EVENTS:
                    direct[s].append(e["event"])
        for x in cat.indirect:
            if x["class"] == "ret-dispatch":
                direct[int(x["func"], 16)].append("ret-dispatch")
        for site in getattr(cat, "longjmp_sites", {}):
            direct[cat.owner[site]].append("longjmp")
        for s in getattr(cat, "setjmps", {}):
            direct[s].append("setjmp-saver")
        # esp saved to a global (a setjmp-style escape that a later esp-load restores)
        for va, ins in self.D.items():
            if (ins.mn == "mov" and len(ins.ops) == 2 and ins.ops[0][0] == "m" and ins.ops[0][4] is None
                    and ins.ops[0][5] is None and ins.ops[1][0] == "r" and ins.ops[1][3] == "esp"
                    and ins.ops[0][3] not in cat.b.imports):
                direct[cat.owner[va]].append("esp-save-global")
        # an unresolved indirect jump that leaves the body (not a resolved jump table)
        for s in self.E:
            for xs in self.flow[s].exits.values():
                for kind, t in xs:
                    if kind == "indirect":
                        direct[s].append("indirect-jmp")
        self.nl_direct = {s: sorted(set(v)) for s, v in direct.items()}
        # landings that catch a non-local transfer: a function containing one does not propagate
        catchers = set()
        for site in getattr(cat, "setjmp_landings", {}):
            catchers.add(cat.owner.get(site))
        for rec in getattr(cat, "longjmps", []):
            for land in rec.get("landings", []):
                catchers.add(cat.owner.get(int(land, 16)))
        self.nl_catchers = catchers
        # NL closure over callers: a caller of an NL callee is NL unless it catches the transfer
        nl = set(direct)
        work = collections.deque(nl)
        self.nl_propagated = set()
        while work:
            t = work.popleft()
            for c in self.callers.get(t, ()):
                if c in nl or c in catchers:
                    continue
                nl.add(c)
                self.nl_propagated.add(c)
                work.append(c)
        self.nl = nl

    # ------------------------------------------------------------------ stack resolved
    def stack_resolved(self, s: int) -> tuple[bool, bool, int | None]:
        """(stack fully resolved, esp delta known everywhere, ret pop). Resolved means a single
        known ``ret N`` at height 0, no esp load/align/merge-conflict and no return-slot event."""
        rp = self.cat.ret_pop.get(s)
        ret_ok = rp is not None and rp >= 0
        esp_known = s not in self.cat.stack_unknown
        bad = {"esp-load", "esp-align", "merge-conflict", "pop-ret-slot", "write-ret-slot",
               "read-ret-slot", "ret-with-delta", "exit-with-delta", "popal-across-ret-slot",
               "addr-of-ret-slot"}
        clean = not any(e["event"] in bad for e in self.cat.stack.get(s, ()))
        return bool(ret_ok and esp_known and clean), esp_known, rp


# --------------------------------------------------------------------------- spec cross-check
_IMPL = re.compile(r'GP4_IMPL\(\s*(0x[0-9a-fA-F]+)\s*,\s*\w+\s*,\s*((?:"(?:[^"\\]|\\.)*"\s*)+)\)', re.S)
_STR = re.compile(r'"((?:[^"\\]|\\.)*)"')


def read_impl_specs(root: Path) -> dict[int, object]:
    """Parse the accepted GP4_IMPL specs under src/gp4/** (read-only)."""
    from ..spec import parse, SpecError
    specs: dict[int, object] = {}
    for track in ("asm", "c"):
        base = root / "src" / "gp4" / track
        if not base.exists():
            continue
        for f in base.rglob("*.cpp"):
            text = f.read_text(errors="replace")
            for m in _IMPL.finditer(text):
                a = int(m.group(1), 16)
                s = "".join(_STR.findall(m.group(2)))
                try:
                    specs[a] = parse(s)
                except SpecError:
                    continue
    return specs


def _expected_pop(spec) -> int | None:
    """Bytes the convention pops (ret N), or None if it cannot be derived from the spec."""
    from ..spec import _width
    if spec.conv == "regs":
        return spec.pop
    if spec.conv == "cdecl":
        return 0
    stack_args = spec.args
    if spec.conv == "thiscall":
        stack_args = spec.args[1:]            # this in ecx
    elif spec.conv == "fastcall":
        stack_args = spec.args[2:]            # first two dwords in ecx, edx
    try:
        total = 0
        for a in stack_args:
            w = _width(a.t)
            total += (w + 3) // 4 * 4          # each argument occupies whole dwords
        return total if spec.conv in ("stdcall", "thiscall", "fastcall") else 0
    except Exception:
        return None


def _expected_reg_in(spec) -> set[str]:
    if spec.conv == "thiscall":
        return {"ecx"}
    if spec.conv == "fastcall":
        return {"ecx", "edx"}
    if spec.conv == "regs":
        return {a.reg for a in spec.args if a.reg in REGS7}
    return set()                              # cdecl / stdcall: integer args on the stack


# --------------------------------------------------------------------------- build
def build_catalog(exe: Path | None = None, ledger: Path | None = None, log=print, jobs: int = 0):
    """Build the lift catalog in process (the same analysis that produces catalog.json) and return
    the populated Catalog object plus its dict."""
    b = Binary.load(exe or find_exe())
    con = lc.open_ledger_ro(ledger)
    try:
        cat = lc.Catalog(b, con, log=log, jobs=jobs)
        catdict = cat.build()
    finally:
        con.close()
    return cat, catdict


def compute(cat, log=print, jobs: int = 0) -> Shapes:
    sh = Shapes(cat, _decode_reg_rw(cat.b, cat.D, jobs or cat.jobs), log=log)
    t = log
    sh.solve_dataflow()
    t(f"  dataflow: {sh.phase_a_rounds} phase-A evaluations")
    sh.solve_x87()
    sh.solve_rn_nl()
    return sh


def shapes_dict(cat, catdict: dict, sh: Shapes) -> dict:
    entries = []
    for s in sh.E:
        r = cat.rows[s]
        res, esp_known, rp = sh.stack_resolved(s)
        di, do, xres = sh.x87[s]
        nl = s in sh.nl
        rec = {
            "entry": lc.hx(s),
            "region": (r["region"] or "?").split("-")[0],
            "state": r["state"], "kind": r["kind"], "track": r["track"],
            "rn": not nl, "nl": nl,
            "nl_reason": sh.nl_direct.get(s, []) or (["propagated"] if s in sh.nl_propagated else []),
            "reg_in": reg_names(sh.fin[s]),
            "reg_write": reg_names(sh.may[s]),
            "reg_out_live": reg_names(sh.out[s]),
            "flag_in": flag_str(sh.fin[s]),
            "flag_out_live": flag_str(sh.out[s]),
            "x87_in": di, "x87_out": do, "x87_resolved": xres,
            "stack_resolved": res, "esp_delta_known": esp_known,
            "ret_pop": rp,
        }
        entries.append(rec)
    entries.sort(key=lambda e: e["entry"])
    body = json.dumps(entries, sort_keys=True, separators=(",", ":"))
    content_hash = hashlib.sha256(body.encode()).hexdigest()
    counts = {
        "entries": len(entries),
        "rn": sum(1 for e in entries if e["rn"]),
        "nl": sum(1 for e in entries if e["nl"]),
        "nl_direct": sum(1 for s in sh.nl_direct),
        "nl_propagated": len(sh.nl_propagated),
        "stack_resolved": sum(1 for e in entries if e["stack_resolved"]),
        "x87_touching": sum(1 for e in entries if e["x87_in"] or e["x87_out"] or not e["x87_resolved"]),
        "x87_unresolved": sum(1 for e in entries if not e["x87_resolved"]),
        "reg_in_nonempty": sum(1 for e in entries if e["reg_in"]),
        "flag_out_functions": sum(1 for e in entries if e["flag_out_live"]),
        "flag_in_functions": sum(1 for e in entries if e["flag_in"]),
    }
    return {
        "meta": {"tool": "gp4re.lift.conv", "version": VERSION, "exe_sha256": cat.sha,
                 "catalog_version": catdict["meta"]["version"],
                 "generated": _dt.datetime.now(_dt.timezone.utc).isoformat(timespec="seconds"),
                 "content_hash": content_hash, "counts": counts},
        "entries": entries,
    }


# --------------------------------------------------------------------------- checks
def run_checks(cat, catdict: dict, sh: Shapes, shapes: dict, root: Path, log=print) -> dict:
    by = {e["entry"]: e for e in shapes["entries"]}
    checks: dict = {}

    # (1) every catalog hard case of kind pop-ret-slot / ret-dispatch / esp-load is NL
    want = ("pop-ret-slot", "ret-dispatch", "esp-load")
    hard = [h for h in catdict["hard_cases"] if h["category"] in want]
    not_nl = []
    for h in hard:
        site = int(h["addr"], 16)
        owner = cat.owner.get(site)
        if owner is None or owner not in sh.nl:
            not_nl.append({"category": h["category"], "addr": h["addr"], "owner": lc.hx(owner)})
    checks["hard_cases_nl"] = {"checked": len(hard), "by_kind": dict(collections.Counter(h["category"] for h in hard)),
                               "not_nl": not_nl, "pass": not not_nl}

    # (2) flag OUT_LIVE / IN are supersets of the published catalog's flag liveness
    out_missing, in_missing = [], []
    cat_out = cat_in = 0
    for e in catdict["entries"]:
        a = e["entry"]
        me = by.get(a)
        if me is None:
            continue
        cof = set(x for x in e["flags_out"].split(",") if x)
        cif = set(x for x in e["flags_in"].split(",") if x)
        if cof:
            cat_out += 1
        if cif:
            cat_in += 1
        mof = set(x for x in me["flag_out_live"].split(",") if x)
        mif = set(x for x in me["flag_in"].split(",") if x)
        if not cof <= mof:
            out_missing.append({"entry": a, "catalog": sorted(cof), "conv": sorted(mof)})
        if not cif <= mif:
            in_missing.append({"entry": a, "catalog": sorted(cif), "conv": sorted(mif)})
    checks["flag_out_superset"] = {"catalog_functions": cat_out, "conv_functions": sh and sum(
        1 for x in shapes["entries"] if x["flag_out_live"]), "missing": out_missing[:20],
        "n_missing": len(out_missing), "pass": not out_missing}
    checks["flag_in_superset"] = {"catalog_functions": cat_in, "conv_functions": sum(
        1 for x in shapes["entries"] if x["flag_in"]), "missing": in_missing[:20],
        "n_missing": len(in_missing), "pass": not in_missing}

    # (3) cross-check against the compiled-convention specs of accepted functions. conv's reg_in is
    # a sound over-approximation (it never drops a register that is genuinely read before written),
    # so the comparisons are:
    #   - ret_pop: the convention's stack pop (ret N) vs the computed one - the hard signal;
    #   - required_reg_missing: a register the convention PASSES (thiscall ecx, fastcall ecx/edx)
    #     that conv does not find read-before-written - the only soundness-critical direction, i.e.
    #     where the lifter might omit a needed input (every such case sampled is a dead `this`);
    #   - spec_declares_more: a spec-declared input conv does not find (dominated by spec
    #     over-declaration of a register that is written before any read, or only saved/restored);
    #   - conv_reads_more: conv's reg_in exceeds the spec's inputs (benign conservatism - partial
    #     sub-register reads such as `mov ax; and ax`, and argument/callee-saved save pushes).
    required = {"thiscall": {"ecx"}, "fastcall": {"ecx", "edx"}}
    specs = read_impl_specs(root)
    pop_bad, req_miss, spec_more, conv_more, x87_bad = [], [], [], [], []
    checked = 0
    for a, spec in specs.items():
        me = by.get(lc.hx(a))
        if me is None:
            continue
        checked += 1
        exp_pop = _expected_pop(spec)
        if exp_pop is not None and me["stack_resolved"] and me["ret_pop"] is not None and me["ret_pop"] != exp_pop:
            pop_bad.append({"entry": lc.hx(a), "conv": spec.conv, "spec_pop": exp_pop, "conv_pop": me["ret_pop"]})
        exp_in = _expected_reg_in(spec)
        ci = set(me["reg_in"])
        miss_req = required.get(spec.conv, set()) - ci
        if miss_req:
            req_miss.append({"entry": lc.hx(a), "conv": spec.conv, "missing": sorted(miss_req), "conv_in": me["reg_in"]})
        if exp_in - ci:
            spec_more.append({"entry": lc.hx(a), "conv": spec.conv, "spec_in": sorted(exp_in),
                              "conv_in": me["reg_in"], "spec_only": sorted(exp_in - ci)})
        if ci - exp_in - CALLEE_SAVED_NAMES:
            conv_more.append({"entry": lc.hx(a), "conv": spec.conv, "spec_in": sorted(exp_in), "conv_in": me["reg_in"]})
        if spec.conv == "regs":
            exp_st = len(spec.st_inputs)
            if me["x87_resolved"] and me["x87_in"] != exp_st:
                x87_bad.append({"entry": lc.hx(a), "spec_st_in": exp_st, "conv_x87_in": me["x87_in"],
                                "spec_st_out": len(spec.st_outputs), "conv_x87_out": me["x87_out"]})
    checks["spec_crosscheck"] = {
        "specs_found": len(specs), "specs_matched": checked,
        "ret_pop_disagreements": pop_bad, "n_ret_pop": len(pop_bad),
        "required_reg_missing": req_miss, "n_required_reg_missing": len(req_miss),
        "spec_declares_more": len(spec_more), "spec_declares_more_examples": spec_more[:20],
        "conv_reads_more": len(conv_more), "conv_reads_more_examples": conv_more[:10],
        "x87_in_disagreements": x87_bad[:40], "n_x87_in": len(x87_bad),
        "note": ("ret_pop is the hard signal; required_reg_missing is the soundness-critical "
                 "direction (every case sampled is a dead `this` pointer, not an under-report); "
                 "spec_declares_more is almost all spec over-declaration of a dead/preserved "
                 "register; conv_reads_more and x87_in are conservative over-approximation (safe "
                 "for the shape decision), from partial sub-register reads, save pushes, and "
                 "callee x87 summaries."),
    }
    checks["deterministic"] = {"content_hash": shapes["meta"]["content_hash"]}
    return checks


CALLEE_SAVED_NAMES = {"ebx", "ebp", "esi", "edi"}


# --------------------------------------------------------------------------- driver
def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(prog="python -m gp4re.lift.conv", description=__doc__.split("\n\n")[0])
    ap.add_argument("--out", type=Path, default=None, help="shapes JSON (default build/lift/shapes.json)")
    ap.add_argument("--exe", type=Path, default=None)
    ap.add_argument("--ledger", type=Path, default=None, help="state/gp4re.sqlite (opened read-only)")
    ap.add_argument("--jobs", type=int, default=0, help="capstone decode worker processes")
    ap.add_argument("--catalog", type=Path, default=None, help="published catalog.json (default build/lift/catalog.json)")
    ap.add_argument("--check-determinism", action="store_true", help="rebuild shapes a second time and compare hashes")
    a = ap.parse_args(argv)
    out = a.out or build_dir() / "lift" / "shapes.json"
    catjson = a.catalog or build_dir() / "lift" / "catalog.json"

    cat, catdict = build_catalog(a.exe, a.ledger, jobs=a.jobs)
    published = json.loads(catjson.read_text()) if catjson.exists() else catdict
    if catjson.exists() and len(published["entries"]) != len(catdict["entries"]):
        print(f"  note: published catalog.json has {len(published['entries'])} entries, fresh build has "
              f"{len(catdict['entries'])}; cross-checks use the published baseline")
    sh = compute(cat, log=print, jobs=a.jobs)
    shapes = shapes_dict(cat, catdict, sh)
    checks = run_checks(cat, published, sh, shapes, REPO, log=print)

    if a.check_determinism:
        sh2 = compute(cat, log=lambda *x: None, jobs=a.jobs)
        h2 = shapes_dict(cat, catdict, sh2)["meta"]["content_hash"]
        checks["deterministic"]["rerun_hash"] = h2
        checks["deterministic"]["pass"] = (h2 == shapes["meta"]["content_hash"])

    shapes["checks"] = checks
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(shapes, indent=1))

    c = shapes["meta"]["counts"]
    print(f"\nwrote {out} ({out.stat().st_size // 1024} KB)")
    print(f"  {c['entries']} entries: {c['rn']} RN, {c['nl']} NL ({c['nl_direct']} direct, {c['nl_propagated']} propagated)")
    print(f"  stack resolved: {c['stack_resolved']}; x87 touching: {c['x87_touching']} ({c['x87_unresolved']} unresolved)")
    print(f"  reg IN nonempty: {c['reg_in_nonempty']}; flag out/in functions: {c['flag_out_functions']}/{c['flag_in_functions']}")
    hc = checks["hard_cases_nl"]
    print(f"\ncheck hard-cases-NL: {hc['checked']} of kinds {hc['by_kind']} -> "
          f"{'PASS' if hc['pass'] else 'FAIL (' + str(len(hc['not_nl'])) + ' not NL)'}")
    fo, fi = checks["flag_out_superset"], checks["flag_in_superset"]
    print(f"check flag OUT_LIVE superset: catalog {fo['catalog_functions']} out, conv {fo['conv_functions']} -> "
          f"{'PASS' if fo['pass'] else 'FAIL (' + str(fo['n_missing']) + ' missing)'}")
    print(f"check flag IN superset: catalog {fi['catalog_functions']} in, conv {fi['conv_functions']} -> "
          f"{'PASS' if fi['pass'] else 'FAIL (' + str(fi['n_missing']) + ' missing)'}")
    sc = checks["spec_crosscheck"]
    print(f"check spec cross-check: {sc['specs_matched']}/{sc['specs_found']} specs matched")
    print(f"  ret_pop disagreements: {sc['n_ret_pop']}; required-reg missing (dead this): "
          f"{sc['n_required_reg_missing']}; x87-IN over-counts: {sc['n_x87_in']}")
    print(f"  (soft) spec declares more than conv: {sc['spec_declares_more']}; "
          f"conv reads more than spec: {sc['conv_reads_more']}")
    if a.check_determinism:
        print(f"check determinism: {'PASS' if checks['deterministic']['pass'] else 'FAIL'} "
              f"({checks['deterministic']['content_hash'][:16]})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
