/*
 * Software sprite drawing based on examples/basic/basic.c (VGLDK, GPL-3.0).
 * The caller supplies the GL6000SL framebuffer and owns the sprite state.
 */
#include "sprites.h"

void ebasic_sprites_init(ebasic_sprites *sprites) {
	unsigned char n, row;
	for (n = 0; n < EBASIC_SPRITE_COUNT; n++) {
		for (row = 0; row < EBASIC_SPRITE_ROWS; row++)
			sprites->rows[n][row] = 0;
		sprites->x[n] = 0;
		sprites->y[n] = 0;
		sprites->positioned[n] = 0;
	}
}

int ebasic_sprite_define(ebasic_sprites *sprites, int number, int row, int bits) {
	if (number < 0 || number >= EBASIC_SPRITE_COUNT ||
		row < 0 || row >= EBASIC_SPRITE_ROWS || bits < 0 || bits > 255)
		return 0;
	sprites->rows[number][row] = (unsigned char)bits;
	return 1;
}

static void draw(const ebasic_sprites *sprites, unsigned char *framebuffer,
	unsigned char number, int x, int y, unsigned char color) {
	unsigned char row, col, bits, mask;
	int px, py;
	unsigned int offset;

	if (x <= -EBASIC_SPRITE_ROWS || x >= EBASIC_SCREEN_WIDTH ||
		y <= -EBASIC_SPRITE_ROWS || y >= EBASIC_SCREEN_HEIGHT)
		return;
	for (row = 0; row < EBASIC_SPRITE_ROWS; row++) {
		py = y + row;
		if (py < 0 || py >= EBASIC_SCREEN_HEIGHT) continue;
		bits = sprites->rows[number][row];
		for (col = 0; col < EBASIC_SPRITE_ROWS; col++) {
			px = x + col;
			if (px < 0 || px >= EBASIC_SCREEN_WIDTH ||
				!(bits & (0x80u >> col))) continue;
			offset = (unsigned int)py * EBASIC_SCREEN_STRIDE +
				(unsigned int)px / 8;
			mask = (unsigned char)(0x80u >> (px & 7));
			if (color) framebuffer[offset] |= mask;
			else framebuffer[offset] &= (unsigned char)~mask;
		}
	}
}

int ebasic_sprite_draw(ebasic_sprites *sprites, unsigned char *framebuffer,
	int number, int x, int y, int color) {
	if (number < 0 || number >= EBASIC_SPRITE_COUNT || color < 0 || color > 1)
		return 0;
	draw(sprites, framebuffer, (unsigned char)number, x, y, (unsigned char)color);
	sprites->x[number] = x;
	sprites->y[number] = y;
	sprites->positioned[number] = 1;
	return 1;
}

int ebasic_sprite_move(ebasic_sprites *sprites, unsigned char *framebuffer,
	int number, int x, int y) {
	if (number < 0 || number >= EBASIC_SPRITE_COUNT) return 0;
	if (sprites->positioned[number])
		draw(sprites, framebuffer, (unsigned char)number, sprites->x[number],
			sprites->y[number], 0);
	draw(sprites, framebuffer, (unsigned char)number, x, y, 1);
	sprites->x[number] = x;
	sprites->y[number] = y;
	sprites->positioned[number] = 1;
	return 1;
}

int ebasic_sprite_position(const ebasic_sprites *sprites, int number, int *x, int *y) {
	if (number < 0 || number >= EBASIC_SPRITE_COUNT || !sprites->positioned[number])
		return 0;
	*x = sprites->x[number];
	*y = sprites->y[number];
	return 1;
}
