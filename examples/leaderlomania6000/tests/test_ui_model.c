#include <assert.h>
#include <stdio.h>
#include "../dev_process/sources/ui_model.h"

static void workers(void) {
	ui_init();
	ui_open(UI_BUILD);
	ui_next_item();
	ui_toggle_plan();
	assert(ui.build_plan == 2 && ui.message == UI_PREVIEW);
	ui_next_item();
	ui_toggle_plan();
	assert(ui.build_plan == 3);
	ui_toggle_plan();
	assert(!ui.build_plan);
	ui_adjust(1);
	ui_adjust(1);
	assert(ui.free_people == 73 && ui.builders == 2);
	ui_adjust(0);
	assert(ui.free_people == 74 && ui.builders == 1);
	ui_open(UI_RESEARCH);
	ui_toggle_plan();
	assert(ui.research_plan == 1);
	ui_adjust(1);
	ui_open(UI_RESOURCES);
	ui_next_item();
	ui_adjust(1);
	assert(ui.free_people == 72 && ui.builders == 1 && ui.researchers == 1);
	assert(ui.gatherers[0] == 0 && ui.gatherers[1] == 1);
	ui_adjust(0);
	ui_adjust(0);
	assert(ui.free_people == 73 && ui.message == UI_NO_PEOPLE);
	ui.free_people = 999;
	ui_open(UI_BUILD);
	ui_adjust(0);
	assert(ui.builders == 1 && ui.free_people == 999 && ui.message == UI_FULL);
	ui.free_people = 0;
	ui_adjust(1);
	assert(ui.builders == 1 && ui.message == UI_NO_PEOPLE);
}

static void recycling(void) {
	ui_init();
	ui_open(UI_ARMY);
	ui_adjust(1);
	assert(ui.free_people == 74 && ui.weapons[0] == 69 && ui.troops[0][0] == 4);
	ui_adjust(0);
	assert(ui.free_people == 75 && ui.weapons[0] == 70 && ui.troops[0][0] == 3);
	ui_next_item();
	ui_adjust(0);
	assert(ui.free_people == 76 && ui.weapons[1] == 5 && ui.troops[0][1] == 1);
	assert(ui.weapons[0] == 70 && ui.troops[0][0] == 3);
	ui_adjust(1);
	assert(ui.free_people == 75 && ui.weapons[1] == 4 && ui.troops[0][1] == 2);
	ui.weapons[1] = 0;
	ui_adjust(1);
	assert(ui.message == UI_NO_WEAPON && ui.free_people == 75 && ui.troops[0][1] == 2);
	ui_produce_weapon();
	assert(ui.weapons[1] == 1 && ui.message == UI_PREVIEW);
	ui_adjust(1);
	assert(ui.weapons[1] == 0 && ui.troops[0][1] == 3 && ui.free_people == 74);
	ui.troops[0][1] = 0;
	ui_adjust(0);
	assert(ui.message == UI_NO_TROOPS && ui.free_people == 74);
	ui.troops[0][1] = 1;
	ui.weapons[1] = 999;
	ui_adjust(0);
	assert(ui.message == UI_FULL && ui.troops[0][1] == 1);
}

static void navigation(void) {
	ui_init();
	for (int i = 0; i < 16; i++) {
		int is_water = i == 5 || i == 7 || i == 8 || i == 12 || i == 13;
		assert(ui_is_land(i) == !is_water);
	}
	assert(!ui_is_land(16) && !ui_is_land(255));
	ui_select_sector(5);
	assert(ui.sector == 0 && ui.free_people == 75 && ui.message == UI_WATER);
	ui_open(UI_BUILD);
	for (int i = 0; i < 4; i++) ui_next_item();
	assert(ui.item == 0);
	ui_open(UI_ARMY);
	for (int i = 0; i < UI_TYPES; i++) ui_next_item();
	assert(ui.item == 0);
	ui_previous_item();
	assert(ui.item == UI_TYPES - 1);
	ui_open(UI_MOVE);
	ui_select_sector(1);
	ui_select_sector(5);
	assert(ui.target == 255 && ui.message == UI_WATER);
	ui_adjust(1);
	assert(ui.message == UI_BAD_TARGET && ui.troops[0][0] == 3);
	ui_select_sector(1);
	ui_adjust(1);
	assert(ui.message == UI_PREVIEW && ui.troops[0][0] == 0 && ui.troops[1][0] == 3);
	assert(ui.troops[0][1] == 0 && ui.troops[1][1] == 2);
	ui_open(UI_OVERVIEW);
	ui_select_sector(1);
	ui_open(UI_ARMY);
	ui_adjust(0);
	assert(ui.message == UI_NO_BASE && ui.troops[1][0] == 3 && ui.weapons[0] == 0);
	ui_open(UI_MOVE);
	ui_select_sector(0);
	ui_adjust(1);
	assert(ui.troops[0][0] == 3 && ui.troops[1][0] == 0);
	ui_open(UI_OVERVIEW);
	ui_select_sector(0);
	ui_open(UI_ARMY);
	ui_adjust(0);
	assert(ui.free_people == 76 && ui.weapons[0] == 71 && ui.troops[0][0] == 2);
	ui_open(UI_MOVE);
	ui_produce_weapon();
	assert(ui.free_people == 76 && ui.weapons[0] == 71);
}

