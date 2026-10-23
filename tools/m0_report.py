"""Read the logs of an in-game hook run (plan milestone M0) and print what they show.

    python tools/m0_report.py                 # logs in runtime/GP4 (the default)
    python tools/m0_report.py build/hook_test/run
    python tools/m0_report.py --save          # also write build/hook/m0_report.txt

Inputs, all written next to the hook DLL by hook/src/gp4hook.cpp + measure.cpp:
  gp4hook.log     load/attach, integrity lines, thread lists, stxt-touch events, marks
  gp4hook_vm.log  VirtualQuery maps (attach, tick 1000)
  coverage.log    first hit of every armed function start, "--- mark N ---" phase markers
  telemetry.csv   one row per call through the [telemetry] call site

Prints: whether every byte the hook was told to patch sits on an instruction start
(gp4re.runtime.CodeMap over GP4.exe and the ledger, read-only; this part also works
before the run), .text/.rdata integrity verdict, whether any stxt section was touched
or executed, thread count and start modules, x87 control word / MXCSR values and how
often, step-counter increments per telemetry row, row count, coverage per phase and
where the address space collides with the emulator oracle's fixed regions. It only
reads (and, with --save, writes its own output to build/hook/m0_report.txt).
"""
from __future__ import annotations

import argparse
import contextlib
import csv
import hashlib
import io
import re
import statistics
import struct
import sys
from collections import Counter, defaultdict
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent

# Fixed regions of the emulator oracle (gp4re/emu.py, gp4re/stubs.py); the capture
# plan needs to know whether real game memory lands on any of them.
ORACLE_REGIONS = [
    (0x0E000000, 0x00200000, "oracle stack (emu.STACK_LO)"),
    (0x10000000, 0x01000000, "reconstruction DLL (msvc.DLL_BASE)"),
    (0x20000000, 0x01000000, "oracle scratch (emu.SCRATCH)"),
    (0x2FFF0000, 0x00010000, "gp4::Regs block (emu.REGS_ADDR)"),
    (0x30000000, 0x01000000, "stub heap (stubs.HEAP_BASE)"),
    (0x31000000, 0x01000000, "stub VirtualAlloc (stubs.VALLOC_BASE)"),
    (0x7FF00000, 0x00010000, "traps/COM (emu.TRAP)"),
    (0x7FFC0000, 0x00010000, "GDT (emu.GDT_ADDR)"),
    (0x7FFD0000, 0x00010000, "TIB (emu.TIB_ADDR)"),
]


def _oracle_regions() -> list[tuple[int, int, str]]:
    """The constants straight from the oracle when it imports; the table above otherwise."""
    try:
        sys.path.insert(0, str(REPO))
        from gp4re import emu, stubs  # noqa: E402  (imports unicorn)
        from gp4re.msvc import DLL_BASE
        size = 0x01000000
        recon = REPO / "build" / "recon" / "recon.dll"
        if recon.exists():
            b = recon.read_bytes()
            size = struct.unpack_from("<I", b, struct.unpack_from("<I", b, 0x3C)[0] + 24 + 56)[0]
        return [(emu.STACK_LO, emu.STACK_SIZE, "oracle stack (emu.STACK_LO)"),
                (DLL_BASE, size, "reconstruction DLL (msvc.DLL_BASE)"),
                (emu.SCRATCH, emu.SCRATCH_SIZE, "oracle scratch (emu.SCRATCH)"),
                (emu.REGS_ADDR & ~0xFFFF, 0x10000, "gp4::Regs block (emu.REGS_ADDR)"),
                (stubs.HEAP_BASE, stubs.HEAP_SIZE, "stub heap (stubs.HEAP_BASE)"),
                (stubs.VALLOC_BASE, stubs.VALLOC_SIZE, "stub VirtualAlloc (stubs.VALLOC_BASE)"),
                (emu.TRAP, emu.TRAP_SIZE, "traps/COM (emu.TRAP)"),
                (emu.GDT_ADDR, 0x10000, "GDT (emu.GDT_ADDR)"),
                (emu.TIB_ADDR, 0x10000, "TIB (emu.TIB_ADDR)")]
    except Exception:
        return ORACLE_REGIONS


