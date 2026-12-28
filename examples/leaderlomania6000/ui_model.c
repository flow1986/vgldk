#include "ui_model.h"

ui_state ui;

static ui_byte item_count(void) {
	return ui.screen == UI_BUILD ? 4 : ui.screen == UI_RESOURCES ? 3 : UI_TYPES;
}

void ui_init(void) {
	ui_byte i, sector;
	ui.screen = UI_OVERVIEW;
	ui.sector = ui.item = ui.message = ui.target = 0;
	ui.free_people = 25;
	ui.builders = ui.researchers = 0;
	ui.build_plan = ui.research_plan = 0;
	for (i = 0; i < 3; i++)
		ui.gatherers[i] = 0;
	for (i = 0; i < UI_TYPES; i++) {
		ui.weapons[i] = i < 3 ? 5 - i : 0;
		for (sector = 0; sector < 16; sector++) ui.troops[sector][i] = 0;
		ui.troops[0][i] = i < 3 ? 3 - i : 1;
	}
}

void ui_open(ui_byte screen) {
	if (screen > UI_MOVE) return;
	ui.screen = screen;
	ui.item = 0;
	ui.target = ui.sector;
	ui.message = UI_OK;
}

void ui_next_item(void) {
	if (ui.screen == UI_OVERVIEW) return;
	ui.item++;
	if (ui.item >= item_count()) ui.item = 0;
	ui.message = UI_OK;
}

void ui_previous_item(void) {
	if (ui.screen == UI_OVERVIEW) return;
	if (ui.item) ui.item--;
	else ui.item = item_count() - 1;
	ui.message = UI_OK;
}

void ui_select_sector(ui_byte sector) {
	if (sector >= 16) return;
	if (ui.screen == UI_MOVE) ui.target = sector;
	else ui.sector = sector;
	ui.message = UI_PREVIEW;
}

void ui_adjust(ui_byte add) {
	ui_byte *count;
	ui.message = UI_OK;
	if (ui.screen == UI_MOVE) {
		if (!add) return;
		if (!((ui.target + 4 == ui.sector) || (ui.sector + 4 == ui.target) ||
		      ((ui.target >> 2) == (ui.sector >> 2) &&
		       (ui.target + 1 == ui.sector || ui.sector + 1 == ui.target))) ||
		    ui.target == 5 || ui.target == 7 || ui.target == 8 ||
		    ui.target == 12 || ui.target == 13) ui.message = UI_BAD_TARGET;
		else if (!ui.troops[ui.sector][ui.item]) ui.message = UI_NO_TROOPS;
		else if (ui.troops[ui.target][ui.item] == 99) ui.message = UI_FULL;
		else {
			ui.troops[ui.sector][ui.item]--;
			ui.troops[ui.target][ui.item]++;
			ui.message = UI_PREVIEW;
		}
		return;
	}
	if (ui.sector && ui.screen != UI_OVERVIEW) {
		ui.message = UI_NO_BASE;
		return;
	}
	if (ui.screen == UI_ARMY) {
		if (add) {
			if (!ui.free_people) ui.message = UI_NO_PEOPLE;
			else if (!ui.weapons[ui.item]) ui.message = UI_NO_WEAPON;
			else if (ui.troops[0][ui.item] == 99) ui.message = UI_FULL;
			else {
				ui.free_people--;
				ui.weapons[ui.item]--;
				ui.troops[0][ui.item]++;
			}
		} else {
			if (!ui.troops[0][ui.item]) ui.message = UI_NO_TROOPS;
			else if (ui.free_people == 99 || ui.weapons[ui.item] == 99) ui.message = UI_FULL;
			else {
				ui.troops[0][ui.item]--;
				ui.weapons[ui.item]++;
				ui.free_people++;
			}
		}
		return;
	}
	if (ui.screen == UI_BUILD) count = &ui.builders;
	else if (ui.screen == UI_RESEARCH) count = &ui.researchers;
	else if (ui.screen == UI_RESOURCES) count = &ui.gatherers[ui.item];
	else return;
	if (add) {
		if (!ui.free_people) ui.message = UI_NO_PEOPLE;
		else if (*count == 99) ui.message = UI_FULL;
		else { ui.free_people--; (*count)++; }
	} else {
		if (!*count) ui.message = UI_NO_PEOPLE;
		else if (ui.free_people == 99) ui.message = UI_FULL;
		else { (*count)--; ui.free_people++; }
	}
}

void ui_produce_weapon(void) {
	if (ui.screen != UI_ARMY) return;
	if (ui.sector) ui.message = UI_NO_BASE;
	else if (ui.weapons[ui.item] == 99) ui.message = UI_FULL;
	else { ui.weapons[ui.item]++; ui.message = UI_PREVIEW; }
}

void ui_toggle_plan(void) {
	ui_byte *plan;
	if (ui.screen != UI_BUILD && ui.screen != UI_RESEARCH) return;
	if (ui.sector) { ui.message = UI_NO_BASE; return; }
	plan = ui.screen == UI_BUILD ? &ui.build_plan : &ui.research_plan;
	*plan = *plan == ui.item + 1 ? 0 : ui.item + 1;
	ui.message = UI_PREVIEW;
}
