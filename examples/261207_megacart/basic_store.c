#include <basictypes.h>

extern byte softserial_delay;
extern int mega_serial_getchar(void);
extern int mega_serial_calibrate(void);
extern void basic_send(byte value);
extern word crc_step(word crc, byte value);

#define FILE_NAME (*(word *)0xd810)
#define FILE_ADDRESS (*(word *)0xd812)
#define FILE_LIMIT (*(word *)0xd814)
#define FILE_RESULT (*(byte *)0xd816)
#define LINE_LENGTH (*(word *)0xd817)
#define LINE ((char *)0xdb20)
#define STAGING ((byte *)0xe000)
#define MAX_PROGRAM 0x0d00

static void send_text(const char *s) {
	while (*s) basic_send(*s++);
}

static void send_hex(word value, byte digits) {
	const char *hex = "0123456789ABCDEF";
	while (digits) {
		digits--;
		basic_send(hex[(value >> (digits * 4)) & 15]);
	}
}

static int receive(void) {
	word remaining = 40000;
	int value;
	do {
		value = mega_serial_getchar();
		if (value != -1) return value;
	} while (--remaining);
	return -1;
}

static byte acknowledge(void) {
	return receive() == 6;
}

static byte synchronize(void) {
	word remaining = 40000;
	int result;
	do {
		result = mega_serial_calibrate();
		if (result == 1) {
			basic_send(6);
			return 1;
		}
	} while (--remaining);
	return 0;
}

static byte slot(void) {
	const char *name = (const char *)FILE_NAME;
	if (name[0] < '0' || name[0] > '9' || name[1] != '\r') return 255;
	return name[0] - '0';
}

static void request(byte command, byte number) {
	send_text("GL6B");
	basic_send(command);
	basic_send('0' + number);
	basic_send('\n');
}

static byte read_line(void) {
	word length = 0;
	int value;
	while (length < 271) {
		value = receive();
		if (value < 0) return 0;
		LINE[length++] = (char)value;
		basic_send(6);
		if (value == '\n') {
			LINE[length] = 0;
			LINE_LENGTH = length;
			return 1;
		}
	}
	basic_send(21);
	return 0;
}

static byte parse_hex(const char *p, byte count, word *value) {
	byte digit, i;
	*value = 0;
	for (i = 0; i < count; i++) {
		if (p[i] >= '0' && p[i] <= '9') digit = p[i] - '0';
		else if (p[i] >= 'A' && p[i] <= 'F') digit = p[i] - 'A' + 10;
		else return 0;
		*value = (*value << 4) | digit;
	}
	return 1;
}

static byte save_program(byte number) {
	const byte *data = (const byte *)FILE_ADDRESS;
	word length = FILE_LIMIT, offset, crc;
	byte size, i;
	if (FILE_ADDRESS < 0xc300 || FILE_ADDRESS >= 0xd000 ||
	    length < 3 || length > MAX_PROGRAM || length > 0xd000 - FILE_ADDRESS) return 0;
	request('S', number);
	if (!synchronize()) return 0;
	if (!acknowledge()) return 0;
	basic_send('H'); send_hex(length, 4); basic_send('\n');
	if (!acknowledge()) return 0;
	for (offset = 0; offset < length; offset += size) {
		size = length - offset > 128 ? 128 : (byte)(length - offset);
		basic_send('B'); send_hex(offset, 4); send_hex(size, 2);
		crc = 0xffff;
		for (i = 0; i < size; i++) {
			crc = crc_step(crc, data[offset + i]);
			send_hex(data[offset + i], 2);
		}
		send_hex(crc, 4); basic_send('\n');
		if (!acknowledge()) return 0;
	}
	send_text("END\n");
	return acknowledge();
}

static byte valid_program(word length) {
	word offset = 0;
	byte n;
	while (offset < length) {
		n = STAGING[offset];
		if (!n) return offset + 3 == length;
		if (n < 4 || offset + n >= length || STAGING[offset + n - 1] != '\r') return 0;
		offset += n;
	}
	return 0;
}

static byte load_program(byte number) {
	word length, offset = 0, block_offset, size, sent_crc, actual_crc, value, i;
	byte *destination = (byte *)FILE_ADDRESS;
	if (FILE_ADDRESS < 0xc300 || FILE_ADDRESS >= 0xd000) return 0;
	request('L', number);
	if (!synchronize()) return 0;
	if (!read_line()) return 0;
	if (LINE_LENGTH != 6 || LINE[0] != 'H' || LINE[5] != '\n' ||
	    !parse_hex(LINE + 1, 4, &length) || length < 3 || length > MAX_PROGRAM ||
	    length > FILE_LIMIT || length > 0xd000 - FILE_ADDRESS) {
		basic_send(21);
		return 0;
	}
	basic_send(6);
	while (offset < length) {
		if (!read_line()) return 0;
		if (LINE[0] != 'B' || !parse_hex(LINE + 1, 4, &block_offset) ||
		    !parse_hex(LINE + 5, 2, &size) || block_offset != offset ||
		    size == 0 || size > 128 || size > length - offset ||
		    LINE_LENGTH != 12 + 2 * size ||
		    LINE[7 + 2 * size + 4] != '\n' ||
		    !parse_hex(LINE + 7 + 2 * size, 4, &sent_crc)) {
			basic_send(21);
			return 0;
		}
		actual_crc = 0xffff;
		for (i = 0; i < size; i++) {
			if (!parse_hex(LINE + 7 + 2 * i, 2, &value)) {
				basic_send(21);
				return 0;
			}
			STAGING[offset + i] = (byte)value;
			actual_crc = crc_step(actual_crc, (byte)value);
		}
		if (actual_crc != sent_crc) {
			basic_send(21);
			return 0;
		}
		offset += size;
		basic_send(6);
	}
	if (!read_line()) return 0;
	if (LINE_LENGTH != 4 || LINE[0] != 'E' || LINE[1] != 'N' || LINE[2] != 'D' || LINE[3] != '\n' ||
	    !valid_program(length)) {
		basic_send(21);
		return 0;
	}
	for (i = 0; i < length; i++) destination[i] = STAGING[i];
	basic_send(6);
	return 1;
}

void basic_save(void) {
	byte old = softserial_delay, number = slot();
	FILE_RESULT = 1;
	softserial_delay = 25;
	if (number != 255 && save_program(number)) FILE_RESULT = 0;
	softserial_delay = old;
}
void basic_load(void) {
	byte old = softserial_delay, number = slot();
	FILE_RESULT = 1;
	softserial_delay = 25;
	if (number != 255 && load_program(number)) FILE_RESULT = 0;
	softserial_delay = old;
}
