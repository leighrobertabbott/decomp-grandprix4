"""Check the hook DLL without GP4.exe: exports, attach in a dummy process, the M0 probes.

    python hook/test/run_harness.py                  # the DLL `gp4re runtime install` built
    python hook/test/run_harness.py --quick          # build hook/src only (no reconstructions)
    python hook/test/run_harness.py --dll path\\to\\dinput8.dll

Builds hook/test/test_hook_attach.cpp into build/hook_test/, copies the DLL into
build/hook_test/run/ (the harness writes its gp4hook.ini there), runs it and checks
the logs, then prints tools/m0_report.py on them. Exit code 0 = all checks passed.
Nothing here touches Grand-Prix-4/ or runtime/.
"""
from __future__ import annotations

import argparse
import re
import shutil
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO))

from gp4re import msvc  # noqa: E402
from gp4re.runtime import HOOK_CFLAGS  # noqa: E402

OUT = REPO / "build" / "hook_test"
RUN = OUT / "run"
fails: list[str] = []


def check(ok: bool, what: str) -> None:
    print(("  ok   " if ok else "  FAIL ") + what)
    if not ok:
        fails.append(what)


def run(cmd: list[str], env: dict) -> str:
    rc, log = msvc._run(cmd, env, REPO)
    if rc:
        raise SystemExit(f"{cmd[0]} failed:\n{log[-3000:]}")
    return log


