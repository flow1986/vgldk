#ifndef LEADERLOMANIA_UI_MODEL_H
#define LEADERLOMANIA_UI_MODEL_H

typedef unsigned char ui_byte;

#define UI_OVERVIEW 0
#define UI_BUILD 1
#define UI_RESEARCH 2
#define UI_RESOURCES 3
#define UI_ARMY 4
#define UI_MOVE 5
#define UI_DEFENSE 6
#define UI_REPAIR 7
#define UI_FACTORY 8
#define UI_BLUEPRINTS 9
#define UI_RESOURCES_COUNT 8

#define UI_OK 0
#define UI_NO_PEOPLE 1
#define UI_NO_WEAPON 2
#define UI_NO_TROOPS 3
#define UI_FULL 4
#define UI_PREVIEW 5
#define UI_NO_BASE 6
#define UI_BAD_TARGET 7
#define UI_UNIT 8
#define UI_ALLY_CONFLICT 9
#define UI_NO_SUPPLIES 10
#define UI_ALREADY_BUILT 11
#define UI_WATER 12
#define UI_NO_DESIGN 13
#define UI_NO_FACTORY 14
#define UI_NO_BUILDING 15
#define UI_SLOT_EMPTY 16
#define UI_NO_WOOD 17
#define UI_NO_ORDER 18
#define UI_BUSY 19

#define UI_TYPES 9
#define UI_RESEARCH_TYPES 13

typedef struct {
	unsigned int designs;
	ui_byte workers, product, amount, time;
	ui_byte slots[8], defense_stock[3];
} ui_extra;

typedef struct {
	unsigned int free_people;
	ui_byte builders, researchers, gatherers[UI_RESOURCES_COUNT];
	unsigned int weapons[UI_TYPES];
	ui_byte build_plan, research_plan, build_time, research_time;
	ui_byte buildings, health[4], shields, wood, defenders[3];
	ui_extra extra;
} ui_base;

typedef struct {
	ui_byte screen, sector, item, message, target;
	unsigned int free_people;
	ui_byte builders, researchers, gatherers[UI_RESOURCES_COUNT];
	unsigned int weapons[UI_TYPES];
	ui_byte troops[16][UI_TYPES];
	ui_byte build_plan, research_plan;
	ui_byte build_time, research_time, names, allies, enemy_allies;
	ui_byte buildings, health[4], shields, wood, defenders[3];
	ui_byte castle_time[16], speed, blink;
	ui_base bases[16];
	ui_byte cursor_speed;
	ui_byte slot;
	ui_extra extra;
} ui_state;

extern ui_state ui;

void ui_init(void);
void ui_open(ui_byte screen);
void ui_next_item(void);
void ui_previous_item(void);
void ui_select_sector(ui_byte sector);
ui_byte ui_is_land(ui_byte sector);
void ui_adjust(ui_byte add);
void ui_recall_all(void);
void ui_produce_weapon(void);
void ui_toggle_plan(void);
void ui_order_amount(ui_byte add);
void ui_next_slot(void);
void ui_tick(void);
void ui_toggle_ally(ui_byte party);
void ui_toggle_enemy_ally(ui_byte party);
unsigned int ui_field_total(void);
unsigned int ui_sector_total(ui_byte sector);

#endif
