// The few functions the beatbox's instruments ask of the rest of pajupilli, which is not built here (instruments.cc,
// director.cc and with them every other instrument): the same answers for the instruments in this toy.
#include <cmath>
#include <cstring>

#include "../src/instrument.h"
#include "../src/director.h"
#include "../src/levels_data.h"
#include "../src/room.h"
#include "../src/calibrate.h"
#include "../src/organ.h"
#include "../src/slurs.h"
#include "flutenotes_data.h"
#include "registry.h"

namespace pajupilli {

extern const Instrument kLeads[];  // (src/lead.cc)
extern const int kNumLeads;

namespace {
NoteInfo gNotes[128];
const Design kNoDesign = {nullptr, 0, nullptr, 0, gNotes, 0, 0, false, nullptr, 0, {}, {}};
// (as in src/bassinst.cc kPlucked)
const Instrument kOwn[] = {
    {"electric-bass", 0, 24, 72, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kNoDesign, "bass"},
    {"pick-bass", 0, 24, 72, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kNoDesign, "bass"},
    {"slap-bass-1", 0, 24, 72, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kNoDesign, "bass"},
    {"distortion-guitar", 0, 28, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kNoDesign, "guitar"},
    {"rock-organ", 0, 24, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kNoDesign, "tonewheel"},
    {"analog-kit", 0, 35, 75, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kNoDesign, "drum"},
    {"PJ909", 0, 35, 75, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kNoDesign, "drum"},
    {"electronic-kit", 0, 36, 52, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kNoDesign, "drum"},
};
const Instrument kFlutes[] = {  // (as in src/instruments.cc)
    {"flute", 0, 59, 96, 1.0, 1.0, 1.0, 48000, 633.3, false, true, 0, 1.0},
    {"alto", -5, 60, 93, 1.3348, 1.37, 1.1553, 36000, 600.4, false, false, 15, 1.4},
};
template <class F> void rowsOf(const Instrument& in, const F& f) {
  if (&in == &kFlutes[0]) for (const beatbox::FluteRow& r : beatbox::kFluteRows) f(r);
  if (&in == &kFlutes[1]) for (const beatbox::FluteRow& r : beatbox::kAltoRows) f(r);
}
}  // namespace

Calibration toyCalibration(const Instrument& in) {
  Calibration c;
  rowsOf(in, [&](const beatbox::FluteRow& r) {
    const int k = r.midi;
    c.cover[k] = r.cal[0], c.coverLo[k] = r.cal[1], c.coverHi[k] = r.cal[2], c.dynLo[k] = r.cal[3], c.dynHi[k] = r.cal[4];
    c.press[k] = r.cal[5], c.jet[k] = r.cal[6], c.jetSoft[k] = r.cal[7], c.ok[k] = true;
  });
  return c;
}
const char* calibName(const char* inst) { return inst; }
bool& folkPiece() { static bool no = false; return no; }
int& pieceEra() { static int none = 0; return none; }
double temperamentCentsOf(OrganTemperament, int) { return 0; }
bool slurGesture(const char*, int, int, double, SlurGesture*, double, bool) { return false; }  // (the practised slurs, 2.7 MB: without them)

const Instrument* toyInstrument(const char* name) {
  for (const Instrument& i : kOwn)
    if (std::strcmp(i.name, name) == 0) return &i;
  for (const Instrument& i : kFlutes)
    if (std::strcmp(i.name, name) == 0) return &i;
  for (int k = 0; k < kNumLeads; ++k)
    if (std::strcmp(kLeads[k].name, name) == 0) return &kLeads[k];
  return nullptr;
}

double levelTrim(const Instrument& inst) {
  for (const LevelTrim& t : kLevelTrims)
    if (std::strcmp(t.name, inst.name) == 0) return std::pow(10.0, t.db / 20);
  return 1;
}

const NoteInfo* noteInfo(const Instrument& inst, int midi) {
  if (&inst == &kFlutes[0] || &inst == &kFlutes[1]) {
    static const auto* table = [] {
      auto* t = new NoteInfo[2][128]();
      for (int i = 0; i < 2; ++i) rowsOf(kFlutes[i], [&](const beatbox::FluteRow& r) { t[i][r.midi].holes = r.holes, t[i][r.midi].harmonic = r.harmonic; });
      return t;
    }();
    return midi >= 0 && midi < 128 && table[&inst - kFlutes][midi].holes ? &table[&inst - kFlutes][midi] : nullptr;
  }
  const int w = midi - inst.transpose;
  return w >= inst.lo && w <= inst.hi && inst.design ? &inst.design->notes[w - inst.lo] : nullptr;
}
const NoteInfo* noteInfo(const Instrument& inst, int midi, int k) { return k == 0 ? noteInfo(inst, midi) : nullptr; }
double noteFrequency(int midi, double a4) { return a4 * std::exp2((midi - 69) / 12.0); }

bool& flamencoPiece() { static bool no = false; return no; }
const RoomSpec* findRoom(const std::string&) { return nullptr; }  // (the organ keeps to its own room)
bool& jazzPiece() { static bool no = false; return no; }
double noteLead(const Instrument&) { return 0; }
bool noteLeadsApplied() { return false; }

}  // namespace pajupilli

#ifdef __EMSCRIPTEN__
// What pajupilli's players tell on the console (a trill key taken) goes nowhere: a page has none, and an empty stand-in for it there leaves
// the count of written bytes unset, which the C library then reads.
#include <wasi/api.h>
extern "C" __wasi_errno_t __wasi_fd_write(__wasi_fd_t, const __wasi_ciovec_t* v, size_t n, __wasi_size_t* wrote) {
  *wrote = 0;
  for (size_t k = 0; k < n; ++k) *wrote += __wasi_size_t(v[k].buf_len);
  return 0;
}
#endif
