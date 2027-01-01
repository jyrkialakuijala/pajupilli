#include "guitar.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <type_traits>

#include "knob.h"
#include "vmath.h"
#include "maqam.h"

namespace pajupilli {

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr float kBodyOutScale = 0.4f;  // (PJ_BODY_OUT: the pull in N to the output; set to the body's level: kaikukoppa)
double urand(Rng& r) { return r.unit(); }  // 0 .. 1

// The guitars' tension modulation (OrchestraReview, guitars 9; GuitarSpec::stretch): each string's E A from the part that carries
// its tension (a plain string all of it; a wound one its core: steel or nylon floss), x PJ_GUITAR_STRETCHX (0: none, as
// before 2026-12-14); tuned by ear on a stroke leaving `tune` m at the string's middle.
void setStretch(GuitarSpec& g, const double (&coreM)[6], double youngPa, double tune) {
  static const double kX = knob("PJ_GUITAR_STRETCHX", 1.0), kTune = knob("PJ_GUITAR_TUNEMM", 1.0);
  if (kX <= 0) return;
  for (int i = 0; i < 6; ++i) g.stretch[i] = youngPa * kPi / 4 * coreM[i] * coreM[i] * kX;
  g.stretchMm = tune * kTune;
}
constexpr double kIn = 0.0254;
// A pickup switch's place, 1 .. n, from 0; what is no place on it is said, and the guitar's own taken.
int selector(const char* name, int def, int n) {
  const double x = knob(name, def);
  if (x == std::floor(x) && x >= 1 && x <= n) return int(x) - 1;
  std::fprintf(stderr, "%s=%g: the switch has the places 1 .. %d; %d taken\n", name, x, n, def);
  return def - 1;
}
// A plate mode's draws, one after another: in the one expression that used them the language leaves their order to the
// compiler, and another would have built another guitar from the same seed.
struct PlateDraw {
  explicit PlateDraw(Rng& r) : f(urand(r)), q(urand(r)), mass(urand(r)), sign(urand(r) < 0.5 ? -1 : 1), rad(urand(r)), side(urand(r)),
                               alongSign(urand(r) < 0.5 ? -1 : 1), along(urand(r)) {}
  double f, q, mass, sign, rad, side, alongSign, along;  // (drawn in this order: the members')
};
}  // namespace

GuitarSpec classicalGuitar() {
  GuitarSpec g;
  g.stoppedTuned = true;
  g.name = "nylon-guitar";
  g.scale = 0.650;
  g.frets = 19;
  // The strings (research/guitars.md 1.1): three of plain nylon, three of
  // silvered copper wound on nylon floss. Nylon loses more than steel, the
  // high overtones most; the wound basses ring longer.
  // (PJ_NYLON_VOICE=1, OrchestraReview Guitars #5: lighten plain-nylon treble damping so E5 holds
  // -20 dB past 1 s and 2-4 kHz upper partials stay open; 0: prior heavier treble damping.)
  static const bool kNylonVoice = knob("PJ_NYLON_VOICE", 1) > 0;
  const double lossT = knob("PJ_GUITAR_LOSS", 1.0), lossHigh = knob("PJ_GUITAR_LOSSHIGH", 1.0);
  const double f[6] = {82.41, 110.0, 146.83, 196.0, 246.94, 329.63};
  const double T[6] = {62, 68, 70, 61, 62, 83};
  const double B[6] = {1.0e-5, 1.0e-5, 1.0e-5, 9.3e-5, 3.7e-5, 1.6e-5};
  const double l0[6] = {kNylonVoice ? 1.05 : 1.1, kNylonVoice ? 1.15 : 1.2, kNylonVoice ? 1.2 : 1.3,
                        kNylonVoice ? 1.25 : 1.6, kNylonVoice ? 1.35 : 1.8, kNylonVoice ? 1.45 : 2.0};
  const double l1[6] = {kNylonVoice ? 0.09 : 0.10, kNylonVoice ? 0.10 : 0.11, kNylonVoice ? 0.11 : 0.12,
                        kNylonVoice ? 0.16 : 0.30, kNylonVoice ? 0.17 : 0.33, kNylonVoice ? 0.18 : 0.36};
  for (int i = 0; i < 6; ++i) g.str[i] = {f[i], T[i], B[i], lossT * l0[i], lossT * lossHigh * l1[i]};
  // The body (3.1): the air with the top, the top's own, the back's, the
  // next plate and air modes; then the plates' many more, each lighter in
  // the sound and heavier under the bridge the higher it lies.
  const double massK = knob("PJ_GUITAR_BODYMASS", 1.0);
  g.body = {{100, 25, 0.9 * massK, 0.75, 0.05, 0.05},  {200, 22, 0.30 * massK, 1.00, -0.08, 0.08}, {236, 30, 1.1 * massK, 0.25, 0.10, -0.30},
            {290, 28, 0.60 * massK, 0.40, 0.20, 0.45}, {400, 32, 0.90 * massK, 0.40, -0.25, -0.20}};
  Rng rng(1905);
  double fq = 455;
  for (int i = 0; i < 23; ++i) {
    const double t = i / 22.0;
    const PlateDraw d(rng);
    g.body.push_back({fq * (1 + 0.04 * (d.f - 0.5)), 30 + 25 * d.q, massK * (0.56 + 1.8 * t) * (0.7 + 0.6 * d.mass),
                      d.sign * (0.5 - 0.32 * t) * (0.5 + d.rad), (d.side - 0.5) * 0.6, d.alongSign * (0.1 + 0.5 * d.along)});
    fq *= 1.092;  // (to 3.2 kHz)
  }
  g.alongDetune = knob("PJ_GUITAR_ALONGDETUNE", 0.0015);
  g.ring = knob("PJ_GUITAR_RING", 0.8);
  g.ringOvertones = knob("PJ_GUITAR_RING23", 0.55);
  g.ringOvertones45 = knob("PJ_GUITAR_RING45", 0.78);
  g.radiate = 9.6e-3 * knob("PJ_GUITAR_OUT", 1.0);
  g.follow = knob("PJ_NYLON_FOLLOW", 0.5);
  // (Nylon, E ~4.5 GPa: the trebles whole, 0.71-1.02 mm; the basses' multifilament floss ~0.55-0.65 mm and softer, ~3 GPa,
  // taken as nylon's at a smaller core.)
  setStretch(g, {0.52e-3, 0.48e-3, 0.44e-3, 1.02e-3, 0.82e-3, 0.71e-3}, 4.5e9, 0.5e-3);
  return g;
}

// The three-pickup solid-body (research/electric_guitars.md 4, 6): 648 mm, 21 frets, standard 10-46. GM 28
// ("clean-guitar") and GM 29 ("muted-guitar": the same guitar, the palm on the strings) differ
// only in the pickups selected and how they are played.
GuitarSpec electricGuitar(const char* name) {
  GuitarSpec g;
  g.stoppedTuned = true;
  g.neckProfile = knob("PJ_EGTR_NECKPHYS", 1) > 0;
  g.name = name;
  g.scale = 0.648;
  g.frets = 21;
  // The strings (4.1): tensions from the maker's chart, B from the wire (the plain G the most
  // inharmonic). How long they ring (4.2) [E: until fitted]: the fundamental 14 s on the low E
  // to 5 s on the high one; the overtones shorter, more so on the high strings (air friction).
  const double lossT = knob("PJ_EGTR_LOSS", 1.0), lossHigh = knob("PJ_EGTR_LOSSHIGH", 1.0);
  const double f[6] = {82.41, 110.0, 146.83, 196.0, 246.94, 329.63};
  const double T[6] = {75.2, 84.5, 81.8, 73.8, 68.5, 72.1};
  const double B[6] = {1.3e-4, 5.8e-5, 2.4e-5, 1.1e-4, 4.0e-5, 1.3e-5};
  const double t60[6] = {14, 12, 10, 7, 6, 5};
  for (int i = 0; i < 6; ++i)
    g.str[i] = {f[i], T[i], B[i], lossT * 6.91 / t60[i], lossT * lossHigh * 0.06 * fastPow(f[i] / 82.41, 0.8)};
  g.ring = g.ringOvertones = g.ringOvertones45 = 1;
  g.modes = 96;
  g.topHz = 9000;  // (above, the coil's resonance and the speaker leave nothing)
  g.alongDetune = knob("PJ_EGTR_SPLIT", 0.0007);
  g.alongJitter = 0.5;
  g.tilt = knob("PJ_EGTR_TILT", 0.35);
  g.tiltJitter = 0.3;
  g.towardsLoss = 1.15;
  // The neck (5, 4.2): two of its resonances under the strings' ends; a note on one rings
  // shorter (the dead spots, often near G3-B3). PJ_EGTR_NECKPHYS=1 raises bolt-on modal masses to
  // realistic solid-body mobility (~0.034 m/(s*N) vs 0.156) and differentiates set-neck mahogany.
  const double neck = knob("PJ_EGTR_NECK", 1.0);
  static const bool kNeckPhys = knob("PJ_EGTR_NECKPHYS", 1) > 0;
  if (kNeckPhys)
    g.body = {{knob("PJ_EGTR_DEADHZ", 212), 25, 0.55 / neck, 0, 0, 0.15}, {338, 30, 0.90 / neck, 0, 0, -0.1}};
  else
    g.body = {{knob("PJ_EGTR_DEADHZ", 212), 25, 0.12 / neck, 0, 0, 0.15}, {338, 30, 0.2 / neck, 0, 0, -0.1}};
  g.radiate = 0;
  // The pickups (6.1, measured on a three-pickup solid-body; low E first): from the saddle; the gaps
  // [E] (set lower under the treble strings, the neck pickup further off); a single coil
  // 2.2 H, 6.5 kOhm, 110 pF (6.2); its field ~20 mm wide.
  const double volts = 0.15 * knob("PJ_EGTR_VOLTS", 1.0), width = knob("PJ_EGTR_WIDTH", 6e-3);
  g.pickups = {
      {"neck", {0.158, 0.160, 0.159, 0.160, 0.158, 0.157}, {3.8e-3, 3.7e-3, 3.6e-3, 3.5e-3, 3.3e-3, 3.2e-3}, width, 0, 2.2, 6.5e3, 110e-12, volts},
      {"middle", {0.100, 0.102, 0.101, 0.102, 0.100, 0.099}, {3.4e-3, 3.3e-3, 3.2e-3, 3.1e-3, 3.0e-3, 2.9e-3}, width, 0, 2.2, 6.5e3, 110e-12, volts},
      {"bridge", {0.049, 0.049, 0.046, 0.045, 0.041, 0.038}, {3.0e-3, 2.9e-3, 2.8e-3, 2.7e-3, 2.6e-3, 2.5e-3}, width, 0, 2.2, 6.5e3, 110e-12, volts}};
  // The steel in each string's section (plain: all of it; wound: ~60 %, the nickel-plated
  // wrap's gaps and a core), against the D string's: the thin plain strings would otherwise be
  // the loudest by far, their swing as wide and quicker (6.1 [E]).
  {
    const double d[6] = {0.046, 0.036, 0.026, 0.017, 0.013, 0.010};
    const bool wound[6] = {true, true, true, false, false, false};
    const double ref = 0.6 * 0.026 * 0.026;
    for (int i = 0; i < 6; ++i) g.steel[i] = fastPow((wound[i] ? 0.6 : 1.0) * d[i] * d[i] / ref, knob("PJ_EGTR_STEELEXP", 0.8));
  }
  // The five-way selector: 1 bridge, 2 bridge + middle, 3 middle, 4 middle + neck, 5 neck.
  // GM 28's: 4, the in-between "quack" (2.2, 13); GM 29's: 2, bridge and middle (the funk
  // player's, 13).
  static const int kSel[5][2] = {{2, -1}, {2, 1}, {1, -1}, {1, 0}, {0, -1}};
  const bool muted = std::strcmp(name, "muted-guitar") == 0;
  // GM 32's (guitar-harmonics): 3, the middle alone: the neck pickup lies on the open strings'
  // 4th-harmonic node (the 5th fret's harmonic would be gone), the bridge's hears the low
  // harmonics thinly; the middle has no node near harmonics 2-5.
  const bool harmonics = std::strcmp(name, "guitar-harmonics") == 0;
  const bool twin = std::strcmp(name, "overdriven-guitar") == 0 || std::strcmp(name, "distortion-guitar") == 0;  // (two humbuckers, PJ_LP_PICKUP below)
  const int pos = twin ? 0 : selector("PJ_EGTR_PICKUP", muted ? 2 : harmonics ? 3 : 4, 5);
  g.select[0] = kSel[pos][0];
  g.select[1] = kSel[pos][1];
  g.pots = 125e3;  // (250 k volume and 250 k tone, both full up)
  setStretch(g, {0.018 * kIn, 0.015 * kIn, 0.012 * kIn, 0.017 * kIn, 0.013 * kIn, 0.010 * kIn}, 200e9, 0.4e-3);  // (10-46: the wound ones' hex cores)
  g.palmSat = knob("PJ_EGTR_PALMSAT", 30.0);
  if (std::strcmp(name, "overdriven-guitar") == 0 || std::strcmp(name, "distortion-guitar") == 0) {
    // A twin-humbucker solid-body (GM 30 and 31, 2.4, 13; distortion_guitar.md 10.7: the same hot bridge pickup): 628 mm, 22 frets; the same strings 6 % slacker and 13 % more
    // inharmonic (B ~ 1 / (T L^2): r^4; r^2, 6.5 %, until 2026-12-20); two humbuckers (twin-humbucker solid-body: bridge ~40 mm, neck ~155 mm from the saddle [M]),
    // each two coils 18 mm apart in series: twice a coil's signal, and the pair's own comb. The
    // bridge one hot (a 498T: 8.0 H, 6.2 [T]); 500 k pots.
    const double r = 0.648 / 0.628;
    g.scale = 0.628;
    g.frets = 22;
    // (Its overtones ring longer: the twin-humbucker solid-body's sustain, the mahogany and the set neck [L];
    // half the three-pickup solid-body's estimated loss above the fundamental.)
    const double lpHigh = knob("PJ_EGTR_LPRING", 0.5);
    for (GuitarString& st : g.str) { st.tension /= r * r; st.B *= r * r * r * r; st.loss1 *= lpHigh; }
    const double hv = 0.15 * 2.6 * knob("PJ_EGTR_VOLTS", 1.0), hw = knob("PJ_LP_WIDTH", 5e-3);
    g.pickups = {
        {"neck", {0.155, 0.155, 0.155, 0.155, 0.155, 0.155}, {3.2e-3, 3.1e-3, 3.0e-3, 2.9e-3, 2.8e-3, 2.7e-3}, hw, 0.018, 4.2, 7.5e3, 120e-12, 0.8 * hv},
        {"bridge", {0.044, 0.043, 0.042, 0.040, 0.039, 0.038}, {2.8e-3, 2.7e-3, 2.6e-3, 2.5e-3, 2.4e-3, 2.4e-3}, hw, 0.018, 8.0, 13.5e3, 150e-12, hv}};
    // The three-way switch: 1 bridge, 2 both, 3 neck. GM 30's: the bridge.
    static const int kLp[3][2] = {{1, -1}, {1, 0}, {0, -1}};
    const int lp = selector("PJ_LP_PICKUP", 1, 3);  // (a switch of its own since 2026-12-20: PJ_EGTR_PICKUP's five places are the other guitar's)
    g.select[0] = kLp[lp][0];
    g.select[1] = kLp[lp][1];
    g.pots = 250e3;  // (500 k volume and tone)
    if (kNeckPhys) {
      g.body = {{knob("PJ_EGTR_DEADHZ", 232), 22, 0.85 / neck, 0, 0, 0.12}, {370, 26, 1.30 / neck, 0, 0, -0.08}};
    }
    // The shorter 628 mm set-neck's slacker strings swing longer under a rock pick: its open strings tuned against a
    // stroke of 2.0 mm, not 0.4 mm (whichever neck: until 2026-12-20 with PJ_EGTR_NECKPHYS alone).
    if (std::strcmp(name, "distortion-guitar") == 0 && g.stretchMm > 0) g.stretchMm = 2.0e-3 * knob("PJ_GUITAR_TUNEMM", 1.0);
  }
  return g;
}

