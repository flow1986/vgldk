#include <vgldk.h>
#include <stdiomin.h>

byte off_pressed(void) {
	byte pressed;

	/* OFF is matrix 1, row 7, column 0 (scancode 0x38). */
	keyboard_matrix_out(0x7f);
	pressed = (keyboard_matrix_in1() & 0x01) == 0;
	keyboard_matrix_out(0xff);
	return pressed;
}

void draw_menu(byte selected) {
	lcd_clear();
	lcd_text_col = 0;
	lcd_text_row = 0;
	printf("GL6000SL Power-Off Test\n\n");
	printf("Pfeile hoch/runter, Enter:\n\n");
	if (selected == 0) {
		printf("> Weiter\n  Ausschalten\n");
	} else {
		printf("  Weiter\n> Ausschalten\n");
	}
	printf("\nOFF-Taste: direkt testen\n");
	printf("\nTest: Port 12 / 01\n");
}

void main(void) {
	byte selected = 0;
	byte key;

	draw_menu(selected);
	while (1) {
		if (off_pressed()) {
			lcd_clear();
			lcd_text_col = 0;
			lcd_text_row = 0;
			printf("OFF erkannt (38)\n");
			printf("Versuche Port 12 / 01...\n");
			poweroff();
		}

		key = keyboard_inkey();
		if (key == KEY_UP && selected != 0) {
			selected = 0;
			draw_menu(selected);
		} else if (key == KEY_DOWN && selected != 1) {
			selected = 1;
			draw_menu(selected);
		} else if ((key == KEY_ENTER || key == '\n') && selected == 1) {
			lcd_clear();
			lcd_text_col = 0;
			lcd_text_row = 0;
			printf("Menue-Auswahl erkannt\n");
			printf("Versuche Port 12 / 01...\n");
			poweroff();
		}
	}
}
