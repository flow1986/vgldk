/* All screen drawing (bank 1). */
#ifdef __SDCC
#pragma bank 1
#endif
#include "ui.h"

/* MANN and one distinct sprite for every weapon in tables.c. */
static const u8 man_sprite[8] = {0x18, 0x18, 0x3c, 0x5a, 0x18, 0x24, 0x24, 0x42};
static const u8 weapon_sprites[24][8] = {
	{0x00, 0x18, 0x3c, 0x7e, 0x7e, 0x3c, 0x18, 0x00}, /* STEIN */
	{0x00, 0x01, 0x03, 0x06, 0x0c, 0x1c, 0x38, 0x70}, /* KEULE */
	{0x81, 0x42, 0x24, 0x18, 0x18, 0x18, 0x24, 0x42}, /* SCHLEUDR */
	{0x18, 0x18, 0x18, 0x18, 0x3c, 0x3c, 0x18, 0x18}, /* SCHWERT */
	{0x30, 0x38, 0x3c, 0x3e, 0x1c, 0x18, 0x10, 0x10}, /* AXT */
	{0x00, 0x00, 0x7e, 0xdb, 0xff, 0xff, 0x24, 0x24}, /* STRWAGEN */
	{0x10, 0x10, 0x10, 0x10, 0x18, 0x18, 0x18, 0x18}, /* PIKE */
	{0x0c, 0x1e, 0x3f, 0x1f, 0x0f, 0x1e, 0x24, 0x42}, /* REITER */
	{0x00, 0x04, 0x06, 0xff, 0xff, 0x18, 0x24, 0x42}, /* KATAPULT */
	{0x03, 0x07, 0x0f, 0x1f, 0x1f, 0x0f, 0x07, 0x03}, /* LANGBOG */
	{0x3c, 0x7e, 0x66, 0x7e, 0x3c, 0x3c, 0x24, 0x66}, /* RITTER */
	{0x00, 0x00, 0x00, 0xff, 0xff, 0x18, 0x18, 0x18}, /* RAMMBOCK */
	{0x0c, 0x18, 0x30, 0x7e, 0xff, 0x18, 0x18, 0x18}, /* TRIBOCK */
	{0x00, 0x04, 0x0c, 0x1c, 0x38, 0x70, 0xe0, 0xc0}, /* MUSKETE */
	{0x00, 0x3c, 0x7e, 0x7e, 0x3c, 0x3c, 0x66, 0x66}, /* KUERASS */
	{0x00, 0x00, 0x3e, 0x3e, 0x7f, 0x3e, 0x0c, 0x0c}, /* KANONE */
	{0x01, 0x03, 0x07, 0x0f, 0x1f, 0x3e, 0x0c, 0x0c}, /* DRAGONER */
	{0x24, 0x24, 0x24, 0x7e, 0x5a, 0x7e, 0x5a, 0x7e}, /* GATLING */
	{0x81, 0xc3, 0x7e, 0x18, 0xff, 0x7e, 0x24, 0x42}, /* DOPPELD */
	{0x00, 0x0c, 0x3e, 0x7f, 0x7f, 0x3e, 0x1c, 0x0c}, /* HAUBITZE */
	{0x00, 0x00, 0x3c, 0x7e, 0xff, 0x5a, 0x7e, 0x42}, /* PANZER */
	{0x00, 0x18, 0x3c, 0x7e, 0xff, 0x7e, 0x3c, 0x18}, /* DUESENJ */
	{0x18, 0x3c, 0x7e, 0xff, 0xdb, 0xff, 0x7e, 0x5a}, /* KPANZER */
	{0x08, 0x2a, 0x5c, 0xff, 0x3e, 0x7f, 0x2a, 0x08}  /* ATOM */
};
/* Eight epochs, each with a castle, mine, factory and laboratory. */
static const u8 building_sprites[8][BUILDINGS][8] = {
	{
		{0x18, 0x3c, 0x7e, 0xff, 0xdb, 0xdb, 0xc3, 0xff},
		{0x00, 0x18, 0x3c, 0x7e, 0xdb, 0xc3, 0xc3, 0xff},
		{0x04, 0x0c, 0x3c, 0x7e, 0xff, 0xb5, 0xb5, 0xff},
		{0x18, 0x24, 0x7e, 0xff, 0xa5, 0xbd, 0x81, 0xff}
	},
	{
		{0x10, 0x38, 0x7c, 0xfe, 0xba, 0xba, 0x82, 0xfe},
		{0x18, 0x18, 0x7e, 0xff, 0xc3, 0xa5, 0xc3, 0xff},
		{0x20, 0x60, 0x78, 0x7e, 0xfe, 0xaa, 0xba, 0xfe},
		{0x18, 0x3c, 0x7e, 0x7e, 0x5a, 0x5a, 0x42, 0x7e}
	},
	{
		{0x18, 0x3c, 0x7e, 0xff, 0xa5, 0xa5, 0xa5, 0xff},
		{0x00, 0x7e, 0xff, 0xc3, 0xa5, 0x99, 0xc3, 0xff},
		{0x04, 0x04, 0x3e, 0x7f, 0xff, 0xad, 0xad, 0xff},
		{0x18, 0x3c, 0x7e, 0xff, 0xa5, 0xa5, 0x81, 0xff}
	},
	{
		{0xaa, 0xfe, 0x7c, 0x7c, 0x7c, 0x6c, 0x6c, 0xfe},
		{0x24, 0x24, 0x7e, 0x5a, 0xdb, 0xc3, 0xc3, 0xff},
		{0x20, 0x60, 0x68, 0x7c, 0xfe, 0xaa, 0x92, 0xfe},
		{0x18, 0x3c, 0x7e, 0x5a, 0x5a, 0x7e, 0x42, 0x7e}
	},
	{
		{0xaa, 0xfe, 0xfe, 0xba, 0xfe, 0xc6, 0xc6, 0xfe},
		{0x18, 0x24, 0x7e, 0x66, 0xff, 0xc3, 0xa5, 0xff},
		{0x22, 0x66, 0x6a, 0x7e, 0xfe, 0xaa, 0x82, 0xfe},
		{0x10, 0x38, 0x7c, 0xfe, 0xaa, 0xba, 0x82, 0xfe}
	},
	{
		{0x24, 0x3c, 0x7e, 0xff, 0x99, 0xbd, 0x81, 0xff},
		{0x24, 0x3c, 0x7e, 0x5a, 0xff, 0xc3, 0x99, 0xff},
		{0x44, 0x44, 0x54, 0x7e, 0xfe, 0xaa, 0xaa, 0xfe},
		{0x18, 0x18, 0x7e, 0xff, 0xa5, 0xbd, 0x81, 0xff}
	},
	{
		{0x18, 0x3c, 0x7e, 0xff, 0xbd, 0xa5, 0x81, 0xff},
		{0x18, 0x3c, 0x7e, 0x5a, 0xff, 0xbd, 0x81, 0xff},
		{0x24, 0x24, 0x6c, 0x7e, 0xff, 0xa5, 0xa5, 0xff},
		{0x24, 0x3c, 0x7e, 0xff, 0xbd, 0xa5, 0x81, 0xff}
	},
	{
		{0x18, 0x18, 0x7e, 0xff, 0xa5, 0x99, 0xa5, 0xff},
		{0x18, 0x18, 0x7e, 0xff, 0xbd, 0x99, 0x81, 0xff},
		{0x24, 0x24, 0x66, 0xff, 0xbd, 0x99, 0xa5, 0xff},
		{0x18, 0x3c, 0x7e, 0xff, 0x99, 0xa5, 0x99, 0xff}
	}
};
static const char building_names[BUILDINGS][7] = {"BURG", "MINE", "FABRIK", "LABOR"};
static const char terrain_names[6][8] = {
	"WASSER", "WALD", "EBENE", "GEBIRGE", "WUESTE", "SUMPF"
};
static const char * const messages[MSG_COUNT] = {
	"", "KEINE FREIEN", "KEINE BURG", "KEIN BAUPLAN", "ROHSTOFF FEHLT",
	"KEIN GEBAEUDE", "VOLL", "ZIEL UNGUELTIG", "WASSER", "SCHON GEBAUT",
	"NICHT MOEGLICH", "LAGER LEER", "LABOR FEHLT", "SCHON ERFORSCHT",
	"KEINE TRUPPEN", "RAKETE FLIEGT", "ABGELEHNT", "AKZEPTIERT",
	"KEIN GEGNER MEHR", "WARTEN:", "ANFRAGE LAEUFT"
};
static const char titles[11][13] = {
	"", "BAU", "FORSCHUNG", "ROHSTOFFE", "TRUPPEN", "BEWEGUNG",
	"VERTEIDIGUNG", "REPARIEREN", "FERTIGUNG", "BAUPLAENE", "BUENDNIS"
};
static const char labels[10][10] = {
	"(B)AU", "(F)ORSCH", "(R)OH", "(T)RUPP", "(Z)IEHEN", "(V)ERT", "R(E)PAR",
	"(M)FABRIK", "(L)PLAENE", "(X)BUND"
};

