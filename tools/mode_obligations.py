"""Coverage obligations for paths a game MODE makes unreachable in the captured sessions.

    python tools/mode_obligations.py ADDR [--flag 0x7ab020 --value 2 --label "network play"] [--apply]

Walks the function's instruction graph with the mode test `cmp byte ptr [FLAG], VALUE` held at
"not equal" (single-player: [0x7ab020] != 2) and reports the blocks only the mode can reach, plus
the mode-side direction of each test. These are NOT dead code (the mode runs them): --apply records
them in specs/coverage_obligations.json, where the coverage gates leave them out of the threshold
and every verdict lists them as open, so an accept says "verified except <label>"."""
import argparse
import json
import re
import sqlite3
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(REPO))
from gp4re.analyze import Analyzer, _int  # noqa: E402
from gp4re.emu import target_coverage  # noqa: E402
from gp4re.verify import gp4_binary  # noqa: E402

OBLIGATIONS = REPO / "specs" / "coverage_obligations.json"


def mode_only(addr: int, flag: int, value: int):
    b = gp4_binary()
    con = sqlite3.connect(f"file:{REPO / 'state' / 'gp4re.sqlite'}?mode=ro", uri=True)
    starts = {r[0] for r in con.execute("SELECT addr FROM functions WHERE kind!='data'")}
    a = Analyzer(b, log=lambda *x: None)
    a.starts = starts
    f = a.explore(addr)
    cov = target_coverage(b, addr, starts)
    order = sorted(f.insns)
    nxt = {va: order[k + 1] if k + 1 < len(order) else None for k, va in enumerate(order)}
    mode_dir = {}                                    # jcc address -> True: the mode takes the jump
    if value is None:                                # the mode is "byte [FLAG] != 0": test [FLAG],0xff / cmp [FLAG],0
        test = re.compile(rf"byte ptr \[{flag:#x}\],\s*(0xff|255)$")
        zero = re.compile(rf"byte ptr \[{flag:#x}\],\s*(0x0|0)$")
    else:
        test = re.compile(rf"byte ptr \[{flag:#x}\],\s*{value:#x}$|byte ptr \[{flag:#x}\],\s*{value}$")
    for k, va in enumerate(order[:-1]):
        ins, j = f.insns[va], f.insns[order[k + 1]]
        if j.mn not in ("jne", "je", "jnz", "jz"):
            continue
        if value is None and ((ins.mn == "test" and test.search(ins.ops)) or (ins.mn == "cmp" and zero.search(ins.ops))):
            mode_dir[order[k + 1]] = j.mn in ("jne", "jnz")   # jne taken = non-zero = the mode
        elif value is not None and ins.mn == "cmp" and test.search(ins.ops):
            mode_dir[order[k + 1]] = j.mn in ("je", "jz")     # je taken = equal = the mode
    seen, todo = set(), [addr]
    while todo:
        va = todo.pop()
        if va in seen or va not in f.insns:
            continue
        seen.add(va)
        ins = f.insns[va]
        tgt = _int(ins.ops)
        if ins.mn in ("ret", "retn"):
            continue
        if ins.mn == "jmp":
            if tgt is not None:
                todo.append(tgt)
            continue
        if ins.mn.startswith("j"):
            if va in mode_dir:                       # follow only the single-player direction
                todo.append(nxt[va] if mode_dir[va] else tgt)
            else:
                todo += [tgt, nxt[va]]
            continue
        todo.append(nxt[va])
    blocks = sorted(x for x in cov.blocks if x not in seen)
    dirs = [f"{va:#010x}:{'taken' if d else 'fallthrough'}" for va, d in sorted(mode_dir.items()) if va in seen]
    return blocks, dirs, sorted(mode_dir)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("addr")
    ap.add_argument("--flag", default="0x7ab020")
    ap.add_argument("--value", default="2", help="the mode's byte value, or 'nonzero'")
    ap.add_argument("--evidence", default="", help="what the flag means, with addresses")
    ap.add_argument("--label", default="network play")
    ap.add_argument("--apply", action="store_true")
    a = ap.parse_args()
    addr, flag = int(a.addr, 16), int(a.flag, 16)
    value = None if a.value == "nonzero" else int(a.value, 0)
    blocks, dirs, tests = mode_only(addr, flag, value)
    shown = "!= 0" if value is None else f"== {value}"
    print(f"{addr:#010x}: {len(tests)} tests of [{flag:#x}] {shown}; mode-only blocks "
          f"{[hex(x) for x in blocks]}; mode-side directions {dirs}")
    if a.apply and (blocks or dirs):
        data = json.loads(OBLIGATIONS.read_text()) if OBLIGATIONS.exists() else {
            "_doc": "Paths only a game mode reaches (not dead code): left out of the coverage threshold, listed "
                    "as open on every verdict and accept. Computed by tools/mode_obligations.py."}
        data[f"{addr:#010x}"] = {
            "label": a.label, "blocks": [f"{x:#010x}" for x in blocks], "branches": dirs,
            "evidence": f"reachable only when byte [{flag:#x}] {shown} ({a.label}): every block listed is "
                        f"unreachable from the entry with the {len(tests)} tests of that byte held at the other value, "
                        f"and each listed direction is the mode side of such a test (tools/mode_obligations.py)"
                        + (f". {a.evidence}" if a.evidence else "")}
        OBLIGATIONS.write_text(json.dumps(data, indent=1))
        print("recorded in", OBLIGATIONS.relative_to(REPO))


if __name__ == "__main__":
    main()
