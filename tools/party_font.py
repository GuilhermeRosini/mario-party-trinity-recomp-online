"""Draws the font of the menus' titles and large texts: angular capitals like the games' logo has, with the accents of
Portuguese. The letters are drawn here, point by point; nothing in them comes from a ROM. src/party_letters.cpp colours
them. A lower case letter is a smaller capital, a little askew.

Usage: python3 tools/party_font.py      -> fonts/PartyLetters.ttf

tools/apply_runtime_patches.sh puts it among MP3's assets, which the program is built with.
"""
import math
import os
import struct

OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "fonts", "PartyLetters.ttf")
EM, CAP = 1000, 700   # font units; a capital is 100 high below
GAP = 15              # between two letters, which their outlines fill


def points(text):
    return [tuple(float(v) for v in p.split(",")) for p in text.split()]


# Outlines on a box 100 high, y up: the first is the letter, the ones after "/" are holes; "+" starts another piece.
SHAPES = {
    "A": "0,4 22,97 58,100 76,0 49,0 46,17 30,18 27,3 / 35,38 40,64 45,37",
    "B": "0,0 0,100 44,100 63,84 61,62 51,53 69,40 67,14 46,0 / 27,80 27,63 38,65 38,77 / 27,42 27,21 41,24 42,38",
    "C": "18,0 0,26 2,76 22,100 54,100 70,79 49,63 41,74 32,72 27,60 28,38 34,27 43,28 50,40 70,26 54,0",
    "D": "0,0 0,100 40,100 69,74 69,28 42,0 / 28,74 28,26 36,27 42,38 42,62 37,72",
    "E": "0,0 0,100 60,100 58,76 28,75 28,62 53,63 51,41 28,40 28,25 61,27 63,0",
    "F": "0,0 2,100 61,100 58,75 29,74 29,59 53,60 51,36 28,35 28,0",
    "G": "18,0 0,26 2,76 22,100 56,100 70,80 49,65 41,74 32,72 27,60 28,38 35,26 45,27 46,36 37,36 38,57 72,57 70,16 54,0",
    "H": "0,0 2,100 29,100 28,64 46,64 46,100 73,98 74,0 46,0 46,38 28,38 28,0",
    "I": "0,0 3,100 31,98 30,0",
    "J": "0,29 23,40 28,27 36,28 38,38 38,100 66,100 66,28 48,0 18,0",
    "K": "0,0 0,100 28,100 28,65 46,100 77,91 51,54 79,10 53,0 28,38 28,0",
    "L": "0,0 2,100 30,100 29,28 60,29 58,0",
    "M": "0,0 10,100 36,100 49,72 62,100 88,98 98,0 70,0 67,46 50,16 33,46 29,0",
    "N": "0,0 2,100 28,100 48,52 48,100 74,98 74,0 48,0 27,46 27,0",
    "O": "22,0 0,28 2,74 24,100 56,98 78,72 76,26 54,0 / 28,60 38,70 50,60 49,40 38,31 29,40",
    "P": "0,0 0,100 42,100 67,82 65,50 44,33 28,31 28,0 / 28,77 40,74 41,62 28,54",
    "Q": "22,0 0,28 2,74 24,100 56,98 78,72 76,34 70,23 83,8 64,-12 49,0 / 28,60 38,70 50,60 49,40 38,31 29,40",
    "R": "0,0 0,100 44,100 68,84 66,54 53,44 76,11 51,0 28,34 28,0 / 28,78 41,75 42,63 28,56",
    "S": "0,21 20,38 30,25 42,26 42,36 8,52 2,80 20,100 54,100 68,80 48,65 40,76 30,74 31,66 64,52 70,22 52,0 16,0",
    "T": "0,72 1,98 77,100 76,73 53,72 51,0 23,0 25,72",
    "U": "0,100 28,98 28,38 35,27 42,38 44,100 71,100 71,28 52,0 20,0 1,28",
    "V": "0,96 28,100 39,42 50,100 78,96 54,0 24,0",
    "W": "0,98 27,100 34,42 43,84 61,84 70,42 77,100 104,98 90,0 61,0 52,40 43,0 14,0",
    "X": "0,90 26,100 39,72 52,100 78,90 56,51 80,8 54,0 40,28 26,0 0,10 24,51",
    "Y": "0,86 25,100 40,68 56,100 82,87 54,42 53,0 25,0 26,42",
    "Z": "0,98 66,100 66,74 36,27 68,28 66,0 0,0 0,26 30,73 2,73",
    "0": "18,0 0,24 2,76 20,100 48,100 66,76 66,24 48,0 / 27,64 33,73 40,64 40,36 33,27 27,36",
    "1": "8,0 10,63 0,60 0,81 20,100 38,100 37,0",
    "2": "0,0 0,24 36,60 35,74 28,76 22,64 0,71 14,100 50,100 66,80 62,54 38,27 67,28 67,0",
    "3": "0,20 20,37 28,25 38,27 39,38 20,42 20,60 36,62 36,73 26,75 20,65 0,78 16,100 50,100 64,82 62,60 54,52 67,40 66,16 48,0 16,0",
    "4": "36,0 36,17 0,17 0,39 25,100 53,100 29,40 36,40 36,60 63,62 63,40 73,39 73,18 63,17 63,0",
    "5": "0,18 18,37 28,25 38,28 38,42 28,46 4,40 6,100 62,100 60,75 30,74 30,66 50,66 67,50 66,18 48,0 16,0",
    "6": "18,0 0,24 2,70 24,100 54,100 65,83 46,69 36,76 28,65 50,66 68,48 66,18 48,0 / 28,42 38,45 42,36 38,24 29,27",
    "7": "0,74 0,100 65,100 65,76 41,0 12,0 34,73",
    "8": "16,0 0,18 0,38 10,52 2,64 4,84 20,100 48,100 64,84 66,64 58,52 68,38 68,18 52,0 / 27,77 40,77 41,64 27,64 / 27,40 41,40 42,24 27,24",
    ".": "0,0 1,28 28,27 27,0",
    ",": "4,0 2,28 30,28 29,6 14,-18 0,-13 9,0",
    ":": "0,6 1,34 28,33 27,6 + 0,52 1,80 28,79 27,52",
    ";": "4,6 2,34 30,34 29,12 14,-12 0,-7 9,6 + 3,52 4,80 31,79 30,52",
    "!": "4,38 0,100 32,100 27,37 + 1,0 2,27 29,26 28,0",
    "?": "18,34 19,52 36,64 36,74 28,76 21,64 0,72 14,100 50,100 65,82 63,56 45,44 44,34 + 17,0 18,26 45,25 44,0",
    "'": "4,60 0,100 26,100 20,60",
    '"': "4,60 0,100 24,100 19,60 + 34,60 30,100 54,100 49,60",
    "-": "0,36 1,61 42,62 41,37",
    "\u2013": "0,36 1,61 56,62 55,37",
    "\u2014": "0,36 1,61 80,62 79,37",
    "_": "0,-16 0,4 62,4 62,-16",
    "/": "0,-6 32,106 56,100 25,-10",
    "\\": "56,-6 24,106 0,100 31,-10",
    "|": "0,-10 0,106 22,106 22,-10",
    "(": "20,-8 0,24 0,76 20,108 40,98 26,72 26,28 40,2",
    ")": "20,-8 40,24 40,76 20,108 0,98 14,72 14,28 0,2",
    "[": "0,-8 0,106 40,106 40,86 24,86 24,12 40,12 40,-8",
    "]": "40,-8 40,106 0,106 0,86 16,86 16,12 0,12 0,-8",
    "<": "0,42 0,58 50,90 58,68 30,50 58,32 50,10",
    ">": "58,42 58,58 8,90 0,68 28,50 0,32 8,10",
    "+": "0,38 0,61 23,62 24,86 46,86 46,62 69,61 69,38 46,38 45,14 23,14 23,38",
    "=": "0,58 1,78 58,79 57,58 + 0,22 1,42 58,43 57,22",
    "*": "24,40 22,58 4,50 0,68 18,74 6,90 20,100 30,86 40,100 54,90 42,74 60,68 56,50 38,58 36,40",
    "%": "2,0 50,100 72,96 25,-4 + 0,72 4,96 28,97 31,72 16,60 + 46,24 50,42 72,42 76,18 62,2",
    "&": "18,0 0,20 2,42 16,54 8,70 14,90 28,100 50,100 62,84 58,66 44,54 52,44 60,54 80,46 68,28 82,10 62,-4 50,8 40,0 / 30,78 38,79 38,70 32,64 / 28,38 37,25 28,24",
    "#": "10,0 14,22 0,22 2,42 17,42 19,58 6,58 8,78 22,78 26,100 46,100 42,78 52,78 56,100 76,100 72,78 84,78 82,58 69,58 67,42 80,42 78,22 64,22 60,0 40,0 44,22 34,22 30,0 / 37,42 47,42 49,58 39,58",
    "@": "24,-4 0,24 0,76 24,104 70,104 92,80 92,30 74,18 38,18 26,34 26,66 40,80 66,80 66,40 74,42 74,74 62,86 32,86 18,70 18,32 32,14 72,14 72,-4 / 44,60 44,40 50,40 50,60",
    "$": "0,21 20,38 30,25 42,26 42,36 8,52 2,80 20,98 26,112 46,112 52,98 68,80 48,65 40,76 30,74 31,66 64,52 70,22 52,2 46,-12 26,-12 20,2",
    "\u2026": "0,0 1,26 26,25 25,0 + 36,0 37,26 62,25 61,0 + 72,0 73,26 98,25 97,0",
    "\u2022": "10,30 0,42 1,58 12,70 28,69 38,57 37,42 27,30",
    "\u00d7": "0,70 16,84 32,66 48,84 64,70 48,51 64,32 48,18 32,36 16,18 0,32 16,51",
    "~": "0,40 6,64 24,70 42,58 56,68 62,46 42,34 22,46",
    "^": "0,64 20,100 40,100 60,64 38,62 30,76 22,62",
    "`": "0,98 26,104 34,76 16,74",
    "{": "44,-8 18,-2 16,34 0,48 16,64 18,100 44,106 46,86 38,80 38,58 28,48 38,38 38,18 46,12",
    "}": "2,-8 28,-2 30,34 46,48 30,64 28,100 2,106 0,86 8,80 8,58 18,48 8,38 8,18 0,12",
    "\u00b0": "10,60 0,70 0,90 10,100 32,100 42,90 42,70 32,60 / 17,84 25,84 25,76 17,76",
}
SHAPES["9"] = None  # a 6 on its head
SAME = {"\u2018": "'", "\u2019": "'", "\u201c": '"', "\u201d": '"', "\u00a0": " ", "\u2212": "-", "\u00ba": "\u00b0"}
# Over a letter, from the middle of its top; the cedilla from the middle of its foot.
MARKS = {
    "acute": "-12,6 2,34 28,30 8,5", "grave": "12,6 -2,34 -28,30 -8,5",
    "circumflex": "-31,5 -10,32 10,32 31,5 10,4 0,14 -10,4", "tilde": "-32,6 -26,27 -11,33 6,22 20,31 31,14 11,3 -8,13 -20,4",
    "diaeresis": "-28,6 -27,28 -5,27 -6,6 + 6,6 7,28 29,27 28,6", "ring": "-14,4 -14,28 14,28 14,4",
    "cedilla": "-8,4 -8,-10 2,-14 -12,-20 -8,-34 16,-28 22,-12 12,-4 12,4",
}
ACCENTED = {
    "acute": "A\u00c1 E\u00c9 I\u00cd O\u00d3 U\u00da Y\u00dd", "grave": "A\u00c0 E\u00c8 I\u00cc O\u00d2 U\u00d9",
    "circumflex": "A\u00c2 E\u00ca I\u00ce O\u00d4 U\u00db", "tilde": "A\u00c3 O\u00d5 N\u00d1",
    "diaeresis": "A\u00c4 E\u00cb I\u00cf O\u00d6 U\u00dc", "ring": "A\u00c5", "cedilla": "C\u00c7",
}


