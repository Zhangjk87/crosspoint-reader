#!/usr/bin/env python3
"""Builds the Chinese A/B font packs for the X4 Pro as .cpfont files.

Upstream's converter sizes fonts in whole points, which skips 26 and 28 px. This
wrapper renders at exact pixel sizes, applies a darkening gamma before the 2-bit
quantization, and checks that every required character has ink.

On the reader the sizes appear as points: 12 = 26 px, 13 = 27 px, 14 = 28 px.
Sizes 8 and 10 are for titles and menus: without them Chinese in the status bar
and the lists shows as replacement symbols (see docs/sd-card-fonts.md).

Usage: python tools/custom_fonts/build_fonts.py --src FONT_DIR --out OUTPUT_DIR
"""

import argparse
import concurrent.futures
import contextlib
import io
import json
import struct
import sys
import unicodedata
import urllib.request
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "lib/EpdFont/scripts"))

import fontconvert_sdcard as fc  # noqa: E402

UNIHAN_URL = "https://www.unicode.org/Public/17.0.0/ucd/Unihan.zip"
SIZES = {8: 17, 10: 21, 12: 26, 13: 27, 14: 28}  # point label -> pixels
GAMMA = 1.45
FALLBACK = "SourceHanSansSC-VF.ttf"
FALLBACK_WEIGHT = 500

# family -> (source file, wght axis value or None, use the auto-hinter)
FAMILIES = {
    "Hei-Source460": ("SourceHanSansSC-VF.ttf", 460, True),
    "Hei-Source500": ("SourceHanSansSC-VF.ttf", 500, True),
    "Hei-Neo": ("LXGWNeoXiHei.ttf", None, True),
    "Kai-Screen": ("LXGWWenKaiScreen.ttf", None, True),
    "Kai-Medium": ("LXGWWenKai-Medium.ttf", None, True),
}


def gbk_characters():
    """All GBK characters; GB2312 is a subset."""
    found = set()
    for lead in range(0x81, 0xFF):
        for trail in range(0x40, 0xFF):
            with contextlib.suppress(UnicodeDecodeError):
                found.add(ord(bytes((lead, trail)).decode("gbk")))
    return found


def standard_characters(src):
    """通用规范汉字表 (8,105 characters), from the Unihan kTGH property."""
    cache = src / "tgh.json"
    if not cache.exists():
        with urllib.request.urlopen(UNIHAN_URL) as response:
            archive = zipfile.ZipFile(io.BytesIO(response.read()))
        found = set()
        for name in archive.namelist():
            for line in archive.read(name).decode("utf-8").splitlines():
                if "\tkTGH\t" in line:
                    found.add(int(line.split("\t")[0][2:], 16))
        cache.write_text(json.dumps(sorted(found)))
    result = set(json.loads(cache.read_text()))
    assert len(result) == 8105, f"expected 8105 standard characters, found {len(result)}"
    return result


def required_characters(src):
    punctuation = set(map(ord, "，。、；：？！…—·～「」『』《》〈〉【】〔〕〖〗（）［］｛｝“”‘’％￥"))
    return gbk_characters() | standard_characters(src) | punctuation | set(range(0x21, 0x7F))


def merge_intervals(codepoints):
    intervals = []
    for cp in sorted(codepoints):
        if intervals and intervals[-1][1] == cp - 1:
            intervals[-1][1] = cp
        else:
            intervals.append([cp, cp])
    return [tuple(pair) for pair in intervals]


def instance(src, work, filename, weight):
    """Returns the font to rasterize: the source file, or one weight of a variable font."""
    if weight is None:
        return src / filename
    target = work / f"{Path(filename).stem}-{weight}.ttf"
    if not target.exists():
        from fontTools.ttLib import TTFont
        from fontTools.varLib.instancer import instantiateVariableFont

        font = instantiateVariableFont(TTFont(src / filename), {"wght": weight})
        font.save(target)
    return target


class DarkenedSlot:
    """A FreeType glyph slot whose coverage went through the gamma table."""

    class Bitmap:
        def __init__(self, bitmap, table):
            self.rows, self.width, self.pitch = bitmap.rows, bitmap.width, bitmap.pitch
            self.buffer = bytes(bitmap.buffer).translate(table)

    def __init__(self, slot, table):
        self.bitmap = self.Bitmap(slot.bitmap, table)
        self.linearHoriAdvance = slot.linearHoriAdvance
        self.bitmap_left, self.bitmap_top = slot.bitmap_left, slot.bitmap_top


