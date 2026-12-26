#define LCD_FONT_6x8
#define FONT_FULL_ASCII
#define VGLDK_NO_SOUND
#define KEY_LEFT 136
#include <vgldk.h>
#include <stdiomin.h>

__sfr __at 0x10 speech_port_control;
__sfr __at 0x11 speech_port_data;

#define COMMAND_MAX 160
#define HISTORY_MAX 3
#define STREAM_MAX 2560
#define SPEECH_STATE1 0xf97a
#define SPEECH_STATE2 0xf97e
#define SPEECH_POS 0xf981
#define SPEECH_END 0xf983

#define ERR_SYNTAX 1
#define ERR_EMPTY 2
#define ERR_CHAR 3
#define ERR_LONG 4
#define ERR_BUSY 5
#define ERR_READY 6

typedef struct {
	const byte *data;
	word bits;
} unit_t;

#ifdef TTS_SELECTED
#define TTS_PIPER
#include "tts_units_selected.h"
#include "tts_sentences_selected.h"
#elif defined(TTS_PIPER)
#include "tts_units_piper.h"
#elif defined(TTS_HUMAN_VOWELS)
#include "tts_units_human.h"
#else
#include "tts_units.h"
#endif

char tts_command[COMMAND_MAX + 1];
byte tts_length, tts_cursor;
byte tts_stream[STREAM_MAX];
word tts_bytes;
byte tts_error;
static word bitpos;
static char history[HISTORY_MAX][COMMAND_MAX + 1];
static char history_draft[COMMAND_MAX + 1];
static byte history_count, history_index;

static byte off_pressed(void);

static byte lower(byte c) {
	if (c >= 'A' && c <= 'Z') return c + ('a' - 'A');
	if (c == 0x8e) return 0x84;
	if (c == 0x99) return 0x94;
	if (c == 0x9a) return 0x81;
	return c;
}

static byte append_unit(byte index) {
	const unit_t *unit = &units[index];
	word i;
	if (bitpos + unit->bits > STREAM_MAX * 8 - 4) return 0;
	for (i = 0; i < unit->bits; i++) {
		if (unit->data[i >> 3] & (1 << (i & 7)))
			tts_stream[bitpos >> 3] |= 1 << (bitpos & 7);
		bitpos++;
	}
	return 1;
}

static byte append_pause(byte frames) {
	word bits = (word)frames * 4;
	if (bitpos + bits > STREAM_MAX * 8 - 4) return 0;
	bitpos += bits;
	return 1;
}

static byte append_digit(byte digit) {
	static const byte digits[][7] = {
		{U_N, U_U, U_L, 255},
		{U_EI, U_N, U_S, 255},
		{U_TS, U_V, U_EI, 255},
		{U_D, U_R, U_EI, 255},
		{U_F, U_I, U_R, 255},
		{U_F, U_UE, U_N, U_F, 255},
		{U_Z, U_E, U_K, U_S, 255},
		{U_Z, U_I, U_B, U_SCHWA, U_N, 255},
		{U_A, U_ACH, U_T, 255},
		{U_N, U_EU, U_N, 255}
	};
	byte i = 0;
	while (digits[digit][i] != 255) {
		if (!append_unit(digits[digit][i++])) return 0;
	}
	return 1;
}

static byte char_at(word index, word end) {
	return index < end ? lower((byte)tts_command[index]) : 0;
}

#ifdef TTS_PIPER
static byte vowel(byte c) {
	return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u' ||
	       c == 0x84 || c == 0x94 || c == 0x81 || c == 'y';
}

static byte word_end(byte c) {
	return !c || c == ' ' || c == ',' || c == '.' || c == '!' ||
	       c == '?' || c == '-';
}

static byte consonant(byte c) {
	return c >= 'a' && c <= 'z' && !vowel(c);
}
#endif

