/** @file control_channel.c */

#include "control_channel.h"

#include <stdlib.h>
#include <uv.h>

#include "protocol.h"

#define CONTROL_OVERHEAD crypto_secretstream_xchacha20poly1305_ABYTES

enum { CONTROL_SEND = 1, CONTROL_RECEIVE };

_Static_assert(NASFS_CONTROL_KEY_SIZE ==
                   crypto_secretstream_xchacha20poly1305_KEYBYTES,
               "Control key must match secretstream");
_Static_assert(NASFS_CONTROL_HEADER_SIZE ==
                   crypto_secretstream_xchacha20poly1305_HEADERBYTES,
               "Control header must match secretstream");

void nasfs_control_clear(nasfs_control_t* state) {
  sodium_memzero(state, sizeof(*state));
}

int nasfs_control_init_send(nasfs_control_t* state, uint8_t header[],
                            const uint8_t key[NASFS_CONTROL_KEY_SIZE]) {
  if (state->direction) return UV_EPROTO;
  if (crypto_secretstream_xchacha20poly1305_init_push(&state->stream, header,
                                                      key) != 0)
    return UV_EPROTO;
  state->direction = CONTROL_SEND;
  return 0;
}

int nasfs_control_init_receive(nasfs_control_t* state, const uint8_t header[],
                               const uint8_t key[NASFS_CONTROL_KEY_SIZE]) {
  if (state->direction) return UV_EPROTO;
  if (crypto_secretstream_xchacha20poly1305_init_pull(&state->stream, header,
                                                      key) != 0)
    return UV_EPROTO;
  state->direction = CONTROL_RECEIVE;
  return 0;
}

int nasfs_control_seal(nasfs_control_t* state, uint8_t command,
                       const uint8_t* input, size_t size, uint8_t** output,
                       size_t* output_size) {
  *output = NULL;
  *output_size = 0;
  if (state->direction != CONTROL_SEND || (!input && size)) return UV_EPROTO;
  if (size >= NASFS_PROTO_MAX_FRAME - CONTROL_OVERHEAD) return UV_EMSGSIZE;
  size_t sealed_size = size + CONTROL_OVERHEAD;
  uint8_t* sealed = malloc(sealed_size);
  if (!sealed) return UV_ENOMEM;
  if (crypto_secretstream_xchacha20poly1305_push(
          &state->stream, sealed, NULL, input, size, &command, sizeof(command),
          crypto_secretstream_xchacha20poly1305_TAG_MESSAGE) != 0) {
    free(sealed);
    return UV_EPROTO;
  }
  *output = sealed;
  *output_size = sealed_size;
  return 0;
}

int nasfs_control_open(nasfs_control_t* state, uint8_t command,
                       const uint8_t* input, size_t size, uint8_t** output,
                       size_t* output_size) {
  *output = NULL;
  *output_size = 0;
  if (state->direction != CONTROL_RECEIVE || !input || size < CONTROL_OVERHEAD)
    return UV_EPROTO;
  if (size >= NASFS_PROTO_MAX_FRAME) return UV_EMSGSIZE;
  size_t plain_size = size - CONTROL_OVERHEAD;
  uint8_t* plain = malloc(plain_size ? plain_size : 1);
  if (!plain) return UV_ENOMEM;
  uint8_t tag;
  if (crypto_secretstream_xchacha20poly1305_pull(&state->stream, plain, NULL,
                                                 &tag, input, size, &command,
                                                 sizeof(command)) != 0 ||
      tag != crypto_secretstream_xchacha20poly1305_TAG_MESSAGE) {
    sodium_memzero(plain, plain_size);
    free(plain);
    return UV_EPROTO;
  }
  *output = plain;
  *output_size = plain_size;
  return 0;
}
