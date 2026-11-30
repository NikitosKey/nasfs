#undef NDEBUG
#include <assert.h>
#include <sodium.h>
#include <stdlib.h>
#include <string.h>
#include <uv.h>

#include "control_channel.h"
#include "handshake.h"
#include "protocol.h"

static void test_secretstream_wire(void) {
  const uint8_t key[NASFS_CONTROL_KEY_SIZE] = {1};
  const uint8_t command = NASFS_CMD_AUTH_ACK;
  const uint8_t message[] = {1, 2, 3};
  uint8_t header[NASFS_CONTROL_HEADER_MAX];
  uint8_t plain[sizeof(message)], tag;
  uint8_t* record;
  size_t record_size;
  unsigned long long plain_size;
  nasfs_control_t send = {0}, receive = {0};
  crypto_secretstream_xchacha20poly1305_state peer;

  assert(nasfs_control_init_send(&send, NASFS_CONTROL_XCHACHA20POLY1305, header,
                                 key) == 0);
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
  assert(nasfs_control_init_receive(&receive, NASFS_CONTROL_XCHACHA20POLY1305,
                                    header, key) == 0);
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

static void reject_record(nasfs_control_profile_t profile,
                          const uint8_t* header, const uint8_t* key,
                          uint8_t command, const uint8_t* record, size_t size) {
  nasfs_control_t receive = {0};
  assert(nasfs_control_init_receive(&receive, profile, header, key) == 0);
  uint8_t* plain;
  size_t plain_size;
  assert(nasfs_control_open(&receive, command, record, size, &plain,
                            &plain_size) == UV_EPROTO);
  assert(!plain && !plain_size);
  nasfs_control_clear(&receive);
}

static void test_records(nasfs_control_profile_t profile, size_t overhead) {
  const uint8_t key[NASFS_CONTROL_KEY_SIZE] = {2};
  const uint8_t command = NASFS_CMD_AUTH;
  const uint8_t message[] = {7, 8, 9};
  nasfs_control_t send = {0}, receive = {0};
  uint8_t header[NASFS_CONTROL_HEADER_MAX], *first, *second, *plain;
  size_t first_size, second_size, plain_size;

  assert(nasfs_control_init_send(&send, profile, header, key) == 0);
  assert(nasfs_control_seal(&send, command, message, sizeof(message), &first,
                            &first_size) == 0);
  assert(nasfs_control_seal(&send, command, NULL, 0, &second, &second_size) ==
         0);
  assert(first_size == sizeof(message) + overhead && second_size == overhead);
  reject_record(profile, header, key, command, second, second_size);
  reject_record(profile, header, key, NASFS_CMD_AUTH_ACK, first, first_size);
  reject_record(profile, header, key, command, first, first_size - 1);
  first[first_size - 1] ^= 1;
  reject_record(profile, header, key, command, first, first_size);
  first[first_size - 1] ^= 1;

  assert(nasfs_control_init_receive(&receive, profile, header, key) == 0);
  assert(nasfs_control_open(&receive, command, first, first_size, &plain,
                            &plain_size) == 0);
  assert(plain_size == sizeof(message));
  assert(memcmp(plain, message, plain_size) == 0);
  free(plain);
  assert(nasfs_control_open(&receive, command, second, second_size, &plain,
                            &plain_size) == 0);
  assert(plain_size == 0);
  free(plain);
  assert(nasfs_control_open(&receive, command, first, first_size, &plain,
                            &plain_size) == UV_EPROTO);
  assert(!plain && !plain_size);
  free(first);
  free(second);
  nasfs_control_clear(&receive);

  const size_t max = NASFS_PROTO_MAX_FRAME - overhead - 1;
  uint8_t* large = calloc(max, 1);
  assert(large);
  assert(nasfs_control_seal(&send, command, large, max, &first, &first_size) ==
         0);
  assert(first_size == NASFS_PROTO_MAX_FRAME - 1);
  free(first);
  assert(nasfs_control_seal(&send, command, large, max + 1, &first,
                            &first_size) == UV_EMSGSIZE);
  assert(!first && !first_size);
  assert(nasfs_control_init_receive(&receive, profile, header, key) == 0);
  assert(nasfs_control_open(&receive, command, large, NASFS_PROTO_MAX_FRAME,
                            &plain, &plain_size) == UV_EMSGSIZE);
  assert(!plain && !plain_size);
  free(large);
  nasfs_control_clear(&send);
  nasfs_control_clear(&receive);
}

static void test_gcm_limits(void) {
  const uint8_t key[NASFS_CONTROL_KEY_SIZE] = {3};
  const uint8_t data[] = {0, 1};
  const uint8_t command = NASFS_CMD_AUTH;
  nasfs_control_t send = {0}, receive = {0};
  uint8_t *record, *plain;
  size_t size, plain_size;

  assert(nasfs_control_init_send(&send, NASFS_CONTROL_AES256GCM, NULL, key) ==
         0);
  assert(nasfs_control_init_receive(&receive, NASFS_CONTROL_AES256GCM, NULL,
                                    key) == 0);
  send.cipher.gcm.bytes = NASFS_CONTROL_GCM_MAX_BYTES - 1;
  receive.cipher.gcm.bytes = send.cipher.gcm.bytes;
  assert(nasfs_control_seal(&send, command, data, 1, &record, &size) == 0);
  assert(nasfs_control_open(&receive, command, record, size, &plain,
                            &plain_size) == 0);
  assert(plain_size == 1 && plain[0] == data[0]);
  free(plain);
  assert(nasfs_control_open(&receive, command, record, size, &plain,
                            &plain_size) == UV_EOVERFLOW);
  free(record);
  assert(nasfs_control_seal(&send, command, data, 1, &record, &size) ==
         UV_EOVERFLOW);
  assert(!record && !size);
  nasfs_control_clear(&send);
  nasfs_control_clear(&receive);

  assert(nasfs_control_init_send(&send, NASFS_CONTROL_AES256GCM, NULL, key) ==
         0);
  assert(nasfs_control_init_receive(&receive, NASFS_CONTROL_AES256GCM, NULL,
                                    key) == 0);
  send.cipher.gcm.sequence = NASFS_CONTROL_GCM_MAX_RECORDS - 1;
  receive.cipher.gcm.sequence = send.cipher.gcm.sequence;
  assert(nasfs_control_seal(&send, command, NULL, 0, &record, &size) == 0);
  assert(nasfs_control_open(&receive, command, record, size, &plain,
                            &plain_size) == 0);
  assert(plain_size == 0);
  free(plain);
  assert(nasfs_control_open(&receive, command, record, size, &plain,
                            &plain_size) == UV_EOVERFLOW);
  free(record);
  assert(nasfs_control_seal(&send, command, NULL, 0, &record, &size) ==
         UV_EOVERFLOW);
  assert(!record && !size);
  nasfs_control_clear(&send);
  nasfs_control_clear(&receive);
}

static void test_selection(void) {
  const char* both = NASFS_CONTROL_CIPHER_DEFAULT;
  assert(nasfs_control_select(both, both) == NASFS_CONTROL_XCHACHA20POLY1305);
  assert(nasfs_control_select(" unknown , aes256gcm , xchacha20poly1305 ",
                              both) == NASFS_CONTROL_AES256GCM);
  assert(nasfs_control_select(both, "aes256gcm") == NASFS_CONTROL_AES256GCM);
  assert(nasfs_control_select("aes256gcm", "xchacha20poly1305") ==
         NASFS_CONTROL_NONE);
}

static void test_profile_binding(void) {
  const uint8_t kem_secret[32] = {4};
  const uint8_t server_key[] = {5};
  uint8_t hello_hash[32], xchacha_transcript[32], gcm_transcript[32];
  uint8_t xchacha_key[32], gcm_keys[4][32];
  size_t selection_size;
  nasfs_handshake_hash(hello_hash, (const uint8_t*)NASFS_CONTROL_CIPHER_DEFAULT,
                       strlen(NASFS_CONTROL_CIPHER_DEFAULT));
  uint8_t* selection = nasfs_handshake_pack_server_selection(
      "ML-KEM-512", "xchacha20poly1305", server_key, sizeof(server_key),
      &selection_size);
  assert(selection);
  nasfs_handshake_transcript(xchacha_transcript, hello_hash, selection,
                             selection_size);
  free(selection);
  selection = nasfs_handshake_pack_server_selection(
      "ML-KEM-512", "aes256gcm", server_key, sizeof(server_key),
      &selection_size);
  assert(selection);
  nasfs_handshake_transcript(gcm_transcript, hello_hash, selection,
                             selection_size);
  free(selection);
  assert(memcmp(xchacha_transcript, gcm_transcript, sizeof(gcm_transcript)) !=
         0);
  assert(nasfs_handshake_key(xchacha_key, kem_secret, sizeof(kem_secret),
                             xchacha_transcript,
                             NASFS_KEY_CLIENT_CONTROL) == 0);
  const uint8_t purposes[] = {NASFS_KEY_CLIENT_CONTROL,
                              NASFS_KEY_SERVER_CONTROL,
                              NASFS_KEY_SERVER_FINISHED, NASFS_KEY_CLIENT_AUTH};
  for (size_t index = 0; index < sizeof(purposes); index++) {
    assert(nasfs_handshake_key(gcm_keys[index], kem_secret, sizeof(kem_secret),
                               gcm_transcript, purposes[index]) == 0);
    for (size_t previous = 0; previous < index; previous++)
      assert(memcmp(gcm_keys[previous], gcm_keys[index], 32) != 0);
  }
  assert(memcmp(xchacha_key, gcm_keys[0], sizeof(xchacha_key)) != 0);
}

int main(void) {
  assert(sodium_init() >= 0);
  test_secretstream_wire();
  test_selection();
  test_profile_binding();
  test_records(NASFS_CONTROL_XCHACHA20POLY1305,
               crypto_secretstream_xchacha20poly1305_ABYTES);
  test_records(NASFS_CONTROL_AES256GCM, 16);
  test_gcm_limits();
  return 0;
}