def build_quick_dll(env: dict) -> Path:
    """dinput8.dll from hook/src + the runtime only: what runtime.build_hook links, minus
    the reconstructions (an empty registry)."""
    q = OUT / "quick"
    q.mkdir(parents=True, exist_ok=True)
    srcs = sorted((REPO / "hook" / "src").glob("*.cpp")) + [REPO / "src" / "gp4" / "runtime" / "gp4_rt.cpp"]
    objs = []
    for s in srcs:
        o = q / f"{s.stem}.obj"
        run(["cl", *HOOK_CFLAGS, f"/I{REPO / 'include'}", f"/Fo{o}", str(s)], env)
        objs.append(str(o))
    dll = q / "dinput8.dll"
    run(["link", "/nologo", "/DLL", f"/DEF:{REPO / 'hook' / 'src' / 'dinput8.def'}", "/OPT:NOREF", "/SAFESEH:NO",
         f"/OUT:{dll}", *objs, "kernel32.lib", "user32.lib"], env)
    return dll


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--dll", help="hook DLL to test (default build/hook/dinput8.dll)")
    ap.add_argument("--quick", action="store_true", help="build a DLL from hook/src only and test that")
    a = ap.parse_args()
    env = msvc.msvc_env()
    OUT.mkdir(parents=True, exist_ok=True)
    dll = Path(a.dll) if a.dll else build_quick_dll(env) if a.quick else REPO / "build" / "hook" / "dinput8.dll"
    if not dll.exists():
        raise SystemExit(f"{dll} not found (run `python -m gp4re runtime install` or pass --quick)")
    print(f"testing {dll}")

    # 1. exports == dinput8.def
    want = re.findall(r"^\s+(\w+)", (REPO / "hook" / "src" / "dinput8.def").read_text().split("EXPORTS", 1)[1], re.M)
    dump = run(["dumpbin", "/nologo", "/exports", str(dll)], env)
    have = re.findall(r"^\s+\d+\s+[0-9A-F]+\s+[0-9A-F]{8}\s+(\S+)", dump, re.M)
    check(sorted(have) == sorted(want), f"exports {have} == dinput8.def {want}")
    hdr = run(["dumpbin", "/nologo", "/headers", str(dll)], env)
    check("machine (x86)" in hdr, "DLL is x86")

    # 2. the harness exe: fixed base, no relocations, so its .text must match its file
    exe = OUT / "test_hook_attach.exe"
    run(["cl", "/nologo", "/O2", "/MT", "/EHsc", "/std:c++17", "/GS-", f"/Fe{exe}", f"/Fo{OUT}\\",
         str(REPO / "hook" / "test" / "test_hook_attach.cpp"), "/link", "/FIXED", "/DYNAMICBASE:NO",
         "/INCREMENTAL:NO", "/SAFESEH:NO", "user32.lib"], env)

    # 3. run it against a fresh copy of the DLL
    if RUN.exists():
        shutil.rmtree(RUN)
    RUN.mkdir(parents=True)
    shutil.copyfile(dll, RUN / "dinput8.dll")
    p = subprocess.run([str(exe), str(RUN / "dinput8.dll")], capture_output=True, text=True, timeout=120)
    print(p.stdout.strip())
    check(p.returncode == 0 and "HARNESS OK" in p.stdout, f"harness exit {p.returncode:#x}")
    addrs = dict(re.findall(r"(\w+)=([0-9A-Fa-f]{8})", p.stdout))

    log = (RUN / "gp4hook.log").read_text(errors="replace") if (RUN / "gp4hook.log").exists() else ""
    check("gp4hook attach" in log, "gp4hook.log written at attach")
    check("host gp4=0 test_host=1" in log, "host recognised as not GP4.exe")
    check("hooks installed" not in log, "[hooks] not applied outside GP4.exe")
    check(re.search(r"integrity attach sec=\.text .*verdict=MATCH", log) is not None, ".text MATCH at attach")
    check(re.search(r"integrity attach sec=\.rdata .*iat=\d+ .*verdict=MATCH", log) is not None,
          ".rdata MATCH at attach (IAT differences excluded)")
    m = re.search(r"integrity tick1 sec=\.text .*ours=(\d+) .*verdict=MATCH", log)
    # E8 rel32 -> E8 rel32: the opcode byte is unchanged, so 4 bytes differ
    check(m is not None and int(m.group(1)) >= 4, ".text MATCH at tick 1 with the telemetry patch counted as ours")
    check(re.search(r"integrity tick1 sec=stxtD .*verdict=DIFF", log) is not None,
          "write into stxtD seen as a foreign difference at tick 1")
    check(re.search(r"integrity tick1 sec=stxtC .*verdict=MATCH", log) is not None, "stxtC unchanged at tick 1")
    for acc in ("read", "write", "exec"):
        check(re.search(rf"stxt-touch sec=stxt\w .*access={acc}\b", log) is not None, f"stxt-touch {acc} logged")
    wtid = re.search(r"worker_tid=(\d+)", p.stdout)
    check(wtid is not None and re.search(rf"stxt-touch sec=stxtD .*access=read tid={wtid.group(1)} ", log) is not None,
          "stxt-touch from a second thread logged with its tid")
    reads = re.findall(r"stxt-touch sec=stxtD .*access=read tid=(\d+)", log)
    check(len(reads) >= 3 and reads[-1] != (wtid.group(1) if wtid else None),
          "guard re-armed after the second thread's single step (main thread's next read fires again)")
    check("integrity dinput summary" in log, "integrity checkpoint at the first DirectInput8Create")
    check("real=ok" in log, "DirectInput8Create forwarded to the system dinput8.dll")
    w = addrs.get("worker", "").lower()
    check(bool(w) and f"start=0x{w}" in log, f"worker thread found by its start address 0x{w}")
    for label in ("attach", "tick1", "tick100", "tick1000"):
        check(f"threads {label} " in log, f"thread list at {label}")
    check("watch bogus: unknown type 'q99', skipped" in log, "unknown watch type rejected")
    check("detach ticks=1000" in log, "detach line after 1000 rows")

    vm = (RUN / "gp4hook_vm.log").read_text(errors="replace") if (RUN / "gp4hook_vm.log").exists() else ""
    check("--- end vmmap attach" in vm and "--- end vmmap tick1000" in vm, "vmmap at attach and tick 1000")
    check("test_hook_attach.exe" in vm, "vmmap names the image")

    cov = (RUN / "coverage.log").read_text() if (RUN / "coverage.log").exists() else ""
    check(f"0x{addrs.get('cov_target', '').lower()} " in cov, "coverage hit logged for cov_target")

    tel = (RUN / "telemetry.csv").read_text().splitlines() if (RUN / "telemetry.csv").exists() else []
    check(len(tel) == 1001, f"telemetry.csv has 1000 rows ({len(tel) - 1})")
    if len(tel) > 1:
        head = tel[0].split(",")
        last = dict(zip(head, tel[-1].split(",")))
        check(head[:8] == ["tick", "ms", "qpc_us", "tid", "fpucw", "fpusw", "mxcsr", "mark"], f"columns {head[:8]}")
        check(last.get("tick") == "1000" and last.get("step") == "1000", "row 1000: tick == step == 1000")
        check(last.get("u16") == "3000" and last.get("i8") == str(-(1000 & 0x7f)), "u16 / i8 watches")
        check(last.get("f32") == "500" and last.get("f64", "").startswith("333.33333333333"), "f32 / f64 watches")
        check(last.get("rec") == "7000" and last.get("hex") == "0x0bb8", "pointer-deref and hex watches")

    # 3b. [snapshot]: 20 step-entry snapshots in the shared capture format (gp4re/capture.py)
    sys.path.insert(0, str(REPO))
    from gp4re import capture as cap
    sdir = RUN / "captures" / "harness"
    check("snapshot: session harness" in log, "snapshot session started")
    check(re.search(r"snapshot-summary taken=25 written=29 dropped=0 heap=2 heap_skipped=0", log) is not None,
          "snapshot summary: 25 taken (20 steps + 5 at sites), 29 files written (+ base + session.json x3), "
          "none dropped, 2 with heap")
    sess = __import__("json").loads((sdir / "session.json").read_text()) if (sdir / "session.json").exists() else {}
    lo, hi = (int(x, 16) for x in sess.get("range", ["0", "0"]))
    check(sess.get("exe_sha256") and hi > lo, f"session.json has the exe hash and the range {lo:#x}-{hi:#x}")
    base = cap.read_base(sdir / "base.bin", strict=False) if (sdir / "base.bin").exists() else {}
    check(len(base) == (hi - lo) // 0x1000, f"base.bin has every page of the range ({len(base)})")
    inner, counter = int(addrs.get("inner_tick", "0"), 16), int(addrs.get("counter", "0"), 16)
    caps = sorted(sdir.glob(f"{inner:08x}_*.cap"))
    check(len(caps) == 20, f"20 step snapshot files ({len(caps)})")
    ok_func = ok_ret = ok_fpu = ok_counter = True
    for k, p in enumerate(caps):
        c = cap.read_capture(p, strict=False)
        ok_func &= c.func == inner and c.seq == k
        ok_ret &= c.stack[:4] == (int(addrs.get("outer_site", "0"), 16) + 5).to_bytes(4, "little")
        ok_fpu &= len(c.fnsave) == 108
        # before step k+1 the step counter holds k (inner_tick adds 1 per step); its page is in
        # the delta once it differs from the base taken before step 1
        page = counter & ~0xFFF
        mem = c.delta.get(page, base.get(page))
        ok_counter &= mem is not None and int.from_bytes(mem[counter - page:counter - page + 4], "little") == k
    check(ok_func, "each snapshot is of inner_tick, seq 0..19")
    check(ok_ret, "stack window starts with the original return address (outer_site+5)")
    check(ok_fpu, "FNSAVE image is 108 bytes")
    check(ok_counter, "base + delta reproduce the step counter before each step (k)")
    heaps = [len(cap.read_capture(p, strict=False).heap) for p in caps]
    check(len(heaps) > 4 and heaps[4] > 0 and all(h == 0 for k, h in enumerate(heaps) if k != 4),
          f"heap regions only in the heap step (step 5: {heaps[4] if len(heaps) > 4 else '-'} chunks)")

    # 3c. [snapshot_sites]: site_call (hits 1, 2, 3, 6 of 7 taken, heap on the first) and nest_call
    st, sc, nc, nt = (int(addrs.get(k, "0"), 16) for k in ("site_target", "site_call", "nest_call", "nest_target"))
    check(f"snapshot site {sc:08x} -> {st:08x} first=2 every=3 max=4 heap=1 wait=1" in log, "site_call hooked")
    check(f"snapshot site {nc:08x} -> {nt:08x} first=1 every=0 max=1 heap=0 wait=0" in log, "nest_call hooked")
    check(f"snapshot site {int(addrs.get('cov_target', '0'), 16):08x}: not a call rel32, skipped" in log,
          "a site that is not a call rel32 is refused")
    check(f"snapshot-site {sc:08x} -> {st:08x} hits=7 taken=4" in log and
          f"snapshot-site {nc:08x} -> {nt:08x} hits=1 taken=1" in log, "per-site hit and snapshot counts")
    check(sess.get("functions") == [f"0x{inner:08x}", f"0x{st:08x}", f"0x{nt:08x}"],
          f"session.json lists every snapshotted function ({sess.get('functions')})")
    scaps = sorted(sdir.glob(f"{st:08x}_*.cap"))
    check(len(scaps) == 4, f"4 site_target snapshots ({len(scaps)})")
    want = {"eax": 0x11111111, "ecx": 0x22222222, "edx": 0x33333333, "ebx": 0x44444444, "ebp": 0x55555555,
            "esi": 0x66666666, "edi": 0x77777777, "esp": int(addrs.get("seen_esp", "0"), 16),
            "eflags": int(addrs.get("seen_flags", "0"), 16)}
    ok_regs = ok_stack = ok_st = True
    sheaps = []
    for k, p in enumerate(scaps):
        c = cap.read_capture(p, strict=False)
        ok_regs &= c.func == st and c.seq == 20 + k and all(c.regs[r] == v for r, v in want.items())
        ok_stack &= (c.stack[:12] == (sc + 5).to_bytes(4, "little") + int(addrs.get("seen_ret2", "0"), 16).to_bytes(4, "little")
                     + (0xC0FFEE11).to_bytes(4, "little"))
        ok_st &= cap.st_inputs(c.fnsave, 1)[0] == [2.75]
        sheaps.append(len(c.heap))
    check(ok_regs, "site snapshots: target, seq 20..23 and the caller's registers, flags and esp")
    check(ok_stack, "site snapshots: stack window = original return address, caller's return, argument")
    check(ok_st, "site snapshots: st0 = 2.75 in the FNSAVE image")
    check(len(sheaps) == 4 and sheaps[0] > 0 and sheaps[1:] == [0, 0, 0], f"heap on the first site snapshot only {sheaps}")
    ncaps = sorted(sdir.glob(f"{nt:08x}_*.cap"))
    check(len(ncaps) == 1 and cap.read_capture(ncaps[0], strict=False).seq == 24 and not cap.read_capture(ncaps[0], strict=False).heap,
          "one nest_target snapshot (seq 24, no heap)")

    # 4. the report tool on the same logs
    r = subprocess.run([sys.executable, str(REPO / "tools" / "m0_report.py"), str(RUN)], capture_output=True, text=True)
    print(r.stdout)
    if r.returncode or r.stderr:
        print(r.stderr)
    check(r.returncode == 0, "m0_report.py ran")
    check("file hashes recomputed here" in r.stdout and "agree with the hook" in r.stdout,
          "m0_report: Python sha256 of the sections agrees with the hook's")
    check("VERDICT text/rdata: MATCH" in r.stdout, "m0_report: text/rdata verdict")
    check("VERDICT stxt: EXECUTED" in r.stdout, "m0_report: stxt verdict")
    check("999 of 999 row-to-row increments are exactly +1" in r.stdout, "m0_report: step verdict")

    print(f"\n{'ALL PASS' if not fails else f'{len(fails)} FAILED: ' + '; '.join(fails)}")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
