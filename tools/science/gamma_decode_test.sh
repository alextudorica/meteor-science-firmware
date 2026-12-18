#!/bin/sh
# Test the science gamma table and the `gamma decode` reply on the build host.
#
# Usage: tools/science/gamma_decode_test.sh [pedestal]
# Compiles src/hal/hisi/v3_science_gamma.h (the code the camera runs) with the
# host compiler, checks that the decode table is the exact inverse of the table
# the ISP is given, and prints the reply the control server sends for
# `gamma decode` at that pedestal (default 240).

set -eu

root=$(cd "$(dirname "$0")/../.." && pwd)
out=$(mktemp)
trap 'rm -f "$out"' EXIT

${HOSTCC:-cc} -std=gnu11 -O2 -Wall -Wextra -o "$out" \
    -I "$root/src/hal/hisi" "$root/tools/science/gamma_decode_test.c" -lm
"$out" "${1:-240}"
