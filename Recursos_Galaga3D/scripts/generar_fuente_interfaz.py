"""Prepara las letras que usa el HUD con la fuente incluida en el proyecto."""

from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

fonts = Path(__file__).resolve().parents[1] / "fonts"
font = ImageFont.truetype(str(fonts / "VeraBd.ttf"), 48)
cell = 64
baseline = 50
left_margin = 5
cap_height = -font.getbbox("H", anchor="ls")[1]
mask = Image.new("L", (16 * cell, 16 * cell))
draw = ImageDraw.Draw(mask)
advances = []
for code in range(256):
    letter = chr(code)
    advances.append(round(font.getlength(letter)) if letter.isprintable() else 0)
    if letter.isprintable():
        x = (code % 16) * cell + left_margin
        y = (code // 16) * cell + baseline
        draw.text((x, y), letter, font=font, fill=255, anchor="ls")

# Con RGB blanco incluso en el margen transparente, los mipmaps conservan el
# color de los trazos finos cuando se proyecta la interfaz a menor tamaño.
atlas = Image.new("RGBA", mask.size, "white")
atlas.putalpha(mask)
atlas.save(fonts / "interfaz.png", optimize=True)
with (fonts / "interfaz.txt").open("w", encoding="ascii", newline="\n") as metrics:
    metrics.write(f"{cell} {baseline} {left_margin} {cap_height}\n")
    for start in range(0, len(advances), 16):
        metrics.write(" ".join(map(str, advances[start:start + 16])) + "\n")

# La portada necesita más detalle que los contadores. Renderizamos el
# título a mayor tamaño y recortamos los márgenes antes de guardarlo.
title = "GALAGA 3D"
display_font = ImageFont.truetype(str(fonts / "VeraBd.ttf"), 184)
left, top, right, bottom = display_font.getbbox(title)
padding = 4
title_mask = Image.new("L", (right - left + 2 * padding, bottom - top + 2 * padding))
ImageDraw.Draw(title_mask).text((padding - left, padding - top), title, font=display_font, fill=255)
title_image = Image.new("RGBA", title_mask.size, "white")
title_image.putalpha(title_mask)
title_image.save(fonts / "titulo.png", optimize=True)