def kv(line: str) -> dict[str, str]:
    """key=value tokens of a log line; a `name=`/`where=` value runs to the end of the line."""
    out = {}
    m = re.search(r"\bname=(.*)$", line)
    if m:
        out["name"] = m.group(1)
        line = line[:m.start()]
    for tok in line.split():
        k, sep, v = tok.partition("=")
        if sep:
            out[k] = v
    return out


def num(s: str):
    try:
        return int(s, 0)
    except (TypeError, ValueError):
        try:
            return float(s)
        except (TypeError, ValueError):
            return None


def section(title: str) -> None:
    print(f"\n== {title} ==")


def top(counter: Counter, n: int = 8, fmt=str) -> str:
    total = sum(counter.values()) or 1
    return ", ".join(f"{fmt(k)} x{v} ({100 * v / total:.1f}%)" for k, v in counter.most_common(n))


# ------------------------------------------------------------------ PE helpers
def pe_sections(path: Path) -> dict[str, tuple[int, int, int, bytes]]:
    """name -> (rva, compared size, vsize, file bytes), as measure.cpp selects them."""
    b = path.read_bytes()
    pe = struct.unpack_from("<I", b, 0x3C)[0]
    nsec, optsz = struct.unpack_from("<H", b, pe + 6)[0], struct.unpack_from("<H", b, pe + 20)[0]
    hdr = struct.unpack_from("<I", b, pe + 24 + 60)[0]
    out = {"headers": (0, hdr, hdr, b[:hdr])}
    s = pe + 24 + optsz
    for _ in range(nsec):
        name = b[s:s + 8].rstrip(b"\0").decode("latin-1")
        vs, va, rs, ra = struct.unpack_from("<IIII", b, s + 8)
        ch = struct.unpack_from("<I", b, s + 36)[0]
        s += 40
        code, ro, stxt = bool(ch & 0x20000020), not ch & 0x80000000, name.startswith("stxt")
        if not (code or ro or stxt):
            continue
        n = min(vs, rs, max(0, len(b) - ra))
        out[name] = (va, n, vs, b[ra:ra + n])
    return out


# ------------------------------------------------------------------ gp4hook.log
def read_log(path: Path) -> dict:
    d = {"lines": [], "integrity": defaultdict(dict), "idiff": defaultdict(list), "isummary": {},
         "threads": {}, "thread": defaultdict(list), "touch": [], "stxt_summary": [], "marks": [],
         "guard": [], "attach": {}, "host": "", "detach": None, "dinput": None, "hooks": "", "coverage": "",
         "telemetry": "", "watch_problems": [], "file": None, "vmmap": []}
    for line in path.read_text(errors="replace").splitlines():
        d["lines"].append(line)
        if line.startswith("gp4hook attach "):
            d["attach"] = kv(line)
        elif line.startswith("host "):
            d["host"] = line
        elif line.startswith("integrity: file "):
            m = re.match(r"integrity: file (.*) \((\d+) bytes, sha256 ([0-9a-f]+)\)", line)
            if m:
                d["file"] = (m.group(1), int(m.group(2)), m.group(3))
        elif line.startswith("integrity-diff "):
            f = kv(line)
            d["idiff"][(line.split()[1], f.get("sec"))].append(f)
        elif line.startswith("integrity "):
            parts = line.split()
            label = parts[1]
            if len(parts) > 2 and parts[2] == "summary":
                d["isummary"][label] = kv(line)
            else:
                f = kv(line)
                if "sec" in f:
                    d["integrity"][label][f["sec"]] = f
        elif line.startswith("threads "):
            d["threads"][line.split()[1]] = kv(line)
        elif line.startswith("thread "):
            f = kv(line)
            f["where"] = re.search(r"where=(\S*)", line).group(1) if "where=" in line else "?"
            d["thread"][line.split()[1]].append(f)
        elif line.startswith("stxt-touch "):
            d["touch"].append(kv(line))
        elif line.startswith("stxt-summary "):
            d["stxt_summary"].append(kv(line))
        elif line.startswith("stxt-guard"):
            d["guard"].append(line)
        elif line.startswith("mark "):
            d["marks"].append(kv(line))
        elif line.startswith("detach "):
            d["detach"] = kv(line)
        elif line.startswith("DirectInput8Create first call"):
            d["dinput"] = kv(line)
        elif re.match(r"-?\d+ hooks installed", line):
            d["hooks"] = line
        elif line.startswith("coverage:"):
            d["coverage"] = line
        elif line.startswith("telemetry:"):
            d["telemetry"] = line
        elif line.startswith("watch ") and "skipped" in line:
            d["watch_problems"].append(line)
        elif line.startswith("vmmap "):
            d["vmmap"].append(line)
    return d


