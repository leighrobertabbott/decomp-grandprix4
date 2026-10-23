"""gp4lift build gates (``python -m gp4re.lift.build gates <source|obj|exe|dir> ...``).

The mechanical checks of LIFT_DESIGN.md sections 1, 13 and 14 that a lifted build passes before
anything it produced is run or measured. Each gate is a function that returns a GateResult;
run_gates() routes paths to them by suffix.

  nofloat     grep over lifted/runtime C (I3): no float, double or long double; no volatile
              64-bit integer (on x86-32 an atomic 64-bit access goes through fild/fistp or SSE,
              a plain one tears); no floating literal (``x * 0.5`` silently promotes integer
              code to x87); no FPU/SIMD header, type, intrinsic or CRT FPU-control call.
              Comments and string literals are ignored.
  fpu         ``dumpbin /disasm`` over every object except the generated helper module
              (x87_ops, simd_ops, x87_hw): zero x87 opcodes (D8-DF, and FWAIT 9B) and zero
              MMX/SSE/3DNow/AVX opcodes. MSVC puts switch jump tables and index tables in .text
              after the function; dumpbin decodes them as instructions (a sparse switch's index
              table of 0x0F bytes reads as 3DNow ``pi2fw``), so labels used as indexed memory
              operands mark data that is skipped, and a branch landing in skipped bytes fails the
              object. An LTCG (/GL) object cannot be disassembled and fails.
  headers     ``dumpbin /headers`` over a port exe (I1, section 13 address space): a fixed image
              at 0x400000 with no relocations and no ASLR; its own .text at 0xb52000 or above
              and no port section inside the guest range; every guest section at GP4.exe's
              original VA, covering its original extent, not executable; the guest code sections
              (.g_text, .g_stxt) holding zeros only, so no byte of GP4's code is in the image.
  unresolved  unresolved externals of a link, read from its log or from a trial link of objects:
              zero L_/C_/E_/F_ entry symbols and (unless allowed) zero of anything else.

Only GP4.exe's section table is read (for the guest layout). Trial links write only under
build/lift/gates/ and delete what they made.
"""
from __future__ import annotations

import argparse
import bisect
import dataclasses
import json
import re
import shutil
import subprocess
import sys
import uuid
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass, field
from functools import lru_cache
from pathlib import Path

from ..msvc import ToolchainError, _run, msvc_env
from ..paths import REPO, build_dir, find_exe

GUEST_LO, GUEST_HI = 0x400000, 0xB52000      # GP4's image; the port's own sections start at GUEST_HI
PAGE = 0x1000
HELPER_MODULES = ("x87_ops", "simd_ops", "x87_hw")   # the generated helper module (sections 4/5)
SOURCE_SUFFIXES = (".c", ".h", ".cpp", ".hpp", ".cc", ".cxx", ".inl")
OBJECT_SUFFIXES = (".obj",)
IMAGE_SUFFIXES = (".exe",)

# Flags lifted TUs are compiled with (section 13: /TC, /arch:IA32, /O2; no /GL, whose objects
# dumpbin cannot disassemble). The test suite builds its probes with these.
LIFT_CFLAGS = ["/nologo", "/c", "/TC", "/O2", "/arch:IA32", "/GS-", "/Zl", "/W3"]
# Trial link for counting unresolved externals: a DLL with no entry, no CRT and nothing
# discarded (/OPT:NOREF), so every external of every object must resolve.
TRIAL_LINK_FLAGS = ["/nologo", "/DLL", "/NOENTRY", "/NODEFAULTLIB", "/MACHINE:X86", "/OPT:NOREF",
                    "/OPT:NOICF", "/SAFESEH:NO", "/INCREMENTAL:NO"]

# PE characteristics
FILE_RELOCS_STRIPPED = 0x0001
DLL_DYNAMIC_BASE = 0x0040
SCN_MEM_EXECUTE = 0x20000000


# --------------------------------------------------------------------------- results
@dataclass
class Hit:
    """One gate violation (or, for headers, one failed assertion)."""
    gate: str
    file: str
    kind: str
    text: str
    line: int = 0            # nofloat: 1-based source line
    symbol: str = ""         # fpu: enclosing function; nofloat: the token; unresolved: the symbol
    offset: int = -1         # fpu: offset of the instruction in its section


@dataclass
class GateResult:
    gate: str                # "nofloat" | "fpu" | "headers" | "unresolved"
    ok: bool
    summary: str = ""
    checked: int = 0         # files / objects / sections / symbols looked at
    hits: list[Hit] = field(default_factory=list)
    notes: list[str] = field(default_factory=list)
    stats: dict = field(default_factory=dict)

    def to_dict(self) -> dict:
        return dataclasses.asdict(self)


def gates_ok(results: list[GateResult]) -> bool:
    return all(r.ok for r in results)


def is_helper(path: str | Path, helpers=HELPER_MODULES) -> bool:
    """Whether a file belongs to the helper module: its name up to the first dot (msvc.py caches
    objects as <stem>.<key>.obj) is one of `helpers`."""
    return Path(path).name.split(".")[0].lower() in {h.lower() for h in helpers}


def _page(n: int) -> int:
    return (n + PAGE - 1) & ~(PAGE - 1)


# --------------------------------------------------------------------------- guest layout
@dataclass(frozen=True)
class GuestSection:
    name: str     # port section name
    va: int       # GP4.exe's original virtual address
    size: int     # page-rounded original extent
    zero: bool    # GP4 code (or out-of-scope stubs): the port carries none of its bytes

