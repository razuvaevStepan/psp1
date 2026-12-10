#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
${CC:-cc} -std=c99 -O2 -Wall -Wextra -Werror -I"$ROOT/include" "$ROOT/src/core.c" "$ROOT/tests/test_core.c" -lm -o "$TMP/test_core"
cd "$TMP"
./test_core
