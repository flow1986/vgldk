/* Host test of the play cart rules and AI. */
#include <assert.h>
#include <stdio.h>
#include "../play/lm.h"

#define ROCKET_TROOP 9
#define AI 1

/* The industrial-age situations need the later start epoch. */
static void late_game(void) {
	game_new();
	g.start_epoch = 6;
	g.castle[0].epoch = g.castle[3].epoch = 6;
}

static void test_commands(void) {
	castle_t *c;
	game_new();
	c = &g.castle[0];
	assert(c->owner == PLAYER && g.castle[3].owner == AI);
	assert(g.castle[15].owner == 2 && g.castle[12].owner == 3);
	assert(c->epoch == START_EPOCH && c->free_people == START_PEOPLE);
	assert(g.level[AI] == LEVEL_EASY);

	/* bronze needs a mine-less but later epoch */
	assert(game_command(PLAYER, CMD_JOB_ADD, 0, JOB_MINE + R_ERZ) != MSG_OK);
	/* a stone age club can be researched and paid without a factory */
	assert(game_command(PLAYER, CMD_DEPLOY, 0, 2) == MSG_NO_DESIGN);
	assert(game_command(PLAYER, CMD_RESEARCH_PLAN, 0, 1) == MSG_OK);
	assert(game_command(PLAYER, CMD_JOB_ADD, 0, JOB_RESEARCH) == MSG_OK);
	assert(c->free_people == START_PEOPLE - 1 && c->job[JOB_RESEARCH] == 1);
	assert(game_command(PLAYER, CMD_JOB_SUB, 0, JOB_RESEARCH) == MSG_OK);
	assert(c->free_people == START_PEOPLE);
	assert(game_command(AI, CMD_JOB_ADD, 0, JOB_RESEARCH) == MSG_NO_CASTLE);
	c->designs = 1 << 1 | 1 << DESIGN_DEF;
	c->stock[R_HOLZ] = 2;
	c->stock[R_KNOCH] = 1;
	assert(game_command(PLAYER, CMD_DEPLOY, 0, 2) == MSG_OK);
	assert(game_command(PLAYER, CMD_DEFEND, 0, 0) == MSG_OK);
	assert(!c->stock[R_HOLZ] && !c->stock[R_KNOCH] && c->slot[0] == 1);
	assert(game_command(PLAYER, CMD_DEPLOY, 0, 2) == MSG_EMPTY);

	assert(game_command(PLAYER, CMD_MOVE, 0, 3) == MSG_BAD_TARGET);
	assert(is_adjacent(0, 4) && !is_adjacent(3, 4));
	assert(game_command(PLAYER, CMD_MOVE, 0, 4) == MSG_OK);
	assert(field_units(4, PLAYER) == 1 && !field_units(0, PLAYER));
}

static void test_free_person_reserve(void) {
	castle_t *c;
	game_new();
	c = &g.castle[0];
	c->free_people = 1;
	assert(game_command(PLAYER, CMD_JOB_ADD, 0, JOB_MINE + R_LEHM) == MSG_NO_PEOPLE);
	assert(game_command(PLAYER, CMD_DEPLOY, 0, 0) == MSG_NO_PEOPLE);
	c->def_stock[0] = 1;
	assert(game_command(PLAYER, CMD_DEFEND, 0, 0) == MSG_NO_PEOPLE);
	assert(c->free_people == 1 && !c->job[JOB_MINE + R_LEHM]);

	c->free_people = 2;
	assert(game_command(PLAYER, CMD_JOB_ADD, 0, JOB_MINE + R_LEHM) == MSG_OK);
	assert(c->free_people == 1);
	assert(game_command(PLAYER, CMD_JOB_SUB, 0, JOB_MINE + R_LEHM) == MSG_OK);
	c->free_people = 2;
	assert(game_command(PLAYER, CMD_DEPLOY, 0, 0) == MSG_OK);
	assert(c->free_people == 1);
	assert(game_command(PLAYER, CMD_RECALL, 0, 0) == MSG_OK);
	c->free_people = 2;
	assert(game_command(PLAYER, CMD_DEFEND, 0, 0) == MSG_OK);
	assert(c->free_people == 1);
}

