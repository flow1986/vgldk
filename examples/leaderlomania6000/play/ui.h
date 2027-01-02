/* UI state and the drawing primitives of the common area. */
#ifndef LM_UI_H
#define LM_UI_H

#include "lm.h"

#define SCREEN_OVERVIEW 0
#define SCREEN_BUILD 1
#define SCREEN_RESEARCH 2
#define SCREEN_RESOURCES 3
#define SCREEN_ARMY 4
#define SCREEN_MOVE 5
#define SCREEN_DEFENSE 6
#define SCREEN_REPAIR 7
#define SCREEN_FACTORY 8
#define SCREEN_BLUEPRINTS 9
#define SCREEN_ALLIANCE 10

#define K_UP 1
#define K_DOWN 2
#define K_LEFT 3
#define K_RIGHT 4
#define K_ENTER 5
#define K_ESCAPE 6
#define K_BUILD 7
#define K_RESEARCH 8
#define K_RESOURCES 9
#define K_ARMY 10
#define K_MOVE 11
#define K_NEXT 12
#define K_PLUS 13
#define K_MINUS 14
#define K_OFF 18
#define K_PREV 19
#define K_PLAN 20
#define K_NAMES 21
#define K_W 22
#define K_S 23
#define K_A 24
#define K_D 25
#define K_DEFENSE 26
#define K_REPAIR 27
#define K_SPEED 28
#define K_SLOT 29
#define K_FAST_W 30
#define K_FAST_S 31
#define K_FAST_A 32
#define K_FAST_D 33
#define K_CURSOR_SPEED 34
#define K_FACTORY 35
#define K_BLUEPRINTS 36
#define K_RECALL_ALL 37
#define K_ALLIANCE 38

#define MSG_UNIT 0x80       /* message shows the troop type in ui.unit */
#define MESSAGE_LOOPS 1500
#define NO_ITEM 0xff        /* nothing to choose on this screen */

typedef struct {
	u8 screen, sector, item, slot, target;
	u8 message, unit;
	u16 message_time;
	u8 cursor_speed, speed, names, blink;
	u8 cursor_x, cursor_y;
	u8 recipe, forget_pending;
} ui_t;

extern ui_t ui;

/* The back buffer occupies the last 3000 bytes of the active RAM bank. */
#define BACKBUFFER 0xd448

void pixel(u8 x, u8 y, u8 on);
void box(u8 x, u8 y, u8 width, u8 height);
void text(u8 x, u8 y, const char *s);
void glyph(u8 x, u8 y, char c);
void number2(u8 x, u8 y, u8 n);
void number3(u8 x, u8 y, u16 n);
void field_name(u8 x, u8 y, u8 field);
void party_symbol(u8 x, u8 y, u8 party);
void cursor_toggle(void);
void clear_screen(void);
void present(u8 y, u8 height);

u8 item_count(void);

/* keyboard and speech state of the main loop, shared with the menu */
extern u8 held_key, key_pending, key_released;
extern u16 repeat_count;
extern u8 menu_people_setting;
u8 read_key(void);
void audio_poll(void);
void power_off(void);
/* one byte of the word processor's RAM bank 3; never written */
u8 doc_byte(u16 address);
void doc_poke(u16 address, u16 value);

/* island.c (bank 3): the word processor's text */
#define NO_DOCUMENT 0xffff
extern u8 island_broken;    /* unreadable islands */
extern u8 island_land;      /* land fields of the loaded island */
u16 doc_open(void) __banked;            /* characters, or NO_DOCUMENT */
typedef struct {
	u8 epoch;           /* 1..8, 9 = campaign won */
	u8 done;            /* bit per island won in this epoch */
	u16 pool;           /* people not yet sent to an island */
} campaign_t;
#define SAVE_NONE 0
#define SAVE_FOUND 1
#define SAVE_BROKEN 2
u8 save_read(campaign_t *c) __banked;   /* fills c when SAVE_FOUND */
#define SAVE_OK 0
#define SAVE_NO_DOCUMENT 1
#define SAVE_DAMAGED 2                  /* left as it is */
#define SAVE_FULL 3
#define SAVE_FAILED 4                   /* did not read back */
u8 save_write(const campaign_t *c) __banked;    /* appends or replaces the save */
u8 find_island(u8 wanted) __banked;     /* count; loads one into setup */
#define PREF_NO_DOCUMENT 1
#define PREF_FULL 2
#define PREF_FAILED 3
u8 difficulty_read(void) __banked;      /* NOBODY if no valid setting is stored */
u8 difficulty_write(u8 level) __banked;

/* bank 2 */
void menu_run(void) __banked;       /* returns with a new game set up */
u8 wait_key(void) __banked;         /* the next new key press in a menu */

/* bank 1 */
u8 place_starts(void) __banked;     /* start fields; 0 = back */
void menu_buildings(void) __banked;
void redraw(void) __banked;
void redraw_map(void) __banked;

/* ui.c (bank 1) */
void ui_init(void) __banked;
void ui_key(u8 key) __banked;
u8 item_visible(u8 item) __banked;  /* is it possible here right now? */
u8 resource_page_start(void) __banked;
void ui_fix_item(void) __banked;    /* moves off a hidden item */

#endif