static void sprite(u8 x, u8 y, const u8 *data, u8 scale) {
	u8 row, col, mask, i, j;
	for (row = 0; row < 8; row++) {
		mask = 0x80;
		for (col = 0; col < 8; col++, mask >>= 1)
			if (data[row] & mask)
				for (i = 0; i < scale; i++)
					for (j = 0; j < scale; j++)
						pixel(x + col * scale + i, y + row * scale + j, 1);
	}
}

/* The four buildings left and right of the main menu. */
void menu_buildings(void) __banked {
	u8 b;
	for (b = 0; b < BUILDINGS; b++)
		sprite(b & 1 ? 204 : 20, b & 2 ? 50 : 20, building_sprites[0][b], 2);
}

static const char *troop_name(u8 type) {
	return type ? troop_item(type)->name : "MANN";
}

static void design_stat(u8 x, u8 y, u8 design) {
	const item_t *item = design_item(design);
	u8 type = design % 5, epoch = design_epoch(design);
	glyph(x, y, type == DESIGN_DEF ? 'V' : type == DESIGN_SHIELD ? 'R' : 'A');
	glyph(x + 4, y, ':');
	if (type == DESIGN_SHIELD) number3(x + 8, y, shield_repair[epoch - 1]);
	else if (item == &weapons[23]) text(x + 8, y, "---");
	else number3(x + 8, y, item->strength);
	if ((type == DESIGN_DEF && epoch >= ANTI_BIPLANE_EPOCH) ||
	    (type < DESIGN_DEF && weapon_hits_air(item)))
		glyph(x + 20, y, 'L');
}

