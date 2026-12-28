#!/bin/bash
# Builds the beatbox: engine.wasm from pajupilli's sources and the one-file page index.html. Needs Emscripten
# (~/emsdk). JOBS=n compiles n files at once (1).
# Dependencies go only from here to pajupilli (../src), never the other way: see README.md.
set -e
cd "$(dirname "$0")"
[ -n "$(command -v em++)" ] || . "${EMSDK_DIR:-$HOME/emsdk}/emsdk_env.sh" > /dev/null 2>&1
SRC="lead drummachine ebass tube performer bore compass guitaramp guitar basstune bassspec bassspeaker heard kicklength knobride maqam vibwheel kick membrane singer guitarinst gtrtune handplan jazzplan riffplan tonewheel rotary flute player"
FLAGS="-O3 -msimd128 -ffast-math -fno-finite-math-only -std=c++17 -fno-exceptions -Wall -Wextra -include portability.h"
mkdir -p build
one() { [ "$2" -nt "$1" ] && [ -z "$(find ../src -maxdepth 1 -name '*.h' -newer "$2" -print -quit)" ] && [ -z "$(find . -maxdepth 1 -name '*.h' -newer "$2" -print -quit)" ] || { echo "$1"; em++ $FLAGS -c "$1" -o "$2"; }; }
export -f one; export FLAGS
{ for f in $SRC; do echo "../src/$f.cc build/$f.o"; done; echo "registry.cc build/registry.o"; echo "engine.cc build/engine.o"; } | xargs -P "${JOBS:-1}" -L 1 bash -c 'one "$0" "$1"'
em++ -O3 -msimd128 build/*.o -o build/engine.wasm --no-entry -sSTANDALONE_WASM -sALLOW_MEMORY_GROWTH -sINITIAL_MEMORY=32MB -sSTACK_SIZE=1MB -sFILESYSTEM=0
[ -f page.html ] && python3 -I pack.py
ls -l build/engine.wasm
