#include "api_codec.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

#define CHECK(cond)                                                                                \
  do {                                                                                             \
    if (!(cond)) {                                                                                 \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                                       \
      failures++;                                                                                  \
    }                                                                                              \
  } while (0)

static void check_length(size_t len, const uint8_t *expect, size_t expect_n) {
  uint8_t out[5] = {0};
  size_t n = api_encode_length(out, len);
  CHECK(n == expect_n);
  CHECK(memcmp(out, expect, expect_n) == 0);

  /* Round-trip through decode. */
  size_t decoded = 0;
  CHECK(api_decode_length(out[0], out + 1, n > 0 ? n - 1 : 0, &decoded));
  CHECK(decoded == len);
}

int main(void) {
  /* Length encoding boundaries (manual.mikrotik.com, API words). */
  check_length(0, (const uint8_t[]){0x00}, 1);
  check_length(0x7F, (const uint8_t[]){0x7F}, 1);
  check_length(0x80, (const uint8_t[]){0x80, 0x80}, 2);
  check_length(0x3FFF, (const uint8_t[]){0xBF, 0xFF}, 2);
  check_length(0x4000, (const uint8_t[]){0xC0, 0x40, 0x00}, 3);
  check_length(0x1FFFFF, (const uint8_t[]){0xDF, 0xFF, 0xFF}, 3);
  check_length(0x200000, (const uint8_t[]){0xE0, 0x20, 0x00, 0x00}, 4);
  check_length(0xFFFFFFF, (const uint8_t[]){0xEF, 0xFF, 0xFF, 0xFF}, 4);
  check_length(0x10000000, (const uint8_t[]){0xF0, 0x10, 0x00, 0x00, 0x00}, 5);

  /* Reserved control bytes are rejected. */
  size_t decoded = 0;
  CHECK(!api_decode_length(0xF1, (const uint8_t[]){0, 0, 0, 0}, 4, &decoded));
  CHECK(!api_decode_length(0xF8, (const uint8_t[]){0, 0, 0, 0}, 4, &decoded));
  /* Wrong extra-byte count is rejected. */
  CHECK(!api_decode_length(0x80, (const uint8_t[]){0}, 0, &decoded));

  /* Whole-word encoding: length prefix + content, no terminator. */
  uint8_t frame[64];
  size_t n = api_encode_word(frame, sizeof(frame), "/login");
  CHECK(n == 7);
  CHECK(frame[0] == 6 && memcmp(frame + 1, "/login", 6) == 0);

  n = api_encode_word(frame, sizeof(frame), "=name=sauron");
  CHECK(n == 13);
  CHECK(frame[0] == 12 && memcmp(frame + 1, "=name=sauron", 12) == 0);

  /* Zero-length word: the sentence terminator. */
  n = api_encode_word(frame, sizeof(frame), "");
  CHECK(n == 1 && frame[0] == 0);

  /* Overflow returns 0 and writes nothing usable. */
  CHECK(api_encode_word(frame, 3, "=password=too-long") == 0);

  if (failures) {
    printf("%d check(s) failed\n", failures);
    return EXIT_FAILURE;
  }
  printf("api_codec: all checks passed\n");
  return EXIT_SUCCESS;
}
