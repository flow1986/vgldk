/* Main menu (bank 2). */
#ifdef __SDCC
#pragma bank 2
#endif
#include "ui.h"

static const char terrain_codes[] = "WFEGDS";  /* index = terrain */
static const char *const level_names[] = {"LEICHT", "MITTEL", "SCHWER"};

static u8 selected;  /* row of the current menu */
#define IDLE 0xff

static void center(u8 y, const char *s) {
	u8 length = 0;
	while (s[length]) length++;
	text(120 - 2 * length, y, s);
}

static void frame(const char *title) {
	clear_screen();
	box(0, 0, 240, 100);
	center(4, title);
}

static void item(u8 y, const char *s, u8 row) {
	center(y, s);
	if (row == selected) box(60, y - 2, 120, 10);
}

/* The next new key press; A/D repeat while held. */
static u8 next_key(void) {
	u8 key;
	audio_poll();
	if (key_pending) {
		key = key_pending;
		key_pending = 0;
		held_key = 0;
	} else key = read_key();
	key_released = !key;
	if (key != held_key) {
		held_key = key;
		repeat_count = 0;
		if (key == K_OFF) power_off();
		return key;
	}
	if ((key == K_A || key == K_D) && ++repeat_count >= 600) {
		repeat_count = 450;
		return key;
	}
	return 0;
}

u8 wait_key(void) __banked {
	u8 key;
	present(0, 100);
	while (!(key = next_key())) g.rng++;  /* every game is different */
	return key;
}

static void choose(u8 key, u8 count) {
	if (key == K_W || key == K_UP) selected = selected ? selected - 1 : count - 1;
	else if (key == K_S || key == K_DOWN) selected = selected + 1 == count ? 0 : selected + 1;
}

/* Waits until Enter or Esc. */
static void notice(void) {
	u8 key;
	center(90, "(ENTER) ZURUECK");
	do key = wait_key();
	while (key != K_ENTER && key != K_ESCAPE);
}

static void document_info(u8 y, u16 length) {
	if (length == NO_DOCUMENT) center(y, "KEIN DOKUMENT IM SPEICHER");
	else {
		text(78, y, "DOKUMENT:");
		number3(118, y, length);
		text(134, y, "ZEICHEN");
	}
}

/* The campaign is not there yet: this screen tests the saved game in the
 * word processor's text and starts the test island. */
static u8 campaign(void) {
	static const char *const results[] = {
		"GESPEICHERT", "KEIN DOKUMENT: NICHTS GESCHRIEBEN",
		"STAND VERAENDERT: NICHTS GESCHRIEBEN",
		"KEIN PLATZ: NICHTS GESCHRIEBEN", "SCHREIBEN FEHLGESCHLAGEN"
	};
	u16 length = doc_open(), save;
	u8 key, islands, result = IDLE;
	selected = length == NO_DOCUMENT || save_state() != SAVE_NONE;
	for (;;) {
		length = doc_open();
		islands = find_island(IDLE);
		save = save_state();
		frame("KAMPAGNE: SPEICHERTEST");
		document_info(14, length);
		text(94, 22, "INSELN:");
		number2(126, 22, islands);
		if (save == SAVE_NONE) center(30, "SPIELSTAND: KEINER");
		else if (save == SAVE_BROKEN) center(30, "SPIELSTAND: VERAENDERT");
		else {
			text(84, 30, "SPIELSTAND NR");
			number3(140, 30, save);
			text(156, 30, "OK");
		}
		item(42, "TESTDATEN SPEICHERN", 0);
		item(55, "TESTLEVEL STARTEN", 1);
		if (result != IDLE) center(70, results[result]);
		center(81, "KAMPAGNE SELBST FOLGT NOCH");
		center(90, "(ENTER) OK   (ESC) ZURUECK");
		key = wait_key();
		if (key == K_ESCAPE) return 0;
		if (key == K_ENTER) {
			if (selected) {
				setup.custom = 0;
				game_new();
				return 1;
			}
			result = save_write();
		}
		choose(key, 2);
	}
}

static void island_preview(void) {
	u8 i, x, y;
	for (i = 0; i < FIELDS; i++) {
		x = 30 + (i & 3) * 14;
		y = 30 + (i >> 2) * 10;
		box(x, y, 15, 11);
		glyph(x + 6, y + 3, terrain_codes[setup.terrain[i]]);
	}
	text(104, 30, "W WASSER  F WALD");
	text(104, 38, "E EBENE   G BERG");
	text(104, 46, "D WUESTE  S SUMPF");
	text(104, 58, "START-LEUTE:");
	number3(156, 58, setup.people);
	text(104, 66, "STARTEPOCHE:");
	number2(156, 66, setup.epoch);
}

