/* GL6000SL console adapter for BBCZ80; uses the VGLDK LCD and keyboard. */
#include <basictypes.h>
#define LCD_FONT_6x8
#define FONT_FULL_ASCII
#define KEY_LEFT 136
static byte confirm_release(byte scancode);
#define KEYBOARD_CONFIRM_RELEASE(scancode) confirm_release(scancode)
#include <arch/gl6000sl/lcd.h>
#include <arch/gl6000sl/keyboard.h>
#include "sprites.h"
#include "out/build_info.h"

extern void platform_poweroff(void);
void platform_getkey(void);

byte platform_char;
word platform_timeout;
char *platform_buffer;
int graphics_x, graphics_y;
byte graphics_op;
static byte pending_key;
static byte paging;
static byte repeat_key;
static word repeat_delay;
static const char *demo_next;
static ebasic_sprites sprites;
static ebasic_sprite_frame sprite_frame;
static int graphics_last_x, graphics_last_y;

static void debounce_delay(void) __naked {
	__asm
	ld c, #4
1$:	ld b, #0
2$:	djnz 2$
	dec c
	jr nz, 1$
	ret
	__endasm;
}

static byte confirm_release(byte scancode) {
	byte row = (scancode & 63) >> 3;
	byte mask = 1u << (scancode & 7);
	byte i, value;
	for (i = 0; i < 3; i++) {
		debounce_delay();
		keyboard_matrix_out((byte)~(1u << row));
		value = scancode < 64 ? keyboard_matrix_in1() : keyboard_matrix_in2();
		keyboard_matrix_out(0xff);
		if (!(value & mask)) return 0;
	}
	return 1;
}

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
	if (key == (byte)KEY_UE || key == (byte)KEY_AE || key == (byte)KEY_OE ||
	    key == (byte)KEY_UE_UPPER || key == (byte)KEY_AE_UPPER ||
	    key == (byte)KEY_OE_UPPER || key == (byte)KEY_SS) return key;
	if (key >= 128) return 0;
	return key;
}

void platform_init(void) {
	const char *message = EBASIC_BUILD;
	pending_key = 0;
	paging = 0;
	demo_next = demo_program;
	*((byte *)0xD801) = 1;
	graphics_last_x = graphics_last_y = 0;
	ebasic_sprites_init(&sprites);
	ebasic_sprite_frame_init(&sprite_frame);
	lcd_init();
	lcd_clear();
	keyboard_init();
	while (*message) lcd_putchar(*message++);
	lcd_putchar('\n');
}

static void graphics_pixel(int x, int y, byte operation) {
	byte *pixel = (byte *)LCD_ADDR + (word)y * LCD_SCANLINE_SIZE + (x >> 3);
	byte mask = 0x80u >> (x & 7);
	if (operation == 3) *pixel ^= mask;
	else if (operation == 4) *pixel &= (byte)~mask;
	else *pixel |= mask;
}

