/* Optional diagnostic: the game and its normal RAM layout remain unchanged. */
#include "ui.h"

#define STACK_SIZE 768
#define BASIC_START 0xc000
#define BASIC_SIZE 8192

extern u8 stack_arena[STACK_SIZE];
void audio_stop(void);
static u8 probe_started;
static u8 basic_state;
static u16 basic_written;
static u16 basic_cursor;
static u16 basic_accesses;
static u8 basic_generation;
static u8 basic_delay;

u8 basic_bank_register(void) __naked {
	__asm
	in a, (0x53)
	ret
	__endasm;
}

/* No stack or ordinary RAM access while another bank is mapped. */
u8 basic_try_byte(u16 address) __naked {
	(void)address;
	__asm
	in a, (0x53)
	ld b, a
	cp #2
	jr nc, basic_failure
	ld c, (hl)
	ld a, #3
	out (0x53), a
	ld e, (hl)
	ld a, #2
	out (0x53), a
	ld d, (hl)
	ld a, d
	cpl
	ld (hl), a
	cp (hl)
	jr nz, basic_restore
	ld a, b
	out (0x53), a
	ld a, (hl)
	cp c
	jr nz, basic_restore
	ld a, #3
	out (0x53), a
	ld a, (hl)
	cp e
	jr nz, basic_restore
	ld a, #2
	out (0x53), a
	ld a, h
	xor l
	xor #0x5a
	ld (hl), a
	cp (hl)
	jr nz, basic_restore
	ld a, b
	out (0x53), a
	ld a, #1
	ret
basic_restore:
	ld a, #2
	out (0x53), a
	ld (hl), d
	ld a, b
	out (0x53), a
basic_failure:
	xor a
	ret
	__endasm;
}

u8 basic_read_byte(u16 address) __naked {
	(void)address;
	__asm
	in a, (0x53)
	ld e, a
	ld a, #2
	out (0x53), a
	ld d, (hl)
	ld a, e
	out (0x53), a
	ld a, d
	ret
	__endasm;
}

void basic_write_byte(u16 address, u16 value) __naked {
	(void)address;
	(void)value;
	__asm
	in a, (0x53)
	ld d, a
	ld a, #2
	out (0x53), a
	ld (hl), e
	ld a, d
	out (0x53), a
	ret
	__endasm;
}