static void no_island(u16 length) {
	frame("EDITOR");
	document_info(12, length);
	center(20, "KEINE INSEL GEFUNDEN");
	if (island_broken) {
		text(94, 27, "FEHLERHAFT:");
		number2(142, 27, island_broken);
	}
	center(36, "IM TEXTPROGRAMM SO SCHREIBEN:");
	text(72, 44, "INSEL 1:");
	text(72, 50, "EP1");
	text(72, 56, "WFGD");
	text(72, 62, "WWEF");
	text(72, 68, "WEEW");
	text(72, 74, "WWFW");
	text(72, 80, "50");
	text(116, 50, "(STARTEPOCHE 1-8)");
	text(116, 62, "(4X4 FELDER)");
	text(116, 80, "(LEUTE)");
	notice();
}

/* Island, then people, opponents and start fields; 1 starts the game. */
static u8 editor(void) {
	u16 length = doc_open();
	u8 count = find_island(0), island = 0, key, most;
	if (!count) {
		no_island(length);
		return 0;
	}
	for (;;) {
		find_island(island);
		frame("EDITOR: INSEL WAEHLEN");
		text(96, 16, "INSEL");
		number2(120, 16, island + 1);
		text(132, 16, "VON");
		number2(148, 16, count);
		island_preview();
		if (island_broken) {
			text(104, 74, "FEHLERHAFT:");
			number2(152, 74, island_broken);
		}
		center(82, "(A/D) WECHSELN");
		center(90, "(ENTER) OK   (ESC) ZURUECK");
		key = wait_key();
		if (key == K_ESCAPE) return 0;
		if (key == K_A || key == K_LEFT || key == K_W || key == K_UP)
			island = island ? island - 1 : count - 1;
		if (key == K_D || key == K_RIGHT || key == K_S || key == K_DOWN)
			island = island + 1 == count ? 0 : island + 1;
		if (key != K_ENTER) continue;

		most = island_land - 1 < PARTIES - 1 ? island_land - 1 : PARTIES - 1;
		setup.opponents = most;
		selected = 0;
		for (;;) {
			frame("EDITOR: SPIELER");
			item(30, "START-LEUTE:     ", 0);
			number3(146, 30, setup.people);
			item(48, "KI-GEGNER:       ", 1);
			number2(146, 48, setup.opponents);
			center(74, "(W/S) ZEILE   (A/D) WERT");
			center(90, "(ENTER) WEITER  (ESC) ZURUECK");
			key = wait_key();
			if (key == K_ESCAPE) break;
			if (key == K_ENTER) {
				setup.custom = 1;
				if (place_starts()) return 1;
				continue;
			}
			choose(key, 2);
			if (key == K_A || key == K_LEFT) {
				if (selected) {
					if (setup.opponents > 1) setup.opponents--;
				} else setup.people = setup.people > 10 ? setup.people - 10 : 1;
			}
			if (key == K_D || key == K_RIGHT) {
				if (selected) {
					if (setup.opponents < most) setup.opponents++;
				} else if (setup.people < PEOPLE_MAX - 10) setup.people += 10;
				else setup.people = PEOPLE_MAX;
			}
		}
	}
}

void menu_run(void) __banked {
	u8 choice = 0, key;
	for (;;) {
		selected = choice;
		frame("LEADERLOMANIA 6000");
		item(24, "KAMPAGNE", 0);
		item(38, "EDITOR", 1);
		item(52, "SCHWIERIGKEIT:       ", 2);
		text(138, 52, level_names[setup.level]);
		item(66, "NETZWERK", 3);
		center(90, "(W/S) WAEHLEN   (ENTER) OK");
		key = wait_key();
		choose(key, 4);
		choice = selected;
		if (choice == 2 && (key == K_A || key == K_LEFT))
			setup.level = setup.level ? setup.level - 1 : LEVEL_HARD;
		if (choice == 2 && (key == K_D || key == K_RIGHT || key == K_ENTER))
			setup.level = setup.level == LEVEL_HARD ? LEVEL_EASY : setup.level + 1;
		if (key != K_ENTER) continue;
		if (choice == 0 && campaign()) break;
		if (choice == 1 && editor()) break;
		if (choice == 3) {
			frame("NETZWERK");
			center(40, "NOCH NICHT IMPLEMENTIERT");
			notice();
		}
	}
	/* the Enter that started the game must not click in it */
	held_key = K_ENTER;
	key_released = 0;
	key_pending = 0;
}
