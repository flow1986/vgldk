#include <assert.h>
#include <limits.h>
#include <string.h>

#include "../sprites.h"

#define FRAME_SIZE (EBASIC_SCREEN_STRIDE * EBASIC_SCREEN_HEIGHT)

static void check_clipped_rows(void) {
	ebasic_sprites sprites;
	unsigned char actual[FRAME_SIZE], expected[FRAME_SIZE];
	int x, y, row, col, px, py;
	const int ys[] = {-8, -1, 0, 96, 99, 100};
	unsigned int i;
	ebasic_sprites_init(&sprites);
	for (row = 0; row < 8; row++)
		assert(ebasic_sprite_define(&sprites, 0, row, 0xa5 ^ (row * 17)));
	for (x = -8; x <= 240; x++) {
		for (i = 0; i < sizeof(ys) / sizeof(ys[0]); i++) {
			y = ys[i];
			memset(actual, 0, sizeof(actual));
			memset(expected, 0, sizeof(expected));
			for (row = 0; row < 8; row++) {
				for (col = 0; col < 8; col++) {
					px = x + col;
					py = y + row;
					if (px >= 0 && px < EBASIC_SCREEN_WIDTH &&
					    py >= 0 && py < EBASIC_SCREEN_HEIGHT &&
					    (sprites.rows[0][row] & (0x80 >> col)))
						expected[py * EBASIC_SCREEN_STRIDE + px / 8] |= 0x80 >> (px & 7);
				}
			}
			assert(ebasic_sprite_draw(&sprites, actual, 0, x, y, 1));
			assert(memcmp(actual, expected, FRAME_SIZE) == 0);
			assert(ebasic_sprite_draw(&sprites, actual, 0, x, y, 0));
			memset(expected, 0, sizeof(expected));
			assert(memcmp(actual, expected, FRAME_SIZE) == 0);
		}
	}
}

int main(void) {
	ebasic_sprites sprites;
	ebasic_sprite_frame scene;
	unsigned char memory[FRAME_SIZE + 2];
	unsigned char *frame = memory + 1;
	unsigned char positions[] = {7, 0, 7, 0};
	int x, y;

	check_clipped_rows();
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

	memset(frame, 0, FRAME_SIZE);
	ebasic_sprites_init(&sprites);
	ebasic_sprite_frame_init(&scene);
	assert(ebasic_sprite_define(&sprites, 0, 0, 0x80));
	assert(ebasic_sprite_define(&sprites, 1, 0, 0x80));
	assert(ebasic_sprite_frame_update(&sprites, &scene, frame, positions, 2));
	assert(frame[0] == 0x01);
	positions[0] = 8;
	assert(ebasic_sprite_frame_update(&sprites, &scene, frame, positions, 2));
	assert(frame[0] == 0x01 && frame[1] == 0x80);
	positions[2] = 255;
	assert(ebasic_sprite_frame_update(&sprites, &scene, frame, positions, 2));
	assert(frame[0] == 0 && frame[1] == 0x80);
	positions[0] = 240;
	assert(!ebasic_sprite_frame_update(&sprites, &scene, frame, positions, 2));
	assert(frame[1] == 0x80 && scene.x[0] == 8);
	positions[0] = 8;
	positions[1] = 100;
	assert(!ebasic_sprite_frame_update(&sprites, &scene, frame, positions, 2));
	assert(!ebasic_sprite_frame_update(&sprites, &scene, frame, positions, 0));
	assert(!ebasic_sprite_frame_update(&sprites, &scene, frame, positions, 9));
	positions[1] = 0;
	assert(ebasic_sprite_frame_update(&sprites, &scene, frame, positions, 1));
	assert(frame[1] == 0x80);
	assert(memory[0] == 0xa5 && memory[FRAME_SIZE + 1] == 0x5a);
	return 0;
}
