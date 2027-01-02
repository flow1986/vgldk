/* Main menu (bank 2). */
#ifdef __SDCC
#pragma bank 2
#endif
#include "ui.h"
#include "campaign.h"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

static const char terrain_codes[] = "WFEGDS";  /* index = terrain */
static const char *const level_names[] = {"LEICHT", "MITTEL", "SCHWER"};

static u8 selected;  /* row of the current menu */
static u8 difficulty_save_warning;
#define IDLE 0xff

#ifdef __EMSCRIPTEN__
enum {
	TOUCH_NONE,
	TOUCH_MAIN,
	TOUCH_CHOICE,
	TOUCH_ISLAND,
	TOUCH_EDITOR_ISLAND,
	TOUCH_EDITOR_SETTINGS,
	TOUCH_NOTICE
};
static u8 touch_mode;
static void touch_begin(u8 mode) { touch_mode = mode; }
#else
#define touch_begin(mode) ((void)0)
#endif

/* build_play_image.py puts the time stamp of the BIN here */
#ifdef __EMSCRIPTEN__
static const char version[] = "VERSION BROWSER";
#else
static const char version[] = "VERSION @@@@@@@@-@@@@@@";
#endif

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
	if ((key == K_A || key == K_D || (menu_people_setting &&
	    (key == K_W || key == K_S || key == K_FAST_W || key == K_FAST_S))) &&
	    ++repeat_count >=
#ifdef __EMSCRIPTEN__
	    25) {
		repeat_count = 18;
#else
	    600) {
		repeat_count = 450;
#endif
		return key;
	}
	return 0;
}

u8 wait_key(void) __banked {
	u8 key;
	present(0, 100);
	while (!(key = next_key())) {
		g.rng++;  /* every game is different */
#ifdef __EMSCRIPTEN__
		emscripten_sleep(16);
#endif
	}
#ifdef __EMSCRIPTEN__
	touch_mode = TOUCH_NONE;
#endif
	return key;
}

#ifdef __EMSCRIPTEN__
static void touch_queue(u8 key) {
	key_pending = key;
}

u8 web_menu_touch(int x, int y) {
	if (touch_mode == TOUCH_NONE) return 0;
	if (touch_mode == TOUCH_MAIN && x >= 60 && x < 180 &&
	    y >= 20 && y < 74) {
		u8 row = (y - 22) / 14;
		if (row < 4) {
			selected = row;
			touch_queue(row == 2 ? (x < 136 ? K_A : K_D) : K_ENTER);
		}
	} else if (touch_mode == TOUCH_CHOICE && y >= 34 && y < 66) {
		u8 row = (y - 38) / 16;
		if (row < 2) {
			selected = row;
			touch_queue(K_ENTER);
		}
	} else if ((touch_mode == TOUCH_ISLAND ||
		    touch_mode == TOUCH_EDITOR_ISLAND) && y >= 78 && y < 100) {
		if (y < 89) touch_queue(x < 120 ? K_A : K_D);
		else touch_queue(x < 120 ? K_ENTER : K_ESCAPE);
	} else if (touch_mode == TOUCH_ISLAND && y >= 56 && y < 65) {
		touch_queue(x >= 168 ? K_W : x >= 144 ? K_S : K_W);
	} else if (touch_mode == TOUCH_EDITOR_SETTINGS && y >= 26 && y < 55) {
		u8 row = y < 42 ? 0 : 1;
		selected = row;
		touch_queue(x >= 160 ? K_D : x >= 132 && x < 144 ? K_A :
			    x >= 144 && x < 160 ? (x < 152 ? K_A : K_D) : K_NAMES);
	} else if ((touch_mode == TOUCH_EDITOR_SETTINGS ||
		    touch_mode == TOUCH_NOTICE) && y >= 88) {
		touch_queue(x < 120 ? K_ENTER : K_ESCAPE);
	} else {
		return 1;
	}
	return 1;
}

#endif

static void choose(u8 key, u8 count) {
	if (key == K_W || key == K_UP) selected = selected ? selected - 1 : count - 1;
	else if (key == K_S || key == K_DOWN) selected = selected + 1 == count ? 0 : selected + 1;
}