byte tts_compile(void) {
	word i, end, len;
	byte c, n, n2, n3, prev = 0, unit, start = 1, spoken = 0, quoted = 0;
#ifdef TTS_PIPER
	byte short_vowel, long_vowel;
#endif
	tts_error = 0;
	tts_bytes = 0;
	for (i = 0; i < STREAM_MAX; i++) tts_stream[i] = 0;
	bitpos = 16;
	for (len = 0; len < COMMAND_MAX && tts_command[len]; len++) {}
#ifdef TTS_SELECTED
	if (len == 7 && lower(tts_command[0]) == 'p' && lower(tts_command[1]) == 'r' &&
	    lower(tts_command[2]) == 'o' && lower(tts_command[3]) == 'b' &&
	    lower(tts_command[4]) == 'e' && tts_command[5] == ' ' &&
	    (tts_command[6] == '1' || tts_command[6] == '2')) {
		const byte *sample = tts_command[6] == '1' ? sentence_hallo_welt : sentence_zehn_woerter;
		word size = tts_command[6] == '1' ? sizeof(sentence_hallo_welt) : sizeof(sentence_zehn_woerter);
		if (size > STREAM_MAX) goto too_long;
		for (i = 0; i < size; i++) {
			if ((i & 63) == 0 && off_pressed()) poweroff();
			tts_stream[i] = sample[i];
		}
		tts_bytes = size;
		return 1;
	}
#endif
	if (lower(tts_command[0]) != 's' || lower(tts_command[1]) != 'a' ||
	    lower(tts_command[2]) != 'g' || tts_command[3] != ' ') {
		tts_error = ERR_SYNTAX;
		return 0;
	}
	i = 4;
	while (i < len && tts_command[i] == ' ') i++;
	if (i < len && tts_command[i] == '"') {
		quoted = 1;
		i++;
	}
	end = len;
	while (end > i && tts_command[end - 1] == ' ') end--;
	if (quoted) {
		if (end == i || tts_command[end - 1] != '"') {
			tts_error = ERR_SYNTAX;
			return 0;
		}
		end--;
	}
	while (i < end) {
		if (off_pressed()) poweroff();
		c = char_at(i, end);
		n = char_at(i + 1, end);
		n2 = char_at(i + 2, end);
		n3 = char_at(i + 3, end);
		i++;
		if (c == ' ' || c == ',' || c == '.' || c == '!' || c == '?' || c == '-') {
			if (spoken && !start && !append_pause(c == ' ' ? 3 : 6)) goto too_long;
			start = 1;
			prev = 0;
			continue;
		}
		if (c >= '0' && c <= '9') {
			if (!append_digit(c - '0')) goto too_long;
			spoken = 1;
			start = 0;
			prev = c;
			continue;
		}
#ifdef TTS_PIPER
		short_vowel = consonant(n) && (n == n2 || (n == 'c' && n2 == 'k') ||
		                               (n == 't' && n2 == 'z'));
		long_vowel = n == 'h' || n == c;
		if (start && vowel(c) && !append_pause(1)) goto too_long;
#endif
		unit = 255;
		if (c == 't' && n == 's' && n2 == 'c' && n3 == 'h') {
			unit = U_TSH; i += 3;
		} else if (c == 's' && n == 'c' && n2 == 'h') {
			unit = U_SH; i += 2;
		} else if (c == 'c' && n == 'h') {
			unit = (prev == 'a' || prev == 'o' || prev == 'u') ? U_ACH : U_CH; i++;
		} else if ((c == 'e' || c == 'a') && n == 'i') {
			unit = U_EI; i++;
		} else if ((c == 'e' || c == 0x84) && n == 'u') {
			unit = U_EU; i++;
		} else if (c == 'a' && n == 'u') {
			unit = U_AU; i++;
		} else if (c == 'i' && n == 'e') {
			unit = U_I; i++;
#ifdef TTS_PIPER
			if (n2 == 'h') i++;
#endif
		} else if (c == 'n' && n == 'g') {
#if defined(TTS_HUMAN_VOWELS) || defined(TTS_PIPER)
			unit = U_NG; i++;
#else
			if (!append_unit(U_N)) goto too_long;
			unit = U_G; i++;
#endif
		} else if (c == 'c' && n == 'k') {
			unit = U_K; i++;
		} else if (c == 't' && n == 'z') {
			unit = U_TS; i++;
		} else if (c == 'p' && n == 'h') {
			unit = U_F; i++;
#ifdef TTS_PIPER
		} else if (c == 'p' && n == 'f') {
			unit = U_PF; i++;
		} else if (c == 'e' && n == 'r' && word_end(n2)) {
			unit = U_R_VOWEL; i++;
		} else if (c == 's' && n == 's') {
			unit = U_S; i++;
#endif
		} else if (c == 'q' && n == 'u') {
			if (!append_unit(U_K)) goto too_long;
			unit = U_V; i++;
		} else if (c == 's' && start && (n == 't' || n == 'p')) {
			unit = U_SH;
		} else {
			switch (c) {
#ifdef TTS_PIPER
			case 'a': unit = long_vowel ? U_A_LONG : U_A; break;
			case 'e': unit = word_end(n) ? U_SCHWA : (long_vowel ? U_E_LONG : U_E); break;
			case 'i': unit = short_vowel ? U_I_SHORT : U_I; break;
			case 'o': unit = short_vowel ? U_O_SHORT : U_O; break;
			case 'u': unit = short_vowel ? U_U_SHORT : U_U; break;
			case 0x84: unit = short_vowel ? U_E : U_AE; break;
			case 0x94: unit = short_vowel ? U_OE_SHORT : U_OE; break;
			case 0x81: unit = short_vowel ? U_UE_SHORT : U_UE; break;
#else
			case 'a': unit = U_A; break;
			case 'e': unit = (!n || n == ' ' || n == '.' || n == ',') ? U_SCHWA : U_E; break;
			case 'i': unit = U_I; break;
			case 'o': unit = U_O; break;
			case 'u': unit = U_U; break;
			case 0x84: unit = U_AE; break;
			case 0x94: unit = U_OE; break;
			case 0x81: unit = U_UE; break;
#endif
			case 0xe1: unit = U_S; break;
#ifdef TTS_PIPER
			case 'b': unit = word_end(n) ? U_P : U_B; break;
#else
			case 'b': unit = U_B; break;
#endif
			case 'c': unit = (n == 'e' || n == 'i' || n == 'y') ? U_TS : U_K; break;
#ifdef TTS_PIPER
			case 'd': unit = word_end(n) ? U_T : U_D; break;
#else
			case 'd': unit = U_D; break;
#endif
			case 'f': unit = U_F; break;
#ifdef TTS_PIPER
			case 'g': unit = word_end(n) ? U_K : U_G; break;
#else
			case 'g': unit = U_G; break;
#endif
			case 'h': unit = U_H; break;
			case 'j': unit = U_J; break;
			case 'k': unit = U_K; break;
			case 'l': unit = U_L; break;
			case 'm': unit = U_M; break;
			case 'n': unit = U_N; break;
			case 'p': unit = U_P; break;
			case 'q': unit = U_K; break;
			case 'r':
#ifdef TTS_PIPER
				unit = vowel(prev) && word_end(n) ? U_R_VOWEL : U_R; break;
			case 's': unit = vowel(n) ? U_Z : U_S; break;
#else
				unit = U_R; break;
			case 's': unit = start && (n == 'a' || n == 'e' || n == 'i' || n == 'o' || n == 'u') ? U_Z : U_S; break;
#endif
			case 't': unit = U_T; break;
			case 'v': unit = U_F; break;
			case 'w': unit = U_V; break;
			case 'x':
				if (!append_unit(U_K)) goto too_long;
				unit = U_S; break;
			case 'y': unit = U_UE; break;
			case 'z': unit = U_TS; break;
			default: tts_error = ERR_CHAR; return 0;
			}
#ifdef TTS_PIPER
			if (vowel(c) && (n == 'h' || n == c)) i++;
			else if (consonant(c) && n == c) i++;
#endif
		}
		if (!append_unit(unit)) goto too_long;
		spoken = 1;
		start = 0;
		prev = c;
	}
	if (!spoken) {
		tts_error = ERR_EMPTY;
		return 0;
	}
	if (!append_pause(32)) goto too_long;
	for (i = 0; i < 4; i++) {
		tts_stream[bitpos >> 3] |= 1 << (bitpos & 7);
		bitpos++;
	}
	tts_bytes = (bitpos + 7) >> 3;
	return 1;
too_long:
	tts_error = ERR_LONG;
	return 0;
}

