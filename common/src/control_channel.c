/** @file control_channel.c */

#include "control_channel.h"

#include <arpa/inet.h>
#include <limits.h>
#include <openssl/evp.h>
#include <stdlib.h>
#include <string.h>
#include <uv.h>

#include "handshake.h"
#include "protocol.h"

#define GCM_TAG_SIZE 16

enum { CONTROL_SEND = 1, CONTROL_RECEIVE };

static const char* const profile_names[] = {
    [NASFS_CONTROL_XCHACHA20POLY1305] = NASFS_CONTROL_CIPHER_XCHACHA20POLY1305,
    [NASFS_CONTROL_AES256GCM] = "aes256gcm",
};

_Static_assert(NASFS_CONTROL_KEY_SIZE ==
                   crypto_secretstream_xchacha20poly1305_KEYBYTES,
               "Control key must match secretstream");
_Static_assert(NASFS_CONTROL_HEADER_MAX >=
                   crypto_secretstream_xchacha20poly1305_HEADERBYTES,
               "The control header buffer must fit secretstream");
_Static_assert(NASFS_PROTO_MAX_FRAME <= INT_MAX, "EVP accepts int lengths");

nasfs_control_profile_t nasfs_control_profile(const char* name) {
  if (!name) return NASFS_CONTROL_NONE;
  for (size_t i = 1; i < sizeof(profile_names) / sizeof(profile_names[0]);
       i++) {
    if (strcmp(name, profile_names[i]) == 0) return (nasfs_control_profile_t)i;
  }
  return NASFS_CONTROL_NONE;
}

nasfs_control_profile_t nasfs_control_select(const char* offered,
                                             const char* allowed) {
  size_t best = SIZE_MAX;
  nasfs_control_profile_t selected = NASFS_CONTROL_NONE;
  for (size_t i = 1; i < sizeof(profile_names) / sizeof(profile_names[0]);
       i++) {
    const char* name = profile_names[i];
    size_t priority = nasfs_handshake_offer_priority(offered, name);
    if (priority < best && nasfs_handshake_offer_contains(allowed, name)) {
      selected = (nasfs_control_profile_t)i;
      best = priority;
    }
  }
  return selected;
}

const char* nasfs_control_name(nasfs_control_profile_t profile) {
  return (size_t)profile < sizeof(profile_names) / sizeof(profile_names[0])
             ? profile_names[profile]
             : NULL;
}

size_t nasfs_control_header_size(nasfs_control_profile_t profile) {
  return profile == NASFS_CONTROL_XCHACHA20POLY1305
             ? crypto_secretstream_xchacha20poly1305_HEADERBYTES
             : 0;
}

void nasfs_control_clear(nasfs_control_t* state) {
  if (state->profile == NASFS_CONTROL_AES256GCM)
    EVP_CIPHER_CTX_free(state->cipher.gcm.ctx);
  sodium_memzero(state, sizeof(*state));
}

static int init_gcm(nasfs_control_t* state, const uint8_t* key, int direction) {
  EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
  if (!ctx) return UV_ENOMEM;
  if (EVP_CipherInit_ex(ctx, EVP_aes_256_gcm(), NULL, key, NULL,
                        direction == CONTROL_SEND) != 1) {
    EVP_CIPHER_CTX_free(ctx);
    return UV_EPROTO;
  }
  state->cipher.gcm.ctx = ctx;
  state->profile = NASFS_CONTROL_AES256GCM;
  state->direction = direction;
  return 0;
}

int nasfs_control_init_send(nasfs_control_t* state,
                            nasfs_control_profile_t profile, uint8_t header[],
                            const uint8_t key[NASFS_CONTROL_KEY_SIZE]) {
  if (state->direction) return UV_EPROTO;
  if (profile == NASFS_CONTROL_AES256GCM)
    return init_gcm(state, key, CONTROL_SEND);
  if (profile != NASFS_CONTROL_XCHACHA20POLY1305 || !header ||
      crypto_secretstream_xchacha20poly1305_init_push(&state->cipher.stream,
                                                      header, key) != 0)
    return UV_EPROTO;
  state->profile = profile;
  state->direction = CONTROL_SEND;
  return 0;
}

int nasfs_control_init_receive(nasfs_control_t* state,
                               nasfs_control_profile_t profile,
                               const uint8_t header[],
                               const uint8_t key[NASFS_CONTROL_KEY_SIZE]) {
  if (state->direction) return UV_EPROTO;
  if (profile == NASFS_CONTROL_AES256GCM)
    return init_gcm(state, key, CONTROL_RECEIVE);
  if (profile != NASFS_CONTROL_XCHACHA20POLY1305 || !header ||
      crypto_secretstream_xchacha20poly1305_init_pull(&state->cipher.stream,
                                                      header, key) != 0)
    return UV_EPROTO;
  state->profile = profile;
  state->direction = CONTROL_RECEIVE;
  return 0;
}