def report_load(d: dict) -> None:
    section("hook load")
    a = d["attach"]
    if not a:
        print("  gp4hook.log has no attach line: the DLL did not load (or is an older build)")
        return
    print(f"  exe: {a.get('exe')}")
    print(f"  {d['host']}")
    print(f"  attach on tid {a.get('tid')} (x87 CW 0x{int(a.get('x87cw', '0'), 16):04x} before the game's CRT, "
          f"MXCSR {a.get('mxcsr')})")
    for key in ("hooks", "coverage", "telemetry"):
        if d[key]:
            print(f"  {d[key]}")
    for w in d["watch_problems"]:
        print(f"  WARNING {w}")
    if d["dinput"]:
        di = d["dinput"]
        print(f"  DirectInput8Create first called on tid {di.get('tid')} at tick {di.get('tick')}, "
              f"x87 CW {di.get('x87cw')}, system dinput8 {di.get('real')}")
    else:
        print("  DirectInput8Create was never called")
    if d["detach"]:
        print(f"  clean exit: detach after {d['detach'].get('ticks')} telemetry rows, {d['detach'].get('marks')} marks")
    else:
        print("  no detach line: the game was killed, crashed, or is still running")


def ini_keys(ini: Path, sec: str) -> list[tuple[str, str]]:
    """Active key=value pairs of one gp4hook.ini section, as gp4hook.cpp ini_section() reads
    them (a line starting with ';' is a comment, so is anything after a ';' in a value)."""
    out, cur = [], None
    if not ini.exists():
        return out
    for ln in ini.read_text(errors="replace").splitlines():
        m = re.match(r"\s*\[([^\]]+)\]", ln)
        if m:
            cur = m.group(1).strip().lower()
            continue
        k, sep, v = ln.strip().partition("=")
        if cur == sec and sep and k and not k.startswith(";"):
            out.append((k.strip(), v.split(";")[0].strip()))
    return out


def coverage_armed(root: Path) -> list[int]:
    """The addresses install_coverage arms: coverage_funcs.txt, if [coverage] enabled=1."""
    cov_list = root / "coverage_funcs.txt"
    if dict(ini_keys(root / "gp4hook.ini", "coverage")).get("enabled") != "1" or not cov_list.exists():
        return []
    out = []
    for ln in cov_list.read_text(errors="replace").splitlines():
        m = re.match(r"\s*((0[xX])?[0-9a-fA-F]+)", ln)          # strtoul(line, 16); '; ...' gives 0
        if m and int(m.group(1), 16):
            out.append(int(m.group(1), 16))
    return out


