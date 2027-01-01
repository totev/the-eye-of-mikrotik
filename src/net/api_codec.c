#include "api_codec.h"

#include <stdbool.h>
#include <string.h>

size_t api_encode_length(uint8_t *out, size_t len) {
  if (len <= 0x7F) {
    out[0] = (uint8_t)len;
    return 1;
  }
  if (len <= 0x3FFF) {
    out[0] = (uint8_t)((len >> 8) | 0x80);
    out[1] = (uint8_t)(len & 0xFF);
    return 2;
  }
  if (len <= 0x1FFFFF) {
    out[0] = (uint8_t)((len >> 16) | 0xC0);
    out[1] = (uint8_t)((len >> 8) & 0xFF);
    out[2] = (uint8_t)(len & 0xFF);
    return 3;
  }
  if (len <= 0xFFFFFFF) {
    out[0] = (uint8_t)((len >> 24) | 0xE0);
    out[1] = (uint8_t)((len >> 16) & 0xFF);
    out[2] = (uint8_t)((len >> 8) & 0xFF);
    out[3] = (uint8_t)(len & 0xFF);
    return 4;
  }
  out[0] = 0xF0;
  out[1] = (uint8_t)((len >> 24) & 0xFF);
  out[2] = (uint8_t)((len >> 16) & 0xFF);
  out[3] = (uint8_t)((len >> 8) & 0xFF);
  out[4] = (uint8_t)(len & 0xFF);
  return 5;
}

size_t api_encode_word(uint8_t *out, size_t out_size, const char *word) {
  size_t wlen = strlen(word);
  size_t prefix = api_encode_length(out, wlen);
  if (prefix + wlen > out_size) {
    return 0;
  }
  memcpy(out + prefix, word, wlen);
  return prefix + wlen;
}

bool api_decode_length(uint8_t first, const uint8_t *extra, size_t extra_len, size_t *len_out) {
  if (first < 0x80) {
    if (extra_len != 0) {
      return false;
    }
    *len_out = first;
    return true;
  }
  if ((first & 0xC0) == 0x80) {
    if (extra_len != 1) {
      return false;
    }
    *len_out = ((size_t)(first & 0x3F) << 8) | extra[0];
    return true;
  }
  if ((first & 0xE0) == 0xC0) {
    if (extra_len != 2) {
      return false;
    }
    *len_out = ((size_t)(first & 0x1F) << 16) | ((size_t)extra[0] << 8) | extra[1];
    return true;
  }
  if ((first & 0xF0) == 0xE0) {
    if (extra_len != 3) {
      return false;
    }
    *len_out = ((size_t)(first & 0x0F) << 24) | ((size_t)extra[0] << 16) | ((size_t)extra[1] << 8) |
               extra[2];
    return true;
  }
  if (first == 0xF0) {
    if (extra_len != 4) {
      return false;
    }
    *len_out =
        ((size_t)extra[0] << 24) | ((size_t)extra[1] << 16) | ((size_t)extra[2] << 8) | extra[3];
    return true;
  }
  return false; /* reserved control byte */
}
