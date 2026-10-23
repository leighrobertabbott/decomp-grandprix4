"""In-game harness (verification tier T2) - ``gp4re runtime ...``.

  prepare          copy the install to runtime/GP4 (the original folder is never modified)
  install [all]    build hook/ + every reconstruction into runtime/GP4/dinput8.dll and write
                   gp4hook.ini: accepted functions hooked (or only accepted-runtime ones),
                   coverage armed if GP4RE_COVERAGE=1, every hook listed but off if
                   GP4RE_HOOKS=0 (a measurement run of the original game)
  uninstall        remove the proxy DLL from runtime/GP4
  coverage-import  turn runtime/GP4/coverage.log into goals: <prefix>-mark0, -mark1, ...

The game is launched by a human (or a desktop-automation agent) from runtime/GP4
exactly as the user normally launches it; gp4hook.log records what was installed.
tools/m0_report.py reads the logs of a run.

Re-running install rewrites [hooks] and [coverage] but keeps [telemetry], [watch],
[marks], [measure] and [snapshot] exactly as they are in an existing gp4hook.ini, comments and
all (hand edits survive; delete a section to get its default back); a fresh ini gets
the M0 defaults below.

Every address install hands the hook to patch (a coverage INT3, a [hooks] jmp, the
telemetry call site) is first checked against a recursive-descent decode of the
runtime GP4.exe (CodeMap): a byte inside a decoded instruction or a jump table is
never patched, because a patch there would change what the game computes.
"""
from __future__ import annotations

import bisect
import hashlib
import os
import re
import shutil
import sqlite3
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from . import db as dbm
from . import msvc
from .paths import REPO, build_dir, db_path, find_game_dir, main_root

HOOK_CFLAGS = ["/nologo", "/c", "/O2", "/Oy-", "/arch:IA32", "/fp:precise", "/MT", "/EHsc", "/GS-",
               "/std:c++17", "/W3", "/Zc:threadSafeInit-", "/D_CRT_SECURE_NO_WARNINGS", "/DGP4_HOOK=1"]

# Sections of gp4hook.ini that install leaves alone once they exist, with the defaults a
# fresh ini gets: the first in-game measurement (plan M0). 0x40f960 is the `call 0x4362cd`
# (sim step) inside the tick wrapper 0x40f943: one telemetry row per single-player step.
KEPT_SECTIONS = {
    "telemetry": ["; a `call rel32` that runs once per sim tick; rows go to telemetry.csv",
                  "callsite=0x40f960"],
    "watch": ["; name=type@addr or name=type@[addr]+off; types i8 u8 i16 u16 i32 u32 x8 x16 x32 f32 f64",
              "clock=i32@0x66d814", "step=i32@0x63b830", "stepper=i32@0x7ad8b8", "dtms=i32@0x679b10",
              "dtfrac=u16@0x679b54", "net=u8@0x7ab020", "linkmode=u8@0x7aafd4", "cwnorm=u16@0x6f29a6",
              "car0x=i32@0x66fef0", "car0z=i32@0x66fef4"],
    "marks": ["; virtual key that writes a phase mark (0x78 = F9)", "key=0x78"],
    "measure": ["; probes in gp4hook.log / gp4hook_vm.log; stxt_guard traps any touch of the stxt sections",
                "integrity=1", "vmmap=1", "threads=1", "stxt_guard=1"],
    "snapshot": ["; sim-step entry snapshots for the capture/replay oracle (hook/src/snapshot.h), in",
                 "; captures/<session>/; first = steps from the start, every = then every k-th step",
                 "enabled=0", "session=s1", "first=600", "every=30", "max=1500"],
    "snapshot_sites": ["; more `call rel32` sites whose target's entry state is snapshotted (needs [snapshot]",
                       "; enabled=1): 0x<site>=first=<n> every=<k> max=<m> heap=<h> wait=0|1 (gp4hook.cpp)"],
}


def runtime_dir() -> Path:
    return main_root() / "runtime" / "GP4"


def prepare(fresh: bool = False) -> Path:
    src = find_game_dir()
    dst = runtime_dir()
    if dst.exists() and fresh:
        shutil.rmtree(dst)
    if not dst.exists():
        print(f"copying {src} -> {dst} ...")
        shutil.copytree(src, dst)
    return dst


