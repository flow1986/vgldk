#ifndef RAM_PERSISTENCE_CORE_H
#define RAM_PERSISTENCE_CORE_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>

namespace persistence {
static const unsigned BANK_SIZE = 8192, BANKS = 4, BLOCK = 128;
static const unsigned BYTES = BANK_SIZE * BANKS, BLOCKS = BYTES / BLOCK;
static const unsigned LINE_SIZE = 272;

inline bool activeMetadata(const char *line, size_t length, uint8_t &bank) {
  if (length != 8 || memcmp(line, "GL6ACT", 6) ||
      line[6] < '0' || line[6] > '3' || line[7] != '\n') return false;
  bank = line[6] - '0';
  return true;
}

inline uint16_t crcStep(uint16_t crc, uint8_t value) {
  crc ^= uint16_t(value) << 8;
  for (int i = 0; i < 8; ++i)
    crc = (crc & 0x8000) ? (crc << 1) ^ 0x1021 : crc << 1;
  return crc;
}

inline bool hex(const char *p, unsigned n, uint16_t &out) {
  out = 0;
  while (n--) {
    char c = *p++;
    unsigned d;
    if (c >= '0' && c <= '9') d = c - '0';
    else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
    else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
    else return false;
    out = (out << 4) | d;
  }
  return true;
}

inline bool decodeBlock(const char *line, size_t length, unsigned blockNo, uint8_t *data) {
  uint16_t bank, offset, crc1, crc2, value, crc = 0xffff;
  if (blockNo >= BLOCKS || length != LINE_SIZE || line[0] != 'B' ||
      line[LINE_SIZE - 1] != '\n' || !hex(line + 1, 2, bank) ||
      !hex(line + 3, 4, offset) || bank != blockNo / 64 ||
      offset != (blockNo % 64) * BLOCK) return false;
  for (unsigned i = 0; i < BLOCK; ++i) {
    if (!hex(line + 7 + 2 * i, 2, value)) return false;
    data[i] = value;
    crc = crcStep(crc, data[i]);
  }
  return hex(line + 263, 4, crc1) && hex(line + 267, 4, crc2) &&
         crc1 == crc2 && crc == crc1;
}

enum FrameResult { FRAME_ERROR, FRAME_META, FRAME_HEADER, FRAME_BLOCK, FRAME_DONE };
struct FrameState {
  unsigned stage = 0, blocks = 0;
  uint8_t active = 0;
  FrameResult accept(const char *line, size_t length, uint8_t *data) {
    if (stage == 0) {
      if (!activeMetadata(line, length, active)) return FRAME_ERROR;
      stage = 1; return FRAME_META;
    }
    if (stage == 1) {
      if (length != 8 || memcmp(line, "GL6RAM1\n", 8)) return FRAME_ERROR;
      stage = 2; return FRAME_HEADER;
    }
    if (stage == 2 && blocks < BLOCKS) {
      if (!decodeBlock(line, length, blocks, data)) return FRAME_ERROR;
      ++blocks; return FRAME_BLOCK;
    }
    if (stage == 2 && length == 4 && !memcmp(line, "END\n", 4)) {
      stage = 3; return FRAME_DONE;
    }
    return FRAME_ERROR;
  }
};

inline uint8_t expected(unsigned bank, unsigned offset, unsigned pattern) {
  unsigned address = 0xc000 + offset;
  if (pattern == 0) return uint8_t(address ^ bank);
  if (pattern == 1) return uint8_t((address >> 8) ^ bank ^ 0x55);
  return uint8_t((address >> 8) ^ address ^ bank ^ 0xaa);
}

inline bool mapBit(const uint8_t *map, unsigned pos) {
  return (map[pos / 8] & (1u << (pos % 8))) != 0;
}
inline void clear(uint8_t *map, unsigned pos) {
  map[pos / 8] &= ~(1u << (pos % 8));
}
inline void set(uint8_t *map, unsigned pos) {
  map[pos / 8] |= 1u << (pos % 8);
}
inline bool candidate(const uint8_t maps[3][BYTES / 8], const uint8_t *ambiguous,
                      uint8_t activeMask, unsigned pos, int scenario) {
  if ((activeMask & (1u << (pos / BANK_SIZE))) || mapBit(ambiguous, pos)) return false;
  if (scenario >= 0) return mapBit(maps[scenario], pos);
  return mapBit(maps[0], pos) && mapBit(maps[1], pos) && mapBit(maps[2], pos);
}
struct CandidateRange {
  unsigned bank = 0, start = 0, length = 0;
};
inline CandidateRange longestBankRange(const uint8_t maps[3][BYTES / 8],
                                       const uint8_t *ambiguous, uint8_t activeMask,
                                       unsigned bank) {
  CandidateRange best;
  best.bank = bank;
  unsigned off = 0;
  while (off < BANK_SIZE) {
    if (!candidate(maps, ambiguous, activeMask, bank * BANK_SIZE + off, -1)) { ++off; continue; }
    unsigned start = off++;
    while (off < BANK_SIZE && candidate(maps, ambiguous, activeMask, bank * BANK_SIZE + off, -1)) ++off;
    if (off - start > best.length) { best.start = start; best.length = off - start; }
  }
  return best;
}

// Either equal bank bytes or a reference matching another bank's pattern
// may indicate aliasing. Exclude both selections even if coincidental.
inline void compareOffset(uint8_t maps[3][BYTES / 8], uint8_t *ambiguous,
                          unsigned scenario, unsigned pattern, unsigned offset,
                          const uint8_t before[4], const uint8_t after[4],
                          uint32_t &beforeCount, uint32_t &afterCount,
                          uint32_t &pairCount) {
  for (unsigned b = 0; b < BANKS; ++b) {
    unsigned pos = b * BANK_SIZE + offset;
    uint8_t want = expected(b, offset, pattern);
    if (before[b] == want) ++beforeCount;
    if (after[b] == want) ++afterCount;
    if (before[b] == want && after[b] == want) ++pairCount;
    else clear(maps[scenario], pos);
    for (unsigned other = 0; other < BANKS; ++other) {
      if (other != b && (before[b] == before[other] ||
                         before[b] == expected(other, offset, pattern))) {
        set(ambiguous, pos);
        set(ambiguous, other * BANK_SIZE + offset);
      }
    }
  }
}
}
#endif
