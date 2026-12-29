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
#define K_NAMES 21
#define K_W 22
#define K_S 23
#define K_A 24
#define K_D 25
#define K_DEFENSE 26
#define K_REPAIR 27
#define K_SPEED 28
#define K_SLOT 29
#define K_FAST_W 30
#define K_FAST_S 31
#define K_FAST_A 32
#define K_FAST_D 33
#define K_CURSOR_SPEED 34
#define K_FACTORY 35
#define K_BLUEPRINTS 36
#define K_RECALL_ALL 37

#define STACK_SIZE 768
byte stack_arena[STACK_SIZE];
byte cursor_x, cursor_y;
static byte previous_key;
word repeat_count;
word demo_clock;
word blink_clock;
byte diagnostic;

static const char * const building_names[4] = { "BURG", "MINE", "FABRIK", "LABOR" };
static const char * const resource_names[UI_RESOURCES_COUNT] = {
	"HOLZ", "STEN", "ERZ", "KOHLE", "GOLD", "EISN", "OEL", "KRST"
};
static const byte resource_amounts[UI_RESOURCES_COUNT] = {12, 8, 4, 0, 3, 0, 0, 0};
static const char * const weapon_names[UI_TYPES] = {
	"KEULE", "SPEER", "BOGEN", "AXT", "LANZE",
	"REITER", "MUSKETE", "PANZER", "FLUGZEUG"
};
static const char * const research_names[UI_RESEARCH_TYPES] = {
	"KEULE", "SPEER", "BOGEN", "AXT", "LANZE",
	"REITER", "MUSKETE", "PANZER", "FLUGZEUG",
	"WACHE", "KANONE", "RAKETE", "SCHILD"
};
static const char * const defense_names[3] = {
	"WACHE (1)", "KANONE (2)", "RAKETE (3)"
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
static const byte building_sprites[4][8] = {
	{0xaa, 0xfe, 0x7c, 0x7c, 0x7c, 0x6c, 0x6c, 0xfe},
	{0x18, 0x3c, 0x7e, 0xff, 0xdb, 0x99, 0x99, 0xff},
	{0x24, 0x24, 0x24, 0x3c, 0xfe, 0xaa, 0xaa, 0xfe},
	{0x18, 0x3c, 0x7e, 0x5a, 0x5a, 0x7e, 0x42, 0x7e}
};
static const char * const message_names[20] = {
	"UI-ENTWURF", "KEINE FREIEN", "VORRAT LEER",
	"KEINE TRUPPEN", "GRENZE ERREICHT", "NUR BEISPIEL",
	"KEINE BURG", "NACHBAR WAEHLEN", "", "BEREITS VERBUENDET",
	"KEIN SCHILD/HOLZ", "NICHT MOEGLICH", "WASSER",
	"KEIN BAUPLAN", "KEINE FABRIK", "KEIN GEBAEUDE",
	"PLATZ LEER", "KEIN HOLZ", "MENGE FEHLT", "AUFTRAG LAEUFT"
};
static const byte pixel_masks[8] = {0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01};

static void pixel(byte x, byte y, byte on) {
	byte *p = (byte *)LCD_ADDR + (word)y * LCD_SCANLINE_SIZE + (x >> 3);
	byte mask = pixel_masks[x & 7];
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
	static const byte symbols[4][5] = {
		{4, 14, 31, 14, 4}, {17, 10, 4, 10, 17},
		{31, 17, 17, 17, 31}, {4, 14, 21, 4, 4}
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
	byte x, y, mask;
	for (y = 0; y < 7; y++)
		for (x = 0, mask = 0x80; x < 5; x++, mask >>= 1)
			if (shape[y] & mask) {
				byte *p = (byte *)LCD_ADDR + (word)(cursor_y + y) * LCD_SCANLINE_SIZE +
					((cursor_x + x) >> 3);
				*p ^= pixel_masks[(cursor_x + x) & 7];
			}
}

static void map_cells(void) {
	byte i, x, y, j, k;
	for (i = 0; i < 16; i++) {
		x = 4 + (i & 3) * 9;
		y = 12 + (i >> 2) * 9;
		for (j = 1; j < 9; j++)
			for (k = 1; k < 9; k++) pixel(x + j, y + k, 0);
		if (!ui_is_land(i)) {
			for (j = 2; j < 7; j++) {
				pixel(x + j, y + 2 + (j & 1), 1);
				pixel(x + j, y + 5 + (j & 1), 1);
			}
		} else {
			if (i == 15) party_symbol(x + 2, y + 2, 1);
			else if (i == ui.sector ? (ui.buildings & 1) : (ui.bases[i].buildings & 1))
				party_symbol(x + 2, y + 2, 0);
			if (!ui.blink && ui_sector_total(i))
				for (j = 1; j < 4; j++) for (k = 1; k < 4; k++)
					pixel(x + j, y + k, 1);
			if (!ui.blink && i == 15)
				for (j = 1; j < 4; j++) for (k = 1; k < 4; k++) {
					pixel(x + j + 4, y + k, 1);
					pixel(x + j, y + k + 4, 1);
					pixel(x + j + 4, y + k + 4, 1);
				}
		}
		if (i == (ui.screen == UI_MOVE ? ui.target : ui.sector))
			for (j = 1; j < 9; j++) pixel(x + j, y + 8, 1);
	}
}

static void map(void) {
	byte i, x, y;
	word gathering = 0;
	text(4, 2, "FELD");
	lcd_draw_glypth_at(24, 2, '1' + ui.sector / 4);
	lcd_draw_glypth_at(28, 2, '-');
	lcd_draw_glypth_at(32, 2, '1' + ui.sector % 4);
	for (i = 0; i < 16; i++) {
		x = 4 + (i & 3) * 9;
		y = 12 + (i >> 2) * 9;
		box(x, y, 10, 10);
	}
	map_cells();
	text(4, 54, "FREI:");
	number3(24, 54, ui.free_people);
	text(4, 64, "BAU:");
	number2(20, 64, ui.builders);
	text(4, 74, "FOR:");
	number2(20, 74, ui.researchers);
	text(4, 84, "ROH:");
	for (i = 0; i < UI_RESOURCES_COUNT; i++) gathering += ui.gatherers[i];
	number3(20, 84, gathering);
	text(164, 2, "FA:");
	number2(176, 2, ui.extra.workers);
}

static void menu(void) {
	byte i;
	static const char * const labels[9] = {
		"(B)AU", "(F)ORSCH", "(R)OH", "(T)RUPP", "(Z)IEHEN", "(V)ERT", "R(E)PAR",
		"(M)FABRIK", "(L)PLAENE"
	};
	text(188, 2, "(C):");
	lcd_draw_glypth_at(204, 2, '0' + ui.cursor_speed);
	text(212, 2, "(G):");
	lcd_draw_glypth_at(228, 2, '0' + ui.speed);
	for (i = 0; i < 9; i++) {
		box(188, 12 + i * 9, 51, 10);
		text(190, 14 + i * 9, labels[i]);
		if (i == 0 && ui.build_plan) number2(226, 14, ui.build_time);
		if (i == 1 && ui.research_plan) number2(226, 23, ui.research_time);
	}
}

static void alliances(void) {
	byte i, j, count = 0;
	text(44, 93, "B:");
	text(108, 93, "G:");
	if (!ui.allies) text(54, 93, "KEIN");
	for (i = 0; i < 3; i++) if (ui.enemy_allies & (1u << i)) count++;
	if (count < 2) text(118, 93, "KEIN");
	for (i = 0; i < 3; i++) {
		party_symbol(72 + i * 8, 93, i + 1);
		if (ui.allies & (1u << i))
			for (j = 0; j < 5; j++) pixel(72 + i * 8 + j, 99, 1);
		party_symbol(136 + i * 8, 93, i + 1);
		if (ui.enemy_allies & (1u << i))
			for (j = 0; j < 5; j++) pixel(136 + i * 8 + j, 99, 1);
	}
}

static void overview(void) {
	byte side, unit, count, x, y, dot;
	text(44, 2, "DU");
	text(92, 2, "EPO:1");
	text(136, 2, "GEGNER");
	if (ui.buildings & 1) {
		for (unit = 0; unit < 4; unit++) {
			byte row, col, mask, bx, by;
			if (!(ui.buildings & (1u << unit))) continue;
			bx = 88 + (unit & 1) * 24;
			by = 26 + (unit >> 1) * 32;
			number2(bx + 4, by - 8, ui.health[unit]);
			for (row = 0; row < 8; row++) {
				mask = 0x80;
				for (col = 0; col < 8; col++, mask >>= 1)
					if (building_sprites[unit][row] & mask) {
						pixel(bx + col * 2, by + row * 2, 1);
						pixel(bx + col * 2 + 1, by + row * 2, 1);
						pixel(bx + col * 2, by + row * 2 + 1, 1);
						pixel(bx + col * 2 + 1, by + row * 2 + 1, 1);
					}
			}
			lcd_draw_glypth_at(bx, by + 18, '0' + ui.extra.slots[unit * 2]);
			lcd_draw_glypth_at(bx + 12, by + 18, '0' + ui.extra.slots[unit * 2 + 1]);
		}
	} else if (ui.sector == 15) {
		text(88, 25, "BURG:70");
	} else if (ui.castle_time[ui.sector]) {
		text(88, 25, "BURG");
		text(88, 34, "BAU:");
		number2(104, 34, ui.castle_time[ui.sector]);
	}
	for (side = 0; side < 2; side++) {
		x = side ? 136 : 44;
		for (unit = 0; unit < UI_TYPES; unit++) {
			y = 12 + unit * 9;
			count = side ? (ui.sector == 15 ? unit + 1 : 0) : ui.troops[ui.sector][unit];
			if (count) {
				if (ui.names) {
					text(x, y + 1, weapon_names[unit]);
				} else {
					lcd_draw_glypth_at(x, y + 1, weapon_names[unit][0]);
					weapon_sprite(x + 6, y, unit);
					number3(x + 15, y + 1, count);
					party_symbol(x + 29, y + 1, side);
					if (side) {
						party_symbol(x + 37, y + 1, 2);
						party_symbol(x + 45, y + 1, 3);
					}
				}
			}
			if (unit < UI_TYPES - 1)
				for (dot = 0; dot < 41; dot += 3) pixel(x + dot, y + 8, 1);
		}
	}
}

static void panel(void) {
	const char * const *names;
	byte count, i, x, y;
	box(46, 11, 138, 76);
	text(50, 14, ui.screen == UI_BUILD ? "BAU" :
	     ui.screen == UI_RESEARCH ? "FORSCHUNG" :
	     ui.screen == UI_RESOURCES ? "ROHSTOFFE" :
	     ui.screen == UI_ARMY ? "TRUPPEN / WAFFEN" :
	     ui.screen == UI_DEFENSE ? "VERTEIDIGUNG" :
	     ui.screen == UI_REPAIR ? "REPARIEREN" :
	     ui.screen == UI_FACTORY ? "FERTIGUNG" :
	     ui.screen == UI_BLUEPRINTS ? "BAUPLAENE" : "BEWEGUNG");
	text(138, 14, "FREI:");
	number3(158, 14, ui.free_people);
	if (ui.screen == UI_MOVE) {
		text(50, 26, "VON:");
		lcd_draw_glypth_at(66, 26, '1' + ui.sector / 4);
		lcd_draw_glypth_at(70, 26, '-');
		lcd_draw_glypth_at(74, 26, '1' + ui.sector % 4);
		text(90, 26, "ZU:");
		if (ui.target >= 16) text(102, 26, "---");
		else {
			lcd_draw_glypth_at(102, 26, '1' + ui.target / 4);
			lcd_draw_glypth_at(106, 26, '-');
			lcd_draw_glypth_at(110, 26, '1' + ui.target % 4);
		}
		text(50, 39, "ALLE TRUPPEN:");
		number3(106, 39, ui_field_total());
		text(50, 61, "ZIEL AUF KARTE");
		box(118, 71, 62, 12);
		text(122, 74, "(W) SENDEN");
		return;
	}
	if (ui.screen == UI_RESOURCES) {
		text(50, 24, "NAME P TYP M");
		text(116, 24, "NAME P TYP M");
		for (i = 0; i < UI_RESOURCES_COUNT; i++) {
			x = i < 4 ? 50 : 116;
			y = 34 + (i % 4) * 11;
			if (i == ui.item) box(x - 2, y - 2, 65, 10);
			text(x, y, resource_names[i]);
			number2(x + 22, y, ui.gatherers[i]);
			text(x + 31, y, i < 2 ? "OFF" : "MIN");
			number2(x + 47, y, i == 0 ? ui.wood : resource_amounts[i]);
		}
		return;
	}
	if (ui.screen == UI_DEFENSE) {
		text(50, 26, "(A)<");
		text(72, 26, defense_names[ui.item]);
		text(126, 26, "(D)>");
		box(48, 23, 21, 11);
		box(122, 23, 22, 11);
		text(50, 39, "PLATZ:");
		text(78, 39, building_names[ui.slot >> 1]);
		lcd_draw_glypth_at(106, 39, '1' + (ui.slot & 1));
		text(50, 49, "BELEGT:");
		if (ui.extra.slots[ui.slot])
			text(82, 49, research_names[UI_TYPES + ui.extra.slots[ui.slot] - 1]);
		else text(82, 49, "NEIN");
		text(50, 60, "(H) PLATZ  LAGER:");
		number2(118, 60, ui.extra.defense_stock[ui.item]);
		box(50, 71, 61, 12);
		box(118, 71, 62, 12);
		text(54, 74, "(S) ZURUECK");
		text(122, 74, "(W) MEHR");
		return;
	}
	if (ui.screen == UI_FACTORY || ui.screen == UI_BLUEPRINTS) {
		word stock;
		text(50, 26, "(A)<");
		text(72, 26, research_names[ui.item]);
		text(126, 26, "(D)>");
		box(48, 23, 21, 11);
		box(122, 23, 22, 11);
		stock = ui.item < UI_TYPES ? ui.weapons[ui.item] :
			ui.item < UI_TYPES + 3 ? ui.extra.defense_stock[ui.item - UI_TYPES] : ui.shields;
		text(50, 35, "HOLZ:01 LAGER:");
		number3(106, 35, stock);
		text(50, 44, (ui.extra.designs & (1u << ui.item)) ? "BAUPLAN:JA" : "BAUPLAN:NEIN");
		if (ui.screen == UI_FACTORY) {
			text(50, 53, "LEUTE:");
			number2(74, 53, ui.extra.workers);
			text(90, 53, "MENGE:");
			number2(114, 53, ui.extra.amount);
			text(130, 53, "ZEIT:");
			number2(150, 53, ui.extra.time);
			text(50, 62, "(-)  (+)  (P)AN/AUS");
			box(50, 71, 61, 12);
			box(118, 71, 62, 12);
			text(54, 74, "(S) ZURUECK");
			text(122, 74, "(W) MEHR");
		} else text(50, 53, (ui.buildings & 4) ? "FERT: FABRIK JA" : "FERT: FABRIK NEIN");
		return;
	}
	if (ui.screen == UI_REPAIR) {
		text(50, 26, "(A)<");
		text(72, 26, building_names[ui.item]);
		text(126, 26, "(D)>");
		box(48, 23, 21, 11);
		box(122, 23, 22, 11);
		text(50, 39, "ZUSTAND:");
		number2(86, 39, ui.health[ui.item]);
		text(50, 51, "SCHILD:");
		number2(78, 51, ui.shields);
		text(104, 51, "HOLZ:");
		number2(124, 51, ui.wood);
		text(50, 61, "KOSTEN: 1 + 1");
		box(118, 71, 62, 12);
		text(122, 74, "(W) REPAR");
		return;
	}
	names = ui.screen == UI_BUILD ? building_names :
		ui.screen == UI_RESEARCH ? research_names :
		ui.screen == UI_RESOURCES ? resource_names : weapon_names;
	text(50, 26, "(A)<");
	text(72, 26, names[ui.item]);
	if (ui.screen == UI_ARMY || (ui.screen == UI_RESEARCH && ui.item < UI_TYPES))
		weapon_sprite(108, 25, ui.item);
	text(126, 26, "(D)>");
	box(48, 23, 21, 11);
	box(122, 23, 22, 11);
	if (ui.screen == UI_ARMY) {
		text(50, 39, "VORRAT:");
		number3(78, 39, ui.weapons[ui.item]);
		text(100, 39, "FELD:");
		number2(120, 39, ui.troops[ui.sector][ui.item]);
		text(50, 51, "(U) ALLE IN BURG");
		text(50, 61, "(N) TEST-VORRAT +1");
	} else {
		if (ui.screen == UI_RESEARCH)
			text(148, 26, ui.item < UI_TYPES ? "(A)" :
			     ui.item == UI_RESEARCH_TYPES - 1 ? "(R)" : "(V)");
		count = ui.screen == UI_BUILD ? ui.builders :
			ui.screen == UI_RESEARCH ? ui.researchers : ui.gatherers[ui.item];
		text(50, 39, "LEUTE:");
		number2(74, 39, count);
		count = ui.screen == UI_BUILD ? ui.build_plan : ui.research_plan;
		text(50, 51, "PLAN:");
		text(74, 51, count ? names[count - 1] : "KEINER");
		text(50, 61, "(P) PLAN EIN/AUS");
	}
	box(50, 71, 61, 12);
	box(118, 71, 62, 12);
	text(54, 74, ui.screen == UI_ARMY ? "(S) BURG" : "(S) ZURUECK");
	text(122, 74, ui.screen == UI_ARMY ? "(W) FELD" : "(W) MEHR");
}

void redraw(void) {
	byte x, y;
	lcd_clear();
	map();
	menu();
	if (ui.screen == UI_OVERVIEW) overview();
	else panel();
	text(4, 93, "TR:");
	number3(16, 93, ui_field_total());
	alliances();
	if (ui.message != UI_OK && ui.message != UI_PREVIEW) {
		for (y = 86; y < 92; y++)
			for (x = 44; x < 184; x++) pixel(x, y, 0);
		text(44, 86, ui.message == UI_UNIT ? weapon_names[ui.item] : message_names[ui.message]);
	}
	cursor_toggle();
}

void init_state(void) {
	ui_init();
	cursor_x = 8;
	cursor_y = 16;
	previous_key = 0;
	repeat_count = 0;
	demo_clock = 0;
	blink_clock = 0;
	diagnostic = 0;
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
	text(8, 64, "(Q) ZURUECK  (OFF) AUS");
}

void process_key(byte key) {
	byte entry;
	if (key == K_OFF) { poweroff(); return; }
	if (key >= K_UP && key <= K_RIGHT) {
		cursor_toggle();
		if (key == K_UP && cursor_y >= 4) cursor_y -= 4;
		if (key == K_DOWN && cursor_y < 92) cursor_y += 4;
		if (key == K_LEFT && cursor_x >= 4) cursor_x -= 4;
		if (key == K_RIGHT && cursor_x < 232) cursor_x += 4;
		cursor_toggle();
		return;
	}
	if (key == K_ENTER) {
		if (cursor_x >= 4 && cursor_x < 40 && cursor_y >= 12 && cursor_y < 48) {
			ui_select_sector(((cursor_y - 12) / 9) * 4 + (cursor_x - 4) / 9);
		} else if (ui.screen == UI_OVERVIEW && cursor_y >= 90 &&
			   ((cursor_x >= 70 && cursor_x < 94) || (cursor_x >= 134 && cursor_x < 158))) {
			if (cursor_x < 94) ui_toggle_ally((cursor_x - 70) / 8);
			else ui_toggle_enemy_ally((cursor_x - 134) / 8);
		} else if (cursor_x >= 188 && cursor_y >= 12 && cursor_y < 93) {
			entry = (cursor_y - 12) / 9;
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
		} else if (ui.screen >= UI_BUILD && ui.screen <= UI_BLUEPRINTS) {
			if (ui.screen == UI_RESOURCES && cursor_x >= 48 && cursor_x < 181 &&
			    cursor_y >= 32 && cursor_y < 76) {
				entry = (cursor_y - 32) / 11 + (cursor_x >= 114 ? 4 : 0);
				if (entry < UI_RESOURCES_COUNT) ui.item = entry;
			} else if (ui.screen != UI_MOVE && ui.screen != UI_RESOURCES &&
			    cursor_y >= 23 && cursor_y < 34 &&
			    cursor_x >= 48 && cursor_x < 69)
				ui_previous_item();
			else if (ui.screen != UI_MOVE && ui.screen != UI_RESOURCES &&
				 cursor_y >= 23 && cursor_y < 34 &&
				 cursor_x >= 122 && cursor_x < 144)
				ui_next_item();
			else if (ui.screen != UI_MOVE && ui.screen != UI_RESOURCES &&
				 cursor_y >= 71 && cursor_y < 83 && cursor_x >= 50 && cursor_x < 111)
				ui_adjust(0);
			else if (ui.screen != UI_RESOURCES && cursor_y >= 71 && cursor_y < 83 &&
				 cursor_x >= 118 && cursor_x < 180)
				ui_adjust(1);
			else if (ui.screen == UI_ARMY && cursor_y >= 49 && cursor_y < 59 &&
				 cursor_x >= 50 && cursor_x < 150)
				ui_recall_all();
			else if (ui.screen == UI_ARMY && cursor_y >= 59 && cursor_y < 69 &&
				 cursor_x >= 50 && cursor_x < 150)
				ui_produce_weapon();
			else if (ui.screen == UI_FACTORY && cursor_y >= 60 && cursor_y < 70 &&
				 cursor_x >= 50 && cursor_x < 126) {
				if (cursor_x < 70) ui_order_amount(0);
				else if (cursor_x < 90) ui_order_amount(1);
				else ui_toggle_plan();
			}
			else if (ui.screen == UI_DEFENSE && cursor_y >= 57 && cursor_y < 69 &&
				 cursor_x >= 50 && cursor_x < 90)
				ui_next_slot();
			else if ((ui.screen == UI_BUILD || ui.screen == UI_RESEARCH) &&
				 cursor_y >= 59 && cursor_y < 69 && cursor_x >= 50 && cursor_x < 150)
				ui_toggle_plan();
		}
	} else if (key == K_ESCAPE) ui_open(UI_OVERVIEW);
	else if (key >= K_BUILD && key <= K_MOVE) ui_open(key - K_BUILD + 1);
	else if (key == K_DEFENSE) ui_open(UI_DEFENSE);
	else if (key == K_REPAIR) ui_open(UI_REPAIR);
	else if (key == K_FACTORY) ui_open(UI_FACTORY);
	else if (key == K_BLUEPRINTS) ui_open(UI_BLUEPRINTS);
	else if (key == K_SPEED) ui.speed = ui.speed == 3 ? 0 : ui.speed + 1;
	else if (key == K_CURSOR_SPEED)
		ui.cursor_speed = ui.cursor_speed == 3 ? 1 : ui.cursor_speed + 1;
	else if (key == K_RECALL_ALL && ui.screen == UI_ARMY) ui_recall_all();
	else if (key == K_SLOT && ui.screen == UI_DEFENSE) ui_next_slot();
	else if (key == K_SLOT && ui.screen == UI_FACTORY) ui_order_amount(0);
	else if (key == K_NAMES && ui.screen == UI_FACTORY) ui_order_amount(1);
	else if (key == K_NAMES && ui.screen == UI_OVERVIEW) ui.names ^= 1;
	else if (key == K_NAMES) ui_produce_weapon();
	else if (key == K_W || key == K_S) {
		if (ui.screen == UI_RESOURCES) {
			if (key == K_W) ui_previous_item(); else ui_next_item();
		} else ui_adjust(key == K_W);
	} else if (key == K_A || key == K_D) {
		if (ui.screen == UI_RESOURCES) ui_adjust(key == K_D);
		else if (key == K_A) ui_previous_item(); else ui_next_item();
	}
	else if (key == K_NEXT) ui_next_item();
	else if (key == K_PREV) ui_previous_item();
	else if (key == K_PLUS || key == K_MINUS) {
		if (ui.screen == UI_FACTORY) ui_order_amount(key == K_PLUS);
		else ui_adjust(key == K_PLUS);
	}
	else if (key == K_PRODUCE) ui_produce_weapon();
	else if (key == K_PLAN) ui_toggle_plan();
	else if (key == K_RESET) ui_init();
	else if (key == K_FAST_W || key == K_FAST_S ||
		 key == K_FAST_A || key == K_FAST_D) {
		for (entry = 0; entry < 10; entry++) {
			ui_adjust(key == K_FAST_W || key == K_FAST_D);
			if (ui.message != UI_OK) break;
		}
	}
	redraw();
}

static byte pressed(byte scan) {
	byte value;
	keyboard_matrix_out((byte)~(1u << ((scan & 63) >> 3)));
	value = scan < 64 ? keyboard_matrix_in1() : keyboard_matrix_in2();
	keyboard_matrix_out(0xff);
	return !(value & (1u << (scan & 7)));
}

byte read_key(void) {
	if (pressed(0x38)) return K_OFF;
	if (pressed(0x1f)) return K_UP;
	if (pressed(0x60)) return K_DOWN;
	if (pressed(0x58)) return K_LEFT;
	if (pressed(0x68)) return K_RIGHT;
	if (pressed(0x3d)) return K_ENTER;
	if (pressed(0x2a)) return K_ESCAPE;
	if (pressed(0x2e)) return K_BUILD;
	if (pressed(0x3c)) return K_RESEARCH;
	if (pressed(0x0b)) return K_RESOURCES;
	if (pressed(0x13)) return K_ARMY;
	if (pressed(0x0e)) return K_MOVE;
	if (pressed(0x1b)) return K_MOVE;
	if (pressed(0x26)) return K_DEFENSE;
	if (pressed(0x03)) return K_REPAIR;
	if (pressed(0x05) || pressed(0x40)) return K_SPEED;
	if (pressed(0x1e)) return K_CURSOR_SPEED;
	if (pressed(0x3e)) return K_FACTORY;
	if (pressed(0x25)) return K_BLUEPRINTS;
	if (pressed(0x3a))
		return (ui.screen == UI_BUILD || ui.screen == UI_RESEARCH ||
			ui.screen == UI_ARMY || ui.screen == UI_DEFENSE || ui.screen == UI_FACTORY) &&
			(pressed(0x06) || pressed(0x27)) ? K_FAST_W : K_W;
	if (pressed(0x2c))
		return (ui.screen == UI_BUILD || ui.screen == UI_RESEARCH ||
			ui.screen == UI_ARMY || ui.screen == UI_DEFENSE || ui.screen == UI_FACTORY) &&
			(pressed(0x06) || pressed(0x27)) ? K_FAST_S : K_S;
	if (pressed(0x24))
		return ui.screen == UI_RESOURCES && (pressed(0x06) || pressed(0x27)) ? K_FAST_A : K_A;
	if (pressed(0x34))
		return ui.screen == UI_RESOURCES && (pressed(0x06) || pressed(0x27)) ? K_FAST_D : K_D;
	if (pressed(0x1d)) return K_NEXT;
	if (pressed(0x15)) return K_PREV;
	if (pressed(0x0c)) return K_PLUS;
	if (pressed(0x17)) return K_MINUS;
	if (pressed(0x36)) return K_NAMES;
	if (pressed(0x3b)) return K_PLAN;
	if (pressed(0x16)) return K_RESET;
	if (pressed(0x32)) return K_DIAG;
	if (pressed(0x0d)) return K_SLOT;
	if (pressed(0x23)) return K_RECALL_ALL;
	return 0;
}

void update_demo(void) {
	byte i, active = 0;
	word limit = ui.speed == 1 ? 2500 : ui.speed == 2 ? 1250 : 625;
	if (++blink_clock == 250) {
		blink_clock = 0;
		ui.blink ^= 1;
		cursor_toggle();
		map_cells();
		cursor_toggle();
	}
	if (!ui.speed) return;
	if (++demo_clock < limit) return;
	demo_clock = 0;
	for (i = 0; i < 16; i++)
		if (ui.castle_time[i] || ui.bases[i].build_plan || ui.bases[i].research_plan ||
		    ui.bases[i].extra.product) active = 1;
	if (ui.build_plan || ui.research_plan || ui.extra.product) active = 1;
	ui_tick();
	if (active) redraw();
}

void handle_key(byte key) {
	word limit, interval;
	if (!key) { previous_key = 0; repeat_count = 0; }
	else if (key != previous_key) {
		previous_key = key;
		repeat_count = 0;
		if (key == K_DIAG) {
			diagnostic = !diagnostic;
			if (diagnostic) show_stack();
			else redraw();
		} else if (!diagnostic || key == K_OFF) process_key(key);
	} else if (!diagnostic && key <= K_RIGHT) {
		limit = ui.cursor_speed == 1 ? 1000 : ui.cursor_speed == 2 ? 500 : 250;
		interval = ui.cursor_speed == 1 ? 300 : ui.cursor_speed == 2 ? 150 : 75;
		if (++repeat_count == limit) {
			repeat_count = limit - interval;
			process_key(key);
		}
	} else if (!diagnostic &&
		   (((key == K_W || key == K_S || key == K_FAST_W || key == K_FAST_S) &&
		     ui.screen != UI_OVERVIEW && ui.screen != UI_MOVE && ui.screen != UI_REPAIR) ||
		    ((key == K_A || key == K_D || key == K_FAST_A || key == K_FAST_D) &&
		     ui.screen == UI_RESOURCES)) && ++repeat_count == 200) {
		repeat_count = 140;
		process_key(key);
	}
}

void main(void) {
	init_state();
	redraw();
	while (1) {
		handle_key(read_key());
		if (!diagnostic) update_demo();
	}
}
