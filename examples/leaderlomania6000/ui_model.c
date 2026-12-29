#include "ui_model.h"

ui_state ui;

ui_byte ui_is_land(ui_byte sector) {
	static const ui_byte land[16] = {
		1, 1, 1, 1, 1, 0, 1, 0, 0, 1, 1, 1, 0, 0, 1, 1
	};
	return sector < 16 && land[sector];
}

static ui_byte item_count(void) {
	return ui.screen == UI_DEFENSE ? 3 : ui.screen == UI_BUILD || ui.screen == UI_REPAIR ? 4 :
		ui.screen == UI_RESEARCH || ui.screen == UI_FACTORY || ui.screen == UI_BLUEPRINTS ? UI_RESEARCH_TYPES :
		ui.screen == UI_RESOURCES ? UI_RESOURCES_COUNT : UI_TYPES;
}

static void save_base(ui_byte sector) {
	ui_byte i;
	ui_base *base = &ui.bases[sector];
	base->free_people = ui.free_people;
	base->builders = ui.builders;
	base->researchers = ui.researchers;
	for (i = 0; i < UI_RESOURCES_COUNT; i++) base->gatherers[i] = ui.gatherers[i];
	for (i = 0; i < UI_TYPES; i++) base->weapons[i] = ui.weapons[i];
	base->build_plan = ui.build_plan; base->research_plan = ui.research_plan;
	base->build_time = ui.build_time; base->research_time = ui.research_time;
	base->buildings = ui.buildings; base->shields = ui.shields;
	base->wood = ui.wood;
	for (i = 0; i < 3; i++) base->defenders[i] = ui.defenders[i];
	for (i = 0; i < 4; i++) base->health[i] = ui.health[i];
	base->extra = ui.extra;
}

static void load_base(ui_byte sector) {
	ui_byte i;
	ui_base *base = &ui.bases[sector];
	ui.free_people = base->free_people;
	ui.builders = base->builders;
	ui.researchers = base->researchers;
	for (i = 0; i < UI_RESOURCES_COUNT; i++) ui.gatherers[i] = base->gatherers[i];
	for (i = 0; i < UI_TYPES; i++) ui.weapons[i] = base->weapons[i];
	ui.build_plan = base->build_plan; ui.research_plan = base->research_plan;
	ui.build_time = base->build_time; ui.research_time = base->research_time;
	ui.buildings = base->buildings; ui.shields = base->shields;
	ui.wood = base->wood;
	for (i = 0; i < 3; i++) ui.defenders[i] = base->defenders[i];
	for (i = 0; i < 4; i++) ui.health[i] = base->health[i];
	ui.extra = base->extra;
}

void ui_init(void) {
	ui_byte i, sector;
	ui_base empty = {0};
	ui_extra empty_extra = {0};
	ui.screen = UI_OVERVIEW;
	ui.sector = ui.item = ui.message = ui.target = 0;
	ui.free_people = 75;
	ui.builders = ui.researchers = 0;
	ui.build_plan = ui.research_plan = 0;
	ui.build_time = ui.research_time = ui.names = ui.allies = ui.enemy_allies = 0;
	ui.buildings = 1;
	ui.speed = 1; ui.blink = 0; ui.cursor_speed = 1;
	ui.slot = 0;
	ui.extra = empty_extra;
	ui.extra.designs = 7;
	ui.extra.amount = 1;
	for (i = 0; i < 3; i++) ui.extra.defense_stock[i] = 3;
	ui.shields = 3; ui.wood = 12;
	for (i = 0; i < 3; i++) ui.defenders[i] = 0;
	for (i = 0; i < 4; i++) ui.health[i] = i == 0 ? 70 : 0;
	for (sector = 0; sector < 16; sector++) {
		ui.bases[sector] = empty;
		ui.castle_time[sector] = 0;
	}
	for (i = 0; i < UI_RESOURCES_COUNT; i++)
		ui.gatherers[i] = 0;
	for (i = 0; i < UI_TYPES; i++) {
		ui.weapons[i] = i == 0 ? 70 : i < 3 ? 5 - i : 0;
		for (sector = 0; sector < 16; sector++) ui.troops[sector][i] = 0;
		ui.troops[0][i] = i < 3 ? 3 - i : 1;
	}
}

void ui_open(ui_byte screen) {
	if (screen > UI_BLUEPRINTS) return;
	ui.screen = screen;
	ui.item = screen == UI_FACTORY && ui.extra.product ? ui.extra.product - 1 : 0;
	ui.target = ui.sector;
	ui.message = UI_OK;
}