static byte off_pressed(void) {
	byte pressed;
	keyboard_matrix_out(0x7f);
	pressed = (keyboard_matrix_in1() & 0x01) == 0;
	keyboard_matrix_out(0xff);
	return pressed;
}

static void delay(word count) {
	volatile word i;
	for (i = 0; i < count; i++) {
		__asm
			nop
			nop
			nop
			nop
		__endasm;
	}
}

static byte reset_speech_chip(void) {
	byte i;
	word timeout;
	speech_port_control = 0;
	delay(10);
	speech_port_data = 0xff;
	delay(10);
	speech_port_control = 4;
	for (i = 0; i < 9; i++) {
		for (timeout = 0; timeout < 0x100; timeout++) {
			if ((speech_port_control & 2) == 0) break;
		}
		if (timeout == 0x100) {
			speech_port_control = 0;
			return 0;
		}
		speech_port_data = 0xf0;
	}
	speech_port_control = 0;
	delay(0x0800);
	speech_port_control = 4;
	return 1;
}

static void stop_speech(void) {
	*(volatile byte *)SPEECH_STATE1 = 0;
	*(volatile word *)SPEECH_STATE2 = 0;
	speech_port_control = 0;
}

static word speech_position(void) {
	volatile byte *p = (volatile byte *)SPEECH_POS;
	byte hi, lo, again;
	do {
		hi = p[1];
		lo = p[0];
		again = p[1];
	} while (hi != again);
	return ((word)hi << 8) | lo;
}

