#define VGLDK_NO_SOUND
#include <vgldk.h>

byte probe_bank, probe_offset, probe_value;
static byte results[4][16];
static byte original_bank;
static byte sequence;
static byte markers_written;
byte full_mask, full_fail;

extern void full_test(void);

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
	ld a, (_probe_offset)
	ld l, a
	ld h, #0xdf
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

void probe_write(void) __naked {
	__asm
	ld a, (_probe_bank)
	ld c, a
	ld a, (_probe_offset)
	ld l, a
	ld h, #0xdf
	ld a, (_probe_value)
	ld d, a
	in a, (0x53)
	ld b, a
	ld a, c
	out (0x53), a
	ld (hl), d
	ld a, b
	out (0x53), a
	ret
	__endasm;
}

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

byte wait_key(void) {
	for (;;) {
		if (pressed(7, 1)) poweroff();
		if (pressed(7, 0x20)) {
			while (pressed(7, 0x20)) {
				if (pressed(7, 1)) poweroff();
			}
			return 1;
		}
		if (pressed(5, 4)) {
			while (pressed(5, 4)) {
				if (pressed(7, 1)) poweroff();
			}
			return 0;
		}
		if (pressed(7, 0x10)) {
			while (pressed(7, 0x10)) {
				if (pressed(7, 1)) poweroff();
			}
			return 2;
		}
	}
}

static byte expected(byte bank, byte offset, byte run) {
	if (offset == 0) return 'R';
	if (offset == 1) return '6';
	if (offset == 2) return 'K';
	if (offset == 3) return '0' + bank;
	if (offset == 4) return run;
	return (byte)(0xa5 ^ (bank * 0x31) ^ (offset * 0x17) ^ run);
}

static void sample(void) {
	byte bank, offset;
	for (bank = 0; bank < 4; bank++) {
		probe_bank = bank;
		for (offset = 0; offset < 16; offset++) {
			probe_offset = offset;
			probe_read();
			results[bank][offset] = probe_value;
		}
	}
}

static byte identify(byte bank) {
	byte id, offset;
	for (id = 0; id < 4; id++) {
		for (offset = 0; offset < 16; offset++)
			if (results[bank][offset] != expected(id, offset, results[bank][4])) break;
		if (offset == 16) return id;
	}
	return 255;
}

static void show(void) {
	byte bank, id, mask = 0, count = 0;
	const char *hex = "0123456789ABCDEF";
	lcd_clear();
	text("RAM TEST: STICHPROBE DF00-DF0F\n");
	text("PORT 53  MARKIERUNG\n");
	for (bank = 0; bank < 4; bank++) {
		id = identify(bank);
		lcd_putchar('0' + bank);
		text(" -> ");
		if (id == 255) text("KEINE/GESTOERT");
		else {
			text("BANK "); lcd_putchar('0' + id);
			text(" LAUF "); lcd_putchar(hex[results[bank][4] >> 4]);
			lcd_putchar(hex[results[bank][4] & 15]);
			if (markers_written && results[bank][4] == sequence)
				mask |= 1u << id;
		}
		lcd_putchar('\n');
	}
	if (markers_written) {
		for (bank = 0; bank < 4; bank++)
			if (mask & (1u << bank)) count++;
		text("VERSCHIEDENE MARKER: ");
		lcd_putchar('0' + count);
		lcd_putchar('\n');
	}
	text("\nNUR 16 BYTES JE BANK GEPRUEFT.\n");
	text("FOTO MACHEN UND VERGLEICHEN!\n");
	text("ENTER: MARKER   F: RAM-TEST\n");
	text("ESC: ERNEUT LESEN  OFF: AUS");
}

static void write_markers(void) {
	byte bank, offset, conflict;
	sequence = 0;
	do {
		conflict = 0;
		for (bank = 0; bank < 4; bank++)
			if (identify(bank) != 255 && results[bank][4] == sequence)
				conflict = 1;
		if (conflict) sequence++;
	} while (conflict);
	for (bank = 0; bank < 4; bank++) {
		probe_bank = bank;
		for (offset = 0; offset < 16; offset++) {
			probe_offset = offset;
			probe_value = expected(bank, offset, sequence);
			probe_write();
		}
	}
}

void full_done(void) {
	byte bank, bit = 1, passed = 0;
	lcd_init();
	lcd_clear();
	text("RAM-VOLLTEST: ERGEBNIS\n");
	for (bank = 0; bank < 4; bank++, bit <<= 1) {
		lcd_putchar('0' + bank);
		text(" -> ");
		if (!(full_mask & bit)) text("NICHT GETESTET");
		else if (full_fail & bit) text("FEHLER");
		else { text("8192 BYTES OK"); passed++; }
		lcd_putchar('\n');
	}
	text("\nOK: "); lcd_putchar('0' + passed);
	text(" X 8 KIB (SIEHE ANLEITUNG)\n");
	text("FOTO MACHEN. OFF: AUS");
	for (;;) if (pressed(7, 1)) poweroff();
}

static void start_full(void) {
	byte bank, id;
	full_mask = 0;
	if (markers_written) {
		for (bank = 0; bank < 4; bank++) {
			id = identify(bank);
			if (id < 4 && results[bank][4] == sequence)
				full_mask |= (1u << id);
		}
	}
	lcd_clear();
	if (!full_mask) {
		text("ZUERST MARKER SCHREIBEN UND\n");
		text("BANKEN ERKENNEN. ENTER WEITER.");
		wait_key();
		return;
	}
	text("VOLLTEST LOESCHT GANZE BANKEN!\n");
	text("AUCH BILDSCHIRM UND ARBEITSRAM.\n");
	text("MARKER GEHEN VERLOREN.\n");
	text("TEST NICHT UNTERBRECHEN!\n\n");
	text("ENTER: TESTEN  ESC: ABBRUCH");
	if (wait_key() == 1) full_test();
}

void main(void) {
	byte key;
	markers_written = 0;
	original_bank = bank_register();
	if (original_bank > 3) {
		text("RAM TEST ABGEBROCHEN\nPORT 53 NICHT 0..3. OFF: AUS");
		for (;;) if (pressed(7, 1)) poweroff();
	}
	lcd_clear();
	text("RAM TEST - WARNUNG!\n");
	text("START BENUTZT BEREITS RAM.\n");
	text("GESPEICHERTE DATEN KOENNEN\n");
	text("VERLOREN GEHEN. DATEN SICHERN!\n\n");
	text("ENTER: BANKEN LESEN  OFF: AUS");
	while (wait_key() != 1) {}
	for (;;) {
		sample();
		show();
		key = wait_key();
		if (key == 2) {
			start_full();
		} else if (key == 1) {
			lcd_clear();
			text("WARNUNG: SCHREIBT TESTMUSTER!\n");
			text("DATEN KOENNEN VERLOREN GEHEN.\n");
			text("ENTER: SCHREIBEN  ESC: ABBRUCH\n");
			if (wait_key() == 1) {
				write_markers();
				markers_written = 1;
				sample();
				show();
				text("\nOFF, DANN WIEDER EINSCHALTEN.");
				key = wait_key();
				if (key == 2) start_full();
			}
		}
	}
}
