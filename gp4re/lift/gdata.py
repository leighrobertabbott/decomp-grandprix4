"""Guest data image (``python -m gp4re.lift.gdata [--out DIR] [--check [--runs N]]``).

docs/LIFT_DESIGN.md section 13 ("Address space") and build/research/reserve_probe.md, option (b):
the port exe is linked ``/BASE:0x400000 /FIXED`` with GP4's section map in front of its own
code, so the kernel maps 0x400000-0xb52000 as part of the image before anything else exists in
the process, and every guest data byte sits at its original address (identity map, I5).

link.exe always lays out code-class (IMAGE_SCN_CNT_CODE) output sections before every data
section, in order of first appearance, so the guest sections are written as a COFF object whose
sections all carry CNT_CODE (the loader ignores the CNT_* bits; page protection comes from the
MEM_* bits) and the object goes FIRST on the link line. The port's own .text then starts at
0xb52000. Outputs, all under build/lift/gen/ (git-ignored, regenerated from the sha-checked exe):

  gp4_guest_layout.obj   the sections below, plus one external symbol per section start
                         (_gp4g_text, _gp4g_rdat, ...) so start.c can check where they landed
  gp4_layout.h           the same map as C constants and an X-macro, with the CRC-32 of each
                         data section's expected bytes (start.c's self-test compares them)
  gp4_link.rsp           the layout and header link options (base, /FIXED, subsystem, stack,
                         heap, DLL characteristics) that reproduce GP4's PE header
  gp4_guest_layout.json  manifest: section table, hashes, the 246 IAT slots, link options

  section   VA        bytes                                   linked   at start-up
  .g_text   0x401000  zeros - never a byte of GP4's .text (I1) R        PAGE_NOACCESS
  .g_rdat   0x5f0000  GP4 .rdata, IAT slots unbound           RW       PAGE_READONLY after binding
  .g_data   0x601000  GP4 .data raw, then its zero tail       RW       (as linked)
  .g_dat1   0xb49000  GP4 .data1                              RW       (as linked)
  .g_rsrc   0xb4a000  GP4 .rsrc                               R        (as linked)
  .g_stxt   0xb4b000  zeros (stxt774/stxt371, out of scope)   R        PAGE_NOACCESS

The IAT (0x5f0000-0x5f0408) keeps GP4's file values: each slot holds what the loader would
bind, the RVA of its hint/name entry or an ordinal with bit 31 set (identical to the import
name table), so the binder (port/plat/iat.c) can fill the slots in place by name or ordinal,
from the manifest or straight from GP4's import directory at 0x5ff0f0, which is in .g_rdat too.

``--check`` (and tests/test_lift_gdata.py) builds port/rt/start.c into a stub exe with this
object, asserts the layout with ``dumpbin /headers`` (reserve_probe.py's parse_headers), runs it
repeatedly, and checks the self-test's read-back and fault report against GP4.exe's bytes.
"""
from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import time
import zlib
from dataclasses import dataclass, field
from pathlib import Path

from ..binary import Binary
from ..paths import REPO, build_dir, find_exe

VERSION = 1

PAGE = 0x1000
OBJ_NAME = "gp4_guest_layout.obj"
HEADER_NAME = "gp4_layout.h"
RSP_NAME = "gp4_link.rsp"
MANIFEST_NAME = "gp4_guest_layout.json"
START_C = REPO / "port" / "rt" / "start.c"

# COFF section characteristics
CNT_CODE = 0x00000020
ALIGN_4K = 0x00D00000
MEM_EXECUTE, MEM_READ, MEM_WRITE = 0x20000000, 0x40000000, 0x80000000
# Win32 page protections (winnt.h)
PAGE_NOACCESS, PAGE_READONLY, PAGE_READWRITE, PAGE_WRITECOPY = 0x01, 0x02, 0x04, 0x08

# GP4 section -> guest section. Out-of-scope sections (stxt774, stxt371: third-party wrapper
# stubs, AGENTS rule 2) are merged into .g_stxt and only ever hold zeros.
GUEST_NAMES = {".text": ".g_text", ".rdata": ".g_rdat", ".data": ".g_data",
               ".data1": ".g_dat1", ".rsrc": ".g_rsrc"}
STXT = ".g_stxt"


@dataclass
class GuestSection:
    name: str                   # COFF/PE section name, e.g. ".g_data"
    symbol: str                 # C name of the external symbol at its start, e.g. "gp4g_data"
    sources: list[str]          # GP4 sections it stands for
    va: int
    span: int                   # page-rounded virtual size (what the loader maps)
    kind: str                   # "data": GP4's bytes; "zero": zero-filled (code or out of scope)
    file_bytes: int = 0         # bytes taken from GP4.exe (the rest of the span is zero)
    link_flags: int = 0         # COFF characteristics in the object (PE flags after link)
    run_protect: int = 0        # protection start.c sets; 0 = left as the loader mapped it
    gp4_characteristics: list[int] = field(default_factory=list)

    @property
    def end(self) -> int:
        return self.va + self.span


def _align(v: int, a: int = PAGE) -> int:
    return (v + a - 1) & ~(a - 1)


