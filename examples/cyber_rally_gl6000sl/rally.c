#define VGLDK_NO_SOUND
#define LCD_FONT_6x8
#include <vgldk.h>

#define ESCAPE 27
#define UP 24
#define DOWN 25
#define LEFT 27
#define RIGHT 26
#define TREASURE_CODE "4826"

/* The VGLDK character code for left coincides with ESC; use raw keys in games. */
#define G_UP 1
#define G_DOWN 2
#define G_LEFT 3
#define G_RIGHT 4
#define G_ESC 5

byte found, solved, logged_in;
static byte previous_game_key;
static char input[24];

static void text(const char *s) {
	while (*s) lcd_putchar(*s++);
}

static void number(byte n) {
	if (n >= 100) lcd_putchar('0' + n / 100);
	if (n >= 10) lcd_putchar('0' + (n / 10) % 10);
	lcd_putchar('0' + n % 10);
}

static byte pressed(byte scan) {
	byte value;
	keyboard_matrix_out((byte)~(1u << ((scan & 63) >> 3)));
	value = scan < 64 ? keyboard_matrix_in1() : keyboard_matrix_in2();
	keyboard_matrix_out(0xff);
	return !(value & (1u << (scan & 7)));
}

static void check_off(void) {
	if (pressed(0x38)) poweroff();
}

static char upper(char c) {
	if (c >= 'a' && c <= 'z') return c - 'a' + 'A';
	return c;
}

char getkey(void) {
	char c;
	do {
		check_off();
		c = keyboard_inkey();
	} while (!c);
	return upper(c);
}

static void enter(void) {
	char c;
	do { c = getkey(); } while (c != '\r' && c != '\n');
}

static void pause_screen(void) {
	text("\nENTER: WEITER");
	enter();
}

static void line_input(void) {
	byte len = 0;
	char c;
	for (;;) {
		c = getkey();
		if (c == '\r' || c == '\n') {
			input[len] = 0;
			lcd_putchar('\n');
			return;
		}
		if ((c == 8 || c == 127) && len) {
			len--;
			lcd_putchar('\b');
		} else if (len < sizeof(input) - 1 &&
		           ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))) {
			input[len++] = c;
			lcd_putchar(c);
		}
	}
}

static byte equals(const char *a, const char *b) {
	while (*a && *a == *b) { a++; b++; }
	return *a == *b;
}

static void screen(const char *title) {
	lcd_clear();
	text(title);
	lcd_putchar('\n');
}

/* Raw direction polling avoids the driver's ESC/left character collision. */
byte game_key(void) {
	byte now = 0;
	check_off();
	if (pressed(0x1f)) now = G_UP;
	else if (pressed(0x60)) now = G_DOWN;
	else if (pressed(0x58)) now = G_LEFT;
	else if (pressed(0x68)) now = G_RIGHT;
	else if (pressed(0x2a)) now = G_ESC;
	if (now == previous_game_key) return 0;
	previous_game_key = now;
	return now;
}

byte wait_direction(void) {
	byte c;
	do { c = game_key(); } while (!c);
	return c;
}

byte timer_direction(void) {
	word i;
	byte k;
	for (i = 0; i < 1800; i++) {
		k = game_key();
		if (k) return k;
	}
	return 0;
}

static void position(byte row, byte col) {
	lcd_text_row = row;
	lcd_text_col = col;
}

byte snake(void) {
	byte xs[6], ys[6], x = 1, y = 1, count = 0, len = 1, i, j, k;
	static const byte tx[] = {4, 9, 9, 2, 6};
	static const byte ty[] = {1, 1, 4, 4, 2};
	xs[0] = x; ys[0] = y;
	screen("STROM: GRID-SNAKE");
	text("5 KNOTEN * HOLEN. X MEIDEN.\n");
	text("PFEILE: SCHRITT  ESC: ABBRUCH\n");
	for (;;) {
		for (i = 0; i < 6; i++) {
			position(i + 3, 0);
			for (j = 0; j < 12; j++) {
				char ch = '.';
				byte t;
				if (j == tx[count] && i == ty[count]) ch = '*';
				for (t = 0; t < len; t++)
					if (xs[t] == j && ys[t] == i) ch = t ? 'X' : '@';
				lcd_putchar(ch);
			}
		}
		position(9, 0); text("KNOTEN: "); number(count); text("/5 ");
		k = wait_direction();
		if (k == G_ESC) return 0;
		if ((k == G_LEFT && x == 0) || (k == G_RIGHT && x == 11) ||
		    (k == G_UP && y == 0) || (k == G_DOWN && y == 5)) {
			screen("KURZSCHLUSS!"); pause_screen(); return 0;
		}
		if (k == G_LEFT) x--;
		if (k == G_RIGHT) x++;
		if (k == G_UP) y--;
		if (k == G_DOWN) y++;
		for (i = 0; i < len - (x == tx[count] && y == ty[count] && len < 6 ? 0 : 1); i++)
			if (xs[i] == x && ys[i] == y) {
				screen("KURZSCHLUSS!"); pause_screen(); return 0;
			}
		if (x == tx[count] && y == ty[count]) {
			count++;
			if (count == 5) return 1;
			if (len < 6) len++;
		}
		for (i = len - 1; i; i--) { xs[i] = xs[i - 1]; ys[i] = ys[i - 1]; }
		xs[0] = x; ys[0] = y;
	}
}