# GP4.exe's section map as guest sections (the names gdata.py and reserve_probe.py use).
# guest_layout() derives the same table from the exe; the test suite pins the two together.
GUEST_LAYOUT = (
    GuestSection(".g_text", 0x401000, 0x1EF000, True),    # .text
    GuestSection(".g_rdat", 0x5F0000, 0x011000, False),   # .rdata, IAT at 0x5f0000
    GuestSection(".g_data", 0x601000, 0x548000, False),   # .data
    GuestSection(".g_dat1", 0xB49000, 0x001000, False),   # .data1
    GuestSection(".g_rsrc", 0xB4A000, 0x001000, False),   # .rsrc
    GuestSection(".g_stxt", 0xB4B000, 0x007000, True),    # stxt774 + stxt371 (out of scope, rule 2)
)
GUEST_NAMES = {".text": ".g_text", ".rdata": ".g_rdat", ".data": ".g_data", ".data1": ".g_dat1",
               ".rsrc": ".g_rsrc"}
STXT = ".g_stxt"


@lru_cache(maxsize=None)
def _layout_from_exe(exe: str) -> tuple[GuestSection, ...]:
    import pefile
    from ..binary import STANDARD_SECTIONS
    pe = pefile.PE(exe, fast_load=True)
    try:
        base = pe.OPTIONAL_HEADER.ImageBase
        out: list[GuestSection] = []
        for s in sorted(pe.sections, key=lambda s: s.VirtualAddress):
            name = s.Name.rstrip(b"\0").decode("latin1")
            va, size = base + s.VirtualAddress, _page(s.Misc_VirtualSize or s.SizeOfRawData)
            code = bool(s.Characteristics & (0x20 | SCN_MEM_EXECUTE))
            if name in GUEST_NAMES:
                out.append(GuestSection(GUEST_NAMES[name], va, size, code))
            elif name not in STANDARD_SECTIONS:      # wrapper stubs: one zero range, never read
                if out and out[-1].name == STXT and out[-1].va + out[-1].size == va:
                    prev = out.pop()
                    out.append(GuestSection(STXT, prev.va, prev.size + size, True))
                else:
                    out.append(GuestSection(STXT, va, size, True))
            else:
                raise ValueError(f"{exe}: section {name} has no guest section")
        return tuple(out)
    finally:
        pe.close()


def _gp4_exe(exe: str | Path | None) -> Path | None:
    if exe is None:
        try:
            exe = find_exe()
        except SystemExit:
            return None
    return Path(exe).resolve() if Path(exe).exists() else None


def guest_layout(exe: str | Path | None = None) -> tuple[GuestSection, ...]:
    """The guest sections a port image must carry, from GP4.exe's section table (headers only).
    Without an exe (none given, none found) it is the built-in GUEST_LAYOUT."""
    found = _gp4_exe(exe)
    return _layout_from_exe(str(found)) if found else GUEST_LAYOUT


# --------------------------------------------------------------------------- gate 1: no-float grep
# Comments and string/char literals, earliest match first, so "//" inside a string and quotes
# inside a comment are handled the way the compiler lexes them.
_LEX = re.compile(r'//(?:\\\n|[^\n])*|/\*.*?(?:\*/|\Z)|"(?:\\.|[^"\\\n])*"?|\'(?:\\.|[^\'\\\n])*\'?', re.S)
_NOT_NL = re.compile(r"[^\n]")

_FLOAT_TYPE = re.compile(r"\b(long\s+double|float|double)\b")
_FLOAT_LIT = re.compile(r"""(?<![\w.])(?:
      0[xX](?:[0-9a-fA-F]*\.[0-9a-fA-F]*|[0-9a-fA-F]+)[pP][+-]?\d+    # hex float (needs p)
    | (?:\d+\.\d*|\.\d+)(?:[eE][+-]?\d+)?                               # 1.  1.5  .5  1.5e3
    | \d+[eE][+-]?\d+                                                   # 1e3
    )[fFlL]?""", re.X)
_VOLATILE = re.compile(r"\bvolatile\b")
_INT64 = re.compile(r"\b(?:u?int64_t|u?int_(?:least|fast)64_t|__int64|long\s+long|U?INT64|U?LONG64|"
                    r"U?LONGLONG|DWORD64|DWORDLONG|QWORD|[usi]64)\b")
_DECL_END = re.compile(r"[;{}()=,]")
_SIMD_TYPE = re.compile(r"\b__m(?:64|128[di]?|256[di]?|512[di]?)\b")
_SIMD_INTRIN = re.compile(r"\b_mm(?:256|512)?_\w+|\b_m_\w+")
_FPU_CALL = re.compile(r"\b(?:_control87|__control87_2|_controlfp(?:_s)?|_clearfp|_statusfp2?|_fpreset|"
                       r"_set_controlfp|fesetround|fegetround|fesetenv|fegetenv|feholdexcept|"
                       r"feupdateenv|feclearexcept|feraiseexcept|fetestexcept)\b")
_INCLUDE = re.compile(r"^[ \t]*#[ \t]*include[ \t]*([<\"])", re.M)
BANNED_HEADERS = {"math.h", "cmath", "float.h", "cfloat", "fenv.h", "cfenv", "tgmath.h", "complex.h",
                  "complex", "mmintrin.h", "xmmintrin.h", "emmintrin.h", "pmmintrin.h", "tmmintrin.h",
                  "smmintrin.h", "nmmintrin.h", "wmmintrin.h", "immintrin.h", "ammintrin.h",
                  "mm3dnow.h", "zmmintrin.h"}


def strip_c(text: str) -> str:
    """`text` with every comment and string/char literal blanked to spaces. Lengths and newlines
    are kept, so an offset into the result is an offset (and line) of the original."""
    return _LEX.sub(lambda m: _NOT_NL.sub(" ", m.group()), text)