// The steel-string guitar (research/steel_guitar_build.md 8.1, 2.2): a dreadnought, 645 mm,
// 20 frets, phosphor-bronze 12-53: the strings twice as taut as nylon and losing far less (the
// overtones ring for seconds: the shimmer), on a stiffer, heavier top that takes little from
// them; the wound strings' loss is their wrap's, the plain ones' the air's.
GuitarSpec steelGuitar() {
  GuitarSpec g;
  g.stoppedTuned = true;
  g.name = "steel-guitar";
  g.scale = 0.645;
  g.frets = 20;
  const double lossT = knob("PJ_STEEL_LOSS", 1.0), lossHigh = knob("PJ_STEEL_LOSSHIGH", 1.0);
  const double f[6] = {82.41, 110.0, 146.83, 196.0, 246.94, 329.63};
  const double T[6] = {111.0, 128.7, 133.1, 133.7, 103.7, 103.9};
  const double B[6] = {1.1e-4, 4.9e-5, 2.1e-5, 0.9e-5, 6.1e-5, 1.9e-5};
  const double l0[6] = {0.30, 0.40, 0.40, 0.50, 0.65, 0.85}, l1[6] = {0.040, 0.030, 0.038, 0.055, 0.075, 0.10};
  for (int i = 0; i < 6; ++i) g.str[i] = {f[i], T[i], B[i], lossT * l0[i], lossT * lossHigh * l1[i]};
  g.ring = g.ringOvertones = g.ringOvertones45 = 1;
  g.modes = 96;
  g.topHz = 10000;
  g.towardsLoss = 1;
  g.tilt = knob("PJ_STEEL_TILT", 0.2);
  g.tiltJitter = 0.3;
  g.alongDetune = knob("PJ_STEEL_SPLIT", 0.0007);
  g.alongJitter = 0.5;
  // The body (2.2): the breathing triad (air and top, top and air, the back), the two dipoles
  // (which radiate little), then the plates to 3.6 kHz, their masses set to the measured mean
  // mobility at the bridge (-53 dB re 1 m/(s N) to 2 kHz, -56 dB above). An OM (PJ_STEEL_BODY=1):
  // the first five 8 % higher and 15 % lighter.
  const double massK = knob("PJ_STEEL_BODYMASS", 1.0);
  const bool om = knob("PJ_STEEL_BODY", 0) > 0.5;
  const double fk = om ? 1.08 : 1.0, mk = massK * (om ? 0.85 : 1.0);
  g.body = {{98 * fk, 35, 1.10 * mk, knob("PJ_STEEL_A0RAD", 0.75), 0.05, 0.05},  {183 * fk, 23, 0.22 * mk, 1.00, -0.08, 0.08}, {204 * fk, 30, 1.0 * mk, 0.55, 0.10, -0.15},
            {350 * fk, 40, 0.60 * mk, 0.20, 0.25, 0.45}, {436 * fk, 40, 0.80 * mk, 0.15, -0.25, -0.30}};
  Rng rng(1833);
  double fq = 470;
  // (Above 3.6 kHz nothing is measured; the plates go on as they were, to 10 kHz: the steel
  // strings' overtones up there are the instrument's shimmer and must come out of the body.)
  const double radHigh = knob("PJ_STEEL_RADHIGH", 0.2);
  for (int i = 0; fq < 10000; ++i) {
    const double t = std::min(1.0, i / 27.0);
    const double G = fq < 2000 ? 0.0022 : 0.0022 - 0.0007 * std::min(1.0, (fq - 2000) / 1500);
    const PlateDraw d(rng);
    g.body.push_back({fq * (1 + 0.04 * (d.f - 0.5)), 30 + 25 * d.q, massK / (0.3 * fq * G) * (0.7 + 0.6 * d.mass),
                      d.sign * (0.5 - (0.5 - radHigh) * t) * (0.5 + d.rad), (d.side - 0.5) * 0.6,
                      d.alongSign * (0.1 + 0.5 * d.along)});
    fq *= 1.075;
  }
  g.radiate = 9.6e-3 * knob("PJ_STEEL_OUT", 1.0);
  setStretch(g, {0.019 * kIn, 0.016 * kIn, 0.013 * kIn, 0.010 * kIn, 0.016 * kIn, 0.012 * kIn}, 200e9, 0.5e-3);  // (12-53: the wound strings' hex cores)
  g.click = knob("PJ_STEEL_CLICK", 1.0) * 0.035;  // (the first 5 ms above 5 kHz at -11 dB of the whole: FluidR3's, build note 1.3)
  g.wound = 4;
  return g;
}

// The jazz guitar (GM 27; research/jazz_guitar.md 9.1): a laminated archtop. 628 mm, 20 frets.
//   - Flatwounds 12-52 (3.1: TI JS112 / standard ECG25 at 628 mm): ~590 N in all, 1.4x the
//     three-pickup solid-body's set; the G wound (B ~1e-5: a wound G against the plain G's 1.1e-4), the wound strings'
//     B 1.75x their core's (the flat ribbon carries some of the bending). Their loss above the
//     fundamental steep (k^2: the ribbon's turns rubbing), fitted to Rau17's one measured
//     flatwound (3.2): the fundamental of the open low E 15 dB down in ~5.5 s, its 3rd-5th
//     harmonics in ~1 s (loss1 0.036-0.054 k^2). The plain strings as the three-pickup solid-body's, their loss
//     above 1.1x.
//   - The body (2.3): the neck's three modes (85, 175, 332 Hz: Rau17), the air through the
//     f-holes (125), the arched top's first (240), the bridge rocking on its two feet (420), the
//     plates to 2.2 kHz; laminated maple: Q x0.8, rad x0.5. The floating bridge drains the swing
//     towards the top twice as fast as the one along it: the punch, then the long tail.
//   - The neck humbucker, its two pole rows 160 and 178 mm from the saddle (the comb's first
//     notch at the open strings' 3.7th harmonic), 4.4 H, 7.8 kOhm, 120 pF, low under the heavy
//     strings (3.8-3.4 mm); mounted in the top: it moves with it (mount 0.4) and hears the body.
//     A bridge humbucker too (PJ_JAZZ_PICKUP: 1 bridge, 2 both, 3 neck, the default).
//   - 500 k volume (full up); the tone pot and its 22 nF are the amp's input (guitaramp.h Source).
//   - PJ_JAZZ_VOICE=1: the carved archtop with a floating pickup: 25 in., carved spruce (no laminate's
//     damping), the mini-humbucker hung from the fingerboard's end clear of the top (mount 0): its coils 12 mm
//     apart and narrower, 2.6 H [E]: the highs reach further; the tone pot at 150 k (guitarinst.cc).
GuitarSpec jazzGuitar() {
  GuitarSpec g;
  g.stoppedTuned = true;
  g.name = "jazz-guitar";
  const bool floating = knob("PJ_JAZZ_VOICE", 0) >= 1;
  g.scale = floating ? 0.635 : 0.628;
  g.frets = 20;
  const double lossT = knob("PJ_JAZZ_LOSS", 1.0), lossHigh = knob("PJ_JAZZ_LOSSHIGH", 1.0);
  const double f[6] = {82.41, 110.0, 146.83, 196.0, 246.94, 329.63};
  const double T[6] = {98, 96, 101, 103, 95, 96};
  const double B[6] = {3.5e-4, 1.1e-4, 3e-5, 1e-5, 7.0e-5, 2.2e-5};
  // (The research's loss0 0.30-0.90 x0.6: the swing along the top rings on, the one towards it
  // dies 2x as fast (towardsLoss): the archtop's punch, then the long tail.)
  const double l0[6] = {0.18, 0.21, 0.27, 0.33, 0.42, 0.54};
  // (wound: k^2; plain: k^1.2, 1.1x the three-pickup solid-body's 0.06 (f / 82.41)^0.8)
  const double l1[6] = {0.036, 0.0405, 0.045, 0.054, 1.125 * 0.06 * fastPow(246.94 / 82.41, 0.8), 1.125 * 0.06 * fastPow(329.63 / 82.41, 0.8)};
  const double flatExp = knob("PJ_JAZZ_FLATEXP", 2.0);
  for (int i = 0; i < 6; ++i) {
    g.str[i] = {f[i], T[i], B[i], lossT * l0[i], lossT * lossHigh * l1[i]};
    g.lossExp[i] = i < 4 ? flatExp : 1.2;
  }
  g.ring = g.ringOvertones = g.ringOvertones45 = 1;
  g.modes = 64;
  g.topHz = 6000;  // (nothing above survives the tone control and the 15" speaker)
  g.alongDetune = 0.0007;
  g.alongJitter = 0.5;
  g.tilt = knob("PJ_JAZZ_TILT", 0.35);
  g.tiltJitter = 0.3;
  g.towardsLoss = knob("PJ_JAZZ_TOWARDS", 1.4);  // (1.4, not 2: at 2 the pickup's second harmonic of the flatwound E died in 2.67 s against Rau17's 4.49 (the EMF dies with the fast, towards-the-top swing first); at 1.4 harmonics 1-5 read 6.49 3.92 0.97 1.21 1.32 s against Rau17's 5.45 4.49 0.86 0.87 1.12, each within its 40 %)
  // The body: f, Q, mass under the bridge (kg), its sound, its side, its share of the along-pull.
  const double lam = floating ? 1.0 : 0.8, rad = floating ? 0.8 : 0.5, mk = knobFrom("PJ_JAZZ_BODYMASS", 1.0, 0, true, "a scale of the body's masses");
  // (The masses: the research's table (2.3) x8 for the box, x100 for the neck's three modes, fitted
  // with the losses above to Rau17's open low E through the pickup: harmonics 1-5 15 dB down in 5.7,
  // 3.4, 0.5, 1.2, 1.0 s against 5.45, 4.49, 0.86, 0.87, 1.12. The table's own drained the
  // fundamental in 0.4 s: Rau sees the neck's modes at the bridge, but they take little. A fit to that one note: the
  // strings' losses and the masses could trade against each other, and no other note has been held against a recording.)
  const double nk = 100 * mk, bx = 8 * mk;
  g.body = {{85, 25 * lam, 0.25 * nk, 0, 0, 0.1},           {125, 20 * lam, 1.2 * bx, 0.6 * rad, 0.05, 0.05},
            {175, 28 * lam, 0.35 * nk, 0, 0, 0.1},           {240, 20 * lam, 0.45 * bx, 1.0 * rad, -0.08, 0.3},
            {332, 30 * lam, 0.5 * nk, 0.2 * rad, 0.1, -0.2}, {420, 25 * lam, 0.8 * bx, 0.35 * rad, 0.2, 0.6}};
  Rng rng(175);
  double fq = 500;
  for (int i = 0; i < 15; ++i) {
    const double t = i / 14.0;
    const PlateDraw d(rng);
    g.body.push_back({fq * (1 + 0.04 * (d.f - 0.5)), lam * (25 + 20 * d.q), bx * (1 + 2 * t) * (0.7 + 0.6 * d.mass),
                      rad * d.sign * (0.3 - 0.25 * t) * (0.5 + d.rad), (d.side - 0.5) * 0.6,
                      d.alongSign * 0.3 * d.along});
    fq *= 1.11;
  }
  g.radiate = 9.6e-3;
  g.mount = knob("PJ_JAZZ_MOUNT", floating ? 0.0 : 0.4);
  const double hv = 0.8 * 2.6 * 0.15 * knob("PJ_JAZZ_VOLTS", 1.0), hw = 5e-3;
  g.pickups = {
      {"neck", {0.169, 0.169, 0.169, 0.169, 0.169, 0.169}, {3.8e-3, 3.7e-3, 3.6e-3, 3.6e-3, 3.5e-3, 3.4e-3}, hw, 0.018, 4.4, 7.8e3, 120e-12, hv},
      {"bridge", {0.046, 0.045, 0.044, 0.043, 0.042, 0.041}, {3.0e-3, 2.9e-3, 2.8e-3, 2.8e-3, 2.7e-3, 2.6e-3}, hw, 0.018, 4.4, 7.8e3, 120e-12, hv}};
  if (floating) {
    GuitarSpec::Pickup& p = g.pickups[0];
    for (double& a : p.at) a = 0.184;
    p.width = 4e-3;
    p.apart = 0.012;
    p.L = 2.6;
    p.R = 6.5e3;
    p.C = 90e-12;
  }
  static const int kSel[3][2] = {{1, -1}, {1, 0}, {0, -1}};
  const int pos = selector("PJ_JAZZ_PICKUP", 3, 3);
  g.select[0] = kSel[pos][0];
  g.select[1] = kSel[pos][1];
  g.pots = 500e3;  // (the volume pot full up; the tone branch is the amp's Source)
  g.palmSat = 30;
  // The steel in the field: the wound flats nearly solid (0.9 of the diameter's area; round
  // wound 0.6), against the D string's.
  {
    const double d[6] = {0.052, 0.042, 0.032, 0.024, 0.016, 0.012};
    const double ref = 0.9 * 0.032 * 0.032;
    for (int i = 0; i < 6; ++i) g.steel[i] = fastPow((i < 4 ? 0.9 : 1.0) * d[i] * d[i] / ref, 0.8);
  }
  setStretch(g, {0.020 * kIn, 0.017 * kIn, 0.014 * kIn, 0.011 * kIn, 0.016 * kIn, 0.012 * kIn}, 200e9, 0.4e-3);  // (flatwound 12-52's cores)
  return g;
}

