"""Chạy mọi test không cần màn hình: phần lõi (C) và các lời hứa (Python). Linux cần Wine.

    python tools/check.py
"""

import subprocess
import sys
from pathlib import Path

from build import FLAGS, ROOT, tool


def main() -> int:
    exe = ROOT / "build" / "test_core.exe"
    exe.parent.mkdir(exist_ok=True)
    core = sorted(str(p) for p in (ROOT / "src" / "core").glob("*.c"))
    flags = [f for f in FLAGS if f != "-municode"]
    subprocess.run([tool("gcc"), *flags, "-mconsole", str(ROOT / "tests" / "test_core.c"), *core,
                    "-static", "-o", str(exe)], check=True)
    wine = [] if sys.platform == "win32" else ["wine"]
    bad = subprocess.run([*wine, str(exe)], cwd=ROOT, check=False).returncode
    bad |= subprocess.run([sys.executable, "-m", "unittest", "discover", "-s", str(Path(ROOT, "tests"))],
                          check=False).returncode
    return bad


if __name__ == "__main__":
    sys.exit(main())
