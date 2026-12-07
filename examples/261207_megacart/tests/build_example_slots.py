#!/usr/bin/env python3
"""Compile checked-in eBASIC examples through the cartridge and seed ESP slots."""
import binascii
import json
import re
import sys
from pathlib import Path

from z80 import Z80Machine


HERE = Path(__file__).resolve().parents[1]
SOURCES = ((6, "ram_probe"), (7, "shooter"), (8, "mouse_test"), (9, "sprite_dodge"))


def symbols(path):
    return {name: int(value, 16) for value, name in re.findall(
        r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b", path.read_text())}


def export_program(image, basic, service, slot, source):
    pages = [image[i:i + 0x4000] for i in range(0, len(image), 0x4000)]
    commands = ["NEW", *source.read_text(encoding="ascii").splitlines(),
                f'SAVE "{slot}"', "RUN"]
    cpu = Z80Machine()
    cpu.set_memory_block(0x8000, pages[0])
    cpu.pc = 0x8007
    state = {"bank": 0x20, "output": [], "sent": bytearray(),
             "frame_count": None}

    def output(port, value):
        if port & 0xff == 0x52:
            if not 0xda00 <= cpu.pc < 0xdc00:
                raise ValueError(f"unsafe bank switch at {cpu.pc:04x}")
            state["bank"] = value
            cpu.set_memory_block(0x8000, pages[value - 0x20])

    cpu.set_output_callback(output)
    cpu.set_input_callback(lambda port: {0x04: 23, 0x05: 45, 0x21: 0x18}.get(port & 0xff, 0xff))
    breakpoints = (basic["_platform_readline"], basic["_lcd_putchar"],
                   basic["_platform_cli"], service["_basic_send"],
                   service["_mega_serial_getchar"], service["_mega_serial_calibrate"])
    for address in breakpoints:
        cpu.set_breakpoint(address)

    for _ in range(100000):
        cpu.ticks_to_stop = 1000000
        cpu.run()
        if state["bank"] == 0x23:
            break
        if state["bank"] == 0x21 and cpu.pc == basic["_platform_readline"]:
            if not commands:
                if source.stem == "ram_probe":
                    break
                raise ValueError(f"interpreter requested unexpected input: {''.join(state['output'])}")
            command = commands.pop(0).encode("ascii")
            if len(command) > 251:
                raise ValueError(f"input line exceeds editor limit: {source.name}")
            pointer = basic["_platform_buffer"]
            address = cpu.memory[pointer] | cpu.memory[pointer + 1] << 8
            cpu.set_memory_block(address, command + b"\r")
            cpu.memory[basic["_platform_char"]] = 13
        elif state["bank"] == 0x21 and cpu.pc == basic["_lcd_putchar"]:
            state["output"].append(chr(cpu.a))
            cpu.step_over_breakpoint()
            continue
        elif state["bank"] == 0x22 and cpu.pc == service["_basic_send"]:
            if cpu.a != 6:
                state["sent"].append(cpu.a)
        elif state["bank"] == 0x22 and cpu.pc == service["_mega_serial_getchar"]:
            cpu.de = 6
        elif state["bank"] == 0x22 and cpu.pc == service["_mega_serial_calibrate"]:
            cpu.de = 1
        elif state["bank"] == 0x21 and cpu.pc == basic["_platform_cli"]:
            pointer = basic["_platform_buffer"]
            address = cpu.memory[pointer] | cpu.memory[pointer + 1] << 8
            command = bytearray()
            while cpu.memory[address + len(command)] != 13:
                command.append(cpu.memory[address + len(command)])
            if command.startswith(b"SPRFRAME "):
                match = re.search(rb",([0-9]+)$", command)
                if not match:
                    raise ValueError(f"invalid SPRFRAME in {source.name}: {command!r}")
                state["frame_count"] = int(match[1])
                break
            cpu.memory[basic["_platform_char"]] = 0
        elif cpu.pc in breakpoints:
            cpu.step_over_breakpoint()
            continue
        else:
            continue
        cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
        cpu.sp += 2
    else:
        raise ValueError(f"eBASIC did not finish compiling {source.name}")

    transcript = bytes(state["sent"])
    request = f"GL6BS{slot}\n".encode()
    if not transcript.startswith(request):
        raise ValueError(f"eBASIC did not request slot {slot}: {transcript[:40]!r}")
    lines = transcript[len(request):].splitlines()
    if not lines or not re.fullmatch(rb"H[0-9A-F]{4}", lines[0]):
        raise ValueError(f"missing eBASIC SAVE header for slot {slot}")
    length = int(lines[0][1:], 16)
    data = bytearray()
    for line in lines[1:]:
        if line == b"END":
            break
        match = re.fullmatch(rb"B([0-9A-F]{4})([0-9A-F]{2})([0-9A-F]+)", line)
        if not match:
            raise ValueError(f"invalid SAVE block in slot {slot}")
        offset, count = int(match[1], 16), int(match[2], 16)
        encoded = match[3]
        if offset != len(data) or len(encoded) != count * 2 + 4:
            raise ValueError(f"invalid SAVE block bounds in slot {slot}")
        block = bytes.fromhex(encoded[:count * 2].decode())
        crc = int(encoded[count * 2:], 16)
        if binascii.crc_hqx(block, 0xffff) != crc:
            raise ValueError(f"invalid SAVE block CRC in slot {slot}")
        data.extend(block)
    else:
        raise ValueError(f"missing SAVE terminator for slot {slot}")
    if len(data) != length:
        raise ValueError(f"slot {slot}: header says {length}, received {len(data)}")
    expected_sprites = {"shooter": 4, "mouse_test": 1, "sprite_dodge": 8}.get(source.stem)
    if expected_sprites is None:
        if state["frame_count"] is not None or "BYTE RAM TEST OK" not in "".join(state["output"]):
            raise ValueError(f"{source.name} did not pass its allocated-RAM test")
    elif state["frame_count"] != expected_sprites:
        raise ValueError(f"{source.name} did not run its {expected_sprites}-sprite frame")
    if source.stem == "mouse_test" and bytes(cpu.memory[0xd81a:0xd81d]) != bytes((23, 45, 3)):
        raise ValueError("mouse sample did not read and expose X/Y/button input")
    if b"failed" in "".join(state["output"]).lower().encode():
        raise ValueError(f"eBASIC rejected {source.name}")
    return bytes(data)


def write_header(programs, destination):
    lines = ["#pragma once", "#include <Arduino.h>", "#include <pgmspace.h>", ""]
    for slot, name, data, source in programs:
        lines.append(f"static const uint8_t example_{name}[] PROGMEM = {{")
        for offset in range(0, len(data), 12):
            lines.append("\t" + ", ".join(f"0x{value:02x}" for value in data[offset:offset + 12]) + ",")
        lines.append("};")
        lines.append("")
        lines.append(f"static const char example_source_{name}[] PROGMEM = {json.dumps(source)};")
        lines.append("")
    lines.append("struct EbasicExample { uint8_t slot; const uint8_t *data; uint16_t size; };")
    lines.append("static const EbasicExample ebasicExamples[] PROGMEM = {")
    for slot, name, _, _ in programs:
        lines.append(f"\t{{ {slot}, example_{name}, sizeof(example_{name}) }},")
    lines.extend(("};", ""))
    destination.write_text("\n".join(lines), encoding="ascii")


def main():
    if len(sys.argv) != 2:
        raise SystemExit("usage: build_example_slots.py CART_BUILD_DIRECTORY")
    build = Path(sys.argv[1])
    image = (build / "megacart.bin").read_bytes()
    basic = symbols(build / "page2.map")
    service = symbols(build / "diagnostic.map")
    programs = []
    for slot, name in SOURCES:
        source = HERE / "programs" / f"{name}.bas"
        data = export_program(image, basic, service, slot, source)
        (HERE / "esp_megacart" / f"example-{name}.ebasic").write_bytes(data)
        print(f"eBASIC slot {slot} {name}: {len(data)} bytes")
        programs.append((slot, name, data, source.read_text(encoding="ascii")))
    write_header(programs, HERE / "esp_megacart" / "ebasic_examples.h")


if __name__ == "__main__":
    main()