Guitar::Guitar(double fs, const GuitarSpec& spec) : s_(spec), fs_(fs), dt_(1 / fs) {
  arch_ = !s_.pickups.empty() && (s_.mount != 0 || s_.radiate > 0);
  {
    // (the pick's click: a band of noise round 4.5 kHz, 2 to 8 kHz)
    const double w = 2 * kPi * 4500 / fs, alpha = std::sin(w) / (2 * 0.7);
    clickB0_ = float(alpha / (1 + alpha));
    clickA1_ = float(-2 * std::cos(w) / (1 + alpha));
    clickA2_ = float((1 - alpha) / (1 + alpha));
  }
  for (const GuitarSpec::Mode& m : s_.body) {
    Body b;
    const double w0 = 2 * kPi * m.f, a = w0 / (2 * m.q), w = std::sqrt(w0 * w0 - a * a);
    const double g = std::exp(-a * dt_), c = std::cos(w * dt_), sn = std::sin(w * dt_);
    b.a11 = float(g * (c + a / w * sn));
    b.a12 = float(g * sn / w);
    b.a21 = float(-g * (w0 * w0 / w) * sn);
    b.a22 = float(g * (c - a / w * sn));
    b.invMass = float(1 / m.mass);
    b.rad = float(s_.radiate * m.rad);
    b.side = float(s_.radiate * m.side);
    b.along = float(m.along);
    b.mic = float(s_.mount * m.rad);  // (the pickup in the top: as the top moves under it there)
    body_.push_back(b);
  }
  // Each mode's axes and its split: fixed for the instrument (its saddle and nut). (The set
  // decides the distortion guitar's envelope against FluidR3's and whether a bent G4 outsounds
  // the open G's octave: few sets hold both, the old generator's 4049 did; 4100 here. Picked by those two checks, it
  // is a fitted number: their passing says nothing for the model.)
  Rng rng(4100);
  for (int i = 0; i < kStrings; ++i)
    for (int k = 0; k < kMaxModes; ++k) {
      str_[i].tilt[k] = float(s_.tilt + s_.tiltJitter * (urand(rng) - 0.5) * 2);
      str_[i].split[k] = float(s_.alongDetune * (1 + s_.alongJitter * (urand(rng) - 0.5) * 2));
      str_[i].ct[k] = std::cos(str_[i].tilt[k]);
      str_[i].st[k] = std::sin(str_[i].tilt[k]);
    }
  // The magnets' small-swing slope, to put the EMF in V per m/s.
  for (int p = 0; p < 2; ++p)
    for (int i = 0; i < kStrings; ++i) {
      const int sel = s_.select[p];
      if (sel < 0 || sel >= int(s_.pickups.size())) continue;
      const double g = s_.pickups[sel].gap[i], h = 1e-6;
      fieldSlope_[p][i] = (field(sel, g - h) - field(sel, g + h)) / (2 * h);
    }
  if (s_.stretchMm > 0)  // (GuitarSpec::stretchMm: tuned by ear at the tensions now, the slacker string's stroke wider by its give)
    for (int i = 0; i < kStrings; ++i) {
      const double a = s_.stretchMm * s_.give[i];
      s_.stretchTuned[i] = s_.stretch[i] * kPi * kPi * a * a / (8 * s_.scale * s_.scale * s_.str[i].tension);
    }
  for (int i = 0; i < kStrings; ++i) {
    if (s_.stretch[i] > 0) str_[i].dTT = -s_.stretchTuned[i];  // (at rest: as tuned, GuitarSpec::stretchTuned)
    tune(str_[i], i);
  }
  if (s_.fretContact) {
    // The frets' crowns (research/slap_bass_1.md 5.2): on a plane, the relief a parabola between
    // the first fret and the last, each crown its own; the open string from the saddle to the nut
    // set by its height over the 17th fret and over the first.
    fretA_.assign(size_t(kStrings) * kMaxFrets * 2 * kMaxModes, 0.0f);
    const int F = std::min(s_.frets, kMaxFrets);
    const double L = s_.scale, x1 = L * std::exp2(-1 / 12.0), xF = L * std::exp2(-F / 12.0);
    Rng r(7177);
    for (int i = 0; i < kStrings; ++i) {
      for (int q = 1; q <= F; ++q) {
        const double x = L * std::exp2(-q / 12.0), u = (x1 - x) / (x1 - xF);
        crown_[i][q] = -s_.relief * 4 * u * (1 - u) + s_.fretJitter * 2 * (urand(r) - 0.5);
      }
      const int qa = std::min(17, F);
      const double a1 = x1 / L, aa = L * std::exp2(-qa / 12.0) / L;
      const double c1 = s_.nutClear + crown_[i][1], ca = s_.action[i] + crown_[i][qa];
      // Hs (1 - a) + Nn a = c at the two frets.
      const double det = (1 - a1) * aa - (1 - aa) * a1;
      saddleH_[i] = (c1 * aa - ca * a1) / det;
      placeFrets(i);
    }
  }
}

// The field on a cylindrical magnet's axis, `gap` from its face [NLSB18's form].
double Guitar::field(int p, double gap) const {
  (void)p;
  const double r = s_.magnetR, L = s_.magnetL, z = std::max(gap, 0.3e-3);
  return (z + L) / std::sqrt(r * r + (z + L) * (z + L)) - z / std::sqrt(r * r + z * z);
}

double Guitar::frequency(int s) const { return str_[s].f1; }

