#include <assert.h>
#include <stdio.h>
#include "../dev_process/sources/game.h"

static void tick(unsigned int count) {
	while (count--) game_tick();
}

static void economy(void) {
	game_sector *s;
	game_init();
	game_map[15].population = 0;
	game_map[15].troops[1][0] = 0;
	s = &game_map[0];
	assert(!game_assign(0, GAME_AI, 0, 1));
	assert(!game_assign(0, GAME_HUMAN, 3, 1));
	assert(!game_assign(0, GAME_HUMAN, 0, 2));
	assert(!game_assign(0, GAME_HUMAN, 0, 0));
	assert(game_assign(0, GAME_HUMAN, 0, 1));
	assert(game_assign(0, GAME_HUMAN, 1, 1));
	assert(s->population == 23 && s->workers == 1 && s->researchers == 1);
	assert(game_assign(0, GAME_HUMAN, 0, 0));
	assert(s->population == 24 && !s->workers);
	assert(game_assign(0, GAME_HUMAN, 0, 1));
	assert(game_build(0, GAME_HUMAN));
	assert(!game_build_kind(0, GAME_HUMAN, 0));
	assert(!game_build_kind(0, GAME_HUMAN, 3));
	assert(!game_build_kind(0, GAME_HUMAN, 1));
	tick(4);
	assert(s->population == 25 && s->ore == 12 && !s->rare);
	assert(s->construction == 1 && !s->construction_progress && !s->mine);
	for (int i = 0; i < 5; i++) assert(game_assign(0, GAME_HUMAN, 2, 1));
	tick(3);
	assert(!s->mine && s->construction_progress == 15);
	tick(1);
	assert(s->mine == 100 && !s->builders && !s->construction);
	s->population = 0;
	s->workers = 10;
	s->researchers = 5;
	tick(4);
	assert(s->population == 0);
	s->population = 95;
	s->workers = 10;
	s->ore = 98;
	s->rare = 99;
	tick(4);
	assert(s->population == 99 && s->ore == 99 && s->rare == 99);
	assert(!game_assign(0, GAME_HUMAN, 0, 0));
	assert(s->workers == 10);

	game_init();
	game_map[0].population = 0;
	game_map[0].workers = 40;
	game_map[1].owner = GAME_HUMAN;
	game_map[1].tower = 100;
	game_map[1].population = 10;
	game_map[2].owner = GAME_HUMAN;
	game_map[2].tower = 100;
	game_map[2].population = 40;
	tick(4);
	assert(game_map[0].population == 0);
	assert(game_map[1].population == 11);
	assert(game_map[2].population == 43);
}

