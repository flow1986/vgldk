# VGL BASIC Store - Wemos D1 mini

The Wemos D1 mini (ESP8266) stores up to ten VGL BASIC programs in LittleFS.
The browser can create, view, edit, download and delete slots; the GL6000SL
uses the existing `CSAVE`/`CLOAD` serial protocol. **No cartridge change is
required** for the current [BASIC example](../basic.c).

The firmware compiles for the Wemos D1 mini. Neither this version's serial
transfer nor its wiring has been verified on real hardware. Test with small,
disposable programs first.

## Flash and connect

### Spacehuhn ESP Web Tool

The compiled D1 mini image uses **4 MB flash**, with a 2 MB LittleFS area,
and is intended for ESP8266 D1 mini boards with 4 MB flash.

| File | Flash address |
|---|---|
| `out/esp_basic_store.ino.bin` | `0x00000` |

This is the complete Arduino ESP8266 image, including eboot and the
application. Do **not** add ESP32 bootloader, partition-table or boot0 files.
The ESP8266 Arduino core's upload recipe also writes this single image at
`0x0`. The LittleFS area is initialized by the firmware on first use; it does
not require a separate image.

1. Disconnect the GL6000SL from TX/RX and connect the Wemos by USB.
2. Open [Spacehuhn ESP Web Tool](https://esptool.spacehuhn.com/) in a browser
   with Web Serial support, connect to the ESP8266 and select the serial port.
3. Add `esp_basic_store.ino.bin`, set its address to `0x00000`, and program it.
   The image is configured for DIO, 40 MHz and 4 MB flash.
4. Restart the Wemos and follow the AP setup below.

**Back up existing flash data first.** Erasing the entire flash destroys saved
programs and WLAN settings. Even without a full erase, this firmware may
automatically format the LittleFS area if the existing filesystem is
incompatible or cannot be mounted. Do not select full erase unless that loss
is intended.

### Arduino IDE

1. Install the ESP8266 Arduino core using
   `https://arduino.esp8266.com/stable/package_esp8266com_index.json`.
2. Select **LOLIN(WEMOS) D1 R2 & mini**, and a flash layout with a LittleFS
   partition. Disconnect the GL6000SL from TX/RX when flashing.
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

| D1 mini | GL6000SL parallel port | Direction and protection |
|---|---|---|
| RX / GPIO3 | Any of pins 2-9, D0-D7 | GL to Wemos; **5V-to-3.3V level shifter required** |
| TX / GPIO1 | Pin 11, BUSY | Wemos to GL; use a suitable level shifter |
| GND | Any of pins 18-25, GND | Common ground |

Never connect a potentially 5V GL output directly to an ESP8266 input. A
proper level shifter may be used, or a divider of 10k between the GL output
and RX and 20k from RX to GND (only if the measured output is at most 5V).
The Wemos TX signal is 3.3V; whether the particular GL6000SL reliably accepts
that as HIGH has not been verified. If necessary use a suitable 3.3V-to-5V
logic driver. Check voltages and ground before connecting. Do not connect
parallel-port pins to Wemos power pins.

For the SparkFun BOB-12009 style converter, see the
[wiring and cautions](../../../info/2026-11-29_wemos_basic_session.md#sparkfun-pegelwandler).
The 1k BUSY pull-down described in the FTDI notes must not be added to this
converter without checking the voltage: its pull-up is too weak to overcome it.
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

The pre-existing ESP32 and AVR paths are retained for compatibility but have
not been compiled or hardware-tested as part of this Wemos-specific change;
the AVR fallback has no web interface.
