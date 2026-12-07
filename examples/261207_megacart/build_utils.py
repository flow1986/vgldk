#!/usr/bin/env python3
"""Helpers shared by the MegaCart image builders."""
import re
from pathlib import Path


def prune_timestamped_bins(directory: Path, prefix: str, keep: Path) -> None:
    directory = Path(directory)
    keep = Path(keep)
    pattern = re.compile(re.escape(prefix) + r"-[0-9]{8}-[0-9]{6}Z\.bin")
    for path in directory.iterdir():
        if path != keep and path.is_file() and pattern.fullmatch(path.name):
            path.unlink()