def load_exe(exe: str | Path | None = None) -> Binary:
    """GP4.exe, checked against the pinned sha256 (config.toml) when one is pinned."""
    b = Binary.load(exe or find_exe())
    from ..config import cfg
    pinned = cfg()["game"].get("sha256")
    sha = hashlib.sha256(b.data).hexdigest()
    if pinned and sha != pinned:
        raise SystemExit(f"GP4.exe sha256 {sha} is not the pinned build {pinned}")
    return b


def layout(b: Binary) -> list[GuestSection]:
    """GP4's section map as guest sections: contiguous from the end of the header page to
    SizeOfImage, one page-rounded span per GP4 section (stxt* merged)."""
    oh = b._pe.OPTIONAL_HEADER
    out: list[GuestSection] = []
    at = b.base + _align(oh.SizeOfHeaders)
    for s in sorted(b.sections, key=lambda s: s.va):
        if s.va != at:
            raise SystemExit(f"GP4 section {s.name} at {s.va:#x}, expected {at:#x}: the map has a hole")
        span = _align(s.vsize or s.raw_size)
        code = bool(s.characteristics & (CNT_CODE | MEM_EXECUTE))
        if not s.in_scope:
            name = STXT
        elif s.name in GUEST_NAMES:
            name = GUEST_NAMES[s.name]
        else:
            raise SystemExit(f"GP4 section {s.name} has no guest section (layout() knows {list(GUEST_NAMES)})")
        # I1: code and out-of-scope sections are zero-filled, never copied.
        kind = "zero" if (code or not s.in_scope) else "data"
        if out and out[-1].name == name == STXT:
            g = out[-1]
            g.span += span
            g.sources.append(s.name)
            g.gp4_characteristics.append(s.characteristics)
        else:
            g = GuestSection(name=name, symbol="gp4g_" + name[3:], sources=[s.name], va=s.va, span=span,
                             kind=kind, gp4_characteristics=[s.characteristics])
            if kind == "data":
                g.file_bytes = min(s.raw_size, s.vsize or s.raw_size)
            # Zero ranges are linked read-only (start.c makes them NOACCESS); .rdata is linked
            # writable so the IAT can be bound in place, then start.c makes it READONLY.
            writable = kind == "data" and (bool(s.characteristics & MEM_WRITE) or name == ".g_rdat")
            g.link_flags = CNT_CODE | ALIGN_4K | MEM_READ | (MEM_WRITE if writable else 0)
            g.run_protect = (PAGE_NOACCESS if kind == "zero" else
                             PAGE_READONLY if name == ".g_rdat" else 0)
            out.append(g)
        at += span
    if at != b.base + oh.SizeOfImage:
        raise SystemExit(f"guest map ends at {at:#x}, SizeOfImage says {b.base + oh.SizeOfImage:#x}")
    return out


def section_bytes(b: Binary, g: GuestSection) -> bytes:
    """The exact bytes the object carries for one guest section."""
    if g.kind == "zero":
        return bytes(g.span)
    s = b.section(g.sources[0])
    raw = b.data[s_ptr(b, s.name): s_ptr(b, s.name) + s.raw_size]
    # The file tail past VirtualSize is padding; the loader maps VirtualSize only. It is zero in
    # GP4.exe, so either reading of the loader gives the same image; insist on that.
    if any(raw[g.file_bytes:]):
        raise SystemExit(f"{s.name}: non-zero file bytes past VirtualSize; decide what the loader maps")
    return raw[:g.file_bytes] + bytes(g.span - g.file_bytes)


def s_ptr(b: Binary, name: str) -> int:
    for s in b._pe.sections:
        if s.Name.rstrip(b"\0").decode("latin1") == name:
            return s.PointerToRawData
    raise KeyError(name)


# --------------------------------------------------------------------------- COFF object
def coff_object(sections: list[tuple[str, int, bytes]], symbols: list[tuple[str, int, int, int, int]]) -> bytes:
    """A minimal i386 COFF object: sections (name, characteristics, data) and symbols
    (name, value, section number (1-based; -1 absolute), type, storage class). No relocations;
    TimeDateStamp 0 so the bytes depend on the input only."""
    nsec = len(sections)
    data_at = 20 + 40 * nsec
    headers, blobs, off = b"", [], data_at
    for name, flags, data in sections:
        if len(name.encode()) > 8:
            raise ValueError(f"section name {name!r} longer than 8 bytes")
        headers += name.encode().ljust(8, b"\0")
        headers += struct.pack("<IIIIIIHHI", 0, 0, len(data), off if data else 0, 0, 0, 0, 0, flags)
        blobs.append(data)
        off += len(data)
    strtab = b""
    syms = b""
    for name, value, secno, typ, sclass in symbols:
        nb = name.encode()
        if len(nb) <= 8:
            field8 = nb.ljust(8, b"\0")
        else:
            field8 = struct.pack("<II", 0, 4 + len(strtab))
            strtab += nb + b"\0"
        syms += field8 + struct.pack("<IhHBB", value, secno, typ, sclass, 0)
    filehdr = struct.pack("<HHIIIHH", 0x14C, nsec, 0, off, len(symbols), 0, 0)
    return filehdr + headers + b"".join(blobs) + syms + struct.pack("<I", 4 + len(strtab)) + strtab


