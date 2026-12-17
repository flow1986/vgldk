#include "../core.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <algorithm>
#include <vector>

using namespace persistence;

static void makeLine(char *line, unsigned block) {
  snprintf(line, 8, "B%02X%04X", (block / 64) & 3, block % 64 * 128);
  uint16_t crc = 0xffff;
  for (unsigned i = 0; i < BLOCK; ++i) {
    uint8_t value = uint8_t(i ^ block);
    snprintf(line + 7 + 2 * i, 3, "%02X", value);
    crc = crcStep(crc, value);
  }
  snprintf(line + 263, 10, "%04X%04X\n", crc, crc);
}

int main() {
  uint8_t active = 9;
  assert(activeMetadata("GL6ACT0\n", 8, active) && active == 0);
  assert(activeMetadata("GL6ACT3\n", 8, active) && active == 3);
  assert(!activeMetadata("GL6ACT4\n", 8, active));
  assert(!activeMetadata("GL6RAM1\n", 8, active));
  assert(!activeMetadata("GL6ACT1\n", 7, active));
  FrameState missing;
  uint8_t scratch[BLOCK];
  assert(missing.accept("GL6RAM1\n", 8, scratch) == FRAME_ERROR);
  FrameState incomplete;
  assert(incomplete.accept("GL6ACT2\n", 8, scratch) == FRAME_META);
  assert(incomplete.active == 2);
  assert(incomplete.accept("GL6RAM1\n", 8, scratch) == FRAME_HEADER);
  assert(incomplete.accept("END\n", 4, scratch) == FRAME_ERROR);
  uint16_t crc = 0xffff;
  for (char c : "123456789") if (c) crc = crcStep(crc, c);
  assert(crc == 0x29b1);
  char line[273]; uint8_t data[BLOCK];
  for (unsigned block : {0u, 63u, 64u, 255u}) {
    makeLine(line, block);
    assert(decodeBlock(line, 272, block, data));
    for (unsigned i = 0; i < BLOCK; ++i) assert(data[i] == uint8_t(i ^ block));
    assert(!decodeBlock(line, 271, block, data));
    assert(!decodeBlock(line, 272, (block + 1) % BLOCKS, data));
    line[20] = 'Z'; assert(!decodeBlock(line, 272, block, data));
    makeLine(line, block); line[263] = line[263] == '0' ? '1' : '0';
    assert(!decodeBlock(line, 272, block, data));
    makeLine(line, block); line[267] = line[267] == '0' ? '1' : '0';
    assert(!decodeBlock(line, 272, block, data));
  }
  FrameState complete;
  assert(complete.accept("GL6ACT3\n", 8, data) == FRAME_META);
  assert(complete.accept("GL6RAM1\n", 8, data) == FRAME_HEADER);
  for (unsigned block = 0; block < BLOCKS; ++block) {
    makeLine(line, block);
    assert(complete.accept(line, 272, data) == FRAME_BLOCK);
  }
  assert(complete.accept("END\n", 4, data) == FRAME_DONE);
  assert(complete.accept("END\n", 4, data) == FRAME_ERROR);
  assert(expected(0, 0, 0) == 0);
  assert(expected(2, 0x1234, 0) == (0x34 ^ 2));
  assert(expected(2, 0x1234, 1) == (0xd2 ^ 2 ^ 0x55));
  assert(expected(2, 0x1234, 2) == (0xd2 ^ 0x34 ^ 2 ^ 0xaa));
  assert(expected(3, 0x1fff, 2) == uint8_t(0xdf ^ 0xff ^ 3 ^ 0xaa));
  std::vector<unsigned> fingerprints;
  for (unsigned bank = 0; bank < BANKS; ++bank)
    for (unsigned offset = 0; offset < BANK_SIZE; ++offset)
      fingerprints.push_back((unsigned(expected(bank, offset, 0)) << 16) |
                             (unsigned(expected(bank, offset, 1)) << 8) |
                             expected(bank, offset, 2));
  std::sort(fingerprints.begin(), fingerprints.end());
  assert(std::adjacent_find(fingerprints.begin(), fingerprints.end()) == fingerprints.end());
  static uint8_t maps[3][BYTES / 8], ambiguous[BYTES / 8];
  memset(maps, 0xff, sizeof(maps));
  for (unsigned p = 0; p < 3; ++p) for (unsigned s = 0; s < 3; ++s) {
    uint8_t before[4], after[4];
    for (unsigned b = 0; b < 4; ++b) before[b] = after[b] = expected(b, 23, p);
    uint32_t bc = 0, ac = 0, pc = 0;
    if (p == 1 && s == 2) after[2] ^= 0x80;
    compareOffset(maps, ambiguous, s, p, 23, before, after, bc, ac, pc);
    assert(bc == 4);
    assert(ac == (p == 1 && s == 2 ? 3u : 4u));
    assert(pc == ac);
  }
  assert(mapBit(maps[0], 2 * BANK_SIZE + 23));
  assert(!mapBit(maps[2], 2 * BANK_SIZE + 23));
  assert(!mapBit(ambiguous, 23));
  assert(candidate(maps, ambiguous, 0, 23, -1));
  assert(!candidate(maps, ambiguous, 1, 23, -1));
  assert(candidate(maps, ambiguous, 0, 2 * BANK_SIZE + 23, 0));
  assert(!candidate(maps, ambiguous, 0, 2 * BANK_SIZE + 23, -1));
  assert(!candidate(maps, ambiguous, 4, 2 * BANK_SIZE + 23, 0));
  uint8_t before[] = {42, 42, 10, 11}, after[] = {42, 42, 10, 11};
  uint32_t bc = 0, ac = 0, pc = 0;
  compareOffset(maps, ambiguous, 0, 0, 99, before, after, bc, ac, pc);
  assert(mapBit(ambiguous, 99) && mapBit(ambiguous, BANK_SIZE + 99));
  assert(!candidate(maps, ambiguous, 0, 99, -1));
  assert(!mapBit(ambiguous, 2 * BANK_SIZE + 99));
  uint8_t cross[4], other[4];
  for (unsigned b = 0; b < 4; ++b) cross[b] = other[b] = expected(b, 100, 0);
  cross[0] = expected(1, 100, 0);
  cross[1] = 0x7f; // Cross-pattern evidence even when the two actual bytes differ.
  compareOffset(maps, ambiguous, 1, 0, 100, cross, other, bc, ac, pc);
  assert(mapBit(ambiguous, 100) && mapBit(ambiguous, BANK_SIZE + 100));
  static uint8_t rangeMaps[3][BYTES / 8], rangeAmbiguous[BYTES / 8];
  for (unsigned s = 0; s < 3; ++s) {
    for (unsigned off = 5; off < 45; ++off) set(rangeMaps[s], BANK_SIZE + off);
    for (unsigned off = 0; off < 32; ++off) set(rangeMaps[s], 2 * BANK_SIZE + off);
    for (unsigned off = BANK_SIZE - 4; off < BANK_SIZE; ++off) set(rangeMaps[s], off);
  }
  CandidateRange range = longestBankRange(rangeMaps, rangeAmbiguous, 0, 1);
  assert(range.bank == 1 && range.start == 5 && range.length == 40);
  set(rangeAmbiguous, BANK_SIZE + 25);
  range = longestBankRange(rangeMaps, rangeAmbiguous, 0, 1);
  assert(range.start == 5 && range.length == 20);
  range = longestBankRange(rangeMaps, rangeAmbiguous, 0, 2);
  assert(range.start == 0 && range.length == 32);
  assert(longestBankRange(rangeMaps, rangeAmbiguous, 4, 2).length == 0);
  assert(longestBankRange(rangeMaps, rangeAmbiguous, 0, 0).length == 4);
  assert(longestBankRange(rangeMaps, rangeAmbiguous, 0, 3).length == 0);
  puts("core tests passed");
}
