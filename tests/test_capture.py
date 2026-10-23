"""Capture/replay oracle (T1r). The replay tests need GP4.exe, the MSVC x86 toolchain, a completed
``gp4re analyze`` AND the capture-replay patch applied to gp4re.emu (build/capture/emu_patch.py);
they skip themselves otherwise. The format/validation tests are pure gp4re.capture and run anywhere.

They synthesise captures of accepted functions directly in the emulator (no game run), then replay
them through the original and the reconstruction:

* a cdecl, a regs-with-x87 and a .data-touching accepted function replay with their accepted
  sources, every case valid and matching;
* a capture whose esp is a real LOW address (not the oracle stack) replays in place, not a crash;
* a capture taken under a non-default x87 control word replays correctly (recon runs under it too);
* a deliberately mutated reconstruction FAILS on replay;
* base + delta reproduces the recorded page bytes;
* a capture whose register points outside the image, and malformed capture/base files, are reported
  invalid, not a crash;
* the 80-bit x87 image is read straight (no TOP rotation): the real hardware FNSAVE from the probe
  decodes to the pushed stack.

Run from the repo root (or the scratch pkg):  python -m unittest tests.test_capture -v
"""
from __future__ import annotations

import inspect
import json
import struct
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from gp4re import capture  # noqa: E402


# A real hardware FNSAVE captured on this CPU via a WOW64 VEH (build/review/capture/fpu/hw.bin):
# fninit; fld 1.0; fld 2.5; fld 0.0  ->  st0=0.0, st1=2.5, st2=1.0, TOP=5. The registers sit in
# STACK order at offset 28+10*i (st0 at 28), exactly as Unicorn's FRSTOR/FNSAVE read them.
HW_FNSAVE = bytes.fromhex(
    "7f03ffff0028ffffff07ffff5711010000000000000000000000ff"
    "ff0000000000000000000000000000000000a00040000000000000"
    "0080ff3f0000000000000000000000000000000000000000000000"
    "000000000000000000000000000000000000000000000000000000")


def have_gp4() -> bool:
    try:
        from gp4re.paths import find_exe
        return find_exe().exists()
    except SystemExit:
        return False


def have_msvc() -> bool:
    try:
        from gp4re.msvc import msvc_env
        return bool(msvc_env().get("INCLUDE"))
    except Exception:
        return False


def have_analysis() -> bool:
    from gp4re import db
    try:
        return db.connect().execute("SELECT COUNT(*) FROM functions").fetchone()[0] > 0
    except Exception:
        return False


def patch_applied() -> bool:
    """The replay path needs Machine.call's frstor/stack_top parameters (emu_patch.py)."""
    from gp4re import emu
    params = inspect.signature(emu.Machine.call).parameters
    return "frstor" in params and "stack_top" in params


# Three accepted functions, one per flavour (verified 2026-10-22 in the ledger):
CDECL = 0x005C29A0       # cdecl(i32[0..7]) -> i32; reads a byte table in .data
DATA = 0x0040155B        # cdecl() -> void; copies three words between .data globals
REGSX87 = 0x00411CC4     # regs(ecx, st0) -> (eax, edx, st0, flags); x87 in/out, touches the tyre array


