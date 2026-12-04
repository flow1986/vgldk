#!/usr/bin/env python3
"""Adapt the original BBCZ80 main module for the GL6000SL build."""

import sys
from pathlib import Path


source = Path(sys.argv[1]).read_text(encoding="ascii")
changes = (
    ("VERMSG:\tDEFM\t'BBC BASIC (Z80) Version 5.00  '",
     "VERMSG:\tDEFM\t'eBASIC6000'"),
    ("NOTICE:\tDEFM\t'(C) Copyright R.T.Russell 2025'",
     "NOTICE:\tDEFM\t'Santiago Crespo; R.T. Russell'"),
    ("""LOUT:\tBIT\t0,E
\tJR\tNZ,OUTCHR
\tCP\tTLINO
\tJR\tZ,PRLINO
\tCALL\tOUT
\tRET
""",
     """; eBASIC6000: preserve extended characters in REM and DATA text.
LOUT:\tBIT\t6,E
\tJR\tNZ,OUTCHR
\tBIT\t0,E
\tJR\tNZ,OUTCHR
\tCP\tTLINO
\tJR\tZ,PRLINO
\tCP\tTREM
\tJR\tZ,LOUTREM
\tCP\tTDATA
\tJR\tNZ,LOUT0
LOUTREM:\tCALL\tOUT
\tSET\t6,E
\tRET
LOUT0:\tCALL\tOUT
\tRET
"""),
)
for old, new in changes:
    if source.count(old) != 1:
        sys.exit(f"BBCZ80 source does not contain exactly one expected match: {old!r}")
    source = source.replace(old, new)
Path(sys.argv[2]).write_text(source, encoding="ascii")