void Guitar::tune(Str& st, int index, bool place) {
  const GuitarString& d = s_.str[index];
  st.len = s_.scale * std::exp2(-(st.fret + st.cents / 100) / 12.0);
  // (the piece's maqam, src/maqam.h: the string at this fret at its key's place)
  const double openKey = std::round(69 + 12 * std::log2(d.f0 / 440));
  st.f1 = d.f0 * s_.scale / st.len * std::exp2((st.bend + keyCentsAt(openKey + st.fret + st.cents / 100)) / 1200);
  const double mu = d.tension / std::pow(2 * s_.scale * d.f0, 2);
  // (A fretted string ends on metal with a finger behind it: a little more
  // loss than on the nut.)
  // (The fretless's fingertip instead: GuitarSpec::fingerLoss, below.)
  const bool stopped = st.fret > 0 || st.cents > 0;
  // (Open with a capo on: the capo's bar, GuitarSpec::nutLoss.)
  const double end = stopped ? (s_.fingerLoss <= 0 ? 1.15 : 1.0) : s_.nutLoss;
  // Cantilever neck bending profile for solid-body electric guitars (PJ_EGTR_NECKPHYS=1):
  // dead-spot coupling peaks around frets 6-11 and recedes toward the rigid nut and neck heel.
  // (GuitarSpec::neckProfile: the solid-body guitars'; the 34" basses keep full neck coupling.)
  double neckCoup = 1.0;
  if (s_.neckProfile) {
    const double u = std::sin(kPi * std::clamp((s_.capo + st.fret + st.cents / 100.0) / 17.0, 0.0, 1.0));  // (from the nut, also with a capo on)
    neckCoup = 0.20 + 0.80 * u * u;
  }
  const double top = std::min(0.45 * fs_, s_.topHz > 0 ? s_.topHz : 1e9);
  int n = 0;
  for (int k = 1; k <= std::min(s_.modes, int(kMaxModes)); ++k) {
    const int i = k - 1;
    double f = k * st.f1 * std::sqrt(1 + d.B * k * k);
    if (st.dTT != 0) f *= std::sqrt(1 + st.dTT / (1 + d.B * k * k));  // (stretched by its swing: GuitarSpec::stretch)
    const bool on = f < top;
    if (on) n = k;
    for (int dir = 0; dir < 2; ++dir) {
      double w = 2 * kPi * f * (dir ? 1 + (s_.alongJitter > 0 ? st.split[i] : s_.alongDetune) : 1.0);
      // (PJ_GUITAR_OPENTUNE=1, OrchestraReview Guitars #8: compensate the fundamental for the
      // body's reactive admittance at the bridge -- as a guitarist tunes open strings by ear and
      // a luthier compensates the saddle -- so the steel D/G/E and the clean low
      // strings sit within ~1-2 c instead of pulled flat by nearby top/neck modes; on 34" solid-body
      // basses apply only to open strings so fretted notes like A3 keep natural neck-coupled
      // polarization split instead of beating flat across 0.3-1.5 s; 0 restores prior.)
      static const bool kOpenTune = knob("PJ_GUITAR_OPENTUNE", 1) > 0;
      if (kOpenTune && k == 1 && !s_.body.empty() && (!stopped || s_.stoppedTuned)) {
        const double ct = st.ct[0], sn = st.st[0];
        double reY = 0;
        for (const GuitarSpec::Mode& bm : s_.body) {
          if (bm.mass <= 0 || bm.f <= 0 || bm.q <= 0) continue;
          const double g = dir == 0 ? ct + bm.along * sn : bm.along * ct - sn;
          const double wb = 2 * kPi * bm.f;
          const double d2 = wb * wb - w * w, damp = w * wb / bm.q;
          reY += (g * g) * d2 / (bm.mass * (d2 * d2 + damp * damp));
        }
        // (PJ_GUITAR_OPENTUNE_CAP=18, OrchestraReview Guitars #8: the limit +-18 c, +-12 before.
        // What each open string asks: PJ_GUITAR_TUNEDBG=1. The nylon's open G3, the reason once given here, is not near either.)
        static const double kOpenCap = std::clamp(knob("PJ_GUITAR_OPENTUNE_CAP", 18.0), 0.0, 24.0);
        const double asked = std::sqrt(std::max(0.5, 1.0 + (2.0 * d.tension * (1 + st.dTT) / st.len) * reY * (neckCoup * neckCoup)));
        const double factor = std::clamp(asked, std::exp2(-kOpenCap / 1200), std::exp2(kOpenCap / 1200));
        static const bool kTuneDbg = knob("PJ_GUITAR_TUNEDBG", 0) > 0;
        if (kTuneDbg && st.dTT == (s_.stretch[index] > 0 ? -s_.stretchTuned[index] : 0.0))
          std::fprintf(stderr, "open tuning: string of %.1f Hz at %.1f Hz, %s: %+.1f c asked, %+.1f c given\n", d.f0, f, dir ? "along" : "across", 1200 * std::log2(asked), 1200 * std::log2(factor));
        w *= factor;
      }
      st.w[dir][i] = float(w);
      st.cs[dir][i] = float(std::cos(w * dt_));
      st.sn[dir][i] = float(std::sin(w * dt_));
    }
    // (By ear: the notes ring a little longer than the first numbers gave,
    // the first and second overtones most.)
    const double loss = (d.loss0 + d.loss1 * fastPow(s_.lossByFrequency ? k * st.f1 / d.f0 : double(k), s_.lossExp[index])) * end * s_.ring *
                        (k == 2 || k == 3 ? s_.ringOvertones : k == 4 || k == 5 ? s_.ringOvertones45 : 1.0);
    // (Along the top the string's own loss is the same; it only keeps more
    // of its sound from the body.)
    // (The palm: in both directions alike. Soft flesh takes only so much: what it takes of the
    // higher modes saturates at palmSat times the fundamental's. Against FluidR3's recorded palm-
    // muted guitar: the fundamental to -30 dB in 0.3-0.5 s, the 4th harmonic in 30-270 ms.)
    double palm = 0;
    if (st.muteDepth > 0) {
      const double r = underPalm(k, st.muteAt, st.len) / underPalm(1, st.muteAt, s_.scale);
      palm = st.muteDepth * r / (1 + r / s_.palmSat);
    }
    // (A harmonic's fingertip at 1/n of the sounding length: each mode by its shape squared
    // there, over the fingertip's width.)
    for (int j = 0; j < st.restN; ++j) palm += st.rests[j].rate * underFinger(k, st.rests[j].at, st.rests[j].width, st.len);
    double pad = 0, padAlong = 0;
    if (st.touchN > 1 && st.touchPad) {
      pad = st.touchRate * underPad(k, st.len / st.touchN + st.touchOff, st.touchWidth, st.len);
      padAlong = pad * st.touchAlong;
    } else if (st.touchN > 1) palm += st.touchRate * underFinger(k, st.len / st.touchN + st.touchOff, st.touchWidth, st.len);
    // (The fretless's fingertip: the double bass's loss at the stopping finger, fingerLoss of it.)
    if (s_.fingerLoss > 0 && stopped) palm += s_.fingerLoss * (0.3 + 0.12 * k + 15 * (f / 4000) * (f / 4000));
    st.decay[0][i] = on ? float(std::exp(-(loss * s_.towardsLoss + palm + pad) * dt_)) : 0.0f;
    st.decay[1][i] = on ? float(std::exp(-(loss + palm + padAlong) * dt_)) : 0.0f;
    st.slope[i] = float(neckCoup * d.tension * (1 + st.dTT) * k * kPi / st.len * ((k & 1) ? -1.0 : 1.0));   // its pull on the bridge per unit swing (N/m)
    st.bridgeIn[i] = float(neckCoup * 2.0 / (k * kPi) * ((k & 1) ? -1.0 : 1.0));              // the bridge's acceleration into it
  }
  // (Modes above the last that sounds: still.)
  for (int i = n; i < kMaxModes; ++i)
    for (int dir = 0; dir < 2; ++dir) st.q[dir][i] = st.v[dir][i] = 0;
  st.n = std::max(n, 1);
  st.invMass = float(2 / (mu * st.len));
  if (place && s_.board) placeBoard(index);
  if (!place || !electric()) return;
  // The pickups' ears: each mode's shape where the pickup is, over the field's width (a
  // Gaussian), a humbucker's two coils; what of each direction lies towards the magnet (and
  // the little it hears across it).
  for (int p = 0; p < 2; ++p) {
    const int sel = s_.select[p];
    if (sel < 0 || sel >= int(s_.pickups.size())) { std::fill(st.ear[p][0], st.ear[p][0] + kMaxModes, 0.0f); std::fill(st.ear[p][1], st.ear[p][1] + kMaxModes, 0.0f); continue; }
    const GuitarSpec::Pickup& pu = s_.pickups[sel];
    const double x = std::clamp(1 - pu.at[index] / st.len, 0.02, 0.98);
    for (int k = 1; k <= kMaxModes; ++k) {
      const int i = k - 1;
      const double a = k * kPi * pu.width / st.len;
      const double e = i < st.n ? std::sin(k * kPi * x) * std::exp(-0.5 * a * a) * std::cos(k * kPi * pu.apart / (2 * st.len)) : 0.0;
      const double c = std::cos(st.tilt[i]), sn = std::sin(st.tilt[i]);
      st.ear[p][0][i] = float(e * (c + s_.sideways * sn));
      st.ear[p][1][i] = float(e * (-sn + s_.sideways * c));
    }
    // (What it hears now, with these ears: no jump in the flux at a new fret.)
    double y = 0;
    for (int i = 0; i < st.n; ++i) y += st.ear[p][0][i] * st.q[0][i] + st.ear[p][1][i] * st.q[1][i];
    st.flux[p] = field(sel, pu.gap[index] - y);
  }
}

void Guitar::shapeAt(Str& st, float* shape, double fromBridge, double width, double apart) {
  // (apart: the string held at two places that far from each other, each `width` wide.)
  const double x = std::clamp(1 - fromBridge / st.len, 0.02, 0.98);
  for (int k = 1; k <= kMaxModes; ++k) {
    const double a = k * kPi * width / (2 * st.len);
    shape[k - 1] = float(std::sin(k * kPi * x) * (a > 1e-6 ? std::sin(a) / a : 1.0) * std::cos(k * kPi * apart / (2 * st.len)));
  }
}

// A stroke's force into each mode's two directions: the shape, split by the angle against each
// mode's own axes (rad from the top's plane; the axes tilted: a push along the top reaches the
// direction towards it too).
void Guitar::push(Str& st, const float* shape, float (*to)[kMaxModes], double angle) {
  for (int i = 0; i < kMaxModes; ++i) {
    const double a = angle + st.tilt[i];
    to[0][i] = float(shape[i] * std::sin(a));
    to[1][i] = float(shape[i] * std::cos(a));
  }
}

void Guitar::fret(int s, int fret) {
  Str& st = str_[s];
  fret = std::clamp(fret, 0, s_.frets);
  if (st.restN) {  // (lying under fingers, its whole length: pressed down again)
    st.restN = 0;
    if (fret == st.fret && st.cents == 0) tune(st, s, false);
    else {
      const double was = st.len;
      const int n = st.n;
      project(st, was, s_.scale * std::exp2(-fret / 12.0), n);
    }
  }
  if (fret == st.fret && st.cents == 0) return;
  st.fret = fret;
  st.cents = 0;
  st.placed = fret;
  st.bend = 0;
  tune(st, s);
  if (s_.fretContact) placeFrets(s);
}

// The string's shape and motion in the modes of a string `from` m long, put into those of one `to` m long (both end at the bridge):
// the part they share, the rest still. (Before tune(): the physical directions by each mode's own axes.)
void Guitar::project(Str& st, double from, double to, int nFrom) {
  const double L = std::min(from, to);
  static thread_local float in[4][kMaxModes];
  for (int i = 0; i < kMaxModes; ++i) {
    const bool on = i < nFrom;
    in[0][i] = on ? st.q[0][i] * st.ct[i] - st.q[1][i] * st.st[i] : 0;
    in[1][i] = on ? st.q[0][i] * st.st[i] + st.q[1][i] * st.ct[i] : 0;
    in[2][i] = on ? st.v[0][i] * st.ct[i] - st.v[1][i] * st.st[i] : 0;
    in[3][i] = on ? st.v[0][i] * st.st[i] + st.v[1][i] * st.ct[i] : 0;
  }
  for (int m = 1; m <= std::min(s_.modes, int(kMaxModes)); ++m) {
    const double a = m * kPi / to;
    double out[4] = {};
    for (int k = 1; k <= nFrom; ++k) {
      const double b = k * kPi / from, d = a - b, u = a + b;
      double x = (std::fabs(d) < 1e-9 ? 0.5 * L : std::sin(d * L) / (2 * d)) - std::sin(u * L) / (2 * u);
      if ((m + k) & 1) x = -x;  // (shapes counted from the far end)
      for (int j = 0; j < 4; ++j) out[j] += x * in[j][k - 1];
    }
    const double g = 2 / to;
    const int i = m - 1;
    const double c = st.ct[i], sn = st.st[i];
    st.q[0][i] = float(g * (out[0] * c + out[1] * sn));
    st.q[1][i] = float(g * (-out[0] * sn + out[1] * c));
    st.v[0][i] = float(g * (out[2] * c + out[3] * sn));
    st.v[1][i] = float(g * (-out[2] * sn + out[3] * c));
  }
}

void Guitar::letGo(int s, const Rest* r, int n, double lay) {
  Str& st = str_[s];
  if (st.fret > 0 || st.cents > 0) {
    project(st, st.len, s_.scale, st.n);
    st.fret = 0;
    st.cents = st.placed = 0;
    st.bend = 0;
  }
  st.restN = std::min(n, 3);
  std::copy(r, r + st.restN, st.rests);
  tune(st, s);
  if (s_.fretContact) placeFrets(s);
  damp(s, lay);
}

void Guitar::rest(int s, const Rest* r, int n) {
  Str& st = str_[s];
  if (!st.restN) return;
  st.restN = std::min(n, 3);
  std::copy(r, r + st.restN, st.rests);
  tune(st, s, false);
}

void Guitar::hop(int s, int fret) {
  Str& st = str_[s];
  fret = std::clamp(fret, 0, s_.frets);
  if (fret == st.fret && st.cents == 0) return;
  project(st, st.len, s_.scale * std::exp2(-fret / 12.0), st.n);
  st.fret = fret;
  st.cents = 0;
  st.placed = fret;
  tune(st, s);
  if (s_.fretContact) placeFrets(s);
}

void Guitar::crown(int s, double a, double b) {
  Str& st = str_[s];
  for (int i = 0; i < st.n; ++i) {
    const float k = float(std::exp(-(a + b * (i + 1))));
    for (int d = 0; d < 2; ++d) { st.q[d][i] *= k; st.v[d][i] *= k; }
  }
}

// The fretless's finger (research/fretless_bass.md 3.3, 8.2). A length changing slowly keeps each
// mode's action E / w; with E = (mu L / 4) w^2 A^2 and w L fixed, its amplitude A stays and its
// velocity scales with w: v x w_new / w_old, the swing's phase kept. Small moves (vibrato, the
// landing's last cents, a slide's steps) turn the modes' frequencies alone; every 4 c, or at a
// jump, everything is placed anew (the losses, the pickups' ears, the board).
void Guitar::stop(int s, double semis) {
  Str& st = str_[s];
  semis = std::clamp(semis, 0.0, double(s_.frets) + 4);
  int f = int(std::floor(semis + 1e-9));
  double c = (semis - f) * 100;
  if (c < 1e-6) c = 0;
  if (f == st.fret && std::fabs(c - st.cents) < 0.01) return;
  const double was = st.fret + st.cents / 100;
  alignas(64) float w0[2][kMaxModes];
  const int n0 = st.n;
  std::copy(&st.w[0][0], &st.w[0][0] + 2 * kMaxModes, &w0[0][0]);
  st.fret = f;
  st.cents = c;
  if (std::fabs(semis - st.placed) > 0.04 || (was == 0) != (semis == 0)) {
    st.placed = semis;
    tune(st, s);
    if (s_.fretContact) placeFrets(s);
  } else {
    // (Only the frequencies: the losses and the ears move little within 4 c.)
    const double openKey = std::round(69 + 12 * std::log2(s_.str[s].f0 / 440));
    const double r = std::exp2((semis - was + (keyCentsAt(openKey + semis) - keyCentsAt(openKey + was)) / 100) / 12);
    st.len = s_.scale * std::exp2(-semis / 12.0);
    st.f1 *= r;
    // (Each mode's turn a sample moved by a small angle d: the rotation turned by d, its sine and
    // cosine to d^4, exact to ~1e-10 for a step of a few cents, kept a pure rotation; the full
    // placing every 4 c keeps it from drifting.)
    for (int i = 0; i < st.n; ++i) {
      for (int dir = 0; dir < 2; ++dir) {
        const double w = st.w[dir][i], d = w * (r - 1) * dt_, d2 = d * d;
        const double cd = 1 - d2 * (0.5 - d2 / 24), sd = d * (1 - d2 / 6);
        const double c = st.cs[dir][i], sn = st.sn[dir][i];
        const double c1 = c * cd - sn * sd, s1 = sn * cd + c * sd, nrm = 1 / std::sqrt(c1 * c1 + s1 * s1);
        st.w[dir][i] = float(w * r);
        st.cs[dir][i] = float(c1 * nrm);
        st.sn[dir][i] = float(s1 * nrm);
      }
      st.slope[i] = float(st.slope[i] * r);
    }
    st.invMass = float(st.invMass * r);
  }
  for (int dir = 0; dir < 2; ++dir)
    for (int i = 0; i < std::min(n0, st.n); ++i) st.v[dir][i] *= st.w[dir][i] / w0[dir][i];
}

