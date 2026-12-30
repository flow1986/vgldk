#define LCD_FONT_4x6
#define VGLDK_NO_SOUND
#ifdef PLAYABLE
#define VGLDK_KEYBOARD_MATRIX_ONLY
#define VGLDK_LCD_NO_TEXT_CONSOLE
#endif
#include <vgldk.h>
#ifdef PLAYABLE
#include "game.h"
#endif

typedef struct {
	const byte *data;
	word bits;
} unit_t;

typedef struct {
	byte count;
	byte owner;
} detachment_t;

#include "../../../../chat-sicherung/tts_units_custom_cut_20261227.h"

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
#ifdef PLAYABLE
#define K_MOVE 17
#define K_MINE_ADD 18
#define K_FACTORY 22
#define K_LAB 23
#define K_PLUS 24
#define K_MINUS 25
byte move_from, action_message;
#endif
#ifdef STACK_DIAG
#define K_DIAG 16
#define STACK_SIZE 768
byte stack_arena[STACK_SIZE];
#endif

#define MAP_X 4
#define MAP_Y 12
#define MAP_STEP 9
#define MAP_SIZE (4 * MAP_STEP)

byte cursor_x, cursor_y, selected, speed, paused, menu, blink_phase;
byte selected_unit;
byte audio_active, audio_error;
word audio_end, demo_tick;
byte building_health[4], forces_owner[2][9][3], forces_count[2][9][3];
static word saved_pos, saved_end, saved_state2;
byte audio_buffer[64];
word counter;
static byte previous_key;
static word repeat_count;

#ifdef PLAYABLE
#define island game_land
static byte owners[16], troops[16];
#else
static const byte island[16] = {
	1, 1, 1, 1, 1, 0, 1, 0,
	0, 1, 1, 1, 0, 0, 1, 1
};

static const byte owners[16] = {
	1, 1, 0, 0, 1, 0, 2, 0,
	0, 3, 0, 2, 0, 0, 4, 4
};

static const byte troops[16] = {
	1, 0, 3, 4, 0, 0, 7, 0,
	0, 15, 8, 0, 0, 0, 2, 0
};

static const detachment_t demo_forces[2][9][3] = {
	{
		{{12, 1}, {5, 2}, {3, 3}},
		{{7, 1}, {0, 2}, {0, 3}},
		{{3, 1}, {0, 2}, {0, 3}},
		{{4, 2}, {0, 3}, {6, 4}},
		{{2, 2}, {0, 2}, {0, 3}},
		{{8, 1}, {11, 2}, {1, 4}},
		{{2, 3}, {0, 2}, {0, 4}},
		{{0, 1}, {0, 2}, {0, 3}},
		{{1, 4}, {0, 2}, {0, 3}}
	},
	{
		{{9, 2}, {3, 3}, {5, 4}},
		{{0, 1}, {4, 3}, {0, 4}},
		{{0, 1}, {0, 2}, {0, 3}},
		{{11, 2}, {0, 3}, {1, 4}},
		{{0, 1}, {0, 2}, {0, 3}},
		{{7, 2}, {8, 3}, {9, 4}},
		{{6, 1}, {0, 2}, {0, 4}},
		{{0, 1}, {3, 4}, {0, 3}},
		{{2, 3}, {0, 2}, {0, 4}}
	}
};
#endif

static const char * const unit_names[] = {
	"KEULE", "SPEER", "BOGEN",
#ifndef PLAYABLE
	"AXT", "LANZE",
	"REITER", "MUSKETE", "PANZER", "FLUGZEUG"
#endif
};

static const byte symbols[4][5] = {
	{4, 14, 31, 14, 4},
	{17, 10, 4, 10, 17},
	{31, 17, 17, 17, 31},
	{4, 10, 17, 10, 4}
};

static const byte unit_sprites[][8] = {
	{0x3c, 0x7e, 0x7e, 0x3c, 0x18, 0x18, 0x18, 0x00},
	{0x04, 0x02, 0xfe, 0x02, 0x04, 0x00, 0x00, 0x00},
	{0x58, 0x64, 0x42, 0x42, 0x42, 0x64, 0x58, 0x00},
#ifndef PLAYABLE
	{0x10, 0x70, 0xf8, 0x70, 0x10, 0x10, 0x10, 0x00},
	{0x10, 0x1c, 0x1e, 0x10, 0x10, 0x10, 0x10, 0x00},
	{0x60, 0x70, 0x30, 0x7c, 0xfe, 0x54, 0x44, 0x00},
	{0x00, 0x06, 0xfe, 0x3c, 0x18, 0x10, 0x00, 0x00},
	{0x38, 0x3e, 0x7e, 0xfe, 0xaa, 0x7c, 0x00, 0x00},
	{0x10, 0x10, 0xba, 0xfe, 0x38, 0x10, 0x28, 0x00}
#endif
};

