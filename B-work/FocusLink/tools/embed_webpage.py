#!/usr/bin/env python3
"""Embed a standalone HTML page into Arduino WebPage.h.

Usage:
  python tools/embed_webpage.py web/index.html firmware/FocusLink/WebPage.h
  python tools/embed_webpage.py web/index.html WebPage.h   # repo/sketch-root layout
"""
from pathlib import Path
import sys


def main() -> int:
    if len(sys.argv) != 3:
        print(__doc__)
        return 2
    src = Path(sys.argv[1])
    dst = Path(sys.argv[2])
    html = src.read_text(encoding="utf-8")
    # The delimiter must not occur in the page source.
    delim = "FOCUSLINKHTML"
    if f"){delim}\"" in html:
        raise SystemExit("HTML contains the raw-string delimiter; choose another one.")
    header = (
        "#ifndef FOCUSLINK_WEBPAGE_H\n"
        "#define FOCUSLINK_WEBPAGE_H\n\n"
        "#include <Arduino.h>\n\n"
        "// Generated from web/index.html by tools/embed_webpage.py. Do not edit here.\n"
        f"static const char FOCUSLINK_WEB_PAGE[] PROGMEM = R\"{delim}(\n"
        f"{html}"
        f"\n){delim}\";\n\n"
        "#endif // FOCUSLINK_WEBPAGE_H\n"
    )
    dst.write_text(header, encoding="utf-8")
    print(f"embedded {src} -> {dst} ({dst.stat().st_size} bytes)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
