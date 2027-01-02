/* Input handling (bank 1). Only game_command() changes the game. */
#ifdef __SDCC
#pragma bank 1
#endif
#include "ui.h"

void ui_init(void) __banked {
	u8 i;
	u8 *p = (u8 *)&ui;
	for (i = 0; i < sizeof(ui_t); i++) p[i] = 0;
	/* the player's start field */
	for (i = 0; i < FIELDS; i++)
		if (g.castle[i].owner == PLAYER) break;
	ui.sector = i < FIELDS ? i : 0;
	ui.target = NOBODY;
	ui.recipe = ui.forget_pending = 0;
	ui.cursor_speed = 2;
	ui.speed = 1;
	ui.cursor_x = 8 + (ui.sector & 3) * 9;
	ui.cursor_y = 16 + (ui.sector >> 2) * 9;
}

static void report(u8 message) {
	ui.message = message;
	ui.message_time = message ? MESSAGE_LOOPS : 0;
	if (message == MSG_NO_RESOURCES) g.events |= 1UL << EV_NO_RESOURCES;
	else if (message == MSG_NO_PEOPLE) g.events |= 1UL << EV_NO_PEOPLE;
	else if (message == MSG_NO_BUILDING || message == MSG_NEEDS_LAB)
		g.events |= 1UL << EV_BUILDING_REQUIRED;
	else if (message == MSG_FULL) g.events |= 1UL << EV_NO_SPACE;
	else if (message == MSG_NO_DESIGN || message == MSG_NOT_POSSIBLE)
		g.events |= 1UL << EV_UNAVAILABLE;
}

static u8 command(u8 cmd, u8 arg) {
	u8 result = game_command(PLAYER, cmd, ui.sector, arg);
	report(result);
	return result;
}

static void open_screen(u8 screen) {
	ui.screen = screen;
	ui.item = 0;
	ui.slot = 0;
	ui.target = NOBODY;
	ui.recipe = ui.forget_pending = 0;
	report(MSG_OK);
	if (screen == SCREEN_ARMY && g.castle[ui.sector].owner != PLAYER)
		report(MSG_NO_CASTLE);
}

static u8 researched(const castle_t *c, u8 design) {
	return (c->designs >> design) & 1;
}

/* Menus must not reveal anything that is not possible yet. */
u8 item_visible(u8 item) __banked {
	castle_t *c = &g.castle[ui.sector];
	u8 own = c->owner == PLAYER;
	if (ui.screen == SCREEN_RESOURCES)
		return (own && c->stock[item]) || (item < R_ERZ ?
			deposit_get(ui.sector, item) != 0 : own && minable(ui.sector, item));
	if (ui.screen == SCREEN_OVERVIEW || ui.screen == SCREEN_MOVE) return 1;
	if (ui.screen == SCREEN_ALLIANCE) return party_alive(item + 1);
	if (!own) return 0;
	switch (ui.screen) {
	case SCREEN_BUILD:
		item++;
		return c->build_plan == item || (!c->health[item] && c->epoch >= 3 + item);
	case SCREEN_RESEARCH:
		return item == c->research_plan || design_check(ui.sector, item) == MSG_OK;
	case SCREEN_ARMY:
		/* weapons before epoch 5 can be paid from stock without a factory */
		return !item || g.troops[ui.sector][PLAYER][item] || c->armory[item - 1] ||
			(troop_epoch(item) < 5 && researched(c, design_of_troop(item)));
	case SCREEN_DEFENSE:
		return obtainable(ui.sector, item * 5 + DESIGN_DEF, c->def_stock[item]);
	case SCREEN_REPAIR: {
		u8 k;
		if (!c->health[item] || c->health[item] >= building_max[item]) return 0;
		for (k = 0; k < 3; k++)
			if (obtainable(ui.sector, k * 5 + DESIGN_SHIELD, c->shield_stock[k]))
				return 1;
		return 0;
	}
	case SCREEN_FACTORY:
		if (!c->health[B_FACTORY]) return 0;
		return item == c->product || (design_epoch(item) >= 5 &&
			researched(c, item) && recipe_possible(ui.sector,
			design_item(item)->recipe[(c->recipe_b >> item) & 1]));
	}
	return researched(c, item);     /* blueprints */
}

u8 resource_page_start(void) __banked {
	u8 i, count = 0;
	if (ui.item == NO_ITEM) return 0;
	for (i = 0; i < ui.item; i++)
		if (item_visible(i)) count++;
	return count >= 8 ? 8 : 0;
}