def check_placement(root: Path, armed: list[int]) -> dict | None:
    """Re-check every byte gp4hook.ini told the hook to patch (the coverage INT3s in `armed`,
    [hooks] entries that are on, the telemetry call site) against gp4re.runtime.CodeMap, the
    recursive-descent decode of GP4.exe that install uses. None without a GP4.exe here."""
    exe, ini = root / "GP4.exe", root / "gp4hook.ini"
    if not exe.exists() or not ini.exists():
        return None
    try:
        sys.path.insert(0, str(REPO))
        from gp4re import runtime as rtm  # noqa: E402  (capstone, pefile, the ledger)
        con = rtm._connect_ro()
        cm = rtm.CodeMap(exe, con)
        size = {r[0]: r[1] for r in con.execute("SELECT addr, size FROM functions")}
        con.close()
    except Exception as e:  # no ledger, no capstone, ...
        return {"error": f"{type(e).__name__}: {e}"}
    hooks = [int(k, 16) for k, v in ini_keys(ini, "hooks")
             if re.fullmatch(r"(0[xX])?[0-9a-fA-F]+", k) and v[:1] == "1" and int(k, 16)]
    cm.add_candidates(armed + hooks)
    windows = sorted(hooks)
    bad = [("coverage INT3", a, w) for a in armed if (w := cm.hazard(a))]
    bad += [("coverage INT3", a, f"inside the jmp patch of the hook at 0x{w:08x}")
            for a in armed if (w := rtm.clash(a, 1, windows)) is not None]
    bad += [("hook jmp", a, w) for a in hooks if (w := cm.hazard(a, 5, a + size.get(a, 5)))]
    bad += [("hook jmp", a, f"overlaps the jmp patch of the hook at 0x{w:08x}")
            for a in hooks if (w := rtm.clash(a, 5, windows)) is not None]
    site = rtm.callsite_problem(cm, ini, windows)
    if site:
        bad.append(("telemetry call", 0, site))
    bad_cov = {a for what, a, _ in bad if what == "coverage INT3"}
    return {"decoded": cm.n_insn, "alt": cm.n_alt, "armed": len(armed), "armed_bad": len(bad_cov),
            "armed_starts": sum(1 for a in armed if cm.is_start(a) and a not in bad_cov),
            "armed_ptr": sum(1 for a in armed if not cm.is_start(a) and a not in bad_cov),
            "hooks": len(hooks), "hook_starts": sum(cm.is_start(a) for a in hooks),
            "callsite": dict(ini_keys(ini, "telemetry")).get("callsite", ""), "bad": bad}


def report_placement(p: dict | None, root: Path) -> None:
    section("patch placement: what the hook was told to write vs a decode of GP4.exe")
    if p is None:
        print(f"  not checked: no GP4.exe/gp4hook.ini in {root}")
        return
    if "error" in p:
        print(f"  not checked: {p['error']}")
        return
    print(f"  {p['decoded']} instructions decoded by recursive descent from call targets and jump tables, "
          f"{p['alt']} more from the patch addresses that decode does not reach")
    print(f"  coverage INT3s: {p['armed']} armed: {p['armed_starts']} on decoded instruction starts, "
          f"{p['armed_ptr']} in code reached only through pointers (decoded from themselves: not inside any "
          f"other instruction, not proven safe), {p['armed_bad']} BAD (below)")
    print(f"  [hooks] on: {p['hooks']} ({p['hook_starts']} on decoded instruction starts)")
    print(f"  telemetry call site: {p['callsite'] or 'none'}")
    for what, a, why in p["bad"]:
        print(f"  BAD {what} {('0x%08x ' % a) if a else ''}{why}")
    print("  VERDICT placement: " + (f"NOT CLEAN - {len(p['bad'])} problem(s) listed above" if p["bad"]
                                     else "CLEAN - no patch inside a decoded instruction, a jump table or another patch"))