def scan_source(text: str, file: str = "<text>") -> list[Hit]:
    """The no-float violations in one C/C++ source text."""
    code = strip_c(text)
    starts: list[int] = []

    def line_of(pos: int) -> int:
        if not starts:
            starts.extend(m.end() for m in re.finditer("\n", text))
        return bisect.bisect_right(starts, pos) + 1

    def hit(pos: int, kind: str, token: str) -> Hit:
        ln = line_of(pos)
        lo = starts[ln - 2] if ln >= 2 else 0
        hi = text.find("\n", pos)
        return Hit("nofloat", file, kind, text[lo:hi if hi >= 0 else len(text)].strip()[:200], line=ln,
                   symbol=" ".join(token.split()))

    hits = [hit(m.start(), "float-type", m.group()) for m in _FLOAT_TYPE.finditer(code)]
    hits += [hit(m.start(), "float-literal", m.group()) for m in _FLOAT_LIT.finditer(code)]
    for m in _VOLATILE.finditer(code):
        # the declaration or cast around this volatile: up to the nearest ; { } ( ) = , each side
        left = code[max(0, m.start() - 400):m.start()]
        cut = [d.end() for d in _DECL_END.finditer(left)]
        left = left[cut[-1]:] if cut else left
        right = code[m.end():m.end() + 400]
        d = _DECL_END.search(right)
        right = right[:d.start()] if d else right
        t = _INT64.search(left + " " + right)
        if t:
            hits.append(hit(m.start(), "volatile-int64", f"volatile {t.group()}"))
    hits += [hit(m.start(), "simd-type", m.group()) for m in _SIMD_TYPE.finditer(code)]
    hits += [hit(m.start(), "simd-intrinsic", m.group()) for m in _SIMD_INTRIN.finditer(code)]
    hits += [hit(m.start(), "fpu-call", m.group()) for m in _FPU_CALL.finditer(code)]
    for m in _INCLUDE.finditer(text):
        # on the original text (a quoted name is blanked in `code`), skipping commented-out ones
        if "#" not in code[m.start():m.end()]:
            continue
        close = ">" if m.group(1) == "<" else '"'
        end = text.find(close, m.end())
        name = text[m.end():end if end >= 0 else m.end()].strip()
        if Path(name.replace("\\", "/")).name.lower() in BANNED_HEADERS:
            hits.append(hit(m.start(), "fpu-header", name))
    hits.sort(key=lambda h: (h.line, h.kind))
    return hits


def nofloat_gate(sources, helpers=HELPER_MODULES) -> GateResult:
    """Gate 1: the float grep over lifted/runtime C sources (the helper module is exempt)."""
    res = GateResult("nofloat", ok=True)
    skipped = []
    for p in map(Path, sources):
        if is_helper(p, helpers):
            skipped.append(p.name)
            continue
        res.checked += 1
        res.hits += scan_source(p.read_text(encoding="utf-8", errors="replace"), str(p))
    res.ok = not res.hits
    if skipped:
        res.notes.append(f"helper module exempt: {', '.join(skipped)}")
    kinds = _count(h.kind for h in res.hits)
    res.stats = {"files": res.checked, "helpers": len(skipped), "hits": len(res.hits), "kinds": kinds}
    res.summary = (f"{res.checked} files" + (f", {len(skipped)} helper exempt" if skipped else "") +
                   (f"; {len(res.hits)} hits {kinds}" if res.hits else ""))
    return res


# --------------------------------------------------------------------------- gate 2: dumpbin /disasm
_PREFIXES = frozenset((0x26, 0x2E, 0x36, 0x3E, 0x64, 0x65, 0x66, 0x67, 0xF0, 0xF2, 0xF3))
# Second bytes of 0F xx that are MMX/SSE/3DNow (or touch their state): 0D/0E/0F 3DNow
# prefetch/femms/3DNow, 10-17 SSE moves, 18 prefetch, 28-2F SSE, 50-7F MMX/SSE (77 emms),
# AE fxsave/fxrstor/ldmxcsr/stmxcsr/fences, C2-C6 SSE (C3 movnti), D0-FF MMX/SSE.
# The rest of the 0F map (cmovcc, jcc, setcc, movzx, bt*, shld, imul, cmpxchg, bswap, cpuid,
# rdtsc, multi-byte nop 0F 1F, ...) is integer.
_SIMD_0F = frozenset([0x0D, 0x0E, 0x0F, *range(0x10, 0x19), *range(0x28, 0x30), *range(0x50, 0x80),
                      0xAE, *range(0xC2, 0xC7), *range(0xD0, 0x100)])
_SIMD_MNEMONICS = frozenset(("emms", "femms", "ldmxcsr", "stmxcsr", "fxsave", "fxrstor", "xsave",
                             "xrstor", "xsaveopt", "lfence", "sfence", "mfence", "clflush", "movnti",
                             "prefetchnta", "prefetcht0", "prefetcht1", "prefetcht2", "prefetch",
                             "prefetchw", "maskmovq", "vzeroupper", "vzeroall"))
_SIMD_REG = re.compile(r"(?<![\w@$?])(?:[xyz]mm\d{1,2}|mm[0-7])(?![\w@$])")


def classify(code: bytes, mnemonic: str = "", operands: str = "") -> str | None:
    """'x87', 'simd' or None for one instruction: from its bytes (opcode after legacy prefixes),
    with dumpbin's mnemonic and operands as a second opinion."""
    i = 0
    while i < len(code) and code[i] in _PREFIXES:
        i += 1
    if i < len(code):
        op = code[i]
        if 0xD8 <= op <= 0xDF or op == 0x9B:          # x87 escape; FWAIT also acts on the FPU
            return "x87"
        if op in (0xC4, 0xC5, 0x62) and i + 1 < len(code) and code[i + 1] >= 0xC0:
            return "simd"                               # VEX / EVEX (LES/LDS/BOUND take memory only)
        if op == 0x0F and i + 1 < len(code):
            op2 = code[i + 1]
            if op2 in _SIMD_0F or op2 == 0x3A:
                return "simd"
            if op2 == 0x38 and i + 2 < len(code) and code[i + 2] < 0xF0:
                return "simd"                           # 0F 38 F0.. are movbe/crc32 (integer)
    m = mnemonic.lower()
    if m.startswith("f") or m == "wait":                # every x87 mnemonic starts with f
        return "x87"
    if m in _SIMD_MNEMONICS or _SIMD_REG.search(operands):
        return "simd"
    return None