/* Waits until Enter or Esc. */
static void notice(void) {
	u8 key;
	center(90, "(ENTER) ZURUECK");
	touch_begin(TOUCH_NOTICE);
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
#ifdef __EMSCRIPTEN__
	glyph(148, 58, '-');
	glyph(172, 58, '+');
#endif
	text(104, 66, "STARTEPOCHE:");
	number2(156, 66, setup.epoch);
}

#define SAY_LOST 5          /* behind the SAVE_... messages */

static campaign_t camp;

static u8 open_islands(void) {
	return 3 - (camp.done & 1) - (camp.done >> 1 & 1) - (camp.done >> 2 & 1);
}

/* The next island not yet won; step 2 goes backwards. */
static u8 next_island(u8 island, u8 step) {
	do {
		island += step;
		if (island >= 3) island -= 3;
	} while (camp.done & (1 << island));
	return island;
}

static void load_island(u8 island) {
	const u8 *packed = islands[(u8)((camp.epoch - 1) * 3 + island)];
	u8 i;
	for (i = 0; i < FIELDS / 2; i++) {
		setup.terrain[(u8)(i * 2)] = packed[i] >> 4;
		setup.terrain[(u8)(i * 2 + 1)] = packed[i] & 15;
	}
}

static const char *const messages[] = {
	"GESPEICHERT", "KEIN DOK: NEUE DATEI BEIM SPEICHERN",
	"STAND VERAENDERT: KEIN SPEICHERN", "KEIN PLATZ: KEIN SPEICHERN",
	"SPEICHERN FEHLGESCHLAGEN", "VERLOREN: INSEL WIEDERHOLEN"
};

/* Island and people, then the start fields; 1 starts the game. */
static u8 campaign_islands(u8 message) {
	u8 island = 2, open, key;
	u16 most;
	if (camp.epoch > CAMPAIGN_EPOCHS) {
		frame("KAMPAGNE GEWONNEN!");
		center(40, "ALLE 24 INSELN EROBERT");
		if (message != IDLE) center(60, messages[message]);
		notice();
		return 0;
	}
	open = open_islands();
	island = next_island(island, 1);
	/* every other open island needs at least ten */
	most = camp.pool - (u8)((open - 1) * 10);
	setup.people = camp.pool / open;
	setup.epoch = camp.epoch;
	for (;;) {
		load_island(island);
		frame("KAMPAGNE: INSEL WAEHLEN");
		text(96, 16, "INSEL");
		number2(120, 16, island + 1);
		text(132, 16, "VON 3");
		if (message != IDLE) center(23, messages[message]);
		island_preview();
		text(104, 74, "VORRAT:");
		number3(136, 74, camp.pool);
		text(156, 74, "GEGNER:");
		glyph(186, 74, '1' + island);
		center(82, "(A/D) INSEL   (W/S) LEUTE");
		center(90, "(ENTER) OK   (ESC) MENUE");
		touch_begin(TOUCH_ISLAND);
		menu_people_setting = 1;
		key = wait_key();
		menu_people_setting = 0;
		if (key == K_ESCAPE) return 0;
		if (key == K_A || key == K_LEFT) island = next_island(island, 2);
		if (key == K_D || key == K_RIGHT) island = next_island(island, 1);
		if (key == K_W || key == K_FAST_W || key == K_UP) {
			u16 step = key == K_FAST_W ? 10 : 1;
			setup.people = setup.people + step > most ? most : setup.people + step;
		}
		if (key == K_S || key == K_FAST_S || key == K_DOWN) {
			u16 step = key == K_FAST_S ? 10 : 1;
			setup.people = setup.people > 10 + step ? setup.people - step : 10;
		}
		if (key != K_ENTER) continue;
		setup.custom = 1;
		setup.island = island;
		setup.opponents = island + 1;
		setup.ai_people = campaign_ai(setup.epoch, setup.people);
		if (place_starts()) {
			setup.campaign = 1;
			return 1;
		}
	}
}

/* Only a won island costs people and is saved. */
static u8 island_finished(void) {
	if (g.result != RESULT_WON) return SAY_LOST;
	camp.pool -= setup.people;
	camp.done |= 1 << setup.island;
	if (camp.done == 7) {
		camp.done = 0;
		if (++camp.epoch <= CAMPAIGN_EPOCHS) camp.pool += 100;
		if (camp.pool > PEOPLE_MAX) camp.pool = PEOPLE_MAX;
	}
	return save_write(&camp);
}

