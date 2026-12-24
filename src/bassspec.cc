// The electric basses' instruments (src/ebass.h): the strings and the neck they share, the Jazz
// Bass's two pickups (GM 34), the split-coil bass's split coil (GM 35). Only guitar.h and the knobs: the
// unit checks (tools/pickcontact.cc) build them without the rest.
#include <algorithm>
#include <cmath>

#include "basstune.h"
#include "ebass.h"
#include "knob.h"
#include "vmath.h"

namespace pajupilli {

namespace {

// What the two basses share (research/bass_section.md 2, 4, 5): 34 in., 20 frets, the strings,
// the neck, the steel in each string. flats: flatwounds instead of roundwounds (research/
// pick_bass.md 2.4, 9.2a [E]: the wrap's turns rub on each other: the overtones lose more; a
// little stiffer; a heavier set, ~10 % more tension).
void bassStrings(GuitarSpec& g, bool flats) {
  g.strings = 4;
  g.scale = 0.864;
  g.frets = 20;
  // E1 A1 D2 G2 (and two strings the bass has not: never plucked, never woken).
  const double f[6] = {41.20, 55.00, 73.42, 98.00, 1, 1};
  const double T[6] = {154.8, 178.6, 215.6, 189.6, 1, 1};
  const double B[6] = {2.0e-4, 1.0e-4, 6.0e-5, 3.5e-5, 0, 0};
  // Losses: the internal damping's pi eta f for the fundamental (eta 0.001 .. 0.00046) and the
  // neck's support at 1 ms/kg (~0.17 /s); above it the partials' loss growing with their
  // frequency, so that at 8 kHz they last 0.4-1 s (Kemp: the form loss0 + loss1 k^1.2).
  const double eta[6] = {0.001, 0.00055, 0.00038, 0.00046, 0, 0};
  const double lossT = knob("PJ_EBASS_LOSS", 1.0), lossHigh = knob("PJ_EBASS_LOSSHIGH", 1.0);
  for (int i = 0; i < 6; ++i)
    g.str[i] = {f[i], T[i], B[i], lossT * (M_PI * eta[i] * f[i] + 0.17), lossT * lossHigh * 0.02 * fastPow(f[i] / 41.2, 1.2)};
  if (flats) {
    const double fl = knob("PJ_PBASS_FLATLOSS", 2.5);
    for (int i = 0; i < 4; ++i) {
      g.str[i].loss1 *= fl;
      g.str[i].B *= 1.2;
      g.str[i].tension *= 1.1;
    }
  }
  g.ring = g.ringOvertones = g.ringOvertones45 = 1;
  g.modes = Guitar::kMaxModes;
  g.topHz = knob("PJ_EBASS_TOP", 5000);
  g.alongDetune = 0.0006;
  g.alongJitter = 0.5;
  g.tilt = 0.3;
  g.tiltJitter = 0.3;
  g.towardsLoss = 1.15;
  // The neck: its bending modes (Fleischer), heavier than a guitar's: the bass strings are four
  // times as heavy. The second (~147 Hz) makes the G string's dead spot.
  // (PJ_EBASS_NECK4 1: include the heavy whole-instrument 1st mode at 64 Hz and upper 4th neck/headstock
  // mode at 520 Hz beside 147 and 290 Hz, keeping open E1 T60 > 20 s; 0: 2 modes only, as before.)
  const double neck = knob("PJ_EBASS_NECK", 1.0);
  if (knob("PJ_EBASS_NECK4", 1) > 0) {
    g.body = {{64, 15, 8.0 / neck, 0, 0, 0.1},
              {knob("PJ_EBASS_DEADHZ", 147), 25, 0.5 / neck, 0, 0, 0.15},
              {290, 30, 0.8 / neck, 0, 0, -0.1},
              {520, 35, 1.5 / neck, 0, 0, 0.12}};
  } else {
    g.body = {{knob("PJ_EBASS_DEADHZ", 147), 25, 0.5 / neck, 0, 0, 0.15}, {290, 30, 0.8 / neck, 0, 0, -0.1}};
  }
  g.radiate = 0;
  // The steel in each string's section, against the D's (all wound: ~60 % of the section).
  const double d[6] = {0.100, 0.080, 0.065, 0.045, 0.065, 0.065};
  for (int i = 0; i < 6; ++i) g.steel[i] = fastPow(d[i] * d[i] / (0.065 * 0.065), 0.8);
  g.magnetR = 2.4e-3;
}

}  // namespace

// The two-pickup bass (research/bass_section.md 2, 3, 5): numbers marked there.
GuitarSpec twoPickupBass() {
  GuitarSpec g;
  g.name = "electric-bass";
  bassStrings(g, false);
  // The J pickups: neck 156 mm, bridge 55 mm from the saddle; two poles a string, the field
  // ~15 mm wide; 3.3 H, 7.4 kOhm, 90 pF; gaps [E] (2.5-3 mm fretted out: more at rest).
  const double volts = 0.15 * knob("PJ_EBASS_VOLTS", 1.0), width = knob("PJ_EBASS_WIDTH", 7e-3);
  g.pickups = {
      {"neck", {0.156, 0.156, 0.156, 0.156, 0.156, 0.156}, {4.0e-3, 3.9e-3, 3.8e-3, 3.7e-3, 3.7e-3, 3.7e-3}, width, 0, 3.2, 7.25e3, 90e-12, volts},
      {"bridge", {0.055, 0.055, 0.055, 0.055, 0.055, 0.055}, {3.5e-3, 3.4e-3, 3.3e-3, 3.2e-3, 3.2e-3, 3.2e-3}, width, 0, 3.35, 7.5e3, 90e-12, volts}};
  // Both full up (GM 34; PJ_EBASS_PICKUP 1 bridge, 2 both, 3 neck).
  static const int kSel[3][2] = {{1, -1}, {1, 0}, {0, -1}};
  const int pos = std::clamp(int(knob("PJ_EBASS_PICKUP", 2)), 1, 3) - 1;
  g.select[0] = kSel[pos][0];
  g.select[1] = kSel[pos][1];
  g.pots = 83e3;  // (two 250 k volumes and a 250 k tone)
  return g;
}

// The split-coil bass (research/pick_bass.md 2.1, 9.2a; bass_section.md 3): the two-pickup bass's strings
// and neck (roundwounds; PJ_PBASS_FLATS=1 flatwounds), one split coil: the E/A half 149 mm from
// the saddle, the D/G half 124 mm, each string under one half; 6.4 H, 10.5 kOhm, 30 pF, its
// field as wide as the J's. Wound hotter than a J coil (twice the inductance: ~1.4 times the
// turns, the EMF with them [E]). One 250 k volume, one 250 k tone with 0.047 uF (the model's
// ElectricBassModel: PJ_PBASS_TONE).
GuitarSpec splitCoilBass() {
  GuitarSpec g;
  g.name = "pick-bass";
  bassStrings(g, knob("PJ_PBASS_FLATS", 0) > 0.5);
  // Raise pick-bass modal ceiling from 5 kHz to 8.5 kHz so hard plectrum strokes retain 4-8 kHz air
  // on A1..G3+ (PJ_PBASS_AIR=1; 0 restores 5 kHz).
  if (knob("PJ_PBASS_AIR", 1) > 0) g.topHz = knob("PJ_EBASS_TOP", 8500);
  // (The field along the string: a 4.8 mm pole 3.4 mm under it, ~12 mm at half its height:
  // a Gaussian's sigma ~5 mm [E]; the J's 7 is as uncertain. What a pick's top keeps above 3 kHz.)
  const double volts = 0.15 * std::sqrt(6.4 / 3.3) * knob("PJ_PBASS_VOLTS", 1.0), width = knob("PJ_PBASS_WIDTH", 5e-3);
  g.pickups = {{"split", {0.149, 0.149, 0.124, 0.124, 0.124, 0.124}, {3.5e-3, 3.4e-3, 3.3e-3, 3.2e-3, 3.2e-3, 3.2e-3}, width, 0, 6.4, 10.5e3, 30e-12, volts}};
  g.select[0] = 0;
  g.select[1] = -1;
  g.pots = 125e3;  // (the volume and the tone full up)
  return g;
}

// The bass retuned (src/basstune.h): drop D the E string slackened; the five-string a low B string under the four. Built from the
// instrument's own E string (whatever its strings are: flatwounds, stainless, the fretless's), so each bass keeps its set.
//   - Drop D: the same string at r = 2^(-2/12) of its pitch: tension x r^2 (0.79: 123 N), B / r^2, the internal damping's
//     pi eta f down with f (the neck's 0.17 /s kept), loss1 x r^lossExp (the losses above the fundamental where they were in
//     frequency), the hand's swing x 1 / r on it (its energy the same).
//   - The five-string's B0 (a .130 in a 45-130 set, at 34 in. as the two-pickup bass's five-string is): its mass per length as
//     the E's x (130 / 100)^2, so 147 N at 30.87 Hz (33 lb; a 35 in. neck would give it 155: left as open); its inharmonicity
//     3.0e-4 (research/bass_section.md: Kemp's measured .132 B string; the four's own trend, d^2.9 / T, gave 4.2e-4); its
//     internal damping eta 0.0013 [E] (the E's 0.001, the A's 0.00055: heavier wound strings lose more); loss1 by its
//     frequency as the others'; its steel under the pickups (d^2)^0.8; its pole pieces a little further off (+0.1 mm, the
//     neck's relief and the radius) and its height over the 17th fret +0.1 mm; under the split coil's E/A half.
//   - stretch: each string's steel core's E A (cores ~40 % of the gauge [E]: B .052 in., E .040, A .032, D .026, G .018; E
//     200 GPa) for its tension's modulation (GuitarSpec::stretch), each string tuned by the player's mezzo-forte stroke
//     (GuitarSpec::stretchTuned); false: none, as the four-string has been heard.
// (roundwounds' wrap wire: 0.5-0.7 mm, research/bass_section.md 6.5; the low B .130's ~0.80 [E]. One table for the fretted and the
// fretless basses: until 2026-12-20 the fretted ones' was about half of it, their squeak an octave higher.)
double bassWindingPitch(int string) {
  static const double kPitch[5] = {0.80e-3, 0.70e-3, 0.62e-3, 0.55e-3, 0.45e-3};
  return kPitch[std::clamp(string + 1, 0, 4)];
}

GuitarSpec bassRetuned(const GuitarSpec& spec, const BassTuning& t, bool stretch, double tuneMm) {
  GuitarSpec g = spec;
  const double lossT = knob("PJ_EBASS_LOSS", 1.0);
  constexpr double kEtaE = 0.001;
  if (t.strings == 4 && t.open[0] != 28) {
    const double r = std::exp2((t.open[0] - 28) / 12.0);
    GuitarString& st = g.str[0];
    const double f = st.f0;
    st.f0 *= r;
    st.tension *= r * r;
    st.B /= r * r;
    st.loss0 = std::max(0.0, st.loss0 - lossT * M_PI * kEtaE * f * (1 - r));
    st.loss1 *= std::pow(r, g.lossExp[0]);
    g.give[0] /= r;
  }
  if (t.strings == 5) {
    for (int i = 4; i >= 1; --i) {
      g.str[i] = g.str[i - 1];
      g.steel[i] = g.steel[i - 1];
      g.lossExp[i] = g.lossExp[i - 1];
      g.action[i] = g.action[i - 1];
      g.give[i] = g.give[i - 1];
      for (GuitarSpec::Pickup& p : g.pickups) { p.at[i] = p.at[i - 1]; p.gap[i] = p.gap[i - 1]; }
    }
    const GuitarString& e = g.str[1];
    const double fB = 30.868, rf = fB / e.f0, mu = (130.0 / 100) * (130.0 / 100);
    GuitarString& b = g.str[0];
    b.f0 = fB;
    b.tension = e.tension * mu * rf * rf;
    b.B = e.B * knob("PJ_BASS_LOWB", 1.5);  // (3.0e-4; 2.1: 4.2e-4, by the other strings' trend, before 2026-12-22)
    b.loss0 = std::max(0.0, e.loss0 + lossT * M_PI * (0.0013 * fB - kEtaE * e.f0));
    b.loss1 = e.loss1 * std::pow(rf, g.lossExp[1]);
    g.steel[0] = g.steel[1] * std::pow(1.3 * 1.3, 0.8);
    g.action[0] = g.action[1] + 0.1e-3;
    for (GuitarSpec::Pickup& p : g.pickups) p.gap[0] = p.gap[1] + 0.1e-3;
    g.strings = 5;
  }
  if (stretch) {
    static const double kCore[5] = {0.052, 0.040, 0.032, 0.026, 0.018};  // in., B E A D G
    for (int i = 0; i < g.strings; ++i) {
      const double d = kCore[i + (g.strings == 5 ? 0 : 1)] * 0.0254;
      g.stretch[i] = 200e9 * M_PI / 4 * d * d * knob("PJ_EBASS_STRETCHX", 1.0);
      // (Tuned by ear on his own mezzo-forte stroke, its attack over: tuneMm, the fundamental's swing at the string's middle
      // that stroke leaves (x PJ_EBASS_TUNEMM), wider on a slacker string by its give. Its mean stretch:
      // E A W / (2 L T^2) with W = (mu L / 4) w^2 A^2, mu w^2 = T pi^2 / L^2: E A pi^2 A^2 / (8 L^2 T).)
      const double a = tuneMm * knob("PJ_EBASS_TUNEMM", 1.0) * 1e-3 * g.give[i];
      g.stretchTuned[i] = g.stretch[i] * M_PI * M_PI * a * a / (8 * g.scale * g.scale * g.str[i].tension);
    }
  }
  return g;
}

}  // namespace pajupilli
