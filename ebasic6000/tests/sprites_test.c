#include <assert.h>
#include <limits.h>
#include <string.h>

#include "../sprites.h"

#define FRAME_SIZE (EBASIC_SCREEN_STRIDE * EBASIC_SCREEN_HEIGHT)

int main(void) {
	ebasic_sprites sprites;
	unsigned char memory[FRAME_SIZE + 2];
	unsigned char *frame = memory + 1;
	int x, y;

	memset(memory, 0, sizeof(memory));
	memory[0] = 0xa5;
	memory[FRAME_SIZE + 1] = 0x5a;
	ebasic_sprites_init(&sprites);
	assert(!ebasic_sprite_position(&sprites, 0, &x, &y));
	assert(!ebasic_sprite_define(&sprites, 8, 0, 0xff));
	assert(!ebasic_sprite_define(&sprites, 0, 8, 0xff));
	assert(!ebasic_sprite_define(&sprites, 256, 0, 0xff));
	assert(!ebasic_sprite_define(&sprites, 0, -1, 0xff));
	assert(!ebasic_sprite_define(&sprites, 0, 0, 256));
	assert(ebasic_sprite_define(&sprites, 0, 0, 0x81));
	assert(ebasic_sprite_define(&sprites, 0, 7, 0xff));
	assert(ebasic_sprite_draw(&sprites, frame, 0, 7, 0, 1));
	assert(frame[0] == 0x01 && frame[1] == 0x02);
	assert(frame[7 * EBASIC_SCREEN_STRIDE] == 0x01);
	assert(frame[7 * EBASIC_SCREEN_STRIDE + 1] == 0xfe);
	assert(ebasic_sprite_position(&sprites, 0, &x, &y) && x == 7 && y == 0);
	assert(ebasic_sprite_move(&sprites, frame, 0, 16, 1));
	assert(frame[0] == 0 && frame[1] == 0);
	assert(frame[EBASIC_SCREEN_STRIDE + 2] == 0x81);
	assert(ebasic_sprite_position(&sprites, 0, &x, &y) && x == 16 && y == 1);
	assert(ebasic_sprite_draw(&sprites, frame, 0, 16, 1, 0));
	assert(frame[EBASIC_SCREEN_STRIDE + 2] == 0);

	memset(frame, 0, FRAME_SIZE);
	assert(ebasic_sprite_draw(&sprites, frame, 0, -7, 99, 1));
	assert(frame[99 * EBASIC_SCREEN_STRIDE] == 0x80);
	assert(ebasic_sprite_draw(&sprites, frame, 0, 239, 99, 1));
	assert(frame[FRAME_SIZE - 1] == 0x01);
	assert(ebasic_sprite_draw(&sprites, frame, 0, INT_MAX, INT_MIN, 1));
	assert(!ebasic_sprite_draw(&sprites, frame, 8, 0, 0, 1));
	assert(!ebasic_sprite_draw(&sprites, frame, 0, 0, 0, 2));
	assert(!ebasic_sprite_draw(&sprites, frame, -1, 0, 0, 1));
	assert(!ebasic_sprite_move(&sprites, frame, 8, 0, 0));
	assert(memory[0] == 0xa5 && memory[FRAME_SIZE + 1] == 0x5a);
	return 0;
}
