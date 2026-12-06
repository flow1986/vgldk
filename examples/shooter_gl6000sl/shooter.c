/* Native port of ebasic6000/demo.bas, using its SPRFRAME renderer. */
#define VGLDK_NO_SOUND
#include <vgldk.h>
#include "../../ebasic6000/sprites.h"

#define LEFT  1
#define RIGHT 2
#define DOWN  4
#define UP    8
#define FIRE 16

static ebasic_sprites sprites;
static ebasic_sprite_frame frame;
unsigned char shooter_positions[8];
static int x, y, shot_x, shot_y, enemy_x[2], enemy_y[2];
static unsigned long score;

static unsigned char pressed(unsigned char scan) {
	unsigned char value;
	keyboard_matrix_out((unsigned char)~(1u << ((scan & 63) >> 3)));
	value = scan < 64 ? keyboard_matrix_in1() : keyboard_matrix_in2();
	keyboard_matrix_out(0xff);
	return !(value & (1u << (scan & 7)));
}

static void check_off(void) {
	if (pressed(0x38)) poweroff();
}

static void text(const char *s) {
	while (*s) lcd_putchar(*s++);
}

static void number(unsigned long value) {
	static const unsigned long place[] = {
		1000000000UL, 100000000UL, 10000000UL, 1000000UL, 100000UL,
		10000UL, 1000UL, 100UL, 10UL, 1UL
	};
	unsigned char i, digit, started = 0;
	for (i = 0; i < 10; i++) {
		digit = 0;
		while (value >= place[i]) { value -= place[i]; digit++; }
		if (digit || started || i == 9) {
			lcd_putchar('0' + digit);
			started = 1;
		}
	}
}

void shooter_present(void) {
	shooter_positions[0] = x;
	shooter_positions[1] = y;
	shooter_positions[2] = shot_x < 0 ? 255 : shot_x;
	shooter_positions[3] = shot_y;
	shooter_positions[4] = enemy_x[0];
	shooter_positions[5] = enemy_y[0];
	shooter_positions[6] = enemy_x[1];
	shooter_positions[7] = enemy_y[1];
	ebasic_sprite_frame_update(&sprites, &frame, (unsigned char *)LCD_ADDR, shooter_positions, 4);
}

void shooter_start(void) {
	static const unsigned char player[8] = {16, 24, 252, 255, 255, 252, 24, 16};
	static const unsigned char shot[8] = {0, 0, 0, 126, 126, 0, 0, 0};
	static const unsigned char enemy[8] = {60, 126, 219, 255, 126, 36, 66, 0};
	unsigned char i;
	ebasic_sprites_init(&sprites);
	ebasic_sprite_frame_init(&frame);
	for (i = 0; i < 8; i++) {
		ebasic_sprite_define(&sprites, 0, i, player[i]);
		ebasic_sprite_define(&sprites, 1, i, shot[i]);
		ebasic_sprite_define(&sprites, 2, i, enemy[i]);
		ebasic_sprite_define(&sprites, 3, i, enemy[i]);
	}
	x = 20; y = 40; shot_x = -1; shot_y = 0; score = 0;
	enemy_x[0] = 190; enemy_x[1] = 230;
	enemy_y[0] = 40; enemy_y[1] = 68;
	lcd_clear();
	shooter_present();
}

unsigned char shooter_step(unsigned char keys) {
	unsigned char i, dead = 0;
	if ((keys & LEFT) && x > 0) x -= 2;
	if ((keys & RIGHT) && x < 230) x += 2;
	if ((keys & DOWN) && y < 90) y += 2;
	if ((keys & UP) && y > 0) y -= 2;
	if ((keys & FIRE) && shot_x < 0) { shot_x = x + 8; shot_y = y; }
	if (shot_x >= 0) {
		shot_x += 8;
		if (shot_x > 239) shot_x = -1;
	}
	for (i = 0; i < 2; i++) {
		enemy_x[i] -= 2;
		if (shot_x >= 0 && shot_x + 7 >= enemy_x[i] &&
		    shot_x - 8 <= enemy_x[i] + 7 && shot_y + 7 >= enemy_y[i] &&
		    shot_y <= enemy_y[i] + 7) {
			shot_x = -1;
			enemy_x[i] = 232;
			score++;
		}
		if (x + 7 >= enemy_x[i] && x <= enemy_x[i] + 7 &&
		    y + 7 >= enemy_y[i] && y <= enemy_y[i] + 7) dead = 1;
		if (enemy_x[i] < 0) enemy_x[i] = 232;
	}
	if (!dead) shooter_present();
	return dead;
}

void wait_enter(void) {
	while (pressed(0x3d)) check_off();
	while (!pressed(0x3d)) check_off();
	while (pressed(0x3d)) check_off();
}

void main(void) {
	unsigned char keys, dead;
	text("SHOOTER C - ENTER START\nPFEILE: BEWEGEN  LEER: SCHUSS\nESC: ABBRUCH  OFF: AUS");
	for (;;) {
		wait_enter();
		shooter_start();
		dead = 0;
		for (;;) {
			check_off();
			if (pressed(0x2a)) break;
			keys = 0;
			if (pressed(0x58)) keys |= LEFT;
			if (pressed(0x68)) keys |= RIGHT;
			if (pressed(0x60)) keys |= DOWN;
			if (pressed(0x1f)) keys |= UP;
			if (pressed(0x40)) keys |= FIRE;
			dead = shooter_step(keys);
			if (dead) break;
		}
		lcd_clear();
		if (dead) {
			text("GAME OVER - PUNKTE: ");
			number(score);
		} else text("ABGEBROCHEN");
		text("\nENTER: NEUSTART  OFF: AUS");
	}
}