static u8 *own_job(u8 job) {
	static u8 zero;
	castle_t *c = &g.castle[ui.sector];
	zero = 0;
	return c->owner == PLAYER ? &c->job[job] : &zero;
}

static void boxed_buttons(const char *left, const char *right) {
	box(50, 71, 61, 12);
	box(118, 71, 62, 12);
	text(54, 74, left);
	text(122, 74, right);
}

static void selector(const char *name) {
	/* the alliance list is vertical and uses W/S */
	u8 list = ui.screen == SCREEN_ALLIANCE;
	text(50, 26, list ? "(W)<" : "(A)<");
	text(72, 26, name);
	text(126, 26, list ? "(S)>" : "(D)>");
	box(48, 23, 21, 11);
	box(122, 23, 22, 11);
}

/* e.g. "3EISN 1KOHLE" */
static void costs(u8 x, u8 y, const u8 *recipe) {
	u8 i;
	for (i = 0; i < 3; i++) {
		if (!recipe[i]) continue;
		glyph(x, y, '0' + (recipe[i] & 15));
		text(x + 4, y, resource_name[recipe[i] >> 4]);
		x += 32;
	}
}

static void map_cells(void) {
	u8 i, x, y, j, k;
	for (i = 0; i < FIELDS; i++) {
		x = 4 + (i & 3) * 9;
		y = 12 + (i >> 2) * 9;
		for (j = 1; j < 9; j++)
			for (k = 1; k < 9; k++) pixel(x + j, y + k, 0);
		if (g.field[i].terrain == TERRAIN_WATER) {
			for (j = 2; j < 7; j++) {
				pixel(x + j, y + 2 + (j & 1), 1);
				pixel(x + j, y + 5 + (j & 1), 1);
			}
		} else {
			if (g.castle[i].owner != NOBODY) party_symbol(x + 2, y + 2, g.castle[i].owner);
			if (!ui.blink)
				for (j = 0; j < PARTIES; j++) {
					/* one corner per party */
					u8 px = x + (j == 1 || j == 2 ? 5 : 1);
					u8 py = y + (j == 1 || j == 3 ? 5 : 1);
					u8 a, b;
					if (!field_units(i, j)) continue;
					for (a = 0; a < 3; a++)
						for (b = 0; b < 3; b++) pixel(px + a, py + b, 1);
				}
			if (g.rocket_time && g.rocket_target == i && !ui.blink)
				for (j = 1; j < 9; j++) {
					pixel(x + j, y + j, 1);
					pixel(x + 9 - j, y + j, 1);
				}
		}
		if (i == ui.sector || (ui.screen == SCREEN_MOVE && i == ui.target))
			for (j = 1; j < 9; j++) pixel(x + j, y + 8, 1);
	}
}

