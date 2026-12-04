#ifndef ROM_DUMPER_COMPAT_H
#define ROM_DUMPER_COMPAT_H

/* A small 4x20 text surface, not an HD44780 or Genio firmware emulator. */
#define COMPAT_ROWS 4
#define COMPAT_COLS 20

static void compat_line(byte row, const char *text) {
	byte col;
	for (col = 0; col < COMPAT_COLS; col++) {
		byte c = ' ';
		if (*text) c = (byte)*text++;
		lcd_draw_glypth_at(col * font_char_width, row * font_char_height, c);
	}
}

static byte compat_off_pressed(void) {
	byte pressed;
	keyboard_matrix_out(0x7f);
	pressed = !(keyboard_matrix_in1() & 1);
	keyboard_matrix_out(0xff);
	return pressed;
}

#endif
