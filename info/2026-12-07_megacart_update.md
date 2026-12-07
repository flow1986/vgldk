# GL6000SL MegaCart update — 2026-12-07

The current implementation, operating instructions, wiring, limitations and
timestamped firmware images are documented in the
[MegaCart guide](../examples/261207_megacart/README.md). Treat that guide as
the source of truth; these notes record the latest user-requested decisions.

## Latest changes

- Follow-up, 2026-12-07: the user confirmed bidirectional serial console
  communication and eBASIC `SAVE`/`LOAD` on the real GL6000SL with the
  64-KiB MegaCart `megacart-64k-20261207-220916Z.bin` and ESP firmware
  `megacart-esp8266-20261207-220926Z.bin`. This does not establish
  long-term reliability or verify other baud rates.
- Removed the experimental external ESP piezo, its serial protocol and its
  BASIC adapter. eBASIC `SOUND` reports "Not implemented".
- The repository's GL6000SL speech driver is present, but its source warns
  that the audio hardware can draw enough current to brown out the device.
  No sound path was enabled without a safe hardware test.
- Added three eBASIC sample programs to ESP example slots 7–9: the existing
  shooter, a mouse/cursor/raw-button-bit test, and a dodge game using all
  eight sprites. Payloads are model-generated from the source under
  `examples/261207_megacart/programs/`. First boot seeds only empty slots;
  existing user data is preserved.
- Added eBASIC slot 6 as a safe byte-RAM test using only its `DIM`-allocated
  buffer. The ESP eBASIC page lists the binary slot and provides copyable
  source. Existing installs get slot 6 only if empty; deleted 7–9 samples
  are not restored. eBASIC uses BBC BASIC's `?` byte-indirection operator;
  it does not implement `PEEK()` / `POKE` keywords.
- Confirmed the baud-rate boundary from the current implementation:
  eBASIC serial `SAVE`/`LOAD` is fixed at 9600 baud and has no verified
  faster mode. At the time of this earlier update, the shared ESP UART
  defaulted to 19200; current MegaCart firmware defaults to 9600, while
  preserving any previously saved ESP baud setting.
- Expanded the MegaCart guide with safe BASIC/RAM tests, the destructive
  nature of full RAM test `F`, serial test steps, sound-stub behavior and
  the eBASIC rate requirement.
- An in-service cartridge hot-swap mode remains disabled. The one-slot
  cartridge is executing the code that would be removed, and repository
  notes document electrical and data-loss risks. Do not remove or insert a
  cartridge while powered; safe support needs a separately designed and
  hardware-tested isolation/interposer.

## Validation and release

`make -C examples/261207_megacart check`, the Z80 model tests and the ESP8266
build are the validation path. They do not replace testing on a real GL6000SL,
OneROM, level shifter and ESP. The ESP8266 build uses 53% global RAM, 27,875
bytes of IRAM code (85% of 32 KiB; the compiler's 92% includes the 32-KiB
cache reservation), and 33% of the 1-MiB application flash region. LittleFS
uses a 3-MiB partition. Final UTC-stamped BIN names, sizes and SHA-256 hashes
are recorded in the [MegaCart guide](../examples/261207_megacart/README.md).

Final images from the initial release:

- `megacart-64k-20261207-090557Z.bin` — 65,536 bytes
- `diagnostic-32k-20261207-090557Z.bin` — 32,768 bytes
- `megacart-esp8266-20261207-090604Z.bin` — 397,728 bytes

Follow-up firmware containing the allocated-RAM test in slot 6 and the
expanded ESP help page (supersedes the previous build above):

- `megacart-64k-20261207-093925Z.bin` — 65,536 bytes
- `diagnostic-32k-20261207-093925Z.bin` — 32,768 bytes
- `megacart-esp8266-20261207-093933Z.bin` — 398,928 bytes
