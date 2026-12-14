#!/bin/sh
# host tests of the plain-C part of korz-imu: sh tests/run.sh
cd "$(dirname "$0")/.." || exit 1
cc -std=gnu11 -Wall -Wextra -fsanitize=address,undefined -I src -I . -I include -o /tmp/korz_imu_test tests/test_imu_core.c src/imu_core.c || exit 1
/tmp/korz_imu_test