def build_object(b: Binary, secs: list[GuestSection]) -> tuple[bytes, dict[str, bytes]]:
    contents = {g.name: section_bytes(b, g) for g in secs}
    syms = [("@feat.00", 0x1, -1, 0, 3)]           # SafeSEH-compatible (it has no handlers)
    syms += [("_" + g.symbol, 0, i + 1, 0, 2) for i, g in enumerate(secs)]   # EXTERNAL, value 0
    obj = coff_object([(g.name, g.link_flags, contents[g.name]) for g in secs], syms)
    return obj, contents


# --------------------------------------------------------------------------- link options
def link_options(b: Binary) -> list[str]:
    """Link options that put the image where GP4's was and copy its header's behaviour-relevant
    fields: no relocations, no ASLR, DLL characteristics 0 (GP4: no NX, not TS-aware), GUI
    subsystem, GP4's stack and heap sizes, no manifest (GP4's .rsrc has none). The subsystem
    version cannot go below 5.01 with this linker; GP4's is 4.00 (both are < 6.0)."""
    oh = b._pe.OPTIONAL_HEADER
    subsystem = {2: "WINDOWS", 3: "CONSOLE"}[oh.Subsystem]
    opts = [f"/BASE:{oh.ImageBase:#x}", "/FIXED", "/DYNAMICBASE:NO", "/LARGEADDRESSAWARE:NO",
            "/INCREMENTAL:NO", "/MANIFEST:NO", f"/SUBSYSTEM:{subsystem},5.01",
            f"/STACK:{oh.SizeOfStackReserve:#x},{oh.SizeOfStackCommit:#x}",
            f"/HEAP:{oh.SizeOfHeapReserve:#x},{oh.SizeOfHeapCommit:#x}"]
    dc = oh.DllCharacteristics
    opts.append("/NXCOMPAT" if dc & 0x100 else "/NXCOMPAT:NO")
    opts.append("/TSAWARE" if dc & 0x8000 else "/TSAWARE:NO")
    # GP4 has no load config and no SafeSEH table. With /SAFESEH and no handler in any object,
    # link sets NO_SEH (0x400), and the OS would then refuse every SEH handler in the image.
    if not dc & 0x400:
        opts.append("/SAFESEH:NO")
    return opts


# --------------------------------------------------------------------------- generated header
def c_header(b: Binary, secs: list[GuestSection], contents: dict[str, bytes], sha: str) -> str:
    by = {g.name: g for g in secs}
    oh = b._pe.OPTIONAL_HEADER
    dd = oh.DATA_DIRECTORY
    iat, imp, rsrc = dd[12], dd[1], dd[2]
    data = by[".g_data"]
    L = [f"/* Generated by gp4re/lift/gdata.py v{VERSION} from GP4.exe sha256 {sha}. Do not edit.",
         " * GP4's section map at its original addresses (docs/LIFT_DESIGN.md section 13); the bytes",
         f" * are in {OBJ_NAME}, which must be FIRST on the link line. */",
         "#ifndef GP4_LAYOUT_H", "#define GP4_LAYOUT_H", "",
         f"#define GP4L_LAYOUT_VERSION {VERSION}",
         f'#define GP4L_EXE_SHA256 "{sha}"',
         f"#define GP4L_IMAGE_BASE   0x{b.base:08x}u",
         f"#define GP4L_IMAGE_END    0x{b.base + oh.SizeOfImage:08x}u   /* the port's own .text starts here */",
         f"#define GP4L_GUEST_ENTRY  0x{b.entry:08x}u   /* GP4's AddressOfEntryPoint (lifted as E_<addr>) */", ""]
    for g in secs:
        tag = g.name[3:].upper()
        L.append(f"#define GP4L_{tag}_LO 0x{g.va:08x}u")
        L.append(f"#define GP4L_{tag}_HI 0x{g.end:08x}u")
    L += ["", "/* GP4's code range: the dispatcher's index covers it; NOACCESS from start-up. */",
          "#define GP4L_CODE_LO GP4L_TEXT_LO", "#define GP4L_CODE_HI GP4L_TEXT_HI",
          f"#define GP4L_DATA_RAW_END 0x{data.va + data.file_bytes:08x}u   /* .data: zero tail from here */",
          "", "/* Inside .g_rdat: the IAT (unbound GP4 file values) and GP4's own import directory. */",
          f"#define GP4L_IAT_LO 0x{b.base + iat.VirtualAddress:08x}u",
          f"#define GP4L_IAT_HI 0x{b.base + iat.VirtualAddress + iat.Size:08x}u",
          f"#define GP4L_IAT_SLOTS {len(b.imports)}",
          f"#define GP4L_IMPORT_DIR 0x{b.base + imp.VirtualAddress:08x}u",
          f"#define GP4L_IMPORT_DIR_SIZE 0x{imp.Size:x}u",
          f"#define GP4L_RESOURCE_DIR 0x{b.base + rsrc.VirtualAddress:08x}u",
          f"#define GP4L_RESOURCE_DIR_SIZE 0x{rsrc.Size:x}u", "",
          "/* X(symbol, name, lo, hi, has_bytes, link_protect, run_protect, crc32)",
          " *   symbol       external symbol at the section start, defined by the object",
          " *   has_bytes    1: GP4's bytes (readable); 0: zero-filled code/wrapper range",
          " *   link_protect protection the loader gives it (PAGE_*; writable = WRITECOPY)",
          " *   run_protect  protection start.c sets (0: leave as mapped)",
          " *   crc32        zlib CRC-32 of the section's expected bytes over [lo, hi) */",
          "#define GP4L_GUEST_SECTIONS(X) \\"]
    rows = []
    for g in secs:
        lp = PAGE_WRITECOPY if g.link_flags & MEM_WRITE else PAGE_READONLY
        crc = zlib.crc32(contents[g.name]) if g.kind == "data" else 0
        rows.append(f"    X({g.symbol}, \"{g.name}\", 0x{g.va:08x}u, 0x{g.end:08x}u, "
                    f"{int(g.kind == 'data')}, 0x{lp:02x}u, 0x{g.run_protect:02x}u, 0x{crc:08x}u)")
    L.append(" \\\n".join(rows))
    L += ["", "#endif", ""]
    return "\n".join(L)


