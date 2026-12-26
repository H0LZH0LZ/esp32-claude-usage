#!/usr/bin/env bash
# Prüft den Zeichencode am PC, ohne Board (braucht nur g++ oder clang++).
set -euo pipefail
cd "$(dirname "$0")/.."
out="$(mktemp -d)"; trap 'rm -rf "$out"' EXIT
"${CXX:-g++}" -std=c++17 -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover \
  -o "$out/test" tests/test_usage.cpp src/usage/*.cpp
"$out/test"

# Zeitplan der eigenen Abfrage
"${CXX:-g++}" -std=c++17 -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover \
  -o "$out/plan" tests/test_plan.cpp
"$out/plan"

# Lesen der Werte mit ArduinoJson, sofern PlatformIO die Bibliothek schon geladen hat
aj="$(ls -d .pio/libdeps/*/ArduinoJson/src 2>/dev/null | head -1 || true)"
if [ -n "$aj" ]; then
  "${CXX:-g++}" -std=c++17 -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover \
    -Wno-maybe-uninitialized -Itests/feed -isystem "$aj" -o "$out/feed" tests/test_feed.cpp src/feed.cpp
  "$out/feed"
else
  echo "ArduinoJson fehlt (erst pio run), Test für das Lesen der Werte übersprungen"
fi
