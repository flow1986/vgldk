/* Common area: startup, drawing primitives, keyboard, speech and main loop. */
#define LCD_FONT_4x6
#define VGLDK_NO_SOUND
#define VGLDK_KEYBOARD_MATRIX_ONLY
#define VGLDK_LCD_NO_TEXT_CONSOLE
#include <vgldk.h>
#include <string.h>
#include "ui.h"

#define STACK_SIZE 768
#define AI_INTERVAL 8           /* game steps between two AI decisions */
#define BLINK_LOOPS 250
/* Slower game steps without changing keyboard or cursor timing. */
static const u16 step_loops[3] = {1100, 600, 400};

#define SPEECH_STATE1 0xf97a
#define SPEECH_STATE2 0xf97e
#define SPEECH_POS 0xf981
#define SPEECH_END 0xf983
#define SPEECH_BUFFER 360
/* Sample table at a fixed address in page 0, written by build_play_image.py */
#define SAMPLE_TABLE 0x6400
#define SAMPLE_UGH 20

#ifdef RAM_DIAG
#define K_DIAG 39
void ram_diag_start(void);
void ram_diag_show(void);
u8 ram_diag_tick(void);
#endif

__sfr __at 0x10 speech_control;
__sfr __at 0x11 speech_data;
__sfr __at 0x52 bank_port;

byte stack_arena[STACK_SIZE];
u8 current_bank;
ui_t ui;

u8 speech_buffer[SPEECH_BUFFER];
u8 audio_active;
u16 audio_end;
static u16 saved_pos, saved_end, saved_state2;

u8 held_key, key_pending, key_released, menu_people_setting;
u16 repeat_count;
static u16 step_clock, blink_clock, combat_clock;
static u8 noise;

static const u8 pixel_masks[8] = {0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01};
/* Row start addresses; multiplying by 30 for every pixel is too slow. */
static u8 *rows[100];

/* Row start addresses; multiplying by 30 for every pixel is too slow. */
void pixel(u8 x, u8 y, u8 on) {
	u8 *p = rows[y] + (x >> 3);
	u8 mask = pixel_masks[x & 7];
	if (on) *p |= mask;
	else *p &= (u8)~mask;
}

static void horizontal(u8 x, u8 y, u8 width) {
	u8 *p = rows[y] + (x >> 3);
	u8 mask = pixel_masks[x & 7];
	while (width--) {
		*p |= mask;
		mask >>= 1;
		if (!mask) {
			p++;
			mask = 0x80;
			while (width >= 8) {
				*p++ = 0xff;
				width -= 8;
			}
		}
	}
}

static void vertical(u8 x, u8 y, u8 height) {
	u8 *p = rows[y] + (x >> 3);
	u8 mask = pixel_masks[x & 7];
	while (height--) {
		*p |= mask;
		p += LCD_SCANLINE_SIZE;
	}
}

void box(u8 x, u8 y, u8 width, u8 height) {
	horizontal(x, y, width);
	horizontal(x, y + height - 1, width);
	vertical(x, y, height);
	vertical(x + width - 1, y, height);
}

/* Replaces one 4x6 character cell at any pixel position. */
void glyph(u8 x, u8 y, char c) {
	const u8 *font = (const u8 *)console_font_4x6_font_bitmap + (u16)(u8)c * 6;
	u8 *p;
	u8 shift = x & 7, row, bits;
	u8 keep = (u8)~(0xf0 >> shift), keep_next = (u8)~(0xf0 << (8 - shift));
	if (x > LCD_W - 4 || y > 100 - 6) return;
	p = rows[y] + (x >> 3);
	for (row = 0; row < 6; row++) {
		bits = font[row] & 0xf0;
		p[0] = (p[0] & keep) | (u8)(bits >> shift);
		if (shift > 4)
			p[1] = (p[1] & keep_next) | (u8)(bits << (8 - shift));
		p += LCD_SCANLINE_SIZE;
	}
}

u8 read_key(void);

static u8 any_key(void) {
	u8 any;
	keyboard_matrix_out(0x00);
	any = keyboard_matrix_in1();
	any &= keyboard_matrix_in2();
	keyboard_matrix_out(0xff);
	return any != 0xff;
}

/* Redrawing takes long enough to miss a short key press, so look while drawing. */
static void poll_keys(void) {
	u8 key;
	if (!any_key()) key_released = 1;
	else if (key_released) {
		key = read_key();
		if (key) {
			key_pending = key;
			key_released = 0;
		}
	}
}

void text(u8 x, u8 y, const char *s) {
	poll_keys();
	while (*s && x < 236) {
		glyph(x, y, *s++);
		x += 4;
	}
}

