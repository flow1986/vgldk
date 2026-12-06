# VGL BASIC Store and ROM/RAM Capture - Wemos D1 mini

The Wemos D1 mini (ESP8266) stores up to ten VGL BASIC programs in LittleFS.
The browser can create, view, edit, download and delete slots; the GL6000SL
uses the existing `CSAVE`/`CLOAD` serial protocol. It also receives
CRC-checked visible/internal ROM captures and four-bank RAM snapshots from
the [GL6000SL Multi-Test-Cartridge](../../ram_test_gl6000sl/README.md).
The web UI serves saved dumps, compares two same-type/same-size files and
deletes captures to free space.

The firmware compiles for the Wemos D1 mini. The user reports that the
GL6000SL-to-ESP link works on their hardware; the new 23040-baud setting
has not yet been tested on hardware. Test with small, disposable programs first.

## Flash and connect

### Spacehuhn ESP Web Tool

The compiled D1 mini image uses **4 MB flash**, with a 3 MB LittleFS area,
and is intended for ESP8266 D1 mini boards with 4 MB flash.

| File | Flash address |
|---|---|
| `out/esp_basic_store-<UTC timestamp>.bin` | `0x00000` |

This is the complete Arduino ESP8266 image, including eboot and the
application. Do **not** add ESP32 bootloader, partition-table or boot0 files.
The ESP8266 Arduino core's upload recipe also writes this single image at
`0x0`. The LittleFS area is initialized by the firmware on first use; it does
not require a separate image.