// The string stretched by its swing (GuitarSpec::stretch). Its length over the modes y = sum q_k sin(k pi x / L): L + (pi^2 /
// 4 L) sum k^2 q_k^2, on the average over a period (the energy W = (mu L / 4) sum w_k^2 A_k^2, both directions) dL = W / (2 T);
// the tension up by E A dL / L. Each mode's frequency moves with it (f_k^2 ~ T + B T k^2, the stiffness's part fixed), turned
// as stop() turns them (a pure rotation); its action W_k / w_k kept (a slow change): the swing x r^-1/2, the speed x r^1/2.
// The pull on the bridge with the tension. Below 1e-4 of the tension (0.09 c) no turn; under 1e-5 none (the string at rest, as
// the player tuned it: GuitarSpec::stretchTuned under the spec's tension).
void Guitar::stretch(Str& st, int index) {
  const GuitarString& d = s_.str[index];
  double e = 0;
  for (int dir = 0; dir < 2; ++dir)
    for (int i = 0; i < st.n; ++i) e += double(st.w[dir][i]) * st.w[dir][i] * st.q[dir][i] * st.q[dir][i] + double(st.v[dir][i]) * st.v[dir][i];
  const double W = 0.5 * e / std::max(1e-9f, st.invMass);
  double to = s_.stretch[index] * W / (2 * st.len * d.tension * d.tension);
  if (!std::isfinite(to)) return;
  to = std::min(to, 0.5);
  if (to < 1e-5) to = 0;
  to -= s_.stretchTuned[index];
  const double rest = -s_.stretchTuned[index];
  if (std::fabs(to - st.dTT) < 1e-4 && !(to == rest && st.dTT != rest)) return;
  const double was = st.dTT;
  st.dTT = to;
  for (int i = 0; i < st.n; ++i) {
    const int k = i + 1;
    const double bk = 1 + d.B * k * k, r = std::sqrt((1 + to / bk) / (1 + was / bk));
    const float sq = float(std::sqrt(r)), isq = float(1 / std::sqrt(r));
    for (int dir = 0; dir < 2; ++dir) {
      const double w = st.w[dir][i], a = w * (r - 1) * dt_, a2 = a * a;
      const double cd = 1 - a2 * (0.5 - a2 / 24), sd = a * (1 - a2 / 6);
      const double c = st.cs[dir][i], sn = st.sn[dir][i];
      const double c1 = c * cd - sn * sd, s1 = sn * cd + c * sd, nrm = 1 / std::sqrt(c1 * c1 + s1 * s1);
      st.w[dir][i] = float(w * r);
      st.cs[dir][i] = float(c1 * nrm);
      st.sn[dir][i] = float(s1 * nrm);
      st.q[dir][i] *= isq;
      st.v[dir][i] *= sq;
    }
    st.slope[i] = float(st.slope[i] * (1 + to) / (1 + was));
  }
}

// The sliding fingertip (research/fretless_bass.md 3.3; bass_section.md 6.5): the outer winding's ridges pass under it,
// each a knock across the string along the board's plane (the helix turns the slide's friction sideways). The string
// feels it where the pad's front edge lies on it, `at` in front of the stopping point: there each mode's shape is
// sin(k pi at / len), small for the low modes and growing with k, so the squeak is mostly in the upper partials.
void Guitar::rub(int s, double rate, double amp, double at) {
  Str& st = str_[s];
  if (rate <= 0 || amp <= 0) { st.rubRate = 0; return; }
  st.rubRate = rate;
  st.rubAmp = amp;
  if (std::fabs(st.len - st.rubLen) > 1e-4 || at != st.rubAt) {
    st.rubLen = st.len;
    st.rubAt = at;
    float shape[kMaxModes];
    for (int k = 1; k <= kMaxModes; ++k) {
      const double a = k * kPi * 0.002 / st.len;  // (over the edge's 4 mm)
      shape[k - 1] = float((k % 2 ? 1 : -1) * std::sin(k * kPi * at / st.len) * (a > 1e-6 ? std::sin(a) / a : 1.0));
    }
    push(st, shape, st.pushR, 0.0);
  }
  st.active = true;
  asleep_ = false;
  quiet_ = 0;
}

// A knock: the pad rides up a ridge and drops into the next groove, one period of a sine over 0.15 ms (no net push); the
// ridges' spacing and the knocks' sizes a little uneven (+-15 %, +-30 %).
float Guitar::rubForce(Str& st) {
  if (st.rubRate > 0) {
    st.rubPhase += st.rubRate * dt_;
    if (st.rubPhase >= 1) {
      st.rubPhase -= 1 + 0.15 * rubRng_.sym();
      st.rubT = 0;
      st.rubSize = st.rubAmp * (1 + 0.3 * rubRng_.sym());
    }
  }
  if (st.rubT >= 1.5e-4) return 0;
  const double t = st.rubT;
  st.rubT += dt_;
  return float(st.rubSize * std::sin(2 * kPi * t / 1.5e-4));
}

// The board behind the finger (research/fretless_bass.md 2.1, 8.2): points 3 .. 36 mm behind it
// (the contact lies close to the finger: there the string is lowest), each where the string at
// rest clears the board by theta d + kappa d^2 / 2 (theta: its rise from the finger to the
// action over the board's end). Each mode's shape there, towards the board (as push() into the
// top: the two askew axes' parts). None on an open string (it ends on the nut, the board lies
// under its far end) or past the board's end.
void Guitar::placeBoard(int s) {
  Str& st = str_[s];
  boardN_[s] = 0;
  const double span = st.len - s_.boardEnd;
  if (!(st.fret > 0 || st.cents > 0) || span < 0.03) return;
  if (board_.empty()) board_.assign(size_t(kStrings) * kBoardPts * 2 * kMaxModes, 0.0f);
  static const double kAt[kBoardPts] = {0.003, 0.007, 0.013, 0.022, 0.036};
  const double theta = s_.boardAction / span;
  for (int p = 0; p < kBoardPts && kAt[p] < span; ++p) {
    const double d = kAt[p];
    float* a0 = &board_[((size_t(s) * kBoardPts + p) * 2) * kMaxModes];
    float* a1 = a0 + kMaxModes;
    double g = 0;
    for (int i = 0; i < kMaxModes; ++i) {
      const double ph = i < st.n ? std::sin((i + 1) * kPi * d / st.len) : 0.0;
      a0[i] = float(ph * st.ct[i]);
      a1[i] = float(-ph * st.st[i]);
      g += double(a0[i]) * a0[i] + double(a1[i]) * a1[i];
    }
    boardClear_[s][p] = float(theta * d + 0.5 * s_.boardRelief * d * d);
    // (The damper held to what one step can take: Bass's limit.)
    boardHold_[s][p] = float(std::min(1.0, 1.6 / (s_.boardC * dt_ * g * st.invMass)));
    boardN_[s] = p + 1;
  }
  boardLive_[s] = ~0u;
}

void Guitar::boardStep(Str& st, int s) {
  // Awake for 1.5 s after a stroke or a contact; within that, every 16 samples, only the points
  // the modes' swings (which, free, only fall) could reach.
  if (st.clock < 1e8 || st.pkOn || st.thOn) {
    boardClock_[s] = 0;
    boardLive_[s] = ~0u;
  }
  boardClock_[s] += dt_;
  if (!boardN_[s] || boardClock_[s] > 1.5) return;
  const int n = st.n, P = boardN_[s];
  if ((++boardTick_[s] & 15) == 0 && boardClock_[s] > 0.01) {
    alignas(64) float m0[kMaxModes], m1[kMaxModes];
    for (int i = 0; i < n; ++i) {
      m0[i] = std::sqrt(st.q[0][i] * st.q[0][i] + st.v[0][i] * st.v[0][i] / (st.w[0][i] * st.w[0][i]));
      m1[i] = std::sqrt(st.q[1][i] * st.q[1][i] + st.v[1][i] * st.v[1][i] / (st.w[1][i] * st.w[1][i]));
    }
    uint32_t live = 0;
    for (int p = 0; p < P; ++p) {
      const float* a0 = &board_[((size_t(s) * kBoardPts + p) * 2) * kMaxModes];
      const float* a1 = a0 + kMaxModes;
      float b = 0;
      for (int i = 0; i < n; ++i) b += std::fabs(a0[i]) * m0[i] + std::fabs(a1[i]) * m1[i];
      if (1.02f * b > boardClear_[s][p]) live |= 1u << p;
    }
    boardLive_[s] = live;
  }
  if (!boardLive_[s]) return;
  const float K = float(s_.boardK), C = float(s_.boardC), im = st.invMass * float(dt_);
  bool hit = false;
  for (int p = 0; p < P; ++p) {
    if (!(boardLive_[s] >> p & 1)) continue;
    const float* a0 = &board_[((size_t(s) * kBoardPts + p) * 2) * kMaxModes];
    const float* a1 = a0 + kMaxModes;
    float d = 0;
    for (int i = 0; i < n; ++i) d += a0[i] * st.q[0][i] + a1[i] * st.q[1][i];
    const float pen = d - boardClear_[s][p];
    if (pen <= 0) continue;
    // The board pushes back: its spring on how deep the string lies in it, its damper on how fast
    // it goes in (one-sided: it never pulls).
    float u = 0;
    for (int i = 0; i < n; ++i) u += a0[i] * st.v[0][i] + a1[i] * st.v[1][i];
    const float f = std::max(0.0f, boardHold_[s][p] * (K * pen + C * u));
    const float dv = -im * f;
    for (int i = 0; i < n; ++i) {
      st.v[0][i] += dv * a0[i];
      st.v[1][i] += dv * a1[i];
    }
    hit = true;
  }
  if (hit) {
    ++boardHits_[s];
    boardClock_[s] = 0;
  }
}

void Guitar::bend(int s, double cents) {
  Str& st = str_[s];
  if (std::fabs(cents - st.bend) < 0.05) return;
  st.bend = cents;
  tune(st, s, false);
}

// The nylon guitar's fingers (GuitarSpec::follow). PJ_NYLON_SMOOTH: each slip off the finger as three leaky integrators, each this
// part of the slip's length (0: a half cosine, whose spectrum has nulls: a few high partials stood out, others at every stroke).
// PJ_NYLON_LAND: how hard the landing fingertip brakes a string that still sounds (0: only the even 13 dB of its hold).
static const double kSmooth = knob("PJ_NYLON_SMOOTH", 0.14), kLand = knob("PJ_NYLON_LAND", 1.0);
void Guitar::pluck(int s, double depth, double fromBridge, double angle, double nail, int strum, double clack, const Touch* touch) {
  depth *= s_.give[s];  // (a slacker string than the spec's: wider for the same hand, gtrtune.h)
  Str& st = str_[s];
  st.plant = strum ? 0.0015 : kPlant_;
  st.flesh = strum == 2 ? 0.0038 : strum ? 0.0022 : kFlesh_;
  st.nailSlip = strum == 2 ? 0.0014 : strum ? 0.0008 : kNail_;
  // (What the stroke takes of what the string still sounded: a picking
  // finger stops it; the fingers' backs going down hardly touch it; the pad
  // coming up lies on it a moment and eats some.)
  st.hold = strum == 2 ? 200 : strum ? 25 : 300;
  st.wFlesh = strum == 2 ? 0.016 : strum ? 0.011 : 0.009;   // the pad going up; the fingers' backs going down
  st.wNail = strum == 2 ? 0.006 : strum ? 0.003 : 0.0015;   // the nail's face, not its edge
  if (touch) {
    st.plant *= touch->plant;
    st.flesh *= touch->slip;
    st.nailSlip *= touch->slip * touch->edge;
    st.wFlesh *= touch->pad;
    st.wNail *= touch->nail;
  }
  // (The string's own swing takes it off the soft pad: a release longer than the note's period has next to nothing at its
  // fundamental, a smooth 2.2 ms a null at 680 Hz, so a soft E5 was all body and no string, and six alike strokes 20 dB apart.)
  if (s_.follow > 0) st.flesh = std::min(st.flesh, s_.follow / st.f1);
  // (And off the nail's edge within a quarter of it: 0.5 ms at a mezzo-piano was half of A5's. PJ_NYLON_NAILFOLLOW, 0: not.)
  static const double kNailFollow = knob("PJ_NYLON_NAILFOLLOW", 0.25);
  if (s_.follow > 0 && kNailFollow > 0) st.nailSlip = std::min(st.nailSlip, kNailFollow / st.f1);
  st.landing = s_.follow > 0 && !strum;
  st.fromBridge = std::clamp(fromBridge, 0.02, 0.5 * st.len);
  // The force that holds the string that far aside there.
  st.force = s_.str[s].tension * depth * st.len / (st.fromBridge * (st.len - st.fromBridge));
  st.nail = std::clamp(nail, 0.0, 1.0);
  // (A strumming hand never knocks. A nail is curved: picking, the string
  // meets its hollow side and its edge, stiff as an arch; strumming, the
  // string meets its rounded back, which flexes and slides.)
  st.clack = strum ? 0 : std::clamp(clack, 0.0, 1.0);
  float shape[kMaxModes];
  shapeAt(st, shape, st.fromBridge, st.wFlesh);
  push(st, shape, st.pushF, angle);
  // Picking, the string lies in the nail's hollow side: the nail's curve
  // holds it sharply at two places a few millimetres apart. Strumming, it
  // meets the nail's rounded back: one broad, soft place.
  shapeAt(st, shape, st.fromBridge, st.wNail, strum ? 0 : 0.003);
  push(st, shape, st.pushN, angle);
  st.fbMode[0] = st.fbMode[1] = -1;  // (what held the note before lets go, as in the other strokes)
  st.holdN = 0;
  st.pkOn = false;
  st.thOn = false;
  st.clock = 0;
  st.dampRate = 0;
  st.active = true;
  asleep_ = false;
  quiet_ = 0;
}

