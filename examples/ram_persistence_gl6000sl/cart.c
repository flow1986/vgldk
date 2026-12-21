#define VGLDK_NO_SOUND
#define LCD_FONT_6x8
#include <vgldk.h>
#include <arch/gl6000sl/softserial.h>

byte probe_bank, probe_value, retention_fill_pattern;
word probe_address;
static byte tx_byte;
static byte block[128];

#define EDITOR_TEXT_START 0xc008
#define EDITOR_SECONDARY_START 0xdca0
#define EDITOR_MAX_PROBE_LENGTH 7168
#define BASIC_HEADER_START 0xc800
#define BASIC_PROGRAM_START 0xc809
#define BASIC_PROGRAM_LIMIT 0xd534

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

void editor_test(void) {
	static const char expected[] = "Textverarbeitung 3\r";
	static const word copies[] = {0xc008, 0xdca0};
	byte active, i, copy;
	lcd_clear();
	text("EDITOR: 3 -> 4\n");
	text("2 BYTES IN BANK 3!\n");
	text("KANN DATEN ZERSTOEREN!\n");
	text("ENTER: SCHREIBEN ESC: ABBRUCH");
	if (wait_key() != 13) return;

	active = bank_register();
	if (active > 3 || active == 3) {
		text("\nBANK 3 AKTIV/UNBEKANNT.\nKEIN ZIELSCHREIBEN. TASTE.");
		wait_key();
		return;
	}
	probe_bank = 3;
	for (copy = 0; copy < 2; copy++) {
		for (i = 0; i < sizeof(expected) - 1; i++) {
			probe_address = copies[copy] + i;
			probe_read();
			if (probe_value != (byte)expected[i]) {
				text("\nTEXT PASST NICHT.\nKEIN ZIELSCHREIBEN. TASTE.");
				wait_key();
				return;
			}
		}
	}
	probe_bank = active;
	probe_address = copies[1] + 17;
	probe_read();
	if (probe_value == '3' || bank_register() != active) {
		text("\nBANK ALIAS MOEGLICH.\nKEIN ZIELSCHREIBEN. TASTE.");
		wait_key();
		return;
	}
	probe_bank = 3;
	for (copy = 0; copy < 2; copy++) {
		probe_address = copies[copy] + 17;
		probe_value = '4';
		probe_write();
		probe_read();
		if (probe_value != '4') {
			text("\nSCHREIBFEHLER!\nTEILAENDERUNG MOEGLICH. TASTE.");
			wait_key();
			return;
		}
	}
	text("\nBEIDE BYTES GELESEN: 4.\nOFF: AUS UND EDITOR PRUEFEN.");
	wait_key();
}

static byte ram_read_byte(byte bank, word address) {
	probe_bank = bank;
	probe_address = address;
	probe_read();
	return probe_value;
}

static byte ram_write_byte(byte bank, word address, byte value) {
	probe_bank = bank;
	probe_address = address;
	probe_value = value;
	probe_write();
	probe_read();
	return probe_value == value;
}

static byte editor_store_byte(word *address, byte value) {
	if (!ram_write_byte(3, *address, value)) return 0;
	(*address)++;
	return 1;
}

static byte editor_target_status(byte active) {
	byte i, same;
	static const byte signature[] = {'W', 'A', 'N', 'G'};
	for (i = 0; i < sizeof(signature); i++)
		if (ram_read_byte(3, 0xc000 + i) != signature[i]) return 1;
	if (ram_read_byte(3, 0xc004) != 0x08 ||
	    ram_read_byte(3, 0xc005) != 0xc0) return 2;
	if (ram_read_byte(3, 0xc006) != 0x08 ||
	    ram_read_byte(3, 0xc007) != 0xc0) return 3;
	same = 1;
	for (i = 0; i < 16; i++)
		if (ram_read_byte(active, 0xc000 + i) !=
		    ram_read_byte(3, 0xc000 + i)) same = 0;
	return same ? 4 : 0;
}