def build_hook() -> Path:
    """hook/src/*.cpp + every reconstruction -> build/hook/dinput8.dll.

    Objects are cached in build/hook/obj by content (source, every header it can include,
    flags), compiled in parallel, and linked through a response file: thousands of object
    paths do not fit on a Windows command line.
    """
    env = msvc.msvc_env()
    out = build_dir() / "hook"
    obj_dir = out / "obj"
    obj_dir.mkdir(parents=True, exist_ok=True)
    hook_src = REPO / "hook" / "src"
    files = sorted(hook_src.glob("*.cpp")) + [p for p in msvc.sources(REPO) if p.name != "gp4_freestanding.cpp"]
    headers = sorted((REPO / "include").rglob("*.h")) + sorted(hook_src.glob("*.h"))
    salt = hashlib.sha1(b"".join(p.read_bytes() for p in headers) + " ".join(HOOK_CFLAGS).encode()).digest()

    def compile_one(f: Path) -> tuple[Path | None, str]:
        obj = obj_dir / f"{f.stem}.{hashlib.sha1(f.read_bytes() + salt).hexdigest()[:16]}.obj"
        if obj.exists():
            return obj, ""
        tmp = obj.with_name(obj.stem + f".{os.getpid()}.tmp.obj")
        rc, log = msvc._run(["cl", *HOOK_CFLAGS, f"/I{REPO / 'include'}", f"/Fo{tmp}", str(f)], env, REPO)
        if rc:
            tmp.unlink(missing_ok=True)
            return None, f"{f}:\n{log[-3000:]}"
        os.replace(tmp, obj)
        return obj, ""

    with ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as pool:
        results = list(pool.map(compile_one, files))
    errors = [e for o, e in results if o is None]
    if errors:
        raise SystemExit(f"hook build failed ({len(errors)} files), first: {errors[0]}")
    dll = out / "dinput8.dll"
    rsp = out / "link.rsp"
    rsp.write_text("\n".join(f'"{o}"' for o, _ in results) + "\n", encoding="utf-8")
    rc, log = msvc._run(["link", "/nologo", "/DLL", f"/DEF:{REPO / 'hook' / 'src' / 'dinput8.def'}",
                         "/OPT:NOREF", "/SAFESEH:NO", f"/OUT:{dll}", f"@{rsp}", "kernel32.lib", "user32.lib"], env, REPO)
    if rc:
        raise SystemExit(f"hook link failed:\n{log[-3000:]}")
    print(f"built {dll}: {len(files)} sources")
    return dll


def _connect_ro() -> sqlite3.Connection:
    """The ledger, read-only: install only reads it."""
    con = sqlite3.connect(f"file:{db_path().as_posix()}?mode=ro", uri=True, timeout=60)
    con.row_factory = sqlite3.Row
    return con


def _ini_sections(text: str) -> dict[str, list[str]]:
    """section name (lower case) -> its lines, without the [header]."""
    out: dict[str, list[str]] = {}
    cur = None
    for line in text.splitlines():
        m = re.match(r"\s*\[([^\]]+)\]", line)
        if m:
            cur = m.group(1).strip().lower()
            out[cur] = []
        elif cur is not None:
            out[cur].append(line)
    return out


# ------------------------------------------------------------------ patch placement
# CodeMap.flags bits, one byte per .text byte
START, INSIDE, TABLE, ALT_START, ALT_INSIDE = 1, 2, 4, 8, 16


