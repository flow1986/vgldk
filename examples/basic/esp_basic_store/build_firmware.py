#!/usr/bin/env python3
"""Build and publish a timestamped Wemos D1 mini firmware image."""

import argparse
import datetime
import shutil
import subprocess
import tempfile
from pathlib import Path


HERE = Path(__file__).resolve().parent
OUT = HERE / "out"
FQBN = "esp8266:esp8266:d1_mini:eesz=4M3M"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--arduino-cli", default="arduino-cli")
    args = parser.parse_args()

    cli = shutil.which(args.arduino_cli)
    if cli is None:
        fallback = Path.home() / ".local/bin/arduino-cli"
        if fallback.is_file():
            cli = str(fallback)
        else:
            parser.error("arduino-cli not found; install Arduino CLI and the ESP8266 core")

    OUT.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="vgl-esp8266-build-") as build_dir:
        subprocess.run(
            [
                cli,
                "compile",
                "--fqbn",
                FQBN,
                "--output-dir",
                build_dir,
                str(HERE),
            ],
            check=True,
        )
        image = Path(build_dir) / "esp_basic_store.ino.bin"
        if not image.is_file():
            raise FileNotFoundError(f"Arduino CLI did not produce {image.name}")
        data = image.read_bytes()
        if len(data) < 100_000:
            raise ValueError(f"compiled image is unexpectedly small: {len(data)} bytes")

    stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S-%fZ")
    stamped = OUT / f"esp_basic_store-{stamp}.bin"
    with stamped.open("xb") as output:
        output.write(data)
    (OUT / "esp_basic_store.ino.bin").write_bytes(data)

    previous = sorted(
        OUT.glob("esp_basic_store-????????-??????-??????Z.bin"),
        key=lambda path: path.name,
        reverse=True,
    )
    for obsolete in previous[3:]:
        obsolete.unlink()
    print(f"ESP8266 image: {stamped} ({len(data)} bytes)")


if __name__ == "__main__":
    main()
