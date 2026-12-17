#define VGLDK_NO_SOUND
#define LCD_FONT_6x8
#include <vgldk.h>
#include <arch/gl6000sl/softserial.h>

byte probe_bank, probe_value, retention_fill_pattern;
word probe_address;
static byte tx_byte;
static byte block[128];

extern void retention_fill(void);
void after_fill(void);

static void text(const char *s) {
	while (*s) lcd_putchar(*s++);
}

static byte pressed(byte row, byte mask) {
	byte value;
	keyboard_matrix_out((byte)~(1u << row));
	value = keyboard_matrix_in1();
	keyboard_matrix_out(0xff);
	return !(value & mask);
}

static byte wait_key(void) {
	byte key;
	for (;;) {
		if (pressed(7, 1)) poweroff();
		if (pressed(7, 0x20)) {
			while (pressed(7, 0x20)) if (pressed(7, 1)) poweroff();
			return 13;
		}
		if (pressed(5, 4)) {
			while (pressed(5, 4)) if (pressed(7, 1)) poweroff();
			return 27;
		}
		key = keyboard_inkey();
		if (key) return key;
	}
}

byte bank_register(void) __naked {
	__asm
	in a, (0x53)
	ret
	__endasm;
}

void probe_read(void) __naked {
	__asm
	ld a, (_probe_bank)
	ld c, a
	ld hl, (_probe_address)
	in a, (0x53)
	ld b, a
	ld a, c
	out (0x53), a
	ld d, (hl)
	ld a, b
	out (0x53), a
	ld a, d
	ld (_probe_value), a
	ret
	__endasm;
}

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

static void tx_hex(byte value) {
	const char *digits = "0123456789ABCDEF";
	tx(digits[value >> 4]);
	tx(digits[value & 15]);
}

static void tx_word(word value) {
	tx_hex((byte)(value >> 8));
	tx_hex((byte)value);
}

static word crc_step(word crc, byte value) {
	byte i;
	crc ^= (word)value << 8;
	for (i = 0; i < 8; i++)
		crc = (crc & 0x8000) ? (crc << 1) ^ 0x1021 : crc << 1;
	return crc;
}

void dump_ram(void) {
	byte bank, i;
	word offset, crc;
	lcd_clear();
	text("RAM AN ESP: 4 X 8 KIB\n");
	text("9600 BAUD, BITTE WARTEN.\n");
	text("OFF BRICHT TRANSFER AB.");
	tx('G'); tx('L'); tx('6'); tx('A'); tx('C'); tx('T');
	tx('0' + bank_register()); tx('\n');
	tx('G'); tx('L'); tx('6'); tx('R'); tx('A'); tx('M'); tx('1'); tx('\n');
	for (bank = 0; bank < 4; bank++) {
		probe_bank = bank;
		for (offset = 0; offset < 0x2000; offset += 128) {
			if (pressed(7, 1)) poweroff();
			crc = 0xffff;
			for (i = 0; i < 128; i++) {
				probe_address = 0xc000 + offset + i;
				probe_read();
				block[i] = probe_value;
				crc = crc_step(crc, block[i]);
			}
			tx('B'); tx_hex(bank); tx_word(offset);
			for (i = 0; i < 128; i++) tx_hex(block[i]);
			tx_word(crc); tx_word(crc); tx('\n');
		}
	}
	tx('E'); tx('N'); tx('D'); tx('\n');
	lcd_clear();
	text("TRANSFER GESENDET.\n");
	text("ESP WEB: ERFOLG PRUEFEN!\n");
	text("ENTER: MENUE  OFF: AUS");
	while (wait_key() != 13) {}
}

static void menu(void) {
	byte key, pattern;
	for (;;) {
		lcd_clear();
		text("RAM-ERHALTUNG 6000SL\n");
		text("1-3: MUSTER SCHREIBEN!\n");
		text("R: RAM AN ESP SENDEN\n");
		text("OFF: AUSSCHALTEN\n\n");
		text("ACHTUNG: 1-3 LOESCHEN RAM!\n");
		text("ESP ZUERST VORBEREITEN.");
		key = wait_key();
		if (key == 'r' || key == 'R') dump_ram();
		else if (key >= '1' && key <= '3') {
			pattern = key;
			lcd_clear();
			text("ALLE BANKEN LOESCHEN!\n");
			text("MUSTER "); lcd_putchar(pattern); lcd_putchar('\n');
			text("REFERENZ GEHT DIREKT AN ESP.\n");
			text("ENTER: START ESC: ABBRUCH");
			do { key = wait_key(); } while (key != 13 && key != 27);
			if (key == 13) {
				retention_fill_pattern = pattern == '1' ? 0x00 :
				                         pattern == '2' ? 0x55 : 0xaa;
				retention_fill();
			}
		}
	}
}

void after_fill(void) {
	softserial_delay = 25;
	lcd_init();
	lcd_clear();
	keyboard_init();
	dump_ram();
	menu();
}

void main(void) {
	softserial_delay = 25;
	if (bank_register() > 3) {
		text("PORT 53 NICHT 0..3.\n");
		text("TEST GESPERRT. OFF: AUS");
		for (;;) if (pressed(7, 1)) poweroff();
	}
	menu();
}
