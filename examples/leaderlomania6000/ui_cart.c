#define LCD_FONT_4x6
#define VGLDK_NO_SOUND
#define VGLDK_KEYBOARD_MATRIX_ONLY
#define VGLDK_LCD_NO_TEXT_CONSOLE
#include <vgldk.h>
#include "ui_model.h"

#define K_UP 1
#define K_DOWN 2
#define K_LEFT 3
#define K_RIGHT 4
#define K_ENTER 5
#define K_ESCAPE 6
#define K_BUILD 7
#define K_RESEARCH 8
#define K_RESOURCES 9
#define K_ARMY 10
#define K_MOVE 11
#define K_NEXT 12
#define K_PLUS 13
#define K_MINUS 14
#define K_PRODUCE 15
#define K_RESET 16
#define K_DIAG 17
#define K_OFF 18
#define K_PREV 19
#define K_PLAN 20

#define STACK_SIZE 768
byte stack_arena[STACK_SIZE];
byte cursor_x, cursor_y;
static byte previous_key;
static word repeat_count;

static const byte land[16] = {
	1, 1, 1, 1, 1, 0, 1, 0, 0, 1, 1, 1, 0, 0, 1, 1
};
static const char * const building_names[4] = { "BURG", "MINE", "FABRIK", "LABOR" };
static const char * const resource_names[3] = { "HOLZ", "STEIN", "ERZ" };
static const char * const weapon_names[UI_TYPES] = {
	"KEULE", "SPEER", "BOGEN", "AXT", "LANZE",
	"REITER", "MUSKETE", "PANZER", "FLUGZEUG"
};
static const byte weapon_sprites[UI_TYPES][8] = {
	{0x3c, 0x7e, 0x7e, 0x3c, 0x18, 0x18, 0x18, 0x00},
	{0x04, 0x02, 0xfe, 0x02, 0x04, 0x00, 0x00, 0x00},
	{0x58, 0x64, 0x42, 0x42, 0x42, 0x64, 0x58, 0x00},
	{0x10, 0x70, 0xf8, 0x70, 0x10, 0x10, 0x10, 0x00},
	{0x10, 0x1c, 0x1e, 0x10, 0x10, 0x10, 0x10, 0x00},
	{0x60, 0x70, 0x30, 0x7c, 0xfe, 0x54, 0x44, 0x00},
	{0x00, 0x06, 0xfe, 0x3c, 0x18, 0x10, 0x00, 0x00},
	{0x38, 0x3e, 0x7e, 0xfe, 0xaa, 0x7c, 0x00, 0x00},
	{0x10, 0x10, 0xba, 0xfe, 0x38, 0x10, 0x28, 0x00}
};
static const char * const message_names[8] = {
	"UI-ENTWURF", "KEINE FREIEN", "VORRAT LEER",
	"KEINE TRUPPEN", "GRENZE 99", "NUR BEISPIEL",
	"NUR BURG 1-1", "NACHBAR WAEHLEN"
};

static void pixel(byte x, byte y, byte on) {
	byte *p = (byte *)LCD_ADDR + (word)y * LCD_SCANLINE_SIZE + (x >> 3);
	byte mask = (byte)(0x80u >> (x & 7));
	if (on) *p |= mask;
	else *p &= (byte)~mask;
}

