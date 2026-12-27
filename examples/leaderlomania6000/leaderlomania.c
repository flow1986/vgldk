#define LCD_FONT_4x6
#define VGLDK_NO_SOUND
#include <vgldk.h>

typedef struct {
	const byte *data;
	word bits;
} unit_t;

#include "../../chat-sicherung/tts_units_custom_cut_20261227.h"

__sfr __at 0x10 speech_control;
__sfr __at 0x11 speech_data;

#define SPEECH_STATE1 0xf97a
#define SPEECH_STATE2 0xf97e
#define SPEECH_POS 0xf981
#define SPEECH_END 0xf983

#define K_UP 1
#define K_DOWN 2
#define K_LEFT 3
#define K_RIGHT 4
#define K_ENTER 5
#define K_ESCAPE 6
#define K_SPEED 7
#define K_PAUSE 8
#define K_SOUND1 9
#define K_SOUND2 10
#define K_BUILD 11
#define K_RESEARCH 12
#define K_ARMY 13
#define K_OFF 14
#define K_RESET 15

byte cursor_x, cursor_y, selected, speed, paused, menu;
byte audio_active, audio_error;
word audio_end, demo_tick;
static word saved_pos, saved_end, saved_state2;
byte audio_buffer[64];
word counter;
static byte previous_key;
static word repeat_count;

static const byte owners[16] = {
	1, 1, 0, 0, 1, 0, 2, 2,
	0, 3, 0, 2, 3, 3, 4, 4
};

static const byte symbols[4][5] = {
	{4, 14, 31, 14, 4},
	{17, 10, 4, 10, 17},
	{31, 17, 17, 17, 31},
	{4, 10, 17, 10, 4}
};

static const byte soldiers[8] = {
	0x18, 0x18, 0x3c, 0x7e, 0x18, 0x18, 0x24, 0x42
};

static const byte buildings[4][16] = {
	{0xf9, 0x9f, 0x81, 0x81, 0xff, 0xff, 0x81, 0x81,
	 0x99, 0x99, 0x81, 0x81, 0x87, 0xe1, 0x87, 0xe1},
	{0x18, 0x18, 0x3c, 0x3c, 0x7e, 0x7e, 0xff, 0xff,
	 0x81, 0x81, 0x99, 0x99, 0xa5, 0xa5, 0xff, 0xff},
	{0x11, 0x11, 0x33, 0x33, 0x77, 0x77, 0xff, 0xff,
	 0x89, 0x91, 0x89, 0x91, 0x89, 0x91, 0xff, 0xff},
	{0x18, 0x18, 0x3c, 0x3c, 0x7e, 0x7e, 0x81, 0x81,
	 0xa5, 0xa5, 0x99, 0x99, 0x81, 0x81, 0xff, 0xff}
};

static void pixel(byte x, byte y, byte on) {
	byte *p = (byte *)LCD_ADDR + (word)y * LCD_SCANLINE_SIZE + (x >> 3);
	byte mask = (byte)(0x80u >> (x & 7));
	if (on) *p |= mask;
	else *p &= (byte)~mask;
}

static void text(byte x, byte y, const char *s) {
	while (*s && x < 236) {
		lcd_draw_glypth_at(x, y, *s++);
		x += 4;
	}
}

static void number2(byte x, byte y, byte n) {
	lcd_draw_glypth_at(x, y, '0' + n / 10);
	lcd_draw_glypth_at(x + 4, y, '0' + n % 10);
}

static void number4(byte x, byte y, word n) {
	lcd_draw_glypth_at(x, y, '0' + n / 1000);
	lcd_draw_glypth_at(x + 4, y, '0' + (n / 100) % 10);
	lcd_draw_glypth_at(x + 8, y, '0' + (n / 10) % 10);
	lcd_draw_glypth_at(x + 12, y, '0' + n % 10);
}

static void square(byte x, byte y, byte width, byte height, byte on) {
	byte i, j;
	for (j = 0; j < height; j++)
		for (i = 0; i < width; i++) pixel(x + i, y + j, on);
}

static void symbol(byte x, byte y, byte owner) {
	byte i, j, mask;
	if (!owner || owner > 4) return;
	for (j = 0; j < 5; j++) {
		mask = 16;
		for (i = 0; i < 5; i++, mask >>= 1)
			if (symbols[owner - 1][j] & mask) pixel(x + i, y + j, 1);
	}
}

static void building(byte x, byte y, byte index) {
	byte j;
	byte *p = (byte *)LCD_ADDR + (word)y * LCD_SCANLINE_SIZE + (x >> 3);
	for (j = 0; j < 8; j++) {
		p[0] = buildings[index][j * 2];
		p[1] = buildings[index][j * 2 + 1];
		p += LCD_SCANLINE_SIZE;
	}
	for (j = 0; j < 8; j++) {
		p[0] = buildings[index][14 - j * 2];
		p[1] = buildings[index][15 - j * 2];
		p += LCD_SCANLINE_SIZE;
	}
}