byte frogger(void) {
	byte x = 6, y = 5, tick = 0, r, c, k, bus;
	screen("VERKEHR: GEISTERBUSSE");
	text("NACH OBEN ZUR ZIELZEILE!\nPFEILE BEWEGEN  ESC ABBRUCH\n");
	for (;;) {
		for (r = 0; r < 6; r++) {
			position(r + 3, 0);
			for (c = 0; c < 14; c++) {
				bus = r > 0 && r < 5 && ((c + tick + r * 3) % 7 < 2);
				lcd_putchar(r == y && c == x ? '@' : bus ? '#' : '.');
			}
		}
		k = timer_direction();
		if (k == G_ESC) return 0;
		if (k == G_LEFT && x) x--;
		if (k == G_RIGHT && x < 13) x++;
		if (k == G_UP && y) y--;
		if (k == G_DOWN && y < 5) y++;
		tick++;
		if (!y) return 1;
		if (y < 5 && (x + tick + y * 3) % 7 < 2) {
			screen("BUS ERWISCHT!"); pause_screen(); return 0;
		}
	}
}

byte frequency(void) {
	static const char targets[] = "FUNK";
	byte pos = 0, score = 0;
	word i;
	char c;
	screen("FREQUENZ-HACK");
	text("BUCHSTABE BEI | | DRUECKEN\nESC BRICHT AB\n");
	while (score < 4) {
		position(4, 0);
		text("ZIEL: "); lcd_putchar(targets[score]); text("      ");
		position(6, 0);
		for (i = 0; i < 15; i++)
			lcd_putchar(i == pos ? targets[score] : (i == 6 || i == 8) ? '|' : '.');
		for (i = 0; i < 2500; i++) {
			check_off();
			c = upper(keyboard_inkey());
			if (c == ESCAPE) return 0;
			if (c) {
				if (c == targets[score] && pos == 7) { score++; pos = 0; break; }
				screen("SIGNAL VERFEHLT!"); pause_screen(); return 0;
			}
		}
		if (i == 2500) pos = (pos + 1) % 15;
	}
	return 1;
}

byte pump(void) {
	int level = 5;
	byte tick, k, good = 0;
	screen("KUEHLUNG: PUMPENDRUCK");
	text("HOCH/RUNTER: WERT 4 BIS 6\n10 RUNDEN HALTEN  ESC ABBRUCH\n");
	for (tick = 0; tick < 10; tick++) {
		position(4, 0); text("DRUCK: "); number((byte)level);
		text("  RUNDE: "); number(tick + 1); text("  ");
		k = timer_direction();
		if (k == G_ESC) return 0;
		if (k == G_UP) level++;
		if (k == G_DOWN) level--;
		if (level >= 4 && level <= 6) good++;
		level += tick % 2 ? -1 : 1;
		if (level < 0) level = 0;
		if (level > 9) level = 9;
	}
	if (good >= 8) return 1;
	screen("DRUCK ZU OFT AUSSERHALB!"); pause_screen(); return 0;
}

byte simon(void) {
	static const byte seq[] = {G_UP, G_LEFT, G_DOWN, G_RIGHT, G_UP};
	static const char * const names[] = {"", "HOCH", "RUNTER", "LINKS", "RECHTS"};
	byte n, i, k;
	for (n = 1; n <= 5; n++) {
		screen("ARCHIV: FOLGE MERKEN");
		text("FOLGE: ");
		for (i = 0; i < n; i++) { text(names[seq[i]]); lcd_putchar(' '); }
		pause_screen();
		screen("FOLGE MIT PFEILEN EINGEBEN");
		text("ESC BRICHT AB\n");
		for (i = 0; i < n; i++) {
			k = wait_direction();
			if (k == G_ESC) return 0;
			if (k != seq[i]) { screen("FOLGE FALSCH!"); pause_screen(); return 0; }
			lcd_putchar('*');
		}
	}
	return 1;
}

