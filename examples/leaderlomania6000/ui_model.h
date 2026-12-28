#ifndef LEADERLOMANIA_UI_MODEL_H
#define LEADERLOMANIA_UI_MODEL_H

typedef unsigned char ui_byte;

#define UI_OVERVIEW 0
#define UI_BUILD 1
#define UI_RESEARCH 2
#define UI_RESOURCES 3
#define UI_ARMY 4
#define UI_MOVE 5

#define UI_OK 0
#define UI_NO_PEOPLE 1
#define UI_NO_WEAPON 2
#define UI_NO_TROOPS 3
#define UI_FULL 4
#define UI_PREVIEW 5
#define UI_NO_BASE 6
#define UI_BAD_TARGET 7
#define UI_UNIT 8

#define UI_TYPES 9

typedef struct {
	ui_byte screen, sector, item, message, target;
	ui_byte free_people, builders, researchers, gatherers[3];
	ui_byte weapons[UI_TYPES], troops[16][UI_TYPES];
	ui_byte build_plan, research_plan;
} ui_state;

extern ui_state ui;

void ui_init(void);
void ui_open(ui_byte screen);
void ui_next_item(void);
void ui_previous_item(void);
void ui_select_sector(ui_byte sector);
void ui_adjust(ui_byte add);
void ui_produce_weapon(void);
void ui_toggle_plan(void);

#endif