static int gcm_at_limit(const nasfs_control_t* state, size_t plain_size) {
  return state->cipher.gcm.sequence >= NASFS_CONTROL_GCM_MAX_RECORDS ||
         plain_size > NASFS_CONTROL_GCM_MAX_BYTES - state->cipher.gcm.bytes;
}

static int gcm_crypt(nasfs_control_t* state, uint8_t command,
                     const uint8_t* input, size_t plain_size, uint8_t* output) {
  EVP_CIPHER_CTX* ctx = state->cipher.gcm.ctx;
  int encrypt = state->direction == CONTROL_SEND;
  uint8_t nonce[12] = {0};
  protocol_store_u64(nonce + 4, state->cipher.gcm.sequence);

  uint8_t aad[NASFS_PROTO_HEADER_SIZE];
  uint32_t frame_size = htonl((uint32_t)(plain_size + GCM_TAG_SIZE + 1));
  memcpy(aad, &frame_size, sizeof(frame_size));
  aad[sizeof(frame_size)] = command;

  int aad_size, written = 0, final_size;
  uint8_t final[EVP_MAX_BLOCK_LENGTH];
  if (EVP_CipherInit_ex(ctx, NULL, NULL, NULL, nonce, -1) != 1 ||
      EVP_CipherUpdate(ctx, NULL, &aad_size, aad, sizeof(aad)) != 1 ||
      (!encrypt && EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG, GCM_TAG_SIZE,
                                       (void*)(input + plain_size)) != 1) ||
      (plain_size &&
       EVP_CipherUpdate(ctx, output, &written, input, (int)plain_size) != 1) ||
      written != (int)plain_size ||
      EVP_CipherFinal_ex(ctx, final, &final_size) != 1 || final_size != 0 ||
      (encrypt && EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, GCM_TAG_SIZE,
                                      output + plain_size) != 1))
    return UV_EPROTO;

  state->cipher.gcm.sequence++;
  state->cipher.gcm.bytes += plain_size;
  return 0;
}

static size_t record_overhead(const nasfs_control_t* state) {
  return state->profile == NASFS_CONTROL_AES256GCM
             ? GCM_TAG_SIZE
             : crypto_secretstream_xchacha20poly1305_ABYTES;
}

int nasfs_control_seal(nasfs_control_t* state, uint8_t command,
                       const uint8_t* input, size_t size, uint8_t** output,
                       size_t* output_size) {
  *output = NULL;
  *output_size = 0;
  if (state->direction != CONTROL_SEND || (!input && size)) return UV_EPROTO;
  size_t overhead = record_overhead(state);
  if (size >= NASFS_PROTO_MAX_FRAME - overhead) return UV_EMSGSIZE;
  int gcm = state->profile == NASFS_CONTROL_AES256GCM;
  if (gcm && gcm_at_limit(state, size)) return UV_EOVERFLOW;
  size_t sealed_size = size + overhead;
  uint8_t* sealed = malloc(sealed_size);
  if (!sealed) return UV_ENOMEM;
  int rc = gcm ? gcm_crypt(state, command, input, size, sealed)
               : crypto_secretstream_xchacha20poly1305_push(
                     &state->cipher.stream, sealed, NULL, input, size, &command,
                     sizeof(command),
                     crypto_secretstream_xchacha20poly1305_TAG_MESSAGE);
  if (rc != 0) {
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
  size_t overhead = record_overhead(state);
  if (state->direction != CONTROL_RECEIVE || !input || size < overhead)
    return UV_EPROTO;
  if (size >= NASFS_PROTO_MAX_FRAME) return UV_EMSGSIZE;
  size_t plain_size = size - overhead;
  int gcm = state->profile == NASFS_CONTROL_AES256GCM;
  if (gcm && gcm_at_limit(state, plain_size)) return UV_EOVERFLOW;
  uint8_t* plain = malloc(plain_size ? plain_size : 1);
  if (!plain) return UV_ENOMEM;
  uint8_t tag = 0;
  int rc = gcm ? gcm_crypt(state, command, input, plain_size, plain)
               : crypto_secretstream_xchacha20poly1305_pull(
                     &state->cipher.stream, plain, NULL, &tag, input, size,
                     &command, sizeof(command));
  if (rc != 0 ||
      (!gcm && tag != crypto_secretstream_xchacha20poly1305_TAG_MESSAGE)) {
    sodium_memzero(plain, plain_size);
    free(plain);
    return UV_EPROTO;
  }
  *output = plain;
  *output_size = plain_size;
  return 0;
}