void Guitar::pick(int s, double depth, double fromBridge, double angle, double rise, double width, double slip, double hold) {
  depth *= s_.give[s];  // (a slacker string than the spec's: wider for the same hand, gtrtune.h)
  Str& st = str_[s];
  // The pick's push: one narrow edge (0.8 mm) from first touch to the slip, no flesh; it hardly
  // stops the string as it passes (research/steel_guitar.md 4.1).
  st.plant = std::clamp(rise, 0.0003, 0.004);
  st.landing = false;
  st.flesh = 0;
  st.nailSlip = slip;
  st.hold = hold;
  st.fromBridge = std::clamp(fromBridge, 0.02, 0.5 * st.len);
  st.force = s_.str[s].tension * depth * st.len / (st.fromBridge * (st.len - st.fromBridge));
  st.nail = 1;
  st.clack = 0;
  float shape[kMaxModes];
  shapeAt(st, shape, st.fromBridge, width);
  push(st, shape, st.pushF, angle);
  if (s_.click > 0) st.clickT = 0;
  st.fbMode[0] = st.fbMode[1] = -1;
  st.holdN = 0;
  std::copy(&st.pushF[0][0], &st.pushF[0][0] + 2 * kMaxModes, &st.pushN[0][0]);
  st.pkOn = false;
  st.thOn = false;
  st.clock = 0;
  st.dampRate = 0;
  st.active = true;
  asleep_ = false;
  quiet_ = 0;
}

double Guitar::underPalm(double k, double at, double len) {
  // (Its mean over the hand's 12 mm, eight points.)
  double m = 0;
  for (int j = 0; j < 8; ++j) {
    const double y = std::max(0.0, at + 0.012 * ((j + 0.5) / 8 - 0.5));
    const double sn = std::sin(k * kPi * y / len);
    m += sn * sn / 8;
  }
  return m;
}

double Guitar::underFinger(double k, double at, double width, double len) {
  // (Its mean over the fingertip, eight points.)
  double m = 0;
  for (int j = 0; j < 8; ++j) {
    const double sn = std::sin(k * kPi * (at + width * ((j + 0.5) / 8 - 0.5)) / len);
    m += sn * sn / 8;
  }
  return m;
}

double Guitar::underPad(double k, double at, double width, double len) {
  // (A raised cosine of pressure over the pad, eleven points.)
  double m = 0, w = 0;
  for (int j = 0; j < 11; ++j) {
    const double u = (j + 0.5) / 11 - 0.5, p = 0.5 + 0.5 * std::cos(2 * kPi * u), sn = std::sin(k * kPi * (at + width * u) / len);
    m += p * sn * sn;
    w += p;
  }
  return m / w;
}

void Guitar::touchPad(int s, int n, double secs, double rate, double width, double off, double along, double roll) {
  touch(s, n, 0, 0);
  Str& st = str_[s];
  st.touchN = n > 1 && secs > 0 ? n : 0;
  st.touchLeft = secs;
  st.touchRate = rate;
  st.touchWidth = width;
  st.touchOff = off;
  st.touchPad = true;
  st.touchAlong = along;
  st.touchRoll = roll;
  tune(st, s, false);
}

void Guitar::touch(int s, int n, double secs, double rate, double width, double off) {
  Str& st = str_[s];
  st.touchPad = false;
  st.touchN = n > 1 && secs > 0 ? n : 0;
  st.touchLeft = secs;
  st.touchRate = rate;
  st.touchWidth = width;
  st.touchOff = off;
  tune(st, s, false);
}

void Guitar::mute(int s, double depth, double at) {
  Str& st = str_[s];
  depth = std::max(0.0, depth);
  if (depth == st.muteDepth && at == st.muteAt) return;
  st.muteDepth = depth;
  st.muteAt = at;
  tune(st, s, false);
}

double Guitar::modeAmp(int s, int k) const {
  const Str& st = str_[s];
  const int i = k - 1;
  if (i < 0 || i >= st.n) return 0;
  double e = 0;
  for (int d = 0; d < 2; ++d) e += double(st.v[d][i]) * st.v[d][i] + double(st.w[d][i] * st.q[d][i]) * (st.w[d][i] * st.q[d][i]);
  return std::sqrt(e);
}

void Guitar::sustain(int s, int k, int ref, double level, double rate, int slot) {
  Str& st = str_[s];
  slot = std::clamp(slot, 0, 1);
  if (k <= 0 || k > st.n) { st.fbMode[slot] = -1; return; }
  st.fbMode[slot] = k - 1;
  st.fbTarget[slot] = level * modeAmp(s, ref);
  st.fbRate[slot] = rate;
}

void Guitar::hold(int s, double hz, double level, double rate) {
  Str& st = str_[s];
  st.holdN = 0;
  if (level <= 0) return;
  for (int i = 0; i < st.n && st.w[0][i] < 2 * kPi * hz; ++i) {
    st.holdTarget[i] = float(level * modeAmp(s, i + 1));
    st.holdOwn[i] = float(-std::log(std::max(1e-9f, std::min(st.decay[0][i], st.decay[1][i]))) * fs_);
    st.holdN = i + 1;
  }
  st.holdRate = rate;
}

void Guitar::pluckPad(int s, double depth, double fromBridge, double angle, double width, double rise, double slip) {
  depth *= s_.give[s];  // (a slacker string than the spec's: wider for the same hand, gtrtune.h)
  Str& st = str_[s];
  st.landing = false;
  st.plant = std::clamp(rise, 0.0005, 0.01);
  st.flesh = std::clamp(slip, 0.0002, 0.006);
  st.nailSlip = 0.0001;
  st.hold = 250;  // (the finger takes the string: what it sounded dies under it)
  st.wFlesh = width;
  st.fromBridge = std::clamp(fromBridge, 0.02, 0.5 * st.len);
  st.force = s_.str[s].tension * depth * st.len / (st.fromBridge * (st.len - st.fromBridge));
  st.nail = 0;
  st.clack = 0;
  float shape[kMaxModes];
  shapeAt(st, shape, st.fromBridge, width);
  push(st, shape, st.pushF, angle);
  std::copy(&st.pushF[0][0], &st.pushF[0][0] + 2 * kMaxModes, &st.pushN[0][0]);
  st.fbMode[0] = st.fbMode[1] = -1;
  st.holdN = 0;
  st.pkOn = false;
  st.thOn = false;
  st.clock = 0;
  st.dampRate = 0;
  st.active = true;
  asleep_ = false;
  quiet_ = 0;
}

void Guitar::pickContact(int s, double depth, double fromBridge, double angle, double pushT, double slip, double stiffness,
                         double bendMax, double width) {
  depth *= s_.give[s];
  Str& st = str_[s];
  // The edge (0.8 mm) where it meets the string: the direction it pushes in is also the one it
  // feels the string's place in (a spring between the two: passive, whatever its numbers).
  st.fromBridge = std::clamp(fromBridge, 0.02, 0.5 * st.len);
  float shape[kMaxModes];
  shapeAt(st, shape, st.fromBridge, width);
  push(st, shape, st.pushF, angle);
  st.pkDepth = std::clamp(depth, 0.0, 0.01);
  st.pkPush = std::clamp(pushT, 0.0005, 0.03);
  st.pkSlipT = std::clamp(slip, 0.00005, 0.002);
  st.pkK = std::clamp(stiffness, 500.0, 50000.0);
  st.pkRelease = bendMax > 0 ? st.pkK * bendMax : 1e9;
  st.pkT = 0;
  st.pkF = 0;
  st.pkSlip = false;
  st.pkOn = true;
  st.thOn = false;
  st.clock = 1e9;  // (no finger)
  st.fbMode[0] = st.fbMode[1] = -1;
  st.holdN = 0;
  st.dampRate = 0;
  st.active = true;
  asleep_ = false;
  quiet_ = 0;
}

float Guitar::contact(Str& st, float& hold) {
  const double t = st.pkT;
  st.pkT += dt_;
  if (!st.pkSlip) {
    // The hand's place for the tip; the string's under the edge, along the stroke; the tip's
    // spring between them, pushing only.
    const double u = std::min(t / st.pkPush, 1.0);
    const double yp = st.pkDepth * (0.5 - 0.5 * std::cos(kPi * u));
    double ys = 0;
    for (int i = 0; i < st.n; ++i) ys += double(st.pushF[0][i]) * st.q[0][i] + double(st.pushF[1][i]) * st.q[1][i];
    const double f = std::max(0.0, st.pkK * (yp - ys));
    // (While it lies on the edge, the string's other motion is a little held: as pick()'s.)
    if (f > 0) hold = float(std::exp(-40 * dt_));
    if (u >= 1 || f >= st.pkRelease) {
      st.pkSlip = true;
      st.pkF = f;
      st.pkT = 0;
    }
    return float(f);
  }
  const double u = t / st.pkSlipT;
  if (u >= 1) {
    st.pkOn = false;
    return 0;
  }
  return float(st.pkF * (0.5 + 0.5 * std::cos(kPi * u)));
}

void Guitar::pop(int s, double depth, double fromBridge, double angle, double width, double rise, double slip) {
  pluckPad(s, depth, fromBridge, angle, width, rise, slip);
  str_[s].plant = std::clamp(rise, 0.0005, 0.03);
}

void Guitar::thump(int s, double speed, double fromBridge, double angle, double width, double mass, double stiffness, double lift,
                   double gap, double damping) {
  Str& st = str_[s];
  // (a negative place: that far from the stopped end, the fretting hand's)
  const double place = std::clamp(std::fabs(fromBridge), std::min(0.02, fromBridge < 0 ? 0.005 : 0.02), 0.5 * st.len);
  st.fromBridge = fromBridge < 0 ? st.len - place : place;
  float shape[kMaxModes];
  shapeAt(st, shape, st.fromBridge, width);
  push(st, shape, st.pushF, angle);
  std::copy(&st.pushF[0][0], &st.pushF[0][0] + 2 * kMaxModes, &st.pushN[0][0]);
  // (It starts `gap` short of where the string is now, along the stroke.)
  double ys = 0;
  for (int i = 0; i < st.n; ++i) ys += double(st.pushF[0][i]) * st.q[0][i] + double(st.pushF[1][i]) * st.q[1][i];
  st.thZ = ys - gap;
  st.thV = std::max(speed, 0.05);
  st.thT = 0;
  st.thTouch = -1;
  st.thM = std::max(mass, 1e-3);
  st.thK = std::max(stiffness, 100.0);
  st.thLift = lift;
  st.thC = std::max(damping, 0.0);
  st.thYs = ys;
  st.thOn = true;
  st.pkOn = false;
  st.clock = 1e9;
  st.fbMode[0] = st.fbMode[1] = -1;
  st.holdN = 0;
  st.dampRate = 0;
  st.active = true;
  asleep_ = false;
  quiet_ = 0;
}

