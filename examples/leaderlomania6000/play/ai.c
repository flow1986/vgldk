/* Computer opponent (bank 3). It only acts through game_command().
 * The level decides how many people it uses, when it attacks and how often a
 * decision is taken well: 1, 2 or 3 out of 3. */
#ifdef __SDCC
#pragma bank 3
#endif
#include "lm.h"

#define AI_JOB_BUILD 0
#define AI_JOB_RESEARCH 1
#define AI_JOB_MINE 2
#define AI_JOB_FACTORY 3
#define PLAYER_GRACE 700u

static const u8 jobs[3][4] = {{2, 2, 2, 2}, {4, 3, 3, 3}, {6, 4, 4, 5}};
static const u8 attack_units[3] = {8, 8, 8};
static const u8 keep_free[3] = {60, 40, 40};
static const u16 grace_steps[3] = {700, 600, 600};
static const u16 expand_steps[3] = {600, 400, 300};

static u8 self, level;

static u8 smart(void) {
	if (level == LEVEL_EASY) return random_below(2) == 0;
	return random_below(3) <= level;
}

static u8 command(u8 cmd, u8 field, u8 arg) {
	return game_command(self, cmd, field, arg);
}

static void staff(u8 field, u8 job, u8 wanted) {
	castle_t *c = &g.castle[field];
	while (c->job[job] < wanted && command(CMD_JOB_ADD, field, job) == MSG_OK) {}
	while (c->job[job] > wanted && command(CMD_JOB_SUB, field, job) == MSG_OK) {}
}

static u8 hostile_units(u8 field) {
	u8 p;
	for (p = 0; p < PARTIES; p++)
		if (HOSTILE(p, self) && field_units(field, p)) return 1;
	return 0;
}

static u8 hostile_castle(u8 field) {
	u8 owner = g.castle[field].owner;
	return owner != NOBODY && HOSTILE(owner, self);
}

static u8 materials(u8 field, u8 design) {
	const item_t *item = design_item(design);
	const u8 *recipe = item->recipe[(g.castle[field].recipe_b >> design) & 1];
	u8 i, r;
	for (i = 0; i < 3; i++) {
		if (!recipe[i]) continue;
		r = recipe[i] >> 4;
		if (!deposit_get(field, r) && g.castle[field].stock[r] < (recipe[i] & 15))
			return 0;
	}
	return 1;
}

static u8 choose_product(u8 field) {
	castle_t *c = &g.castle[field];
	u8 d, best = NO_PLAN, strength = 0, k, free_slot = 0, l;
	for (l = 0; l < 2; l++)
		if (!c->slot[l]) free_slot = 1;
	for (k = 3; k--;) {
		d = k * 5 + DESIGN_DEF;
		if (free_slot && !c->def_stock[k] && (c->designs & (1u << d)) && materials(field, d))
			return d;
	}
	for (d = 0; d < DESIGNS; d++) {
		const item_t *item;
		if (d % 5 > 2 || !(c->designs & (1u << d)) || !materials(field, d)) continue;
		item = design_item(d);
		if (item == &weapons[23]) {
			if (!c->armory[(u8)(d / 5 * 3 + d % 5)] && !g.rocket_time) return d;
			continue;
		}
		if (item->strength > strength) {
			strength = item->strength;
			best = d;
		}
	}
	return best;
}

static u8 research_choice(u8 field, u8 design) {
	return design | (recipe_possible(field, design_item(design)->recipe[0]) ? 0 : RECIPE_B);
}

static void research(u8 field) {
	castle_t *c = &g.castle[field];
	u8 d, k, j;
	static const u8 order[5] = {0, DESIGN_DEF, 1, DESIGN_SHIELD, 2};
	if (!smart()) {
		/* a poor choice: any design */
		d = random_below(DESIGNS);
		if (design_check(field, d) == MSG_OK)
			command(CMD_RESEARCH_PLAN, field, research_choice(field, d));
		return;
	}
	for (k = 0; k < 3 && c->research_plan == NO_PLAN; k++)
		for (j = 0; j < 5; j++) {
			d = k * 5 + order[j];
			if (design_check(field, d) == MSG_OK &&
			    command(CMD_RESEARCH_PLAN, field, research_choice(field, d)) == MSG_OK) break;
		}
}

static void production_orders(u8 field) {
	castle_t *c = &g.castle[field];
	u8 d, i;
	if (c->product != NO_PLAN && c->paid == 2 && !materials(field, c->product))
		command(CMD_PRODUCT, field, c->product);
	if (c->product == NO_PLAN && smart()) {
		d = choose_product(field);
		if (d != NO_PLAN && command(CMD_PRODUCT, field, d) == MSG_OK) {
			i = d % 5 > 2 || design_item(d) == &weapons[23] ? 1 : 3;
			while (c->amount < i && command(CMD_AMOUNT_ADD, field, 0) == MSG_OK) {}
			while (c->amount > i && command(CMD_AMOUNT_SUB, field, 0) == MSG_OK) {}
		}
	}
	if (c->product != NO_PLAN) staff(field, JOB_FACTORY, jobs[level][AI_JOB_FACTORY]);
}

