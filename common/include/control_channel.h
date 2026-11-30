/** @file control_channel.h
 * Protection for ordered NASFS control records.
 */

#ifndef NASFS_CONTROL_CHANNEL_H
#define NASFS_CONTROL_CHANNEL_H

#include <sodium.h>
#include <stddef.h>
#include <stdint.h>

#define NASFS_CONTROL_KEY_SIZE 32
#define NASFS_CONTROL_HEADER_SIZE 24

/** One direction of a connection. Initialize to zero, keep on the session's
 * event loop, and clear at teardown. State owns its key material.
 */
typedef struct {
  crypto_secretstream_xchacha20poly1305_state stream;
  int direction;
} nasfs_control_t;

/** Initialize a sending direction and write its header. Return 0 on success. */
int nasfs_control_init_send(nasfs_control_t* state, uint8_t header[],
                            const uint8_t key[NASFS_CONTROL_KEY_SIZE]);

/** Initialize a receiving direction from a validated-length peer header. */
int nasfs_control_init_receive(nasfs_control_t* state, const uint8_t header[],
                               const uint8_t key[NASFS_CONTROL_KEY_SIZE]);

/**
 * Protect a control record and authenticate its command byte.
 * The input is borrowed. On success, the caller owns *output and frees it
 * with free(). On failure, *output is NULL and the connection must close.
 * @return 0 or a negative libuv error.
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

/** Erase a direction, including after partial initialization. */
void nasfs_control_clear(nasfs_control_t* state);

#endif
