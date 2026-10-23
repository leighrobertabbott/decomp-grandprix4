"""Build and run the guest-range reservation probe (port/tools/reserve_probe.cpp).

    python port/tools/reserve_probe.py [--runs 20] [--only a_fixed,b_image] [--no-compat-layer]

Builds every probe variant into build/port_probe/ with the MSVC x86 toolchain
(gp4re.msvc.msvc_env()), launches each variant --runs times, and writes per-run
results plus per-variant summaries to build/research/reserve_probe.json.

Option (b) needs an exe whose own image spans GP4's range. link.exe always lays
out code-class (IMAGE_SCN_CNT_CODE) output sections before every data section,
in order of first appearance, so the guest sections are written here as a COFF
object whose sections carry CNT_CODE (the loader ignores the CNT_* bits; page
protections come from the MEM_* bits) and which is passed to link first. The
port's own .text then starts exactly at 0xb52000. The object holds zeros only;
nothing from GP4.exe is read or copied by this script.

The launcher role is linked as rp_starter.exe, not rp_launcher.exe: Windows gives
any exe whose file name contains "launch" the ElevateCreateProcess compat layer,
which then reaches every child through __COMPAT_LAYER (compat_series() measures
this). The *_shimmed variants run through such a copy on purpose.
"""
from __future__ import annotations

import argparse
import json
import os
import shutil
import statistics
import struct
import subprocess
import sys
import time
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO))
from gp4re.msvc import msvc_env  # noqa: E402

SRC = REPO / "port" / "tools" / "reserve_probe.cpp"
OUT = REPO / "build" / "port_probe"
NAMES = OUT / "names"                    # copies of the starter under other file names
RESULT = REPO / "build" / "research" / "reserve_probe.json"

GUEST_LO, GUEST_HI = 0x400000, 0xB52000

# GP4.exe's section map (from its PE header): name, VA, page-rounded virtual size, MEM_* bits.
# .text and the stxt wrapper sections get read-only here; the runtime makes them PAGE_NOACCESS.
R, W = 0x40000000, 0x80000000
GUEST_SECTIONS = [
    (".g_text", 0x401000, 0x1EF000, R),        # GP4 .text   0x401000-0x5f0000
    (".g_rdat", 0x5F0000, 0x011000, R | W),    # GP4 .rdata  (RW while the port fills it)
    (".g_data", 0x601000, 0x548000, R | W),    # GP4 .data   0x601000-0xb49000
    (".g_dat1", 0xB49000, 0x001000, R | W),    # GP4 .data1
    (".g_rsrc", 0xB4A000, 0x001000, R),        # GP4 .rsrc
    (".g_stxt", 0xB4B000, 0x007000, R),        # stxt774 + stxt371 (out of scope)
]

CFLAGS = ["/nologo", "/c", "/O1", "/MT", "/W3", "/GS-", "/EHsc", "/D_CRT_SECURE_NO_WARNINGS"]
LFLAGS = ["/nologo", "/SUBSYSTEM:CONSOLE", "/INCREMENTAL:NO"]
LIBS = ["advapi32.lib"]

STARTER = "rp_starter"                   # the launch role; see the module doc for the name
SHIMMED = "rp_launcher"                  # a byte copy of the starter whose name triggers the shim
# Stack reserves for the option (a) headroom sweep (the default 1 MB is a_fixed itself).
STACK_SWEEP = [0x110000, 0x120000, 0x130000, 0x140000, 0x150000, 0x160000, 0x180000]

# exe name -> extra link options. rp_ prefix keeps the cleanup sweep narrow.
EXES = {
    STARTER: ["/LARGEADDRESSAWARE"],                                 # can VirtualQueryEx all 4 GB
    "rp_launch_manifest": ["/LARGEADDRESSAWARE", "/MANIFEST:EMBED",  # does a manifest avoid the shim?
                           "/MANIFESTUAC:level='asInvoker' uiAccess='false'"],
    "rp_a_fixed": ["/BASE:0x01000000", "/FIXED"],
    "rp_a_dyn": ["/BASE:0x01000000", "/DYNAMICBASE"],
    "rp_a_dyn_default": ["/DYNAMICBASE"],                            # MSVC default base 0x400000
    "rp_a_fixed_laa": ["/BASE:0x01000000", "/FIXED", "/LARGEADDRESSAWARE"],
    "rp_b_image": ["/BASE:0x400000", "/FIXED"],
    "rp_b_image_laa": ["/BASE:0x400000", "/FIXED", "/LARGEADDRESSAWARE"],
    "rp_a_fixed_stack2m": ["/BASE:0x01000000", "/FIXED", "/STACK:0x200000"],
    "rp_a_fixed_low": ["/BASE:0x100000", "/FIXED"],                 # port image below the guest range
    "rp_b_image_relocs": ["/BASE:0x400000", "/DYNAMICBASE:NO", "/FIXED:NO"],  # keeps .reloc (counter-example)
    "rp_b_image_stack2m": ["/BASE:0x400000", "/FIXED", "/STACK:0x200000"],
    "rp_b_image_big": ["/BASE:0x400000", "/FIXED"],                # + 48 MB tail, a port-sized image
    **{f"rp_a_fixed_s{s:x}": ["/BASE:0x01000000", "/FIXED", f"/STACK:{s:#x}"] for s in STACK_SWEEP},
}
GUEST_EXES = {"rp_b_image", "rp_b_image_laa", "rp_b_image_relocs", "rp_b_image_stack2m", "rp_b_image_big"}
BIG_TAIL = 48 << 20
ENV_PAD_VAR = 30000                      # chars per padding variable (one variable is capped at 32767)