_INSN = re.compile(r"^\s+([0-9A-F]{8}): (?:((?:[0-9A-F]{2} )*[0-9A-F]{2}))?(?:\s+(\S+)(?:\s+(.*?))?)?\s*$")
_CONT = re.compile(r"^\s+((?:[0-9A-F]{2} )*[0-9A-F]{2})\s*$")
# Whole-listing patterns. A generated TU's listing runs to hundreds of thousands of lines, so a
# listing is scanned by regexes that start with a literal (re's fast path; a MULTILINE "^"
# pattern costs a match attempt at every character) and only candidate lines are parsed.
# Every pattern assumes the text starts with "\n".
_LABEL_LINE = re.compile(r"\n(\S[^\n]*?):[ \t]*(?=\n|$)")
_INSN_LINE = re.compile(r"\n[ \t]+[0-9A-F]{8}: ")
_BYTES_LINE = re.compile(r"\n[ \t]+(?:[0-9A-F]{8}: )?((?:[0-9A-F]{2} )*[0-9A-F]{2})(?=[ \t\n]|$)")
# A label used as an indexed memory operand: "$LN22[eax*4]" or "[$LN22+eax*4]". MSVC names its
# jump and index tables $LN<n>, so only $-labels are looked for.
_TABLE_REF = re.compile(r"\$[^\s,\[\]()+*]*\[|\[\$[^\s,\[\]()+*]*\+")
# Instruction lines whose first opcode byte (after up to five legacy prefixes on the line) is
# D8-DF, 9B, 0F, C4, C5 or 62, or whose six bytes are all prefixes. Together with the lines that
# name an MMX/XMM register (found by a plain "mm" search) these are every line classify() can
# call FPU/SIMD from its bytes; the rest of the listing is integer and is never parsed.
_PFX = r"(?:26|2E|36|3E|64|65|66|67|F0|F2|F3)"
_CAND = re.compile(r": (?:" + _PFX + r" )*(?:D[89A-F]|9B|0F|C4|C5|62)(?![0-9A-F])|: (?:" + _PFX + r" ){5}"
                   + _PFX + r"(?![0-9A-F])")
_INSN_OFF = re.compile(r"\n[ \t]+([0-9A-F]{8}): ")
# A branch whose target has no symbol: dumpbin prints the section offset ("ja 00000030").
_NUM_BRANCH = re.compile(r" (?:j[a-z]{1,4}|call|loop[a-z]{0,2})[ \t]+([0-9A-F]{8})(?=\n|$)")


@dataclass
class ObjScan:
    """What one object's ``dumpbin /disasm`` listing holds."""
    file_type: str = ""
    instructions: int = 0                       # decoded code instructions (tables excluded)
    tables: int = 0                             # data labels skipped (jump/index tables)
    table_bytes: int = 0
    hits: list[tuple[int, str, str, str]] = field(default_factory=list)   # (offset, symbol, kind, line)