static void soldier(byte x, byte y, byte owner, byte count) {
	byte i, j, mask;
	for (j = 0; j < 8; j++) {
		mask = 0x80;
		for (i = 0; i < 8; i++, mask >>= 1)
			if (soldiers[j] & mask) pixel(x + i, y + j, 1);
	}
	symbol(x + 3, y - 6, owner);
	number2(x, y + 9, count);
}

static void cursor_toggle(void) {
	static const byte shape[7] = {0x80, 0xc0, 0xe0, 0xf0, 0xe0, 0x90, 0x08};
	byte x, y, mask;
	for (y = 0; y < 7; y++) {
		mask = 0x80;
		for (x = 0; x < 5; x++, mask >>= 1)
			if (shape[y] & mask) {
				byte *p = (byte *)LCD_ADDR + (word)(cursor_y + y) * LCD_SCANLINE_SIZE + ((cursor_x + x) >> 3);
				*p ^= (byte)(0x80u >> ((cursor_x + x) & 7));
			}
	}
}

static void status(void) {
	square(0, 90, 240, 8, 0);
	text(0, 90, "S:");
	lcd_draw_glypth_at(8, 90, '0' + speed);
	text(16, 90, paused ? "PAUSE" : "LAEUFT");
	text(48, 90, "T:");
	number4(56, 90, demo_tick);
	if (audio_error == 1) text(76, 90, "SPRACHE BELEGT");
	else if (audio_error == 2) text(76, 90, "SPRACHE FEHLER");
	else if (audio_active) text(76, 90, "SPRACHE LAEUFT");
	else text(76, 90, "1/2 SPRACHE");
}

static void render_map(void) {
	byte i, x, y, j;
	text(4, 2, "KARTE");
	for (i = 0; i < 16; i++) {
		x = 4 + (i & 3) * 8;
		y = 12 + (i >> 2) * 8;
		for (j = 0; j < 8; j++) {
			pixel(x + j, y, 1);
			pixel(x, y + j, 1);
		}
		symbol(x + 2, y + 2, owners[i]);
	}
	text(4, 48, "FELD");
	number2(24, 48, selected + 1);
}

static void render_scene(void) {
	byte i;
	text(40, 2, "EIGENE");
	text(136, 2, "GEGNER");
	for (i = 0; i < 12; i++) {
		byte x = (i & 3) * 12;
		byte y = 18 + (i >> 2) * 22;
		soldier(40 + x, y, 1, i + 1);
		soldier(136 + x, y, (i % 3) + 2, i + 2);
	}
	for (i = 0; i < 4; i++)
		building(96 + (i & 1) * 16, 28 + (i >> 1) * 16, i);
	text(96, 68, "T M");
	text(96, 74, "F L");
}

static void render_menu(void) {
	text(192, 2, "TESTCART");
	text(192, 16, "BAU");
	text(192, 28, "FORSCH");
	text(192, 40, "ARMEE");
	text(192, 52, "S TEMPO");
	text(192, 64, "LEER PAUSE");
	text(192, 76, "ESC STOP");
}

static void render_overlay(void) {
	square(80, 16, 104, 60, 0);
	text(84, 18, menu == 1 ? "BAU" : menu == 2 ? "FORSCHUNG" : "ARMEE");
	text(84, 30, "NUR ANSICHTSTEST");
	text(84, 42, "KEINE SPIELREGELN");
	text(84, 54, "ESC SCHLIESST");
}

void redraw(void) {
	lcd_clear();
	render_map();
	render_scene();
	render_menu();
	if (menu) render_overlay();
	status();
	cursor_toggle();
}

