/* Game rules (bank 2). Every player, AI and later network action is a command. */
#ifdef __SDCC
#pragma bank 2
#endif
#include "lm.h"

#define W TERRAIN_WATER
#define WALD 1
#define EBENE 2
#define GEBIRGE 3
#define WUESTE 4
#define SUMPF 5

/* Test island: rows of 4; player starts at 1, the enemy at 14. */
static const u8 island_terrain[FIELDS] = {
	W,     GEBIRGE, WALD,    W,
	EBENE, WALD,    WUESTE,  SUMPF,
	SUMPF, WUESTE,  EBENE,   EBENE,
	W,     WALD,    GEBIRGE, W
};

/* HOLZ STEN KNOCH ERZ KOHLE EISN OEL URAN (2-4 entries per terrain) */
static const u8 terrain_deposits[6][RES_COUNT] = {
	{0, 0, 0, 0, 0, 0, 0, 0},
	{150, 60, 150, 0, 60, 0, 0, 0},
	{60, 0, 150, 0, 0, 60, 60, 0},
	{0, 200, 0, 0, 80, 180, 0, 60},
	{0, 150, 0, 60, 0, 0, 180, 60},
	{150, 0, 0, 0, 150, 60, 60, 0}
};

#define ANTI_BIPLANE 6
#define ANTI_JET 7
#define ROCKET_PROOF 8
#define BUILDING_TOUGHNESS 80

static void local_event(u8 party, u8 event) {
	if (party == PLAYER) g.events |= 1u << event;
}

static void castle_clear(castle_t *c) {
	u8 i;
	u8 *p = (u8 *)c;
	for (i = 0; i < sizeof(castle_t); i++) p[i] = 0;
	c->owner = NOBODY;
	c->build_plan = NO_PLAN;
	c->research_plan = NO_PLAN;
	c->product = NO_PLAN;
}

static void castle_found(u8 field, u8 party, u8 epoch, u16 people) {
	castle_t *c = &g.castle[field];
	castle_clear(c);
	c->owner = party;
	c->epoch = epoch;
	c->free_people = people;
	c->health[B_CASTLE] = building_max[B_CASTLE];
}

void game_new(void) __banked {
	u8 f, r;
	u8 *p = (u8 *)&g;
	u16 i;
	for (i = 0; i < sizeof(game_t); i++) p[i] = 0;
	g.start_epoch = START_EPOCH;
	g.rocket_party = NOBODY;
	for (f = 0; f < FIELDS; f++) {
		g.field[f].terrain = island_terrain[f];
		g.field[f].builder = NOBODY;
		for (r = 0; r < RES_COUNT; r++)
			g.field[f].deposit[r] = terrain_deposits[island_terrain[f]][r];
		castle_clear(&g.castle[f]);
	}
	/* Both start fields need the same materials for the path to the rocket. */
	castle_found(1, PLAYER, START_EPOCH, START_PEOPLE);
	castle_found(14, ENEMY, START_EPOCH, START_PEOPLE);
	g.dirty = 1;
}

u8 is_adjacent(u8 a, u8 b) __banked {
	signed char dx = (signed char)(a & 3) - (signed char)(b & 3);
	signed char dy = (signed char)(a >> 2) - (signed char)(b >> 2);
	return a != b && dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1;
}

u8 recipe_possible(u8 field, const u8 *recipe) __banked {
	castle_t *c = &g.castle[field];
	u8 i, r;
	for (i = 0; i < 3; i++) {
		if (!recipe[i]) continue;
		r = recipe[i] >> 4;
		/* deposits of mine resources do not count without a mine */
		if (!c->stock[r] && (!g.field[field].deposit[r] ||
		    (r >= R_FIRST_MINE && !c->health[B_MINE]))) return 0;
	}
	return 1;
}

