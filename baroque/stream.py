#!/usr/bin/env python3
"""Writes build/midifile_stream.cc: ../src/midifile.cc with the few lines changed that a page needs otherwise. The song is rendered on the
caller's thread and every block handed over as it is ready (baroqueBlock), instead of all of it kept and written to a file. Every line changed must
be there exactly once, or the build stops: then src/midifile.cc has moved on, and this file is to follow."""
import pathlib, sys
here = pathlib.Path(__file__).resolve().parent
text = (here / "../src/midifile.cc").read_text()
CHANGES = [
    # (one block's room only: the whole song would be 23 MB a minute in every worker)
    ("std::vector<float> all(2 * framesMax, 0.0f);", "std::vector<float> all(2 * kBlock, 0.0f);"),
    ("float* o = &all[2 * n];", "float* o = &all[0];"),
    ("ready.store(n + kBlock, std::memory_order_release);",
     "ready.store(n + kBlock, std::memory_order_release);\n      baroqueBlock(kBlock);"),
    # (each part by itself, after its fader: the page mixes)
    ("        for (int j = 0; j < kBlock; ++j) {\n          const float gj = g0 + dg * float(j + 1);",
     "        baroquePart(ch, p.l.data(), p.r.data(), g0, dg, kBlock);\n        for (int j = 0; j < kBlock; ++j) {\n          const float gj = g0 + dg * float(j + 1);"),
    ("std::thread renderer(renderSong);",
     "for (const Event& e : song.ev)\n"
     "    if (((e.status & 0xf0) == 0x80 || (e.status & 0xf0) == 0x90) && !e.skip)\n"
     "      baroqueNote(e.t + e.ahead - startT, e.status & 15, e.a, (e.status & 0xf0) == 0x90 ? e.b : 0, double(e.tick) / song.div);\n"
     "  baroqueReady(double(total.load()) / kRate);\n"
     "  renderSong();\n  return 0;\n  std::thread renderer(renderSong);"),
]
for old, new in CHANGES:
    if text.count(old) != 1:
        sys.exit(f"stream.py: {text.count(old)} times in src/midifile.cc, not once: {old}")
    text = text.replace(old, new)
head = '#include "engine.h"\n#line 1 "../src/midifile.cc"\n'
out = here / "build/midifile_stream.cc"
if not out.exists() or out.read_text() != head + text:
    out.write_text(head + text)
