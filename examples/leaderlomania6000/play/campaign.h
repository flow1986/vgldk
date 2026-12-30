/* The campaign: islands and strength of the computer parties. Used by the menu
 * and by the balancing simulation on the PC. */
#ifndef CAMPAIGN_H
#define CAMPAIGN_H

#include "lm.h"

#define CAMPAIGN_EPOCHS 8

/* The 24 campaign islands, two fields per byte. */
#define W 0                 /* water */
#define F 1                 /* forest */
#define E 2                 /* plains */
#define G 3                 /* mountain */
#define D 4                 /* desert */
#define S 5                 /* swamp */
#define R(a, b, c, d) (a << 4 | b), (c << 4 | d)
static const u8 islands[CAMPAIGN_EPOCHS * 3][FIELDS / 2] = {
	{R(F,F,E,W), R(F,E,F,F), R(E,W,F,F), R(F,F,E,G)},
	{R(F,E,G,W), R(E,F,F,F), R(F,W,W,F), R(F,F,E,F)},
	{R(W,F,F,W), R(F,E,G,F), R(F,G,E,F), R(W,F,F,W)},

	{R(F,F,D,W), R(F,E,F,F), R(W,F,E,D), R(D,E,F,F)},
	{R(D,F,E,W), R(F,W,F,E), R(E,F,W,D), R(W,F,F,F)},
	{R(F,D,W,F), R(F,F,E,F), R(F,E,F,D), R(D,W,F,F)},

	{R(F,E,G,F), R(D,W,W,E), R(F,F,E,F), R(G,F,D,F)},
	{R(W,F,E,G), R(F,D,F,F), R(E,W,F,D), R(G,F,E,W)},
	{R(F,G,W,F), R(E,F,D,E), R(D,E,F,G), R(F,W,G,F)},

	{R(G,F,E,F), R(F,W,D,G), R(E,F,W,F), R(D,G,F,E)},
	{R(F,E,G,W), R(S,F,F,G), R(D,W,E,F), R(W,F,G,E)},
	{R(E,F,G,F), R(G,W,S,D), R(F,S,W,G), R(F,E,F,E)},

	{R(G,E,F,S), R(F,W,G,E), R(S,G,W,F), R(E,F,G,D)},
	{R(F,G,E,W), R(E,W,S,G), R(G,S,F,E), R(W,F,G,D)},
	{R(G,F,G,F), R(E,W,W,E), R(S,W,G,S), R(F,G,F,D)},

	{R(G,E,G,F), R(S,W,D,E), R(E,F,W,G), R(G,S,E,F)},
	{R(W,G,S,F), R(G,E,W,E), R(D,W,G,F), R(F,E,G,W)},
	{R(G,S,E,G), R(E,F,G,D), R(D,G,F,E), R(G,E,S,G)},

	{R(G,E,D,F), R(S,W,G,E), R(E,G,W,S), R(F,D,E,G)},
	{R(D,G,W,S), R(E,W,G,F), R(G,S,E,W), R(W,F,D,G)},
	{R(G,D,E,G), R(S,W,F,D), R(D,F,W,S), R(G,E,D,G)},

	{R(G,D,E,F), R(D,W,G,S), R(E,G,W,D), R(S,E,D,G)},
	{R(W,D,G,S), R(G,E,W,D), R(D,W,E,G), R(S,G,D,W)},
	{R(G,D,S,G), R(D,E,G,E), R(E,G,D,D), R(G,S,G,D)}
};
#undef W
#undef F
#undef E
#undef G
#undef D
#undef S
#undef R

/* People of each computer party: a base that grows a little with the epoch
 * plus half of what the player sends beyond it. See also the slower growth of
 * several computers in rules.c. */
static u16 campaign_ai(u8 epoch, u16 people) {
	u16 base = 20 + epoch;
	return people > base ? base + (people - base) / 2 : base;
}

#endif