class CodeMap:
    """GP4.exe's .text as recursive descent decodes it, so patches go only where they
    cannot change what the game computes.

    Roots: the direct call targets and the entry point the analysis trusts (functions with
    source 'entry'/'call', kind not 'data', not invalid) and every jump-table target. From
    each root it follows fall-through and direct jumps (a call target is a root of its
    own) up to ret/jmp/hlt/int3/ud2; indirect calls and jumps are not followed.
      flags[va - lo]  START: first byte of a decoded instruction; INSIDE: a later byte of
                      one; TABLE: a jump-table slot stored in .text
      entries[va]     where control arrives from: jump sites, the switch's function for a
                      jump-table target, None for a call target or the entry point
    An INT3 over an INSIDE byte changes an operand the game still uses and never fires,
    so it is never restored (0x44524f inside `or byte ptr [0x66d87c],0x40` was one).

    Code reached only through pointers (vtables, callbacks) is not decoded from those
    roots. add_candidates() decodes it from the patch addresses themselves (ALT_START /
    ALT_INSIDE, stopping where it meets the main decode), so a candidate inside another
    candidate's instruction is caught too; one that is neither is not proven safe, only
    not proven unsafe.
    """

    def __init__(self, exe: Path, con: sqlite3.Connection):
        from capstone import CS_ARCH_X86, CS_MODE_32, Cs
        from .binary import Binary
        b = Binary.load(exe)
        text = b.section(".text")
        lo, hi = self.lo, self.hi = text.va, text.va + text.vsize
        self.code = b.read(lo, hi - lo)
        self.md = Cs(CS_ARCH_X86, CS_MODE_32)
        self.md.detail = True
        self.flags = bytearray(hi - lo)
        self.entries: dict[int, list[int | None]] = {}
        work: list[int] = []

        def arrive(va: int, src: int | None) -> None:
            if lo <= va < hi:
                self.entries.setdefault(va, []).append(src)
                work.append(va)

        for r in con.execute("SELECT addr FROM functions WHERE source IN ('entry','call') "
                             "AND kind != 'data' AND invalid = 0"):
            arrive(r[0], None)
        for owner, table, n in con.execute("SELECT addr, table_addr, n FROM jtables"):
            for k in range(n):
                slot = table + 4 * k
                if lo <= slot and slot + 4 <= hi:
                    for i in range(slot - lo, slot - lo + 4):
                        self.flags[i] |= TABLE
                arrive(b.u32(slot), owner)
        self.n_insn = self._descend(work, START, INSIDE, START, arrive)
        self.n_alt = 0

    def _descend(self, work: list[int], start: int, inside: int, stop: int, arrive) -> int:
        """Decode from every address in `work` until a byte with a `stop` bit; returns the
        number of instructions decoded."""
        from capstone import CS_GRP_JUMP, CS_GRP_RET
        from capstone.x86 import X86_OP_IMM
        lo, hi, flags, n = self.lo, self.hi, self.flags, 0
        while work:
            a = work.pop()
            while lo <= a < hi and not flags[a - lo] & stop:
                ins = next(self.md.disasm(self.code[a - lo:a - lo + 16], a, 1), None)
                if ins is None:
                    break
                n += 1
                flags[a - lo] |= start
                for i in range(a + 1 - lo, min(a + ins.size, hi) - lo):
                    flags[i] |= inside
                g = ins.groups
                if CS_GRP_RET in g or ins.mnemonic in ("hlt", "int3", "ud2"):
                    break
                if CS_GRP_JUMP in g:
                    op = ins.operands[0] if ins.operands else None
                    if op is not None and op.type == X86_OP_IMM:
                        arrive(op.imm, a)
                    if ins.mnemonic == "jmp":
                        break
                a += ins.size
        return n

    def add_candidates(self, starts) -> None:
        """Decode from the patch candidates the main decode does not reach (pointer-only code),
        without touching what it found: such a decode stops where it meets main-decode bytes."""
        work = [a for a in starts if self.lo <= a < self.hi and not self.flags[a - self.lo] & (START | INSIDE | TABLE)]
        self.n_alt += self._descend(work, ALT_START, ALT_INSIDE, START | INSIDE | ALT_START | TABLE,
                                    lambda va, src: work.append(va))

    def is_start(self, va: int) -> bool:
        return self.lo <= va < self.hi and bool(self.flags[va - self.lo] & START)

    def covering(self, va: int) -> str:
        """The decoded instruction that va is a later byte of, for messages."""
        alt = not self.flags[va - self.lo] & INSIDE
        for s in range(va - 1, max(self.lo, va - 15) - 1, -1):
            if self.flags[s - self.lo] & (ALT_START if alt else START):
                ins = next(self.md.disasm(self.code[s - self.lo:s - self.lo + 16], s, 1), None)
                if ins is not None and s + ins.size > va:
                    return f"0x{s:08x} `{ins.mnemonic} {ins.op_str}`" + (
                        " (decoded from another patch candidate)" if alt else "")
        return "an instruction"

    def hazard(self, va: int, n: int = 1, owner_end: int | None = None) -> str | None:
        """Why writing n bytes at va would change code or data the game still uses, or None.

        n == 1 is a coverage INT3. n == 5 is a jmp/call patch over the start of the
        function [va, owner_end): its later bytes may go as long as nothing from outside
        that function arrives inside them."""
        end = owner_end if owner_end is not None else va + n
        for i in range(va, va + n):
            if not self.lo <= i < self.hi:
                continue
            f = self.flags[i - self.lo]
            if f & TABLE:
                return f"0x{i:08x} is a jump-table slot"
            if i == va and (f & INSIDE or f & ALT_INSIDE and not f & START):
                return f"0x{va:08x} is a later byte of the instruction at {self.covering(va)}"
            if i > va:
                for src in self.entries.get(i, ()):
                    if src is None:
                        return f"0x{i:08x}, inside the patch, is itself a call target"
                    if not va <= src < end:
                        return (f"0x{i:08x}, inside the patch, is jumped to from 0x{src:08x}, "
                                f"outside [0x{va:08x}, 0x{end:08x})")
        return None


