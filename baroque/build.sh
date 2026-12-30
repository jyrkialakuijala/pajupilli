#!/bin/bash
# Builds the Baroque ensemble's page: build/engine.js and engine.wasm from pajupilli's file player with its instruments, and index.html, one file.
# Needs Emscripten (~/emsdk). JOBS=n compiles n files at once (1). LINK=-O1: a quicker link for trying things. Only what has changed is compiled again (by its headers: -MMD).
# Dependencies go only from here to pajupilli (../src), never the other way.
set -e
cd "$(dirname "$0")"
[ -n "$(command -v em++)" ] || . "${EMSDK_DIR:-$HOME/emsdk}/emsdk_env.sh" > /dev/null 2>&1
export OUT=build/wasm
export FLAGS="-O3 -msimd128 -ffast-math -fno-finite-math-only -std=c++17 -fwasm-exceptions -w -Wno-c++11-narrowing -include portability.h -Ishims -I. -I../src"
mkdir -p $OUT
python3 -I stream.py
one() {
  local src=$1 o=$OUT/$2.o more=""
  [ "$2" = calibrate ] && more="-Dcalibrate=calibrateAnew"
  if [ -f "$o" ] && [ -f "${o%.o}.d" ]; then
    local newer=0 dep
    for dep in $(sed -e 's/^[^:]*: *//' -e 's/\\$//' "${o%.o}.d"); do [ "$dep" -nt "$o" ] && { newer=1; break; }; done
    [ $newer = 0 ] && return 0
  fi
  echo "$2"; em++ $FLAGS $more -MMD -c "$src" -o "$o.new" -MF "${o%.o}.d" && mv "$o.new" "$o"
}
export -f one
# (not the program itself, live playing, or the singers' speech synthesizer: a singer's part is played by an instrument)
{ for f in ../src/*.cc; do n=$(basename $f .cc); case $n in main|live|midifile) ;; *) echo "$f $n";; esac; done
  echo "build/midifile_stream.cc midifile"; echo "engine.cc engine"; echo "calibrations.cc calibrations"; } | xargs -P "${JOBS:-1}" -L 1 bash -c 'one "$0" "$1"'
em++ ${LINK:--O3} -msimd128 -fwasm-exceptions $OUT/*.o -o build/engine.js -sMODULARIZE -sEXPORT_NAME=PajupilliBaroque -sENVIRONMENT=worker,node \
  -sALLOW_MEMORY_GROWTH -sMAXIMUM_MEMORY=4GB -sINITIAL_MEMORY=64MB -sSTACK_SIZE=4MB -sERROR_ON_UNDEFINED_SYMBOLS=0 -Wno-undefined -Wno-js-compiler -Wl,--gc-sections \
  -sEXPORTED_RUNTIME_METHODS=FS,ENV,ccall -sINCOMING_MODULE_JS_API=wasmBinary,instantiateWasm,preRun,print,printErr,onAbort,noInitialRun
[ -f page.html ] && python3 -I pack.py
ls -l build/engine.js build/engine.wasm
