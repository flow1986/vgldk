#ifndef LEADERLOMANIA_GAME_H
#define LEADERLOMANIA_GAME_H

typedef unsigned char game_byte;

#define GAME_HUMAN 1
#define GAME_AI 2
#define GAME_TYPES 3

typedef struct {
	game_byte owner, population, ore, mine, level, tower;
	game_byte troops[2][GAME_TYPES];
	/* progress: 0 idle, 1..20 research; build_progress: low 7 bits ticks,
	   high bit AI builder. population counts only unassigned civilians. */
	game_byte workers, researchers, rare, factory, lab, progress, build_progress;
	game_byte builders, construction, construction_progress;
} game_sector;

extern const game_byte game_land[16];
extern game_sector game_map[16];
extern game_byte game_result;

void game_init(void);
void game_tick(void);
/* Provisional balance. Actions return 1 on success, otherwise change nothing.
   Building projects: mine 15 ore; factory 25 ore + 5 rare;
   lab 20 ore + 5 rare. One builder adds one of 20 points per tick;
   builders return to the free population as space allows on completion.
   Research: 20 ore; level 2 also needs a lab and 5 rare. One researcher
   contributes one point per tick; 20 points finish the active project.
   Researchers return to the free population as space allows on completion.
   Recruit one person at the current level for 1/2/3 ore; levels 1 and 2
   need a factory, level 2 also costs one rare.
   Assign job 0 workers, 1 researchers or 2 builders; add is 1 to assign,
   0 to return. */
game_byte game_build(game_byte sector, game_byte player);
game_byte game_build_kind(game_byte sector, game_byte player, game_byte kind);
game_byte game_assign(game_byte sector, game_byte player, game_byte job, game_byte add);
game_byte game_research(game_byte sector, game_byte player);
game_byte game_recruit(game_byte sector, game_byte player);
game_byte game_move(game_byte from, game_byte to, game_byte player);

/* Tick order: simultaneous combat, neutral construction/tower attack,
   economy/research, victory, then AI every sixth tick. Uncontested neutral
   construction needs 8 points; each tick adds 1 + troops/8 points. If space
   permits one builder becomes a free civilian on completion. Ownership changes keep
   civilians, assignments, stock, buildings, research and surviving troops.
   Every fourth tick free civilians generate 1 + free/20 free people
   if any are free, and a staffed mine produces one rare. Every second tick each
   worker produces one ore. Population and stocks saturate at 99.
   Troop strength is 1/2/3; simultaneous losses are 1 + enemy strength/10,
   weakest first. An undefended tower takes 1 + attacking strength/5 damage. */
#endif