u8 design_check(u8 field, u8 design) __banked {
	castle_t *c = &g.castle[field];
	const item_t *item;
	if (design >= DESIGNS || design_epoch(design) > 8 || design_epoch(design) > c->epoch)
		return MSG_NOT_POSSIBLE;
	if (c->designs & (1u << design)) return MSG_DONE;
	item = design_item(design);
	if (!recipe_possible(field, item->recipe[0]) && !recipe_possible(field, item->recipe[1]))
		return MSG_NO_RESOURCES;
	if (design_epoch(design) >= 7 && !c->health[B_LAB]) return MSG_NEEDS_LAB;
	return MSG_OK;
}

static u8 pay(castle_t *c, u8 design) {
	const u8 *recipe = design_item(design)->recipe[(c->recipe_b >> design) & 1];
	u8 i;
	for (i = 0; i < 3; i++)
		if (recipe[i] && c->stock[recipe[i] >> 4] < (recipe[i] & 15)) return 0;
	for (i = 0; i < 3; i++)
		if (recipe[i]) c->stock[recipe[i] >> 4] -= recipe[i] & 15;
	return 1;
}

/* Armory index for weapons, else defence or shield stock. */
static u8 *item_stock(castle_t *c, u8 design) {
	u8 k = design / 5, j = design % 5;
	if (j == DESIGN_DEF) return &c->def_stock[k];
	if (j == DESIGN_SHIELD) return &c->shield_stock[k];
	return &c->armory[(u8)(k * 3 + j)];
}

static void free_job(castle_t *c, u8 job) {
	c->free_people += c->job[job];
	if (c->free_people > PEOPLE_MAX) c->free_people = PEOPLE_MAX;
	c->job[job] = 0;
}

static void check_advance(u8 field) {
	castle_t *c = &g.castle[field];
	u8 e = c->epoch, bits, count = 0, i;
	if (e >= 8 || e >= g.start_epoch + 2) return;
	bits = (c->designs >> ((e - g.start_epoch) * 5)) & 31;
	for (i = 0; i < 5; i++)
		if (bits & (1u << i)) count++;
	if (count < 3 || !(bits & 7) || !(bits & 24)) return;
	if (e == 4 && !c->health[B_MINE]) return;
	if (e == 5 && !c->health[B_FACTORY]) return;
	if (e >= 6 && !c->health[B_LAB]) return;
	c->epoch = e + 1;
	local_event(c->owner, EV_TECH);
}

static u8 move_troops(u8 from, u8 to, u8 party) {
	u8 *source = g.troops[from][party];
	u8 *target;
	u8 t, n, moved = 0, adjacent;
	if (to >= FIELDS || to == from) return MSG_BAD_TARGET;
	if (g.field[to].terrain == TERRAIN_WATER) return MSG_WATER;
	if (!field_units(from, party)) return MSG_NO_TROOPS;
	for (t = 1; t < TROOP_TYPES; t++)
		if (source[t] && is_rocket_troop(t)) {
			if (g.rocket_time) return MSG_ROCKET_BUSY;
			source[t]--;
			g.rocket_party = party;
			g.rocket_target = to;
			g.rocket_time = ROCKET_STEPS;
			g.events |= 1u << EV_ROCKET;
			return MSG_OK;
		}
	adjacent = is_adjacent(from, to);
	target = g.troops[to][party];
	for (t = 0; t < TROOP_TYPES; t++) {
		u8 air;
		if (!source[t]) continue;
		air = t && (troop_item(t) == &weapons[18] || troop_item(t) == &weapons[21]);
		if (!adjacent && !air) continue;
		n = TROOP_MAX - target[t];
		if (n > source[t]) n = source[t];
		source[t] -= n;
		target[t] += n;
		moved = 1;
	}
	return moved ? MSG_OK : adjacent ? MSG_FULL : MSG_BAD_TARGET;
}

