#!/usr/bin/env python3
"""Generate the browser editor and its token table from the interpreter."""
import json
import re
from pathlib import Path

HERE = Path(__file__).resolve().parent
MAIN = HERE.parents[1] / "ebasic6000/upstream/bbcz80/MAIN.Z80"


def pairs(text):
    matches = re.findall(r"DEFB\s+([0-9A-F]+)H\s*\n\s*DEFM\s+'([^']+)'", text)
    return [[int(token, 16), name] for token, name in matches]


def main():
    source = MAIN.read_text(encoding="ascii")
    table = source.split("KEYWDS:", 1)[1].split("KEYWDL", 1)[0]
    primary, left = table.split(";'LEFT' TOKENS:", 1)
    left = left.split("DEFB\t11H", 1)[0]
    keywords, left_keywords = pairs(primary), pairs(left)
    if len(keywords) < 100 or len(left_keywords) != 5:
        raise ValueError("unexpected eBASIC keyword table")
    script = ("const keywords = " + json.dumps(keywords, separators=(",", ":")) + ";\n" +
              "const leftKeywords = " + json.dumps(left_keywords, separators=(",", ":")) + ";\n" +
              (HERE / "esp_megacart/ebasic_editor.js").read_text(encoding="utf-8"))
    if ")EBASICJS\"" in script:
        raise ValueError("editor contains raw string delimiter")
    (HERE / "esp_megacart/ebasic_editor.h").write_text(
        '#pragma once\n#include <pgmspace.h>\n'
        'static const char ebasicEditorJs[] PROGMEM = R"EBASICJS(' + script + ')EBASICJS";\n',
        encoding="utf-8",
    )


if __name__ == "__main__":
    main()
