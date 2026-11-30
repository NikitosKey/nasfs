#!/usr/bin/env bash
set -euo pipefail

export NASFS_TEST_CONTROL_CIPHER=aes256gcm
test_dir=$(dirname "${BASH_SOURCE[0]}")
bash "$test_dir/test_end_to_end.sh"
bash "$test_dir/test_file_encryption.sh"