static void map(void) {
	u8 i, r;
	u16 miners = 0;
	text(4, 2, "FELD");
	field_name(24, 2, ui.sector);
	text(44, 2, "EPO:");
	if (g.castle[ui.sector].owner != NOBODY)
		number2(64, 2, g.castle[ui.sector].epoch);
	else text(64, 2, "--");
	for (i = 0; i < FIELDS; i++) box(4 + (i & 3) * 9, 12 + (i >> 2) * 9, 10, 10);
	map_cells();
	text(4, 54, "FREI:");
	if (g.castle[ui.sector].owner == PLAYER) number3(24, 54, g.castle[ui.sector].free_people);
	text(4, 64, "BAU:");
	number2(20, 64, *own_job(JOB_BUILD));
	text(4, 74, "FOR:");
	number2(20, 74, *own_job(JOB_RESEARCH));
	text(4, 84, "ROH:");
	for (r = R_ERZ; r < RES_COUNT; r++) miners += *own_job(JOB_MINE + r);
	number3(20, 84, miners);
	text(4, 93, "TR:");
	number3(16, 93, field_units(ui.sector, PLAYER));
	text(164, 2, "FA:");
	number2(176, 2, *own_job(JOB_FACTORY));
}

/* Groups of at least two living parties, including those without the player. */
static u8 alliance_count(void) {
	u8 team, p, members, count = 0;
	for (team = 0; team < PARTIES; team++) {
		members = 0;
		for (p = 0; p < PARTIES; p++)
			if (g.team[p] == team && party_alive(p)) members++;
		if (members > 1) count++;
	}
	return count;
}

static void menu(void) {
	castle_t *c = &g.castle[ui.sector];
	u8 i;
	text(188, 2, "(C):");
	glyph(204, 2, '0' + ui.cursor_speed);
	text(212, 2, "(G):");
	glyph(228, 2, '0' + ui.speed);
	for (i = 0; i < 10; i++) {
		box(188, 12 + i * 8, 51, 9);
		text(190, 14 + i * 8, labels[i]);
	}
	glyph(230, 86, '0' + alliance_count());
	if (c->owner != PLAYER) return;
	/* remaining work in steps, shown while people are assigned */
	if (c->build_plan != NO_PLAN && c->job[JOB_BUILD])
		number2(226, 14, (40 - c->build_progress + c->job[JOB_BUILD] - 1) / c->job[JOB_BUILD]);
	if (c->research_plan != NO_PLAN && c->job[JOB_RESEARCH])
		number2(226, 22, ((50u << (c->research_plan / 5)) - c->research_progress +
			c->job[JOB_RESEARCH] - 1) / c->job[JOB_RESEARCH]);
	if (c->product != NO_PLAN) number2(226, 70, c->amount);
}

