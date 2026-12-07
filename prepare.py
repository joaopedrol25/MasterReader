"""Convert UTF-8 text to packed monochrome pages before compiling."""
from pathlib import Path
import textwrap
from PIL import Image, ImageDraw, ImageFont

font = ImageFont.truetype("consola.ttf" if Path("C:/Windows/Fonts/consola.ttf").exists()
                          else "DejaVuSansMono.ttf", 16)
width = int(220 / font.getlength("M"))
pages = []
for section in Path("book.txt").read_text(encoding="utf-8-sig").split("\n---\n"):
    lines = []
    for line in section.splitlines():
        lines.extend(textwrap.wrap(line, width) or [""])
    pages.extend(lines[i:i+14] for i in range(0, len(lines), 14))
if not 1 <= len(pages) <= 48:
    raise ValueError("Use a sample of 1 to 48 pages")
out = ["static const unsigned char pages[][9600] = {"]
for n, lines in enumerate(pages, 1):
    image = Image.new("1", (240, 320))
    pen = ImageDraw.Draw(image)
    for i, line in enumerate(lines):
        pen.text((10, 6 + i*20), line, font=font, fill=1)
    pen.line((10, 289, 229, 289), fill=1)
    pen.text((10, 294), f"MasterReader    {n}/{len(pages)}", font=font, fill=1)
    image.save(f"preview-{n}.png")
    data = image.tobytes()
    assert len(data) == 9600
    out.append("{")
    for start in range(0, len(data), 30):
        out.append(",".join(map(str, data[start:start+30])) + ",")
    out.append("},")
Path("main/pages.h").write_text("\n".join(out + ["};"]), encoding="ascii")
print(len(pages), "pages generated")
