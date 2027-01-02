/* Balancing tables from REGELN.md; linked into the common area of every bank. */
#include "lm.h"

#define H(n) ((R_HOLZ << 4) | n)
#define S(n) ((R_STEN << 4) | n)
#define K(n) ((R_KNOCH << 4) | n)
#define E(n) ((R_ERZ << 4) | n)
#define P(n) ((R_KUPF << 4) | n)
#define L(n) ((R_LEHM << 4) | n)
#define C(n) ((R_KOHLE << 4) | n)
#define I(n) ((R_EISN << 4) | n)
#define O(n) ((R_OEL << 4) | n)
#define U(n) ((R_URAN << 4) | n)
#define SA(n) ((R_SALZ << 4) | n)
#define SC(n) ((R_SCHWF << 4) | n)
#define SI(n) ((R_SILBR << 4) | n)
#define G(n) ((R_GOLD << 4) | n)
#define T(n) ((R_TITAN << 4) | n)
#define CR(n) ((R_KRIST << 4) | n)

const item_t weapons[24] = {
	{"STEIN", 2, 1, {{S(1), K(1)}, {K(1), L(1)}}},
	{"KEULE", 2, 1, {{H(1)}, {K(1), L(1)}}},
	{"SCHLEUDR", 3, 1, {{K(1), S(1)}, {H(1), K(1)}}},
	{"SCHWERT", 4, 1, {{E(2)}, {E(1), K(1)}}},
	{"AXT", 4, 1, {{H(1), P(1)}, {H(1), E(1)}}},
	{"STRWAGEN", 6, 2, {{H(2), E(1)}, {H(2), K(2)}}},
	{"PIKE", 6, 1, {{H(1), E(1)}, {H(2), S(1)}}},
	{"REITER", 7, 1, {{E(1), K(2)}, {H(2), K(2)}}},
	{"KATAPULT", 10, 2, {{H(3), E(1)}, {H(2), S(2), K(1)}}},
	{"LANGBOG", 9, 1, {{H(2), K(1)}, {H(1), I(1)}}},
	{"RITTER", 12, 1, {{I(2), C(1), SA(1)}, {E(3), K(1)}}},
	{"RAMMBOCK", 14, 2, {{H(3), I(1)}, {H(3), S(2)}}},
	{"TRIBOCK", 20, 2, {{H(3), I(1)}, {H(3), S(2), E(1)}}},
	{"MUSKETE", 16, 1, {{I(1), C(1), SC(1)}, {E(1), C(1), H(1)}}},
	{"KUERASS", 18, 1, {{I(2), SI(1)}, {I(2), E(1)}}},
	{"KANONE", 40, 3, {{I(3), G(1)}, {E(3), C(2)}}},
	{"DRAGONER", 25, 1, {{I(1), T(1), K(1)}, {E(1), C(2)}}},
	{"GATLING", 34, 2, {{I(2), C(2)}, {E(2), I(1), C(1)}}},
	{"DOPPELD", 55, 2, {{H(2), I(1), O(2)}, {E(2), O(2)}}},
	{"HAUBITZE", 80, 3, {{I(4), C(2), CR(1)}, {I(3), E(2), C(2)}}},
	{"PANZER", 70, 3, {{I(4), O(2)}, {I(4), C(3)}}},
	{"DUESENJ", 120, 1, {{I(2), O(3)}, {E(2), I(2), C(2)}}},
	{"KPANZER", 130, 3, {{I(4), O(3)}, {I(4), C(3)}}},
	{"ATOM", 0, 1, {{U(3), I(3)}, {U(3), E(2), C(2)}}}
};

const item_t defences[8] = {
	{"STOCK", 3, 1, {{H(1), K(1)}, {K(1), L(1)}}},
	{"SPEER", 6, 1, {{H(1), E(1)}, {H(1), S(1)}}},
	{"BOGEN", 10, 1, {{H(2), K(1)}, {H(1), E(1)}}},
	{"OELKESSL", 16, 1, {{I(2), H(1)}, {E(2), H(2)}}},
	{"ARMBRUST", 25, 1, {{H(1), I(1)}, {H(2), E(1)}}},
	{"GEWEHR", 40, 1, {{I(1), C(1)}, {E(1), C(2)}}},
	{"MG", 70, 1, {{I(2), C(1)}, {E(3), C(2)}}},
	{"ABWEHR", 120, 1, {{I(2), O(2)}, {I(2), C(2)}}}
};

