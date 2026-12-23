#!/usr/bin/env python3
"""Draws 480x800 sample pages from built .cpfont files, one column per family.

Usage: python tools/custom_fonts/preview.py --fonts OUTPUT_DIR --out preview.png [--size 13] [--zoom]
"""

import argparse
from pathlib import Path

from PIL import Image, ImageDraw

from build_fonts import SIZES, read_glyphs

TEXT = """雪下到第三天，青石镇的路终于断了。
沈砚把最后一块门板装上，回头看了一眼柜台后的油灯。灯芯只剩小半截，火苗一跳一跳，照得墙上的影子忽大忽小。
“今晚不会有客人了。”他自言自语。
话音刚落，门外就响起了敲门声。三声，不急不缓，像是早就知道屋里有人。
沈砚没有立刻应声。青石镇三面环山，唯一的官道已经被雪封死，这个时候，谁能走到这里来？
“掌柜的，”门外的人开口了，“借一碗热茶。”"""
NO_START = "，。、；：？！”’》〉」』】）…—"
LEVELS = [255, 170, 85, 0]
WIDTH, HEIGHT, MARGIN = 480, 800, 16


def lines_of(paragraph, per_line):
    while len(paragraph) > per_line:
        cut = per_line
        while cut > 1 and paragraph[cut] in NO_START:
            cut -= 1
        yield paragraph[:cut]
        paragraph = paragraph[cut:]
    yield paragraph


def draw_page(path, pixels):
    glyphs = read_glyphs(path)
    page = Image.new("L", (WIDTH, HEIGHT), 255)
    ImageDraw.Draw(page).text((MARGIN, 8), f"{path.parent.name}  {pixels} px", fill=0, font_size=18)
    put = page.load()
    per_line = (WIDTH - 2 * MARGIN) // pixels
    baseline, rows, count = MARGIN + 30 + pixels, 0, 0
    for paragraph in TEXT.splitlines():
        for line in lines_of(paragraph, per_line):
            pen = MARGIN
            for char in line:
                w, h, advance, left, top, bits = glyphs[ord(char)]
                for i in range(w * h):
                    level = bits[i // 4] >> (6 - 2 * (i % 4)) & 3
                    x, y = round(pen) + left + i % w, baseline - top + i // w
                    if level and 0 <= x < WIDTH and 0 <= y < HEIGHT:
                        put[x, y] = LEVELS[level]
                pen += advance
            baseline += round(pixels * 1.48)
            rows += 1
            count += len(line)
        baseline += round(pixels * 0.6)
    print(f"{path.stem}: {per_line} characters per line, {rows} lines, {count} characters, "
          f"ends at {baseline - round(pixels * 2.08)} of {HEIGHT} px")
    return page


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--fonts", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--size", type=int, choices=SIZES, default=13)
    parser.add_argument("--zoom", action="store_true", help="enlarge the first lines three times")
    args = parser.parse_args()
    pages = [draw_page(p, SIZES[args.size]) for p in sorted(args.fonts.glob(f"*/*_{args.size}.cpfont"))]
    if args.zoom:
        crops = [page.crop((0, 0, 250, 125)).resize((1000, 500), Image.NEAREST) for page in pages]
        sheet = Image.new("L", (1000, 510 * len(crops)), 128)
        for i, crop in enumerate(crops):
            sheet.paste(crop, (0, 510 * i))
    else:
        sheet = Image.new("L", ((WIDTH + 10) * len(pages), HEIGHT), 128)
        for i, page in enumerate(pages):
            sheet.paste(page, ((WIDTH + 10) * i, 0))
    sheet.save(args.out)


if __name__ == "__main__":
    main()