def report_integrity(d: dict, exe_hint: Path | None, placement: dict | None = None) -> None:
    section("integrity: GP4.exe in memory vs on disk")
    if not d["integrity"]:
        print("  no integrity lines")
        return
    checks = []
    for label, secs in d["integrity"].items():
        summ = d["isummary"].get(label, {})
        print(f"  [{label}] tick {summ.get('tick', '?')}, {summ.get('patches', '?')} hook patches excluded:")
        for name, f in secs.items():
            extra = []
            if int(f.get("ours", 0)):
                extra.append(f"{f['ours']} B are the hook's own patches")
            if int(f.get("iat", 0)):
                extra.append(f"{f['iat']} B in the IAT (loader)")
            if int(f.get("attach_pages", 0)):
                extra.append(f"{f['attach_pages']} guarded pages never touched: attach copy used")
            if int(f.get("unreadable", 0)):
                extra.append(f"{f['unreadable']} B unreadable")
            print(f"    {name:9s} {f.get('verdict'):10s} foreign={f.get('foreign')} diff={f.get('diff')}"
                  + (f"  ({'; '.join(extra)})" if extra else ""))
            for r in d["idiff"].get((label, name), []):
                print(f"      foreign bytes at {r.get('at')} len {r.get('len')}: mem {r.get('mem')} file {r.get('file')}")
            checks.append((label, name, f.get("verdict")))
    # cross-check the hook's file hashes against Python's
    exe = None
    if d["file"] and Path(d["file"][0]).exists():
        exe = Path(d["file"][0])
    elif exe_hint and exe_hint.exists():
        exe = exe_hint
    if exe:
        secs = pe_sections(exe)
        whole = hashlib.sha256(exe.read_bytes()).hexdigest()
        ok = d["file"] is None or d["file"][2] == whole
        bad = [n for n, f in next(iter(d["integrity"].values())).items()
               if n in secs and hashlib.sha256(secs[n][3]).hexdigest() != f.get("file")]
        print(f"  file hashes recomputed here from {exe}: "
              + ("agree with the hook" if ok and not bad else f"DISAGREE ({'whole file' if not ok else ''} {bad})"))
        print(f"  {exe.name} sha256 {whole[:8]}...{whole[-8:]}")
    want = [c for c in checks if c[1] in (".text", ".rdata")]
    # The hook's own patches are excluded above; they only count as harmless when each sits
    # on an instruction start (patch placement). One inside an instruction changes the game.
    misplaced = placement["bad"] if placement and "bad" in placement else []
    if not want:
        print("  VERDICT text/rdata: no .text/.rdata lines")
    elif misplaced:
        print(f"  VERDICT text/rdata: NOT CLEAN - {len({(w, a) for w, a, _ in misplaced})} of the hook's own patches "
              f"sit inside live code, a jump table or another patch, so the game did not run its own code there "
              f"(see patch placement)")
    elif all(v == "MATCH" for _, _, v in want):
        how = ("none inside a decoded instruction" if placement and "bad" in placement
               else "placement not checked")
        print(f"  VERDICT text/rdata: MATCH at every checkpoint ({', '.join(d['integrity'])}); "
              f"differences are only the hook's own patches ({how}) and the loader-written IAT")
    else:
        bad = [f"{lab}:{n}={v}" for lab, n, v in want if v != "MATCH"]
        print(f"  VERDICT text/rdata: NOT CLEAN - {', '.join(bad)}")
    others = [f"{lab}:{n}={v}" for lab, n, v in checks if n not in (".text", ".rdata") and v != "MATCH"]
    if others:
        print(f"  other sections differing: {', '.join(others)}")


def report_stxt(d: dict, cov_hits: list[tuple[int, int]], ranges: list[tuple[str, int, int]],
                cov_armed: list[int]) -> None:
    section("stxt wrapper sections")
    # coverage can only see stxt code if install armed an address there (it arms game
    # function starts in .text, so normally none)
    armed_in = sum(1 for a in cov_armed if any(lo <= a < hi for _, lo, hi in ranges))
    if not d["guard"]:
        print("  guard not armed ([measure] stxt_guard=0, or not GP4); coverage armed "
              f"{armed_in} address(es) inside stxt")
    for g in d["guard"]:
        print(f"  {g}")
    execs = [t for t in d["touch"] if t.get("access") == "exec"]
    by = Counter((t.get("sec"), t.get("access")) for t in d["touch"])
    if d["touch"]:
        print(f"  touches logged: {len(d['touch'])} ({', '.join(f'{s} {a} x{n}' for (s, a), n in by.items())})")
        for t in d["touch"][:12]:
            print(f"    {t.get('access'):5s} {t.get('sec')} addr {t.get('addr')} from eip {t.get('eip')} "
                  f"({t.get('eip_in')}) tid {t.get('tid')} tick {t.get('tick')}")
    for s in d["stxt_summary"]:
        if int(s.get("touches", 0)):
            print(f"  page {s.get('page')} ({s.get('sec')}): {s.get('touches')} touches, exec={s.get('exec')}, "
                  f"first {s.get('first')} from {s.get('first_eip')} at tick {s.get('first_tick')}")
    in_stxt = [(a, ms) for a, ms in cov_hits if any(lo <= a < hi for _, lo, hi in ranges)]
    if in_stxt:
        print(f"  coverage.log hits inside stxt: {len(in_stxt)} (first {in_stxt[0][0]:#010x})")
    if d["guard"]:
        verdict = "EXECUTED" if execs or in_stxt else ("touched (data access only)" if d["touch"] else "never touched")
        print(f"  VERDICT stxt: {verdict}" + ("" if d["detach"] else "  (no detach line: per-page summary missing)"))
    elif in_stxt:
        print(f"  VERDICT stxt: EXECUTED (coverage hits inside stxt; guard off, so data accesses are unknown)")
    else:
        why = ("coverage never arms stxt addresses" if not armed_in
               else f"none of the {armed_in} coverage addresses armed in stxt was hit, which does not rule out other stxt code")
        print(f"  VERDICT stxt: UNKNOWN (stxt_guard off; {why})")


