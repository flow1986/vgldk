/* Test of the planned cartridge layout: the common code runs from page 0 in the
 * window at 0x4000, the four 16 KiB pages are switched at 0x8000. */
#define LCD_FONT_4x6
#define VGLDK_NO_SOUND
#define KEY_LEFT 136
#include <vgldk.h>
#include <stdiomin.h>
#include "window.h"

#define SPEECH_STATE1 0xf97a
#define SPEECH_STATE2 0xf97e
#define SPEECH_POS 0xf981
#define SPEECH_END 0xf983
#define SPEECH_BUFFER 360
#define SAMPLE_TABLE 0xb000
#define SPEECH_BANK 3
#define CHUNK 512
#define PAGE_SUMMED 0x3ffe      /* the last two bytes hold the sum */

__sfr __at 0x10 speech_control;
__sfr __at 0x11 speech_data;
__sfr __at 0x51 window_port;
__sfr __at 0x52 bank_port;
__sfr __at 0x55 select_port;

u8 diag[6];             /* port 0x55 before/after, four bytes at 0x4000 */
u8 current_bank;
u8 speech_buffer[SPEECH_BUFFER];
u8 audio_active, sample, spoken;
u16 audio_end;
static u16 saved_pos, saved_end, saved_state2;
u16 rounds, errors, calls;
u8 page_ok[4];          /* 0 = not yet checked, 1 = good, 2 = bad */
static u8 page, last_key;
static u16 offset, sum;
/* the constants of the bank functions, to check their results */
static const u8 add1[4] = {3, 5, 7, 11}, add2[4] = {13, 17, 19, 23},
	add3[4] = {29, 31, 37, 41};

static void delay(u16 count) {
	volatile u16 i;
	for (i = 0; i < count; i++) {
		__asm
			nop
			nop
			nop
			nop
		__endasm;
	}
}

static u8 reset_speech(void) {
	u8 i;
	u16 timeout;
	speech_control = 0;
	delay(10);
	speech_data = 0xff;
	delay(10);
	speech_control = 4;
	for (i = 0; i < 9; i++) {
		for (timeout = 0; timeout < 0x100; timeout++)
			if (!(speech_control & 2)) break;
		if (timeout == 0x100) {
			speech_control = 0;
			return 0;
		}
		speech_data = 0xf0;
	}
	speech_control = 0;
	delay(0x0800);
	speech_control = 4;
	return 1;
}

static void audio_stop(void) {
	if (!audio_active) return;
	*(volatile u8 *)SPEECH_STATE1 = 0;
	*(volatile u16 *)SPEECH_STATE2 = 0;
	speech_control = 0;
	*(volatile u16 *)SPEECH_POS = saved_pos;
	*(volatile u16 *)SPEECH_END = saved_end;
	*(volatile u16 *)SPEECH_STATE2 = saved_state2;
	audio_active = 0;
}

static u16 load_sample(u8 index) {
	const u8 *table = (const u8 *)SAMPLE_TABLE, *source;
	u16 length = 0, i;
	u8 checksum = 0;
	bank_port = 0x20 | SPEECH_BANK;
	if (table[0] == 'L' && table[1] == 'P' && index < table[2]) {
		source = table + 3 + index * 5;
		length = source[2] | (u16)source[3] << 8;
		checksum = source[4];
		source = table + (source[0] | (u16)source[1] << 8);
		if (length > SPEECH_BUFFER) length = 0;
		for (i = 0; i < length; i++) {
			speech_buffer[i] = source[i];
			checksum ^= speech_buffer[i];
		}
	}
	bank_port = 0x20 | current_bank;
	return checksum ? 0 : length;
}

static void audio_start(u8 index) {
	u16 length;
	if (audio_active || *(volatile u8 *)SPEECH_STATE1) return;
	length = load_sample(index);
	if (!length) {
		errors++;
		return;
	}
	audio_end = (u16)speech_buffer + length - 1;
	saved_pos = *(volatile u16 *)SPEECH_POS;
	saved_end = *(volatile u16 *)SPEECH_END;
	saved_state2 = *(volatile u16 *)SPEECH_STATE2;
	*(volatile u16 *)SPEECH_POS = (u16)speech_buffer;
	*(volatile u16 *)SPEECH_END = audio_end;
	*(volatile u8 *)SPEECH_STATE1 = 1;
	*(volatile u16 *)SPEECH_STATE2 = 0xffff;
	audio_active = 1;
	spoken++;
	if (!reset_speech()) audio_stop();
}