static void short_delay(word count) {
	while (count--) {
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
	short_delay(10);
	speech_data = 0xff;
	short_delay(10);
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
	short_delay(0x0800);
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

void audio_start(byte which) {
	const unit_t *unit;
	word size, i, bitpos;
	audio_error = 0;
	if (audio_active || *(volatile byte *)SPEECH_STATE1) {
		audio_error = 1;
		return;
	}
	if (which == 1) {
		unit = &units[U_A];
	} else if (which == 2) {
		unit = &units[U_F];
	} else {
		audio_error = 2;
		return;
	}
	for (i = 0; i < sizeof(audio_buffer); i++) audio_buffer[i] = 0;
	bitpos = 16;
	for (i = 0; i < unit->bits; i++, bitpos++)
		if (unit->data[i >> 3] & (1u << (i & 7)))
			audio_buffer[bitpos >> 3] |= (byte)(1u << (bitpos & 7));
	bitpos += 32 * 4;
	for (i = 0; i < 4; i++, bitpos++)
		audio_buffer[bitpos >> 3] |= (byte)(1u << (bitpos & 7));
	size = (bitpos + 7) >> 3;
	saved_pos = *(volatile word *)SPEECH_POS;
	saved_end = *(volatile word *)SPEECH_END;
	saved_state2 = *(volatile word *)SPEECH_STATE2;
	audio_end = (word)audio_buffer + size - 1;
	*(volatile word *)SPEECH_POS = (word)audio_buffer;
	*(volatile word *)SPEECH_END = audio_end;
	*(volatile byte *)SPEECH_STATE1 = 1;
	*(volatile word *)SPEECH_STATE2 = 0xffff;
	audio_active = 1;
	if (!reset_speech()) {
		audio_stop();
		audio_error = 2;
	}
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

void audio_poll(void) {
	if (audio_active && speech_position() > audio_end) audio_stop();
}

void init_state(void) {
	cursor_x = 8;
	cursor_y = 16;
	selected = 0;
	speed = 1;
	paused = 0;
	menu = 0;
	audio_active = 0;
	audio_error = 0;
	demo_tick = 0;
	counter = 0;
	previous_key = 0;
	repeat_count = 0;
}

void process_key(byte key) {
	if (key == K_OFF) {
		audio_stop();
		poweroff();
		return;
	}
	if (key >= K_UP && key <= K_RIGHT) {
		cursor_toggle();
		if (key == K_UP && cursor_y >= 4) cursor_y -= 4;
		if (key == K_DOWN && cursor_y < 88) cursor_y += 4;
		if (key == K_LEFT && cursor_x >= 4) cursor_x -= 4;
		if (key == K_RIGHT && cursor_x < 232) cursor_x += 4;
		cursor_toggle();
		return;
	}
	if (key == K_ENTER && !menu) {
		if (cursor_x >= 4 && cursor_x < 36 && cursor_y >= 12 && cursor_y < 44)
			selected = ((cursor_y - 12) / 8) * 4 + (cursor_x - 4) / 8;
		else if (cursor_x >= 192 && cursor_y >= 16 && cursor_y < 48)
			menu = (cursor_y - 16) / 12 + 1;
	} else if (key == K_ESCAPE) {
		if (audio_active) audio_stop();
		else menu = 0;
	} else if (key == K_SPEED) speed = speed == 3 ? 1 : speed + 1;
	else if (key == K_PAUSE) paused = !paused;
	else if (key == K_SOUND1 || key == K_SOUND2) audio_start(key == K_SOUND1 ? 1 : 2);
	else if (key == K_BUILD) menu = 1;
	else if (key == K_RESEARCH) menu = 2;
	else if (key == K_ARMY) menu = 3;
	else if (key == K_RESET) {
		demo_tick = 0;
		counter = 0;
	}
	redraw();
}

void update_demo(void) {
	byte before = audio_active;
	audio_poll();
	if (!paused && ++counter >= (speed == 1 ? 6000 : speed == 2 ? 3000 : 1500)) {
		counter = 0;
		demo_tick = demo_tick == 9999 ? 0 : demo_tick + 1;
		cursor_toggle();
		status();
		cursor_toggle();
	} else if (before != audio_active) {
		cursor_toggle();
		status();
		cursor_toggle();
	}
}

static byte pressed(byte scan) {
	byte value;
	keyboard_matrix_out((byte)~(1u << ((scan & 63) >> 3)));
	value = scan < 64 ? keyboard_matrix_in1() : keyboard_matrix_in2();
	keyboard_matrix_out(0xff);
	return !(value & (1u << (scan & 7)));
}

static byte read_key(void) {
	if (pressed(0x38)) return K_OFF;
	if (pressed(0x1f)) return K_UP;
	if (pressed(0x60)) return K_DOWN;
	if (pressed(0x58)) return K_LEFT;
	if (pressed(0x68)) return K_RIGHT;
	if (pressed(0x3d)) return K_ENTER;
	if (pressed(0x2a)) return K_ESCAPE;
	if (pressed(0x2c)) return K_SPEED;
	if (pressed(0x40)) return K_PAUSE;
	if (pressed(0x01)) return K_SOUND1;
	if (pressed(0x09)) return K_SOUND2;
	if (pressed(0x2e)) return K_BUILD;
	if (pressed(0x3c)) return K_RESEARCH;
	if (pressed(0x24)) return K_ARMY;
	if (pressed(0x0b)) return K_RESET;
	return 0;
}

void main(void) {
	byte key;
	init_state();
	redraw();
	while (1) {
		key = read_key();
		if (!key) {
			previous_key = 0;
			repeat_count = 0;
		} else if (key != previous_key) {
			previous_key = key;
			repeat_count = 0;
			process_key(key);
		} else if (key <= K_RIGHT && ++repeat_count == 1000) {
			repeat_count = 700;
			process_key(key);
		}
		update_demo();
	}
}