def V(exe: str, opts, runs: int | None = None, via: str = STARTER, env_pad: int = 0) -> dict:
    """A variant: exe to start, launcher options (or "direct": start the exe itself with no
    launcher), a run count overriding --runs, the launcher exe, and characters of extra
    environment (the child's process parameters carry the environment block)."""
    return {"exe": exe, "opts": opts, "runs": runs, "via": via, "env_pad": env_pad}


VARIANTS = {
    # option (a): suspended launcher + VirtualAllocEx
    "a_fixed": V("rp_a_fixed", []),
    "a_fixed_long": V("rp_a_fixed", [], 200),
    "a_fixed_laa": V("rp_a_fixed_laa", []),
    "a_dyn": V("rp_a_dyn", []),
    "a_dyn_retry": V("rp_a_dyn", ["--attempts", "20"]),
    "a_dyn_bottomup_off": V("rp_a_dyn", ["--mitigation", "bottomup_off"]),
    "a_dyn_default": V("rp_a_dyn_default", []),
    "a_dyn_default_retry": V("rp_a_dyn_default", ["--attempts", "20"]),
    "a_fixed_bottomup": V("rp_a_fixed", ["--mitigation", "bottomup"]),
    "a_dyn_forcereloc_req": V("rp_a_dyn", ["--mitigation", "forcereloc_req,bottomup_off"]),
    "a_fixed_stack2m": V("rp_a_fixed_stack2m", []),
    **{f"a_fixed_stack_{s:#x}": V(f"rp_a_fixed_s{s:x}", []) for s in STACK_SWEEP},
    "a_fixed_env90k": V("rp_a_fixed", [], env_pad=90000),     # a bigger environment block
    "a_fixed_env95k": V("rp_a_fixed", [], env_pad=95000),
    "a_fixed_low": V("rp_a_fixed_low", []),
    "a_fixed_nodep": V("rp_a_fixed", ["--mitigation", "nodep"]),
    "a_fixed_shimmed": V("rp_a_fixed", [], via=SHIMMED),
    # option (b): the exe's own image spans the guest range
    "b_image": V("rp_b_image", ["--no-reserve"]),
    "b_image_long": V("rp_b_image", ["--no-reserve"], 200),
    "b_image_direct": V("rp_b_image", "direct"),
    "b_image_laa": V("rp_b_image_laa", ["--no-reserve"]),
    "b_image_bottomup": V("rp_b_image", ["--no-reserve", "--mitigation", "bottomup"]),
    "b_image_forcereloc": V("rp_b_image", ["--no-reserve", "--mitigation", "forcereloc"]),
    "b_image_forcereloc_req": V("rp_b_image", ["--no-reserve", "--mitigation", "forcereloc_req"]),
    "b_image_relocs": V("rp_b_image_relocs", ["--no-reserve"]),
    "b_image_relocs_forcereloc": V("rp_b_image_relocs", ["--no-reserve", "--mitigation", "forcereloc"]),
    "b_image_stack2m": V("rp_b_image_stack2m", ["--no-reserve"]),
    "b_image_big": V("rp_b_image_big", ["--no-reserve"]),
    "b_image_env240k": V("rp_b_image", ["--no-reserve"], env_pad=240000),
    "b_image_nodep": V("rp_b_image", ["--no-reserve", "--mitigation", "nodep"]),
    "b_image_shimmed": V("rp_b_image", ["--no-reserve"], via=SHIMMED),
}


