"""Draws the program's icon: the 1 2 3 and the TRINITY ribbon of the games' title, as src/logos.cpp draws them from
strokes. Nothing in it comes from a ROM: the title's MARIO PARTY does, so it is not here.

Usage: python3 tools/icon.py      (needs rsvg-convert)

    icons/icon.svg   the drawing
    icons/512.png    the launcher's thumbnail
    icons/app.ico    the executable's icon on Windows, in every size Explorer and the taskbar ask for
    icons/icon.bmp   the window's icon on Linux

tools/apply_runtime_patches.sh puts the last three over MP3's own, which the program is built with.
"""
import os
import struct
import subprocess
import zlib

ICONS = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "icons")

# src/logos.cpp's glyph(): polylines in a box 1 high, y down, and the advance.
GLYPHS = {
    "1": (0.46, [[(.08, .2), (.3, 0), (.3, 1)]]),
    "2": (0.62, [[(.04, .24), (.13, .07), (.3, 0), (.47, .07), (.55, .24), (.5, .42), (.04, 1), (.58, 1)]]),
    "3": (0.62, [[(.04, .12), (.2, 0), (.4, 0), (.54, .12), (.54, .32), (.4, .46), (.24, .46)],
                 [(.4, .46), (.57, .6), (.57, .84), (.42, 1), (.2, 1), (.03, .88)]]),
    "T": (0.62, [[(0, 0), (.6, 0)], [(.3, 0), (.3, 1)]]),
    "R": (0.62, [[(0, 1), (0, 0), (.38, 0), (.54, .12), (.54, .36), (.38, .5), (0, .5)], [(.3, .5), (.58, 1)]]),
    "I": (0.3, [[(.08, 0), (.08, 1)]]),
    "N": (0.62, [[(0, 1), (0, 0), (.56, 1), (.56, 0)]]),
    "Y": (0.64, [[(0, 0), (.3, .5), (.6, 0)], [(.3, .5), (.3, 1)]]),
}
DIGITS = {"1": "#e63228", "2": "#28a03c", "3": "#285adc"}


def text(word, cx, cy, height, gap):
    """Each letter's path, the word centred on (cx, cy)."""
    x = cx - (sum(GLYPHS[c][0] * height for c in word) + gap * (len(word) - 1)) / 2
    out = []
    for c in word:
        advance, lines = GLYPHS[c]
        out.append(" ".join("M" + " L".join(f"{x + px * height:.1f} {cy + (py - .5) * height:.1f}" for px, py in line)
                            for line in lines))
        x += advance * height + gap
    return out


def svg(small):
    """`small`: 1 2 3 alone, larger, where TRINITY could not be read."""
    height, gap, cy = (112, 12, 128) if small else (100, 11, 98)
    digits = text("123", 126, cy, height, gap)
    width, rim, edge = height * (.3 if small else .28), height * .055, height * .025
    every = " ".join(digits)
    layers = [f'<path d="{every}" stroke="#46140a" stroke-width="{width + 2 * (rim + edge):.1f}"/>',
              f'<path d="{every}" stroke="#fff" stroke-width="{width + 2 * rim:.1f}"/>']
    layers += [f'<path d="{d}" stroke="{DIGITS[c]}" stroke-width="{width:.1f}"/>' for c, d in zip("123", digits)]
    ribbon = ""
    if not small:
        letters = " ".join(text("TRINITY", 128, 203, 29, 7))
        ribbon = f"""<g>
<path d="M44 189 H4 L18 210 L4 232 H44 Z M212 189 H252 L238 210 L252 232 H212 Z" fill="#820c18"/>
<rect x="26" y="177" width="204" height="52" rx="10" fill="#ffde6e"/>
<rect x="30" y="181" width="196" height="44" rx="7" fill="#cd202a"/>
<g fill="none" stroke-linecap="round" stroke-linejoin="round">
<path d="{letters}" stroke="#5a1400" stroke-width="13"/>
<path d="{letters}" stroke="#fff082" stroke-width="8.6"/>
</g>
</g>
"""
    return f"""<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 256 256" width="256" height="256">
<defs><radialGradient id="sky" cx=".5" cy=".4" r=".75"><stop offset="0" stop-color="#8fdcf5"/><stop offset="1" stop-color="#1d4fa8"/></radialGradient></defs>
<rect x="6" y="6" width="244" height="244" rx="46" fill="url(#sky)" stroke="#0b1640" stroke-width="8"/>
<g transform="rotate(-10 128 {cy})" fill="none" stroke-linecap="round" stroke-linejoin="round">
{chr(10).join(layers)}
</g>
{ribbon}</svg>
"""


