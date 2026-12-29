/* Host test of the play cart rules and AI. */
#include <assert.h>
#include <stdio.h>
#include "../play/lm.h"

#define ROCKET_TROOP 9

static void test_commands(void) {
	castle_t *c;
	game_new();
	c = &g.castle[1];
	assert(c->owner == PLAYER && g.castle[14].owner == ENEMY);
	assert(c->epoch == START_EPOCH && c->free_people == START_PEOPLE);

	/* coal and iron do not count before there is a mine */
	assert(game_command(PLAYER, CMD_RESEARCH_PLAN, 1, 0) == MSG_NO_RESOURCES);
	c->health[B_MINE] = 60;
	assert(game_command(PLAYER, CMD_RESEARCH_PLAN, 1, 0) == MSG_OK);
	assert(game_command(PLAYER, CMD_JOB_ADD, 1, JOB_RESEARCH) == MSG_OK);
	assert(c->free_people == START_PEOPLE - 1 && c->job[JOB_RESEARCH] == 1);
	assert(game_command(PLAYER, CMD_JOB_SUB, 1, JOB_RESEARCH) == MSG_OK);
	assert(c->free_people == START_PEOPLE);
	assert(game_command(ENEMY, CMD_JOB_ADD, 1, JOB_RESEARCH) == MSG_NO_CASTLE);

	assert(game_command(PLAYER, CMD_DEPLOY, 1, 0) == MSG_OK);
	assert(game_command(PLAYER, CMD_MOVE, 1, 14) == MSG_BAD_TARGET);
	assert(is_adjacent(1, 4) && !is_adjacent(3, 4));
	assert(game_command(PLAYER, CMD_MOVE, 1, 4) == MSG_OK);
	assert(field_units(4, PLAYER) == 1 && !field_units(1, PLAYER));
}

/* The rocket flies anywhere, arrives after ROCKET_STEPS and only the
 * epoch 8 defence stops it. */
static void test_rocket(u8 defended) {
	u8 i;
	game_new();
	g.troops[1][PLAYER][ROCKET_TROOP] = 1;
	if (defended) g.castle[14].slot[0] = 3;
	assert(game_command(PLAYER, CMD_MOVE, 1, 14) == MSG_OK);
	assert(g.rocket_time == ROCKET_STEPS && (g.events & (1u << EV_ROCKET)));
	for (i = 0; i < ROCKET_STEPS - 1; i++) game_step();
	assert(g.castle[14].owner == ENEMY);
	game_step();
	assert(!g.rocket_time);
	assert(g.castle[14].owner == (defended ? ENEMY : NOBODY));
	assert(g.result == (defended ? RESULT_NONE : RESULT_WON));
}

/* Ground troops cannot harm a plane, the plane does harm them. */
static void test_planes(void) {
	u8 i;
	game_new();
	g.troops[5][PLAYER][7] = 1;     /* epoch 8 slot: DUESENJ */
	g.troops[5][ENEMY][0] = 20;
	assert(troop_item(7) == &weapons[21]);
	for (i = 0; i < 40; i++) game_step();
	assert(g.troops[5][PLAYER][7] == 1);
	assert(g.troops[5][ENEMY][0] < 20);
}

static void test_ai_game(u8 offset) {
	u16 s;
	u8 used_rocket = 0;
	game_new();
	for (s = 1; s <= 5000 && !g.result; s++) {
		game_step();
		if (!(s & 7)) ai_step(ENEMY);
		if ((s & 7) == offset) ai_step(PLAYER);
		if (g.rocket_time) used_rocket = 1;
	}
	printf("AI game %u: %u steps, result %u, rocket %u\n",
		offset, g.steps, g.result, used_rocket);
	assert(g.result);
}

int main(void) {
	u8 offset;
	test_commands();
	test_rocket(0);
	test_rocket(1);
	test_planes();
	for (offset = 1; offset < 8; offset += 3) test_ai_game(offset);
	puts("play rules ok");
	return 0;
}
