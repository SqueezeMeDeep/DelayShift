#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
temp=$(mktemp -d)
trap 'rm -rf "$temp"' EXIT
for name in reliability countdown; do
    g++ -std=c++17 -O2 "tests/$name.cpp" -o "$temp/$name"
    "$temp/$name"
done
g++ -std=c++17 -O2 tests/installer.cpp -o "$temp/setup"
(cd "$temp" && ./setup)
python3 tests/edits.py
python3 tests/startup.py
python3 tests/group.py
python3 tests/automatic.py
python3 tests/regressions.py
bash tests/run.sh
python3 tests/media.py "${1:-all}"
if [[ -n "${CHROMIUM:-}" ]]; then python3 tests/dock.py "$CHROMIUM"; fi
