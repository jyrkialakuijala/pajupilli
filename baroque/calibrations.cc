// The winds' calibrations. Pajupilli learns one when an instrument is first played, seconds to minutes of work, and keeps it on the disk; here they
// come with the page (calibrations.py, one file for each wind in /cal). src/calibrate.cc is built with its `calibrate` named `calibrateAnew`.
#include "../src/calibrate.h"

#include <cstdio>
#include <string>

namespace pajupilli {
Calibration calibrateAnew(const Instrument& inst, double a4, FILE* log, int lo, int hi);

Calibration calibrate(const Instrument& inst, double a4, FILE* log, int lo, int hi) {
  if (lo < 0 && hi < 0 && a4 == 440 && !inst.oneVoice() && !inst.circuit())
    if (FILE* f = std::fopen(("/cal/" + std::string(inst.name) + ".bin").c_str(), "rb")) {
      Calibration cal;
      const bool whole = std::fread(&cal, sizeof cal, 1, f) == 1 && std::fgetc(f) == EOF;
      std::fclose(f);
      if (whole) return cal;
      std::fprintf(stderr, "calibrate: %s: its stored calibration is of another size: learned anew\n", inst.name);
    }
  if (!inst.oneVoice() && !inst.circuit()) std::fprintf(stderr, "calibrate: %s learned anew\n", inst.name);
  return calibrateAnew(inst, a4, log, lo, hi);
}
}  // namespace pajupilli

// src/plate.cc asks which program it is, for the tables it stores on the disk: here is no disk, and nothing to list.
extern "C" int dl_iterate_phdr(int (*)(struct dl_phdr_info*, size_t, void*), void*) { return 0; }

// WebAssembly has no fused multiply-add, and the C library's exact one in software is slow: the plain product and sum.
extern "C" float fmaf(float a, float b, float c) { return a * b + c; }
extern "C" double fma(double a, double b, double c) { return a * b + c; }