def clash(va: int, n: int, windows: list[int]) -> int | None:
    """A 5-byte hook jmp window (start addresses, sorted) that [va, va + n) overlaps, other
    than one starting at va itself, or None. A coverage INT3 inside a hook's jmp would
    corrupt its rel32 and never fire; two overlapping jmps corrupt each other."""
    i = bisect.bisect_right(windows, va - 5)
    while i < len(windows) and windows[i] < va + n:
        if windows[i] != va:
            return windows[i]
        i += 1
    return None


def write_ini(rt: Path, only_runtime: bool, coverage: bool, hooks_on: bool = True) -> dict:
    con = _connect_ro()
    cm = CodeMap(rt / "GP4.exe", con)
    states = ("accepted-runtime",) if only_runtime else ("accepted", "accepted-runtime")
    rows = con.execute(f"SELECT l.addr, f.size, l.state FROM ledger l JOIN functions f ON f.addr=l.addr "
                       f"WHERE l.state IN ({','.join('?' * len(states))}) ORDER BY l.addr", states).fetchall()
    cov_starts = [r["addr"] for r in con.execute(
        "SELECT addr FROM functions WHERE kind='game' AND source IN "
        "('entry','call','data-ptr','imm-ptr','sweep-call') AND size >= 1 ORDER BY addr")] if coverage else []
    cm.add_candidates([r["addr"] for r in rows] + cov_starts)
    lines = ["; written by gp4re runtime install - edit 1/0 to toggle a reconstruction", "[hooks]"]
    listed, hooked, unsafe = 0, set(), []
    windows: list[int] = []        # every listed hook's jmp, on or off: a hand edit may turn it on
    for r in rows:
        if r["size"] < 5:
            lines.append(f"; 0x{r['addr']:08x} skipped: original is {r['size']} bytes (< 5-byte jmp patch)")
            continue
        why = cm.hazard(r["addr"], 5, r["addr"] + r["size"])
        if not why and clash(r["addr"], 5, windows) is not None:
            why = f"overlaps the jmp patch of the hook at 0x{clash(r['addr'], 5, windows):08x}"
        if why:
            lines.append(f"; 0x{r['addr']:08x} skipped: {why} (a jmp patch here would change live code)")
            unsafe.append((r["addr"], why))
            continue
        lines.append(f"0x{r['addr']:08x}={1 if hooks_on else 0} ; {dbm.name_of(con, r['addr'])} [{r['state']}]")
        windows.append(r["addr"])
        listed += 1
        if hooks_on:
            hooked.add(r["addr"])
    lines += ["", "[coverage]", f"enabled={1 if coverage else 0}", ""]
    ini = rt / "gp4hook.ini"
    old = _ini_sections(ini.read_text(errors="replace")) if ini.exists() else {}
    for sec, default in KEPT_SECTIONS.items():
        # an existing section is kept as it is, even when every key in it is commented out
        body = [ln for ln in old[sec] if ln.strip()] if sec in old else default
        lines += [f"[{sec}]", *body, ""]
    ini.write_text("\n".join(lines))
    site_problem = callsite_problem(cm, ini, windows, con)
    unarmed = []
    if coverage:
        # a function start is armed unless a reconstruction replaces it or the INT3 would
        # land inside decoded code or a listed hook's jmp; the hook skips the '; ...' lines
        # (strtoul gives 0)
        armed = []
        for a in cov_starts:
            if a in hooked:
                continue
            why = cm.hazard(a)
            if not why and clash(a, 1, windows) is not None:
                why = f"inside the jmp patch of the listed hook at 0x{clash(a, 1, windows):08x}"
            if why:
                unarmed.append((a, why))
            else:
                armed.append(a)
        (rt / "coverage_funcs.txt").write_text(
            "".join(f"0x{a:08x}\n" for a in armed)
            + "".join(f"; 0x{a:08x} not armed: {why}\n" for a, why in unarmed))
    con.close()
    return {"hooks": len(hooked), "listed": listed, "coverage": coverage, "unsafe_hooks": unsafe,
            "unarmed": unarmed, "callsite_problem": site_problem, "decoded": cm.n_insn, "alt": cm.n_alt}