static void next_slot(void) {
	castle_t *c = &g.castle[ui.sector];
	u8 i;
	for (i = 0; i < SLOTS; i++) {
		ui.slot = (ui.slot + 1) & (SLOTS - 1);
		if (c->health[ui.slot >> 1]) return;
	}
}

static void step_item(u8 back) {
	u8 n = item_count(), i = ui.item, k;
	for (k = 0; k < n; k++) {
		if (back) i = i && i < n ? i - 1 : n - 1;
		else i = i + 1 < n ? i + 1 : 0;
		if (item_visible(i)) {
			ui.item = i;
			return;
		}
	}
	ui.item = NO_ITEM;
}

void ui_fix_item(void) __banked {
	if (ui.item == NO_ITEM || !item_visible(ui.item)) step_item(0);
	/* the selected building may have been destroyed */
	if (!g.castle[ui.sector].health[ui.slot >> 1]) ui.slot = 0;
}

static void next_item(void) {
	step_item(0);
	ui.forget_pending = 0;
	report(MSG_OK);
}

static void previous_item(void) {
	step_item(1);
	ui.forget_pending = 0;
	report(MSG_OK);
}

/* The active field follows the troops, so they can be led on right away. */
static void send_troops(void) {
	u8 flying = g.rocket_time;
	if (ui.target == NOBODY) {
		report(MSG_BAD_TARGET);
		return;
	}
	if (command(CMD_MOVE, ui.target) != MSG_OK) return;
	/* a launched rocket takes no troops with it */
	if (g.rocket_time == flying) ui.sector = ui.target;
	ui.target = NOBODY;
}

static void select_sector(u8 sector) {
	ui.forget_pending = 0;
	if (g.field[sector].terrain == TERRAIN_WATER) {
		report(MSG_WATER);
		return;
	}
	if (ui.screen == SCREEN_MOVE && sector == ui.target) {
		send_troops();
		return;
	}
	if (ui.screen == SCREEN_MOVE && sector != ui.sector) ui.target = sector;
	else {
		ui.sector = sector;
		ui.target = NOBODY;
	}
	report(MSG_OK);
}

static void adjust(u8 add) {
	castle_t *c = &g.castle[ui.sector];
	/* defenders can be recalled even with an empty store */
	if (ui.item == NO_ITEM && (add || ui.screen != SCREEN_DEFENSE)) return;
	/* "more people" without a plan starts the one on screen */
	if (add && c->owner == PLAYER &&
	    ((ui.screen == SCREEN_BUILD && c->build_plan == NO_PLAN) ||
	     (ui.screen == SCREEN_RESEARCH && c->research_plan == NO_PLAN))) {
		if (command(ui.screen == SCREEN_BUILD ? CMD_BUILD_PLAN : CMD_RESEARCH_PLAN,
			    ui.screen == SCREEN_BUILD ? ui.item + 1 :
			    ui.item | (ui.recipe ? RECIPE_B : 0)) != MSG_OK)
			return;
	}
	switch (ui.screen) {
	case SCREEN_BUILD:
		command(add ? CMD_JOB_ADD : CMD_JOB_SUB, JOB_BUILD);
		break;
	case SCREEN_RESEARCH:
		command(add ? CMD_JOB_ADD : CMD_JOB_SUB, JOB_RESEARCH);
		break;
	case SCREEN_RESOURCES:
		command(add ? CMD_JOB_ADD : CMD_JOB_SUB, JOB_MINE + ui.item);
		break;
	case SCREEN_ARMY:
		command(add ? CMD_DEPLOY : CMD_RECALL, ui.item);
		break;
	case SCREEN_DEFENSE:
		command(add ? CMD_DEFEND : CMD_UNDEFEND,
			add ? ui.slot | (ui.item << 3) : ui.slot);
		break;
	case SCREEN_FACTORY:
		command(add ? CMD_JOB_ADD : CMD_JOB_SUB, JOB_FACTORY);
		break;
	case SCREEN_REPAIR:
		if (add) command(CMD_REPAIR, ui.item);
		break;
	case SCREEN_ALLIANCE:
		ui.unit = ui.item + 1;          /* for the countdown in the message */
		if (add) command(CMD_ALLY, ui.item + 1);
		else command(CMD_BREAK, 0);
		break;
	}
}