static void completion_and_alliances(void) {
	ui_init();
	ui_open(UI_BUILD);
	ui_next_item();
	ui_toggle_plan();
	ui_tick();
	assert(ui.build_time == 20 && ui.builders == 0);
	ui_adjust(1);
	ui_adjust(1);
	ui_open(UI_RESEARCH);
	ui_toggle_plan();
	ui_adjust(1);
	for (int i = 0; i < 10; i++) ui_tick();
	assert(ui.build_plan == 0 && ui.builders == 0 && ui.free_people == 74);
	assert((ui.buildings & 2) && ui.health[1] == 99);
	assert(ui.research_time == 10 && ui.researchers == 1);
	for (int i = 0; i < 10; i++) ui_tick();
	assert(ui.research_plan == 0 && ui.researchers == 0 && ui.free_people == 75);
	ui_toggle_ally(0);
	ui_toggle_ally(2);
	assert(ui.allies == 5);
	ui_toggle_ally(0);
	assert(ui.allies == 4);
	ui_toggle_enemy_ally(2);
	assert(ui.enemy_allies == 0 && ui.message == UI_ALLY_CONFLICT);
	ui_toggle_enemy_ally(0);
	ui_toggle_enemy_ally(1);
	assert(ui.enemy_allies == 3);
	ui_toggle_ally(0);
	assert(ui.allies == 4 && ui.message == UI_ALLY_CONFLICT);
	ui_init();
	assert(ui.allies == 0 && ui.enemy_allies == 0 && ui.build_time == 0 && ui.research_time == 0);
}

static void sectors_and_repair(void) {
	ui_init();
	ui_open(UI_MOVE);
	ui_select_sector(1);
	ui_adjust(1);
	ui_open(UI_OVERVIEW);
	ui_select_sector(1);
	assert(ui.free_people == 0 && ui.castle_time[1] == 20);
	ui_tick();
	assert(ui.castle_time[1] == 8);
	ui_tick();
	assert(ui.castle_time[1] == 0 && (ui.buildings & 1) && ui.health[0] == 99);
	assert(ui.free_people == 12 && ui.weapons[0] == 3 && ui.troops[1][0] == 0);
	ui_open(UI_ARMY);
	ui_adjust(1);
	assert(ui.free_people == 11 && ui.weapons[0] == 2);
	ui_select_sector(0);
	assert(ui.free_people == 75 && ui.health[0] == 70);
	ui_open(UI_DEFENSE);
	ui_adjust(1);
	assert(ui.defenders[0] == 1 && ui.free_people == 74);
	ui_adjust(0);
	assert(ui.defenders[0] == 0 && ui.free_people == 75);
	ui_open(UI_REPAIR);
	ui_adjust(1);
	assert(ui.health[0] == 80 && ui.shields == 2 && ui.wood == 11);
	ui.shields = 0;
	ui_adjust(1);
	assert(ui.message == UI_NO_SUPPLIES && ui.health[0] == 80 && ui.wood == 11);
	ui_open(UI_OVERVIEW);
	ui_select_sector(1);
	assert(ui.free_people == 11 && ui.weapons[0] == 2 && ui.health[0] == 99);
}

static void recall_all_and_limits(void) {
	ui_init();
	ui_open(UI_ARMY);
	ui_recall_all();
	assert(ui.message == UI_PREVIEW && ui.free_people == 87);
	assert(ui_sector_total(0) == 0 && ui.weapons[0] == 73 && ui.weapons[1] == 6);
	ui_recall_all();
	assert(ui.message == UI_NO_TROOPS);
	ui.troops[0][0] = 5;
	ui.troops[0][1] = 4;
	ui.free_people = 997;
	ui.weapons[0] = 998;
	ui_recall_all();
	assert(ui.message == UI_FULL && ui.free_people == 999);
	assert(ui.weapons[0] == 999 && ui.troops[0][0] == 4);
	assert(ui.weapons[1] == 7 && ui.troops[0][1] == 3);
	ui.buildings = 0;
	ui_recall_all();
	assert(ui.message == UI_NO_BASE && ui.troops[0][0] == 4);
	ui_init();
	ui_select_sector(1);
	for (int i = 0; i < UI_TYPES; i++) ui.troops[1][i] = 99;
	ui.castle_time[1] = 1;
	ui_tick();
	assert(ui.free_people == 891 && ui_sector_total(1) == 0);
	for (int i = 0; i < UI_TYPES; i++) assert(ui.weapons[i] == 99);
}