void number2(u8 x, u8 y, u8 n) {
	if (n > 99) n = 99;
	glyph(x, y, '0' + n / 10);
	glyph(x + 4, y, '0' + n % 10);
}

void number3(u8 x, u8 y, u16 n) {
	if (n > 999) n = 999;
	glyph(x, y, '0' + n / 100);
	glyph(x + 4, y, '0' + n / 10 % 10);
	glyph(x + 8, y, '0' + n % 10);
}

void field_name(u8 x, u8 y, u8 field) {
	glyph(x, y, '1' + (field >> 2));
	glyph(x + 4, y, '-');
	glyph(x + 8, y, '1' + (field & 3));
}

void party_symbol(u8 x, u8 y, u8 party) {
	static const u8 symbols[PARTIES][5] = {
		{4, 14, 31, 14, 4}, {17, 10, 4, 10, 17},
		{31, 17, 17, 17, 31}, {4, 4, 10, 17, 31}
	};
	u8 row, col, mask;
	for (row = 0; row < 5; row++) {
		mask = 16;
		for (col = 0; col < 5; col++, mask >>= 1)
			if (symbols[party][row] & mask) pixel(x + col, y + row, 1);
	}
}

void cursor_toggle(void) {
	static const u8 shape[7] = {0x80, 0xc0, 0xe0, 0xf0, 0xe0, 0x90, 0x08};
	u8 x, y, mask;
	for (y = 0; y < 7; y++)
		for (x = 0, mask = 0x80; x < 5; x++, mask >>= 1)
			if (shape[y] & mask) {
				u8 *p = (u8 *)LCD_ADDR +
					(u16)(ui.cursor_y + y) * LCD_SCANLINE_SIZE +
					((ui.cursor_x + x) >> 3);
				*p ^= pixel_masks[(ui.cursor_x + x) & 7];
			}
}

/* Clears the back buffer. */
void clear_screen(void) __naked {
	__asm
		ld	hl, #0xd448
		ld	de, #0xd449
		ld	bc, #2999
		ld	(hl), #0
		ldir
		ret
	__endasm;
}

/* Copies whole rows from the back buffer to the LCD. */
void present(u8 y, u8 height) {
	u16 offset = (u16)y * LCD_SCANLINE_SIZE;
	memcpy((u8 *)LCD_ADDR + offset, (u8 *)BACKBUFFER + offset,
		(u16)height * LCD_SCANLINE_SIZE);
}

u8 item_count(void) {
	switch (ui.screen) {
	case SCREEN_BUILD: return BUILDINGS - 1;
	case SCREEN_RESEARCH:
	case SCREEN_FACTORY:
	case SCREEN_BLUEPRINTS: return DESIGNS;
	case SCREEN_RESOURCES: return RES_COUNT;
	case SCREEN_ARMY: return TROOP_TYPES;
	case SCREEN_DEFENSE: return 3;
	case SCREEN_REPAIR: return BUILDINGS;
	case SCREEN_ALLIANCE: return PARTIES - 1;
	}
	return 1;
}

static u8 pressed(u8 scan) {
	u8 value;
	keyboard_matrix_out((u8)~(1u << ((scan & 63) >> 3)));
	value = scan < 64 ? keyboard_matrix_in1() : keyboard_matrix_in2();
	keyboard_matrix_out(0xff);
	return !(value & (1u << (scan & 7)));
}

static u8 shifted(void) {
	return pressed(0x06) || pressed(0x27);
}

static u8 counting_screen(void) {
	return ui.screen == SCREEN_BUILD || ui.screen == SCREEN_RESEARCH ||
		ui.screen == SCREEN_ARMY || ui.screen == SCREEN_DEFENSE ||
		ui.screen == SCREEN_FACTORY;
}

