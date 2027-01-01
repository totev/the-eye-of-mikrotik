#ifndef API_CODEC_H
#define API_CODEC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Pure RouterOS API word codec (no ESP-IDF dependencies, host-testable).
 * Word format: length prefix (most significant first) followed by content.
 * Length encoding (manual.mikrotik.com, RouterOS API, "API words"):
 *   len <= 0x7F    -> 1 byte: len
 *   len <= 0x3FFF  -> 2 bytes: 0x8000 | len
 *   len <= 0x1FFFFF-> 3 bytes: 0xC0 ...
 *   len <= 0xFFFFFFF-> 4 bytes: 0xE0 ...
 *   larger         -> 5 bytes: 0xF0 + len as four bytes
 * First byte >= 0xF8 is a reserved control byte. */

/* Encode a length into out (at least 5 bytes of space). Returns bytes used. */
size_t api_encode_length(uint8_t *out, size_t len);

/* Encode one word (length prefix + content) into out.
 * Returns bytes written, or 0 if it does not fit in out_size. */
size_t api_encode_word(uint8_t *out, size_t out_size, const char *word);

/* Decode a length from a first byte plus the following length bytes.
 * extra must hold at least 4 bytes. Returns false for reserved
 * control bytes or a wrong extra count. */
bool api_decode_length(uint8_t first, const uint8_t *extra, size_t extra_len, size_t *len_out);

#endif
