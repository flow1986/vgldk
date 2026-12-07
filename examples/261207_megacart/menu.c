#define VGLDK_NO_SOUND
#define LCD_FONT_4x7
#include <vgldk.h>

extern void mega_basic(void);
extern void mega_diagnostic(void);

static void text(const char *s) {
	while (*s) lcd_putchar(*s++);
}

void main(void) {
	byte key;
	lcd_clear();
	text("MEGACART 6000SL - ENTWICKLUNG\n\n");
	text("1  eBASIC\n");
	text("2  RAM / ROM DIAGNOSE\n\n");
	text("BASIC: QUIT ZUM MENUE\n");
	text("DIAGNOSE: M ZUM MENUE\n\n");
	text("ACHTUNG: DATEN SICHERN!\n");
	text("BANKING TEILWEISE GETESTET\n");
	text("OFF: AUSSCHALTEN");
	for (;;) {
		keyboard_matrix_out(0x7f);
		key = (keyboard_matrix_in1() & 1) == 0;
		keyboard_matrix_out(0xff);
		if (key) poweroff();
		key = keyboard_inkey();
		if (key == '1') mega_basic();
		if (key == '2') mega_diagnostic();
	}
}