static void troop_column(u8 x, u8 party, u8 *row) {
	u8 t, y;
	for (t = 0; t < TROOP_TYPES && *row < 9; t++) {
		u8 count = g.troops[ui.sector][party][t];
		if (!count) continue;
		y = 12 + *row * 9;
		if (ui.names) text(x, y + 1, troop_name(t));
		else {
			glyph(x, y + 1, troop_name(t)[0]);
			sprite(x + 6, y, t ? weapon_sprites[troop_sprite_index(t)] :
				man_sprite, 1);
			number3(x + 15, y + 1, count);
			party_symbol(x + 29, y + 1, party);
		}
		(*row)++;
	}
}

static void overview(void) {
	castle_t *c = &g.castle[ui.sector];
	u8 unit, x, y, l, row = 0;
	text(100, 2, terrain_names[g.field[ui.sector].terrain]);
	text(136, 2, "ANDERE");
	if (c->owner != NOBODY) {
		party_symbol(108, 9, c->owner);
		for (unit = 0; unit < BUILDINGS; unit++) {
			if (!c->health[unit]) continue;
			x = 88 + (unit & 1) * 24;
			y = 26 + (unit >> 1) * 32;
			number2(x + 4, y - 8, c->health[unit]);
			sprite(x, y, building_sprites[c->epoch - 1][unit], 2);
			for (l = 0; l < 2; l++)
				if (c->slot[unit * 2 + l])
					glyph(x + l * 12, y + 18, '0' + c->slot[unit * 2 + l]);
		}
	} else if (g.field[ui.sector].site_progress) {
		text(88, 25, "BURG");
		text(88, 34, "BAU:");
		number2(104, 34, g.field[ui.sector].site_progress);
	}
	troop_column(44, PLAYER, &row);
	row = 0;
	for (l = 1; l < PARTIES; l++) troop_column(136, l, &row);
}

/* The allies of one party. (SDCC drops this loop when it is nested in
 * alliances().) */
static void partners(u8 party, u8 y) {
	u8 q, x = 162;
	for (q = 0; q < PARTIES; q++) {
		if (q == party || HOSTILE(party, q) || !party_alive(q)) continue;
		text(146, y, "MIT");
		party_symbol(x, y, q);
		x += 8;
	}
}

static void alliances(void) {
	u8 p, y, row = 0;
	for (p = 1; p < PARTIES; p++) {
		if (!party_alive(p)) continue;
		y = 38 + row++ * 8;
		if (p == ui.item + 1) box(48, y - 2, 134, 9);
		party_symbol(52, y, p);
		text(62, y, "PARTEI");
		glyph(90, y, '1' + p);
		text(102, y, HOSTILE(p, PLAYER) ? "FEIND" : "VERBUENDET");
		partners(p, y);
	}
	if (ui.item != NO_ITEM) selector("W/S WAHL");
	text(50, 62, "BUND GEGEN STAERKERE");
	box(50, 71, 61, 12);
	text(54, 74, "(A) LOESEN");
	box(118, 71, 62, 12);
	text(122, 74, "(D) ANFRAGE");
}

