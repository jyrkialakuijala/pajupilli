#include "bass.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <type_traits>

#include "bowlevels_data.h"
#include "cellobowlevels_data.h"
#include "violabowlevels_data.h"
#include "violinbowlevels_data.h"
#include "violinoldbowlevels_data.h"
#include "knob.h"
#include "vmath.h"
#include "maqam.h"

namespace pajupilli {

namespace {
// Gut strings, E1 A1 D2 G2 on a 106 cm scale (first guesses, to be fitted to
// recordings): tension (N), stiffness, losses, stretch stiffness, action.
const BassString kGut[4] = {{41.203, 1.06, 230, 3e-4, 0.55, 0.34, 1.5e4, 0.0095},
                            {55.0, 1.06, 240, 2e-4, 0.50, 0.31, 1.3e4, 0.0085},
                            {73.416, 1.06, 240, 1.2e-4, 0.45, 0.28, 1.1e4, 0.0075},
                            {97.999, 1.06, 230, 8e-5, 0.45, 0.25, 0.95e4, 0.0065}};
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
const BassString kCelloStrings[4] = {{65.185, 0.69, 131.5, 1.0e-4, 0.85, 0.42, 1.32e4, 0.0080},
                                     {97.778, 0.69, 135.5, 6e-5, 0.80, 0.38, 1.36e4, 0.0070},
                                     {146.667, 0.69, 136, 4e-5, 0.75, 0.34, 1.36e4, 0.0062},
                                     {220.0, 0.69, 171, 3e-5, 0.75, 0.30, 1.71e4, 0.0055}};
// A viola's strings (synthetic cores, the C and G silver-wound: research/viola.md): C3 G3 D4 A4 on
// 0.37 m, tuned in pure fifths down from A4 = 440 Hz. Tensions of a medium set (55, 52, 58, 76 N:
// the A much the tightest); the C short and heavy (98 m/s: nearly a cello string's), the stiffest.
// Losses as the cello's strings of the same rank (the same materials); the action 5.5 mm (C) to
// 3.6 mm (A) over the fingerboard's end.
const BassString kViolaStrings[4] = {{130.370, 0.37, 55, 1.0e-4, 0.85, 0.42, 5.5e3, 0.0055},
                                     {195.556, 0.37, 52, 6e-5, 0.80, 0.38, 5.2e3, 0.0048},
                                     {293.333, 0.37, 58, 4e-5, 0.75, 0.34, 5.8e3, 0.0042},
                                     {440.0, 0.37, 76, 3e-5, 0.75, 0.30, 7.6e3, 0.0036}};
// The violin's: G3 D4 A4 E5 on 32.8 cm, in pure fifths from A 440; gut-core G, D, A (43, 42,
// 51 N) and a steel E (78 N, 0.25 mm: stiff to stretch, little loss); the action 4.2 mm (G) to
// 2.8 mm (E) over the fingerboard's end.
// Their losses: the k-dependent part twice the cello's strings of the same rank (a string loses
// about the same share of its energy each cycle, and these run an octave and a fifth higher), the
// constant part ~4.5 x, for what the bridge passes into a real violin's body between its modes
// (the model's takes little there). With the cello's losses an open string ringing along held an
// overtone for 5 .. 6 s (the open D's third, A5, after every A4; the open A for 4 s after A3);
// now ~2.3 s.
const BassString kViolinStrings[4] = {{195.556, 0.328, 43, 6e-5, 3.50, 0.76, 4.3e3, 0.0042},
                                      {293.333, 0.328, 42, 4e-5, 3.50, 0.68, 4.2e3, 0.0036},
                                      {440.0, 0.328, 51, 3e-5, 3.50, 0.60, 5.1e3, 0.0032},
                                      {660.0, 0.328, 78, 1.5e-5, 2.60, 0.44, 9.8e3, 0.0028}};
// The violin's upper bank falls faster from here (Hz; BassSpec::bankCorner): the viola's 4.5 kHz
// at the violin's size, x 1.15.
const double kBankCornerViolin = knob("PJ_VIOLIN_BANK_CORNER", 5200);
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
    1, 0.5, int(knob("PJ_CELLO_OS", 1)), knob("PJ_CELLO_BRIGHT", 0.75), 0, 0, 900, 9000, 80, 4500,
    knob("PJ_CELLO_GRIP", 0), knob("PJ_CELLO_EAR", 1.2)};  // (the floor: +5 dB on D2's fundamental, 73 Hz)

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
    int(knob("PJ_VIOLA_OS", 2)), knob("PJ_VIOLA_BRIGHT", 0.75), knob("PJ_VIOLA_BANK", 14), 0, 900, 9000, 80, 4500,
    // (the cello's grip and ear, weaknesses.md 2.2: measured here, not taken; approved as it was)
    knob("PJ_VIOLA_GRIP", 1), knob("PJ_VIOLA_EAR", 0)};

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
    1100, 10000, 95, kBankCornerViolin,
    knob("PJ_VIOLIN_GRIP", 1), knob("PJ_VIOLIN_EAR", 0)};  // (the cello's grip and ear: measured, not taken)