u8 read_key(void) {
	/* Scanning every key in each loop is too slow. */
	if (!any_key()) return 0;
	if (pressed(0x38)) return K_OFF;
#ifdef RAM_DIAG
	if (pressed(0x32)) return K_DIAG;
#endif
	if (pressed(0x1f)) return K_UP;
	if (pressed(0x60)) return K_DOWN;
	if (pressed(0x58)) return K_LEFT;
	if (pressed(0x68)) return K_RIGHT;
	/* the space bar is Enter for the left thumb */
	if (pressed(0x3d) || pressed(0x40)) return K_ENTER;
	if (pressed(0x2a)) return K_ESCAPE;
	if (pressed(0x2e)) return K_BUILD;
	if (pressed(0x3c)) return K_RESEARCH;
	if (pressed(0x0b)) return K_RESOURCES;
	if (pressed(0x13)) return K_ARMY;
	/* Z and Y are swapped on some keyboards; accept both. */
	if (pressed(0x0e) || pressed(0x1b)) return K_MOVE;
	if (pressed(0x26)) return K_DEFENSE;
	if (pressed(0x03)) return K_REPAIR;
	if (pressed(0x05)) return K_SPEED;
	if (pressed(0x1e)) return K_CURSOR_SPEED;
	if (pressed(0x3e)) return K_FACTORY;
	if (pressed(0x25)) return K_BLUEPRINTS;
	if (pressed(0x3a)) return (counting_screen() ||
		menu_people_setting) && shifted() ? K_FAST_W : K_W;
	if (pressed(0x2c)) return (counting_screen() ||
		menu_people_setting) && shifted() ? K_FAST_S : K_S;
	if (pressed(0x24)) return ui.screen == SCREEN_RESOURCES && shifted() ? K_FAST_A : K_A;
	if (pressed(0x34)) return ui.screen == SCREEN_RESOURCES && shifted() ? K_FAST_D : K_D;
	if (pressed(0x1d)) return K_NEXT;
	if (pressed(0x15)) return K_PREV;
	if (pressed(0x0c)) return K_PLUS;
	if (pressed(0x17)) return K_MINUS;
	if (pressed(0x36)) return K_NAMES;
	if (pressed(0x3b)) return K_PLAN;
	if (pressed(0x0d)) return K_SLOT;
	if (pressed(0x23)) return K_RECALL_ALL;
	if (pressed(0x16)) return K_ALLIANCE;
	return 0;
}

static void delay(u16 count) {
	volatile u16 i;
	for (i = 0; i < count; i++) {
		__asm
			nop
			nop
			nop
			nop
		__endasm;
	}
}

static u8 reset_speech(void) {
	u8 i;
	u16 timeout;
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
	*(volatile u8 *)SPEECH_STATE1 = 0;
	*(volatile u16 *)SPEECH_STATE2 = 0;
	speech_control = 0;
	*(volatile u16 *)SPEECH_POS = saved_pos;
	*(volatile u16 *)SPEECH_END = saved_end;
	*(volatile u16 *)SPEECH_STATE2 = saved_state2;
	audio_active = 0;
}

/* Copies a sample from the table into RAM; 0 if the table is damaged. */
static u16 load_sample(u8 index) {
	const u8 *table = (const u8 *)SAMPLE_TABLE, *source;
	u16 length = 0, i;
	u8 checksum = 0;
	if (table[0] == 'L' && table[1] == 'P' && index < table[2]) {
		source = table + 3 + index * 5;
		length = source[2] | (u16)source[3] << 8;
		checksum = source[4];
		source = table + (source[0] | (u16)source[1] << 8);
		if (length > SPEECH_BUFFER) length = 0;
		for (i = 0; i < length; i++) {
			speech_buffer[i] = source[i];
			checksum ^= speech_buffer[i];
		}
	}
	return checksum ? 0 : length;
}

u8 audio_start(u8 index) {
	u16 length;
	if (audio_active || *(volatile u8 *)SPEECH_STATE1) return 0;
	length = load_sample(index);
	if (!length) return 0;
	audio_end = (u16)speech_buffer + length - 1;
	saved_pos = *(volatile u16 *)SPEECH_POS;
	saved_end = *(volatile u16 *)SPEECH_END;
	saved_state2 = *(volatile u16 *)SPEECH_STATE2;
	*(volatile u16 *)SPEECH_POS = (u16)speech_buffer;
	*(volatile u16 *)SPEECH_END = audio_end;
	*(volatile u8 *)SPEECH_STATE1 = 1;
	*(volatile u16 *)SPEECH_STATE2 = 0xffff;
	audio_active = 1;
	if (!reset_speech()) audio_stop();
	return 1;
}

void audio_poll(void) {
	volatile u8 *p = (volatile u8 *)SPEECH_POS;
	u8 hi, lo, again;
	if (!audio_active) return;
	do {
		hi = p[1];
		lo = p[0];
		again = p[1];
	} while (hi != again);
	if (((u16)hi << 8 | lo) > audio_end) audio_stop();
}

/* Most urgent message first; combat noises only when nothing is waiting. */
static void speak(void) {
	static const u8 priority[20] = {
		EV_VICTORY, EV_DEFEAT, EV_ROCKET, EV_BROKEN, EV_ASK, EV_NO, EV_YES, EV_LOST,
		EV_CONQUERED, EV_ATTACK, EV_TOWER, EV_TECH, EV_DESIGN, EV_BUILT,
		EV_DEPLETED, EV_NO_RESOURCES, EV_NO_PEOPLE, EV_BUILDING_REQUIRED,
		EV_NO_SPACE, EV_UNAVAILABLE
	};
	u8 i, event, sound;
	audio_poll();
	if (audio_active) return;
	if (g.events) {
		for (i = 0; i < 20; i++) {
			event = priority[i];
			if (!(g.events & (1UL << event))) continue;
			if (audio_start(event)) g.events &= ~(1UL << event);
			return;
		}
		g.events = 0;
	}
	if (g.result) return;
	sound = combat_on_field(ui.sector) ? 1 : 0;
	if (++combat_clock < 300u + noise * 4u) return;
	combat_clock = 0;
	if (!sound) sound = combat_sound(ui.sector);
	if (!sound) return;
	noise = noise * 13 + 7;
	audio_start(sound == 2 ? SAMPLE_UGH + 2 : SAMPLE_UGH + noise % 2);
}