static u8 recall(u8 field, u8 party, u8 type) {
	castle_t *c = &g.castle[field];
	u8 *units = &g.troops[field][party][type];
	u8 men;
	if (!*units) return MSG_NO_TROOPS;
	men = troop_men(type);
	if (c->free_people + men > PEOPLE_MAX) return MSG_FULL;
	if (type) {
		if (c->armory[type - 1] >= STOCK_MAX) return MSG_FULL;
		c->armory[type - 1]++;
	}
	(*units)--;
	c->free_people += men;
	return MSG_OK;
}

static u8 deploy(u8 field, u8 party, u8 type) {
	castle_t *c = &g.castle[field];
	u8 *units = &g.troops[field][party][type];
	u8 men = troop_men(type);
	u8 d;
	if (*units >= TROOP_MAX) return MSG_FULL;
	if (c->free_people < men) return MSG_NO_PEOPLE;
	if (type) {
		d = design_of_troop(type);
		if (!(c->designs & (1u << d)) && !c->armory[type - 1]) return MSG_NO_DESIGN;
		if (c->armory[type - 1]) c->armory[type - 1]--;
		else if (troop_epoch(type) >= 5 || !pay(c, d)) return MSG_EMPTY;
	}
	c->free_people -= men;
	(*units)++;
	return MSG_OK;
}

static u8 job_add(u8 field, u8 job) {
	castle_t *c = &g.castle[field];
	u8 r;
	if (!c->free_people) return MSG_NO_PEOPLE;
	if (job >= JOBS || c->job[job] >= JOB_MAX) return MSG_FULL;
	if (job == JOB_BUILD && c->build_plan == NO_PLAN) return MSG_NOT_POSSIBLE;
	if (job == JOB_RESEARCH && c->research_plan == NO_PLAN) return MSG_NOT_POSSIBLE;
	if (job >= JOB_MINE && job < JOB_FACTORY) {
		r = job - JOB_MINE;
		if (r <= R_STEN) return MSG_NOT_POSSIBLE;
		if (!g.field[field].deposit[r]) return MSG_NO_RESOURCES;
		if (r >= R_FIRST_MINE && !c->health[B_MINE]) return MSG_NO_BUILDING;
	}
	if (job == JOB_FACTORY && !c->health[B_FACTORY]) return MSG_NO_BUILDING;
	c->job[job]++;
	c->free_people--;
	return MSG_OK;
}

static u8 build_plan(u8 field, u8 building) {
	castle_t *c = &g.castle[field];
	if (building == c->build_plan) building = NO_PLAN;
	if (building != NO_PLAN) {
		if (building < B_MINE || building > B_LAB) return MSG_NOT_POSSIBLE;
		if (c->health[building]) return MSG_EXISTS;
		if (c->epoch < 3 + building) return MSG_NOT_POSSIBLE;
	}
	c->build_plan = building;
	c->build_progress = 0;
	if (building == NO_PLAN) free_job(c, JOB_BUILD);
	return MSG_OK;
}

static u8 research_plan(u8 field, u8 design) {
	castle_t *c = &g.castle[field];
	u8 result;
	if (design == c->research_plan) design = NO_PLAN;
	if (design != NO_PLAN) {
		result = design_check(field, design);
		if (result != MSG_OK) return result;
	}
	c->research_plan = design;
	c->research_progress = 0;
	if (design == NO_PLAN) free_job(c, JOB_RESEARCH);
	return MSG_OK;
}

static u8 repair(u8 field, u8 building) {
	castle_t *c = &g.castle[field];
	u8 k = 3, value;
	if (building >= BUILDINGS || !c->health[building]) return MSG_NO_BUILDING;
	if (c->health[building] >= building_max[building]) return MSG_FULL;
	while (k && !c->shield_stock[k - 1]) k--;
	if (!k) return MSG_EMPTY;
	c->shield_stock[k - 1]--;
	value = shield_repair[g.start_epoch + k - 2];
	if (value > building_max[building] - c->health[building])
		value = building_max[building] - c->health[building];
	c->health[building] += value;
	return MSG_OK;
}

