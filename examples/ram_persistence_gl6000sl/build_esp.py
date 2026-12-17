#!/usr/bin/env python3
"""Build a timestamped D1 mini firmware without formatting its filesystem."""
import argparse
import datetime
import shutil
import subprocess
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--arduino-cli", default="arduino-cli")
args = parser.parse_args()
cli = shutil.which(args.arduino_cli)
if cli is None:
    parser.error("arduino-cli not found")
with tempfile.TemporaryDirectory(prefix="ram-persistence-esp-") as work:
    subprocess.run(
        [cli, "compile", "--fqbn", "esp8266:esp8266:d1_mini:eesz=4M3M",
         "--output-dir", work, str(HERE / "esp_ram_persistence")],
        check=True,
    )
    image = (Path(work) / "esp_ram_persistence.ino.bin").read_bytes()
if len(image) < 100_000:
    raise ValueError(f"compiled ESP image is unexpectedly small: {len(image)} bytes")
output = HERE / "out"
output.mkdir(exist_ok=True)
stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S-%fZ")
destination = output / f"ram-persistence-esp8266-{stamp}.bin"
with destination.open("xb") as file:
    file.write(image)
print(f"ESP8266: {destination} ({len(image)} bytes)")
