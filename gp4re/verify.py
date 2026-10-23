"""Gate runner behind ``gp4re work try/accept`` and ``gp4re verify``.

Gates, in order (all must pass):
  lint   - one ``// FUNCTION: GP4 0x...`` + one GP4_IMPL for the target; banned constructs
  build  - the runtime + the candidate compile and link (MSVC x86, x87); reconstructions call
           each other through original addresses, so the other accepted objects are not needed
           (the whole set is linked once at commit, and by regress)
  shape  - structural audit vs the original (tier A/B/T pass, C fails)
  emu    - differential emulation vs the original (bit-exact unless the spec sets tol=)

``emu=skip:<reason>`` (e.g. the function calls Win32) or an all-external run
downgrades a shape-A result to ``pass-pending-runtime``: accepted, but it must be
confirmed in-game through the hook DLL later (T2).
"""
from __future__ import annotations

import hashlib
import json
import os
import re
import shutil
from pathlib import Path

from . import db as dbm
from . import emu, msvc, shape
from .analyze import Analyzer
from .binary import Binary
from .paths import REPO, build_dir, find_exe
from .spec import SpecError, parse

_GP4 = None
_REPLAY_OVERRIDE = ""   # [capture-replay patch] set by the CLI (--replay) so work.py need not change
BANNED = [
    (re.compile(r"^\s*#\s*include\s*<(?!stdint\.h|stddef\.h|string\.h|gp4/)[^>]+>", re.M),
     "system headers other than <stdint.h>/<stddef.h>/<string.h> (no <math.h>: use gp4::x87 for bit-exact math)"),
    (re.compile(r"\b__asm\b|\b_emit\b|\bnaked\b"), "inline asm (use gp4::x87 helpers or gp4::call_regs)"),
    (re.compile(r"#\s*pragma\s+(optimize|inline_depth|auto_inline|function|intrinsic)"), "codegen pragmas"),
    (re.compile(r"\bvolatile\b"), "volatile (use gp4::x87::to_f32/to_f64 to force a store's rounding)"),
]


def gp4_binary() -> Binary:
    global _GP4
    if _GP4 is None:
        _GP4 = Binary.load(find_exe())
    return _GP4


def impl_pattern(addr: int) -> re.Pattern:
    return re.compile(rf"GP4_IMPL\(\s*0x0*{addr:x}\b", re.I)


def lint_candidate(addr: int, cand: Path) -> list[str]:
    txt = cand.read_text(errors="replace")
    probs = []
    impls = re.findall(r"GP4_IMPL\(\s*(0x[0-9a-fA-F]+)", txt)
    if [int(x, 16) for x in impls] != [addr]:
        probs.append(f"exactly one GP4_IMPL, for 0x{addr:08x}, is required (found {impls or 'none'})")
    if not re.search(rf"//\s*FUNCTION:\s*GP4\s+0x0*{addr:x}\b", txt, re.I):
        probs.append(f"missing '// FUNCTION: GP4 0x{addr:08x}' line above the definition")
    n_annot = len(re.findall(r"//\s*FUNCTION:\s*GP4\s+0x[0-9a-fA-F]+", txt, re.I))
    if n_annot > 1:
        probs.append(f"{n_annot} '// FUNCTION:' lines: exactly one per file")
    code = re.sub(r"//[^\n]*|/\*.*?\*/", "", txt, flags=re.S)
    for pat, why in BANNED:
        if pat.search(code):
            probs.append(f"not allowed: {why}")
    return probs


def accepted_sources(root: Path, exclude_addr: int | None) -> list[Path]:
    """Every source under src/ except exclude_addr's. work accept stores one function per file,
    named <addr>.cpp, so the name identifies it (no content scan of thousands of files)."""
    stem = f"{exclude_addr:08x}" if exclude_addr is not None else None
    return [p for p in msvc.sources(root) if p.stem != stem]


def accepted_source(root: Path, addr: int) -> list[Path]:
    h = f"{addr:08x}"
    return sorted((root / "src" / "gp4").glob(f"*/{h[:4]}/{h}.cpp"))


def runtime_sources(root: Path = REPO) -> list[Path]:
    return sorted((root / "src" / "gp4" / "runtime").glob("*.cpp"))


_VERDICT_INPUTS = ("gp4re/*.py", "include/**/*.h", "src/gp4/runtime/*.cpp", "specs/**/*", "config/*.toml")