void ui_next_item(void) {
	if (ui.screen == UI_OVERVIEW) return;
	if (ui.screen == UI_FACTORY && ui.extra.product) { ui.message = UI_BUSY; return; }
	ui.item++;
	if (ui.item >= item_count()) ui.item = 0;
	ui.message = UI_OK;
}

void ui_previous_item(void) {
	if (ui.screen == UI_OVERVIEW) return;
	if (ui.screen == UI_FACTORY && ui.extra.product) { ui.message = UI_BUSY; return; }
	if (ui.item) ui.item--;
	else ui.item = item_count() - 1;
	ui.message = UI_OK;
}

void ui_select_sector(ui_byte sector) {
	if (sector >= 16) return;
	if (!ui_is_land(sector)) {
		if (ui.screen == UI_MOVE) ui.target = 255;
		ui.message = UI_WATER;
		return;
	}
	if (ui.screen == UI_MOVE) ui.target = sector;
	else {
		save_base(ui.sector);
		ui.sector = sector;
		load_base(sector);
		if (ui.screen == UI_FACTORY)
			ui.item = ui.extra.product ? ui.extra.product - 1 : 0;
	}
	ui.message = UI_PREVIEW;
}

void ui_adjust(ui_byte add) {
	ui_byte *count, i, any;
	unsigned int total;
	ui.message = UI_OK;
	if (ui.screen == UI_MOVE) {
		if (!add) return;
		if (!ui_is_land(ui.target) ||
		    !((ui.target + 4 == ui.sector) || (ui.sector + 4 == ui.target) ||
		      ((ui.target >> 2) == (ui.sector >> 2) &&
		       (ui.target + 1 == ui.sector || ui.sector + 1 == ui.target))))
			ui.message = UI_BAD_TARGET;
		else {
			any = 0;
			for (i = 0; i < UI_TYPES; i++) {
				if (ui.troops[ui.sector][i]) any = 1;
				if ((unsigned int)ui.troops[ui.sector][i] +
				    ui.troops[ui.target][i] > 99) {
					ui.message = UI_FULL;
					return;
				}
			}
			if (!any) { ui.message = UI_NO_TROOPS; return; }
			for (i = 0; i < UI_TYPES; i++) {
				ui.troops[ui.target][i] += ui.troops[ui.sector][i];
				ui.troops[ui.sector][i] = 0;
			}
			if (ui.target != 15 && !(ui.bases[ui.target].buildings & 1) &&
			    !ui.castle_time[ui.target]) ui.castle_time[ui.target] = 20;
			ui.message = UI_PREVIEW;
		}
		return;
	}
	if (!(ui.buildings & 1) && ui.screen != UI_OVERVIEW) {
		ui.message = UI_NO_BASE;
		return;
	}
	if (ui.screen == UI_DEFENSE) {
		if (add) {
			if (!(ui.buildings & (1u << (ui.slot >> 1)))) ui.message = UI_NO_BUILDING;
			else if (ui.extra.slots[ui.slot]) ui.message = UI_FULL;
			else if (!ui.free_people) ui.message = UI_NO_PEOPLE;
			else if (!ui.extra.defense_stock[ui.item]) ui.message = UI_NO_WEAPON;
			else {
				ui.free_people--; ui.defenders[ui.item]++;
				ui.extra.defense_stock[ui.item]--;
				ui.extra.slots[ui.slot] = ui.item + 1;
			}
		} else if (!ui.extra.slots[ui.slot]) ui.message = UI_SLOT_EMPTY;
		else {
			i = ui.extra.slots[ui.slot] - 1;
			if (ui.free_people == 999 || ui.extra.defense_stock[i] == 99) ui.message = UI_FULL;
			else {
				ui.defenders[i]--; ui.free_people++;
				ui.extra.defense_stock[i]++;
				ui.extra.slots[ui.slot] = 0;
			}
		}
		return;
	}
	if (ui.screen == UI_REPAIR) {
		if (!add) return;
		if (!(ui.buildings & (1u << ui.item)) || ui.health[ui.item] == 99)
			ui.message = UI_ALREADY_BUILT;
		else if (!ui.shields || !ui.wood) ui.message = UI_NO_SUPPLIES;
		else {
			ui.shields--; ui.wood--;
			ui.health[ui.item] = ui.health[ui.item] > 89 ? 99 : ui.health[ui.item] + 10;
			ui.message = UI_PREVIEW;
		}
		return;
	}
	if (ui.screen == UI_ARMY) {
		if (add) {
			if (!ui.free_people) ui.message = UI_NO_PEOPLE;
			else if (!ui.weapons[ui.item]) ui.message = UI_NO_WEAPON;
			else if (ui.troops[ui.sector][ui.item] == 99) ui.message = UI_FULL;
			else {
				ui.free_people--;
				ui.weapons[ui.item]--;
				ui.troops[ui.sector][ui.item]++;
			}
		} else {
			if (!ui.troops[ui.sector][ui.item]) ui.message = UI_NO_TROOPS;
			else {
				total = ui.free_people + ui.builders + ui.researchers + ui.extra.workers;
				for (i = 0; i < 3; i++) total += ui.defenders[i];
				for (i = 0; i < UI_RESOURCES_COUNT; i++) total += ui.gatherers[i];
				if (total >= 999 || ui.weapons[ui.item] == 999) {
					ui.message = UI_FULL;
					return;
				}
				ui.troops[ui.sector][ui.item]--;
				ui.weapons[ui.item]++;
				ui.free_people++;
			}
		}
		return;
	}
	if (ui.screen == UI_FACTORY) count = &ui.extra.workers;
	else if (ui.screen == UI_BUILD) count = &ui.builders;
	else if (ui.screen == UI_RESEARCH) count = &ui.researchers;
	else if (ui.screen == UI_RESOURCES) count = &ui.gatherers[ui.item];
	else return;
	if (add) {
		if (!ui.free_people) ui.message = UI_NO_PEOPLE;
		else if (*count == 99) ui.message = UI_FULL;
		else { ui.free_people--; (*count)++; }
	} else {
		if (!*count) ui.message = UI_NO_PEOPLE;
		else if (ui.free_people == 999) ui.message = UI_FULL;
		else { (*count)--; ui.free_people++; }
	}
}