u8 game_command(u8 party, u8 command, u8 field, u8 arg) __banked {
	castle_t *c;
	u8 slot, level, t, result;
	if (g.result || party >= PARTIES || field >= FIELDS) return MSG_NOT_POSSIBLE;
	g.dirty = 1;
	if (command == CMD_MOVE) return move_troops(field, arg, party);
	c = &g.castle[field];
	if (c->owner != party) return MSG_NO_CASTLE;
	switch (command) {
	case CMD_JOB_ADD:
		return job_add(field, arg);
	case CMD_JOB_SUB:
		if (arg >= JOBS || !c->job[arg]) return MSG_EMPTY;
		if (c->free_people >= PEOPLE_MAX) return MSG_FULL;
		c->job[arg]--;
		c->free_people++;
		return MSG_OK;
	case CMD_BUILD_PLAN:
		return build_plan(field, arg);
	case CMD_RESEARCH_PLAN:
		return research_plan(field, arg);
	case CMD_PRODUCT:
		if (!c->health[B_FACTORY]) return MSG_NO_BUILDING;
		if (arg == c->product) arg = NO_PLAN;
		else if (arg >= DESIGNS || !(c->designs & (1u << arg))) return MSG_NO_DESIGN;
		/* materials of an unfinished piece are lost when the order changes */
		c->product = arg;
		c->product_progress = 0;
		c->paid = 0;
		if (arg == NO_PLAN) free_job(c, JOB_FACTORY);
		else if (!c->amount) c->amount = 1;
		return MSG_OK;
	case CMD_AMOUNT_ADD:
		if (c->amount >= 99) return MSG_FULL;
		c->amount++;
		return MSG_OK;
	case CMD_AMOUNT_SUB:
		if (!c->amount) return MSG_EMPTY;
		c->amount--;
		return MSG_OK;
	case CMD_DEPLOY:
		return arg < TROOP_TYPES ? deploy(field, party, arg) : MSG_NOT_POSSIBLE;
	case CMD_RECALL:
		return arg < TROOP_TYPES ? recall(field, party, arg) : MSG_NOT_POSSIBLE;
	case CMD_RECALL_ALL:
		result = MSG_NO_TROOPS;
		for (t = 0; t < TROOP_TYPES; t++)
			while (recall(field, party, t) == MSG_OK) result = MSG_OK;
		return result;
	case CMD_DEFEND:
		slot = arg & 7;
		level = arg >> 3;
		if (level > 2) return MSG_NOT_POSSIBLE;
		if (!c->health[slot >> 1]) return MSG_NO_BUILDING;
		if (c->slot[slot]) return MSG_FULL;
		if (!c->def_stock[level]) return MSG_EMPTY;
		if (!c->free_people) return MSG_NO_PEOPLE;
		c->def_stock[level]--;
		c->free_people--;
		c->slot[slot] = level + 1;
		return MSG_OK;
	case CMD_UNDEFEND:
		slot = arg & 7;
		if (!c->slot[slot]) return MSG_EMPTY;
		if (c->def_stock[c->slot[slot] - 1] < STOCK_MAX) c->def_stock[c->slot[slot] - 1]++;
		if (c->free_people < PEOPLE_MAX) c->free_people++;
		c->slot[slot] = 0;
		return MSG_OK;
	case CMD_REPAIR:
		return repair(field, arg);
	}
	return MSG_NOT_POSSIBLE;
}

static void gather(u8 field, u8 r, u8 *progress, u8 amount) {
	castle_t *c = &g.castle[field];
	u8 *deposit = &g.field[field].deposit[r];
	u16 sum = *progress + amount;
	while (sum >= 20 && *deposit && c->stock[r] < STOCK_MAX) {
		sum -= 20;
		c->stock[r]++;
		(*deposit)--;
	}
	*progress = sum >= 20 ? 0 : sum;
}

