/* Simple computer opponent (bank 3). It only acts through game_command(). */
#ifdef __SDCC
#pragma bank 3
#endif
#include "lm.h"

/* Deliberately weaker than a busy player; tune after device tests. */
#define AI_JOB_BUILD 6
#define AI_JOB_RESEARCH 4
#define AI_JOB_MINE 4
#define AI_JOB_FACTORY 5
#define AI_ATTACK_UNITS 8
#define AI_GRACE_STEPS 600
#define AI_EXPAND_STEPS 300
#define AI_KEEP_FREE 30

/* The party currently being played; two-party games have one opponent. */
static u8 self, foe;

static u8 command(u8 cmd, u8 field, u8 arg) {
	return game_command(self, cmd, field, arg);
}

static void staff(u8 field, u8 job, u8 wanted) {
	castle_t *c = &g.castle[field];
	while (c->job[job] < wanted && command(CMD_JOB_ADD, field, job) == MSG_OK) {}
	while (c->job[job] > wanted && command(CMD_JOB_SUB, field, job) == MSG_OK) {}
}

static u8 materials(u8 field, u8 design) {
	const item_t *item = design_item(design);
	const u8 *recipe = item->recipe[(g.castle[field].recipe_b >> design) & 1];
	u8 i, r;
	for (i = 0; i < 3; i++) {
		if (!recipe[i]) continue;
		r = recipe[i] >> 4;
		if (!g.field[field].deposit[r] && g.castle[field].stock[r] < (recipe[i] & 15))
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

static void economy(u8 field) {
	castle_t *c = &g.castle[field];
	u8 r, d, k, i, j;
	static const u8 order[5] = {0, DESIGN_DEF, 1, DESIGN_SHIELD, 2};

	for (k = 3; k--;)
		if (c->def_stock[k])
			for (i = 0; i < 2; i++)
				if (command(CMD_DEFEND, field, i | (k << 3)) == MSG_OK) break;

	if (c->build_plan == NO_PLAN) {
		i = !c->health[B_MINE] ? B_MINE : !c->health[B_FACTORY] ? B_FACTORY :
			!c->health[B_LAB] ? B_LAB : NO_PLAN;
		if (i != NO_PLAN) command(CMD_BUILD_PLAN, field, i);
	}
	if (c->build_plan != NO_PLAN) staff(field, JOB_BUILD, AI_JOB_BUILD);

	for (r = R_KNOCH; r < RES_COUNT; r++)
		staff(field, JOB_MINE + r, g.field[field].deposit[r] && c->stock[r] < 30 &&
			(r < R_FIRST_MINE || c->health[B_MINE]) ? AI_JOB_MINE : 0);

	if (c->research_plan == NO_PLAN)
		for (k = 0; k < 3 && c->research_plan == NO_PLAN; k++)
			for (j = 0; j < 5; j++) {
				d = k * 5 + order[j];
				if (design_check(field, d) == MSG_OK &&
				    command(CMD_RESEARCH_PLAN, field, d) == MSG_OK) break;
			}
	if (c->research_plan != NO_PLAN) staff(field, JOB_RESEARCH, AI_JOB_RESEARCH);

	if (c->health[B_FACTORY]) {
		if (c->product != NO_PLAN && c->paid == 2 && !materials(field, c->product))
			command(CMD_PRODUCT, field, c->product);
		if (c->product == NO_PLAN) {
			d = choose_product(field);
			if (d != NO_PLAN && command(CMD_PRODUCT, field, d) == MSG_OK) {
				i = d % 5 > 2 || design_item(d) == &weapons[23] ? 1 : 3;
				while (c->amount < i && command(CMD_AMOUNT_ADD, field, 0) == MSG_OK) {}
				while (c->amount > i && command(CMD_AMOUNT_SUB, field, 0) == MSG_OK) {}
			}
		}
		if (c->product != NO_PLAN) staff(field, JOB_FACTORY, AI_JOB_FACTORY);
	}

	for (i = TROOP_TYPES - 1; i; i--)
		while (c->armory[i - 1] && c->free_people >= AI_KEEP_FREE &&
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
		    !is_adjacent(field, f) || field_units(f, foe)) continue;
		value = 0;
		for (r = 0; r < RES_COUNT; r++) value += g.field[f].deposit[r];
		value += g.field[f].deposit[R_OEL] * 2;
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

static u8 nearest_target(u8 source) {
	u8 f, best = NOBODY, d, distance = 255;
	for (f = 0; f < FIELDS; f++) {
		signed char dx, dy;
		if (g.castle[f].owner != foe && !field_units(f, foe)) continue;
		dx = (signed char)(f & 3) - (signed char)(source & 3);
		dy = (signed char)(f >> 2) - (signed char)(source >> 2);
		if (dx < 0) dx = -dx;
		if (dy < 0) dy = -dy;
		d = (dx > dy ? dx : dy) * 2 + (g.castle[f].owner != foe);
		if (d < distance) {
			distance = d;
			best = f;
		}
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
	if (!rocket && !armed) return;
	target = nearest_target(field);
	if (target == NOBODY) return;
	if (rocket) {
		if (g.castle[target].owner == foe && g.steps >= AI_GRACE_STEPS)
			command(CMD_MOVE, field, target);
		return;
	}
	if (field == target || field_units(field, foe)) return;
	if (g.castle[field].owner == self &&
	    (armed < AI_ATTACK_UNITS || g.steps < AI_GRACE_STEPS)) return;
	next = path_step(field, target);
	if (next != NOBODY) command(CMD_MOVE, field, next);
}

void ai_step(u8 party) __banked {
	u8 f;
	if (g.result) return;
	self = party;
	foe = party == PLAYER ? ENEMY : PLAYER;
	for (f = 0; f < FIELDS; f++)
		if (g.castle[f].owner == self) {
			economy(f);
			if (g.steps > AI_EXPAND_STEPS) expand(f);
		}
	for (f = 0; f < FIELDS; f++)
		attack(f);
}
