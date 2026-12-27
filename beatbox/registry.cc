// The few functions the beatbox's instruments ask of the rest of pajupilli, which is not built here (instruments.cc,
// director.cc and with them every other instrument): the same answers for the instruments in this toy.
#include <cmath>
#include <cstring>

#include "../src/instrument.h"
#include "../src/director.h"
#include "../src/levels_data.h"
#include "../src/room.h"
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
}  // namespace

const Instrument* toyInstrument(const char* name) {
  for (const Instrument& i : kOwn)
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
