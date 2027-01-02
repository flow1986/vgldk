/* Shared game state and interfaces for the banked Leaderlomania play cart. */
#ifndef LM_H
#define LM_H

#ifndef __SDCC
#define __banked
#endif

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;

#define FIELDS 16
#define PARTIES 4
#define PLAYER 0            /* parties 1..3 are computer opponents */
#define NOBODY 0xff
#define HOSTILE(a, b) (g.team[a] != g.team[b])

#define LEVEL_EASY 0
#define LEVEL_MEDIUM 1
#define LEVEL_HARD 2

#define RES_COUNT 16
#define DEPOSIT_SLOTS 10
#define R_HOLZ 0
#define R_STEN 1
#define R_KNOCH 2
#define R_ERZ 3
#define R_KUPF 4
#define R_LEHM 5
#define R_KOHLE 6
#define R_EISN 7
#define R_OEL 8
#define R_URAN 9
#define R_SALZ 10
#define R_SCHWF 11
#define R_SILBR 12
#define R_GOLD 13
#define R_TITAN 14
#define R_KRIST 15
#define R_FIRST_MINE R_KOHLE
#define STOCK_MAX 99

#define TERRAIN_WATER 0

/* Troop type 0 is unarmed, 1..9 are the weapons of epochs S..S+2. */
#define TROOP_TYPES 10
#define TROOP_MAX 99
#define DESIGNS 15          /* 3 epochs x (3 weapons, defence, shield) */
#define DESIGN_DEF 3
#define DESIGN_SHIELD 4
#define SLOTS 8             /* 2 defender places per building */
#define ANTI_BIPLANE_EPOCH 6
#define ANTI_JET_EPOCH 7

#define B_CASTLE 0
#define B_MINE 1
#define B_FACTORY 2
#define B_LAB 3
#define BUILDINGS 4
#define NO_PLAN 0xff

#define JOB_BUILD 0
#define JOB_RESEARCH 1
#define JOB_MINE 2          /* + resource index */
#define JOB_FACTORY (JOB_MINE + RES_COUNT)
#define JOBS (JOB_FACTORY + 1)
#define JOB_MAX 99

#define START_EPOCH 1
#define START_PEOPLE 100
#define ASK_STEPS 60        /* time to answer an alliance request */
#define PEOPLE_MAX 999
#define BUILD_CASTLE 80
#define ROCKET_STEPS 40

/* Commands: the single path used by local input, the AI and later the network. */
#define CMD_JOB_ADD 1
#define CMD_JOB_SUB 2
#define CMD_BUILD_PLAN 3
#define CMD_RESEARCH_PLAN 4
#define CMD_PRODUCT 5
#define CMD_AMOUNT_ADD 6
#define CMD_AMOUNT_SUB 7
#define CMD_DEPLOY 8
#define CMD_RECALL 9
#define CMD_RECALL_ALL 10
#define CMD_MOVE 11
#define CMD_DEFEND 12       /* arg = slot | (level << 3) */
#define CMD_UNDEFEND 13     /* arg = slot */
#define CMD_REPAIR 14       /* arg = building */
/* Alliance commands need no castle; the field is ignored. */
#define CMD_ALLY 15         /* arg = party to ask */
#define CMD_BREAK 16        /* leave the own alliance */
#define CMD_ANSWER 17       /* arg = 1 accept, 0 refuse the pending request */
#define CMD_FORGET 18       /* arg = design */
#define RECIPE_B 0x80       /* CMD_RESEARCH_PLAN arg */

#define MSG_OK 0
#define MSG_NO_PEOPLE 1
#define MSG_NO_CASTLE 2
#define MSG_NO_DESIGN 3
#define MSG_NO_RESOURCES 4
#define MSG_NO_BUILDING 5
#define MSG_FULL 6
#define MSG_BAD_TARGET 7
#define MSG_WATER 8
#define MSG_EXISTS 9
#define MSG_NOT_POSSIBLE 10
#define MSG_EMPTY 11
#define MSG_NEEDS_LAB 12
#define MSG_DONE 13
#define MSG_NO_TROOPS 14
#define MSG_ROCKET_BUSY 15
#define MSG_DECLINED 16
#define MSG_ACCEPTED 17
#define MSG_ONE_SIDE 18
#define MSG_WAIT 19
#define MSG_ASKED 20
#define MSG_COUNT 21

/* Event bits are speech sample numbers. */
#define EV_DESIGN 0
#define EV_ATTACK 1
#define EV_CONQUERED 2
#define EV_LOST 3
#define EV_NO_RESOURCES 4
#define EV_ROCKET 5
#define EV_TOWER 6
#define EV_TECH 7
#define EV_VICTORY 8
#define EV_NO 9
#define EV_YES 10
#define EV_ASK 11           /* a computer party asks for an alliance */
#define EV_BROKEN 12        /* an ally left the player's alliance */
#define EV_BUILT 13
#define EV_DEPLETED 14
#define EV_DEFEAT 15
#define EV_UNAVAILABLE 16
#define EV_NO_PEOPLE 17
#define EV_BUILDING_REQUIRED 18
#define EV_NO_SPACE 19
#define DEPLETED_STEPS 8    /* how long the message stays */

