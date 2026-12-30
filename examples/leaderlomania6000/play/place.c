/* Start field choice on editor islands (bank 1). */
#ifdef __SDCC
#pragma bank 1
#endif
#include "ui.h"

#ifdef __EMSCRIPTEN__
static u8 touch_active, touch_ready, touch_cursor = NOBODY;

u8 web_place_touch(int x, int y) {
	if (!touch_active) return 0;
	if (x >= 16 && x < 99 && y >= 12 && y < 84) {
		if (touch_ready) return 1;
		touch_cursor = (u8)(((y - 12) / 18) * 4 + (x - 16) / 20);
		key_pending = K_ENTER;
		return 1;
	}
	if (y >= 72 && y < 84 && x >= 106) {
		key_pending = K_ENTER;
		return 1;
	}
	if (y >= 88) {
		key_pending = x < 120 ? K_ENTER : K_ESCAPE;
		return 1;
	}
	return 1;
}

u8 web_place_button(u8 action) {
	if (!touch_active) return 0;
	if (action == 3) key_pending = K_ESCAPE;
	return 1;
}
#endif

static u8 free_land(u8 f) {
	return g.field[f].terrain != TERRAIN_WATER && g.castle[f].owner == NOBODY;
}

static void start_screen(const u8 *order, u8 turn, u8 cursor) {
	static const char codes[] = "WFEGDS";   /* index = terrain */
	static const char *const names[] = {
		"WASSER", "WALD", "EBENE", "BERG", "WUESTE", "SUMPF"
	};
	u8 i, x, y, p;
	clear_screen();
	box(0, 0, 240, 100);
	text(86, 4, "STARTFELD WAEHLEN");
	for (i = 0; i < FIELDS; i++) {
		x = 16 + (i & 3) * 20;
		y = 12 + (i >> 2) * 18;
		box(x, y, 21, 19);
		if (i == cursor) box(x + 2, y + 2, 17, 15);
		glyph(x + 5, y + 7, codes[g.field[i].terrain]);
		if (g.castle[i].owner != NOBODY) party_symbol(x + 11, y + 7, g.castle[i].owner);
	}
	text(110, 14, "REIHENFOLGE:");
	for (i = 0; i <= setup.opponents; i++) {
		y = 23 + i * 8;
		p = order[i];
		glyph(110, y, '1' + i);
		party_symbol(118, y, p);
		if (p == PLAYER) text(128, y, "DU");
		else {
			text(128, y, "PARTEI");
			glyph(156, y, '1' + p);
		}
		if (i == turn) glyph(166, y, '<');
	}
	text(110, 60, "FELD:");
	text(132, 60, names[g.field[cursor].terrain]);
	if (turn > setup.opponents) text(110, 76, "(ENTER) START");
	else {
		text(110, 68, "(WASD) FELD");
		text(110, 76, "(ENTER) SETZEN");
	}
	text(110, 90, "(ESC) ZURUECK");
}

/* The parties settle in a random order; 1 starts the game. */
u8 place_starts(void) __banked {
	u8 order[PARTIES], turn, i, j, t, cursor = 0, key;
	game_new();
	for (i = 0; i <= setup.opponents; i++) order[i] = i;
	for (i = setup.opponents; i; i--) {
		j = random_below(i + 1);
		t = order[i];
		order[i] = order[j];
		order[j] = t;
	}
	for (turn = 0; order[turn] != PLAYER; turn++) place_computer(order[turn]);
	while (!free_land(cursor)) cursor++;
#ifdef __EMSCRIPTEN__
	touch_active = 1;
#endif
	for (;;) {
		start_screen(order, turn, cursor);
#ifdef __EMSCRIPTEN__
		touch_ready = turn > setup.opponents;
#endif
		key = wait_key();
#ifdef __EMSCRIPTEN__
		if (touch_cursor < FIELDS) {
			cursor = touch_cursor;
			touch_cursor = NOBODY;
		}
#endif
		if (key == K_ESCAPE) {
#ifdef __EMSCRIPTEN__
			touch_active = 0;
#endif
			return 0;
		}
		if (turn > setup.opponents) {
			if (key == K_ENTER) {
#ifdef __EMSCRIPTEN__
				touch_active = 0;
#endif
				return 1;
			}
			continue;
		}
		if (key == K_W || key == K_UP) cursor = (cursor - 4) & 15;
		if (key == K_S || key == K_DOWN) cursor = (cursor + 4) & 15;
		if (key == K_A || key == K_LEFT) cursor = (cursor & 12) | ((cursor - 1) & 3);
		if (key == K_D || key == K_RIGHT) cursor = (cursor & 12) | ((cursor + 1) & 3);
		if (key == K_ENTER && free_land(cursor)) {
			castle_found(cursor, PLAYER, setup.epoch, setup.people);
			while (++turn <= setup.opponents) place_computer(order[turn]);
		}
	}
}