static void toggle_plan(void) {
	if (ui.item == NO_ITEM) return;
	if (ui.screen == SCREEN_BUILD) command(CMD_BUILD_PLAN, ui.item + 1);
	else if (ui.screen == SCREEN_RESEARCH)
		command(CMD_RESEARCH_PLAN, ui.item | (ui.recipe ? RECIPE_B : 0));
	else if (ui.screen == SCREEN_FACTORY) command(CMD_PRODUCT, ui.item);
	else if (ui.screen == SCREEN_BLUEPRINTS) {
		if (!ui.forget_pending) ui.forget_pending = 1;
		else {
			ui.forget_pending = 0;
			command(CMD_FORGET, ui.item);
		}
	}
}

static void order_amount(u8 add) {
	if (ui.screen == SCREEN_FACTORY) command(add ? CMD_AMOUNT_ADD : CMD_AMOUNT_SUB, 0);
}

static u8 show_troop(u8 row, u8 party) {
	u8 t, n = 0;
	for (t = 0; t < TROOP_TYPES; t++) {
		if (!g.troops[ui.sector][party][t]) continue;
		if (n++ == row) {
			ui.unit = t;
			ui.message = MSG_UNIT;
			ui.message_time = MESSAGE_LOOPS;
			break;
		}
	}
	return n;
}

/* The right column lists the other parties one after another. */
static void show_other(u8 row) {
	u8 p, n;
	for (p = 1; p < PARTIES; p++) {
		n = show_troop(row, p);
		if (n > row) return;
		row -= n;
	}
}

static void click(void) {
	u8 x = ui.cursor_x, y = ui.cursor_y, entry, s = ui.screen;
#ifdef __EMSCRIPTEN__
	if (y < 10 && s == SCREEN_OVERVIEW && x >= 52 && x < 68) {
		ui.names ^= 1;
	} else if (y < 10 && x >= 188 && x < 210) {
		ui.cursor_speed = ui.cursor_speed == 3 ? 1 : ui.cursor_speed + 1;
	} else if (y < 10 && x >= 212 && x < 236) {
		if (!g.rocket_time) ui.speed = ui.speed == 3 ? 0 : ui.speed + 1;
	} else if (y >= 90 && x >= 216 && x < 232) {
		power_off();
	} else if (y >= 90 && ((x >= 188 && x < 212) || (x >= 28 && x < 40))) {
		open_screen(SCREEN_OVERVIEW);
	} else
#endif
	if (g.asking != NOBODY && y >= 92 && x >= 56 && x < 124) {
		command(CMD_ANSWER, x < 88);
	} else if (x >= 4 && x < 40 && y >= 12 && y < 48) {
		select_sector(((y - 12) / 9) * 4 + (x - 4) / 9);
	} else if (x >= 188 && y >= 12 && y < 92) {
		open_screen((y - 12) / 8 + 1);
	} else if (s == SCREEN_OVERVIEW) {
		if (y >= 12 && y < 93 && x >= 44 && x < 85)
			show_troop((y - 12) / 9, PLAYER);
		else if (y >= 12 && y < 93 && x >= 136 && x < 177)
			show_other((y - 12) / 9);
	} else if (s == SCREEN_RESOURCES) {
		if (x >= 48 && x < 182 && y >= 32 && y < 76) {
			u8 i;
			entry = resource_page_start() + (y - 32) / 11 + (x >= 114 ? 4 : 0);
			/* the list shows only visible resources */
			for (i = 0; i < RES_COUNT; i++) {
				if (!item_visible(i)) continue;
				if (!entry--) {
#ifdef __EMSCRIPTEN__
					u8 column = x >= 114 ? 116 : 50;
#endif
					ui.item = i;
#ifdef __EMSCRIPTEN__
					if (i >= R_ERZ && x >= column + 40 && x < column + 48)
						adjust(0);
					else if (i >= R_ERZ && x >= column + 48 && x < column + 56)
						adjust(1);
#endif
					break;
				}
			}
		}
	} else if (y >= 23 && y < 34 && s != SCREEN_MOVE) {
		if (x >= 48 && x < 69) previous_item();
		else if (x >= 122 && x < 144) next_item();
	} else if (y >= 71 && y < 83) {
		if (x >= 50 && x < 111 && s != SCREEN_MOVE) adjust(0);
		else if (x >= 118 && x < 180) adjust(1);
	} else if (s == SCREEN_ARMY && y >= 49 && y < 59 && x >= 50 && x < 150) {
		command(CMD_RECALL_ALL, 0);
	} else if (s == SCREEN_FACTORY && y >= 60 && y < 70 && x >= 50 && x < 126) {
		if (x < 70) order_amount(0);
		else if (x < 90) order_amount(1);
		else toggle_plan();
	} else if (s == SCREEN_DEFENSE && y >= 57 && y < 69 && x >= 50 && x < 90) {
		next_slot();
	} else if ((s == SCREEN_BUILD || s == SCREEN_RESEARCH || s == SCREEN_BLUEPRINTS) &&
		   y >= 59 && y < 69 && x >= 50 && x < 150) {
		toggle_plan();
	} else if (s == SCREEN_RESEARCH && y >= 59 && y < 69 && x >= 156 && x < 184) {
		toggle_plan();
	} else if (s == SCREEN_RESEARCH && y >= 46 && y < 69 && x >= 148 && x < 184) {
		ui.recipe ^= 1;
	}
}