static void box(byte x, byte y, byte width, byte height) {
	byte i;
	for (i = 0; i < width; i++) {
		pixel(x + i, y, 1);
		pixel(x + i, y + height - 1, 1);
	}
	for (i = 0; i < height; i++) {
		pixel(x, y + i, 1);
		pixel(x + width - 1, y + i, 1);
	}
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

static void number3(byte x, byte y, word n) {
	lcd_draw_glypth_at(x, y, '0' + n / 100);
	lcd_draw_glypth_at(x + 4, y, '0' + n / 10 % 10);
	lcd_draw_glypth_at(x + 8, y, '0' + n % 10);
}

static void weapon_sprite(byte x, byte y, byte item) {
	byte i, bit, mask;
	for (i = 0; i < 8; i++) {
		mask = 0x80;
		for (bit = 0; bit < 8; bit++, mask >>= 1)
			if (weapon_sprites[item][i] & mask) pixel(x + bit, y + i, 1);
	}
}

static void party_symbol(byte x, byte y, byte party) {
	static const byte symbols[2][5] = {
		{4, 14, 31, 14, 4}, {17, 10, 4, 10, 17}
	};
	byte row, col, mask;
	for (row = 0; row < 5; row++) {
		mask = 16;
		for (col = 0; col < 5; col++, mask >>= 1)
			if (symbols[party][row] & mask) pixel(x + col, y + row, 1);
	}
}

static void cursor_toggle(void) {
	static const byte shape[7] = {0x80, 0xc0, 0xe0, 0xf0, 0xe0, 0x90, 0x08};
	byte x, y;
	for (y = 0; y < 7; y++)
		for (x = 0; x < 5; x++)
			if (shape[y] & (0x80u >> x)) {
				byte *p = (byte *)LCD_ADDR + (word)(cursor_y + y) * LCD_SCANLINE_SIZE +
					((cursor_x + x) >> 3);
				*p ^= (byte)(0x80u >> ((cursor_x + x) & 7));
			}
}

static void map(void) {
	byte i, x, y, j;
	text(4, 2, "FELD");
	lcd_draw_glypth_at(24, 2, '1' + ui.sector / 4);
	lcd_draw_glypth_at(28, 2, '-');
	lcd_draw_glypth_at(32, 2, '1' + ui.sector % 4);
	for (i = 0; i < 16; i++) {
		x = 4 + (i & 3) * 9;
		y = 12 + (i >> 2) * 9;
		box(x, y, 10, 10);
		if (!land[i]) {
			for (j = 2; j < 8; j += 2) pixel(x + j, y + 4, 1);
		} else if (i == 0 || i == 15) {
			for (j = 2; j < 8; j++) pixel(x + j, y + 4, 1);
		}
		if (i == (ui.screen == UI_MOVE ? ui.target : ui.sector))
			for (j = 1; j < 9; j++) pixel(x + j, y + 7, 1);
	}
	text(4, 54, "FREI:");
	number2(24, 54, ui.free_people);
	text(4, 64, "BAU:");
	number2(20, 64, ui.builders);
	text(4, 74, "FOR:");
	number2(20, 74, ui.researchers);
	text(4, 84, "ROH:");
	number3(20, 84, (word)ui.gatherers[0] + ui.gatherers[1] + ui.gatherers[2]);
}

static void menu(void) {
	byte i;
	static const char * const labels[5] = {
		"(B) BAU", "(F) FORSCH", "(M) ROH", "(A) TRUPP", "(G) ZIEHEN"
	};
	for (i = 0; i < 5; i++) {
		box(188, 12 + i * 12, 51, 10);
		text(192, 14 + i * 12, labels[i]);
	}
}

static void overview(void) {
	byte side, unit, count, x, y, dot;
	text(44, 2, "DU");
	text(136, 2, "GEGNER");
	for (side = 0; side < 2; side++) {
		x = side ? 136 : 44;
		for (unit = 0; unit < UI_TYPES; unit++) {
			y = 12 + unit * 9;
			count = side ? (ui.sector == 15 ? unit + 1 : 0) : ui.troops[ui.sector][unit];
			if (count) {
				lcd_draw_glypth_at(x, y + 1, weapon_names[unit][0]);
				weapon_sprite(x + 6, y, unit);
				number3(x + 15, y + 1, count);
				party_symbol(x + 29, y + 1, side);
			}
			if (unit < UI_TYPES - 1)
				for (dot = 0; dot < 41; dot += 3) pixel(x + dot, y + 8, 1);
		}
	}
}

static void panel(void) {
	const char * const *names;
	byte count;
	box(46, 11, 138, 76);
	text(50, 14, ui.screen == UI_BUILD ? "BAU" :
	     ui.screen == UI_RESEARCH ? "FORSCHUNG" :
	     ui.screen == UI_RESOURCES ? "ROHSTOFFE" :
	     ui.screen == UI_ARMY ? "TRUPPEN / WAFFEN" : "BEWEGUNG");
	text(138, 14, "FREI:");
	number2(158, 14, ui.free_people);
	if (ui.screen == UI_MOVE) {
		text(50, 26, "VON:");
		lcd_draw_glypth_at(66, 26, '1' + ui.sector / 4);
		lcd_draw_glypth_at(70, 26, '-');
		lcd_draw_glypth_at(74, 26, '1' + ui.sector % 4);
		text(90, 26, "ZU:");
		lcd_draw_glypth_at(102, 26, '1' + ui.target / 4);
		lcd_draw_glypth_at(106, 26, '-');
		lcd_draw_glypth_at(110, 26, '1' + ui.target % 4);
		text(50, 39, weapon_names[ui.item]);
		text(90, 39, "FELD:");
		number2(110, 39, ui.troops[ui.sector][ui.item]);
		text(50, 51, "(J/K) TYP WAEHLEN");
		text(50, 61, "ZIEL AUF KARTE");
		box(118, 71, 62, 12);
		text(122, 74, "(+) SENDEN");
		return;
	}
	names = ui.screen == UI_BUILD ? building_names :
		ui.screen == UI_RESEARCH ? weapon_names :
		ui.screen == UI_RESOURCES ? resource_names : weapon_names;
	text(50, 26, "(J)<");
	text(72, 26, names[ui.item]);
	if (ui.screen == UI_ARMY || ui.screen == UI_RESEARCH)
		weapon_sprite(108, 25, ui.item);
	text(126, 26, "(K)>");
	box(48, 23, 21, 11);
	box(122, 23, 22, 11);
	if (ui.screen == UI_ARMY) {
		text(50, 39, "VORRAT:");
		number2(78, 39, ui.weapons[ui.item]);
		text(100, 39, "FELD:");
		number2(120, 39, ui.troops[ui.sector][ui.item]);
		text(50, 51, "(-) IN BURG + WAFFE");
		text(50, 61, "(N) TEST-VORRAT +1");
	} else {
		count = ui.screen == UI_BUILD ? ui.builders :
			ui.screen == UI_RESEARCH ? ui.researchers : ui.gatherers[ui.item];
		text(50, 39, "LEUTE:");
		number2(74, 39, count);
		if (ui.screen == UI_RESOURCES) {
			text(50, 51, "ROHSTOFFE: BEISPIEL");
			text(50, 61, "GEBAEUDE: OFFEN");
		} else {
			count = ui.screen == UI_BUILD ? ui.build_plan : ui.research_plan;
			text(50, 51, "PLAN:");
			text(74, 51, count ? names[count - 1] : "KEINER");
			text(50, 61, "(P) PLAN EIN/AUS");
		}
	}
	box(50, 71, 61, 12);
	box(118, 71, 62, 12);
	text(54, 74, ui.screen == UI_ARMY ? "(-) BURG" : "(-) ZURUECK");
	text(122, 74, ui.screen == UI_ARMY ? "(+) FELD" : "(+) MEHR");
}

void redraw(void) {
	lcd_clear();
	map();
	menu();
	if (ui.screen == UI_OVERVIEW) overview();
	else panel();
	text(4, 93, "(ESC) ZURUECK");
	text(116, 93, ui.message == UI_UNIT ? weapon_names[ui.item] : message_names[ui.message]);
	cursor_toggle();
}

void init_state(void) {
	ui_init();
	cursor_x = 8;
	cursor_y = 16;
	previous_key = 0;
	repeat_count = 0;
}

void show_stack(void) {
	word i;
	volatile byte *arena = stack_arena;
	for (i = 0; i < STACK_SIZE && arena[i] == 0xa5; i++) {}
	lcd_clear();
	text(8, 8, "UI-ENTWURF: STACK");
	text(8, 24, "STACK SPUR AB:");
	number3(72, 24, STACK_SIZE - i);
	text(88, 24, "BYTE");
	text(8, 40, i < 32 ? "WARNUNG: GRENZE ERREICHT" : "GRENZE NICHT ERREICHT");
	text(8, 64, "(D) ZURUECK  (OFF) AUS");
}

void process_key(byte key) {
	byte entry;
	if (key == K_OFF) { poweroff(); return; }
	if (key >= K_UP && key <= K_RIGHT) {
		cursor_toggle();
		if (key == K_UP && cursor_y >= 4) cursor_y -= 4;
		if (key == K_DOWN && cursor_y < 88) cursor_y += 4;
		if (key == K_LEFT && cursor_x >= 4) cursor_x -= 4;
		if (key == K_RIGHT && cursor_x < 232) cursor_x += 4;
		cursor_toggle();
		return;
	}
	if (key == K_ENTER) {
		if (cursor_x >= 4 && cursor_x < 40 && cursor_y >= 12 && cursor_y < 48) {
			ui_select_sector(((cursor_y - 12) / 9) * 4 + (cursor_x - 4) / 9);
		} else if (cursor_x >= 188 && cursor_y >= 12 && cursor_y < 72 &&
			   (cursor_y - 12) % 12 < 10) {
			entry = (cursor_y - 12) / 12;
			ui_open(entry + 1);
		} else if (ui.screen == UI_OVERVIEW && cursor_y >= 12 && cursor_y < 93 &&
			   ((cursor_x >= 44 && cursor_x < 85) ||
			    (cursor_x >= 136 && cursor_x < 177))) {
			entry = (cursor_y - 12) / 9;
			if ((cursor_y - 12) % 9 != 8 &&
			    (cursor_x < 85 ? ui.troops[ui.sector][entry] : ui.sector == 15)) {
				ui.item = entry;
				ui.message = UI_UNIT;
			}
		} else if (ui.screen >= UI_BUILD && ui.screen <= UI_MOVE) {
			if (ui.screen != UI_MOVE && cursor_y >= 23 && cursor_y < 34 &&
			    cursor_x >= 48 && cursor_x < 69)
				ui_previous_item();
			else if (ui.screen != UI_MOVE && cursor_y >= 23 && cursor_y < 34 &&
				 cursor_x >= 122 && cursor_x < 144)
				ui_next_item();
			else if (ui.screen == UI_MOVE && cursor_y >= 49 && cursor_y < 59 &&
				 cursor_x >= 50 && cursor_x < 150)
				ui_next_item();
			else if (ui.screen != UI_MOVE && cursor_y >= 71 && cursor_y < 83 && cursor_x >= 50 && cursor_x < 111)
				ui_adjust(0);
			else if (cursor_y >= 71 && cursor_y < 83 && cursor_x >= 118 && cursor_x < 180)
				ui_adjust(1);
			else if (ui.screen == UI_ARMY && cursor_y >= 59 && cursor_y < 69 &&
				 cursor_x >= 50 && cursor_x < 150)
				ui_produce_weapon();
			else if ((ui.screen == UI_BUILD || ui.screen == UI_RESEARCH) &&
				 cursor_y >= 59 && cursor_y < 69 && cursor_x >= 50 && cursor_x < 150)
				ui_toggle_plan();
		}
	} else if (key == K_ESCAPE) ui_open(UI_OVERVIEW);
	else if (key >= K_BUILD && key <= K_MOVE) ui_open(key - K_BUILD + 1);
	else if (key == K_NEXT) ui_next_item();
	else if (key == K_PREV) ui_previous_item();
	else if (key == K_PLUS || key == K_MINUS) ui_adjust(key == K_PLUS);
	else if (key == K_PRODUCE) ui_produce_weapon();
	else if (key == K_PLAN) ui_toggle_plan();
	else if (key == K_RESET) ui_init();
	redraw();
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
	if (pressed(0x2e)) return K_BUILD;
	if (pressed(0x3c)) return K_RESEARCH;
	if (pressed(0x3e)) return K_RESOURCES;
	if (pressed(0x24)) return K_ARMY;
	if (pressed(0x05)) return K_MOVE;
	if (pressed(0x1d)) return K_NEXT;
	if (pressed(0x15)) return K_PREV;
	if (pressed(0x0c)) return K_PLUS;
	if (pressed(0x17)) return K_MINUS;
	if (pressed(0x36)) return K_PRODUCE;
	if (pressed(0x3b)) return K_PLAN;
	if (pressed(0x0b)) return K_RESET;
	if (pressed(0x34)) return K_DIAG;
	return 0;
}

void main(void) {
	byte key, diagnostic = 0;
	init_state();
	redraw();
	while (1) {
		key = read_key();
		if (!key) { previous_key = 0; repeat_count = 0; }
		else if (key != previous_key) {
			previous_key = key;
			repeat_count = 0;
			if (key == K_DIAG) {
				diagnostic = !diagnostic;
				if (diagnostic) show_stack();
				else redraw();
			} else if (!diagnostic || key == K_OFF) process_key(key);
		} else if (key <= K_RIGHT && !diagnostic && ++repeat_count == 1000) {
			repeat_count = 700;
			process_key(key);
		}
	}
}