void ui_produce_weapon(void) {
	if (ui.screen != UI_ARMY) return;
	if (!(ui.buildings & 1)) ui.message = UI_NO_BASE;
	else if (ui.weapons[ui.item] == 999) ui.message = UI_FULL;
	else { ui.weapons[ui.item]++; ui.message = UI_PREVIEW; }
}

void ui_recall_all(void) {
	ui_byte i;
	unsigned int total, count, moved = 0;
	if (!(ui.buildings & 1)) { ui.message = UI_NO_BASE; return; }
	total = ui.free_people + ui.builders + ui.researchers + ui.extra.workers;
	for (i = 0; i < 3; i++) total += ui.defenders[i];
	for (i = 0; i < UI_RESOURCES_COUNT; i++) total += ui.gatherers[i];
	for (i = 0; i < UI_TYPES; i++) {
		count = ui.troops[ui.sector][i];
		if (count > 999 - total) count = 999 - total;
		if (count > 999 - ui.weapons[i]) count = 999 - ui.weapons[i];
		ui.troops[ui.sector][i] -= count;
		ui.weapons[i] += count;
		ui.free_people += count;
		total += count;
		moved += count;
	}
	ui.message = ui_sector_total(ui.sector) ? UI_FULL : moved ? UI_PREVIEW : UI_NO_TROOPS;
}

void ui_toggle_plan(void) {
	ui_byte *plan, *time;
	if (ui.screen == UI_FACTORY) {
		if (ui.extra.product) {
			ui.extra.product = ui.extra.time = 0;
			ui.free_people += ui.extra.workers;
			ui.extra.workers = 0;
			ui.message = UI_PREVIEW;
		} else if (!(ui.buildings & 4)) ui.message = UI_NO_FACTORY;
		else if (!(ui.extra.designs & (1u << ui.item))) ui.message = UI_NO_DESIGN;
		else if (!ui.extra.amount) ui.message = UI_NO_ORDER;
		else {
			ui.extra.product = ui.item + 1;
			ui.extra.time = 20;
			ui.message = UI_PREVIEW;
		}
		return;
	}
	if (ui.screen != UI_BUILD && ui.screen != UI_RESEARCH) return;
	if (!(ui.buildings & 1)) { ui.message = UI_NO_BASE; return; }
	if (ui.screen == UI_BUILD && (ui.buildings & (1u << ui.item))) {
		ui.message = UI_ALREADY_BUILT;
		return;
	}
	plan = ui.screen == UI_BUILD ? &ui.build_plan : &ui.research_plan;
	time = ui.screen == UI_BUILD ? &ui.build_time : &ui.research_time;
	*plan = *plan == ui.item + 1 ? 0 : ui.item + 1;
	*time = *plan ? 20 : 0;
	ui.message = UI_PREVIEW;
}

