#!/usr/bin/env python3
"""Make a self-contained HTML file from the browser game and decoded WAVs."""

import base64
import json
from pathlib import Path

HERE = Path(__file__).resolve().parent


def main():
    html = (HERE / "index.html").read_text(encoding="utf-8")
    css = (HERE / "style.css").read_text(encoding="utf-8")
    browser = (HERE / "browser.js").read_text(encoding="utf-8")
    game = (HERE / "game.js").read_text(encoding="utf-8")
    audio = [
        "data:audio/wav;base64," + base64.b64encode(
            (HERE / "audio" / f"{index:02}.wav").read_bytes()
        ).decode("ascii")
        for index in range(19)
    ]
    for source in (css, browser, game):
        if "</script" in source.lower() or "</style" in source.lower():
            raise ValueError("asset contains an HTML closing tag")
    replacements = {
        '<link rel="stylesheet" href="style.css">': f"<style>\n{css}\n</style>",
        '<script src="browser.js"></script>': (
            f"<script>window.LEADER_AUDIO = {json.dumps(audio)};</script>\n"
            f"<script>\n{browser}\n</script>"
        ),
        '<script src="game.js"></script>': f"<script>\n{game}\n</script>",
        'href="../ANLEITUNG.md"': (
            'href="https://github.com/flow1986/vgldk/blob/master/'
            'examples/leaderlomania6000/ANLEITUNG.md"'
        ),
    }
    for old, new in replacements.items():
        if html.count(old) != 1:
            raise ValueError(f"expected exactly one {old}")
        html = html.replace(old, new)
    (HERE / "leaderlomania.html").write_text(html, encoding="utf-8")


if __name__ == "__main__":
    main()