def area(c):
    return sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(c, c[1:] + c[:1])) / 2


def turned(c, solid):
    """TrueType fills by winding: a letter's outline goes clockwise, a hole's the other way."""
    return c if (area(c) < 0) == solid else c[::-1]


def shape(text):
    out = []
    for piece in text.split("+"):
        solid, *holes = piece.split("/")
        out.append(turned(points(solid), True))
        out += [turned(points(h), False) for h in holes]
    return out


def moved(contours, f):
    return [[f(x, y) for x, y in c] for c in contours]


def width(contours):
    return max(x for c in contours for x, _ in c)


def glyphs():
    big = {c: shape(s) for c, s in SHAPES.items() if s}
    big["9"] = moved(big["6"], lambda x, y: (68 - x, 100 - y))
    out = dict(big)

    def small(c, contours, scale=.86):
        lean = math.radians((-3, 2.5, 0, 3, -2)[ord(c) % 5])
        middle = width(contours) / 2
        def f(x, y):
            x, y = (x - middle) * scale, (y - 50) * scale
            return (x * math.cos(lean) - y * math.sin(lean) + middle * scale, x * math.sin(lean) + y * math.cos(lean) + 50 * scale)
        return moved(contours, f)

    for c in "ABCDEFGHIJKLMNOPQRSTUVWXYZ":
        out[c.lower()] = small(c, big[c])
    for name, pairs in ACCENTED.items():
        for base, whole in (tuple(p) for p in pairs.split()):
            mark = shape(MARKS[name])
            for letter, contours, high in ((whole, moved(big[base], lambda x, y: (x, y * .88)), 88), (whole.lower(), small(base, big[base], .8), 80)):
                middle = width(contours) / 2
                foot = name == "cedilla"
                out[letter] = contours + moved(mark, lambda x, y: (x * .95 + middle, y * .95 + (0 if foot else high)))
    for c, like in SAME.items():
        if like != " ":
            out[c] = out[like]
    return out


