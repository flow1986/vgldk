/* Browser platform for the unmodified game rules and drawing code. */
#include <emscripten.h>
#include <string.h>
#include "../play/ui.h"

typedef unsigned char byte;
#include "../../../include/arch/gl6000sl/font-4x6.c"

#define WIDTH 240
#define HEIGHT 100
#define STRIDE 30
#define DOC_BASE 0xc000

ui_t ui;
u8 held_key, key_pending, key_released;
u16 repeat_count;
static u8 back[STRIDE * HEIGHT], lcd[STRIDE * HEIGHT], document[0x2000];
static double step_at, blink_at, repeat_at, combat_at;
static u8 noise = 1;
static u8 game_active;

extern u8 web_menu_touch(int x, int y);
extern u8 web_menu_button(u8 action);
extern u8 web_place_touch(int x, int y);
extern u8 web_place_button(u8 action);

EM_JS(void, js_draw, (const u8 *pixels), { Leader.draw(pixels); });
EM_JS(int, js_key, (), { return Leader.key(); });
EM_JS(int, js_shift, (), { return Leader.shift(); });
EM_JS(int, js_load_document, (u8 *data), { return Leader.loadDocument(data); });
EM_JS(int, js_save_document, (const u8 *data), { return Leader.saveDocument(data); });
EM_JS(int, js_audio_busy, (), { return Leader.audioBusy(); });
EM_JS(int, js_audio_start, (int index), { return Leader.play(index); });
EM_JS(void, js_power_off, (), { Leader.powerOff(); });

EMSCRIPTEN_KEEPALIVE void web_touch_action(int action, int x, int y) {
	if (action == 0) {
		if (web_menu_touch(x, y) || web_place_touch(x, y)) return;
		if (!game_active) return;
		ui.cursor_x = (u8)x;
		ui.cursor_y = (u8)y;
		ui_key(K_ENTER);
		return;
	}
	if (web_menu_button((u8)action) || web_place_button((u8)action)) return;
	if (!game_active) return;
	ui_key(action == 1 ? K_PLUS : action == 2 ? K_MINUS : K_ESCAPE);
}

u8 web_save_document(void) {
	return js_save_document(document);
}

u8 doc_byte(u16 address) {
	if (address < DOC_BASE || address >= 0xe000) return 0;
	return document[address - DOC_BASE];
}

void doc_poke(u16 address, u16 value) {
	if (address >= DOC_BASE && address < 0xe000)
		document[address - DOC_BASE] = value;
}

void pixel(u8 x, u8 y, u8 on) {
	u8 mask;
	if (x >= WIDTH || y >= HEIGHT) return;
	mask = 0x80 >> (x & 7);
	if (on) back[y * STRIDE + (x >> 3)] |= mask;
	else back[y * STRIDE + (x >> 3)] &= (u8)~mask;
}

void box(u8 x, u8 y, u8 width, u8 height) {
	u16 i;
	for (i = 0; i < width; i++) {
		pixel(x + i, y, 1);
		pixel(x + i, y + height - 1, 1);
	}
	for (i = 0; i < height; i++) {
		pixel(x, y + i, 1);
		pixel(x + width - 1, y + i, 1);
	}
}

void glyph(u8 x, u8 y, char c) {
	u8 row, col, bits;
	if (x > WIDTH - 4 || y > HEIGHT - 6 || (u8)c >= FONT_NUMCHARS) return;
	for (row = 0; row < 6; row++) {
		bits = console_font_4x6_font_bitmap[(u8)c][row];
		for (col = 0; col < 4; col++) pixel(x + col, y + row, bits & (0x80 >> col));
	}
}

void text(u8 x, u8 y, const char *s) {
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
	u8 row, col;
	for (row = 0; row < 5; row++)
		for (col = 0; col < 5; col++)
			if (symbols[party][row] & (16 >> col)) pixel(x + col, y + row, 1);
}

void cursor_toggle(void) {
	static const u8 shape[7] = {0x80, 0xc0, 0xe0, 0xf0, 0xe0, 0x90, 0x08};
	u8 x, y;
	for (y = 0; y < 7; y++)
		for (x = 0; x < 5; x++)
			if ((shape[y] & (0x80 >> x)) &&
			    ui.cursor_x + x < WIDTH && ui.cursor_y + y < HEIGHT)
				lcd[(ui.cursor_y + y) * STRIDE + ((ui.cursor_x + x) >> 3)] ^=
					0x80 >> ((ui.cursor_x + x) & 7);
	js_draw(lcd);
}

