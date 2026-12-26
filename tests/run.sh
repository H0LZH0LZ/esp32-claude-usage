#!/usr/bin/env bash
# Prüft den Zeichencode am PC, ohne Board (braucht nur g++ oder clang++).
set -euo pipefail
cd "$(dirname "$0")/.."
out="$(mktemp -d)"; trap 'rm -rf "$out"' EXIT
"${CXX:-g++}" -std=c++17 -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover \
  -o "$out/test" tests/test_usage.cpp src/usage/*.cpp
"$out/test"
