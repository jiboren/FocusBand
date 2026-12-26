"""Use only synthetic, in-memory examples and temporary files."""
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from sensor_report import ecg_summary, motion_counts, report
from sensors import ROOT, PROFILES, SOURCES, prepare, bare_project

OLD = "[ECG] t=2000 wifi=1 samples=500 errors=1 missed=2 maxDt=8 adc=1 loPlus=0"
END = "[ECG] t=62000 wifi=1 samples=15498 errors=2 missed=3 maxDt=8 adc=1 loPlus=0"
NEW = [OLD + " lastErr=3 leads=10 clipped=5", END + " lastErr=263 leads=12 clipped=6"]


class Reports(unittest.TestCase):
    def test_motion(self):
        counts = motion_counts(["M,1", "06:30 -> M,?", "ms=1 status=ready motion=0 active=0/26"])
        self.assertEqual(counts, {"0": 1, "1": 1, "?": 1})
        for invalid in (["M,2"], ["No data"], ["motion=11"]):
            with self.assertRaises(ValueError):
                motion_counts(invalid)

    def test_ecg(self):
        data = ecg_summary(NEW, 1)
        self.assertEqual(data, dict(elapsed=60000, samples=14998, errors=1, missed=1,
                                    maxDt=8, leads=2, clipped=1, lastErr=263))
        legacy = ecg_summary([OLD, END], 1)
        self.assertIsNone(legacy["leads"])
        self.assertIsNone(legacy["lastErr"])
        no_error = ecg_summary([NEW[0], NEW[1].replace("errors=2", "errors=1")], 1)
        self.assertIsNone(no_error["lastErr"])

    def test_rollover(self):
        lines = [OLD.replace("t=2000", "t=4294967196"), END.replace("t=62000", "t=59900")]
        self.assertEqual(ecg_summary(lines, 1)["elapsed"], 60000)

    def test_bad_capture(self):
        for lines in ([OLD], [OLD, OLD], [END, OLD], [OLD, NEW[1]],
                      [OLD, "FocusLink wristband booting...", END], [OLD, END + " t=12"],
                      [OLD, END.replace("wifi=1", "wifi=0")], [OLD, END.replace("errors=2", "")],
                      [NEW[0], NEW[1].replace("leads=12", "leads=16666")]):
            with self.assertRaises(ValueError):
                ecg_summary(lines, 1)

    def test_private_lines_and_encoding(self):
        with TemporaryDirectory() as out:
            path = Path(out) / "日志.txt"
            path.write_text("AP password secret\n" + "\n".join(NEW), encoding="utf-16")
            args = SimpleNamespace(still=None, moving=None, wifi_off=None, wifi_on=path, web=None)
            text = report(args)
            self.assertNotIn("secret", text)
            self.assertNotIn(str(path), text)
            self.assertIn("14998", text)
            self.assertIn("60.000", text)

    def test_sketches(self):
        with TemporaryDirectory() as out:
            for mode in PROFILES:
                prepare(Path(out), mode)
            files = list(Path(out).glob("*/SensorCheck/SensorCheck.ino"))
            self.assertEqual(len(files), len(PROFILES))
            enabled = []
            for path in files:
                sketch = path.read_text(encoding="utf-8")
                self.assertTrue(all((path.parent / header).exists() for header in SOURCES))
                selected = [m for m in PROFILES if f"bool {m.upper()} = true;" in sketch]
                self.assertEqual(len(selected), 1)
                enabled.extend(selected)
            self.assertCountEqual(enabled, PROFILES)

    def test_bare_copy(self):
        main = ROOT / "FocusLink/BoardConfig.h"
        original = main.read_bytes()
        with TemporaryDirectory() as out:
            ino = bare_project(Path(out))
            self.assertEqual(ino.name, "FocusLink.ino")
            self.assertTrue(ino.is_file() and (ino.parent / "WebPage.h").exists())
            config = (ino.parent / "BoardConfig.h").read_text(encoding="utf-8")
            for key in ("PPG", "ENV", "ECG"):
                self.assertIn("#define FOCUSLINK_ENABLE_" + key + " 0", config)
            for key in ("IMU", "WIFI"):
                self.assertIn("#define FOCUSLINK_ENABLE_" + key + " 1", config)
            self.assertEqual(original, main.read_bytes())


if __name__ == "__main__":
    unittest.main()
