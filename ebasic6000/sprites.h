#ifndef EBASIC6000_SPRITES_H
#define EBASIC6000_SPRITES_H

#define EBASIC_SPRITE_COUNT 8
#define EBASIC_SPRITE_ROWS 8
#define EBASIC_SCREEN_WIDTH 240
#define EBASIC_SCREEN_HEIGHT 100
#define EBASIC_SCREEN_STRIDE 30

typedef struct {
	unsigned char rows[EBASIC_SPRITE_COUNT][EBASIC_SPRITE_ROWS];
	int x[EBASIC_SPRITE_COUNT];
	int y[EBASIC_SPRITE_COUNT];
	unsigned char positioned[EBASIC_SPRITE_COUNT];
} ebasic_sprites;

typedef struct {
	unsigned char x[EBASIC_SPRITE_COUNT];
	unsigned char y[EBASIC_SPRITE_COUNT];
	unsigned char count;
} ebasic_sprite_frame;

void ebasic_sprites_init(ebasic_sprites *sprites);
int ebasic_sprite_define(ebasic_sprites *sprites, int number, int row, int bits);
int ebasic_sprite_draw(ebasic_sprites *sprites, unsigned char *framebuffer,
	int number, int x, int y, int color);
int ebasic_sprite_move(ebasic_sprites *sprites, unsigned char *framebuffer,
	int number, int x, int y);
int ebasic_sprite_position(const ebasic_sprites *sprites, int number, int *x, int *y);
void ebasic_sprite_frame_init(ebasic_sprite_frame *frame);
int ebasic_sprite_frame_update(const ebasic_sprites *sprites, ebasic_sprite_frame *frame,
	unsigned char *framebuffer, const unsigned char *positions, unsigned char count);

#endif