static byte write_editor_payload(word length) {
	static const char prefix[] = "VGLDK LINE ";
	word line, address;
	byte i;
	for (line = 0; line < length / 16; line++) {
		address = EDITOR_TEXT_START + line * 16;
		for (i = 0; i < sizeof(prefix) - 1; i++)
			if (!editor_store_byte(&address, prefix[i])) return 0;
		if (!editor_store_byte(&address, '0' + (line / 1000) % 10) ||
		    !editor_store_byte(&address, '0' + (line / 100) % 10) ||
		    !editor_store_byte(&address, '0' + (line / 10) % 10) ||
		    !editor_store_byte(&address, '0' + line % 10) ||
		    !editor_store_byte(&address, '\r')) return 0;
	}
	return 1;
}

static word editor_probe_length(byte key) {
	switch (key) {
	case '1': return 64;
	case '2': return 256;
	case '3': return 1024;
	case '4': return 4096;
	case '5': return 6144;
	case '6': return 7168;
	default: return 0;
	}
}

static void show_editor_probe_length(word length) {
	switch (length) {
	case 64: text("64 BYTES\n"); break;
	case 256: text("256 BYTES\n"); break;
	case 1024: text("1024 BYTES\n"); break;
	case 4096: text("4096 BYTES\n"); break;
	case 6144: text("6144 BYTES\n"); break;
	default: text("7168 BYTES\n"); break;
	}
}

static void editor_injection_test(word length) {
	byte active, status;
	word end;
	lcd_clear();
	text("LEERES DOKUMENT!\n");
	text("TESTLAENGE: "); show_editor_probe_length(length);
	text("DCA0 BLEIBT FREI.\n");
	text("ENTER: SCHREIBEN ESC: ABBRUCH");
	if (wait_key() != 13) return;

	active = bank_register();
	if (active > 3 || active == 3) {
		text("\nBANK 3 AKTIV/UNBEKANNT.\nKEIN ZIELSCHREIBEN. TASTE.");
		wait_key();
		return;
	}
	status = editor_target_status(active);
	if (status) {
		text(status == 1 ? "\nWANG SIGNATUR FEHLT." :
		     status == 2 ? "\nSTARTZEIGER NICHT C008." :
		     status == 3 ? "\nDOKUMENT NICHT LEER." :
		                   "\nBANK-ALIAS MOEGLICH.");
		text("\nKEIN ZIELSCHREIBEN. TASTE.");
		wait_key();
		return;
	}
	if (length == 0 || length > EDITOR_MAX_PROBE_LENGTH ||
	    EDITOR_TEXT_START + length > EDITOR_SECONDARY_START) {
		text("\nTESTLAENGE UNSICHER.\nKEIN ZIELSCHREIBEN. TASTE.");
		wait_key();
		return;
	}
	if (!write_editor_payload(length)) {
		text("\nPUFFER TEILWEISE GESCHRIEBEN.\nENDZEIGER UNVERAENDERT. TASTE.");
		wait_key();
		return;
	}
	end = EDITOR_TEXT_START + length;
	if (!ram_write_byte(3, 0xc007, (byte)(end >> 8)) ||
	    !ram_write_byte(3, 0xc006, (byte)end) ||
	    ram_read_byte(3, 0xc004) != 0x08 ||
	    ram_read_byte(3, 0xc005) != 0xc0 ||
	    ram_read_byte(3, 0xc006) != (byte)end ||
	    ram_read_byte(3, 0xc007) != (byte)(end >> 8)) {
		text("\nENDZEIGER FEHLER!\nTEILAENDERUNG MOEGLICH. TASTE.");
		wait_key();
		return;
	}
	lcd_clear();
	text("TEXT + ENDZEIGER OK.\n");
	show_editor_probe_length(length);
	text("OFF: EDITOR PRUEFEN.\nENTER: ZURUECK");
	while (wait_key() != 13) {}
}

