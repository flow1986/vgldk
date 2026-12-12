#define VGLDK_NO_SOUND
#define LCD_FONT_6x8
#include <vgldk.h>
#include <arch/gl6000sl/mouse.h>
#include <arch/gl6000sl/softserial.h>

byte probe_bank, probe_value;
word probe_address;
word cart_address;
byte selected_rom_bank;
static byte results[4][16];
byte original_bank;
static byte sequence;
static byte markers_written;
byte full_mask, full_fail;
byte retention_fill_pattern;
static byte tx_byte;
static byte dump_baud_index;

#define DEFAULT_DUMP_BAUD_INDEX 0
static const word dump_bauds[] = {9600, 14400, 19200, 23040};
static const byte dump_delays[] = {25, 11, 4, 1};

extern void full_test(void);
extern void retention_fill(void);
extern void mega_menu(void);
extern void cart_copy(void);
extern int mega_serial_getchar(void);
extern int mega_serial_calibrate(void);
static void text(const char *s);
static byte pressed(byte row, byte mask);
byte wait_key(void);

static void select_dump_baud(void) {
	dump_baud_index++;
	if (dump_baud_index >= sizeof(dump_bauds) / sizeof(dump_bauds[0]))
		dump_baud_index = 0;
	softserial_delay = dump_delays[dump_baud_index];
}