#define RESULT_NONE 0
#define RESULT_WON 1
#define RESULT_LOST 2

typedef struct {
	u8 owner;           /* NOBODY = no castle on this field */
	u8 epoch;
	u16 free_people;
	u8 job[JOBS];
	u8 stock[RES_COUNT];
	u16 designs, recipe_b;
	u8 armory[TROOP_TYPES - 1];
	u8 def_stock[3], shield_stock[3];
	u8 build_plan, research_plan;
	u16 build_progress, research_progress, product_progress;
	u8 product, amount, paid;
	u8 mine_progress[RES_COUNT];
	u8 health[BUILDINGS];
	u8 slot[SLOTS];     /* 0 = empty, 1..3 = defence epoch S..S+2 */
} castle_t;

typedef struct {
	u8 terrain;
	u8 mineral_variant;
	u8 deposit[DEPOSIT_SLOTS];
	u8 builder;         /* party building a castle with troops */
	u8 site_progress;
	u8 alarm;           /* player castle currently under attack */
	u16 damage[PARTIES][3];     /* ground, biplane, jet */
	u16 damage_defender, damage_building;
} field_t;

typedef struct {
	u8 start_epoch;
	u16 steps;
	u32 events;         /* pending speech for the local player */
	u8 result;
	u8 rocket_party, rocket_target, rocket_time;
	u8 dirty;
	u16 rng;
	u8 team[PARTIES];       /* same number = allied */
	u8 level[PARTIES];      /* AI strength */
	u8 ally_wait[PARTIES];  /* steps until a party may ask again */
	u8 asking, ask_time;    /* AI waiting for the player's answer */
	field_t field[FIELDS];
	castle_t castle[FIELDS];
	u8 troops[FIELDS][PARTIES][TROOP_TYPES];
    u8 player_wait[PARTIES];    /* steps until the player may ask this party again */
	/* the player's last used up deposit */
	u8 empty_res, empty_field, empty_time;
} game_t;

extern game_t g;

/* tables.c (common area) */
typedef struct {
	char name[9];
	u8 strength, men;
	u8 recipe[2][3];    /* (resource << 4) | count, 0 = unused */
} item_t;

extern const item_t weapons[24];
extern const item_t defences[8];
extern const item_t shields[8];
extern const u8 shield_repair[8];
extern const u8 building_max[BUILDINGS];
extern const char resource_name[RES_COUNT][6];
u8 deposit_slot(u8 field, u8 resource);
u8 deposit_get(u8 field, u8 resource);

const item_t *design_item(u8 design);
u8 design_epoch(u8 design);
const item_t *troop_item(u8 type);
u8 troop_epoch(u8 type);
u8 troop_men(u8 type);
u8 design_of_troop(u8 type);
u8 troop_sprite_index(u8 type);
u8 weapon_hits_air(const item_t *item);
u16 field_units(u8 field, u8 party);

/* What the main menu chose; game_new() reads it. */
typedef struct {
	u8 custom;              /* island from the editor, else the test island */
	u8 opponents;           /* computer parties on a custom island */
	u8 level;               /* AI strength */
	u8 epoch;               /* start epoch of a custom island */
	u16 people;             /* start people of the player */
	u16 ai_people;          /* start people of every computer party */
	u8 campaign;            /* the game is a campaign island */
	u8 island;              /* 0..2 within the campaign epoch */
	u8 terrain[FIELDS];
} setup_t;
extern setup_t setup;

/* rules.c (bank 2) */
void game_new(void) __banked;
void place_computer(u8 party) __banked;   /* start castle of a computer */
void game_step(void) __banked;
u8 game_command(u8 party, u8 command, u8 field, u8 arg) __banked;
u8 design_check(u8 field, u8 design) __banked;   /* MSG_OK if researchable */
/* Are all materials in stock or currently minable on this field? */
u8 recipe_possible(u8 field, const u8 *recipe) __banked;
u8 is_adjacent(u8 a, u8 b) __banked;
u8 is_rocket_troop(u8 type);

/* Can this resource be mined on the field now (deposit, epoch, mine)? */
u8 minable(u8 field, u8 resource) __banked;
/* Stock, or directly payable design below epoch 5? */
u8 obtainable(u8 field, u8 design, u8 stock) __banked;

/* alliance.c (bank 3) */
u8 random_below(u8 limit) __banked;
u8 party_alive(u8 party) __banked;
u8 alliance_command(u8 party, u8 command, u8 arg) __banked;
void alliance_step(void) __banked;
void alliance_ai(u8 party) __banked;

/* combat.c (bank 3) */
void castle_clear(castle_t *c) __banked;
void castle_found(u8 field, u8 party, u8 epoch, u16 people) __banked;
u8 combat_on_field(u8 field) __banked;
u8 combat_sound(u8 field) __banked;
void battle_step(void) __banked;

/* ai.c (bank 3) */
void ai_step(u8 party) __banked;

#endif