static void economy(u8 field) {
	castle_t *c = &g.castle[field];
	u8 r, k, i;

	if (smart())
		for (k = 3; k--;)
			for (i = 0; i < 2; i++)
				if (command(CMD_DEFEND, field, i | (k << 3)) == MSG_OK) break;

	if (c->build_plan == NO_PLAN && smart()) {
		i = !c->health[B_MINE] ? B_MINE : !c->health[B_FACTORY] ? B_FACTORY :
			!c->health[B_LAB] ? B_LAB : NO_PLAN;
		if (i != NO_PLAN && c->epoch >= 3 + i) command(CMD_BUILD_PLAN, field, i);
	}
	if (c->build_plan != NO_PLAN) staff(field, JOB_BUILD, jobs[level][AI_JOB_BUILD]);

	for (r = R_ERZ; r < RES_COUNT; r++)
		staff(field, JOB_MINE + r, minable(field, r) && c->stock[r] < 30 ?
			jobs[level][AI_JOB_MINE] : 0);

	if (c->research_plan == NO_PLAN) research(field);
	if (c->research_plan != NO_PLAN) staff(field, JOB_RESEARCH, jobs[level][AI_JOB_RESEARCH]);

	if (c->health[B_FACTORY]) production_orders(field);

	/* strongest weapons first; early ones are paid directly from the design */
	if (smart())
		for (i = TROOP_TYPES - 1; i; i--)
			while (c->free_people >= keep_free[level] &&
			       command(CMD_DEPLOY, field, i) == MSG_OK) {}
}

static void expand(u8 field) {
	castle_t *c = &g.castle[field];
	u8 f, r, best = NOBODY, i;
	u16 value, most = 0;
	for (f = 0; f < FIELDS; f++)
		if (g.castle[f].owner == self && f != field) return;
	for (f = 0; f < FIELDS; f++)
		if (field_units(f, self) && f != field) return;
	for (f = 0; f < FIELDS; f++) {
		if (g.field[f].terrain == TERRAIN_WATER || g.castle[f].owner != NOBODY ||
		    !is_adjacent(field, f) || hostile_units(f)) continue;
		value = 0;
		for (r = 0; r < DEPOSIT_SLOTS; r++) value += g.field[f].deposit[r];
		if (value > most) {
			most = value;
			best = f;
		}
	}
	if (best == NOBODY || c->free_people < 60) return;
	for (i = 0; i < 20; i++) command(CMD_DEPLOY, field, 0);
	command(CMD_MOVE, field, best);
}

/* First step of the shortest land path from source to target. */
static u8 path_step(u8 source, u8 target) {
	u8 distance[FIELDS];
	u8 f, n, d, best = NOBODY;
	for (f = 0; f < FIELDS; f++) distance[f] = 255;
	distance[target] = 0;
	for (d = 0; d < FIELDS; d++)
		for (f = 0; f < FIELDS; f++) {
			if (distance[f] != d) continue;
			for (n = 0; n < FIELDS; n++)
				if (distance[n] == 255 && g.field[n].terrain != TERRAIN_WATER &&
				    is_adjacent(f, n)) distance[n] = d + 1;
		}
	d = 255;
	for (n = 0; n < FIELDS; n++)
		if (is_adjacent(source, n) && distance[n] < d) {
			d = distance[n];
			best = n;
		}
	return best;
}

static u8 player_target(u8 field) {
	if (g.castle[field].owner != NOBODY) return g.castle[field].owner == PLAYER;
	return field_units(field, PLAYER) != 0;
}

/* Easy opponents leave the player alone for longer and prefer other targets. */
static u8 spared(u8 field) {
	return level == LEVEL_EASY && self != PLAYER && player_target(field);
}

static u8 nearest_target(u8 source) {
	u8 f, best = NOBODY, d, distance = 255, castle, ties = 0;
	for (f = 0; f < FIELDS; f++) {
		signed char dx, dy;
		castle = hostile_castle(f);
		if (!castle && !hostile_units(f)) continue;
		if (spared(f) && g.steps < PLAYER_GRACE && f != source) continue;
		dx = (signed char)(f & 3) - (signed char)(source & 3);
		dy = (signed char)(f >> 2) - (signed char)(source >> 2);
		if (dx < 0) dx = -dx;
		if (dy < 0) dy = -dy;
		d = (dx > dy ? dx : dy) * 2 + !castle;
		if (spared(f)) d += 2;
		if (d < distance) {
			distance = d;
			best = f;
			ties = 1;
		} else if (d == distance && !random_below(++ties)) best = f;
	}
	return best;
}

static void attack(u8 field) {
	u8 t, rocket = 0, target, next;
	u16 armed = 0;
	for (t = 1; t < TROOP_TYPES; t++) {
		if (!g.troops[field][self][t]) continue;
		if (is_rocket_troop(t)) rocket = 1;
		else armed += g.troops[field][self][t];
	}
	if ((!rocket && !armed) || !smart()) return;
	target = nearest_target(field);
	if (target == NOBODY) return;
	if (rocket) {
		if (hostile_castle(target) && g.steps >= grace_steps[level])
			command(CMD_MOVE, field, target);
		return;
	}
	if (field == target || hostile_units(field)) return;
	if (g.castle[field].owner == self &&
	    (armed < attack_units[level] || g.steps < grace_steps[level])) return;
	next = path_step(field, target);
	if (next != NOBODY) command(CMD_MOVE, field, next);
}

void ai_step(u8 party) __banked {
	u8 f;
	if (g.result) return;
	self = party;
	level = g.level[party];
	if (party != PLAYER) alliance_ai(party);
	for (f = 0; f < FIELDS; f++)
		if (g.castle[f].owner == self) {
			economy(f);
			if (g.steps > expand_steps[level]) expand(f);
		}
	for (f = 0; f < FIELDS; f++)
		attack(f);
}
