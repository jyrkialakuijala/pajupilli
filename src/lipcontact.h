// The brass's steadier lips (brass/mgr/plan.md, 2026-12-02), off by default: the lips' soft contact
// (PJ_LIPCONTACT, PJ_LIPCONTACTZ: src/horn.cc), the inward lip mode's share falling with the dynamics
// (PJ_LIP2_DYN: src/hornplayer.cc), each the instrument's own (PJ_LIPCONTACT_MUTED_TRUMPET) over the
// general (PJ_LIPCONTACT). PJ_BRASS_STEADY=1 sets them as measured best per instrument (kSteadyLips), and
// the player's quiet restart and soft breath start (PJ_BRASS_QUIET 4, PJ_BRASS_BREATHFIX 2); a knob
// set still wins, for an A/B of one part. The players' practised tables have their own rows for the
// contact ("NAME+contact": velgain_contact.h, slur_data.h), read only while it is on.
// While the soft contact is on (PJ_BRASS_STEADY=1 too) the horn, the trombone and the tuba play without their ff form
// (brassFF, below), which is on by default and has an inward share falling (1.5) and a quiet restart of its own.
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

// Canonical same-bore brass alias for lip contact / ff-form / table lookup (excludes distinct bores
// such as muted-trumpet, rotary-trumpet-c, and f-tuba which have their own physical bores).
inline const char* lipBaseName(const char* name) {
  if (!name) return "";
  if (std::strcmp(name, "rotary-trumpet") == 0) return "trumpet";
  if (std::strcmp(name, "double-horn") == 0 || std::strcmp(name, "wiener-horn") == 0) return "horn";
  if (std::strcmp(name, "german-trombone") == 0) return "trombone";
  return name;
}

// PJ_BRASS_STEADY's lips (num's setting P1, round 3). Not the trumpet: its contact slowed the held
// settle (median 63 -> 133 ms; z 0.3-1 all over 80 ms but z 0.3, which put 2 notes in a wrong regime),
// and the share alone moved the approved breaths (the second by -3.4 dB). Not a section's seats
// (Instrument::plainLips). The trombone keeps z 0.75 throughout: lighter up to mezzo-forte
// (PJ_LIPCONTACTZ_SOFT 0.5) brought its held settle to 143 ms but its repeated notes apart by up to
// 7 dB (two amplitudes, the lips closing or not: what the damping had removed); 0.6-0.7, 151-153 ms.
struct SteadyLips {
  const char* inst;
  double contact, contactZ;
};
constexpr SteadyLips kSteadyLips[] = {
    {"muted-trumpet", 4, 0.5}, {"trombone", 4, 0.75}, {"horn", 4, 1}, {"tuba", 8, 1},
};

inline double lipContactKnob(const char* inst, const char* k, double def, bool steady = true) {
  const char* const base = lipBaseName(inst);
  if (inst && steady && brassSteady())
    for (const SteadyLips& s : kSteadyLips)
      if (std::strcmp(s.inst, base) == 0 && s.contact > 0)
        def = !std::strcmp(k, "PJ_LIPCONTACT") ? s.contact : !std::strcmp(k, "PJ_LIPCONTACTZ") ? s.contactZ : def;
  auto lookupSuffixed = [&](const char* who, double fallback) -> double {
    if (!who || !*who) return fallback;
    char buf[96];
    const size_t klen = std::strlen(k);
    const size_t wlen = std::strlen(who);
    if (klen + 1 + wlen >= sizeof buf) return fallback;
    std::memcpy(buf, k, klen);
    buf[klen] = '_';
    for (size_t i = 0; i < wlen; ++i)
      buf[klen + 1 + i] = who[i] == '-' ? '_' : char(std::toupper(static_cast<unsigned char>(who[i])));
    buf[klen + 1 + wlen] = '\0';
    return knob(buf, fallback);
  };
  double v = knob(k, def);
  if (base && *base && (!inst || std::strcmp(base, inst) != 0)) v = lookupSuffixed(base, v);
  if (inst && *inst) v = lookupSuffixed(inst, v);
  return v;
}

// (a section's seat, Instrument::plainLips: not PJ_BRASS_STEADY's; a knob set by hand still reaches it)
inline double lipContactKnob(const Instrument& inst, const char* k, double def) {
  return lipContactKnob(inst.name, k, def, !inst.plainLips);
}
inline bool lipContactOn(const Instrument& inst) {
  if (!inst.lip()) return false;
  return lipContactKnob(inst, "PJ_LIPCONTACT", 0) > 0;
}

