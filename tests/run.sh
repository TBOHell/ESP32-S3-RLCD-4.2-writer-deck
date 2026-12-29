#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
for test in editor layout storage stress navigation recovery input keymap menu session iteration unicode; do
  "${CXX:-c++}" -std=c++17 -O1 -Wall -Wextra -fsanitize=undefined -fno-sanitize-recover=all "$test.cpp" -o "$out/$test"
  "$out/$test"
  echo "$test passed"
done