# --------------------------------------------------------------------------- generate
def _write_if_changed(path: Path, data: bytes) -> bool:
    if path.exists() and path.read_bytes() == data:
        return False
    tmp = path.with_name(path.name + f".{os.getpid()}.tmp")
    tmp.write_bytes(data)
    os.replace(tmp, path)
    return True


def imports_table(b: Binary) -> list[dict]:
    """Every IAT slot with what it binds to (from GP4's import descriptors)."""
    out = []
    for e in b._pe.DIRECTORY_ENTRY_IMPORT:
        dll = e.dll.decode("latin1")
        for imp in e.imports:
            out.append({"slot": f"0x{imp.address:08x}", "dll": dll,
                        "name": imp.name.decode("latin1") if imp.name else None,
                        "ordinal": None if imp.name else imp.ordinal,
                        "hint": imp.hint if imp.name else None,
                        "file_value": f"0x{b.u32(imp.address):08x}"})
    return sorted(out, key=lambda r: r["slot"])


def generate(out_dir: Path | None = None, exe: str | Path | None = None) -> dict:
    """Write the object, header, response file and manifest; return the manifest."""
    out_dir = Path(out_dir or build_dir() / "lift" / "gen")
    out_dir.mkdir(parents=True, exist_ok=True)
    b = load_exe(exe)
    sha = hashlib.sha256(b.data).hexdigest()
    secs = layout(b)
    obj, contents = build_object(b, secs)
    # I1 guard, independent of layout(): no emitted byte may come from a code/out-of-scope range.
    for g in secs:
        if g.kind == "zero" and any(contents[g.name]):
            raise AssertionError(f"{g.name} must be all zero")
        for s in b.sections:
            if (s.characteristics & (CNT_CODE | MEM_EXECUTE) or not s.in_scope) and g.kind == "data":
                if g.va < s.va + _align(s.vsize or s.raw_size) and s.va < g.end:
                    raise AssertionError(f"{g.name} overlaps code section {s.name}")
    header = c_header(b, secs, contents, sha)
    rsp = "\n".join(link_options(b)) + "\n"
    _write_if_changed(out_dir / OBJ_NAME, obj)
    _write_if_changed(out_dir / HEADER_NAME, header.encode())
    _write_if_changed(out_dir / RSP_NAME, rsp.encode())
    oh = b._pe.OPTIONAL_HEADER
    manifest = {
        "tool": "gp4re.lift.gdata", "version": VERSION, "exe_sha256": sha,
        "object": {"path": ((out_dir / OBJ_NAME).relative_to(REPO) if out_dir.is_relative_to(REPO)
                            else out_dir / OBJ_NAME).as_posix(),
                   "sha256": hashlib.sha256(obj).hexdigest(), "bytes": len(obj),
                   "link_position": "first", "symbols": ["_" + g.symbol for g in secs]},
        "image": {"base": f"0x{b.base:08x}", "end": f"0x{b.base + oh.SizeOfImage:08x}",
                  "entry": f"0x{b.entry:08x}", "subsystem": oh.Subsystem,
                  "dll_characteristics": f"0x{oh.DllCharacteristics:x}",
                  "stack": [oh.SizeOfStackReserve, oh.SizeOfStackCommit],
                  "heap": [oh.SizeOfHeapReserve, oh.SizeOfHeapCommit]},
        "sections": [{"name": g.name, "symbol": "_" + g.symbol, "sources": g.sources, "kind": g.kind,
                      "va": f"0x{g.va:08x}", "end": f"0x{g.end:08x}", "span": f"0x{g.span:x}",
                      "file_bytes": f"0x{g.file_bytes:x}", "link_flags": f"0x{g.link_flags:08x}",
                      "pe_flags": f"0x{g.link_flags & ~ALIGN_4K:08x}",
                      "run_protect": f"0x{g.run_protect:02x}",
                      "gp4_characteristics": [f"0x{c:08x}" for c in g.gp4_characteristics],
                      "crc32": f"0x{zlib.crc32(contents[g.name]):08x}" if g.kind == "data" else None,
                      "sha256": hashlib.sha256(contents[g.name]).hexdigest()} for g in secs],
        "iat": {"lo": f"0x{b.base + oh.DATA_DIRECTORY[12].VirtualAddress:08x}",
                "hi": f"0x{b.base + oh.DATA_DIRECTORY[12].VirtualAddress + oh.DATA_DIRECTORY[12].Size:08x}",
                "import_dir": f"0x{b.base + oh.DATA_DIRECTORY[1].VirtualAddress:08x}",
                "slots": imports_table(b)},
        "resource_dir": [f"0x{b.base + oh.DATA_DIRECTORY[2].VirtualAddress:08x}", oh.DATA_DIRECTORY[2].Size],
        "link_options": link_options(b),
        "runtime_link": ["/ENTRY:gp4l_start", "/NODEFAULTLIB", "kernel32.lib"],
    }
    _write_if_changed(out_dir / MANIFEST_NAME, (json.dumps(manifest, indent=1) + "\n").encode())
    return manifest


