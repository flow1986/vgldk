#define LCD_FONT_4x6
#define VGLDK_NO_SOUND
#define KEY_LEFT 136
#include <vgldk.h>
#include <stdiomin.h>

__sfr __at 0x10 speech_control;
__sfr __at 0x11 speech_data;

#define SPEECH_STATE1 0xf97a
#define SPEECH_STATE2 0xf97e
#define SPEECH_POS 0xf981
#define SPEECH_END 0xf983
#define SAMPLE_COUNT 14
#define STUB_SIZE 64

extern const byte bank_stub_start[], bank_stub_end[];
byte bank_number;
word bank_address;
byte bank_buffer[512];
byte bank_stub[STUB_SIZE];
byte selected, audio_active, audio_error;
word audio_end;
static word saved_pos, saved_end, saved_state2;

static const char * const names[SAMPLE_COUNT] = {
	"ENTWURF FERTIG", "UNTER BESCHUSS", "SEKTOR EROBERT",
	"SEKTOR VERLOREN", "ZU WENIG ROHSTOFFE", "ATOMRAKETE GESTARTET",
	"TURM KRITISCH", "NEUE TECHNOLOGIESTUFE", "GEWONNEN",
	"NEIN", "AKZEPTIERT", "UGH", "AH", "KLONK"
};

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

static byte reset_speech(void) {
	byte i;
	word timeout;
	speech_control = 0;
	delay(10);
	speech_data = 0xff;
	delay(10);
	speech_control = 4;
	for (i = 0; i < 9; i++) {
		for (timeout = 0; timeout < 0x100; timeout++)
			if (!(speech_control & 2)) break;
		if (timeout == 0x100) {
			speech_control = 0;
			return 0;
		}
		speech_data = 0xf0;
	}
	speech_control = 0;
	delay(0x0800);
	speech_control = 4;
	return 1;
}

void audio_stop(void) {
	if (!audio_active) return;
	*(volatile byte *)SPEECH_STATE1 = 0;
	*(volatile word *)SPEECH_STATE2 = 0;
	speech_control = 0;
	*(volatile word *)SPEECH_POS = saved_pos;
	*(volatile word *)SPEECH_END = saved_end;
	*(volatile word *)SPEECH_STATE2 = saved_state2;
	audio_active = 0;
}

byte load_sample(byte index) {
	word size, i;
	byte checksum = 0;
	if (index >= SAMPLE_COUNT || audio_active || *(volatile byte *)SPEECH_STATE1)
		return 0;
	bank_number = 0x21 + index / 5;
	bank_address = 0x8000 + (word)(index % 5) * 512;
	((void (*)(void))bank_stub)();
	size = (word)bank_buffer[4] | (word)bank_buffer[5] << 8;
	if (bank_buffer[0] != 'L' || bank_buffer[1] != 'P' ||
	    bank_buffer[2] != bank_number || bank_buffer[3] != index ||
	    size < 19 || size > 505) return 0;
	for (i = 0; i < size; i++) checksum ^= bank_buffer[7 + i];
	if (checksum != bank_buffer[6]) return 0;
	audio_end = (word)(bank_buffer + 7) + size - 1;
	return 1;
}

void audio_start(byte index) {
	audio_error = 0;
	if (audio_active || *(volatile byte *)SPEECH_STATE1) {
		audio_error = 1;
		return;
	}
	if (!load_sample(index)) {
		audio_error = 2;
		return;
	}
	saved_pos = *(volatile word *)SPEECH_POS;
	saved_end = *(volatile word *)SPEECH_END;
	saved_state2 = *(volatile word *)SPEECH_STATE2;
	*(volatile word *)SPEECH_POS = (word)(bank_buffer + 7);
	*(volatile word *)SPEECH_END = audio_end;
	*(volatile byte *)SPEECH_STATE1 = 1;
	*(volatile word *)SPEECH_STATE2 = 0xffff;
	audio_active = 1;
	if (!reset_speech()) {
		audio_stop();
		audio_error = 3;
	}
}

void audio_poll(void) {
	volatile byte *p = (volatile byte *)SPEECH_POS;
	byte hi, lo, again;
	if (!audio_active) return;
	do {
		hi = p[1];
		lo = p[0];
		again = p[1];
	} while (hi != again);
	if (((word)hi << 8 | lo) > audio_end) audio_stop();
}

static void show(void) {
	lcd_clear();
	printf("LEADER SPRACHTEST / BANK 21-23\n\n");
	printf_d(selected + 1);
	printf("/014  BANK 2");
	putchar('1' + selected / 5);
	putchar('\n');
	printf(names[selected]);
	printf("\n\n");
	printf("LINKS/RECHTS: AUSWAHL\nENTER: START  ESC: STOP\nOFF: AUSSCHALTEN\n\n");
	if (audio_error == 1) printf("SPRACHE BELEGT");
	else if (audio_error == 2) printf("BANK-/DATENFEHLER");
	else if (audio_error == 3) printf("SPRACHCHIP NICHT BEREIT");
	else if (audio_active) printf("SPRACHE LAEUFT");
}

void main(void) {
	word length = bank_stub_end - bank_stub_start;
	byte i, key, previous, was_active;
	selected = 0;
	audio_active = 0;
	audio_error = 0;
	previous = 0;
	if (!length || length > STUB_SIZE) {
		lcd_clear();
		printf("RAM-ROUTINE FEHLER");
		for (;;) {
			keyboard_matrix_out(0x7f);
			i = keyboard_matrix_in1();
			keyboard_matrix_out(0xff);
			if (!(i & 1)) poweroff();
		}
	}
	for (i = 0; i < length; i++) bank_stub[i] = bank_stub_start[i];
	show();
	for (;;) {
		keyboard_matrix_out(0x7f);
		i = keyboard_matrix_in1();
		keyboard_matrix_out(0xff);
		if (!(i & 1)) { audio_stop(); poweroff(); }
		was_active = audio_active;
		audio_poll();
		if (was_active != audio_active) show();
		key = keyboard_inkey();
		if (key != previous) {
			previous = key;
			if (key == KEY_ESCAPE) { audio_stop(); show(); }
			else if (key == KEY_ENTER || key == '\n') { audio_start(selected); show(); }
			else if (key == KEY_LEFT || key == KEY_RIGHT) {
				if (key == KEY_LEFT) selected = selected ? selected - 1 : SAMPLE_COUNT - 1;
				else selected = selected + 1 == SAMPLE_COUNT ? 0 : selected + 1;
				show();
			}
		}
	}
}