static const byte buildings[4][16] = {
	{0xf9, 0x9f, 0x81, 0x81, 0xff, 0xff, 0xc0, 0x03,
	 0xf0, 0x0f, 0x90, 0x09, 0x90, 0x09, 0xf0, 0x0f},
	{0x18, 0x18, 0x3c, 0x3c, 0x7e, 0x7e, 0xff, 0xff,
	 0x90, 0x09, 0xd0, 0x0b, 0x90, 0x09, 0xf0, 0x0f},
	{0x11, 0x11, 0x33, 0x33, 0x77, 0x77, 0xff, 0xff,
	 0xb0, 0x0d, 0x90, 0x09, 0xb0, 0x0d, 0xf0, 0x0f},
	{0x18, 0x18, 0x3c, 0x3c, 0x7e, 0x7e, 0x81, 0x81,
	 0xf0, 0x0f, 0xa0, 0x05, 0xa0, 0x05, 0xf0, 0x0f}
};

static void pixel(byte x, byte y, byte on) {
	byte *p = (byte *)LCD_ADDR + (word)y * LCD_SCANLINE_SIZE + (x >> 3);
	byte mask = (byte)(0x80u >> (x & 7));
	if (on) *p |= mask;
	else *p &= (byte)~mask;
}

static void invert_pixel(byte x, byte y) {
	byte *p = (byte *)LCD_ADDR + (word)y * LCD_SCANLINE_SIZE + (x >> 3);
	*p ^= (byte)(0x80u >> (x & 7));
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

static void number_sum(byte x, byte y, word n) {
	if (n >= 100) {
		lcd_draw_glypth_at(x, y, '0' + n / 100);
		x += 4;
	}
	if (n >= 10) {
		lcd_draw_glypth_at(x, y, '0' + (n / 10) % 10);
		x += 4;
	}
	lcd_draw_glypth_at(x, y, '0' + n % 10);
}

static void frame(byte x, byte y, byte width, byte height) {
	byte i, mask, left_mask, right_mask;
	byte *top = (byte *)LCD_ADDR + (word)y * LCD_SCANLINE_SIZE + (x >> 3);
	byte *bottom = top + (word)(height - 1) * LCD_SCANLINE_SIZE;
	byte *left = top;
	byte *right = top + ((x + width - 1) >> 3) - (x >> 3);
	left_mask = (byte)(0x80u >> (x & 7));
	right_mask = (byte)(0x80u >> ((x + width - 1) & 7));
	mask = left_mask;
	for (i = 0; i < width; i++) {
		*top |= mask;
		*bottom |= mask;
		mask >>= 1;
		if (!mask) {
			mask = 0x80;
			top++;
			bottom++;
		}
	}
	for (i = 0; i < height; i++) {
		*left |= left_mask;
		*right |= right_mask;
		left += LCD_SCANLINE_SIZE;
		right += LCD_SCANLINE_SIZE;
	}
}

static void sprite_row(byte *p, byte shift, byte data) {
	*p |= data >> shift;
	if (shift) p[1] |= data << (8 - shift);
}

static void symbol(byte x, byte y, byte owner) {
	byte j, shift = x & 7;
	byte *p = (byte *)LCD_ADDR + (word)y * LCD_SCANLINE_SIZE + (x >> 3);
	if (!owner || owner > 4) return;
	for (j = 0; j < 5; j++) {
		sprite_row(p, shift, symbols[owner - 1][j] << 3);
		p += LCD_SCANLINE_SIZE;
	}
}

static void building(byte x, byte y, byte index) {
	byte j, row, shift = x & 7;
	byte *p = (byte *)LCD_ADDR + (word)y * LCD_SCANLINE_SIZE + (x >> 3);
	for (j = 0; j < 16; j++) {
		row = j < 8 ? j : 15 - j;
		sprite_row(p, shift, buildings[index][row * 2]);
		sprite_row(p + 1, shift, buildings[index][row * 2 + 1]);
		p += LCD_SCANLINE_SIZE;
	}
}

static void unit_sprite(byte x, byte y, byte unit) {
	byte j, shift = x & 7;
	byte *p = (byte *)LCD_ADDR + (word)y * LCD_SCANLINE_SIZE + (x >> 3);
	for (j = 0; j < 8; j++) {
		sprite_row(p, shift, unit_sprites[unit][j]);
		p += LCD_SCANLINE_SIZE;
	}
}

static void render_forces(byte side, byte x) {
	byte unit, party, y;
	word sum;
	for (unit = 0; unit < sizeof(unit_sprites) / sizeof(unit_sprites[0]); unit++) {
		sum = 0;
		for (party = 0; party < 3; party++)
			sum += forces_count[side][unit][party];
		if (!sum) continue;
		y = 12 + unit * 9;
		lcd_draw_glypth_at(x, y + 1, unit_names[unit][0]);
		unit_sprite(x + 6, y, unit);
		number_sum(x + 14, y + 1, sum);
		for (party = 0; party < 3; party++) {
			if (forces_count[side][unit][party])
				symbol(x + 27 + party * 5, y, forces_owner[side][unit][party]);
		}
	}
}

static void render_force_dividers(void) {
	byte i;
	/* One dot every three pixels, starting at x=44 and x=136. */
	byte *left = (byte *)LCD_ADDR + 20 * LCD_SCANLINE_SIZE + 5;
	byte *right = (byte *)LCD_ADDR + 20 * LCD_SCANLINE_SIZE + 17;
	for (i = 0; i < 8; i++) {
		left[0] |= 0x09;
		left[1] |= 0x24;
		left[2] |= 0x92;
		left[3] |= 0x49;
		left[4] |= 0x24;
		left[5] |= 0x90;
		right[0] |= 0x92;
		right[1] |= 0x49;
		right[2] |= 0x24;
		right[3] |= 0x92;
		right[4] |= 0x49;
		left += 9 * LCD_SCANLINE_SIZE;
		right += 9 * LCD_SCANLINE_SIZE;
	}
}

static void cursor_toggle(void) {
	static const byte shape[7] = {0x80, 0xc0, 0xe0, 0xf0, 0xe0, 0x90, 0x08};
	byte x, y, mask;
	for (y = 0; y < 7; y++) {
		mask = 0x80;
		for (x = 0; x < 5; x++, mask >>= 1)
			if (shape[y] & mask) invert_pixel(cursor_x + x, cursor_y + y);
	}
}

static void clear_status_area(byte column, byte y, byte width) {
	byte row, i;
	byte *p = (byte *)LCD_ADDR + (word)y * LCD_SCANLINE_SIZE + column;
	for (row = 0; row < 6; row++) {
		for (i = 0; i < width; i++) p[i] = 0;
		p += LCD_SCANLINE_SIZE;
	}
}

static void status(void) {
	clear_status_area(24, 2, 6);
	clear_status_area(24, 76, 6);
	clear_status_area(24, 84, 6);
	clear_status_area(24, 92, 6);
	clear_status_area(0, 90, 5);
	text(192, 2, "T:");
	number4(200, 2, demo_tick);
#ifdef PLAYABLE
	if (game_result == GAME_HUMAN) text(192, 76, "DU SIEGST");
	else if (game_result == GAME_AI) text(192, 76, "KI SIEGT");
	else
#endif
	if (audio_error == 1) text(192, 76, "SPR BELEGT");
	else if (audio_error == 2) text(192, 76, "SPR FEHLER");
	else if (audio_active) text(192, 76, "SPR LAEUFT");
#ifdef PLAYABLE
	else if (action_message == 2) text(192, 76, "NICHT MOEGL");
	else if (move_from < 16) text(192, 76, "ZIEL WAEHL");
	else if (action_message == 1) text(192, 76, "ERLEDIGT");
#endif
	text(192, 84, "(S):");
	lcd_draw_glypth_at(208, 84, '0' + speed);
#ifdef PLAYABLE
	text(192, 92, paused ? "( ) PAUSE" : "( ) LAEUFT");
#else
	text(192, 92, paused ? "PAUSE" : "LAEUFT");
#endif
	if (selected_unit < sizeof(unit_names) / sizeof(unit_names[0])) text(4, 90, unit_names[selected_unit]);
}

static void refresh_status(void) {
	cursor_toggle();
	status();
	cursor_toggle();
}

#ifdef STACK_DIAG
void show_stack(void) {
	word i;
	volatile byte *arena = stack_arena;
	for (i = 0; i < STACK_SIZE && arena[i] == 0xa5; i++) {}
	lcd_clear();
	text(8, 8, "LEADERLOMANIA STACK TEST");
	text(8, 22, "STACK SPUR AB:");
	number4(72, 22, STACK_SIZE - i);
	text(92, 22, "BYTE");
	text(8, 34, "BEREICH: 0768 BYTE");
	if (i < 32) text(8, 46, "WARNUNG: GRENZE ERREICHT!");
	else text(8, 46, "GRENZE NICHT ERREICHT");
	text(8, 62, "WERT NOTIEREN / FOTOGRAFIEREN");
	text(8, 74, "(D) ZURUECK    (OFF) AUS");
}
#endif

static void render_map_cell(byte i) {
	byte j, bits, left_mask, right_mask, shift, x, y, owner = owners[i];
	byte *p;
	x = MAP_X + 1 + (i & 3) * MAP_STEP;
	y = MAP_Y + 1 + (i >> 2) * MAP_STEP;
	shift = x & 7;
	left_mask = (byte)(0xffu >> shift);
	right_mask = shift ? (byte)(0xffu << (8 - shift)) : 0;
	p = (byte *)LCD_ADDR + (word)y * LCD_SCANLINE_SIZE + (x >> 3);
	for (j = 0; j < 8; j++) {
		bits = 0;
		if (owner && j >= 1 && j <= 5) bits = symbols[owner - 1][j - 1] << 2;
		if (!blink_phase && troops[i]) {
			if (j == 3 || j == 7) bits = 0;
			else {
				bits &= 0xee;
				if (troops[i] & (j < 3 ? 1 : 4)) bits |= 0xe0;
				if (troops[i] & (j < 3 ? 2 : 8)) bits |= 0x0e;
			}
		}
		if (i == selected) bits = ~bits;
		*p = (*p & (byte)~left_mask) | (bits >> shift);
		if (shift) p[1] = (p[1] & (byte)~right_mask) | (bits << (8 - shift));
		p += LCD_SCANLINE_SIZE;
	}
}

static void render_troop_markers(void) {
	byte i;
	for (i = 0; i < 16; i++) {
		if (!troops[i]) continue;
		render_map_cell(i);
	}
}

static void render_water(byte i) {
	byte j, x = MAP_X + 1 + (i & 3) * MAP_STEP;
	byte y = MAP_Y + 1 + (i >> 2) * MAP_STEP;
	byte on = i != selected, offset;
	if (!on) render_map_cell(i);
	for (j = 0; j < 6; j++) {
		offset = (j == 0 || j == 3 || j == 4);
		pixel(x + 1 + j, y + 1 + offset, on);
		pixel(x + 1 + j, y + 4 + offset, on);
	}
}

static void render_terrain(void) {
	byte i, spacing = 0, mask = 0x08;
	byte top_water = selected < 4 || !island[selected - 4];
	byte bottom_water = selected >= 12 || !island[selected + 4];
	byte left_water = !(selected & 3) || !island[selected - 1];
	byte right_water = (selected & 3) == 3 || !island[selected + 1];
	byte *top = (byte *)LCD_ADDR + 19 * LCD_SCANLINE_SIZE + 11;
	byte *bottom = (byte *)LCD_ADDR + 75 * LCD_SCANLINE_SIZE + 11;
	byte *left = top;
	byte *right = top + 5;
	for (i = 0; i <= 40; i++) {
		if (top_water || !spacing) *top |= mask;
		if (bottom_water || !spacing) *bottom |= mask;
		if (++spacing == 3) spacing = 0;
		mask >>= 1;
		if (!mask) {
			mask = 0x80;
			top++;
			bottom++;
		}
	}
	spacing = 0;
	for (i = 0; i <= 56; i++) {
		if (left_water || !spacing) *left |= 0x08;
		if (right_water || !spacing) *right |= 0x08;
		if (++spacing == 3) spacing = 0;
		left += LCD_SCANLINE_SIZE;
		right += LCD_SCANLINE_SIZE;
	}
}

#ifdef PLAYABLE
static void render_overview(void) {
	game_sector *s = &game_map[selected];
	text(4, 51, "BAS:");
	number4(20, 51, (word)s->population + s->builders + s->workers + s->researchers);
	text(4, 60, "TR:");
	number4(16, 60, (word)s->troops[0][0] + s->troops[0][1] + s->troops[0][2]);
	text(4, 69, "BAU:");
	number2(20, 69, s->builders);
}
#endif

static void render_map(void) {
	byte i;
	text(4, 2, "FELD ");
	lcd_draw_glypth_at(24, 2, '1' + selected / 4);
	lcd_draw_glypth_at(28, 2, '-');
	lcd_draw_glypth_at(32, 2, '1' + selected % 4);
	for (i = 0; i < 16; i++) {
		if (island[i]) {
			frame(MAP_X + (i & 3) * MAP_STEP, MAP_Y + (i >> 2) * MAP_STEP,
			      MAP_STEP + 1, MAP_STEP + 1);
			render_map_cell(i);
		} else render_water(i);
	}
#ifdef PLAYABLE
	render_overview();
#else
	text(4, 51, "TRUPP");
	symbol(6, 60, 1);
	symbol(14, 60, 2);
	symbol(6, 68, 3);
	symbol(14, 68, 4);
#endif
}

static void render_scene(void) {
	byte i, x, y, health;
	if (!island[selected]) {
		text(100, 40, "WASSER");
		return;
	}
#ifdef PLAYABLE
	text(44, 2, "DU");
	text(136, 2, "KI");
	text(84, 2, "P:");
	number2(92, 2, game_map[selected].progress);
#else
	text(44, 2, "VERTEID");
	text(136, 2, "ANGREIF");
#endif
	render_forces(0, 44);
	render_forces(1, 136);
	render_force_dividers();
	for (i = 0; i < 4; i++) {
		health = building_health[i];
		if (!health) continue;
		x = 96 + (i & 1) * 18;
		y = 30 + (i >> 1) * 27;
		building(x, y, i);
		if (health >= 100) {
			lcd_draw_glypth_at(x + 2, y - 7, '0' + health / 100);
			number2(x + 6, y - 7, health % 100);
		} else if (health >= 10) number2(x + 4, y - 7, health);
		else lcd_draw_glypth_at(x + 6, y - 7, '0' + health);
	}
	render_terrain();
#ifdef PLAYABLE
	text(96, 80, "V:");
	number2(104, 80, game_map[selected].population);
	text(116, 80, "F:");
	lcd_draw_glypth_at(124, 80, '1' + game_map[selected].level);
	text(96, 89, "R:");
	number2(104, 89, game_map[selected].ore);
	text(116, 89, "E:");
	number2(124, 89, game_map[selected].rare);
	text(4, 78, "M:");
	number2(12, 78, game_map[selected].workers);
	text(24, 78, "F:");
	number2(32, 78, game_map[selected].researchers);
#endif
}

static void render_menu(void) {
	byte i;
#ifdef PLAYABLE
	text(192, 16, "(B) BAU");
	text(192, 28, "(F) FORSCH");
	text(192, 40, "(M) ROH");
	text(192, 52, "(A) TRUPP");
	text(192, 64, "(G) SENDEN");
#else
	text(192, 16, "(B)AU");
	text(192, 28, "(F)ORSCH");
	text(192, 40, "(A)RMEE");
	text(192, 52, "(LEER)PAUSE");
	text(192, 64, "(ESC) STOP");
#endif
	for (i = 0; i < 5; i++) frame(188, 14 + i * 12, 51, 10);
}

static void render_overlay(void) {
#ifdef PLAYABLE
	game_sector *s = &game_map[selected];
	byte i, j;
	byte *p = (byte *)LCD_ADDR + 12 * LCD_SCANLINE_SIZE + 6;
	for (j = 0; j < 72; j++) {
		for (i = 0; i < 17; i++) p[i] = 0;
		p += LCD_SCANLINE_SIZE;
	}
	frame(48, 12, 136, 72);
	text(52, 16, menu == 1 ? "BAU" : menu == 2 ? "FORSCHUNG" :
	     menu == 3 ? "ROHSTOFFE" : "TRUPPEN");
	text(128, 16, "FREI:");
	number2(148, 16, s->population);
	text(52, 26, "BAU:");
	number2(68, 26, s->builders);
	text(80, 26, "FOR:");
	number2(96, 26, s->researchers);
	text(108, 26, "ROH:");
	number2(124, 26, s->workers);
	text(136, 26, "FELD:");
	number_sum(156, 26, (word)s->troops[0][0] + s->troops[0][1] + s->troops[0][2]);
	if (menu == 1) {
		text(52, 38, "(M)MINE (C)FAB (L)LAB");
		text(52, 49, "BAU:");
		number2(68, 49, s->construction_progress);
		text(80, 49, s->construction == 1 ? "MINE" :
		     s->construction == 2 ? "FABRIK" :
		     s->construction == 3 ? "LABOR" : "KEIN PROJEKT");
	} else if (menu == 2) {
		text(52, 38, "(F) START  KOSTEN 20 R");
		text(52, 49, "FORT:");
		number2(72, 49, s->progress);
	} else if (menu == 3) {
		text(52, 38, "R:");
		number2(60, 38, s->ore);
		text(80, 38, "E:");
		number2(88, 38, s->rare);
		text(52, 49, "MINE FUER E");
	} else {
		text(52, 38, "WAFFE:");
		text(80, 38, unit_names[s->level]);
		text(52, 49, "(+) AUSRUESTEN");
	}
	if (menu == 4) unit_sprite(164, 44, s->level);
	else building(160, 42, menu == 1 ? s->construction : menu == 2 ? 3 : 1);
	text(52, 57, "BASIS:");
	number_sum(76, 57, (word)s->population + s->builders + s->workers + s->researchers);
	if (menu != 4) text(56, 68, "(-) WENIGER");
	text(124, 68, "(+) MEHR");
	if (menu != 4) frame(52, 64, 60, 13);
	frame(120, 64, 60, 13);
#else
	byte i, j;
	byte *p = (byte *)LCD_ADDR + 16 * LCD_SCANLINE_SIZE + 10;
	for (j = 0; j < 60; j++) {
		for (i = 0; i < 13; i++) p[i] = 0;
		p += LCD_SCANLINE_SIZE;
	}
	text(84, 19, menu == 1 ? "BAU" : menu == 2 ? "FORSCHUNG" : "ARMEE");
	text(84, 31, "NUR ANSICHTSTEST");
	text(84, 43, "KEINE SPIELREGELN");
	text(84, 55, "(ESC) SCHLIESST");
	frame(80, 16, 104, 60);
	for (i = 0; i < 4; i++) frame(82, 18 + i * 12, 100, 9);
#endif
}

#ifdef PLAYABLE
static void sync_game_view(void) {
	byte i, side, type;
	for (i = 0; i < 16; i++) {
		owners[i] = game_map[i].owner;
		troops[i] = 0;
		for (side = 0; side < 2; side++)
			for (type = 0; type < GAME_TYPES; type++)
				if (game_map[i].troops[side][type]) troops[i] |= 1u << side;
	}
	for (side = 0; side < 2; side++)
		for (type = 0; type < GAME_TYPES; type++) {
			forces_count[side][type][0] = game_map[selected].troops[side][type];
			forces_owner[side][type][0] = side + 1;
		}
	building_health[0] = game_map[selected].tower;
	building_health[1] = game_map[selected].mine;
	building_health[2] = game_map[selected].factory;
	building_health[3] = game_map[selected].lab;
}

void refresh_game(void) {
	byte row, col, i;
	byte *p = (byte *)LCD_ADDR + LCD_SCANLINE_SIZE + 5;
	cursor_toggle();
	sync_game_view();
	render_overview();
	for (i = 0; i < 16; i++)
		if (island[i]) render_map_cell(i);
	for (row = 1; row < 98; row++) {
		p[0] &= 0xe0;
		for (col = 1; col < 17; col++) p[col] = 0;
		p[17] &= 0x01;
		p += LCD_SCANLINE_SIZE;
	}
	render_scene();
	if (menu) render_overlay();
	status();
	cursor_toggle();
}
#endif

void redraw(void) {
#ifdef PLAYABLE
	sync_game_view();
#endif
	lcd_clear();
	render_map();
	render_scene();
	render_menu();
	if (menu) render_overlay();
	frame(42, 0, 142, 99);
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
	byte side, unit, party;
	cursor_x = 8;
	cursor_y = 16;
	selected = 0;
	selected_unit = 255;
	speed = 1;
	paused = 0;
	blink_phase = 0;
	menu = 0;
	audio_active = 0;
	audio_error = 0;
	demo_tick = 0;
	counter = 0;
	previous_key = 0;
	repeat_count = 0;
#ifdef PLAYABLE
	game_init();
	move_from = 255;
	action_message = 0;
	for (side = 0; side < 2; side++)
		for (unit = 0; unit < 9; unit++)
			for (party = 0; party < 3; party++)
				forces_count[side][unit][party] = forces_owner[side][unit][party] = 0;
#else
	building_health[0] = 100;
	building_health[1] = 75;
	building_health[2] = 30;
	building_health[3] = 0;
	for (side = 0; side < 2; side++)
		for (unit = 0; unit < 9; unit++)
			for (party = 0; party < 3; party++) {
				forces_count[side][unit][party] = demo_forces[side][unit][party].count;
				forces_owner[side][unit][party] = demo_forces[side][unit][party].owner;
			}
#endif
}

void process_key(byte key) {
	byte entry;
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
#ifdef PLAYABLE
	if (menu) {
		byte success = 0, handled = 1;
		if (key == K_ENTER && cursor_y >= 64 && cursor_y < 77) {
			if (cursor_x >= 52 && cursor_x < 112) key = K_MINUS;
			else if (cursor_x >= 120 && cursor_x < 180) key = K_PLUS;
		} else if (key == K_ENTER && cursor_y >= 34 && cursor_y < 46) {
			if (menu == 1 && cursor_x >= 52 && cursor_x < 180)
				key = cursor_x < 80 ? K_MINE_ADD : cursor_x < 108 ? K_FACTORY : K_LAB;
			else if (menu == 2 && cursor_x >= 52 && cursor_x < 180) key = K_RESEARCH;
		}
		if (key == K_ESCAPE && !audio_active) {
			menu = 0;
			action_message = 0;
			redraw();
			return;
		} else if (key == K_PLUS || key == K_MINUS) {
			if (menu == 4) {
				if (key == K_PLUS) success = game_recruit(selected, GAME_HUMAN);
			} else success = game_assign(selected, GAME_HUMAN,
				menu == 1 ? 2 : menu == 2 ? 1 : 0, key == K_PLUS);
		} else if (menu == 1 && (key == K_MINE_ADD || key == K_FACTORY || key == K_LAB)) {
			success = game_build_kind(selected, GAME_HUMAN,
				key == K_MINE_ADD ? 0 : key == K_FACTORY ? 1 : 2);
		} else if (menu == 2 && key == K_RESEARCH) {
			success = game_research(selected, GAME_HUMAN);
		} else handled = 0;
		if (handled) {
			action_message = success ? 1 : 2;
			refresh_game();
			return;
		}
		if (key != K_ESCAPE && key != K_SPEED && key != K_PAUSE &&
		    key != K_SOUND1 && key != K_SOUND2 && key != K_RESET) return;
	}
	if (key == K_ENTER) {
		if (cursor_x >= MAP_X && cursor_x < MAP_X + MAP_SIZE &&
		    cursor_y >= MAP_Y && cursor_y < MAP_Y + MAP_SIZE) {
			entry = ((cursor_y - MAP_Y) / MAP_STEP) * 4 + (cursor_x - MAP_X) / MAP_STEP;
			if (move_from < 16) {
				if (game_move(move_from, entry, GAME_HUMAN)) {
					move_from = 255;
					action_message = 1;
					selected = entry;
				} else action_message = 2;
			} else {
				selected = entry;
				action_message = 0;
			}
			selected_unit = 255;
			redraw();
			return;
		}
		if (island[selected] && cursor_y >= 12 && cursor_y < 93 &&
		    ((cursor_x >= 44 && cursor_x < 85) ||
		     (cursor_x >= 136 && cursor_x < 177))) {
			byte side = cursor_x >= 136;
			entry = (cursor_y - 12) / 9;
			if (entry < GAME_TYPES && (cursor_y - 12) % 9 != 8 &&
			    (forces_count[side][entry][0] || forces_count[side][entry][1] ||
			     forces_count[side][entry][2])) {
				selected_unit = entry;
				refresh_status();
			}
			return;
		}
		if (cursor_x < 188 || cursor_y < 14 || cursor_y >= 74) return;
		entry = (cursor_y - 14) / 12;
		if ((cursor_y - 14) % 12 >= 10) return;
		if (entry == 0) key = K_BUILD;
		else if (entry == 1) key = K_RESEARCH;
		else if (entry == 2) key = K_MINE_ADD;
		else if (entry == 3) key = K_ARMY;
		else key = K_MOVE;
	}
	if (key == K_ESCAPE) {
		if (audio_active) audio_stop();
		else move_from = 255;
		action_message = 0;
	} else if (key == K_SPEED) speed = speed == 3 ? 1 : speed + 1;
	else if (key == K_PAUSE) paused = !paused;
	else if (key == K_SOUND1 || key == K_SOUND2) audio_start(key == K_SOUND1 ? 1 : 2);
	else if (key == K_RESET) {
		audio_stop();
		init_state();
		redraw();
		return;
	} else if (key == K_BUILD || key == K_RESEARCH || key == K_ARMY || key == K_MINE_ADD) {
		menu = key == K_BUILD ? 1 : key == K_RESEARCH ? 2 : key == K_MINE_ADD ? 3 : 4;
		move_from = 255;
		action_message = 0;
		redraw();
		return;
	} else if (key == K_MOVE) {
		if (!game_result && island[selected] &&
		    (game_map[selected].troops[0][0] || game_map[selected].troops[0][1] ||
		     game_map[selected].troops[0][2])) {
			move_from = selected;
			action_message = 0;
		} else action_message = 2;
	}
	refresh_status();
#else
	if (key == K_ENTER && !menu) {
		if (cursor_x >= MAP_X && cursor_x < MAP_X + MAP_SIZE &&
		    cursor_y >= MAP_Y && cursor_y < MAP_Y + MAP_SIZE) {
			entry = ((cursor_y - MAP_Y) / MAP_STEP) * 4 + (cursor_x - MAP_X) / MAP_STEP;
			if (entry != selected) {
				selected = entry;
				selected_unit = 255;
				redraw();
			}
			return;
		}
		if (island[selected] && cursor_y >= 12 && cursor_y < 93 &&
		    ((cursor_x >= 44 && cursor_x < 85) ||
		     (cursor_x >= 136 && cursor_x < 177))) {
			byte side = cursor_x >= 136;
			entry = (cursor_y - 12) / 9;
			if ((cursor_y - 12) % 9 == 8) return;
			if (forces_count[side][entry][0] || forces_count[side][entry][1] ||
			    forces_count[side][entry][2]) {
				selected_unit = entry;
				refresh_status();
			}
			return;
		}
		if (cursor_x < 188 || cursor_y < 14 || cursor_y >= 74) return;
		entry = (cursor_y - 14) / 12;
		if ((cursor_y - 14) % 12 >= 10) return;
		if (entry < 3) key = K_BUILD + entry;
		else if (entry == 3) key = K_PAUSE;
		else key = K_ESCAPE;
	}
	if (key == K_ESCAPE) {
		if (audio_active) audio_stop();
		else if (menu) {
			menu = 0;
			redraw();
			return;
		}
	} else if (key == K_SPEED) speed = speed == 3 ? 1 : speed + 1;
	else if (key == K_PAUSE) paused = !paused;
	else if (key == K_SOUND1 || key == K_SOUND2) audio_start(key == K_SOUND1 ? 1 : 2);
	else if (key >= K_BUILD && key <= K_ARMY) {
		menu = key - K_BUILD + 1;
		redraw();
		return;
	}
	else if (key == K_RESET) {
		demo_tick = 0;
		counter = 0;
		blink_phase = 0;
		cursor_toggle();
		render_troop_markers();
		status();
		cursor_toggle();
		return;
	}
	refresh_status();
#endif
}

void update_demo(void) {
	byte before = audio_active;
	byte blink = 0, tick = 0;
	word period = speed == 1 ? 6000 : speed == 2 ? 3000 : 1500;
	audio_poll();
	if (!paused) {
		if (++counter >= period) {
			counter = 0;
			demo_tick = demo_tick == 9999 ? 0 : demo_tick + 1;
			tick = 1;
		}
		if (!counter || counter == period / 2) {
			blink_phase ^= 1;
			blink = 1;
		}
	}
	if (blink || tick || before != audio_active) {
#ifdef PLAYABLE
		if (tick) {
			game_tick();
			refresh_game();
			return;
		}
#endif
		cursor_toggle();
		if (blink) render_troop_markers();
		if (tick || before != audio_active) status();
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
#ifdef PLAYABLE
	if (pressed(0x05)) return K_MOVE;
	if (pressed(0x3e)) return K_MINE_ADD;
	if (pressed(0x1e)) return K_FACTORY;
	if (pressed(0x25)) return K_LAB;
	if (pressed(0x0c)) return K_PLUS;
	if (pressed(0x17)) return K_MINUS;
#endif
#ifdef STACK_DIAG
	if (pressed(0x34)) return K_DIAG;
#endif
	return 0;
}

void main(void) {
	byte key;
#ifdef STACK_DIAG
	byte diagnostic = 0;
#endif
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
#ifdef STACK_DIAG
			if (key == K_DIAG) {
				diagnostic = !diagnostic;
				if (diagnostic) {
					audio_stop();
					show_stack();
				}
				else redraw();
			} else if (!diagnostic || key == K_OFF)
#endif
			process_key(key);
		} else if (key <= K_RIGHT
#ifdef STACK_DIAG
			   && !diagnostic
#endif
			   && ++repeat_count == 1000) {
			repeat_count = 700;
			process_key(key);
		}
#ifdef STACK_DIAG
		if (!diagnostic)
#endif
			update_demo();
	}
}