void ui_order_amount(ui_byte add) {
	ui.message = UI_OK;
	if (ui.extra.product) ui.message = UI_BUSY;
	else if (add && ui.extra.amount < 99) ui.extra.amount++;
	else if (!add && ui.extra.amount) ui.extra.amount--;
	else ui.message = UI_FULL;
}

void ui_next_slot(void) {
	ui.slot = (ui.slot + 1) & 7;
	ui.message = UI_OK;
}

static ui_byte advance(ui_byte *plan, ui_byte *time, ui_byte *workers) {
	ui_byte completed;
	if (!*plan || !*workers) return 0;
	if (*time > *workers) *time -= *workers;
	else {
		completed = *plan;
		*time = *plan = 0;
		ui.free_people += *workers;
		*workers = 0;
		return completed;
	}
	return 0;
}

void ui_tick(void) {
	ui_byte sector, selected = ui.sector, completed;
	unsigned int troops;
	save_base(selected);
	for (sector = 0; sector < 16; sector++) {
		ui.sector = sector;
		load_base(sector);
		troops = ui_sector_total(sector);
		if (ui.castle_time[sector] && troops) {
			if (ui.castle_time[sector] > troops) ui.castle_time[sector] -= troops;
			else {
				ui.castle_time[sector] = 0;
				ui.buildings |= 1;
				ui.health[0] = 99;
				completed = ui.message;
				ui_recall_all();
				if (sector != selected) ui.message = completed;
			}
		}
		completed = advance(&ui.build_plan, &ui.build_time, &ui.builders);
		if (completed) {
			ui.buildings |= 1u << (completed - 1);
			ui.health[completed - 1] = 99;
		}
		completed = advance(&ui.research_plan, &ui.research_time, &ui.researchers);
		if (completed) ui.extra.designs |= 1u << (completed - 1);
		if (completed == UI_RESEARCH_TYPES && ui.shields < 99) ui.shields++;
		if (ui.extra.product && ui.extra.workers) {
			if (ui.extra.time > ui.extra.workers) ui.extra.time -= ui.extra.workers;
			else if (!ui.wood) { if (sector == selected) ui.message = UI_NO_WOOD; }
			else {
				completed = ui.extra.product - 1;
				if ((completed < UI_TYPES && ui.weapons[completed] == 999) ||
				    (completed >= UI_TYPES && completed < UI_TYPES + 3 &&
				     ui.extra.defense_stock[completed - UI_TYPES] == 99) ||
				    (completed == UI_RESEARCH_TYPES - 1 && ui.shields == 99)) {
					if (sector == selected) ui.message = UI_FULL;
				} else {
					ui.wood--;
					if (completed < UI_TYPES) ui.weapons[completed]++;
					else if (completed < UI_TYPES + 3) ui.extra.defense_stock[completed - UI_TYPES]++;
					else ui.shields++;
					if (--ui.extra.amount) ui.extra.time = 20;
					else {
						ui.extra.product = ui.extra.time = 0;
						ui.free_people += ui.extra.workers;
						ui.extra.workers = 0;
					}
				}
			}
		}
		save_base(sector);
	}
	ui.sector = selected;
	load_base(selected);
}

void ui_toggle_ally(ui_byte party) {
	ui_byte bit;
	if (party >= 3) return;
	bit = 1u << party;
	if (ui.enemy_allies & bit) { ui.message = UI_ALLY_CONFLICT; return; }
	ui.allies ^= bit;
	ui.message = UI_PREVIEW;
}

void ui_toggle_enemy_ally(ui_byte party) {
	ui_byte bit;
	if (party >= 3) return;
	bit = 1u << party;
	if (ui.allies & bit) { ui.message = UI_ALLY_CONFLICT; return; }
	ui.enemy_allies ^= bit;
	ui.message = UI_PREVIEW;
}

unsigned int ui_field_total(void) {
	return ui_sector_total(ui.sector);
}

unsigned int ui_sector_total(ui_byte sector) {
	ui_byte i;
	unsigned int total = 0;
	for (i = 0; i < UI_TYPES; i++) total += ui.troops[sector][i];
	return total;
}