def png(drawing, size):
    return subprocess.run(["rsvg-convert", "-w", str(size), "-h", str(size)], input=drawing.encode(),
                          stdout=subprocess.PIPE, check=True).stdout


def pixels(data):
    """An 8-bit RGBA PNG's rows."""
    at, packed = 8, b""
    while at < len(data):
        length, kind = struct.unpack(">I4s", data[at:at + 8])
        body = data[at + 8:at + 8 + length]
        if kind == b"IHDR":
            w, h, depth, colour = struct.unpack(">IIBB", body[:10])
            assert (depth, colour) == (8, 6)
        elif kind == b"IDAT":
            packed += body
        at += length + 12
    raw, rows, before = zlib.decompress(packed), [], bytes(w * 4)
    for y in range(h):
        how, row = raw[y * (w * 4 + 1)], bytearray(raw[y * (w * 4 + 1) + 1:(y + 1) * (w * 4 + 1)])
        for i in range(w * 4):
            a, b, c = row[i - 4] if i >= 4 else 0, before[i], before[i - 4] if i >= 4 else 0
            p = a + b - c
            near = min((abs(p - a), 0, a), (abs(p - b), 1, b), (abs(p - c), 2, c))[2]
            row[i] = (row[i] + (0, a, b, (a + b) // 2, near)[how]) & 255
        rows.append(bytes(row))
        before = row
    return rows


def bitmap(data, size):
    """An .ico's image: a header, the pixels from the bottom up, and an empty mask."""
    body = b"".join(bytes(row[i + k] for i in range(0, len(row), 4) for k in (2, 1, 0, 3))
                    for row in reversed(pixels(data)))
    return struct.pack("<IiiHHIIiiII", 40, size, size * 2, 1, 32, 0, 0, 0, 0, 0, 0) + body + bytes((size + 31) // 32 * 4 * size)


def main():
    large, small = svg(False), svg(True)
    def write(name, data):
        with open(os.path.join(ICONS, name), "wb") as f:
            f.write(data)
    write("icon.svg", large.encode())
    write("512.png", png(large, 512))
    # MP3's icon.bmp's layout: 128x128, 32 bits with alpha, a V4 header.
    rows = pixels(png(large, 128))
    body = b"".join(bytes(row[i + k] for i in range(0, len(row), 4) for k in (2, 1, 0, 3)) for row in reversed(rows))
    header = struct.pack("<IiiHHIIiiII4I", 108, 128, 128, 1, 32, 3, len(body), 2835, 2835, 0, 0,
                         0xFF0000, 0xFF00, 0xFF, 0xFF000000).ljust(108, b"\0")
    write("icon.bmp", b"BM" + struct.pack("<IHHI", 122 + len(body), 0, 0, 122) + header + body)
    sizes = [16, 24, 32, 48, 64, 128, 256]
    # Bitmaps, not PNGs: each size then takes the same bytes whatever it shows, and src/shortcut.cpp writes the player's
    # own over them.
    images = [bitmap(png(small if size < 48 else large, size), size) for size in sizes]
    entries, at = b"", 6 + 16 * len(sizes)
    for size, image in zip(sizes, images):
        entries += struct.pack("<BBBBHHII", size % 256, size % 256, 0, 0, 1, 32, len(image), at)
        at += len(image)
    write("app.ico", struct.pack("<HHH", 0, 1, len(sizes)) + entries + b"".join(images))


main()