def build(family, font, fallback, label, pixels, gamma, autohint, intervals, output):
    import freetype

    table = bytes(round(255 * (value / 255) ** (1 / gamma)) for value in range(256))
    pack, kerning = fc._pack_loaded_glyph, fc.extract_kerning_fonttools
    fc._pack_loaded_glyph = lambda slot, offset, cp: pack(DarkenedSlot(slot, table), offset, cp)
    fc.extract_kerning_fonttools = lambda path, cps, _ppem: kerning(path, cps, float(pixels))
    freetype.Face.set_char_size = lambda face, *_: face.set_pixel_sizes(0, pixels)
    path = output / family / f"{family}_{label}.cpfont"
    log = io.StringIO()
    try:
        with contextlib.redirect_stderr(log):
            fc.generate_cpfont_multistyle(
                {0: str(font)}, label, intervals, str(path), force_autohint=autohint,
                fallback_style_fonts={0: str(fallback)}, shaping=False)
    finally:
        fc._pack_loaded_glyph, fc.extract_kerning_fonttools = pack, kerning
    return path


def read_glyphs(path):
    """codepoint -> (width, height, advance, left, top, bitmap) of a one-style .cpfont."""
    data = Path(path).read_bytes()
    _, intervals, count, _, _, _, left, right, lcls, rcls, ligatures, offset, _ = struct.unpack(
        "<B3xIIBhhHHBBBII", data[32:64])
    glyph_at = offset + intervals * 12
    bitmap_at = glyph_at + count * 16 + (left + right) * 3 + lcls * rcls + ligatures * 8
    glyphs = {}
    for i in range(intervals):
        start, end, first = struct.unpack_from("<III", data, offset + i * 12)
        for cp in range(start, end + 1):
            w, h, advance, x, y, size, at = struct.unpack_from("<BBHhhH2xI", data, glyph_at + (first + cp - start) * 16)
            glyphs[cp] = (w, h, advance / 16, x, y, data[bitmap_at + at:bitmap_at + at + size])
    return glyphs


def missing_characters(path, required):
    """Required characters without a visible glyph."""
    glyphs = read_glyphs(path)
    blank = {cp for cp in required if unicodedata.category(chr(cp)) in ("Zs", "Cf", "Cc", "Co", "Cn")}
    return sorted(cp for cp in required - blank if cp not in glyphs or not any(glyphs[cp][5]))


def run(job):
    required, *arguments = job
    path = build(*arguments)
    return path, missing_characters(path, required)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--src", type=Path, required=True, help="folder with the downloaded source fonts")
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--family", action="append", choices=FAMILIES, help="build only this family (repeatable)")
    parser.add_argument("--size", type=int, action="append", choices=SIZES, help="build only this size (repeatable)")
    parser.add_argument("--gamma", type=float, default=GAMMA)
    parser.add_argument("--jobs", type=int, default=6)
    args = parser.parse_args()

    work = args.out / "ttf"
    work.mkdir(parents=True, exist_ok=True)
    required = required_characters(args.src)
    preset = {cp for start, end in fc.resolve_intervals("builtin,cjk,symbols") for cp in range(start, end + 1)}
    intervals = merge_intervals(required | preset)
    fallback = instance(args.src, work, FALLBACK, FALLBACK_WEIGHT)
    jobs = []
    for family in args.family or FAMILIES:
        filename, weight, autohint = FAMILIES[family]
        font = instance(args.src, work, filename, weight)
        jobs += [(required, family, font, fallback, label, pixels, args.gamma, autohint, intervals, args.out)
                 for label, pixels in SIZES.items() if not args.size or label in args.size]

    failed = False
    with concurrent.futures.ProcessPoolExecutor(args.jobs) as pool:
        for path, missing in pool.map(run, jobs):
            print(f"{path.name}: {path.stat().st_size / 1e6:.1f} MB, {len(missing)} of {len(required)} missing"
                  + (": " + " ".join(f"U+{cp:04X}" for cp in missing[:20]) if missing else ""), flush=True)
            failed |= bool(missing)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
