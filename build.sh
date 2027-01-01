#!/bin/bash
# Compiles the engine to minifish.wasm. Needs Node and an LLVM 19 or
# later with the WebAssembly target, such as Homebrew's: brew install llvm
set -eu -o pipefail
cd "$(dirname "$0")"

LLVM=${LLVM:-/opt/homebrew/opt/llvm/bin}
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT

# __APPLE__ picks the min/max macros that accept a 32-bit size_t.
FLAGS=(--target=wasm32 -O3 -std=gnu11 -nostdlibinc -isystem wasm/include -Isrc --embed-dir=src
  -msimd128 -mbulk-memory -mnontrapping-fptoint -fno-strict-aliasing -fno-builtin-{printf,sprintf,fprintf} -fvisibility=hidden
  -DNDEBUG -DMINIMAL -DUSE_POPCNT -DNO_PREFETCH -D__APPLE__
  -DINCBIN_HDR "-DINCBIN(name,file)=extern const unsigned char gEmbeddedNNUEData[]; extern const unsigned int gEmbeddedNNUESize")

for f in src/*.c wasm/*.c; do
  [ "$f" = src/magic-plain.c ] && continue   # included by bitboard.c
  extra=(); [ "$f" = wasm/libc.c ] && extra=(-fno-builtin)
  "$LLVM/clang" "${FLAGS[@]}" ${extra[@]+"${extra[@]}"} -emit-llvm -c "$f" -o "$OUT/$(basename "$f" .c)-$(dirname "$f").bc"
done
"$LLVM/llvm-link" "$OUT"/*.bc -o "$OUT/all.bc"
"$LLVM/opt" -passes='internalize,default<O3>' "$OUT/all.bc" -o "$OUT/engine.bc"
"$LLVM/llc" -O3 -filetype=obj "$OUT/engine.bc" -o "$OUT/engine.o"
node link.mjs "$OUT/engine.o" minifish.wasm
ls -l minifish.wasm
