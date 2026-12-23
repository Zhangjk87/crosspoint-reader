#!/usr/bin/env python3
"""Draws 480x800 sample pages from built .cpfont files, one column per family.

Usage: python tools/custom_fonts/preview.py --fonts OUTPUT_DIR --out preview.png [--size 13] [--zoom]
"""

import argparse
from pathlib import Path

from PIL import Image, ImageDraw

from build_fonts import SIZES, read_glyphs

TEXT = """听从自己的军队，而西德军的新任将领恰好是个忠君的。
齐南华脑子抽抽的疼，他不能把自己的性命放在周幽州百年不发一次的善心上，他要自救！
圣旨是一定要宣的，身边就是宋德裕，此人也是个榆木脑袋忠君的，他若不宣，等回长安他定会禀告圣上，那他回了长安就是一个死！
可若宣了，依照周幽州对新妇的看重，万一新妇一恼，或是周幽州自己也不高兴了，他回程途中还是难逃一死。
齐南华盯着桌上的茶水，一言不发，心思急转。
宋德裕见齐侍郎不说话，看向窗外。"""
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
