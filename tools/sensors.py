"""Prepare a copy of a FocusLink project or run A's hardware-free tests."""
import argparse
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SOURCES = ("Sensors.h", "Sensors.cpp", "Motion.h", "Ecg.h", "EcgHistory.h",
           "Optical.h", "MaxBus.h", "MaxFifo.h", "SensorStatus.h")
PROFILES = ("green", "purple", "ecg", "motion")


def fresh_sketch(parent, name):
    # Keep edits to any existing Arduino sketches untouched.
    if parent is not None:
        parent.mkdir(parents=True, exist_ok=True)
    sketch = Path(tempfile.mkdtemp(prefix="FocusLink-", dir=parent)) / name
    sketch.mkdir()
    return sketch


def bare_project(parent):
    """Keep display, touch, Wi-Fi, timer and IMU. Never change the shared sketch."""
    sketch = fresh_sketch(parent, "FocusLink")
    for source in (ROOT / "FocusLink").iterdir():
        if source.is_file() and source.suffix in (".ino", ".h", ".cpp", ".yaml"):
            shutil.copyfile(source, sketch / source.name)
    config = sketch / "BoardConfig.h"
    text = config.read_text(encoding="utf-8")
    for field, value in (("PPG", 0), ("ENV", 0), ("ECG", 0), ("IMU", 1), ("WIFI", 1)):
        key = "#define FOCUSLINK_ENABLE_" + field
        text, n = re.subn("^" + key + r"[ \t]+[01]\b", f"{key} {value}", text, flags=re.M)
        if n != 1:
            raise ValueError("Unexpected board configuration for " + field)
    config.write_text(text, encoding="utf-8")
    return sketch / "FocusLink.ino"


def prepare(parent, profile="green"):
    if profile not in PROFILES:
        raise ValueError("Unknown sensor profile")
    sketch = fresh_sketch(parent, "SensorCheck")
    for name in SOURCES:
        shutil.copyfile(ROOT / "FocusLink" / name, sketch / name)
    ino = sketch / "SensorCheck.ino"
    text = (ROOT / "SensorCheck" / ino.name).read_text(encoding="utf-8")
    for mode in PROFILES:
        key = "constexpr bool " + mode.upper() + " = "
        text, n = re.subn(re.escape(key) + "(?:true|false);",
                          key + ("true;" if mode == profile else "false;"), text)
        if n != 1:
            raise ValueError("Unexpected sketch template for " + mode)
    ino.write_text(text, encoding="utf-8")
    return ino


def test():
    compiler = shutil.which("g++") or shutil.which("clang++")
    if not compiler:
        raise SystemExit("Install g++ or clang++ for host tests. Sketch preparation needs only Python.")
    with tempfile.TemporaryDirectory(prefix="focuslink-test-") as work:
        for name in ("ecg", "history", "optical", "fifo", "motion", "driver", "status"):
            binary = Path(work) / (name + ".exe")
            includes = ["-I" + str(ROOT / "tests/a_host")] if name == "driver" else []
            subprocess.run([compiler, "-std=c++11", "-O2", "-Wall", "-Wextra", "-Werror",
                            *includes, str(ROOT / "tests" / (name + ".cpp")), "-o", str(binary)], check=True)
            if name == "driver":
                for mode in ("bare", "setup", "tasks", "runtime"):
                    subprocess.run([str(binary), mode], check=True)
            else:
                subprocess.run([str(binary)], check=True)
        binary = Path(work) / "sensor_http.exe"
        subprocess.run([compiler, "-std=c++17", "-I" + str(ROOT / "tests"),
                        str(ROOT / "tests/sensor_http.cpp"), str(ROOT / "FocusLink/StudyManager.cpp"),
                        "-o", str(binary)], check=True)
        empty, online = map(json.loads, subprocess.check_output([str(binary)]).splitlines())
        assert empty["boot"] == online["boot"] and empty["motion"]["status"] == "waiting"
        assert empty["ecg"]["status"] == empty["environment"]["status"] == "disabled"
        assert empty["ppg"]["status"] == "waiting" and online["ppg"]["status"] == "ready"
        assert online["ppg"]["id"] == 21 and online["ppg"]["samples"] == 100
        assert online["ppg"]["pulseValid"] and not online["ppg"]["spo2Valid"]
        assert set(online) == {"boot", "timestampMs", "motion", "ppg", "environment", "ecg"}
        assert "pulseRate" not in online["ppg"] and "raw" not in online["ecg"]
    subprocess.run([sys.executable, "-B", str(ROOT / "tests/test_sensor_report.py")], check=True)
    print("PASS: 8 C++ suites + local reporting tests (synthetic samples and mocks only).")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    commands = cli.add_subparsers(dest="command", required=True)
    build = commands.add_parser("sketch", help="Copy the sketch and A's sources into a fresh directory")
    build.add_argument("--output", type=Path, help="Parent directory (default: system temp)")
    build.add_argument("--profile", choices=PROFILES, default="green", help="Enable one driver only")
    bare = commands.add_parser("bare", help="Copy the full ABC project with external modules disabled")
    bare.add_argument("--output", type=Path, help="Parent directory (default: system temp)")
    commands.add_parser("test", help="Run synthetic tests with g++ or clang++")
    args = cli.parse_args()
    if args.command == "sketch":
        print(prepare(args.output, args.profile).resolve())
    elif args.command == "bare":
        print(bare_project(args.output).resolve())
    else:
        test()