static void audio_poll(void) {
	volatile u8 *p = (volatile u8 *)SPEECH_POS;
	u8 hi, lo, again;
	if (!audio_active) return;
	do {
		hi = p[1];
		lo = p[0];
		again = p[1];
	} while (hi != again);
	if (((u16)hi << 8 | lo) > audio_end) audio_stop();
}

static void at(u8 row) {
	lcd_text_col = 0;
	lcd_text_row = row;
}

static void hex(u8 value) {
	static const char digits[] = "0123456789ABCDEF";
	putchar(digits[value >> 4]);
	putchar(digits[value & 15]);
}

static void number(u16 value) {
	u16 place;
	for (place = 10000; place; place /= 10) putchar('0' + value / place % 10);
}

static void show_pages(void) {
	u8 i;
	at(3);
	for (i = 0; i < 4; i++) {
		printf("SEITE ");
		putchar('0' + i);
		printf(page_ok[i] == 1 ? " OK    " : page_ok[i] ? " FEHLER" : " ...   ");
		printf("  ");
	}
	at(5);
	printf("DURCHLAEUFE ");
	number(rounds);
	printf("   FEHLER ");
	number(errors);
}

static void show_state(void) {
	at(7);
	printf("PORT51 ");
	hex(window_port);
	printf("  PORT55 ");
	hex(select_port);
	printf(" (START ");
	hex(diag[0]);
	printf(")");
	at(9);
	printf("SPRACHE: ");
	number(spoken);
	printf(audio_active ? "  LAEUFT" : "  BEREIT");
	at(11);
	printf("TASTE: ");
	putchar(last_key > ' ' && last_key < 127 ? last_key : '-');
}

/* One step of the endless check of all four pages and of banked calls. */
static void check(void) {
	const u8 *p;
	u16 n, x, y;

	if (page) {
		bank_port = 0x20 | page;
		p = (const u8 *)0x8000 + offset;
	} else p = (const u8 *)0x4000 + offset;
	n = offset + CHUNK > PAGE_SUMMED ? PAGE_SUMMED - offset : CHUNK;
	offset += n;
	while (n--) sum += *p++;
	if (offset == PAGE_SUMMED) {
		page_ok[page] = sum == (p[0] | (u16)p[1] << 8) ? 1 : 2;
		if (page_ok[page] == 2) errors++;
	}
	bank_port = 0x20 | current_bank;

	x = calls++;
	y = x + add1[x & 3];
	if (probe1(x) != (u16)(y ^ add2[y & 3] ^ 0x1111)) errors++;
	if (probe3(x) != (u16)(x + add3[x & 3])) errors++;

	if (offset == PAGE_SUMMED) {
		offset = sum = 0;
		page = (page + 1) & 3;
		if (!page) rounds++;
		show_pages();
	}
}

void main(void) {
	u8 i, key, previous = 0, was_active;

	current_bank = 0;
	bank_port = 0x20;
	audio_active = sample = spoken = last_key = page = 0;
	offset = sum = rounds = errors = calls = 0;
	for (i = 0; i < 4; i++) page_ok[i] = 0;

	lcd_clear();
	printf("LEADER TEST: CART-FENSTER 0X4000\n");
	printf("PROGRAMM LAEUFT BEI ");
	hex((u16)main >> 8);
	hex((u16)main & 255);
	at(13);
	printf("ENTER: SPRACHE  ANDERE TASTEN: ANZEIGE\n");
	printf("OFF: AUSSCHALTEN");
	show_pages();
	show_state();

	for (;;) {
		keyboard_matrix_out(0x7f);
		i = keyboard_matrix_in1();
		keyboard_matrix_out(0xff);
		if (!(i & 1)) {
			audio_stop();
			poweroff();
		}
		was_active = audio_active;
		audio_poll();
		check();
		key = keyboard_inkey();
		if (key != previous) {
			previous = key;
			if (key) {
				last_key = key;
				if (key == KEY_ENTER || key == '\n') {
					audio_start(sample);
					sample++;
					if (sample >= 19) sample = 0;
				}
				show_state();
			}
		}
		if (was_active != audio_active) show_state();
	}
}
