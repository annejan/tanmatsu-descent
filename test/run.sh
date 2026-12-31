#!/bin/sh
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: MIT
#
# The port's tests on a PC: test/run.sh. They include the port's own sources,
# with stubs for ESP-IDF (test/stubs) and the headers of the components that a
# first `make build` gets (managed_components, or TEST_MANAGED=<folder>).
set -e
here=$(cd "$(dirname "$0")" && pwd)
root=$here/..
managed=${TEST_MANAGED:-$root/managed_components}
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
failed=0

# run <source> [more for the compiler]
run() {
    source=$1
    shift
    gcc -std=gnu17 -O1 -g -D_GNU_SOURCE -DDXX_RELEASE -Wall -Wextra -Werror -Wno-format-overflow -Wno-unused-function \
        -Wno-unused-variable -Wno-sign-compare -Wno-unused-parameter -Wno-missing-field-initializers \
        -fsanitize=address,undefined -ffunction-sections -fdata-sections -Wl,--gc-sections -I "$here/stubs" "$@" \
        -o "$out/test" "$here/$source"
    "$out/test" || { echo "$source: FAILED"; failed=1; }
}

run test_launcher_volume.c -I "$managed/badgeteam__badge-bsp" -I "$root/components/dxx/port"
run test_pad.c -I "$root/components/badge_hid/include" -I "$root/components/dxx/port" \
    -I "$root/components/dxx/shim" -I "$managed/badgeteam__badge-bsp" -I "$managed/badgeteam__hid-host/include" \
    -iquote "$managed/espressif__usb_host_hid/include" -I "$managed/espressif__usb_host_hid/include"
exit $failed
