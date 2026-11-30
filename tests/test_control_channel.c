#undef NDEBUG
#include <assert.h>
#include <sodium.h>
#include <stdlib.h>
#include <string.h>
#include <uv.h>

#include "control_channel.h"
#include "protocol.h"

static void test_secretstream_wire(void) {
  const uint8_t key[NASFS_CONTROL_KEY_SIZE] = {1};
  const uint8_t command = NASFS_CMD_AUTH_ACK;
  const uint8_t message[] = {1, 2, 3};
  uint8_t header[NASFS_CONTROL_HEADER_SIZE];
  uint8_t plain[sizeof(message)], tag;
  uint8_t* record;
  size_t record_size;
  unsigned long long plain_size;
  nasfs_control_t send = {0}, receive = {0};
  crypto_secretstream_xchacha20poly1305_state peer;

  assert(nasfs_control_init_send(&send, header, key) == 0);
  assert(crypto_secretstream_xchacha20poly1305_init_pull(&peer, header, key) ==
         0);
  assert(nasfs_control_seal(&send, command, message, sizeof(message), &record,
                            &record_size) == 0);
  assert(crypto_secretstream_xchacha20poly1305_pull(
             &peer, plain, &plain_size, &tag, record, record_size, &command,
             sizeof(command)) == 0);
  assert(tag == crypto_secretstream_xchacha20poly1305_TAG_MESSAGE);
  assert(plain_size == sizeof(message));
  assert(memcmp(plain, message, sizeof(message)) == 0);
  free(record);

  assert(crypto_secretstream_xchacha20poly1305_init_push(&peer, header, key) ==
         0);
  assert(nasfs_control_init_receive(&receive, header, key) == 0);
  uint8_t empty_record[crypto_secretstream_xchacha20poly1305_ABYTES];
  assert(crypto_secretstream_xchacha20poly1305_push(
             &peer, empty_record, NULL, NULL, 0, &command, sizeof(command),
             crypto_secretstream_xchacha20poly1305_TAG_MESSAGE) == 0);
  assert(nasfs_control_open(&receive, command, empty_record,
                            sizeof(empty_record), &record, &record_size) == 0);
  assert(record_size == 0);
  free(record);
  assert(nasfs_control_open(&receive, command, empty_record,
                            sizeof(empty_record), &record,
                            &record_size) == UV_EPROTO);
  assert(!record && !record_size);
  nasfs_control_clear(&send);
  nasfs_control_clear(&receive);
  sodium_memzero(&peer, sizeof(peer));
}

int main(void) {
  assert(sodium_init() >= 0);
  test_secretstream_wire();
  return 0;
}