static void production(u8 field) {
	castle_t *c = &g.castle[field];
	u8 r, d, k;
	if (!(g.steps & 7))
		for (r = R_HOLZ; r <= R_STEN; r++)
			gather(field, r, &c->mine_progress[r], 20);
	for (r = R_KNOCH; r < RES_COUNT; r++) {
		if (!c->job[JOB_MINE + r]) continue;
		gather(field, r, &c->mine_progress[r], c->job[JOB_MINE + r]);
		if (!g.field[field].deposit[r]) free_job(c, JOB_MINE + r);
	}
	if (c->research_plan != NO_PLAN && c->job[JOB_RESEARCH]) {
		d = c->research_plan;
		c->research_progress += c->job[JOB_RESEARCH];
		if (c->research_progress >= (50u << (d / 5))) {
			c->designs |= 1u << d;
			if (!recipe_possible(field, design_item(d)->recipe[0])) c->recipe_b |= 1u << d;
			c->research_plan = NO_PLAN;
			c->research_progress = 0;
			free_job(c, JOB_RESEARCH);
			local_event(c->owner, EV_DESIGN);
			check_advance(field);
		}
	}
	if (c->build_plan != NO_PLAN && c->job[JOB_BUILD]) {
		c->build_progress += c->job[JOB_BUILD];
		if (c->build_progress >= 40) {
			c->health[c->build_plan] = building_max[c->build_plan];
			c->build_plan = NO_PLAN;
			c->build_progress = 0;
			free_job(c, JOB_BUILD);
			check_advance(field);
		}
	}
	if (c->product != NO_PLAN && c->amount && c->job[JOB_FACTORY]) {
		u8 *stock;
		d = c->product;
		k = d / 5;
		if (c->paid != 1) {
			if (pay(c, d)) c->paid = 1;
			else {
				if (!c->paid) local_event(c->owner, EV_NO_RESOURCES);
				c->paid = 2;
				return;
			}
		}
		c->product_progress += c->job[JOB_FACTORY];
		if (c->product_progress >= 15u * (k + 1)) {
			stock = item_stock(c, d);
			if (*stock < STOCK_MAX) (*stock)++;
			c->product_progress = 0;
			c->paid = 0;
			if (!--c->amount) {
				c->product = NO_PLAN;
				free_job(c, JOB_FACTORY);
			}
		}
	}
	if (!(g.steps % 20) && c->free_people >= 2) {
		c->free_people += (c->free_people + 9) / 10;
		if (c->free_people > PEOPLE_MAX) c->free_people = PEOPLE_MAX;
	}
}

static u16 add_capped(u16 a, u16 b) {
	u16 sum = a + b;
	return sum < a || sum > 30000u ? 30000u : sum;
}

static void castle_destroy(u8 field, u8 attacker) {
	castle_t *c = &g.castle[field];
	local_event(c->owner, EV_LOST);
	local_event(attacker, EV_CONQUERED);
	castle_clear(c);
	g.field[field].damage_building = 0;
	g.field[field].damage_defender = 0;
	g.field[field].site_progress = 0;
}

static void damage_building(u8 field, u8 attacker) {
	castle_t *c = &g.castle[field];
	u8 b = B_LAB;
	while (b && !c->health[b]) b--;
	if (--c->health[b]) {
		if (b == B_CASTLE && c->health[b] == 30) local_event(c->owner, EV_TOWER);
		return;
	}
	if (b == B_CASTLE) {
		castle_destroy(field, attacker);
		return;
	}
	c->slot[b * 2] = 0;
	c->slot[b * 2 + 1] = 0;
	if (b == B_MINE) {
		u8 r;
		for (r = R_FIRST_MINE; r < RES_COUNT; r++) c->job[JOB_MINE + r] = 0;
	} else if (b == B_FACTORY) {
		c->job[JOB_FACTORY] = 0;
		c->paid = 0;
		c->product_progress = 0;
	} else {
		c->job[JOB_RESEARCH] = 0;
		c->research_plan = NO_PLAN;
		c->research_progress = 0;
	}
}