void editor_injection_menu(void) {
	byte key;
	word length;
	for (;;) {
		lcd_clear();
		text("EDITOR TEXTTEST\n");
		text("1:64 2:256 3:1K\n");
		text("4:4K 5:6K 6:7K\n");
		text("ESC: ZURUECK");
		key = wait_key();
		if (key == 27) return;
		length = editor_probe_length(key);
		if (length) editor_injection_test(length);
	}
}

static byte basic_target_status(byte active) {
	byte i, same;
	static const byte signature[] = {'J', 'O', 'H', 'N'};
	for (i = 0; i < sizeof(signature); i++)
		if (ram_read_byte(2, BASIC_HEADER_START + i) != signature[i]) return 1;
	same = 1;
	for (i = 0; i < 16; i++)
		if (ram_read_byte(active, BASIC_HEADER_START + i) !=
		    ram_read_byte(2, BASIC_HEADER_START + i)) same = 0;
	return same ? 2 : 0;
}

static word basic_record_length(byte simple, word line) {
	if (!simple) return 22;
	if (line == 0) return 18;
	if (line == 1) return 11;
	return 7;
}

static word basic_line_count(byte key) {
	switch (key) {
	case '1': return 3;
	case '2': return 16;
	case '3': return 64;
	case '4': return 128;
	case '5': return 140;
	default: return 0;
	}
}

static byte basic_store_byte(word *address, byte value) {
	if (!ram_write_byte(2, *address, value)) return 0;
	(*address)++;
	return 1;
}

static byte basic_store_ascii(word *address, const char *value) {
	while (*value)
		if (!basic_store_byte(address, *value++)) return 0;
	return 1;
}

static byte basic_write_record(byte simple, word line, word *address) {
	static const char prefix[] = "BASIC TEST ";
	word start = *address;
	word line_number = (line + 1) * 10;
	byte i;
	if (!basic_store_byte(address, (byte)line_number) ||
	    !basic_store_byte(address, (byte)(line_number >> 8))) return 0;
	if (simple) {
		if (line < 2) {
			if (!basic_store_byte(address, 0xb2) ||
			    !basic_store_byte(address, ' ') ||
			    !basic_store_byte(address, '"') ||
			    !basic_store_ascii(address, line == 0 ? "hello world" : "test") ||
			    !basic_store_byte(address, '"') ||
			    !basic_store_byte(address, 0)) return 0;
		} else if (!basic_store_byte(address, 0x8d) ||
		           !basic_store_byte(address, ' ') ||
		           !basic_store_byte(address, '1') ||
		           !basic_store_byte(address, '0') ||
		           !basic_store_byte(address, 0)) return 0;
	} else {
		if (!basic_store_byte(address, 0xb2) ||
		    !basic_store_byte(address, ' ') ||
		    !basic_store_byte(address, '"') ||
		    !basic_store_ascii(address, prefix)) return 0;
		for (i = 0; i < 4; i++) {
			byte divisor = i == 0 ? 1000 : i == 1 ? 100 : i == 2 ? 10 : 1;
			if (!basic_store_byte(address,
			                      '0' + (line / divisor) % 10)) return 0;
		}
		if (!basic_store_byte(address, '"') ||
		    !basic_store_byte(address, 0)) return 0;
	}
	return *address == start + basic_record_length(simple, line);
}

static word basic_program_end(byte simple, word count) {
	word line, end = BASIC_PROGRAM_START;
	for (line = 0; line < count; line++)
		end += basic_record_length(simple, line) + 2;
	return end;
}

