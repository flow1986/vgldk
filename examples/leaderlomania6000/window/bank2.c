#pragma bank 2
#include "window.h"

static const u8 table[4] = {13, 17, 19, 23};

u16 probe2(u16 x) __banked {
	return x ^ table[x & 3];
}
