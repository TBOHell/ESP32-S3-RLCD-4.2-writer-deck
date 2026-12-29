#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
# Runs every suite, or only the ones named.
[ $# -gt 0 ] || set -- editor layout storage stress navigation recovery input keymap menu session iteration unicode texts panel
for test; do
  "${CXX:-c++}" -std=c++17 -O1 -Wall -Wextra -fsanitize=undefined -fno-sanitize-recover=all "$test.cpp" -o "$out/$test"
  "$out/$test"
  echo "$test passed"
done
