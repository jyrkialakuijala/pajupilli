# Pajupilli beatbox

A beat toy in one web page: three drum kits (PJ808, PJ909 and Electronic: pajupilli's
`analog-kit`, `PJ909` and `electronic-kit`), six basses and nine synths, all pajupilli's own models built to
WebAssembly, with sixteen styles, feel knobs (laid back, energy, human) and variations that go round in eight bars.

## Dependencies: only from here to pajupilli

The beatbox uses pajupilli; pajupilli does not know the beatbox. Keep it so:

- Files here may include and compile pajupilli's `../src`.
- Nothing outside this directory (`src/`, `tools/`, the Makefile, the tests) may include, build, call or need anything in it. Pajupilli
  builds and passes its tests with this directory deleted.
- What the beatbox needs otherwise than pajupilli has it is made here (`registry.cc`, `portability.h`), not by a change in `../src` for
  the beatbox's sake.
- So a change in `../src` can break the beatbox without pajupilli's tests noticing: after one, build and check it here.

## Files

- `engine.cc`: the sequencer, the feel and the variations. `registry.cc`: what the instruments ask of the rest of pajupilli.
- `page.html`: the page. `./build.sh` (Emscripten; `JOBS=n`) makes `build/engine.wasm` and packs both into `index.html`, one file that
  runs from a disk or a server.
- `node check.mjs`: every sound; `node feel.mjs [knobs|variations]`: the feel, measured; `node vary.mjs`: the variations, bar by bar.
- On claude.ai a WAV is saved inside a zip: its downloads take no `.wav`.