def effective_replay(*names: str) -> str:
    """The replay sessions a verdict uses: the union, in order and without repeats, of the ones named
    on the command line and in the spec (a CLI --replay adds to the spec's replay=, never replaces)."""
    out = []
    for group in names:
        for n in (group or "").split("+"):
            n = n.strip()
            if n and n not in out:
                out.append(n)
    return "+".join(out)


def _spec_replay(text: str) -> str:
    m = re.search(r"GP4_IMPL\([^;]*?;[^\"]*?\breplay=([A-Za-z0-9_.+-]+)", text)
    return m.group(1) if m else ""


def fingerprint(cand: Path, root: Path = REPO, replay: str = "") -> str:
    """Everything a verdict depends on besides GP4.exe: the candidate, the gates (gp4re), headers,
    runtime, specs (layouts, exemptions), the oracle config and the replay sessions it ran on (their
    session.json and file list). work accept reuses a passing try whose fingerprint still matches
    instead of verifying the same thing twice."""
    data = cand.read_bytes()
    h = hashlib.sha1(data)
    for pat in _VERDICT_INPUTS:
        for p in sorted(root.glob(pat)):
            if p.is_file():
                h.update(p.relative_to(root).as_posix().encode() + b"\0" + p.read_bytes())
    h.update(str(dbm.meta_get(dbm.connect(), "fpucw")).encode())
    sessions = effective_replay(replay, _spec_replay(data.decode("utf-8", "replace")))
    for name in sessions.split("+") if sessions else []:
        d = root / "build" / "captures" / name
        h.update(b"\0replay\0" + name.encode())
        if (d / "session.json").exists():
            h.update((d / "session.json").read_bytes())
            for p in sorted(d.glob("*.cap")) + sorted(d.glob("*.bin")):
                h.update(f"{p.name}:{p.stat().st_size}".encode())
    return h.hexdigest()[:16]


def code_sha(dll: Binary, impl: int) -> str:
    a = Analyzer(dll, log=lambda *x: None)
    f = a.explore(impl)
    h = hashlib.sha1()
    for va in sorted(f.insns):
        h.update(dll.read(va, f.insns[va].size))
    return h.hexdigest()[:16]


def skip_problems(con, addr: int, reason: str | None) -> list[str]:
    """A runtime-only exception needs an evidenced external API dependency."""
    if reason is None:
        return []
    api_name = r"(?:[A-Za-z_][A-Za-z0-9_@?$]*|#\d+)"
    match = re.fullmatch(rf"win32\s+({api_name}(?:\+{api_name})*)", reason)
    if not match:
        return ["emu skip requires 'win32 <Api>[+<Api>...]' and an evidenced import dependency for each"]
    missing = {a.lower(): a for a in match.group(1).split("+")}
    seen, pending = set(), [addr]
    while pending and missing:
        current = pending.pop()
        if current in seen:
            continue
        seen.add(current)
        for name in (r[0] for r in con.execute("SELECT import FROM func_imports WHERE addr=?", (current,))):
            missing.pop(name.rsplit("!", 1)[-1].lower(), None)
        pending.extend(r[0] for r in con.execute("SELECT dst FROM edges WHERE src=?", (current,)))
    return [f"emu skip names {a}, but the original's call graph has no matching import" for a in missing.values()]


def run(addr: int, candidate: Path | None = None, root: Path = REPO, agent: str = "lead",
        cases: int | None = None, original_only: bool = False, replay: str = "") -> dict:   # [capture-replay patch]
    """original_only (gp4re work probe): build the candidate for its spec, then run only the
    original - no shape audit, no reconstruction run."""
    con = dbm.connect()
    gates: list[dict] = []
    if candidate is not None:
        probs = lint_candidate(addr, candidate)
        source = candidate
    else:
        hits = accepted_source(root, addr)
        probs = [] if len(hits) == 1 else [f"expected one source src/gp4/<track>/{addr:08x}.cpp, found {len(hits)}"]
        if len(hits) == 1:
            probs += lint_candidate(addr, hits[0])
        source = hits[0] if hits else None
        replay = effective_replay(replay, accepted_replay(con, addr))   # the accepted verdict's sessions too
    gates.append({"gate": "lint", "status": "fail" if probs else "pass", "problems": probs})
    if probs:
        return _summary(addr, gates)
    out_dir = build_dir() / "try" / re.sub(r"[^\w.-]", "_", agent) / f"{addr:08x}.{os.getpid()}"
    try:
        b = msvc.build_recon(files=runtime_sources(root) + [source], root=root, out_dir=out_dir)
        if b["status"] != "pass" and b.get("file") == "<link>":
            # the source names another reconstruction's symbol: link the whole set (slow path)
            b = msvc.build_recon(files=accepted_sources(root, addr) + [source], root=root, out_dir=out_dir)
        gates.append(b)
        if b["status"] != "pass":
            return _summary(addr, gates)
        dll = Binary.load(b["dll"])                 # read into memory: the files can go
    finally:
        shutil.rmtree(out_dir, ignore_errors=True)
    return check(con, addr, dll, gates, source, root=root, cases=cases, original_only=original_only,
                 replay=replay)   # [capture-replay patch]


