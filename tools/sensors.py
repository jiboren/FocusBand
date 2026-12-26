"""Prepare a standalone Arduino sketch or run A's hardware-free C++ tests."""
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SOURCES = ("Sensors.h", "Sensors.cpp", "Motion.h", "Ecg.h", "EcgHistory.h",
           "Optical.h", "MaxBus.h", "MaxFifo.h")


def prepare(parent):
    # Always create a new directory, preserving changes to prior bench copies.
    if parent is not None:
        parent.mkdir(parents=True, exist_ok=True)
    sketch = Path(tempfile.mkdtemp(prefix="FocusLink-", dir=parent)) / "SensorCheck"
    sketch.mkdir()
    for name in SOURCES:
        shutil.copyfile(ROOT / "FocusLink" / name, sketch / name)
    ino = sketch / "SensorCheck.ino"
    shutil.copyfile(ROOT / "SensorCheck" / ino.name, ino)
    print(ino.resolve())


def test():
    compiler = shutil.which("g++") or shutil.which("clang++")
    if not compiler:
        raise SystemExit("Install g++ or clang++ for host tests. Sketch preparation needs only Python.")
    with tempfile.TemporaryDirectory(prefix="focuslink-test-") as work:
        for name in ("ecg", "history", "optical", "fifo", "motion"):
            binary = Path(work) / (name + ".exe")
            subprocess.run([compiler, "-std=c++11", "-O2", "-Wall", "-Wextra", "-Werror",
                            str(ROOT / "tests" / (name + ".cpp")), "-o", str(binary)], check=True)
            subprocess.run([str(binary)], check=True)
    print("PASS: 5 host suites (synthetic samples and mocks only).")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    commands = cli.add_subparsers(dest="command", required=True)
    build = commands.add_parser("sketch", help="Copy the sketch and A's sources into a fresh directory")
    build.add_argument("--output", type=Path, help="Parent directory (default: system temp)")
    commands.add_parser("test", help="Run synthetic tests with g++ or clang++")
    args = cli.parse_args()
    if args.command == "sketch":
        prepare(args.output)
    else:
        test()