def report_threads(d: dict, tel_tids: Counter) -> None:
    section("threads")
    for label, t in d["threads"].items():
        rows = d["thread"].get(label, [])
        mods = Counter(r["where"].split(":")[0] for r in rows)
        print(f"  [{label}] tick {t.get('tick')}: {t.get('count')} threads ({t.get('source', '?')}, "
              f"{int(t.get('list_us', 0)) / 1000:.1f} ms to list); start modules: "
              + ", ".join(f"{m} x{n}" for m, n in mods.most_common()))
        for r in rows:
            flags = (" main" if r.get("main") == "1" else "") + (" (this sample)" if r.get("self") == "1" else "")
            print(f"    tid {r.get('tid'):>6} start {r.get('start')} {r['where']:28s} prio {r.get('prio', '?'):>3} "
                  f"stack {r.get('stack')}{flags}")
    if tel_tids:
        main = d["attach"].get("tid")
        print(f"  telemetry rows ran on tid(s): {dict(tel_tids)}; main thread (attach) is {main}"
              + (" -> sim runs on the main thread" if set(map(str, tel_tids)) == {main} else ""))


def report_fpu(d: dict, rows: list[dict]) -> None:
    section("x87 control word / MXCSR")
    a = d["attach"]
    if a:
        print(f"  at attach (before GP4's CRT): x87 CW {a.get('x87cw')}, MXCSR {a.get('mxcsr')}")
    if d["dinput"]:
        print(f"  at first DirectInput8Create: x87 CW {d['dinput'].get('x87cw')}, MXCSR {d['dinput'].get('mxcsr')}")
    if not rows:
        return
    cw = Counter(r["fpucw"] for r in rows)
    mx = Counter(r["mxcsr"] for r in rows)
    top_sw = Counter((int(r["fpusw"], 16) >> 11) & 7 for r in rows if r.get("fpusw"))
    pc = {0: "24-bit", 2: "53-bit", 3: "64-bit", 1: "reserved"}
    rc = {0: "nearest", 1: "down", 2: "up", 3: "chop"}
    print(f"  per telemetry row, x87 CW: {top(cw)}")
    for v in cw:
        n = int(v, 16)
        print(f"    {v}: precision {pc[(n >> 8) & 3]}, rounding {rc[(n >> 10) & 3]}, exception mask 0x{n & 0x3f:02x}")
    print(f"  per row, MXCSR: {top(mx)}")
    print(f"  per row, x87 TOP (status word bits 11-13; 0 = empty stack at the tick boundary): {top(top_sw)}")
    if "cwnorm" in rows[0]:
        print(f"  [0x6f29a6] cwnorm watch: {top(Counter(r['cwnorm'] for r in rows), fmt=lambda v: f'{int(v):#06x}' if v.lstrip('-').isdigit() else v)}")