// The fiddle (Violin.md, Step 2): the violin with a fiddler's setup. Its body, bridge and bow the
// violin's, but the steel strings above and a flatter bridge, its top cut to a 48 mm curve
// against the violin's 42 (fiddlers' shops: 48 .. 50), so that the bow crosses to the next string
// at 0.26 x 42 / 48 = 0.23 rad and double stops and drones come easier. A little less vibrato (8
// cents in the first position, the violinist's 12), and no pizzicato (a short note in a reel is
// bowed: no key waits for it).
extern const BassSpec kFiddleSpec = {
    {kFiddleStrings[0], kFiddleStrings[1], kFiddleStrings[2], kFiddleStrings[3]}, {55, 62, 69, 76}, 96,
    0.011, knob("PJ_FIDDLE_CROWN", 0.23), 0.0011, 4500, 0.15, 2800, 0.35, 0.014, 170, 12, 6e4, 8.0, 5e4, 5.0,
    0.033, 0.041, 0.328 / 6, 0.050, 0.010, 45.0, 6e-6, 17.0, &kViolinBodyData,
    22.0, 2.04, 0.0374, 30.6, 0.60, 1.30, kViolinBowLevels, kViolinBowLevelLo, kViolinBowLevelN,
    0.65, knob("PJ_FIDDLE_VIB", 8), 0, 72, 2.5, {0.0392, 0.0196, 0, -0.0196}, 0, 0.0015,
    knob("PJ_ARCO_ATTACK", 0.2), 0.9, int(knob("PJ_VIOLIN_OS", 2)), knob("PJ_VIOLIN_BRIGHT", 0.75),
    knob("PJ_VIOLIN_BANK", 14), 1, 1100, 10000, 95, kBankCornerViolin};

