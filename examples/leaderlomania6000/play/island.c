/* Reads the text of the internal word processor (bank 3). */
#ifdef __SDCC
#pragma bank 3
#endif
#include "ui.h"
#ifdef __EMSCRIPTEN__
u8 web_save_document(void);
#endif

/* The word processor keeps its text in RAM bank 3: "WANG" at C000, then
 * pointers to the first byte and behind the last byte at C004 and C006. */
#define DOC_START 0xc008
#define DOC_LIMIT 0xe000
#define LINE_MAX 20
#define IDLE 0xff

u8 island_broken, island_land;

static u16 doc_pos, doc_end;
static char line[LINE_MAX + 1];
static u8 line_length;

static u16 doc_word(u16 address) {
	return doc_byte(address) | (u16)doc_byte(address + 1) << 8;
}

u16 doc_open(void) __banked {
	u16 start = doc_word(0xc004), end = doc_word(0xc006);
	doc_pos = doc_end = 0;
	if (doc_word(0xc000) != ('W' | 'A' << 8) || doc_word(0xc002) != ('N' | 'G' << 8) ||
	    start < DOC_START || end < start || end > DOC_LIMIT)
		return NO_DOCUMENT;
	doc_pos = start;
	doc_end = end;
	return end - start;
}

/* Next line in capitals and without blanks; 0 at the end of the text. */
static u8 doc_line(void) {
	u8 length = 0, c;
	if (doc_pos >= doc_end) return 0;
	while (doc_pos < doc_end) {
		c = doc_byte(doc_pos++);
		if (c == '\r' || c == '\n') break;
		if (c == ' ' || c == '\t') continue;
		if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
		if (length < LINE_MAX) line[length++] = c;
	}
	line[length] = 0;
	line_length = length;
	return 1;
}

static u8 starts_with(const char *word) {
	u8 i;
	for (i = 0; word[i]; i++)
		if (line[i] != word[i]) return 0;
	return 1;
}

/* The campaign save has a fixed length, so it can be replaced where it is
 * without moving the islands. 0 marks the digits. */
static const char save_block[] = "KAMPAGNE\rEPOCHE 0\rINSELN 000\rLEUTE 000\rENDE\r";
#define SAVE_LENGTH (sizeof(save_block) - 1)
#define AT_EPOCH 16
#define AT_ISLANDS 25           /* one 0 or 1 per island */
#define AT_PEOPLE 35
#define SAVE_DIGITS 7
static const u8 digit_at[SAVE_DIGITS] = {AT_EPOCH, AT_ISLANDS, AT_ISLANDS + 1,
	AT_ISLANDS + 2, AT_PEOPLE, AT_PEOPLE + 1, AT_PEOPLE + 2};
/* writing up to here was tried on the device; the editor uses DCA0 */
#define SAVE_END 0xdc08

static u16 save_at;             /* first byte of the save in the document */

u8 difficulty_read(void) __banked {
	u16 start;
	doc_open();
	while (doc_pos < doc_end) {
		start = doc_pos;
		if (!doc_line()) break;
		if (line_length == 14 && starts_with("SCHWIERIGKEIT") &&
		    line[13] >= '0' && line[13] <= '2')
			return line[13] - '0';
		if (doc_pos <= start) break;
	}
	return NOBODY;
}

u8 difficulty_write(u8 level) __banked {
	static const char setting[] = "SCHWIERIGKEIT 0\r";
	u16 start, at, end;
	u8 i, c;
	if (level > 2) return PREF_FAILED;
	if (doc_open() == NO_DOCUMENT) return PREF_NO_DOCUMENT;
	while (doc_pos < doc_end) {
		start = doc_pos;
		if (!doc_line()) break;
		if (line_length == 14 && starts_with("SCHWIERIGKEIT") &&
		    line[13] >= '0' && line[13] <= '2') {
			at = start + 14;
			doc_poke(at, '0' + level);
			if (doc_byte(at) != '0' + level) return PREF_FAILED;
#ifdef __EMSCRIPTEN__
			if (!web_save_document()) return PREF_FAILED;
#endif
			return SAVE_OK;
		}
		if (doc_pos <= start) break;
	}
	end = doc_end;
	at = end;
	if (at != doc_word(0xc004) && doc_byte(at - 1) != '\r') at++;
	if (at + sizeof(setting) - 1 > SAVE_END) return PREF_FULL;
	if (at != end) {
		doc_poke(end, '\r');
		if (doc_byte(end) != '\r') return PREF_FAILED;
	}
	for (i = 0; i < sizeof(setting) - 1; i++) {
		c = setting[i];
		if (i == 14) c = '0' + level;
		doc_poke(at + i, c);
		if (doc_byte(at + i) != c) return PREF_FAILED;
	}
	end = at + sizeof(setting) - 1;
	doc_poke(0xc006, end & 0xff);
	doc_poke(0xc007, end >> 8);
	if (doc_word(0xc006) != end) return PREF_FAILED;
#ifdef __EMSCRIPTEN__
	if (!web_save_document()) return PREF_FAILED;
#endif
	return SAVE_OK;
}