def run_tool(cmd: list[str], env: dict, cwd: Path) -> str:
    path = env.get("PATH") or env.get("Path") or ""
    exe = shutil.which(cmd[0], path=path)
    p = subprocess.run([exe, *cmd[1:]], env=env, cwd=cwd, capture_output=True, text=True, errors="replace")
    out = (p.stdout + p.stderr).strip()
    if p.returncode:
        raise SystemExit(f"{' '.join(cmd)} failed ({p.returncode}):\n{out}")
    return out


def write_guest_obj(path: Path) -> None:
    """A COFF object with one zero-filled CNT_CODE section per GP4 section (see module doc)."""
    CNT_CODE, ALIGN_4K = 0x20, 0x00D00000
    nsec = len(GUEST_SECTIONS)
    raw = 20 + 40 * nsec
    total = sum(s[2] for s in GUEST_SECTIONS)
    headers, off = b"", raw
    for name, _va, size, mem in GUEST_SECTIONS:
        headers += name.encode().ljust(8, b"\0")
        headers += struct.pack("<IIIIIIHHI", 0, 0, size, off, 0, 0, 0, 0, CNT_CODE | ALIGN_4K | mem)
        off += size
    filehdr = struct.pack("<HHIIIHH", 0x14C, nsec, 0, raw + total, 0, 0, 0)
    with open(path, "wb") as f:
        f.write(filehdr + headers)
        f.write(b"\0" * total)
        f.write(struct.pack("<I", 4))       # empty string table, no symbols


def write_bss_obj(path: Path, name: str, size: int) -> None:
    """A COFF object with one uninitialised data section (no file bytes): stands in for the
    many megabytes of lifted code and runtime data a real port image carries above 0xb52000."""
    flags = 0x80 | 0x00D00000 | R | W          # CNT_UNINITIALIZED_DATA, 4K aligned, RW
    filehdr = struct.pack("<HHIIIHH", 0x14C, 1, 0, 60, 0, 0, 0)
    sec = name.encode().ljust(8, b"\0") + struct.pack("<IIIIIIHHI", 0, 0, size, 0, 0, 0, 0, 0, flags)
    path.write_bytes(filehdr + sec + struct.pack("<I", 4))


def build(env: dict) -> dict:
    OUT.mkdir(parents=True, exist_ok=True)
    run_tool(["cl", *CFLAGS, f"/Fo{OUT / 'reserve_probe.obj'}", str(SRC)], env, OUT)
    write_guest_obj(OUT / "gp4_guest_layout.obj")
    write_bss_obj(OUT / "big_tail.obj", ".bigtail", BIG_TAIL)
    info = {}
    for name, extra in EXES.items():
        objs = ([str(OUT / "gp4_guest_layout.obj")] if name in GUEST_EXES else []) + [str(OUT / "reserve_probe.obj")]
        if name == "rp_b_image_big":
            objs.append(str(OUT / "big_tail.obj"))
        log = run_tool(["link", *LFLAGS, *extra, *objs, *LIBS, f"/OUT:{OUT / (name + '.exe')}"], env, OUT)
        headers = run_tool(["dumpbin", "/nologo", "/headers", str(OUT / f"{name}.exe")], env, OUT)
        (OUT / f"{name}.headers.txt").write_text(headers)
        info[name] = {"link": extra, "link_log": log, **parse_headers(headers)}
    # The shimmed launcher is the same bytes as the starter under a name containing "launch".
    shutil.copyfile(OUT / f"{STARTER}.exe", OUT / f"{SHIMMED}.exe")
    info[SHIMMED] = {"copy_of": f"{STARTER}.exe"}
    return info


def parse_headers(text: str) -> dict:
    """Pull image base, size, characteristics and the section table out of dumpbin /headers."""
    out = {"sections": []}
    sec = None
    for line in text.splitlines():
        s = line.strip()
        parts = s.split(None, 1)
        if len(parts) != 2:
            continue
        val, what = parts
        if what.startswith("image base"):
            out["image_base"] = "0x" + val.lower()
        elif what == "size of image":
            out["size_of_image"] = "0x" + val.lower()
        elif what == "characteristics" and sec is None:
            out["file_characteristics"] = "0x" + val.lower()
        elif what == "DLL characteristics":
            out["dll_characteristics"] = "0x" + val.lower()
        elif what.startswith("entry point"):
            out["entry_point"] = what.split("(")[1].split(")")[0].lower() if "(" in what else "0x" + val.lower()
        elif what == "name" and sec is not None and "name" not in sec:
            sec["name"] = val
        elif s.startswith("SECTION HEADER"):
            sec = {}
            out["sections"].append(sec)
        elif sec is not None and what == "virtual size":
            sec["vsize"] = "0x" + val.lower()
        elif sec is not None and what.startswith("virtual address"):
            sec["va"] = "0x" + what.split("(")[1].split()[0].lower().lstrip("0") if "(" in what else val
        elif sec is not None and what == "size of raw data":
            sec["raw"] = "0x" + val.lower()
        elif sec is not None and what == "flags":
            sec["flags"] = "0x" + val.lower()
    return out


