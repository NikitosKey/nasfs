/** @file control_channel.h
 * Protection for ordered NASFS control records.
 */

#ifndef NASFS_CONTROL_CHANNEL_H
#define NASFS_CONTROL_CHANNEL_H

#include <sodium.h>
#include <stddef.h>
#include <stdint.h>

#define NASFS_CONTROL_KEY_SIZE 32
#define NASFS_CONTROL_HEADER_MAX 24
#define NASFS_CONTROL_CIPHER_DEFAULT "xchacha20poly1305,aes256gcm"
#define NASFS_CONTROL_GCM_MAX_RECORDS (UINT64_C(1) << 24)
#define NASFS_CONTROL_GCM_MAX_BYTES (UINT64_C(1) << 35)

typedef enum {
  NASFS_CONTROL_NONE = 0,
  NASFS_CONTROL_XCHACHA20POLY1305,
  NASFS_CONTROL_AES256GCM
} nasfs_control_profile_t;

/** Return a supported profile by name, or NASFS_CONTROL_NONE. */
nasfs_control_profile_t nasfs_control_profile(const char* name);
/** Select the first supported client offer in the server allow-list. */
nasfs_control_profile_t nasfs_control_select(const char* offered,
                                             const char* allowed);
/** Return a borrowed static name, or NULL for an unknown profile. */
const char* nasfs_control_name(nasfs_control_profile_t profile);
/** Return the handshake header size for a selected profile. */
size_t nasfs_control_header_size(nasfs_control_profile_t profile);

/** One direction of a connection. Initialize to zero, keep on the session's
 * event loop, and clear at teardown. State owns its key material and any
 * EVP context. Keep distinct directions and use fresh handshake keys.
 */
typedef struct {
  union {
    crypto_secretstream_xchacha20poly1305_state stream;
    struct {
      struct evp_cipher_ctx_st* ctx;
      uint64_t sequence;
      uint64_t bytes;
    } gcm;
  } cipher;
  nasfs_control_profile_t profile;
  int direction;
} nasfs_control_t;

/**
 * Initialize a zeroed sending direction from a borrowed key. The caller
 * supplies a writable buffer of nasfs_control_header_size() bytes. The buffer
 * may be NULL for a zero-length header. The key can be erased on return.
 * @return 0 on success, or a negative libuv error.
 */
int nasfs_control_init_send(nasfs_control_t* state,
                            nasfs_control_profile_t profile, uint8_t header[],
                            const uint8_t key[NASFS_CONTROL_KEY_SIZE]);

/**
 * Initialize a zeroed receiving direction from a borrowed key and a peer
 * header whose length the caller has validated. The header can be NULL when
 * the profile uses zero bytes. The key can be erased on return.
 * @return 0 on success, or a negative libuv error.
 */
int nasfs_control_init_receive(nasfs_control_t* state,
                               nasfs_control_profile_t profile,
                               const uint8_t header[],
                               const uint8_t key[NASFS_CONTROL_KEY_SIZE]);

/**
 * Protect a control record and authenticate its command byte. AES-GCM
 * also authenticates the wire length. The output excludes the frame header.
 * The input is borrowed. On success, the caller owns *output and frees it
 * with free(). On failure, *output is NULL and the connection must close.
 * @return 0 on success, UV_EMSGSIZE for a record outside the wire size limit,
 *         UV_EOVERFLOW for an exhausted key, or another negative libuv error.
 */
int nasfs_control_seal(nasfs_control_t* state, uint8_t command,
                       const uint8_t* input, size_t size, uint8_t** output,
                       size_t* output_size);

/** Verify and decrypt a record before dispatch. Ownership and errors follow
 * nasfs_control_seal().
 */
int nasfs_control_open(nasfs_control_t* state, uint8_t command,
                       const uint8_t* input, size_t size, uint8_t** output,
                       size_t* output_size);

/** Release the cipher context and erase a direction. Safe for zeroed state. */
void nasfs_control_clear(nasfs_control_t* state);

#endif
