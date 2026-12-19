#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
D=$(mktemp -d)
trap 'rm -rf "$D"' EXIT
g++ -std=c++17 -O1 -g -fsanitize=address,undefined -no-pie -Wall -Wextra -Wno-unused-variable tests/test.cpp -o "$D/test"
ffmpeg -loglevel error -f lavfi -i testsrc2=size=1280x720:rate=30:duration=12 -threads 4 -c:v libx264 -preset ultrafast -pix_fmt yuv420p -bf 0 -g 30 -x264-params aud=1:repeat-headers=1:scenecut=0 -f h264 "$D/game.h264"
ffmpeg -v error -i media/1280x720-30.clock -map 0:v:0 -vframes 60 -c copy -f h264 "$D/1280x720-30.h264"
"$D/test" "$D/game.h264" "$D/1280x720-30.h264" "$D/out.h264"
for f in "$D/game.h264" "$D/out.h264" "$D/1280x720-30.h264"; do
  ffmpeg -v error -xerror -i "$f" -f framemd5 - > "$D/$(basename "$f").md5"
done
python3 - "$D" <<'PY'
import sys, pathlib
def frames(name):
    return [x.split()[-1] for x in (pathlib.Path(sys.argv[1])/name).read_text().splitlines() if not x.startswith("#")]
g,o,h=map(frames,["game.h264.md5","out.h264.md5","1280x720-30.h264.md5"])
assert len(o)==360 and len(h)==60
assert o==g[:30]+h+h[:30]+g[30:210]+g[300:], next((i for i,(x,y) in enumerate(zip(o,g[:30]+h+h[:30]+g[30:210]+g[300:])) if x!=y),None)
print("PASS: every decoded frame matches the source, looped caption or return cut")
PY
