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
  setLowModes(sp);
  setBodyNl(sp);
  setFhole(sp);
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
  slipK1_ = float(knob("PJ_DS_SLIPK", 1) - 1);
  // (a double stop's hair between its contacts, PJ_DS_HAIR: the hairs touching both strings, 0 off (the shared spring
  // of shareBow as before); Bass::dsHairModes. The rigid bow only: the elastic bow keeps its one contact.)
  dsHair_ = float(std::max(0.0, knob("PJ_DS_HAIR", 0)));
  if (dsHair_ > 0) {
    const double d = knob("PJ_DS_HAIR_D", 0.2e-3), area = dsHair_ * 0.25 * M_PI * d * d;
    dhEA_ = knob("PJ_DS_HAIR_E", 4.5e9) * area;
    dhRhoA_ = 1350 * area;
    dhStick_ = knob("PJ_DS_HAIR_STICK", 6e4);
    dhQ_ = std::max(1.0, knob("PJ_DS_HAIR_Q", 10));
    dhGap_ = knob("PJ_DS_HAIR_GAP", sp.notch);
  }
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

void Bass::vary(unsigned seat) {
  seat_ = seat;
  Rng r(streamSeed(Stream::kBowBuildSeat, seat));
  fhRng_ = Rng(streamSeed(Stream::kFholeTurb, seat));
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
  // Its low modes its own: the neck's and the body's bending within +-6 % (a whole-body mode
  // follows the wood's stiffness and the neck's set; drawn last, the draws above as before).
  for (int i = 0; i < nLow_; ++i) {
    const float k = float(1 + 0.06 * u());
    low_[i].w2 *= k * k;
    low_[i].d *= k;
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
  for (int i = 0; i < kDsHairModes; ++i) dhq_[i] = dhv_[i] = 0;
  dsHairOn_ = 0;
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
  rockTh_ = rockW_ = rockA_ = 0;
  rest_ = false;
  calm_ = 0;
  prevFootV_ = 0;  // (the microphone's last sample: a NaN there made a second reset)
  floorY_ = floorV_ = floorLp_ = 0;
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
      if (top != dsHairTop_ || std::fabs(bowAt_ - dsHairX_) > 0.002) dsHairModes(top);
      dsHairOn_ = 1;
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
  const float v = body_.bassFootV();
  const float topAcc = (v - prevFootV_) * float(fsOut_);
  prevFootV_ = v;
  const float out = micTop_ * topAcc / topLevel_ + micFar_ * far / farLevel_ + micHole_ * (body_.fholeSound() + wingAcc_) / holeLevel_ + micPickup_ * body_.bassFootV() / pickupLevel_;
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

// One step of the strings, the bow, the tailpiece and the bridge (BassSpec::oversample of them a
// sample), against the body as the last sample left it.
template <bool kHairs, bool kElastic, bool kDsHair>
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
  if (slipLog_) slipClock_ += dt_;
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
        float bay = ay_, baz = az_;
        if (slipX_) bay += slipK1_ * crossY_[si], baz += slipK1_ * crossZ_[si];  // (PJ_DS_SLIPK: the other strings' push on the bridge, more)
        const float vh = s.bowSin * (vy + dt * s.bowBr * bay) + s.bowCos * (vz + dt * s.bowBr * baz);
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
        if constexpr (kDsHair)
          if (bowShared_[si]) Y += dt * dhY_[si];  // (the hair's own give at this string's place)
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
          static const float kTurnFloor = float(knob("PJ_ARCO_TURN_FLOOR", 0.3));
          const float to = std::fabs(s.bowVTo);
          if (s.bowV * s.bowVTo > 0 && std::fabs(s.bowV) > 0.9f * to) s.bowTurn = 0;
          else turnK = std::max(kTurnFloor, std::fabs(s.bowV) / std::max(1e-4f, std::min(s.bowTurn, to)));
        }
        float base = kElastic && elastic_ >= 2 ? normalForce(si, s, vy, vz, turnK, dt) : s.bowF;
        if (dsDN_[si] != 0) base = std::max(0.0f, base + dsDN_[si]);  // (a double stop: its share of the arm's weight now)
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
        if constexpr (kDsHair) a -= dhVel[si];  // (PJ_DS_HAIR: the hair's speed at this string's place)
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
        if (slipLog_) {  // (tests, PJ_SLIP_LOG: each release, its string and moment: where the grip's margin crossed, within the step)
          const float m = A - Y * Fd * kMuS;
          if (!wasSlipping && s.slipping) {
            const float pm = slipM_[si];
            const double fr = pm < 0 && m > pm ? double(-pm / (m - pm)) : 1.0;
            const double r[2] = {double(si), slipClock_ - (1 - fr) * dt_};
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
        const float f = s.slipping ? -sg * Fn * (kMuD + (kMuS - kMuD) / (1 + std::max(u, 0.0f) / kMuV)) : -a / Y;
        s.bowTw += dt * (yt * f - back);
        if constexpr (kElastic) hairF += f;  // (the elastic bow: -f on the hair)
        if constexpr (kDsHair) dhF[si] = bowShared_[si] ? f : 0.0f;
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
    for (int n = 0; n < kDsHairModes; ++n) {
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
  const float by = 0.5f * (body_.bassFootW() + body_.trebleFootW());
  const float bz = lever * (body_.bassFootW() - body_.trebleFootW());
  const float vby = 0.5f * (body_.bassFootV() + body_.trebleFootV());
  const float vbz = lever * (body_.bassFootV() - body_.trebleFootV());
  float feetY, feetZ;  // what goes down the legs
  // (tests, PJ_BRIDGE_PROBE=t s: a 1e-6 N s push sideways (z) on the bridge's top at t, and the top's
  // velocity, z and y, written each step for 0.5 s to PJ_BRIDGE_PROBE_OUT, float32 pairs: its admittance
  // at the strings' termination, as a string sees it, the body and the other strings included)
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
    float sy = 0, sz = 0;
    for (int si = 0; si < kStrings; ++si) sy += shAY_[si], sz += shAZ_[si];
    for (int si = 0; si < kStrings; ++si) crossY_[si] = sy - shAY_[si], crossZ_[si] = sz - shAZ_[si];
    slipX_ = true;
  }
  if (dsImd_ <= 0) return;
  const float g = dsImd_ / dsF0_;
  const float dB = g * (B * B - B2), dT = g * (T * T - T2);
  footBSum_ += dB;
  footTSum_ += dT;
  feetYSum_ += dB + dT;
}

}  // namespace pajupilli