def callsite_problem(cm: CodeMap, ini: Path, windows: list[int] = (), con: sqlite3.Connection | None = None
                     ) -> str | None:
    """Why the [telemetry] call site or a [snapshot_sites] site in `ini` is not a safe `call rel32`
    to redirect, or None. `windows`: hook jmp starts (sorted) they must not overlap. With `con`,
    a site in a function the main decode does not reach (found by a sweep) counts when the decode
    from that function's own start reaches it (CodeMap.add_candidates)."""
    secs = _ini_sections(ini.read_text(errors="replace"))
    m = re.search(r"^\s*callsite\s*=\s*(\w+)", "\n".join(secs.get("telemetry", [])), re.M)
    sites = [m.group(1)] if m else []
    sites += [ln.split("=", 1)[0].strip() for ln in secs.get("snapshot_sites", [])
              if "=" in ln and not ln.lstrip().startswith(";")]
    sites = [int(t, 16) for t in sites if re.fullmatch(r"(0x)?[0-9a-fA-F]+", t) and int(t, 16)]
    if con is not None:
        owners = [r[0] for va in sites if not cm.is_start(va) for r in con.execute(
            "SELECT addr FROM functions WHERE addr <= ? AND ? < end_addr AND kind != 'data' AND invalid = 0", (va, va))]
        if owners:
            cm.add_candidates(owners)
    for site in sites:
        if not cm.lo <= site < cm.hi or cm.code[site - cm.lo] != 0xE8:
            return f"callsite 0x{site:08x} is not a call rel32 in .text"
        if not cm.is_start(site) and not cm.flags[site - cm.lo] & ALT_START:
            return f"callsite 0x{site:08x} is not a decoded instruction start"
        w = clash(site, 5, list(windows))
        if w is not None or site in windows:
            return f"callsite 0x{site:08x} overlaps the jmp patch of the hook at 0x{site if w is None else w:08x}"
        why = cm.hazard(site, 5)
        if why:
            return why
    return None


def coverage_import(prefix: str) -> None:
    log = runtime_dir() / "coverage.log"
    con = dbm.connect()
    known = {r[0] for r in con.execute("SELECT addr FROM functions")}
    mark, seen = 0, {}
    for line in log.read_text().splitlines():
        if line.startswith("--- session start"):
            mark = 0
            continue
        m = re.match(r"--- mark (\d+)", line)
        if m:
            mark = int(m.group(1))
            continue
        h = re.match(r"0x([0-9a-f]{8})", line)
        if h and int(h.group(1), 16) in known:
            seen.setdefault(mark, set()).add(int(h.group(1), 16))
    with dbm.tx(con):
        for k, addrs in sorted(seen.items()):
            con.executemany("INSERT OR IGNORE INTO goals VALUES(?,?)", [(f"{prefix}-mark{k}", a) for a in addrs])
            print(f"goal {prefix}-mark{k}: {len(addrs)} functions first executed in this phase")


def main(a) -> None:
    if a.action == "prepare":
        print("runtime copy:", prepare(fresh=a.arg == "fresh"))
    elif a.action == "install":
        rt = prepare()
        dll = build_hook()
        shutil.copyfile(dll, rt / "dinput8.dll")
        res = write_ini(rt, only_runtime=a.arg == "runtime-only", coverage=os.environ.get("GP4RE_COVERAGE") == "1",
                        hooks_on=os.environ.get("GP4RE_HOOKS", "1") != "0")
        print(f"installed {rt / 'dinput8.dll'}: {res['hooks']} of {res['listed']} reconstructions hooked, "
              f"coverage={'on' if res['coverage'] else 'off'}")
        print(f"patch placement checked against {res['decoded']} + {res['alt']} decoded instructions: "
              f"{len(res['unsafe_hooks'])} hook(s) left out, {len(res['unarmed'])} coverage address(es) not armed")
        for a, why in res["unsafe_hooks"] + res["unarmed"]:
            print(f"  0x{a:08x}: {why}")
        if res["callsite_problem"]:
            print(f"WARNING [telemetry] {res['callsite_problem']}: the hook would still patch it; fix gp4hook.ini")
        print(f"launch {rt / 'GP4.exe'} directly (not through GPxPatch.exe); results land in gp4hook.log, "
              f"gp4hook_vm.log, coverage.log and telemetry.csv; then run: python tools/m0_report.py")
    elif a.action == "uninstall":
        p = runtime_dir() / "dinput8.dll"
        p.unlink(missing_ok=True)
        print("removed", p)
    elif a.action == "coverage-import":
        coverage_import(a.arg or "trace")