u16 ram_diag_free(void) __naked {
	__asm
	.globl s__DATA
	.globl l__DATA
	ld hl, #0xd448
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

static void number5(u8 x, u8 y, u16 n) {
	glyph(x, y, '0' + n / 10000 % 10);
	number4(x + 4, y, n % 10000);
}

static u8 probe_value(u16 i) {
	return (u8)i ^ (u8)(i >> 8) ^ 0xa5;
}

static void probe_fill(void) {
	u16 i, size = ram_diag_free();
	volatile u8 *p = (volatile u8 *)(BACKBUFFER - size);
	for (i = 0; i < size; i++) p[i] = probe_value(i);
	probe_started = 1;
}

static u16 probe_matches(void) {
	u16 i, matches = 0, size = ram_diag_free();
	volatile u8 *p = (volatile u8 *)(BACKBUFFER - size);
	for (i = 0; i < size; i++)
		if (p[i] == probe_value(i)) matches++;
	return matches;
}

static void basic_fill(void) {
	u16 i;
	basic_written = 0;
	basic_cursor = basic_accesses = 0;
	basic_generation = basic_delay = 0;
	if (basic_bank_register() >= 2) {
		basic_state = 3;
		return;
	}
	for (i = 0; i < BASIC_SIZE; i++) {
		if (!basic_try_byte(BASIC_START + i)) {
			basic_state = 2;
			return;
		}
		basic_written++;
	}
	basic_state = 1;
}

static u16 basic_matches(void) {
	u16 i, matches = 0, address;
	u8 expected;
	for (i = 0; i < basic_written; i++) {
		address = BASIC_START + i;
		expected = ((u8)(address >> 8) ^ (u8)address ^ 0x5a) + basic_generation;
		if (i < basic_cursor) expected++;
		if (basic_read_byte(address) == expected)
			matches++;
	}
	return matches;
}

u8 ram_diag_tick(void) {
	u16 address;
	u8 expected;
	if (basic_state != 1 || ++basic_delay < 16) return 0;
	basic_delay = 0;
	if (basic_bank_register() >= 2) {
		basic_state = 3;
		return 1;
	}
	address = BASIC_START + basic_cursor;
	expected = ((u8)(address >> 8) ^ (u8)address ^ 0x5a) + basic_generation;
	if (basic_read_byte(address) != expected) {
		basic_state = 4;
		return 1;
	}
	basic_write_byte(address, (u8)(expected + 1));
	if (basic_read_byte(address) != (u8)(expected + 1)) {
		basic_state = 4;
		return 1;
	}
	if (basic_accesses != 65535u) basic_accesses++;
	if (++basic_cursor == BASIC_SIZE) {
		basic_cursor = 0;
		basic_generation++;
	}
	return 0;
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
	u16 used = stack_used(), matches = 0, basic = 0;
	u8 key;
	audio_stop();
	if (probe_started) matches = probe_matches();
	if (basic_state == 1 && basic_bank_register() >= 2) basic_state = 3;
	if (basic_state == 1 || basic_state == 4) basic = basic_matches();
	if (basic_state == 1 && basic != BASIC_SIZE) basic_state = 4;
	clear_screen();
	text(8, 4, "RAM-MESSUNG - KEIN SICHERHEITSBEWEIS");
	text(8, 18, "DATEN FREI:");
	number4(72, 18, ram_diag_free());
	text(96, 18, "BYTE BIS D448");
	text(8, 28, "STACKSPUR:");
	number4(72, 28, used);
	text(96, 28, "/0768 BYTE");
	if (used > STACK_SIZE - 32) text(8, 38, "WARNUNG: STACKGRENZE!");
	text(8, 50, "FREI-TEST:");
	if (probe_started) {
		number4(72, 50, matches);
		glyph(92, 50, '/');
		number4(96, 50, ram_diag_free());
		text(116, 50, "GLEICH");
	} else text(72, 50, "NICHT GETESTET");
	text(8, 60, "BASIC:");
	if (basic_state == 1 || basic_state == 4) {
		number4(72, 60, basic);
		text(96, 60, "/8192 GLEICH");
	} else if (basic_state == 2) {
		text(72, 60, "ABBRUCH");
		text(8, 70, "KONFLIKT! BITTE OFF");
	} else if (basic_state == 3) text(72, 60, "AKTIV/UNBEK");
	else text(72, 60, "NICHT GETESTET");
	if (basic_state == 4) text(8, 70, "ZUGRIFFSFEHLER! BITTE OFF");
	else if (probe_started && matches != ram_diag_free())
		text(8, 70, "WARNUNG: BYTES VERAENDERT!");
	text(8, 78, "ZUGRIFFE:");
	number5(72, 78, basic_accesses);
	text(8, 88, "ENTER: WEITER   OFF: AUS");
	present(0, 100);
	do key = wait_press(); while (basic_state == 2 || basic_state == 4 ||
	                            (key != K_ENTER && key != K_ESCAPE));
	key_pending = 0;
	key_released = 0;
	held_key = key;
}

void ram_diag_start(void) {
	u8 key;
	probe_started = 0;
	basic_state = 0;
	basic_cursor = basic_accesses = 0;
	basic_generation = basic_delay = 0;
	clear_screen();
	text(8, 5, "RAM-TEST: DATEN VORHER SICHERN!");
	text(8, 20, "ENTER TESTET DEN FREIEN BEREICH");
	text(8, 30, "ZWISCHEN DATEN UND D448.");
	text(8, 40, "GERAETEDATEN KOENNEN VERLOREN GEHEN.");
	text(8, 55, "ENTER: TEST   ESC: OHNE TEST");
	text(8, 65, "IM SPIEL Q: WERTE ZEIGEN");
	text(8, 80, "OFF: AUSSCHALTEN");
	present(0, 100);
	do key = wait_press(); while (key != K_ENTER && key != K_ESCAPE);
	if (key == K_ENTER) probe_fill();
	clear_screen();
	text(8, 5, "BASIC-BANK 2: ZUSAETZLICHER TEST");
	text(8, 20, "ENTER UEBERSCHREIBT C000-DFFF");
	text(8, 30, "BASIC UND GERAETEDATEN GEFAEHRDET!");
	text(8, 40, "AUCH EDITOR KANN BETROFFEN SEIN.");
	text(8, 55, "ENTER: TEST   ESC: OHNE TEST");
	text(8, 70, "TEST DAUERT ETWAS. OFF: AUS");
	present(0, 100);
	do key = wait_press(); while (key != K_ENTER && key != K_ESCAPE);
	if (key == K_ENTER) {
		clear_screen();
		text(8, 30, "BASIC-BANK WIRD GETESTET...");
		present(0, 100);
		basic_fill();
	}
	ram_diag_show();
}
