// Writes reednotes_data.h: how the clarinet's and the saxophones' lips and breath are set note by note, as pajupilli found them
// (src/calibrate.cc), which takes 40 s and more for each instrument: too long for a page. It reads pajupilli's own stored calibrations:
// play each instrument once with pajupilli, and find its file with
//   strace -f -e trace=openat ./pajupilli -play FILE.mid -room dry -o OUT.wav 2>&1 | grep -o '[^"]*cal-[0-9a-f]*.bin'
// g++ -O1 -std=c++17 -o build/reednotes reednotes.cc && build/reednotes clarinet FILE alto-sax FILE ... > reednotes_data.h
#include <cstdio>
#include <memory>

#include "../src/calibrate.h"

using namespace pajupilli;
int main(int argc, char** argv) {
  std::puts("// The reeds' notes as calibrated: lips (cover, coverLo, coverHi), dynamics' ends, breath, the lips' damping, and how a start is off (cents)\n"
            "// and what the ear's correction then moves it, at five dynamics. Written by reednotes.cc.\n#pragma once\nnamespace swing {\n"
            "struct ReedRow { const char* name; int key; bool ok; double cal[7]; float off[5], slope[5]; };\nconstexpr ReedRow kReedRows[] = {");
  for (int a = 1; a + 1 < argc; a += 2) {
    auto c = std::make_unique<Calibration>();
    FILE* f = std::fopen(argv[a + 1], "rb");
    const bool all = f && std::fread(c.get(), sizeof *c, 1, f) == 1 && std::fgetc(f) == EOF;  // (another size: another layout)
    if (f) std::fclose(f);
    if (!all) { std::fprintf(stderr, "%s: %s is not a calibration of this layout\n", argv[a], argv[a + 1]); return 1; }
    int n = 0, bad = 0;
    for (int k = 0; k < 128; ++k) {
      if (!c->ok[k] && c->cover[k] == 1 && c->press[k] == 1) continue;  // (not its note)
      ++n, bad += !c->ok[k];
      std::printf("    {\"%s\", %d, %s, {%.6g, %.6g, %.6g, %.4g, %.4g, %.6g, %.6g}, {", argv[a], k, c->ok[k] ? "true" : "false", c->cover[k], c->coverLo[k],
                  c->coverHi[k], c->dynLo[k], c->dynHi[k], c->press[k], c->damp[k]);
      for (int i = 0; i < 5; ++i) std::printf("%s%.4gf", i ? ", " : "", double(c->off[k][i]) + 0.0 == 0 ? 0.0 : c->off[k][i]);
      std::printf("}, {");
      for (int i = 0; i < 5; ++i) std::printf("%s%.4gf", i ? ", " : "", c->earSlope[k][i]);
      std::puts("}},");
    }
    std::fprintf(stderr, "%s: %d notes, %d not ok\n", argv[a], n, bad);
  }
  std::puts("};\n}  // namespace swing");
}
