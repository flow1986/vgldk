/* Alliances and random numbers (bank 3).
 * Gigalomania decides requests by chance (1/3) with a waiting time; here the
 * balance of power counts too: a strong third party makes allies. */
#ifdef __SDCC
#pragma bank 3
#endif
#include "lm.h"

#define ASK_WAIT 40

u8 random_below(u8 limit) __banked {
	g.rng = g.rng * 25173u + 13849u;
	return (u8)(((g.rng >> 8) * limit) >> 8);
}

u8 party_alive(u8 party) __banked {
	u8 f;
	for (f = 0; f < FIELDS; f++)
		if (g.castle[f].owner == party || field_units(f, party)) return 1;
	return 0;
}

/* People and troops; castles count extra. */
static u16 power(u8 party) {
	u16 total = 0;
	u8 f;
	for (f = 0; f < FIELDS; f++) {
		if (g.castle[f].owner == party) total += 50 + g.castle[f].free_people;
		total += field_units(f, party) * 2;
	}
	return total;
}

static u16 team_power(u8 team) {
	u16 total = 0;
	u8 p;
	for (p = 0; p < PARTIES; p++)
		if (g.team[p] == team && party_alive(p)) total += power(p);
	return total;
}

/* Would at least one living enemy remain after a and b join? */
static u8 two_sides(u8 a, u8 b) {
	u8 p;
	for (p = 0; p < PARTIES; p++)
		if (HOSTILE(p, a) && HOSTILE(p, b) && party_alive(p)) return 1;
	return 0;
}

static void join(u8 a, u8 b) {
	u8 p, old = g.team[b];
	for (p = 0; p < PARTIES; p++)
		if (g.team[p] == old) g.team[p] = g.team[a];
}

static void leave(u8 party) {
	u8 p, team, used;
	for (team = 0; team < PARTIES; team++) {
		used = 0;
		for (p = 0; p < PARTIES; p++)
			if (p != party && g.team[p] == team) used = 1;
		if (!used) {
			g.team[party] = team;
			return;
		}
	}
}

/* Does the computer party "asked" accept "from"? */
static u8 accepts(u8 asked, u8 from) {
	u16 mine = team_power(g.team[asked]), theirs = team_power(g.team[from]);
	u16 threat = 0, value;
	u8 p;
	for (p = 0; p < PARTIES; p++) {
		if (!HOSTILE(p, asked) || !HOSTILE(p, from) || !party_alive(p)) continue;
		value = team_power(g.team[p]);
		if (value > threat) threat = value;
	}
	if (theirs > threat && theirs > mine) return !random_below(8);
	if (threat > mine && threat > theirs) return random_below(4) != 0;
	/* easy opponents are friendlier to the player */
	return random_below(from == PLAYER && g.level[asked] == LEVEL_EASY ? 2 : 4) == 0;
}

static u8 propose(u8 from, u8 to) {
	u8 *wait;
	if (to >= PARTIES || to == from || !HOSTILE(from, to) || !party_alive(to))
		return MSG_NOT_POSSIBLE;
	if (!two_sides(from, to)) return MSG_ONE_SIDE;
	/* the player waits per opponent, the computer after every request */
	wait = from == PLAYER ? &g.player_wait[to] : &g.ally_wait[from];
	if (*wait) return MSG_WAIT;
	if (to == PLAYER) {
		if (g.asking != NOBODY) return MSG_WAIT;
		*wait = ASK_WAIT * 4;
		g.asking = from;
		g.ask_time = ASK_STEPS;
		g.events |= 1UL << EV_ASK;
		return MSG_ASKED;
	}
	*wait = ASK_WAIT;
	if (!accepts(to, from)) {
		if (from == PLAYER) g.events |= 1UL << EV_NO;
		return MSG_DECLINED;
	}
	join(from, to);
	if (from == PLAYER) g.events |= 1UL << EV_YES;
	return MSG_ACCEPTED;
}

u8 alliance_command(u8 party, u8 command, u8 arg) __banked {
	u8 p, from;
	if (command == CMD_ALLY) return propose(party, arg);
	if (command == CMD_ANSWER) {
		if (party != PLAYER || g.asking == NOBODY) return MSG_NOT_POSSIBLE;
		from = g.asking;
		g.asking = NOBODY;
		if (!arg) {
			g.events |= 1UL << EV_NO;
			return MSG_DECLINED;
		}
		if (!two_sides(party, from)) return MSG_ONE_SIDE;
		join(party, from);
		g.events |= 1UL << EV_YES;
		return MSG_ACCEPTED;
	}
	for (p = 0; p < PARTIES; p++)
		if (p != party && !HOSTILE(p, party)) {
			if (!HOSTILE(p, PLAYER) && party != PLAYER) g.events |= 1UL << EV_BROKEN;
			leave(party);
			return MSG_OK;
		}
	return MSG_NOT_POSSIBLE;
}

void alliance_step(void) __banked {
	u8 p, q, sides = 0;
	for (p = 0; p < PARTIES; p++) {
		if (g.ally_wait[p]) g.ally_wait[p]--;
		if (g.player_wait[p]) g.player_wait[p]--;
	}
	/* if only one side is left, its alliances end */
	for (p = 0; p < PARTIES && sides < 2; p++) {
		if (!party_alive(p)) continue;
		for (q = 0; q < p; q++)
			if (!HOSTILE(p, q) && party_alive(q)) break;
		if (q == p) sides++;
	}
	if (sides < 2)
		for (p = 0; p < PARTIES; p++) g.team[p] = p;
	if (g.asking != NOBODY && (!--g.ask_time || !party_alive(g.asking) ||
	    !HOSTILE(g.asking, PLAYER) || !two_sides(PLAYER, g.asking)))
		g.asking = NOBODY;
}

/* Computer diplomacy: join against the leader, leave a winning ally. */
void alliance_ai(u8 party) __banked {
	u16 value, most = 0, least = 0xffff;
	u8 p, leader = party, weakest = NOBODY;
	if (random_below(16)) return;
	for (p = 0; p < PARTIES; p++) {
		if (!party_alive(p)) continue;
		value = power(p);
		if (value > most) {
			most = value;
			leader = p;
		}
	}
	if (leader != party && !HOSTILE(leader, party)) {
		if (!random_below(4)) alliance_command(party, CMD_BREAK, 0);
		return;
	}
	if (leader == party) return;
	for (p = 0; p < PARTIES; p++) {
		if (p == party || p == leader || !HOSTILE(p, party) || !party_alive(p))
			continue;
		/* easy opponents do not gang up on the player */
		if (leader == PLAYER && g.level[party] == LEVEL_EASY) continue;
		value = power(p);
		if (value < least) {
			least = value;
			weakest = p;
		}
	}
	if (weakest != NOBODY) propose(party, weakest);
}