static byte basic_write_program(byte simple, word count) {
	static const byte signature[] = {'J', 'O', 'H', 'N'};
	word line, address = BASIC_PROGRAM_START, first_link = 0, end;
	word record_end, next_end;
	for (line = 0; line < count; line++) {
		if (!basic_write_record(simple, line, &address)) return 0;
		record_end = address;
		if (line == 0) first_link = record_end;
		next_end = line + 1 < count ?
		           record_end + 2 + basic_record_length(simple, line + 1) : 0;
		if (!ram_write_byte(2, record_end, (byte)next_end) ||
		    !ram_write_byte(2, record_end + 1, (byte)(next_end >> 8))) return 0;
		address = record_end + 2;
	}
	end = address;
	if (end != basic_program_end(simple, count) || end > BASIC_PROGRAM_LIMIT)
		return 0;
	if (!ram_write_byte(2, BASIC_HEADER_START + 4, (byte)end) ||
	    !ram_write_byte(2, BASIC_HEADER_START + 5, (byte)(end >> 8)) ||
	    !ram_write_byte(2, BASIC_HEADER_START + 6, 0) ||
	    !ram_write_byte(2, BASIC_HEADER_START + 7, (byte)first_link) ||
	    !ram_write_byte(2, BASIC_HEADER_START + 8, (byte)(first_link >> 8)))
		return 0;
	for (line = 0; line < sizeof(signature); line++)
		if (!ram_write_byte(2, BASIC_HEADER_START + line, signature[line]))
			return 0;
	return 1;
}

static void show_basic_profile(byte key) {
	switch (key) {
	case '1': text("3 ZEILEN / 51 BYTE\n"); break;
	case '2': text("16 ZEILEN / 393 B\n"); break;
	case '3': text("64 ZEILEN / 1545 B\n"); break;
	case '4': text("128 ZEILEN / 3081 B\n"); break;
	default: text("140 ZEILEN / 3369 B\n"); break;
	}
}

static void basic_injection_test(byte key) {
	byte active, status, simple = key == '1';
	word count = basic_line_count(key);
	word end = basic_program_end(simple, count);
	lcd_clear();
	text("BASIC BANK 2 TEST\n");
	show_basic_profile(key);
	text("PROGRAMM WIRD ERSETZT!\n");
	text("VORHER SICHERN!\nENTER: WEITER ESC: ABBRUCH");
	if (wait_key() != 13) return;

	active = bank_register();
	if (active > 3 || active == 2) {
		text("\nBANK 2 AKTIV/UNBEKANNT.\nKEIN ZIELSCHREIBEN. TASTE.");
		wait_key();
		return;
	}
	status = basic_target_status(active);
	if (status) {
		text(status == 1 ? "\nJOHN-HEADER FEHLT." :
		                   "\nBANK-ALIAS MOEGLICH.");
		text("\nKEIN ZIELSCHREIBEN. TASTE.");
		wait_key();
		return;
	}
	if (!count || end > BASIC_PROGRAM_LIMIT) {
		text("\nTESTLAENGE UNSICHER.\nKEIN ZIELSCHREIBEN. TASTE.");
		wait_key();
		return;
	}
	lcd_clear();
	text("BANK 2 WIRD ERSETZT!\n");
	show_basic_profile(key);
	text("ENTER: FINAL SCHREIBEN\nESC: ABBRUCH");
	if (wait_key() != 13) return;
	if (!basic_write_program(simple, count)) {
		text("\nBASIC TEILWEISE GEAENDERT.\nKEIN ROLLBACK. TASTE.");
		wait_key();
		return;
	}
	lcd_clear();
	text("BASIC-PROGRAMM OK.\n");
	show_basic_profile(key);
	text("OFF: LIST/RUN PRUEFEN\nENTER: ZURUECK");
	while (wait_key() != 13) {}
}

void basic_injection_menu(void) {
	byte key;
	for (;;) {
		lcd_clear();
		text("BASIC RAM TEST\n");
		text("1:3 2:16 3:64\n");
		text("4:128 5:140 ZEILEN\n");
		text("ESC: ZURUECK");
		key = wait_key();
		if (key == 27) return;
		if (key >= '1' && key <= '5') basic_injection_test(key);
	}
}

