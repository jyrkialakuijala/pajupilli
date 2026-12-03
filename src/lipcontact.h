// The brass's steadier lips (brass/mgr/plan.md, 2026-12-02), off by default: the lips' soft contact
// (PJ_LIPCONTACT, PJ_LIPCONTACTZ: src/horn.cc), the inward lip mode's share falling with the dynamics
// (PJ_LIP2_DYN: src/hornplayer.cc), each the instrument's own (PJ_LIPCONTACT_MUTED_TRUMPET) over the
// general (PJ_LIPCONTACT). PJ_BRASS_STEADY=1 sets them as measured best per instrument (kSteadyLips), and
// the player's quiet restart and soft breath start (PJ_BRASS_QUIET 4, PJ_BRASS_BREATHFIX 2); a knob
// set still wins, for an A/B of one part. The players' practised tables have their own rows for the
// contact ("NAME+contact": velgain_contact.h, slur_data.h), read only while it is on.
#pragma once

#include <cctype>
#include <cstring>
#include <string>

#include "instrument.h"
#include "knob.h"

namespace pajupilli {

inline bool brassSteady() {
  static const bool on = knob("PJ_BRASS_STEADY", 0) > 0;
  return on;
}

// PJ_BRASS_STEADY's lips (num's setting P1, round 3). Not the trumpet: its contact slowed the held
// settle (median 63 -> 133 ms; z 0.3-1 all over 80 ms but z 0.3, which put 2 notes in a wrong regime),
// and the share alone moved the approved breaths (the second by -3.4 dB). Not a section's seats
// (Instrument::plainLips). The trombone keeps z 0.75 throughout: lighter up to mezzo-forte
// (PJ_LIPCONTACTZ_SOFT 0.5) brought its held settle to 143 ms but its repeated notes apart by up to
// 7 dB (two amplitudes, the lips closing or not: what the damping had removed); 0.6-0.7, 151-153 ms.
struct SteadyLips {
  const char* inst;
  double contact, contactZ, lip2Dyn, contactZSoft;
};
constexpr SteadyLips kSteadyLips[] = {
    {"trumpet", 0, 1, 0},     {"muted-trumpet", 4, 0.5, 0}, {"trombone", 4, 0.75, 0},
    {"horn", 4, 1, 0},        {"tuba", 8, 1, 0},
};

inline double lipContactKnob(const char* inst, const char* k, double def, bool steady = true) {
  if (inst && steady && brassSteady())
    for (const SteadyLips& s : kSteadyLips)
      if (std::strcmp(s.inst, inst) == 0)
        def = !std::strcmp(k, "PJ_LIPCONTACT") ? s.contact : !std::strcmp(k, "PJ_LIPCONTACTZ") ? s.contactZ
              : !std::strcmp(k, "PJ_LIP2_DYN") ? s.lip2Dyn
              : !std::strcmp(k, "PJ_LIPCONTACTZ_SOFT") ? s.contactZSoft : def;
  std::string up = inst ? inst : "";
  for (char& ch : up) ch = ch == '-' ? '_' : char(std::toupper(static_cast<unsigned char>(ch)));
  return knob((std::string(k) + "_" + up).c_str(), knob(k, def));
}

// (a section's seat, Instrument::plainLips: not PJ_BRASS_STEADY's; a knob set by hand still reaches it)
inline double lipContactKnob(const Instrument& inst, const char* k, double def) {
  return lipContactKnob(inst.name, k, def, !inst.plainLips);
}
inline bool lipContactOn(const Instrument& inst) { return lipContactKnob(inst, "PJ_LIPCONTACT", 0) > 0; }

// The name the players' tables are read by: "NAME+contact" while the contact is on (slurs.cc takes
// the plain rows of a table that has none of its own).
inline std::string lipTableName(const Instrument& inst) {
  return lipContactOn(inst) ? std::string(inst.name) + "+contact" : std::string(inst.name);
}

}  // namespace pajupilli
