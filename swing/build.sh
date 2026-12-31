#!/bin/bash
# Builds the swing band: engine.wasm from engine.cc and pajupilli's reeds, bass, guitar and drums, and the one-file page index.html. Needs
# Emscripten (~/emsdk). JOBS=n compiles n files at once (1). ./build.sh native: build/render instead, which plays to a file (render.cc).
# Dependencies go only from here to pajupilli (../src), never the other way: see README.md.
set -e
cd "$(dirname "$0")"
SRC="hornplayer horn brass reedplayer reed tube bore designs slurs performer vibwheel popmode maqam heard band stops bass bassinst bassbody bowing bodymodes guitar guitarinst jazzguitar jazzplan gtrtune guitaramp compass saxwall bassspeaker hihat hihatinst plate brush kick membrane kicklength knobride room singer"
COMMON="-O3 -ffast-math -fno-finite-math-only -std=c++17 -Wall -Wextra"
if [ "$1" = native ]; then
  export OUT=build/native CXX="g++" FLAGS="$COMMON -march=native"; MAIN="render crier cry"
else
  [ -n "$(command -v em++)" ] || . "${EMSDK_DIR:-$HOME/emsdk}/emsdk_env.sh" > /dev/null 2>&1
  export OUT=build/wasm CXX="em++" FLAGS="$COMMON -msimd128 -fno-exceptions -include portability.h"; MAIN=""
fi
mkdir -p $OUT
one() { [ "$2" -nt "$1" ] && [ -z "$(find ../src portability.h $(case "$1" in ../src/*) ;; *) echo . ;; esac) -maxdepth 1 -name '*.h' -newer "$2" -print -quit)" ] || { echo "$1"; $CXX $FLAGS -c "$1" -o "$2"; }; }
export -f one
{ for f in $SRC; do [ -f "../src/$f.cc" ] && echo "../src/$f.cc $OUT/$f.o"; done; for f in registry engine $MAIN; do echo "$f.cc $OUT/$f.o"; done; } | xargs -P "${JOBS:-1}" -L 1 bash -c 'one "$0" "$1"'
# The shouters' speech (cry.cc): puhuja's sources with its own flags; all of it again when one of its headers changes.
PUHUJA="block english folds grid lang_arabic lang_bantu lang_et lang_hindi lang_iberian lang_ja lang_la lang_russian lang_westafrican lang_zh langreader larynx line prosody puhuja string tract"
mkdir -p $OUT/puhuja
said() { [ "$2" -nt "$1" ] && [ -z "$(find ../src/puhuja portability.h -maxdepth 1 \( -name '*.h' -o -name '*.inc' \) -newer "$2" -print -quit)" ] || { echo "$1"; $CXX $FLAGS -fno-fast-math -fno-math-errno -fno-signed-zeros -fno-trapping-math -ffp-contract=off -w -c "$1" -o "$2"; }; }
export -f said
for f in $PUHUJA; do echo "../src/puhuja/$f.cc $OUT/puhuja/$f.o"; done | xargs -P "${JOBS:-1}" -L 1 bash -c 'said "$0" "$1"'
if [ "$1" = native ]; then g++ $OUT/*.o $OUT/puhuja/*.o -o build/render -pthread; ls -l build/render; exit; fi
for f in crier cry; do one $f.cc $OUT/puhuja/$f.o; done
em++ -O3 -msimd128 $OUT/puhuja/*.o -o build/crier.wasm --no-entry -sSTANDALONE_WASM -sALLOW_MEMORY_GROWTH -sINITIAL_MEMORY=64MB -sSTACK_SIZE=1MB -sFILESYSTEM=0
em++ -O3 -msimd128 $OUT/*.o -o build/engine.wasm --no-entry -sSTANDALONE_WASM -sALLOW_MEMORY_GROWTH -sINITIAL_MEMORY=64MB -sSTACK_SIZE=1MB -sFILESYSTEM=0
[ -f page.html ] && python3 -I pack.py
ls -l build/engine.wasm