def scan_disasm(listing: str | list[str], skip_tables: bool = True) -> ObjScan:
    """Classify the instructions of one object's ``dumpbin /disasm`` listing (the text after its
    "Dump of file" line). A label that an instruction uses as an indexed memory operand starts
    data that runs to the next label; with `skip_tables` such data is not classified."""
    text = "\n" + (listing if isinstance(listing, str) else "\n".join(listing))
    cut = text.find("\n  Summary\n")
    text = text[:cut + 1] if cut >= 0 else text
    out = ObjScan()
    ft = text.find("\nFile Type:")
    if ft >= 0:
        eol = text.find("\n", ft + 1)
        out.file_type = text[ft + len("\nFile Type:"):eol if eol >= 0 else len(text)].strip()
    labels = [(m.start(), m.group(1).split()[0]) for m in _LABEL_LINE.finditer(text)]
    starts = [p for p, _n in labels]
    # $LN labels are local to a function: key everything by (function, label). A function is
    # the span from one non-$ label (its symbol) to the next.
    fn, cur = [], -1
    for k, (_p, n) in enumerate(labels):
        if not n.startswith("$"):
            cur = k
        fn.append(cur)

    def fn_at(pos: int) -> int:
        k = bisect.bisect_right(starts, pos) - 1
        return fn[k] if k >= 0 else -1

    refs = ({(fn_at(m.start()), m.group().strip("[+")) for m in _TABLE_REF.finditer(text)}
            if skip_tables else set())
    is_data = [(fn[k], n) in refs for k, (_p, n) in enumerate(labels)]
    regions = [(is_data[k], labels[fn[k]][1] if fn[k] >= 0 else "") for k in range(len(labels))]
    out.tables = sum(is_data)
    in_tables = 0
    for k, (p, _n) in enumerate(labels):
        if is_data[k]:
            seg = text[p:starts[k + 1] if k + 1 < len(starts) else len(text)]
            in_tables += len(_INSN_LINE.findall(seg))
            out.table_bytes += sum((len(b) + 1) // 3 for b in _BYTES_LINE.findall(seg))
    out.instructions = len(_INSN_LINE.findall(text)) - in_tables
    cand = {text.rfind("\n", 0, m.start()) + 1 for m in _CAND.finditer(text)}
    at = text.find("mm")                          # lines that may name an MMX/XMM register
    while at >= 0:
        cand.add(text.rfind("\n", 0, at) + 1)
        eol = text.find("\n", at)
        at = text.find("mm", eol) if eol >= 0 else -1
    for pos in sorted(cand):
        k = bisect.bisect_right(starts, pos) - 1
        in_table, symbol = regions[k] if k >= 0 else (False, "")
        if in_table:
            continue
        end = text.find("\n", pos)
        end = len(text) if end < 0 else end
        line = text[pos:end]
        im = _INSN.match(line)
        if not im:
            continue
        code = bytes.fromhex(im.group(2) or "")
        while end < len(text):                    # long encodings continue on byte-only lines
            nxt = text.find("\n", end + 1)
            nxt = len(text) if nxt < 0 else nxt
            cm = _CONT.match(text[end + 1:nxt])
            if not cm:
                break
            code += bytes.fromhex(cm.group(1))
            end = nxt
        kind = classify(code, im.group(3) or "", im.group(4) or "")
        if kind:
            out.hits.append((int(im.group(1), 16), symbol, kind, line.strip()))
    if out.tables:
        out.hits += _table_overlaps(text, labels, starts, fn, regions)
    return out


def _table_overlaps(text: str, labels, starts, fn, regions) -> list[tuple[int, str, str, str]]:
    """Skipping a table is sound only if its bytes are data. MSVC puts tables after the
    function's code; were code without a label placed after one, a branch of the same function
    would land in the skipped span. Any such branch is reported ("table-overlap")."""
    spans = []                                     # (function, first offset, end offset or None, label)
    for k, (p, n) in enumerate(labels):
        if not regions[k][0]:
            continue
        m = _INSN_OFF.search(text, p, starts[k + 1] if k + 1 < len(starts) else len(text))
        if not m:
            continue
        hi = None
        if k + 1 < len(labels) and fn[k + 1] == fn[k]:
            nxt = _INSN_OFF.search(text, starts[k + 1])
            hi = int(nxt.group(1), 16) if nxt else None
        spans.append((fn[k], int(m.group(1), 16), hi, n))
    out = []
    for m in _NUM_BRANCH.finditer(text):
        k = bisect.bisect_right(starts, m.start()) - 1
        if k < 0 or regions[k][0]:
            continue                               # outside any function, or decoded from table bytes
        t = int(m.group(1), 16)
        for f, lo, hi, n in spans:
            if f == fn[k] and lo <= t and (hi is None or t < hi):
                line = text[text.rfind("\n", 0, m.start()) + 1:m.end()].strip()
                out.append((t, regions[k][1], "table-overlap",
                            f"{line}  (lands in {n}: code there would be skipped as data)"))
    return out


def _stream_dumpbin(batch: list[str], env: dict, skip_tables: bool) -> tuple[dict[str, ObjScan], int, str]:
    """Run ``dumpbin /disasm`` over a batch, scanning each object's listing as it completes
    (listings of generated TUs are large; only one is held at a time)."""
    exe = shutil.which("dumpbin", path=env.get("PATH") or env.get("Path") or "")
    if not exe:
        raise ToolchainError("dumpbin not found on the vcvars32 PATH")
    p = subprocess.Popen([exe, "/nologo", "/disasm", *batch], env=env, stdout=subprocess.PIPE,
                         stderr=subprocess.STDOUT, text=True, errors="replace", bufsize=1 << 20)
    scans: dict[str, ObjScan] = {}
    cur, buf, other = None, [], []
    for ln in p.stdout:
        ln = ln.rstrip("\r\n")
        if ln.startswith("Dump of file "):
            if cur is not None:
                scans[cur] = scan_disasm(buf, skip_tables)
            cur, buf = ln[len("Dump of file "):].strip(), []
        elif cur is not None:
            buf.append(ln)
        elif ln.strip():
            other.append(ln)
    if cur is not None:
        scans[cur] = scan_disasm(buf, skip_tables)
    rc = p.wait()
    if rc:
        other += buf[-5:]       # dumpbin stops at a file it cannot read; its error ends the listing
    return scans, rc, "\n".join(other)[-2000:]


def _batches(paths: list[str], max_files: int = 16, max_chars: int = 24000):
    batch, size = [], 0
    for p in paths:
        if batch and (len(batch) >= max_files or size + len(p) + 3 > max_chars):
            yield batch
            batch, size = [], 0
        batch.append(p)
        size += len(p) + 3
    if batch:
        yield batch


def fpu_gate(objects, helpers=HELPER_MODULES, env: dict | None = None, skip_tables: bool = True,
             jobs: int = 4) -> GateResult:
    """Gate 2: no x87/MMX/SSE opcode in any object outside the helper module."""
    objs = [str(Path(o)) for o in objects]
    for o in objs:
        if not o.lower().endswith(OBJECT_SUFFIXES):
            raise ValueError(f"fpu gate takes COFF objects, not {o}")
    res = GateResult("fpu", ok=True)
    if not objs:
        res.summary = "no objects"
        return res
    env = env or msvc_env()
    batches = list(_batches(objs))
    with ThreadPoolExecutor(max_workers=max(1, min(jobs, len(batches)))) as pool:
        done = list(pool.map(lambda b: (b, *_stream_dumpbin(b, env, skip_tables)), batches))
    st = {"objects": 0, "helpers": 0, "instructions": 0, "tables": 0, "table_bytes": 0,
          "helper_fp_ops": 0}
    for batch, scans, rc, log in done:
        norm = {str(Path(k).resolve()).lower(): v for k, v in scans.items()}
        for o in batch:
            sc = scans.get(o) or norm.get(str(Path(o).resolve()).lower())
            if sc is None:
                res.hits.append(Hit("fpu", o, "dumpbin-error", f"no listing (dumpbin rc={rc}) {log}".strip()))
                continue
            if sc.file_type != "COFF OBJECT":
                res.hits.append(Hit("fpu", o, "unreadable",
                                    f"dumpbin cannot disassemble a '{sc.file_type or '?'}' (an /GL object?): "
                                    "it cannot be shown FPU-free"))
                continue
            if is_helper(o, helpers):
                st["helpers"] += 1
                st["helper_fp_ops"] += len(sc.hits)
                continue
            st["objects"] += 1
            st["instructions"] += sc.instructions
            st["tables"] += sc.tables
            st["table_bytes"] += sc.table_bytes
            res.hits += [Hit("fpu", o, kind, text, symbol=sym, offset=off) for off, sym, kind, text in sc.hits]
    res.checked = st["objects"]
    res.ok = not res.hits
    res.stats = {**st, "kinds": _count(h.kind for h in res.hits)}
    res.summary = (f"{st['objects']} objects, {st['instructions']} instructions, "
                   f"{st['tables']} tables ({st['table_bytes']} bytes skipped)" +
                   (f", {st['helpers']} helper ({st['helper_fp_ops']} FPU/SIMD ops allowed)" if st["helpers"] else "") +
                   (f"; {len(res.hits)} hits {res.stats['kinds']}" if res.hits else ""))
    return res


# --------------------------------------------------------------------------- gate 3: dumpbin /headers
def parse_headers(text: str) -> dict:
    """Image base, characteristics and the section table of ``dumpbin /headers``, as integers.
    Section VAs are absolute (dumpbin's "(00B52000 to ...)")."""
    out: dict = {"sections": []}
    sec = None
    for line in text.splitlines():
        s = line.strip()
        if s.startswith("SECTION HEADER #"):
            sec = {}
            out["sections"].append(sec)
            continue
        val, _, what = s.partition(" ")
        what = what.strip()
        if not re.fullmatch(r"[0-9A-Fa-f]+", val) and not (sec is not None and what == "name"):
            continue
        if sec is None:
            if what.startswith("image base"):
                out["image_base"] = int(val, 16)
            elif what == "characteristics" and "file_characteristics" not in out:
                out["file_characteristics"] = int(val, 16)
            elif what == "DLL characteristics":
                out["dll_characteristics"] = int(val, 16)
            elif what == "size of image":
                out["size_of_image"] = int(val, 16)
            elif what.startswith("entry point"):
                m = re.search(r"\(([0-9A-Fa-f]+)\)", what)
                out["entry_point"] = int(m.group(1), 16) if m else int(val, 16)
        elif what == "name" and "name" not in sec:
            sec["name"] = val
        elif what == "virtual size":
            sec["vsize"] = int(val, 16)
        elif what.startswith("virtual address"):
            m = re.search(r"\(([0-9A-Fa-f]+) to", what)
            sec["va"] = int(m.group(1), 16) if m else out.get("image_base", 0) + int(val, 16)
        elif what == "size of raw data":
            sec["raw_size"] = int(val, 16)
        elif what.startswith("file pointer to raw data"):
            sec["raw_ptr"] = int(val, 16)
        elif what == "flags":
            sec["flags"] = int(val, 16)
    return out


def check_headers(info: dict, layout=GUEST_LAYOUT, image: bytes | None = None,
                  file: str = "<image>") -> GateResult:
    """Gate 3 on parsed headers. `image` (the exe's file bytes) enables the zero-bytes check of
    the guest code sections."""
    res = GateResult("headers", ok=True)

    def fail(kind: str, text: str, symbol: str = ""):
        res.hits.append(Hit("headers", file, kind, text, symbol=symbol))

    base = info.get("image_base")
    if base != GUEST_LO:
        fail("base", f"image base {base:#x} != {GUEST_LO:#x}" if base is not None else "no image base")
    if not info.get("file_characteristics", 0) & FILE_RELOCS_STRIPPED:
        fail("relocatable", "relocations not stripped: the image can be moved off 0x400000 (link /FIXED)")
    if info.get("dll_characteristics", 0) & DLL_DYNAMIC_BASE:
        fail("aslr", f"DLL characteristics {info['dll_characteristics']:#x} include DYNAMICBASE")
    secs = info.get("sections", [])
    by = {s.get("name"): s for s in secs}
    guest = {g.name for g in layout}
    text = by.get(".text")
    if text is None:
        fail("text", "no .text section")
    elif text.get("va", 0) < GUEST_HI:
        fail("text", f".text at {text.get('va', 0):#x}, below {GUEST_HI:#x}", ".text")
    for s in secs:
        if s.get("name") in guest or s is text:
            continue
        if s.get("va", 0) < GUEST_HI and s.get("va", 0) + s.get("vsize", 0) > GUEST_LO:
            fail("port-in-guest-range", f"port section {s.get('name')} at {s.get('va', 0):#x} is inside "
                 f"{GUEST_LO:#x}-{GUEST_HI:#x}", s.get("name", ""))
    zero_bytes = 0
    for g in layout:
        s = by.get(g.name)
        if s is None:
            fail("guest-missing", f"no {g.name} (want {g.va:#x}+{g.size:#x})", g.name)
            continue
        if s.get("va") != g.va:
            fail("guest-va", f"{g.name} at {s.get('va', 0):#x}, GP4's is {g.va:#x}", g.name)
        if _page(s.get("vsize", 0)) < g.size:
            fail("guest-size", f"{g.name} spans {s.get('vsize', 0):#x} < GP4's {g.size:#x}", g.name)
        if s.get("flags", 0) & SCN_MEM_EXECUTE:
            fail("guest-exec", f"{g.name} is executable (flags {s.get('flags', 0):#x})", g.name)
        if g.zero and image is not None and s.get("raw_size"):
            chunk = image[s.get("raw_ptr", 0):s.get("raw_ptr", 0) + s["raw_size"]]
            nz = len(chunk) - chunk.count(0)
            zero_bytes += len(chunk)
            if nz:
                first = next(i for i, b in enumerate(chunk) if b)
                fail("guest-bytes", f"{g.name} holds {nz} non-zero bytes (first at {g.va + first:#x}): "
                     "GP4 code must never be in the port", g.name)
    res.checked = len(secs)
    res.ok = not res.hits
    res.stats = {"image_base": base, "text_va": text.get("va") if text else None,
                 "sections": len(secs), "guest_sections": sum(1 for g in layout if g.name in by),
                 "zero_checked_bytes": zero_bytes if image is not None else None}
    tv = f"{text['va']:#x}" if text and "va" in text else "-"
    res.summary = (f"{Path(file).name}: base {base:#x}, .text {tv}, "
                   f"{res.stats['guest_sections']}/{len(layout)} guest sections" if base is not None else
                   f"{Path(file).name}: unparsed headers")
    if res.hits:
        res.summary += f"; {len(res.hits)} failed {_count(h.kind for h in res.hits)}"
    return res


def headers_gate(exe: str | Path, layout=None, env: dict | None = None) -> GateResult:
    """Gate 3: ``dumpbin /headers`` of a linked port exe against the guest layout (by default
    the one in GP4.exe's own section table)."""
    exe = Path(exe)
    env = env or msvc_env()
    rc, out = _run(["dumpbin", "/nologo", "/headers", str(exe)], env, REPO)
    if rc != 0:
        return GateResult("headers", False, f"{exe.name}: dumpbin failed",
                          hits=[Hit("headers", str(exe), "dumpbin-error", out[-2000:])])
    if layout is not None:
        lay, source = tuple(layout), "given"
    else:
        gp4 = _gp4_exe(None)
        lay, source = ((_layout_from_exe(str(gp4)), f"{gp4.name} section table") if gp4 else
                       (GUEST_LAYOUT, "built-in table (GP4.exe not found)"))
    res = check_headers(parse_headers(out), lay, exe.read_bytes(), str(exe))
    res.notes.append(f"guest layout: {source}")
    return res


# --------------------------------------------------------------------------- gate 4: unresolved
_UNRES = re.compile(r"^(?P<obj>.*?)\s*:\s*(?:fatal\s+)?(?:error|warning)\s+LNK(?:2019|2001):\s+unresolved "
                    r"external symbol\s+(?P<sym>.+?)(?:\s+referenced in function\s+(?P<fn>.+?))?\s*$")
_LNK1120 = re.compile(r"LNK1120:\s+(\d+)\s+unresolved externals")
_LNKERR = re.compile(r"\b(?:fatal\s+)?error\s+LNK(\d{4})\b")
_ENTRY = re.compile(r"^[LCEF]_[0-9A-Fa-f]{8}$")


def symbol_name(decorated: str) -> str:
    """The C name of a linker symbol: ``@L_00411922@8`` -> ``L_00411922``, ``_E_00411922`` ->
    ``E_00411922``, ``__imp__GetTickCount@0`` -> ``GetTickCount``; a C++ symbol keeps its
    mangled name."""
    s = decorated.strip()
    m = re.match(r'^".*"\s+\((\S+)\)$', s)
    if m:
        return m.group(1)
    if s.startswith("__imp_"):
        s = s[6:]
    if s[:1] in ("_", "@"):
        s = s[1:]
    return re.sub(r"@\d+$", "", s)


@dataclass
class Unresolved:
    """The unresolved externals a link reported, by C name -> the objects that referenced them."""
    entries: dict[str, list[str]] = field(default_factory=dict)    # L_/C_/E_/F_<addr>
    other: dict[str, list[str]] = field(default_factory=dict)
    decorated: dict[str, str] = field(default_factory=dict)        # C name -> as the linker printed it
    reported: int | None = None                                    # LNK1120's count, when present
    errors: list[str] = field(default_factory=list)                # other LNK errors

    @property
    def total(self) -> int:
        return len(self.entries) + len(self.other)


def parse_unresolved(log: str) -> Unresolved:
    """Count a link log's unresolved externals. The linker prints LNK2019 once per symbol (with
    the first referencing function) and LNK2001 for further objects; both are folded here."""
    u = Unresolved()
    for line in log.splitlines():
        m = _UNRES.match(line.strip())
        if m:
            name = symbol_name(m.group("sym"))
            bucket = u.entries if _ENTRY.match(name) else u.other
            objs = bucket.setdefault(name, [])
            obj = m.group("obj").strip()
            if obj and obj not in objs:
                objs.append(obj)
            u.decorated.setdefault(name, m.group("sym").strip())
            continue
        m = _LNK1120.search(line)
        if m:
            u.reported = int(m.group(1))
            continue
        m = _LNKERR.search(line)
        if m and m.group(1) not in ("2019", "2001", "1120"):
            u.errors.append(line.strip())
    return u


def unresolved_gate(log: str, allow_other: bool = False, file: str = "<link>") -> GateResult:
    """Gate 4 on a link log: no unresolved entry symbol; no other unresolved symbol unless
    `allow_other` (a trial link of lifted TUs without the runtime or the CRT)."""
    u = parse_unresolved(log)
    res = GateResult("unresolved", ok=True)
    res.hits += [Hit("unresolved", file, "entry", f"unresolved {u.decorated[n]} ({', '.join(o)})", symbol=n)
                 for n, o in sorted(u.entries.items())]
    if not allow_other:
        res.hits += [Hit("unresolved", file, "other", f"unresolved {u.decorated[n]} ({', '.join(o)})", symbol=n)
                     for n, o in sorted(u.other.items())]
    elif u.other:
        res.notes.append(f"allowed {len(u.other)} non-entry unresolved: {', '.join(sorted(u.other)[:20])}"
                         + (" ..." if len(u.other) > 20 else ""))
    res.hits += [Hit("unresolved", file, "link-error", e) for e in u.errors]
    if u.reported is not None and u.reported != u.total:
        res.hits.append(Hit("unresolved", file, "parse", f"link reported {u.reported} unresolved externals, "
                            f"{u.total} parsed"))
    res.checked = u.total
    res.ok = not res.hits
    res.stats = {"entries": len(u.entries), "other": len(u.other), "reported": u.reported,
                 "link_errors": len(u.errors)}
    res.summary = (f"{len(u.entries)} entry, {len(u.other)} other unresolved" +
                   (" (other allowed)" if allow_other and u.other else "") +
                   (f", link reported {u.reported}" if u.reported is not None else "") +
                   (f", {len(u.errors)} other link errors" if u.errors else ""))
    return res


def link_unresolved(objects, flags: list[str] | None = None, allow_other: bool = False,
                    env: dict | None = None) -> GateResult:
    """Gate 4 by a trial link of `objects` (TRIAL_LINK_FLAGS unless `flags`); the output goes to
    a fresh directory under build/lift/gates/ that is removed afterwards."""
    env = env or msvc_env()
    work = build_dir() / "lift" / "gates" / uuid.uuid4().hex
    work.mkdir(parents=True)
    try:
        rsp = work / "objects.rsp"
        rsp.write_text("\n".join(f'"{Path(o).resolve()}"' for o in objects) + "\n", encoding="utf-8")
        rc, out = _run(["link", *(flags or TRIAL_LINK_FLAGS), f"/OUT:{work / 'trial.dll'}", f"@{rsp}"], env, work)
    finally:
        shutil.rmtree(work, ignore_errors=True)
    res = unresolved_gate(out, allow_other=allow_other)
    res.stats["link_rc"] = rc
    if rc != 0 and res.ok and not (allow_other and res.stats["other"]):
        res.ok = False
        res.hits.append(Hit("unresolved", "<link>", "link-error", f"link failed ({rc}): {out[-1500:]}"))
    return res


# --------------------------------------------------------------------------- driver
def _count(kinds) -> dict:
    out: dict[str, int] = {}
    for k in kinds:
        out[k] = out.get(k, 0) + 1
    return out


def collect(paths) -> tuple[list[Path], list[Path], list[Path]]:
    """Split paths (directories recurse) into C sources, objects and images."""
    src, obj, img = [], [], []
    for p in map(Path, paths):
        files = sorted(f for f in p.rglob("*") if f.is_file()) if p.is_dir() else [p]
        for f in files:
            suf = f.suffix.lower()
            if suf in SOURCE_SUFFIXES:
                src.append(f)
            elif suf in OBJECT_SUFFIXES:
                obj.append(f)
            elif suf in IMAGE_SUFFIXES:
                img.append(f)
            elif not p.is_dir():
                raise ValueError(f"{f}: not a C source {SOURCE_SUFFIXES}, object or exe")
    return src, obj, img


def run_gates(paths, helpers=HELPER_MODULES, layout=None, link: bool = False, link_log: str | None = None,
              link_flags: list[str] | None = None, allow_other: bool = False, env: dict | None = None,
              jobs: int = 4) -> list[GateResult]:
    """Every gate that applies to `paths`: nofloat on sources, fpu on objects, headers on each exe,
    unresolved on `link_log` (text) and, with `link`, on a trial link of the objects."""
    src, obj, img = collect(paths)
    out = []
    if src:
        out.append(nofloat_gate(src, helpers))
    if obj or img or link:
        env = env or msvc_env()
    if obj:
        out.append(fpu_gate(obj, helpers, env, jobs=jobs))
    for exe in img:
        out.append(headers_gate(exe, layout, env))
    if link_log is not None:
        out.append(unresolved_gate(link_log, allow_other))
    if link and obj:
        out.append(link_unresolved(obj, link_flags, allow_other, env))
    return out


def _report(results: list[GateResult], max_hits: int) -> str:
    lines = []
    for r in results:
        lines.append(f"{r.gate:<11} {'PASS' if r.ok else 'FAIL'}  {r.summary}")
        for h in r.hits[:max_hits]:
            where = (f"{h.file}:{h.line}" if h.line else
                     f"{h.file} {h.symbol}+{h.offset:#x}" if h.offset >= 0 else h.file)
            lines.append(f"    {where}: {h.kind}: {h.text}")
        if len(r.hits) > max_hits:
            lines.append(f"    ... {len(r.hits) - max_hits} more")
        lines += [f"    note: {n}" for n in r.notes]
    lines.append(f"gates: {'PASS' if gates_ok(results) else 'FAIL'}")
    return "\n".join(lines)


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(prog="python -m gp4re.lift.build", description=__doc__.split("\n\n")[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    g = sub.add_parser("gates", help="run the build gates over sources, objects, exes or directories")
    g.add_argument("paths", nargs="*", type=Path)
    g.add_argument("--helper", action="append", default=None,
                   help=f"helper-module name stem, repeatable (default {', '.join(HELPER_MODULES)})")
    g.add_argument("--link", action="store_true", help="trial-link the objects and count unresolved externals")
    g.add_argument("--link-log", type=Path, default=None, help="count unresolved externals in this link log")
    g.add_argument("--allow-other-unresolved", action="store_true",
                   help="only L_/C_/E_/F_ entry symbols must resolve")
    g.add_argument("--guest-exe", type=Path, default=None,
                   help="GP4.exe whose section table is the guest layout (default: found install, else built-in)")
    g.add_argument("--jobs", type=int, default=4)
    g.add_argument("--max-hits", type=int, default=20)
    g.add_argument("--json", action="store_true", help="print the results as JSON")
    a = ap.parse_args(argv)
    if not a.paths and a.link_log is None:
        ap.error("gates: give sources, objects, exes, directories or --link-log")
    if a.guest_exe and not a.guest_exe.exists():
        ap.error(f"gates: --guest-exe {a.guest_exe} does not exist")
    try:
        results = run_gates(a.paths, tuple(a.helper) if a.helper else HELPER_MODULES,
                            guest_layout(a.guest_exe) if a.guest_exe else None, a.link,
                            a.link_log.read_text(errors="replace") if a.link_log else None,
                            allow_other=a.allow_other_unresolved, jobs=a.jobs)
    except (ValueError, ToolchainError) as e:
        print(f"gates: {e}", file=sys.stderr)
        return 2
    print(json.dumps([r.to_dict() for r in results], indent=1) if a.json else _report(results, a.max_hits))
    return 0 if gates_ok(results) else 1


if __name__ == "__main__":
    sys.exit(main())