void clear_screen(void) {
	memset(back, 0, sizeof(back));
}

void present(u8 y, u8 height) {
	memcpy(lcd + y * STRIDE, back + y * STRIDE, height * STRIDE);
	js_draw(lcd);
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

u8 read_key(void) {
	u8 key = js_key();
	if (!js_shift()) return key;
	if (ui.screen == SCREEN_BUILD || ui.screen == SCREEN_RESEARCH ||
	    ui.screen == SCREEN_ARMY || ui.screen == SCREEN_DEFENSE ||
	    ui.screen == SCREEN_FACTORY) {
		if (key == K_W) return K_FAST_W;
		if (key == K_S) return K_FAST_S;
	} else if (ui.screen == SCREEN_RESOURCES) {
		if (key == K_A) return K_FAST_A;
		if (key == K_D) return K_FAST_D;
	}
	return key;
}

void audio_poll(void) {}

void power_off(void) {
	js_power_off();
}

static void speak(double now) {
	static const u8 priority[16] = {
		EV_VICTORY, EV_DEFEAT, EV_ROCKET, EV_BROKEN, EV_ASK, EV_NO, EV_YES, EV_LOST,
		EV_CONQUERED, EV_ATTACK, EV_TOWER, EV_TECH, EV_DESIGN, EV_BUILT,
		EV_DEPLETED, EV_NO_RESOURCES
	};
	u8 i, event;
	if (js_audio_busy()) return;
	if (g.events) {
		for (i = 0; i < 16; i++) {
			event = priority[i];
			if (!(g.events & (1u << event))) continue;
			if (js_audio_start(event)) g.events &= ~(1u << event);
			return;
		}
	}
	if (g.result || !combat_on_field(ui.sector) || now < combat_at) return;
	combat_at = now + 2500 + noise * 12;
	noise = noise * 13 + 7;
	js_audio_start(16 + noise % 3);
}

static void handle_key(u8 key, double now) {
	if (!key) {
		held_key = 0;
		return;
	}
	if (key != held_key) {
		held_key = key;
		repeat_at = now + 350;
		if (key == K_OFF) power_off();
		else ui_key(key);
	} else if (now >= repeat_at &&
	           (key <= K_RIGHT || key == K_W || key == K_S || key == K_A || key == K_D ||
	            (key >= K_FAST_W && key <= K_FAST_D))) {
		repeat_at = now + (key <= K_RIGHT ?
			(ui.cursor_speed == 1 ? 120 : ui.cursor_speed == 2 ? 60 : 30) : 100);
		ui_key(key);
	}
}

static void timers(double now) {
	static const u16 steps[3] = {1400, 900, 500};
	u8 turn;
	if (ui.message_time) {
		if (ui.message_time > 8) ui.message_time -= 8;
		else {
			ui.message_time = 0;
			redraw();
		}
	}
	if (now >= blink_at) {
		blink_at = now + 500;
		ui.blink ^= 1;
		redraw_map();
	}
	if (g.rocket_time && ui.speed != 1) {
		ui.speed = 1;
		redraw();
	}
	if (!ui.speed || g.result) {
		step_at = now;
		return;
	}
	if (now - step_at < steps[ui.speed - 1]) return;
	step_at = now;
	game_step();
	turn = (u8)g.steps & 7;
	if (!(turn & 1) && turn < 2 * (PARTIES - 1)) ai_step((turn >> 1) + 1);
	if (g.dirty) {
		g.dirty = 0;
		redraw();
	}
}

int main(void) {
#ifdef WEB_TEST
	extern void web_test_expose(void);
	web_test_expose();
#endif
	document[0] = 'W'; document[1] = 'A'; document[2] = 'N'; document[3] = 'G';
	document[4] = document[6] = 8;
	document[5] = document[7] = 0xc0;
	if (!js_load_document(document)) return 1;
	setup.level = LEVEL_EASY;
	g.rng = (u16)emscripten_get_now();
	menu_run();
	ui_init();
	game_active = 1;
	redraw();
	step_at = blink_at = combat_at = emscripten_get_now();
	for (;;) {
		double now = emscripten_get_now();
		handle_key(read_key(), now);
		speak(now);
		timers(now);
		emscripten_sleep(16);
	}
}