def padded_env(chars: int) -> dict | None:
    """The current environment plus `chars` characters of padding, split over variables."""
    if not chars:
        return None
    env = dict(os.environ)
    for i in range((chars + ENV_PAD_VAR - 1) // ENV_PAD_VAR):
        env[f"RP_PAD_{i}"] = "x" * min(ENV_PAD_VAR, chars - i * ENV_PAD_VAR)
    return env


def launch(variant: str, runs: int) -> list[dict]:
    v = VARIANTS[variant]
    exe, opts = v["exe"], v["opts"]
    runs = v["runs"] or runs
    env = padded_env(v["env_pad"])
    results = []
    for i in range(runs):
        t0 = time.perf_counter()
        if opts == "direct":
            p = subprocess.run([str(OUT / f"{exe}.exe"), "report"], capture_output=True, text=True, timeout=60,
                               env=env)
            rec = {"role": "direct", "exit_code": hex(p.returncode & 0xFFFFFFFF), "success": p.returncode == 0}
            rec["child"] = parse_json(p.stdout)
        else:
            p = subprocess.run([str(OUT / f"{v['via']}.exe"), "launch", str(OUT / f"{exe}.exe"), *opts],
                               capture_output=True, text=True, timeout=120, env=env)
            rec = parse_json(p.stdout) or {"raw": p.stdout[-2000:], "stderr": p.stderr[-2000:]}
            for at in rec.get("attempts", []):
                if "child_stdout" in at:
                    at["child"] = parse_json(at.pop("child_stdout"))
        rec["wall_ms"] = round((time.perf_counter() - t0) * 1000, 1)
        rec["run"] = i
        results.append(rec)
    return results


def parse_json(text: str):
    text = (text or "").strip()
    if not text:
        return None
    try:
        return json.loads(text)
    except json.JSONDecodeError:
        return {"unparsed": text[-2000:]}


def h(v) -> int:
    return int(v, 16) if isinstance(v, str) else int(v or 0)


def child_of(rec: dict):
    if rec.get("role") == "direct":
        return rec.get("child")
    ok = [a for a in rec.get("attempts", []) if a.get("child")]
    return ok[-1]["child"] if ok else None


def spread(values: list[int], test: str = "addr") -> dict:
    """min/max/distinct of non-zero values. test="addr": count addresses inside the guest range;
    test="end": the values are exclusive ends of blocks that start below the range, so count the
    ones that reach into it (end > GUEST_LO); test=None: no guest-range count."""
    vals = [v for v in values if v]
    if not vals:
        return {"n": 0}
    out = {"n": len(vals), "distinct": len(set(vals)), "min": hex(min(vals)), "max": hex(max(vals))}
    if test == "addr":
        out["in_guest_range"] = sum(1 for v in vals if GUEST_LO <= v < GUEST_HI)
    elif test == "end":
        out["into_guest_range"] = sum(1 for v in vals if v > GUEST_LO)
    return out


def label_spreads(maps: list[list[dict]]) -> dict:
    """For each label (peb32, stack32, params64, ...): where the allocation carrying it starts and
    ends, over all runs. One allocation can carry several labels ("peb32+peb64+teb32+teb64")."""
    out = {}
    for allocs in maps:
        for al in allocs:
            for lab in filter(None, al.get("label", "").split("+")):
                b, e = out.setdefault(lab, ([], []))
                b.append(h(al["base"]))
                e.append(h(al["end"]))
    return {lab: {"base": spread(b), "end": spread(e, None)} for lab, (b, e) in sorted(out.items())}


def below_guest_layout(allocs: list[dict]) -> str:
    """The allocations below the guest range as one string, to count distinct pre-resume layouts."""
    return " | ".join(f"{al['base']}-{al['end']} {al.get('label') or al.get('file') or al['type']}"
                      for al in allocs if h(al["base"]) < GUEST_LO)


def summarise(variant: str, recs: list[dict]) -> dict:
    s = {"runs": len(recs), "success": sum(1 for r in recs if r.get("success"))}
    attempts = [a for r in recs for a in r.get("attempts", [])]
    launchers = [r["compat"] for r in recs if isinstance(r.get("compat"), dict)]
    if launchers:
        s["launcher_compat"] = sorted({json.dumps(c, sort_keys=True) for c in launchers})
    if attempts:
        s["attempts_total"] = len(attempts)
        s["collisions"] = sum(1 for a in attempts if a.get("outcome") == "collision")
        s["create_failures"] = sum(1 for a in attempts if not a.get("created"))
        s["create_errors"] = sorted({a.get("create_error") for a in attempts if not a.get("created")} - {None})
        s["child_failures"] = sum(1 for a in attempts if a.get("outcome") in ("child_failed", "timeout"))
        s["exit_codes"] = sorted({a.get("exit_code") for a in attempts if "exit_code" in a})
        coll = {}
        for a in attempts:
            for o in a.get("pre_resume", {}).get("guest_overlaps", []):
                key = f"{o.get('label', '?')}:{o['type']}:{o.get('file', '')}"
                coll[key] = coll.get(key, 0) + 1
        s["pre_resume_guest_overlaps"] = coll
        pre = [a.get("pre_resume", {}) for a in attempts if a.get("created")]
        s["pre_resume"] = {k: spread([h(p.get(k)) for p in pre]) for k in
                           ("peb32", "peb64", "teb32", "teb64", "stack32_limit", "stack64_limit", "esp")}
        img = []
        for p in pre:
            for al in p.get("allocs", []):
                if al.get("type") == "image" and al.get("file", "").lower().startswith("rp_"):
                    img.append(h(al["base"]))
        s["pre_resume"]["exe_image"] = spread(img)
        # How close do the pre-resume blocks come to the guest range? (exe image excluded)
        below, above = [], []
        for p in pre:
            allocs = [al for al in p.get("allocs", []) if not al.get("file", "").lower().startswith("rp_")]
            lo = [h(al["end"]) for al in allocs if h(al["base"]) < GUEST_LO]
            hi = [h(al["base"]) for al in allocs if h(al["base"]) >= GUEST_HI]
            below.append(max(lo) if lo else 0)
            above.append(min(hi) if hi else 0)
        s["pre_resume"]["highest_end_below_guest"] = spread(below, "end")
        s["pre_resume"]["lowest_base_above_guest"] = spread(above, None)
        s["pre_resume"]["labels"] = label_spreads([p.get("allocs", []) for p in pre])
        # The 2 MB PEB/TEB reservation: where it sits and whether it is always 2 MB aligned.
        peb_blocks = [h(al["base"]) for p in pre for al in p.get("allocs", [])
                      if "peb32" in al.get("label", "").split("+")]
        s["pre_resume"]["peb_block_2mb_aligned"] = f"{sum(1 for b in peb_blocks if b % 0x200000 == 0)}/{len(peb_blocks)}"
        layouts = {}
        for p in pre:
            key = below_guest_layout(p.get("allocs", []))
            layouts[key] = layouts.get(key, 0) + 1
        s["pre_resume"]["below_guest_layouts"] = {
            "distinct": len(layouts),
            "most_common": sorted(layouts.items(), key=lambda kv: -kv[1])[:2]}
        susp = [a["suspended_ms"] for a in attempts if "suspended_ms" in a]
        if susp:
            s["suspended_ms_median"] = statistics.median(susp)
        tot = [a["total_ms"] for a in attempts if "total_ms" in a]
        if tot:
            s["total_ms_median"] = statistics.median(tot)
        if "--attempts" in VARIANTS[variant]["opts"]:
            s["attempts_per_run"] = [len(r.get("attempts", [])) for r in recs]
    else:
        s["exit_codes"] = sorted({r.get("exit_code") for r in recs})
    kids = [c for c in (child_of(r) for r in recs) if isinstance(c, dict) and "where" in c]
    s["child_reports"] = len(kids)
    if kids:
        w = [k["where"] for k in kids]
        s["child"] = {
            "all_ok": sum(1 for k in kids if k.get("all_ok")),
            "guest_owned": sum(1 for k in kids if k.get("guest", {}).get("owned")),
            "faults_ok": sum(1 for k in kids if k.get("guest", {}).get("faults_ok")),
            "layout": sorted({k.get("layout") for k in kids}),
            "image_base": spread([h(k["image"]["base"]) for k in kids]),
            "image_size": sorted({k["image"].get("size") for k in kids}),
            "relocated": sum(1 for k in kids if k["image"].get("relocated")),
            "max_app_address": sorted({k.get("max_app_address") for k in kids}),
            "compat": sorted({json.dumps({x: k.get("compat", {}).get(x) for x in ("compat_layer", "apphelp", "aclayers")},
                                         sort_keys=True) for k in kids}),
        }
        for key in ("peb32", "teb32", "stack32_alloc", "process_heap", "peb64", "teb64", "stack64_alloc"):
            s["child"][key] = spread([h(x.get(key)) for x in w])
        heaps = [h(v) for x in w for v in x.get("heaps", [])]
        s["child"]["all_heaps"] = spread(heaps)
        # After loader init: where each labelled block (process parameters move!) ended up.
        s["child"]["labels"] = label_spreads([k.get("allocs", []) for k in kids])
        mods_in_guest, lowest_mod, lowest_name = set(), None, None
        for k in kids:
            for m in k.get("modules", []):
                b = h(m["base"])
                if GUEST_LO <= b < GUEST_HI and b != h(k["image"]["base"]):
                    mods_in_guest.add(m["name"])
                if not m["name"].lower().startswith("rp_") and (lowest_mod is None or b < lowest_mod):
                    lowest_mod, lowest_name = b, m["name"]
        s["child"]["modules_in_guest_range"] = sorted(mods_in_guest)
        s["child"]["lowest_dll_base"] = hex(lowest_mod) if lowest_mod else None
        s["child"]["lowest_dll"] = lowest_name
        # anything else in the guest range besides the guest allocation / own image
        other = {}
        for k in kids:
            for al in k.get("allocs", []):
                if h(al["end"]) <= GUEST_LO or h(al["base"]) >= GUEST_HI:
                    continue
                if h(al["base"]) == GUEST_LO:
                    continue
                key = f"{al.get('label', '?')}:{al['type']}"
                other[key] = other.get(key, 0) + 1
        s["child"]["foreign_allocs_in_guest_range"] = other
        s["child"]["aslr_policy"] = sorted({json.dumps(k.get("aslr_policy"), sort_keys=True) for k in kids})
        s["child"]["dep_flags"] = sorted({k.get("dep_flags") for k in kids}, key=str)
        fx = [k["guest"].get("exec_code_range", {}) for k in kids if "guest" in k]
        s["child"]["exec_fault_kinds"] = sorted({(f.get("code"), f.get("kind"), f.get("eip")) for f in fx if f},
                                                key=str)
    return s


def trim(recs: list[dict]) -> None:
    """Keep run 0 in full; later runs keep the labelled allocations and anything touching the
    guest range (as compact "base-end type label" strings) plus the scalar results. The summary
    already holds the per-run spreads."""
    def compact(allocs):
        return [f"{al['base']}-{al['end']} {al['type']} {al.get('label', al.get('file', ''))}".rstrip()
                for al in allocs
                if al.get("label") or (h(al["base"]) < GUEST_HI and h(al["end"]) > GUEST_LO)]

    def slim_child(c):
        if not isinstance(c, dict):
            return
        if "allocs" in c:
            c["allocs"] = compact(c["allocs"])
        if "modules" in c:
            c["module_count"] = len(c.pop("modules"))
        c.get("image", {}).pop("sections", None)
        c.pop("os", None)
        g = c.get("guest")
        if isinstance(g, dict):
            slim = {k: g[k] for k in ("owned", "code_range_noaccess", "faults_ok") if k in g}
            for k in ("rw_lo", "rw_hi", "rw_data_lo", "rw_data_hi"):
                if k in g:
                    slim[k + "_ok"] = g[k].get("ok")
            if "exec_code_range" in g:
                slim["exec_fault"] = {k: g["exec_code_range"].get(k) for k in ("code", "kind", "eip")}
            c["guest"] = slim

    for r in recs[1:]:
        for a in r.get("attempts", []):
            pre = a.get("pre_resume")
            if pre:
                pre["allocs"] = compact(pre.get("allocs", []))
                pre.pop("guest_overlaps", None)        # already among the compact allocs
            slim_child(a.get("child"))
        r.pop("os", None)
        if r.get("role") == "direct":
            slim_child(r.get("child"))


def machine_policy() -> dict:
    ps = ("Get-ProcessMitigation -System | Select-Object ASLR,DEP | ConvertTo-Json -Depth 3")
    try:
        p = subprocess.run(["powershell.exe", "-NoProfile", "-Command", ps], capture_output=True, text=True, timeout=60)
        return json.loads(p.stdout)
    except Exception as e:  # noqa: BLE001 - informational only
        return {"error": str(e)}


def cleanup() -> list[str]:
    """Kill any probe process still alive (there should be none). Only the image names this
    script builds or copies are matched."""
    ours = {f"{n}.exe".lower() for n in EXES} | {n.lower() for n in COMPAT_NAMES} |            {f"{SHIMMED}.exe", "rp_a_dyn_relink.exe"}
    p = subprocess.run(["tasklist", "/FO", "CSV", "/NH"], capture_output=True, text=True)
    left = sorted({line.split(",")[0].strip('"') for line in p.stdout.splitlines()
                   if line.split(",")[0].strip('"').lower() in ours})
    for name in left:
        subprocess.run(["taskkill", "/F", "/IM", name], capture_output=True)
    return left


def relink_series(env: dict, extra: list[str], runs: int, attempts: int = 10) -> dict:
    """ASLR picks a DYNAMICBASE exe's base once per image file (per boot), so repeated launches
    of one file always see the same base. Relink a fresh file each time to sample that choice.
    Each file is launched with up to `attempts` retries (does retrying help for this file?) and
    once more with bottom-up randomisation turned off by the launcher."""
    exe = OUT / "rp_a_dyn_relink.exe"
    rows = []
    for i in range(runs):
        run_tool(["link", *LFLAGS, *extra, str(OUT / "reserve_probe.obj"), *LIBS,
                  f"/OUT:{exe}"], env, OUT)
        row = {"relink": i}
        for key, opts in (("default", ["--attempts", str(attempts)]),
                          ("bottomup_off", ["--mitigation", "bottomup_off", "--attempts", "3"])):
            p = subprocess.run([str(OUT / f"{STARTER}.exe"), "launch", str(exe), *opts], capture_output=True,
                               text=True, timeout=120)
            rec = parse_json(p.stdout) or {}
            ats = rec.get("attempts") or [{}]
            img = None
            for al in ats[0].get("pre_resume", {}).get("allocs", []):
                if al.get("file", "").lower() == exe.name.lower():
                    img = (h(al["base"]), h(al["end"]))
            if key == "default":
                row["image_base"] = hex(img[0]) if img else None
                row["image_end"] = hex(img[1]) if img else None
            row[key] = {
                "success": bool(rec.get("success")),
                "attempts": len(rec.get("attempts", [])),
                "image_base": hex(img[0]) if img else None,
                "first_overlaps": [f"{o.get('label', '?')}@{o['base']}"
                                   for o in ats[0].get("pre_resume", {}).get("guest_overlaps", [])],
            }
        rows.append(row)
    in_guest = [r for r in rows if r["image_base"] and h(r["image_base"]) < GUEST_HI and h(r["image_end"]) > GUEST_LO]
    return {"link": extra, "relinks": runs, "attempts_per_launch": attempts, "rows": rows,
            "image_base": spread([h(r["image_base"]) for r in rows if r["image_base"]]),
            "image_in_guest_range": len(in_guest),
            "image_in_guest_range_succeeded_after_retries": sum(1 for r in in_guest if r["default"]["success"]),
            "first_attempt_ok": sum(1 for r in rows if r["default"]["success"] and r["default"]["attempts"] == 1),
            "success_within_attempts": sum(1 for r in rows if r["default"]["success"]),
            "bottomup_off_success": sum(1 for r in rows if r["bottomup_off"]["success"])}


# Copies of the starter under these names, to find what triggers the ElevateCreateProcess layer.
COMPAT_NAMES = ["rp_starter.exe", "rp_loader.exe", "rp_runner.exe", "rp_launcher.exe", "rp_launch.exe",
                "xlauncherx.exe", "rpLAUNCHx.exe"]


def compat_series() -> dict:
    """Which launcher file names make Windows shim the launcher (and so every child)? Each name is
    a byte copy of rp_starter.exe, plus the manifested build rp_launch_manifest.exe; each starts
    rp_a_fixed.exe once with the inherited environment and once with __COMPAT_LAYER removed."""
    NAMES.mkdir(parents=True, exist_ok=True)
    rows = []
    for name in COMPAT_NAMES + ["rp_launch_manifest.exe"]:
        path = OUT / name if name == "rp_launch_manifest.exe" else NAMES / name
        if name != "rp_launch_manifest.exe":
            shutil.copyfile(OUT / f"{STARTER}.exe", path)
        for env_kind in ("inherited", "dropped"):
            env = dict(os.environ)
            if env_kind == "dropped":
                env.pop("__COMPAT_LAYER", None)
            p = subprocess.run([str(path), "launch", str(OUT / "rp_a_fixed.exe"), "--no-reserve"],
                               capture_output=True, text=True, timeout=120, env=env)
            rec = parse_json(p.stdout) or {}
            at = (rec.get("attempts") or [{}])[-1]
            kid = parse_json(at.get("child_stdout", "")) or {}
            rows.append({"launcher": name, "env": env_kind, "parent_compat_layer": env.get("__COMPAT_LAYER"),
                         "launcher_compat": rec.get("compat"), "child_compat": kid.get("compat")})
    return {"rows": rows}


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--runs", type=int, default=20)
    ap.add_argument("--only", default="")
    ap.add_argument("--no-build", action="store_true")
    ap.add_argument("--no-compat-layer", action="store_true",
                    help="drop an inherited __COMPAT_LAYER (results stored as <variant>_nocompat)")
    args = ap.parse_args()
    compat = os.environ.get("__COMPAT_LAYER")
    tag = ""
    if args.no_compat_layer:
        os.environ.pop("__COMPAT_LAYER", None)   # inherited by the launcher and its children
        tag = "_nocompat"
    env = msvc_env()
    info = build(env) if not args.no_build else {}
    variants = [v for v in VARIANTS if not args.only or v in args.only.split(",")]
    runs, summary, relinks, compat_rows = {}, {}, {}, None
    try:
        for v in variants:
            recs = launch(v, args.runs)
            summary[v + tag] = summarise(v, recs)
            trim(recs)
            runs[v + tag] = recs
            print(f"{v + tag:24s} success {summary[v + tag]['success']}/{summary[v + tag]['runs']}"
                  f"  collisions {summary[v + tag].get('collisions', '-')}", flush=True)
        if not args.only and not args.no_build:
            for name, extra in (("a_dyn_relink", ["/BASE:0x01000000", "/DYNAMICBASE"]),
                                ("a_dyn_default_relink", ["/DYNAMICBASE"])):
                relinks[name] = relink_series(env, extra, args.runs)
                r = relinks[name]
                print(f"{name:24s} exe inside guest range {r['image_in_guest_range']}/{args.runs}"
                      f" (of those, ok after retries {r['image_in_guest_range_succeeded_after_retries']});"
                      f" ok first try {r['first_attempt_ok']}, within retries {r['success_within_attempts']},"
                      f" bottomup_off {r['bottomup_off_success']}", flush=True)
        if not args.only and not tag:
            compat_rows = compat_series()
    finally:
        leftovers = cleanup()
    os_info = next((child_of(r)["os"] for rs in runs.values() for r in rs
                    if isinstance(child_of(r), dict) and "os" in child_of(r)), None)
    doc = {
        "probe": "port/tools/reserve_probe.cpp",
        "driver": "port/tools/reserve_probe.py",
        "date": time.strftime("%Y-%m-%d %H:%M:%S"),
        "guest_range": [hex(GUEST_LO), hex(GUEST_HI)],
        "os": os_info,
        "machine_policy": machine_policy(),
        "guest_sections": [{"name": n, "va": hex(va), "size": hex(sz), "mem": hex(m)} for n, va, sz, m in GUEST_SECTIONS],
        "build": info,
        "launcher": f"{STARTER}.exe",
        "runs_per_variant": args.runs,
        "summary": summary,
        "relink_series": relinks,
        "compat_series": compat_rows,
        "inherited_compat_layer": compat,     # the session sets this; it loads apphelp
        # Size of the inherited environment block (chars); env_pad variants add to it.
        "inherited_env_chars": sum(len(k) + len(v) + 2 for k, v in os.environ.items()) + 1,
        "leftover_processes_killed": leftovers,
        "runs": runs,
    }
    RESULT.parent.mkdir(parents=True, exist_ok=True)
    if args.only and RESULT.exists():
        old = json.loads(RESULT.read_text())
        old["summary"].update(summary)
        old["runs"].update(runs)
        old["build"].update(info)
        old.setdefault("inherited_compat_layer", compat)
        old["leftover_processes_killed"] = sorted(set(old.get("leftover_processes_killed", [])) | set(leftovers))
        if tag:
            old["compat_layer_dropped_for"] = sorted(set(old.get("compat_layer_dropped_for", [])) | set(summary))
        # "date" stays the full run's; each partial rerun merged into it is listed here.
        old.setdefault("merged_runs", []).append({"date": doc["date"], "variants": sorted(summary)})
        doc = old
    # Everything but the runs is indented; each run is one compact line.
    runs_doc = doc.pop("runs")
    text = json.dumps(doc, indent=1)[:-2] + ',\n "runs": {\n'
    text += ',\n'.join(f'  "{v}": [\n' + ',\n'.join('   ' + json.dumps(r, separators=(',', ':')) for r in rs)
                      + '\n  ]' for v, rs in runs_doc.items())
    RESULT.write_text(text + '\n }\n}\n')
    print(f"wrote {RESULT.relative_to(REPO)}; leftovers killed: {leftovers or 'none'}")


if __name__ == "__main__":
    main()
