#include <assert.h>
#include <stdio.h>
#include "../ui_model.h"

static void workers(void) {
	ui_init();
	ui_open(UI_BUILD);
	ui_toggle_plan();
	assert(ui.build_plan == 1 && ui.message == UI_PREVIEW);
	ui_next_item();
	ui_toggle_plan();
	assert(ui.build_plan == 2);
	ui_toggle_plan();
	assert(!ui.build_plan);
	ui_adjust(1);
	ui_adjust(1);
	assert(ui.free_people == 23 && ui.builders == 2);
	ui_adjust(0);
	assert(ui.free_people == 24 && ui.builders == 1);
	ui_open(UI_RESEARCH);
	ui_toggle_plan();
	assert(ui.research_plan == 1);
	ui_adjust(1);
	ui_open(UI_RESOURCES);
	ui_next_item();
	ui_adjust(1);
	assert(ui.free_people == 22 && ui.builders == 1 && ui.researchers == 1);
	assert(ui.gatherers[0] == 0 && ui.gatherers[1] == 1);
	ui_adjust(0);
	ui_adjust(0);
	assert(ui.free_people == 23 && ui.message == UI_NO_PEOPLE);
	ui.free_people = 99;
	ui_open(UI_BUILD);
	ui_adjust(0);
	assert(ui.builders == 1 && ui.free_people == 99 && ui.message == UI_FULL);
	ui.free_people = 0;
	ui_adjust(1);
	assert(ui.builders == 1 && ui.message == UI_NO_PEOPLE);
}

static void recycling(void) {
	ui_init();
	ui_open(UI_ARMY);
	ui_adjust(1);
	assert(ui.free_people == 24 && ui.weapons[0] == 4 && ui.troops[0][0] == 4);
	ui_adjust(0);
	assert(ui.free_people == 25 && ui.weapons[0] == 5 && ui.troops[0][0] == 3);
	ui_next_item();
	ui_adjust(0);
	assert(ui.free_people == 26 && ui.weapons[1] == 5 && ui.troops[0][1] == 1);
	assert(ui.weapons[0] == 5 && ui.troops[0][0] == 3);
	ui_adjust(1);
	assert(ui.free_people == 25 && ui.weapons[1] == 4 && ui.troops[0][1] == 2);
	ui.weapons[1] = 0;
	ui_adjust(1);
	assert(ui.message == UI_NO_WEAPON && ui.free_people == 25 && ui.troops[0][1] == 2);
	ui_produce_weapon();
	assert(ui.weapons[1] == 1 && ui.message == UI_PREVIEW);
	ui_adjust(1);
	assert(ui.weapons[1] == 0 && ui.troops[0][1] == 3 && ui.free_people == 24);
	ui.troops[0][1] = 0;
	ui_adjust(0);
	assert(ui.message == UI_NO_TROOPS && ui.free_people == 24);
	ui.troops[0][1] = 1;
	ui.weapons[1] = 99;
	ui_adjust(0);
	assert(ui.message == UI_FULL && ui.troops[0][1] == 1);
}

static void navigation(void) {
	ui_init();
	ui_open(UI_BUILD);
	for (int i = 0; i < 4; i++) ui_next_item();
	assert(ui.item == 0);
	ui_open(UI_ARMY);
	for (int i = 0; i < UI_TYPES; i++) ui_next_item();
	assert(ui.item == 0);
	ui_previous_item();
	assert(ui.item == UI_TYPES - 1);
	ui_open(UI_MOVE);
	ui_select_sector(5);
	ui_adjust(1);
	assert(ui.message == UI_BAD_TARGET && ui.troops[0][0] == 3);
	ui_select_sector(1);
	ui_adjust(1);
	assert(ui.message == UI_PREVIEW && ui.troops[0][0] == 2 && ui.troops[1][0] == 1);
	ui_open(UI_OVERVIEW);
	ui_select_sector(1);
	ui_open(UI_ARMY);
	ui_adjust(0);
	assert(ui.message == UI_NO_BASE && ui.troops[1][0] == 1 && ui.weapons[0] == 5);
	ui_open(UI_MOVE);
	ui_select_sector(0);
	ui_adjust(1);
	assert(ui.troops[0][0] == 3 && ui.troops[1][0] == 0);
	ui_open(UI_OVERVIEW);
	ui_select_sector(0);
	ui_open(UI_ARMY);
	ui_adjust(0);
	assert(ui.free_people == 26 && ui.weapons[0] == 6 && ui.troops[0][0] == 2);
	ui_open(UI_MOVE);
	ui_produce_weapon();
	assert(ui.free_people == 26 && ui.weapons[0] == 6);
}

int main(void) {
	workers();
	recycling();
	navigation();
	puts("UI model: OK");
	return 0;
}
