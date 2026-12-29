#pragma bank 3
#include "window.h"

static const u8 table[4] = {29, 31, 37, 41};

u16 probe3(u16 x) __banked {
	return x + table[x & 3];
}
