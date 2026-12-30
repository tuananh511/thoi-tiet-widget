"""Cắt font Inter còn chữ Latin và tiếng Việt, ba độ đậm, để nhúng vào .exe.

Chỉ chạy lại khi cần thêm ký tự hay đổi độ đậm; kết quả đã nằm sẵn trong src/res/fonts.

    pip install fonttools
    python tools/make_font.py "Inter[opsz,wght].ttf"     # lấy ở github.com/google/fonts, thư mục ofl/inter
"""

import sys
from pathlib import Path

from fontTools import subset
from fontTools.ttLib import TTFont
from fontTools.varLib import instancer

OUT = Path(__file__).resolve().parents[1] / "src" / "res" / "fonts"
CHARS = [*range(0x20, 0x7F), *range(0xA0, 0x180), 0x1A0, 0x1A1, 0x1AF, 0x1B0, *range(0x1EA0, 0x1EFA),
         0x2013, 0x2014, 0x2018, 0x2019, 0x201C, 0x201D, 0x2026, 0x2082, 0x2083]
# Tên họ riêng cho từng độ đậm: Windows khỏi tự làm đậm giả, và không lẫn với Inter đã cài trên máy.
STYLES = [("light", "ThoiTiet Light", 32, 300), ("text", "ThoiTiet Text", 14, 400), ("bold", "ThoiTiet Semibold", 14, 600)]


def main(source: str) -> None:
    for file, family, opsz, weight in STYLES:
        font = instancer.instantiateVariableFont(TTFont(source), {"opsz": opsz, "wght": weight})
        options = subset.Options(layout_features=[], hinting=False, name_IDs=[0, 13, 14], notdef_outline=True)
        cut = subset.Subsetter(options)
        cut.populate(unicodes=CHARS)
        cut.subset(font)
        name = font["name"]
        for key, value in ((1, family), (2, "Regular"), (3, family), (4, family), (6, family.replace(" ", ""))):
            name.setName(value, key, 3, 1, 0x409)
        font["OS/2"].usWeightClass = 400
        font["OS/2"].fsSelection = 0x40
        font["head"].macStyle = 0
        out = OUT / f"{file}.ttf"
        font.save(out)
        print(f"{out.name}: {out.stat().st_size / 1024:.0f} KB, {len(font.getGlyphOrder())} ký tự")


if __name__ == "__main__":
    main(sys.argv[1])
