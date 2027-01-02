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

/* Test island: rows of 4. Every start field is forest, which offers the
 * materials for all three epochs of a stone age island. */
static const u8 island_terrain[FIELDS] = {
	WALD,   EBENE,   GEBIRGE, WALD,
	WUESTE, W,       WALD,    EBENE,
	EBENE,  WALD,    W,       SUMPF,
	WALD,   GEBIRGE, EBENE,   WALD
};
static const u8 start_field[PARTIES] = {0, 3, 15, 12};

/* Six open resources followed by four mineral deposits. */
static const u8 terrain_deposits[6][DEPOSIT_SLOTS] = {
	{0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
	{150, 60, 150, 60, 60, 80, 60, 60, 60, 60},
	{60, 60, 150, 60, 80, 120, 60, 60, 60, 60},
	{60, 200, 60, 120, 120, 60, 80, 180, 60, 60},
	{60, 150, 60, 60, 80, 100, 60, 60, 180, 60},
	{150, 60, 60, 60, 60, 150, 150, 60, 60, 60}
};

static void local_event(u8 party, u8 event) {
	if (party == PLAYER) g.events |= 1UL << event;
}

setup_t setup;

void game_new(void) __banked {
	u8 f, r, terrain;
	u8 *p = (u8 *)&g;
	u16 i, seed = g.rng;
	for (i = 0; i < sizeof(game_t); i++) p[i] = 0;
	g.rng = seed;
	g.start_epoch = setup.custom ? setup.epoch : START_EPOCH;
	g.rocket_party = NOBODY;
	g.asking = NOBODY;
	for (f = 0; f < FIELDS; f++) {
		terrain = setup.custom ? setup.terrain[f] : island_terrain[f];
		g.field[f].terrain = terrain;
		g.field[f].mineral_variant =
			terrain != TERRAIN_WATER && random_below(5) == 0;
		g.field[f].builder = NOBODY;
		for (r = 0; r < DEPOSIT_SLOTS; r++) {
			u8 amount = terrain_deposits[terrain][r];
			g.field[f].deposit[r] = amount ?
				amount * (80 + random_below(41)) / 100 : 0;
		}
		castle_clear(&g.castle[f]);
	}
	for (r = 0; r < PARTIES; r++) {
		g.team[r] = r;
		g.level[r] = setup.level;
		/* on editor islands the menu lets every party pick its field */
		if (!setup.custom)
			castle_found(start_field[r], r, START_EPOCH, START_PEOPLE);
	}
	g.dirty = 1;
}

/* A computer party stays away from the others. It likes forests early on and
 * ore later, as forests have no iron, oil or uranium. */
void place_computer(u8 party) __banked {
	static const u8 liking[2][6] = {{0, 6, 4, 2, 0, 0}, {0, 0, 4, 6, 2, 4}};
	u8 f, o, d, nearest, score, best = 0, top = 0;
	for (f = 0; f < FIELDS; f++) {
		if (g.field[f].terrain == TERRAIN_WATER || g.castle[f].owner != NOBODY)
			continue;
		nearest = 7;
		for (o = 0; o < FIELDS; o++) {
			if (g.castle[o].owner == NOBODY) continue;
			d = (f & 3) > (o & 3) ? (f & 3) - (o & 3) : (o & 3) - (f & 3);
			d += f > o ? (f >> 2) - (o >> 2) : (o >> 2) - (f >> 2);
			if (d < nearest) nearest = d;
		}
		score = (u8)(nearest << 3) + liking[setup.epoch >= 5][g.field[f].terrain] +
			random_below(2) + 1;
		if (score > top) {
			top = score;
			best = f;
		}
	}
	castle_found(best, party, setup.epoch, setup.ai_people);
}

u8 is_adjacent(u8 a, u8 b) __banked {
	signed char dx = (signed char)(a & 3) - (signed char)(b & 3);
	signed char dy = (signed char)(a >> 2) - (signed char)(b >> 2);
	return a != b && dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1;
}

u8 minable(u8 field, u8 resource) __banked {
	castle_t *c = &g.castle[field];
	if (!deposit_get(field, resource)) return 0;
	if (resource == R_ERZ || resource == R_KUPF) return c->epoch >= 2;
	return resource < R_FIRST_MINE || c->health[B_MINE];
}

u8 recipe_possible(u8 field, const u8 *recipe) __banked {
	castle_t *c = &g.castle[field];
	u8 i, r;
	for (i = 0; i < 3; i++) {
		if (!recipe[i]) continue;
		r = recipe[i] >> 4;
		/* inaccessible deposits do not count */
		if (!c->stock[r] && !minable(field, r)) return 0;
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

/* Below epoch 5 an item is paid from the resources without a factory. */
static u8 direct(const castle_t *c, u8 design) {
	return (c->designs & (1u << design)) && design_epoch(design) < 5;
}

u8 obtainable(u8 field, u8 design, u8 stock) __banked {
	castle_t *c = &g.castle[field];
	return stock || (direct(c, design) && recipe_possible(field,
		design_item(design)->recipe[(c->recipe_b >> design) & 1]));
}

/* Takes one piece from the store or pays it directly. */
static u8 take(castle_t *c, u8 *stock, u8 design) {
	if (*stock) {
		(*stock)--;
		return 1;
	}
	return direct(c, design) && pay(c, design);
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
			g.events |= 1UL << EV_ROCKET;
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
	if (c->free_people <= men) return MSG_NO_PEOPLE;
	if (type) {
		d = design_of_troop(type);
		if (!(c->designs & (1u << d)) && !c->armory[type - 1]) return MSG_NO_DESIGN;
		if (!take(c, &c->armory[type - 1], d)) return MSG_EMPTY;
	}
	c->free_people -= men;
	(*units)++;
	return MSG_OK;
}

static u8 job_add(u8 field, u8 job) {
	castle_t *c = &g.castle[field];
	u8 r;
	if (c->free_people <= 1) return MSG_NO_PEOPLE;
	if (job >= JOBS || c->job[job] >= JOB_MAX) return MSG_FULL;
	if (job == JOB_BUILD && c->build_plan == NO_PLAN) return MSG_NOT_POSSIBLE;
	if (job == JOB_RESEARCH && c->research_plan == NO_PLAN) return MSG_NOT_POSSIBLE;
	if (job >= JOB_MINE && job < JOB_FACTORY) {
		r = job - JOB_MINE;
		if (r <= R_KNOCH) return MSG_NOT_POSSIBLE;
		if (!deposit_get(field, r)) return MSG_NO_RESOURCES;
		if (r >= R_FIRST_MINE && !c->health[B_MINE]) return MSG_NO_BUILDING;
		if (!minable(field, r)) return MSG_NOT_POSSIBLE;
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
	u8 result, recipe = (design & RECIPE_B) != 0;
	if (design != NO_PLAN) design &= ~RECIPE_B;
	if (design == c->research_plan) design = NO_PLAN;
	if (design != NO_PLAN) {
		result = design_check(field, design);
		if (result != MSG_OK) return result;
		if (!recipe_possible(field, design_item(design)->recipe[recipe]))
			return MSG_NO_RESOURCES;
		if (recipe) c->recipe_b |= 1u << design;
		else c->recipe_b &= ~(1u << design);
	}
	c->research_plan = design;
	c->research_progress = 0;
	if (design == NO_PLAN) free_job(c, JOB_RESEARCH);
	return MSG_OK;
}

static u8 repair(u8 field, u8 building) {
	castle_t *c = &g.castle[field];
	u8 k, value;
	if (building >= BUILDINGS || !c->health[building]) return MSG_NO_BUILDING;
	if (c->health[building] >= building_max[building]) return MSG_FULL;
	for (k = 3; k; k--)
		if (take(c, &c->shield_stock[k - 1], (k - 1) * 5 + DESIGN_SHIELD)) break;
	if (!k) return MSG_EMPTY;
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
	if (command >= CMD_ALLY && command <= CMD_ANSWER)
		return alliance_command(party, command, arg);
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
	case CMD_FORGET:
		if (arg >= DESIGNS || !(c->designs & (1u << arg))) return MSG_NO_DESIGN;
		if (c->product == arg) return MSG_NOT_POSSIBLE;
		c->designs &= ~(1u << arg);
		c->recipe_b &= ~(1u << arg);
		return MSG_OK;
	case CMD_PRODUCT:
		if (!c->health[B_FACTORY]) return MSG_NO_BUILDING;
		if (arg == c->product) arg = NO_PLAN;
		else if (arg >= DESIGNS || !(c->designs & (1u << arg))) return MSG_NO_DESIGN;
		else if (design_epoch(arg) < 5) return MSG_NOT_POSSIBLE;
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
		if (c->free_people <= 1) return MSG_NO_PEOPLE;
		if (!take(c, &c->def_stock[level], level * 5 + DESIGN_DEF)) return MSG_EMPTY;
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
	u8 slot = deposit_slot(field, r);
	u8 *deposit;
	u16 sum = *progress + amount;
	u8 before;
	if (slot == NOBODY) return;
	deposit = &g.field[field].deposit[slot];
	before = *deposit;
	while (sum >= 20 && *deposit && c->stock[r] < STOCK_MAX) {
		sum -= 20;
		c->stock[r]++;
		(*deposit)--;
	}
	*progress = sum >= 20 ? 0 : sum;
	if (before && !*deposit && c->owner == PLAYER) {
		g.events |= 1UL << EV_DEPLETED;
		g.empty_res = r;
		g.empty_field = field;
		g.empty_time = DEPLETED_STEPS;
	}
}

static void production(u8 field) {
	castle_t *c = &g.castle[field];
	u8 r, d, k;
	if (!(g.steps & 7))
		for (r = R_HOLZ; r <= R_KNOCH; r++)
			gather(field, r, &c->mine_progress[r], 20);
	for (r = R_ERZ; r < RES_COUNT; r++) {
		if (!c->job[JOB_MINE + r]) continue;
		gather(field, r, &c->mine_progress[r], c->job[JOB_MINE + r]);
		if (!deposit_get(field, r)) free_job(c, JOB_MINE + r);
	}
	if (c->research_plan != NO_PLAN && c->job[JOB_RESEARCH]) {
		d = c->research_plan;
		c->research_progress += c->job[JOB_RESEARCH];
		if (c->research_progress >= (50u << (d / 5))) {
			c->designs |= 1u << d;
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
			local_event(c->owner, EV_BUILT);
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
	/* In the campaign, several computers grow more slowly, or two and three
	 * of them would overrun the player. */
	k = 20;
	if (setup.campaign && c->owner != PLAYER) k += 15 * (setup.opponents - 1);
	if (!(g.steps % k) && c->free_people >= 2) {
		c->free_people += (c->free_people + 9) / 10;
		if (c->free_people > PEOPLE_MAX) c->free_people = PEOPLE_MAX;
	}
}

void game_step(void) __banked {
	u8 f, p, enemies = 0;
	if (g.result) return;
	g.steps++;
	if (g.empty_time) g.empty_time--;      /* before production sets it again */
	for (f = 0; f < FIELDS; f++)
		if (g.castle[f].owner != NOBODY) production(f);
	battle_step();
	alliance_step();
	for (p = 0; p < PARTIES; p++)
		if (p != PLAYER && party_alive(p)) enemies = 1;
	if (!enemies) {
		g.result = RESULT_WON;
		g.events |= 1UL << EV_VICTORY;
	} else if (!party_alive(PLAYER)) {
		g.result = RESULT_LOST;
		g.events = 1UL << EV_DEFEAT;    /* nothing else matters any more */
	}
	g.dirty = 1;
}