static void panel(void) {
	castle_t *c = &g.castle[ui.sector];
	const item_t *item;
	u8 i, x, y, d = ui.item, own = c->owner == PLAYER;
	box(46, 11, 138, 76);
	text(50, 14, titles[ui.screen]);
	if (own) {
		text(138, 14, "FREI:");
		number3(158, 14, c->free_people);
	}
	if (ui.screen == SCREEN_MOVE) {
		u8 rocket = 0;
		text(50, 26, "VON:");
		field_name(66, 26, ui.sector);
		text(90, 26, "ZU:");
		if (ui.target == NOBODY) text(102, 26, "---");
		else field_name(102, 26, ui.target);
		text(50, 39, "ALLE TRUPPEN:");
		number3(106, 39, field_units(ui.sector, PLAYER));
		for (i = 1; i < TROOP_TYPES; i++)
			if (g.troops[ui.sector][PLAYER][i] && is_rocket_troop(i)) rocket = 1;
		if (rocket) text(50, 50, "NUR DIE RAKETE STARTET!");
		text(50, 61, "ZIEL: 2X ENTER  ESC: ENDE");
		return;
	}
	if (ui.screen == SCREEN_RESOURCES) {
		u8 k = 0, visible = 0, first = resource_page_start();
		for (i = 0; i < RES_COUNT; i++) {
			if (!item_visible(i)) continue;
			if (visible++ < first) continue;
			if (k == 8) break;
			x = k < 4 ? 50 : 116;
			y = 34 + (k % 4) * 11;
			k++;
			if (i == ui.item) box(x - 2, y - 2, 66, 10);
			text(x, y, resource_name[i]);
			if (i < R_ERZ) text(x + 22, y, "--");
			else number2(x + 22, y, *own_job(JOB_MINE + i));
			number2(x + 32, y, own ? c->stock[i] : 0);
#ifdef __EMSCRIPTEN__
			if (i >= R_ERZ) {
				glyph(x + 42, y, '-');
				glyph(x + 50, y, '+');
			}
#endif
		}
		if (!k) text(50, 40, "KEINE ROHSTOFFE");
		else text(50, 24, "NAME P LG");
		if (k > 4) text(116, 24, "NAME P LG");
		text(50, 79, terrain_names[g.field[ui.sector].terrain]);
		text(90, 79, "W/S WAHL A/D LEUTE");
		return;
	}
	if (ui.screen == SCREEN_ALLIANCE) {
		alliances();
		return;
	}
	if (!own) {
		text(50, 40, "KEINE BURG AUF DEM FELD");
		return;
	}
	switch (ui.screen) {
	case SCREEN_BUILD:
		if (d == NO_ITEM) {
			text(50, 40, "NICHTS ZU BAUEN");
			break;
		}
		selector(building_names[d + 1]);
		sprite(108, 25, building_sprites[c->epoch - 1][d + 1], 1);
		text(50, 39, "LEUTE:");
		number2(74, 39, c->job[JOB_BUILD]);
		text(90, 39, "STAND:");
		number2(114, 39, c->build_progress);
		text(122, 39, "/40");
		text(50, 51, "PLAN:");
		text(74, 51, c->build_plan == NO_PLAN ? "KEINER" : building_names[c->build_plan]);
		text(50, 61, "(P) PLAN EIN/AUS");
		boxed_buttons("(S) WENIGER", "(W) MEHR");
		break;
	case SCREEN_RESEARCH:
		if (d == NO_ITEM) {
			text(50, 40, "NICHTS ZU ERFORSCHEN");
			break;
		}
		item = design_item(d);
		selector(item->name);
		text(148, 26, d % 5 == DESIGN_DEF ? "(V)" : d % 5 == DESIGN_SHIELD ? "(R)" : "(A)");
		glyph(164, 26, 'E');
		glyph(168, 26, '0' + design_epoch(d));
		text(50, 37, "LEUTE:");
		number2(74, 37, c->job[JOB_RESEARCH]);
		text(90, 37, "PLAN:");
		text(110, 37, c->research_plan == NO_PLAN ? "KEINER" :
			design_item(c->research_plan)->name);
		design_stat(150, 37, d);
		text(50, 46, "ZEIT:");
		number3(70, 46, c->research_plan == d ? c->research_progress : 0);
		glyph(82, 46, '/');
		number3(86, 46, 50u << (d / 5));
		text(102, 46, c->research_plan == d ? "LAEUFT" : "ERFORSCHBAR");
		for (i = 0; i < 2; i++) {
			y = 55 + i * 7;
			glyph(50, y, ui.recipe == i ? '>' : ' ');
			glyph(54, y, 'A' + i);
			glyph(58, y, recipe_possible(ui.sector, item->recipe[i]) ? ':' : '!');
			costs(62, y, item->recipe[i]);
		}
		boxed_buttons("(S) WENIGER", "(W) MEHR");
		text(148, 46, "(H) A/B");
		text(160, 62, "(P)");
		break;
	case SCREEN_ARMY:
		selector(troop_name(d));
		sprite(108, 25, d ? weapon_sprites[troop_sprite_index(d)] : man_sprite, 1);
		text(50, 39, "VORRAT:");
		if (d) number3(78, 39, c->armory[d - 1]);
		else text(78, 39, "---");
		text(100, 39, "FELD:");
		number2(120, 39, g.troops[ui.sector][PLAYER][d]);
		text(134, 39, "MANN:");
		glyph(154, 39, '0' + troop_men(d));
		text(50, 51, "(U) ALLE IN BURG");
		text(130, 51, "ANG:");
		if (d && is_rocket_troop(d)) text(146, 51, "---");
		else number3(146, 51, d ? troop_item(d)->strength : 1);
		if (d && weapon_hits_air(troop_item(d))) glyph(158, 51, 'L');
		if (d && troop_epoch(d) > 8) break;
		boxed_buttons("(S) BURG", "(W) FELD");
		break;
	case SCREEN_DEFENSE:
		if (d == NO_ITEM) text(50, 26, "KEINE VERTEIDIGUNG");
		else {
			selector(defences[g.start_epoch + d - 1].name);
			glyph(108, 26, '1' + d);
		}
		text(50, 39, "PLATZ:");
		text(78, 39, building_names[ui.slot >> 1]);
		glyph(106, 39, '1' + (ui.slot & 1));
		text(50, 49, "BELEGT:");
		text(82, 49, c->slot[ui.slot] ?
			defences[g.start_epoch + c->slot[ui.slot] - 2].name : "NEIN");
		if (d != NO_ITEM) design_stat(150, 49, d * 5 + DESIGN_DEF);
		text(50, 60, "(H) PLATZ");
		if (d == NO_ITEM) {
			box(50, 71, 61, 12);
			text(54, 74, "(S) ZURUECK");
			break;
		}
		text(94, 60, "LAGER:");
		number2(118, 60, c->def_stock[d]);
		boxed_buttons("(S) ZURUECK", "(W) SETZEN");
		break;
	case SCREEN_REPAIR:
		text(50, 51, "SCHILDE:");
		number3(86, 51, c->shield_stock[0] + c->shield_stock[1] + c->shield_stock[2]);
		text(106, 51, "R:");
		for (i = 0; i < 3; i++) {
			if (g.start_epoch + i <= 8) number2(114 + i * 12, 51, shield_repair[g.start_epoch + i - 1]);
			else text(114 + i * 12, 51, "--");
			if (i < 2) glyph(122 + i * 12, 51, '/');
		}
		if (d == NO_ITEM) {
			text(50, 40, "NICHTS ZU REPARIEREN");
			break;
		}
		selector(building_names[d]);
		text(50, 39, "ZUSTAND:");
		number2(86, 39, c->health[d]);
		text(50, 61, "KOSTEN: 1 SCHILD");
		box(118, 71, 62, 12);
		text(122, 74, "(W) REPAR");
		break;
	case SCREEN_FACTORY:
		if (d == NO_ITEM) {
			text(50, 40, c->health[B_FACTORY] ? "NICHTS ZU FERTIGEN" : "KEINE FABRIK");
			break;
		}
		item = design_item(d);
		selector(item->name);
		costs(50, 37, item->recipe[(c->recipe_b >> d) & 1]);
		text(50, 45, "LAGER:");
		number2(74, 45, d % 5 == DESIGN_DEF ? c->def_stock[d / 5] :
			d % 5 == DESIGN_SHIELD ? c->shield_stock[d / 5] :
			c->armory[(u8)(d / 5 * 3 + d % 5)]);
		design_stat(150, 45, d);
		text(50, 53, "LEUTE:");
		number2(74, 53, c->job[JOB_FACTORY]);
		text(90, 53, "MENGE:");
		number2(114, 53, c->amount);
		text(130, 53, "AUFTRAG:");
		text(130, 60, c->product == NO_PLAN ? "KEINER" : design_item(c->product)->name);
		text(50, 62, "(-)  (+)  (P)AN/AUS");
		boxed_buttons("(S) WENIGER", "(W) MEHR");
		break;
	default:
		if (d == NO_ITEM) {
			text(50, 40, "NOCH NICHTS ERFORSCHT");
			break;
		}
		item = design_item(d);
		selector(item->name);
		text(148, 26, d % 5 == DESIGN_DEF ? "(V)" : d % 5 == DESIGN_SHIELD ? "(R)" : "(A)");
		glyph(164, 26, 'E');
		glyph(168, 26, '0' + design_epoch(d));
		text(50, 39, "KOSTEN:");
		costs(82, 39, item->recipe[(c->recipe_b >> d) & 1]);
		design_stat(150, 50, d);
		text(50, 61, ui.forget_pending ? "(P) BESTAETIGEN" : "(P) VERGESSEN");
		break;
	}
}