1. Disconnect the GL6000SL from TX/RX and connect the Wemos by USB.
2. Open [Spacehuhn ESP Web Tool](https://esptool.spacehuhn.com/) in a browser
   with Web Serial support, connect to the ESP8266 and select the serial port.
3. Add the generated `esp_basic_store-<UTC timestamp>.bin`, set its address
   to `0x00000`, and program it.
   The image is configured for DIO, 40 MHz and 4 MB flash.
4. Restart the Wemos and follow the AP setup below.

**Back up existing flash data first.** This image changes the filesystem
layout from the previous 2-MB LittleFS build: its filesystem starts at a
different flash address. Existing BASIC slots, WLAN credentials and dumps
will not migrate and may be erased when the new firmware formats LittleFS.
Download saved programs and dumps from the old UI and record WLAN settings
before flashing. Erasing the entire flash also destroys all saved data.

### Arduino IDE

1. Install the ESP8266 Arduino core using
   `https://arduino.esp8266.com/stable/package_esp8266com_index.json`.
2. Select **LOLIN(WEMOS) D1 R2 & mini** and the **4 MB (3 MB LittleFS)**
   flash layout. Disconnect the GL6000SL from TX/RX when flashing.
3. Upload `esp_basic_store.ino`. Supply the Wemos separately over USB.
4. On first startup connect to AP **VGLBASIC-Setup**, password **basic1234**,
   and open `http://192.168.4.1/`. Under **WLAN** select a scanned network or
   enter an SSID manually and save its password. The AP stays enabled as a
   fallback; saved WLAN credentials are reused after reboot.
5. Once connected, the home page shows the assigned WLAN IP. You can also try
   `http://vglbasic.local/` if your network supports mDNS.

The AP password is a publicly documented default: change `AP_PASS` in the
sketch before use. The web interface has no login, encryption or CSRF protection
and exposes programs and WLAN configuration to anyone who can reach it. Use
only on a trusted network; do not expose it to the internet. Credentials are
stored unencrypted in flash.

## Wiring (power off both devices before connecting)

The GL6000SL pin numbers below are the DB25 parallel-port numbering from the
existing [softserial notes](../../../include/arch/gl6000sl/softserial.h), not
GPIO numbers. Check the numbering printed on the actual connector: male and
female views are mirrored.

| Wemos / GL6000SL | SparkFun BOB-12009 | Direction |
|---|---|---|
| Wemos 5V from USB | HV | High-side reference |
| Wemos 3V3 | LV | Low-side reference |
| Wemos GND | GND; GL DB25 pin 18-25 | Common ground |
| GL DB25 pin 2 (D0) | HV1 → LV1 → Wemos RX/GPIO3 | GL to ESP |
| Wemos TX/GPIO1 | LV2 → HV2 → GL DB25 pin 11 (BUSY) | ESP to GL |

Never connect a potentially 5V GL output directly to an ESP8266 input.
Check the board pin labels, connector orientation, voltages and common ground
before connecting. The Wemos TX signal is 3.3V; whether the particular
GL6000SL reliably accepts that as HIGH has not been verified. If not, use a
suitable 3.3V-to-5V logic driver. Do not connect parallel-port pins to Wemos
power pins.

For the SparkFun BOB-12009 style converter, see the
[wiring and cautions](../../../info/2026-11-29_wemos_basic_session.md#sparkfun-pegelwandler).
Do not add the 1k BUSY pull-down from older FTDI notes: it can overpower the
converter's weak pull-up.
Do not leave the powered Wemos/converter connected to an unpowered GL until
back-powering has been ruled out.

TX/RX are also the USB programming/serial pins. Do not use serial debugging on
them while connected; ESP boot-time output can also appear on TX.

## BASIC usage

```
10 PRINT "HELLO"
CSAVE 3
NEW
CLOAD 3
LIST
```

`CSAVE` saves the current program to a slot; `CLOAD` **clears the existing
BASIC program** before attempting to load it. Default slot is 0; valid slots
are 0-9. A missing slot is reported on the web page and the GL waits until a
key aborts CLOAD. The editor accepts ASCII numbered lines in ascending order,
up to 79 characters per line and the BASIC RAM limit. Saving adds a final
newline; CLOAD processes only newline-terminated lines.

The page **BASIC und Anschluss** includes the currently supported commands and
the above wiring. `SAVE`/`LOAD` are separate volatile RAM backups, not Wemos
storage.

## Serial baud settings and link test

The ESP web UI's **Seriell** page offers **9600, 14400, 19200 and 23040 baud** for
the parallel-port UART. The selection is saved in LittleFS and applied
immediately as well as after reboot. Select the same rate on the
Multi-Test-Cartridge with `B`; its default after boot and after the
destructive RAM test is 19200 baud. The ESP also defaults to 19200 when no
valid setting has been saved. Existing saved settings are retained, so
check the ESP rate after updating and set it to 19200 if necessary.

Press `T` in the cartridge menu to send a 128-byte known pattern and CRC at
the selected rate. A successful receive appears on the ESP home page with
the configured rate; no dump file is created. This checks the cartridge-to-ESP
data path, framing and CRC when run on the connected hardware. For 23040,
press `B` once after cartridge startup, select 23040 on the ESP, send
`T`, then refresh the ESP home page. Save the baud setting again before
each new attempt to clear any previous success message. A successful
test at 9600 is the recommended first check. The new 23040-baud rate is
the fastest available with the current transmitter and is experimental.
After a successful short test, also verify a complete dump and its CRC;
fall back to a lower rate on both devices if errors occur.

**BASIC `CSAVE`/`CLOAD` remains fixed at 9600 baud.** Set the ESP back to
9600 before using BASIC program storage; a faster ESP setting will not match
the BASIC cartridge's existing transmitter.

## Protocol and limitations

The GL sends `S` or `L` and a slot digit at 9600 baud; CSAVE then sends text
ending in byte `0x1A`. CLOAD receives the same text and terminator. The Wemos
waits 300 ms before sending, spaces characters by at least 15 ms and pauses
100 ms after each newline to give the unbuffered BASIC interpreter time.
These timings are estimates, not hardware-verified. There is no handshake,
checksum, retry, or confirmation: the page can only say data was *sent*, not
that the GL received it correctly. Verify loaded programs with `LIST`.

Interrupted or oversized CSAVE transfers do not replace the old slot. Avoid
web requests and WLAN scans during transfers: the shared serial/web loop has
no flow control and requests can delay serial processing. Flash storage and
network connection errors are reported in the interface.

## ROM-/RAM-Diagnose-Cartridge

1. Flash the Multi-Test-Cartridge BIN into the OneROM and start the 6000SL.
2. Keep the ESP8266 and level shifter powered and connected to the parallel
   port. The ESP listens automatically; no PC or receive button is needed.
3. Use `D` for the currently visible 16-KiB window, `I` for the experimental
   1-MiB internal ROM-bank read, or `R` for a 32-KiB RAM snapshot. `I`
   requires a second confirmation on the 6000SL.
4. Wait for the cartridge's completion screen, then use **Dumps** to download
   or delete captures, or **Vergleichen** to compare two saved files of the
   same kind and size. From the comparison result, open **Hex-/Textansicht**
   to see both dumps in 128-byte pages, 16 bytes per line. Each line shows
   the modeled bank/address and decimal file offset; changed bytes are
   highlighted in both hex and printable ASCII. Use previous/next or enter
   a decimal file offset to navigate. Non-printable bytes appear as dots;
   this does not decode BASIC tokens or proprietary text encodings.

To investigate where built-in BASIC or text documents are stored, compare a
RAM snapshot before and after saving a small, distinctive text, then repeat
with a different text. Do not start the destructive RAM test for this
experiment. Switch cartridges only while the GL is off, and back up data
first. Cartridge startup and the dump itself modify live RAM, so changes
may be unrelated to the saved document; the four modeled banks may also
omit or alias the storage. Printable text, if found, is evidence to
investigate, not proof of the complete file format or physical location.

New ROM captures use short `rom-v-` and `rom-i-` names so the ESP8266 can
open them. Older long `rom-visible-`/`rom-internal-` files are renamed to a
free short name on download or comparison, without overwriting existing
files; refresh the list after opening one. If a capture never reached the
list, check **Letzte Uebertragung** for an incomplete transfer or a failed
publication and repeat it. A file that was never published cannot be
recovered by renaming. To retain existing captures when updating this
firmware, use the same 3-MB LittleFS layout and do not erase the whole flash;
back up anything accessible before flashing. Recovery still depends on the
existing filesystem remaining intact.

The cartridge sends 128-byte data blocks with bank/address and two CRC-16/
CCITT fields; the ESP checks order, payload CRC, ROM repeat-read CRC, file
writes and the final marker. RAM blocks carry a CRC of the captured data but
are not read a second time. A capture is published only
after every block and `END` pass validation. Visible ROM captures are
16,384 bytes; internal ROM captures are 1,048,576 bytes; RAM snapshots are
32,768 bytes. The internal ROM transfer is text encoded and can take around
40 minutes at the current software-serial rate. Keep the ESP and level
shifter powered throughout, and do not access the web UI or scan WLANs during
a transfer.

`I` follows the local MAME model of 64 internal 16-KiB banks selected with
port `0x50`; the cartridge saves and restores the current selector and uses
only modeled values `0–63`. The real GL6000SL bank map has **not** been
verified, so this mode may hang or produce invalid/duplicate pages. It does
not dump an external cartridge or hot-swap one. `R` reads four modeled
8-KiB banks at `C000–DFFF`. The currently active bank includes the running
diagnostic's stack, globals and work buffer, so it is not an atomic,
bit-perfect snapshot. The ESP is a serial
receiver, not a direct memory-bus reader, and web-triggered tests are not
implemented.

The 3-MB LittleFS layout has space for two 1-MiB internal ROM images plus
other files. Remove old dumps in the UI when space is low. Captures may
contain copyrighted ROM contents; keep downloads private and do not commit
them to Git.

## Rebuilding the timestamped ESP8266 image

Install Arduino CLI and the ESP8266 core once:

```sh
arduino-cli config add board_manager.additional_urls https://arduino.esp8266.com/stable/package_esp8266com_index.json
arduino-cli core update-index
arduino-cli core install esp8266:esp8266
```

Then run:

```sh
make -C examples/basic/esp_basic_store firmware
```

The target builds **LOLIN(WEMOS) D1 R2 & mini**, 4 MB flash with a 3 MB
LittleFS partition, DIO flash mode and 40 MHz flash speed. It keeps up to
three files named `out/esp_basic_store-<UTC timestamp>.bin` and refreshes
`out/esp_basic_store.ino.bin`. Flash the timestamped image at `0x00000`.
Do not substitute an app-only image. Export old BASIC slots and captures
before moving from the previous 2-MB LittleFS layout; flashing this
3-MB-layout firmware can format the old filesystem even without an explicit
full-chip erase.

The pre-existing ESP32 and AVR paths are retained for compatibility but have
not been compiled or hardware-tested as part of this Wemos-specific change;
the AVR fallback has no web interface.

The host regression checks for dump names, legacy recovery, download and
comparison rendering run with Python 3 and a C++ compiler:
`python3 -m unittest discover -s examples/basic/esp_basic_store/tests -v`.