byte laser(void) {
	byte x = 0, phase = 0, k, i;
	screen("DATENBANK: LASER-MAZE");
	text("RECHTS: GEHEN HOCH: WARTEN\nNUR BEI . UEBER #. ESC ABBRUCH\n");
	for (;;) {
		position(4, 0);
		for (i = 0; i < 15; i++)
			lcd_putchar(i == x ? '@' : (i == 4 || i == 8 || i == 12) && phase % 2 ? '#' : '.');
		position(6, 0); text(phase % 2 ? "LASER AN " : "LASER AUS");
		k = wait_direction();
		if (k == G_ESC) return 0;
		if (k == G_RIGHT) {
			if ((x + 1 == 4 || x + 1 == 8 || x + 1 == 12) && phase % 2) {
				screen("LASER GETROFFEN!"); pause_screen(); return 0;
			}
			if (++x == 14) return 1;
		}
		phase++;
	}
}

byte radar(void) {
	byte x = 0, y = 0, k, distance;
	screen("WALDRAND: RADAR");
	text("SIGNAL SUCHEN  PFEILE / ESC\n");
	for (;;) {
		position(3, 0); text("X:"); number(x); text(" Y:"); number(y);
		distance = (x > 6 ? x - 6 : 6 - x) + (y > 2 ? y - 2 : 2 - y);
		text("  "); text(distance <= 1 ? "HEISS" : distance <= 3 ? "WARM " : "KALT ");
		if (!distance) return 1;
		k = wait_direction();
		if (k == G_ESC) return 0;
		if (k == G_LEFT && x) x--;
		if (k == G_RIGHT && x < 7) x++;
		if (k == G_UP && y) y--;
		if (k == G_DOWN && y < 3) y++;
	}
}

byte finale(void) {
	byte round, k;
	static const char * const codes[] = {"BLOCK", "SCHUTZ", "SIEG"};
	static const char * const attacks[] = {"LINKS", "RECHTS", "OBEN"};
	static const byte dodge[] = {G_RIGHT, G_LEFT, G_DOWN};
	for (round = 0; round < 3; round++) {
		screen("FIREWALL-DUELL");
		text("ANGRIFF VON "); text(attacks[round]);
		text("!\nWEICHE IN DIE GEGENRICHTUNG AUS.\nESC BRICHT AB.");
		do { k = wait_direction(); } while (!k);
		if (k == G_ESC) return 0;
		if (k != dodge[round]) {
			screen("ANGRIFF GETROFFEN!"); pause_screen(); return 0;
		}
		screen("GEGENANGRIFF");
		text("TIPPE: "); text(codes[round]); text("\n> ");
		line_input();
		if (!equals(input, codes[round])) {
			screen("ABWEHR FEHLGESCHLAGEN!"); pause_screen(); return 0;
		}
	}
	screen("ZERO-BYTE GESTOPPT!");
	text("ALLE SYSTEME SIND GESICHERT.\nTRESOR-CODE: ");
	text(TREASURE_CODE);
	lcd_putchar('\n');
	pause_screen();
	return 1;
}

static const char * const names[] = {
	"STROMKASTEN", "BUSHALTE", "FUNKTURM", "KUEHLUNG",
	"ARCHIV", "DATENBANK", "WALDRAND"
};
static const char * const hints[] = {
	"WEITER ZUR BUSHALTESTELLE.",
	"WEITER ZUM SPIELPLATZ.",
	"WEITER ZUR KUEHLSTATION.",
	"ZURUECK ZUR ZENTRALE: MASTER.",
	"ZURUECK ZUR ZENTRALE: MASTER.",
	"ZURUECK ZUR ZENTRALE: MASTER.",
	"ZURUECK ZUR ZENTRALE: MASTER."
};

void status(void) {
	byte i, mask;
	screen("MISSIONSSTATUS");
	for (i = 0; i < 7; i++) {
		mask = 1u << i;
		if (solved & mask) { text("[OK] "); text(names[i]); }
		else if (found & mask) { text("[..] "); text(names[i]); text(" OFFEN"); }
		else { text("[??] SEKTOR "); number(i + 1); }
		lcd_putchar('\n');
	}
	pause_screen();
}

static void hexbyte(byte n) {
	const char *digits = "0123456789ABCDEF";
	lcd_putchar(digits[n >> 4]);
	lcd_putchar(digits[n & 15]);
}

static byte unhex(char c) {
	if (c >= '0' && c <= '9') return c - '0';
	if (c >= 'A' && c <= 'F') return c - 'A' + 10;
	return 255;
}