static void remote_progress_and_research(void) {
	ui_init();
	ui_open(UI_BUILD);
	ui_next_item();
	ui_toggle_plan();
	ui_adjust(1);
	ui_open(UI_MOVE);
	ui_select_sector(1);
	ui_adjust(1);
	ui_open(UI_OVERVIEW);
	ui_select_sector(1);
	for (int i = 0; i < 20; i++) ui_tick();
	ui_select_sector(0);
	assert((ui.buildings & 2) && ui.builders == 0 && ui.free_people == 75);
	ui_open(UI_RESEARCH);
	ui_previous_item();
	assert(ui.item == UI_RESEARCH_TYPES - 1);
	ui_toggle_plan();
	ui_adjust(1);
	for (int i = 0; i < 20; i++) ui_tick();
	assert(ui.shields == 4 && ui.researchers == 0 && ui.free_people == 75);
}

static void move_is_atomic(void) {
	ui_init();
	ui_open(UI_MOVE);
	ui_select_sector(1);
	ui.troops[1][1] = 98;
	ui_adjust(1);
	assert(ui.message == UI_FULL && ui.troops[0][0] == 3 && ui.troops[1][0] == 0);
	ui.troops[1][1] = 97;
	ui_adjust(1);
	assert(ui.troops[1][1] == 99 && ui.troops[0][1] == 0);
	ui_adjust(1);
	assert(ui.message == UI_NO_TROOPS);
}

static void factory_and_blueprints(void) {
	ui_init();
	ui_open(UI_FACTORY);
	ui_toggle_plan();
	assert(ui.message == UI_NO_FACTORY);
	ui.buildings |= 4;
	ui.item = 3;
	ui_toggle_plan();
	assert(ui.message == UI_NO_DESIGN && !ui.extra.product);
	ui.item = 0;
	ui_order_amount(1);
	ui_adjust(1);
	ui_toggle_plan();
	assert(ui.extra.product == 1 && ui.extra.amount == 2 && ui.extra.workers == 1);
	ui_order_amount(1);
	assert(ui.message == UI_BUSY && ui.extra.amount == 2);
	ui_next_item();
	assert(ui.message == UI_BUSY && ui.item == 0);
	ui_open(UI_OVERVIEW);
	ui_open(UI_FACTORY);
	assert(ui.item == 0 && ui.extra.product == 1);
	for (int i = 0; i < 40; i++) ui_tick();
	assert(ui.weapons[0] == 72 && ui.wood == 10 && !ui.extra.product);
	assert(!ui.extra.workers && !ui.extra.amount && ui.free_people == 75);
	ui_order_amount(1);
	ui_adjust(1);
	ui.wood = 0;
	ui_toggle_plan();
	for (int i = 0; i < 20; i++) ui_tick();
	assert(ui.message == UI_NO_WOOD && ui.extra.product == 1 && ui.weapons[0] == 72);
	ui_toggle_plan();
	assert(!ui.extra.product && !ui.extra.workers && ui.free_people == 75);
	ui.wood = 2;
	ui.extra.designs |= (1u << 9) | (1u << 12);
	ui.item = 9;
	ui_adjust(1);
	ui_toggle_plan();
	ui_open(UI_OVERVIEW);
	ui_open(UI_FACTORY);
	assert(ui.item == 9);
	ui_select_sector(1);
	assert(ui.item == 0 && !ui.extra.product);
	for (int i = 0; i < 20; i++) ui_tick();
	ui_select_sector(0);
	assert(ui.extra.defense_stock[0] == 4 && ui.wood == 1);
	ui.item = 12;
	ui_order_amount(1);
	ui_adjust(1);
	ui_toggle_plan();
	for (int i = 0; i < 20; i++) ui_tick();
	assert(ui.shields == 4 && ui.wood == 0 && ui.free_people == 75);
	ui_select_sector(1);
	assert(!ui.extra.designs && !ui.extra.workers && !ui.extra.defense_stock[0]);
	ui_select_sector(0);
	assert(ui.extra.defense_stock[0] == 4 && ui.shields == 4);
}

static void building_defender_slots(void) {
	ui_init();
	ui_open(UI_DEFENSE);
	ui_adjust(1);
	assert(ui.extra.slots[0] == 1 && ui.defenders[0] == 1);
	assert(ui.extra.defense_stock[0] == 2 && ui.free_people == 74);
	ui_adjust(1);
	assert(ui.message == UI_FULL && ui.free_people == 74);
	ui_next_slot();
	ui_next_item();
	ui_adjust(1);
	assert(ui.extra.slots[1] == 2 && ui.defenders[1] == 1);
	ui_next_slot();
	ui_adjust(1);
	assert(ui.message == UI_NO_BUILDING && ui.free_people == 73);
	ui_next_slot();
	for (int i = 0; i < 5; i++) ui_next_slot();
	ui_adjust(0);
	assert(!ui.extra.slots[0] && ui.extra.defense_stock[0] == 3);
	assert(!ui.defenders[0] && ui.defenders[1] == 1 && ui.free_people == 74);
	ui_select_sector(1);
	ui_select_sector(0);
	assert(ui.extra.slots[1] == 2 && ui.defenders[1] == 1);
}

int main(void) {
	workers();
	recycling();
	navigation();
	completion_and_alliances();
	sectors_and_repair();
	recall_all_and_limits();
	remote_progress_and_research();
	move_is_atomic();
	factory_and_blueprints();
	building_defender_slots();
	puts("UI model: OK");
	return 0;
}