# --------------------------------------------------------------------------- I1 gates
TEXT_BLOCK = 32      # any copy of >= 48 contiguous .text bytes contains one 16-aligned block


def _trivial(blk: bytes) -> bool:
    """Blocks that say nothing about origin: few distinct bytes, or an arithmetic progression
    (index tables such as 06 07 08 ... occur in .data and in .text alike)."""
    if len(set(blk)) < 8:
        return True
    return len({(blk[i + 1] - blk[i]) & 0xFF for i in range(len(blk) - 1)}) <= 2


def text_blocks(b: Binary) -> dict[bytes, int]:
    """Every non-trivial 32-byte block of GP4's in-scope code (.text) at 16-byte steps -> its
    VA. The stxt* wrapper sections are out of scope (AGENTS rule 2) and are not read; they are
    zero-filled by construction, which verify_exe_file checks."""
    keys: dict[bytes, int] = {}
    for s in b.sections:
        if not s.in_scope or not s.characteristics & (CNT_CODE | MEM_EXECUTE):
            continue
        data = b.read(s.va, s.vsize)
        for o in range(0, len(data) - TEXT_BLOCK + 1, 16):
            blk = data[o:o + TEXT_BLOCK]
            if not _trivial(blk):
                keys.setdefault(blk, s.va + o)
    return keys


def text_runs(blob: bytes, keys: dict[bytes, int], limit: int = 20) -> list[tuple[int, int]]:
    """(offset in blob, GP4 VA) of GP4 code blocks found in blob; empty means no copy of 48 or
    more contiguous code bytes is in it. All-zero 4 KB chunks are skipped (they cannot match)."""
    hits, K, CH = [], TEXT_BLOCK, 4096
    zero = bytes(CH)
    for c in range(0, len(blob), CH):
        if blob[c:c + CH] == zero:
            continue
        for o in range(max(0, c - K + 1), min(c + CH, len(blob) - K + 1)):
            va = keys.get(blob[o:o + K])
            if va is not None:
                hits.append((o, va))
                if len(hits) >= limit:
                    return hits
    return hits


def verify_exe_file(exe: Path, b: Binary, manifest: dict) -> list[str]:
    """The linked exe's guest sections, byte for byte: zero where GP4 had code or wrapper
    sections, GP4's own bytes elsewhere (read from the exe file, not from memory)."""
    import pefile
    pe = pefile.PE(str(exe), fast_load=True)
    by = {s.Name.rstrip(b"\0").decode("latin1"): s for s in pe.sections}
    probs = []
    for w in manifest["sections"]:
        s = by.get(w["name"])
        if s is None:
            probs.append(f"{w['name']} missing from {exe.name}")
            continue
        raw = s.get_data()[:s.SizeOfRawData]
        span = int(w["span"], 16)
        mapped = raw[:span] + bytes(max(0, span - len(raw)))
        if w["kind"] == "zero":
            if any(raw):
                probs.append(f"{w['name']}: {sum(1 for x in raw if x)} non-zero bytes in the exe")
        elif mapped != b.read(int(w["va"], 16), span):
            probs.append(f"{w['name']}: exe bytes differ from GP4.exe")
    pe.close()
    return probs


