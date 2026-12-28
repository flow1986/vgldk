#include <assert.h>
#include <stdio.h>
#include "../game.h"

static void economy_and_actions(void) {
	game_init();
	assert(game_map[0].owner == GAME_HUMAN);
	assert(!game_build(15, GAME_HUMAN));
	assert(!game_build(5, GAME_HUMAN));
	assert(game_build(0, GAME_HUMAN));
	assert(!game_build(0, GAME_HUMAN));
	assert(game_map[0].ore == 10);
	assert(!game_research(0, GAME_HUMAN));
	assert(game_recruit(0, GAME_HUMAN));
	assert(game_map[0].population == 20 && game_map[0].ore == 5);
	assert(game_map[0].troops[0][0] == 20);
	game_map[0].ore = 60;
	assert(game_research(0, GAME_HUMAN));
	assert(game_research(0, GAME_HUMAN));
	assert(!game_research(0, GAME_HUMAN));
	assert(game_recruit(0, GAME_HUMAN));
	assert(game_map[0].troops[0][2] == 5);
	game_map[0].troops[0][2] = 95;
	assert(!game_recruit(0, GAME_HUMAN));
	game_map[0].troops[0][2] = 0;
	game_map[0].troops[1][0] = 1;
	assert(!game_recruit(0, GAME_HUMAN));
	game_map[0].troops[1][0] = 0;
	game_map[0].population = 99;
	game_map[0].ore = 99;
	game_tick();
	game_tick();
	game_tick();
	game_tick();
	assert(game_map[0].population == 99 && game_map[0].ore == 99);
}

static void movement_and_combat(void) {
	game_init();
	assert(!game_move(0, 5, GAME_HUMAN));
	assert(!game_move(0, 4, 0));
	assert(!game_move(0, 2, GAME_HUMAN));
	game_map[1].troops[0][0] = 90;
	assert(!game_move(0, 1, GAME_HUMAN));
	assert(game_map[0].troops[0][0] == 15 && game_map[1].troops[0][0] == 90);
	game_map[1].troops[0][0] = 0;
	assert(game_move(0, 1, GAME_HUMAN));
	game_tick();
	assert(game_map[1].owner == GAME_HUMAN && game_map[1].tower == 50);
	game_map[1].troops[1][0] = 10;
	game_tick();
	assert(game_map[1].troops[0][0] == 13);
	assert(game_map[1].troops[1][0] == 8);
	assert(game_map[1].tower == 50);

	game_init();
	game_map[1].troops[0][0] = 10;
	game_map[1].troops[1][0] = 10;
	game_tick();
	assert(game_map[1].owner == 0);
	assert(game_map[1].troops[0][0] == 8 && game_map[1].troops[1][0] == 8);

	game_init();
	for (int player = 0; player < 2; player++)
		for (int type = 0; type < 3; type++) game_map[1].troops[player][type] = 99;
	game_tick();
	assert(game_map[1].troops[0][0] == 69 && game_map[1].troops[1][0] == 69);
}

static void ai_and_end_conditions(void) {
	game_init();
	game_tick();
	game_tick();
	game_tick();
	game_tick();
	game_tick();
	game_tick();
	assert(game_map[15].troops[1][0] == 0);
	assert(game_map[11].troops[1][0] >= 15);
	game_tick();
	assert(game_map[11].owner == GAME_AI);

	game_init();
	game_map[15].troops[1][0] = 0;
	game_map[15].tower = 1;
	game_map[15].troops[0][0] = 10;
	game_tick();
	assert(game_map[15].owner == GAME_HUMAN && game_result == GAME_HUMAN);
	assert(!game_recruit(0, GAME_HUMAN));
	game_tick();
	assert(game_result == GAME_HUMAN);

	game_init();
	game_map[0].troops[0][0] = 0;
	game_map[0].tower = 1;
	game_map[0].troops[1][0] = 10;
	game_tick();
	assert(game_map[0].owner == GAME_AI && game_result == GAME_AI);
}

static void complete_games(void) {
	static const game_byte path[] = {0, 1, 2, 6, 10, 11, 15};
	unsigned int i;
	game_init();
	for (i = 0; i < 4; i++) assert(game_recruit(0, GAME_HUMAN));
	for (i = 0; i < sizeof(path) - 1; i++)
		assert(game_move(path[i], path[i + 1], GAME_HUMAN));
	for (i = 0; i < 200 && !game_result; i++) game_tick();
	assert(game_result == GAME_HUMAN);

	game_init();
	for (i = 0; i < 500 && !game_result; i++) game_tick();
	assert(game_result == GAME_AI);
}

static unsigned int random_state = 1;

static unsigned int next_random(void) {
	random_state ^= random_state << 13;
	random_state ^= random_state >> 17;
	random_state ^= random_state << 5;
	return random_state;
}

static void randomized_invariants(void) {
	unsigned int run, step, i, player, type;
	for (run = 0; run < 20; run++) {
		game_init();
		for (step = 0; step < 500; step++) {
			game_byte from = next_random() % 20, to = next_random() % 20;
			game_byte actor = next_random() % 4;
			switch (next_random() % 4) {
			case 0: game_build(from, actor); break;
			case 1: game_research(from, actor); break;
			case 2: game_recruit(from, actor); break;
			default: game_move(from, to, actor); break;
			}
			game_tick();
			assert(game_result <= GAME_AI);
			for (i = 0; i < 16; i++) {
				game_sector *s = &game_map[i];
				assert(s->owner <= GAME_AI && s->population <= 99 && s->ore <= 99);
				assert(s->level <= 2 && s->tower <= 100);
				assert(s->mine == 0 || s->mine == 100);
				if (!game_land[i]) assert(!s->owner && !s->tower);
				for (player = 0; player < 2; player++)
					for (type = 0; type < GAME_TYPES; type++) {
						assert(s->troops[player][type] <= 99);
						if (!game_land[i]) assert(!s->troops[player][type]);
					}
			}
		}
	}
}

int main(void) {
	economy_and_actions();
	movement_and_combat();
	ai_and_end_conditions();
	complete_games();
	randomized_invariants();
	puts("Game rules: OK");
	return 0;
}