u8 save_read(campaign_t *out) __banked {
	u16 i, pool = 0;
	u8 c, k = 0, done = 0, epoch = 0, open = 3;
	save_at = 0;
	doc_open();
	for (;;) {
		i = doc_pos;
		if (!doc_line()) return SAVE_NONE;
		if (starts_with("KAMPAGNE")) break;
	}
	save_at = i;
	if (save_at + SAVE_LENGTH > doc_end) return SAVE_BROKEN;
	for (i = 0; i < SAVE_LENGTH; i++) {
		c = doc_byte(save_at + i);
		if (k < SAVE_DIGITS && i == digit_at[k]) {
			c -= '0';
			if (c > 9) return SAVE_BROKEN;
			if (!k) epoch = c;
			else if (k < 4) {
				if (c > 1) return SAVE_BROKEN;
				if (c) {
					done |= 1 << (k - 1);
					open--;
				}
			} else pool = pool * 10 + c;
			k++;
		} else if (c != save_block[i]) return SAVE_BROKEN;
	}
	/* every open island needs its ten people */
	if (!epoch || !open || (epoch < 9 && pool < (u8)(open * 10))) return SAVE_BROKEN;
	out->epoch = epoch;
	out->done = done;
	out->pool = pool;
	return SAVE_FOUND;
}

u8 save_write(const campaign_t *camp) __banked {
	u16 i, at, end;
	u8 c, k = 0, digit[SAVE_DIGITS];
	campaign_t old;
	if (doc_open() == NO_DOCUMENT) {
		static const u8 header[8] = {'W', 'A', 'N', 'G', 8, 0xc0, 8, 0xc0};
		for (i = 4; i < 8; i++) {
			doc_poke(0xc000 + i, header[i]);
			if (doc_byte(0xc000 + i) != header[i]) return SAVE_FAILED;
		}
		for (i = 0; i < 4; i++) {
			doc_poke(0xc000 + i, header[i]);
			if (doc_byte(0xc000 + i) != header[i]) return SAVE_FAILED;
		}
		if (doc_open() == NO_DOCUMENT) return SAVE_FAILED;
	}
	c = save_read(&old);
	if (c == SAVE_BROKEN) return SAVE_DAMAGED;
	end = doc_end;
	if (c == SAVE_FOUND) at = save_at;
	else {
		at = end;
		/* the block starts on a line of its own */
		if (at != doc_word(0xc004) && doc_byte(at - 1) != '\r') at++;
	}
	if (at + SAVE_LENGTH > SAVE_END) return SAVE_FULL;
	digit[0] = camp->epoch;
	digit[1] = camp->done & 1;
	digit[2] = (camp->done >> 1) & 1;
	digit[3] = (camp->done >> 2) & 1;
	digit[4] = camp->pool / 100;
	digit[5] = camp->pool / 10 % 10;
	digit[6] = camp->pool % 10;
	if (!save_at && at != end) doc_poke(end, '\r');
	for (i = 0; i < SAVE_LENGTH; i++) {
		c = save_block[i];
		if (k < SAVE_DIGITS && i == digit_at[k]) c = '0' + digit[k++];
		doc_poke(at + i, c);
		if (doc_byte(at + i) != c) return SAVE_FAILED;
	}
	/* the end pointer last: until then the editor sees the old text */
	if (at + SAVE_LENGTH > end) {
		end = at + SAVE_LENGTH;
		doc_poke(0xc006, end & 0xff);
		doc_poke(0xc007, end >> 8);
	}
	if (save_read(&old) != SAVE_FOUND) return SAVE_FAILED;
#ifdef __EMSCRIPTEN__
	if (!web_save_document()) return SAVE_FAILED;
#endif
	return SAVE_OK;
}

static u16 line_number(void) {
	u8 i;
	u16 value = 0;
	for (i = 0; line[i]; i++) {
		if (i == 3 || line[i] < '0' || line[i] > '9') return 0;
		value = value * 10 + line[i] - '0';
	}
	return value;
}

/* The digit of "EP1" or "EPOCHE 1"; 0 if it is not one of 1..8. */
static u8 line_epoch(void) {
	u8 i = 0, c;
	while ((c = line[i]) != 0 && (c < '0' || c > '9')) i++;
	return c >= '1' && c <= '8' && !line[i + 1] ? c - '0' : 0;
}

/* Reads "INSEL n", "EPn", four rows of four letters and the people.
 * Returns the number of usable islands and loads the wanted one into setup. */
u8 find_island(u8 wanted) __banked {
	static const char codes[] = "WFEGDS";   /* index = terrain */
	u8 cells[FIELDS];
	u8 count = 0, row = IDLE, i, t, fields = 0, loading = 0, epoch = START_EPOCH;
	u16 people;
	island_broken = 0;
	doc_open();
	while (doc_line()) {
		if (!line[0]) continue;
		if (starts_with("INSEL")) {
			if (row < 4) island_broken++;
			row = 0;
			fields = 0;
			epoch = START_EPOCH;
		} else if (row == 0 && starts_with("EP")) {
			epoch = line_epoch();
			if (!epoch) {
				island_broken++;
				row = IDLE;
			}
		} else if (row < 4) {
			for (i = 0; i < 4; i++) {
				for (t = 0; codes[t] && codes[t] != line[i]; t++) {}
				if (!codes[t]) break;
				cells[(u8)(row * 4 + i)] = t;
				if (t != TERRAIN_WATER) fields++;
			}
			if (i < 4 || line[4]) {
				island_broken++;
				row = IDLE;
			} else if (++row == 4) {
				/* the player needs at least one opponent */
				if (fields < 2) {
					island_broken++;
					row = IDLE;
					continue;
				}
				loading = count++ == wanted;
				if (!loading) continue;
				for (i = 0; i < FIELDS; i++) setup.terrain[i] = cells[i];
				setup.people = START_PEOPLE;
				setup.epoch = epoch;
				island_land = fields;
			}
		} else if (row == 4) {
			people = line_number();
			if (people && loading) setup.people = people;
			row = IDLE;
		}
	}
	if (row < 4) island_broken++;
	return count;
}
