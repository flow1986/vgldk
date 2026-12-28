#ifndef LEADERLOMANIA_GAME_H
#define LEADERLOMANIA_GAME_H

typedef unsigned char game_byte;

#define GAME_HUMAN 1
#define GAME_AI 2
#define GAME_TYPES 3

typedef struct {
	game_byte owner, population, ore, mine, level, tower;
	game_byte troops[2][GAME_TYPES];
} game_sector;

extern const game_byte game_land[16];
extern game_sector game_map[16];
extern game_byte game_result;

void game_init(void);
void game_tick(void);
game_byte game_build(game_byte sector, game_byte player);
game_byte game_research(game_byte sector, game_byte player);
game_byte game_recruit(game_byte sector, game_byte player);
game_byte game_move(game_byte from, game_byte to, game_byte player);

#endif