class FormatRoundTripTests(unittest.TestCase):
    """Pure gp4re.capture - no emulator, no patch, no GP4.exe."""

    def test_capture_bytes_round_trip(self):
        regs = {r: (0x11111111 * (i + 1)) & 0xFFFFFFFF for i, r in enumerate(capture.REG_ORDER)}
        fnsave = bytes(range(108))
        delta = {0x00601000: bytes([7]) * capture.PAGE, 0x00700000: bytes([9]) * capture.PAGE}
        heap = [(0x20000000, b"\xDE\xAD\xBE\xEF" * 4)]
        cap = capture.Capture(func=0x401000, seq=3, regs=regs, fnsave=fnsave, mxcsr=0x1FA0,
                              stack=b"\x01\x02\x03\x04stackbytes", delta=delta, heap=heap,
                              tid=7, step=42, qpc=0x1122334455667788)
        with tempfile.TemporaryDirectory() as d:
            p = Path(d) / "00401000_000003.cap"
            capture.write_capture(p, cap)
            back = capture.read_capture(p, expect_func=0x401000)
        self.assertEqual(back.regs, regs)
        self.assertEqual(back.fnsave, fnsave)
        self.assertEqual(back.mxcsr, 0x1FA0)
        self.assertEqual(back.stack, cap.stack)
        self.assertEqual(back.delta, delta)
        self.assertEqual(back.heap, heap)
        self.assertEqual((back.func, back.seq, back.tid, back.step, back.qpc),
                         (0x401000, 3, 7, 42, 0x1122334455667788))

    def test_base_round_trip(self):
        pages = {0x00601000: bytes([1]) * capture.PAGE, 0x00601000 + capture.PAGE: bytes([2]) * capture.PAGE}
        with tempfile.TemporaryDirectory() as d:
            p = Path(d) / "base.bin"
            capture.write_base(p, pages)
            back = capture.read_base(p)
        self.assertEqual(len(back), capture.N_BASE_PAGES)
        self.assertEqual(back[0x00601000], bytes([1]) * capture.PAGE)
        self.assertEqual(back[0x00601000 + capture.PAGE], bytes([2]) * capture.PAGE)
        self.assertEqual(back[0x00603000], bytes(capture.PAGE))   # unlisted page is zero-filled

    def test_real_hardware_fnsave_decodes_without_rotation(self):
        # Fix for the FNSAVE-order defect: the hardware image is read straight (st(i) at 28+10*i),
        # NOT rotated by TOP. The real probe image must decode to the stack it pushed.
        self.assertEqual(len(HW_FNSAVE), 108)
        self.assertEqual((struct.unpack_from("<H", HW_FNSAVE, 4)[0] >> 11) & 7, 5)   # TOP=5
        vals, raws = capture.st_inputs(HW_FNSAVE, 3)
        self.assertAlmostEqual(vals[0], 0.0)
        self.assertAlmostEqual(vals[1], 2.5)
        self.assertAlmostEqual(vals[2], 1.0)

    def test_fnsave_for_round_trips_its_stack(self):
        # fnsave_for builds Unicorn's FNSAVE for [st0, st1]; st_inputs must read the same values back
        # (this exercises the no-rotation path end to end, and is NOT circular - it uses no inverse).
        img, _ = capture.fnsave_for([2.5, -3.0], 0x037F)
        self.assertEqual(len(img), 108)
        vals, _ = capture.st_inputs(img, 2)
        self.assertAlmostEqual(vals[0], 2.5)
        self.assertAlmostEqual(vals[1], -3.0)


class MalformedFileTests(unittest.TestCase):
    """Strict validation: a malformed capture/base is reported, never silently accepted."""

    def _valid_cap(self, func=0x401000):
        return capture.Capture(func=func, seq=0, regs={r: 0 for r in capture.REG_ORDER},
                               fnsave=bytes(108), stack=b"\x00\x00\x00\x00")

    def test_bad_version_rejected(self):
        cap = self._valid_cap()
        cap.version = 7
        with tempfile.TemporaryDirectory() as d:
            p = Path(d) / "00401000_000000.cap"
            capture.write_capture(p, cap)
            with self.assertRaises(capture.CaptureError):
                capture.read_capture(p, expect_func=0x401000)

    def test_header_func_mismatch_rejected(self):
        cap = self._valid_cap(func=0x401000)
        with tempfile.TemporaryDirectory() as d:
            p = Path(d) / "x.cap"
            capture.write_capture(p, cap)
            with self.assertRaises(capture.CaptureError):
                capture.read_capture(p, expect_func=0x402000)

    def test_trailing_bytes_rejected(self):
        cap = self._valid_cap()
        with tempfile.TemporaryDirectory() as d:
            p = Path(d) / "x.cap"
            capture.write_capture(p, cap)
            p.write_bytes(p.read_bytes() + b"junk")
            with self.assertRaises(capture.CaptureError):
                capture.read_capture(p)

    def test_delta_page_out_of_range_rejected(self):
        cap = self._valid_cap()
        cap.delta = {capture.WRITABLE_HI: bytes([5]) * capture.PAGE}   # == hi, out of range
        with tempfile.TemporaryDirectory() as d:
            p = Path(d) / "x.cap"
            capture.write_capture(p, cap)
            with self.assertRaises(capture.CaptureError):
                capture.read_capture(p)

    def test_truncated_base_rejected(self):
        pages = {va: bytes([1]) * capture.PAGE for va in list(capture._pages())[:10]}
        with tempfile.TemporaryDirectory() as d:
            p = Path(d) / "base.bin"
            capture.write_base(p, pages)
            cut = p.read_bytes()[:5000]            # keep only a few of the 1361 records
            p.write_bytes(cut)
            with self.assertRaises(capture.CaptureError):
                capture.read_base(p)

    def test_base_trailing_junk_rejected(self):
        with tempfile.TemporaryDirectory() as d:
            p = Path(d) / "base.bin"
            capture.write_base(p, {})
            p.write_bytes(p.read_bytes() + b"\x00\x20\xb5\x00extra")   # a record past 0xb52000
            with self.assertRaises(capture.CaptureError):
                capture.read_base(p)

    def test_illegal_session_name_rejected(self):
        with self.assertRaises((capture.CaptureError, FileNotFoundError)):
            capture.resolve_sessions("../escape", Path("."))


