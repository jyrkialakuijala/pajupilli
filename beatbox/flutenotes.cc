// Writes flutenotes_data.h: the flute's and the alto flute's notes as pajupilli finds them (src/calibrate.cc), which takes too long for a page.
// Needs pajupilli's own objects:
// g++ -O2 -std=c++17 -o build/flutenotes flutenotes.cc $(ls ../build/fast/*.o | grep -v /main.o) ../build/libpuhuja.a -lasound -lz -pthread -Wl,-z,muldefs && build/flutenotes > flutenotes_data.h
#include <cstdio>

#include "../src/calibrate.h"
#include "../src/instrument.h"

using namespace pajupilli;
int main() {
  std::puts("// The flutes' notes: fingering, register and the calibrated lips, breath and jet (cover, coverLo, coverHi, dynLo, dynHi, press, jet, jetSoft).\n// Written by flutenotes.cc.\n#pragma once\nnamespace beatbox {\nstruct FluteRow { int midi; const char* holes; int harmonic; double cal[8]; };");
  for (const char* name : {"flute", "alto"}) {
    const Instrument* in = findInstrument(name);
    if (!in) return 1;
    const Calibration c = calibrate(*in, 440, nullptr);
    std::printf("constexpr FluteRow k%sRows[] = {\n", name[0] == 'f' ? "Flute" : "Alto");
    for (int k = in->lo + in->transpose; k <= in->hi + in->transpose; ++k)
      if (const NoteInfo* n = noteInfo(*in, k); n && n->holes && c.ok[k]) std::printf("    {%d, \"%s\", %d, {%.5g, %.5g, %.6g, %.4g, %.4g, %.5g, %.5g, %.5g}},\n", k, n->holes, n->harmonic, c.cover[k], c.coverLo[k], c.coverHi[k], c.dynLo[k], c.dynHi[k], c.press[k], c.jet[k], c.jetSoft[k]);
      else std::fprintf(stderr, "%s %d: none\n", name, k);
    std::puts("};");
  }
  std::puts("}  // namespace beatbox");
}