float Guitar::thumbForce(Str& st, float& hold) {
  // The flesh between the thumb and the string under it (along the stroke): it only pushes. The
  // thumb a mass, explicit (the flesh against the string under 15 mm rings near 1-2 kHz: well
  // inside the step).
  double ys = 0;
  for (int i = 0; i < st.n; ++i) ys += double(st.pushF[0][i]) * st.q[0][i] + double(st.pushF[1][i]) * st.q[1][i];
  const double pen = st.thZ - ys;
  // (The flesh's loss, Hunt and Crossley's: the spring's force the more as it is pressed in
  // faster, the less as it comes out; nothing at first touch, so no knock of its own.)
  const double f = pen > 0 ? st.thK * pen * std::max(0.0, 1 + st.thC * (st.thV - (ys - st.thYs) * fs_)) : 0.0;
  st.thYs = ys;
  if (f > 0) {
    if (st.thTouch < 0) st.thTouch = st.thT;
    hold = float(std::exp(-150 * dt_));
  }
  const double lift = st.thTouch >= 0 && st.thT - st.thTouch > 0.002 ? st.thLift : 0.0;
  st.thV += dt_ * (-f / st.thM - lift);
  st.thZ += dt_ * st.thV;
  st.thT += dt_;
  if ((st.thTouch >= 0 && pen <= 0 && st.thV < 0) || st.thT > 0.1) st.thOn = false;
  return float(f);
}

int Guitar::fretHits(int s, uint32_t* which) {
  Str& st = str_[s];
  const int n = st.fretHits;
  if (which) *which = st.fretWhich;
  st.fretHits = 0;
  st.fretWhich = 0;
  return n;
}

double Guitar::energy(int s) const {
  const Str& st = str_[s];
  double e = 0;
  for (int d = 0; d < 2; ++d)
    for (int i = 0; i < st.n; ++i) e += double(st.w[d][i]) * st.w[d][i] * st.q[d][i] * st.q[d][i] + double(st.v[d][i]) * st.v[d][i];
  return 0.5 * e / std::max(1e-9f, st.invMass);
}

void Guitar::placeFrets(int s) {
  // The frets over the sounding string (above the stopping one), their clearance under the
  // string at rest (from the saddle to the stopping fret's crown, or to the nut), each mode's
  // shape there in the string's two askew directions (towards the board: as push() at pi/2).
  Str& st = str_[s];
  const int F = std::min(s_.frets, kMaxFrets);
  const double L = s_.scale, Hs = saddleH_[s];
  const double xf = st.fret > 0 ? L * std::exp2(-st.fret / 12.0) : L;
  // (The nut's height: from the open line through the first fret.)
  const double x1 = L * std::exp2(-1 / 12.0);
  const double nut = (s_.nutClear + crown_[s][1] - Hs * (1 - x1 / L)) / (x1 / L);
  const double hf = st.fret > 0 ? crown_[s][st.fret] : nut;
  st.fretFirst = st.fret + 1;
  st.fretCount = std::max(0, F - st.fret);
  for (int j = 0; j < st.fretCount; ++j) {
    const int q = st.fretFirst + j;
    const double x = L * std::exp2(-q / 12.0);
    const double y = Hs + (hf - Hs) * x / xf;
    fretClear_[s][j] = float(std::max(y - crown_[s][q], 2e-5));
    float* a0 = &fretA_[((size_t(s) * kMaxFrets + j) * 2) * kMaxModes];
    float* a1 = a0 + kMaxModes;
    const double u = 1 - x / st.len;
    for (int i = 0; i < kMaxModes; ++i) {
      // (a raised cosine of width w: its transform 1 / (1 - (a/pi)^2) sinc-like, a = k pi w / (2 len))
      const double a = (i + 1) * kPi * s_.fretWidth / (2 * st.len);
      const double sm = a < 1e-9 ? 1.0 : std::fabs(a - kPi) < 1e-6 ? 0.5 : std::sin(a) / a / (1 - a * a / (kPi * kPi));
      const double ph = i < st.n ? std::sin((i + 1) * kPi * u) * sm : 0.0;
      a0[i] = float(ph * st.ct[i]);
      a1[i] = float(-ph * st.st[i]);
    }
  }
  fretLive_[s] = ~0u;
  fretFull_[s] = true;
}

void Guitar::fretStep(Str& st, int s, float& y0, float& y1) {
  const int n = st.n;
  ++fretTick_[s];
  // The gate: while a stroke is on, or soon after a contact (which moves the energy between the
  // modes), every fret every sample; otherwise only the frets the string could reach with each
  // mode's swing (which, free, only falls), found again every 16 samples.
  const bool stroke = st.clock < 1e8 || st.pkOn || st.thOn;
  constexpr int kLo = 32;
  if (stroke) {
    st.fretIdle = 0;
    fretLive_[s] = ~0u;
    fretFull_[s] = true;
  } else if ((fretTick_[s] & 15) == 0) {
    uint32_t live = ~0u;
    fretFull_[s] = st.fretIdle <= 20 * dt_;
    if (!fretFull_[s]) {
      alignas(64) float m0[kMaxModes], m1[kMaxModes];
      for (int i = 0; i < n; ++i) {
        m0[i] = std::sqrt(st.q[0][i] * st.q[0][i] + st.v[0][i] * st.v[0][i] / (st.w[0][i] * st.w[0][i]));
        m1[i] = std::sqrt(st.q[1][i] * st.q[1][i] + st.v[1][i] * st.v[1][i] / (st.w[1][i] * st.w[1][i]));
      }
      live = 0;
      for (int j = 0; j < st.fretCount; ++j) {
        const float* a0 = &fretA_[((size_t(s) * kMaxFrets + j) * 2) * kMaxModes];
        const float* a1 = a0 + kMaxModes;
        float b = 0, t = 0;
        const int lo = std::min(n, kLo);
        for (int i = 0; i < lo; ++i) b += std::fabs(a0[i]) * m0[i] + std::fabs(a1[i]) * m1[i];
        for (int i = lo; i < n; ++i) t += std::fabs(a0[i]) * m0[i] + std::fabs(a1[i]) * m1[i];
        fretTail_[s][j] = 1.02f * t;
        if (1.02f * (b + t) > fretClear_[s][j]) live |= 1u << j;
      }
    }
    fretLive_[s] = live;
  }
  st.fretIdle += dt_;
  if (!fretLive_[s]) return;
  const bool elec = electric();
  for (int sweep = 0; sweep < 2; ++sweep) {
    bool hit = false;
    for (int j = 0; j < st.fretCount; ++j) {
      if (!(fretLive_[s] >> j & 1)) continue;
      const float* a0 = &fretA_[((size_t(s) * kMaxFrets + j) * 2) * kMaxModes];
      const float* a1 = a0 + kMaxModes;
      float d = 0;
      if (!fretFull_[s] && sweep == 0 && n > kLo) {
        // (The low modes first; the rest only if they could matter.)
        for (int i = 0; i < kLo; ++i) d += a0[i] * st.q[0][i] + a1[i] * st.q[1][i];
        if (d + fretTail_[s][j] <= fretClear_[s][j]) continue;
        for (int i = kLo; i < n; ++i) d += a0[i] * st.q[0][i] + a1[i] * st.q[1][i];
      } else {
        for (int i = 0; i < n; ++i) d += a0[i] * st.q[0][i] + a1[i] * st.q[1][i];
      }
      const float p = d - fretClear_[s][j];
      if (p <= 0) continue;
      // The crown turns it back: its speed into the crown (u, along the crown's shape a in the
      // modes) reflected, fretBounce of it given back; the modes' masses alike, so a reflection
      // of v along a keeps the kinetic energy (1) or takes what goes (< 1). What has gone deeper
      // than 0.01 mm is put back on the crown, by the least stretch (the shift along a / w^2:
      // mostly the low modes; it only lowers the potential energy, the string being pressed
      // into the crown).
      float u = 0, aa = 0, ab = 0;
      for (int i = 0; i < n; ++i) {
        u += a0[i] * st.v[0][i] + a1[i] * st.v[1][i];
        aa += a0[i] * a0[i] + a1[i] * a1[i];
        ab += a0[i] * a0[i] / (st.w[0][i] * st.w[0][i]) + a1[i] * a1[i] / (st.w[1][i] * st.w[1][i]);
      }
      const float dv = u > 0 && aa > 0 ? -(1 + float(s_.fretBounce)) * u / aa : 0.0f;
      const float dx = p > 1e-5f && ab > 0 ? -(p - 1e-5f) / ab : 0.0f;
      float dy0 = 0, dy1 = 0;
      for (int i = 0; i < n; ++i) {
        const float dq0 = dx * a0[i] / (st.w[0][i] * st.w[0][i]), dq1 = dx * a1[i] / (st.w[1][i] * st.w[1][i]);
        st.q[0][i] += dq0;
        st.q[1][i] += dq1;
        st.v[0][i] += dv * a0[i];
        st.v[1][i] += dv * a1[i];
        if (elec) {
          dy0 += st.ear[0][0][i] * dq0 + st.ear[0][1][i] * dq1;
          dy1 += st.ear[1][0][i] * dq0 + st.ear[1][1][i] * dq1;
        }
      }
      y0 += dy0;
      y1 += dy1;
      hit = true;
      if (sweep == 0) {
        ++st.fretHits;
        st.fretWhich |= 1u << std::min(st.fretFirst + j, 31);
      }
    }
    if (!hit) break;
    st.fretIdle = 0;
    fretFull_[s] = true;
  }
}

void Guitar::damp(int s, double rate) {
  if (rate > 0) { str_[s].fbMode[0] = str_[s].fbMode[1] = -1; str_[s].holdN = 0; } str_[s].dampRate = rate; }

void Guitar::reset() {
  for (Str& st : str_) {
    for (int d = 0; d < 2; ++d) { std::fill(st.q[d], st.q[d] + kMaxModes, 0.0f); std::fill(st.v[d], st.v[d] + kMaxModes, 0.0f); }
    // (still: at rest, as tuned; the fingers that lay on it off, and their losses with them)
    const int i = int(&st - str_);
    const double rest = s_.stretch[i] > 0 ? -s_.stretchTuned[i] : 0;
    const bool stale = st.dTT != rest || st.touchN || st.restN;
    st.dTT = rest;
    st.touchN = st.restN = 0;
    if (stale) tune(st, i, false);
    st.clock = 1e9;
    st.clickT = 1e9;
    st.pkOn = false;
    st.thOn = false;
    st.fbMode[0] = st.fbMode[1] = -1;
    st.holdN = 0;
    st.rubRate = 0;
    st.rubT = 1e9;
    st.active = false;
  }
  for (int i = 0; i < kStrings; ++i)
    for (int p = 0; p < 2; ++p)
      if (s_.select[p] >= 0 && s_.select[p] < int(s_.pickups.size())) str_[i].flux[p] = field(s_.select[p], s_.pickups[s_.select[p]].gap[i]);
  for (Body& b : body_) b.x = b.v = 0;
  bridgeV_ = bridgeVz_ = 0;
  side_ = acoustic_ = 0;
  clickX1_ = clickX2_ = clickY1_ = clickY2_ = 0;
  bodyClick_ = 0;
  tapAt_ = 1e9;
  quiet_ = 0;
  asleep_ = true;
}

