#pragma bank 1
#include "window.h"

static const u8 table[4] = {3, 5, 7, 11};

u16 probe1(u16 x) __banked {
	return probe2(x + table[x & 3]) ^ 0x1111;
}