static void speak(void) {
	word saved_state2, saved_pos, saved_end, end;
	byte key;
	if (*(volatile byte *)SPEECH_STATE1) {
		tts_error = ERR_BUSY;
		return;
	}
	saved_state2 = *(volatile word *)SPEECH_STATE2;
	saved_pos = *(volatile word *)SPEECH_POS;
	saved_end = *(volatile word *)SPEECH_END;
	end = (word)tts_stream + tts_bytes - 1;
	*(volatile word *)SPEECH_POS = (word)tts_stream;
	*(volatile word *)SPEECH_END = end;
	*(volatile byte *)SPEECH_STATE1 = 1;
	*(volatile word *)SPEECH_STATE2 = 0xffff;
	lcd_clear();
	printf("SPRICHT... ESC/ENTER stoppt\nOFF = Ausschalten");
	if (!reset_speech_chip()) {
		tts_error = ERR_READY;
	} else {
		while (1) {
			if (off_pressed()) {
				stop_speech();
				poweroff();
			}
			key = keyboard_inkey();
			if (key == KEY_ESCAPE || key == KEY_ENTER || key == '\n') break;
			if (speech_position() > end) break;
		}
	}
	stop_speech();
	*(volatile word *)SPEECH_POS = saved_pos;
	*(volatile word *)SPEECH_END = saved_end;
	*(volatile word *)SPEECH_STATE2 = saved_state2;
	*(volatile byte *)SPEECH_STATE1 = 0;
}

static void copy_command(char *destination, const char *source) {
	while ((*destination++ = *source++)) {}
}

static void load_command(const char *source) {
	copy_command(tts_command, source);
	tts_length = 0;
	while (tts_command[tts_length]) tts_length++;
	tts_cursor = tts_length;
}

static void save_history(void) {
	byte index;
	if (history_count < HISTORY_MAX) history_count++;
	for (index = history_count - 1; index > 0; index--)
		copy_command(history[index], history[index - 1]);
	copy_command(history[0], tts_command);
	history_index = 0;
}

static void browse_history(byte older) {
	if (older) {
		if (!history_count || history_index == history_count) return;
		if (!history_index) copy_command(history_draft, tts_command);
		history_index++;
		load_command(history[history_index - 1]);
	} else if (history_index) {
		history_index--;
		load_command(history_index ? history[history_index - 1] : history_draft);
	}
}

static void insert_char(byte key) {
	byte i;
	for (i = tts_length; i > tts_cursor; i--) tts_command[i] = tts_command[i - 1];
	tts_command[tts_cursor++] = key;
	tts_command[++tts_length] = 0;
}

static void complete_command(void) {
	byte missing;
	if (tts_cursor == 1 && lower(tts_command[0]) == 's') missing = 2;
	else if (tts_cursor == 2 && lower(tts_command[0]) == 's' &&
	         lower(tts_command[1]) == 'a') missing = 1;
	else return;
	if (tts_cursor < tts_length && tts_command[tts_cursor] != ' ') return;
	if ((word)tts_length + missing + (tts_cursor == tts_length) > COMMAND_MAX) {
		tts_error = ERR_LONG;
		return;
	}
	if (missing == 2) insert_char('a');
	insert_char('g');
	if (tts_cursor == tts_length) insert_char(' ');
	else tts_cursor++;
}