// (kArch: the archtop's path, its pickup moving with the top and its sound kept; the other
// guitars run the same code without it.)
template <bool kArch>
float Guitar::run() {
  if (asleep_) {
    side_ = 0;
    if constexpr (kArch) acoustic_ = 0;
    return 0;
  }
  const float dt = float(dt_);
  // The strings' pull on the bridge: towards the top, and along it.
  float fy = 0, fz = 0;
  for (Str& st : str_) {
    if (!st.active) continue;
    float a = 0, b = 0;
    // (Each mode's two axes askew: their swings' parts towards the top and along it.)
    for (int i = 0; i < st.n; ++i) {
      a += st.slope[i] * (st.ct[i] * st.q[0][i] - st.st[i] * st.q[1][i]);
      b += st.slope[i] * (st.st[i] * st.q[0][i] + st.ct[i] * st.q[1][i]);
    }
    fy -= a;
    fz -= b;
  }
  if (bodyClick_ != 0) {  // (tests, Guitar::bodyClick: one step's force; PJ_BODY_OUT's fy sees it)
    fy += bodyClick_ / dt;
    bodyClick_ = 0;
  }
  if (tapAt_ < tapT_) {  // (Guitar::tap: the half sine's force, its integral the impulse)
    fy += float(tapImp_ * kPi / (2 * tapT_) * std::sin(kPi * tapAt_ / tapT_));
    tapAt_ += dt_;
  }
  // The body under the bridge: each resonance takes its own mix of the two
  // pulls, and moves the bridge its own way.
  float bv = 0, bz = 0, out = 0, sd = 0;
  for (Body& b : body_) {
    const float v = b.v + dt * (fy + b.along * fz) * b.invMass, x = b.x;
    b.x = b.a11 * x + b.a12 * v;
    const float vn = b.a21 * x + b.a22 * v;
    out += b.rad * (vn - b.v);
    sd += b.side * (vn - b.v);
    b.v = vn;
    bv += vn;
    bz += b.along * vn;
  }
  const float ab = (bv - bridgeV_) * float(fs_), az = (bz - bridgeVz_) * float(fs_);  // the bridge's acceleration, both ways
  bridgeV_ = bv;
  bridgeVz_ = bz;
  // The strings.
  bool any = false;
  const bool elec = electric();
  double emf[2] = {};
  // A pickup mounted in the top (the archtop): where the top has carried it (m, towards the
  // strings), the same under all six; a string at rest is heard coming nearer too.
  const bool mounted = kArch && elec && s_.mount != 0;
  double zMic = 0;
  if (mounted)
    for (const Body& b : body_) zMic += double(b.mic) * b.x;
  for (Str& st : str_) {
    if (st.active && (++st.stretchTick & 15) == 0 && s_.stretch[&st - str_] > 0) stretch(st, int(&st - str_));
    if (!st.active) {
      if (mounted) {
        const int idx = int(&st - str_);
        for (int p = 0; p < 2; ++p) {
          const int sel = s_.select[p];
          if (sel < 0) continue;
          const double f = field(sel, s_.pickups[sel].gap[idx] - zMic);
          emf[p] += s_.pickups[sel].volts * s_.steel[idx] * (f - st.flux[p]) * fs_ / fieldSlope_[p][idx];
          st.flux[p] = f;
        }
      }
      continue;
    }
    // The finger: it takes the string (what the string still sounded dies
    // under it), pulls, and lets go: off the flesh, then off the nail.
    // (fF: what the flesh holds of the string; fN: what the nail's edge holds.)
    float fF = 0, fN = 0, hold = 1;
    if (st.clock < 1e8) {
      const double t = st.clock;
      st.clock += dt_;
      const double fleshEnd = st.plant + st.flesh * (1 - 0.6 * st.nail), nailEnd = fleshEnd + st.nailSlip;
      if (t < st.plant) {
        fF = float(st.force * (0.5 - 0.5 * std::cos(kPi * t / st.plant)));
        hold = float(std::exp(-st.hold * dt_));
        // The nail's knock as it meets the string: against the pull, 0.6 ms.
        if (st.clack > 0 && t < 0.0006) fN = float(-1.6 * st.clack * st.force * std::sin(kPi * t / 0.0006));
      } else if (kSmooth > 0 && s_.follow > 0 && st.flesh > 0) {
        // Three leaky integrators in a row for each slip, as long (10 to 90 %) as the half cosine: no nulls in its spectrum.
        auto gone = [](double x) { return x <= 0 ? 0.0 : 1 - std::exp(-x) * (1 + x * (1 + 0.5 * x)); };
        const double a = gone((t - st.plant) / (kSmooth * (fleshEnd - st.plant))), b = gone((t - fleshEnd) / (kSmooth * st.nailSlip));
        fF = float(st.force * (1 - a));
        fN = float(st.force * st.nail * a * (1 - b));
        hold = float(std::exp(-0.4 * st.hold * (1 - a) * dt_));
        if (t > nailEnd && (t - st.plant) > 16 * kSmooth * (fleshEnd - st.plant) && (t - fleshEnd) > 16 * kSmooth * st.nailSlip) st.clock = 1e9;
      } else if (t < fleshEnd) {
        // The flesh gives way: the string comes to lie on the nail's edge alone.
        const double u = 0.5 - 0.5 * std::cos(kPi * (t - st.plant) / (fleshEnd - st.plant));
        fF = float(st.force * (1 - st.nail) * (1 - u) + st.force * st.nail * (1 - u));
        fN = float(st.force * st.nail * u);
        hold = float(std::exp(-0.4 * st.hold * (1 - u) * dt_));
      } else if (t < nailEnd) {
        const double u = (t - fleshEnd) / st.nailSlip;
        fN = float(st.force * st.nail * (0.5 + 0.5 * std::cos(kPi * u)));
      } else {
        st.clock = 1e9;
      }
    }
    if (st.touchN > 1 && (st.touchLeft -= dt_) <= 0) {
      // The harmonic's fingertip lifts: its hold halved every 6 ms (a sudden release would set
      // free what the bridge forces the touched modes to).
      st.touchRate *= 0.5;
      if (st.touchPad) st.touchOff += st.touchRoll;
      st.touchLeft = 0.006;
      if (st.touchRate < 2) st.touchN = 0;
      tune(st, int(&st - str_), false);
    }
    if (st.pkOn) fF = contact(st, hold);  // (a held pick: its force through pushF)
    if (st.thOn) fF = thumbForce(st, hold);  // (a thumb: the same)
    const float im = st.invMass * dt;
    const float lay = st.dampRate > 0 ? float(std::exp(-st.dampRate * dt_)) : 1.0f;
    const float keep = hold * lay;
    float e = 0, y0 = 0, y1 = 0;
    auto modes = [&](auto ears) {
      constexpr bool kEars = decltype(ears)::value;
      const int n = st.n;
      for (int i = 0; i < n; ++i) {
        // Towards the top.
        const float bIn = st.bridgeIn[i] * dt;
        float v = st.v[0][i] + im * (fF * st.pushF[0][i] + fN * st.pushN[0][i]) + bIn * (st.ct[i] * ab + st.st[i] * az), q = st.q[0][i];
        float qn = st.cs[0][i] * q + st.sn[0][i] / st.w[0][i] * v, vn = -st.sn[0][i] * st.w[0][i] * q + st.cs[0][i] * v;
        const float q0 = qn * st.decay[0][i] * keep;
        st.q[0][i] = q0;
        st.v[0][i] = vn * st.decay[0][i] * keep;
        // Along it.
        v = st.v[1][i] + im * (fF * st.pushF[1][i] + fN * st.pushN[1][i]) + bIn * (st.ct[i] * az - st.st[i] * ab);
        q = st.q[1][i];
        qn = st.cs[1][i] * q + st.sn[1][i] / st.w[1][i] * v;
        vn = -st.sn[1][i] * st.w[1][i] * q + st.cs[1][i] * v;
        const float q1 = qn * st.decay[1][i] * keep;
        st.q[1][i] = q1;
        st.v[1][i] = vn * st.decay[1][i] * keep;
        e += st.v[0][i] * st.v[0][i] + st.v[1][i] * st.v[1][i];
        if constexpr (kEars) {
          y0 += st.ear[0][0][i] * q0 + st.ear[0][1][i] * q1;
          y1 += st.ear[1][0][i] * q0 + st.ear[1][1][i] * q1;
        }
      }
    };
    if (elec) modes(std::true_type{}); else modes(std::false_type{});
    if (__builtin_expect(st.rubRate > 0 || st.rubT < 1.5e-4, 0)) {
      // (The sliding fingertip's knock, into the modes' motion for the next sample.)
      const float f = im * rubForce(st);
      if (f != 0)
        for (int i = 0; i < st.n; ++i) { st.v[0][i] += f * st.pushR[0][i]; st.v[1][i] += f * st.pushR[1][i]; }
    }
    if (st.landing && st.clock < st.plant && kLand > 0) {
      // The fingertip lands on a string that may still sound: it brakes its motion (not the bend it pulls it into), the high
      // partials the most; eased in and out (let go at once, the brake was a tick of its own over 6 kHz).
      const float g = float(kLand * dt_ * (1 - std::cos(2 * kPi * st.clock / st.plant)));
      for (int i = 0; i < st.n; ++i) {
        const float k = 1 / (1 + g * (600 + 0.25f * st.w[0][i]));
        st.v[0][i] *= k;
        st.v[1][i] *= k;
      }
    }
    if (s_.fretContact) fretStep(st, int(&st - str_), y0, y1);
    if (s_.board) boardStep(st, int(&st - str_));
    for (int i = 0; i < st.holdN; ++i) {
      // Feedback: the low modes held where they were.
      if (i == st.fbMode[0] || i == st.fbMode[1]) continue;
      double a = 0;
      for (int d = 0; d < 2; ++d) a += double(st.v[d][i]) * st.v[d][i] + double(st.w[d][i] * st.q[d][i]) * (st.w[d][i] * st.q[d][i]);
      const double g = st.holdOwn[i] + st.holdRate * std::clamp(1 - std::sqrt(a) / std::max(double(st.holdTarget[i]), 1e-12), -1.0, 1.0);
      const float f = float(1 + g * dt_);
      for (int d = 0; d < 2; ++d) { st.q[d][i] *= f; st.v[d][i] *= f; }
    }
    for (int slot = 0; slot < 2; ++slot) {
      // Feedback: a held mode given back what it loses, towards its level (and no further).
      const int i = st.fbMode[slot];
      if (i < 0 || (slot == 1 && i == st.fbMode[0])) continue;
      double a = 0;
      for (int d = 0; d < 2; ++d) a += double(st.v[d][i]) * st.v[d][i] + double(st.w[d][i] * st.q[d][i]) * (st.w[d][i] * st.q[d][i]);
      a = std::sqrt(a);
      // (Its own loss made good, and more or less as it lies under or over its level.)
      const double own = -std::log(std::max(1e-9f, std::min(st.decay[0][i], st.decay[1][i]))) * fs_;
      const double g = own + st.fbRate[slot] * std::clamp(1 - a / std::max(st.fbTarget[slot], 1e-12), -1.0, 1.0);
      const float f = float(1 + g * dt_);
      for (int d = 0; d < 2; ++d) { st.q[d][i] *= f; st.v[d][i] *= f; }
    }
    if (elec) {
      // The pickups: the flux through each coil follows the string's distance from its magnet;
      // its change is the EMF.
      const int idx = int(&st - str_);
      const float y[2] = {y0, y1};
      for (int p = 0; p < 2; ++p) {
        const int sel = s_.select[p];
        if (sel < 0) continue;
        const GuitarSpec::Pickup& pu = s_.pickups[sel];
        const double f = mounted ? field(sel, pu.gap[idx] - y[p] - zMic) : field(sel, pu.gap[idx] - y[p]);
        emf[p] += pu.volts * s_.steel[idx] * (f - st.flux[p]) * fs_ / fieldSlope_[p][idx];
        st.flux[p] = f;
      }
    }
    if (e < 1e-14f && st.clock > 1e8 && !st.pkOn && !st.thOn && std::fabs(ab) <= 1e-4f) {
      st.active = false;
      for (int d = 0; d < 2; ++d) { std::fill(st.q[d], st.q[d] + kMaxModes, 0.0f); std::fill(st.v[d], st.v[d] + kMaxModes, 0.0f); }
      if (elec)
        for (int p = 0; p < 2; ++p)
          if (s_.select[p] >= 0) st.flux[p] = field(s_.select[p], s_.pickups[s_.select[p]].gap[&st - str_]);
    } else {
      any = true;
    }
  }
  // The other strings ring along: woken by the bridge.
  if (std::fabs(ab) > 1e-4f)
    for (int i = 0; i < s_.strings; ++i) str_[i].active = true;
  out *= float(fs_);
  side_ = sd * float(fs_);
  // (PJ_BODY_OUT, src/knob.h: the strings' pull towards the top instead, as the body is driven by it; the pick's
  // own click, not through the body, added as before.)
  const float bodySound = out;  // (the sleep's test reads the body as it is)
  if (bodyOut() && !elec) {
    out = kBodyOutScale * fy;
    side_ = 0;
  }
  if (s_.click > 0) {
    // The pick's own sound: a burst of noise as the string leaves the edge, 0.6 ms on a plain
    // string; on a wound one the edge rattles over the wrap first (at ~3 kHz, 1.5 ms).
    float drive = 0;
    for (int i = 0; i < s_.strings; ++i) {
      Str& st = str_[i];
      if (st.clickT > 1e8) continue;
      const bool wound = i < s_.wound;
      const double t = st.clickT - st.plant + (wound ? 0.0015 : 0.0003), len = wound ? 0.0023 : 0.0009;
      st.clickT += dt_;
      if (t < 0) continue;
      if (t >= len) { st.clickT = 1e9; continue; }
      const double noise = clickRng_.sym();
      const double env = std::sin(kPi * t / len);
      drive += float(st.force * env * env * noise * (wound ? 0.6 + 0.4 * std::cos(2 * kPi * 3000 * t) : 1.0));
    }
    const float y = clickB0_ * (drive - clickX2_) - clickA1_ * clickY1_ - clickA2_ * clickY2_;
    clickX2_ = clickX1_;
    clickX1_ = drive;
    clickY2_ = clickY1_;
    clickY1_ = y;
    out += float(s_.click) * y;
    side_ += 0.3f * float(s_.click) * y;
  }
  if constexpr (kArch) acoustic_ = out;
  if (elec) {
    // Two pickups together: two sources in parallel, their mean.
    out = float(s_.select[1] >= 0 ? 0.5 * (emf[0] + emf[1]) : emf[0]);
    side_ = 0;
  }
  if (!std::isfinite(out)) { reset(); ++nanResets_; return 0; }  // (early: before the amp, the side, the room)
  if (!any && std::fabs(bodyOut() && !elec ? bodySound : out) < 1e-7f) {
    if (++quiet_ > int(0.2 * fs_)) asleep_ = true;
  } else {
    quiet_ = 0;
  }
  return out;
}

float Guitar::sample() { return arch_ ? run<true>() : run<false>(); }

}  // namespace pajupilli