def report_telemetry(rows: list[dict], cols: list[str], d: dict) -> None:
    section("telemetry")
    if not rows:
        print("  no telemetry.csv rows (did a session start? is [telemetry] callsite set?)")
        return
    ticks = [int(r["tick"]) for r in rows]
    print(f"  rows: {len(rows)}  (tick {ticks[0]}..{ticks[-1]}; columns: {', '.join(cols)})")
    gaps = sum(1 for a, b in zip(ticks, ticks[1:]) if b != a + 1)
    if gaps:
        print(f"  WARNING tick column not consecutive in {gaps} places")
    marks = Counter(int(r["mark"]) for r in rows)
    print("  rows per phase mark: " + ", ".join(f"mark {m}: {n}" for m, n in sorted(marks.items())))
    if "step" in rows[0]:
        steps = [num(r["step"]) for r in rows]
        inc = Counter(b - a for a, b in zip(steps, steps[1:]))
        one = inc.get(1, 0)
        print(f"  step [0x63b830] increment per row: {top(inc)}")
        print(f"  VERDICT step: {one} of {len(steps) - 1} row-to-row increments are exactly +1 "
              f"({100 * one / max(1, len(steps) - 1):.2f}%)")
        odd = [(ticks[i + 1], steps[i], steps[i + 1], int(rows[i + 1]['mark']))
               for i in range(len(steps) - 1) if steps[i + 1] - steps[i] != 1]
        for t, a, b, m in odd[:10]:
            print(f"    tick {t} (mark {m}): step {a} -> {b}")
        if len(odd) > 10:
            print(f"    ... {len(odd) - 10} more")
    qpc = [int(r["qpc_us"]) for r in rows]
    dq = [(b - a) / 1000.0 for a, b in zip(qpc, qpc[1:]) if b > a]
    if dq:
        dq_sorted = sorted(dq)
        med = statistics.median(dq)
        print(f"  wall time per row: median {med:.3f} ms ({1000 / med:.2f} rows/s), "
              f"p5 {dq_sorted[len(dq) // 20]:.3f} ms, p95 {dq_sorted[len(dq) * 19 // 20]:.3f} ms, max {dq_sorted[-1]:.1f} ms")
    if "stepper" in rows[0]:
        st = Counter(num(r["stepper"]) for r in rows)
        print("  step period [0x7ad8b8] (16.16 s): " + ", ".join(
            f"{v:#x} = {v * 1000 / 65536:.3f} ms x{n}" for v, n in st.most_common(5) if isinstance(v, int)))
    if "clock" in rows[0]:
        cl = [num(r["clock"]) for r in rows]
        print(f"  race clock [0x66d814] increment per row: {top(Counter(b - a for a, b in zip(cl, cl[1:])), 6)}")
    for c in ("dtms", "dtfrac", "net", "linkmode"):
        if c in rows[0]:
            print(f"  {c}: {top(Counter(r[c] for r in rows), 6)}")
    for c in ("car0x", "car0z"):
        if c in rows[0]:
            v = [num(r[c]) for r in rows if num(r[c]) is not None]
            print(f"  {c}: {len(set(v))} distinct values, range {min(v)}..{max(v)}")
    other = [c for c in cols[8:] if c not in ("step", "stepper", "clock", "dtms", "dtfrac", "net", "linkmode",
                                              "car0x", "car0z", "cwnorm")]
    for c in other:
        v = [r[c] for r in rows]
        print(f"  {c}: first {v[0]}, last {v[-1]}, {len(set(v))} distinct")


def report_coverage(path: Path, ranges) -> list[tuple[int, int]]:
    section("coverage")
    if not path.exists():
        print("  no coverage.log (GP4RE_COVERAGE=1 was not set at install)")
        return []
    hits, per_mark, mark, sessions = [], Counter(), 0, 0
    phases, phase = [], None          # (name, first hits) in log order: marks and automatic events
    for line in path.read_text(errors="replace").splitlines():
        if line.startswith("--- session start"):
            sessions += 1
            mark = 0
            phase = [f"session {sessions} start", 0]
            phases.append(phase)
            continue
        m = re.match(r"--- (mark (\d+)|event (\S+))", line)
        if m:
            if m.group(2):
                mark = int(m.group(2))
            phase = [f"after mark {m.group(2)}" if m.group(2) else f"after {m.group(3)}", 0]
            phases.append(phase)
            continue
        m = re.match(r"0x([0-9a-f]{8}) (\d+)", line)
        if m:
            hits.append((int(m.group(1), 16), int(m.group(2))))
            per_mark[mark] += 1
            if phase is None:
                phase = ["start", 0]
                phases.append(phase)
            phase[1] += 1
    print(f"  {len(hits)} functions hit in {sessions} session(s); first hits per F9 mark: "
          + ", ".join(f"mark {k}: {v}" for k, v in sorted(per_mark.items())))
    print("  first hits per phase (marks and automatic events, in order): "
          + ", ".join(f"{n}: {c}" for n, c in phases))
    if sessions > 1:
        print("  NOTE coverage.log is appended across runs; delete it before a fresh measurement")
    return hits