static u8 campaign(void) {
	campaign_t stored;
	u8 key, found, message = IDLE;
	found = save_read(&stored);
	if (found == SAVE_BROKEN) message = SAVE_DAMAGED;
	else if (doc_open() == NO_DOCUMENT) message = SAVE_NO_DOCUMENT;
	if (found == SAVE_FOUND) {
		selected = 0;
		for (;;) {
			frame("KAMPAGNE");
			text(68, 18, "SPIELSTAND: EPOCHE");
			number2(144, 18, stored.epoch);
			item(38, "WEITER", 0);
			item(54, "NEU", 1);
			center(74, "NEU UEBERSCHREIBT BEIM ERSTEN SIEG");
			center(90, "(ENTER) OK   (ESC) ZURUECK");
			touch_begin(TOUCH_CHOICE);
			key = wait_key();
			if (key == K_ESCAPE) return 0;
			if (key == K_ENTER) break;
			choose(key, 2);
		}
		if (!selected) {
			camp = stored;
			return campaign_islands(IDLE);
		}
	}
	camp.epoch = 1;
	camp.done = 0;
	camp.pool = START_PEOPLE;
	return campaign_islands(message);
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
		touch_begin(TOUCH_EDITOR_ISLAND);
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
#ifdef __EMSCRIPTEN__
			glyph(136, 30, '-');
			glyph(164, 30, '+');
#endif
			item(48, "KI-GEGNER:       ", 1);
			number2(146, 48, setup.opponents);
#ifdef __EMSCRIPTEN__
			glyph(136, 48, '-');
			glyph(164, 48, '+');
#endif
			center(74, "(W/S) ZEILE   (A/D) WERT");
			center(90, "(ENTER) WEITER  (ESC) ZURUECK");
			touch_begin(TOUCH_EDITOR_SETTINGS);
			key = wait_key();
			if (key == K_ESCAPE) break;
			if (key == K_ENTER) {
				setup.custom = 1;
				setup.campaign = 0;
				setup.ai_people = setup.people;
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

static void main_menu(void) {
	u8 choice = 0, key;
	for (;;) {
		selected = choice;
		frame("LEADERLOMANIA 6000");
		text(4, 4, "(W/S) WAEHLEN");
		text(188, 4, "(ENTER) OK");
		center(12, version);
		item(24, "KAMPAGNE", 0);
		item(38, "EDITOR", 1);
		item(52, "SCHWIERIGKEIT:       ", 2);
		text(138, 52, level_names[setup.level]);
#ifdef __EMSCRIPTEN__
		glyph(132, 52, '-');
		glyph(166, 52, '+');
#endif
		item(66, "NETZWERK", 3);
		menu_buildings();
		center(76, difficulty_save_warning ?
			"SCHWIERIGKEIT NICHT GESPEICHERT" : "MADE BY FLOW86 AND GITHUB COPILOT");
		center(83, "DANKE: HOTKEYMUC, KRESP0 UND ALLE");
		center(90, "VGLDK-MITWIRKENDEN - STIMME: THORSTEN");
		touch_begin(TOUCH_MAIN);
		key = wait_key();
		choose(key, 4);
		choice = selected;
		if (choice == 2 && (key == K_A || key == K_LEFT)) {
			setup.level = setup.level ? setup.level - 1 : LEVEL_HARD;
			difficulty_save_warning = difficulty_write(setup.level) != SAVE_OK;
		}
		if (choice == 2 && (key == K_D || key == K_RIGHT || key == K_ENTER)) {
			setup.level = setup.level == LEVEL_HARD ? LEVEL_EASY : setup.level + 1;
			difficulty_save_warning = difficulty_write(setup.level) != SAVE_OK;
		}
		if (key != K_ENTER) continue;
		if (choice == 0 && campaign()) break;
		if (choice == 1 && editor()) break;
		if (choice == 3) {
			frame("NETZWERK");
			center(40, "NOCH NICHT IMPLEMENTIERT");
			notice();
		}
	}
}

void menu_run(void) __banked {
	u8 started = 0;
	u8 stored_level = difficulty_read();
	if (stored_level <= LEVEL_HARD) setup.level = stored_level;
	if (setup.campaign && g.result) {
		setup.campaign = 0;
		started = campaign_islands(island_finished());
	}
	if (!started) main_menu();
	/* the Enter that started the game must not click in it */
	held_key = K_ENTER;
	key_released = 0;
	key_pending = 0;
}
