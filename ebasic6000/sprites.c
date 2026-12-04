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
	unsigned char row, bits, left, right, shift;
	int py;
	unsigned int offset;

	if (x <= -EBASIC_SPRITE_ROWS || x >= EBASIC_SCREEN_WIDTH ||
		y <= -EBASIC_SPRITE_ROWS || y >= EBASIC_SCREEN_HEIGHT)
		return;
	for (row = 0; row < EBASIC_SPRITE_ROWS; row++) {
		py = y + row;
		if (py < 0 || py >= EBASIC_SCREEN_HEIGHT) continue;
		bits = sprites->rows[number][row];
		if (!bits) continue;
		offset = (unsigned int)py * EBASIC_SCREEN_STRIDE;
		if (x < 0) {
			left = bits << -x;
			right = 0;
		} else {
			shift = (unsigned char)x & 7;
			offset += (unsigned int)x >> 3;
			left = bits >> shift;
			right = shift ? bits << (8 - shift) : 0;
		}
		if (color) framebuffer[offset] |= left;
		else framebuffer[offset] &= (unsigned char)~left;
		if (right && x < EBASIC_SCREEN_WIDTH - 8) {
			if (color) framebuffer[offset + 1] |= right;
			else framebuffer[offset + 1] &= (unsigned char)~right;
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

void ebasic_sprite_frame_init(ebasic_sprite_frame *frame) {
	frame->count = 0;
}

int ebasic_sprite_frame_update(const ebasic_sprites *sprites, ebasic_sprite_frame *frame,
	unsigned char *framebuffer, const unsigned char *positions, unsigned char count) {
	unsigned char i, x, y, changed = 0;
	if (!count || count > EBASIC_SPRITE_COUNT) return 0;
	for (i = 0; i < count; i++) {
		x = positions[2 * i];
		y = positions[2 * i + 1];
		if (x != 255 && (x >= EBASIC_SCREEN_WIDTH || y >= EBASIC_SCREEN_HEIGHT))
			return 0;
	}
	for (i = 0; i < frame->count; i++) {
		if (frame->x[i] != 255 &&
		    (i >= count || frame->x[i] != positions[2 * i] ||
		     frame->y[i] != positions[2 * i + 1])) {
			draw(sprites, framebuffer, i, frame->x[i], frame->y[i], 0);
			changed = 1;
		}
	}
	for (i = 0; i < count; i++) {
		x = positions[2 * i];
		y = positions[2 * i + 1];
		if (i >= frame->count || frame->x[i] != x || frame->y[i] != y)
			changed = 1;
		frame->x[i] = x;
		frame->y[i] = y;
	}
	frame->count = count;
	if (changed) {
		for (i = 0; i < count; i++)
			if (frame->x[i] != 255)
				draw(sprites, framebuffer, i, frame->x[i], frame->y[i], 1);
	}
	return 1;
}