def report_vm(path: Path, d: dict) -> None:
    section("address space (gp4hook_vm.log)")
    if not path.exists():
        print("  no gp4hook_vm.log")
        return
    maps, stacks, heaps = defaultdict(list), {}, {}
    for line in path.read_text(errors="replace").splitlines():
        if line.startswith("vm "):
            f = kv(line)
            f["base"], f["size"] = int(f["base"], 16), int(f["size"], 16)
            maps[line.split()[1]].append(f)
        elif line.startswith("stack "):
            stacks[line.split()[1]] = kv(line)
        elif line.startswith("heaps "):
            heaps[line.split()[1]] = line
    oracle = _oracle_regions()
    for label, regs in maps.items():
        used = [r for r in regs if r["state"] != "FREE"]
        commit = sum(r["size"] for r in regs if r["state"] == "COMMIT")
        print(f"  [{label}] {len(regs)} regions, {commit / 2**20:.1f} MiB committed")
        if label in stacks:
            s = stacks[label]
            print(f"    sampling thread {s.get('tid')} stack {s.get('limit')}-{s.get('base')}")
        if label in heaps:
            print(f"    {heaps[label]}")
        for lo, size, what in oracle:
            hit = [r for r in used if r["base"] < lo + size and lo < r["base"] + r["size"]]
            if hit:
                desc = "; ".join(f"{r['base']:#010x}+{r['size']:#x} {r['state']} {r['type']} {r.get('name', '')[-40:]}"
                                 for r in hit[:3])
                print(f"    COLLIDES with {what} [{lo:#010x}, {lo + size:#010x}): {desc}")
        guest = [r for r in used if r["base"] < 0xB52000 and 0x400000 < r["base"] + r["size"]]
        names = Counter(Path(r.get("name", "") or r["type"]).name for r in guest)
        print(f"    guest range 0x00400000-0x00b52000 occupied by: {dict(names)}")


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("dir", nargs="?", default=str(REPO / "runtime" / "GP4"), help="folder with the hook's logs")
    ap.add_argument("--save", action="store_true", help="also write the report to build/hook/m0_report.txt")
    a = ap.parse_args()
    if not a.save:
        return report(Path(a.dir))
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        rc = report(Path(a.dir))
    print(buf.getvalue(), end="")
    out = REPO / "build" / "hook" / "m0_report.txt"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(buf.getvalue(), encoding="utf-8")
    print(f"(saved to {out})")
    return rc


def report(root: Path) -> int:
    log = root / "gp4hook.log"
    print(f"M0 report for {root}")
    armed = coverage_armed(root)
    placement = check_placement(root, armed)     # needs only the ini: also a check before the run
    if not log.exists():
        report_placement(placement, root)
        print("\nno gp4hook.log: the game has not run with the hook yet, or the proxy DLL never loaded "
              "(was the game started from this folder, directly and not through GPxPatch.exe?)")
        return 1
    d = read_log(log)
    rows, cols = [], []
    tel = root / "telemetry.csv"
    if tel.exists():
        with tel.open(newline="") as f:
            r = csv.DictReader(f)
            cols = r.fieldnames or []
            rows = [row for row in r if row.get("tick", "").isdigit() and all(row.get(c) is not None for c in cols)]
    exe = root / "GP4.exe"
    ranges = []
    src = Path(d["file"][0]) if d["file"] and Path(d["file"][0]).exists() else exe
    if src.exists():
        base = 0x400000
        try:
            b = src.read_bytes()
            base = struct.unpack_from("<I", b, struct.unpack_from("<I", b, 0x3C)[0] + 24 + 28)[0]
        except (OSError, struct.error):
            pass
        ranges = [(n, base + va, base + va + ((vs + 0xFFF) & ~0xFFF))
                  for n, (va, _, vs, _) in pe_sections(src).items() if n.startswith("stxt")]

    report_load(d)
    report_placement(placement, root)
    report_integrity(d, exe, placement)
    hits = report_coverage(root / "coverage.log", ranges)
    report_stxt(d, hits, ranges, armed)
    report_threads(d, Counter(r["tid"] for r in rows))
    report_fpu(d, rows)
    report_telemetry(rows, cols, d)
    report_vm(root / "gp4hook_vm.log", d)
    if d["marks"]:
        section("marks")
        for m in d["marks"]:
            print(f"  mark {m.get('n')} at tick {m.get('tick')} (ms {m.get('ms')})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