static void status_line(void) {
#ifdef __EMSCRIPTEN__
	if (g.rocket_time && g.empty_time) text(28, 93, "ESC");
	else text(188, 93, "(ESC)");
	text(216, 93, "(O)");
#endif
	if (g.rocket_time) {
		text(44, 93, g.rocket_party == PLAYER ? "DEINE RAKETE AUF" : "ATOMRAKETE AUF");
		field_name(112, 93, g.rocket_target);
		glyph(128, 93, ':');
		number2(132, 93, g.rocket_time);
	}
	if (g.asking != NOBODY) {
		if (g.rocket_time) {
			party_symbol(144, 93, g.asking);
			text(152, 93, "J/N?");
		} else {
			party_symbol(44, 93, g.asking);
			text(52, 93, "BUND?");
			text(76, 93, "(J)A");
			text(96, 93, "(N)EIN");
		}
		return;
	}
	if (ui.message_time) {
		const char *s = ui.message == MSG_UNIT ? troop_name(ui.unit) : messages[ui.message];
		text(g.rocket_time ? 144 : 44, 93, s);
		if (ui.message == MSG_WAIT)
			number2(g.rocket_time ? 176 : 76, 93, g.player_wait[ui.unit]);
	} else if (g.empty_time) {
		u8 x = g.rocket_time ? 144 : 44;
		text(x, 93, resource_name[g.empty_res]);
		text(x + 24, 93, "LEER");
		field_name(x + 44, 93, g.empty_field);
	}
}

void redraw(void) __banked {
	ui_fix_item();
	clear_screen();
	map();
	menu();
	if (ui.screen == SCREEN_OVERVIEW) overview();
	else panel();
	status_line();
	if (g.result) {
		u8 y, x;
		for (y = 30; y < 68; y++)
			for (x = 56; x < 184; x++) pixel(x, y, 0);
		box(56, 30, 128, 38);
		text(g.result == RESULT_WON ? 104 : 100, 38,
			g.result == RESULT_WON ? "GEWONNEN!" : "VERLOREN");
		if (setup.campaign) text(92, 54, "(ENTER) WEITER");
		else text(90, 54, "(ENTER) HAUPTMENUE");
	}
	present(0, 100);
	cursor_toggle();    /* the cursor exists only on the LCD */
}

void redraw_map(void) __banked {
	map_cells();
	cursor_toggle();
	present(13, 35);    /* rows of the map cells */
	cursor_toggle();
}
