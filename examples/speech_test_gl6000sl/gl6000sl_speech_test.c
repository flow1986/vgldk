#define LCD_FONT_6x8
#define FONT_FULL_ASCII
#define VGLDK_NO_SOUND
#include <vgldk.h>
#include <stdiomin.h>
#include "german_tms_samples.h"
#include "python_wizard_samples.h"

__sfr __at 0x10 speech_port_control;
__sfr __at 0x11 speech_port_data;
__sfr __at 0x51 internal_rom_bank;

#define SPEECH_STATE1 0xf97a
#define SPEECH_STATE2 0xf97e
#define SPEECH_POS 0xf981
#define SPEECH_END 0xf983
#define INTERNAL_SOUND_BANK 0x1b

typedef struct {
	const byte *data;
	word start;
	word length;
	byte bank;
	byte internal_rom;
	const char *label;
} sound_test_t;

static const sound_test_t sound_tests[] = {
	{0, 0x5131, 11, INTERNAL_SOUND_BANK, 1, "ROM BING"},
	{0, 0x513b, 146, INTERNAL_SOUND_BANK, 1, "ROM JINGLE"},
	{0, 0x58a9, 149, INTERNAL_SOUND_BANK, 1, "ROM TON TIEF"},
	{0, 0x5941, 121, INTERNAL_SOUND_BANK, 1, "ROM TON MITTEL"},
	{0, 0x59ba, 169, INTERNAL_SOUND_BANK, 1, "ROM TON HOCH"},
	{german_ja_tms, 0, sizeof(german_ja_tms), 0x20, 0, "TMS DE JA"},
	{german_da_tms, 0, sizeof(german_da_tms), 0x20, 0, "TMS DE DA"},
	{german_nein_tms, 0, sizeof(german_nein_tms), 0x20, 0, "TMS DE NEIN"},
	{german_ich_tms, 0, sizeof(german_ich_tms), 0x20, 0, "TMS DE ICH"},
	{german_ach_tms, 0, sizeof(german_ach_tms), 0x20, 0, "TMS DE ACH"},
	{german_ueben_tms, 0, sizeof(german_ueben_tms), 0x20, 0, "TMS DE UEBEN"},
	{german_schoen_tms, 0, sizeof(german_schoen_tms), 0x20, 0, "TMS DE SCHOEN"},
	{german_zeit_tms, 0, sizeof(german_zeit_tms), 0x20, 0, "TMS DE ZEIT"},
	{german_pferd_tms, 0, sizeof(german_pferd_tms), 0x20, 0, "TMS DE PFERD"},
	{wizard_ja_tms, 0, sizeof(wizard_ja_tms), 0x20, 0, "WIZARD JA"},
	{wizard_da_tms, 0, sizeof(wizard_da_tms), 0x20, 0, "WIZARD DA"},
	{wizard_nein_tms, 0, sizeof(wizard_nein_tms), 0x20, 0, "WIZARD NEIN"},
	{wizard_ich_tms, 0, sizeof(wizard_ich_tms), 0x20, 0, "WIZARD ICH"},
	{wizard_ach_tms, 0, sizeof(wizard_ach_tms), 0x20, 0, "WIZARD ACH"},
	{wizard_ueben_tms, 0, sizeof(wizard_ueben_tms), 0x20, 0, "WIZARD UEBEN"},
	{wizard_schoen_tms, 0, sizeof(wizard_schoen_tms), 0x20, 0, "WIZARD SCHOEN"},
	{wizard_zeit_tms, 0, sizeof(wizard_zeit_tms), 0x20, 0, "WIZARD ZEIT"},
	{wizard_pferd_tms, 0, sizeof(wizard_pferd_tms), 0x20, 0, "WIZARD PFERD"},
	{wizard_strom_tms, 0, sizeof(wizard_strom_tms), 0x20, 0, "STROMNETZ"},
	{wizard_wasser_tms, 0, sizeof(wizard_wasser_tms), 0x20, 0, "WASSERVERSORGUNG"},
	{wizard_geburt_tms, 0, sizeof(wizard_geburt_tms), 0x20, 0, "GEBURTSTAG"}
};

static word read_word(word address) {
	return *(volatile word *)address;
}

static void write_word(word address, word value) {
	*(volatile word *)address = value;
}

static void delay(word count) {
	volatile word i;
	for (i = 0; i < count; i++) {
		__asm
			nop
			nop
			nop
			nop
		__endasm;
	}
}

static byte off_pressed(void) {
	byte pressed;
	keyboard_matrix_out(0x7f);
	pressed = (keyboard_matrix_in1() & 0x01) == 0;
	keyboard_matrix_out(0xff);
	return pressed;
}

static char hex_digit(byte value) {
	value &= 0x0f;
	return value < 10 ? '0' + value : 'A' + value - 10;
}

static void show_status(void) {
	byte status = speech_port_control;
	lcd_clear();
	printf("PORT 10 STATUS: ");
	putchar(hex_digit(status >> 4));
	putchar(hex_digit(status));
	printf("\nNur gelesen; kein Ton\n\nENTER = Menue");
	while (keyboard_inkey() == KEY_CHARCODE_NONE) {
		if (off_pressed()) poweroff();
	}
}

static byte wait_for_data_ready(void) {
	word timeout;
	for (timeout = 0; timeout < 0x0100; timeout++) {
		if ((speech_port_control & 0x02) == 0) return 1;
	}
	return 0;
}

