#!/usr/bin/env python3
"""Regenerate the optional Manrope atlas; does not change the pixel default."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
root = Path(__file__).resolve().parents[1]
font = ImageFont.truetype(str(root / 'third_party/manrope/Manrope.ttf'), 42)
font.set_variation_by_axes([550])
data, advances = [], []
for code in [*range(32, 127), *range(160, 256)]:
    image = Image.new('L', (48, 60))
    ImageDraw.Draw(image).text((0, -9), chr(code), font=font, fill=255)
    data.extend(image.tobytes())
    advances.append(min(47, round(font.getlength(chr(code)))))
header = '/* Manrope, SIL OFL 1.1. Generated glyph coverage at 42px. */\n'
header += 'static const unsigned char smooth_advance[]={' + ','.join(map(str, advances)) + '};\n'
header += 'static const unsigned char smooth_alpha[]={' + ','.join(map(str, data)) + '};\n'
(root / 'src/smooth_font.h').write_text(header)