void platform_graphics(void) {
	int x, y, dx, dy, sx, sy, err, twice;
	platform_char = 0;
	if (graphics_op == 5) {
		lcd_clear();
		graphics_last_x = graphics_last_y = 0;
		return;
	}
	if (graphics_x < 0 || graphics_x >= LCD_W || graphics_y < 0 || graphics_y >= LCD_H) {
		platform_char = 1;
		return;
	}
	x = graphics_last_x;
	y = graphics_last_y;
	if (graphics_op == 1) {
		dx = graphics_x >= x ? graphics_x - x : x - graphics_x;
		dy = graphics_y >= y ? y - graphics_y : graphics_y - y;
		sx = x < graphics_x ? 1 : -1;
		sy = y < graphics_y ? 1 : -1;
		err = dx + dy;
		for (;;) {
			graphics_pixel(x, y, 2);
			if (x == graphics_x && y == graphics_y) break;
			twice = err * 2;
			if (twice >= dy) { err += dy; x += sx; }
			if (twice <= dx) { err += dx; y += sy; }
		}
	} else if (graphics_op >= 2 && graphics_op <= 4) {
		graphics_pixel(graphics_x, graphics_y, graphics_op);
	}
	graphics_last_x = graphics_x;
	graphics_last_y = graphics_y;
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
	else if (command(&p, "SPRFRAME")) operation = 4;
	else { platform_char = 1; return; }
	if (operation == 4) {
		if (!number(&p, &a) || !comma_number(&p, &b) || *p != '\r' ||
		    b < 1 || b > EBASIC_SPRITE_COUNT || a < 0 || a > 0x0d00 - 2 * b) {
			platform_char = 2;
			return;
		}
		platform_char = !ebasic_sprite_frame_update(&sprites, &sprite_frame,
			(byte *)LCD_ADDR, (const byte *)(0xc300u + a), (byte)b) * 2;
		return;
	}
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

void platform_prompt(void) {
	paging = 0;
}

void platform_putchar(void) {
	byte c = platform_char;
	byte x;
	const char *message = "-- TASTE WEITER / ESC --";
	if (paging == 2) return;
	if (paging && c != '\r' &&
	    (lcd_text_row >= LCD_TEXT_ROWS - 1 ||
	     (c != '\n' && lcd_text_row == LCD_TEXT_ROWS - 2 && lcd_text_col >= LCD_TEXT_COLS))) {
		for (x = 0; message[x]; x++) lcd_putchar_at(x, LCD_TEXT_ROWS - 1, message[x]);
		platform_timeout = 0xffff;
		platform_getkey();
		if (platform_char == 27) {
			paging = 2;
			*((byte *)0xD800) = 1;
			return;
		}
		lcd_clear();
	}
	lcd_putchar(c);
}

void platform_clear(void) {
	lcd_clear();
	ebasic_sprite_frame_init(&sprite_frame);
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

void platform_editor_getkey(void) {
	byte key, held;
	for (;;) {
		if (pending_key) {
			key = pending_key;
			pending_key = 0;
		} else key = read_key();
		if (key) {
			repeat_key = (key == KEY_BACKSPACE || key == 127) ? key : 0;
			repeat_delay = 150;
			platform_char = key;
			return;
		}
		held = repeat_key == KEY_BACKSPACE
			? keyboard_find(keyboard_pressed, 0x22, keyboard_num_pressed)
			: repeat_key == 127 && (keyboard_modifiers & KEYBOARD_MODIFIER_SHIFT) &&
			  keyboard_find(keyboard_pressed, 0x14, keyboard_num_pressed);
		if (!held) repeat_key = 0;
		else if (--repeat_delay == 0) {
			repeat_delay = 25;
			platform_char = repeat_key;
			return;
		}
	}
}

void platform_keystate(void) {
	byte row, mask, value;
	if (platform_char == 32) { row = 0; mask = 1; }
	else if (platform_char == 136) { row = 3; mask = 1; }
	else if (platform_char == 137) { row = 5; mask = 1; }
	else if (platform_char == 138) { row = 4; mask = 1; }
	else { row = 3; mask = 0x80; }
	if (pending_key == platform_char) pending_key = 0;
	keyboard_matrix_out((byte)~(1u << row));
	value = platform_char == 139 ? keyboard_matrix_in1() : keyboard_matrix_in2();
	keyboard_matrix_out(0xff);
	platform_char = (value & mask) == 0;
}

static void editor_draw(word length, word cursor, byte col, byte row, byte invert) {
	word start = 0, index;
	byte x, pixel_x, shift, width = LCD_TEXT_COLS - col;
	byte *pixel;
	if (cursor >= width) start = cursor - width + 1;
	for (x = 0; x < width; x++) {
		index = start + x;
		lcd_putchar_at(col + x, row, index < length ? platform_buffer[index] : ' ');
	}
	if (invert) {
		pixel_x = (col + cursor - start) * font_char_width;
		shift = pixel_x & 7;
		pixel = (byte *)LCD_ADDR + (word)row * font_char_height * LCD_SCANLINE_SIZE
			+ (pixel_x >> 3);
		for (x = 0; x < font_char_height; x++, pixel += LCD_SCANLINE_SIZE) {
			*pixel ^= 0xfc >> shift;
			if (shift > 2) *(pixel + 1) ^= 0xfc << (8 - shift);
		}
	}
	lcd_text_col = col + cursor - start;
	lcd_text_row = row;
}

void platform_readline(void) {
	word length = 0, cursor = 0, i;
	byte key, in_string, col, row;
	if (*((byte *)0xD801)) {
		while (*demo_next && *demo_next != '\r')
			platform_buffer[length++] = *demo_next++;
		platform_buffer[length] = '\r';
		if (*demo_next) demo_next++;
		if (!*demo_next) *((byte *)0xD801) = 0;
		platform_char = '\r';
		return;
	}
	if (lcd_text_col >= LCD_TEXT_COLS) lcd_putchar('\n');
	col = lcd_text_col;
	row = lcd_text_row;
	repeat_key = 0;
	for (;;) {
		editor_draw(length, cursor, col, row, 1);
		platform_editor_getkey();
		key = platform_char;
		editor_draw(length, cursor, col, row, 0);
		if (key == 27) return;
		if (key == '\r') {
			platform_buffer[length] = '\r';
			editor_draw(length, length, col, row, 0);
			lcd_putchar('\n');
			if (length == 7 && platform_buffer[0] == 'L' &&
			    platform_buffer[1] == 'I' && platform_buffer[2] == 'S' &&
			    platform_buffer[3] == 'T' && platform_buffer[4] == ' ' &&
			    platform_buffer[5] == '/' && platform_buffer[6] == 'P') {
				platform_buffer[4] = '\r';
				paging = 1;
				lcd_clear();
			}
			return;
		}
		if (key == 136 && cursor) cursor--;
		else if (key == 137 && cursor < length) cursor++;
		else if (key == KEY_BACKSPACE && cursor) {
			for (i = cursor - 1; i + 1 < length; i++)
				platform_buffer[i] = platform_buffer[i + 1];
			cursor--;
			length--;
		} else if (key == 127 && cursor < length) {
			for (i = cursor; i + 1 < length; i++)
				platform_buffer[i] = platform_buffer[i + 1];
			length--;
		} else if (((key >= 32 && key <= 126) ||
		            key == (byte)KEY_UE || key == (byte)KEY_AE || key == (byte)KEY_OE ||
		            key == (byte)KEY_UE_UPPER || key == (byte)KEY_AE_UPPER ||
		            key == (byte)KEY_OE_UPPER || key == (byte)KEY_SS) && length < 251) {
			in_string = 0;
			for (i = 0; i < cursor; i++)
				if (platform_buffer[i] == '"') in_string = !in_string;
			if (!in_string && key >= 'a' && key <= 'z') key -= 'a' - 'A';
			for (i = length; i > cursor; i--)
				platform_buffer[i] = platform_buffer[i - 1];
			platform_buffer[cursor++] = key;
			length++;
		}
	}
}