const item_t shields[8] = {
	{"SCHILD1", 0, 1, {{H(2)}, {K(2)}}},
	{"SCHILD2", 0, 1, {{H(2), E(1)}, {H(2), S(1)}}},
	{"SCHILD3", 0, 1, {{S(2), E(1)}, {S(3)}}},
	{"SCHILD4", 0, 1, {{S(2), I(1)}, {S(3), E(1)}}},
	{"SCHILD5", 0, 1, {{I(2)}, {E(2), S(1)}}},
	{"SCHILD6", 0, 1, {{I(2), C(1)}, {S(3), C(2)}}},
	{"SCHILD7", 0, 1, {{I(3)}, {E(3), O(1)}}},
	{"SCHILD8", 0, 1, {{I(2), U(1)}, {I(3), E(1)}}}
};

const u8 shield_repair[8] = {10, 15, 20, 25, 30, 40, 50, 60};
const u8 building_max[BUILDINGS] = {99, 60, 60, 60};

const char resource_name[RES_COUNT][6] = {
	"HOLZ", "STEN", "KNOCH", "ERZ", "KUPF", "LEHM", "KOHLE", "EISN",
	"OEL", "URAN", "SALZ", "SCHWF", "SILBR", "GOLD", "TITAN", "KRIST"
};

static const u8 terrain_minerals[6][4] = {
	{R_KOHLE, R_EISN, R_SALZ, R_SCHWF},
	{R_KOHLE, R_EISN, R_SALZ, R_SCHWF},
	{R_KOHLE, R_EISN, R_SILBR, R_GOLD},
	{R_KOHLE, R_EISN, R_TITAN, R_KRIST},
	{R_KOHLE, R_EISN, R_OEL, R_URAN},
	{R_KOHLE, R_EISN, R_SALZ, R_SILBR}
};

static const u8 alternate_mineral[6] = {
	R_SILBR, R_SILBR, R_SCHWF, R_GOLD, R_TITAN, R_GOLD
};

u8 deposit_slot(u8 field, u8 resource) {
	u8 i, terrain = g.field[field].terrain;
	if (resource < R_FIRST_MINE) return resource;
	for (i = 0; i < 4; i++) {
		u8 mineral = i == 3 && g.field[field].mineral_variant ?
			alternate_mineral[terrain] : terrain_minerals[terrain][i];
		if (mineral == resource) return R_FIRST_MINE + i;
	}
	return NOBODY;
}

u8 deposit_get(u8 field, u8 resource) {
	u8 slot = deposit_slot(field, resource);
	return slot == NOBODY ? 0 : g.field[field].deposit[slot];
}

game_t g;

u8 design_epoch(u8 design) {
	return g.start_epoch + design / 5;
}

const item_t *design_item(u8 design) {
	u8 j = design % 5;
	u8 epoch = design_epoch(design) - 1;
	/* designs behind epoch 8 cannot be researched, but are still looked at */
	if (epoch > 7) epoch = 7;
	if (j == DESIGN_DEF) return &defences[epoch];
	if (j == DESIGN_SHIELD) return &shields[epoch];
	return &weapons[(u8)(epoch * 3 + j)];
}

/* type 1..9 */
u8 design_of_troop(u8 type) {
	type--;
	return (type / 3) * 5 + type % 3;
}

const item_t *troop_item(u8 type) {
	return design_item(design_of_troop(type));
}

u8 troop_epoch(u8 type) {
	return type ? g.start_epoch + (type - 1) / 3 : g.start_epoch;
}

u8 troop_sprite_index(u8 type) {
	u8 epoch;
	if (!type) return NOBODY;
	epoch = troop_epoch(type);
	if (epoch > 8) epoch = 8;
	return (epoch - 1) * 3 + (type - 1) % 3;
}

u8 troop_men(u8 type) {
	return type ? troop_item(type)->men : 1;
}

u8 is_rocket_troop(u8 type) {
	return type && troop_item(type) == &weapons[23];
}

u8 weapon_hits_air(const item_t *item) {
	return item == &weapons[17] || item == &weapons[18] ||
		item == &weapons[21] || item == &weapons[22];
}

u16 field_units(u8 field, u8 party) {
	u16 total = 0;
	u8 t;
	const u8 *p = g.troops[field][party];
	for (t = 0; t < TROOP_TYPES; t++) total += p[t];
	return total;
}
