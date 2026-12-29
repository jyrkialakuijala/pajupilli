// The few functions the band's instruments ask of the rest of pajupilli, which is not built here (instruments.cc, director.cc and with them
// every other instrument): the same answers for these players, who are a jazz band.
#include <cmath>
#include <cstring>

#include "../src/director.h"
#include "../src/iqa.h"
#include "../src/kittune.h"
#include "../src/levels_data.h"
#include "../src/organ.h"
#include "../src/plate.h"
#include "registry.h"
#include "reednotes_data.h"

namespace pajupilli {
extern const Instrument kDesigned[];  // (src/designs.cc)
extern const int kNumDesigned;
extern const Instrument kBrass[];  // (src/brass.cc)
extern const int kNumBrass;
extern const Instrument kPlucked[];  // (src/bassinst.cc)
extern const int kNumPlucked;

const Instrument* bandInstrument(const char* name) {
  for (int k = 0; k < kNumDesigned; ++k)
    if (std::strcmp(kDesigned[k].name, name) == 0) return &kDesigned[k];
  for (int k = 0; k < kNumPlucked; ++k)
    if (std::strcmp(kPlucked[k].name, name) == 0) return &kPlucked[k];
  for (int k = 0; k < kNumBrass; ++k)
    if (std::strcmp(kBrass[k].name, name) == 0) return &kBrass[k];
  return nullptr;
}

Calibration reedCalibration(const Instrument& in) {
  Calibration c;
  for (const swing::ReedRow& r : swing::kReedRows) {
    if (std::strcmp(r.name, in.name) != 0) continue;
    const int k = r.key;
    c.cover[k] = r.cal[0], c.coverLo[k] = r.cal[1], c.coverHi[k] = r.cal[2], c.dynLo[k] = r.cal[3], c.dynHi[k] = r.cal[4];
    c.press[k] = r.cal[5], c.damp[k] = r.cal[6], c.ok[k] = r.ok;
    for (int i = 0; i < Calibration::kOffs; ++i) c.off[k][i] = r.off[i], c.earSlope[k][i] = r.slope[i];
  }
  if (std::strcmp(in.name, "trumpet") == 0)
    for (const swing::LipRow& r : swing::kLipRows) {
      c.fingering[r.key] = r.fingering, c.contact[r.key] = r.contact, c.lip2[r.key] = r.lip2;
      for (int i = 0; i < Calibration::kCurve; ++i) c.curve[r.key][i] = r.curve[i];
    }
  return c;
}

const NoteInfo* noteInfo(const Instrument& inst, int midi) {
  const int w = midi - inst.transpose;
  if (w < inst.lo || w > inst.hi || !inst.design || !inst.design->notes) return nullptr;
  if (w == 87 && std::strcmp(inst.name, "tenor-sax") == 0) {  // (the fingering of its own that src/instruments.cc gives it)
    static const NoteInfo kDs6 = {"oxxxoxxoxoxxxoxxoxoxoo", 2};
    return &kDs6;
  }
  return &inst.design->notes[w - inst.lo];
}
const NoteInfo* noteInfo(const Instrument& inst, int midi, int k) {
  const NoteInfo* n = noteInfo(inst, midi);
  if (!n || k == 0) return n;
  if (k != 1 || !inst.design->alt) return nullptr;
  const NoteInfo* a = &inst.design->alt[midi - inst.transpose - inst.lo];
  return a->holes ? a : nullptr;
}
double noteFrequency(int midi, double a4) { return a4 * std::exp2((midi - 69) / 12.0); }
double levelTrim(const Instrument& inst) {
  for (const LevelTrim& t : kLevelTrims)
    if (std::strcmp(t.name, inst.name) == 0) return std::pow(10.0, t.db / 20);
  return 1;
}
const char* calibName(const char* inst) { return inst; }
bool& jazzPiece() { static bool yes = true; return yes; }
bool& ampedPiece() { static bool no = false; return no; }
bool& folkPiece() { static bool no = false; return no; }
bool& flamencoPiece() { static bool no = false; return no; }
int& pieceEra() { static int jazz = 4; return jazz; }
bool& tangoPiece() { static bool no = false; return no; }
Iqa& iqaPiece() { static Iqa none; return none; }
bool bowsShortKeys() { return false; }
double pianoTuningCents(int) { return 0; }
double chanterJustCents(const Instrument&, int) { return 0; }  // (a bagpipe's)
double decayRateDbPerSec(const char*, int) { return 0; }       // (src/tails.cc: none known)
// The big band's kit (src/drumkit.cc kPlans, "jazz-kick-22"), a semitone down for the tune's key: the kick on A flat, D flat's fifth.
KitTuning& kitTuning() {
  static KitTuning t = [] {
    KitTuning k;
    k.set = true, k.kick = "jazz-kick-22", k.kickHz = noteFrequency(32, 440), k.kickDamp = 1;
    return k;
  }();
  return t;
}
double temperamentCentsOf(OrganTemperament, int) { return 0; }
}  // namespace pajupilli

#ifdef __EMSCRIPTEN__
// WebAssembly has no fused multiply-add, and the C library's exact one in software is slow: the plain product and sum.
extern "C" float fmaf(float a, float b, float c) { return a * b + c; }
// What the players tell on the console goes nowhere: a page has none.
#include <wasi/api.h>
extern "C" __wasi_errno_t __wasi_fd_write(__wasi_fd_t, const __wasi_ciovec_t* v, size_t n, __wasi_size_t* wrote) {
  *wrote = 0;
  for (size_t k = 0; k < n; ++k) *wrote += __wasi_size_t(v[k].buf_len);
  return 0;
}
#endif

#ifdef __EMSCRIPTEN__
// src/plate.cc asks which program it is, for its stored plates on the disk: there is no disk, and nothing to list.
extern "C" int dl_iterate_phdr(int (*)(struct dl_phdr_info*, size_t, void*), void*) { return 0; }
#endif
