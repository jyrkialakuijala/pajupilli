#include "bass.h"
#include "kerneltime.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <tuple>
#include <type_traits>
#include <initializer_list>
#include <mutex>
#include <vector>

#include "bowlevels_data.h"
#include "cellobowlevels_data.h"
#include "violabowlevels_data.h"
#include "violinbowlevels_data.h"
#include "violinoldbowlevels_data.h"
#include "knob.h"
#include "director.h"
#include "vmath.h"
#include "maqam.h"
#include "songclock.h"
#if defined(__AVX512F__)
#include <immintrin.h>
#endif

namespace pajupilli {

namespace {
// (tests, PJ_DS_SLIPXFER_LOG: the bowed slips' transients, each one's whole fall of the friction (N) and its peak
// rate (N/s); every 1000 the medians, and the fall's duration fall / peak rate, PJ_DS_SLIPXFER_REF's measure)
void xferLog(float drop, float peak) {
  static std::vector<float> d, r;
  d.push_back(drop), r.push_back(drop / peak);
  if (d.size() >= 1000) {
    std::sort(d.begin(), d.end()), std::sort(r.begin(), r.end());
    std::fprintf(stderr, "slipxfer: %zu slips, fall median %.3f N (10 %% %.3f, 90 %% %.3f), fall / peak rate median %.2f us (10 %% %.2f, 90 %% %.2f)\n", d.size(),
                 d[d.size() / 2], d[d.size() / 10], d[9 * d.size() / 10], 1e6 * r[r.size() / 2], 1e6 * r[r.size() / 10], 1e6 * r[9 * r.size() / 10]);
    d.clear(), r.clear();
  }
}
// Gut strings, E1 A1 D2 G2 on a 106 cm scale (first guesses, to be fitted to
// recordings): tension (N), stiffness, losses, stretch stiffness, action.
// (the last two: the twist's speed against the transverse's and its Q, BassString::torsRatio: gut, lossy; the speed not
// measured: 3.0 .. 3.8 put the bowed E1 an octave up or the A1 18 c flat (a regime of the one contact), 4.2 .. 4.6 not)
const BassString kGut[4] = {{41.203, 1.06, 230, 3e-4, 0.55, 0.34, 1.5e4, 0.0095, 4.2, 20},
                            {55.0, 1.06, 240, 2e-4, 0.50, 0.31, 1.3e4, 0.0085, 4.2, 20},
                            {73.416, 1.06, 240, 1.2e-4, 0.45, 0.28, 1.1e4, 0.0075, 4.2, 20},
                            {97.999, 1.06, 230, 8e-5, 0.45, 0.25, 0.95e4, 0.0065, 4.2, 20}};
// Along the strings: the strings' angles over the bridge (6 degrees on the long side, 15 behind).
constexpr float kSinA = 0.10f, kSinB = 0.26f;
// The fingerboard against the string: a stiff, lossy one-sided spring.
constexpr float kBoardK = 3e4f, kBoardC = 1.5f;
// The rosin: sticking friction, slipping friction at high speed, and the
// slipping speed at which it is half-way between them (m/s).
const float kMuS = float(knob("PJ_MUS", 0.9)), kMuD = float(knob("PJ_MUD", 0.35)), kMuV = float(knob("PJ_MUV", 0.08));
// A cello's strings (a steel or synthetic core, wound: research/cello.md): C2 G2 D3 A3 on 0.69 m.
// Tuned in pure fifths down from A3 = 220 Hz (BassSpec::openFlat). Tensions as measured on a set (131.5, 135.5, 136, 171 N); inharmonicity 0.3 .. 1 e-4, the thick
// C string the most. (Stretch stiffness: a rope-core string is at about 1 % strain at pitch,
// E A = 100 x its tension.)
// (the twist: a steel core's, Q 34, at a measured Dominant D's 5.2 x the transverse speed: research/cello.md 1.1)
const BassString kCelloStrings[4] = {{65.185, 0.69, 131.5, 1.0e-4, 0.85, 0.42, 1.32e4, 0.0080, 5.2, 34},
                                     {97.778, 0.69, 135.5, 6e-5, 0.80, 0.38, 1.36e4, 0.0070, 5.2, 34},
                                     {146.667, 0.69, 136, 4e-5, 0.75, 0.34, 1.36e4, 0.0062, 5.2, 34},
                                     {220.0, 0.69, 171, 3e-5, 0.75, 0.30, 1.71e4, 0.0055, 5.2, 34}};
// A viola's strings (synthetic cores, the C and G silver-wound: research/viola.md): C3 G3 D4 A4 on
// 0.37 m, tuned in pure fifths down from A4 = 440 Hz. Tensions of a medium set (55, 52, 58, 76 N:
// the A much the tightest); the C short and heavy (98 m/s: nearly a cello string's), the stiffest.
// Losses as the cello's strings of the same rank (the same materials); the action 5.5 mm (C) to
// 3.6 mm (A) over the fingerboard's end.
// (the twist: synthetic cores, Q 45, 5.2 x the transverse speed)
const BassString kViolaStrings[4] = {{130.370, 0.37, 55, 1.0e-4, 0.85, 0.42, 5.5e3, 0.0055, 5.2, 45},
                                     {195.556, 0.37, 52, 6e-5, 0.80, 0.38, 5.2e3, 0.0048, 5.2, 45},
                                     {293.333, 0.37, 58, 4e-5, 0.75, 0.34, 5.8e3, 0.0042, 5.2, 45},
                                     {440.0, 0.37, 76, 3e-5, 0.75, 0.30, 7.6e3, 0.0036, 5.2, 45}};
// The violin's: G3 D4 A4 E5 on 32.8 cm, in pure fifths from A 440; gut-core G, D, A (43, 42,
// 51 N) and a steel E (78 N, 0.25 mm: stiff to stretch, little loss); the action 4.2 mm (G) to
// 2.8 mm (E) over the fingerboard's end.
// Their losses: the k-dependent part twice the cello's strings of the same rank (a string loses
// about the same share of its energy each cycle, and these run an octave and a fifth higher), the
// constant part ~4.5 x, for what the bridge passes into a real violin's body between its modes
// (the model's takes little there). With the cello's losses an open string ringing along held an
// overtone for 5 .. 6 s (the open D's third, A5, after every A4; the open A for 4 s after A3);
// now ~2.3 s.
// (the twist: the gut cores wound, Q 20, 4 x the transverse speed (gut slower than a steel core's 5.2, the winding
// slowing it); the plain steel E sqrt(G / rho) = 3.17 km/s against its 433 m/s, 7.3 x, Q 34)
const BassString kViolinStrings[4] = {{195.556, 0.328, 43, 6e-5, 3.50, 0.76, 4.3e3, 0.0042, 4.0, 20},
                                      {293.333, 0.328, 42, 4e-5, 3.50, 0.68, 4.2e3, 0.0036, 4.0, 20},
                                      {440.0, 0.328, 51, 3e-5, 3.50, 0.60, 5.1e3, 0.0032, 4.0, 20},
                                      {660.0, 0.328, 78, 1.5e-5, 2.60, 0.44, 9.8e3, 0.0028, 7.3, 34}};
// The violin's upper bank falls faster from here (Hz; BassSpec::bankCorner): the viola's 4.5 kHz
// at the violin's size, x 1.15.
const double kBankCornerViolin = knob("PJ_VIOLIN_BANK_CORNER", 5200);
// Each design's kappa for its upper resonances felt by the bridge (BodyBank::setFeel; PJ_BANK_FEEL 1: the bank's mean
// admittance at the strings' termination in its band equal to the grid's there, as the bridge probe measures it).
const double kBankKappaViolin = 0.105, kBankKappaViola = 0.126, kBankKappaCello = 0.045, kBankKappaBass = 0.041;
// The fiddle's (Violin.md, Step 2): steel cores, chrome-steel wound, as many fiddlers string theirs.
// A medium steel-core set's tensions (5.5, 5.9, 6.5, 7.8 kg: 54, 58, 64, 76 N; one maker's table,
// Prim's own not found), tighter than the violin's gut cores below the E. A steel core loses less
// in itself: the k-dependent losses as the violin's steel E's against its gut A (0.73 x), the
// constant part, the violin's stand-in for the body's draw, between its gut and steel strings'.
// Stretch stiffness as the steel E's, 125 x the tension. Their inharmonicity the violin's (its
// strings are already too supple: Violin.md, Step 5).
const BassString kFiddleStrings[4] = {{195.556, 0.328, 54, 6e-5, 3.0, 0.55, 6.8e3, 0.0042},
                                      {293.333, 0.328, 58, 4e-5, 3.0, 0.50, 7.3e3, 0.0036},
                                      {440.0, 0.328, 64, 3e-5, 3.0, 0.44, 8.0e3, 0.0032},
                                      {660.0, 0.328, 76, 1.5e-5, 2.60, 0.44, 9.5e3, 0.0028}};
}  // namespace

// The plucked jazz double bass's gut set, from what the strings are (weaknesses.md 8.2, "the strings
// are guesses"; research/double_bass.md 7i): a 1950s jazz set, plain gut G and D, the A and E gut wound
// with copper, as Gamut's medium contrabass gauges (G 2.10 mm 14.8 kg, D 2.90 mm 15.8 kg, A 2.66 mm
// 16.1 kg, E 3.22 mm 16.4 kg over the winding, at 97 cm and a 415), on this bass's 106 cm at a 440.
//   - Gut: 1320 kg/m3, its bending modulus 6 GPa (natural gut harp strings, Lynch-Fitzpatrick et al.
//     2018, Materials 11: 1320-1325 kg/m3; "about 5.5-6.5 GPa", the bending stiffness's the highest
//     of their three, at a vibrating string's rates). The plain strings' mass from their gauge (Gamut's
//     own tensions give 1.5 % less: their gauges are rounded).
//   - The wound strings' mass from Gamut's tension at its length and pitch (A 15.6 g/m, E 28.3 g/m), and
//     from it the gut core under close-wound copper (8960 kg/m3) inside the outer gauge: the A's
//     2.29 mm under 0.186 mm wire, the E's 2.54 mm under 0.339 mm. Their bending and stretching the
//     core's alone (the wraps roll on each other).
//   - Tension T = mu (2 L f)^2: E 216, A 212, D 211, G 197 N (the guess was 230-240).
//   - Inharmonicity B = pi^3 E d^4 / (64 T L^2): E 5.0e-4, A 3.3e-4, D 8.7e-4, G 2.6e-4 (the guess
//     3, 2, 1.2, 0.8 e-4: the plain gut D, the thickest core, the stiffest, as players know it).
//   - Stretch stiffness E A of the core: E 3.0e4, A 2.5e4, D 4.0e4, G 2.1e4 N (the guess 1.5, 1.3, 1.1,
//     0.95 e4).
// The losses and the action stay the set's fitted ones (fitted to a recording's decays per
// overtone, 7b). PJ_BASS_GUTPHYS 0: the old guessed set.
const BassString (&jazzGutStrings())[4] {
  static BassString g[4];
  static const bool built = [] {
    constexpr double kRho = 1320, kE = 6e9, kL = 1.06, kG = 9.80665;
    // f0, the core's diameter (m), mass per length (kg/m; 0: plain gut, from the core), Gamut's kg
    // and gauge (for the wound strings' mass at their 97 cm and a 415)
    const struct { double f0, core, kg; bool wound; } d[4] = {
        {41.203, 2.542e-3, 16.4, true}, {55.0, 2.289e-3, 16.1, true}, {73.416, 2.90e-3, 0, false}, {97.999, 2.10e-3, 0, false}};
    for (int i = 0; i < 4; ++i) {
      const double area = M_PI / 4 * d[i].core * d[i].core;
      const double vGamut = 2 * 0.97 * d[i].f0 * 415 / 440;
      const double mu = d[i].wound ? d[i].kg * kG / (vGamut * vGamut) : kRho * area;
      const double T = mu * std::pow(2 * kL * d[i].f0, 2);
      g[i] = kGut[i];
      g[i].length = kL;
      g[i].tension = T;
      g[i].stiff = std::pow(M_PI, 3) * kE * std::pow(d[i].core, 4) / (64 * T * kL * kL);
      g[i].ea = kE * area;
    }
    return true;
  }();
  (void)built;
  return g;
}

// Modern post-1970 rope-core steel double bass strings (Thomastik Spirocore Mittel / Belcanto medium,
// 106 cm scale: tensions ~270-285 N, low bending stiffness, low internal damping for > 2 s E1 sustain
// and open upper partials around 1.6 kHz, steel torsional speed 5.2x and Q 34).
const BassString (&steelBassStrings())[4] {
  static const BassString s[4] = {{41.203, 1.06, 275, 1.5e-4, 0.24, 0.11, 7.5e4, 0.0080, 5.2, 34},
                                  {55.0, 1.06, 280, 1.1e-4, 0.22, 0.10, 7.0e4, 0.0072, 5.2, 34},
                                  {73.416, 1.06, 285, 0.8e-4, 0.20, 0.09, 6.5e4, 0.0064, 5.2, 34},
                                  {97.999, 1.06, 270, 0.6e-4, 0.20, 0.08, 6.0e4, 0.0056, 5.2, 34}};
  return s;
}

// A Baroque player's gut strings (the director's Baroque reading: src/bassinst.cc; research/bow_landing.md "Lighter
// Baroque playing"): plain gut on the upper strings -- the violin's E, A and D, the viola's A and D, the cello's A and D
// -- and gut wound with silver below (the G, the viola's and the cello's C), as period players string theirs (Gamut's
// and Aquila's period sets; gauges at A 440, a little thinner than their A 415 tables so the tensions stay near them).
//   - Plain gut: 1320 kg/m3 (as the jazz bass's set); mass from the gauge, the tension T = mu (2 L f)^2.
//   - Its bending modulus PJ_GUT_BEND_E (1 GPa: a twisted gut string's strands bend more easily than the solid would,
//     as a rope's; the harp strings' 5.5-6.5 GPa is their stretch at a vibrating string's rate), B = pi^3 E d^4 /
//     (64 T L^2): the plain D the stiffest, as players know it. Stretch E A at 6 GPa. (In BWV 1007's Prelude, notes
//     more than 50 c off their key, of 471: the synthetic set 34; gut at 3 GPa 58, the cello's G3 flipping to B3 by
//     the body's wolf and its neighbours unsettled; 1.5 GPa 40; 1 GPa 31; 0.75 GPa 30; 0.1 GPa 35.)
//   - The wound strings: the tension of the set, the gut core's bending and stretch alone (the wraps roll).
//   - Losses: the body's stand-in (loss0) as the instrument's own; the string's own (loss1) x1.25 the synthetic
//     gut-core's for plain gut (gut's internal friction), x1.1 for the wound; the violin's E, plain gut for steel, x1.25
//     its A's. The action as the instrument's.
// (violin 32.8 cm: G wound 45 N on a 0.80 mm core, D 1.10 mm 46 N, A 0.82 mm 58 N, E 0.60 mm 70 N; viola 37 cm: C wound
// 50 N on 0.95, G wound 48 N on 0.85, D 1.10 mm 59 N, A 0.82 mm 74 N; cello 69 cm: C wound 115 N on 1.50, G wound 120 N on
// 1.40, D 1.90 mm 153 N (1.70 and 1.80 left its G3, by the body's wolf, flipping to B3 at some bows: a thick D, as many
// period cellists choose), A 1.25 mm 149 N)
const BassString* baroqueGutStrings(const BassSpec& sp) {
  struct Gauge { double core, tension; bool wound; };  // (core m; tension N for a wound string, 0: from the gauge)
  struct Set { const BassSpec* spec; Gauge g[4]; BassString out[4]; };
  static Set sets[3] = {{&kViolinSpec, {{0.80e-3, 45, true}, {1.10e-3, 0, false}, {0.82e-3, 0, false}, {0.60e-3, 0, false}}, {}},
                        {&kViolaSpec, {{0.95e-3, 50, true}, {0.85e-3, 48, true}, {1.10e-3, 0, false}, {0.82e-3, 0, false}}, {}},
                        {&kCelloSpec, {{1.50e-3, 115, true}, {1.40e-3, 120, true}, {1.90e-3, 0, false}, {1.25e-3, 0, false}}, {}}};
  static const bool built = [] {
    constexpr double kRho = 1320, kStretchE = 6e9;
    const double kBendE = knob("PJ_GUT_BEND_E", 1e9), kShearG = knob("PJ_GUT_SHEAR", 1e9);
    sets[2].g[2].core = knob("PJ_GUT_CELLO_D", 1.90) * 1e-3;  // (the cello's plain D, mm: its G3 near the body's wolf)
    for (Set& st : sets)
      for (int i = 0; i < 4; ++i) {
        const BassString& own = st.spec->strings[i];
        const Gauge& g = st.g[i];
        const double area = M_PI / 4 * g.core * g.core;
        const double T = g.wound ? g.tension : kRho * area * std::pow(2 * own.length * own.f0, 2);
        BassString b = own;
        b.tension = T;
        b.stiff = std::pow(M_PI, 3) * kBendE * std::pow(g.core, 4) / (64 * T * own.length * own.length);
        b.ea = kStretchE * area;
        // (the violin's steel E: its loss1 the gut A's, then as plain gut)
        const double l1 = st.spec == &kViolinSpec && i == 3 ? st.spec->strings[2].loss1 : own.loss1;
        b.loss1 = l1 * (g.wound ? 1.1 : 1.25);
        // (the twist, PJ_BOW_TWIST_MODES: plain gut's torsional waves at sqrt(G / rho), G PJ_GUT_SHEAR 1 GPa (an estimate:
        // twisted gut, its strands sliding; no measurement found), against its transverse speed; a wound one's slowed by
        // the winding's inertia, 3 x; gut's Q 20, research/cello.md 1.1)
        b.torsRatio = g.wound ? 3.0 : std::sqrt(kShearG / kRho) / (2 * own.length * own.f0);
        b.torsQ = 20;
        st.out[i] = b;
      }
    return true;
  }();
  (void)built;
  for (Set& st : sets)
    if (st.spec == &sp) return st.out;
  return nullptr;
}

// The double bass. The bridge's top (the part above the waist): 60 g on its legs; up and down
// ~1500 Hz, sideways on the waist ~440 Hz (the bridge's own resonance), both well damped. The
// tailpiece: 250 g hanging on its cord and the strings: ~48 Hz, Q ~12. Along the strings: the
// bridge's top tipping (its legs bend: 2e5 N/m, well damped), the tailpiece on its cord
// (1.5e5 N/m). The bow's hair on the string: 16 mm wide.
extern const BassSpec kDoubleBassSpec = {
    {kGut[0], kGut[1], kGut[2], kGut[3]}, {28, 33, 38, 43}, 67,
    0.028, 0.28, 0.06, 1500, 0.15, 440, 0.45, 0.25, 48, 12, 2e5, 60.0, 1.5e5, 30.0,
    0.16, 0.17, 1.06 / 6, 0.20, 0.016, 16.0, 1.6e-6, 9.0, &kBassBodyData,
    22.0, 3.5, 0.047, 9.0, 0.5, 0.85, kBowLevels, kBowLevelLo, int(sizeof kBowLevels / sizeof kBowLevels[0]),
    0.45, 0, 0, 70, 2.5, {0, 0, 0, 0}, 0, 0.012, 1, 0.5, 1, knob("PJ_BASS_BRIGHT", 0), 0, 0, 900, 9000, 80, 4500,
    knob("PJ_BASS_GRIP", 0), knob("PJ_BASS_EAR", 1.2)};  // (the cello's: weaknesses.md 2.2)

// The cello (research/cello.md): the same parts at 0.65 x the size. The bridge: 90 mm high, its
// feet 90 mm apart, the strings 16 mm apart on its crown; its top ~9 g, rocking on its waist at
// ~1 kHz and moving up and down at ~2.1 kHz (the cello bridge's two resonances). The tailpiece:
// 80 g, on its cord near 85 Hz. The after-length 1/6 of the string, the fingerboard's end 110 mm
// from the bridge, the hair 12 mm wide, 59 cm long (55 of it in a stroke). The bow: 6 to 90 cm/s
// (cellists measured: means 17 slow, 40 fast; the bass 5 to 50). Vibrato: 6 Hz (soloists 6.5,
// students 5.5), +-10 cents in the first position to +-35 high up, always there on a held
// stopped note. The endpin stands on a stage floor: the floor's sound is small (Cremer: about
// 1 % of the cello's power) but under the air resonance, where the body itself gives little, a
// hollow floor adds up to 5 dB at 64 .. 80 Hz (Fuchs, on a riser): the C string's fundamentals.
// (the violin's, the viola's and the cello's bow hair in 16 bands across its width (BassSpec::bowBands, PJ_BOW_BANDS;
// research/bow_width.md): the owner, 2026-12-06: "violin, I prefer -bands5.wav over -today, with cello smaller
// difference but still better", then "I like 15"; 16 for one AVX-512 vector. With bands the viola's and the violin's
// player leans in on hearing the string slip twice a period, as the cello's (slipEar 1.2): the bands move the
// playable window up, and the open C's stroke whistled for a second. The contrabass keeps one contact.)
// (PJ_BOW_NEW: the bands' set (BassSpec::bowNew): 16 bands (PJ_BOW_BANDS_SOLO), the double stops' set, the ears.
// 1 the violin's and the viola's: the owner of the bands3 files (16 bands, the noise and the rosin at a third),
// 2026-12-06: "violin and viola are better after"; 2 the cello's too (no verdict yet); 0 every one as before.
// A section's seats keep the one contact and the old set (Bass::vary; PJ_BOW_NEW_SEAT 1 gives them the set at
// PJ_BOW_BANDS_SEAT bands))
static const int kBowNew = int(knob("PJ_BOW_NEW", 2));  // (2 by default since 2026-12-06: the owner, "make new bow the default")
static int bowBandsSolo(bool on) { return std::clamp(int(knob("PJ_BOW_BANDS", knob("PJ_BOW_BANDS_SOLO", on ? 16 : 1))), 1, 16); }
static const int kBowBandsSolo = bowBandsSolo(kBowNew >= 1), kBowBandsCello = bowBandsSolo(kBowNew >= 2);
extern const BassSpec kCelloSpec = {
    {kCelloStrings[0], kCelloStrings[1], kCelloStrings[2], kCelloStrings[3]}, {36, 43, 50, 57}, 81,
    0.016, 0.28, 0.009, 2100, 0.15, 1000, 0.35, 0.08, 85, 12, 1.2e5, 25.0, 1.0e5, 14.0,
    0.09, 0.09, 0.69 / 6, 0.11, 0.012, 22.0, 1.3e-6, 12.0, &kCelloBodyData,
    22.0, 3.5, 0.047, 9.0, 0.55, 1.2, kCelloBowLevels, kCelloBowLevelLo, kCelloBowLevelN,
    0.55, 10, 1.35e-5, 72, 2.5, {0.0587, 0.0391, 0.0196, 0}, knob("PJ_PIZZ_MS", 100) / 1000, 0.006,
    // (weaknesses.md 2.2, 2026-12-04: the grip's flicker out of the release and catch, and the player's ear
    // for the surface sound: soft and loud held notes caught once a period. PJ_CELLO_OS=2 PJ_CELLO_BRIGHT=0.75:
    // the viola's two steps and bow's reach, measured but not taken: louder brighter, 2 x the cost, fewer
    // notes caught once a period. PJ_CELLO_BRIGHT 0.75 alone on since 2026-12-05, the owner: "cello_bright1.wav is nicer")
    // (PJ_CELLO_REACH: the bow's place by how loud and its wandering, as the violin's: BassSpec::bowReach; tilted at pp half
    // as far, PJ_CELLO_TILT, bowTiltMax)
    1, 0.5, int(knob("PJ_CELLO_OS", 1)), knob("PJ_CELLO_BRIGHT", 0.75), 0, knob("PJ_CELLO_REACH", 0.3), 900, 9000, 80, 4500,
    knob("PJ_CELLO_GRIP", 0), knob("PJ_CELLO_EAR", 1.2), kBowBandsCello, kBowNew >= 2, knob("PJ_CELLO_TILT", 0.5)};  // (the floor: +5 dB on D2's fundamental, 73 Hz)

// The viola (research/viola.md): the cello's construction with a violin family's body
// (tools/bassbody.py -viola: 410 mm, A0 225 Hz and the main wood resonance 370 Hz, between the
// open strings, not on them) and a violin-type bridge: 39 mm high, 46 mm feet, the strings 12 mm
// apart; its top ~1.5 g, rocking on its waist at ~2.1 kHz (one hill, where the cello has two) and
// up and down at ~4 kHz. The tailpiece 18 g, on its cord near 150 Hz. The after-length 1/6, the
// fingerboard's end 55 mm from the bridge, the hair 10 mm wide, 64 cm long (60 of it in a stroke).
// The body's two main resonances about Q 23 (a semitone is Q 17; the cello's 15 and 37): the wood
// 45/s and 6e-6 s (its losses growing with frequency: a small body's next modes, 561 and 685 Hz,
// otherwise as strong at the bridge as the main one, and the notes whose second harmonic falls
// there, D#4 .. F#4, lost their fundamental), the air 17/s (A0 moves the air inside more than the
// f-holes': its slugs lose 4 x that). The bow up to 0.7 m/s in a held note. Vibrato ~6.1 Hz, +-12
// cents in the first position. No end pin: held under the chin, no floor. What is heard: the
// four paths in the cello's balance (each measured alone on played notes). The top is 0.3 x the
// cello's area, but its motion by the bridge no smaller: at the cello's levels the top by the
// bridge drowned the rest (the far sound 23 dB under it, the cello's 10): its level x 3.5, the
// pickup's x 1.3, the f-hole's x 0.93.
extern const BassSpec kViolaSpec = {
    {kViolaStrings[0], kViolaStrings[1], kViolaStrings[2], kViolaStrings[3]}, {48, 55, 62, 69}, 88,
    0.012, 0.26, 0.0015, 4000, 0.15, 2100, 0.35, 0.018, 150, 12, 6e4, 8.0, 5e4, 5.0,
    0.039, 0.046, 0.37 / 6, 0.055, 0.010, 45.0, 6e-6, 17.0, &kViolaBodyData,
    22.0, 3.27, 0.062, 31.3, 0.60, 1.22, kViolaBowLevels, kViolaBowLevelLo, kViolaBowLevelN,
    0.65, 12, 0, 72, 2.5, {0.0587, 0.0391, 0.0196, 0}, knob("PJ_PIZZ_MS", 100) / 1000, 0.002,
    knob("PJ_ARCO_ATTACK", 0.2), 0.9,  // (the bow to 6.9 kHz: the real violas' shine, ~/Music/viola4.wav)
    // (Viola.md: two steps of the strings a sample; the bow's reach with its force; the body's
    // upper resonances)
    // (the bow's reach on middle C: 2.1 kHz at pp, 3.3 at p, 5.2 at mf, 7.5 from f on)
    // (PJ_VIOLA_REACH: the bow's place by how loud and its wandering, as the violin's: BassSpec::bowReach; tilted at pp half
    // as far, PJ_VIOLA_TILT, bowTiltMax)
    // (PJ_VIOLIN_HIREACH=1, OrchestraReview Violin & viola #3: extend the upper body bank to 12 kHz
    // on viola and 14 kHz on violin/fiddle so >8 kHz bow partials radiate naturally; 0 restores prior.)
    int(knob("PJ_VIOLA_OS", 2)), knob("PJ_VIOLA_BRIGHT", 0.75), knob("PJ_VIOLA_BANK", 14), knob("PJ_VIOLA_REACH", 0.3),
    900, knob("PJ_VIOLIN_HIREACH", 1) > 0 ? 12000.0 : 9000.0, 80, 4500,
    // (the cello's grip and ear, weaknesses.md 2.2: measured here, not taken; approved as it was)
    knob("PJ_VIOLA_GRIP", 1), knob("PJ_VIOLA_EAR", -1), kBowBandsSolo, kBowNew >= 1, knob("PJ_VIOLA_TILT", 0.5),
    knob("PJ_VIOLA_WANDER", 0.55)};

// The violin: the viola's construction at its size (tools/bassbody.py -violin, 356 mm), its body
// fitted to recorded violins; a violin bridge, 33 mm high, 41 mm feet, the strings 11 mm apart,
// its top ~1.1 g, rocking on its waist at ~2.8 kHz (the bridge hill, 2 .. 3 kHz) and up and down
// at ~4.5 kHz. The tailpiece 14 g, near 170 Hz. The after-length 1/6, the fingerboard's end
// 50 mm from the bridge, the hair 10 mm wide, 65 cm long (60 of it in a stroke). Vibrato ~6 Hz.
// Held under the chin. What is heard: the four paths in the viola's balance (each measured alone
// on played notes: the f-hole's and the pickup's x 1.6 against the viola's levels).
// (PJ_VIOLIN_OLD=1: as before the viola's fixes reached it, for listening side by side: one step a
// sample, the bow's reach fixed, no upper bank, its bow-evening table of then; its body's f-holes
// on one cell and its post as designed: src/bassbody.cc.)
static const bool kViolinOld = knob("PJ_VIOLIN_OLD", 0) > 0;
extern const BassSpec kViolinSpec = {
    {kViolinStrings[0], kViolinStrings[1], kViolinStrings[2], kViolinStrings[3]}, {55, 62, 69, 76}, 96,
    0.011, 0.26, 0.0011, 4500, 0.15, 2800, 0.35, 0.014, 170, 12, 6e4, 8.0, 5e4, 5.0,
    0.033, 0.041, 0.328 / 6, 0.050, 0.010, 45.0, 6e-6, 17.0, &kViolinBodyData,
    22.0, 2.04, 0.0374, 30.6, 0.60, 1.30, kViolinOld ? kViolinOldBowLevels : kViolinBowLevels,
    kViolinOld ? kViolinOldBowLevelLo : kViolinBowLevelLo, kViolinOld ? kViolinOldBowLevelN : kViolinBowLevelN,
    0.65, 12, 0, 72, 2.5, {0.0392, 0.0196, 0, -0.0196}, knob("PJ_PIZZ_MS", 100) / 1000, 0.0015,
    knob("PJ_ARCO_ATTACK", 0.2), 0.9,
    // (Violin.md, Step 1: the viola's three fixes. Two steps a sample; the bow's reach with its
    // force; the body's upper resonances, a violin's: higher and wider apart than the viola's)
    kViolinOld ? 1 : int(knob("PJ_VIOLIN_OS", 2)), kViolinOld ? 0 : knob("PJ_VIOLIN_BRIGHT", 0.75),
    kViolinOld ? 0 : knob("PJ_VIOLIN_BANK", 14), 1,
    // (the bank: the viola's band at the violin's size, 410 / 356 = 1.15 x its frequencies; one per
    // 95 Hz, the viola's 80 x its plates' area, 0.75 x, over their thickness, ~0.9 x)
    1100, knob("PJ_VIOLIN_HIREACH", 1) > 0 ? 14000.0 : 10000.0, 95, kBankCornerViolin,
    knob("PJ_VIOLIN_GRIP", 1), knob("PJ_VIOLIN_EAR", -1), kBowBandsSolo, kBowNew >= 1};  // (the cello's grip and ear: measured, not taken)

// The fiddle (Violin.md, Step 2): the violin with a fiddler's setup. Its body, bridge and bow the
// violin's, but the steel strings above and a flatter bridge, its top cut to a 48 mm curve
// against the violin's 42 (fiddlers' shops: 48 .. 50), so that the bow crosses to the next string
// at 0.26 x 42 / 48 = 0.23 rad and double stops and drones come easier. A little less vibrato (8
// cents in the first position, the violinist's 12), and no pizzicato (a short note in a reel is
// bowed: no key waits for it).
// Old-time fiddle cross-tuning (PJ_FIDDLE_TUNING: standard/gdae, aeae, gdgd, adae; OrchestraReview
// World p.2530): physically retunes the four open fiddle strings (scaling T ~ r^2, B ~ 1/r^2 at
// constant wire mass/length) so cross-tuned drones and open resonances speak natively.
namespace {
int fiddleOpenMidi(int s) {
  static const int kStd[4] = {55, 62, 69, 76};
  static const int kAeae[4] = {57, 64, 69, 76};
  static const int kGdgd[4] = {55, 62, 67, 74};
  static const int kAdae[4] = {57, 62, 69, 76};
  const char* t = std::getenv("PJ_FIDDLE_TUNING");
  if (t && std::strcmp(t, "aeae") == 0) return kAeae[s];
  if (t && std::strcmp(t, "gdgd") == 0) return kGdgd[s];
  if (t && std::strcmp(t, "adae") == 0) return kAdae[s];
  return kStd[s];
}
BassString fiddleTunedString(int s) {
  static const int kStd[4] = {55, 62, 69, 76};
  BassString st = kFiddleStrings[s];
  const int dm = fiddleOpenMidi(s) - kStd[s];
  if (dm != 0) {
    const double r = std::exp2(dm / 12.0);
    st.f0 *= r;
    st.tension *= r * r;
    st.stiff /= r * r;
  }
  return st;
}
}  // namespace

extern const BassSpec kFiddleSpec = {
    {fiddleTunedString(0), fiddleTunedString(1), fiddleTunedString(2), fiddleTunedString(3)},
    {fiddleOpenMidi(0), fiddleOpenMidi(1), fiddleOpenMidi(2), fiddleOpenMidi(3)}, 96,
    0.011, knob("PJ_FIDDLE_CROWN", 0.23), 0.0011, 4500, 0.15, 2800, 0.35, 0.014, 170, 12, 6e4, 8.0, 5e4, 5.0,
    0.033, 0.041, 0.328 / 6, 0.050, 0.010, 45.0, 6e-6, 17.0, &kViolinBodyData,
    22.0, 2.04, 0.0374, 30.6, 0.60, 1.30, kViolinBowLevels, kViolinBowLevelLo, kViolinBowLevelN,
    0.65, knob("PJ_FIDDLE_VIB", 8), 0, 72, 2.5, {0.0392, 0.0196, 0, -0.0196}, 0, 0.0015,
    knob("PJ_ARCO_ATTACK", 0.2), 0.9, int(knob("PJ_VIOLIN_OS", 2)), knob("PJ_VIOLIN_BRIGHT", 0.75),
    knob("PJ_VIOLIN_BANK", 14), 1, 1100, knob("PJ_VIOLIN_HIREACH", 1) > 0 ? 14000.0 : 10000.0, 95, kBankCornerViolin};

// The Transylvanian flat-bridge kontra (háromhúros brácsa; OrchestraReview Violin & viola #13):
// a village-band accompaniment viola/fiddle with a nearly flat bridge crown (PJ_KONTRA_CROWN 0.035 rad
// vs violin 0.26 / fiddle 0.23) so the bow catches three chord strings simultaneously in crisp offbeat
// accompaniment, steel strings, dry unvibrated tone (vibNat 0), and no pizzicato wait.
extern const BassSpec kKontraSpec = {
    {kFiddleStrings[0], kFiddleStrings[1], kFiddleStrings[2], kFiddleStrings[3]}, {55, 62, 69, 76}, 96,
    0.011, knob("PJ_KONTRA_CROWN", 0.035), 0.0011, 4500, 0.15, 2800, 0.35, 0.014, 170, 12, 6e4, 8.0, 5e4, 5.0,
    0.033, 0.041, 0.328 / 6, 0.050, 0.010, 45.0, 6e-6, 17.0, &kViolinBodyData,
    22.0, 2.04, 0.0374, 30.6, 0.55, 1.30, kViolinBowLevels, kViolinBowLevelLo, kViolinBowLevelN,
    0.65, 0, 0, 72, 2.5, {0.0392, 0.0196, 0, -0.0196}, 0, 0.0015,
    knob("PJ_ARCO_ATTACK", 0.2), 0.9, int(knob("PJ_VIOLIN_OS", 2)), knob("PJ_VIOLIN_BRIGHT", 0.75),
    knob("PJ_VIOLIN_BANK", 14), 1, 1100, knob("PJ_VIOLIN_HIREACH", 1) > 0 ? 14000.0 : 10000.0, 95, kBankCornerViolin};

Bass::Bass(double fs, const BassSpec& sp)
    : spec_(sp), fs_(fs * std::max(1, sp.oversample)), dt_(1 / fs_), fsOut_(fs), dtOut_(1 / fs),
      os_(std::max(1, sp.oversample)), body_(fs, *sp.body) {
  noiseK_ = float(1 - fastPow(0.7, 1.0 / os_));  // (the rosin's flicker: the same band at any rate)
  gripFlicker_ = float(sp.gripFlicker);
  bankLo_ = sp.bankLo, bankHi_ = sp.bankHi, bankStep_ = sp.bankStep, bankCorner_ = sp.bankCorner;
  // Upper body-bank Q (PJ_BODY_BANK_Q, OrchestraReview Violin #5): Q=35 (~25 c half-bandwidth) caused
  // 10-14 dB AM tremolo on +-25 c vibrato; physically damped corpus modes above 800 Hz sit near Q=20
  // on violin/viola and Q=26 on cello/bass (35 restores prior bit-for-bit).
  const double defBankQ = knob("PJ_BODY_BANK_Q", sp.strings[0].f0 > 120 ? 20.0 : 26.0);
  bankQ_ = defBankQ;
  if (sp.bankGain > 0) {
    bank_.init(fs, sp.bankLo, sp.bankHi, sp.bankStep, defBankQ, 7, sp.bankCorner);
    // Preserve total RMS radiation energy when lowering Q from 35 (unit-peak biquads scale power ~ 1/Q),
    // keeping open-E5 H2 (1318 Hz) balanced against H1 (659 Hz); 1.0 bit-for-bit at Q=35.
    bankG_ = float(sp.bankGain * std::sqrt(defBankQ / 35.0));
  }
  // The bank felt by the bridge (PJ_BANK_FEEL, x each design's kappa: what makes the bank's mean admittance at the
  // strings' termination in its band equal the grid's there, tools: the bridge probe; 0 until heard). The cello and
  // the bass get theirs (heard x PJ_BANK_LOWGAIN, 0: felt only).
  {
    static const double kFeel = knob("PJ_BANK_FEEL", 0.1);  // (0.7 with its spectral correction heard better on single notes, 2026-12-07; in pieces at 0.7 a 1-1.5 kHz hump, F5 read as its octave, pulled notes: 0.1 "better than 0, could be lower, perhaps 0.05", 2026-12-08: 0.05 itself broke the contrabass A1 (-19 c) and the fiddle E5 (its octave), 0.1 clean)
    const bool violin = &sp == &kViolinSpec || &sp == &kFiddleSpec || &sp == &kKontraSpec, viola = &sp == &kViolaSpec, cello = &sp == &kCelloSpec;
    const double kappa0 = violin ? kBankKappaViolin : viola ? kBankKappaViola : cello ? kBankKappaCello : kBankKappaBass;
    if (kFeel > 0) {
      bankKappa_ = kFeel * kappa0;
      if (sp.bankGain <= 0) {
        bankLo_ = cello ? 450 : 280, bankHi_ = cello ? 6000 : 4000, bankStep_ = cello ? 35 : 18, bankCorner_ = cello ? 2500 : 1500;
        bankG_ = float(knob("PJ_BANK_LOWGAIN", 0));
        bank_.init(fs, bankLo_, bankHi_, bankStep_, defBankQ, 7, bankCorner_);
      }
      bank_.setFeel(float(bankKappa_));
      bankSnap();  // (the solo instrument's bank, drawn here; a seat's again by its voice, bankInit)
    }
  }
  twistScale_ = knob("PJ_BODY_TWIST", 1);  // (heard on the Sarabande and the quartet: "nicer", 2026-12-06)
  if (twistScale_ > 0) twistInit(0);
  violaIdeal();
  a0Tune();
  micTop_ = float(knob("PJ_MIC_TOP", micTop_));  // (the top by the bridge in the mix; tests: 0 to hear the rest)
  kBridgeM = float(sp.bridgeM);
  kKy = kBridgeM * float(std::pow(2 * M_PI * sp.bridgeFy, 2));
  kCy = kBridgeM * 2 * float(M_PI * sp.bridgeFy * sp.bridgeQy);
  kKz = kBridgeM * float(std::pow(2 * M_PI * sp.bridgeFz, 2));
  kCz = kBridgeM * 2 * float(M_PI * sp.bridgeFz * sp.bridgeQz);
  kTailM = float(sp.tailM);
  kTailK = kTailM * float(std::pow(2 * M_PI * sp.tailF, 2));
  kTailC = kTailM * 2 * float(M_PI * sp.tailF / sp.tailQ);
  kBridgeKx = float(sp.bridgeKx);
  kBridgeCx = float(sp.bridgeCx);
  kCordK = float(sp.cordK);
  kCordC = float(sp.cordC);
  kHair = sp.hair;
  bowLen_ = sp.bowLength;
  hairSpring();
  {
    // The elastic bow (PJ_BOW_ELASTIC: 0 the bow rigid, as before; 1 stage 1, the hair's give along
    // the stroke on every bowed note; 2 stages 1 and 2, its give across too, and the stick's weight).
    //   Stage 1. The friction the rosin gives the string, the string gives back to the hair: the hair
    // is a ribbon stretched between the frog and the tip, a string of its own along its length, its
    // modes at n c / 2 Lh, c = sqrt(E / rho). Horsehair (keratin): E ~6 GPa, rho 1300 kg/m3: 2150 m/s
    // (a violin's 65 cm of hair: 1.65, 3.3, 5.0 .. kHz); the ribbon 0.2 mm hairs (mdw Vienna's
    // measurements: 0.13 .. 0.27 mm, 0.2 typical), 175 of them on a violin bow's 10 mm (150 .. 200,
    // Guettler), as many more as the hair is wider: 5.5e-6 m2 a violin's, its wave resistance
    // A sqrt(E rho) 15 kg/s (Mansour, Woodhouse & Scavone's cello model: ~10 kg/s, the 50 touching
    // hairs alone); losses Q 10 along it (theirs). Each mode is driven at the contact by its shape
    // there, sin(n pi x / Lh), x from the frog: the hair gives most at its middle (the first mode's
    // whole shape, the spring 4 E A / Lh, 1.8e5 N/m on a violin) and hardly at all near the frog and
    // the tip, where it is short to its end (E A Lh / (a b): at 5 cm from the frog 1e6 N/m). The
    // string feels it as the hair's own speed under it changing with the friction: the solve below
    // takes the hair's give at once (as it takes the string's own), the hair moving with every
    // string's friction (one hair: a double stop's strings pull at each other through it, which
    // replaces the shared spring above). Pitteroff & Woodhouse (Acustica 84, 1998, part III) found
    // the hair's compliance shaping the slipping across the hair's width and the transitions; here
    // the hair is one point wide (the shape's sinc) and only its give along the stroke counts.
    //   Stage 2 (Askenfelt & Guettler, "The bouncing bow", 1998; Guettler, "Some physical properties
    // of the modern violin bow"): across the stroke the hair is a spring by its tension, T (1/a +
    // 1/b) (a violin's 60 N: 370 N/m at the middle), in series with the string's own give under it
    // and with the stick's bending towards the tip; behind it the stick's mass as felt at the contact,
    // its moment of inertia about the frog (the hand) over the distance squared. The arm presses with
    // the force the player asks, and the hand damps the stick's swing (on the string about half its
    // critical damping: the stroke does not bounce; thrown, a tenth: it bounces: throwBow). The force
    // on the string is then the hair's spring, as the stick and the string move: zero when the hair
    // leaves it. Fitted: a violin bow (60 g, its balance 19 cm from the frog, 74 cm) bounces on a
    // rigid support at 6 Hz 8 cm from the frog and ~35 Hz 60 cm from it (Askenfelt & Guettler: 6 .. 35
    // Hz from 8 to 60 cm), on a violin's A string at 35 cm at 13.5 Hz (theirs 13 .. 14.7); the stick
    // a uniform rod's gyration about its balance point (L / sqrt 12), its bending at the contact a
    // spring of 1150 N/m x (Lh / a)^2 (35 Hz at 60 cm).
    // (The cello's elastic bow heard 2026-12-05, "better": on for the cello by default (-1); the violin, viola and bass
    // keep the rigid bow until heard; PJ_BOW_ELASTIC 0/1/2 sets every bow.)
    static const int kElastic = int(knob("PJ_BOW_ELASTIC", -1));
    elastic_ = kElastic < 0 ? (&sp == &kCelloSpec ? 1 : 0) : std::clamp(kElastic, 0, 2);
    hairLen_ = bowLen_ + 0.05;
    // The bows (research/cello.md 6.1): violin 60 g, balance 19 cm, hair 60 N [KnutBow]; viola ~70 g
    // (dealers' 68 .. 74), its balance and hair a guess between; cello 80 g (78 .. 83), hair 70 N
    // [Mansour2], balance a guess; bass (French) ~135 g (125 .. 140), hair a guess. The stick's bending
    // as heavy as it is (a guess).
    const bool violin = &sp == &kViolinSpec || &sp == &kFiddleSpec || &sp == &kKontraSpec;
    bowMass_ = violin ? 0.060 : &sp == &kViolaSpec ? 0.070 : &sp == &kCelloSpec ? 0.080 : 0.135;
    bowBalance_ = violin ? 0.19 : &sp == &kViolaSpec ? 0.185 : &sp == &kCelloSpec ? 0.175 : 0.16;
    hairT_ = violin ? 60 : &sp == &kViolaSpec ? 65 : &sp == &kCelloSpec ? 70 : 80;
    stickTip_ = 1150 * bowMass_ / 0.060;
    hairModes();
  }
  kBridgeH_ = sp.bridgeH;
  kFeet_ = sp.feet;
  kAfterLen_ = sp.afterLen;
  kBoardEnd_ = sp.boardEnd;
  farLevel_ = float(sp.farLevel);
  holeLevel_ = float(sp.holeLevel);
  pickupLevel_ = float(sp.pickupLevel);
  topLevel_ = float(sp.topLevel);
  // (PJ_BASS_FLOOR 1: endpin coupling into a wooden stage floor for the double bass — 55 Hz, Q 2.5,
  // supporting E1/A1 below its 66 Hz air resonance as the cello's floor supports C2/D2; 0: off.)
  const bool bassFloor = &sp == &kDoubleBassSpec && knob("PJ_BASS_FLOOR", 1) > 0;
  const double fg = bassFloor ? 1.1e-5 : sp.floorGain;
  const double ff = bassFloor ? 55.0 : sp.floorF;
  floorG_ = float(fg * knob("PJ_FLOOR", 1.0));  // (PJ_FLOOR 0: a dead floor)
  floorW_ = float(2 * M_PI * ff);
  floorD_ = float(2 * M_PI * ff / sp.floorQ);
  setLowModes(sp);
  setBodyNl(sp);
  setStage(sp);
  setFhole(sp);
  // The body's losses: its resonances ring for a few tenths of a second (Q
  // about 45 at the wood resonance, 45 at the air resonance).
  static const double kBodyRate = knob("PJ_BODY_RATE", 0);  // (> 0: instead of the instrument's own)
  // (PJ_BODY_STIFF_X: the wood's loss, the part rising with frequency, x; a review of 2026-12-08, a luthier's: the cello's
  // modes over 300 Hz at Q 60-85, a real cello's 25-50)
  static const double kStiffX = knob("PJ_BODY_STIFF_X", 1);
  body_.setDamping(kBodyRate > 0 ? kBodyRate : sp.bodyRate, sp.bodyStiff * kStiffX, sp.bodyAir);
  kSymp_ = knob("PJ_BASS_SYMP", 1) > 0;
  kAfter_ = knob("PJ_BASS_AFTER", 1) > 0;
  kTail_ = knob("PJ_BASS_TAIL", 1) > 0;
  kBridge_ = knob("PJ_BASS_BRIDGE", 1) > 0;
  kTmod_ = knob("PJ_BASS_TMOD", 1) > 0;
  kBoard_ = knob("PJ_BASS_BOARD", 1) > 0;
  kAlive_ = knob("PJ_BASS_ALIVE", 1);
  dipScale_ = float(knob("PJ_DIPOLE", 1.0));
  width_ = float(knob("PJ_BASS_WIDTH", 0.7));  // the two sides' difference (0: mono)
  for (int s = 0; s < kStrings; ++s) {
    // The notches: 28 mm apart, the E string on the bass side.
    str_[s].notch = float(sp.notch * (s - 1.5));
    // The bridge's crown: the bow lies along it, 16 degrees more from one
    // string to the next (the E string's stroke leans away from the top
    // towards the middle, the G string's the other way).
    str_[s].bowSin = float(std::sin(-sp.crown * (s - 1.5)));
    str_[s].bowCos = float(std::cos(-sp.crown * (s - 1.5)));
    dsAng_[s] = dsAng0_[s] = float(-sp.crown * (s - 1.5));
  }
  // A double stop's hair across its strings (Bass.h, dsPlane_; research/double_stops.md): the plane
  // (PJ_DS_PLANE) and the normal force shared through the hair between them (PJ_DS_NORMAL, x T / d).
  // Both off (0) by default: built and measured 2026-12-05, they made no combination tone or roughness
  // the measurements could tell from the run-to-run spread, and they moved a double stop's two notes
  // against each other by 2 .. 5 dB (the plane) and up to 12 dB (the normal force's push across the
  // stroke: D4 + F#4, the F#4 11 dB over itself alone): the bowed notes' regimes changing, which no
  // measurement supports. 1 turns each on, for listening.
  dsPlane_ = knob("PJ_DS_PLANE", 0) > 0;
  dsNormal_ = float(std::max(0.0, knob("PJ_DS_NORMAL", 0)));
  dsKd_ = float(hairT_ / sp.notch);
  // (the feet's contact (dsFeet): PJ_DS_IMD, kappa, 0 none; each foot's load half the strings' down-bearing.
  // 1 fitted to Caselli et al.'s measured levels. The owner heard 1 as "a bit of double stops feel"; 2 and 4
  // "did not produce the sound I am after" (2026-12-05), so it stays 1 while the bow's slip coupled through
  // the bridge is explored)
  dsImd_ = float(std::max(0.0, knob("PJ_DS_IMD", 1.0)));
  // (the double stops' set the owner chose, 2026-12-06: "I like 07-phrase-slipxfer3-spread-bands5.wav": the strings'
  // pushes through the bridge x 2 (PJ_DS_SLIPK), the whole hair between them pulling (PJ_DS_HAIR 175, _CHAIN 1), one
  // string's slip dipping the other's grip (PJ_DS_SLIPXFER 3 in bands, spread over the other's bands, _XSPREAD 1; 0.7
  // with one contact, its equal: "04-phrase-slipxfer0.7.wav is the best so far"). Each only while two strings are bowed
  // together: a single string as before.)
  bowNew_ = sp.bowNew > 0;
  bowSetup();
  // (one rosin for a double stop, PJ_DS_FLICKER: the share of the grip's flicker its bowed strings feel alike, 0 each
  // its own as before; the variance kept: sqrt(1 - r^2) own + r shared)
  {
    const double r = std::clamp(knob("PJ_DS_FLICKER", 0), 0.0, 1.0);
    dsFlickA_ = float(std::sqrt(1 - r * r)), dsFlickB_ = float(r);
  }
  // (the tailpiece rocking about its long axis, PJ_TAIL_ROCK: its frequency, Hz, 0 off (the tailpiece swings on its
  // cord only, as before); PJ_TAIL_ROCK_Q. Each string's end on it moves by its place across, the strings' spacing
  // on the bridge, as the tailpiece turns; its moment of inertia its mass x (4 spacings)^2 / 12, a plate as wide as
  // the strings' span and a margin)
  {
    const double f = knob("PJ_TAIL_ROCK", 0);
    if (f > 0) {
      const double w = 4 * sp.notch, I = sp.tailM * w * w / 12;
      tailRockI_ = float(I);
      tailRockK_ = float(I * std::pow(2 * M_PI * f, 2));
      tailRockC_ = float(I * 2 * M_PI * f / std::max(1.0, knob("PJ_TAIL_ROCK_Q", 60)));
    }
  }
  if (const char* fn = std::getenv("PJ_SLIP_LOG")) slipLog_ = std::fopen(fn, "wb");  // (tests: every bowed string's releases and captures, float64 pairs (string + 0.5 at a capture, s))
  double down = 0;
  for (int s = 0; s < kStrings; ++s) down += sp.strings[s].tension * (kSinA + kSinB);
  dsF0_ = float(std::max(1.0, 0.5 * down));
  {
    const double tau = knob("PJ_DS_IMD_SLOW", 0.08);
    dsSlowA_ = tau > 0 ? float(1 / tau) : 0.0f;
  }
  restring(sp.strings, false);
  body_.prepare();  // (its modes found now, not at the first sample: bassbody.h)
}

// The weak low modes (Bass::low_): what moves the bridge below and around the body's air resonance
// besides the body's own plates and air. Each: its frequency (Hz), Q, and its mass at the bridge
// (kg, up and down: its admittance's peak there Q / (2 pi f M)).
//   The cello (research/cello.md, 10, "The weak low modes"; the owner on the pizzicato's flesh, 2026-12-05:
// deeper is wanted, but the main resonances where the literature puts them, the depth from weaker extra
// modes, "the wood of the neck flexing somehow against the body"):
//   - 57 Hz, Q 8, 4 kg (PJ_LM_M1): the whole body and the neck bending like a beam, Bynum's 57 Hz [SSI14,
//     table 14.2]; heavily damped (the player's knees and the endpin hold it).
//   - 84 Hz, Q 15, 2 kg (PJ_LM_M2): the neck and fingerboard bending against the body, just under A0, as the
//     violin's fingerboard mode lies by its A0 (Schleske, fingerboard acoustics: 283 Hz) [E].
//   Their peaks at the bridge 5.6 and 14 mm/s/N; a tap on the bridge: 30-90 Hz +4 .. +7 dB, still 8-15 dB
//   under A0 and ~30 dB under the wood's 174 Hz; every resonance from 97 Hz up within 0.1 dB.
// The top under the bridge's feet as a nonlinear spring (an exploration, 2026-12-05: the owner, "perhaps this is
// one thing that happens nonetheless as a surface effect between the wood and lacquer or something like that"; the
// cymbals' plate trades energy between its modes, research/cello.md 10, "The top's nonlinearity"). PJ_CELLO_BODYNL_DB:
// the extra force against the linear one when a foot is pressed by PJ_CELLO_BODYNL_REF (3 N: a loud note's) statically,
// dB (-35 by the owner's ear, off to -10 heard in 5 dB steps; by the arch's shape alone ~ -66 dB, the plate's stretch
// ~ -87 dB). The top's stiffness under the
// feet, measured with the strings on (the -imp tap's displacement summed): 1.08e5 N/m under the bass foot,
// 1.07e6 under the treble foot (over the post). PJ_CELLO_BODYNL_Q / _C: the quadratic and the cubic term's shares (1, 1).
void Bass::setBodyNl(const BassSpec& sp) {
  nlR_ = 0;
  if (&sp != &kCelloSpec) return;
  const double db = knob("PJ_CELLO_BODYNL_DB", -35);  // (heard 2026-12-05: "slight preference of cello_nl_m35 over off"; -999 off)
  if (db < -150) return;
  const double fref = knob("PJ_CELLO_BODYNL_REF", 3.0), kB = 1.08e5, kT = 1.07e6;
  nlR_ = float(std::pow(10.0, db / 20));
  nlFB_ = float(fref);  // (K0 x u_ref: the reference force itself)
  nlFT_ = float(fref);
  nlInvB_ = float(kB / fref);
  nlInvT_ = float(kT / fref);
  nlQ_ = float(knob("PJ_CELLO_BODYNL_Q", 1));
  nlC_ = float(knob("PJ_CELLO_BODYNL_C", 1));
}

// The f-holes' flow (an exploration, 2026-12-05; research/cello.md 10, "The f-holes' flow"). The owner: the air
// resonances may lift themselves into others through turbulence at the f-holes, a noise or an energy "hasher"
// between them; the wings (the flaps beside the holes' eyes) can take some of it into the wood; masters carve them
// thinner, scooped. Measured in the model (C3-B3 held, no vibrato): the holes' air swings 0.7-1.5 m/s on loud notes,
// ~1 mm each way, 10-19 % of a 7 mm slot, past a sharp edge's rounding, where an orifice's flow separates and sheds.
// Three parts, on for the cello since the owner heard them (PJ_FHOLE=0 none), on the body's modes with its plugs
// (BodyModes::plug):
//   - the loss (PJ_FHOLE_LOSS, x; 1: a sharp-edged hole, discharge coefficient 0.6): -rho u|u| / (2 Cd^2) on each
//     hole's air, u its speed through the real opening (PJ_FHOLE_AREA cm^2 for both, 25 [E]; the model's plug is
//     the fit's, 208 cm^2, with the same volume flow);
//   - the turbulence (PJ_FHOLE_TURB_DB): a pressure of this many dB of the dynamic pressure rho u^2 / 2, noise
//     between PJ_FHOLE_TURB_LO and _HI Hz (200, 4000), its own draws on each side, pushing the hole's air;
//   - the wings (PJ_FHOLE_WINGS, x of their drive; 0 none): two a hole, each a cantilever across the grain from the
//     top (root PJ_FHOLE_WING_ROOT mm thick, 4.0) to its free edge by the hole (PJ_FHOLE_WING_EDGE mm, 3.5: plain;
//     ~2: scooped), 18 x 35 and 14 x 25 mm (root to edge x along the hole) [E], spruce across the grain (0.9 GPa,
//     420 kg/m^3), Q PJ_FHOLE_WING_Q (35); the frequency and the moving mass by Rayleigh's quotient on
//     1 - cos(pi x / 2 L). Driven by the pressure inside and the turbulence, heard as the volume they sweep (in the
//     far sound and at the f-hole's microphone).
void Bass::setFhole(const BassSpec& sp) {
  fhOn_ = false;
  nWing_ = 0;
  if (&sp != &kCelloSpec || knob("PJ_FHOLE", 1) <= 0) return;  // (PJ_FHOLE=0: none of it, the modes' body)
  // (Heard 2026-12-05, the chain at -10, -5, 0, +5 dB against none and the direct push: "I like the chain sounds,
  // cello_chain_m5.wav was perhaps the best for me": the loss 1, the wings 1, the turbulence -5 dB through a chain of 3.)
  fhLoss_ = float(knob("PJ_FHOLE_LOSS", 1));
  const double tdb = knob("PJ_FHOLE_TURB_DB", -5);
  fhTurb_ = tdb < -150 ? 0.0f : float(std::pow(10.0, tdb / 20));
  const double wings = knob("PJ_FHOLE_WINGS", 1);
  if (fhLoss_ <= 0 && fhTurb_ <= 0 && wings <= 0) return;
  // (The body's modes with the plugs as two more inputs and four more outputs, BodyModes::plug; PJ_FHOLE_GRID=1: the
  // grid instead, as first built, ~13 x the modes' cost.)
  if (knob("PJ_FHOLE_GRID", 0) > 0)
    body_.setGrid(true);
  else
    body_.setPlugs(true);
  fhOn_ = true;
  fhRatio_ = float(body_.plugArea() / (knob("PJ_FHOLE_AREA", 25) * 1e-4));
  const double lo = knob("PJ_FHOLE_TURB_LO", 200), hi = knob("PJ_FHOLE_TURB_HI", 4000);
  fhHpA_ = float(std::exp(-2 * M_PI * lo / fsOut_));
  fhLpA_ = float(1 - std::exp(-2 * M_PI * hi / fsOut_));
  // (the band's rms from uniform draws in [-1, 1): white of rms 1/sqrt(3); the band's share of it, one-pole
  // corners: the low-pass's noise bandwidth pi/2 hi less the high-pass's pi/2 lo, of fs/2)
  fhNorm_ = float(std::sqrt(3.0 / std::max(1e-3, (M_PI / 2) * (hi - lo) / (fsOut_ / 2))));
  // (The owner on the turbulence at -15 dB, 2026-12-05: its resonances "interesting", its noise not; "if the
  // resonances were a chain of resonances, the turbulence wouldn't surface through it but would be averaged out in
  // the chain ... and then some of them are fed with this turbulence". PJ_FHOLE_CHAIN: the turbulence reaches a
  // wing only through this many resonances at the wing's own frequency and Q, each a band-pass with a gain of one
  // at its peak (y'' + d y' + w^2 y = d w x: falling under and over it, its impulse rising as t^n over n stages):
  // the noise averaged into a narrowing band (3: the band ~0.5 x one resonance's). PJ_FHOLE_TURB_DIRECT=1: the
  // turbulence pushes the holes' air itself too, heard as it is (as first built: the hiss).)
  fhChain_ = std::clamp(int(knob("PJ_FHOLE_CHAIN", 3)), 0, kChain);
  fhDirect_ = knob("PJ_FHOLE_TURB_DIRECT", 0) > 0;
  // (PJ_FHOLE_CHAIN_AIR, x: the chain's last stage also pushes its hole's air (the mean over the side's wings), so
  // the body's own resonances are fed what the chain has averaged, not the raw noise; 0: the wings alone.)
  fhChainAir_ = float(knob("PJ_FHOLE_CHAIN_AIR", 1));
  if (wings > 0) {
    const double h0 = knob("PJ_FHOLE_WING_ROOT", 4.0) * 1e-3, h1 = knob("PJ_FHOLE_WING_EDGE", 3.5) * 1e-3,
                 q = knob("PJ_FHOLE_WING_Q", 35), E = 0.9e9, rho = 420;
    const double dims[2][2] = {{0.018, 0.035}, {0.014, 0.025}};  // (root to edge, along the hole: m)
    static bool told = false;
    for (int side = 0; side < 2; ++side)
      for (const auto& dm : dims) {
        const double L = dm[0], b = dm[1];
        const int n = 200;
        double k = 0, m = 0, vol = 0;
        for (int i = 0; i < n; ++i) {
          const double x = (i + 0.5) / n * L, h = h0 + (h1 - h0) * x / L, a = M_PI / (2 * L);
          const double phi = 1 - std::cos(a * x), phi2 = a * a * std::cos(a * x);
          k += E * b * h * h * h / 12 * phi2 * phi2 * L / n;
          m += rho * b * h * phi * phi * L / n;
          vol += b * phi * L / n;
        }
        const double w = std::sqrt(k / m);
        Wing& g = wing_[nWing_++];
        g.side = side;
        g.w2 = float(w * w);
        g.d = float(w / q);
        g.vol = float(vol);
        g.drive = float(wings * vol / m);  // (a pressure's force on the tip over its mass)
        g.cw = float(w * w / q);  // (the chain's drive: d w)
        if (!told && side == 0) std::fprintf(stderr, "  (f-hole wing %.0f x %.0f mm, %.1f -> %.1f mm: %.0f Hz, %.2f g moving)\n",
                                L * 1e3, b * 1e3, h0 * 1e3, h1 * 1e3, w / (2 * M_PI), m * 1e3);
      }
    told = true;
  }
}

// One sample of the f-holes' flow (setFhole): the pressures it adds to the holes' air, the wings' motion.
void Bass::stepFhole() {
  float push[2];
  float acc = 0;
  for (int s = 0; s < 2; ++s) {
    const float u = body_.plugVel(s) * fhRatio_;  // (the air's speed through the real opening)
    const float q = 0.6f * u * u;                 // (its dynamic pressure, rho u^2 / 2)
    float p = -fhLoss_ * (q / 0.36f) * (u < 0 ? -1.0f : 1.0f);
    float pt = 0;
    if (fhTurb_ > 0) {
      const float w = fhRng_.uniform();
      fhHp_[s] = fhHpA_ * (fhHp_[s] + w - fhHpIn_[s]);
      fhHpIn_[s] = w;
      fhLp_[s] += fhLpA_ * (fhHp_[s] - fhLp_[s]);
      pt = fhTurb_ * q * fhNorm_ * fhLp_[s];
      if (fhDirect_) p += pt;
    }
    float chainSum = 0;
    int chainN = 0;
    for (int i = 0; i < nWing_; ++i) {
      Wing& g = wing_[i];
      if (g.side != s) continue;
      float in = pt;  // (the turbulence through the chain: setFhole)
      for (int k = 0; k < fhChain_; ++k) {
        const float ca = g.cw * in - g.d * g.cv[k] - g.w2 * g.cy[k];
        g.cv[k] += ca * float(dtOut_);
        g.cy[k] += g.cv[k] * float(dtOut_);
        in = g.cy[k];
      }
      if (fhChain_ > 0) {
        chainSum += in;
        ++chainN;
      }
      const float a = g.drive * (body_.plugPress(s) + in) - g.d * g.v - g.w2 * g.x;
      g.v += a * float(dtOut_);
      g.x += g.v * float(dtOut_);
      acc += g.vol * a;
    }
    push[s] = p + (chainN > 0 ? fhChainAir_ * chainSum / float(chainN) : 0.0f);
  }
  body_.pushPlugs(push[0], push[1]);
  wingAcc_ = acc;
}

struct LowModeDef { double f, q, mass; };
// The cello on a resonant stage (PJ_CELLO_STAGE, 0: the one floor resonance as before; the owner, 2026-12-06: "a
// solo cello playing would likely be done from a pedestal or from a stage that is resonant ... an additional chain
// of low frequency resonances that go through the foot of the cello into a box or stage and then gets distributed
// from there to the room with some more delay"). The bridge's force moves the body; the endpin passes its low part
// (the pin's contact under the body's mass: 220 Hz, Q 0.7, the higher frequencies held back) into a riser's top:
// a wooden platform's plate modes, 48, 71, 97, 133, 176 Hz (Q 8 .. 16, each by its share at the pin: 0.7, 0.8, 0.5,
// 0.3, 0.15). The top's net motion pumps the riser's enclosed air (92 Hz, Q 4); the top and the air shake the stage
// floor under it (a large, heavily damped plate: 24 Hz Q 2 as a whole, 34 Hz Q 1.5, 52 Hz Q 2). Each moves on the one before it
// (its base driven: y'' + d y' + w^2 y = w^2 x), so the chain filters as it goes: the turbulence and the bow's
// noise do not reach the floor, the strings' fundamentals do. Each radiates by its velocity (riser 1, its air
// 0.3, the floor 0.25 of the riser's area-weighted share), heard later than the body by the path to its centre:
// the riser 2 ms, its air 3 ms; the floor, a large surface, from all over it: five paths 6 .. 14 ms, each a fifth,
// radiating against the riser (it moves round the riser as a plate does round a point pushed: so it adds below
// 50 Hz where with the riser's polarity, or one path, its lag cancelled the riser: -9 dB at 31 Hz, combs). The
// floor's share PJ_CELLO_STAGE_LOW_DB over the first design's (the owner, 2026-12-06, on stage_p5: "perhaps best
// ... but it could have more support for the lowest resonances, even those below cello's natural resonances"):
// at +10, +8 dB at 20 Hz, +5 at 31, +2.4 at 50, -2 at 63 .. 73, nothing from 90 Hz up (the scratch stagecal2.py).
// The riser's 48 Hz mode stays: raised, it cancels its neighbours (-6 dB at 63 .. 90 Hz).
// The whole scaled to the old floor at 73 Hz (Fuchs, a cello on a
// riser: +5 dB at the C string's fundamentals; tools: the scratch stagecal.py, the same filters as here), so that
// PJ_CELLO_STAGE_DB moves it from the measured reference: around the riser's 140 and 180 Hz it gives more, below
// 50 Hz the floor's reach, between its modes (60, 110 Hz) their antiresonances' dips. One stage, shared by every
// seat: no draws. (A Baroque cello has no endpin: there the calves would hold it; not modelled apart.)
void Bass::setStage(const BassSpec& sp) {
  stageOn_ = false;
  // (on since 2026-12-06 at +5 dB: "cello_prelude_stage_p5.wav was perhaps best"; PJ_CELLO_STAGE=0: the one floor)
  if (&sp != &kCelloSpec || knob("PJ_CELLO_STAGE", 1) <= 0) return;
  stageOn_ = true;
  auto res = [&](double f, double q, double g) {
    StageRes r;
    const double w = 2 * M_PI * f;
    r.w2 = float(w * w);
    r.d = float(w / q);
    r.g = float(g);
    return r;
  };
  pin_ = res(220, 0.7, 1);
  static const double kRiser[kRiserModes][3] = {{48, 8, 0.7}, {71, 10, 0.8}, {97, 12, 0.5}, {133, 14, 0.3}, {176, 16, 0.15}};
  for (int i = 0; i < kRiserModes; ++i) riser_[i] = res(kRiser[i][0], kRiser[i][1], kRiser[i][2]);
  box_ = res(92, 4, 1);
  floorM_[0] = res(24, 2.0, 1);
  floorM_[1] = res(34, 1.5, 1);
  floorM_[2] = res(52, 2.0, 0.6);
  stageG_ = float(4.6928e-4 * std::pow(10.0, knob("PJ_CELLO_STAGE_DB", 5) / 20));
  stageGr_ = 1.0f;
  stageGb_ = 0.3f;
  // (the floor's share, 11 dB: heard 2026-12-06, "I like cello_prelude_stage_low15.wav but perhaps a little less is
  // still better, let's go for low10.wav -- or make it low11.wav")
  stageGf_ = float(-0.25 * std::pow(10.0, knob("PJ_CELLO_STAGE_LOW_DB", 11) / 20) / kFloorTaps);
  stageDr_ = int(std::lround(0.002 * fsOut_));
  stageDb_ = int(std::lround(0.003 * fsOut_));
  for (int k = 0; k < kFloorTaps; ++k) stageDf_[k] = int(std::lround((0.006 + 0.002 * k) * fsOut_));
  stageLine_.assign(size_t(3 * (stageDf_[kFloorTaps - 1] + 1)), 0.0f);
  stageAt_ = 0;
}

// One sample of the stage's chain (setStage): its sound, to be taken from the far sound as the old floor's was.
float Bass::stepStage(float feetY) {
  const float dt = float(dtOut_);
  auto step = [dt](StageRes& r, float x) {
    const float a = r.w2 * (x - r.y) - r.d * r.v;
    r.v += a * dt;
    r.y += r.v * dt;
  };
  step(pin_, feetY);
  float yr = 0, vr = 0;
  for (StageRes& r : riser_) {
    step(r, pin_.y);
    yr += r.g * r.y;
    vr += r.g * r.v;
  }
  step(box_, yr);
  const float xf = 0.5f * (yr + box_.y);
  float vf = 0;
  for (StageRes& r : floorM_) {
    step(r, xf);
    vf += r.g * r.v;
  }
  // (each into its own delay: three rings side by side, each as long as the floor's)
  const int n = stageDf_[kFloorTaps - 1] + 1;
  stageLine_[size_t(stageAt_)] = stageGr_ * vr;
  stageLine_[size_t(n + stageAt_)] = stageGb_ * box_.v;
  stageLine_[size_t(2 * n + stageAt_)] = stageGf_ * vf;
  auto back = [&](int ring, int d) { return stageLine_[size_t(ring * n + (stageAt_ - d + n) % n)]; };
  float out = back(0, stageDr_) + back(1, stageDb_);
  for (int k = 0; k < kFloorTaps; ++k) out += back(2, stageDf_[k]);
  stageAt_ = (stageAt_ + 1) % n;
  return stageG_ * out;
}

void Bass::setLowModes(const BassSpec& sp) {
  nLow_ = 0;
  const LowModeDef* defs = nullptr;
  int n = 0;
  double on = 0;
  static const LowModeDef kCello[] = {{57, 8, knob("PJ_LM_M1", 4.0)}, {84, 15, knob("PJ_LM_M2", 2.0)}};
  if (&sp == &kCelloSpec) {
    defs = kCello;
    n = int(sizeof kCello / sizeof kCello[0]);
    on = knob("PJ_CELLO_LOWMODES", 1);  // (heard 2026-12-05: "perhaps lowmodes1 was nicest", on; 0 off, else its strength x)
    lowBowed_ = knob("PJ_CELLO_LOWMODES_BOWED", 0) > 0;  // (0: the plucked notes' alone: stepLowModes)
  }
  if (!defs || on <= 0) return;
  for (int i = 0; i < n && i < kLowModes; ++i) {
    const double w = 2 * M_PI * defs[i].f;
    LowMode& m = low_[nLow_++];
    m.w2 = float(w * w);
    m.d = float(w / defs[i].q);
    m.invM = float(on / defs[i].mass);
  }
}

// The bowed set (BassSpec::bowNew, bowNew_): the double stops' set and the hair's bands; again from vary when a section's
// seat keeps the old set.
void Bass::bowSetup() {
  const int bandsHere = std::clamp(int(knob("PJ_BOW_BANDS", bowNew_ || !seat_ ? spec_.bowBands : 1)), 1, kBandMax);
  slipK1_ = float(knob("PJ_DS_SLIPK", bowNew_ ? 2 : 1) - 1);
  // (a double stop's hair between its contacts, PJ_DS_HAIR: the hairs touching both strings, 0 off (the shared spring
  // of shareBow as before); Bass::dsHairModes. The rigid bow only: the elastic bow keeps its one contact.)
  dsHair_ = float(std::max(0.0, knob("PJ_DS_HAIR", bowNew_ ? 175 : 0)));
  dcMode_ = 0;
  if (dsHair_ > 0) {
    const double d = knob("PJ_DS_HAIR_D", 0.2e-3), area = dsHair_ * 0.25 * M_PI * d * d;
    dhEA_ = knob("PJ_DS_HAIR_E", 4.5e9) * area;
    dhRhoA_ = 1350 * area;
    dhStick_ = knob("PJ_DS_HAIR_STICK", 6e4);
    dhQ_ = std::max(1.0, knob("PJ_DS_HAIR_Q", 10));
    dhGap_ = knob("PJ_DS_HAIR_GAP", spec_.notch);
    // (the whole hair and bow in tension instead of the modal line, PJ_DS_HAIR_CHAIN: 1 every element pulls only, 2 a
    // plain spring (the comparison); Bass::dcSetup)
    dcMode_ = std::clamp(int(knob("PJ_DS_HAIR_CHAIN", bowNew_ ? 1 : 0)), 0, 2);
    if (dcMode_) dcSetup();
  }
  // (one string's slip lowering the other's grip, PJ_DS_SLIPXFER: k, 0 off; Bass.h, xferK_; research/double_stops.md 14)
  // (in bands k as 5 bands' (bandContact: x N / 5); at 16 bands 2: 3 locked the up-bow A4+C#5 and G3+G4 into another
  // regime (+1279, +470 c); 2 triggers 8 % of the up-bow's releases as 5 bands at 3 did (9 %), the down-bow's 4 % (7))
  xferK_ = float(std::max(0.0, knob("PJ_DS_SLIPXFER", !bowNew_ ? 0 : bandsHere > 5 ? 2 : bandsHere > 1 ? 3 : 0.7)));
  if (xferK_ > 0) {
    // (the delay: the hair's travel between the contacts, the strings' spacing at c = sqrt(EA / rho A) with PJ_DS_HAIR,
    // else 6 us, a violin's 11 mm at ~1.8 km/s)
    const double travel = dsHair_ > 0 && dhRhoA_ > 0 ? 1e6 * dhGap_ / std::sqrt(dhEA_ / dhRhoA_) : 6.0;
    xferD_ = std::max(0.0, knob("PJ_DS_SLIPXFER_US", travel)) * 1e-6;
    xferTau_ = std::max(0.1, knob("PJ_DS_SLIPXFER_TAU", 10)) * 1e-6;
    xferRef_ = std::max(0.0, knob("PJ_DS_SLIPXFER_REF", 11.2)) * 1e-6;
    xferCapt_ = float(std::max(0.0, knob("PJ_DS_SLIPXFER_CAPT", 0)));
    xferBack_ = float(std::max(0.0, knob("PJ_DS_SLIPXFER_BACK", 1.0 / 7)));
    xferCo_ = float(std::max(0.0, knob("PJ_DS_COSTART", 0)));
    xferMirror_ = knob("PJ_DS_HAIR_MIRROR", 0) > 0;
  }
  // (the hair across its width in bands, PJ_BOW_BANDS: N, 1 the one contact as before; Bass.h, nBand_;
  // research/bow_width.md. Each band's hairs a spring and dashpot along the stroke, K and D a metre of the ribbon's
  // width: Matusiak & Chatziioannou 2024's cello fit, 4.83e6 N/m2 and 5.77e3 kg/(s m) (PJ_BOW_BAND_K, PJ_BOW_BAND_D);
  // by default they give only the bands' differences, the contact as a whole as rigid (or elastic: PJ_BOW_ELASTIC)
  // as before (PJ_BOW_BAND_COMMON 1: the whole contact too). Between neighbouring bands the ribbon's shear across
  // its width, PJ_BOW_BAND_SHEAR N/m (0: loose hairs side by side, as the finite-width models take them). Each band's
  // rosin flicker its own, its size x (the bands' sum of squared shares)^(-e/2), e PJ_BOW_BAND_FLICK: 1 the whole
  // contact's flicker as before in sum, 0 each band's as the one contact's)
  nBand_ = std::clamp(int(knob("PJ_BOW_BANDS", bowNew_ || !seat_ ? spec_.bowBands : 1)), 1, kBandMax);
  if (nBand_ > 1) {
    bandK_ = float(knob("PJ_BOW_BAND_K", 4.83e6));
    bandD_ = float(knob("PJ_BOW_BAND_D", 5.77e3));
    bandKs_ = float(knob("PJ_BOW_BAND_SHEAR", -1));
    // (the ribbon's hairs held together by the rosin over a few hairs' width, PJ_BOW_BAND_COHERE l (2 mm, ~10 hairs): the
    // shear between neighbouring bands K l^2 / their spacing (Matusiak's K a metre of width), so the ribbon is the same
    // however finely cut; PJ_BOW_BAND_SHEAR N/m in its place when given (0: loose hairs side by side, as before). Loose,
    // at 16 bands each band's own flicker let the cello's soft C string slip 3.4 times a period and the violin's v25
    // notes 3-4 times)
    bandCohere_ = std::max(0.0, knob("PJ_BOW_BAND_COHERE", 2e-3));
    bandFlickE_ = float(knob("PJ_BOW_BAND_FLICK", 1));
    // (the flicker of the whole ribbon (the stick, the arm, the rosin's common state) and of each band's hairs; their
    // sizes c and sqrt(1 - c^2), the band's own x (its share's)^(-1/2) at PJ_BOW_BAND_FLICK 1: the hairs' rosin
    // independent, so the bands' sum flickers as the one contact did, however fine; research/bow_width.md 8)
    bandNoiseC_ = std::clamp(knob("PJ_BOW_BAND_NOISE_COMMON", 0.5), 0.0, 1.0);
    bandNoiseP_ = std::sqrt(1 - bandNoiseC_ * bandNoiseC_);
    // (the owner, 2026-12-06, of the bands3 files: "noise and rosin should be probably about 1/3 of existing values": the
    // bands' noise 1/3 in amplitude (-9.5 dB) of the default then (1), the rosin coat 1 % across and 0.67 % along)
    bandNoiseG_ = std::max(0.0, knob("PJ_BOW_BAND_NOISE", 1.0 / 3));
    // (the rosin's coat: each band's friction its own, PJ_BOW_ROSIN_VAR its rms share; along the hair PJ_BOW_ROSIN_ALONG)
    rosinVar_ = std::max(0.0, knob("PJ_BOW_ROSIN_VAR", 0.01));
    rosinAlong_ = std::max(0.0, knob("PJ_BOW_ROSIN_ALONG", 0.02 / 3));
    bandCommon_ = knob("PJ_BOW_BAND_COMMON", 0) > 0;
    bandWave_ = knob("PJ_BOW_BAND_WAVE", 1) > 0;
    bandXs_ = float(std::clamp(knob("PJ_BOW_BAND_XSPREAD", bowNew_ ? 1 : 0), 0.0, 1.0));  // (PJ_DS_SLIPXFER with bands: 0 band to the same band)  // (a double stop's bands: each band's hairs carry its differences to the other string's same band)
    seedBands(0);
    if (const char* fn = std::getenv("PJ_BAND_LOG"); fn && !bandLog_) bandLog_ = std::fopen(fn, "wb");  // (tests: every band's release and capture: string, band, 1 / 0, s)
  }
}

void Bass::vary(unsigned seat) {
  seat_ = seat;
  // (a section's seat: its hair in fewer bands, PJ_BOW_BANDS_SEAT (8, half a vector): 24 seats at 16 cost ~3 cores;
  // the solo instrument is the one heard alone)
  // (the bands' set by default (BassSpec::bowNew): a seat keeps the one contact and the old set, as heard in the sections;
  // PJ_BOW_NEW_SEAT 1 gives it the set at PJ_BOW_BANDS_SEAT bands. Asked for by PJ_BOW_BANDS, a seat's bands as before)
  static const bool kSeatNew = knob("PJ_BOW_NEW_SEAT", 0) > 0;
  if (seat > 0 && bowNew_ && !kSeatNew) {
    bowNew_ = false;
    bowSetup();
  }
  if (seat > 0 && nBand_ > 1) nBand_ = std::clamp(int(knob("PJ_BOW_BANDS_SEAT", 8)), 1, nBand_);
  Rng r(streamSeed(Stream::kBowBuildSeat, seat));
  fhRng_ = Rng(streamSeed(Stream::kFholeTurb, seat));
  auto u = [&]() { return r.sym(); };  // -1 .. 1
  body_.setVariation(idealPlate_ * (1 + 0.12 * u()), idealAir_ * (1 + 0.08 * u()));  // (about the design's, violaIdeal)
  body_.setDamping(body_.dampRate() * (1 + 0.25 * u()), body_.dampStiff() * (1 + 0.25 * u()), body_.dampAir() * (1 + 0.25 * u()));
  a0Tune();  // (the seat's own air, then towards the piece's harmony)
  kBridgeM *= float(1 + 0.08 * u());
  micFar_ *= float(1 + 0.2 * u());
  micHole_ *= float(1 + 0.2 * u());
  micPickup_ *= float(1 + 0.2 * u());
  micTop_ *= float(1 + 0.2 * u());
  if (body_.lobesWanted()) lobeMix();  // (the lobes on the seat's own mix)
  // Its upper resonances its own. (A violin alone has no bank of them yet: in a section each
  // gets one, a violin's higher and wider apart than the viola's, so that the section's violins
  // differ above 1 kHz too, where recorded violins differ as much as below.)
  const bool violin = spec_.strings[0].f0 > 150;
  if (bankG_ <= 0 && violin) bankG_ = 14;
  if (bankG_ > 0 || bankKappa_ > 0) {
    bankG_ *= float(1 + 0.3 * u());
    const double baseQ = knob("PJ_BODY_BANK_Q", spec_.strings[0].f0 > 120 ? 20.0 : 26.0);
    bankQ_ = baseQ * (1 + 0.15 * u());
    bankInit(voice_);  // (by the voice, as Bass::seed draws it; was 7 + seat on kBodyBank, alike between sections)
  }
  // Its low modes its own: the neck's and the body's bending within +-6 % (a whole-body mode
  // follows the wood's stiffness and the neck's set; drawn last, the draws above as before).
  for (int i = 0; i < nLow_; ++i) {
    const float k = float(1 + 0.06 * u());
    low_[i].w2 *= k * k;
    low_[i].d *= k;
  }
  body_.prepare();
}

void Bass::restring(const BassString* strings, bool stopStiff) {
  stopStiff_ = stopStiff;
  for (int s = 0; s < kStrings; ++s) {
    // PJ_BASS_OLDGUT (0..1): plain gut as on 1950s records, where the
    // fundamental dies at 20-34 dB/s (measured: Ella Fitzgerald's "Body and
    // Soul", Louis Armstrong's "On the Sunny Side of the Street"); the
    // default strings ring about twice as long.
    BassString def = strings[s];
    const double old = knob("PJ_BASS_OLDGUT", 0);
    def.loss0 *= 1 + 1.6 * old;
    def.loss1 *= 1 + 0.5 * old;
    def.f0 *= std::exp2(keyCents(spec_.open[s]) / 1200);  // (the piece's maqam: src/maqam.h)
    setStringDef(s, def);
  }
  sumEAL_ = sumEALa_ = 0;
  for (const Str& s : str_) {
    sumEAL_ += float(s.def.ea / s.def.length);
    sumEALa_ += float(s.def.ea / kAfterLen_);
  }
}

void Bass::setStringDef(int si, const BassString& def) {
  Str& s = str_[si];
  s.def = def;
  s.len = s.lenFrom = s.lenTo = def.length;
  s.stopped = false;
  std::memset(s.finger, 0, sizeof s.finger);
  std::memset(s.q, 0, sizeof s.q);
  std::memset(s.v, 0, sizeof s.v);
  for (int k = 1; k <= kModes; ++k)
    // The bridge end moves by u: y = (fixed-end modes) + (x / L) u, and x / L
    // in sines is sum 2 (-1)^(k+1) / (k pi) sin(k pi x / L).
    s.bridgeIn[k - 1] = float(-2 * ((k & 1) ? 1.0 : -1.0) / (k * M_PI));
  tune(s);
  // Behind the bridge: the same string, kAfterLen long, from the tailpiece
  // (x = 0) to the bridge (x = La); wrapped and short: it dies fast.
  const double mu = def.tension / std::pow(2 * def.length * def.f0, 2);
  const double fa = def.f0 * def.length / kAfterLen_;
  for (int k = 1; k <= kAfter; ++k) {
    const double w = 2 * M_PI * k * fa * std::sqrt(1 + 4 * def.stiff * k * k);
    const bool on = w < 2 * M_PI * 0.45 * fs_;
    s.aw[k - 1] = float(w);
    s.acs[k - 1] = float(std::cos(w * dt_));
    s.asn[k - 1] = float(std::sin(w * dt_));
    // (A passive resonator: it takes energy from the bridge's motion and gives it back, to the
    // bridge and into the tailpiece's cord and wrappings, within a few dozen cycles: Q ~40.)
    static const double kAfterQ = knob("PJ_AFTER_Q", 40);
    s.adecay[k - 1] = on ? float(std::exp(-std::max(5.0 + 4.0 * k, 0.5 * w / kAfterQ) * dt_)) : 0.0f;
    s.aInB[k - 1] = float(-2 * ((k & 1) ? 1.0 : -1.0) / (k * M_PI));
    s.aInT[k - 1] = float(-2 / (k * M_PI));
    s.aSlopeB[k - 1] = float(k * M_PI / kAfterLen_ * ((k & 1) ? -1.0 : 1.0));
    s.aSlopeT[k - 1] = float(k * M_PI / kAfterLen_);
    s.aq[k - 1] = s.av[k - 1] = 0;
  }
  s.aInvModalMass = float(2 / (mu * kAfterLen_));
}

void Bass::tune(Str& s) {
  const BassString& d = s.def;
  const double len = s.len * std::exp2(-s.bendCents / 1200);
  const double mu = d.tension / std::pow(2 * d.length * d.f0, 2);  // kg/m
  const double f1 = d.f0 * d.length / len;
  // Each overtone's own character (fixed per string and overtone). (The draw is the instrument:
  // one in eight lets the double bass's E1 lose its fundamental to its octave, or puts a bowed A5
  // more than 10 c off; the old hash's happened to be a good one, and so is this one's set 1. Stream::kBowOvertone's,
  // 2026-12-06: of five draws tried on the strings' tests at the one contact, this one alone kept the contrabass, the
  // cello and the double bass passing; four others broke the contrabass's octave, the cello's bow turns or its double
  // stops' tuning)
  auto rnd = [&](int k, int salt) {  // -1 .. 1, one draw from a stream of its own
    // (the solo instrument's from its own stream, Stream::kBowOvertone (2026-12-06: was a hand-made (1 << 40) | ..., a
    // re-roll the owner allows); a section's each its own)
    const uint32_t f = uint32_t(int(d.f0 * 16));
    // (a second solo instrument of the kind, voice_ > 0, e.g. the quartet's second violin: its own, kBowOvertoneVoice;
    // they drew alike before, seedaudit 2026-12-06)
    const uint32_t sk = (uint32_t(salt) << 8) | uint32_t(k);
    return Rng(seat_ != 0  ? streamSeed(Stream::kBowOvertoneSeat, f, sk, seat_)
               : voice_ == 0 ? streamSeed(Stream::kBowOvertone, f, sk)
                             : streamSeed(Stream::kBowOvertoneVoice, f, sk, voice_)).sym();
  };
  const double open = s.stopped ? 1.0 : 0.33;
  // (restring's stopStiff: the stopped string's stiffness by its own length, B ~ 1 / l^2, and the
  // finger where the fundamental is in tune; PJ_VIOLIN_STIFF=1 applies measured violin/fiddle B
  // values with capped stopped-length scaling and tuneTo normalization; 0 restores old supple constants.)
  static const bool kVlnStiff = knob("PJ_VIOLIN_STIFF", 1) > 0;
  const bool vlnModern = kVlnStiff && !stopStiff_ &&
                         (&spec_ == &kViolinSpec || &spec_ == &kFiddleSpec || &spec_ == &kKontraSpec);
  double baseStiff = d.stiff;
  if (vlnModern) {
    static constexpr double kVlnB[4] = {2.2e-4, 1.2e-4, 7.5e-5, 4.5e-5};
    static constexpr double kFidB[4] = {2.4e-4, 1.4e-4, 8.5e-5, 4.5e-5};
    const int si = int(&s - str_);
    baseStiff = (&spec_ == &kViolinSpec ? kVlnB : kFidB)[std::clamp(si, 0, 3)];
  }
  const double stiff = (stopStiff_ || vlnModern)
                           ? std::min(vlnModern ? 2.5e-3 : 1.0, baseStiff * std::pow(d.length / std::max(1e-4, s.len), 2))
                           : d.stiff;
  static const double kTuneK = knob("PJ_BASS_TUNEK", 2);
  const double tuneTo = (stopStiff_ || vlnModern) ? std::sqrt(1 + stiff * kTuneK * kTuneK) : 1.0;
  // (high on a lower string, above its 7th semitone: a string loses about the same share of its energy each cycle, and
  // its overtones there run faster than the open string's of the same rank: the rank's losses x (open / sounding /
  // 1.5)^PJ_HIGH_LOSS (1); the wound low strings high up are veiled so. The top string as before: heard and approved)
  static const double kHighLoss = knob("PJ_HIGH_LOSS", 1);
  const double lenRatio = d.length / std::max(1e-4, len);
  const double highLoss = highVeil_ && s.stopped && &s - str_ < kStrings - 1 && lenRatio > 1.5 && kHighLoss > 0 ? fastPow(lenRatio / 1.5, kHighLoss) : 1.0;
  for (int k = 1; k <= kModes; ++k) {
    const int i = k - 1;
    // A gut string is not uniform: every overtone a little off (up to 3 c).
    const double f = k * f1 * std::sqrt(1 + stiff * k * k) / tuneTo * (1 + kAlive_ * 0.0017 * rnd(k, 1));
    // The string's own losses (each overtone's a little its own); a stopped
    // string ends on a fingertip, which takes more of every mode, the high
    // ones most.
    // (An open string ends on the nut, hard wood: it rings longest.)
    // (The fingertip's flesh takes the highest overtones most: above ~3 kHz an open string, on the
    // nut, shines and a stopped one less so.)
    static const double kFingerHi = knob("PJ_FINGER_HI", 15);
    const double fingerHi = s.stopped ? kFingerHi * std::pow(f / 4000, 2) : 0.0;
    // (the finger's own part, its flesh: the stopped string's 0.2 of the string's losses over the open one's, the 0.3 +
    // 0.12 k and the highs; a share of it let go as the press eases, setFingerEase)
    const double own = d.loss0 + d.loss1 * highLoss * fastPow(k, 1.2);
    const double loss = (s.stopped && s.ease > 0 ? own + (0.2 * own + 0.3 + 0.12 * k + fingerHi) * (1 - s.ease)
                                                 : own * (s.stopped ? 1.2 : 0.7) + (s.stopped ? 0.3 + 0.12 * k : 0.0) + fingerHi) *
                        (1 + kAlive_ * 0.25 * rnd(k, 2));
    for (int dir = 0; dir < 2; ++dir) {
      // Along the top (z) the ends give differently than towards it (y):
      // z's pitch is up to 0.3 % off y's (the low overtones least), and it loses a little less (the
      // bridge passes it to the body less well).
      // (Most of the difference is the soft fingertip's: an open string, on
      // the nut, has a third of it, and its pitch stands still.)
      const double fd = dir == 0 ? f : f * (1 + kAlive_ * open * (0.0012 + 0.0008 * rnd(k, 3)) * std::min(1.6, 0.4 + 0.2 * k));
      const double w = 2 * M_PI * fd;
      const bool on = fd < 0.45 * fs_;
      s.w[dir][i] = float(w);
      s.wdt[dir][i] = float(w * dt_);
      s.cs[dir][i] = float(std::cos(w * dt_));
      s.sn[dir][i] = float(std::sin(w * dt_));
      s.decay[dir][i] = on ? float(std::exp(-loss * (dir == 0 ? 1.0 : 0.85) * dt_)) : 0.0f;
      s.dw[dir][i] = s.decay[dir][i] / float(w);
    }
    // The plane of the swing turns slowly: up to 0.3 turns a second, either
    // way (the low overtones least: the note itself must not come and go).
    s.turn[i] = float(kAlive_ * open * 2 * M_PI * (0.20 + 0.12 * rnd(k, 4)) * std::min(1.0, 0.1 + 0.15 * k) *
                      (rnd(k, 5) > 0 ? 1 : -1) * dt_);
    s.slope[i] = float(k * M_PI / len * ((k & 1) ? -1.0 : 1.0));  // d/dx sin(k pi x / L) at x = L
    // Stretch: dT / T = (EA / T) / (2 L) * integral of slope^2 = sum of this q^2.
    s.stretch[i] = float(d.ea / d.tension * 0.25 * std::pow(k * M_PI / len, 2));
  }
  s.invModalMass = float(2 / (mu * len));
  // The fingerboard under the string: from the stopping finger (or the nut)
  // to its end, kBoardEnd from the bridge; the string's height over it grows
  // from the finger to the action at its end. kBoard points along it.
  const double span = len - kBoardEnd_;
  for (int p = 0; p < kBoard; ++p) {
    // (Closer together near the finger, where the string lies lowest: there a
    // low action lets it graze the board through the note.)
    const double u = (p + 1.0) * (p + 1.0) / (kBoard * kBoard);
    const double x = span > 0.05 ? span * u : -1;
    s.clear[p] = x > 0 ? float(0.0002 + action_ * d.action * (span / (d.length - kBoardEnd_)) * u) : 1e9f;
    for (int k = 1; k <= kModes; ++k) s.board[p][k - 1] = x > 0 ? float(std::sin(k * M_PI * x / len)) : 0.0f;
  }
  if (s.bowOn) bowShape(s);
}

// The bow's hair at bowDist from the bridge: each mode's shape averaged over
// its width.
void Bass::bowShape(Str& s) {
  const double x = std::clamp(s.len - s.bowDist, 0.03 * s.len, 0.97 * s.len);
  double sum = 0, br = 0, tap[kModes], reach = 0.5;
  for (int k = 1; k <= kModes; ++k) {
    const int i = k - 1;
    const double a = k * M_PI * kHair / (2 * s.len);
    // (Modes turning more than ~0.5 rad a sample, above 3.8 kHz, are left
    // to themselves, the more the higher: the hair is too wide and soft for
    // them, and a force held for a sample is too coarse.)
    static const double kWmaxEnv = knob("PJ_BOW_WMAX", 0);
    // (A high note, fundamental 400 .. 800 Hz, back to 0.5: driven further it plays flat.)
    // (bowWmax is what a step turns at 48 kHz; a step here is 1 / oversample of that. The bow's
    // force moves it, BassSpec::bowBright, never past 0.5 rad a step at more than one step a sample.)
    const double wRef = (kWmaxEnv > 0 ? kWmaxEnv : spec_.bowWmax) / os_;
    // (At one step a sample the reach cannot grow past 0.5 rad: the force only narrows it below
    // f, the softer the stroke the rounder the corner it leaves: the cello and the double bass.)
    // (PJ_VIOLIN_HIREACH=1, OrchestraReview Violin & viola #3: at os_ > 1 (96 kHz violin/viola),
    // open the bow-reach cap from 0.5 rad (7.6 kHz) to 0.72 rad (~11.0 kHz) with a gentler 4th-order
    // roll-off above kWmax so G/D strings radiate above 8 kHz while keeping high notes above 400 Hz in tune.)
    static const bool kHiReach = knob("PJ_VIOLIN_HIREACH", 1) > 0;
    static const bool kTopHill = knob("PJ_VIOLIN_TOPHILL", 1) > 0;
    static const bool kCelloVel = knob("PJ_CELLO_VEL_EVEN", 1) > 0;
    const double wCap = kHiReach ? 0.72 : 0.5;
    // (PJ_CELLO_VEL_EVEN=1, OrchestraReview Low Strings #9: on cello C/G strings at f..ff where bowBright
    // already crossed 1.0 at v80, let wTop grow gently up to 1.18 * wRef (~4.5 kHz) instead of flattening
    // at 1.0, leaving pp..mf (bowBright <= 1.0) bit-for-bit untouched; 0 restores prior.)
    const double celloBoost = kCelloVel && os_ == 1 && &spec_ == &kCelloSpec && (&s - str_) <= 1 && s.bowBright > 1.0f
                                  ? 1.0 + 0.18 * std::clamp((double(s.bowBright) - 1.0) / 0.8, 0.0, 1.0)
                                  : 1.0;
    // (PJ_VIOLIN_VEL_BRIGHT=1, OrchestraReview L72: steeper violin bowBright scaling (pow 1.45,
    // neutral at 1.0, floored at 0.30) so soft E5 stays warm and 4-8 kHz rises cleanly across
    // v40 -> v110 even with E5's +4 dB bow-level evening; 0 restores prior.)
    static const bool kVlnVelBr = knob("PJ_VIOLIN_VEL_BRIGHT", 1) > 0;
    const double brEff = (kVlnVelBr && os_ > 1 && &spec_ == &kViolinSpec)
                             ? std::clamp(fastPow(double(s.bowBright), 1.45), 0.30, 3.0)
                             : double(s.bowBright);
    const double wTop = os_ > 1 ? std::min(wCap, wRef * brEff) : wRef * std::min(1.0f, s.bowBright) * celloBoost;
    const double f0Hz = s.w[0][0] / (2 * M_PI);
    double kWmax = wTop <= 0.5 ? wTop : wTop - (wTop - 0.5) * std::clamp((f0Hz - 400) / 400, 0.0, 1.0);
    // (PJ_VIOLIN_TOPHILL=1, OrchestraReview Violin & viola #9: above 1100 Hz (E6..C7) on os_ > 1 violin/fiddle,
    // smoothly reopen kWmax with bowBright up to 0.68 rad so A6-C7 H2 sits within ~10 dB of H1 and E6 upper
    // harmonics grow with velocity, leaving 400..1100 Hz (E5, A5) untouched; 0 restores prior.)
    if (kTopHill && os_ > 1 && wTop > 0.5 && f0Hz > 1100.0) {
      const double topW = std::clamp((f0Hz - 1100.0) / 500.0, 0.0, 1.0);
      kWmax = std::min(0.68, kWmax + (wTop - kWmax) * topW);
    }
    const double r = s.wdt[0][i] / kWmax;
    // Keep steep 6th-order roll-off in the passband (r <= 1) and on soft strokes (bowBright <= 1)
    // so pianissimo/piano notes stay warm; open smoothly toward 4th-order above kWmax only at f/ff.
    const double r2 = r * r, r4 = r2 * r2, r6 = r4 * r2;
    const double hiBlend = kHiReach && os_ > 1 && r > 1.0 ? std::clamp((double(s.bowBright) - 1.0) / 0.5, 0.0, 1.0) : 0.0;
    const double taper = hiBlend > 0.0 ? (1.0 - hiBlend) / (1.0 + r6) + hiBlend / (1.0 + r4) : 1.0 / (1.0 + r6);
    reach = kWmax;
    // (Under a finger lying at 1/n of the string only every n-th mode lives:
    // the bow drives those.)
    // The hair across its width: flat, the mode's shape averaged evenly (sin a / a); tilted, over
    // the part that touches, weighted by its pressure (setBowTilt).
    double across;
    if (s.bowTilt < 0.01) {
      across = std::sin(k * M_PI * x / s.len) * (a > 1e-9 ? std::sin(a) / a : 1.0);
    } else {
      const double t = s.bowTilt, w = kHair * (1 - 0.6 * t);
      // (u from the bridge: the touching part is the ribbon's far side; its pressure rises
      // from 1 - t at its bridge edge to 1 + t at its far edge)
      static const double kG[5] = {-0.9061798459, -0.5384693101, 0, 0.5384693101, 0.9061798459};
      static const double kW[5] = {0.2369268851, 0.4786286705, 0.5688888889, 0.4786286705, 0.2369268851};
      double num = 0, den = 0;
      for (int g = 0; g < 5; ++g) {
        const double p = (1 + t * kG[g]) * kW[g], u = 0.5 * (kHair - w) + 0.5 * w * kG[g];
        num += p * std::sin(k * M_PI * std::clamp(x - u, 0.0, s.len) / s.len);
        den += p;
      }
      across = num / den;
    }
    const double sh = s.decay[0][i] > 0 && k % s.touchN == 0 ? taper * across : 0.0;
    tap[i] = s.decay[0][i] > 0 && k % s.touchN == 0 ? taper : 0.0;
    s.bowShape[i] = float(sh);
    sum += sh * sh;
    br += sh * s.bridgeIn[i];
  }
  s.bowSum = float(sum);
  s.bowBr = float(br);
  s.bowBrightAt = s.bowBright;
  s.bowTiltAt = s.bowTilt;
  // The twist's wave resistance: kTors x the string's own, sqrt(T mu).
  const double mu = s.def.tension / std::pow(2 * s.def.length * s.def.f0, 2);
  static const double kTors = knob("PJ_BOW_TORS", 2.0);
  s.bowTwR = float(2 * M_PI * 4 * s.def.f0);
  s.bowTors = kTors > 0 ? float(1 / (2 * kTors * std::sqrt(s.def.tension * mu))) : 0.0f;
  // The twist's own modes (PJ_BOW_TWIST_MODES, 1: on; 0: the spring alone). The torsional waves run kTorsRatio x as fast as
  // the transverse (research/cello.md 1.1: a cello's Dominant D 5.2; a plain steel E ~7; gut slower), so the twist rings at
  // its own harmonic series over the stopped length: n x ratio x the note, at Q 20 (gut) .. 45 (nylon), each mode's mass
  // Z_R L / (2 c_T), Z_R the twist's wave resistance as above (kTors x Z0). The modes under the bow's reach (the transverse
  // modes' taper, bowWmax x the force's brightness: driven 15 kHz up, past the transverse's 1..4 kHz, the twist took a
  // soft cello note's contact over, 2..5 slips a period), and of those only the first PJ_TWIST_NMAX (1): the model's
  // transverse modes give the contact a small share of a real string's give (a cello C's 0.028 m/(N s) against 1 / 2 Z0,
  // 0.34), so the twist's upper modes, in proportion to a real string's, outweighed them: the second, on a harmonic (the
  // violin's gut 2 x 4 = 8th, the cello's 2 x 5.2 ~ 10th), split soft notes into 3 slips a period, the 5th to 16th
  // stuck loud ones (a violin G f 0.26 slips a period, 10 dB down and noisy). The first alone: caught once a period
  // everywhere the spring was, the contrabass's E1 pp better (2.2 -> 1.0); the rest of the twist's give stays a resistance
  // on the spring (bowTwR), so the bow sees the same instant give as before, and the twist's ringing on top.
  static const double kTwOn = knob("PJ_BOW_TWIST_MODES", 1);
  s.tN = 0, s.tY = 0, s.tRes = s.bowTors;
  if (kTwOn > 0 && kTors > 0) {
    static const double kRatio = knob("PJ_TORS_RATIO", 5.2), kQ = knob("PJ_TORS_Q", 40);
    static const double kRx = knob("PJ_TORS_RX", 1), kQx = knob("PJ_TORS_QX", 1);  // (each string's ratio and Q, x)
    const double ratio = kRx * (s.def.torsRatio > 0 ? s.def.torsRatio : kRatio), q = kQx * (s.def.torsQ > 0 ? s.def.torsQ : kQ);
    const double c = 2 * s.def.length * s.def.f0, cT = ratio * c;
    const double zR = kTors * std::sqrt(s.def.tension * mu), m = zR * s.len / (2 * cT), f1 = cT / (2 * s.len);
    double y = 0;
    static const int kTwMax = int(knob("PJ_TWIST_NMAX", 1));
    static const double kTwCut = knob("PJ_TWIST_CUT", 1);
    for (int n = 1; n <= std::min(kTwMax, int(Bass::kTwModes)); ++n) {
      const double w = 2 * M_PI * n * f1, wd = w * dt_;
      if (wd > kTwCut * reach) break;  // (the bow's reach as the transverse modes'; PJ_TWIST_CUT x it)
      const double a = n * M_PI * kHair / (2 * s.len);
      const double sh = std::sin(n * M_PI * x / s.len) * (std::sin(a) / a) / (1 + std::pow(wd / reach, 6));
      const int i = s.tN++;
      s.tcs[i] = float(std::cos(wd)), s.tsn[i] = float(std::sin(wd));
      s.tdec[i] = float(std::exp(-w / (2 * q) * dt_)), s.tw[i] = float(w), s.tsh[i] = float(kTwOn * sh);
      y += kTwOn * kTwOn * sh * sh;
    }
    for (int i = s.tN; i < Bass::kTwModes; ++i) s.tq[i] = s.tv[i] = 0;
    s.tInvM = float(1 / m);
    s.tY = float(dt_ * y / m);
    s.tRes = std::max(0.0f, s.bowTors - s.tY);
    // (the twist's give held still, as the spring alone gave it, bowTors / bowTwR: the modes' own, sum sh^2 / (M w^2), and
    // the rest the spring's, stiffened to make up the same: so the most force the string bears stays where it was)
    double cm = 0;
    for (int i = 0; i < s.tN; ++i) cm += double(s.tsh[i]) * s.tsh[i] / (double(s.tw[i]) * s.tw[i]);
    cm /= m;
    const double cOld = s.bowTors / s.bowTwR, cRest = std::max(0.1 * cOld, cOld - cm);
    s.tR = float(std::min(s.tRes / cRest, 0.5 / dt_));
    if (std::getenv("PJ_TWIST_DEBUG"))
      std::fprintf(stderr, "twist: f0 %.1f len %.3f ratio %.2f q %.0f n %d f1 %.0f Hz M %.2e tY %.4f tors %.4f modal %.4f cOld %.2e cm %.2e R %.0f/%.0f\n", s.def.f0,
                   s.len, ratio, q, s.tN, f1, m, s.tY, s.bowTors, dt_ * s.invModalMass * s.bowSum, cOld, cm, s.tR, s.bowTwR);
  }
  if (nBand_ > 1) bandShapes(s, tap, x);
}

// (PJ_BOW_BANDS: each band's rosin flicker a stream of its own, by the voice, the string and the band)
static_assert(alignof(Bass) >= 64, "the bands' arrays a vector apart");
void Bass::noteSeed(unsigned when) {
  const unsigned v = voice_ & 0xffff, t = when & 0xffff;
  rng_.reseed(streamSeed(Stream::kBowNoteNoise, v, t, 0));
  fhRng_.reseed(streamSeed(Stream::kBowNoteNoise, v, t, 1));
  if (nBand_ > 1)
    for (int si = 0; si < kStrings; ++si)
      for (int b = 0; b < kBandMax; ++b) bandRng_[si][b].reseed(streamSeed(Stream::kBowNoteNoise, v, t, unsigned(16 + si * kBandMax + b)));
}

void Bass::seedBands(unsigned v) {
  // (tests: PJ_BOW_DRAW d > 0, another draw of the bands' flicker and the rosin's coat for the same voice. The bands are
  // chaotic (a 1e-6 change decorrelates a held note within ~1 s), so a count over one note is one draw of many: the
  // tests judge several)
  static const unsigned kDraw = unsigned(std::max(0.0, knob("PJ_BOW_DRAW", 0)));
  for (int si = 0; si < kStrings; ++si)
    for (int b = 0; b < kBandMax; ++b)
      bandRng_[si][b].reseed(streamSeed(Stream::kBowBandFlicker, v, kDraw ? (kDraw << 2) | unsigned(si) : unsigned(si), unsigned(b)));
  // The bow's rosin coat (Bass.h, rosinS_): drawn once for this bow, the player's (by the voice: every string under it
  // the same coat), not in time. Each band's static and sliding friction x (1 + var z), z of rms 1 (uniform), the two
  // partly alike (a thicker coat grips more and drags more: r 0.7); along the hair the coat's knots, rms 1 too.
  Rng r(kDraw ? streamSeed(Stream::kBowRosin, v, kDraw) : streamSeed(Stream::kBowRosin, v));
  const double k = std::sqrt(3.0), rr = 0.7, rs = std::sqrt(1 - rr * rr);
  for (int b = 0; b < kBandMax; ++b) {
    const double z1 = k * r.sym(), z2 = rr * z1 + rs * k * r.sym();
    rosinS_[b] = 1 + rosinVar_ * z1;
    rosinD_[b] = 1 + rosinVar_ * z2;
  }
  for (int q = 0; q < kRosinKnots; ++q)
    for (int b = 0; b < kBandMax; ++b) rosinK_[q][b] = k * r.sym();
}

// The hair across its width in bands (PJ_BOW_BANDS; Bass.h, nBand_): the touching part of the ribbon (flat: all of
// it; tilted: its far side, setBowTilt's) cut into N bands of equal width, band 0 nearest the bridge. Each band's
// shape: each mode's averaged over the band (sin a / a), the same taper as the one contact's; its share of the weight
// by setBowTilt's pressure at its middle. Flat, the bands' shapes average to the one contact's exactly. Ys: the
// string's give from one band to another within a step (dt / modal mass x sum of shape x shape).
int Bass::bandCount(const Str& s) const {
  static const double kStep = knob("PJ_BOW_BAND_STEP", 0.35);
  const double cdt = 2 * s.def.length * s.def.f0 * dt_;
  return nBand_ <= 2 || kStep <= 0 ? nBand_ : std::clamp(int(kHair / (kStep * cdt)), 2, nBand_);
}

void Bass::bandShapes(Str& s, const double* taper, double x) {
  const int si = int(&s - str_);
  Bands& B = bands_[si];
  // (each string's bands no narrower than PJ_BOW_BAND_STEP (0.35) of the way its waves go in a step: c dt, the string's
  // wave speed 2 L f0, the same stopped or open. A corner crosses the whole ribbon in a step or two on a fast string,
  // and the step then catches every band at once, the bridge's band over its limit at the catch and let go again: the
  // violin's E string stopped high (c dt 4.5 mm at two steps a sample, 16 bands of 0.62 mm) at ff slipped 2-3 times a
  // period at any force from 0.8 to 1.7 x the one contact's; with 5 or 6 bands (1.7-2 mm) once (0.99-1.04, 7 notes,
  // 3 draws), with 8 (1.25 mm) in half the draws twice. Four steps a sample did it too, at twice the cost. So the
  // violin's G and D strings keep 16 bands and 14, its A 9 and E 6; the viola's C and G 16, D 12, A 8)
  B.n = bandCount(s);
  const int N = B.n;
  const double t = s.bowTilt < 0.01 ? 0.0 : double(s.bowTilt), w = kHair * (1 - 0.6 * t);
  double pSum = 0, p2 = 0;
  for (int b = 0; b < N; ++b) {
    const double g = 1 - (2 * b + 1.0) / N;  // (+1 the far edge ... band 0 nearest the bridge: g near -1)
    const double gb = -g;                   // (the pressure's coordinate: -1 at the bridge's side)
    const double xb = std::clamp(x - 0.5 * (kHair - w) - 0.5 * w * gb, 0.0, s.len);
    B.at[b] = float(s.len - xb);
    B.wt[b] = float(1 + t * gb);
    pSum += B.wt[b];
    for (int k = 1; k <= kModes; ++k) {
      const double a = k * M_PI * (w / N) / (2 * s.len);
      B.shape[b][k - 1] = float(taper[k - 1] * std::sin(k * M_PI * xb / s.len) * (a > 1e-9 ? std::sin(a) / a : 1.0));
    }
  }
  for (int b = 0; b < N; ++b) B.wt[b] = float(B.wt[b] / pSum), p2 += double(B.wt[b]) * B.wt[b];
  if (std::getenv("PJ_BAND_DEBUG")) {
    const double mu = s.def.tension / std::pow(2 * s.def.length * s.def.f0, 2), z = std::sqrt(s.def.tension * mu);
    double g = 0;
    for (int i = 0; i < kModes; ++i) g += double(s.bowShape[i]) * s.bowShape[i];
    std::fprintf(stderr, "bands: string %d Z0 %.3f 1/2Z0 %.3f modal %.3f tors %.3f c %.0f m/s c dt %.2f mm band %.2f mm x %.1f mm len %.3f m n %d tilt %.2f\n", si, z, 0.5 / z, dt_ * s.invModalMass * g, s.bowTors,
                 std::sqrt(s.def.tension / mu), 1e3 * std::sqrt(s.def.tension / mu) * dt_, 1e3 * w / N, 1e3 * x, s.len, s.touchN, t);
    std::fprintf(stderr, "bands: aligned %d %d %d\n", int(reinterpret_cast<uintptr_t>(B.f) % 64), int(reinterpret_cast<uintptr_t>(B.yInv) % 64),
                 int(reinterpret_cast<uintptr_t>(this) % 64));
  }
  for (int k = 0; k < kModes; ++k)
    for (int b = 0; b < kBandMax; ++b) B.shT[k][b] = b < N ? B.shape[b][k] : 0.0f;
  // (the rosin's flicker is not each hair's alone: its micro stick-slip is a patch's, PJ_BOW_BAND_NOISE_L across (2 mm,
  // as the ribbon's coherence): each band's own flicker the bands' independent draws within a Gaussian of that width,
  // normalised to the same size; B.flick so that the whole contact's flicker is the one contact's however fine the cut.
  // Independent at 16 bands (0.3-0.6 mm), the bands' noise split the cello's ff slips and caught the string within them,
  // 1.2-1.4 slips a period)
  {
    static const double kNoiseL = std::max(0.0, knob("PJ_BOW_BAND_NOISE_L", 2e-3));
    const double dx = w / N;
    double var = 0;
    for (int b = 0; b < N; ++b) {
      double n2 = 0;
      for (int c = 0; c < N; ++c) {
        const double d = kNoiseL > 0 ? (b - c) * dx / kNoiseL : (b == c ? 0.0 : 1e9);
        B.nK[b][c] = float(std::exp(-0.5 * d * d)), n2 += double(B.nK[b][c]) * B.nK[b][c];
      }
      for (int c = 0; c < N; ++c) B.nK[b][c] = float(B.nK[b][c] / std::sqrt(n2));
    }
    for (int b = 0; b < kBandMax; ++b)
      for (int c = 0; c < kBandMax; ++c) B.nKT[c][b] = b < N && c < N ? B.nK[b][c] : 0.0f;
    for (int b = 0; b < N; ++b)
      for (int c = 0; c < N; ++c) {
        double r = 0;
        for (int k = 0; k < N; ++k) r += double(B.nK[b][k]) * B.nK[c][k];
        var += double(B.wt[b]) * B.wt[c] * r;
      }
    B.flick = float(std::pow(std::max(1e-9, var), -0.5 * bandFlickE_));
  }
  ++B.ver;
  const double y = dt_ * s.invModalMass;
  for (int b = 0; b < N; ++b) {
    double br = 0;
    for (int i = 0; i < kModes; ++i) br += double(B.shape[b][i]) * s.bridgeIn[i];
    B.br[b] = float(br);
    for (int c = b; c < N; ++c) {
      double g = 0;
      for (int i = 0; i < kModes; ++i) g += double(B.shape[b][i]) * B.shape[c][i];
      B.Ys[b][c] = B.Ys[c][b] = float(y * g);
    }
  }
  // The string's own give at a band that its modes miss: a force on a short stretch moves it at once by 1 / 2 Z0 (waves
  // running off both ways), which the modes up to a few kHz hold only in part (their give over a step, the one
  // contact's, ~0.5 m/(N s) on the violin's A against 1 / 2 Z0 = 2.8). The rest, the short waves, reaches the
  // neighbouring bands only as far as they run within the step: over the step on average 1 - d / (c dt) at a distance
  // d (c the string's transverse speed). Only the bands' differences take it (the kernel less its means): the contact as
  // a whole gives as the one contact did. PJ_BOW_BAND_STRING x it (1; 0: the modes alone).
  static const double kLocal = knob("PJ_BOW_BAND_STRING", 1);
  if (kLocal > 0) {
    const double mu = s.def.tension / std::pow(2 * s.def.length * s.def.f0, 2), z = std::sqrt(s.def.tension * mu);
    const double reach = std::sqrt(s.def.tension / mu) * dt_;
    double self = 0;
    for (int b = 0; b < N; ++b) self += B.Ys[b][b] / N;
    const double yhk = kLocal * std::max(0.0, 0.5 / z - self);
    double K[kBandMax][kBandMax], row[kBandMax] = {}, all = 0;
    for (int b = 0; b < N; ++b)
      for (int c = 0; c < N; ++c) {
        K[b][c] = std::max(0.0, 1 - std::fabs(double(B.at[b]) - B.at[c]) / reach);
        row[b] += K[b][c] / N, all += K[b][c] / (N * N);
      }
    for (int b = 0; b < N; ++b)
      for (int c = 0; c < N; ++c) B.Ys[b][c] += float(yhk * (K[b][c] - row[b] - row[c] + all));
  }
}

void Bass::finger(int si, double stoppedLength) {
  Str& s = str_[si];
  const double len = stoppedLength > 0 ? stoppedLength : s.def.length;
  s.touchClock = 1e9;
  s.touchN = 1;
  s.damping = false;
  if (std::fabs(len - s.len) > 1e-6 || s.stopped != (stoppedLength > 0) || s.bendCents != 0) {
    s.len = s.lenFrom = s.lenTo = len;
    s.glideT = 1e9;
    s.bendCents = 0;
    s.stopped = stoppedLength > 0;
    tune(s);
  }
}

// The force a bow needs (Schelleng's limits, here as measured on this model
// over the four strings, positions, speeds and bow places): at least
// ~(0.01 + 0.68 beta) Z v / beta^2 for the string to be caught once a period
// (below: it slips twice or more, the whistling surface sound), at most
// ~(0.5 + 8 beta) Z v / beta (above: it cannot let go in time: the note goes
// flat, then creaks); Z the string's wave resistance, beta the bow's place
// as a share of the sounding length. Near the bridge the two almost meet.
// `pressure` 0..1 goes from the least to the most (as a ratio).
double Bass::bowForce(int si, double speed, double where, double pressure, int harmonic) const {
  const Str& s = str_[si];
  const double mu = s.def.tension / std::pow(2 * s.def.length * s.def.f0, 2);
  const double z = std::sqrt(s.def.tension * mu), beta = std::clamp(where * harmonic / s.len, 0.02, 0.3), v = std::fabs(speed);
  const double lo = (0.01 + 0.68 * beta) * z * v / (beta * beta), hi = std::max(1.05 * lo, (0.5 + 8 * beta) * z * v / beta);
  return std::min(20.0, lo * fastPow(hi / lo, pressure));
}

static int kLandMode0() { static const int m = int(knob("PJ_BOW_LAND_MODE", 2)); return m; }

bool Bass::kBiteRunning() {
  static const bool kOn = knob("PJ_BITE_RUNNING", 1) > 0;
  return kOn;
}

void Bass::bow(int si, double speed, double force, double where, double rise, double riseForce) {
  Str& s = str_[si];
  static const double kForceX = knob("PJ_BOW_FORCE_X", 1);  // (tests: every bow's force x this, Schelleng's least)
  force *= kForceX;
  // (PJ_BOW_BANDS: the bands round the corner the string leaves the hair by, and near the bridge they move the playable
  // window of forces up, both its edges ~20-35 % on the G string (research/bow_width.md: the violin's G at beta 0.064
  // x 1.17..1.40 of the player's force as one contact, x 1.40..1.67 in 5 bands; at beta 0.1-0.12 its top +19 %, its foot
  // about as before). The player presses so much more there: PJ_BOW_BAND_FORCE at beta 0.06 and nearer, none from 0.12
  // on, linearly between (1: as the one contact's player). 1.2 (then, 5 bands on every string) by a scan of the violin's eight keys at v100-127: 3 of 24
  // notes off one release a period (one contact: 7; 1, 1.1, 1.15, 1.25, 1.35: 12, 11, 7, 7, 4; the A and E strings
  // crushed from 1.35)
  // (2026-12-06, with each string's own count of bands (bandCount): the window moves up with the bands' count, as the
  // bridge's band resolves nearer the bridge. Scanned on the violin at v70-127, 3 draws: its G string (16 bands) held
  // once a period from 1.65 x (1.2: 1.3-2.0 slips a period at v120-127, 1.35: 1.1-1.3), its open E (6 bands) crushed
  // from 1.5 x (0.25-0.9) and held at 1.2-1.35. So PJ_BOW_BAND_FORCE (1.65) is 16 bands' and a string of n bands
  // presses 1 + (it - 1) (n - 1) / 15: the E 1.22, the A (9) 1.35, the D (14) 1.56)
  if (nBand_ > 1 && force > 0) {
    static const double kBandForce = knob("PJ_BOW_BAND_FORCE", 1.65);
    // With elastic hair (PJ_BOW_ELASTIC >= 1) on violin/viola, hair compliance lowers the ff
    // crush threshold near the bridge; ease the band-force boost there (bit-identical when elastic_ == 0).
    static const double kElEase = knob("PJ_ELASTIC_BAND_EASE", 1) > 0 ? 0.55 : 1.0;
    const double beta = where * s.touchN / std::max(1e-3, s.len);
    const double share = (bandCount(s) - 1) / double(kBandMax - 1);
    const double ease = (elastic_ >= 1 && os_ > 1) ? kElEase : 1.0;
    force *= 1 + (kBandForce - 1) * ease * share * std::clamp((0.12 - beta) / 0.06, 0.0, 1.0);
  }
  // The force against a forte stroke's (40 cm/s) at this place: how sharp the string's corner
  // leaves the hair (BassSpec::bowBright).
  if (spec_.bowBright > 0 && force > 0) {
    const double ref = bowForce(si, 0.40, where, 0.5, s.touchN);
    s.bowBright = float(std::clamp(fastPow(force / std::max(1e-6, ref), spec_.bowBright), 0.3, 3.0));
    // (a harmonic is bowed light on purpose, under a stopped string's least force: at one step a
    // sample its reach is left whole; narrowed, the double bass's C6 lost its own partial)
    if (os_ == 1 && s.touchN > 1) s.bowBright = 1;
  }
  if (force > 0 && (!s.bowOn || std::fabs(where - s.bowDist) > 0.0005 || std::fabs(s.bowBright / s.bowBrightAt - 1) > 0.04f ||
                    std::fabs(s.bowTilt - s.bowTiltAt) > 0.04f)) {
    s.bowDist = where;
    bowShape(s);
  }
  // A change of direction (the bow on the string): the arm eases the weight off as the speed
  // goes through nothing and back on as it comes again, so the hair never grips a string it is
  // not drawing (held at full weight there, the string sticks, its fundamental dies and comes
  // back through a double slip: a bow change heard as a new note).
  if (s.bowOn && speed * s.bowVTo < 0) s.bowTurn = std::fabs(s.bowVTo);
  s.bowVTo = float(speed);
  s.bowFTo = float(std::max(0.0, force));
  s.bowK = float(1 - std::exp(-dt_ / std::max(1e-3, rise)));
  // (the paintbrush turn: two stages of 0.41 x the time each, through nothing when one stage of it would be)
  s.bowK2 = float(1 - std::exp(-dt_ / std::max(4e-4, 0.41 * rise)));
  s.bowKF = float(1 - std::exp(-dt_ / std::max(1e-3, riseForce > 0 ? riseForce : rise)));
  if (force > 0 && !s.bowOn) {
    if (s.nBite && !nThrown_[si]) {  // (the bite: biteNext)
      s.biting = true, s.biteFree = s.nBiteTp <= 0, s.biteClock = 0;
      s.biteP = s.nBiteP, s.biteTp = s.nBiteTp, s.biteK = s.nBiteK, s.biteAcc = s.nBiteAcc, s.biteRel = s.nBiteRel, s.biteDecay = s.nBiteDecay;
      s.bowV = s.bowVm = s.biteTp > 0 ? 0.0f : s.biteK * float(speed);
      s.biteV0 = kBiteRunning() ? s.bowV : 0.0f;
      s.bowF = s.bowFm = s.biteTp > 0 ? 0.0f : s.biteP * float(std::max(0.0, force));
      s.landT = 0;
    }
    s.nBite = false;
    if (s.landT > 0 && !nThrown_[si]) {  // (landing: landNext)
      s.landing = true;
      static const double kLandLead = knob("PJ_BOW_LAND_LEAD", 0.5);
      s.bowKL = float(1 - std::exp(-dt_ / std::max(4e-4, 0.41 * kLandLead * double(s.landT))));
      s.bowKLV = float(1 - std::exp(-dt_ / std::max(4e-4, 0.41 * double(s.landT))));
      s.bowF = s.bowFm = 0;
      s.bowV = s.bowVm = (kLandMode0() == 2 ? 1.0f : s.landArrive) * float(speed);
      s.landClock = 0, s.landDur = s.landT;
      static const bool kLandLog = std::getenv("PJ_LAND_LOG") != nullptr;  // (tests)
      if (kLandLog) std::fprintf(stderr, "land string %d t %.1f ms force %.4f speed %.3f\n", si, 1000 * s.landT, force, speed);
    }
    s.landT = 0;
    atkOn_[si] = probeT_, atkT_[si] = atkLast_[si] = -1, atkGood_[si] = 0;  // (PJ_SLIP_PROBE)
    if (!nThrown_[si]) {  // (stage 2: laid on the string, the hair just touching; thrown: throwBow)
      nX_[si] = nV_[si] = nN_[si] = nSlow_[si] = nYs_[si] = nLine_[si] = 0;
      nOff_[si] = false;
      nPhase_[si] = 0;
    }
    s.bowOn = true;
    s.slipping = false;
    s.bowTw = 0;
    s.fingerClock = 1e9;  // (no finger's pluck under the bow)
    s.damping = false;
  }
  if (s.bowOn) s.active = true;
}

void Bass::setBowAt(double fromFrog) {
  const double x = std::clamp(fromFrog, 0.01, hairLen_ - 0.01);
  bowAtFine_ = x;  // (PJ_DS_HAIR_CHAIN: the contacts move along the hair's elements smoothly)
  if (std::fabs(x - bowAt_) < 0.002) return;  // (2 mm: the shapes hardly move)
  bowAt_ = x;
  hairModes();
}

void Bass::hairSpring() {
  // The bow's hair along the stroke (shareBow): the ribbon's section by its width (a violin bow's
  // 10 mm: ~160 hairs of 0.15 mm, 2.8e-6 m2), horsehair's E 6 GPa and density 1250 kg/m3, the hair
  // 5 cm longer than the stroke uses, the contact in its middle.
  static const double kOn = knob("PJ_BOW_HAIR", 1), kQ = std::max(0.5, knob("PJ_BOW_HAIR_Q", 5));
  const double area = 2.83e-6 * kHair / 0.010, len = bowLen_ + 0.05;
  const double k = 4 * 6e9 * area / len, m = 1250 * area * len / 3;
  hairK_ = float(kOn > 0 ? k : 0);
  hairM_ = float(m);
  hairC_ = float(std::sqrt(k * m) / kQ);
}

// The Baroque bow. Period bows and their copies (dealers', makers' and museums' figures): a violin's 63.5 .. 70 cm long, 48 .. 53 g, 58 .. 61 cm of
// hair, against 74 .. 75 cm, 57 .. 63 g and 65 cm; the ribbon narrower, on a cello's 8 mm at the frog against this one's 12. So every bow here has
// 0.68 x the hair's width (the violin's 6.8 mm) and 0.94 x its length, is 0.87 x as heavy, its hair 0.8 x as tight (a guess: the stick bent outwards
// gives with it). A narrower ribbon slips less under its edges: the tone clearer, the attack lighter.
void Bass::takeBaroqueBow() {
  static const double kWidth = knob("PJ_BAROQUE_BOW_WIDTH", 0.68), kLength = knob("PJ_BAROQUE_BOW_LENGTH", 0.94);
  kHair *= kWidth;
  hairLen_ *= kLength;
  bowLen_ = hairLen_ - 0.05;
  bowMass_ *= 0.87;
  stickTip_ *= 0.87;
  hairT_ *= 0.8;
  hairSpring();
  hairModes();
}

// The elastic bow's constants at the contact's place (Bass::Bass, stage 1 and 2).
void Bass::hairModes() {
  static const double kE = knob("PJ_BOW_HAIR_E", 6e9), kRho = 1300, kQ = std::max(1.0, knob("PJ_BOW_ELASTIC_Q", 10));
  const double area = 175 * M_PI * 1e-4 * 1e-4 * kHair / 0.010, c = std::sqrt(kE / kRho), L = hairLen_;
  const double x = bowAt_ > 0 ? bowAt_ : 0.5 * L;
  hInvM_ = float(2 / (kRho * area * L));
  double y = 0;
  for (int n = 0; n < kHairModes; ++n) {
    const double w = (n + 1) * M_PI * c / L;
    hw_[n] = float(w);
    hcs_[n] = float(std::cos(w * dt_));
    hsn_[n] = float(std::sin(w * dt_));
    hdec_[n] = float(std::exp(-0.5 * w / kQ * dt_));
    // (A mode turning more than ~0.5 rad a step is driven less and less, as the string's are
    // (bowShape): a kick held a step is too coarse for it, and the give the solve takes at once
    // would not be the one the mode gives over the step.)
    static const double kTaper = knob("PJ_BOW_HAIR_TAPER", 0.5);
    const double taper = 1 / (1 + std::pow(w * dt_ / kTaper, 6));
    hsh_[n] = float(std::sin((n + 1) * M_PI * x / L) * taper);
    y += double(hsh_[n]) * hsh_[n];
  }
  hY_ = float(y * hInvM_);
  // Stage 2: across. The hair's spring by its tension, the stick's bending towards the tip in series;
  // the stick's mass at the contact (about the frog, 1 cm behind the hair's end); the hair's own
  // losses across, Q 20 [Mansour2].
  const double a = x, b = L - x, r = a + 0.01;
  const double kHair = hairT_ * (1 / a + 1 / b), kStick = stickTip_ * (L / a) * (L / a);
  const double stick = L + 0.09, inertia = bowMass_ * ((bowBalance_ + 0.01) * (bowBalance_ + 0.01) + stick * stick / 12);
  nK_ = float(1 / (1 / kHair + 1 / kStick));
  nM_ = float(inertia / (r * r));
  nC_ = float(std::sqrt(nK_ * nM_) / 20);
}

// Stage 2: the hair across the stroke at string si, a spring between the stick and the string (the
// string's place towards the top under the hair, along the bow's pressing direction, across the
// crown).
//   On the string the hand holds the stick: it presses with the force asked and follows the
// string's slow motion (below ~5 Hz: the hand's own pace, under the bow's bounce), so what the hair
// adds is its spring against the string's quicker motion across the stroke: the force rises and
// falls with it (and the hair leaves the string if the string swings away by more than the hair is
// pressed in), and the string's motion across the stroke is held by the hair's spring (it pushes the
// string by that change, not by the static force).
//   Thrown (throwBow), the hand lets the stick go: it falls with the arm's push, lands, rides on the
// hair's spring (its mass at the contact, the hair's and the stick's give: Bass::hairModes) and
// leaves the string again; once off, the hand holds it off until the next throw.
float Bass::normalForce(int si, const Str& s, float vy, float vz, float turnK, float dt) {
  float qy = 0, qz = 0;
  for (int i = 0; i < kModes; ++i) {
    qy += s.q[0][i] * s.bowShape[i];
    qz += s.q[1][i] * s.bowShape[i];
  }
  const float yp = -s.bowCos * qy + s.bowSin * qz;
  if (!nThrown_[si]) {
    // (PJ_BOW_ACROSS 0: on the string the force as asked, as stage 1; only a thrown stroke rides the hair)
    static const bool kAcross = knob("PJ_BOW_ACROSS", 1) > 0;
    if (!kAcross) {
      const float arm = s.bowF * turnK;
      nX_[si] = yp + arm / nK_, nV_[si] = 0, nYs_[si] = yp, nOff_[si] = false, nN_[si] = arm, nSlow_[si] = arm;
      return arm;
    }
    static const float kHandHz = float(knob("PJ_BOW_HAND_HZ", 5));
    const float follow = 2 * float(M_PI) * kHandHz * (yp - nYs_[si]);  // (the hand's speed, following)
    nYs_[si] += dt * follow;
    const float arm = s.bowF * turnK;
    float N;
    static const bool kLine = knob("PJ_BOW_ACROSS", 1) >= 2;
    if (kLine) {
      // (PJ_BOW_ACROSS=2: the hair across as a line, not a spring. Each half of the hair, frog side
      // and tip side, is a string of its own under the hair's tension, its wave resistance
      // sqrt(T mu) (mu the ribbon's mass a metre: a violin's 7 g/m at 60 N, 0.65 kg/s a side; a
      // cello's ~0.8). Below its first resonance it is the spring above; well above it, it takes
      // the string's motion across the stroke away as waves running off along the hair, a resistance
      // of 2 sqrt(T mu) (lost at the frog and the tip, Q ~20, and among the hairs): the spring sees
      // the string's place through a low-pass at the corner where the two are equal, K / 2 pi R
      // (a violin's ~45 Hz at the middle), and the resistance its speed, taken at once with the
      // string's own give across (the string's one-step admittance there: stable at any R).)
      const double area = 175 * M_PI * 1e-4 * 1e-4 * kHair / 0.010;
      const float R = float(2 * std::sqrt(hairT_ * 1300 * area));
      const float corner = nK_ / R;  // (rad/s)
      nLine_[si] += std::min(1.0f, corner * dt) * ((nYs_[si] - yp) - nLine_[si]);
      const float vp = -s.bowCos * vy + s.bowSin * vz;
      const float Yp = dt * s.invModalMass * s.bowSum;
      N = std::max(0.0f, arm + nK_ * nLine_[si] + R * (follow - vp) / (1 + R * Yp));
    } else {
      N = std::max(0.0f, arm + nK_ * (nYs_[si] - yp));
    }
    nX_[si] = nYs_[si] + arm / nK_;  // (where the stick is, should it be thrown next)
    nV_[si] = 0;
    nOff_[si] = N <= 0;
    nN_[si] = N;
    nSlow_[si] = arm;
    return N;
  }
  static const float kHandThrown = float(knob("PJ_BOW_HAND_THROWN", 0.1));
  const float crit = 2 * std::sqrt(nK_ * nM_);
  // (the arm's own push while it falls and bounces; once the hair has left the string again, its
  // push gone and its swing damped)
  if (nPhase_[si] < 0) {  // (thrown: the stick half a millimetre over the string, falling fast enough for the peak asked)
    const float want = s.bowFTo > 0 ? s.bowFTo : s.bowF;
    nX_[si] = yp - 0.0005f;
    nV_[si] = std::max(0.0f, (nArm_[si] - nHand_[si]) * want / std::sqrt(nK_ * nM_));
    nArm_[si] = nHand_[si] * want;
    nPhase_[si] = 1;
  }
  const float arm = nPhase_[si] >= 3 ? 0.0f : nArm_[si];
  const float hand = (nPhase_[si] >= 3 ? 1.0f : kHandThrown) * crit;
  const float d = nX_[si] - yp;
  const float N = d > 0 ? std::max(0.0f, nK_ * d + nC_ * nV_[si]) : 0.0f;
  nV_[si] += dt * (arm - N - hand * nV_[si]) / nM_;
  nX_[si] += dt * nV_[si];
  nOff_[si] = N <= 0;
  nPhase_[si] = !nOff_[si] ? 2 : nPhase_[si] == 2 ? 3 : std::max(1, nPhase_[si]);
  nN_[si] = N;
  nSlow_[si] += 4 * float(M_PI) * dt * (N - nSlow_[si]);  // (2 Hz)
  nYs_[si] = yp;
  return N;
}

double Bass::bounceHz(int si) const {
  const Str& s = str_[si];
  const double x = std::clamp(s.bowDist, 0.01 * s.len, 0.99 * s.len);
  const double kString = s.def.tension * s.len / (x * (s.len - x));
  return std::sqrt(1 / (1 / double(nK_) + 1 / kString) / nM_) / (2 * M_PI);
}

void Bass::throwBow(int si, double peak, double arm) {
  if (elastic_ < 2) return;
  nThrown_[si] = true;
  nOff_[si] = true;
  nN_[si] = 0;
  nArm_[si] = float(peak);
  nHand_[si] = float(arm);
  nPhase_[si] = -1;  // (the landing speed found at the first step, from the force the stroke asks then)
}

void Bass::reset() {
  for (int i = 0; i < kHairModes; ++i) hq_[i] = hv_[i] = 0;
  for (int i = 0; i < kDsHairModes; ++i) dhq_[i] = dhv_[i] = 0;
  for (int i = 0; i <= kDcMax; ++i) dcX_[i] = dcV_[i] = 0;
  for (int i = 0; i < kDcMax; ++i) dcT_[i] = dcTs_[i] = dcTn_[i] = 0;
  for (int j = 0; j < kStickModes; ++j) stQ_[j] = stV_[j] = 0;
  dcBowV_ = 0;
  dsHairOn_ = 0;
  for (Bands& B : bands_)  // (PJ_BOW_BANDS: the bands' motion, not their shapes)
    for (int b = 0; b < kBandMax; ++b) B.noise[b] = B.f[b] = B.hw[b] = B.hv[b] = B.hvPrev[b] = B.margin[b] = B.dip[b] = B.fa[b] = 0, B.slip[b] = B.tr[b] = false, B.qn[b] = 0;
  for (int i = 0; i < kStrings; ++i) {
    nX_[i] = nV_[i] = nN_[i] = nSlow_[i] = nYs_[i] = nLine_[i] = 0;
    nOff_[i] = nThrown_[i] = false;
    shY_[i] = shVY_[i] = shZ_[i] = shVZ_[i] = shAY_[i] = shAZ_[i] = crossY_[i] = crossZ_[i] = 0;
    dsSlowB_[i] = dsSlowT_[i] = dsYp_[i] = dsNSlow_[i] = dsDN_[i] = slipM_[i] = 0;
    dsSlowOn_[i] = false;
    xferQ0_[i] = xferQN_[i] = 0;
    xferL_[i] = xferM_[i] = xferF_[i] = xferDrop_[i] = xferPk_[i] = 0;
    xferMOk_[i] = xferTr_[i] = false;
  }
  for (Str& s : str_) {
    s.bowOn = false;
    s.landing = s.biting = s.biteFree = s.nBite = s.bouncing = false;
    s.bowV = s.bowF = s.bowFm = s.bowVTo = s.bowFTo = s.bowTurn = s.bowVm = 0;
    s.bowNoise = s.bowTw = 0;  // (the hair's grip and the string's twist: a NaN kept there came back)
    hairU_[&s - str_] = hairV_[&s - str_] = 0;
    std::memset(s.q, 0, sizeof s.q);
    std::memset(s.v, 0, sizeof s.v);
    std::memset(s.tq, 0, sizeof s.tq);
    std::memset(s.tv, 0, sizeof s.tv);
    std::memset(s.aq, 0, sizeof s.aq);
    std::memset(s.av, 0, sizeof s.av);
    s.touchClock = s.boardClock = s.behindClock = s.fingerClock = 1e9;
    s.touchN = 1;
    s.active = false;
  }
  uy_ = vy_ = uz_ = vz_ = ay_ = az_ = ut_ = vt_ = at_ = prevVy_ = prevVz_ = 0;
  rockTh_ = rockW_ = rockA_ = 0;
  rest_ = false;
  calm_ = 0;
  prevFootV_ = 0;  // (the microphone's last sample: a NaN there made a second reset)
  floorY_ = floorV_ = floorLp_ = 0;
  for (StageRes* r : {&pin_, &box_}) r->y = r->v = 0;
  for (StageRes& r : riser_) r.y = r.v = 0;
  for (StageRes& r : floorM_) r.y = r.v = 0;
  std::fill(stageLine_.begin(), stageLine_.end(), 0.0f);
  for (LowMode& m : low_) m.x = m.v = 0;
  lowY_ = lowV_ = 0;
  for (int k = 0; k < 2; ++k) fhHp_[k] = fhHpIn_[k] = fhLp_[k] = 0;
  for (Wing& g : wing_) {
    g.x = g.v = 0;
    for (int k = 0; k < kChain; ++k) g.cy[k] = g.cv[k] = 0;
  }
  wingAcc_ = 0;
  ux_ = vx_ = xt_ = vxt_ = 0;
  bank_.reset();
  twist_.reset();  // (the twisting modes: a NaN kept there reset the voice at every block, no sound again)
  body_.reset();
}

void Bass::pluck(int si, double stoppedLength, double depth, double where, double angle, int finger, double padWidth,
                 double release, double edgeScale, double padScale) {
  Str& s = str_[si];
  const double len = stoppedLength > 0 ? stoppedLength : s.def.length;
  if (std::fabs(len - s.len) > 1e-6 || s.stopped != (stoppedLength > 0) || s.bendCents != 0) {
    // (A new place for the left hand: what still sounds there is kept by the
    // modes' amplitudes; the finger landing damps it anyway.)
    s.len = s.lenFrom = s.lenTo = len;
    s.glideT = 1e9;
    s.bendCents = 0;
    s.stopped = stoppedLength > 0;
    tune(s);
  }
  if (finger < 0) {  // the index and the middle fingertips take turns
    finger = nextFinger_;
    nextFinger_ ^= 1;
  }
  // The right hand's ways (calloused skin: narrower, quicker, less damping):
  //   0, 1  a fingertip, index or middle (across the string: fast, light,
  //         clean): a ~9 mm pad, off in ~1 ms; the middle reaches 12 mm
  //         further from the bridge and pulls ~10 % deeper;
  //   2     the jazz pull: the side of the index backed by the middle, as one:
  //         a ~22 mm pad of flesh, a deeper pull, off in ~1.6 ms: big and
  //         round, most of it in the low overtones;
  //   3     the thumb's pad, further up the fingerboard: ~28 mm, soft, off
  //         in ~4.5 ms: dark and blooming, no click;
  //   4     the flat finger: the side of the index along the string.
  double reach = 0, pad = 0.015 - 0.006 * skin_;
  s.slip = 0.003 - 0.002 * skin_;
  s.cut = 0.00015 + 0.0006 * (1 - skin_);  // the last step off the pad's edge (s)
  s.holdDamp = 260 - 80 * skin_;  // the finger landing on a sounding string stops it
  if (finger == 1) {
    reach = 0.012;
    depth *= 1.1;
  } else if (finger == 2) {
    reach = 0.006;
    pad = 0.026 - 0.004 * skin_;
    s.slip = 0.0036 - 0.002 * skin_;
    s.cut *= 1.5;
    depth *= 1.25;
  } else if (finger == 3) {
    reach = 0.08 * len;
    pad = 0.028;
    s.slip = 0.0045;
    s.cut = 0.0014;  // (the thumb's soft pad: no click)
    s.holdDamp = 300;
    depth *= 1.7;  // (the thumb is strong: as loud as the fingers for the same key)
  } else if (finger == 4) {
    // The flat finger: the whole side of the index lying along the string
    // (~35 mm of it), pulling sideways: the most string moved, warm and
    // woody; the flesh lets go a little slower than a fingertip.
    reach = 0.01;
    pad = 0.038 - 0.004 * skin_;
    s.slip = 0.0042 - 0.002 * skin_;
    s.cut = 0.0005 + 0.0006 * (1 - skin_);
    depth *= 1.4;
  } else if (finger == 5) {
    // The nail: 2 mm of it catch the string and let it go at once, with a click: all the
    // overtones, nothing held back by flesh.
    pad = 0.002;
    s.slip = 0.0004;
    s.cut = 0.00008;
    s.holdDamp = 120;
  }
  if (padWidth > 0) pad = padWidth;
  else if (padScale != 1.0) pad *= padScale;
  if (release > 0) {  // (the flesh's own release: the whole pull let go as one fall of this time constant, below)
    s.slip = 0;
    s.cut = 8 * release;
  } else if (edgeScale != 1.0) {
    s.cut *= edgeScale;
  }
  // The pad at `where` from the bridge: each mode's shape averaged over it.
  // The force that holds the string `depth` aside there:
  // F = T depth L / (x (L - x)).
  // (Stepped more than once a sample, the string keeps modes up to 0.45 x the stepping rate (43 kHz at two steps), and the
  // body hears the steps' mean: what is plucked above the output's band would fold down into it. Above 0.4 x the output
  // rate (19.2 kHz) a pluck's modes are tapered off, a raised cosine, to nothing at its half (24 kHz). At one step a
  // sample nothing changes: the modes there stop at 0.45 x already.)
  const double x = std::clamp(len * (1 - where) - reach, 0.05 * len, 0.97 * len), fOut = fsOut_;
  for (int k = 1; k <= kModes; ++k) {
    const double a = k * M_PI * pad / (2 * len);
    double taper = 1;
    if (os_ > 1) {
      const double f = s.w[0][k - 1] / (2 * M_PI), u = (f - 0.4 * fOut) / (0.1 * fOut);
      taper = u <= 0 ? 1.0 : u >= 1 ? 0.0 : 0.5 * (1 + std::cos(M_PI * u));
    }
    s.finger[k - 1] = float(std::sin(k * M_PI * x / len) * (a > 1e-9 ? std::sin(a) / a : 1.0) * taper);
  }
  s.fingerTarget = s.def.tension * depth * len / (x * (len - x));
  s.fingerAngle = angle;
  s.fingerClock = 0;
  s.touchClock = 1e9;
  s.boardClock = 0;
  s.damping = false;
  s.active = true;
}

void Bass::tap(int si, double depth, double from, double angle, bool soft) {
  Str& s = str_[si];
  const double len = s.glideT < s.glideDur ? s.lenTo : s.len, x = std::clamp(from, 0.01, 0.4 * len), pad = soft ? 0.03 : 0.016;
  s.slip = soft ? 0.006 : 0.0026;
  s.cut = soft ? 0.003 : 0.0007;
  s.holdDamp = 10;
  for (int k = 1; k <= kModes; ++k) {
    const double a = k * M_PI * pad / (2 * len);
    s.finger[k - 1] = float(std::sin(k * M_PI * x / len) * (a > 1e-9 ? std::sin(a) / a : 1.0));
  }
  s.fingerTarget = s.def.tension * depth * len / (x * (len - x));
  s.fingerAngle = angle;
  s.fingerClock = 0;
  s.boardClock = 0;
  s.active = true;
}

void Bass::setLength(int si, double stoppedLength, double glide) {
  Str& s = str_[si];
  s.lenFrom = s.len;
  s.lenTo = stoppedLength > 0 ? stoppedLength : s.def.length;
  s.stopped = stoppedLength > 0;
  s.glideT = 0;
  s.glideDur = std::max(1e-3, glide);
  s.damping = false;
  s.touchClock = 1e9;
  s.touchN = 1;
}

void Bass::slideFrom(int si, double from, double glide) {
  Str& s = str_[si];
  const double to = s.glideT < s.glideDur ? s.lenTo : s.len;
  if (from <= 0 || std::fabs(from - to) < 1e-5) return;
  s.lenFrom = from;
  s.lenTo = to;
  s.len = from;
  s.glideT = 0;
  s.glideDur = std::max(1e-3, glide);
  tune(s);
}

void Bass::touch(int si, int n, double secs, double rate) {
  Str& s = str_[si];
  for (int k = 1; k <= kModes; ++k) {
    // The fingertip's flesh at L / n takes each mode by its motion there.
    const double m = std::sin(k * M_PI / n);
    s.touch[k - 1] = float(std::exp(-rate * m * m * dt_));
  }
  s.touchClock = 0;
  s.touchDur = secs;
  s.touchN = secs > 1 ? n : 1;  // (held: for the bow)
  if (s.bowOn) bowShape(s);
}

void Bass::pluckBehind(int si, double depth) {
  Str& s = str_[si];
  // Let go from `depth` aside at its middle: a triangle, in its modes.
  for (int k = 1; k <= kAfter; ++k) {
    s.aq[k - 1] = float(8 * depth / (k * k * M_PI * M_PI) * std::sin(k * M_PI / 2));
    s.av[k - 1] = 0;
  }
  s.active = true;
  s.behindClock = 0;
}

void Bass::setAction(double scale) {
  if (std::fabs(scale - action_) < 0.01) return;
  action_ = scale;
  for (Str& s : str_) tune(s);
}

void Bass::bend(int si, double cents) {
  Str& s = str_[si];
  if (!s.stopped) cents = s.peg;
  if (std::fabs(cents - s.bendCents) < 0.05) return;
  // The fingertip rocks: the string a little shorter or longer. Every mode's
  // frequency by the same ratio (the rest of tune() stays as it is).
  const float r = float(std::exp2((cents - s.bendCents) / 1200));
  s.bendCents = cents;
  for (int d = 0; d < 2; ++d)
    for (int i = 0; i < kModes; ++i) {
      s.w[d][i] *= r;
      s.wdt[d][i] *= r;
      // (decay / w with the string's new w: divided anew, never dw /= r. That rounded at every bend, w and dw each its own way,
      // and dw w crept off the decay: a double stop's player bends all the time, and after ~4 s the creep, 1e-4 a step, was
      // more than the string's loss: its modes gained energy and the note blew up, the viola's G3 with E4 after 6 s, 2026-12-28)
      s.dw[d][i] = s.decay[d][i] / s.w[d][i];
      s.cs[d][i] = std::cos(s.wdt[d][i]);
      s.sn[d][i] = std::sin(s.wdt[d][i]);
    }
  for (int i = 0; i < kModes; ++i) {
    s.slope[i] *= r;
    s.stretch[i] *= r * r;
  }
  s.invModalMass *= r;
  if (s.bowOn) bowShape(s);
}

void Bass::setFingerEase(int si, double ease) {
  Str& s = str_[si];
  ease = std::clamp(ease, 0.0, 0.9);
  if (std::fabs(ease - s.ease) < 0.01 && (ease > 0 || s.ease == 0)) return;
  s.ease = ease;
  if (s.stopped) tune(s);
}

void Bass::damp(int si, double rate) {
  str_[si].dampRate = rate;
  str_[si].damping = true;
  str_[si].dampClock = 0;
}

void Bass::control() {
  const double bdt = 16 * dt_;
  for (Str& s : str_) {
    if (s.glideT < s.glideDur) {  // the left hand slides
      s.glideT += bdt;
      const double u = std::min(1.0, s.glideT / s.glideDur);
      s.len = s.lenFrom * fastPow(s.lenTo / s.lenFrom, 0.5 - 0.5 * std::cos(M_PI * u));
      tune(s);
    }
    // The left hand, having stopped a string, leaves it: it is open again
    // and free to ring along with the others.
    if (s.damping && (s.dampClock += bdt) > std::max(0.25, 6 / s.dampRate)) {
      s.damping = false;
      if (s.stopped || s.bendCents != 0) {
        s.stopped = false;
        s.bendCents = 0;
        s.len = s.lenFrom = s.lenTo = s.def.length;
        s.glideT = 1e9;
        tune(s);
      }
    }
    // Does it sound? (A string at rest is not computed, until the bridge
    // moves enough to wake it.)
    float e = 0;
    for (int i = 0; i < 16; ++i) e = std::max(e, std::fabs(s.v[0][i]) + std::fabs(s.v[1][i]));
    const bool finger = s.fingerClock < kRise_ + kHold_ + s.slip + s.cut + 0.01 || s.behindClock < 1.0;
    s.behindClock += bdt;
    s.active = finger || s.bowOn || e > 1e-7f || std::fabs(ay_) + std::fabs(az_) > 1e-3f;
    // (A low action: the string may graze the board for as long as it swings wide.)
    s.boardOn = kBoard_ && s.boardClock < (action_ < 0.8 ? 1.5 : 0.4);
    s.boardClock += bdt;
  }
  // A double stop's plane (dsPlane_): the strings under the shared hair, each bowed along their
  // crown's chord (the mean of their own angles), the bow rolling there and back in ~15 ms. A string
  // bowed alone keeps its own angle's sine and cosine, bit for bit.
  int n = 0;
  float mean = 0;
  for (int si = 0; si < kStrings; ++si)
    if (str_[si].bowOn && bowShared_[si]) ++n, mean += dsAng0_[si];
  dsShared_ = n;
  dsBowed_ = 0;
  for (const Str& s : str_) dsBowed_ += s.bowOn;
  if (n < 2)  // (no double stop: no force through the hair between strings; a string alone as before)
    for (int si = 0; si < kStrings; ++si) dsDN_[si] = dsNSlow_[si] = 0;
  if (dsPlane_) {
    const float k = float(1 - std::exp(-bdt / 0.015));
    for (int si = 0; si < kStrings; ++si) {
      Str& s = str_[si];
      const float to = n >= 2 && bowShared_[si] ? mean / n : dsAng0_[si];
      if (dsAng_[si] == to) continue;
      dsAng_[si] += k * (to - dsAng_[si]);
      if (std::fabs(dsAng_[si] - dsAng0_[si]) < 1e-5f && to == dsAng0_[si]) {
        dsAng_[si] = dsAng0_[si];
        s.bowSin = float(std::sin(-spec_.crown * (si - 1.5)));  // (as the constructor set them)
        s.bowCos = float(std::cos(-spec_.crown * (si - 1.5)));
      } else {
        s.bowSin = std::sin(dsAng_[si]);
        s.bowCos = std::cos(dsAng_[si]);
      }
    }
  }
}

// The weak low modes, one sample (setLowModes): F the force down the bridge's legs.
__attribute__((noinline)) void Bass::stepLowModes(float F) {
  // (Plucked only, unless PJ_CELLO_LOWMODES_BOWED: under the bow they are not driven, ring out and rest. Driven
  // there too, the bowed cello's D#2 fundamental +2.1 dB and a double stop's G2 drifted 4 c: the approved bowed
  // sound changed by more than the 1 dB allowed it.)
  if (!lowBowed_)
    for (const Str& s : str_) F = s.bowOn ? 0.0f : F;
  const float dt = float(dtOut_);
  float y = 0, vs = 0;
  for (int i = 0; i < nLow_; ++i) {
    LowMode& m = low_[i];
    const float a = m.invM * F - m.d * m.v - m.w2 * m.x;
    m.v += a * dt;
    m.x += m.v * dt;
    y += m.x;
    vs += m.v;
  }
  lowY_ = y;
  lowV_ = vs;
  body_.moveFeet(y, vs);  // (both feet alike: the bridge reads them, and the pickup and the top's microphone)
}

float Bass::sample(float testForce) {
  if (thumpT_ < thumpLen_) {  // (the hand's flesh: a raised cosine)
    testForce += float(thumpF_ * 0.5 * (1 - std::cos(2 * M_PI * thumpT_ / thumpLen_)));
    thumpT_ += dtOut_;
  }
  // At rest (no string sounding, the body rung out: see below) nothing is computed but the
  // hands' clocks, until a string is touched again. (A string section's players idle were its
  // bodies' modes stepped all the same: most of a symphony's time.)
  if (rest_) {
    bool any = testForce != 0;
    for (int k = 0; k < os_; ++k) {
      if (ctl_ == 0) control();
      ctl_ = (ctl_ + 1) & 15;
    }
    for (const Str& s : str_) any |= s.active;
    if (!any) return 0;
    rest_ = false;
    calm_ = 0;
  }
  feetYSum_ = footBSum_ = footTSum_ = srcSum_ = 0;
  // (two strings under one shared hair: the step with the hair between them, else the plain one)
  int shared = 0;
  if (hairK_ > 0 && !elastic_)  // (the elastic bow: one hair under all, its own modes)
    for (int si = 0; si < kStrings; ++si) shared += str_[si].bowOn && bowShared_[si];
  // (a double stop's hair between its contacts, PJ_DS_HAIR: shaped for the strings' places, on while two strings are
  // bowed and until its modes have rung out after)
  if (dsHair_ > 0 && !elastic_) {
    int n = 0, top = -1;
    for (int si = 0; si < kStrings; ++si)
      if (str_[si].bowOn && bowShared_[si]) ++n, top = si;
    if (n >= 2) {
      if (dcMode_) dcPlace(top);
      else if (top != dsHairTop_ || std::fabs(bowAt_ - dsHairX_) > 0.002) dsHairModes(top);
      dsHairOn_ = 1;
    } else if (dsHairOn_ && dcMode_) {  // (the whole hair: until it has rung out, then at rest again)
      float e = 0;
      for (int i = 0; i <= dcN_; ++i) e += std::fabs(dcV_[i]);
      for (int j = 0; j < stN_; ++j) e += std::fabs(stV_[j]);
      if (e < 1e-6f) {
        for (int i = 0; i <= dcN_; ++i) dcX_[i] = dcV_[i] = 0;
        for (int i = 0; i < dcN_; ++i) dcT_[i] = dcTs_[i] = dcTn_[i] = 0;
        for (int j = 0; j < stN_; ++j) stQ_[j] = stV_[j] = 0;
        for (int si = 0; si < kStrings; ++si) dcP_[si] = dcInF_[si] = dcInH_[si] = 0, dcNf_[si] = 1;
        dsHairOn_ = 0;
      }
    } else if (dsHairOn_) {
      float e = 0;
      for (int i = 0; i < kDsHairModes; ++i) e += std::fabs(dhv_[i]) + std::fabs(dhq_[i] * dhw_[i]);
      if (e < 1e-7f) {
        for (int i = 0; i < kDsHairModes; ++i) dhq_[i] = dhv_[i] = 0;
        dsHairOn_ = 0;
      }
    }
  }
  if (elastic_)
    for (int k = 0; k < os_; ++k) stepStrings<false, true>();
  else if (dsHairOn_)
    for (int k = 0; k < os_; ++k) stepStrings<false, false, true>();
  else if (shared >= 2)
    for (int k = 0; k < os_; ++k) stepStrings<true, false>();
  else
    for (int k = 0; k < os_; ++k) stepStrings<false, false>();
  // (tests: PJ_BASS_SRC=1, the strings' pull on the bridge is what is heard: the source alone)
  static const bool kSrc = knob("PJ_BASS_SRC", 0) > 0;
  if (kSrc) return 0.05f * srcSum_ / os_;
  const float inv = 1.0f / os_;
  const float feetY = feetYSum_ * inv;
  footForce_ = footBSum_ * inv;
  // The top under the feet as a nonlinear spring (PJ_CELLO_BODYNL_DB; off by default, an exploration:
  // setBodyNl): the arched top, pressed in by the strings' downforce, stiffens as a foot lifts and softens as it
  // sinks (a quadratic term), and stretches as it bends (a cubic one). Each foot's extra restoring force, from
  // its displacement the sample before, mixes every mode the feet drive: energy passes between them.
  float nlB = 0, nlT = 0;
  if (nlR_ > 0) {
    const float ub = body_.bassFootW() * nlInvB_, ut = body_.trebleFootW() * nlInvT_;  // (in units of the reference)
    nlB = -nlFB_ * nlR_ * (nlQ_ * ub * ub + nlC_ * ub * ub * ub);
    nlT = -nlFT_ * nlR_ * (nlQ_ * ut * ut + nlC_ * ut * ut * ut);
  }
  if (fhOn_) stepFhole();
  float far = body_.step(footForce_ + testForce + nlB, footTSum_ * inv + nlT);
  far += wingAcc_;  // (the f-holes' wings: setFhole; 0 without)
  if (twistScale_ > 0) twist_.step(footForce_ + testForce, footTSum_ * inv);  // (the top's twisting modes: twistInit)
  if (bankG_ > 0 || bankKappa_ > 0) {  // (the body's upper resonances: src/bodybank.h)
    bank_.step(footForce_ + testForce, footTSum_ * inv);
    far += bankG_ * bank_.out();
  }
  // The stage floor under the endpin: a resonance driven by the force the bridge puts into the
  // body (both feet: feetY); heard is the floor's velocity around its resonance (it passes
  // little above: the pin and the body's mass hold the higher frequencies back).
  if (stageOn_) {
    far -= stepStage(feetY);  // (the stage as a chain: setStage)
  } else if (floorG_ > 0) {
    const float a = floorW_ * floorW_ * (feetY - floorY_) - floorD_ * floorV_;
    floorV_ += a * float(dtOut_);
    floorY_ += floorV_ * float(dtOut_);
    floorLp_ += floorW_ * float(dtOut_) * (floorD_ * floorV_ - floorLp_);  // (and less still above it)
    far -= floorG_ * floorLp_;  // (in phase with the body's own sound under its air resonance)
  }
  // The weak low modes (setLowModes): driven by the force down the legs, their motion the feet's
  // too (the strings' bridge from the next sample on, the microphones by it now).
  if (nLow_ > 0) stepLowModes(feetY + testForce);
  // What is heard, as a jazz bass is recorded: a pickup at the bridge's bass
  // foot (its velocity), a microphone close to an f-hole, and a little of
  // the room (far away: the whole body's volume flow, where the plates and
  // the f-holes partly cancel under the air resonance). Each scaled to a
  // like level (a 6 mm pluck of an open string: ~1).
  // The two sides of the bass differ (bassbody.h: sideSound): left = this +
  // side, right = this - side.
  side_ = width_ * body_.sideSound() / farLevel_;
  // A microphone close to the top by the bridge hears the top's acceleration
  // there (the pluck's definition, the fingerboard's click).
  // (a bank felt but with no sound of its own, the cello's and the bass's: heard where its motion is, at the feet, by
  // the top's and the pickup's microphones; the violin's and the viola's are heard as they were, BodyBank::out)
  const float v = body_.bassFootV() + (bankG_ <= 0 ? bank_.bassFootV() : 0.0f);
  const float topAcc = (v - prevFootV_) * float(fsOut_);
  prevFootV_ = v;
  // (with the body's lobes, less what went into them: BassBody::shelf; as is without)
  const float out = body_.shelf(micTop_ * topAcc / topLevel_ + micFar_ * far / farLevel_ + micHole_ * (body_.fholeSound() + wingAcc_) / holeLevel_ + micPickup_ * v / pickupLevel_);
  // To rest: every string still and all that is heard under -140 dB (of a pluck) for a quarter
  // of a second. PJ_BASS_REST=0: never.
  static const bool kRest = knob("PJ_BASS_REST", 1) != 0;
  bool still = kRest && testForce == 0 &&
               std::fabs(out) + std::fabs(far / farLevel_) + std::fabs(side_) + std::fabs(topAcc / topLevel_) < 1e-7f;
  if (still)
    for (const Str& s : str_) still &= !s.active;
  if (still && nLow_ > 0) still = std::fabs(lowV_) < 1e-9f;
  if (!still) {
    calm_ = 0;
  } else if (++calm_ > int(0.25 * fsOut_)) {
    rest_ = true;
    side_ = 0;
  }
  // (PJ_BODY_OUT, src/knob.h: the strings' sideways pull on the bridge instead, near the body's level (violin -11 dB,
  // viola -6, cello -3, double bass +5); the rest's test above read the body as it is)
  if (bodyOut()) {
    side_ = 0;
    return 0.15f * srcSum_ * inv;
  }
  return out;
}

// One string's modes in one direction, one step: forces as a step in velocity, then each mode's
// own rotation and decay. Vectorised (the arrays apart), with every mode's arithmetic exactly as
// the scalar loop did it, so the same bits: its fused multiply-adds written out, the rest kept in
// order (no reassociation, no reciprocals). (Builtins: std::fma would not inline under the
// function's own options.)
template <bool kBoardOn>
__attribute__((noinline, optimize("no-associative-math", "no-reciprocal-math")))
static void stepModes(float* __restrict q, float* __restrict v, const float* __restrict w,
                      const float* __restrict wdt, const float* __restrict csd, const float* __restrict snd,
                      const float* __restrict dec, const float* __restrict dw, const float* __restrict tch,
                      const float* __restrict shp, const float* __restrict bin, const float* __restrict bf,
                      float dt, float dr, float a, float eps, float extra) {
  for (int i = 0; i < Bass::kModes; ++i) {
    // (the board's push folded into the same step, in the order the compiler had it)
    const float vv = kBoardOn ? __builtin_fmaf(dt, __builtin_fmaf(bin[i], a, __builtin_fmaf(dr, shp[i], bf[i])), v[i])
                              : __builtin_fmaf(dt, __builtin_fmaf(dr, shp[i], bin[i] * a), v[i]);
    const float x = q[i] * w[i];
    // (The extra turn del, kept a pure rotation: c^2 + s^2 = 1.)
    const float del = wdt[i] * eps;
    const float nrm = 1 / __builtin_sqrtf(__builtin_fmaf(del, del, 1.0f));
    const float cc = __builtin_fmaf(-snd[i], del, csd[i]) * nrm, ss = __builtin_fmaf(csd[i], del, snd[i]) * nrm;
    // (q's gain over w: dw = decay / w kept by tune and bend, so the step's one division a mode is a
    // multiply; v keeps the plain gain)
    const float et = extra * tch[i];
    const float g = dec[i] * et;
    q[i] = __builtin_fmaf(x, cc, vv * ss) * (dw[i] * et);
    v[i] = __builtin_fmaf(cc, vv, -(x * ss)) * g;
  }
}

// The string's slope at the bridge, sum q[i] slope[i]. (Summed sixteen modes abreast: one mode
// after another, as the scalar loop added them, the 64 additions each waited for the last and
// were half of the whole step's time.)
static float slopeAt(const float* __restrict q, const float* __restrict slope) {
  float sl = 0;
  for (int i = 0; i < Bass::kModes; ++i) sl += q[i] * slope[i];
  return sl;
}

// A double stop's hair between its contacts (PJ_DS_HAIR; research/double_stops.md 12). The bow's hair lies across
// both strings: they touch the same hairs, their spacing apart along them (a violin's ~11 mm, the notches'). Each
// string's friction pulls those hairs along the stroke, and the hair, elastic along its length, carries the pull to
// the other contact: at once (a wave, ~5 us over 11 mm at ~2 km/s), and as the ribbon's own longitudinal modes
// (c / 2L ~ 1.5 kHz and its multiples, the stick's give at the head lowering them a little). Each string's speed
// against the hair is then the bow's plus the hair's at its own place, which its own friction and the other's both
// move: the slip of one is a kick under the other, through a compliant path, not the bridge's stiff one.
//   The line: the hairs touching both strings (PJ_DS_HAIR, count), each PJ_DS_HAIR_D (0.16 mm) thick, E PJ_DS_HAIR_E
// (6 GPa), 1300 kg/m3; held at the frog (the hand), at the head on the stick's give along the hair (PJ_DS_HAIR_STICK,
// N/m, the camber: an estimate); losses Q PJ_DS_HAIR_Q (10, as the elastic bow's). Modes sin(k x), tan(k L) =
// -EA k / k_stick; mass rho A (L / 2 - sin(2 k L) / 4 k). The highest bowed string nearest the frog (the player's
// right hand is on the E string's side), each lower one PJ_DS_HAIR_GAP further towards the head. Modes turning more
// than ~0.5 rad a step are driven the less (as the elastic bow's: hairModes).
void Bass::dsHairModes(int top) {
  const double L = hairLen_, x0 = bowAt_ > 0 ? bowAt_ : 0.5 * L, c = std::sqrt(dhEA_ / dhRhoA_);
  dsHairX_ = bowAt_, dsHairTop_ = top;
  static const double kTaper = knob("PJ_DS_HAIR_TAPER", 0.5);
  for (int si = 0; si < kStrings; ++si) dhY_[si] = 0;
  for (int n = 0; n < kDsHairModes; ++n) {
    // (the root of EA z / L cos z + k_stick sin z in ((n + 1/2) pi, (n + 1) pi])
    double lo = (n + 0.5) * M_PI, hi = (n + 1) * M_PI;
    auto g = [&](double z) { return dhEA_ * z / L * std::cos(z) + dhStick_ * std::sin(z); };
    const double glo = g(lo);
    for (int it = 0; it < 60; ++it) {
      const double mid = 0.5 * (lo + hi);
      if ((g(mid) > 0) == (glo > 0)) lo = mid;
      else hi = mid;
    }
    const double z = 0.5 * (lo + hi), k = z / L, w = k * c;
    const double m = dhRhoA_ * (0.5 * L - std::sin(2 * z) / (4 * k));
    dhw_[n] = float(w);
    dhcs_[n] = float(std::cos(w * dt_));
    dhsn_[n] = float(std::sin(w * dt_));
    dhdec_[n] = float(std::exp(-0.5 * w / dhQ_ * dt_));
    dhInvM_[n] = float(1 / m);
    const double taper = 1 / (1 + std::pow(w * dt_ / kTaper, 6));
    for (int si = 0; si < kStrings; ++si) {
      const double x = std::clamp(x0 + dhGap_ * (top - si), 0.005, L - 0.005);
      dhsh_[si][n] = float(std::sin(k * x) * taper);
      dhY_[si] += dhsh_[si][n] * dhsh_[si][n] / float(m);
    }
  }
}

// The whole hair and bow in tension (PJ_DS_HAIR_CHAIN; research/double_stops.md 13). The hairs touching both strings
// (PJ_DS_HAIR, as the modal line's: their area, E, density) are a line of point masses PJ_DS_HAIR_GAP apart (the
// strings' spacing) from the frog to the head. The frog is held (the hand); the head sits on the stick, whose give along
// the hair (PJ_DS_HAIR_STICK, 6e4 N/m, Guettler's) is its bending: PJ_DS_STICK 1, the stick's lowest four bending modes
// in series, 65, 190, 380 and 640 Hz [recalled: Askenfelt 1992, Gough 2012], carrying 55, 25, 13 and 7 % of the give
// [estimate: a bending mode's give at the end falls about as 1 / n^2], Q PJ_DS_STICK_Q (30, an estimate); 0: a plain
// spring under the head's half element.
//   Each element carries only tension (dcMode_ 1). The hairs' pre-tension (PJ_DS_HAIR_T0, N, the bundle's; by
// default the ribbon's, hairT_, over its ~160 hairs, x the hairs counted) is uneven from hair to hair, taken as even
// between none and twice the mean: stretched (s = EA strain >= 0) the bundle pulls T0 + s; shortened, the hairs go
// slack one by one, T = (2 T0 + s)^2 / (4 T0) down to none at s = -2 T0. Smooth (its slope continuous), and it never
// pushes. dcMode_ 2: T0 + s, the plain spring, for comparison. Losses: Q PJ_DS_HAIR_Q at the line's first mode and
// at 4 x it, between them a little less (a Kelvin-Voigt part in each element, only in the hairs still taut, and a
// part on each mass's speed against the bow: Rayleigh's).
void Bass::dcSetup() {
  const double L = hairLen_, c = std::sqrt(dhEA_ / dhRhoA_);
  dcN_ = std::clamp(int(std::lround(L / dhGap_)), 8, kDcMax);
  const double dx = L / dcN_;
  dcDx_ = float(dx), dcM_ = float(dhRhoA_ * dx), dcK_ = float(dhEA_ / dx);
  const double t0 = knob("PJ_DS_HAIR_T0", -1);
  dcT0_ = float(t0 > 0 ? t0 : hairT_ * std::min(1.0, dsHair_ / 160.0));
  dcMirror_ = knob("PJ_DS_HAIR_MIRROR", 0) > 0;
  dcRel_ = float(std::max(0.0, knob("PJ_DS_HAIR_REL", 0)));
  dcNormal_ = float(std::max(0.0, knob("PJ_DS_HAIR_NORMAL", 1)));
  // (the line's first mode: frog held, head on the stick's give; the root of EA z / L cos z + k sin z in (pi / 2, pi])
  double lo = 0.5 * M_PI, hi = M_PI;
  auto g = [&](double z) { return dhEA_ * z / L * std::cos(z) + dhStick_ * std::sin(z); };
  const double glo = g(lo);
  for (int it = 0; it < 60; ++it) {
    const double mid = 0.5 * (lo + hi);
    if ((g(mid) > 0) == (glo > 0)) lo = mid;
    else hi = mid;
  }
  const double w1 = 0.5 * (lo + hi) / L * c, zeta = 0.5 / dhQ_;
  const double a = 1.6 * zeta * w1, b = 0.4 * zeta / w1;  // (zeta = a / 2w + b w / 2: zeta at w1 and at 4 w1)
  dcBeta_ = float(b);
  // (sub-steps: the waves under half an element a sub-step, and the stiffest motion's damped turn well inside the
  // explicit step's limit)
  const double wmax = 2 * c / dx, zm = 0.5 * b * wmax;
  dcSub_ = 1;
  while (dcSub_ < 64) {
    const double h = dt_ / dcSub_;
    if (c * h <= 0.5 * dx && h * wmax * (zm + std::sqrt(zm * zm + 1)) < 1.5) break;
    ++dcSub_;
  }
  dcDecay_ = float(std::exp(-a * dt_ / dcSub_));
  dcZ_ = float(std::sqrt(dhEA_ * dhRhoA_));
  dcY_ = 0.5f / dcZ_;  // (the line's give at a point: two waves running off)
  dcLpF_ = float(1 - std::exp(-dt_ / 2e-4));  // (the pull's reference: the tension 0.2 ms ago, about)
  dcLpS_ = float(1 - std::exp(-dt_ / 0.05));  // (the slow part the arm balances: under ~3 Hz)
  if (knob("PJ_DS_STICK", 1) > 0) {
    static const double kF[kStickModes] = {65, 190, 380, 640}, kShare[kStickModes] = {0.55, 0.25, 0.13, 0.07};
    const double q = std::max(1.0, knob("PJ_DS_STICK_Q", 30));
    stN_ = kStickModes;
    for (int j = 0; j < stN_; ++j) {
      const double w = 2 * M_PI * kF[j], k = dhStick_ / kShare[j], m = k / (w * w);
      stK_[j] = float(k), stM_[j] = float(m), stC_[j] = float(m * w / q);
    }
  } else {
    const double m = 0.5 * dhRhoA_ * dx, w = std::sqrt(dhStick_ / m);
    stN_ = 1;
    stK_[0] = float(dhStick_), stM_[0] = float(m), stC_[0] = float(m * w / dhQ_);
  }
  for (int si = 0; si < kStrings; ++si) dcNf_[si] = 1;
  static bool said = false;
  if (!said && knob("PJ_DS_HAIR_LOG", 0) > 0) {
    said = true;
    std::fprintf(stderr, "dshair chain: %d elements of %.1f mm, %d sub-steps, T0 %.2f N, EA %.0f N, first mode %.0f Hz, give %.4f m/(N s), %s\n",
                 dcN_, 1e3 * dx, dcSub_, dcT0_, dhEA_, w1 / (2 * M_PI), dcY_, dcMode_ == 1 ? "pull only" : "linear");
  }
}

// (the contacts' places along the hair: the highest bowed string's where the bow is, the lower ones the strings'
// spacing further towards the head; PJ_DS_HAIR_MIRROR: towards the frog)
void Bass::dcPlace(int top) {
  const double L = dcN_ * double(dcDx_), x0 = bowAtFine_ > 0 ? bowAtFine_ : bowAt_ > 0 ? bowAt_ : 0.5 * L;
  for (int si = 0; si < kStrings; ++si)
    dcAt_[si] = float(std::clamp(x0 + (dcMirror_ ? -1 : 1) * dhGap_ * (top - si), 0.25 * dcDx_, L - 0.25 * dcDx_));
}

float Bass::dcTension(float x) const {
  const float p = std::clamp(x / dcDx_ - 0.5f, 0.0f, float(dcN_ - 1));
  const int e = std::min(int(p), dcN_ - 2);
  const float r = p - e;
  return dcT_[e] + r * (dcT_[e + 1] - dcT_[e]);
}

// One step of the whole hair (dcSetup): each bowed string's friction f on the string pulls the hair the other way
// (+f along the hair: positive towards the head is the up-bow's way, the bow's positive way being the down-bow's,
// frog first), shared between the two masses either side of its contact; the bow's own acceleration as a push on
// every mass (the line rides on the bow); the head on the stick's modes. After: the tension's slow parts, and at each
// contact the pull now arriving (the rise over the last ~0.2 ms, either side) and the normal force's factor.
void Bass::dcStep(const float* f, float dt) {
  const int N = dcN_;
  float ext[kDcMax + 1] = {};
  float bowV = 0;
  int nb = 0;
  for (int si = 0; si < kStrings; ++si) {
    if (!str_[si].bowOn || !bowShared_[si]) continue;
    bowV += str_[si].bowV, ++nb;
    if (f[si] == 0) continue;
    const float p = dcAt_[si] / dcDx_;
    const int i = std::min(int(p), N - 1);
    const float r = p - i;
    ext[i] += (1 - r) * f[si];
    ext[i + 1] += r * f[si];
  }
  bowV = nb ? bowV / nb : dcBowV_;
  const float push = dcM_ * (bowV - dcBowV_) / dt;  // (the bow's acceleration, positive the down-bow's way: -x)
  dcBowV_ = bowV;
  const float h = dt / dcSub_, hm = h / dcM_, T0 = dcT0_, inv4T0 = 0.25f / T0, beta = dcBeta_ * dcK_;
  const bool pull = dcMode_ == 1;
  float tot[kDcMax];
  for (int k = 0; k < dcSub_; ++k) {
    for (int e = 0; e < N; ++e) {
      const float s = dcK_ * (dcX_[e + 1] - dcX_[e]);
      float T = s, taut = 1;
      if (pull && s < 0) {
        if (s > -2 * T0) T = s + s * s * inv4T0, taut = 1 + 0.5f * s / T0;
        else T = -T0, taut = 0;
      }
      dcT_[e] = T;
      tot[e] = T + beta * taut * (dcV_[e + 1] - dcV_[e]);
    }
    for (int i = 1; i < N; ++i) dcV_[i] = dcDecay_ * (dcV_[i] + hm * (tot[i] - tot[i - 1] + ext[i] + push));
    for (int i = 1; i < N; ++i) dcX_[i] += h * dcV_[i];
    const float Fh = ext[N] - tot[N - 1];
    float xh = 0, vh = 0;
    for (int j = 0; j < stN_; ++j) {
      stV_[j] += h * (Fh - stK_[j] * stQ_[j] - stC_[j] * stV_[j]) / stM_[j];
      stQ_[j] += h * stV_[j];
      xh += stQ_[j], vh += stV_[j];
    }
    dcX_[N] = xh, dcV_[N] = vh;
  }
  for (int e = 0; e < N; ++e) dcTn_[e] += dcLpS_ * (dcT_[e] - dcTn_[e]);
  const float L = N * dcDx_, half = 0.5f * float(dhGap_);
  auto at = [&](const float* a, float x) {
    const float p = std::clamp(x / dcDx_ - 0.5f, 0.0f, float(N - 1));
    const int e = std::min(int(p), N - 2);
    const float r = p - e;
    return a[e] + r * (a[e + 1] - a[e]);
  };
  for (int si = 0; si < kStrings; ++si) {
    if (!str_[si].bowOn || !bowShared_[si]) {
      dcP_[si] = dcInF_[si] = dcInH_[si] = 0, dcNf_[si] = 1;
      continue;
    }
    const float x = dcAt_[si], xf = std::max(0.0f, x - half), xh = std::min(L, x + half);
    const float tf = dcTension(xf), th = dcTension(xh);
    // (the pull arriving: the tension of the waves running in towards the contact from either side, its own going
    // out left aside: from the frog's side (T - Z v) / 2, from the head's (T + Z v) / 2; its rise over ~0.2 ms)
    auto vel = [&](float y) {
      const float q = std::clamp(y / dcDx_, 0.0f, float(N) - 1e-3f);
      const int i = int(q);
      return dcV_[i] + (q - i) * (dcV_[i + 1] - dcV_[i]);
    };
    const float inF = 0.5f * (tf - dcZ_ * vel(xf)), inH = 0.5f * (th + dcZ_ * vel(xh));
    dcInF_[si] += dcLpF_ * (inF - dcInF_[si]);
    dcInH_[si] += dcLpF_ * (inH - dcInH_[si]);
    dcP_[si] = std::max(0.0f, std::max(inF - dcInF_[si], inH - dcInH_[si]));
    if (dcNormal_ > 0) {
      const float d = ((L - x) * (tf - at(dcTn_, xf)) + x * (th - at(dcTn_, xh))) / (L * T0);
      dcNf_[si] = std::clamp(1 + dcNormal_ * d, 0.0f, 2.0f);
    }
  }
}

// (PJ_BOW_BANDS: n x n systems, n <= kBandMax, by Gaussian elimination with partial pivoting: A x = B, B's m columns
// overwritten with x; false if singular)
constexpr int kBandSolveMax = 16;
#if defined(__AVX512F__)
// (AVX-512, as Plate::nlForceVec: a row of 16 doubles is two vectors of 8, the whole row at once. The row operations
// run over the whole row, the columns left of the pivot too: those hold what elimination left there and are read
// no more (the pivot's column k is, and every column right of it, which stay exact); the back substitution a row of
// B at a time. The lanes past n and m carry what the stack held and are never read. The scalar build: the loops below)
static bool bandSolve(int n, double (*A)[kBandSolveMax], double (*B)[kBandSolveMax], int m) {
  const bool a2 = n > 8, b2 = m > 8;
  for (int k = 0; k < n; ++k) {
    int p = k;
    for (int i = k + 1; i < n; ++i)
      if (std::fabs(A[i][k]) > std::fabs(A[p][k])) p = i;
    if (std::fabs(A[p][k]) < 1e-300) return false;
    if (p != k) {
      for (int h = 0; h < (a2 ? 16 : 8); h += 8) {
        const __m512d x = _mm512_loadu_pd(A[k] + h), y = _mm512_loadu_pd(A[p] + h);
        _mm512_storeu_pd(A[k] + h, y), _mm512_storeu_pd(A[p] + h, x);
      }
      for (int h = 0; h < (b2 ? 16 : 8); h += 8) {
        const __m512d x = _mm512_loadu_pd(B[k] + h), y = _mm512_loadu_pd(B[p] + h);
        _mm512_storeu_pd(B[k] + h, y), _mm512_storeu_pd(B[p] + h, x);
      }
    }
    const double inv = 1 / A[k][k];
    const __m512d ak0 = _mm512_loadu_pd(A[k]), ak1 = a2 ? _mm512_loadu_pd(A[k] + 8) : ak0;
    const __m512d bk0 = _mm512_loadu_pd(B[k]), bk1 = b2 ? _mm512_loadu_pd(B[k] + 8) : bk0;
    for (int i = k + 1; i < n; ++i) {
      const double r = A[i][k] * inv;
      if (r == 0) continue;
      const __m512d vr = _mm512_set1_pd(r);
      _mm512_storeu_pd(A[i], _mm512_fnmadd_pd(vr, ak0, _mm512_loadu_pd(A[i])));
      if (a2) _mm512_storeu_pd(A[i] + 8, _mm512_fnmadd_pd(vr, ak1, _mm512_loadu_pd(A[i] + 8)));
      _mm512_storeu_pd(B[i], _mm512_fnmadd_pd(vr, bk0, _mm512_loadu_pd(B[i])));
      if (b2) _mm512_storeu_pd(B[i] + 8, _mm512_fnmadd_pd(vr, bk1, _mm512_loadu_pd(B[i] + 8)));
    }
  }
  for (int k = n - 1; k >= 0; --k) {
    __m512d v0 = _mm512_loadu_pd(B[k]), v1 = b2 ? _mm512_loadu_pd(B[k] + 8) : v0;
    for (int i = k + 1; i < n; ++i) {
      const __m512d a = _mm512_set1_pd(A[k][i]);
      v0 = _mm512_fnmadd_pd(a, _mm512_loadu_pd(B[i]), v0);
      if (b2) v1 = _mm512_fnmadd_pd(a, _mm512_loadu_pd(B[i] + 8), v1);
    }
    const __m512d d = _mm512_set1_pd(A[k][k]);
    _mm512_storeu_pd(B[k], _mm512_div_pd(v0, d));
    if (b2) _mm512_storeu_pd(B[k] + 8, _mm512_div_pd(v1, d));
  }
  return true;
}
#else
static bool bandSolve(int n, double (*A)[kBandSolveMax], double (*B)[kBandSolveMax], int m) {
  for (int k = 0; k < n; ++k) {
    int p = k;
    for (int i = k + 1; i < n; ++i)
      if (std::fabs(A[i][k]) > std::fabs(A[p][k])) p = i;
    if (std::fabs(A[p][k]) < 1e-300) return false;
    if (p != k) {
      for (int j = 0; j < n; ++j) std::swap(A[k][j], A[p][j]);
      for (int j = 0; j < m; ++j) std::swap(B[k][j], B[p][j]);
    }
    const double inv = 1 / A[k][k];
    for (int i = k + 1; i < n; ++i) {
      const double r = A[i][k] * inv;
      if (r == 0) continue;
      for (int j = k; j < n; ++j) A[i][j] -= r * A[k][j];
      for (int j = 0; j < m; ++j) B[i][j] -= r * B[k][j];
    }
  }
  for (int k = n - 1; k >= 0; --k)
    for (int j = 0; j < m; ++j) {
      double v = B[k][j];
      for (int i = k + 1; i < n; ++i) v -= A[k][i] * B[i][j];
      B[k][j] = v / A[k][k];
    }
  return true;
}
#endif

// (PJ_BOW_BANDS: the bands' sums a band a lane, out[b] = sum over rows r < n of x[r] M[r][b] for the lanes b < lanes,
// M's rows 64-byte aligned: 16 floats one AVX-512 vector, 16 doubles two (one when lanes <= 8). As Plate::nlForceVec:
// the vector code with AVX-512, the same sums in plain loops without; the lanes past `lanes` are not read)
static inline void bandColumns(const double (*M)[kBandSolveMax], const double* x, int n, int lanes, double* out) {
#if defined(__AVX512F__)
  __m512d a0 = _mm512_setzero_pd(), a1 = _mm512_setzero_pd();
  if (lanes > 8) {
    for (int r = 0; r < n; ++r) {
      const __m512d xr = _mm512_set1_pd(x[r]);
      a0 = _mm512_fmadd_pd(xr, _mm512_load_pd(M[r]), a0);
      a1 = _mm512_fmadd_pd(xr, _mm512_load_pd(M[r] + 8), a1);
    }
    _mm512_store_pd(out + 8, a1);
  } else {
    for (int r = 0; r < n; ++r) a0 = _mm512_fmadd_pd(_mm512_set1_pd(x[r]), _mm512_load_pd(M[r]), a0);
  }
  _mm512_store_pd(out, a0);
#else
  for (int b = 0; b < lanes; ++b) out[b] = 0;
  for (int r = 0; r < n; ++r)
    for (int b = 0; b < lanes; ++b) out[b] += x[r] * M[r][b];
#endif
}
static inline void bandColumns(const float (*M)[kBandSolveMax], const float* x, int n, int lanes, float* out) {
#if defined(__AVX512F__)
  (void)lanes;
  __m512 a = _mm512_setzero_ps();
  for (int r = 0; r < n; ++r) a = _mm512_fmadd_ps(_mm512_set1_ps(x[r]), _mm512_load_ps(M[r]), a);
  _mm512_store_ps(out, a);
#else
  for (int b = 0; b < lanes; ++b) out[b] = 0;
  for (int r = 0; r < n; ++r)
    for (int b = 0; b < lanes; ++b) out[b] += x[r] * M[r][b];
#endif
}
// (out = sum over k < n of g[idx[k]] x the row Rw[k], its first `width` columns (<= 16) in the lanes; less: out minus
// it. The active set's products with the kept inverse, a row at a time instead of a column's gathered dot products)
static inline void bandRows(const double* g, const int* idx, int n, const double (*Rw)[kBandSolveMax], int width, double* out, bool less) {
#if defined(__AVX512F__)
  __m512d a0 = less ? _mm512_load_pd(out) : _mm512_setzero_pd();
  if (width > 8) {
    __m512d a1 = less ? _mm512_load_pd(out + 8) : _mm512_setzero_pd();
    for (int k = 0; k < n; ++k) {
      const __m512d c = _mm512_set1_pd(less ? -g[idx[k]] : g[idx[k]]);
      a0 = _mm512_fmadd_pd(c, _mm512_load_pd(Rw[k]), a0), a1 = _mm512_fmadd_pd(c, _mm512_load_pd(Rw[k] + 8), a1);
    }
    _mm512_store_pd(out + 8, a1);
  } else {
    for (int k = 0; k < n; ++k) a0 = _mm512_fmadd_pd(_mm512_set1_pd(less ? -g[idx[k]] : g[idx[k]]), _mm512_load_pd(Rw[k]), a0);
  }
  _mm512_store_pd(out, a0);
#else
  for (int c = 0; c < width; ++c) {
    double v = less ? out[c] : 0.0;
    for (int k = 0; k < n; ++k) v += (less ? -g[idx[k]] : g[idx[k]]) * Rw[k][c];
    out[c] = v;
  }
#endif
}
// (two at once over the same rows: the string's two planes under the bands; two chains of sums each, the loads shared)
static inline void bandColumns2(const float (*M)[kBandSolveMax], const float* x, const float* y, int n, int lanes, float* outX, float* outY) {
#if defined(__AVX512F__)
  (void)lanes;
  __m512 a0 = _mm512_setzero_ps(), a1 = _mm512_setzero_ps(), b0 = _mm512_setzero_ps(), b1 = _mm512_setzero_ps();
  int r = 0;
  for (; r + 1 < n; r += 2) {
    const __m512 m0 = _mm512_load_ps(M[r]), m1 = _mm512_load_ps(M[r + 1]);
    a0 = _mm512_fmadd_ps(_mm512_set1_ps(x[r]), m0, a0), a1 = _mm512_fmadd_ps(_mm512_set1_ps(x[r + 1]), m1, a1);
    b0 = _mm512_fmadd_ps(_mm512_set1_ps(y[r]), m0, b0), b1 = _mm512_fmadd_ps(_mm512_set1_ps(y[r + 1]), m1, b1);
  }
  for (; r < n; ++r) {
    const __m512 m0 = _mm512_load_ps(M[r]);
    a0 = _mm512_fmadd_ps(_mm512_set1_ps(x[r]), m0, a0), b0 = _mm512_fmadd_ps(_mm512_set1_ps(y[r]), m0, b0);
  }
  _mm512_store_ps(outX, _mm512_add_ps(a0, a1)), _mm512_store_ps(outY, _mm512_add_ps(b0, b1));
#else
  for (int b = 0; b < lanes; ++b) outX[b] = outY[b] = 0;
  for (int r = 0; r < n; ++r)
    for (int b = 0; b < lanes; ++b) outX[b] += x[r] * M[r][b], outY[b] += y[r] * M[r][b];
#endif
}

// The hair across its width in bands (PJ_BOW_BANDS; Bass.h, nBand_; research/bow_width.md): one step of string si's
// contact. ac: the string's speed against the hair, less its own under the hair (the bow's, the twist's spring, the
// hair's along the stroke as the one contact feels it); Yc: the give every band shares (the twist, the elastic or
// whole hair); base: the weight now. Each band: the string's speed under it (its own shape; the bridge's frame), its
// hairs' spring and the neighbours' shear (explicit), the other string's same band's hairs (a double stop); its share
// of the weight with its own rosin flicker; the other strings' slips dipping its grip (PJ_DS_SLIPXFER, band by band).
// Then the contact solved as a whole: the bands' give to each other's forces (the string's, Ys; the shared give; the
// hairs' own, K w and D w, only for their differences unless PJ_BOW_BAND_COMMON); each band sticks while it can and
// slips while it can (the one contact's hysteresis, band by band): the sticking bands' forces hold their speed, the
// slipping ones' follow the friction law at their speed (Newton from the fastest slip down: the larger root, as the
// one contact takes); a sticking band over its limit lets go, a slipping one with no slip left is caught; again until
// nothing changes. The string slips as a whole (BowPlayer's ear, PJ_SLIP_LOG, the releases) while more than half its
// weight's bands slip. Returns the friction on the string, the bands' sum (N).
float Bass::bandContact(int si, Str& s, float ac, float Yc, float base, float turnK, float bay, float baz, float dt) {
  static_assert(kBandMax == kBandSolveMax, "bandSolve");
  Bands& B0 = bands_[si];
  const int N = B0.n;
  Bands& B = B0;
  static const float kBowNoise = float(knob("PJ_BOW_NOISE", 0.5));
  const double wb = kHair * (1 - 0.6 * (s.bowTilt < 0.01f ? 0.0 : double(s.bowTilt))) / N;
  const double kb = bandK_ * wb, yl = 1 / std::max(1e-9, double(bandD_) * wb);
  const double ks = bandKs_ >= 0 ? double(bandKs_) : bandK_ * bandCohere_ * bandCohere_ / std::max(1e-6, wb);
  const double tn = slipClock_, t0 = tn - dt_;
  alignas(64) double a[kBandMax], Y[kBandMax][kBandMax], Fn[kBandMax], Fd[kBandMax], lim[kBandMax], full[kBandMax], vsp[kBandMax];
  alignas(64) double mS[kBandMax], mD[kBandMax];  // (each band's friction: the rosin's coat under it, setRosin)
  alignas(64) double nz[kBandMax];  // (each band's flicker now, its sliding friction's)
  static const double kNoiseV = std::max(1e-4, knob("PJ_BOW_BAND_NOISE_V", 0.05));
  auto hz = [](double m) { return m / (m + kNoiseV); };
  // (the rosin's coat along the hair: where on the hair each band is now, the bow's travel; PJ_BOW_ROSIN_ALONG)
  B.hairAt += double(s.bowV) * dt_;
  const double along = rosinAlong_ > 0 ? B.hairAt : 0;
  const bool wave = bandWave_ && dsHair_ > 0 && bowShared_[si] && dsShared_ >= 2;
  const bool xferOn = xferK_ > 0 && bowShared_[si] && dsShared_ >= 2;
  // (the hairs' springs and the ribbon's shear stepped implicitly: (I + dt yl (K w + shear)) x' = x + dt yl F, B.hM its
  // inverse, kept while the band's width is as it was. Stepped forward, the shear between bands a third of a millimetre
  // wide (a soft, tilted violin note at 16 bands) was over the step's limit: the bands chattered 3-5 times a period)
  if (!(B.hOk && B.hWb == wb && B.hN == N)) {
    double A[kBandMax][kBandMax] = {}, I[kBandMax][kBandMax] = {};
    const double g = double(dt) * yl;
    for (int b = 0; b < N; ++b) {
      A[b][b] = 1 + g * kb, I[b][b] = 1;
      if (b > 0) A[b][b] += g * ks, A[b][b - 1] -= g * ks;
      if (b < N - 1) A[b][b] += g * ks, A[b][b + 1] -= g * ks;
    }
    B.hOk = bandSolve(N, A, I, N);
    for (int b = 0; b < N; ++b) {
      B.hRow[b] = 0;
      for (int c = 0; c < N; ++c) B.hM[b][c] = I[b][c], B.hMT[c][b] = I[b][c], B.hRow[b] += I[b][c];
    }
    B.hWb = wb, B.hN = N, ++B.ver;
  }
  alignas(64) double spr[kBandMax];
  for (int b = 0; b < N; ++b) {
    double sp = kb * B.hw[b];
    if (ks > 0) {
      if (b > 0) sp += ks * (B.hw[b] - B.hw[b - 1]);
      if (b < N - 1) sp += ks * (B.hw[b] - B.hw[b + 1]);
    }
    spr[b] = sp;
  }
  bandColumns(B.hMT, spr, N, N, vsp);  // (the hairs' own speed from their spring, before this step's friction)
  for (int b = 0; b < N; ++b) vsp[b] *= -yl;
  // (the string's speed under every band at once: each mode's speed x its shape over the bands, a band a lane)
  alignas(64) float vyb[kBandMax], vzb[kBandMax];
  bandColumns2(B.shT, s.v[0], s.v[1], kModes, N, vyb, vzb);
  for (int b = 0; b < N; ++b) {
    B.hvPrev[b] = B.hv[b];
    const float vy = vyb[b], vz = vzb[b];
    const float vh = s.bowSin * (vy + dt * B.br[b] * bay) + s.bowCos * (vz + dt * B.br[b] * baz);
    double arr = 0;
    if (wave)
      for (int sj = 0; sj < kStrings; ++sj)
        if (sj != si && str_[sj].bowOn && bowShared_[sj]) {
          const Bands& O = bands_[sj];  // (its band at the same place across the ribbon: the strings' counts may differ)
          const int ob = O.n == N ? b : std::min(O.n - 1, (2 * b + 1) * O.n / (2 * N));
          arr += sj < si ? O.hvPrev[ob] : O.hv[ob];
        }
    a[b] = double(vh) + ac - vsp[b] - arr;
    B.noise[b] += noiseK_ * (bandRng_[si][b].uniform() - B.noise[b]);
  }
  alignas(64) float nb[kBandMax];  // (each band's own flicker, its rosin patch's: Bands::nK)
  bandColumns(B.nKT, B.noise, N, N, nb);
  for (int b = 0; b < N; ++b) {
    // (the flicker: the whole ribbon's, the one contact's stream, and each band's own; PJ_BOW_BAND_NOISE_COMMON c of
    // the one and sqrt(1 - c^2) of the other in size, the band's own x B.flick)
    const double n = kBowNoise * bandNoiseG_ * (bandNoiseC_ * s.bowNoise + bandNoiseP_ * B.flick * nb[b]);
    {
      double g = 1;
      if (rosinAlong_ > 0) {  // (the coat along the hair: knots kRosinKnot apart, the band's value between two of them)
        const double u = along / kRosinKnot;
        const double fl = std::floor(u);
        const int k0 = int(((long long)fl % kRosinKnots + kRosinKnots) % kRosinKnots), k1 = (k0 + 1) % kRosinKnots;
        const double w = u - fl;
        g += rosinAlong_ * ((1 - w) * rosinK_[k0][b] + w * rosinK_[k1][b]);
      }
      mS[b] = kMuS * rosinS_[b] * g, mD[b] = std::min(mS[b] - 0.05, kMuD * rosinD_[b] * g);
    }
    // (the flicker while sliding grows with the sliding: the rosin's micro stick-slip is a sliding's, nothing at the
    // grip; x m / (m + PJ_BOW_BAND_NOISE_V, 0.05 m/s) at the slip's speed m (bandContact's Newton). So it sounds at the
    // release's fast slip and dies as the string is caught: at its full size near the catch, at 16 bands, it let the
    // violin's soft notes be caught and let go again 3-5 times a period)
    nz[b] = n;
    Fn[b] = std::max(0.0, double(base) * B.wt[b]);
    // (the grip's limit flickers with the whole ribbon only, as the one contact's did (BassSpec::gripFlicker of it): a
    // band's own flicker is its rosin's micro stick-slip while it slides, the hiss; let into the limit, at 16 bands it
    // let the bands go 3 .. 17 times a period. Each band's own limit is its coat's, the rosin pattern)
    Fd[b] = std::max(0.0, base * B.wt[b] * (1 + double(gripFlicker_) * kBowNoise * s.bowNoise));
    if (turnK != 1 && elastic_ < 2) Fn[b] *= turnK, Fd[b] *= turnK;
    full[b] = mS[b] * Fd[b];
    double dipUse = 0;
    if (xferOn) {
      const double tau = xferTau_;
      while (B.qn[b] > 0 && B.qT[b][B.q0[b]] <= tn) {
        const int q = B.q0[b];
        const double tc = std::max(B.qT[b][q], t0);
        B.dip[b] = std::max(B.qA[b][q], B.dip[b] * float(std::exp(-(tc - B.dipT[b]) / tau)));
        B.dipT[b] = tc;
        dipUse = std::max(dipUse, double(B.dip[b]));
        B.q0[b] = (q + 1) % kXferQ, --B.qn[b];
      }
      if (B.dip[b] > 0) {
        B.dip[b] *= float(std::exp(-(tn - B.dipT[b]) / tau));
        B.dipT[b] = tn;
        dipUse = std::max(dipUse, double(B.dip[b]));
        if (B.dip[b] < 1e-6f) B.dip[b] = 0;
      }
    } else if (xferK_ > 0) {
      B.qn[b] = 0, B.dip[b] = 0, B.tr[b] = false;
    }
    lim[b] = full[b] - std::min(0.9 * Fd[b] * (mS[b] - mD[b]), dipUse);
  }
  for (int b = 0; b < N; ++b) {  // (a row at a time, over every lane: those past N are not read)
    const double off = Yc - yl * (bandCommon_ ? 0.0 : B.hRow[b] / N);
    for (int c = 0; c < kBandMax; ++c) Y[b][c] = double(B.Ys[b][c]) + off + yl * B.hM[b][c];
  }
  // (the active set: 0 sticking, +-1 slipping that way; pinned: let go but with no slip left, held at the static friction)
  int st[kBandMax];
  bool moved[kBandMax] = {}, pinned[kBandMax] = {};
  double f[kBandMax] = {}, viol[kBandMax] = {};
  for (int b = 0; b < N; ++b) st[b] = B.slip[b] ? (a[b] > 0 ? 1 : -1) : 0;
  auto mu = [&](int b, double m) { return mD[b] + (mS[b] - mD[b]) / (1 + m / kMuV); };
  // (all the bands sticking, the step's commonest: the give's inverse kept while the give is as it was, B.yInv)
  const bool same = B.yOk && B.yVer == B.ver && B.yYc == Yc && B.yYl == yl && B.yN == N;
  if (!same) {
    double A[kBandMax][kBandMax], I[kBandMax][kBandMax] = {};
    for (int b = 0; b < N; ++b)
      for (int c = 0; c < N; ++c) A[b][c] = Y[b][c], I[b][c] = b == c;
    B.yOk = bandSolve(N, A, I, N);
    for (int b = 0; b < N; ++b)
      for (int c = 0; c < N; ++c) B.yInv[b][c] = I[b][c], B.yInvT[c][b] = I[b][c];
    B.yVer = B.ver, B.yYc = Yc, B.yYl = yl, B.yN = N;
  }
  for (int iter = 0; iter < 4 * N + 4; ++iter) {
    int S[kBandMax], P[kBandMax], ns = 0, np = 0;
    double ap[kBandMax];
    for (int b = 0; b < N; ++b) ap[b] = a[b];
    for (int b = 0; b < N; ++b) {
      if (st[b] == 0) S[ns++] = b;
      else if (pinned[b]) {
        f[b] = -st[b] * Fn[b] * mS[b];
        for (int c = 0; c < N; ++c) ap[c] += Y[c][b] * f[b];
      } else P[np++] = b;
    }
    // (the sticking bands' forces in terms of the slipping ones': f_S = -Y_SS^-1 (a_S + Y_SP f_P))
    alignas(64) double Ass[kBandMax][kBandMax], R[kBandMax][kBandMax];
    for (int i = 0; i < ns; ++i) {
      R[i][0] = ap[S[i]];
      for (int j = 0; j < np; ++j) R[i][1 + j] = Y[S[i]][P[j]];
    }
    if (ns == N && B.yOk) {  // (all sticking: the kept inverse)
      alignas(64) double v[kBandMax];
      bandColumns(B.yInvT, ap, N, N, v);
      for (int i = 0; i < N; ++i) R[i][0] = v[i];
    } else if (ns > 0 && B.yOk && 2 * ns >= N) {
      // (most sticking: Y_SS^-1 from the kept inverse G of the whole, G_SS - G_SQ G_QQ^-1 G_QS, Q the others: a small
      // solve of the others' size instead of the sticking ones')
      int Q[kBandMax], nq = 0;
      for (int b = 0; b < N; ++b)
        if (st[b] != 0) Q[nq++] = b;
      alignas(64) double Gqq[kBandMax][kBandMax], T[kBandMax][kBandMax];
      const int mc = 1 + np;
      for (int i = 0; i < nq; ++i) {
        for (int j = 0; j < nq; ++j) Gqq[i][j] = B.yInv[Q[i]][Q[j]];
        bandRows(B.yInv[Q[i]], S, ns, R, mc, T[i], false);  // (a row of R at a time, its columns in the lanes)
      }
      if (nq > 0) bandSolve(nq, Gqq, T, mc);
      for (int i = 0; i < ns; ++i) {
        const double* gi = B.yInv[S[i]];
        bandRows(gi, S, ns, R, mc, Ass[i], false);
        bandRows(gi, Q, nq, T, mc, Ass[i], true);
      }
      for (int i = 0; i < ns; ++i)
        for (int c = 0; c < mc; ++c) R[i][c] = Ass[i][c];
    } else if (ns > 0) {
      for (int i = 0; i < ns; ++i)
        for (int j = 0; j < ns; ++j) Ass[i][j] = Y[S[i]][S[j]];
      bandSolve(ns, Ass, R, 1 + np);
    }
    int noroot = -1;
    double m[kBandMax] = {};
    if (np > 0) {
      double At[kBandMax], M[kBandMax][kBandMax];
      for (int i = 0; i < np; ++i) {
        double v = ap[P[i]];
        for (int k = 0; k < ns; ++k) v -= Y[P[i]][S[k]] * R[k][0];
        At[i] = st[P[i]] * v;
        for (int j = 0; j < np; ++j) {
          double y = Y[P[i]][P[j]];
          for (int k = 0; k < ns; ++k) y -= Y[P[i]][S[k]] * R[k][1 + j];
          M[i][j] = st[P[i]] * st[P[j]] * y;
        }
      }
      // (Newton from the fastest slip, every band at the sliding friction, down to the larger root)
      double lo = 1e300;
      for (int i = 0; i < np; ++i) {
        double v = At[i];
        for (int j = 0; j < np; ++j) v -= M[i][j] * Fn[P[j]] * mD[P[j]];
        m[i] = v;
        if (v <= 0 && v < lo) lo = v, noroot = P[i];
      }
      for (int it = 0; it < 16 && noroot < 0; ++it) {
        double J[kBandMax][kBandMax], g[kBandMax][kBandMax];
        double F[kBandMax], Fp[kBandMax];
        for (int j = 0; j < np; ++j) {
          const double q = 1 + m[j] / kMuV;
          const int b = P[j];
          const double mm = std::max(0.0, m[j]), h = hz(mm), hp = kNoiseV / ((mm + kNoiseV) * (mm + kNoiseV)), g = std::max(0.0, 1 + nz[b] * h);
          F[j] = Fn[b] * g * mu(b, m[j]), Fp[j] = Fn[b] * (-g * (mS[b] - mD[b]) / (kMuV * q * q) + nz[b] * hp * mu(b, m[j]));
        }
        for (int i = 0; i < np; ++i) {
          double r = m[i] - At[i];
          for (int j = 0; j < np; ++j) r += M[i][j] * F[j], J[i][j] = (i == j) + M[i][j] * Fp[j];
          g[i][0] = r;
        }
        if (!bandSolve(np, J, g, 1)) break;
        double big = 0, low = 1e300;
        int at = -1;
        for (int i = 0; i < np; ++i) {
          m[i] -= g[i][0], big = std::max(big, std::fabs(g[i][0]));
          if (m[i] <= 0 && m[i] < low) low = m[i], at = i;
        }
        if (at >= 0) {
          noroot = P[at];
          break;
        }
        if (big < 1e-9) break;
      }
      for (int j = 0; j < np; ++j) {
        const int b = P[j];
        const double mm = std::max(0.0, m[j]);
        f[b] = -st[b] * Fn[b] * std::max(0.0, 1 + nz[b] * hz(mm)) * mu(b, mm);
      }
    }
    for (int i = 0; i < ns; ++i) {
      double v = R[i][0];
      for (int j = 0; j < np; ++j) v += R[i][1 + j] * f[P[j]];
      f[S[i]] = -v;
    }
    bool change = false;
    if (noroot >= 0) {  // (no slip left: caught, unless it was let go this very step over its limit: then held at it)
      if (moved[noroot]) pinned[noroot] = true;
      else st[noroot] = 0;
      change = true;
    } else {
      for (int i = 0; i < ns; ++i) {
        const int b = S[i];
        if (std::fabs(f[b]) > lim[b]) st[b] = f[b] > 0 ? -1 : 1, moved[b] = true, viol[b] = std::fabs(f[b]) - lim[b], change = true;
      }
    }
    if (!change) break;
  }
  // (the bands' releases and captures, the string's as a whole; the hairs' give; the transfer's transients sent)
  double fsum = 0, w0 = 0, w1 = 0;
  double tRel[kBandMax];
  int order[kBandMax], nr = 0;
  for (int b = 0; b < N; ++b) {
    fsum += f[b];
    const bool now = st[b] != 0;
    if (B.slip[b] && now) w0 += B.wt[b];
    if (now) w1 += B.wt[b];
    if (!B.slip[b] && now) {
      const double mp = B.margin[b], mn = viol[b];
      const double fr = mp < 0 && mn > mp ? -mp / (mn - mp) : 1.0;
      tRel[b] = tn - (1 - fr) * dt_;
      order[nr++] = b;
      ++B.rel[b];
      if (xferOn && viol[b] + lim[b] <= full[b]) ++B.trig[b];  // (let go only by the dip)
      if (bandLog_) {
        const double r[4] = {double(si), double(b), 1.0, tRel[b]};
        std::fwrite(r, sizeof r, 1, bandLog_);
      }
    } else if (B.slip[b] && !now && bandLog_) {
      const double r[4] = {double(si), double(b), 0.0, tn};
      std::fwrite(r, sizeof r, 1, bandLog_);
    }
    B.margin[b] = now ? 0.0f : float(std::fabs(f[b]) - lim[b]);
  }
  const bool was = s.slipping;
  s.slipping = was ? w1 >= 0.5 - 1e-6 : w1 > 0.5 + 1e-6;
  if (!was && s.slipping && slipLog_) {  // (PJ_SLIP_LOG: the moment half the contact's weight had let go)
    for (int k = 1; k < nr; ++k)  // (by the moment each let go)
      for (int j = k; j > 0 && tRel[order[j]] < tRel[order[j - 1]]; --j) std::swap(order[j], order[j - 1]);
    double w = w0, t = tn;
    bool trig = false;
    for (int k = 0; k < nr; ++k) {
      w += B.wt[order[k]];
      if (w > 0.5 + 1e-6) {
        t = tRel[order[k]], trig = xferOn && viol[order[k]] + lim[order[k]] <= full[order[k]];
        break;
      }
    }
    const double r[2] = {double(si) + (trig ? 0.125 : 0.0), t};
    std::fwrite(r, sizeof r, 1, slipLog_);
  }
  const double fm = bandCommon_ ? 0.0 : fsum / N;
  alignas(64) double fd[kBandMax], hfb[kBandMax];
  for (int c = 0; c < N; ++c) fd[c] = f[c] - fm;
  bandColumns(B.hMT, fd, N, N, hfb);
  for (int b = 0; b < N; ++b) {
    const bool now = st[b] != 0;
    // (the hairs: Kelvin-Voigt, massless: D w v = the friction's push on them (its difference) - K w x - the shear)
    const double hf = hfb[b];
    B.hv[b] = float(vsp[b] - hf * yl);
    B.hw[b] += dt * B.hv[b];
    if (xferOn) {  // (PJ_DS_SLIPXFER band by band: this band's slip, its friction's fall, to the other strings' same band)
      const float fa = float(std::fabs(f[b]));
      double start = -1;
      float rate = 0;
      if (!B.slip[b] && now) {
        start = tRel[b], rate = (B.fa[b] - fa) / float(dt_);
        B.tr[b] = rate > 0;
      } else if (B.tr[b] && now) {
        rate = (B.fa[b] - fa) / float(dt_), start = tn - dt_;
        if (rate <= 0) B.tr[b] = false;
      } else {
        B.tr[b] = false;
      }
      if (rate > 0 && start >= 0)
        for (int sj = 0; sj < kStrings; ++sj) {
          if (sj == si || !str_[sj].bowOn || !bowShared_[sj]) continue;
          Bands& O = bands_[sj];
          const bool pull = ((s.bowV > 0) == (si > sj)) != xferMirror_;
          const float g = pull ? 1.0f : xferBack_;
          if (g <= 0) continue;
          // (to the same band, the same hairs; PJ_BOW_BAND_XSPREAD s of it spread over all the other string's bands by
          // their shares of the weight: a whole sweep then dips each band as the one contact's slip dipped the whole)
          const int ob = O.n == N ? b : std::min(O.n - 1, (2 * b + 1) * O.n / (2 * N));  // (its band at the same place)
          for (int c = 0; c < O.n; ++c) {
            const float share = (1 - bandXs_) * (c == ob) + bandXs_ * O.wt[c];
            if (share <= 0) continue;
            // (x N / 5: each band's piece of a sweep is its share of the friction's fall, and the pieces arriving one
            // after another each set the dip (the deeper), not summing: at 16 bands the coupling fell to a tenth of the 5
            // bands' (0.6 against 7 % of the releases triggered on the six dyads). PJ_DS_SLIPXFER is the 5 bands' k, 3 the
            // owner's: "I like 07-phrase-slipxfer3-spread-bands5.wav")
            const float amt = float(xferK_ * g * xferRef_ * rate * (N / 5.0)) * share;
            const double at = start + xferD_;
            if (O.qn[c] > 0) {  // (pieces of one moment summed: one transient)
              const int last = (O.q0[c] + O.qn[c] - 1) % kXferQ;
              if (std::fabs(O.qT[c][last] - at) < 1e-6) {
                O.qA[c][last] += amt;
                continue;
              }
            }
            if (O.qn[c] >= kXferQ) continue;
            const int q = (O.q0[c] + O.qn[c]++) % kXferQ;
            O.qT[c][q] = at, O.qA[c][q] = amt;
          }
        }
      B.fa[b] = fa;
    }
    B.slip[b] = now;
    B.f[b] = float(f[b]);
  }
  return float(fsum);
}

// (PJ_BOW_BANDS) The modes' drive: each band's friction by its own shape, the pushes across the stroke (the elastic
// bow's stage 2, PJ_DS_NORMAL) by the mean shape as before; y's and z's shapes apart, the drive's factors then 1.
void Bass::bandDrive(int si, const Str& s, float f, float* drive) {
  const Bands& B = bands_[si];
  const float iy = s.bowSin * s.invModalMass, iz = s.bowCos * s.invModalMass;
  const float py = drive[0] - f * iy, pz = drive[1] - f * iz;
  // (band by band over the modes: each band's shape a row of kModes floats, four AVX-512 vectors, in the order they lie)
  alignas(64) float F[kModes] = {};
  for (int b = 0; b < B.n; ++b) {
    const float fb = B.f[b];
    const float* sh = B.shape[b];
    for (int i = 0; i < kModes; ++i) F[i] += fb * sh[i];
  }
  for (int i = 0; i < kModes; ++i) {
    bandShY_[i] = iy * F[i] + py * s.bowShape[i];
    bandShZ_[i] = iz * F[i] + pz * s.bowShape[i];
  }
  drive[0] = drive[1] = 1;
}

// A double stop's normal force through the hair (Bass.h, dsNormal_): each bowed string under the
// shared hair, its place across the stroke under the hair (towards the top, along the pressing
// direction); between two neighbours the hair is a line under its tension over their spacing, a
// spring T / d (x the share of the ribbon touching them, as tilted: setBowTilt): the higher string
// (nearer the stick) pressed the more, the lower the less, the arm's sum unchanged. The slow part
// (under 5 Hz, the hand's pace, as PJ_BOW_HAND_HZ) is the player's own balance (BowPlayer's): taken
// away. Each string then feels its added force in its friction and as a push across the stroke.
void Bass::dsNormalForces(float dt) {
  float yp[kStrings] = {}, touch[kStrings] = {};
  bool on[kStrings] = {};
  for (int si = 0; si < kStrings; ++si) {
    const Str& s = str_[si];
    on[si] = s.bowOn && bowShared_[si];
    if (!on[si]) {
      dsDN_[si] = dsNSlow_[si] = 0;
      continue;
    }
    float qy = 0, qz = 0;
    for (int i = 0; i < kModes; ++i) {
      qy += s.q[0][i] * s.bowShape[i];
      qz += s.q[1][i] * s.bowShape[i];
    }
    yp[si] = -s.bowCos * qy + s.bowSin * qz;
    touch[si] = 1 - 0.6f * s.bowTilt;
  }
  const float k = dsNormal_ * dsKd_, lp = 2 * float(M_PI) * 5 * dt;
  for (int si = 0; si < kStrings; ++si) {
    if (!on[si]) continue;
    float dn = 0;
    for (int sj = si - 1; sj <= si + 1; sj += 2)
      if (sj >= 0 && sj < kStrings && on[sj]) dn += k * 0.5f * (touch[si] + touch[sj]) * (yp[sj] - yp[si]);
    dsNSlow_[si] += lp * (dn - dsNSlow_[si]);
    dsDN_[si] = dn - dsNSlow_[si];
    dsYp_[si] = yp[si];
  }
  static const bool kLog = knob("PJ_DS_LOG", 0) > 0;  // (tests: the force's swing against the bow's, ~0.25 s)
  if (kLog) {
    static double n = 0, a[kStrings] = {}, b[kStrings] = {}, y[kStrings] = {};
    for (int si = 0; si < kStrings; ++si)
      if (on[si]) a[si] += dsDN_[si] * dsDN_[si], b[si] += str_[si].bowF, y[si] += yp[si] * yp[si];
    if (++n >= 24000) {
      for (int si = 0; si < kStrings; ++si)
        if (on[si]) std::fprintf(stderr, "dsnormal string %d: dN rms %.4f N, bow force %.3f N, across rms %.2f um\n", si, std::sqrt(a[si] / n), b[si] / n, 1e6 * std::sqrt(y[si] / n));
      n = 0;
      for (int si = 0; si < kStrings; ++si) a[si] = b[si] = y[si] = 0;
    }
  }
}

static const double kSlipYHz = knob("PJ_DS_SLIPK_Y_HZ", 500);  // (dsFeet)

// One step of the strings, the bow, the tailpiece and the bridge (BassSpec::oversample of them a
// sample), against the body as the last sample left it.
template <bool kHairs, bool kElastic, bool kDsHair>
void Bass::stepStrings() {
  PJ_KERNEL_TIME("Bass::stepStrings");
  ++steps_;
  static const bool kProbe = knob("PJ_SLIP_PROBE", 0) > 0;
  if (kProbe) {
    static const double kP1 = knob("PJ_SLIP_T1", 1.4);
    if (probeT_ < kP1 && probeT_ + dt_ >= kP1)
      for (int si = 0; si < kStrings; ++si) {
        const Str& s = str_[si];
        if (s.probeN <= 0) continue;
        const double f = s.def.f0 * s.def.length / s.len, n = s.probeN, F = s.probeF / n, V = s.probeV / n, D = s.probeD / n;
        const double mu = s.def.tension / std::pow(2 * s.def.length * s.def.f0, 2), z = std::sqrt(s.def.tension * mu);
        const double beta = std::clamp(D / s.len, 0.02, 0.3);
        const double lo = (0.01 + 0.68 * beta) * z * V / (beta * beta), hi = std::max(1.05 * lo, (0.5 + 8 * beta) * z * V / beta);
        std::fprintf(stderr, "slipprobe string %d f %.2f slips/period %.3f force %.4f speed %.4f beta %.4f lo %.4f hi %.4f attack %.1f ms\n", si, f,
                     s.probeSlips / (f * n * dt_), F, V, beta, lo, hi, atkT_[si] >= 0 ? 1000 * atkT_[si] : -1.0);
      }
    probeT_ += dt_;
  }
  if (ctl_ == 0) control();
  ctl_ = (ctl_ + 1) & 15;
  if (slipLog_ || xferK_ > 0 || bandLog_) slipClock_ += dt_;
  const float dt = float(dt_);
  const float lever = float(kBridgeH_ / kFeet_);
  float Fy = 0, Fz = 0, moment = 0, Ftail = 0, stretchPull = 0;
  float pullY[kStrings] = {}, pullZ[kStrings] = {}, pullB[kStrings] = {}, pullT[kStrings] = {};  // (each string's slopes at the bridge, its tension, its pull behind it: dsFeet)
  // (a double stop: the hair's motion at the contacts, each string's share; shareBow)
  float hairSum = 0;
  if constexpr (kHairs)
    for (int si = 0; si < kStrings; ++si)
      if (str_[si].bowOn && bowShared_[si]) hairSum += hairV_[si];
  // (the elastic bow: the hair's own speed at the contact, along the stroke, before this step's
  // friction; the friction of every string on it, summed)
  float hairVel = 0, hairF = 0;
  if constexpr (kElastic)
    for (int n = 0; n < kHairModes; ++n) hairVel += hsh_[n] * hv_[n];
  // (a double stop's hair between its contacts, PJ_DS_HAIR: its speed at each bowed string's place before this
  // step's friction; each string's friction on it)
  float dhVel[kStrings] = {}, dhF[kStrings] = {};
  float flickCommon = 0, rockT = 0;  // (PJ_DS_FLICKER's shared draw this step; PJ_TAIL_ROCK's torque)
  bool flickDrawn = false;
  if constexpr (kDsHair)
    for (int si = 0; si < kStrings; ++si)
      if (str_[si].bowOn && bowShared_[si])
        for (int n = 0; n < kDsHairModes; ++n) dhVel[si] += dhsh_[si][n] * dhv_[n];
  if constexpr (kDsHair)
    if (dcMode_)  // (the whole hair: its speed at the contact, towards the head; the bow's positive way is towards the frog)
      for (int si = 0; si < kStrings; ++si)
        if (str_[si].bowOn && bowShared_[si]) {
          const float p = dcAt_[si] / dcDx_;
          const int i = std::min(int(p), dcN_ - 1);
          const float r = p - i;
          dhVel[si] = -((1 - r) * dcV_[i] + r * dcV_[i + 1]);
        }
  if constexpr (kDsHair) {
    static const bool kLog = knob("PJ_DS_HAIR_LOG", 0) > 0;  // (tests: the hair's speed at each contact against the bow's, each ~0.25 s)
    if (kLog) {
      static double n = 0, v2[kStrings] = {}, b[kStrings] = {};
      for (int si = 0; si < kStrings; ++si) v2[si] += dhVel[si] * dhVel[si], b[si] += std::fabs(str_[si].bowV);
      if (++n >= 24000) {
        for (int si = 0; si < kStrings; ++si)
          if (b[si] > 0) std::fprintf(stderr, "dshair string %d: hair speed rms %.2f mm/s, bow %.1f mm/s, give %.4f m/(N s)\n", si, 1e3 * std::sqrt(v2[si] / n), 1e3 * b[si] / n, dhY_[si]);
        n = 0;
        for (int si = 0; si < kStrings; ++si) v2[si] = b[si] = 0;
      }
      if (dcMode_) {  // (the whole hair: the tension between the contacts and either side, its least and most; the time
                      // the segment between them is more than half slack; the normal force's swing; early releases)
        static double m = 0, lo[3] = {1e9, 1e9, 1e9}, hi[3] = {-1e9, -1e9, -1e9}, slack = 0, nf2[kStrings] = {}, pmax[kStrings] = {};
        int a = -1, c = -1;
        for (int si = 0; si < kStrings; ++si)
          if (str_[si].bowOn && bowShared_[si]) (a < 0 ? a : c) = si;
        if (a >= 0 && c >= 0) {
          if (dcAt_[c] < dcAt_[a]) std::swap(a, c);
          const float x[3] = {dcAt_[a] - float(dhGap_), 0.5f * (dcAt_[a] + dcAt_[c]), dcAt_[c] + float(dhGap_)};
          for (int k = 0; k < 3; ++k) {
            const double t = dcTension(x[k]);
            lo[k] = std::min(lo[k], t), hi[k] = std::max(hi[k], t);
          }
          slack += dcTension(x[1]) < -dcT0_;
          for (int si = 0; si < kStrings; ++si) nf2[si] += (dcNf_[si] - 1) * (dcNf_[si] - 1), pmax[si] = std::max(pmax[si], double(dcP_[si]));
          if (++m >= 24000) {
            std::fprintf(stderr, "dshair chain at %.3f m: tension change frog side %+.3f..%+.3f, between %+.3f..%+.3f, head side %+.3f..%+.3f N (T0 %.2f); between half slack %.1f %%\n",
                         dcAt_[a], lo[0], hi[0], lo[1], hi[1], lo[2], hi[2], dcT0_, 100 * slack / m);
            for (int si = 0; si < kStrings; ++si)
              if (str_[si].bowOn && bowShared_[si])
                std::fprintf(stderr, "  string %d (%s): normal force swing %.2f %%, pull up to %.3f N, early releases %u\n", si, si == a ? "frog side" : "head side",
                             100 * std::sqrt(nf2[si] / m), pmax[si], dcTrig_[si]);
            m = slack = 0;
            for (int k = 0; k < 3; ++k) lo[k] = 1e9, hi[k] = -1e9;
            for (int si = 0; si < kStrings; ++si) nf2[si] = pmax[si] = 0, dcTrig_[si] = 0;
          }
        }
      }
    }
  }
  // (a double stop's normal force through the hair between neighbouring strings: Bass.h, dsNormal_)
  if (dsNormal_ > 0 && dsShared_ >= 2) dsNormalForces(dt);
  for (int si = 0; si < kStrings; ++si) {
    Str& s = str_[si];
    if (!s.active) continue;
    // The finger's force: up over kRise (a raised cosine), held, off over slip.
    double ff = 0;
    const double c = s.fingerClock;
    if (c < kRise_) ff = s.fingerTarget * 0.5 * (1 - std::cos(M_PI * c / kRise_));
    else if (c < kRise_ + kHold_) ff = s.fingerTarget;
    else if (c < kRise_ + kHold_ + s.slip + s.cut) {
      // The string slides along the pad (the force easing by a third), then
      // leaves its edge all at once (calloused skin: within ~0.15 ms; soft
      // flesh rounds it): that last step is the pluck's definition, its
      // overtones up to several kHz.
      // (slip 0: a fleshy fingertip's release, Bass::pluck's `release`: the flesh, pressed in by the
      // string, springs back as the string leaves it, the force falling as e^(-t / release) (over six
      // time constants, its end joined to nothing): the string's own wave resistance against the
      // flesh's stiffness, a first-order fall, no edge to give the high overtones)
      const double u = s.slip > 0 ? (c - kRise_ - kHold_) / s.slip : 1.0;
      if (s.slip <= 0) {
        static const double kE = 9 * std::exp(-8.0);
        const double x = 8 * (c - kRise_ - kHold_) / s.cut;
        ff = s.fingerTarget * std::max(0.0, (1 + x) * std::exp(-x) - kE) / (1 - kE);
      } else {
        ff = u < 1 ? s.fingerTarget * (1 - 0.35 * u)
                   : s.fingerTarget * 0.65 * 0.5 * (1 + std::cos(M_PI * (c - kRise_ - kHold_ - s.slip) / s.cut));
      }
      // The skin slides off the string's winding: it catches and lets go on
      // the way (the pluck's small rasp), most for dry, calloused skin.
      // (A fleshy release, slip 0: the pad rolls off the string more than it slides along it, PJ_PIZZ_RASP 0.3 of
      // the rasp: at the whole of it, over a release this slow, its noise stood ~20 dB over the fall's own 7th
      // and 8th overtones on the cello's A string, the overtones the flesh was there to take away.)
      static const double kFleshRasp = knob("PJ_PIZZ_RASP", 0.3);
      ff *= 1 + (s.slip <= 0 ? kFleshRasp : 1.0) * (0.25 + 0.35 * skin_) * rng_.uniform();
    }
    const bool held = c < kRise_ + kHold_;
    s.fingerClock += dt_;
    float drive[2] = {0, 0};
    if (ff != 0) {  // (no finger on it: no sine and cosine to find, every step of every string)
      drive[0] = float(ff * std::sin(s.fingerAngle)) * s.invModalMass;
      drive[1] = float(ff * std::cos(s.fingerAngle)) * s.invModalMass;
    }
    const float* shape = s.finger;
    const float* shapeZ = nullptr;  // (PJ_BOW_BANDS: the drive's shape along z, when it differs from y's)
    if (s.bowOn) {
      // A change of direction as a paintbrush's (PJ_ARCO_BRUSH, the owner's paste of 2026-12-06 on the arm as a chain:
      // "the arm initiates the turn early while the wrist and fingers lag behind ... the wrist and fingers uncurl
      // smoothly, absorbing the inertia of the stick"; a locked wrist "forces the entire mass of the arm to stop and
      // restart abruptly"): the arm's speed turns (bowVm) and the hair's follows it (bowV), each a stage of 0.41 x
      // the turn's time, so the hair leaves its speed and reaches the new one without a corner, through nothing when
      // the one stage did. Elsewhere one stage, the arm and the hand together, as before.
      static const bool kBrush = knob("PJ_ARCO_BRUSH", 0) > 0;
      static const int kLandMode = int(knob("PJ_BOW_LAND_MODE", 2));
      if (s.bouncing) {  // (the bounce: bounce())
        s.bounceClock += dt;
        s.bowV = s.bowVm = s.bowVTo;
        const float u = s.bounceClock / s.bounceOn;
        s.bowF = s.bowFm = s.bowFTo * (u < 1 ? std::max(s.bounceFloor, s.bouncePk * std::sin(float(M_PI) * u)) : s.bounceFloor);
      } else if (s.biting) {  // (the bite: biteNext)
        s.biteClock += dt;
        const float t = s.biteClock - s.biteTp, vTo = s.bowVTo;
        // (the review of 2026-12-08, a bow maker's: the pull reached in 2 ms is ~500 m/s^2, an arm's is 1-20; the pinch
        // over the window's top held the string stuck 30-45 ms, a dead start before the 40 ms timeout let go. Now the
        // pull takes at least PJ_BITE_ACC_MIN s, the pinch is at most PJ_BITE_PINCH_MAX x the stroke's force, held at
        // most PJ_BITE_HOLD s: the click from the stored displacement let go, not from a stuck string)
        static const float kAccMin = float(knob("PJ_BITE_ACC_MIN", 0.008)), kPinchMax = float(knob("PJ_BITE_PINCH_MAX", 1.3)),
                           kHold = float(knob("PJ_BITE_HOLD", 0.008));
        const float acc = std::max(kAccMin, s.biteAcc);
        if (t < 0) s.bowV = 0;
        else if (t < acc) s.bowV = s.biteV0 + (vTo * s.biteK - s.biteV0) * t / acc;
        else s.bowV = vTo * (1 + (s.biteK - 1) * std::exp(-(t - acc) / std::max(1e-3f, s.biteDecay)));
        s.bowVm = s.bowV;
        // (the weight: pressed in 2 ms at the pinch, held until the string breaks free (at most 40 ms past the pull),
        // then let go to the stroke's)
        if (!s.biteFree && t > 0 && (s.slipping || t > kHold)) s.biteFree = true;
        const float aim = s.biteFree ? s.bowFTo : std::min(s.biteP, kPinchMax) * s.bowFTo;
        const float k = 1 - std::exp(-dt / std::max(2e-4f, s.biteFree ? 0.41f * s.biteRel : 0.41f * 0.002f));
        s.bowFm += k * (aim - s.bowFm);
        s.bowF += k * (s.bowFm - s.bowF);
        if (s.bowFTo <= 0 || (s.biteFree && t > acc + 4 * s.biteDecay)) s.biting = false;
      } else if (s.landing && kLandMode == 2) {  // (landing, the owner's: the bow at its speed from the touch; only the weight lands)
        s.landClock += dt;
        s.bowV = s.bowVm = s.bowVTo;
      } else if (s.landing && kLandMode == 1) {  // (landing, Guettler's: the speed at a constant acceleration to its own)
        s.landClock += dt;
        const float a = s.bowVTo / std::max(1e-3f, s.landDur);
        s.bowV = std::fabs(s.bowV + a * dt) < std::fabs(s.bowVTo) ? s.bowV + a * dt : s.bowVTo;
        s.bowVm = s.bowV;
      } else if (s.landing) {  // (landing: the speed in two stages too)
        s.bowVm += s.bowKLV * (s.bowVTo - s.bowVm);
        s.bowV += s.bowKLV * (s.bowVm - s.bowV);
      } else if (kBrush && s.bowTurn > 0) {
        s.bowVm += s.bowK2 * (s.bowVTo - s.bowVm);
        s.bowV += s.bowK2 * (s.bowVm - s.bowV);
      } else {
        s.bowV += s.bowK * (s.bowVTo - s.bowV);
        s.bowVm = s.bowV;
      }
      if (s.biting || s.bouncing) {
        // (the bite's, the bounce's weight: above)
      } else if (s.landing) {  // (landing: the weight in two stages, no corner at the touch; then as any stroke)
        static const float kTrack = float(knob("PJ_BOW_LAND_TRACK", 0));
        if (kLandMode == 2) {  // (the weight from nothing to the stroke's over the landing: 0: linear, 1: smoothstep, 2: sine-in)
          static const int kShape = int(knob("PJ_BOW_LAND_SHAPE", 2));
          const float u = std::clamp(s.landClock / std::max(1e-3f, s.landDur), 0.0f, 1.0f);
          const float w = kShape == 0 ? u : kShape == 1 ? u * u * (3 - 2 * u) : 1 - std::cos(0.5f * float(M_PI) * u);
          static const float kFloor = float(knob("PJ_BOW_LAND_FLOOR", 0));  // (the weight at the touch, x the stroke's)
          s.bowF = s.bowFm = s.bowFTo * (kFloor + (1 - kFloor) * w);
          if (u >= 1) s.landing = false;
        } else if (kLandMode == 1) {  // (the weight settles at the touch, a share of the stroke's, growing with the speed to it)
          static const float kTouch = float(knob("PJ_BOW_LAND_TOUCH", 0.003)), kShare = float(knob("PJ_BOW_LAND_WEIGHT", 0.5));
          const float k = 1 - std::exp(-dt / (0.41f * kTouch));
          const float r = std::clamp(std::fabs(s.bowV) / std::max(1e-4f, std::fabs(s.bowVTo)), 0.0f, 1.0f);
          const float aim = s.bowFTo * (kShare + (1 - kShare) * r);
          s.bowFm += k * (aim - s.bowFm);
          s.bowF += k * (s.bowFm - s.bowF);
        } else if (kTrack > 0) {  // (the weight tied to the speed: F = F_to (v / v_to)^p)
          const float r = std::clamp(std::fabs(s.bowV) / std::max(1e-4f, std::fabs(s.bowVTo)), 0.0f, 1.0f);
          s.bowF = s.bowFm = s.bowFTo * std::pow(r, kTrack);
        } else {
          s.bowFm += s.bowKL * (s.bowFTo - s.bowFm);
          s.bowF += s.bowKL * (s.bowFm - s.bowF);
        }
        if (s.bowFTo <= 0 || (s.bowF >= 0.97f * s.bowFTo && std::fabs(s.bowV) >= 0.97f * std::fabs(s.bowVTo))) s.landing = false;
      } else {
        s.bowF += s.bowKF * (s.bowFTo - s.bowF);
      }
      if (s.bowFTo <= 0 && s.bowF < 2e-3f) {  // the bow has left the string
        s.bowOn = false;
        nThrown_[si] = false;
        s.bowF = s.bowFm = 0;
        s.landing = s.biting = s.bouncing = false;
        drive[0] = drive[1] = 0;
      } else {
        // The string's velocity under the hair, along the stroke, after this
        // sample's other forces; the bow's force f adds Y f to it.
        float vy = 0, vz = 0;
        for (int i = 0; i < kModes; ++i) {
          vy += s.v[0][i] * s.bowShape[i];
          vz += s.v[1][i] * s.bowShape[i];
        }
        float bay = ay_, baz = az_;
        if (slipX_) bay += slipK1_ * crossY_[si], baz += slipK1_ * crossZ_[si];  // (PJ_DS_SLIPK: the other strings' push on the bridge, more)
        const float vh = s.bowSin * (vy + dt * s.bowBr * bay) + s.bowCos * (vz + dt * s.bowBr * baz);
        // The string also rolls under the hair: it twists (its surface ahead
        // of its middle by bowTw), a well-damped spring: at once it gives
        // yt f (torsional waves running off along the string, mostly lost);
        // held, it winds up only so far (it springs back at bowTwR, a few
        // times the string's own frequency).
        const float yt = s.tN ? s.tRes + s.tY : s.bowTors;
        const float back = (s.tN ? s.tR : s.bowTwR) * s.bowTw;
        float vt = 0;  // (PJ_BOW_TWIST_MODES: the twist's modes' surface velocity under the hair)
        for (int i = 0; i < s.tN; ++i) vt += s.tv[i] * s.tsh[i];
        // (the elastic bow: the hair's own give at the contact, taken with the string's)
        float Y = dt * s.invModalMass * s.bowSum + yt;
        if constexpr (kElastic) Y += dt * hY_;
        if constexpr (kDsHair)
          if (bowShared_[si]) {  // (the hair's own give at this string's place)
            if (dcMode_) Y += dcY_;
            else Y += dt * dhY_[si];
          }
        // The rosin is not even along the hair: the grip flickers (the bow's
        // hiss), a noise through a low-pass.
        if (dsFlickB_ > 0 && dsShared_ >= 2 && bowShared_[si]) {  // (PJ_DS_FLICKER: one rosin under a double stop)
          if (!flickDrawn) flickCommon = rng_.uniform(), flickDrawn = true;
          s.bowNoise += noiseK_ * (dsFlickA_ * rng_.uniform() + dsFlickB_ * flickCommon - s.bowNoise);
        } else {
          s.bowNoise += noiseK_ * (rng_.uniform() - s.bowNoise);
        }
        static const float kBowNoise = float(knob("PJ_BOW_NOISE", 0.5));
        // (the elastic bow's stage 2: the force is the hair's spring across, as the stick and the
        // string under it move; the arm presses with the force asked: normalForce)
        float turnK = 1;
        if (s.bowTurn > 0) {
          static const bool kTurnClean = knob("PJ_BOW_CHANGE_CLEAN", 1) > 0;
          static const float kTurnFloor = float(knob("PJ_ARCO_TURN_FLOOR", 0.3));
          const float to = std::fabs(s.bowVTo);
          const float ref = std::max(1e-4f, std::min(s.bowTurn, to));
          if (kTurnClean) {
            // (PJ_BOW_CHANGE_CLEAN=1, OrchestraReview Violin & viola #8: ease lighter into the zero-crossing
            // to avoid static-friction snag, then bring normal force back ahead of velocity (sqrt) on the new
            // stroke and clear at 0.98 * to with no step jump so the string settles without a +20 c sharp tail.)
            const float u = std::clamp(std::fabs(s.bowV) / ref, 0.0f, 1.0f);
            const float fl = std::min(kTurnFloor, 0.18f);
            if (s.bowV * s.bowVTo > 0) {
              if (std::fabs(s.bowV) > 0.98f * to) s.bowTurn = 0;
              else turnK = fl + (1.0f - fl) * std::sqrt(u);
            } else {
              turnK = fl + (1.0f - fl) * u;
            }
          } else {
            if (s.bowV * s.bowVTo > 0 && std::fabs(s.bowV) > 0.9f * to) s.bowTurn = 0;
            else turnK = std::max(kTurnFloor, std::fabs(s.bowV) / ref);
          }
        }
        float base = kElastic && elastic_ >= 2 ? normalForce(si, s, vy, vz, turnK, dt) : s.bowF;
        if (dsDN_[si] != 0) base = std::max(0.0f, base + dsDN_[si]);  // (a double stop: its share of the arm's weight now)
        if constexpr (kDsHair)
          if (dcMode_ && bowShared_[si]) base *= dcNf_[si];  // (the whole hair: the tensions beside the contact press it, more or less)
        float Fn = base * (1 + kBowNoise * s.bowNoise);
        // (BassSpec::gripFlicker: how much of that flicker reaches the grip's limit and the slip's
        // own speed, which decide when the string lets go and is caught; the friction while it
        // slips flickers in full, the hiss. 1: all of it, as on the violin and the viola.)
        const bool split = gripFlicker_ != 1;
        float Fd = split ? base * (1 + kBowNoise * gripFlicker_ * s.bowNoise) : Fn;
        if (turnK != 1 && !(kElastic && elastic_ >= 2)) {
          Fn *= turnK;
          Fd *= turnK;
        }
        if (!split) Fd = Fn;
        // (a double stop: the hair under this string moved by the others' friction)
        float a = vh - back - s.bowV;  // the string's surface against the hair, without friction
        if (s.tN) a += vt;
        if constexpr (kHairs)
          if (bowShared_[si]) a -= hairSum - hairV_[si];
        if constexpr (kElastic) a -= hairVel;  // (the elastic bow: the hair's own speed under the string)
        if constexpr (kDsHair) a -= dhVel[si];  // (PJ_DS_HAIR: the hair's speed at this string's place)
        // (PJ_BOW_BANDS: the hair across its width in bands, each its own grip: Bass::bandContact; else the one contact)
        float f = 0;
        const bool wasSlipping = s.slipping;
        if (nBand_ > 1) {
          f = bandContact(si, s, a - vh, Y - dt * s.invModalMass * s.bowSum, base, turnK, bay, baz, dt);
          s.releases += !wasSlipping && s.slipping;
          if (!wasSlipping && s.slipping) s.relStep = steps_;
          static const bool kProbeB = knob("PJ_SLIP_PROBE", 0) > 0;
          static const double kP0B = knob("PJ_SLIP_T0", 0.4), kP1B = knob("PJ_SLIP_T1", 1.4);
          if (kProbeB && probeT_ >= kP0B && probeT_ < kP1B) {
            s.probeSlips += !wasSlipping && s.slipping;
            s.probeF += s.bowF;
            s.probeV += std::fabs(s.bowV);
            s.probeD += s.bowDist;
            s.probeN += 1;
          }
          s.bowTw += dt * (s.bowTors * f - back);
          if (s.tN) s.bowTw += dt * (s.tRes - s.bowTors) * f, twistStep(s, f, dt);
          if constexpr (kElastic) hairF += f;
          if constexpr (kDsHair) dhF[si] = bowShared_[si] ? f : 0.0f;
        } else {
          const float A = std::fabs(a), sg = a > 0 ? 1.0f : -1.0f;
          bool canStick = A <= Y * Fd * kMuS;
          dcEarly_ = false;
          if constexpr (kDsHair)  // (the whole hair, PJ_DS_HAIR_REL: a pull arriving lets the grip go early, towards the sliding friction)
            if (dcRel_ > 0 && canStick && !s.slipping && dcP_[si] > 0) {
              const float p = dcP_[si] / (dcP_[si] + dcRel_);
              if (A > Y * Fd * (kMuS - (kMuS - kMuD) * p)) canStick = false, ++dcTrig_[si], dcEarly_ = true;
            }
          // (PJ_DS_SLIPXFER: the other strings' slips arriving dip this one's static limit, Bass.h xferK_. Each piece of a
          // slip's transient (a step of its friction's fall) arrives at its own moment within the step and sets the dip to
          // its size if that is deeper than what is left of the last (the dip recovering over xferTau_); the grip's
          // margin is taken there, between the last step's and this one's. The limit is kept over the sliding friction. A
          // dipped limit lets a sticking string go (at the moment its margin crossed) and keeps a slipping one from being
          // caught. With PJ_DS_COSTART only the arrival's moment counts, and only a sticking string near its limit.)
          xferEarly_ = false;
          const bool xferOn = xferK_ > 0 && bowShared_[si] && dsShared_ >= 2;
          float xm = 0, xmp = 0;  // (the plain margin, now and the last step's: + the grip cannot hold)
          if (xferOn) {
            xm = A - Y * Fd * kMuS, xmp = xferMOk_[si] ? xferM_[si] : xm;
            const double tn = slipClock_, t0 = tn - dt_;
            const float cap = 0.9f * Fd * (kMuS - kMuD);
            const bool sticking = canStick && !s.slipping;
            while (xferQN_[si] > 0 && xferQT_[si][xferQ0_[si]] <= tn) {
              const int q = xferQ0_[si];
              const double tc = std::max(xferQT_[si][q], t0);
              const float amt = xferQA_[si][q];
              xferQ0_[si] = (q + 1) % kXferQ, --xferQN_[si];
              const float mi = xmp + (xm - xmp) * float((tc - t0) / dt_);
              float low;
              if (xferCo_ > 0) {
                low = xferCo_ * amt;
              } else {
                xferL_[si] = std::max(amt, xferL_[si] * float(std::exp(-(tc - xferLT_[si]) / xferTau_)));
                xferLT_[si] = tc;
                low = xferL_[si];
              }
              if (sticking && !xferEarly_ && mi + Y * std::min(cap, low) > 0) xferEarly_ = true, xferTrigT_ = tc;
            }
            if (xferCo_ <= 0 && xferL_[si] > 0) {
              xferL_[si] *= float(std::exp(-(tn - xferLT_[si]) / xferTau_));
              xferLT_[si] = tn;
              if (xferL_[si] < 1e-6f) xferL_[si] = 0;
              if (xm + Y * std::min(cap, xferL_[si]) > 0) canStick = false;  // (at the step's end: the margin rose into the dip)
            }
            if (xferEarly_) canStick = false;
            xferM_[si] = xm, xferMOk_[si] = true;
          } else if (xferK_ > 0) {
            xferQN_[si] = 0, xferL_[si] = 0, xferMOk_[si] = false, xferF_[si] = 0, xferTr_[si] = false;
          }
          // Slipping at speed u > 0 (the same way as a): u = A - Y Fd mu(u),
          // mu(u) = muD + (muS - muD) / (1 + u / v0): the larger root.
          const float a1 = A - Y * Fd * kMuD;
          const float disc = (a1 + kMuV) * (a1 + kMuV) - 4 * kMuV * Y * Fd * (kMuS - kMuD);
          const float u = disc >= 0 ? 0.5f * (a1 - kMuV + std::sqrt(disc)) : -1.0f;
          const bool canSlip = u > 0;
          s.slipping = s.slipping ? canSlip || !canStick : !canStick;
          s.releases += !wasSlipping && s.slipping;  // (each release: once a period in Helmholtz's motion)
          if (!wasSlipping && s.slipping) s.relStep = steps_;
          if (slipLog_) {  // (tests, PJ_SLIP_LOG: each release, its string and moment: where the grip's margin crossed, within the step)
            const float m = A - Y * Fd * kMuS;
            if (!wasSlipping && s.slipping) {
              const float pm = slipM_[si];
              const double fr = pm < 0 && m > pm ? double(-pm / (m - pm)) : 1.0;
              // (+0.25: let go early, PJ_DS_HAIR_REL; +0.125: by another string's release, PJ_DS_SLIPXFER, at its moment)
              const double r[2] = {double(si) + (dcEarly_ ? 0.25 : xferEarly_ ? 0.125 : 0.0), xferEarly_ ? xferTrigT_ : slipClock_ - (1 - fr) * dt_};
              std::fwrite(r, sizeof r, 1, slipLog_);
            }
            slipM_[si] = m;
          }
          // (tests, PJ_SLIP_PROBE=1: the hair's releases counted between PJ_SLIP_T0 and PJ_SLIP_T1 s,
          // with the bow's mean force, speed and place, printed once at T1 to stderr: tools/test.py strings)
          static const bool kProbe = knob("PJ_SLIP_PROBE", 0) > 0;
          static const double kP0 = knob("PJ_SLIP_T0", 0.4), kP1 = knob("PJ_SLIP_T1", 1.4);
          if (kProbe && probeT_ >= kP0 && probeT_ < kP1) {
            s.probeSlips += !wasSlipping && s.slipping;
            s.probeF += s.bowF;
            s.probeV += std::fabs(s.bowV);
            s.probeD += s.bowDist;
            s.probeN += 1;
          }
          f = s.slipping ? -sg * Fn * (kMuD + (kMuS - kMuD) / (1 + std::max(u, 0.0f) / kMuV)) : -a / Y;
          s.bowTw += dt * (yt * f - back);
          if (s.tN) s.bowTw += dt * (s.tRes - yt) * f, twistStep(s, f, dt);
          if constexpr (kElastic) hairF += f;  // (the elastic bow: -f on the hair)
          if constexpr (kDsHair) dhF[si] = bowShared_[si] ? f : 0.0f;
          if (xferOn) {  // (PJ_DS_SLIPXFER: this string's slip, its friction's fall step by step, sent to the other bowed strings)
            static const bool kXferLog = knob("PJ_DS_SLIPXFER_LOG", 0) > 0;  // (tests: the slips' falls and peak rates)
            const float fa = std::fabs(f);
            const bool wasTr = xferTr_[si];
            double start = -1;  // (this step's piece of the transient: its start, s; its rate, N/s; capture or release)
            float rate = 0;
            bool capt = false;
            if (!wasSlipping && s.slipping) {  // (the release: from the moment the margin crossed)
              const double fr = xferEarly_ ? 1.0 : xmp < 0 && xm > xmp ? double(-xmp / (xm - xmp)) : 1.0;
              start = xferEarly_ ? xferTrigT_ : slipClock_ - (1 - fr) * dt_;
              rate = (xferF_[si] - fa) / float(dt_);
              xferTr_[si] = rate > 0, xferDrop_[si] = 0, xferPk_[si] = 0;
            } else if (xferTr_[si] && s.slipping) {  // (the slip's friction still falling: the transient goes on)
              rate = (xferF_[si] - fa) / float(dt_);
              start = slipClock_ - dt_;
              if (rate <= 0) xferTr_[si] = false;
            } else if (wasSlipping && !s.slipping && xferCapt_ > 0) {  // (the capture: the friction's rise, a share)
              rate = xferCapt_ * (fa - xferF_[si]) / float(dt_);
              start = slipClock_ - dt_, capt = true;
              xferTr_[si] = false;
            } else {
              xferTr_[si] = false;
            }
            if (rate > 0 && start >= 0) {
              if (!capt) xferDrop_[si] += rate * float(dt_), xferPk_[si] = std::max(xferPk_[si], rate);
              for (int sj = 0; sj < kStrings; ++sj) {
                if (sj == si || !str_[sj].bowOn || !bowShared_[sj] || xferQN_[sj] >= kXferQ) continue;
                // (the pull's way, research/double_stops.md 13: in a down-bow the higher string's release pulls on the
                // lower, in an up-bow the lower's on the higher; a capture the other way; PJ_DS_HAIR_MIRROR the strings'
                // order along the hair reversed)
                const bool pull = (((s.bowV > 0) == (si > sj)) != xferMirror_) != capt;
                const float g = pull ? 1.0f : xferBack_;
                if (g <= 0) continue;
                const int q = (xferQ0_[sj] + xferQN_[sj]++) % kXferQ;
                xferQT_[sj][q] = start + xferD_, xferQA_[sj][q] = float(xferK_ * g * xferRef_ * rate);
              }
            }
            if (kXferLog && wasTr && !xferTr_[si]) xferLog(xferDrop_[si], xferPk_[si]);
            xferF_[si] = fa;
          }
        }
        if (kProbe && !wasSlipping && s.slipping) {  // (PJ_SLIP_PROBE: Guettler's criterion, the start)
          const double per = s.len / (s.def.f0 * s.def.length);
          if (atkLast_[si] >= 0 && std::fabs((probeT_ - atkLast_[si]) / per - 1) < 0.1) {
            if (++atkGood_[si] == 1) atkFirst_[si] = atkLast_[si];
            if (atkGood_[si] >= 5 && atkT_[si] < 0) atkT_[si] = atkFirst_[si] - atkOn_[si];
          } else {
            atkGood_[si] = 0;
          }
          atkLast_[si] = probeT_;
        }
        if (kHairs && bowShared_[si]) {  // (the string pushes the hair back by its friction: -f on the hair's spring and mass)
          hairV_[si] += dt * (-f - hairC_ * hairV_[si] - hairK_ * hairU_[si]) / hairM_;
          hairU_[si] += dt * hairV_[si];
        }
        drive[0] = f * s.bowSin * s.invModalMass;
        drive[1] = f * s.bowCos * s.invModalMass;
        if (kElastic && elastic_ >= 2) {  // (stage 2: the hair's force across, less its slow part, pushes the string towards the top)
          // (PJ_BOW_ACROSS_PUSH 0: not, the force across only pressing the friction: tests, which of the two moves the partials)
          static const float kPush = float(knob("PJ_BOW_ACROSS_PUSH", 1));
          const float p = kPush * (nN_[si] - nSlow_[si]) * s.invModalMass;
          drive[0] -= p * s.bowCos;
          drive[1] += p * s.bowSin;
        }
        if (dsDN_[si] != 0) {  // (a double stop: the hair between the strings pushes this one towards the top, or lets it up)
          const float p = dsDN_[si] * s.invModalMass;
          drive[0] -= p * s.bowCos;
          drive[1] += p * s.bowSin;
        }
        shape = s.bowShape;
        if (nBand_ > 1) {  // (PJ_BOW_BANDS: each band's friction by its own shape; the pushes across by the mean one)
          bandDrive(si, s, f, drive);
          shape = bandShY_, shapeZ = bandShZ_;
        }
      }
    }
    // The finger on the string damps it while it holds, and the left hand
    // when it lies on it.
    const float extra = s.damping ? float(std::exp(-s.dampRate * dt_)) : held && !s.bowOn ? float(std::exp(-s.holdDamp * dt_)) : 1.0f;
    // The stretch: the tension's rise turns every mode a little faster.
    // (PJ_TMOD_SPREAD, 1: the rise is the string's whole stretch over its whole length, not over the part that swings.
    // The finger and the nut are no clamps along the string: the nut's groove is graphited, the finger's pad gives
    // lengthwise and the string slides under it once the tension's ripple at twice the note (as large as its mean, a
    // few N in a loud low note) passes the contact's friction, so the rise spreads from the bridge to the peg, the
    // stopped-off part and the pegbox's PJ_TMOD_PEG (0.13 of the string's length: a cello's ~9 cm, a violin's ~4) with
    // it. PJ_TMOD_BRIDGE, 1: the bridge's top gives along the string (Bass's ux: its own spring, the other strings, the
    // tailpiece), as the bridge already felt the pull, now in the string's tension too. The bridge's notch holds the
    // string by its ~0.36 T of downforce: the afterlength does not take part. Measured with the player's ear held
    // (tools/bowsharp.py): the cello's D2 at v120 bowed +37 c over its key, of it +33 c the stretch (the C string swinging
    // ~10.7 mm at its middle under 0.85 m/s of bow), now +31 c; its C3 +10.9 -> +5.3, the viola's D3 +41 -> +34, the
    // violin's A3 +29 -> +23; v80 within a cent. 0: as before, the swinging part clamped at both ends.)
    static const double kSpread = std::clamp(knob("PJ_TMOD_SPREAD", 1), 0.0, 1.0), kPeg = knob("PJ_TMOD_PEG", 0.13),
                        kTmBridge = std::clamp(knob("PJ_TMOD_BRIDGE", 1), 0.0, 1.0);
    float eps = 0, epsP = 0;
    if (kTmod_) {
      float e = 0;
      for (int i = 0; i < kModes; ++i) e += s.stretch[i] * (s.q[0][i] * s.q[0][i] + s.q[1][i] * s.q[1][i]);
      const double elLen = s.def.length * (1 + kPeg);  // (bridge to peg)
      if (kSpread > 0) e *= float(s.len / (s.len + kSpread * std::max(0.0, elLen - s.len)));
      // (PJ_CELLO_HI_HOLD=1, OrchestraReview Low Strings #8: on high cello thumb-position stops above
      // half-string (A4..A5, s.len < 0.52 * L_open), attenuate excess 1/L_stop tension-mod rise so held
      // high notes stay within +-6 c across dynamics without drifting +12..29 c sharp; 0 restores prior.)
      static const bool kCelloHiHold = knob("PJ_CELLO_HI_HOLD", 1) > 0;
      if (kCelloHiHold && &spec_ == &kCelloSpec && s.len < 0.52 * s.def.length) {
        const double r = std::clamp(s.len / (0.52 * s.def.length), 0.25, 1.0);
        e *= float(std::pow(r, 1.25));
      }
      // (PJ_VIOLIN_TMOD_CAP=1, OrchestraReview Violin #1: softly compress extreme ff synthetic-core
      // tension-mod stretch on violin/viola above 0.008 (~+7 c) so open-G v20->v127 stays realistic
      // without losing ff bow amplitude; 0 restores linear cap at 0.06.)
      static const bool kVlnTmodCap = knob("PJ_VIOLIN_TMOD_CAP", 1) > 0;
      if (kVlnTmodCap && (&spec_ == &kViolinSpec || &spec_ == &kViolaSpec || &spec_ == &kFiddleSpec || &spec_ == &kKontraSpec) && e > 0.008f)
        e = 0.008f + 0.006f * std::tanh((e - 0.008f) / 0.012f);
      eps = 0.5f * std::min(e, 0.06f);  // (at most ~+50 c)
      epsP = eps;
      if (kTmBridge > 0) {  // (dT / T = E A / (T L) x the long part's stretch by the bridge's top, L the stretch's length)
        const double L = s.def.length + kSpread * (elLen - s.def.length);
        epsP = std::clamp(eps + float(kTmBridge * 0.5 * s.def.ea / (s.def.tension * L)) * (ux_ + kSinA * uy_), -0.03f, 0.03f);
      }
    }
    // The fingerboard (y only, on the side towards the body: y negative).
    alignas(64) float boardF[kModes];
    bool touching = false;
    if (s.boardOn) {
      for (int p = 0; p < kBoard; ++p) {
        if (s.clear[p] > 1) continue;
        float y = 0, vy = 0;
        for (int i = 0; i < kModes; ++i) {
          y += s.q[0][i] * s.board[p][i];
          vy += s.v[0][i] * s.board[p][i];
        }
        const float pen = -y - s.clear[p];
        if (pen > 0) {
          // (The board's spring and damper are the bass's. A light string, the viola's A at
          // 0.7 g/m, has so little mass at the contact that they would overshoot within one step
          // and blow up: there they are held to what a step can take. The bass's and the cello's
          // strings, 1.85 g/m and up, stay under the limit.)
          float g = 0;
          for (int i = 0; i < kModes; ++i) g += s.board[p][i] * s.board[p][i];
          const float hold = std::min(1.0f, 1.6f / (kBoardC * float(dt_) * g * s.invModalMass));
          const float f = std::max(0.0f, hold * (kBoardK * pen - kBoardC * vy)) * s.invModalMass;  // pushes towards +y
          if (!touching) {
            for (int i = 0; i < kModes; ++i) boardF[i] = 0;
            touching = true;
          }
          for (int i = 0; i < kModes; ++i) boardF[i] += f * s.board[p][i];
        }
      }
      if (touching) s.boardClock = 0;
    }
    // The bridge's motion drives the string (without PJ_BASS_SYMP: only a
    // string plucked lately: the others do not ring along).
    const bool touched = s.touchClock < s.touchDur;
    s.touchClock += dt_;
    float acc[2] = {ay_, az_};
    if (slipX_ && s.bowOn) acc[0] += slipK1_ * crossY_[si], acc[1] += slipK1_ * crossZ_[si];  // (PJ_DS_SLIPK)
    const float accOn = kSymp_ || s.fingerClock < 10.0 ? 1.0f : 0.0f;
    float slope[2] = {0, 0};
    // (Each mode on its own: vectorised (the arrays apart: restrict), every mode's arithmetic as
    // it was. The board's push and the finger's touch: chosen outside the loop.)
    static constexpr float kOnes[kModes] = {
        1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
        1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
    static_assert(kModes == 64, "kOnes");
    const float* __restrict tch = touched ? s.touch : kOnes;
    const float* __restrict bin = s.bridgeIn;
    for (int d = 0; d < 2; ++d) {
      float* __restrict q = s.q[d];
      float* __restrict v = s.v[d];
      const float* __restrict w = s.w[d];
      const float* __restrict wdt = s.wdt[d];
      const float* __restrict csd = s.cs[d];
      const float* __restrict snd = s.sn[d];
      const float* __restrict dec = s.decay[d];
      const float a = acc[d] * accOn, dr = drive[d];
      const float* __restrict shp = d == 1 && shapeZ ? shapeZ : shape;
      if (d == 0 && touching) stepModes<true>(q, v, w, wdt, csd, snd, dec, s.dw[d], tch, shp, bin, boardF, dt, dr, a, epsP, extra);
      else stepModes<false>(q, v, w, wdt, csd, snd, dec, s.dw[d], tch, shp, bin, boardF, dt, dr, a, epsP, extra);
      slope[d] = slopeAt(q, s.slope);
    }
    // The plane of each mode's swing turns a little (y into z and back).
    for (int i = 0; i < kModes; ++i) {
      const float t = s.turn[i];
      const float qy = s.q[0][i], qz = s.q[1][i], vy = s.v[0][i], vz = s.v[1][i];
      s.q[0][i] = qy - t * qz;
      s.q[1][i] = qz + t * qy;
      s.v[0][i] = vy - t * vz;
      s.v[1][i] = vz + t * vy;
    }
    // The string pulls on the bridge: -T dy/dx at the bridge (with the
    // bridge's own displacement's share u / L).
    const float T = float(s.def.tension) * (1 + 2 * eps);
    stretchPull += float(s.def.tension) * 2 * eps;
    const float fy = -T * (slope[0] + uy_ / float(s.len));
    const float fz = -T * (slope[1] + uz_ / float(s.len));
    Fy += fy;
    Fz += fz;
    moment += fy * s.notch;
    pullY[si] = slope[0];  // (dsFeet: the pull worked out again there, this step's own arithmetic untouched)
    pullZ[si] = slope[1];
    pullT[si] = T;
    // Behind the bridge.
    if (kAfter_) {
      float sb = 0, st = 0;
      const float atS = at_ + s.notch * rockA_;  // (PJ_TAIL_ROCK: this string's end on the tailpiece; rockA_ 0 without it)
      for (int i = 0; i < kAfter; ++i) {
        const float vv = s.av[i] + dt * (s.aInB[i] * ay_ + s.aInT[i] * atS);
        const float x = s.aq[i] * s.aw[i];
        s.aq[i] = s.adecay[i] * (x * s.acs[i] + vv * s.asn[i]) / s.aw[i];
        s.av[i] = s.adecay[i] * (vv * s.acs[i] - x * s.asn[i]);
        sb += s.aq[i] * s.aSlopeB[i];
        st += s.aq[i] * s.aSlopeT[i];
      }
      const float lean = (uy_ - ut_ - s.notch * rockTh_) / float(kAfterLen_);
      const float fb = -float(s.def.tension) * (sb + lean);
      Fy += fb;
      moment += fb * s.notch;
      pullB[si] = fb;
      Ftail += float(s.def.tension) * (st + lean);
      if (tailRockI_ > 0) rockT += s.notch * float(s.def.tension) * (st + lean);
    }
  }
  // The elastic bow's hair along the stroke: driven by every string's friction (-f) at the contact,
  // then each mode's own rotation and decay.
  if constexpr (kElastic) {
    for (int n = 0; n < kHairModes; ++n) {
      const float vv = hv_[n] - dt * hairF * hsh_[n] * hInvM_, x = hq_[n] * hw_[n];
      hq_[n] = hdec_[n] * (x * hcs_[n] + vv * hsn_[n]) / hw_[n];
      hv_[n] = hdec_[n] * (vv * hcs_[n] - x * hsn_[n]);
    }
  }
  // (PJ_DS_HAIR: the hair between the contacts, pushed back by each string's friction at its place, -f)
  if constexpr (kDsHair) {
    if (dcMode_) dcStep(dhF, dt);  // (the whole hair and bow in tension)
    else for (int n = 0; n < kDsHairModes; ++n) {
      float F = 0;
      for (int si = 0; si < kStrings; ++si) F += dhF[si] * dhsh_[si][n];
      const float vv = dhv_[n] - dt * F * dhInvM_[n], x = dhq_[n] * dhw_[n];
      dhq_[n] = dhdec_[n] * (x * dhcs_[n] + vv * dhsn_[n]) / dhw_[n];
      dhv_[n] = dhdec_[n] * (vv * dhcs_[n] - x * dhsn_[n]);
    }
  }
  // The tailpiece on its cord.
  if (kAfter_ && kTail_) {
    at_ = (Ftail - kTailK * ut_ - kTailC * vt_) / kTailM;
    vt_ += at_ * dt;
    ut_ += vt_ * dt;
    if (tailRockI_ > 0) {  // (PJ_TAIL_ROCK: the tailpiece turning about its long axis, the strings' ends on it)
      rockA_ = (rockT - tailRockK_ * rockTh_ - tailRockC_ * rockW_) / tailRockI_;
      rockW_ += rockA_ * dt;
      rockTh_ += rockW_ * dt;
    }
  } else {
    at_ = 0;
  }
  // Along the strings: the bridge's top tips towards the neck or the tail
  // (ux, towards the tail positive), and the tailpiece moves on its cord
  // (xt). Every string is a spring along its length (E A / L): the long
  // parts pull the top towards the neck, the short parts behind the bridge
  // (stiff: 1/6 of the length) tie it to the tailpiece. The strings bend over
  // the bridge, so a higher tension presses it down, and the bridge rising
  // stretches them: the tailpiece, a mass between those springs and its
  // cord, takes energy from the bridge near its own resonance (the bass's
  // dead and live notes), and a hard pluck's stretch presses the bridge at
  // twice the note's frequency.
  if (kTail_) {
    const float dTa = sumEALa_ * (xt_ - ux_ + kSinB * uy_);   // the short parts' tension, all strings
    const float dTm = sumEAL_ * (ux_ + kSinA * uy_) + stretchPull;  // the long parts'
    const float ax = (dTa - dTm - kBridgeKx * ux_ - kBridgeCx * vx_) / kBridgeM;
    vx_ += ax * dt;
    ux_ += vx_ * dt;
    const float axt = (-dTa - kCordK * xt_ - kCordC * vxt_) / kTailM;
    vxt_ += axt * dt;
    xt_ += vxt_ * dt;
    Fy -= dTa * kSinB + dTm * kSinA;
  }
  // The bridge. Its feet's motion: y their mean, z their difference through
  // the bridge's height (it rocks).
  const float by = 0.5f * (footBW() + footTW());
  const float bz = lever * (footBW() - footTW());
  const float vby = 0.5f * (footBV() + footTV());
  const float vbz = lever * (footBV() - footTV());
  float feetY, feetZ;  // what goes down the legs
  // (tests, PJ_BRIDGE_PROBE=t s: a 1e-6 N s push sideways (z) on the bridge's top at t, and the top's
  // velocity, z and y, written each step for 0.5 s to PJ_BRIDGE_PROBE_OUT, float32 pairs: its admittance
  // at the strings' termination, as a string sees it, the body and the other strings included)
  if (click_ != 0) {  // (tests, Bass::click: the impulse as one step's force; the strings' signal sees it, srcSum_)
    Fz += float(click_ / dt_);
    click_ = 0;
  }
  static const double kBProbe = knob("PJ_BRIDGE_PROBE", -1);
  if (kBProbe >= 0) {
    static double t = 0;
    static FILE* out = nullptr;
    if (t < kBProbe && t + dt_ >= kBProbe) {
      Fz += float(1e-6 / dt_);
      const char* fn = std::getenv("PJ_BRIDGE_PROBE_OUT");
      out = std::fopen(fn ? fn : "bridgeprobe.f32", "wb");
    }
    if (out) {
      const float r[2] = {vz_, vy_};
      std::fwrite(r, sizeof r, 1, out);
      if (t > kBProbe + 0.5) std::fclose(out), out = nullptr;
    }
    t += dt_;
  }
  if (kBridge_) {
    const float sy = -kKy * (uy_ - by) - kCy * (vy_ - vby);
    const float sz = -kKz * (uz_ - bz) - kCz * (vz_ - vbz);
    ay_ = (Fy + sy) / kBridgeM;
    az_ = (Fz + sz) / kBridgeM;
    vy_ += ay_ * dt;
    uy_ += vy_ * dt;
    vz_ += az_ * dt;
    uz_ += vz_ * dt;
    feetY = -sy;
    feetZ = -sz;
  } else {  // rigid, without mass: the top is where the feet put it
    ay_ = float((vby - prevVy_) * fs_);
    az_ = float((vbz - prevVz_) * fs_);
    prevVy_ = vby;
    prevVz_ = vbz;
    uy_ = by;
    uz_ = bz;
    feetY = Fy;
    feetZ = Fz;
  }
  // y presses both feet (each string more on its side); z rocks the bridge.
  const float tilt = moment / float(kFeet_);
  feetYSum_ += feetY;
  srcSum_ += Fz;  // (tests: the strings' sideways pull on the bridge, before the bridge and the body)
  footBSum_ += 0.5f * feetY + lever * feetZ - tilt;
  footTSum_ += 0.5f * feetY - lever * feetZ + tilt;
  slipX_ = false;
  if ((dsImd_ > 0 || slipK1_ != 0) && dsBowed_ >= 2) dsFeet(pullY, pullZ, pullT, pullB, dt, lever);  // (two strings bowed: their meeting in the feet)
}

// Two strings bowed together meet in the bridge's feet (PJ_DS_IMD; research/double_stops.md): the one
// violin's combination tones. A dyad played on one violin radiates tones at h f1 + k f2 that two
// violins, or the two notes recorded apart and summed, do not (Caselli et al. 2020, Savart Journal:
// ~40 dB under the strongest partial, 20 dB and more over the noise around them, at every interval
// tried; Lohri et al. 2011: a shaker's two tones on the body alone make them too). Where exactly is
// not known (the bridge, the top, the post: not the bow, by their electromagnetically driven
// strings); here it is the feet's contact with the top, pressed by the strings' down-bearing (~40 N a
// foot on the violin): a contact stiffening under load (a Hertzian one's give grows as F^(2/3)) adds
// to each foot's force a part in its square, (kappa / F0) dF^2. A string's own square was in its
// measured single-note sound all along (as its own push on the hair, Bass::shareBow): only the
// strings' products are added, 2 (kappa / F0) sum dF_i dF_j, so a string bowed alone is as before, bit for
// bit. Each string's share of each foot's force: its pull through a copy of the bridge's top
// on its legs (the feet held), as the bridge passes it; tilt by its notch. kappa (PJ_DS_IMD) 1: fitted to
// Caselli's spectra (the violin's thirds, sixths and fifths at mf: the strongest products 33 .. 49 dB
// under the strongest partial, 16 .. 30 dB over the noise around them); a Hertzian contact carrying the
// whole of the foot's give would give 1/6: so it stands for the body's nonlinearity as a whole, lumped
// in its feet. A quadratic: at pp the products fall twice as fast as the notes. Bowed strings only (a
// pizzicato double stop as before).
//   Only the strings bowed now take part (the open strings ringing along are left as they were).
//   Only their vibrations: each string's slow load on each foot (the bow's push and pull, its mean
// sideways force; under ~2 Hz, PJ_DS_IMD_SLOW, 0.08 s, 0: kept) is taken away before the products. Kept,
// it entered them as a steady factor on the other string's partials, a gain and not a combination tone:
// the violin's D4 under F#4 1.1 dB louder at kappa 4, its partials' frequencies unmoved (2026-12-05).
// (The contact's stiffness under the static load is in F0 already; the bow's ~1 N of 40 changes it by
// little.)
// (The pull is worked out here again from the slopes and tension stepStrings kept: written there,
// its own sums were compiled otherwise and a single note was no longer bit for bit as before.)
// (PJ_DS_SLIPK's push is on the strings alone, the bridge does not feel it back, so past K 1 it gives energy to two partials
// at one pitch swinging against each other: the bridge's loss for them goes as 1 - K. Sideways the bow has hold of the
// string; up and down nothing has, and in a pure fifth, held, the viola's D and A, their 15th and 10th partials both at
// 4.4 kHz where the bridge moves easily, blew up within a second (2026-12-28; E4 with B4 too). So up and down only under
// PJ_DS_SLIPK_Y_HZ, one pole (stable up to 2 kHz at least; 0: all of it, as before): the low partials keep the push. The
// tuning is as it was: the cello's D2 with Bb2, v108 .. 126, 8.5 c rms off its ratio, before 10.0; Eb2 with Bb2 3.1, before 5.5.)
__attribute__((noinline)) void Bass::dsFeet(const float* slopeY, const float* slopeZ, const float* tension, const float* pullB, float dt, float lever) {
  float pullY[kStrings], pullZ[kStrings];
  for (int si = 0; si < kStrings; ++si) {
    pullY[si] = -tension[si] * (slopeY[si] + uy_ / float(str_[si].len)) + pullB[si];
    pullZ[si] = -tension[si] * (slopeZ[si] + uz_ / float(str_[si].len));
  }
  float B = 0, T = 0, B2 = 0, T2 = 0;
  const float slowK = dsSlowA_ * dt;
  for (int si = 0; si < kStrings; ++si) {
    if (!str_[si].bowOn) {
      shY_[si] = shVY_[si] = shZ_[si] = shVZ_[si] = shAY_[si] = shAZ_[si] = 0;
      dsSlowOn_[si] = false;
      continue;
    }
    float fy = pullY[si], fz = pullZ[si];
    if (kBridge_) {
      const float ay = (pullY[si] - kKy * shY_[si] - kCy * shVY_[si]) / kBridgeM;
      const float az = (pullZ[si] - kKz * shZ_[si] - kCz * shVZ_[si]) / kBridgeM;
      shAY_[si] = ay, shAZ_[si] = az;
      shVY_[si] += ay * dt;
      shY_[si] += shVY_[si] * dt;
      shVZ_[si] += az * dt;
      shZ_[si] += shVZ_[si] * dt;
      fy = kKy * shY_[si] + kCy * shVY_[si];
      fz = kKz * shZ_[si] + kCz * shVZ_[si];
    }
    const float tilt = pullY[si] * str_[si].notch / float(kFeet_);
    float b = 0.5f * fy + lever * fz - tilt, t = 0.5f * fy - lever * fz + tilt;
    if (dsSlowA_ > 0) {
      if (!dsSlowOn_[si]) dsSlowB_[si] = b, dsSlowT_[si] = t, dsSlowOn_[si] = true;
      dsSlowB_[si] += slowK * (b - dsSlowB_[si]);
      dsSlowT_[si] += slowK * (t - dsSlowT_[si]);
      b -= dsSlowB_[si];
      t -= dsSlowT_[si];
    }
    B += b, T += t, B2 += b * b, T2 += t * t;
  }
  if (slipK1_ != 0 && kBridge_) {  // (PJ_DS_SLIPK: each bowed string's termination pushed by the others' share, x (K - 1) more)
    // (by the others' mean, not their sum: three or four strings bowed at once (a chord, its strings still under the
    // hair as it breaks) summed the push of two or three, and the loop through the bridge, near its limit at K 2.3 with
    // two (research/double_stops.md), ran away at K 2 (the violin's fuzz, seed 2, at 1.9 s). Two strings: as before, bit
    // for bit)
    float sy = 0, sz = 0;
    int nb = 0;
    for (int si = 0; si < kStrings; ++si) sy += shAY_[si], sz += shAZ_[si], nb += str_[si].bowOn;
    const float per = 1.0f / float(std::max(1, nb - 1));
    const float ky = kSlipYHz > 0 ? float(1 - std::exp(-2 * M_PI * kSlipYHz * dt_)) : 1.0f;
    for (int si = 0; si < kStrings; ++si) crossY_[si] += ky * ((sy - shAY_[si]) * per - crossY_[si]), crossZ_[si] = (sz - shAZ_[si]) * per;
    slipX_ = true;
  }
  if (dsImd_ <= 0) return;
  const float g = dsImd_ / dsF0_;
  const float dB = g * (B * B - B2), dT = g * (T * T - T2);
  footBSum_ += dB;
  footTSum_ += dT;
  feetYSum_ += dB + dT;
}

// The upper resonances drawn by the voice (Bass::seed; Stream::kBodyBankVoice): each player's own, a quartet's two
// violins no longer alike; the band, Q and feel as set (the design's, a seat's: vary).
void Bass::bankInit(uint32_t voice) {
  bank_.init(fsOut_, bankLo_, bankHi_, bankStep_, bankQ_, voice, bankCorner_, Stream::kBodyBankVoice);
  bank_.setFeel(float(bankKappa_));
  if (bankKappa_ > 0) bankSnap();
}

// The felt bank's strongest resonances moved onto the music's pitches (PJ_BANK_SNAP; the owner, 2026-12-07). Felt at
// 0.7, a drawn resonance a little off a note's partial pulled it (the plucked bass's G3 -44 c, the bowed A1 -18 c, the
// cello's D2 to its octave): a resonance's pull on a mode at its own frequency is even both ways, the worst a
// bandwidth (Q 35: ~50 c) aside. So the N strongest (by their weight at the feet, PJ_BANK_SNAP_N) are placed on the
// piece's own pitches, from a virtual pitch near 30 Hz: the key's tonic (the piece's, SongClock; A without one) at the
// octave nearest 30 Hz, 12-tet from A 440.
//   1: exactly between the keys, 12-tet of the virtual pitch a quarter tone off (the owner, 2026-12-07: a body's
//      resonances between the notes boost both neighbours evenly and make no wolf; only A0 goes towards the harmony,
//      a0Tune). (Was the keys themselves, the key's third a third of the way to pure.)
//   2: the virtual pitch's harmonics (M x v; in a minor key v / 5 placed again near 30 Hz: the tonic its fifth
//      harmonic): the intervals pure.
// 0: as drawn.
namespace {
// The pitches the felt banks' snapped resonances hold, every instrument's in the process (a render's violins, violas,
// cellos and basses): the owner, 2026-12-07, "tune them ... in a way that they don't stack up on the same frequency
// accidentally". Each in cents from A 440, with whose it is.
struct SnapTaken {
  std::mutex m;
  std::vector<std::pair<double, const void*>> at;
  static SnapTaken& get() {
    static SnapTaken t;
    return t;
  }
  void release(const void* who) {
    std::lock_guard<std::mutex> g(m);
    at.erase(std::remove_if(at.begin(), at.end(), [&](const auto& e) { return e.second == who; }), at.end());
  }
};
}  // namespace

// The A0 places taken (a0Tune, mode 2): by each design, the offsets over its second open string its instruments hold.
struct A0Taken {
  std::mutex m;
  std::vector<std::tuple<const void*, double, const void*>> at;  // (the design, the offset, whose)
  static A0Taken& get() {
    static A0Taken t;
    return t;
  }
  void release(const void* who) {
    std::lock_guard<std::mutex> g(m);
    at.erase(std::remove_if(at.begin(), at.end(), [&](const auto& e) { return std::get<2>(e) == who; }), at.end());
  }
};

Bass::~Bass() {
  if (slipLog_) std::fclose(slipLog_);
  SnapTaken::get().release(this);
  A0Taken::get().release(this);
}

void Bass::bankSnap() {
  static const int kMode = int(knob("PJ_BANK_SNAP", 1));  // (between the keys: "I like resonances in between", 2026-12-07)
  static const int kN = int(knob("PJ_BANK_SNAP_N", 5));
  // (two snapped resonances nearer than this, cents, stack up: the next free pitch is taken instead, within three
  // semitones of where it was drawn; and one instrument's own never share a key, nor stand a fifth apart, octaves
  // included (the owner, 2026-12-07). None free so near: the nearest semitone, as it is.)
  static const double kApart = knob("PJ_BANK_SNAP_APART", 10);
  SnapTaken& taken = SnapTaken::get();
  taken.release(this);  // (a bank drawn again: the solo's in its constructor, a seat's by its voice)
  if (kMode <= 0 || kN <= 0) return;
  const SongClock& sc = SongClock::get();
  const int tonic = sc.tonic >= 0 ? sc.tonic : 9;
  const bool minor = sc.tonic >= 0 && sc.minor;
  auto nearOctave = [](double f) {  // (the octave of f nearest 30 Hz, by its logarithm)
    while (f > 30 * M_SQRT2) f *= 0.5;
    while (f < 30 / M_SQRT2) f *= 2;
    return f;
  };
  const double tonicHz = nearOctave(440 * std::exp2((tonic - 9) / 12.0));
  const double v = kMode == 2 && minor ? nearOctave(tonicHz / 5) : tonicHz;
  auto between = [&](int st) { return v * std::exp2((st + 0.5) / 12); };  // (between key st and st + 1)
  auto centsOf = [](double f) { return 1200 * std::log2(f / 440); };
  const int n = bank_.drawn();
  std::vector<int> order(n);
  for (int k = 0; k < n; ++k) order[k] = k;
  std::sort(order.begin(), order.end(), [&](int a, int b) { return bank_.weight(a) > bank_.weight(b); });
  std::lock_guard<std::mutex> g(taken.m);
  for (int i = 0; i < std::min(kN, n); ++i) {
    const int k = order[i];
    const double f = bank_.freq(k), fc = centsOf(f);
    // The candidates within three semitones of f, nearest first.
    std::vector<double> cand;
    if (kMode == 2) {
      for (int m = std::max(1, int(std::floor(f / v / 1.19))); m <= int(std::ceil(f / v * 1.19)); ++m) cand.push_back(v * m);
    } else {
      const int st = int(std::floor(12 * std::log2(f / v)));
      for (int d = -3; d <= 3; ++d) cand.push_back(between(st + d));
    }
    std::sort(cand.begin(), cand.end(), [&](double a, double b) { return std::fabs(centsOf(a) - fc) < std::fabs(centsOf(b) - fc); });
    auto keyOf = [&](double c) { return ((int(std::floor(c / 100)) % 12) + 12) % 12; };  // (its key, or the one below it)
    static const bool kOpenGuard = knob("PJ_BODY_OPEN_GUARD", 1) > 0;
    static const bool kCbEaEven = knob("PJ_CB_EA_EVEN", 1) > 0;
    const bool isViolin = &spec_ == &kViolinSpec || &spec_ == &kFiddleSpec;
    const bool isViola = &spec_ == &kViolaSpec;
    const bool isCb = &spec_ == &kDoubleBassSpec;
    double pick = cand.front();
    for (double to : cand) {
      const double c = centsOf(to);
      if (std::fabs(c - fc) > 300.5) break;
      // Guard violin open E5 (659.25 Hz) and viola Eb3/Eb4 (155.6/311.1 Hz) from strong bank modes
      // (PJ_BODY_OPEN_GUARD=1, OrchestraReview Violin #7), and contrabass E/A pitch classes from
      // uneven energy drain (PJ_CB_EA_EVEN=1, Cello/Bass #3); 0 restores prior.
      if (kOpenGuard && isViolin && std::fabs(c - 700.0) < 35.0) continue;
      if (kOpenGuard && isViola && (std::fabs(c + 1800.0) < 35.0 || std::fabs(c + 600.0) < 35.0)) continue;
      if (kCbEaEven && isCb) {
        const int pc = keyOf(c + 50.0);
        if (pc == 7 || pc == 0) continue;  // (cents from A440: 0 = A, 7 = E)
      }
      bool free = true;
      for (const auto& e : taken.at) {
        if (std::fabs(e.first - c) < kApart) free = false;
        if (e.second == this) {  // (its own: not the same key, not a fifth apart)
          const int d = (keyOf(e.first) - keyOf(c) + 12) % 12;
          if (d == 0 || d == 5 || d == 7) free = false;
        }
      }
      if (free) {
        pick = to;
        break;
      }
    }
    {
      const double to = pick, c = centsOf(to);
      taken.at.push_back({c, this});
      static const bool kLog = knob("PJ_BANK_SNAP_LOG", 0) > 0;
      if (kLog) std::fprintf(stderr, "banksnap %p (open %d) seat %u: %.1f -> %.1f Hz (%+.0f c)\n", static_cast<const void*>(this), spec_.open[0], seat_, f, to, centsOf(to) - fc);
      bank_.retune(k, to);
    }
  }
}

// The viola as the others are (PJ_VIOLA_IDEAL; the owner, 2026-12-07: "we could afford to make the viola ideally the
// same like violin, cello and double bass"). A viola is a fifth under the violin but its body only 15-20 % longer, so
// that it can be held: its A0 and B1 stand high over its strings (ours 224.6, 356.5, 427.2 Hz). Unheld, it may have
// the violin's at 2/3 (the catalogue's middles, 2026-12-07: A0 280, B1- 455, B1+ 545 Hz -> 187, 303, 363 Hz; the
// violin octet's alto, Hutchins): the plates softened until B1- is at 303 Hz (B1+ follows: both x0.85 with the
// plates' stiffness x0.72), then the air until A0 is at 187 Hz; three rounds each, the air and the plates coupled. A
// seat's own varies about it.
void Bass::violaIdeal() {
  static const bool kOn = knob("PJ_VIOLA_IDEAL", 1) > 0;  // (heard: "I like viola ideal", 2026-12-07)
  if (!kOn || &spec_ != &kViolaSpec) return;
  // (PJ_VIOLA_REAL: auto (default) uses the built 410 mm viola body (A0 ~225 Hz, B1 ~356/427 Hz)
  // in Baroque/Classical orchestral & chamber repertoire while keeping the owner's ideal viola in
  // solo and Romantic playing; 1/on: always real; 0/off: always ideal. OrchestraReview Violin/Viola #6.)
  static const int kReal = [] {
    const char* s = std::getenv("PJ_VIOLA_REAL");
    if (!s || !*s || std::strcmp(s, "auto") == 0) return -1;
    if (std::strcmp(s, "off") == 0 || std::strcmp(s, "0") == 0) return 0;
    return 1;
  }();
  if (kReal == 1 || (kReal < 0 && (pieceEra() == 1 || pieceEra() == 2))) {
    // Classical/real 410 mm viola clarity (PJ_VIOLA_REAL_CLARITY=1, OrchestraReview Violin #6):
    // lift upper body-bank projection gently (+12%) so the real viola speaks clearly beside violins.
    if (knob("PJ_VIOLA_REAL_CLARITY", 1) > 0 && bankG_ > 0) bankG_ *= 1.12f;
    return;
  }
  double plate = 1, air = 1;
  // (PJ_BODY_OPEN_GUARD=1, OrchestraReview Violin #7: place ideal-viola B1- at 294 Hz instead of
  // 303 Hz so B1- stays ~100 c clear of Eb3's 2nd harmonic at 311.1 Hz, preventing Eb3 from jumping
  // up an octave to Eb4; 0 restores 303 Hz.)
  static const bool kViolaEbGuard = knob("PJ_BODY_OPEN_GUARD", 1) > 0;
  const double targetB1 = kViolaEbGuard ? 294.0 : 303.0;
  for (int it = 0; it < 3; ++it) {
    body_.setVariation(plate, air);
    const double b1 = body_.b1Hz(air);
    if (b1 <= 0) return;
    plate *= std::pow(targetB1 / b1, 2);
  }
  for (int it = 0; it < 3; ++it) {
    body_.setVariation(plate, air);
    const double a0 = body_.airHz(air);
    if (a0 <= 0) return;
    air *= std::pow(187 / a0, 2);
  }
  body_.setVariation(plate, air);
  idealPlate_ = plate, idealAir_ = air;
  static const bool kLog = knob("PJ_BANK_SNAP_LOG", 0) > 0;
  if (kLog) std::fprintf(stderr, "violaideal: plates x%.3f air x%.3f: A0 %.1f B1- %.1f Hz\n", plate, air, body_.airHz(air), body_.b1Hz(air));
}

// A0 towards the piece's harmony (PJ_BODY_A0_TUNE; the owner, 2026-12-07: "only tune A0 towards the harmony of the
// piece", the other resonances between the keys, bankSnap). The air's stiffness set (A0 as its square root, the air
// coupled to the plates: three rounds) so that A0 lands on the nearest note of the key's tonic triad (PJ_BODY_A0_OFFSET
// c short of it, from the side it was on: 0, A0 too damped by the air to make a wolf; the wolves are B1-'s and B1+'s),
// else, none within 1.5 semitones, of the key's scale; but never within 30 c of an octave below B1- (the note at A0
// would have its second partial on B1-: rough, wolf-like): the next nearest then. A piece's key from SongClock; none:
// as built.
// 2 (the default; the owner, 2026-12-07: "A0 to be slightly higher than second lowest open string on the instrument,
// perhaps 1.5 or 2.5 semitones higher, perhaps even 3.5 semitones ... make it one of these if there are more
// instruments"): A0 that far over the second open string (the violin's D4, the viola's G3, the cello's G2, the bass's
// A1), each instrument of a design its own of the three while it can (A0Taken: 2.5, then 1.5, 3.5), none an octave
// under B1-. 1: the harmony's, as below. 0: as built.
void Bass::a0Tune() {
  static const int kMode = int(knob("PJ_BODY_A0_TUNE", 2));
  if (const char* h = std::getenv("PJ_BODY_MODES_DUMP")) {
    body_.setHoles(std::atof(h) > 0 ? std::atof(h) : 1);
    body_.dumpModes(body_.airVariation());
  }
  static const double kOff = knob("PJ_BODY_A0_OFFSET", 0);
  const SongClock& sc = SongClock::get();
  A0Taken::get().release(this);  // (tuned again: the solo's in its constructor, a seat's after its variation)
  if (kMode == 2) {  // (above the second open string: a0Tune's comment)
    const double air0 = body_.airVariation(), b1 = body_.b1Hz(air0);
    const double guard = b1 > 0 ? 1200 * std::log2(b1 / 440) - 1200 : 1e9;
    const double base = 100 * (spec_.open[1] - 69);  // (cents from A 440)
    A0Taken& t = A0Taken::get();
    std::lock_guard<std::mutex> g(t.m);
    double pick = 0;
    int fewest = 1 << 30;
    for (double off : {2.5, 1.5, 3.5}) {  // (the middle first; then whichever the fewest of its kind hold)
      if (std::fabs(base + 100 * off - guard) < 30) continue;
      int n = 0;
      for (const auto& e : t.at) n += std::get<0>(e) == &spec_ && std::get<1>(e) == off;
      if (n < fewest) fewest = n, pick = off;
    }
    if (pick == 0) return;
    t.at.emplace_back(&spec_, pick, this);
    const double want = base + 100 * pick;
    // (by the f-holes' size: a stiffer air, x2.4 on the violin, brought A0 279.5 -> 310 Hz of 339 and no further)
    double hole = body_.holeVariation();
    for (int it = 0; it < 4; ++it) {
      const double f = body_.airHz(air0);
      if (f <= 0) return;
      // (within PJ_BODY_HOLES_MAX x (2) or its inverse: f-holes of a size a maker might cut. A0 stops where the walls give
      // (the violin's ~314 Hz however large, the cello's ~104, the ideal viola's ~190): there it lands as near as it can)
      static const double kHoleMax = std::max(1.0, knob("PJ_BODY_HOLES_MAX", 2));
      hole = std::clamp(hole * std::pow(440 * std::exp2(want / 1200) / f, 2), 1 / kHoleMax, kHoleMax);
      body_.setHoles(hole);
    }
    const double air = air0;
    static const bool kLog = knob("PJ_BANK_SNAP_LOG", 0) > 0;
    if (kLog)
      std::fprintf(stderr, "a0open %p (open %d) seat %u: +%.1f st over %d: %.1f Hz (aim %.1f; holes x%.3f; B1- %.1f)\n",
                   static_cast<const void*>(this), spec_.open[0], seat_, pick, spec_.open[1], body_.airHz(air),
                   440 * std::exp2(want / 1200), body_.holeVariation(), b1);
    return;
  }
  if (kMode != 1 || sc.tonic < 0) return;
  const double air0 = body_.airVariation(), f0 = body_.airHz(air0);
  if (f0 <= 0) return;
  const double c0 = 1200 * std::log2(f0 / 440);  // (cents from A 440)
  static const int kMaj[7] = {0, 2, 4, 5, 7, 9, 11}, kMin[7] = {0, 2, 3, 5, 7, 8, 10};
  const int* scale = sc.minor ? kMin : kMaj;
  const double b1 = body_.b1Hz(air0), guard = b1 > 0 ? 1200 * std::log2(b1 / 440) - 1200 : 1e9;  // (an octave under B1-)
  auto nearest = [&](std::initializer_list<int> degs) {  // (the nearest pitch, cents, of these degrees of the key)
    double best = 1e9;
    for (int d : degs)
      for (int oct = -6; oct <= 6; ++oct) {
        const double c = 100 * (sc.tonic + scale[d] - 9) + 1200 * oct;
        if (std::fabs(c - guard) < 30) continue;
        if (std::fabs(c - c0) < std::fabs(best - c0)) best = c;
      }
    return best;
  };
  double note = nearest({0, 2, 4});
  if (std::fabs(note - c0) > 150) note = nearest({0, 1, 2, 3, 4, 5, 6});
  const double side = c0 < note ? -1 : 1, want = note + side * std::min(kOff, std::fabs(note - c0));
  double air = air0;
  for (int it = 0; it < 3; ++it) {
    const double f = body_.airHz(air);
    if (f <= 0) return;
    air *= std::pow(440 * std::exp2(want / 1200) / f, 2);
  }
  body_.setVariation(body_.plateVariation(), air);
  static const bool kLog = knob("PJ_BANK_SNAP_LOG", 0) > 0;
  if (kLog)
    std::fprintf(stderr, "a0tune %p (open %d) seat %u: %.1f -> %.1f Hz (aim %.1f; air x%.3f; B1- %.1f)\n",
                 static_cast<const void*>(this), spec_.open[0], seat_, f0, body_.airHz(air), 440 * std::exp2(want / 1200),
                 air / air0, b1);
}

// The top's twisting modes (PJ_BODY_TWIST; Bass::twist_): the twist and CBR at the catalogue's frequencies for the
// design (the owner's, 2026-12-06: Gough, Bissinger; violin twist 350-400, CBR 380-440 Hz; viola 280-330, 310-365;
// cello 120-145, 130-155; double bass 75-90, 80-100), Q 40 (35 .. 50), each player's drawn within them. Their peak
// admittance to the feet's difference (vB - vT) / (FB - FT), m/(N s), x PJ_BODY_TWIST: CBR as the grid's strongest peaks
// below 700 Hz at the bridge top (the bridge probe: violin and viola ~0.15, cello ~0.14, bass ~0.03; the feet's values
// below), the twist half of it. Driven by the
// difference alone: ps 0, pd^2 = Y / 2 with kappa 1 (BodyBank: the difference's admittance 2 kappa pd^2 at the peak).
void Bass::twistInit(uint32_t voice) {
  twist_.clear();
  twist_.setFeel(1);
  const bool violin = &spec_ == &kViolinSpec || &spec_ == &kFiddleSpec || &spec_ == &kKontraSpec, viola = &spec_ == &kViolaSpec, cello = &spec_ == &kCelloSpec;
  const double tw[2] = {violin ? 350.0 : viola ? 280.0 : cello ? 120.0 : 75.0, violin ? 400.0 : viola ? 330.0 : cello ? 145.0 : 90.0};
  const double cbr[2] = {violin ? 380.0 : viola ? 310.0 : cello ? 130.0 : 80.0, violin ? 440.0 : viola ? 365.0 : cello ? 155.0 : 100.0};
  const double y = (violin || viola ? 0.12 : cello ? 0.04 : 0.015) * twistScale_;  // (at the feet; the bridge top sees ~1.3 x (violin), 3.5 x (cello), 2 x (bass) of it)
  Rng r(streamSeed(Stream::kBodyTwist, voice));
  const double ft = tw[0] + (tw[1] - tw[0]) * r.unit(), fc = cbr[0] + (cbr[1] - cbr[0]) * r.unit();
  const double qt = 35 + 15 * r.unit(), qc = 35 + 15 * r.unit();
  twist_.addResonance(fsOut_, ft, qt, 0, std::sqrt(0.5 * y / 2));
  twist_.addResonance(fsOut_, fc, qc, 0, std::sqrt(0.5 * y));
  // The body's bending (PJ_BODY_BEND, the scale; 0 until heard): B-1, the whole body and neck bending as one beam; B0,
  // the neck and fingerboard flapping against the body's middle (often tuned to A0); the in-phase plate bending, top
  // and back moving together, the box neither filling nor emptying (the catalogue: violin B-1 170-200, B0 270-300,
  // plates 600-900 Hz; viola 130-160, 215-245, 500-750; cello 60-75, 95-110, 220-330; double bass 38-48, 55-70 (N, the
  // 4/4's Askenfelt), 85-405 (its braces')). Driven by the feet together (the bridge pressed down: ps, pd 0), moving
  // them so (the strings' bridge up and down: vby = kappa ps^2 (FB + FT) at the peak), radiating next to nothing. Their
  // peaks a fraction of each grid's strongest up and down below 700 Hz (the probe: violin 0.053, cello 0.086, bass
  // 0.016; the viola the violin's): B0 0.5 x, B-1 0.3 x, the plates 0.3 x; Q 25-35 (the neck held by the hand), the
  // plates 35-50. Drawn after the twist's (its draws as before).
  static const double kBend = knob("PJ_BODY_BEND", 0);
  if (kBend > 0) {
    const double yv = (violin || viola ? 0.053 : cello ? 0.086 : 0.016) * kBend;
    const double r1[2] = {violin ? 170.0 : viola ? 130.0 : cello ? 60.0 : 38.0, violin ? 200.0 : viola ? 160.0 : cello ? 75.0 : 48.0};
    const double r0[2] = {violin ? 270.0 : viola ? 215.0 : cello ? 95.0 : 55.0, violin ? 300.0 : viola ? 245.0 : cello ? 110.0 : 70.0};
    const double rp[2] = {violin ? 600.0 : viola ? 500.0 : cello ? 220.0 : 85.0, violin ? 900.0 : viola ? 750.0 : cello ? 330.0 : 405.0};
    const double f1 = r1[0] + (r1[1] - r1[0]) * r.unit(), f0 = r0[0] + (r0[1] - r0[0]) * r.unit(), fp = rp[0] + (rp[1] - rp[0]) * r.unit();
    const double q1 = 25 + 10 * r.unit(), q0 = 25 + 10 * r.unit(), qp = 35 + 15 * r.unit();
    twist_.addResonance(fsOut_, f1, q1, std::sqrt(0.3 * yv), 0);
    twist_.addResonance(fsOut_, f0, q0, std::sqrt(0.5 * yv), 0);
    twist_.addResonance(fsOut_, fp, qp, std::sqrt(0.3 * yv), 0);
  }
}

}  // namespace pajupilli