Bass::Bass(double fs, const BassSpec& sp)
    : spec_(sp), fs_(fs * std::max(1, sp.oversample)), dt_(1 / fs_), fsOut_(fs), dtOut_(1 / fs),
      os_(std::max(1, sp.oversample)), body_(fs, *sp.body) {
  noiseK_ = float(1 - fastPow(0.7, 1.0 / os_));  // (the rosin's flicker: the same band at any rate)
  gripFlicker_ = float(sp.gripFlicker);
  if (sp.bankGain > 0) {
    bank_.init(fs, sp.bankLo, sp.bankHi, sp.bankStep, 35, 7, sp.bankCorner);
    bankG_ = float(sp.bankGain);
  }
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
  {
    // The bow's hair along the stroke (shareBow): the ribbon's section by its width (a violin bow's
    // 10 mm: ~160 hairs of 0.15 mm, 2.8e-6 m2), horsehair's E 6 GPa and density 1250 kg/m3, the hair
    // 5 cm longer than the stroke uses, the contact in its middle.
    static const double kOn = knob("PJ_BOW_HAIR", 1), kQ = std::max(0.5, knob("PJ_BOW_HAIR_Q", 5));
    const double area = 2.83e-6 * sp.hair / 0.010, len = sp.bowLength + 0.05;
    const double k = 4 * 6e9 * area / len, m = 1250 * area * len / 3;
    hairK_ = float(kOn > 0 ? k : 0);
    hairM_ = float(m);
    hairC_ = float(std::sqrt(k * m) / kQ);
  }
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
    hairLen_ = sp.bowLength + 0.05;
    // The bows (research/cello.md 6.1): violin 60 g, balance 19 cm, hair 60 N [KnutBow]; viola ~70 g
    // (dealers' 68 .. 74), its balance and hair a guess between; cello 80 g (78 .. 83), hair 70 N
    // [Mansour2], balance a guess; bass (French) ~135 g (125 .. 140), hair a guess. The stick's bending
    // as heavy as it is (a guess).
    const bool violin = &sp == &kViolinSpec || &sp == &kFiddleSpec;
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
  floorG_ = float(sp.floorGain * knob("PJ_FLOOR", 1.0));  // (PJ_FLOOR 0: a dead floor)
  floorW_ = float(2 * M_PI * sp.floorF);
  floorD_ = float(2 * M_PI * sp.floorF / sp.floorQ);
  // The body's losses: its resonances ring for a few tenths of a second (Q
  // about 45 at the wood resonance, 45 at the air resonance).
  static const double kBodyRate = knob("PJ_BODY_RATE", 0);  // (> 0: instead of the instrument's own)
  body_.setDamping(kBodyRate > 0 ? kBodyRate : sp.bodyRate, sp.bodyStiff, sp.bodyAir);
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
  }
  restring(sp.strings, false);
  body_.prepare();  // (its modes found now, not at the first sample: bassbody.h)
}

void Bass::vary(unsigned seat) {
  seat_ = seat;
  Rng r(streamSeed(Stream::kBowBuildSeat, seat));
  auto u = [&]() { return r.sym(); };  // -1 .. 1
  body_.setVariation(1 + 0.12 * u(), 1 + 0.08 * u());
  body_.setDamping(body_.dampRate() * (1 + 0.25 * u()), body_.dampStiff() * (1 + 0.25 * u()), body_.dampAir() * (1 + 0.25 * u()));
  kBridgeM *= float(1 + 0.08 * u());
  micFar_ *= float(1 + 0.2 * u());
  micHole_ *= float(1 + 0.2 * u());
  micPickup_ *= float(1 + 0.2 * u());
  micTop_ *= float(1 + 0.2 * u());
  // Its upper resonances its own. (A violin alone has no bank of them yet: in a section each
  // gets one, a violin's higher and wider apart than the viola's, so that the section's violins
  // differ above 1 kHz too, where recorded violins differ as much as below.)
  const bool violin = spec_.strings[0].f0 > 150;
  if (bankG_ <= 0 && violin) bankG_ = 14;
  if (bankG_ > 0) {
    bankG_ *= float(1 + 0.3 * u());
    bank_.init(fsOut_, spec_.bankLo, spec_.bankHi, spec_.bankStep, 35 * (1 + 0.15 * u()), 7 + seat, spec_.bankCorner);
  }
  body_.prepare();
}

