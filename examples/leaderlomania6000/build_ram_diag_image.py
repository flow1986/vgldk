#!/usr/bin/env python3
"""Build and retain the three newest timestamped RAM diagnostic carts."""

import datetime
import re
import sys
from pathlib import Path

from build_play_image import check_map, make_image


ihx = Path(sys.argv[1])
stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S-%fZ")
output = ihx.parent / f"leaderlomania-ram-diag-{stamp}.bin"
with output.open("xb") as file:
    file.write(make_image(ihx, stamp))
pattern = re.compile(r"leaderlomania-ram-diag-\d{8}-\d{6}-\d{6}Z\.bin")
images = sorted((p for p in ihx.parent.iterdir() if pattern.fullmatch(p.name)), reverse=True)
for old in images[3:]:
    old.unlink()
print(f"free bytes: {check_map(ihx.with_suffix('.map'))}")
print(f"27C512 RAM diagnostic image: {output} ({output.stat().st_size} bytes)")
