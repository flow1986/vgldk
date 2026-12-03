/* GL6000SL console adapter for BBCZ80; uses the VGLDK LCD and keyboard. */
#include <basictypes.h>
#define LCD_FONT_8x8
#define KEY_LEFT 136
#include <arch/gl6000sl/lcd.h>
#include <arch/gl6000sl/keyboard.h>
#include "sprites.h"

extern void platform_poweroff(void);

byte platform_char;
word platform_timeout;
char *platform_buffer;
static byte pending_key;
static ebasic_sprites sprites;

static void check_off(void) {
	byte pressed;
	keyboard_matrix_out(0x7f);
	pressed = (keyboard_matrix_in1() & 1) == 0;
	keyboard_matrix_out(0xff);
	if (pressed) platform_poweroff();
}

static byte read_key(void) {
	byte key;
	check_off();
	key = keyboard_inkey();
	if (key == 204) return '<';
	if (key == 206) return '>';
	if (key == KEY_LEFT) return 136;
	if (key == KEY_RIGHT) return 137;
	if (key == KEY_DOWN) return 138;
	if (key == KEY_UP) return 139;
	if (key == '\n') return '\r';
	if (key >= 128) return 0;
	return key;
}

void platform_init(void) {
	pending_key = 0;
	ebasic_sprites_init(&sprites);
	lcd_init();
	lcd_clear();
	keyboard_init();
}

static void skip_space(char **text) {
	while (**text == ' ') (*text)++;
}

static byte number(char **text, int *value) {
	word n = 0;
	byte negative = 0, digits = 0, base = 10, digit;
	skip_space(text);
	if (**text == '-') {
		negative = 1;
		(*text)++;
	}
	if (**text == '&') {
		base = 16;
		(*text)++;
	}
	while (**text) {
		char c = **text;
		if (c >= '0' && c <= '9') digit = c - '0';
		else if (c >= 'A' && c <= 'F') digit = c - 'A' + 10;
		else if (c >= 'a' && c <= 'f') digit = c - 'a' + 10;
		else break;
		if (digit >= base || n > (32768u - digit) / base) return 0;
		n = n * base + digit;
		digits++;
		(*text)++;
	}
	if (!digits || (!negative && n > 32767u)) return 0;
	if (negative && n == 32768u) *value = (-32767 - 1);
	else *value = negative ? -(int)n : (int)n;
	skip_space(text);
	return 1;
}

static byte command(char **text, const char *name) {
	char *p = *text;
	while (*name) {
		char c = *p;
		if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
		if (c != *name) break;
		p++;
		name++;
	}
	if (*name || (*p != ' ' && *p != '\r')) return 0;
	*text = p;
	return 1;
}

static byte comma_number(char **text, int *value) {
	if (**text != ',') return 0;
	(*text)++;
	return number(text, value);
}

void platform_cli(void) {
	char *p = platform_buffer;
	int n, a, b, color = 1;
	byte operation;
	skip_space(&p);
	if (*p == '*') { p++; skip_space(&p); }
	if (command(&p, "DEFSP")) operation = 1;
	else if (command(&p, "DRASP")) operation = 2;
	else if (command(&p, "MOVSP")) operation = 3;
	else { platform_char = 1; return; }
	if (!number(&p, &n) || !comma_number(&p, &a) || !comma_number(&p, &b)) {
		platform_char = 2;
		return;
	}
	if (operation == 2 && *p == ',' && !comma_number(&p, &color)) {
		platform_char = 2;
		return;
	}
	if (*p != '\r') { platform_char = 2; return; }
	if (operation == 1) platform_char = !ebasic_sprite_define(&sprites, n, a, b) * 2;
	else if (operation == 2)
		platform_char = !ebasic_sprite_draw(&sprites, (byte *)LCD_ADDR, n, a, b, color) * 2;
	else
		platform_char = !ebasic_sprite_move(&sprites, (byte *)LCD_ADDR, n, a, b) * 2;
}

void platform_putchar(void) {
	lcd_putchar(platform_char);
}

void platform_clear(void) {
	lcd_clear();
}

void platform_trap(void) {
	byte key;
	check_off();
	if (pending_key) {
		keyboard_matrix_out(0xdf);
		key = (keyboard_matrix_in1() & 0x04) == 0;
		keyboard_matrix_out(0xff);
		if (key) *((byte *)0xD800) = 1;
		return;
	}
	key = read_key();
	if (key == 27) *((byte *)0xD800) = 1;
	else pending_key = key;
}

void platform_getkey(void) {
	byte key;
	word timeout = platform_timeout;
	if (pending_key) {
		platform_char = pending_key;
		pending_key = 0;
		return;
	}
	do {
		key = read_key();
		if (key) {
			platform_char = key;
			return;
		}
		if (timeout != 0xffff && timeout) timeout--;
	} while (timeout);
	platform_char = 0;
}

void platform_readline(void) {
	word length = 0;
	byte key, in_string = 0;
	for (;;) {
		platform_timeout = 0xffff;
		platform_getkey();
		key = platform_char;
		if (key == 27) return;
		if (key == '\r') {
			platform_buffer[length] = '\r';
			lcd_putchar('\n');
			return;
		}
		if (key == KEY_BACKSPACE && length) {
			if (platform_buffer[length - 1] == '"') in_string = !in_string;
			length--;
			lcd_putchar('\b');
		} else if (key >= 32 && key <= 126 && length < 251) {
			if (key == '"') in_string = !in_string;
			if (!in_string && key >= 'a' && key <= 'z') key -= 'a' - 'A';
			platform_buffer[length++] = key;
			lcd_putchar(key);
		}
	}
}