# --------------------------------------------------------------------------- dumpbin harness
def _reserve_probe():
    """port/tools/reserve_probe.py (a script, not a package) for its parse_headers."""
    path = REPO / "port" / "tools" / "reserve_probe.py"
    spec = importlib.util.spec_from_file_location("gp4_reserve_probe", path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def parse_headers(text: str) -> dict:
    """reserve_probe.parse_headers plus the few fields it does not read."""
    out = _reserve_probe().parse_headers(text)
    m = re.search(r"^\s*(\w+) subsystem \(", text, re.M)
    out["subsystem"] = int(m.group(1), 16) if m else None
    m = re.search(r"^\s*(\w+) \[\s*(\w+)\] RVA \[size\] of Base Relocation Directory", text, re.M)
    out["reloc_dir"] = [int(m.group(1), 16), int(m.group(2), 16)] if m else None
    return out


def check_headers(hdr: dict, manifest: dict) -> list[str]:
    """Problems with a linked port exe's layout (empty list: as required)."""
    probs = []
    img = manifest["image"]
    if int(hdr.get("image_base", "0"), 16) != int(img["base"], 16):
        probs.append(f"image base {hdr.get('image_base')} != {img['base']}")
    fc = int(hdr.get("file_characteristics", "0"), 16)
    if fc & 0x0103 != 0x0103:
        probs.append(f"file characteristics {fc:#x}: need relocations stripped, executable, 32-bit")
    if hdr.get("reloc_dir") and hdr["reloc_dir"][1]:
        probs.append(f"base relocation directory present {hdr['reloc_dir']}")
    dc = int(hdr.get("dll_characteristics", "0"), 16)
    if dc & 0x40:
        probs.append(f"DLL characteristics {dc:#x} include DYNAMICBASE")
    if dc != int(img["dll_characteristics"], 16):
        probs.append(f"DLL characteristics {dc:#x} != GP4's {img['dll_characteristics']}")
    if hdr.get("subsystem") != img["subsystem"]:
        probs.append(f"subsystem {hdr.get('subsystem')} != GP4's {img['subsystem']}")
    secs = hdr.get("sections", [])
    want = manifest["sections"]
    for i, w in enumerate(want):
        if i >= len(secs):
            probs.append(f"missing section {w['name']}")
            continue
        s = secs[i]
        got = (s.get("name"), int(s.get("va", "0"), 16), int(s.get("vsize", "0"), 16), int(s.get("flags", "0"), 16))
        exp = (w["name"], int(w["va"], 16), int(w["span"], 16), int(w["pe_flags"], 16))
        if got != exp:
            probs.append(f"section {i}: got {got[0]} va={got[1]:#x} vsize={got[2]:#x} flags={got[3]:#x}, "
                         f"want {exp[0]} va={exp[1]:#x} vsize={exp[2]:#x} flags={exp[3]:#x}")
    end = int(img["end"], 16)
    rest = secs[len(want):]
    if not rest or rest[0].get("name") != ".text" or int(rest[0].get("va", "0"), 16) != end:
        first = rest[0] if rest else {}
        probs.append(f"the port's first own section is {first.get('name')} at {first.get('va')}, want .text at {end:#x}")
    for s in rest:
        if int(s.get("va", "0"), 16) < end:
            probs.append(f"port section {s.get('name')} at {s.get('va')} is inside the guest range")
    ep = int(hdr.get("entry_point", "0"), 16)
    if ep < end:
        probs.append(f"entry point {ep:#x} is below {end:#x}")
    return probs


# --------------------------------------------------------------------------- stub build + run
def _tool(env: dict, name: str) -> str:
    exe = shutil.which(name, path=env.get("PATH") or env.get("Path") or "")
    if not exe:
        raise SystemExit(f"{name} not found on the vcvars32 PATH")
    return exe


def _run(cmd: list[str], env: dict, cwd: Path) -> str:
    p = subprocess.run([_tool(env, cmd[0]), *cmd[1:]], env=env, cwd=cwd, capture_output=True,
                       text=True, errors="replace")
    out = (p.stdout + p.stderr).strip()
    if p.returncode:
        raise SystemExit(f"{' '.join(cmd)} failed ({p.returncode}):\n{out}")
    return out


STUB_CFLAGS = ["/nologo", "/c", "/O2", "/Oy-", "/arch:IA32", "/GS-", "/Gy-", "/Zl", "/W4", "/WX", "/TC"]


def build_stub(gen: Path, selftest: bool = True, name: str | None = None, *, out: Path | None = None,
               guest_obj: Path | None = None, guest_first: bool = True,
               link_extra: tuple[str, ...] = ()) -> tuple[Path, str]:
    """Compile port/rt/start.c and link it after the guest object. Returns (exe, dumpbin text).
    The keyword options exist for negative tests: another object, the wrong link order, extra
    link options after the response file (link takes the last of conflicting options)."""
    from ..msvc import msvc_env
    env = msvc_env()
    gen = Path(gen).resolve()                     # the tools run with cwd = out
    out = Path(out or gen / "stub").resolve()
    out.mkdir(parents=True, exist_ok=True)
    name = name or ("gp4l_start_selftest" if selftest else "gp4l_start")
    obj = out / f"{name}.obj"
    _run(["cl", *STUB_CFLAGS, f"/I{gen}", *(["/DGP4L_SELFTEST=1"] if selftest else []),
          f"/Fo{obj}", str(START_C)], env, out)
    exe = out / f"{name}.exe"
    objs = [str(guest_obj or gen / OBJ_NAME), str(obj)]
    if not guest_first:
        objs.reverse()
    _run(["link", "/nologo", f"@{gen / RSP_NAME}", *link_extra, "/ENTRY:gp4l_start", "/NODEFAULTLIB",
          *objs, "kernel32.lib", f"/OUT:{exe}"], env, out)
    headers = _run(["dumpbin", "/nologo", "/headers", str(exe)], env, out)
    (out / f"{name}.headers.txt").write_text(headers)
    return exe, headers


def default_dumps(b: Binary, manifest: dict, catalog: dict | None = None) -> list[tuple[int, int]]:
    """Addresses the self-test reads back, all chosen from GP4.exe and the catalog (no literals):
    the IAT and import directory, the resource root, each data section's first/last raw bytes and
    zero tail, the catalog's jump tables in data sections, its control-word slots, and a few of
    its vtables per section."""
    by = {s["name"]: s for s in manifest["sections"]}
    d = []
    iat_lo, iat_hi = int(manifest["iat"]["lo"], 16), int(manifest["iat"]["hi"], 16)
    d += [(iat_lo, 64), (iat_hi - 16, 16), (int(manifest["iat"]["import_dir"], 16), 40)]
    d.append((int(manifest["resource_dir"][0], 16), 32))
    for s in manifest["sections"]:
        if s["kind"] != "data":
            continue
        va, end, fb = int(s["va"], 16), int(s["end"], 16), int(s["file_bytes"], 16)
        d += [(va, 32), (va + fb - 32, 32), (end - 32, 32)]
    if catalog:
        for t in catalog.get("jump_tables", []):
            if t.get("section") != ".text":
                d.append((int(t["table"], 16), 4 * t["n"]))
        for f in catalog.get("fpu_control", []):
            if f.get("slot"):
                d.append((int(f["slot"], 16), 2))
        per = {}
        for t in catalog.get("data_code_pointers", {}).get("tables", []):
            if per.setdefault(t["section"], 0) < 4:
                per[t["section"]] += 1
                d.append((int(t["addr"], 16), 4 * min(t["n"], 32)))
    return sorted(set(d))


def run_stub(exe: Path, dumps: list[tuple[int, int]], timeout: float = 60) -> dict:
    args = [f"0x{va:x}:{n}" for va, n in dumps]
    t0 = time.perf_counter()
    p = subprocess.run([str(exe), *args], capture_output=True, timeout=timeout)
    rec = {"exit_code": p.returncode & 0xFFFFFFFF, "ms": round((time.perf_counter() - t0) * 1000, 1)}
    try:
        rec["report"] = json.loads(p.stdout.decode("latin1"))
    except ValueError:
        rec["report"] = None
        rec["stdout"] = p.stdout[-2000:].decode("latin1")
        rec["stderr"] = p.stderr[-2000:].decode("latin1")
    return rec


def verify_report(rec: dict, b: Binary, manifest: dict, dumps: list[tuple[int, int]],
                  catalog: dict | None = None) -> list[str]:
    """Problems with one self-test run, judged against GP4.exe's bytes and the manifest."""
    probs = []
    if rec["exit_code"] != 0:
        probs.append(f"exit code {rec['exit_code']:#x}")
    r = rec.get("report")
    if not r:
        return probs + [f"no report: {rec.get('stdout', '')!r} {rec.get('stderr', '')!r}"]
    img_base, img_end = int(manifest["image"]["base"], 16), int(manifest["image"]["end"], 16)
    if int(r["base"], 16) != img_base:
        probs.append(f"module base {r['base']}")
    if int(r["start"], 16) < img_end:
        probs.append(f"gp4l_start at {r['start']} is inside the guest range")
    if not r.get("layout_ok"):
        probs.append(f"layout symbols: {r.get('symbols')}")
    # one image allocation covering the range, with the protections start.c promised
    want_prot = {}
    for s in manifest["sections"]:
        rp = int(s["run_protect"], 16)
        lp = PAGE_WRITECOPY if int(s["pe_flags"], 16) & MEM_WRITE else PAGE_READONLY
        want_prot[s["name"]] = (int(s["va"], 16), int(s["end"], 16), rp or lp)
    for reg in r["regions"]:
        lo, size = int(reg["base"], 16), int(reg["size"], 16)
        if int(reg["alloc"], 16) != img_base or int(reg["type"], 16) != 0x1000000:
            probs.append(f"region {reg} is not part of the image allocation")
        # VirtualQuery merges neighbours with equal protection (.g_data + .g_dat1), so judge
        # every section the region overlaps.
        prot = int(reg["protect"], 16)
        for name, (a, e, p) in want_prot.items():
            if a < lo + size and lo < e:
                if not (prot == p or (p == PAGE_WRITECOPY and prot == PAGE_READWRITE)):
                    probs.append(f"{name}: region {reg['base']}+{reg['size']} protect {prot:#x}, want {p:#x}")
    covered = sum(int(x["size"], 16) for x in r["regions"])
    if covered != img_end - img_base:
        probs.append(f"regions cover {covered:#x} bytes, want {img_end - img_base:#x}")
    # whole-section CRCs, computed in the process vs GP4.exe's bytes
    for s in manifest["sections"]:
        if s["kind"] != "data":
            continue
        got = r["crc"].get(s["name"])
        va, end = int(s["va"], 16), int(s["end"], 16)
        exp = zlib.crc32(b.read(va, end - va))
        if got is None or int(got, 16) != exp:
            probs.append(f"{s['name']} crc32 {got} != GP4.exe {exp:#010x}")
    # explicit read-back vs GP4.exe bytes (and the catalog's view of the same tables)
    seen = {(int(x["va"], 16), x["len"]): x for x in r["dumps"]}
    for va, n in dumps:
        x = seen.get((va, n))
        if x is None or x.get("hex") is None:
            probs.append(f"no dump of {va:#x}")
            continue
        if bytes.fromhex(x["hex"]) != b.read(va, n):
            probs.append(f"{va:#x}+{n}: {x['hex'][:32]}... != GP4.exe {b.read(va, n).hex()[:32]}...")
    if catalog:
        for t in catalog.get("jump_tables", []):
            if t.get("section") == ".text":
                continue
            x = seen.get((int(t["table"], 16), 4 * t["n"]))
            got = [f"0x{v:08x}" for v in struct.unpack(f"<{t['n']}I", bytes.fromhex(x["hex"]))] if x else None
            if got != t["targets"]:
                probs.append(f"jump table {t['table']}: {got} != catalog {t['targets']}")
    # faults: code and wrapper ranges fault on read, write and fetch; data behaves as linked
    dep = int(r["dep"]["flags"], 16) & 1
    for f in r["probes"]:
        if f["expect"] != f["faulted"]:
            probs.append(f"probe {f['what']} at {f['va']}: faulted={f['faulted']}, want {f['expect']}")
            continue
        if f["faulted"]:
            kind = {"read": 0, "write": 1, "exec": 8 if dep else 0}[f["op"]]
            if (int(f["code"], 16), f["kind"], int(f["info"], 16)) != (0xC0000005, kind, int(f["va"], 16)):
                probs.append(f"probe {f['what']}: code {f['code']} kind {f['kind']} info {f['info']}, "
                             f"want 0xc0000005 kind {kind} at {f['va']}")
            if f["op"] == "exec" and int(f["eip"], 16) != int(f["va"], 16):
                probs.append(f"probe {f['what']}: ExceptionAddress {f['eip']} != {f['va']}")
        elif f["op"] == "write" and not f.get("readback_ok"):
            probs.append(f"probe {f['what']}: write did not read back")
    if not r.get("ok"):
        probs.append(f"the self-test's own verdict is false: {r.get('fail')}")
    return probs


def load_catalog() -> dict | None:
    p = build_dir() / "lift" / "catalog.json"
    return json.loads(p.read_text()) if p.exists() else None


def check(out_dir: Path | None = None, runs: int = 20) -> dict:
    """Generate, build both stubs, assert the headers, run the self-test `runs` times."""
    gen = Path(out_dir or build_dir() / "lift" / "gen")
    t0 = time.perf_counter()
    manifest = generate(gen)
    t_gen = time.perf_counter() - t0
    b = load_exe()
    catalog = load_catalog()
    keys = text_blocks(b)
    res = {"generate_s": round(t_gen, 2), "object_bytes": manifest["object"]["bytes"],
           "text_blocks_checked": len(keys),
           "object_text_runs": text_runs((gen / OBJ_NAME).read_bytes(), keys)}
    for selftest in (False, True):
        t1 = time.perf_counter()
        exe, text = build_stub(gen, selftest=selftest)
        key = "selftest" if selftest else "skeleton"
        res[key] = {"exe": str(exe), "exe_bytes": exe.stat().st_size,
                    "build_s": round(time.perf_counter() - t1, 2),
                    "header_problems": check_headers(parse_headers(text), manifest),
                    "file_problems": verify_exe_file(exe, b, manifest),
                    "exe_text_runs": text_runs(exe.read_bytes(), keys)}
        dumps = default_dumps(b, manifest, catalog) if selftest else []
        ok, problems, ms = 0, [], []
        for _ in range(runs):
            rec = run_stub(exe, dumps)
            ms.append(rec["ms"])
            pr = verify_report(rec, b, manifest, dumps, catalog) if selftest else (
                [] if rec["exit_code"] == 0 else [f"exit code {rec['exit_code']:#x}"])
            ok += not pr
            problems += pr
        res[key].update(runs=runs, passed=ok, problems=sorted(set(problems))[:20],
                        median_ms=sorted(ms)[len(ms) // 2], dumps=len(dumps))
    return res


def main(argv: list[str] | None = None) -> None:
    ap = argparse.ArgumentParser(prog="python -m gp4re.lift.gdata", description=__doc__.split("\n")[0])
    ap.add_argument("--out", help="output directory (default build/lift/gen)")
    ap.add_argument("--check", action="store_true", help="build the start.c stubs and run them")
    ap.add_argument("--runs", type=int, default=20)
    a = ap.parse_args(argv)
    if a.check:
        print(json.dumps(check(Path(a.out) if a.out else None, a.runs), indent=1))
    else:
        m = generate(Path(a.out) if a.out else None)
        print(f"wrote {m['object']['path']} ({m['object']['bytes']:,} bytes, sha256 {m['object']['sha256'][:16]}...)")
        for s in m["sections"]:
            print(f"  {s['name']:8} {s['va']}-{s['end']} {s['kind']:4} file_bytes={s['file_bytes']} "
                  f"flags={s['pe_flags']} run_protect={s['run_protect']}")


if __name__ == "__main__":
    main(sys.argv[1:])