/* Removes units of one air class, weakest first, while the damage pool pays. */
static void casualties(u8 field, u8 party, u8 class, u16 incoming) {
	u8 *units = g.troops[field][party];
	u16 *pool = &g.field[field].damage[party][class];
	u8 t, weakest, strength, best;
	*pool = add_capped(*pool, incoming);
	for (;;) {
		weakest = NOBODY;
		best = 255;
		for (t = 0; t < TROOP_TYPES; t++) {
			u8 kind = 0;
			if (!units[t]) continue;
			if (t && troop_item(t) == &weapons[18]) kind = 1;
			if (t && troop_item(t) == &weapons[21]) kind = 2;
			if (kind != class) continue;
			strength = t ? troop_item(t)->strength : 1;
			if (strength < best) {
				best = strength;
				weakest = t;
			}
		}
		if (weakest == NOBODY) {
			*pool = 0;
			return;
		}
		if (!best) best = 1;
		if (*pool < (u16)best * 8) return;
		*pool -= (u16)best * 8;
		units[weakest]--;
	}
}

static void combat(u8 field) {
	castle_t *c = &g.castle[field];
	field_t *f = &g.field[field];
	u16 strength[PARTIES], planes[PARTIES], men[PARTIES];
	u16 def_all = 0, def_biplane = 0, def_jet = 0, units;
	u8 p, t, l, defenders = 0, present = 0, only, owner = c->owner;
	for (p = 0; p < PARTIES; p++) {
		strength[p] = planes[p] = men[p] = 0;
		for (t = 0; t < TROOP_TYPES; t++) {
			const item_t *item;
			u16 sum;
			units = g.troops[field][p][t];
			if (!units) continue;
			item = t ? troop_item(t) : 0;
			sum = units * (item ? item->strength : 1);
			strength[p] = add_capped(strength[p], sum);
			if (item == &weapons[18] || item == &weapons[21])
				planes[p] = add_capped(planes[p], sum);
			if (item != &weapons[23]) men[p] += units * troop_men(t);
		}
	}
	if (owner != NOBODY)
		for (l = 0; l < SLOTS; l++) {
			u8 epoch, s;
			if (!c->slot[l]) continue;
			epoch = g.start_epoch + c->slot[l] - 1;
			s = defences[epoch - 1].strength;
			defenders++;
			def_all += s;
			if (epoch >= ANTI_BIPLANE) def_biplane += s;
			if (epoch >= ANTI_JET) def_jet += s;
		}
	for (p = 0; p < PARTIES; p++)
		if (strength[p] || (p == owner && defenders)) present++;
	if (present >= 2) {
		for (p = 0; p < PARTIES; p++) {
			u16 ground = 0, biplane = 0, jet = 0;
			u8 e;
			for (e = 0; e < PARTIES; e++) {
				u8 own = e == owner;
				if (e == p) continue;
				ground = add_capped(ground, strength[e] + (own ? def_all : 0));
				biplane = add_capped(biplane, planes[e] + (own ? def_biplane : 0));
				jet = add_capped(jet, planes[e] + (own ? def_jet : 0));
			}
			casualties(field, p, 0, ground);
			casualties(field, p, 1, biplane);
			casualties(field, p, 2, jet);
			if (p == owner && defenders && !strength[p]) {
				u8 weakest = NOBODY, best = 255;
				for (l = 0; l < SLOTS; l++)
					if (c->slot[l] && c->slot[l] < best) {
						best = c->slot[l];
						weakest = l;
					}
				f->damage_defender = add_capped(f->damage_defender, ground);
				l = defences[g.start_epoch + best - 2].strength;
				if (f->damage_defender >= (u16)l * 8) {
					f->damage_defender -= (u16)l * 8;
					c->slot[weakest] = 0;
				}
			}
		}
	} else {
		for (p = 0; p < PARTIES; p++)
			f->damage[p][0] = f->damage[p][1] = f->damage[p][2] = 0;
	}

	if (owner == PLAYER) {
		u8 enemy = 0;
		for (p = 0; p < PARTIES; p++)
			if (p != PLAYER && strength[p]) enemy = 1;
		if (enemy && !f->alarm) g.events |= 1u << EV_ATTACK;
		f->alarm = enemy;
	} else f->alarm = 0;

	if (owner != NOBODY) {
		if (strength[owner] || defenders) return;
		for (p = 0; p < PARTIES; p++) {
			if (p == owner || !strength[p]) continue;
			f->damage_building = add_capped(f->damage_building, strength[p]);
			while (c->owner != NOBODY && f->damage_building >= BUILDING_TOUGHNESS) {
				f->damage_building -= BUILDING_TOUGHNESS;
				damage_building(field, p);
			}
		}
		return;
	}

	/* Troops of a single party build a new castle on a free field. */
	only = NOBODY;
	for (p = 0; p < PARTIES; p++)
		if (men[p]) only = only == NOBODY ? p : PARTIES;
	if (only >= PARTIES) {
		if (only == NOBODY) f->site_progress = 0;
		return;
	}
	if (f->builder != only) {
		f->builder = only;
		f->site_progress = 0;
	}
	if (f->site_progress + men[only] < BUILD_CASTLE) {
		f->site_progress += men[only];
		return;
	}
	{
		u16 votes[3] = {0, 0, 0}, people = 0;
		u8 *troops = g.troops[field][only];
		u8 best = 0;
		for (t = 0; t < TROOP_TYPES; t++) {
			u16 crew = (u16)troops[t] * troop_men(t);
			people += crew;
			votes[t ? (t - 1) / 3 : 0] += crew;
		}
		for (l = 1; l < 3; l++)
			if (votes[l] >= votes[best] && votes[l]) best = l;
		castle_found(field, only, g.start_epoch + best,
			people > PEOPLE_MAX ? PEOPLE_MAX : people);
		for (t = 1; t < TROOP_TYPES; t++) c->armory[t - 1] = troops[t];
		for (t = 0; t < TROOP_TYPES; t++) troops[t] = 0;
		f->site_progress = 0;
		f->builder = NOBODY;
		local_event(only, EV_CONQUERED);
	}
}