_BUILD = {}


def _build_recon_once():
    if "dll" in _BUILD:
        return _BUILD
    from gp4re import emu, msvc
    from gp4re.binary import Binary
    from gp4re.paths import main_root
    real = main_root()
    b = msvc.build_recon(files=msvc.sources(real), root=real, out_name="recon_capture_test")
    if b["status"] != "pass":
        _BUILD["error"] = f"{b.get('file')}: {b.get('log', '')[-400:]}"
        return _BUILD
    _BUILD["dll"] = Binary.load(b["dll"])
    _BUILD["registry"] = {r.addr: r for r in emu.read_registry(_BUILD["dll"])}
    return _BUILD


class _ReplayBase(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not (have_gp4() and have_msvc() and have_analysis()):
            raise unittest.SkipTest("needs GP4.exe, MSVC x86 and gp4re analyze")
        if not patch_applied():
            raise unittest.SkipTest("emu_patch.py (Machine.call frstor/stack_top) is not applied to this tree")
        from gp4re import db as dbm, emu, verify
        cls.dbm, cls.emu, cls.verify = dbm, emu, verify
        cls.con = dbm.connect()
        cls.gp4 = verify.gp4_binary()
        cls.function_starts = {r[0] for r in cls.con.execute("SELECT addr FROM functions WHERE kind!='data'")}
        built = _build_recon_once()
        if "dll" not in built:
            raise unittest.SkipTest(f"recon build failed: {built.get('error')}")
        cls.dll = built["dll"]
        cls.registry = built["registry"]
        cls.tmp = tempfile.TemporaryDirectory()
        cls.root = Path(cls.tmp.name)

    @classmethod
    def tearDownClass(cls):
        if hasattr(cls, "tmp"):
            cls.tmp.cleanup()

    def _spec(self, addr):
        from gp4re.spec import parse
        return parse(self.registry[addr].spec)

    def _globals_info(self, addr):
        return [r[0] for r in self.con.execute("SELECT gaddr FROM func_globals WHERE addr=?", (addr,))]

    def _synth(self, addr, name, count=8, seed=1, fpucw=0x037F):
        spec = self._spec(addr)
        session_dir = self.root / name
        return capture.synth_session(session_dir, addr, spec, self.gp4, self.dll, count=count, seed=seed,
                                     fpucw=fpucw, function_starts=self.function_starts,
                                     globals_info=self._globals_info(addr)), spec

    def _replay(self, addr, sess, spec, **kw):
        rec = self.registry[addr]
        return capture.replay_differential(self.gp4, self.dll, rec, spec, [sess], fpucw=0x037F,
                                           function_starts=self.function_starts, **kw)


class ReplayPassTests(_ReplayBase):
    def _check_correct(self, addr, name, **kw):
        """Every synthesised case is valid and matches; status is pass, or inconclusive ONLY for
        coverage (a handful of synthetic cases need not reach the full branch coverage)."""
        sess, spec = self._synth(addr, name, **kw)
        n = len(sess.caps_for(addr))
        res = self._replay(addr, sess, spec)
        self.assertNotIn("replay_fail", res, res.get("replay_fail"))
        self.assertEqual(res["replay_invalid"], 0, res["replay_reasons"])
        self.assertEqual(res["replay_passed"], n)
        self.assertIn(res["status"], ("pass", "inconclusive"))
        if res["status"] == "inconclusive":
            self.assertIn("coverage", (res.get("reason") or "").lower(), res)
        return sess, res

    def test_cdecl_replays_correctly(self):
        self._check_correct(CDECL, "cdecl_pass")

    def test_data_touching_replays_correctly(self):
        self._check_correct(DATA, "data_pass")

    def test_regs_x87_replays_correctly(self):
        self._check_correct(REGSX87, "regsx87_pass")

    def test_data_reaches_full_pass(self):
        # DATA has very few blocks; enough cases reach coverage and the gate is a full pass.
        sess, spec = self._synth(DATA, "data_full", count=40)
        res = self._replay(DATA, sess, spec)
        self.assertEqual(res["status"], "pass", res)
        self.assertTrue(res["coverage_ok"], res["coverage"])

    def test_captured_control_word_is_honoured(self):
        # Recon runs under the CAPTURED control word (0x077F round-down, the sim table-lookup mode),
        # not the oracle default - so a capture taken at a non-default CW still matches.
        sess, spec = self._synth(REGSX87, "regsx87_cw", fpucw=0x077F)
        for cap_path in sess.caps_for(REGSX87):
            self.assertEqual(struct.unpack_from("<H", capture.read_capture(cap_path).fnsave, 0)[0], 0x077F)
        res = self._replay(REGSX87, sess, spec)
        self.assertNotIn("replay_fail", res, res.get("replay_fail"))
        self.assertEqual(res["replay_invalid"], 0, res["replay_reasons"])
        self.assertGreaterEqual(res["replay_passed"], 1)

    def test_real_low_esp_replays_in_place(self):
        # The captured esp is the game thread's real LOW stack address, not the oracle stack. Replay
        # must map the window there, not crash (the reviewer's UC_ERR_WRITE_UNMAPPED).
        sess, spec = self._synth(CDECL, "low_esp")
        caps = sess.caps_for(CDECL)
        for i, cap_path in enumerate(caps):
            cap = capture.read_capture(cap_path)
            cap.regs["esp"] = 0x00140000 + i * 0x8000     # a real low stack page, below the image
            capture.write_capture(cap_path, cap)
        res = self._replay(CDECL, sess, spec)
        self.assertNotIn("replay_fail", res, res.get("replay_fail"))
        self.assertEqual(res["replay_invalid"], 0, res["replay_reasons"])
        self.assertEqual(res["replay_passed"], len(caps))

    def test_base_plus_delta_reproduces_pages(self):
        sess, _ = self._check_correct(REGSX87, "regsx87_delta")
        base = sess.base_pages()
        saw_delta = 0
        for cap_path in sess.caps_for(REGSX87):
            cap = capture.read_capture(cap_path)
            saw_delta += len(cap.delta)
            for va, raw in cap.delta.items():
                self.assertEqual(len(raw), capture.PAGE)
                self.assertNotEqual(raw, base[va], f"delta page {va:#x} equals base")
        self.assertGreater(saw_delta, 0, "the tyre layout must dirty at least one .data page")


class ReplayInvalidTests(_ReplayBase):
    def test_mutated_reconstruction_fails_on_replay(self):
        from gp4re.emu import Impl
        sess, spec = self._synth(CDECL, "mutated")
        good = self.registry[CDECL]
        mutant = Impl(addr=CDECL, impl=self.registry[DATA].impl, name="mutant", spec=good.spec)
        res = capture.replay_differential(self.gp4, self.dll, mutant, spec, [sess], fpucw=0x037F,
                                          function_starts=self.function_starts)
        self.assertEqual(res["status"], "fail", res)
        self.assertIn("mismatch", res.get("replay_fail", {}))

    def test_pointer_outside_image_is_invalid_not_crash(self):
        addr = 0x00411E17
        if addr not in self.registry:
            self.skipTest("0x411e17 not in the accepted set")
        spec = self._spec(addr)
        session_dir = self.root / "badptr"
        session_dir.mkdir(parents=True, exist_ok=True)
        m = self.emu.Machine(self.gp4, self.dll, fpucw=0x037F)
        from gp4re.config import oracle
        m.run_init(list(oracle("init_calls")))
        base_pages = {va: bytes(m.uc.mem_read(va, capture.PAGE)) for va in capture._pages()}
        capture.write_base(session_dir / "base.bin", base_pages)
        fnsave, mxcsr = capture.fnsave_for([1.0], 0x037F)
        regs = {r: 0 for r in capture.REG_ORDER}
        regs["eax"] = 0x09000000          # not mapped anywhere in the oracle address space
        regs["esp"] = self.emu.STACK_LO + self.emu.STACK_SIZE - 0x2000
        regs["eflags"] = 0x202
        cap = capture.Capture(func=addr, seq=0, regs=regs, fnsave=fnsave, mxcsr=mxcsr,
                              stack=b"\x00\x00\x00\x00", delta={}, heap=[])
        capture.write_capture(session_dir / f"{addr:08x}_000000.cap", cap)
        (session_dir / "session.json").write_text(json.dumps(
            {"exe_sha256": "", "created": "", "functions": [addr], "base": "base.bin", "notes": "badptr"}))
        sess = capture.open_session(session_dir)
        res = self._replay(addr, sess, spec)   # must not raise
        self.assertEqual(res["replay_cases"], 1)
        self.assertEqual(res["replay_invalid"], 1, res)
        self.assertEqual(res["replay_passed"], 0)
        self.assertTrue(any("0x09000000" in k or "unmapped" in k for k in res["replay_reasons"]),
                        res["replay_reasons"])

    def test_malformed_capture_is_invalid_not_crash(self):
        sess, spec = self._synth(CDECL, "malformed")
        caps = sess.caps_for(CDECL)
        bad = capture.read_capture(caps[0])
        bad.func = 0xDEADBEEF             # header func no longer matches the file / expected addr
        capture.write_capture(caps[0], bad)
        res = self._replay(CDECL, sess, spec)    # must not raise
        self.assertGreaterEqual(res["replay_invalid"], 1, res)
        self.assertTrue(any("malformed" in k for k in res["replay_reasons"]), res["replay_reasons"])


class ReplayGateTests(_ReplayBase):
    """The gate-fold helpers verify.check calls once emu_patch is applied (CLI --replay / spec
    replay=)."""

    def test_fold_keeps_pass_and_reports_replay(self):
        sess, spec = self._synth(CDECL, "fold_pass")
        rec = self.registry[CDECL]
        gen_gate = {"gate": "emu", "status": "pass", "passed": 200, "invalid": 0}
        folded = capture.fold_into_gate(gen_gate, self.gp4, self.dll, rec, spec, [sess],
                                        fpucw=0x037F, function_starts=self.function_starts)
        self.assertEqual(folded["status"], "pass")
        self.assertGreaterEqual(folded["replay_passed"], 1)
        self.assertEqual(folded["replay_invalid"], 0)

    def test_fold_fails_gate_on_replay_mismatch(self):
        from gp4re.emu import Impl
        sess, spec = self._synth(CDECL, "fold_fail")
        mutant = Impl(addr=CDECL, impl=self.registry[DATA].impl, name="mutant", spec=self.registry[CDECL].spec)
        gen_gate = {"gate": "emu", "status": "pass", "passed": 200, "invalid": 0}
        folded = capture.fold_into_gate(gen_gate, self.gp4, self.dll, mutant, spec, [sess],
                                        fpucw=0x037F, function_starts=self.function_starts)
        self.assertEqual(folded["status"], "fail")
        self.assertIn("replay case", folded["reason"])

    def test_fold_warns_when_session_lacks_the_function(self):
        # A session with no captures for this function must not look like replay evidence.
        sess, spec = self._synth(DATA, "fold_empty")        # captures DATA, not CDECL
        rec = self.registry[CDECL]
        gen_gate = {"gate": "emu", "status": "pass", "passed": 200, "invalid": 0}
        folded = capture.fold_into_gate(gen_gate, self.gp4, self.dll, rec,
                                        self._spec(CDECL), [sess],
                                        fpucw=0x037F, function_starts=self.function_starts)
        self.assertEqual(folded["replay_cases"], 0)
        self.assertTrue(any("no captures" in w for w in folded.get("warnings", [])), folded)

    def test_replay_only_gate_cases_zero(self):
        sess, spec = self._synth(DATA, "fold_only", count=40)
        rec = self.registry[DATA]
        gate = capture.replay_only_gate(self.gp4, self.dll, rec, spec, [sess],
                                        fpucw=0x037F, function_starts=self.function_starts)
        self.assertEqual(gate["gate"], "emu")
        self.assertEqual(gate["status"], "pass", gate)
        self.assertEqual(gate["cases"], 0)
        self.assertTrue(gate["replay_only"])
        self.assertGreaterEqual(gate["replay_passed"], 1)

    def test_replay_only_gate_reports_no_captures(self):
        sess, spec = self._synth(DATA, "empty_only")        # has DATA, asked for CDECL
        rec = self.registry[CDECL]
        gate = capture.replay_only_gate(self.gp4, self.dll, rec, self._spec(CDECL), [sess],
                                        fpucw=0x037F, function_starts=self.function_starts)
        self.assertNotEqual(gate["status"], "pass")
        self.assertIn("no replay captures", gate.get("reason", ""))


class T1rRule(unittest.TestCase):
    """_t1r_upgrade / t1r_evidence on synthetic gate/replay summaries (no emulation)."""

    def _gate(self, **kw):
        g = {"gate": "emu", "status": "inconclusive", "passed": 3, "invalid": 197,
             "invalid_reasons": {"fault": 150, "timeout": 47},
             "reason": "insufficient target-body coverage",
             "_seen": {"blocks": [1, 2], "branches": [[1, True]], "n_blocks": 4, "n_points": 1}}
        g.update(kw)
        return g

    def _rep(self, passed, gaps=0, reasons=None, extra=(0, 0, 0), other_invalid=0, fail=None):
        """passed/gaps: distinct real states; extra: (cases, passed, gaps) after a bridge or forward."""
        reasons = dict(reasons or {})
        if gaps:
            reasons.setdefault("unmapped read at 0x0332bd58 (eip 0x0042251d)", 0)
            reasons["unmapped read at 0x0332bd58 (eip 0x0042251d)"] += gaps
        if extra[2]:
            reasons["unmapped read at 0x0a332c89 (eip 0x0050d02a)"] = extra[2]
        rep = {"replay_cases": passed + gaps + other_invalid + extra[0], "replay_passed": passed + extra[1],
               "replay_invalid": gaps + other_invalid + extra[2], "replay_reasons": reasons, "replay_derived": 0,
               "replay_real": {"cases": passed + gaps + other_invalid, "passed": passed, "gaps": gaps},
               "replay_extra": {"cases": extra[0], "passed": extra[1], "gaps": extra[2]},
               "_seen": {"blocks": [3, 4], "branches": [[1, False]], "n_blocks": 4, "n_points": 1}}
        if fail:
            rep["replay_fail"] = fail
        return rep

    def test_clean_replay_upgrades(self):
        g = self._gate()
        capture._t1r_upgrade(g, self._rep(10))
        self.assertEqual((g["status"], g.get("tier")), ("pass", "T1r"))
        self.assertIn("10 distinct real states", g["note"])

    def test_capture_gaps_within_limit_upgrade_and_are_reported(self):
        g = self._gate()
        capture._t1r_upgrade(g, self._rep(47, gaps=2))
        self.assertEqual((g["status"], g.get("tier")), ("pass", "T1r"))
        self.assertIn("2 state(s) left out", g["note"])

    def test_too_many_capture_gaps_block(self):
        g = self._gate()
        capture._t1r_upgrade(g, self._rep(10, gaps=5))
        self.assertNotEqual(g["status"], "pass")

    def test_extra_cases_do_not_dilute_the_real_gap_limit(self):
        # review #2: 10 real passes + 10 real gaps must not pass because 90 forward cases passed
        g = self._gate()
        capture._t1r_upgrade(g, self._rep(10, gaps=10, extra=(90, 90, 0)))
        self.assertNotEqual(g["status"], "pass")

    def test_other_invalid_reasons_block(self):
        for why in ("c4/0040ce6e_000013.cap: timeout", "external: kernel32.dll!GetFileType",
                    "c4/x.cap: heap region 0x0e000000+0x1000 overlaps the emulator's own memory"):
            g = self._gate()
            capture._t1r_upgrade(g, self._rep(40, other_invalid=1, reasons={why: 1}))
            self.assertNotEqual(g["status"], "pass", why)

    def test_a_mismatch_blocks(self):
        g = self._gate()
        capture._t1r_upgrade(g, self._rep(40, fail={"case": "c4/x", "mismatch": "eax differs"}))
        self.assertNotEqual(g["status"], "pass")

    def test_extra_states_do_not_count_toward_the_minimum(self):
        g = self._gate()
        capture._t1r_upgrade(g, self._rep(capture.T1R_MIN - 3, extra=(500, 500, 0)))
        self.assertNotEqual(g["status"], "pass")
        g = self._gate()
        capture._t1r_upgrade(g, self._rep(capture.T1R_MIN, extra=(2, 2, 0)))
        self.assertEqual(g.get("tier"), "T1r")
        self.assertIn(f"T1r: {capture.T1R_MIN} distinct real states", g["note"])
        self.assertIn("2 more derived after a stubbed bridge or forward-simulated", g["note"])

    def test_too_few_states_block(self):
        g = self._gate()
        capture._t1r_upgrade(g, self._rep(capture.T1R_MIN - 1))
        self.assertNotEqual(g["status"], "pass")

    def test_unmodelled_imports_keep_the_in_game_check(self):
        # review #3: generated cases stopped by an unmodelled import keep pass-pending-runtime
        from gp4re.verify import _summary
        g = self._gate(invalid_reasons={"external: kernel32.dll!OutputDebugStringA": 50, "fault": 10})
        capture._t1r_upgrade(g, self._rep(20))
        self.assertEqual(g["status"], "inconclusive")
        self.assertEqual(g.get("tier"), "T1r")
        self.assertEqual(set(g["invalid_reasons"]), {"external: kernel32.dll!OutputDebugStringA"})
        res = _summary(0x401000, [{"gate": "shape", "status": "pass", "tier": "A"}, g])
        self.assertEqual(res["overall"], "pass-pending-runtime")


class ReplayBookkeeping(unittest.TestCase):
    """Pieces of the oracle review fixes that need no emulation."""

    def test_sessions_named_twice_count_once(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            s = root / "build" / "captures" / "s1"
            s.mkdir(parents=True)
            (s / "session.json").write_text(json.dumps({"functions": [], "base": "base.bin"}))
            self.assertEqual(len(capture.resolve_sessions("s1+s1+s1", root)), 1)

    def test_case_category(self):
        from types import SimpleNamespace as NS
        self.assertEqual(capture._case_category(NS()), "real")
        self.assertEqual(capture._case_category(NS(parent_key="p", forward=0, after_bridge=False)), "real")
        self.assertEqual(capture._case_category(NS(parent_key="p", forward=3, after_bridge=False)), "extra")
        self.assertEqual(capture._case_category(NS(parent_key="p", forward=0, after_bridge=True)), "extra")

    def test_stack_run_lo(self):
        heap = [(0x100000, 0x8000), (0x108000, 0x8000), (0x120000, 0x1000)]
        heap = [(va, bytes(n)) for va, n in heap]
        self.assertEqual(capture._stack_run_lo(heap, 0x10c000), 0x100000)
        self.assertEqual(capture._stack_run_lo(heap, 0x120800), 0x120000)
        self.assertIsNone(capture._stack_run_lo(heap, 0x200000))


if __name__ == "__main__":
    unittest.main(verbosity=2)