void ui_key(u8 key) __banked {
	u8 i;
	/* key timing makes every game different */
	g.rng += g.steps + key;
	if (key >= K_UP && key <= K_RIGHT) {
		cursor_toggle();
		if (key == K_UP && ui.cursor_y >= 4) ui.cursor_y -= 4;
		if (key == K_DOWN && ui.cursor_y < 92) ui.cursor_y += 4;
		if (key == K_LEFT && ui.cursor_x >= 4) ui.cursor_x -= 4;
		if (key == K_RIGHT && ui.cursor_x < 232) ui.cursor_x += 4;
		cursor_toggle();
		return;
	}
	if (g.result) {
		if (key != K_ENTER) return;
		menu_run();
		ui_init();
	}
	else if (key == K_ENTER) click();
	/* J and N answer a request (they are "previous" and "names" otherwise) */
	else if (g.asking != NOBODY && (key == K_PREV || key == K_NAMES))
		command(CMD_ANSWER, key == K_PREV);
	else if (key == K_ALLIANCE) open_screen(SCREEN_ALLIANCE);
	else if (key == K_ESCAPE) open_screen(SCREEN_OVERVIEW);
	else if (key >= K_BUILD && key <= K_MOVE) open_screen(key - K_BUILD + 1);
	else if (key == K_DEFENSE) open_screen(SCREEN_DEFENSE);
	else if (key == K_REPAIR) open_screen(SCREEN_REPAIR);
	else if (key == K_FACTORY) open_screen(SCREEN_FACTORY);
	else if (key == K_BLUEPRINTS) open_screen(SCREEN_BLUEPRINTS);
	else if (key == K_SPEED) {
		if (!g.rocket_time) ui.speed = ui.speed == 3 ? 0 : ui.speed + 1;
	}
	else if (key == K_CURSOR_SPEED)
		ui.cursor_speed = ui.cursor_speed == 3 ? 1 : ui.cursor_speed + 1;
	else if (key == K_RECALL_ALL && ui.screen == SCREEN_ARMY) command(CMD_RECALL_ALL, 0);
	else if (key == K_SLOT && ui.screen == SCREEN_DEFENSE) next_slot();
	else if (key == K_SLOT && ui.screen == SCREEN_RESEARCH) ui.recipe ^= 1;
	else if (key == K_NAMES && ui.screen == SCREEN_OVERVIEW) ui.names ^= 1;
	else if (key == K_W || key == K_S) {
		/* vertical lists: W/S choose, A/D act */
		if (ui.screen == SCREEN_RESOURCES || ui.screen == SCREEN_ALLIANCE) {
			if (key == K_W) previous_item(); else next_item();
		} else adjust(key == K_W);
	} else if (key == K_A || key == K_D) {
		if (ui.screen == SCREEN_RESOURCES || ui.screen == SCREEN_ALLIANCE)
			adjust(key == K_D);
		else if (key == K_A) previous_item(); else next_item();
	}
	else if (key == K_NEXT) next_item();
	else if (key == K_PREV) previous_item();
	else if (key == K_PLUS || key == K_MINUS) {
		if (ui.screen == SCREEN_FACTORY) order_amount(key == K_PLUS);
		else adjust(key == K_PLUS);
	}
	else if (key == K_PLAN) toggle_plan();
	else if (key >= K_FAST_W && key <= K_FAST_D) {
		for (i = 0; i < 10; i++) {
			adjust(key == K_FAST_W || key == K_FAST_D);
			if (ui.message != MSG_OK) break;
		}
	}
	else return;
	redraw();
}
