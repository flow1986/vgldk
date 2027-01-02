#!/usr/bin/env python3
"""Generate the manual's sprite reference sheets directly from the game data."""

import argparse
import re
from html import escape
from pathlib import Path


HERE = Path(__file__).resolve().parent
PLAY = HERE.parent.parent / "play"


def initializer(source, name):
    match = re.search(r"\b" + re.escape(name) + r"\s*(?:\[[^\]]+\])+\s*=\s*\{", source)
    if not match:
        raise ValueError(f"initializer not found: {name}")
    start = match.end() - 1
    depth = 0
    for pos in range(start, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if not depth:
                return source[start:pos + 1]
    raise ValueError(f"unclosed initializer: {name}")


def sprite_rows(source, name, count):
    data = initializer(source, name)
    data = re.sub(r"/\*.*?\*/|//[^\n]*", "", data, flags=re.S)
    rows = re.findall(r"\{([^{}]+)\}", data)
    if not rows:
        rows = [data.strip()[1:-1]]
    result = []
    for row in rows:
        values = row.split(",")
        if len(values) != 8 or not all(re.fullmatch(r"\s*0x[0-9a-fA-F]{1,2}\s*", v) for v in values):
            raise ValueError(f"invalid sprite row in {name}: {row}")
        result.append([int(value, 16) for value in values])
    if len(result) != count:
        raise ValueError(f"{name}: expected {count} sprites, found {len(result)}")
    return result


def names(source, name, count):
    data = initializer(source, name)
    result = re.findall(r'\{\s*"([A-Z0-9]+)"', data)
    if len(result) != count:
        raise ValueError(f"{name}: expected {count} names, found {len(result)}")
    return result


def header(height, title, description):
    return [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="180mm" height="{height * 0.15:g}mm" viewBox="0 0 1200 {height}">',
        f"<title>{escape(title)}</title>",
        f"<desc>{escape(description)}</desc>",
        '<rect width="100%" height="100%" fill="white"/>',
        '<g font-family="DejaVu Sans, Arial, sans-serif" fill="#111">',
    ]


def text(x, y, value, size=24, anchor="start", weight="normal", color="#111"):
    return (f'<text x="{x}" y="{y}" font-size="{size}" text-anchor="{anchor}" '
            f'font-weight="{weight}" fill="{color}">{escape(value)}</text>')


def sprite(x, y, rows, scale):
    pixels = []
    for row, bits in enumerate(rows):
        for col in range(8):
            if bits & (0x80 >> col):
                pixels.append(f'<rect x="{x + col * scale}" y="{y + row * scale}" '
                              f'width="{scale}" height="{scale}"/>')
    return '<g fill="#111" shape-rendering="crispEdges">' + "".join(pixels) + "</g>"


def finish(parts):
    return "\n".join(parts + ["</g>", "</svg>", ""])


def buildings(rows):
    parts = header(1140, "Gebäude nach Epoche",
                   "Alle 32 Gebäude-Sprites. Sterne markieren Gebäude vor ihrer Verfügbarkeit.")
    parts += [text(35, 50, "GEBÄUDE NACH EPOCHE", 34, weight="bold"),
              text(35, 85, "Original-Sprites, 8 × 8 Pixel; schwarz = gesetztes Pixel", 22)]
    columns = ["BURG", "MINE", "FABRIK", "LABOR"]
    for col, name in enumerate(columns):
        parts.append(text(380 + col * 215, 132, name, 25, "middle", "bold"))
    for epoch in range(8):
        y = 155 + epoch * 109
        parts.append(text(36, y + 53, f"Epoche {epoch + 1}", 26, weight="bold"))
        for col in range(4):
            x = 340 + col * 215
            parts.append(sprite(x, y, rows[epoch * 4 + col], 10))
            if epoch + 1 < (1, 4, 5, 6)[col]:
                parts.append(text(x + 92, y + 48, "*", 32, weight="bold"))
    parts += [
        text(35, 1060, "* Vor Verfügbarkeit: Sprite vorhanden, Gebäude im Spiel noch nicht baubar.", 21),
        text(35, 1095, "Mine ab Epoche 4, Fabrik ab 5, Labor ab 6; Burg ab Spielbeginn.", 21),
    ]
    return finish(parts)


def troops(man, rows, items):
    parts = header(1130, "Truppen-Sprites",
                   "MANN und je eine eindeutige Sprite-Grafik für jede der 24 Waffen.")
    parts += [text(35, 50, "TRUPPEN-SPRITES", 34, weight="bold"),
              text(35, 85, "Original-Sprites, 8 × 8 Pixel; ein Grafikplatz je Waffe", 22)]
    parts += [sprite(556, 125, man, 10), text(596, 225, "MANN", 22, "middle", "bold")]
    for epoch in range(8):
        y = 270 + epoch * 105
        parts.append(text(35, y + 50, f"Epoche {epoch + 1}", 22, weight="bold"))
        for col in range(3):
            index = epoch * 3 + col
            x = 220 + col * 300
            parts.append(sprite(x, y, rows[index], 9))
            parts.append(text(x + 90, y + 50, f"SLOT {index + 1}", 16, weight="bold"))
            parts.append(text(x + 155, y + 50, items[index], 20, weight="bold"))
    return finish(parts)


def weapons(items):
    parts = header(1030, "Waffen und Sprite-Slots",
                   "Alle 24 Waffen mit ihrem je eigenen Sprite-Platz in der Reihenfolge des Spiels.")
    parts += [text(35, 50, "WAFFEN UND SPRITE-SLOTS", 34, weight="bold"),
              text(35, 85, "Die Slots sind lückenlos und jeder Waffenname belegt genau einen Platz.", 22)]
    for col in range(3):
        parts.append(text(225 + col * 325, 128, f"SLOT / WAFFE {col + 1}", 25, weight="bold"))
    for epoch in range(1, 9):
        y = 155 + (epoch - 1) * 105
        parts.append(text(35, y + 27, f"Epoche {epoch}", 22, weight="bold"))
        for col in range(3):
            x = 225 + col * 325
            index = (epoch - 1) * 3 + col
            parts.append(text(x, y + 27, f"{index + 1:02}  {items[index]}", 23, weight="bold"))
    parts.append(text(35, 1005, "Slot 1 ist die erste Waffe, Slot 24 die letzte; kein Slot wird wiederverwendet.", 21))
    return finish(parts)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="check files without writing")
    args = parser.parse_args()
    draw = (PLAY / "draw.c").read_text(encoding="utf-8")
    tables = (PLAY / "tables.c").read_text(encoding="utf-8")
    images = {
        "gebaeude.svg": buildings(sprite_rows(draw, "building_sprites", 32)),
        "truppen.svg": troops(
            sprite_rows(draw, "man_sprite", 1)[0],
            sprite_rows(draw, "weapon_sprites", 24),
            names(tables, "weapons", 24)),
        "waffen-zuordnung.svg": weapons(names(tables, "weapons", 24)),
    }
    for filename, image in images.items():
        path = HERE / filename
        if args.check:
            if not path.exists() or path.read_text(encoding="utf-8") != image:
                raise SystemExit(f"out of date: {path}")
            print(f"OK {path}")
        else:
            path.write_text(image, encoding="utf-8", newline="\n")
            print(f"Wrote {path}")


if __name__ == "__main__":
    main()
