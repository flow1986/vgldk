#include "game.h"

const game_byte game_land[16] = {
	1, 1, 1, 1, 1, 0, 1, 0,
	0, 1, 1, 1, 0, 0, 1, 1
};

game_sector game_map[16];
game_byte game_result;
static game_byte phase;

static game_sector *at(game_byte i) {
	return &game_map[i];
}

static game_byte neighbor(game_byte field, game_byte direction) {
	if (direction == 0) return field >= 4 ? field - 4 : 255;
	if (direction == 1) return field < 12 ? field + 4 : 255;
	if (direction == 2) return (field & 3) ? field - 1 : 255;
	return (field & 3) != 3 ? field + 1 : 255;
}

static game_byte valid(game_byte sector, game_byte player) {
	return sector < 16 && player >= GAME_HUMAN && player <= GAME_AI &&
		game_land[sector] && !game_result;
}

static unsigned int total(game_byte sector, game_byte player) {
	game_byte type;
	unsigned int sum = 0;
	for (type = 0; type < GAME_TYPES; type++)
		sum += at(sector)->troops[player - 1][type];
	return sum;
}

static unsigned int strength(game_byte sector, game_byte player) {
	game_byte *t = at(sector)->troops[player - 1];
	return t[0] + 2 * t[1] + 3 * t[2];
}

static void lose_troops(game_byte sector, game_byte player, game_byte amount) {
	game_byte type, *count;
	for (type = 0; type < GAME_TYPES && amount; type++) {
		count = &at(sector)->troops[player - 1][type];
		if (*count > amount) {
			*count -= amount;
			return;
		}
		amount -= *count;
		*count = 0;
	}
}

void game_init(void) {
	unsigned int i;
	game_byte *p = (game_byte *)game_map;
	for (i = 0; i < sizeof(game_map); i++) p[i] = 0;
	game_map[0].owner = GAME_HUMAN;
	game_map[15].owner = GAME_AI;
	game_map[0].population = game_map[15].population = 25;
	game_map[0].ore = game_map[15].ore = 25;
	game_map[0].tower = game_map[15].tower = 100;
	game_map[0].troops[0][0] = game_map[15].troops[1][0] = 15;
	game_result = 0;
	phase = 0;
}

game_byte game_build_kind(game_byte sector, game_byte player, game_byte kind) {
	game_sector *s;
	game_byte *building, cost;
	if (!valid(sector, player)) return 0;
	s = at(sector);
	if (s->owner != player || kind > 2) return 0;
	building = kind == 0 ? &s->mine : kind == 1 ? &s->factory : &s->lab;
	cost = kind == 0 ? 15 : kind == 1 ? 25 : 20;
	if (*building || s->construction || s->ore < cost || (kind && s->rare < 5)) return 0;
	s->ore -= cost;
	if (kind) s->rare -= 5;
	s->construction = kind + 1;
	s->construction_progress = 0;
	return 1;
}

game_byte game_build(game_byte sector, game_byte player) {
	return game_build_kind(sector, player, 0);
}

game_byte game_assign(game_byte sector, game_byte player, game_byte job, game_byte add) {
	game_sector *s;
	game_byte *count;
	if (!valid(sector, player) || job > 2 || add > 1) return 0;
	s = at(sector);
	if (s->owner != player) return 0;
	count = job == 0 ? &s->workers : job == 1 ? &s->researchers : &s->builders;
	if (add) {
		if (!s->population || *count >= 99) return 0;
		s->population--;
		(*count)++;
	} else {
		if (!*count || s->population >= 99) return 0;
		(*count)--;
		s->population++;
	}
	return 1;
}

game_byte game_research(game_byte sector, game_byte player) {
	game_sector *s;
	if (!valid(sector, player)) return 0;
	s = at(sector);
	if (s->owner != player || s->level >= 2 || s->progress || s->ore < 20 ||
	    (s->level && (!s->lab || s->rare < 5))) return 0;
	s->ore -= 20;
	if (s->level) s->rare -= 5;
	s->progress = 1;
	return 1;
}

game_byte game_recruit(game_byte sector, game_byte player) {
	game_sector *s;
	game_byte *count;
	if (!valid(sector, player)) return 0;
	s = at(sector);
	if (s->owner != player || !s->population || s->ore < s->level + 1 ||
	    (s->level && !s->factory) || (s->level == 2 && !s->rare) ||
	    total(sector, player == GAME_HUMAN ? GAME_AI : GAME_HUMAN)) return 0;
	count = &s->troops[player - 1][s->level];
	if (*count >= 99) return 0;
	(*count)++;
	s->population--;
	s->ore -= s->level + 1;
	if (s->level == 2) s->rare--;
	return 1;
}

game_byte game_move(game_byte from, game_byte to, game_byte player) {
	game_byte direction, type, adjacent = 0;
	game_sector *src, *dst;
	if (!valid(from, player) || !valid(to, player)) return 0;
	for (direction = 0; direction < 4; direction++)
		if (neighbor(from, direction) == to) adjacent = 1;
	if (!adjacent || !total(from, player)) return 0;
	src = at(from);
	dst = at(to);
	for (type = 0; type < GAME_TYPES; type++)
		if ((unsigned int)src->troops[player - 1][type] +
		    dst->troops[player - 1][type] > 99) return 0;
	for (type = 0; type < GAME_TYPES; type++) {
		dst->troops[player - 1][type] += src->troops[player - 1][type];
		src->troops[player - 1][type] = 0;
	}
	return 1;
}

