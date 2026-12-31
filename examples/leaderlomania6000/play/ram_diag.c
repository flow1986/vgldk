/* Optional diagnostic: the game and its normal RAM layout remain unchanged. */
#include "ui.h"

#define STACK_SIZE 768
#define EXTRA_START 0xdbb8
#define EXTRA_SIZE 1096

extern u8 stack_arena[STACK_SIZE];
static u8 probe_started;

u16 ram_diag_free(void) __naked {
	__asm
	.globl s__DATA
	.globl l__DATA
	ld hl, #0xd000
	ld de, #s__DATA
	or a
	sbc hl, de
	ld de, #l__DATA
	or a
	sbc hl, de
	ex de, hl
	ret
	__endasm;
}

static void number4(u8 x, u8 y, u16 n) {
	glyph(x, y, '0' + n / 1000 % 10);
	glyph(x + 4, y, '0' + n / 100 % 10);
	glyph(x + 8, y, '0' + n / 10 % 10);
	glyph(x + 12, y, '0' + n % 10);
}

static u8 probe_value(u16 i) {
	return (u8)i ^ (u8)(i >> 8) ^ 0xa5;
}

static void probe_fill(void) {
	volatile u8 *p = (volatile u8 *)EXTRA_START;
	u16 i;
	for (i = 0; i < EXTRA_SIZE; i++) p[i] = probe_value(i);
	probe_started = 1;
}

static u16 probe_matches(void) {
	volatile u8 *p = (volatile u8 *)EXTRA_START;
	u16 i, matches = 0;
	for (i = 0; i < EXTRA_SIZE; i++)
		if (p[i] == probe_value(i)) matches++;
	return matches;
}

static u16 stack_used(void) {
	volatile u8 *p = stack_arena;
	u16 i;
	for (i = 0; i < STACK_SIZE; i++)
		if (p[i] != 0xa5) return STACK_SIZE - i;
	return 0;
}

static u8 wait_press(void) {
	u8 key;
	while (read_key()) audio_poll();
	do {
		audio_poll();
		key = read_key();
	} while (!key);
	if (key == K_OFF) power_off();
	return key;
}

void ram_diag_show(void) {
	u16 used = stack_used(), matches = 0;
	u8 key;
	if (probe_started) matches = probe_matches();
	clear_screen();
	text(8, 4, "RAM-MESSUNG - KEIN SICHERHEITSBEWEIS");
	text(8, 18, "DATEN FREI:");
	number4(72, 18, ram_diag_free());
	text(96, 18, "BYTE BIS D000");
	text(8, 28, "STACKSPUR:");
	number4(72, 28, used);
	text(96, 28, "/0768 BYTE");
	if (used > STACK_SIZE - 32) text(8, 38, "WARNUNG: STACKGRENZE!");
	text(8, 50, "DBB8-DFFF:");
	if (probe_started) {
		number4(72, 50, matches);
		text(96, 50, "/1096 GLEICH");
		if (matches != EXTRA_SIZE) text(8, 60, "WARNUNG: BYTES VERAENDERT!");
	} else text(72, 50, "NICHT GETESTET");
	text(8, 75, "NUR MOMENTAUFNAHME");
	text(8, 88, "ENTER: WEITER   OFF: AUS");
	present(0, 100);
	do key = wait_press(); while (key != K_ENTER && key != K_ESCAPE);
	key_pending = 0;
	key_released = 0;
	held_key = key;
}

void ram_diag_start(void) {
	u8 key;
	probe_started = 0;
	clear_screen();
	text(8, 5, "RAM-TEST: DATEN VORHER SICHERN!");
	text(8, 20, "ENTER UEBERSCHREIBT DBB8-DFFF");
	text(8, 30, "IN DER AKTIVEN RAM-BANK.");
	text(8, 40, "GERAETEDATEN KOENNEN VERLOREN GEHEN.");
	text(8, 55, "ENTER: TEST   ESC: OHNE TEST");
	text(8, 65, "IM SPIEL Q: WERTE ZEIGEN");
	text(8, 80, "OFF: AUSSCHALTEN");
	present(0, 100);
	do key = wait_press(); while (key != K_ENTER && key != K_ESCAPE);
	if (key == K_ENTER) probe_fill();
	ram_diag_show();
}