static void research_and_weapons(void) {
	game_sector *s;
	game_init();
	game_map[15].population = 0;
	game_map[15].troops[1][0] = 0;
	s = &game_map[0];
	assert(game_recruit(0, GAME_HUMAN));
	assert(s->population == 24 && s->ore == 24 && s->troops[0][0] == 16);
	assert(game_research(0, GAME_HUMAN));
	assert(!game_research(0, GAME_HUMAN));
	tick(2);
	assert(s->level == 0 && s->progress == 1);
	assert(game_assign(0, GAME_HUMAN, 1, 1));
	tick(19);
	assert(s->level == 0 && s->progress == 20);
	tick(1);
	assert(s->level == 1 && s->progress == 0 && !s->researchers);
	s->ore = 99;
	assert(!game_recruit(0, GAME_HUMAN));
	assert(!game_research(0, GAME_HUMAN));
	s->rare = 10;
	assert(game_build_kind(0, GAME_HUMAN, 1));
	assert(s->ore == 74 && s->rare == 5);
	assert(!game_build_kind(0, GAME_HUMAN, 1));
	assert(!game_recruit(0, GAME_HUMAN));
	for (int i = 0; i < 5; i++) assert(game_assign(0, GAME_HUMAN, 2, 1));
	tick(4);
	assert(s->factory == 100 && !s->builders);
	assert(game_recruit(0, GAME_HUMAN));
	assert(s->troops[0][1] == 1 && s->ore == 72 && s->rare == 5);
	assert(game_build_kind(0, GAME_HUMAN, 2));
	assert(s->ore == 52 && !s->rare);
	assert(!game_research(0, GAME_HUMAN));
	for (int i = 0; i < 5; i++) assert(game_assign(0, GAME_HUMAN, 2, 1));
	tick(4);
	assert(s->lab == 100 && !s->builders);
	s->rare = 5;
	assert(game_research(0, GAME_HUMAN));
	assert(s->ore == 32 && s->rare == 0);
	assert(game_assign(0, GAME_HUMAN, 1, 1));
	tick(20);
	assert(s->level == 2 && !s->progress);
	assert(!game_recruit(0, GAME_HUMAN));
	s->rare = 1;
	assert(game_recruit(0, GAME_HUMAN));
	assert(s->troops[0][2] == 1 && !s->rare);
	assert(!game_research(0, GAME_HUMAN));
	s->troops[0][2] = 99;
	s->rare = 1;
	assert(!game_recruit(0, GAME_HUMAN));
	assert(s->rare == 1);
	s->troops[1][0] = 1;
	assert(!game_recruit(0, GAME_HUMAN));

	game_init();
	s = &game_map[0];
	s->population = 99;
	s->researchers = 2;
	s->progress = 20;
	tick(1);
	assert(s->level == 1 && s->population == 99 && s->researchers == 2);
}

static void construction_assignments(void) {
	game_sector *s;
	game_init();
	s = &game_map[0];
	assert(game_build_kind(0, GAME_HUMAN, 0));
	assert(!game_build_kind(0, GAME_HUMAN, 1));
	tick(2);
	assert(!s->construction_progress && !s->mine);
	assert(game_assign(0, GAME_HUMAN, 2, 1));
	assert(game_assign(0, GAME_HUMAN, 2, 1));
	tick(3);
	assert(s->construction_progress == 6);
	assert(game_assign(0, GAME_HUMAN, 2, 0));
	tick(2);
	assert(s->construction_progress == 8);
	s->population = 99;
	tick(12);
	assert(s->mine == 100 && !s->construction && s->builders == 1);
	assert(!game_assign(0, GAME_HUMAN, 2, 0));
	s->population = 98;
	assert(game_assign(0, GAME_HUMAN, 2, 0));
	assert(s->population == 99 && !s->builders);
}

static void movement_building_and_combat(void) {
	game_sector *s;
	game_init();
	assert(!game_move(0, 5, GAME_HUMAN));
	assert(!game_move(0, 2, GAME_HUMAN));
	assert(!game_move(0, 1, 0));
	game_map[1].troops[0][0] = 90;
	assert(!game_move(0, 1, GAME_HUMAN));
	assert(game_map[0].troops[0][0] == 15 && game_map[1].troops[0][0] == 90);
	game_map[1].troops[0][0] = 0;
	assert(game_move(0, 1, GAME_HUMAN));
	s = &game_map[1];
	tick(3);
	assert(!s->owner && s->build_progress == 6 && s->troops[0][0] == 15);
	assert(game_move(1, 0, GAME_HUMAN));
	tick(1);
	assert(!s->build_progress);
	assert(game_move(0, 1, GAME_HUMAN));
	tick(4);
	assert(s->owner == GAME_HUMAN && s->tower == 50 && s->population == 2);
	assert(s->troops[0][0] == 14);

	game_init();
	s = &game_map[1];
	s->troops[0][0] = s->troops[1][0] = 10;
	tick(1);
	assert(!s->owner && !s->build_progress);
	assert(s->troops[0][0] == 8 && s->troops[1][0] == 8);
	game_init();
	s = &game_map[1];
	s->troops[0][0] = 10;
	s->troops[1][2] = 10;
	tick(1);
	assert(s->troops[0][0] == 6 && s->troops[1][2] == 8);
	game_init();
	s = &game_map[1];
	s->troops[1][0] = 10;
	tick(2);
	assert(s->build_progress == 132);
	s->troops[1][0] = 0;
	s->troops[0][0] = 10;
	tick(1);
	assert(s->build_progress == 2);
	tick(3);
	assert(s->owner == GAME_HUMAN);

	game_init();
	s = &game_map[1];
	s->population = 99;
	s->ore = 9;
	s->rare = 8;
	s->troops[0][0] = 1;
	tick(8);
	assert(s->owner == GAME_HUMAN && s->population == 99);
	assert(s->troops[0][0] == 1 && s->ore == 9 && s->rare == 8);

	game_init();
	game_map[1].troops[0][0] = 1;
	game_map[2].troops[0][0] = 16;
	tick(3);
	assert(!game_map[1].owner && game_map[1].build_progress == 3);
	assert(game_map[2].owner == GAME_HUMAN);
}

