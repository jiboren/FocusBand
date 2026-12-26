"""Run the ABC host checks without a serial device or Arduino installation."""
from pathlib import Path
from tempfile import TemporaryDirectory
import os
import shutil
import subprocess as sp
import sys

HERE = Path(__file__).resolve().parent
SKETCH = HERE.parents[1] / 'FocusLink'
CXX = shutil.which('g++') or shutil.which('clang++')
if not CXX:
    sys.exit('Install g++ or clang++ with C++17 support.')
if not __debug__:
    sys.exit('Run the tests without -O so all assertions execute.')


def build(folder, name, sources, flags=()):
    target = folder / (name + ('.exe' if os.name == 'nt' else ''))
    sp.run([CXX, '-std=c++17', '-I', str(HERE / 'host'), '-I', str(SKETCH),
            *flags, str(HERE / (name + '.cpp')), str(SKETCH / 'StudyManager.cpp'),
            *[str(SKETCH / src) for src in sources], '-o', str(target)], check=True)
    return str(target)


with TemporaryDirectory(prefix='focuslink-') as tmp:
    folder = Path(tmp)
    log = folder / 'responses.jsonl'
    http = build(folder, 'http', [])
    with log.open('wb') as out:
        sp.run([http], stdout=out, check=True)
    sp.run([sys.executable, str(HERE / 'verify.py'), str(log)], check=True)
    display = build(folder, 'display',
                    ['CST816S.cpp', 'DEV_Config.cpp', 'LCD_1in28.cpp', 'GUI_Paint.cpp',
                     'font8.cpp', 'font12.cpp', 'font16.cpp', 'font20.cpp', 'font24.cpp'],
                    ['-DFOCUSLINK_ENABLE_ECG=1', '-DFOCUSLINK_ENABLE_ENV=1'])
    sp.run([display, *sys.argv[1:]], check=True)