def full_link(root: Path, addr: int, source: Path, agent: str) -> dict:
    """The whole set links with this source in it (tries link only the runtime and the candidate)."""
    out_dir = build_dir() / "try" / re.sub(r"[^\w.-]", "_", agent) / f"{addr:08x}.{os.getpid()}.full"
    try:
        return msvc.build_recon(files=accepted_sources(root, addr) + [source], root=root, out_dir=out_dir)
    finally:
        shutil.rmtree(out_dir, ignore_errors=True)


def check(con, addr: int, dll: Binary, gates: list[dict], source: Path, root: Path = REPO,
          cases: int | None = None, original_only: bool = False, registry=None,
          function_starts: set[int] | None = None, replay: str = "") -> dict:   # [capture-replay patch]
    """The gates after the build, on a built DLL (one candidate's, or regress's whole set)."""
    from .config import oracle
    fpucw = dbm.meta_get(con, "fpucw") or oracle("fpu_cw")   # explicit override, else config
    src_file = msvc._rel(source, root)
    registry = registry if registry is not None else emu.read_registry(dll)
    rec = next((r for r in registry if r.addr == addr), None)
    if rec is None:
        gates.append({"gate": "registry", "status": "fail",
                      "problems": ["GP4_IMPL record not found in the built DLL"]})
        return _summary(addr, gates)
    try:
        spec = parse(rec.spec)
    except SpecError as e:
        gates.append({"gate": "spec", "status": "fail", "problems": [f"spec {rec.spec!r}: {e}"]})
        return _summary(addr, gates)
    gp4 = gp4_binary()
    probs = skip_problems(con, addr, spec.emu_skip)
    if probs:
        gates.append({"gate": "spec", "status": "fail", "problems": probs})
        return _summary(addr, gates)
    if not original_only:
        gates.append(shape.audit(con, gp4, dll, rec, registry))
    globals_info = [r[0] for r in con.execute("SELECT gaddr FROM func_globals WHERE addr=?", (addr,))]
    if function_starts is None:
        function_starts = {r[0] for r in con.execute("SELECT addr FROM functions WHERE kind!='data'")}
    replay_spec = effective_replay(replay, _REPLAY_OVERRIDE, spec.replay)   # [capture-replay patch]
    if replay_spec and cases == 0 and not original_only:
        from . import capture as _cap
        _sessions = _cap.resolve_sessions(replay_spec, root)
        gates.append(_cap.replay_only_gate(gp4, dll, rec, spec, _sessions, fpucw=fpucw,
                                           function_starts=function_starts))
    elif replay_spec and cases == 0:                 # work probe --cases 0 --replay S: the real states only
        from . import capture as _cap
        _sessions = _cap.resolve_sessions(replay_spec, root)
        _rep = _cap.replay_differential(gp4, dll, rec, spec, _sessions, fpucw=fpucw,
                                        function_starts=function_starts, probe=True)
        gates.append({"gate": "emu", "status": "probe", "cases": 0, "passed": 0, "invalid": 0,
                      **{k: _rep.get(k) for k in ("replay_cases", "replay_passed", "replay_invalid", "replay_reasons",
                                                  "replay_real", "replay_extra")},
                      "replay_coverage": _rep.get("coverage")})
    else:
        _emu_gate = emu.differential(
            gp4, dll, rec, spec, fpucw=fpucw, globals_info=globals_info,
            cases=cases if cases is not None else max(spec.cases, oracle("cases")),
            function_starts=function_starts, original_only=original_only,
        )
        if replay_spec:
            from . import capture as _cap
            _sessions = _cap.resolve_sessions(replay_spec, root)
            if original_only:
                _rep = _cap.replay_differential(gp4, dll, rec, spec, _sessions, fpucw=fpucw,
                                                function_starts=function_starts, probe=True)
                for _k in ("replay_cases", "replay_passed", "replay_invalid", "replay_reasons"):
                    _emu_gate[_k] = _rep[_k]
                _emu_gate["replay_coverage"] = _rep.get("coverage")
            elif _emu_gate.get("status") != "fail":
                _emu_gate = _cap.fold_into_gate(_emu_gate, gp4, dll, rec, spec, _sessions,
                                                fpucw=fpucw, function_starts=function_starts)
        gates.append(_emu_gate)
    ob = emu.obligation_entry(addr)
    if ob:
        for g in gates:
            if g["gate"] == "emu":
                g["obligations"] = {"label": ob.get("label", "mode"), "blocks": len(ob.get("blocks", [])),
                                    "branches": len(ob.get("branches", []))}
    out = _summary(addr, gates)
    if replay_spec:
        out["replay"] = replay_spec
    out.update(name=rec.name, spec=rec.spec, source_file=src_file, code_sha=code_sha(dll, rec.impl),
               field_macros=len(re.findall(r"GP4_FIELD\(", source.read_text())))
    return out