static void timers(void) {
	u16 limit;
	if (ui.message_time && !--ui.message_time) redraw();
	if (++blink_clock >= BLINK_LOOPS) {
		blink_clock = 0;
		ui.blink ^= 1;
		redraw_map();
	}
	if (g.rocket_time && ui.speed != 1) {
		ui.speed = 1;
		redraw();
	}
	if (!ui.speed || g.result) return;
	limit = step_loops[ui.speed - 1];
	if (++step_clock < limit) return;
	step_clock = 0;
	game_step();
	/* one computer party at a time, each every AI_INTERVAL steps */
	limit = (u8)g.steps & (AI_INTERVAL - 1);
	if (!(limit & 1) && limit < 2 * (PARTIES - 1)) ai_step((u8)(limit >> 1) + 1);
	if (g.dirty) {
		g.dirty = 0;
		redraw();
	}
}

void power_off(void) {
	audio_stop();
	poweroff();
}

/* RAM bank 3 replaces C000..DFFF, which also holds the stack: nothing may be
 * pushed until the old bank is back. */
u8 doc_byte(u16 address) __naked {
	(void)address;          /* passed in HL */
	__asm
	in	a, (0x53)
	ld	e, a
	ld	a, #3
	out	(0x53), a
	ld	d, (hl)
	ld	a, e
	out	(0x53), a
	ld	a, d
	ret
	__endasm;
}

void doc_poke(u16 address, u16 value) __naked {
	(void)address;          /* passed in HL */
	(void)value;            /* passed in DE, only E is stored */
	__asm
	in	a, (0x53)
	ld	d, a
	ld	a, #3
	out	(0x53), a
	ld	(hl), e
	ld	a, d
	out	(0x53), a
	ret
	__endasm;
}

static void handle_key(u8 key) {
	u16 limit, interval;
	if (!key) {
		held_key = 0;
		repeat_count = 0;
	} else if (key != held_key) {
		held_key = key;
		repeat_count = 0;
		noise += (u8)step_clock;
		if (key == K_OFF) power_off();
#ifdef RAM_DIAG
		if (key == K_DIAG) {
			ram_diag_show();
			redraw();
			return;
		}
#endif
		ui_key(key);
	} else if (key <= K_RIGHT) {
		/* loops before the cursor repeats, then loops per 4 pixel step */
		limit = 150;
		interval = ui.cursor_speed == 1 ? 40 : ui.cursor_speed == 2 ? 20 : 10;
		if (++repeat_count >= limit) {
			repeat_count = limit - interval;
			ui_key(key);
		}
	} else if ((((key == K_W || key == K_S || key == K_FAST_W || key == K_FAST_S) &&
		      (counting_screen() || ui.screen == SCREEN_RESOURCES)) ||
		     ((key == K_A || key == K_D || key == K_FAST_A || key == K_FAST_D) &&
		      ui.screen == SCREEN_RESOURCES)) && ++repeat_count >= 200) {
		repeat_count = 140;
		ui_key(key);
	}
}

void main(void) {
	u8 y;
	for (y = 0; y < 100; y++) rows[y] = (u8 *)BACKBUFFER + (u16)y * LCD_SCANLINE_SIZE;
	bank_port = 0x20;
	current_bank = 0;
	audio_active = 0;
	held_key = key_pending = key_released = 0;
	repeat_count = step_clock = blink_clock = combat_clock = 0;
	noise = 1;
	setup.custom = 0;
	setup.campaign = 0;
	setup.level = LEVEL_EASY;
	ui.screen = SCREEN_OVERVIEW;
#ifdef RAM_DIAG
	ram_diag_start();
#endif
	menu_run();
	ui_init();
	redraw();
	g.dirty = 0;
	for (;;) {
		u8 key;
		if (key_pending) {
			key = key_pending;
			key_pending = 0;
			held_key = 0;
		} else key = read_key();
		key_released = !key;
		handle_key(key);
		speak();
		timers();
#ifdef RAM_DIAG
		if (ram_diag_tick()) {
			ram_diag_show();
			redraw();
		}
#endif
	}
}
