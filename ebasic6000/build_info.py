#!/usr/bin/env python3
"""Generate the cartridge build timestamp and startup BASIC program."""

import datetime
import json
import sys
from pathlib import Path


lines = Path(sys.argv[1]).read_text(encoding="ascii").splitlines()
if not lines or any(not line or len(line) > 251 for line in lines):
    sys.exit("invalid startup BASIC program")
now = datetime.datetime.now(datetime.timezone.utc)
timestamp = now.strftime("%Y-%m-%d %H:%M:%S UTC")
build_id = now.strftime("%Y%m%d-%H%M%S-%fZ")
program = "\n".join(f"    {json.dumps(line + chr(13))}" for line in lines)
Path(sys.argv[2]).write_text(
    f'#define EBASIC_BUILD "BUILD {timestamp}"\n'
    f'#define EBASIC_BUILD_ID "{build_id}"\n'
    f"static const char demo_program[] =\n{program};\n",
    encoding="ascii",
)
