#define LCD_FONT_4x6
#define VGLDK_NO_SOUND
#include <vgldk.h>
#include <stdiomin.h>

extern const byte probe_start[], probe_end[];

#define PROBE_RAM ((byte *)0xda80)
#define RESULT_RAM ((const byte *)0xd900)
#define PROBE_MAX 64

typedef void (*probe_fn)(byte);

static byte results[4][16];
static byte ids[4];
static byte tested;

static void hexbyte(byte n) {
	const char *digits = "0123456789ABCDEF";
	lcd_putchar(digits[n >> 4]);
	lcd_putchar(digits[n & 15]);
}

static byte identify(const byte *data) {
	byte bank, i;
	for (bank = 0; bank < 4; bank++) {
		for (i = 0; i < 16; i++) {
			byte expected;
			if (i == 0 || i == 8) expected = '6';
			else if (i == 1 || i == 9) expected = '4';
			else if (i == 2 || i == 10) expected = 'K';
			else if (i == 3 || i == 11) expected = '0' + bank;
			else if (i == 4) expected = 'A';
			else if (i == 12) expected = 'B';
			else if (i == 5 || i == 13) expected = 0xa5;
			else if (i == 6 || i == 14) expected = 0x5a;
			else expected = 0xc3;
			if (data[i] != expected) break;
		}
		if (i == 16) return bank;
	}
	return 255;
}

static void sample(byte bank) {
	byte i;
	((probe_fn)PROBE_RAM)(0x20 + bank);
	for (i = 0; i < 16; i++) results[bank][i] = RESULT_RAM[i];
	ids[bank] = identify(results[bank]);
}

static void show(void) {
	byte bank, i;
	lcd_clear();
	printf("27C512 BANKTEST - 64 KIB\n");
	printf("PORT 52  BANK / ROHDATEN\n");
	for (bank = 0; bank < tested; bank++) {
		hexbyte(0x20 + bank);
		printf(" -> ");
		if (ids[bank] == 255) lcd_putchar('?');
		else lcd_putchar('0' + ids[bank]);
		if (ids[bank] == bank) printf(" OK ");
		else printf(" -- ");
		for (i = 0; i < 16; i++) hexbyte(results[bank][i]);
		lcd_putchar('\n');
	}
	lcd_putchar('\n');
	if (ids[0] != 0 || ids[1] != 1) {
		printf("BASISTEST FEHLER. 22/23 NICHT GETESTET.\n");
	} else if (tested == 2) {
		printf("ENTER: BANK 22 UND 23 TESTEN\n");
	} else if (ids[2] == 2 && ids[3] == 3) {
		printf("4 BANKEN ERKANNT (STICHPROBE)\n");
		printf("ENTER: BANK 22/23 WIEDERHOLEN\n");
	} else if (ids[2] == 0 && ids[3] == 1) {
		printf("32K SPIEGELUNG: KEIN 64K NACHWEIS\n");
		printf("ENTER: BANK 22/23 WIEDERHOLEN\n");
	} else {
		printf("KEIN 64K NACHWEIS - ROHDATEN MELDEN\n");
		printf("ENTER: BANK 22/23 WIEDERHOLEN\n");
	}
	printf("OFF: AUSSCHALTEN\n");
}

void main(void) {
	unsigned int length = probe_end - probe_start;
	byte i, key, off;
	lcd_clear();
	printf("27C512 BANKTEST - BASIS LAEUFT\n");
	if (!length || length > PROBE_MAX) {
		printf("FEHLER: RAM-ROUTINE ZU GROSS\n");
		for (;;) {
			keyboard_matrix_out(0x7f);
			off = !(keyboard_matrix_in1() & 1);
			keyboard_matrix_out(0xff);
			if (off) poweroff();
		}
	}
	for (i = 0; i < length; i++) PROBE_RAM[i] = probe_start[i];
	sample(0);
	sample(1);
	tested = 2;
	show();
	for (;;) {
		keyboard_matrix_out(0x7f);
		off = !(keyboard_matrix_in1() & 1);
		keyboard_matrix_out(0xff);
		if (off) poweroff();
		key = keyboard_inkey();
		if ((key == KEY_ENTER || key == '\n') && ids[0] == 0 && ids[1] == 1) {
			sample(2);
			sample(3);
			tested = 4;
			show();
		}
	}
}