static void draw_command(void) {
	byte x, start = 0, col, shift;
	byte *pixel;
	if (tts_cursor >= LCD_TEXT_COLS - 1) start = tts_cursor - (LCD_TEXT_COLS - 2);
	lcd_putchar_at(0, 7, '>');
	for (x = 0; x < LCD_TEXT_COLS - 1; x++) {
		byte index = start + x;
		lcd_putchar_at(x + 1, 7, index < tts_length ? tts_command[index] : ' ');
	}
	col = 1 + tts_cursor - start;
	shift = (col * font_char_width) & 7;
	pixel = (byte *)LCD_ADDR + (word)7 * font_char_height * LCD_SCANLINE_SIZE
	        + ((col * font_char_width) >> 3);
	for (x = 0; x < font_char_height; x++, pixel += LCD_SCANLINE_SIZE) {
		*pixel ^= 0xfc >> shift;
		if (shift > 2) *(pixel + 1) ^= 0xfc << (8 - shift);
	}
}

static void show_terminal(void) {
	lcd_clear();
	printf("GL6000SL TTS EXPERIMENT\n");
#ifdef TTS_SELECTED
	printf("PIPER AUSWAHL\n");
#elif defined(TTS_PIPER)
	printf("PIPER CC0\n");
#elif defined(TTS_HUMAN_VOWELS)
	printf("MENSCH LAUTE\n");
#endif
	printf("s+SYMBOL+I=sag  ENTER=Start\n");
	printf("Links/Rechts: Cursor  Hoch/Runter\n");
	printf("ESC=Loeschen  OFF=Aus\n");
	if (tts_error == ERR_SYNTAX) printf("Syntax: sag \"Text\"\n");
	else if (tts_error == ERR_EMPTY) printf("Bitte Text eingeben.\n");
	else if (tts_error == ERR_CHAR) printf("Zeichen nicht unterstuetzt.\n");
	else if (tts_error == ERR_LONG) printf("Text/Puffer zu lang.\n");
	else if (tts_error == ERR_BUSY) printf("Speech-NMI belegt.\n");
	else if (tts_error == ERR_READY) printf("Speech-Port nicht bereit.\n");
#ifdef TTS_SELECTED
	else printf("probe 1/2 = Piper-Saetze\n");
#endif
	draw_command();
}

void main(void) {
	byte key;
	byte i;
	tts_command[0] = 0;
	tts_length = tts_cursor = 0;
	history_count = history_index = 0;
	tts_error = 0;
	show_terminal();
	while (1) {
		if (off_pressed()) poweroff();
		key = keyboard_inkey();
		if (!key) continue;
		if (key == KEY_ENTER || key == '\n') {
			lcd_clear();
			printf("BERECHNE... OFF=Aus");
			if (tts_compile()) {
				save_history();
				speak();
				if (!tts_error) {
					tts_length = tts_cursor = 0;
					tts_command[0] = 0;
				}
			}
		} else if (key == KEY_ESCAPE) {
			tts_length = tts_cursor = 0;
			tts_command[0] = 0;
			history_index = 0;
			tts_error = 0;
		} else if (key == KEY_LEFT) {
			if (tts_cursor) tts_cursor--;
		} else if (key == KEY_RIGHT) {
			if (tts_cursor < tts_length) tts_cursor++;
		} else if (key == KEY_UP || key == KEY_DOWN) {
			browse_history(key == KEY_UP);
			tts_error = 0;
		} else if (key == 9) {
			tts_error = 0;
			complete_command();
		} else if (key == KEY_BACKSPACE || key == (byte)KEY_DELETE) {
			if (key == KEY_BACKSPACE && tts_cursor) tts_cursor--;
			else if (key == KEY_BACKSPACE) continue;
			if (tts_cursor < tts_length) {
				for (i = tts_cursor; i < tts_length; i++) tts_command[i] = tts_command[i + 1];
				tts_length--;
			}
			tts_error = 0;
		} else if ((key >= 0x20 && key <= 0x7e) || key == 0x81 || key == 0x84 ||
		           key == 0x94 || key == 0xe1 || key == 0x8e || key == 0x99 || key == 0x9a) {
			if (tts_length == COMMAND_MAX) tts_error = ERR_LONG;
			else { insert_char(key); tts_error = 0; }
		}
		show_terminal();
	}
}
