#!/usr/bin/env python3
"""Build the experimental MegaCart ESP8266 comparison firmware."""

import argparse
import datetime
import shutil
import subprocess
import tempfile
from pathlib import Path

from build_utils import prune_timestamped_bins

HERE = Path(__file__).resolve().parent


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--arduino-cli", default="arduino-cli")
    args = parser.parse_args()
    cli = shutil.which(args.arduino_cli)
    if cli is None:
        parser.error("arduino-cli not found")
    subprocess.run(["python3", str(HERE / "build_editor.py")], check=True)
    with tempfile.TemporaryDirectory(prefix="megacart-esp-build-") as build_dir:
        subprocess.run(
            [cli, "compile", "--fqbn", "esp8266:esp8266:d1_mini:eesz=4M3M",
             "--output-dir", build_dir, str(HERE / "esp_megacart")],
            check=True,
        )
        data = (Path(build_dir) / "esp_megacart.ino.bin").read_bytes()
    if len(data) < 100_000:
        raise ValueError(f"compiled ESP8266 image is unexpectedly small: {len(data)} bytes")
    output = HERE / "out"
    output.mkdir(exist_ok=True)
    timestamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%SZ")
    path = output / f"megacart-esp8266-{timestamp}.bin"
    with path.open("xb") as file:
        file.write(data)
    prune_timestamped_bins(output, "megacart-esp8266", path)
    print(f"ESP8266 image: {path} ({len(data)} bytes)")


if __name__ == "__main__":
    main()
