#define LCD_FONT_6x8
#define VGLDK_NO_SOUND
#include <vgldk.h>
#include <arch/gl6000sl/softserial.h>
#include "compat.h"

/* serial_put uses its original stack ABI; this wrapper supplies it explicitly. */
static byte tx_byte;
static void send_byte(void) __naked {
	__asm
		dec sp
		ld hl, #0
		add hl, sp
		ld (hl), #1
		ld hl, #_tx_byte
		push hl
		call _serial_put
		pop hl
		inc sp
		ret
	__endasm;
}

static void tx(byte value) {
	tx_byte = value;
	send_byte();
}

static void tx_text(const char *text) {
	while (*text) tx((byte)*text++);
}

static void tx_hex(byte value) {
	const char *digits = "0123456789ABCDEF";
	tx(digits[value >> 4]);
	tx(digits[value & 15]);
}

static word crc_step(word crc, byte value) {
	byte i;
	crc ^= (word)value << 8;
	for (i = 0; i < 8; i++)
		crc = (crc & 0x8000) ? (crc << 1) ^ 0x1021 : crc << 1;
	return crc;
}

static void tx_word(word value) {
	tx_hex((byte)(value >> 8));
	tx_hex((byte)value);
}

static byte block[128];

static void dump(void) {
	word offset, crc1, crc2;
	byte i;
	const volatile byte *rom = (const volatile byte *)0;
	compat_line(1, "SEND: 0000-3FFF");
	compat_line(2, "OFF BRICHT AB");
	tx('\n');
	tx_text("GL6ROM1\n");
	for (offset = 0; offset < 0x4000; offset += 128) {
		if (compat_off_pressed()) poweroff();
		crc1 = crc2 = 0xffff;
		for (i = 0; i < 128; i++) {
			block[i] = rom[offset + i];
			crc1 = crc_step(crc1, block[i]);
		}
		for (i = 0; i < 128; i++)
			crc2 = crc_step(crc2, rom[offset + i]);
		tx('B');
		tx_word(offset);
		for (i = 0; i < 128; i++) tx_hex(block[i]);
		tx_word(crc1);
		tx_word(crc2);
		tx('\n');
	}
	tx_text("END\n");
	compat_line(1, "GESENDET");
	compat_line(2, "PC PRUEFT DATEN");
}

void main(void) {
	byte key;
	softserial_delay = 25;
	lcd_clear();
	compat_line(0, "GL6000 ROM BASIS");
	compat_line(1, "NUR 0000-3FFF");
	compat_line(2, "ENTER SENDEN");
	compat_line(3, "OFF AUS");
	for (;;) {
		if (compat_off_pressed()) poweroff();
		key = keyboard_inkey();
		if (key == KEY_ENTER || key == '\n') dump();
	}
}
