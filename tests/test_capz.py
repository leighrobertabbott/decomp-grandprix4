"""capz::zlib (hook/src/capture.h), the encoder the hook uses for capture pages and heap
regions, must produce streams Python's zlib inflates to exactly the input."""
import random
import shutil
import struct
import subprocess
import sys
import unittest
import zlib
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(REPO))


class CapzTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        from gp4re.msvc import msvc_env
        try:
            env = msvc_env()
        except Exception as e:                      # no toolchain: nothing to test here
            raise unittest.SkipTest(f"MSVC unavailable: {e}")
        cls.out = REPO / "build" / "capz_test"
        cls.out.mkdir(parents=True, exist_ok=True)
        cl = shutil.which("cl", path=env.get("PATH") or env.get("Path"))
        exe = cls.out / "test_capz.exe"
        r = subprocess.run([cl, "/nologo", "/O2", "/EHsc", "/std:c++17", f"/Fe{exe}", f"/Fo{cls.out}\\",
                            str(REPO / "tests" / "native" / "test_capz.cpp")], env=env, capture_output=True, text=True)
        if r.returncode:
            raise AssertionError(r.stdout + r.stderr)
        cls.exe = exe

    def roundtrip(self, name, data):
        i, z = self.out / f"{name}.bin", self.out / f"{name}.z"
        i.write_bytes(data)
        p = subprocess.run([str(self.exe), str(i), str(z)], capture_output=True, text=True)
        self.assertEqual(p.returncode, 0, f"{name}: encoder exit {p.returncode}")
        blob = z.read_bytes()
        d = zlib.decompressobj()
        got = d.decompress(blob) + d.flush()
        self.assertTrue(d.eof and not d.unused_data, f"{name}: not one complete zlib stream")
        self.assertEqual(got, data, f"{name}: inflates to different bytes")
        self.assertLessEqual(len(blob), 2 + 5 * (len(data) // 65535 + 1) + len(data) + 4, f"{name}: longer than stored")
        return len(blob)

    def test_synthetic(self):
        rng = random.Random(1)
        cases = {"zeros4k": bytes(4096), "zeros32k": bytes(32768), "random4k": rng.randbytes(4096),
                 "random32k": rng.randbytes(32768), "text": (b"Grand Prix 4 " * 3000)[:32768], "empty": b"",
                 "one": b"\x01", "runs": bytes(rng.choice([0, 0, 0, 1, 255]) for _ in range(20000)),
                 "ramp": bytes(k & 0xFF for k in range(32768))}
        for name, data in cases.items():
            n = self.roundtrip(name, data)
            if name.startswith("zeros"):
                self.assertLess(n, 300, f"{name}: zeros should compress well ({n} bytes)")

    def test_game_pages(self):
        base = REPO / "build" / "captures" / "c1" / "base.bin"
        if not base.exists():
            self.skipTest("no captured session c1 (real game pages)")
        raw, o, pages = base.read_bytes(), 0, []
        while o < len(raw) and len(pages) < 1361:
            va, rl, cl = struct.unpack_from("<III", raw, o)
            o += 12
            pages.append(zlib.decompress(raw[o:o + cl]))
            o += cl
        tot_in = tot_out = 0
        for k in range(0, len(pages), 8):
            chunk = b"".join(pages[k:k + 8])           # 32 KB, the encoder's limit
            tot_in += len(chunk)
            tot_out += self.roundtrip(f"pages{k}", chunk)
        print(f"real image: {tot_in} -> {tot_out} bytes ({tot_out / tot_in:.3f})")


if __name__ == "__main__":
    unittest.main()
