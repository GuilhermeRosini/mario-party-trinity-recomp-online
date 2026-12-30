#!/usr/bin/env python3
"""Checks src/portuguese.h: every English text in it is still one a menu writes, none is there twice, and each
translation uses only parts its English has. Run from a checkout with the patches applied (tools/apply_runtime_patches.sh).

A menu's text may be put together in the code, so a text with parts is looked for piece by piece, and a piece may be of
several strings.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
MP3 = ROOT / "lib/mario-party-3-recomp"
PLACES = [ROOT / "src", MP3 / "src", MP3 / "lib/RecompFrontend/recompui", MP3 / "lib/RecompFrontend/recompinput",
          MP3 / "lib/mario-party-engine/src"]
STRING = r'"(?:[^"\\\n]|\\.)*"'


def join(literals):
    """The text of C++ string literals that stand one after the other."""
    return re.sub(r'\\(["\\n])', lambda m: {"n": "\n"}.get(m[1], m[1]), "".join(s[1:-1] for s in literals))


def writes(all_written, text):
    """Whether the menus write text: in one literal, or in several, each cut only where a literal ends and one starts."""
    reached = {0}
    for at in range(len(text)):
        if at not in reached:
            continue
        start = "\0" if at else ""
        if start + text[at:] in all_written:
            return True
        reached |= {end for end in range(at + 1, len(text)) if start + text[at:end] + "\0" in all_written}
    return False


def main():
    table = (ROOT / "src/portuguese.h").read_text(encoding="utf-8")
    run = rf"{STRING}(?:\s*{STRING})*"
    entries = [tuple(join(re.findall(STRING, side)) for side in pair)
               for pair in re.findall(rf"\{{\s*({run})\s*,\s*({run})\s*\}}", table)]
    written = []
    for place in PLACES:
        for path in sorted(place.rglob("*")):
            if path.suffix in (".cpp", ".h") and "RmlUi" not in path.parts and path.name != "portuguese.h":
                text = path.read_text(encoding="utf-8", errors="replace")
                written += [join(re.findall(STRING, m[0])) for m in re.finditer(run, text)]
    all_written = "\0" + "\0".join(written) + "\0"
    wrong, seen = [], set()
    for english, portuguese in entries:
        if english in seen:
            wrong.append(f"there twice: {english!r}")
        seen.add(english)
        pieces = english.split("{}")
        lost = [p for p in pieces if p and not writes(all_written, p)]
        if lost:
            wrong.append(f"no menu writes {lost[0]!r}: {english[:70]!r}")
        for part in re.findall(r"\{(\d)!?\}", portuguese):
            if int(part) > english.count("{}"):
                wrong.append(f"no part {part}: {english!r}")
    print(f"{len(entries)} texts, {len(wrong)} wrong")
    print("\n".join(wrong))
    return 1 if wrong else 0


if __name__ == "__main__":
    sys.exit(main())
