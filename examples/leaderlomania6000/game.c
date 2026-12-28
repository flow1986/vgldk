#include "game.h"

const game_byte game_land[16] = {
	1, 1, 1, 1, 1, 0, 1, 0,
	0, 1, 1, 1, 0, 0, 1, 1
};

game_sector game_map[16];
game_byte game_result;
static game_byte phase;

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
		sum += game_map[sector].troops[player - 1][type];
	return sum;
}

static void lose_troops(game_byte sector, game_byte player, game_byte amount) {
	game_byte type, *count;
	for (type = 0; type < GAME_TYPES && amount; type++) {
		count = &game_map[sector].troops[player - 1][type];
		if (*count > amount) {
			*count -= amount;
			return;
		}
		amount -= *count;
		*count = 0;
	}
}

void game_init(void) {
	game_byte i, player, type;
	for (i = 0; i < 16; i++) {
		game_map[i].owner = 0;
		game_map[i].population = 0;
		game_map[i].ore = 0;
		game_map[i].mine = 0;
		game_map[i].level = 0;
		game_map[i].tower = 0;
		for (player = 0; player < 2; player++)
			for (type = 0; type < GAME_TYPES; type++)
				game_map[i].troops[player][type] = 0;
	}
	game_map[0].owner = GAME_HUMAN;
	game_map[15].owner = GAME_AI;
	game_map[0].population = game_map[15].population = 25;
	game_map[0].ore = game_map[15].ore = 25;
	game_map[0].tower = game_map[15].tower = 100;
	game_map[0].troops[0][0] = game_map[15].troops[1][0] = 15;
	game_result = 0;
	phase = 0;
}

game_byte game_build(game_byte sector, game_byte player) {
	game_sector *s;
	if (!valid(sector, player)) return 0;
	s = &game_map[sector];
	if (s->owner != player || s->mine || s->ore < 15) return 0;
	s->ore -= 15;
	s->mine = 100;
	return 1;
}

game_byte game_research(game_byte sector, game_byte player) {
	game_sector *s;
	if (!valid(sector, player)) return 0;
	s = &game_map[sector];
	if (s->owner != player || s->level >= 2 || s->ore < 20) return 0;
	s->ore -= 20;
	s->level++;
	return 1;
}

game_byte game_recruit(game_byte sector, game_byte player) {
	game_sector *s;
	game_byte *count;
	if (!valid(sector, player)) return 0;
	s = &game_map[sector];
	if (s->owner != player || s->population < 5 || s->ore < 5 ||
	    total(sector, player == GAME_HUMAN ? GAME_AI : GAME_HUMAN)) return 0;
	count = &s->troops[player - 1][s->level];
	if (*count > 94) return 0;
	*count += 5;
	s->population -= 5;
	s->ore -= 5;
	return 1;
}

game_byte game_move(game_byte from, game_byte to, game_byte player) {
	game_byte direction, type, adjacent = 0;
	if (!valid(from, player) || !valid(to, player)) return 0;
	for (direction = 0; direction < 4; direction++)
		if (neighbor(from, direction) == to) adjacent = 1;
	if (!adjacent || !total(from, player)) return 0;
	for (type = 0; type < GAME_TYPES; type++)
		if ((unsigned int)game_map[from].troops[player - 1][type] +
		    game_map[to].troops[player - 1][type] > 99) return 0;
	for (type = 0; type < GAME_TYPES; type++) {
		game_map[to].troops[player - 1][type] += game_map[from].troops[player - 1][type];
		game_map[from].troops[player - 1][type] = 0;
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
	unsigned int human, ai, defender, attacker;
	game_sector *s;
	if (game_result) return;
	phase++;
	if (phase == 24) phase = 0;
	for (i = 0; i < 16; i++) {
		s = &game_map[i];
		if (!game_land[i]) continue;
		if (s->owner) {
			if (!(phase & 3) && s->population < 99) s->population++;
			if (!(phase & 1) && s->ore < 99) {
				s->ore++;
				if (s->mine && s->ore < 99) s->ore++;
			}
		}
		human = total(i, GAME_HUMAN);
		ai = total(i, GAME_AI);
		if (human && ai) {
			lose_troops(i, GAME_HUMAN, 1 + ai / 10);
			lose_troops(i, GAME_AI, 1 + human / 10);
			human = total(i, GAME_HUMAN);
			ai = total(i, GAME_AI);
		}
		if (!s->owner && ((human && !ai) || (ai && !human))) {
			s->owner = human ? GAME_HUMAN : GAME_AI;
			s->tower = 50;
			s->population = 10;
		}
		defender = s->owner == GAME_HUMAN ? human : ai;
		attacker = s->owner == GAME_HUMAN ? ai : human;
		if (s->owner && !defender && attacker) {
			damage = 1 + attacker / 5;
			if (damage >= s->tower) {
				s->owner = s->owner == GAME_HUMAN ? GAME_AI : GAME_HUMAN;
				s->tower = 50;
				s->population = 10;
				s->ore = s->mine = s->level = 0;
			} else s->tower -= damage;
		}
		if (s->owner == GAME_HUMAN) human_owned++;
		if (s->owner == GAME_AI) ai_owned++;
	}
	if (!human_owned) game_result = GAME_AI;
	else if (!ai_owned) game_result = GAME_HUMAN;
	else if (!(phase % 6)) ai_step();
}
