/* Castles, fighting and the rocket (bank 3). Allies never harm each other. */
#ifdef __SDCC
#pragma bank 3
#endif
#include "lm.h"

#define ANTI_BIPLANE 6
#define ANTI_JET 7
#define ROCKET_PROOF 8
/* damage per point of building health; early weapons are much weaker */
#define BUILDING_TOUGHNESS (g.start_epoch >= 6 ? 80u : 16u)

static void local_event(u8 party, u8 event) {
	if (party == PLAYER) g.events |= 1u << event;
}

void castle_clear(castle_t *c) __banked {
	u8 i;
	u8 *p = (u8 *)c;
	for (i = 0; i < sizeof(castle_t); i++) p[i] = 0;
	c->owner = NOBODY;
	c->build_plan = NO_PLAN;
	c->research_plan = NO_PLAN;
	c->product = NO_PLAN;
}

void castle_found(u8 field, u8 party, u8 epoch, u16 people) __banked {
	castle_t *c = &g.castle[field];
	castle_clear(c);
	c->owner = party;
	c->epoch = epoch;
	c->free_people = people;
	c->health[B_CASTLE] = building_max[B_CASTLE];
}

u8 combat_on_field(u8 field) __banked {
	castle_t *c = &g.castle[field];
	u8 a, b, l, defended = 0;
	u8 here[PARTIES];
	for (a = 0; a < PARTIES; a++) here[a] = field_units(field, a) != 0;
	if (c->owner != NOBODY)
		for (l = 0; l < SLOTS; l++)
			if (c->slot[l]) defended = 1;
	for (a = 0; a < PARTIES; a++) {
		if (!here[a]) continue;
		if (defended && HOSTILE(a, c->owner)) return 1;
		for (b = a + 1; b < PARTIES; b++)
			if (here[b] && HOSTILE(a, b)) return 1;
	}
	return 0;
}

/* 1: fighting troops/defenders, 2: an unprotected building under attack. */
u8 combat_sound(u8 field) __banked {
	castle_t *c = &g.castle[field];
	u8 p, t, attacker = 0;
	if (combat_on_field(field)) return 1;
	if (c->owner == NOBODY) return 0;
	for (t = 0; t < SLOTS; t++)
		if (c->slot[t]) return 0;
	for (p = 0; p < PARTIES; p++) {
		for (t = 0; t < TROOP_TYPES; t++) {
			if (!g.troops[field][p][t] || (t && !troop_item(t)->strength)) continue;
			if (!HOSTILE(p, c->owner)) return 0;
			attacker = 1;
		}
	}
	return attacker ? 2 : 0;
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
	if (!*pool) return;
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
	u8 p, t, l, defenders = 0, only, owner = c->owner, any = 0;
	for (p = 0; p < PARTIES; p++) {
		strength[p] = planes[p] = men[p] = 0;
		for (t = 0; t < TROOP_TYPES; t++) {
			const item_t *item;
			u16 sum;
			units = g.troops[field][p][t];
			if (!units) continue;
			any = 1;
			item = t ? troop_item(t) : 0;
			sum = units * (item ? item->strength : 1);
			strength[p] = add_capped(strength[p], sum);
			if (item == &weapons[18] || item == &weapons[21])
				planes[p] = add_capped(planes[p], sum);
			if (item != &weapons[23]) men[p] += units * troop_men(t);
		}
	}
	if (!any) {
		for (p = 0; p < PARTIES; p++)
			f->damage[p][0] = f->damage[p][1] = f->damage[p][2] = 0;
		f->site_progress = 0;
		f->alarm = 0;
		return;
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
	if (combat_on_field(field)) {
		for (p = 0; p < PARTIES; p++) {
			u16 ground = 0, biplane = 0, jet = 0;
			u8 e;
			for (e = 0; e < PARTIES; e++) {
				u8 own = e == owner;
				if (!HOSTILE(e, p)) continue;
				ground = add_capped(ground, strength[e] + (own ? def_all : 0));
				biplane = add_capped(biplane, planes[e] + (own ? def_biplane : 0));
				jet = add_capped(jet, planes[e] + (own ? def_jet : 0));
			}
			casualties(field, p, 0, ground);
			casualties(field, p, 1, biplane);
			casualties(field, p, 2, jet);
			if (p == owner && defenders && !strength[p] && ground) {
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
			if (HOSTILE(p, PLAYER) && strength[p]) enemy = 1;
		if (enemy && !f->alarm) g.events |= 1u << EV_ATTACK;
		f->alarm = enemy;
	} else f->alarm = 0;

	if (owner != NOBODY) {
		/* the owner, its allies and its defenders protect the buildings */
		if (defenders) return;
		for (p = 0; p < PARTIES; p++)
			if (!HOSTILE(p, owner) && strength[p]) return;
		for (p = 0; p < PARTIES; p++) {
			if (!strength[p]) continue;
			f->damage_building = add_capped(f->damage_building, strength[p]);
			while (c->owner != NOBODY && f->damage_building >= BUILDING_TOUGHNESS) {
				f->damage_building -= BUILDING_TOUGHNESS;
				damage_building(field, p);
			}
		}
		return;
	}

	/* Troops of one side build a new castle on a free field; it belongs to
	 * the party with the most men. */
	only = NOBODY;
	for (p = 0; p < PARTIES; p++) {
		if (!men[p]) continue;
		if (only != NOBODY && HOSTILE(p, only)) return;
		if (only == NOBODY || men[p] > men[only]) only = p;
	}
	if (only == NOBODY) {
		f->site_progress = 0;
		return;
	}
	if (f->builder >= PARTIES || HOSTILE(f->builder, only)) f->site_progress = 0;
	f->builder = only;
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
	if (c->owner != NOBODY && HOSTILE(c->owner, g.rocket_party))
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

void battle_step(void) __banked {
	u8 f;
	for (f = 0; f < FIELDS; f++)
		if (g.field[f].terrain != TERRAIN_WATER) combat(f);
	rocket();
}
