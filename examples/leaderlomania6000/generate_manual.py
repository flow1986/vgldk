#!/usr/bin/env python3
"""Render ANLEITUNG.md and its local illustrations as a printable PDF."""

from pathlib import Path
import re

import markdown
from weasyprint import CSS, HTML


ROOT = Path(__file__).resolve().parent
REPOSITORY = (
    "https://github.com/flow1986/vgldk/blob/master/examples/leaderlomania6000/"
)


def main():
    body = markdown.markdown(
        (ROOT / "ANLEITUNG.md").read_text(encoding="utf-8"),
        extensions=["tables", "fenced_code"],
    )
    body = re.sub(
        r"<p>(<img [^>]+>)</p>\s*<p><em>(.*?)</em></p>",
        r"<figure>\1<figcaption>\2</figcaption></figure>",
        body,
        flags=re.S,
    )
    for image in re.findall(r'<img\s[^>]*src="([^"]+)"', body):
        if not (ROOT / image).is_file():
            raise FileNotFoundError(f"Manual illustration not found: {image}")
    for name in ("README.md", "REGELN.md"):
        body = body.replace(f'href="{name}', f'href="{REPOSITORY}{name}')

    html = (
        '<!doctype html><html lang="de"><head><meta charset="utf-8">'
        "<title>Leaderlomania 6000 – Spielanleitung</title>"
        f"</head><body>{body}</body></html>"
    )
    css = CSS(
        string="""
        @page {
          size: A4;
          margin: 16mm 16mm 18mm;
          @bottom-left {
            content: "Leaderlomania 6000 · Spielanleitung";
            font-size: 8pt; color: #555;
          }
          @bottom-right { content: counter(page); font-size: 8pt; color: #555; }
        }
        body { font: 9.5pt/1.38 "DejaVu Sans", sans-serif; color: #1b2428; }
        h1 { color: #173a42; font-size: 23pt; margin: 0 0 3mm; }
        h1:not(:first-child) { break-before: page; }
        h2 { color: #173a42; font-size: 14pt; margin: 6mm 0 2mm; break-after: avoid; }
        h3 { color: #173a42; font-size: 11pt; margin: 4mm 0 2mm; break-after: avoid; }
        p { margin: 0 0 2.7mm; orphans: 3; widows: 3; }
        ul, ol { margin: 1mm 0 3mm; padding-left: 6mm; }
        li { margin-bottom: 1.5mm; }
        table { width: 100%; border-collapse: collapse; margin: 2mm 0 4mm; font-size: 8pt; }
        thead { display: table-header-group; }
        tr { break-inside: avoid; }
        th, td { padding: 1.2mm 1.5mm; border: 0.3mm solid #b5c3c4; text-align: left; }
        th { background: #e2eceb; }
        code { font: 8.5pt "DejaVu Sans Mono", monospace; color: #214e51; }
        pre { background: #edf2f1; padding: 3mm; break-inside: avoid; }
        blockquote { border-left: 1mm solid #608c89; padding-left: 3mm; margin: 3mm 0; }
        img { display: block; width: 125mm; max-width: 100%; height: auto;
              margin: 3mm auto 1mm; image-rendering: pixelated; }
        img[src$=".svg"] { width: 175mm; }
        img[src$="/truppen.svg"] { width: 145mm; }
        img[src$="/waffen-zuordnung.svg"] { width: 165mm; }
        figure { margin: 2mm 0 3mm; break-inside: avoid; text-align: center; }
        figcaption { font-size: 8.5pt; color: #455; text-align: center; }
        a { color: #1b6267; }
        """
    )
    document = HTML(string=html, base_url=str(ROOT)).render(stylesheets=[css])
    document.write_pdf(ROOT / "ANLEITUNG.pdf")
    print(f"ANLEITUNG.pdf: {len(document.pages)} Seiten")


if __name__ == "__main__":
    main()
