#define LCD_FONT_6x8
#define FONT_FULL_ASCII
#define VGLDK_NO_SOUND
#include <vgldk.h>
#include <stdiomin.h>
#include "voice_sample.h"

__sfr __at 0x10 speech_port_control;
__sfr __at 0x11 speech_port_data;

#define SPEECH_STATE1 0xf97a
#define SPEECH_STATE2 0xf97e
#define SPEECH_POS 0xf981
#define SPEECH_END 0xf983

typedef struct {
	const byte *data;
	word length;
} voice_test_t;

static const voice_test_t samples[] = {
	{voice_gesamt, sizeof(voice_gesamt)},
	{voice_hallo_welt, sizeof(voice_hallo_welt)},
	{voice_ja_nein, sizeof(voice_ja_nein)},
	{voice_zehn_woerter, sizeof(voice_zehn_woerter)},
	{voice_stromnetz, sizeof(voice_stromnetz)},
	{voice_wasser, sizeof(voice_wasser)},
	{voice_geburtstag, sizeof(voice_geburtstag)}
};

static byte off_pressed(void) {
	byte pressed;
	keyboard_matrix_out(0x7f);
	pressed = (keyboard_matrix_in1() & 1) == 0;
	keyboard_matrix_out(0xff);
	return pressed;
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

static byte reset_speech_chip(void) {
	byte i;
	word timeout;
	speech_port_control = 0;
	delay(10);
	speech_port_data = 0xff;
	delay(10);
	speech_port_control = 4;
	for (i = 0; i < 9; i++) {
		for (timeout = 0; timeout < 0x100; timeout++) {
			if ((speech_port_control & 2) == 0) break;
		}
		if (timeout == 0x100) {
			speech_port_control = 0;
			return 0;
		}
		speech_port_data = 0xf0;
	}
	speech_port_control = 0;
	delay(0x0800);
	speech_port_control = 4;
	return 1;
}

static void stop_speech(void) {
	*(volatile byte *)SPEECH_STATE1 = 0;
	*(volatile word *)SPEECH_STATE2 = 0;
	speech_port_control = 0;
}

static word speech_position(void) {
	volatile byte *p = (volatile byte *)SPEECH_POS;
	byte hi, lo, again;
	do {
		hi = p[1];
		lo = p[0];
		again = p[1];
	} while (hi != again);
	return ((word)hi << 8) | lo;
}

static void speak(byte index) {
	word saved_state2, saved_pos, saved_end;
	word start = (word)samples[index].data;
	word end = start + samples[index].length - 1;
	byte key;
	if (*(volatile byte *)SPEECH_STATE1) {
		lcd_clear();
		printf("Speech-NMI belegt.\n");
		printf("ENTER/ESC = Menue");
		while (1) {
			if (off_pressed()) poweroff();
			key = keyboard_inkey();
			if (key == KEY_ESCAPE || key == KEY_ENTER || key == '\n') break;
		}
		return;
	}
	saved_state2 = *(volatile word *)SPEECH_STATE2;
	saved_pos = *(volatile word *)SPEECH_POS;
	saved_end = *(volatile word *)SPEECH_END;
	*(volatile word *)SPEECH_POS = start;
	*(volatile word *)SPEECH_END = end;
	*(volatile byte *)SPEECH_STATE1 = 1;
	*(volatile word *)SPEECH_STATE2 = 0xffff;
	lcd_clear();
	printf("SPRACHAUFNAHME LAEUFT\n");
	printf("ESC/ENTER stoppt  OFF=Aus");
	if (!reset_speech_chip()) {
		printf("\nPort 10: kein Ready.");
		delay(0x4000);
	} else {
		while (1) {
			if (off_pressed()) {
				stop_speech();
				poweroff();
			}
			key = keyboard_inkey();
			if (key == KEY_ESCAPE || key == KEY_ENTER || key == '\n') break;
			if (speech_position() > end) break;
		}
	}
	stop_speech();
	*(volatile word *)SPEECH_POS = saved_pos;
	*(volatile word *)SPEECH_END = saved_end;
	*(volatile word *)SPEECH_STATE2 = saved_state2;
	*(volatile byte *)SPEECH_STATE1 = 0;
}

static void show_menu(void) {
	lcd_clear();
	printf("EIGENE STIMME TEST\n");
	printf("1 = Ganze Aufnahme\n");
	printf("2 = Einzelne Aufnahmen\n");
	printf("ESC/ENTER = Stopp\n");
	printf("OFF = Ausschalten");
}

static void show_parts(void) {
	lcd_clear();
	printf("EINZELNE AUFNAHMEN\n");
	printf("1 Hallo Welt  2 Ja Nein\n");
	printf("3 Zehn Woerter 4 Strom\n");
	printf("5 Wasser  6 Geburtstag\n");
	printf("ESC/ENTER = Menue");
}

static void parts_menu(void) {
	byte key;
	show_parts();
	while (1) {
		if (off_pressed()) poweroff();
		key = keyboard_inkey();
		if (key >= '1' && key <= '6') {
			speak(key - '0');
			show_parts();
		} else if (key == KEY_ESCAPE || key == KEY_ENTER || key == '\n') {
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
		if (key == '1') {
			speak(0);
			show_menu();
		} else if (key == '2') {
			parts_menu();
			show_menu();
		}
	}
}
