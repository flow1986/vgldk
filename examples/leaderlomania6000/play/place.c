/* Start field choice on editor islands (bank 1). */
#ifdef __SDCC
#pragma bank 1
#endif
#include "ui.h"

static u8 free_land(u8 f) {
	return g.field[f].terrain != TERRAIN_WATER && g.castle[f].owner == NOBODY;
}

/* A computer party stays away from the others. It likes forests early on and
 * ore later, as forests have no iron, oil or uranium. */
static void place_computer(u8 party) {
	static const u8 liking[2][6] = {{0, 6, 4, 2, 0, 0}, {0, 0, 4, 6, 2, 4}};
	u8 f, o, d, nearest, score, best = 0, top = 0;
	for (f = 0; f < FIELDS; f++) {
		if (!free_land(f)) continue;
		nearest = 7;
		for (o = 0; o < FIELDS; o++) {
			if (g.castle[o].owner == NOBODY) continue;
			d = (f & 3) > (o & 3) ? (f & 3) - (o & 3) : (o & 3) - (f & 3);
			d += f > o ? (f >> 2) - (o >> 2) : (o >> 2) - (f >> 2);
			if (d < nearest) nearest = d;
		}
		score = (u8)(nearest << 3) + liking[setup.epoch >= 5][g.field[f].terrain] +
			random_below(2) + 1;
		if (score > top) {
			top = score;
			best = f;
		}
	}
	castle_found(best, party, setup.epoch, setup.ai_people);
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
	for (;;) {
		start_screen(order, turn, cursor);
		key = wait_key();
		if (key == K_ESCAPE) return 0;
		if (turn > setup.opponents) {
			if (key == K_ENTER) return 1;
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