static byte reset_speech_chip(void) {
	byte i;
	speech_port_control = 0x00;
	delay(10);
	speech_port_data = 0xff;
	delay(10);
	speech_port_control = 0x04;
	for (i = 0; i < 9; i++) {
		if (!wait_for_data_ready()) {
			speech_port_control = 0x00;
			return 0;
		}
		speech_port_data = 0xf0;
	}
	speech_port_control = 0x00;
	delay(0x0800);
	speech_port_control = 0x04;
	return 1;
}

static void stop_speech(void) {
	*(volatile byte *)SPEECH_STATE1 = 0;
	write_word(SPEECH_STATE2, 0x0000);
	speech_port_control = 0x00;
}

static void run_sound_test(byte index) {
	const sound_test_t *test = &sound_tests[index];
	byte saved_state1 = *(volatile byte *)SPEECH_STATE1;
	word saved_state2 = read_word(SPEECH_STATE2);
	word saved_pos = read_word(SPEECH_POS);
	word saved_end = read_word(SPEECH_END);
	byte saved_bank = internal_rom_bank;
	byte key;
	word start;

	lcd_clear();
	printf(test->label);
	putchar('\n');
	if (saved_state1 != 0) {
		printf("Speech-NMI belegt.\n");
		printf("ENTER = Menue");
		while (keyboard_inkey() == KEY_CHARCODE_NONE) {
			if (off_pressed()) poweroff();
		}
		return;
	}

	if (test->internal_rom) {
		internal_rom_bank = test->bank;
		start = test->start;
	} else {
		start = (word)test->data;
	}

	write_word(SPEECH_POS, start);
	write_word(SPEECH_END, start + test->length - 1);
	*(volatile byte *)SPEECH_STATE1 = 1;
	write_word(SPEECH_STATE2, 0xffff);
	if (!reset_speech_chip()) {
		stop_speech();
		printf("Port 10: kein Ready.\n");
		delay(0x4000);
	} else {
		printf("Laeuft. ENTER/ESC stoppt\n");
		while (1) {
			if (off_pressed()) {
				stop_speech();
				poweroff();
			}
			key = keyboard_inkey();
			if (key == KEY_ENTER || key == '\n' || key == KEY_ESCAPE) break;
		}
		stop_speech();
	}

	write_word(SPEECH_POS, saved_pos);
	write_word(SPEECH_END, saved_end);
	write_word(SPEECH_STATE2, saved_state2);
	*(volatile byte *)SPEECH_STATE1 = 0;
	if (test->internal_rom) internal_rom_bank = saved_bank;
	lcd_clear();
	printf("Test gestoppt.");
	delay(0x1000);
}

static void show_menu(void) {
	lcd_clear();
	printf("GL6000SL SOUND / SPEECH\n");
	printf("2 Bing  3 Jingle\n");
	printf("4 Tief  5 Mittel  6 Hoch\n");
	printf("G German word tests\n");
	printf("W Wizard word tests\n");
	printf("P Saetze\n");
	printf("S Status (nur lesen)\n");
	printf("OFF = Ausschalten");
}

static void show_german_menu(byte wizard) {
	lcd_clear();
	if (wizard) printf("PYTHON WIZARD WORDS\n");
	else printf("GERMAN TMS WORDS\n");
	printf("1 JA 2 DA 3 NEIN\n");
	printf("4 ICH 5 ACH 6 UEBEN\n");
	printf("7 SCHOEN 8 ZEIT\n");
	printf("9 PFERD\n");
	printf("ENTER/ESC = Menue");
}

static void run_german_menu(byte wizard) {
	byte key;
	show_german_menu(wizard);
	while (1) {
		if (off_pressed()) poweroff();
		key = keyboard_inkey();
		if (key >= '1' && key <= '9') {
			run_sound_test((wizard ? 14 : 5) + key - '1');
			show_german_menu(wizard);
		} else if (key == KEY_ENTER || key == '\n' || key == KEY_ESCAPE) {
			return;
		}
	}
}

static void show_sentence_menu(void) {
	lcd_clear();
	printf("PYTHON WIZARD SAETZE\n");
	printf("1 Stromnetz\n");
	printf("2 Wasserversorgung\n");
	printf("3 Geburtstag\n");
	printf("ENTER/ESC = Menue");
}

static void run_sentence_menu(void) {
	byte key;
	show_sentence_menu();
	while (1) {
		if (off_pressed()) poweroff();
		key = keyboard_inkey();
		if (key >= '1' && key <= '3') {
			run_sound_test(23 + key - '1');
			show_sentence_menu();
		} else if (key == KEY_ENTER || key == '\n' || key == KEY_ESCAPE) {
			return;
		}
	}
}

void main(void) {
	byte key;
	show_menu();
	while (1) {
		if (off_pressed()) poweroff();
		key = keyboard_inkey();
		if (key >= '2' && key <= '6') {
			run_sound_test(key - '2');
			show_menu();
		} else if (key == 's' || key == 'S') {
			show_status();
			show_menu();
		} else if (key == 'g' || key == 'G') {
			run_german_menu(0);
			show_menu();
		} else if (key == 'w' || key == 'W') {
			run_german_menu(1);
			show_menu();
		} else if (key == 'p' || key == 'P') {
			run_sentence_menu();
			show_menu();
		}
	}
}