static void show_dump_baud(void) {
	word baud = dump_bauds[dump_baud_index];
	lcd_putchar('0' + baud / 10000);
	lcd_putchar('0' + (baud / 1000) % 10);
	lcd_putchar('0' + (baud / 100) % 10);
	lcd_putchar('0' + (baud / 10) % 10);
	lcd_putchar('0' + baud % 10);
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

word crc_step(word crc, byte value) {
	byte i;
	crc ^= (word)value << 8;
	for (i = 0; i < 8; i++)
		crc = (crc & 0x8000) ? (crc << 1) ^ 0x1021 : crc << 1;
	return crc;
}

byte rom_block[128];

void dump_own_cartridge(void) {
	byte bank, i;
	word offset, crc1, crc2;
	lcd_clear();
	text("EIGENE MEGACART: 4 X 16 KIB\n");
	text("KEIN HOT-SWAP! NICHT ENTFERNEN.\n");
	text("ESP MUSS BEREIT SEIN.\n");
	text("ENTER: SENDEN ESC: ABBRUCH");
	if (wait_key() != 1) return;
	text("\nTRANSFER LAEUFT. OFF: AUS");
	tx('G'); tx('L'); tx('6'); tx('C'); tx('R'); tx('T'); tx('1'); tx('\n');
	for (bank = 0; bank < 4; bank++) {
		selected_rom_bank = 0x20 + bank;
		for (offset = 0; offset < 0x4000; offset += 128) {
			if (pressed(7, 1)) poweroff();
			cart_address = 0x8000 + offset;
			cart_copy();
			crc1 = 0xffff;
			for (i = 0; i < 128; i++) crc1 = crc_step(crc1, rom_block[i]);
			tx('B'); tx_hex(bank); tx_word(offset);
			for (i = 0; i < 128; i++) tx_hex(rom_block[i]);
			cart_copy();
			crc2 = 0xffff;
			for (i = 0; i < 128; i++) crc2 = crc_step(crc2, rom_block[i]);
			tx_word(crc1); tx_word(crc2); tx('\n');
		}
	}
	tx('E'); tx('N'); tx('D'); tx('\n');
	lcd_clear();
	text("EIGENE MEGACART GESENDET.\n");
	text("ESP-STATUS PRUEFEN. TASTE.");
	wait_key();
}

static void dump_rom_window(void) {
	word offset, crc1, crc2;
	byte i;
	const volatile byte *rom = (const volatile byte *)0;

	lcd_clear();
	text("ROM-DUMP: CPU-FENSTER 0000-3FFF\n");
	text("16 KIB, NUR LESEZUGRIFF\n");
	text("ESP MUSS AM PARALLELPORT LAUFEN.\n");
	text("OFF BRICHT NACH BLOCK AB.\n");

	tx('G'); tx('L'); tx('6'); tx('R'); tx('O'); tx('M'); tx('1'); tx('\n');
	for (offset = 0; offset < 0x4000; offset += 128) {
		if (pressed(7, 1)) poweroff();
		crc1 = crc2 = 0xffff;
		for (i = 0; i < 128; i++) {
			rom_block[i] = rom[offset + i];
			crc1 = crc_step(crc1, rom_block[i]);
		}
		for (i = 0; i < 128; i++)
			crc2 = crc_step(crc2, rom[offset + i]);

		tx('B');
		tx_word(offset);
		for (i = 0; i < 128; i++) tx_hex(rom_block[i]);
		tx_word(crc1);
		tx_word(crc2);
		tx('\n');
	}
	tx('E'); tx('N'); tx('D'); tx('\n');

	lcd_clear();
	text("ROM-FENSTER UEBERTRAGEN.\n");
	text("WEBSEITE: DUMP HERUNTERLADEN.\n");
	text("ENTER/ESC: MENUE  OFF: AUS");
	wait_key();
}

static void display_hex(byte value) {
	const char *hex = "0123456789ABCDEF";
	lcd_putchar(hex[value >> 4]);
	lcd_putchar(hex[value & 15]);
}

static void display_matrix_bits(byte value) {
	byte bit;
	for (bit = 1; bit; bit <<= 1)
		lcd_putchar(value & bit ? '.' : 'X');
}

void keyboard_diagnostic(void) {
	byte row, first = 1;
	byte in1[8], in2[8], old1[8], old2[8];
	byte x, y, control, old_x = 0, old_y = 0, old_control = 0;
	byte mouse_changed;

	lcd_clear();
	text("TASTATUR  IN1       IN2\n");
	lcd_text_row = 11;
	text("ENTER/ESC: ZURUECK  OFF: AUS");
	for (;;) {
		for (row = 0; row < 8; row++) {
			keyboard_matrix_out(0xff - (1 << row));
			in1[row] = keyboard_matrix_in1();
			in2[row] = keyboard_matrix_in2();
		}
		keyboard_matrix_out(0xff);
		if (!(in1[7] & 1)) poweroff();
		if (!(in1[7] & 0x20) || !(in1[5] & 4)) return;

		x = mouse_x;
		y = mouse_y;
		control = mouse_port_control;
		mouse_changed = first;
		for (row = 0; row < 8; row++) {
			if (first || in1[row] != old1[row] || in2[row] != old2[row]) {
				lcd_text_col = 0;
				lcd_text_row = row + 1;
				lcd_putchar('0' + row);
				text(": ");
				display_matrix_bits(in1[row]);
				text("  ");
				display_matrix_bits(in2[row]);
				mouse_changed = 1;
			}
			old1[row] = in1[row];
			old2[row] = in2[row];
		}
		if (mouse_changed) {
			lcd_text_col = 0;
			lcd_text_row = 9;
			text("INT UDLR:");
			lcd_putchar(in1[2] & 1 ? '.' : 'X');
			lcd_putchar(in1[5] & 1 ? '.' : 'X');
			lcd_putchar(in1[3] & 1 ? '.' : 'X');
			lcd_putchar(in1[4] & 1 ? '.' : 'X');
			text(" LR:");
			lcd_putchar(in2[6] & 1 ? '.' : 'X');
			lcd_putchar(in2[7] & 1 ? '.' : 'X');
			text(" EXT LR:");
			lcd_putchar(in1[0] & 1 ? '.' : 'X');
			lcd_putchar(in1[1] & 1 ? '.' : 'X');
		}
		if (first || x != old_x || y != old_y || control != old_control) {
			lcd_text_col = 0;
			lcd_text_row = 10;
			text("EXT X:"); display_hex(x);
			text(" Y:"); display_hex(y);
			text(" P21:"); display_hex(control);
			old_x = x;
			old_y = y;
			old_control = control;
		}
		first = 0;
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

void probe_write(void) __naked {
	__asm
	ld a, (_probe_bank)
	ld c, a
	ld hl, (_probe_address)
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

static byte read_ram_dump_byte(byte bank, word address) {
	probe_bank = bank;
	probe_address = address;
	probe_read();
	return probe_value;
}

static void send_banked_block(byte bank, word offset, byte ram) {
	word crc1 = 0xffff, crc2 = 0xffff;
	word address = (ram ? 0xc000 : 0) + offset;
	byte i;
	const volatile byte *rom = (const volatile byte *)0;

	for (i = 0; i < 128; i++) {
		rom_block[i] = ram ? read_ram_dump_byte(bank, address + i) : rom[offset + i];
		crc1 = crc_step(crc1, rom_block[i]);
	}
	if (ram) {
		crc2 = crc1;
	} else {
		for (i = 0; i < 128; i++) {
			crc2 = crc_step(crc2, rom[offset + i]);
		}
	}

	tx('B');
	tx_hex(bank);
	tx_word(offset);
	for (i = 0; i < 128; i++) tx_hex(rom_block[i]);
	tx_word(crc1);
	tx_word(crc2);
	tx('\n');
}

static void test_dump_transfer(void) {
	byte i;
	word crc = 0xffff;

	tx('G'); tx('L'); tx('6'); tx('T'); tx('S'); tx('T'); tx('1'); tx('\n');
	for (i = 0; i < 128; i++) crc = crc_step(crc, (byte)(i ^ 0xa5));
	tx('T');
	for (i = 0; i < 128; i++) tx_hex((byte)(i ^ 0xa5));
	tx_word(crc);
	tx('\n');

	lcd_clear();
	text("TESTDATEN GESENDET.\n");
	text("ESP-STATUS IM WEB PRUEFEN.\n");
	text("BAUD: ");
	show_dump_baud();
	text(" ENTER ZURUECK");
	wait_key();
}

byte internal_rom_bank(void) __naked {
	__asm
	in a, (0x50)
	ret
	__endasm;
}

static void select_internal_rom_bank(void) __naked {
	__asm
	ld a, (_selected_rom_bank)
	out (0x50), a
	ret
	__endasm;
}

static void dump_internal_rom(void) {
	byte bank, old_bank = internal_rom_bank();
	word offset;

	lcd_clear();
	text("ROM-BANKS 0..63 (MAME).\n");
	text("HARDWARE NICHT VERIFIZIERT!\n");
	text("BANKPORT WIRD UMGESCHALTET.\n");
	text("ENTER: START  ESC: ABBRUCH");
	if (wait_key() != 1) return;

	if (old_bank > 63) {
		lcd_clear();
		text("PORT 50 NICHT 0..63.\n");
		text("ROM-DUMP ABGEBROCHEN.\n");
		wait_key();
		return;
	}

	lcd_clear();
	text("INTERN-ROM 64 X 16 KIB\n");
	text("MODELLBANKING, UNGETESTET.\n");
	text("TRANSFER DAUERT CA. 40 MIN.\n");
	text("OFF BRICHT AB.\n");

	tx('G'); tx('L'); tx('6'); tx('R'); tx('O'); tx('M'); tx('2'); tx('\n');
	for (bank = 0; bank < 64; bank++) {
		selected_rom_bank = bank;
		select_internal_rom_bank();
		for (offset = 0; offset < 0x4000; offset += 128) {
			if (pressed(7, 1)) {
				selected_rom_bank = old_bank;
				select_internal_rom_bank();
				poweroff();
			}
			send_banked_block(bank, offset, 0);
		}
	}
	selected_rom_bank = old_bank;
	select_internal_rom_bank();
	tx('E'); tx('N'); tx('D'); tx('\n');

	lcd_clear();
	text("INTERN-ROM UEBERTRAGEN.\n");
	text("WEB: DUMP HERUNTERLADEN.\n");
	text("ENTER/ESC: MENUE  OFF: AUS");
	wait_key();
}

static void dump_ram(void) {
	byte bank;
	word offset;

	lcd_clear();
	text("RAM-SNAPSHOT: 4 X 8 KIB\n");
	text("C000-DFFF, NUR LESEZUGRIFF.\n");
	text("PROGRAMM-RAM IST ENTHALTEN.\n");
	text("OFF BRICHT NACH BLOCK AB.\n");

	tx('G'); tx('L'); tx('6'); tx('R'); tx('A'); tx('M'); tx('1'); tx('\n');
	for (bank = 0; bank < 4; bank++) {
		for (offset = 0; offset < 0x2000; offset += 128) {
			if (pressed(7, 1)) poweroff();
			send_banked_block(bank, offset, 1);
		}
	}
	tx('E'); tx('N'); tx('D'); tx('\n');

	lcd_clear();
	text("RAM-DUMP UEBERTRAGEN.\n");
	text("WEB: DUMP HERUNTERLADEN.\n");
	text("ENTER/ESC: MENUE  OFF: AUS");
	wait_key();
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
		{
			byte key = keyboard_inkey();
			if (key == 'm' || key == 'M') mega_menu();
			if (key == 'k' || key == 'K') return 3;
			if (key == 'd' || key == 'D') return 4;
			if (key == 'i' || key == 'I') return 5;
			if (key == 'r' || key == 'R') return 6;
			if (key == 'b' || key == 'B') return 7;
			if (key == 't' || key == 'T') return 8;
			if (key == 'w' || key == 'W') return 9;
			if (key == 'x' || key == 'X') return 10;
			if (key == 's' || key == 'S') return 11;
			if (key == 'p' || key == 'P') return 12;
			if (key == 'g' || key == 'G') return 13;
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
			probe_address = 0xdf00 + offset;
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
	text("RAM TEST DF00-DF0F (16 BYTES)\n");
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
	text("ENTER: MARKER  F: VOLLTEST!\n");
	text("B:BAUD ");
	show_dump_baud();
	text(" T: TEST\n");
	text("K:KEY D:ROM I:INT R:RAM\n");
	text("W:MONITOR X:CART S:KONSOLE\n");
	text("P:MARKER G:MUSTERTEST\n");
	text("M:MENUE OFF:AUS FOTO MACHEN");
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
			probe_address = 0xdf00 + offset;
			probe_value = expected(bank, offset, sequence);
			probe_write();
		}
	}
}

static void show_full_result(void) {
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
	text("R:RAM I:INT B:BAUD T:TEST\n");
	text("W:MONITOR X:CART S:KONSOLE\n");
	text("BAUD: ");
	show_dump_baud();
	text("\nP:MARKER G:MUSTER M:MENUE OFF");
}

static byte read_hex(word *value, byte digits) {
	byte key, n, i;
	*value = 0;
	for (i = 0; i < digits;) {
		if (pressed(7, 1)) poweroff();
		if (pressed(5, 4)) return 0;
		key = keyboard_inkey();
		if (key == 'm' || key == 'M') mega_menu();
		if (key >= '0' && key <= '9') n = key - '0';
		else if (key >= 'a' && key <= 'f') n = key - 'a' + 10;
		else if (key >= 'A' && key <= 'F') n = key - 'A' + 10;
		else continue;
		*value = (*value << 4) | n;
		lcd_putchar("0123456789ABCDEF"[n]);
		i++;
	}
	return 1;
}

void fill_retention_ram(void) {
	word choice;
	lcd_clear();
	text("ALLE BANKEN WERDEN GELOESCHT!\n");
	text("AUCH DATEIEN UND SYSTEMDATEN.\n");
	text("KEINE WIEDERHERSTELLUNG.\n");
	text("ENTER: WEITER ESC: ABBRUCH");
	if (wait_key() != 1) return;
	lcd_clear();
	text("MUSTER 1, 2 ODER 3: ");
	if (!read_hex(&choice, 1) || choice < 1 || choice > 3) {
		text("\nUNGUELTIG / ABBRUCH");
		wait_key();
		return;
	}
	retention_fill_pattern = choice == 1 ? 0x00 : choice == 2 ? 0x55 : 0xaa;
	lcd_clear();
	text("LETZTE WARNUNG: ALLES LOESCHEN\n");
	text("MUSTER "); lcd_putchar('0' + choice);
	text(" BANK 0-3, C000-DFFF.\n");
	text("DANACH SOFORT DUMP MIT R.\n");
	text("ENTER: LOESCHEN ESC: ABBRUCH");
	if (wait_key() == 1) retention_fill();
}

static const word retention_addresses[] = {
	0xc800, 0xcd00, 0xd200, 0xd500, 0xd900, 0xdd00
};

static byte retention_pattern(byte bank, byte site, byte offset, byte run) {
	if (offset == 0) return 0x52;
	if (offset == 1) return 0x50;
	if (offset == 2) return bank;
	if (offset == 3) return site;
	if (offset == 4) return run;
	return (byte)(0xa5 ^ (bank * 0x31) ^ (site * 0x47) ^ (offset * 0x17) ^ run);
}

void retention_test(void) {
	word bank, run;
	byte site, offset, matches, key;
	lcd_clear();
	text("RAM-ERHALTUNG - EXPERIMENT\n");
	text("SCHREIBEN ZERSTOERT DATEN!\n");
	text("BANKEN KOENNEN SICH SPIEGELN.\n");
	text("VORHER ALLES SICHERN!\n");
	text("ENTER: WEITER  ESC: ABBRUCH");
	if (wait_key() != 1) return;
	lcd_clear();
	text("BANK 0-3 (HEX): ");
	if (!read_hex(&bank, 1) || bank > 3) {
		text("\nUNGUELTIG / ABBRUCH"); wait_key(); return;
	}
	text("\nLAUFKENNUNG 00-FF (HEX): ");
	if (!read_hex(&run, 2)) return;
	text("\nR: LESEN   W: SCHREIBEN\nESC: ABBRUCH");
	key = wait_key();
	if (key != 6 && key != 9) return;
	if (key == 9) {
		if (bank == original_bank) {
			text("\nAKTIVE BANK: NICHT SCHREIBBAR.");
			wait_key(); return;
		}
		lcd_clear();
		text("WARNUNG: 6 X 8 BYTES\n");
		text("IN BANK "); lcd_putchar('0' + bank);
		text(" WERDEN UEBERSCHRIEBEN!\n");
		text("AUCH DATEIEN / ALIAS-RAM!\n");
		text("ENTER: SCHREIBEN ESC: ABBRUCH");
		if (wait_key() != 1) return;
		for (site = 0; site < 6; site++) {
			probe_bank = (byte)bank;
			for (offset = 0; offset < 8; offset++) {
				probe_address = retention_addresses[site] + offset;
				probe_value = retention_pattern((byte)bank, site, offset, (byte)run);
				probe_write();
			}
		}
	}
	lcd_clear();
	text("BANK "); lcd_putchar('0' + bank);
	text(" LAUF "); display_hex((byte)run); text("  TREFFER/8\n");
	for (site = 0; site < 6; site++) {
		matches = 0;
		probe_bank = (byte)bank;
		for (offset = 0; offset < 8; offset++) {
			probe_address = retention_addresses[site] + offset;
			probe_read();
			if (probe_value == retention_pattern((byte)bank, site, offset, (byte)run))
				matches++;
		}
		display_hex((byte)(retention_addresses[site] >> 8));
		display_hex((byte)retention_addresses[site]);
		text(": "); lcd_putchar('0' + matches); text("/8\n");
	}
	text("FOTO! ENTER/ESC: ZURUECK");
	wait_key();
}

void ram_monitor(void) {
	word bank, address, value;
	byte old;
	const char *hex = "0123456789ABCDEF";
	lcd_clear();
	text("RAM-MONITOR: HEX-EINGABE\n");
	text("SCHREIBEN KANN DATEN ZERSTOEREN!\n");
	text("BANKEN KOENNEN ALIAS SEIN.\n");
	text("ENTER: WEITER ESC: ZURUECK");
	if (wait_key() != 1) return;
	lcd_clear();
	text("BANK 0-3: ");
	if (!read_hex(&bank, 1)) return;
	if (bank > 3) {
		text("\nUNGUELTIGE BANK. TASTE.");
		wait_key();
		return;
	}
	text("\nADRESSE C000-DFFF: ");
	if (!read_hex(&address, 4)) return;
	if (address < 0xc000 || address >= 0xe000) {
		text("\nUNGUELTIGE ADRESSE. TASTE.");
		wait_key();
		return;
	}
	probe_bank = (byte)bank;
	probe_address = address;
	probe_read();
	old = probe_value;
	text("\nALT: ");
	lcd_putchar(hex[old >> 4]);
	lcd_putchar(hex[old & 15]);
	if (bank == bank_register()) {
		text("\nAKTIVE BANK: NUR LESEN.\nTASTE.");
		wait_key();
		return;
	}
	text("\nNEUER WERT (ESC: NUR LESEN): ");
	if (!read_hex(&value, 2)) return;
	text("\nENTER: SCHREIBEN ESC: ABBRUCH");
	if (wait_key() != 1) return;
	probe_value = (byte)value;
	probe_write();
	probe_read();
	if (probe_value == (byte)value) text("\nRUECKLESEN OK. TASTE.");
	else text("\nSCHREIBFEHLER! TASTE.");
	wait_key();
}

void serial_console(void) {
	char incoming[129];
	byte used = 0, key, i, receiving = 0;
	int received;
	word idle = 0;
	softserial_delay = 25;
	lcd_clear();
	text("SERIELLE KONSOLE 9600 BAUD\n");
	text("ESP: KONSOLE AN, 9600 BAUD\n");
	text("WEB: SENDEN MIT QUITTUNG\n");
	text("ESC: DIAGNOSE OFF: AUS\n\n");
	for (;;) {
		received = receiving ? mega_serial_getchar() : mega_serial_calibrate();
		if (!receiving && received == 0) received = -1;
		else if (!receiving && received == 1) {
			receiving = 1;
			idle = 0;
			tx(6);
			continue;
		}
		if (received == -2) {
			used = 0;
			receiving = 0;
			idle = 0;
			text("\nEMPFANGSFEHLER\n");
		} else if (received >= 0) {
			idle = 0;
			if ((received >= 32 && received <= 126 && used < 128) || received == '\n') {
				if (received != '\n') incoming[used++] = (char)received;
				tx(6);
				if (received == '\n') {
					for (i = 0; i < used; i++) lcd_putchar(incoming[i]);
					lcd_putchar('\n');
					used = 0;
					receiving = 0;
				}
			} else {
				tx(21);
				used = 0;
				receiving = 0;
				text("\nUNGUELTIGE EINGABE\n");
			}
			continue;
		}
		if (used || receiving) {
			if (++idle == 40000) {
				if (used) {
					tx(21);
					text("\nEMPFANG ABGEBROCHEN\n");
				}
				used = 0;
				receiving = 0;
				idle = 0;
			}
			continue;
		}
		if (pressed(7, 1)) poweroff();
		if (pressed(5, 4)) {
			softserial_delay = dump_delays[dump_baud_index];
			return;
		}
		key = keyboard_inkey();
		if (key == '\r' || key == '\n') {
			tx('\n');
			lcd_putchar('\n');
		} else if (key >= 32 && key <= 126) {
			tx(key);
			lcd_putchar(key);
		}
	}
}

void full_done(void) {
	byte key;
	dump_baud_index = DEFAULT_DUMP_BAUD_INDEX;
	softserial_delay = dump_delays[dump_baud_index];
	for (;;) {
		show_full_result();
		key = wait_key();
		if (key == 5) dump_internal_rom();
		else if (key == 6) dump_ram();
		else if (key == 7) {
			select_dump_baud();
		} else if (key == 8) {
			test_dump_transfer();
		} else if (key == 9) {
			ram_monitor();
		} else if (key == 10) {
			dump_own_cartridge();
		} else if (key == 11) {
			serial_console();
		} else if (key == 12) {
			retention_test();
		} else if (key == 13) {
			fill_retention_ram();
		}
	}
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
	dump_baud_index = DEFAULT_DUMP_BAUD_INDEX;
	softserial_delay = dump_delays[dump_baud_index];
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
		} else if (key == 3) {
			keyboard_diagnostic();
			sample();
			show();
		} else if (key == 4) {
			dump_rom_window();
			sample();
			show();
		} else if (key == 5) {
			dump_internal_rom();
			sample();
			show();
		} else if (key == 6) {
			dump_ram();
			sample();
			show();
		} else if (key == 7) {
			select_dump_baud();
			sample();
			show();
		} else if (key == 8) {
			test_dump_transfer();
			sample();
			show();
		} else if (key == 9) {
			ram_monitor();
			sample();
			show();
		} else if (key == 10) {
			dump_own_cartridge();
			sample();
			show();
		} else if (key == 11) {
			serial_console();
			sample();
			show();
		} else if (key == 12) {
			retention_test();
			sample();
			show();
		} else if (key == 13) {
			fill_retention_ram();
			sample();
			show();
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
				else if (key == 5) dump_internal_rom();
				else if (key == 6) dump_ram();
			}
		}
	}
}