static void test_factory_epoch_boundary(void) {
	castle_t *c;
	game_new();
	c = &g.castle[0];
	g.start_epoch = 3;
	c->epoch = 8;
	c->health[B_FACTORY] = 60;
	c->designs = (1u << 5) | (1u << 10);
	c->stock[R_HOLZ] = 2;
	c->stock[R_KNOCH] = 1;
	assert(design_epoch(5) == 4 && design_epoch(10) == 5);
	assert(game_command(PLAYER, CMD_PRODUCT, 0, 5) == MSG_NOT_POSSIBLE);
	assert(game_command(PLAYER, CMD_DEPLOY, 0, 4) == MSG_OK);
	assert(c->free_people == START_PEOPLE - 1);
	assert(game_command(PLAYER, CMD_PRODUCT, 0, 10) == MSG_OK);
}

static void test_selected_recipe_and_forgetting(void) {
	castle_t *c;
	u8 i;
	game_new();
	c = &g.castle[0];
	assert(game_command(PLAYER, CMD_RESEARCH_PLAN, 0, 1 | RECIPE_B) == MSG_OK);
	assert(c->recipe_b & (1u << 1));
	assert(game_command(PLAYER, CMD_JOB_ADD, 0, JOB_RESEARCH) == MSG_OK);
	g.field[0].deposit[R_LEHM] = 0;
	for (i = 0; i < 50; i++) game_step();
	assert(c->designs & (1u << 1));
	assert(c->recipe_b & (1u << 1));
	c->stock[R_HOLZ] = 99;
	c->stock[R_KNOCH] = 1;
	c->stock[R_LEHM] = 0;
	assert(game_command(PLAYER, CMD_DEPLOY, 0, 2) == MSG_EMPTY);
	assert(c->stock[R_HOLZ] == 99 && c->stock[R_KNOCH] == 1);
	c->stock[R_LEHM] = 1;
	assert(game_command(PLAYER, CMD_DEPLOY, 0, 2) == MSG_OK);
	assert(!c->stock[R_KNOCH] && !c->stock[R_LEHM]);
	c->armory[1] = 4;
	c->product = 1;
	assert(game_command(PLAYER, CMD_FORGET, 0, 1) == MSG_NOT_POSSIBLE);
	assert(c->designs & (1u << 1));
	c->product = NO_PLAN;
	assert(game_command(PLAYER, CMD_FORGET, 0, 1) == MSG_OK);
	assert(!(c->designs & (1u << 1)));
	assert(!(c->recipe_b & (1u << 1)));
	assert(c->armory[1] == 4 && c->epoch == START_EPOCH);
	assert(game_command(PLAYER, CMD_RESEARCH_PLAN, 0, 1) == MSG_OK);
	assert(!(c->recipe_b & (1u << 1)));
}

static void test_resource_layout_and_progression(void) {
	setup_t saved = setup;
	u8 terrain, epoch, r, i, variant, seen[RES_COUNT] = {0};
	setup.custom = 1;
	setup.epoch = 1;
	setup.people = setup.ai_people = 100;
	for (terrain = 1; terrain <= 5; terrain++) {
		for (i = 0; i < FIELDS; i++) setup.terrain[i] = terrain;
		for (variant = 0; variant < 2; variant++) {
			game_new();
			g.field[0].mineral_variant = variant;
			castle_found(0, PLAYER, 1, 100);
			castle_found(3, AI, 1, 100);
			for (r = 0; r < RES_COUNT; r++) {
				u8 slot = deposit_slot(0, r);
				if (slot == NOBODY) continue;
				assert(slot < DEPOSIT_SLOTS);
				assert(deposit_get(0, r));
				if (!variant) seen[r] = 1;
			}
			assert(game_command(PLAYER, CMD_JOB_ADD, 0, JOB_MINE + R_KNOCH) == MSG_NOT_POSSIBLE);
			assert(game_command(PLAYER, CMD_JOB_ADD, 0, JOB_MINE + R_LEHM) == MSG_OK);
			assert(game_command(PLAYER, CMD_JOB_ADD, 0, JOB_MINE + R_KOHLE) == MSG_NO_BUILDING);
			for (epoch = 0; epoch < 8; epoch++) game_step();
			assert(g.castle[0].stock[R_KNOCH]);
			for (epoch = 1; epoch <= 8; epoch++) {
				u8 count = 0, attack = 0, defense = 0;
				g.start_epoch = g.castle[0].epoch = epoch;
				g.castle[0].health[B_MINE] = 60;
				g.castle[0].health[B_LAB] = 60;
				for (i = 0; i < 5; i++)
					if (design_check(0, i) == MSG_OK) {
						count++;
						if (i < DESIGN_DEF) attack++;
						else defense++;
					}
				if (count < 3 || attack < 2 || !defense)
					fprintf(stderr, "terrain %u epoch %u: %u designs, %u attacks, %u defenses\n",
					        terrain, epoch, count, attack, defense);
				assert(count >= 3 && attack >= 2 && defense);
			}
		}
	}
	for (r = 0; r < RES_COUNT; r++) assert(seen[r]);
	setup = saved;
}

