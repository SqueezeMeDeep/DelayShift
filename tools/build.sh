#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p bin/64bit
"${ZIG:-zig}" c++ -target x86_64-windows-gnu -std=c++17 -O2 -ffile-prefix-map="$PWD"=. -DNDEBUG -shared -s src/plugin.cpp -o bin/64bit/DelayShift.dll -luser32 -lcomdlg32 -lshell32 -lws2_32 -lbcrypt
rm -f bin/64bit/DelayShift.lib bin/64bit/plugin.lib