static byte basic_write_token_program(void) {
	static const byte signature[] = {'J', 'O', 'H', 'N'};
	word i, line, record_end, first_link = 0, next_link;
	word address = BASIC_PROGRAM_START;
	byte j;
	for (i = 0; i < 128; i++) {
		line = (i + 1) * 10;
		if (!basic_store_byte(&address, (byte)line) ||
		    !basic_store_byte(&address, (byte)(line >> 8)) ||
		    !basic_store_byte(&address, (byte)(0x80 + i)) ||
		    !basic_store_byte(&address, 0)) return 0;
		record_end = address;
		if (i == 0) first_link = record_end;
		next_link = i < 127 ? record_end + 6 : 0;
		if (!basic_store_byte(&address, (byte)next_link) ||
		    !basic_store_byte(&address, (byte)(next_link >> 8))) return 0;
	}
	if (address != BASIC_PROGRAM_START + 128 * 6 ||
	    address > BASIC_PROGRAM_LIMIT) return 0;
	if (!ram_write_byte(2, BASIC_HEADER_START + 4, (byte)address) ||
	    !ram_write_byte(2, BASIC_HEADER_START + 5, (byte)(address >> 8)) ||
	    !ram_write_byte(2, BASIC_HEADER_START + 6, 0) ||
	    !ram_write_byte(2, BASIC_HEADER_START + 7, (byte)first_link) ||
	    !ram_write_byte(2, BASIC_HEADER_START + 8, (byte)(first_link >> 8)))
		return 0;
	for (j = 0; j < sizeof(signature); j++)
		if (!ram_write_byte(2, BASIC_HEADER_START + j, signature[j]))
			return 0;
	return 1;
}

static void basic_token_injection_test(void) {
	byte active, status;
	lcd_clear();
	text("BASIC TOKENSCAN\n");
	text("128 ZEILEN 80-FF\n");
	text("NUR LIST, NICHT RUN!\nPROGRAMM WIRD ERSETZT!\n");
	text("ENTER: WEITER ESC: ABBRUCH");
	if (wait_key() != 13) return;

	active = bank_register();
	if (active > 3 || active == 2) {
		text("\nBANK 2 AKTIV/UNBEKANNT.\nKEIN ZIELSCHREIBEN. TASTE.");
		wait_key();
		return;
	}
	status = basic_target_status(active);
	if (status) {
		text(status == 1 ? "\nJOHN-HEADER FEHLT." :
		                   "\nBANK-ALIAS MOEGLICH.");
		text("\nKEIN ZIELSCHREIBEN. TASTE.");
		wait_key();
		return;
	}
	lcd_clear();
	text("BANK 2 WIRD ERSETZT!\n");
	text("128 TOKENS 80-FF\n");
	text("ENTER: SCHREIBEN\nESC: ABBRUCH");
	if (wait_key() != 13) return;
	if (!basic_write_token_program()) {
		text("\nBASIC TEILWEISE GEAENDERT.\nKEIN ROLLBACK. TASTE.");
		wait_key();
		return;
	}
	lcd_clear();
	text("TOKENSCAN OK.\n");
	text("128 ZEILEN 80-FF\n");
	text("NUR LIST, NICHT RUN!\n");
	text("ENTER: ZURUECK");
	while (wait_key() != 13) {}
}

void basic_token_menu(void) {
	byte key;
	for (;;) {
		lcd_clear();
		text("BASIC TOKENSCAN\n");
		text("1:128 TOKENS\n");
		text("80-FF / NUR LIST\n");
		text("ESC: ZURUECK");
		key = wait_key();
		if (key == 27) return;
		if (key == '1') basic_token_injection_test();
	}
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
		text("T: EDITOR 3 -> 4\n");
		text("I: TEXT-LAENGE TEST\n");
		text("B: BASIC TEXTTEST\n");
		text("V: TOKEN SCAN\n");
		text("OFF: AUSSCHALTEN\n");
		text("ESP ZUERST VORBEREITEN.");
		key = wait_key();
		if (key == 'r' || key == 'R') dump_ram();
		else if (key == 't' || key == 'T') editor_test();
		else if (key == 'i' || key == 'I') editor_injection_menu();
		else if (key == 'b' || key == 'B') basic_injection_menu();
		else if (key == 'v' || key == 'V') basic_token_menu();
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
