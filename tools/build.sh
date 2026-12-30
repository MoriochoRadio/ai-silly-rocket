#!/bin/sh
# src/game.c -> src/rocket.wasm.js (base64로 담은 WebAssembly). clang과 lld 필요
set -e
cd "$(dirname "$0")/.."
OUT=$(mktemp)
clang --target=wasm32 -O3 -ffast-math -fno-math-errno -nostdlib -ffreestanding -mbulk-memory -Wall -Wno-unused-function -fno-builtin -Wl,--no-entry -Wl,--export-dynamic -Wl,--strip-all -Wl,-z,stack-size=262144 -o "$OUT" src/game.c
printf '// tools/build.sh 가 game.c 에서 만든 파일입니다. 직접 고치지 마세요.\n(typeof globalThis !== "undefined" ? globalThis : self).ROCKET_WASM = "%s";\n' "$(base64 -w0 "$OUT")" > src/rocket.wasm.js
wc -c "$OUT" src/rocket.wasm.js; rm "$OUT"