def table(fmt, *values):
    return struct.pack(">" + fmt, *values)


def ttf(shapes):
    k = CAP / 100
    names = sorted(shapes)
    order, codes = [None, None], {0x20: 1, 0xA0: 1}   # .notdef and the space
    for c in names:
        codes[ord(c)] = len(order)
        order.append(shapes[c])
    order[0] = shape("0,0 0,100 60,100 60,0 / 16,16 44,16 44,84 16,84")
    glyf, loca, hmtx, most, contours_most = b"", [0], b"", 0, 0
    box = [0, 0, 0, 0]
    for g in order:
        if g is None:
            hmtx += table("Hh", 300, 0)
            loca.append(len(glyf))
            continue
        side = GAP / 2 * k
        low = min(x for c in g for x, _ in c)
        pts = [[(round((x - low) * k + side), round(y * k)) for x, y in c] for c in g]
        flat = [p for c in pts for p in c]
        x0, y0 = min(p[0] for p in flat), min(p[1] for p in flat)
        x1, y1 = max(p[0] for p in flat), max(p[1] for p in flat)
        box = [min(box[0], x0), min(box[1], y0), max(box[2], x1), max(box[3], y1)]
        data, end = table("hhhhh", len(pts), x0, y0, x1, y1), -1
        for c in pts:
            end += len(c)
            data += table("H", end)
        data += table("H", 0) + b"\x01" * len(flat)
        for axis in (0, 1):
            last = 0
            for p in flat:
                data += table("h", p[axis] - last)
                last = p[axis]
        glyf += data + b"\0" * (-len(data) % 4)
        loca.append(len(glyf))
        hmtx += table("Hh", round(x1 + side), x0)
        most, contours_most = max(most, len(flat)), max(contours_most, len(pts))
    # cmap, format 4: a segment for each run of codes whose glyphs run too.
    runs = []
    for code in sorted(codes):
        if runs and runs[-1][1] == code - 1 and codes[code] - code == runs[-1][2]:
            runs[-1][1] = code
        else:
            runs.append([code, code, codes[code] - code])
    runs.append([0xFFFF, 0xFFFF, 1])
    n = len(runs)
    power = 2 ** int(math.log2(n))
    sub = table("HHHH", n * 2, power * 2, int(math.log2(power)), (n - power) * 2)
    sub += b"".join(table("H", r[1]) for r in runs) + table("H", 0) + b"".join(table("H", r[0]) for r in runs)
    sub += b"".join(table("H", r[2] & 0xFFFF) for r in runs) + bytes(2 * n)
    cmap = table("HHHHI", 0, 1, 3, 1, 12) + table("HHH", 4, len(sub) + 6, 0) + sub
    words = {1: "Party Letters", 2: "Bold", 3: "Party Letters Bold", 4: "Party Letters Bold", 5: "Version 1.0", 6: "PartyLetters-Bold"}
    records, text = b"", b""
    for i, s in words.items():
        raw = s.encode("utf-16-be")
        records += table("HHHHHH", 3, 1, 0x409, i, len(raw), len(text))
        text += raw
    up, down = 900, 200
    os2 = table("HhHHHhhhhhhhhhhh", 4, 500, 700, 5, 0, 650, 600, 0, 75, 650, 600, 0, 350, 50, 300, 0) + bytes(10)
    os2 += table("IIII", 3, 0, 0, 0) + b"MPTO" + table("HHH", 0x20, 0x20, max(codes)) + table("hhhHH", up, -down, 0, up, down)
    os2 += table("II", 1, 0) + table("hhHHH", 600, CAP, 0, 0x20, 1)
    tables = {
        b"OS/2": os2, b"cmap": cmap, b"glyf": glyf,
        b"head": table("IIIIHHqqhhhhHHhhh", 0x10000, 0x10000, 0, 0x5F0F3CF5, 3, EM, 0, 0, *box, 1, 8, 2, 1, 0),
        b"hhea": table("IhhhHhhhhhhhhhhhH", 0x10000, up, -down, 0, 1000, 0, 0, box[2], 1, 0, 0, 0, 0, 0, 0, 0, len(order)),
        b"hmtx": hmtx, b"loca": b"".join(table("I", v) for v in loca),
        b"maxp": table("IHHHHHHHHHHHHHH", 0x10000, len(order), most, contours_most, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0),
        b"name": table("HHH", 0, len(words), 6 + len(records)) + records + text,
        b"post": table("IIhhIIIII", 0x30000, 0, -100, 50, 0, 0, 0, 0, 0),
    }
    def checksum(b):
        b += b"\0" * (-len(b) % 4)
        return sum(struct.unpack(f">{len(b) // 4}I", b)) & 0xFFFFFFFF
    count = len(tables)
    power = 2 ** int(math.log2(count))
    head = table("IHHHH", 0x10000, count, power * 16, int(math.log2(power)), (count - power) * 16)
    at, directory, body = 12 + 16 * count, b"", b""
    for tag, data in tables.items():
        if tag == b"head":
            place = at + len(body)
        directory += tag + table("III", checksum(data), at + len(body), len(data))
        body += data + b"\0" * (-len(data) % 4)
    font = bytearray(head + directory + body)
    font[place + 8:place + 12] = table("I", (0xB1B0AFBA - checksum(bytes(font))) & 0xFFFFFFFF)
    return bytes(font)


with open(OUT, "wb") as f:
    f.write(ttf(glyphs()))