static void ai_step(void) {
	game_byte distance[16], queue[16], head = 0, tail = 0;
	game_byte i, d, next, best, best_distance;
	for (i = 0; i < 16; i++) {
		distance[i] = 255;
		if (game_map[i].owner == GAME_HUMAN) {
			distance[i] = 0;
			queue[tail++] = i;
		}
		if (game_map[i].owner == GAME_AI) {
			if (!game_map[i].mine && game_map[i].ore >= 25) game_build(i, GAME_AI);
			if (!game_map[i].workers) game_assign(i, GAME_AI, 0, 1);
			if (game_map[i].construction && !game_map[i].builders)
				game_assign(i, GAME_AI, 2, 1);
			if (total(i, GAME_AI) < 15) game_recruit(i, GAME_AI);
		}
	}
	while (head < tail) {
		i = queue[head++];
		for (d = 0; d < 4; d++) {
			next = neighbor(i, d);
			if (next < 16 && game_land[next] && distance[next] == 255) {
				distance[next] = distance[i] + 1;
				queue[tail++] = next;
			}
		}
	}
	for (i = 0; i < 16; i++) {
		if (total(i, GAME_AI) < 10 || distance[i] == 0 || distance[i] == 255)
			continue;
		best = 255;
		best_distance = distance[i];
		for (d = 0; d < 4; d++) {
			next = neighbor(i, d);
			if (next < 16 && game_land[next] && distance[next] < best_distance) {
				best = next;
				best_distance = distance[next];
			}
		}
		if (best < 16 && game_move(i, best, GAME_AI)) return;
	}
}

void game_tick(void) {
	game_byte i, damage, human_owned = 0, ai_owned = 0;
	unsigned int human, ai, defender, attacker, value;
	game_sector *s;
	if (game_result) return;
	phase++;
	if (phase == 24) phase = 0;
	for (i = 0; i < 16; i++) {
		s = at(i);
		if (!game_land[i]) continue;
		human = total(i, GAME_HUMAN);
		ai = total(i, GAME_AI);
		if (human && ai) {
			human = strength(i, GAME_HUMAN);
			ai = strength(i, GAME_AI);
			lose_troops(i, GAME_HUMAN, 1 + ai / 10);
			lose_troops(i, GAME_AI, 1 + human / 10);
			human = total(i, GAME_HUMAN);
			ai = total(i, GAME_AI);
		}
		if (!s->owner) {
			if ((human && !ai) || (ai && !human)) {
				game_byte builder = human ? 0 : 128;
				if ((s->build_progress & 128) != builder) s->build_progress = builder;
				value = (s->build_progress & 127) + 1 + ((human ? human : ai) >> 3);
				if (value >= 8) {
					s->owner = human ? GAME_HUMAN : GAME_AI;
					s->tower = 50;
					s->build_progress = 0;
					if (s->population < 99) {
						lose_troops(i, s->owner, 1);
						s->population++;
					}
				} else s->build_progress = builder | value;
			} else s->build_progress = 0;
		}
		defender = s->owner == GAME_HUMAN ? human : ai;
		attacker = s->owner == GAME_HUMAN ? ai : human;
		if (s->owner && !defender && attacker) {
			damage = 1 + strength(i, s->owner == GAME_HUMAN ? GAME_AI : GAME_HUMAN) / 5;
			if (damage >= s->tower) {
				s->owner = s->owner == GAME_HUMAN ? GAME_AI : GAME_HUMAN;
				s->tower = 50;
			} else s->tower -= damage;
		}
		if (s->owner) {
			if (s->construction && s->builders) {
				value = s->construction_progress + s->builders;
				if (value >= 20) {
					if (s->construction == 1) s->mine = 100;
					else if (s->construction == 2) s->factory = 100;
					else s->lab = 100;
					s->construction = s->construction_progress = 0;
					value = s->population + s->builders;
					s->population = value > 99 ? 99 : value;
					s->builders = value > 99 ? value - 99 : 0;
				} else s->construction_progress = value;
			}
			if (!(phase & 3)) {
				value = s->population;
				if (value) {
					value = s->population + 1 + value / 20;
					s->population = value > 99 ? 99 : value;
				}
				if (s->mine && s->workers && s->rare < 99) s->rare++;
			}
			if (!(phase & 1)) {
				value = s->ore + s->workers;
				s->ore = value > 99 ? 99 : value;
			}
			if (s->progress && s->researchers) {
				value = s->progress + s->researchers;
				if (value >= 21) {
					s->level++;
					s->progress = 0;
					value = s->population + s->researchers;
					s->population = value > 99 ? 99 : value;
					s->researchers = value > 99 ? value - 99 : 0;
				} else s->progress = value;
			}
		}
		if (s->owner == GAME_HUMAN) human_owned++;
		if (s->owner == GAME_AI) ai_owned++;
	}
	if (!human_owned) game_result = GAME_AI;
	else if (!ai_owned) game_result = GAME_HUMAN;
	else if (!(phase % 6)) ai_step();
}
