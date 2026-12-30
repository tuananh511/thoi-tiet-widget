"""Build ThoiTiet.exe. Chỉ cần Python 3 và gcc của mingw-w64, không cần thư viện nào.

    python tools/build.py            # dist/ThoiTiet.exe
    python tools/build.py --sim      # build/ThoiTietSim.exe, nói chuyện với máy chủ giả
"""

import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "src"
FLAGS = ["-std=gnu11", "-Os", "-Wall", "-Wextra", "-municode",
         "-ffunction-sections"]
LINK = ["-static", "-s", "-Wl,--gc-sections", "-lgdi32", "-ladvapi32"]


def tool(name: str) -> str:
    for candidate in (f"x86_64-w64-mingw32-{name}", name):
        if shutil.which(candidate):
            return candidate
    sys.exit(f"Không tìm thấy {name}. Windows: cài MSYS2 hoặc w64devkit. "
             "Ubuntu: apt install gcc-mingw-w64-x86-64")


def version() -> str:
    return re.search(r'APP_VERSION "(.+?)"', (SRC / "version.h").read_text(encoding="utf-8"))[1]


def build(sim: bool = False) -> Path:
    out = ROOT / ("build/ThoiTietSim.exe" if sim else "dist/ThoiTiet.exe")
    out.parent.mkdir(exist_ok=True)
    res = ROOT / "build" / "app.o"
    res.parent.mkdir(exist_ok=True)
    comma = ",".join(version().split(".") + ["0"])
    subprocess.run([tool("windres"), f"-DVER_COMMA={comma}", "app.rc", "-O", "coff", "-o", str(res)],
                   cwd=SRC / "res", check=True)
    files = sorted(str(p) for p in SRC.rglob("*.c"))
    subprocess.run([tool("gcc"), *FLAGS, *(["-DSIM"] if sim else []), "-mwindows", *files, str(res),
                    *LINK, "-o", str(out)], check=True)
    print(f"{out.relative_to(ROOT).as_posix()}: {out.stat().st_size / 1024:.0f} KB, phiên bản {version()}")
    return out


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8")
    build("--sim" in sys.argv)