void save(void) {
	byte a = found | (logged_in ? 0x80 : 0), b = solved;
	screen("SAVE: CODE NOTIEREN");
	text("WIEDERHERSTELLUNGSCODE:\n");
	hexbyte(a); hexbyte(b); hexbyte(a ^ b ^ 0xa7);
	text("\nNACH NEUSTART: RESTORE");
	pause_screen();
}

void restore(void) {
	byte a, b, c, i, digits[6];
	screen("RESTORE");
	text("6-STELLIGEN SAVE-CODE EINGEBEN:\n> ");
	line_input();
	for (i = 0; i < 6; i++) {
		if (!input[i] || (digits[i] = unhex(input[i])) == 255) {
			text("CODE UNGUELTIG."); pause_screen(); return;
		}
	}
	if (input[6]) { text("CODE UNGUELTIG."); pause_screen(); return; }
	a = (digits[0] << 4) | digits[1];
	b = (digits[2] << 4) | digits[3];
	c = (digits[4] << 4) | digits[5];
	if ((byte)(a ^ b ^ 0xa7) != c || (b & 0x80) || (b & ~(a & 0x7f)) ||
	    (!(a & 0x80) && (a & 0x7f))) {
		text("CODE UNGUELTIG."); pause_screen(); return;
	}
	found = a & 0x7f;
	solved = b;
	logged_in = !!(a & 0x80);
	text("SPIELSTAND WIEDERHERGESTELLT.");
	pause_screen();
}

static void login(void) {
	while (!logged_in) {
		screen("FDU-6000: LOGIN");
		text("ERGAENZE DIE FOLGE: A1 B2 C?\n> ");
		line_input();
		if (equals(input, "3") || equals(input, "C3")) {
			logged_in = 1;
			text("ZUGANG FREI! ERSTER HINWEIS:\nZUM STROMKASTEN.");
			pause_screen();
		} else if (equals(input, "RESTORE")) restore();
		else { text("NOCH NICHT. VERSUCHE ES ERNEUT."); pause_screen(); }
	}
}

void mission(byte i) {
	byte ok = 0;
	found |= 1u << i;
	if (solved & (1u << i)) {
		screen("SEKTOR BEREITS GESICHERT");
		text(hints[i]); pause_screen(); return;
	}
	switch (i) {
		case 0: ok = snake(); break;
		case 1: ok = frogger(); break;
		case 2: ok = frequency(); break;
		case 3: ok = pump(); break;
		case 4: ok = simon(); break;
		case 5: ok = laser(); break;
		case 6: ok = radar(); break;
	}
	if (ok) {
		solved |= 1u << i;
		screen("SEKTOR GESICHERT!");
		text(hints[i]);
		text("\nSAVE ERSTELLT DEN SPIELSTAND.");
	} else {
		screen("MISSION NICHT ABGESCHLOSSEN");
		text("BEFEHL ERNEUT EINGEBEN.");
	}
	pause_screen();
}

void main(void) {
	byte i;
	found = solved = logged_in = 0;
	previous_game_key = 0;
	screen("ALARMSTUFE ROT!");
	text("ZERO-BYTE LEGT DAS DORF LAHM.\n");
	text("SICHERT DIE SYSTEMKNOTEN UND\n");
	text("STOPPT DEN ANGRIFF. OFFLINE!");
	pause_screen();
	login();
	for (;;) {
		screen("FDU-6000 SYSTEM GUARD v6");
		text("OFFLINE | HELP FUER HILFE\nFDU-6000:/> ");
		line_input();
		if (equals(input, "HELP")) {
			screen("SYSTEMBEFEHLE");
			text("HELP  CLEAR  SAVE  LOAD\nRESTORE  MASTER\nMISSIONSWORT VOR ORT FINDEN.");
			pause_screen();
		} else if (equals(input, "CLEAR")) {
			continue;
		} else if (equals(input, "SAVE")) {
			save();
		} else if (equals(input, "RESTORE")) {
			restore();
			if (!logged_in) login();
		} else if (equals(input, "LOAD")) {
			status();
		} else if (equals(input, "MASTER")) {
			if ((solved & 7) == 7 && (solved & 0x78)) finale();
			else {
				screen("MASTER GESPERRT");
				text("VIER SEKTOREN NOCH NICHT GESICHERT.");
				pause_screen();
			}
		} else {
			for (i = 0; i < 7; i++) if (equals(input, names[i])) break;
			if (i < 7) mission(i);
			else { text("UNBEKANNTER BEFEHL."); pause_screen(); }
		}
	}
}
