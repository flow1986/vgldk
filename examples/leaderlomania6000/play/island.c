/* Reads the text of the internal word processor (bank 3). */
#ifdef __SDCC
#pragma bank 3
#endif
#include "ui.h"

/* The word processor keeps its text in RAM bank 3: "WANG" at C000, then
 * pointers to the first byte and behind the last byte at C004 and C006. */
#define DOC_START 0xc008
#define DOC_LIMIT 0xe000
#define LINE_MAX 12
#define IDLE 0xff

u8 island_broken, island_land;

static u16 doc_pos, doc_end;
static char line[LINE_MAX + 1];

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
	return 1;
}

static u8 starts_with(const char *word) {
	u8 i;
	for (i = 0; word[i]; i++)
		if (line[i] != word[i]) return 0;
	return 1;
}

u8 doc_has_save(void) __banked {
	doc_open();
	while (doc_line())
		if (starts_with("SPIELSTAND")) return 1;
	return 0;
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