// A solo brass instrument's ff form (2026-12-04, heard and approved, on by default; weaknesses.md, trumpet): the lips meet
// when loud (PJ_LIPCONTACT_LOUD, damped PJ_LIPCONTACT_LOUDZ, the low and middle notes': src/horn.cc,
// hornplayer.cc), the key reaching more of the dynamics (PJ_VELDYN) and the lips following the
// calibration's curve to it (PJ_BRASS_LIPCURVE, src/performer.cc), the calibration's walk on a fine grid to
// find its soft and loud slots (PJ_CALWALKSTEPS) and its lips reaching further (PJ_CAL_LIPMAX_FF; mezzo-
// forte's search as before: src/calibrate.cc), its own velocity row ("NAME+ff", velgain_data.h) and a trim
// that keeps the part's level HEAD's (PJ_FF_DB). Off: PJ_FF=0 for all four, PJ_FF_TROMBONE=0 and so
// on for one, or any PJ_LIPCONTACT over 0 (PJ_TP_FF=1 keeps the trumpet's with PJ_FF=0). Not a section's seat.
struct FFForm {
  const char* inst;
  double contact, contactZ, velDyn, db, lipMax;
  int steps;
  bool soft;  // (the calibration's fine walk and wide lips under mezzo-forte too: the trumpet's soft notes gained, the horn's 41 at
              // a key of 30 spoke in the wrong partial and 42 played 26.7 dB under 43, which keeps 0.50)
  // The inward lip mode's share falling past mezzo-forte, as e^(-lip2Dyn (dyn - 0.5)) (PJ_LIP2_DYN), on the notes whose
  // walk stops short of the loudest without it (the calibration's choice: Calibration::lip2). 1.5 (2026-12-04; on every
  // note of the tuba 2: 7 capped, 3: 19): the tuba's middle notes ran onto a flat branch past 0.7 (Bb2 -33 c at 0.8
  // whatever the lips) and froze in level and colour above velocity 64.
  double lip2Dyn;
  // The calibration's soft walk on a fine grid of its own (PJ_CAL_SOFTSTEPS, PJ_CAL_SOFTSTEPS_HORN; 0: the coarse 9
  // steps), with the lips' usual reach, where `soft` is off (2026-12-05, the horn 15): the horn's F2-G#2 are blown at
  // x1.2-1.45 and fall 17-36 c flat at dynamics 0.4 on the coarse grid, so they kept mezzo-forte as their softest
  // (F2 7.0 dB from velocity 30 to 110 against the compass's median 14.6); on 1 % steps F2 and F#2 walk down (F2 7.0 ->
  // 11.2 dB, -8 c at 30; F#2 10.6 -> 14.5 dB, +18 -> +1 c at 30), D5 and D#5 2-4 dB softer at 30, in tune; nothing else
  // moved. Not the wide lips of `soft`: with them F2 spoke in the wrong partial at a key of 30.
  int softSteps = 0;
};
constexpr FFForm kFFForms[] = {
    {"trumpet", 3, 0.7, 0.5, -5.2, 1.35, 25, true, 1.5},
    // (the horn, trombone and tuba 2026-12-04: notes capped under ff 31 -> 5, 15 -> 2, 31 -> 14, their loud
    // notes within +-9 c in play; the tuba's damped more, 2: at 0.7 its A#2..E3 lost reach, also at 1-12; the trombone's 1.4
    // (2026-12-04: at 0.7 a tongued Bb2 at velocity 110 out of an Ab2 settled in 193-203 ms, now 115-120, its level steady
    // over players 0.1 dB, was 3.5; its E2 at 127 8 dB louder and brighter, every loud note a little brighter; at 2.0 Bb2 -7 c); their trims the
    // part's level against HEAD's at velocities 24..96 with the rows refitted: horn +1.1, trombone +4.3, tuba +3.2 dB over)
    {"horn", 6, 0.7, 0.5, -1.1, 1.35, 25, false, 1.5, 15},
    {"trombone", 6, 1.4, 0.5, -5.7, 1.35, 25, false, 1.5},
    {"tuba", 6, 2.0, 0.5, -5.7, 1.35, 25, false, 1.5},
};
// (by name: a solo player's, not a section's seat; brassFF below sees the seat and enforces mutual exclusion with lipContactOn)
inline const FFForm* brassFFByName(const char* name) {
  if (!name) return nullptr;
  const char* const base = lipBaseName(name);
  const FFForm* found = nullptr;
  for (const FFForm& f : kFFForms)
    if (std::strcmp(f.inst, base) == 0) { found = &f; break; }
  if (!found) return nullptr;  // (non-brass and unmeasured distinct bores: skip env lookups entirely)
  const bool trumpet = std::strcmp(base, "trumpet") == 0;
  static const bool tp = knob("PJ_TP_FF", 0) > 0;
  if (!(trumpet && tp) && !(lipContactKnob(name, "PJ_FF", 1, false) > 0)) return nullptr;
  return found;
}
inline const FFForm* brassFF(const Instrument& inst) {
  if (inst.plainLips || !inst.lip() || lipContactOn(inst)) return nullptr;
  return brassFFByName(inst.name);
}
// The name the players' tables are read by: "NAME+contact" while the contact is on (slurs.cc takes
// the plain rows of a table that has none of its own).
// (A brass ff form's own, "NAME+ff", whenever the form is on; before "+land", so a solo trumpet's are these.)
// (PJ_SLUR_LAND=1: "NAME+land", the slurs practised to land where the note sits tongued, tools/slurs.py LAND_MS,
// 2026-12-04, where they were (the trumpet); slurs.cc falls back to the plain rows. On by default since 2026-12-04: over the
// trumpet's 2460 slurs of the grid (every note, DYNS, both speeds) 74 landed 15 c or more off the note tongued and 14 failed
// (ending 40-50 c flat), with the table 20 and 0, the cost mean 84.1 -> 75.6 ms; with PJ_BRASS_RESEAT too 3 and 0. 0: as before.)
inline std::string lipTableName(const Instrument& inst) {
  static const bool kLand = knob("PJ_SLUR_LAND", 1) > 0;
  const char* const base = lipBaseName(inst.name);
  if (lipContactOn(inst)) return std::string(base) + "+contact";
  if (const FFForm* ff = brassFF(inst)) return std::string(ff->inst) + "+ff";
  return kLand ? std::string(base) + "+land" : std::string(base);
}

}  // namespace pajupilli
