// The few functions the flute and the bowed contrabass ask of the rest of pajupilli, which is not built here (instruments.cc,
// director.cc and with them every other instrument): the same answers for these two.
#include <cmath>
#include <cstring>

#include "../src/director.h"
#include "../src/levels_data.h"
#include "../src/organ.h"
#include "../src/plate.h"
#include "../src/slurs.h"
#include "flutenotes_data.h"
#include "registry.h"

namespace pajupilli {
namespace {
NoteInfo gString[128];
const Design kStringDesign = {nullptr, 0, nullptr, 0, gString, 0, 0, false, nullptr, 0, {}, {}};
const Instrument kFluteOne = {"flute", 0, 59, 96, 1.0, 1.0, 1.0, 48000, 633.3, false, true, 0, 1.0};  // (src/instruments.cc)
const Instrument kContra = {"contrabass", 0, 28, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kStringDesign, "bass"};  // (src/bassinst.cc)
}  // namespace

const Instrument& fluteInstrument() { return kFluteOne; }
const Instrument& contrabassInstrument() { return kContra; }
Calibration fluteCalibration() {
  Calibration c;
  for (const FluteRow& r : kFluteRows) {
    const int k = r.midi;
    c.cover[k] = r.cal[0], c.coverLo[k] = r.cal[1], c.coverHi[k] = r.cal[2], c.dynLo[k] = r.cal[3], c.dynHi[k] = r.cal[4];
    c.press[k] = r.cal[5], c.jet[k] = r.cal[6], c.jetSoft[k] = r.cal[7], c.ok[k] = true;
  }
  return c;
}

const NoteInfo* noteInfo(const Instrument& inst, int midi) {
  if (inst.design) return midi >= inst.lo && midi <= inst.hi ? &inst.design->notes[midi - inst.lo] : nullptr;
  static const auto* table = [] {
    auto* t = new NoteInfo[128];
    for (const FluteRow& r : kFluteRows) t[r.midi].holes = r.note.holes, t[r.midi].harmonic = r.note.harmonic;
    return t;
  }();
  return midi >= inst.lo && midi <= inst.hi && table[midi].holes ? &table[midi] : nullptr;
}
const NoteInfo* noteInfo(const Instrument& inst, int midi, int k) { return k == 0 ? noteInfo(inst, midi) : nullptr; }
double noteFrequency(int midi, double a4) { return a4 * std::exp2((midi - 69) / 12.0); }
double levelTrim(const Instrument& inst) {
  for (const LevelTrim& t : kLevelTrims)
    if (std::strcmp(t.name, inst.name) == 0) return std::pow(10.0, t.db / 20);
  return 1;
}
const char* calibName(const char* inst) { return inst; }
bool bowsShortKeys() { return false; }
bool& jazzPiece() { static bool no = false; return no; }
bool& ampedPiece() { static bool no = false; return no; }
bool& folkPiece() { static bool no = false; return no; }
double temperamentCentsOf(OrganTemperament, int) { return 0; }  // (a Baroque piece's, never here)
bool loadBuildCache(const char*, const std::string&, std::string*) { return false; }  // (no disk)
void storeBuildCache(const char*, const std::string&, const std::string&) {}
bool slurGesture(const char*, int, int, double, SlurGesture*, double, bool) { return false; }  // (its practised slurs, 2.7 MB: the notes here are single)
int& pieceEra() { static int none = 0; return none; }
}  // namespace pajupilli

// WebAssembly has no fused multiply-add, and the C library's exact one in software took 40 % of the contrabass's time: the plain
// product and sum, another rounding of the last bit.
extern "C" float fmaf(float a, float b, float c) { return a * b + c; }
