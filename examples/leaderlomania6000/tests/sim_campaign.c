/* Plays the campaign islands on the PC to judge the balance. A computer of the
 * given level takes the player's place; every island is played many times.
 *
 *   sim_campaign [games [people-per-island]]
 *
 * people 0 = a third of the pool, as the menu proposes. */
#include <stdio.h>
#include <stdlib.h>
#include "../play/campaign.h"

#define STEPS 12000

static const char *const level_names[] = {"easy", "medium", "hard"};

static u8 play(u8 island, u16 people, u8 player, u8 enemies, u16 seed) {
	u8 order[PARTIES], i, j, t, epoch = island / 3 + 1;
	u16 s;
	g.rng = seed;
	setup.custom = 1;
	setup.campaign = 1;
	setup.epoch = epoch;
	setup.level = enemies;
	setup.opponents = island % 3 + 1;
	setup.people = people;
	setup.ai_people = campaign_ai(epoch, people);
	for (i = 0; i < FIELDS / 2; i++) {
		setup.terrain[i * 2] = islands[island][i] >> 4;
		setup.terrain[i * 2 + 1] = islands[island][i] & 15;
	}
	game_new();
	g.level[PLAYER] = player;
	for (i = 0; i <= setup.opponents; i++) order[i] = i;
	for (i = setup.opponents; i; i--) {
		j = random_below(i + 1);
		t = order[i];
		order[i] = order[j];
		order[j] = t;
	}
	for (i = 0; i <= setup.opponents; i++) {
		/* the player chooses like a computer, with his own number of people */
		if (order[i] == PLAYER) {
			setup.ai_people = people;
			place_computer(PLAYER);
			setup.ai_people = campaign_ai(epoch, people);
		} else place_computer(order[i]);
	}
	for (s = 1; s <= STEPS && !g.result; s++) {
		game_step();
		/* When a party decides matters a lot (stock is gathered every 8th
		 * step), so the stand-in for the player gets the best slot too, in
		 * half of the games before and else after the first computer. */
		if (!(s & 7) && (seed & 1)) ai_step(PLAYER);
		if ((s & 7) < 7 && (s & 1) == 0) {
			u8 p = (u8)((s & 7) >> 1) + 1;
			if (p <= setup.opponents) ai_step(p);
		}
		if (!(s & 7) && !(seed & 1)) ai_step(PLAYER);
	}
	return g.result;
}

int main(int argc, char **argv) {
	unsigned games = argc > 1 ? atoi(argv[1]) : 100;
	u16 fixed = argc > 2 ? atoi(argv[2]) : 0;
	u8 player, enemies, epoch, opponents;
	for (player = LEVEL_MEDIUM; player <= LEVEL_HARD; player++)
		for (enemies = LEVEL_EASY; enemies <= LEVEL_HARD; enemies++) {
			printf("player %-6s against %-6s  won/lost in %%, opponents 1 2 3\n",
				level_names[player], level_names[enemies]);
			for (epoch = 1; epoch <= CAMPAIGN_EPOCHS; epoch++) {
				u16 people = fixed ? fixed : 33;
				printf("  epoch %u:", epoch);
				for (opponents = 0; opponents < 3; opponents++) {
					unsigned n, won = 0, lost = 0;
					for (n = 0; n < games; n++) {
						u8 r = play((epoch - 1) * 3 + opponents, people, player,
							enemies, (u16)(n * 97 + 13));
						if (r == RESULT_WON) won++;
						else if (r == RESULT_LOST) lost++;
					}
					printf("  %3u/%-3u", won * 100 / games, lost * 100 / games);
				}
				printf("\n");
				fflush(stdout);
			}
		}
	return 0;
}