# ---------------------------------------------------------------- regress: one build, many processes
_R: dict = {}


def accepted_replay(con, addr: int) -> str:
    """The replay sessions an accepted function's verdict ran on (ledger best), so regress and a
    re-verify of the accepted source repeat the same gates."""
    r = con.execute("SELECT best FROM ledger WHERE addr=?", (addr,)).fetchone()
    try:
        return (json.loads(r[0] or "{}") or {}).get("replay", "") if r else ""
    except ValueError:
        return ""


def _regress_init(dll_path: str, cases: int | None) -> None:
    dll = Binary.load(dll_path)
    con = dbm.connect()
    _R.update(con=con, dll=dll, registry=emu.read_registry(dll), cases=cases,
              starts={r[0] for r in con.execute("SELECT addr FROM functions WHERE kind!='data'")})


def _regress_one(addr: int) -> tuple[int, dict]:
    try:
        hits = accepted_source(REPO, addr)
        if len(hits) != 1:
            return addr, _summary(addr, [{"gate": "lint", "status": "fail",
                                          "problems": [f"expected one source, found {len(hits)}"]}])
        probs = lint_candidate(addr, hits[0])
        gates = [{"gate": "lint", "status": "fail" if probs else "pass", "problems": probs}]
        if probs:
            return addr, _summary(addr, gates)
        gates.append({"gate": "build", "status": "pass", "shared": True})
        return addr, check(_R["con"], addr, _R["dll"], gates, hits[0], cases=_R["cases"],
                           registry=_R["registry"], function_starts=_R["starts"], replay=accepted_replay(_R["con"], addr))
    except Exception as e:   # one broken function must not stop the sweep
        return addr, {"addr": f"0x{addr:08x}", "overall": "error", "failed": ["error"], "gates": [],
                      "why": f"{type(e).__name__}: {e}"}


def regress(addrs: list[int], cases: int | None, jobs: int):
    """Yield (addr, result) for each accepted function: the whole set is built and linked once,
    then the gates run in a process pool."""
    import multiprocessing
    b = msvc.build_recon(files=msvc.sources(REPO), out_dir=build_dir() / "regress")
    if b["status"] != "pass":
        raise RuntimeError(f"whole-set build failed: {b.get('file')}: {b.get('log', '')[-1500:]}")
    with multiprocessing.get_context("spawn").Pool(jobs, initializer=_regress_init,
                                                   initargs=(b["dll"], cases)) as pool:
        yield from pool.imap_unordered(_regress_one, addrs, chunksize=4)


def _summary(addr: int, gates: list[dict]) -> dict:
    by = {g["gate"]: g for g in gates}
    failed = [g["gate"] for g in gates if g["status"] == "fail"]
    if by.get("emu", {}).get("status") == "probe" and not failed:
        overall = "probe"
    elif failed:
        overall = "fail"
    else:
        e, sh = by.get("emu", {}), by.get("shape", {})
        if e.get("status") == "pass":
            overall = "pass"
        elif e.get("status") in ("skipped", "inconclusive") and sh.get("tier") in ("A", "T") \
                and (e.get("status") == "skipped" or _all_external(e)):
            overall = "pass-pending-runtime"
        else:
            overall = "fail"
            failed.append("emu-inconclusive")
    return {"addr": f"0x{addr:08x}", "overall": overall, "failed": failed, "gates": gates}


def _all_external(e: dict) -> bool:
    reasons = e.get("invalid_reasons", {})
    return bool(reasons) and all(k.startswith("external") for k in reasons)
