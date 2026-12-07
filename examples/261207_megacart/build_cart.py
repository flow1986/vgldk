#!/usr/bin/env python3
"""Build and model-test the experimental four-bank MegaCart."""
import argparse
import datetime
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from build_utils import prune_timestamped_bins

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
BASIC = ROOT / "ebasic6000"
sys.path.insert(0, str(BASIC / "tests"))
sys.path.insert(0, str(ROOT / "rom_dumper_gl6000"))
from check_layout import check_hex, check_map as check_basic_map
from build_image import build as build_single, check_map as check_single_map


def run(*args, cwd=HERE, env=None):
    subprocess.run([str(x) for x in args], cwd=cwd, env=env, check=True)


def page(path):
    check_hex(path)
    result = bytearray(b"\xff" * 0x4000)
    for line in path.read_text().splitlines():
        record = bytes.fromhex(line[1:])
        if record[3] == 0:
            address = int.from_bytes(record[1:3], "big") - 0x8000
            result[address:address + record[0]] = record[4:4 + record[0]]
    return bytes(result)


def build(directory):
    out = directory / "out"
    out.mkdir()
    targets = ["page1", out / "port2.rel", out / "sprites_p2.rel", out / "ASMB.rel"]
    run("make", "-C", BASIC, f"OUT={out}", *targets)
    run("sdasz80", "-l", "-o", out / "port1.rel", HERE / "port1.s")
    run("sdasz80", "-g", "-l", "-o", out / "port2.rel", HERE / "port2.s")
    run("sdldz80", "-n", "-m", "-w", "-i", out / "page1.ihx",
        "-b", "CODE=0x8000", "-b", "BANK=0xBF00", "-b", "RAM=0xC000",
        *(out / f"{name}.rel" for name in
          ("port1", "MAIN", "EXEC", "EVAL", "MATH", "DATA", "bank")))
    run("python3", BASIC / "build_info.py", BASIC / "demo.bas", out / "build_info.h")
    shutil.copyfile(HERE / "platform.c", directory / "platform.c")
    run("sdcc", "-mz80", "--std-c99", "--opt-code-size", "--codeseg", "P2",
        "--constseg", "P2", "--dataseg", "PLATFORM", f"-I{ROOT / 'include'}", f"-I{BASIC}",
        "-c", directory / "platform.c", "-o", out / "platform.rel")
    run("python3", BASIC / "upstream/mksyms.py", out / "page1.map", out / "p1calls.s",
        "--addr", "R_CALL1", "bank_jump1", "not_implemented", "bad_command",
        "bad_parameter", "bad_graphics", "ESCAPE", "XEQ", "LISTON", "COUNT", "ACCS", "OC", "PC",
        "--call", "TABIT", "CRLF", "OUT", "VAR", "ZERO", "STOREN", "ERROR", "EXPRI", "EXPRS", "COMMA")
    run("sdasz80", "-g", "-l", "-o", out / "p1calls.rel", out / "p1calls.s")
    run("sdldz80", "-n", "-m", "-w", "-i", out / "page2.ihx",
        "-b", "P2=0x8000", "-b", "_P2=0x8e00", "-b", "_CODE=0xBC00",
        "-b", "_PLATFORM=0xD000", "-k", "/usr/share/sdcc/lib/z80", "-l", "z80",
        *(out / f"{name}.rel" for name in ("port2", "platform", "sprites_p2", "ASMB", "p1calls")))
    check_basic_map(out / "page1.map", {
        "CODE": (0x8000, 0xbf00), "BANK": (0xbf00, 0xc000), "RAM": (0xc000, 0xc300)})
    check_basic_map(out / "page2.map", {
        "P2": (0x8000, 0x8e00), "_P2": (0x8e00, 0xbc00),
        "_CODE": (0xbc00, 0xc000), "_PLATFORM": (0xd000, 0xd800)})
    run("sdasz80", "-o", out / "crt0.rel", ROOT / "examples/27c512_test_cart/crt0.s")
    run("sdasz80", "-o", out / "full_test.rel", ROOT / "examples/ram_test_gl6000sl/full_test.s")
    run("sdasz80", "-o", out / "switch.rel", HERE / "switch.s")
    run("sdasz80", "-o", out / "cart_copy.rel", HERE / "cart_copy.s")
    run("sdasz80", "-o", out / "serial_bridge.rel", HERE / "serial_bridge.s")
    run("sdasz80", "-o", out / "basic_vectors.rel", HERE / "basic_vectors.s")
    run("sdasz80", "-o", out / "basic_send.rel", HERE / "basic_send.s")
    run("sdcc", "-mz80", "--std-c99", "--opt-code-size", f"-I{ROOT / 'include'}",
        "-c", HERE / "basic_store.c", "-o", out / "basic_store.rel")
    for name in ("menu", "diagnostic"):
        run("sdcc", "-mz80", "--std-c99", "--opt-code-size", "-DVGLDK_SERIES=6000",
            f"-I{ROOT / 'include'}", "-c", HERE / f"{name}.c", "-o", out / f"{name}.rel")
        objects = [out / "crt0.rel"]
        if name == "diagnostic":
            objects.extend((out / "basic_vectors.rel", out / "switch.rel",
                            out / "full_test.rel", out / "cart_copy.rel", out / "serial_bridge.rel",
                            out / "basic_send.rel", out / "basic_store.rel"))
        else:
            objects.append(out / "switch.rel")
        objects.append(out / f"{name}.rel")
        run("sdcc", "-mz80", "--no-std-crt0", "--code-loc", "0x8020", "--data-loc", "0xc000",
            "-o", out / f"{name}.ihx", *objects)
        check_single_map(out / f"{name}.map")
    image = (page(out / "page1.ihx") + page(out / "page2.ihx") +
             build_single(out / "diagnostic.ihx")[:0x4000] +
             build_single(out / "menu.ihx")[:0x4000])
    if len(image) != 0x10000 or image[:4] != b"\x55\xaa\x59\x45":
        raise ValueError("invalid MegaCart image")
    (out / "megacart.bin").write_bytes(image)
    run("python3", HERE / "tests/build_example_slots.py", out)
    run("python3", HERE / "build_editor.py")
    env = os.environ.copy()
    env["MEGACART_TEST_BUILD"] = str(out)
    run("python3", HERE / "tests/test_cart.py", env=env)
    run("sdcc", "-mz80", "--std-c99", "--opt-code-size", "-DVGLDK_SERIES=6000",
        f"-I{ROOT / 'include'}", "-c", ROOT / "examples/ram_test_gl6000sl/ram_test.c",
        "-o", out / "legacy.rel")
    run("sdcc", "-mz80", "--no-std-crt0", "--code-loc", "0x8020", "--data-loc", "0xc000",
        "-o", out / "legacy.ihx", out / "crt0.rel", out / "full_test.rel", out / "legacy.rel")
    check_single_map(out / "legacy.map")
    fallback = build_single(out / "legacy.ihx")
    legacy = directory / "legacy"
    (legacy / "tests").mkdir(parents=True)
    (legacy / "out").mkdir()
    shutil.copyfile(ROOT / "examples/ram_test_gl6000sl/tests/test_ram.py", legacy / "tests/test_ram.py")
    shutil.copyfile(out / "legacy.map", legacy / "out/ram_test.map")
    (legacy / "out/multi-test.bin").write_bytes(fallback)
    run("python3", legacy / "tests/test_ram.py")
    return image, fallback


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--publish", action="store_true")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="megacart-cart-") as work:
        image, fallback = build(Path(work))
    if args.publish:
        output = HERE / "out"
        output.mkdir(exist_ok=True)
        stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%SZ")
        destination = output / f"megacart-64k-{stamp}.bin"
        with destination.open("xb") as file:
            file.write(image)
        print(f"Cartridge: {destination} ({len(image)} bytes)")
        recovery = output / f"diagnostic-32k-{stamp}.bin"
        with recovery.open("xb") as file:
            file.write(fallback)
        prune_timestamped_bins(output, "megacart-64k", destination)
        prune_timestamped_bins(output, "diagnostic-32k", recovery)
        print(f"Diagnostic fallback: {recovery} ({len(fallback)} bytes)")


if __name__ == "__main__":
    main()