static void test_randomized_deposits(void) {
	static const u8 base[6][DEPOSIT_SLOTS] = {
		{0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
		{150, 60, 150, 60, 60, 80, 60, 60, 60, 60},
		{60, 60, 150, 60, 80, 120, 60, 60, 60, 60},
		{60, 200, 60, 120, 120, 60, 80, 180, 60, 60},
		{60, 150, 60, 60, 80, 100, 60, 60, 180, 60},
		{150, 60, 60, 60, 60, 150, 150, 60, 60, 60}
	};
	static const u8 last_mineral[6] = {0, R_SCHWF, R_GOLD, R_KRIST, R_URAN, R_SILBR};
	static const u8 alternate[6] = {0, R_SILBR, R_SCHWF, R_GOLD, R_TITAN, R_GOLD};
	setup_t saved = setup;
	u8 low[6][DEPOSIT_SLOTS], high[6][DEPOSIT_SLOTS];
	u8 terrain, field, slot, seed, variant_seen[6][2] = {{0}};
	for (terrain = 0; terrain < 6; terrain++)
		for (slot = 0; slot < DEPOSIT_SLOTS; slot++)
			low[terrain][slot] = high[terrain][slot] = 0;
	setup.custom = 1;
	setup.epoch = 1;
	setup.people = setup.ai_people = 100;
	for (field = 0; field < FIELDS; field++) setup.terrain[field] = field % 5 + 1;
	for (seed = 1; seed <= 64; seed++) {
		g.rng = seed;
		game_new();
		for (field = 0; field < FIELDS; field++) {
			u8 t = g.field[field].terrain;
			for (slot = 0; slot < DEPOSIT_SLOTS; slot++) {
				u8 amount = g.field[field].deposit[slot];
				u8 min = base[t][slot] * 80 / 100;
				u8 max = base[t][slot] * 120 / 100;
				assert(amount >= min && amount <= max);
				if (amount < low[t][slot] || !low[t][slot]) low[t][slot] = amount;
				if (amount > high[t][slot]) high[t][slot] = amount;
			}
			variant_seen[t][g.field[field].mineral_variant] = 1;
			if (g.field[field].mineral_variant) {
				assert(deposit_get(field, alternate[t]) == g.field[field].deposit[9]);
				assert(!deposit_get(field, last_mineral[t]));
			} else {
				assert(deposit_get(field, last_mineral[t]) == g.field[field].deposit[9]);
				assert(!deposit_get(field, alternate[t]));
			}
		}
	}
	for (terrain = 1; terrain <= 5; terrain++) {
		assert(variant_seen[terrain][0] && variant_seen[terrain][1]);
		for (slot = 0; slot < DEPOSIT_SLOTS; slot++)
			if (base[terrain][slot]) assert(low[terrain][slot] < high[terrain][slot]);
	}
	setup = saved;
}

/* The rocket flies anywhere, arrives after ROCKET_STEPS and only the
 * epoch 8 defence stops it. */
static void test_rocket(u8 defended) {
	u8 i;
	late_game();
	g.troops[0][PLAYER][ROCKET_TROOP] = 1;
	g.troops[3][AI][3] = 2;        /* Gatling cannot intercept the rocket */
	g.troops[3][AI][8] = 2;        /* nor can KPANZER */
	if (defended) g.castle[3].slot[0] = 3;
	assert(game_command(PLAYER, CMD_MOVE, 0, 3) == MSG_OK);
	assert(g.rocket_time == ROCKET_STEPS && (g.events & (1u << EV_ROCKET)));
	for (i = 0; i < ROCKET_STEPS - 1; i++) game_step();
	assert(g.castle[3].owner == AI);
	game_step();
	assert(!g.rocket_time);
	assert(g.castle[3].owner == (defended ? AI : NOBODY));
}

/* Ground troops cannot harm a plane, the plane does harm them. */
static void test_planes(void) {
	u8 i;
	late_game();
	g.troops[6][PLAYER][7] = 1;     /* epoch 8 slot: DUESENJ */
	g.troops[6][AI][0] = 20;
	assert(troop_item(7) == &weapons[21]);
	for (i = 0; i < 40; i++) game_step();
	assert(g.troops[6][PLAYER][7] == 1);
	assert(g.troops[6][AI][0] < 20);
}

static void test_mobile_air_defence(void) {
	static const u8 shooters[] = {3, 8};
	static const u8 aircraft[] = {4, 7};
	u8 s, a;
	for (s = 0; s < 2; s++)
		for (a = 0; a < 2; a++) {
			late_game();
			assert(weapon_hits_air(troop_item(shooters[s])));
			assert(weapon_hits_air(troop_item(aircraft[a])));
			g.troops[6][PLAYER][aircraft[a]] = 1;
			g.troops[6][AI][shooters[s]] = 99;
			battle_step();
			assert(g.troops[6][PLAYER][aircraft[a]] == 0);
		}
	late_game();
	castle_found(6, PLAYER, 6, 50);
	g.team[AI] = g.team[PLAYER];
	g.troops[6][PLAYER][7] = 1;
	g.troops[6][AI][3] = 99;
	battle_step();
	assert(g.troops[6][PLAYER][7] == 1);
	late_game();
	g.troops[6][PLAYER][7] = 1;
	g.troops[6][AI][0] = 99;
	battle_step();
	assert(g.troops[6][PLAYER][7] == 1);
	late_game();
	g.troops[6][PLAYER][7] = 1;
	g.troops[6][AI][3] = 10;
	g.troops[6][AI][8] = 5;
	battle_step();
	assert(g.troops[6][PLAYER][7] == 0);
}

static void test_defender_air_levels(void) {
	u8 slot;
	late_game();
	castle_found(6, AI, 6, 50);
	for (slot = 0; slot < SLOTS; slot++) g.castle[6].slot[slot] = 1;
	g.troops[6][PLAYER][4] = g.troops[6][PLAYER][7] = 1;
	battle_step();
	assert(g.field[6].damage[PLAYER][1] == 320);
	assert(g.field[6].damage[PLAYER][2] == 0);
	late_game();
	castle_found(6, AI, 7, 50);
	for (slot = 0; slot < SLOTS; slot++) g.castle[6].slot[slot] = 2;
	g.troops[6][PLAYER][4] = g.troops[6][PLAYER][7] = 1;
	battle_step();
	assert(g.troops[6][PLAYER][4] == 0);
	assert(g.field[6].damage[PLAYER][2] == 560);
}

static void test_shield_healing(void) {
	game_new();
	g.castle[0].health[B_CASTLE] = 50;
	g.castle[0].shield_stock[0] = 1;
	assert(game_command(PLAYER, CMD_REPAIR, 0, B_CASTLE) == MSG_OK);
	assert(g.castle[0].health[B_CASTLE] == 60);
	late_game();
	g.castle[0].health[B_CASTLE] = 20;
	g.castle[0].shield_stock[2] = 1;
	assert(game_command(PLAYER, CMD_REPAIR, 0, B_CASTLE) == MSG_OK);
	assert(g.castle[0].health[B_CASTLE] == 80);
}

static void test_combat_sounds(void) {
	game_new();
	assert(combat_sound(0) == 0);
	g.troops[0][AI][0] = 1;
	assert(combat_sound(0) == 2);
	g.troops[0][PLAYER][0] = 1;
	assert(combat_sound(0) == 1);
	g.troops[0][PLAYER][0] = 0;
	g.castle[0].slot[0] = 1;
	assert(combat_sound(0) == 1);
	g.castle[0].slot[0] = 0;
	g.team[AI] = g.team[PLAYER];
	assert(combat_sound(0) == 0);
	g.team[AI] = AI;
	castle_clear(&g.castle[0]);
	assert(combat_sound(0) == 0);
	g.troops[0][PLAYER][0] = 1;
	assert(combat_sound(0) == 1);
	late_game();
	g.start_epoch = 8;
	g.troops[0][AI][3] = 1; /* the rocket has no ordinary building strength */
	assert(combat_sound(0) == 0);
}

static void test_alliances(void) {
	u8 i, result = MSG_DECLINED;
	game_new();
	g.troops[6][PLAYER][0] = g.troops[6][AI][0] = 10;
	assert(combat_on_field(6));
	g.castle[15].free_people = 900;     /* a strong third side helps */
	for (i = 0; i < 50 && result != MSG_ACCEPTED; i++) {
		g.player_wait[AI] = 0;
		result = game_command(PLAYER, CMD_ALLY, 0, AI);
	}
	assert(result == MSG_ACCEPTED && !HOSTILE(PLAYER, AI));
	assert(g.events & (1u << EV_YES));
	assert(!combat_on_field(6));
	for (i = 0; i < 4; i++) game_step();
	assert(g.troops[6][PLAYER][0] == 10 && g.troops[6][AI][0] == 10);
	/* two sides have to remain */
	g.player_wait[2] = 0;
	assert(game_command(PLAYER, CMD_ALLY, 0, 2) != MSG_ONE_SIDE);
	for (i = 1; i < PARTIES; i++) g.team[i] = 0;
	g.team[3] = 3;
	g.player_wait[3] = 0;
	assert(game_command(PLAYER, CMD_ALLY, 0, 3) == MSG_ONE_SIDE);
	assert(game_command(PLAYER, CMD_BREAK, 0, 0) == MSG_OK);
	assert(HOSTILE(PLAYER, AI) && HOSTILE(PLAYER, 2) && !HOSTILE(AI, 2));
	/* a request of the computer waits for the answer */
	game_new();
	g.asking = 2;
	g.ask_time = ASK_STEPS;
	assert(game_command(PLAYER, CMD_ANSWER, 0, 1) == MSG_ACCEPTED);
	assert(g.asking == NOBODY && !HOSTILE(PLAYER, 2));
	/* the last side standing fights it out */
	castle_clear(&g.castle[3]);
	castle_clear(&g.castle[12]);
	game_step();
	assert(HOSTILE(PLAYER, 2) && !g.result);
}

/* The player is played by a computer of a chosen level. */
static u8 ai_game(u16 seed, u8 player, u8 enemies) {
	u16 s;
	u8 p;
	g.rng = seed;
	game_new();
	g.level[PLAYER] = player;
	for (p = 1; p < PARTIES; p++) g.level[p] = enemies;
	for (s = 1; s <= 8000 && !g.result; s++) {
		game_step();
		if ((s & 7) < 7 && (s & 1) == 0) ai_step((u8)((s & 7) >> 1) + 1);
		if ((s & 7) == 7) ai_step(PLAYER);
	}
	return g.result;
}

static void balance(const char *name, u8 player, u8 enemies) {
	u16 seed, result[3] = {0, 0, 0};
	for (seed = 0; seed < 100; seed++) result[ai_game(seed * 97, player, enemies)]++;
	printf("%s: won %u, lost %u, open %u\n", name,
		result[RESULT_WON], result[RESULT_LOST], result[RESULT_NONE]);
	fflush(stdout);
	if (enemies == LEVEL_EASY && player > LEVEL_EASY)
		assert(result[RESULT_WON] > result[RESULT_LOST]);
}

int main(void) {
	test_commands();
	test_free_person_reserve();
	test_factory_epoch_boundary();
	test_selected_recipe_and_forgetting();
	test_resource_layout_and_progression();
	test_randomized_deposits();
	test_rocket(0);
	test_rocket(1);
	test_planes();
	test_mobile_air_defence();
	test_defender_air_levels();
	test_shield_healing();
	test_combat_sounds();
	test_alliances();
	balance("medium player, easy enemies", LEVEL_MEDIUM, LEVEL_EASY);
	balance("hard player, easy enemies", LEVEL_HARD, LEVEL_EASY);
	balance("medium player, hard enemies", LEVEL_MEDIUM, LEVEL_HARD);
	puts("play rules ok");
	return 0;
}