void Bass::restring(const BassString (&strings)[4], bool stopStiff) {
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
  // more than 10 c off; the old hash's happened to be a good one, and so is this one's set 1.)
  auto rnd = [&](int k, int salt) {  // -1 .. 1, one draw from a stream of its own
    // (the solo instrument's kept as it was, src/rng.h; a section's each its own)
    const uint32_t f = uint32_t(int(d.f0 * 16));
    return Rng(seat_ == 0 ? (uint64_t(1) << 40) | (uint64_t(f) << 16) | (uint64_t(salt) << 8) | uint64_t(k)
                          : streamSeed(Stream::kBowOvertoneSeat, f, (uint32_t(salt) << 8) | uint32_t(k), seat_)).sym();
  };
  const double open = s.stopped ? 1.0 : 0.33;
  // (restring's stopStiff: the stopped string's stiffness by its own length, B ~ 1 / l^2, and the
  // finger where the fundamental is in tune; else the open string's B throughout, as built)
  const double stiff = stopStiff_ ? d.stiff * std::pow(d.length / s.len, 2) : d.stiff;
  static const double kTuneK = knob("PJ_BASS_TUNEK", 2);
  const double tuneTo = stopStiff_ ? std::sqrt(1 + stiff * kTuneK * kTuneK) : 1.0;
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
    const double loss = ((d.loss0 + d.loss1 * fastPow(k, 1.2)) * (s.stopped ? 1.2 : 0.7) + (s.stopped ? 0.3 + 0.12 * k : 0.0) + fingerHi) *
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
  double sum = 0, br = 0;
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
    const double wTop = os_ > 1 ? std::min(0.5, wRef * s.bowBright) : wRef * std::min(1.0f, s.bowBright);
    const double kWmax = wTop <= 0.5 ? wTop : wTop - (wTop - 0.5) * std::clamp((s.w[0][0] / (2 * M_PI) - 400) / 400, 0.0, 1.0);
    const double taper = 1 / (1 + std::pow(s.wdt[0][i] / kWmax, 6));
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

void Bass::bow(int si, double speed, double force, double where, double rise, double riseForce) {
  Str& s = str_[si];
  static const double kForceX = knob("PJ_BOW_FORCE_X", 1);  // (tests: every bow's force x this, Schelleng's least)
  force *= kForceX;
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
  s.bowKF = float(1 - std::exp(-dt_ / std::max(1e-3, riseForce > 0 ? riseForce : rise)));
  if (force > 0 && !s.bowOn) {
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
  if (std::fabs(x - bowAt_) < 0.002) return;  // (2 mm: the shapes hardly move)
  bowAt_ = x;
  hairModes();
}

// The elastic bow's constants at the contact's place (Bass::Bass, stage 1 and 2).
void Bass::hairModes() {
  static const double kE = knob("PJ_BOW_HAIR_E", 6e9), kRho = 1300, kQ = std::max(1.0, knob("PJ_BOW_ELASTIC_Q", 10));
  const double area = 175 * M_PI * 1e-4 * 1e-4 * spec_.hair / 0.010, c = std::sqrt(kE / kRho), L = hairLen_;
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
      const double area = 175 * M_PI * 1e-4 * 1e-4 * spec_.hair / 0.010;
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
  for (int i = 0; i < kStrings; ++i) nX_[i] = nV_[i] = nN_[i] = nSlow_[i] = nYs_[i] = nLine_[i] = 0, nOff_[i] = nThrown_[i] = false;
  for (Str& s : str_) {
    s.bowOn = false;
    s.bowV = s.bowF = s.bowVTo = s.bowFTo = s.bowTurn = 0;
    s.bowNoise = s.bowTw = 0;  // (the hair's grip and the string's twist: a NaN kept there came back)
    hairU_[&s - str_] = hairV_[&s - str_] = 0;
    std::memset(s.q, 0, sizeof s.q);
    std::memset(s.v, 0, sizeof s.v);
    std::memset(s.aq, 0, sizeof s.aq);
    std::memset(s.av, 0, sizeof s.av);
    s.fingerClock = 1e9;
    s.active = false;
  }
  uy_ = vy_ = uz_ = vz_ = ay_ = az_ = ut_ = vt_ = at_ = prevVy_ = prevVz_ = 0;
  rest_ = false;
  calm_ = 0;
  prevFootV_ = 0;  // (the microphone's last sample: a NaN there made a second reset)
  floorY_ = floorV_ = floorLp_ = 0;
  ux_ = vx_ = xt_ = vxt_ = 0;
  bank_.reset();
  body_.reset();
}

void Bass::pluck(int si, double stoppedLength, double depth, double where, double angle, int finger, double padWidth,
                 double release) {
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
  if (release > 0) {  // (the flesh's own release: the whole pull let go as one fall of this time constant, below)
    s.slip = 0;
    s.cut = 8 * release;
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
  if (!s.stopped) cents = 0;
  if (std::fabs(cents - s.bendCents) < 0.05) return;
  // The fingertip rocks: the string a little shorter or longer. Every mode's
  // frequency by the same ratio (the rest of tune() stays as it is).
  const float r = float(std::exp2((cents - s.bendCents) / 1200));
  s.bendCents = cents;
  for (int d = 0; d < 2; ++d)
    for (int i = 0; i < kModes; ++i) {
      s.w[d][i] *= r;
      s.wdt[d][i] *= r;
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
  if (elastic_)
    for (int k = 0; k < os_; ++k) stepStrings<false, true>();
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
  float far = body_.step(footForce_ + testForce, footTSum_ * inv);
  if (bankG_ > 0) {  // (the body's upper resonances: src/bodybank.h)
    bank_.step(footForce_ + testForce, footTSum_ * inv);
    far += bankG_ * bank_.out();
  }
  // The stage floor under the endpin: a resonance driven by the force the bridge puts into the
  // body (both feet: feetY); heard is the floor's velocity around its resonance (it passes
  // little above: the pin and the body's mass hold the higher frequencies back).
  if (floorG_ > 0) {
    const float a = floorW_ * floorW_ * (feetY - floorY_) - floorD_ * floorV_;
    floorV_ += a * float(dtOut_);
    floorY_ += floorV_ * float(dtOut_);
    floorLp_ += floorW_ * float(dtOut_) * (floorD_ * floorV_ - floorLp_);  // (and less still above it)
    far -= floorG_ * floorLp_;  // (in phase with the body's own sound under its air resonance)
  }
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
  const float v = body_.bassFootV();
  const float topAcc = (v - prevFootV_) * float(fsOut_);
  prevFootV_ = v;
  const float out = micTop_ * topAcc / topLevel_ + micFar_ * far / farLevel_ + micHole_ * body_.fholeSound() / holeLevel_ + micPickup_ * body_.bassFootV() / pickupLevel_;
  // To rest: every string still and all that is heard under -140 dB (of a pluck) for a quarter
  // of a second. PJ_BASS_REST=0: never.
  static const bool kRest = knob("PJ_BASS_REST", 1) != 0;
  bool still = kRest && testForce == 0 &&
               std::fabs(out) + std::fabs(far / farLevel_) + std::fabs(side_) + std::fabs(topAcc / topLevel_) < 1e-7f;
  if (still)
    for (const Str& s : str_) still &= !s.active;
  if (!still) {
    calm_ = 0;
  } else if (++calm_ > int(0.25 * fsOut_)) {
    rest_ = true;
    side_ = 0;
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
                      const float* __restrict dec, const float* __restrict tch, const float* __restrict shp,
                      const float* __restrict bin, const float* __restrict bf, float dt, float dr, float a,
                      float eps, float extra) {
  for (int i = 0; i < Bass::kModes; ++i) {
    // (the board's push folded into the same step, in the order the compiler had it)
    const float vv = kBoardOn ? __builtin_fmaf(dt, __builtin_fmaf(bin[i], a, __builtin_fmaf(dr, shp[i], bf[i])), v[i])
                              : __builtin_fmaf(dt, __builtin_fmaf(dr, shp[i], bin[i] * a), v[i]);
    const float x = q[i] * w[i];
    // (The extra turn del, kept a pure rotation: c^2 + s^2 = 1.)
    const float del = wdt[i] * eps;
    const float nrm = 1 / __builtin_sqrtf(__builtin_fmaf(del, del, 1.0f));
    const float cc = __builtin_fmaf(-snd[i], del, csd[i]) * nrm, ss = __builtin_fmaf(csd[i], del, snd[i]) * nrm;
    const float g = dec[i] * extra * tch[i];
    q[i] = __builtin_fmaf(x, cc, vv * ss) * g / w[i];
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

// One step of the strings, the bow, the tailpiece and the bridge (BassSpec::oversample of them a
// sample), against the body as the last sample left it.
template <bool kHairs, bool kElastic>
void Bass::stepStrings() {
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
  const float dt = float(dt_);
  const float lever = float(kBridgeH_ / kFeet_);
  float Fy = 0, Fz = 0, moment = 0, Ftail = 0, stretchPull = 0;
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
    if (s.bowOn) {
      s.bowV += s.bowK * (s.bowVTo - s.bowV);
      s.bowF += s.bowKF * (s.bowFTo - s.bowF);
      if (s.bowFTo <= 0 && s.bowF < 2e-3f) {  // the bow has left the string
        s.bowOn = false;
        nThrown_[si] = false;
        s.bowF = 0;
        drive[0] = drive[1] = 0;
      } else {
        // The string's velocity under the hair, along the stroke, after this
        // sample's other forces; the bow's force f adds Y f to it.
        float vy = 0, vz = 0;
        for (int i = 0; i < kModes; ++i) {
          vy += s.v[0][i] * s.bowShape[i];
          vz += s.v[1][i] * s.bowShape[i];
        }
        const float vh = s.bowSin * (vy + dt * s.bowBr * ay_) + s.bowCos * (vz + dt * s.bowBr * az_);
        // The string also rolls under the hair: it twists (its surface ahead
        // of its middle by bowTw), a well-damped spring: at once it gives
        // yt f (torsional waves running off along the string, mostly lost);
        // held, it winds up only so far (it springs back at bowTwR, a few
        // times the string's own frequency).
        const float yt = s.bowTors;
        const float back = s.bowTwR * s.bowTw;
        // (the elastic bow: the hair's own give at the contact, taken with the string's)
        float Y = dt * s.invModalMass * s.bowSum + yt;
        if constexpr (kElastic) Y += dt * hY_;
        // The rosin is not even along the hair: the grip flickers (the bow's
        // hiss), a noise through a low-pass.
        s.bowNoise += noiseK_ * (rng_.uniform() - s.bowNoise);
        static const float kBowNoise = float(knob("PJ_BOW_NOISE", 0.5));
        // (the elastic bow's stage 2: the force is the hair's spring across, as the stick and the
        // string under it move; the arm presses with the force asked: normalForce)
        float turnK = 1;
        if (s.bowTurn > 0) {
          static const float kTurnFloor = float(knob("PJ_ARCO_TURN_FLOOR", 0.3));
          const float to = std::fabs(s.bowVTo);
          if (s.bowV * s.bowVTo > 0 && std::fabs(s.bowV) > 0.9f * to) s.bowTurn = 0;
          else turnK = std::max(kTurnFloor, std::fabs(s.bowV) / std::max(1e-4f, std::min(s.bowTurn, to)));
        }
        const float base = kElastic && elastic_ >= 2 ? normalForce(si, s, vy, vz, turnK, dt) : s.bowF;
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
        if constexpr (kHairs)
          if (bowShared_[si]) a -= hairSum - hairV_[si];
        if constexpr (kElastic) a -= hairVel;  // (the elastic bow: the hair's own speed under the string)
        const float A = std::fabs(a), sg = a > 0 ? 1.0f : -1.0f;
        const bool canStick = A <= Y * Fd * kMuS;
        // Slipping at speed u > 0 (the same way as a): u = A - Y Fd mu(u),
        // mu(u) = muD + (muS - muD) / (1 + u / v0): the larger root.
        const float a1 = A - Y * Fd * kMuD;
        const float disc = (a1 + kMuV) * (a1 + kMuV) - 4 * kMuV * Y * Fd * (kMuS - kMuD);
        const float u = disc >= 0 ? 0.5f * (a1 - kMuV + std::sqrt(disc)) : -1.0f;
        const bool canSlip = u > 0;
        const bool wasSlipping = s.slipping;
        s.slipping = s.slipping ? canSlip || !canStick : !canStick;
        s.releases += !wasSlipping && s.slipping;  // (each release: once a period in Helmholtz's motion)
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
        const float f = s.slipping ? -sg * Fn * (kMuD + (kMuS - kMuD) / (1 + std::max(u, 0.0f) / kMuV)) : -a / Y;
        s.bowTw += dt * (yt * f - back);
        if constexpr (kElastic) hairF += f;  // (the elastic bow: -f on the hair)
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
        shape = s.bowShape;
      }
    }
    // The finger on the string damps it while it holds, and the left hand
    // when it lies on it.
    const float extra = s.damping ? float(std::exp(-s.dampRate * dt_)) : held && !s.bowOn ? float(std::exp(-s.holdDamp * dt_)) : 1.0f;
    // The stretch: the tension's rise turns every mode a little faster.
    float eps = 0;
    if (kTmod_) {
      float e = 0;
      for (int i = 0; i < kModes; ++i) e += s.stretch[i] * (s.q[0][i] * s.q[0][i] + s.q[1][i] * s.q[1][i]);
      eps = 0.5f * std::min(e, 0.06f);  // (at most ~+50 c)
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
    const float acc[2] = {ay_, az_};
    const float accOn = kSymp_ || s.fingerClock < 10.0 ? 1.0f : 0.0f;
    float slope[2] = {0, 0};
    // (Each mode on its own: vectorised (the arrays apart: restrict), every mode's arithmetic as
    // it was. The board's push and the finger's touch: chosen outside the loop.)
    static constexpr float kOnes[kModes] = {
        1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
        1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
    static_assert(kModes == 64, "kOnes");
    const float* __restrict tch = touched ? s.touch : kOnes;
    const float* __restrict shp = shape;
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
      if (d == 0 && touching) stepModes<true>(q, v, w, wdt, csd, snd, dec, tch, shp, bin, boardF, dt, dr, a, eps, extra);
      else stepModes<false>(q, v, w, wdt, csd, snd, dec, tch, shp, bin, boardF, dt, dr, a, eps, extra);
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
    // Behind the bridge.
    if (kAfter_) {
      float sb = 0, st = 0;
      for (int i = 0; i < kAfter; ++i) {
        const float vv = s.av[i] + dt * (s.aInB[i] * ay_ + s.aInT[i] * at_);
        const float x = s.aq[i] * s.aw[i];
        s.aq[i] = s.adecay[i] * (x * s.acs[i] + vv * s.asn[i]) / s.aw[i];
        s.av[i] = s.adecay[i] * (vv * s.acs[i] - x * s.asn[i]);
        sb += s.aq[i] * s.aSlopeB[i];
        st += s.aq[i] * s.aSlopeT[i];
      }
      const float lean = (uy_ - ut_) / float(kAfterLen_);
      const float fb = -float(s.def.tension) * (sb + lean);
      Fy += fb;
      moment += fb * s.notch;
      Ftail += float(s.def.tension) * (st + lean);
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
  // The tailpiece on its cord.
  if (kAfter_ && kTail_) {
    at_ = (Ftail - kTailK * ut_ - kTailC * vt_) / kTailM;
    vt_ += at_ * dt;
    ut_ += vt_ * dt;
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
  const float by = 0.5f * (body_.bassFootW() + body_.trebleFootW());
  const float bz = lever * (body_.bassFootW() - body_.trebleFootW());
  const float vby = 0.5f * (body_.bassFootV() + body_.trebleFootV());
  const float vbz = lever * (body_.bassFootV() - body_.trebleFootV());
  float feetY, feetZ;  // what goes down the legs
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
}

}  // namespace pajupilli