static void rocket(void) {
	u8 f, l, p, t;
	castle_t *c;
	if (!g.rocket_time || --g.rocket_time) return;
	f = g.rocket_target;
	c = &g.castle[f];
	if (c->owner != NOBODY && c->owner != g.rocket_party)
		for (l = 0; l < SLOTS; l++)
			if (c->slot[l] && g.start_epoch + c->slot[l] - 1 >= ROCKET_PROOF) {
				c->slot[l] = 0;
				g.rocket_party = NOBODY;
				return;
			}
	if (c->owner != NOBODY) castle_destroy(f, g.rocket_party);
	for (p = 0; p < PARTIES; p++)
		for (t = 0; t < TROOP_TYPES; t++) g.troops[f][p][t] = 0;
	g.field[f].site_progress = 0;
	g.rocket_party = NOBODY;
}

static u8 alive(u8 party) {
	u8 f;
	for (f = 0; f < FIELDS; f++)
		if (g.castle[f].owner == party || field_units(f, party)) return 1;
	return 0;
}

void game_step(void) __banked {
	u8 f;
	if (g.result) return;
	g.steps++;
	for (f = 0; f < FIELDS; f++)
		if (g.castle[f].owner != NOBODY) production(f);
	for (f = 0; f < FIELDS; f++)
		if (g.field[f].terrain != TERRAIN_WATER) combat(f);
	rocket();
	if (!alive(ENEMY)) {
		g.result = RESULT_WON;
		g.events |= 1u << EV_VICTORY;
	} else if (!alive(PLAYER)) {
		g.result = RESULT_LOST;
		g.events |= 1u << EV_LOST;
	}
	g.dirty = 1;
}