static void takeover_and_result(void) {
	game_sector *s;
	game_init();
	s = &game_map[1];
	s->owner = GAME_AI;
	s->tower = 2;
	s->population = 17;
	s->workers = 3;
	s->researchers = 2;
	s->ore = 31;
	s->rare = 9;
	s->mine = s->factory = s->lab = 100;
	s->level = 1;
	s->progress = 5;
	s->troops[0][0] = 10;
	tick(1);
	assert(s->owner == GAME_HUMAN && s->tower == 50);
	assert(s->population == 17 && s->workers == 3 && s->researchers == 2);
	assert(s->ore == 31 && s->rare == 9 && s->mine == 100);
	assert(s->factory == 100 && s->lab == 100 && s->level == 1 && s->progress == 7);
	assert(s->troops[0][0] == 10 && !game_result);

	game_init();
	game_map[15].troops[1][0] = 0;
	game_map[15].tower = 1;
	game_map[15].troops[0][0] = 10;
	tick(1);
	assert(game_result == GAME_HUMAN);
	assert(!game_recruit(0, GAME_HUMAN));
	assert(!game_assign(0, GAME_HUMAN, 0, 1));
	tick(1);
	assert(game_result == GAME_HUMAN);

	game_init();
	game_map[0].troops[0][0] = 0;
	game_map[0].tower = 1;
	game_map[0].troops[1][0] = 10;
	tick(1);
	assert(game_result == GAME_AI);
}

static void ai_and_limits(void) {
	game_sector *s;
	game_init();
	tick(6);
	assert(game_map[15].troops[1][0] == 0);
	assert(game_map[11].troops[1][0] >= 15);
	tick(4);
	assert(game_map[11].owner == GAME_AI);

	game_init();
	s = &game_map[1];
	s->troops[0][0] = s->troops[0][1] = s->troops[0][2] = 99;
	s->troops[1][0] = s->troops[1][1] = s->troops[1][2] = 99;
	tick(1);
	assert(s->troops[0][0] == 39 && s->troops[1][0] == 39);
}

static void complete_games(void) {
	static const game_byte path[] = {0, 1, 2, 6, 10, 11, 15};
	unsigned int i;
	game_init();
	for (i = 0; i < 4; i++) assert(game_recruit(0, GAME_HUMAN));
	for (i = 0; i + 1 < sizeof(path); i++)
		assert(game_move(path[i], path[i + 1], GAME_HUMAN));
	for (i = 0; i < 300 && !game_result; i++) game_tick();
	assert(game_result == GAME_HUMAN);
	game_init();
	for (i = 0; i < 500 && !game_result; i++) game_tick();
	assert(game_result == GAME_AI);
}

int main(void) {
	economy();
	research_and_weapons();
	construction_assignments();
	movement_building_and_combat();
	takeover_and_result();
	ai_and_limits();
	complete_games();
	puts("Game rules: OK");
	return 0;
}
