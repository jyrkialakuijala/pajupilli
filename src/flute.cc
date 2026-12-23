#include "flute.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "knob.h"
#include "rng.h"
#include "songclock.h"
#include "vmath.h"

namespace pajupilli {
namespace {

constexpr double kRho = Bore::kRho, kC = Bore::kC;
// The concert flute; the other instruments are resized from it.
constexpr double kCork = 0.0175;     // cork face to embouchure centre (m)
constexpr double kPiccJoint = 75.0;  // the piccolo's head joint: embouchure to the body (mm; the flute's 150 halved)
constexpr double kEmbLong = 11.6e-3; // embouchure hole along the bore axis (m)
constexpr double kEmbRin = 6.4e-3;   // undercut: equivalent radius at the bore (m)
constexpr double kEmbChimney = 4.3e-3;
constexpr double kHoleT = 1.9e-3;    // tube wall + drawn chimney, every tone hole
constexpr double kTongueArea = 50e-6;   // tongue valve fully open (m^2)
constexpr double kMouthVol = 60e-6;     // mouth cavity (m^3)
constexpr double kAirwayR = 2e5;        // lungs to mouth (Pa s / m^3)
constexpr double kChannel = 3e-3;       // lip channel length, jet inertia (m)

// Concert flute bore diameter (mm) at e mm from the embouchure centre (Pearl PF-661).
double fluteBore(double e) {
  double d;
  if (e < 0) d = 16.8 + (17.07 - 16.8) * (e + 17.5) / 17.5;
  else if (e < 113.5) d = 17.07 + (18.8 - 17.07) * e / 113.5;
  else if (e < 150.5) d = 18.8;
  else if (e < 154.5) d = 19.8;  // the head joint socket
  else d = 19.0;
  return d;
}

// Tone holes, Pearl PF-661 [Dickens]: x from the embouchure centre (mm),
// diameter, key opening, key cup diameter (mm), French perforation.
// and whether a spring holds the key closed (the trill keys, G# and Eb).
struct HoleSpec { double x, d, padH, cup; bool perf; bool sprung = false; };
constexpr HoleSpec kSpec[kHoles] = {
    {200.7, 7.4, 1.6, 13, false, true},  // 1  D#6 trill
    {218.0, 7.8, 1.6, 13, false, true},  // 2  D6 trill
    {234.4, 7.0, 1.9, 13, false},   // 3  C#5 / register vent
    {266.9, 13.2, 2.6, 19, false},  // 4  C5 (thumb)
    {286.1, 13.2, 2.2, 19, false},  // 5  B4
    {307.1, 13.2, 2.5, 19, true},   // 6  Bb4 (LH2)
    {330.3, 13.2, 2.4, 19, true},   // 7  A4 (LH3)
    {352.0, 13.4, 2.4, 19, false, true},  // 8  G#4 (G# key, normally closed)
    {352.5, 13.4, 2.5, 19, false},  // 9  G#4 duplicate
    {376.9, 14.2, 2.1, 19, false},  // 10 G4
    {402.6, 14.2, 2.3, 19, true},   // 11 F#4 (RH1)
    {429.9, 14.2, 2.5, 19, true},   // 12 F4 (RH2)
    {458.7, 14.2, 2.4, 19, true},   // 13 E4 (RH3)
    {490.3, 15.4, 2.8, 20.6, false, true},// 14 D#4 (Eb key, normally closed)
    {524.3, 15.4, 2.8, 20.6, false},// 15 D4
    {557.3, 15.4, 2.8, 20.6, false},// 16 C#4
    {592.3, 15.4, 2.8, 20.6, false},// 17 C4 (B foot only; the B key closes it)
};

}  // namespace

double Flute::boreDiameter(double x) const {
  // The piccolo's own bore (PJ_PICC_CONE, 1): a cylindrical head and a body narrowing to the foot, as
  // the modern (Boehm conical) piccolo has, not the flute's tapered head on a cylinder resized. Head
  // PJ_PICC_HEAD mm wide (10.4, the resized body's) to the joint; the body from there to the open end
  // PJ_PICC_END mm (8.4: some 20 %, as the books give it; no maker's figures found). 0: the flute's
  // bore x0.55, as before 2026-12-04.
  if (picc_) {
    const double e = (x - cork_) * 1e3;             // mm from the embouchure
    const double joint = kPiccJoint, end = footEndMm_;
    if (e <= joint) return piccHead_ * 1e-3;
    return 1e-3 * (piccHead_ + (piccEnd_ - piccHead_) * std::min(1.0, (e - joint) / std::max(1.0, end - joint)));
  }
  return inst_.bore * 1e-3 * fluteBore((x - cork_) / inst_.scale * 1e3);
}

Flute::Flute(const Instrument& inst) : Tube(inst) {
  {  // noise filters (set at 48 kHz) for this rate
    const double r = 48000 / fs_;
    noiseA_ = 1 - fastPow(1 - 0.55, r);
    noiseHpA_ = 1 - fastPow(1 - 0.026, r);
    glotA_ = 1 - fastPow(1 - 0.35, r);
  }
  kJetSign_ = knob("PJ_JET_SIGN", 1);
  kEtaSign_ = knob("PJ_ETA_SIGN", 1);
  kEmbLen_ = knob("PJ_EMB_LEN", 2) * 1e-3 * inst.emb;
  kAlpha_ = knob("PJ_ALPHA", 0.3);
  // (the jet's waves run at a share of its speed: 0 or less would divide by zero in the delays below, and the jet's
  // state stayed not a number from then on)
  const auto share = [](const char* name, double def) {
    const double v = knob(name, def);
    if (v >= 0.01 && v <= 2) return v;
    static std::atomic<int> said{0};
    if (said.fetch_add(1) < 2) std::fprintf(stderr, "%s=%g: a share of the jet's speed, 0.01 .. 2: the default %g used\n", name, v, def);
    return def;
  };
  kConv_ = share("PJ_CONV", 0.175);
  kNoiseGain_ = knob("PJ_NOISE", 0.3);
  kJetModel_ = int(knob("PJ_JETMODEL", 1));
  kRel_ = knob("PJ_REL", 0);
  kXiHp_ = knob("PJ_XIHP", 100);
  kVortex_ = knob("PJ_VORTEX", 1);
  kJetDisp_ = int(knob("PJ_JETDISP", 1));
  kCpHi_ = share("PJ_CPHI", 0.45);
  {  // the all-pass's share of the delay at the reference (see sample())
    const double phi = M_PI * (1 - std::min(0.95, kConv_ / kCpHi_));
    const double x = std::tan(0.5 * phi);   // w T at the reference: 2 atan(w T) = phi
    kDispT_ = x / (M_PI * kConv_);          // T = kDispT W / Uj
  }
  kAgc_ = knob("PJ_AGC", 2);  // swing limit, in jet widths
  agcA_ = 1 - std::exp(-1 / (knob("PJ_AGCT", 4) * 1e-3 * fs_));
  kTurbIn_ = knob("PJ_TURBIN", 4);  // jet turbulence gain (it now passes the jet's low-pass)
  kEdge_ = knob("PJ_EDGE", 4) * inst.noise;  // direct edge hiss (x the instrument's breath noise)
  // Piccolo breath noise and middle-octave purity (OrchestraReview Flute/Clarinet #9): at the
  // piccolo's fast jet speeds, edge hiss (~Uj^3) and jet turbulence ran ~8 dB high in the upper
  // two octaves; PJ_PICC_NOISE=1 / PJ_PICC_TURB=1 restore prior piccolo noise bit-for-bit.
  if (std::strcmp(inst.name, "piccolo") == 0) {
    kEdge_ *= knob("PJ_PICC_NOISE", 0.4);
    kTurbIn_ *= knob("PJ_PICC_TURB", 0.6);
  }
  // Ceramic ocarina breath-hiss purity (OrchestraReview Saxophones & World Flutes #11): blown at
  // high pressure, the ocarina's edge hiss (~Uj^3) stood ~15-20 dB below the tone; PJ_OCARINA_PURE=1
  // lowers >4 kHz edge hiss and turbulence ~12 dB for a cleaner ceramic vessel tone (0: as before).
  if (std::strcmp(inst.family, "ocarina") == 0 && knob("PJ_OCARINA_PURE", 1) > 0) {
    kEdge_ *= knob("PJ_OCARINA_NOISE", 0.25);
    kTurbIn_ *= knob("PJ_OCARINA_TURB", 0.45);
  }
  kSpread_ = knob("PJ_SPREAD", 0.1);
  kJetLp_ = knob("PJ_JETLP", 2);
  kEtaMax_ = knob("PJ_ETAMAX", 3) * 1e-3 * inst.emb;  // a hard limit for safety (PJ_AGC limits the swing)
  kEmbR_ = knob("PJ_EMBR", 0.01);
  kGlotNoise_ = knob("PJ_GLOTNOISE", 0.5);
  // A stopped pipe (pan flute) aims the jet itself (Fletcher 2005, research/panflute.md §1):
  // PJ_PAN_AERO 1 on; PJ_PAN_AIM the share of the player's own aim kept on top (0.25).
  kPanAero_ = knob("PJ_PAN_AERO", 1);
  kPanAim_ = knob("PJ_PAN_AIM", 0.25);
  kGlass_ = glassSilent ? 0 : knob("PJ_GLASS", 1);
  kGlassHeard_ = std::pow(10, knob("PJ_GLASS_DB", 38) / 20);
  kGlassH_ = knobFrom("PJ_GLASS_H", 1, 0, true, "a thickness");  // (no glass: PJ_GLASS=0)
  kGlassQ_ = knobFrom("PJ_GLASS_Q", 1, 0, true, "a resonance's Q");
  kGlassHand_ = knob("PJ_GLASS_HAND", 1);
  kGlassTune_ = knob("PJ_GLASS_TUNE", 0);
  kGlassKey_ = knob("PJ_GLASS_KEY", 1);
  glassUpA_ = 1 - std::exp(-1 / (1e-3 * fs_));
  glassDownA_ = 1 - std::exp(-1 / (0.1 * fs_));
  if (inst.design) {
    buildDesign();
  } else {
    // The alto's cork further from the embouchure than the flute's scaled (x1.5): with the flute's its
    // third octave's resonances stood 35-60 c over its second's, its D#6 and E6 (written) calibrated +19
    // and +38 c and the notes above +30..+60 at the lips' limit; with it every note to written A6 within
    // 2 c (its E6 on its own fingering, src/instruments.cc), the second octave's lips ~1 mm more open.
    // 2026-12-03, PJ_ALTO_CORK (1: as before). The bass flute the same way (PJ_BASS_CORK, 1): x1.7 puts
    // written D#6..A6 within 5 c but its D6 (the vented fingering), already 9 dB under its neighbours,
    // falls 20 dB under (the calibration finds it in tune near its threshold) and its C6's lips reach
    // their limit; not until the calibration weighs a setting's level.
    double corkX = 1;
    if (std::strcmp(inst.name, "alto") == 0) corkX = knob("PJ_ALTO_CORK", 1.5);
    else if (std::strcmp(inst.name, "bass") == 0) corkX = knob("PJ_BASS_CORK", 1);
    cork_ = kCork * inst.scale * corkX;
    head_ = knob("PJ_HEAD", inst.head) * 1e-3;
    foot_ = knob("PJ_FOOT", inst.foot) * 1e-3 * inst.scale - head_;
    picc_ = std::strcmp(inst.name, "piccolo") == 0 && knob("PJ_PICC_CONE", 1) > 0;
    piccHead_ = knob("PJ_PICC_HEAD", 10.4);
    piccEnd_ = knob("PJ_PICC_END", 8.4);
    footEndMm_ = foot_ * 1e3;
    embLong_ = kEmbLong * inst.emb;
    embRin_ = kEmbRin * inst.emb;
    embChimney_ = kEmbChimney * inst.emb;
    // Flute headjoint riser/undercut voicing (PJ_FLUTE_HEAD: modern or default, wood or grenadilla, soldered or french;
    // OrchestraReview Flute/Clarinet p.608): wood deepens the chimney, softens undercut/turbulence
    // and warms >2.2 kHz; soldered uses a crisp shallower riser with brighter projection.
    if (std::strcmp(inst.family, "flute") == 0) {
      const char* hd = std::getenv("PJ_FLUTE_HEAD");
      if (hd && (std::strcmp(hd, "wood") == 0 || std::strcmp(hd, "grenadilla") == 0)) {
        embChimney_ *= 1.25;
        embRin_ *= 1.04;
        kEdge_ *= 0.80;
        kTurbIn_ *= 0.88;
        headColDb_ = -2.8;
      } else if (hd && (std::strcmp(hd, "soldered") == 0 || std::strcmp(hd, "french") == 0)) {
        embChimney_ *= 0.90;
        embRin_ *= 0.97;
        headColDb_ = 2.2;
      } else if (hd && *hd && std::strcmp(hd, "modern") != 0 && std::strcmp(hd, "default") != 0) {
        static std::atomic<bool> said{false};  // (once, not for every voice)
        if (!said.exchange(true))
          std::fprintf(stderr, "PJ_FLUTE_HEAD=%s: not modern (default), wood (grenadilla) or soldered (french): the modern head used\n", hd);
      }
    }
    holeT_ = kHoleT * inst.bore;
    channel_ = kChannel;
    embA_ = 0.5 * boreDiameter(cork_);
    setGeometry([this](double x) { return boreDiameter(x); }, cork_, cork_ + foot_, false);
    for (int i = 0; i < kHoles; ++i) {
      const HoleSpec& sp = kSpec[i];
      const int flags = (sp.perf ? kPerforated : 0) | (sp.sprung ? kNormallyClosed : 0);
      addHole(cork_ + sp.x * 1e-3 * inst.scale - head_, 0.5e-3 * sp.d * inst.bore, holeT_,
              sp.padH * 1e-3 * inst.bore, 0.5e-3 * sp.cup * inst.bore, flags,
              !(inst.dFoot && i >= 14) && (i < 16 || inst.bFoot));
    }
    finishHoles();
    // At rest the player holds G: the left hand down, the right hand up (and the
    // little finger on the D# key), so a first note moves fewer keys.
    restHoles("xxxxxxxxxooooooo");
    // Radiators: the embouchure, the foot's open end, each hole cell.
    addRadiators(true, cork_);
  }
  cur_ = target_;
  embouchureGeometry();
  jetCoefs();
}

// The bore of a design: piecewise linear (mm), constant beyond its ends.
double designDiameter(const Design& d, double x) {
  const double xm = x * 1e3;
  if (xm <= d.bore[0].x) return d.bore[0].d * 1e-3;
  for (int i = 1; i < d.nBore; ++i)
    if (xm <= d.bore[i].x) {
      const BorePoint &a = d.bore[i - 1], &b = d.bore[i];
      return 1e-3 * (a.d + (b.d - a.d) * (xm - a.x) / std::max(1e-9, b.x - a.x));
    }
  return d.bore[d.nBore - 1].d * 1e-3;
}

void Flute::buildDesign() {
  const Design& d = *inst_.design;
  const JetParams& j = d.jet;
  channel_ = inst_.kind == Kind::kDuct ? j.channel : kChannel;
  if (d.pipes) {  // a pan flute: the pipe is chosen per note
    buildPipe(0);
    return;
  }
  // The window (a duct: the window cut in the head; end-blown: the open top,
  // partly covered by the lower lip) at d.excite from the top.
  // Historical Baroque traverso pitch scaling (PJ_BAROQUE_FLUTE_A4: 0 = built A440, or 415/392 Hz;
  // OrchestraReview Flute/Clarinet p.625): scales all linear bore/hole/embouchure dimensions by 440/a4.
  double bfS = 1.0;
  if (std::strcmp(inst_.name, "baroque-flute") == 0) {
    const double a4 = knob("PJ_BAROQUE_FLUTE_A4", 0.0);
    if (a4 > 350.0 && a4 < 500.0) bfS = 440.0 / a4;
    else if (static std::atomic<bool> said{false}; a4 != 0 && !said.exchange(true))
      std::fprintf(stderr, "PJ_BAROQUE_FLUTE_A4=%g: not between 350 and 500 Hz: built A440\n", a4);
  }
  cork_ = d.excite * 1e-3 * bfS;
  embChimney_ = j.chimney * bfS;
  const Design* dp = &d;
  setGeometry([dp, bfS](double x) { return designDiameter(*dp, x / bfS) * bfS; }, cork_, d.end * 1e-3 * bfS, d.closedEnd);
  embA_ = 0.5 * designDiameter(d, cork_ / bfS) * bfS;
  embLong_ = (inst_.kind == Kind::kDuct ? j.w : 2 * embA_);
  // The window's opening at the bore: a duct's window as cut; an end's rim: the bore.
  embRin_ = inst_.kind == Kind::kDuct ? std::sqrt(j.w * j.window / M_PI) : embA_;
  if (inst_.kind == Kind::kFlute) {  // a transverse flute's embouchure hole, the concert flute's x emb
    embLong_ = kEmbLong * inst_.emb * bfS;
    embRin_ = kEmbRin * inst_.emb * bfS;
  }
  for (int i = 0; i < d.nHoles; ++i) {
    const HoleDef& h = d.holes[i];
    addHole(h.x * 1e-3 * bfS, 0.5e-3 * h.d * bfS, h.t * 1e-3 * bfS, h.padH * 1e-3 * bfS, 0.5e-3 * h.cup * bfS, h.flags);
  }
  finishHoles();
  restHoles(d.notes[0].holes);
  addRadiators(true, cork_);
}

void Flute::buildPipe(int k) {
  const Design& d = *inst_.design;
  const PipeDef& p = d.pipes[k];
  pipe_ = k;
  ringOn_ = knob("PJ_PIPE_RINGON", 1) > 0;
  if (ringOn_) trackPipe(k);
  // (A bottle: the jet meets the neck's rim; the neck widens into the body over 2 mm.)
  const double r = 0.5e-3 * (p.neck > 0 ? p.neckD : p.d);
  // The jet meets the rim at the top; the window branch sits half a cell in.
  cork_ = 0.5 * Bore::kC / (Bore::kCourantMax * fs_);
  embA_ = r;
  embRin_ = r;
  embLong_ = 2 * r;
  embChimney_ = d.jet.chimney;
  const double dd = p.d * 1e-3, nl = p.neck * 1e-3, nd = p.neckD * 1e-3;
  setGeometry([dd, nl, nd](double x) {
    if (nl <= 0 || x >= nl + 2e-3) return dd;
    return x <= nl ? nd : nd + (dd - nd) * (x - nl) / 2e-3;
  }, cork_, cork_ + p.len * 1e-3, true);
  nHoles_ = 0;
  finishHoles();
  addRadiators(true, cork_);
  for (int b = kGlassBanks - 1; b > 0; --b) {
    glass_[b] = glass_[b - 1];  // (the last bottles ring on, undriven)
    glass_[b].x1 = glass_[b].x2 = 0;  // (the breath it had: kept, its end struck the ringing glass with a step)
  }
  glass_[0].n = 0;
  roomLpG_ = 0;
  std::memset(roomLpZ_, 0, sizeof(roomLpZ_));
  if (p.neck > 0 && kGlass_ > 0) buildGlass(p, p.midi);
}

thread_local bool Flute::glassSilent = false;

void Flute::buildGlass(const PipeDef& p, int midi) {
  // Lead crystal: E 60 GPa, rho 3100 kg/m^3, nu 0.24. Thin: the wall 1 mm on a 70 mm bottle,
  // ~ the root of the size (1.7 mm on a jug, 0.6 mm on a vial), the base twice the wall.
  const double E = 60e9, rho = 3100, nu = 0.24, cp = std::sqrt(E / (12 * rho * (1 - nu * nu)));
  const double R = 0.5e-3 * p.d, L = 1e-3 * (p.len - 0.5 * p.neck);
  double h = kGlassH_ * 1e-3 * std::clamp(std::sqrt(p.d / 70), 0.6, 2.2);
  // The lowest tone (the base's, or the wall's) by the glass's thickness, base and wall alike.
  const auto lowest = [&](double h1) {
    double f = 10.22 / (2 * M_PI * R * R) * 2 * h1 * cp;
    const double k0 = E / (rho * R * R * (1 - nu * nu)), t = h1 * h1 / (12 * R * R);
    for (int n = 2; n <= 7; ++n) {
      const double l = M_PI * R / L, q = (l * l + n * n) * (l * l + n * n);
      f = std::min(f, std::sqrt(k0 * ((1 - nu * nu) * l * l * l * l / q + t * q)) / (2 * M_PI));
    }
    return f;
  };
  // Each bottle an ordinary one, its glass blown a little thicker or thinner (at most 11 %: the factors lie 94 to 347 cents apart) so that its lowest tone falls on the
  // piece's: its tonic x 2^N x 1.4, 1.6, 1.8, 2.2 or 2.4 in a minor key, x 9/8, 11/8, 13/8, 15/8, 17/8 or 19/8 in a major one, the
  // one nearest the tone it has (the owner's choices). The bottles of a piece ring in its key, a set of their own. PJ_GLASS_KEY 0: as they come; PJ_GLASS_TUNE: kGlassTune_ times each bottle's note.
  double target = 0;
  if (kGlassTune_ > 0) {
    target = kGlassTune_ * noteFrequency(midi);
  } else if (kGlassKey_ > 0 && SongClock::get().tonic >= 0) {
    const double f0 = lowest(h), t0 = noteFrequency(60 + SongClock::get().tonic);
    double best = 1e9;
    static const double kMinor[] = {1.4, 1.6, 1.8, 2.2, 2.4}, kMajor[] = {9 / 8.0, 11 / 8.0, 13 / 8.0, 15 / 8.0, 17 / 8.0, 19 / 8.0};
    const bool minor = SongClock::get().minor;
    for (int n = -8; n <= 8; ++n)
      for (int i = 0; i < (minor ? 5 : 6); ++i) {
        const double f = t0 * std::ldexp(minor ? kMinor[i] : kMajor[i], n);
        if (std::fabs(std::log(f / f0)) < best) best = std::fabs(std::log(f / f0)), target = f;
      }
  }
  if (target > 0) {
    double lo = 0.25 * h, hi = 4 * h;
    if (lowest(lo) > target || lowest(hi) < target) {  // (no glass a bottle has rings there: left as it was)
      static std::atomic<bool> said{false};
      if (!said.exchange(true))
        std::fprintf(stderr, "PJ_GLASS_TUNE: no thickness from a quarter to four times the bottle's rings at %.0f Hz: left untuned\n", target);
    } else {
      for (int i = 0; i < 40; ++i) {
        const double mid = std::sqrt(lo * hi);
        (lowest(mid) < target ? lo : hi) = mid;
      }
      h = std::sqrt(lo * hi);
    }
  }
  const double hb = 2 * h;
  struct M { double f, beta, area, mass, hand; };
  M ms[32];
  int nm = 0;
  const double fMax = std::min(16000.0, 0.4 * fs_);
  // The bottle is held in the hand: lightly, by the fingertips (10 cm^2 of skin on a 40 mm band at the wall's middle), its base on
  // the hand. `hand`: how much of a mode's motion (its square, of the whole surface's) the skin shares. On the wall, the fingertips'
  // part of it, the half waves along it weighed by the band: a jug's hardly, a small bottle's a lot. Under the base, the punt
  // (0.08 of the width deep, a parabola) leaves the skin, sinking 2 mm in, the outer ring alone; a small bottle's it fills.
  const double band = std::min(1.0, 0.04 / L), tips = std::min(0.6, 10e-4 / (2 * M_PI * R * L));
  const double punt = 0.16 * R, ring = punt > 2e-3 ? std::sqrt(1 - 2e-3 / punt) : 0;
  // (each base mode's W^2 outside radius 0, 0.1 .. 1: clamped circular plates' shapes)
  static const double kRing[4][11] = {
      {1, 0.947, 0.8, 0.598, 0.388, 0.211, 0.091, 0.0276, 0.00453, 0.000172, 0},
      {1, 0.998, 0.972, 0.879, 0.7, 0.465, 0.239, 0.085, 0.016, 0.000685, 0},
      {1, 1, 0.997, 0.968, 0.87, 0.669, 0.402, 0.165, 0.0351, 0.00168, 0},
      {1, 0.911, 0.736, 0.631, 0.618, 0.574, 0.409, 0.189, 0.0435, 0.00216, 0}};
  // The base, a clamped plate (Leissa: lambda^2 10.22, 21.26, 34.88, 39.77 for (0,1) (1,1)
  // (2,1) (0,2)): the pressure inside pushes the axisymmetric ones whole (beta: their share of
  // the volume), the others only through the asymmetries.
  const double lam2[4] = {10.22, 21.26, 34.88, 39.77}, bb[4] = {0.55, 0.05, 0.03, 0.15};
  for (int i = 0; i < 4; ++i) {
    const double f = lam2[i] / (2 * M_PI * R * R) * hb * cp;
    const int at = std::min(9, int(10 * ring));
    const double hand = kRing[i][at] + (10 * ring - at) * (kRing[i][at + 1] - kRing[i][at]);
    if (f < fMax) ms[nm++] = {f, bb[i], M_PI * R * R, rho * hb, hand};
  }
  // The wall, a closed cylinder (Soedel): m half waves along it, n lobes round it; driven only
  // through the asymmetries (a low order the likelier).
  const double k0 = E / (rho * R * R * (1 - nu * nu)), t = h * h / (12 * R * R);
  for (int m = 1; m <= 2; ++m) {
    const double x = m * M_PI * band, hand = tips * (1 + (m == 1 ? 1 : -1) * std::sin(x) / x);
    for (int n = 2; n <= 7; ++n) {
      const double l = m * M_PI * R / L, q = (l * l + n * n) * (l * l + n * n);
      const double f = std::sqrt(k0 * ((1 - nu * nu) * l * l * l * l / q + t * q)) / (2 * M_PI);
      if (f < fMax) ms[nm++] = {f, 0.04 / (n * m), 2 * M_PI * R * L, rho * h, hand};
    }
  }
  std::sort(ms, ms + nm, [](const M& a, const M& b) { return a.f < b.f; });
  nm = std::min(nm, kGlassModes / 2);
  // Each bottle its own: the pairs' split (0.1 .. 0.5 %) and the asymmetry's angle.
  Rng rng(streamSeed(Stream::kFluteKey, uint32_t(midi)));
  // A mode's velocity on resonance: v = beta p Q / (rho h w); its flow beta v A. A velocity
  // resonator: no response at DC, little at the note far below it. So far a
  // real bottle: its glass ~100 dB under its note, never heard. Ours is heard (PJ_GLASS_DB,
  // 38 dB louder than that; at 65, until 2026-12-01, it stood 5 dB over the note and 11 at the attack): the wall's ring under the note, and after it.
  GlassBank& g = glass_[0];
  g = GlassBank();
  if (nm > 0) {
    const double wc = std::tan(M_PI * 0.6 * ms[0].f / fs_), n = 1 / (1 + M_SQRT2 * wc + wc * wc);
    g.hb0 = n;
    g.hb1 = -2 * n;
    g.ha1 = 2 * (wc * wc - 1) * n;
    g.ha2 = (1 - M_SQRT2 * wc + wc * wc) * n;
    // The room's return, under the glass (its lowest mode is 11 notes' frequencies up and more: 0.2 of it is over the note's
    // second partial). The glass is heard far louder than it is: at 65 dB more, in the hall, it came back to the air at more than it
    // left (a howl, doubling each 0.1 s, at G4 and C5), and any band's cymbals would have rung it.
    const double wr = std::tan(M_PI * 0.2 * ms[0].f / fs_), nr = 1 / (1 + M_SQRT2 * wr + wr * wr);
    roomLpG_ = wr * wr * nr;
    roomLpA1_ = 2 * (wr * wr - 1) * nr;
    roomLpA2_ = (1 - M_SQRT2 * wr + wr * wr) * nr;
  }
  for (int i = 0; i < nm; ++i) {
    const double split = 0.003 + 0.002 * rng.uniform(), ang = 0.25 * M_PI * (1 + rng.uniform());
    // (The skin's resistance: a viscous liquid's, sqrt(rho eta w / 2), flesh 1000 kg/m^3 and 1.5 Pa s: von Gierke, Oestreicher.)
    const double w0 = 2 * M_PI * ms[i].f, skin = kGlassHand_ * ms[i].hand * std::sqrt(0.5 * 1000 * 1.5 * w0);
    const double Q = 1 / (1 / (kGlassQ_ * 900 * std::pow(1000 / ms[i].f, 0.25)) + skin / (ms[i].mass * w0));
    for (int k = 0; k < 2; ++k) {
      const double f = ms[i].f * (k ? 1 + 0.5 * split : 1 - 0.5 * split), w = 2 * M_PI * f / fs_;
      const double b = kGlass_ * ms[i].beta * (k ? std::sin(ang) : std::cos(ang));
      const double r = std::exp(-w / (2 * Q));
      g.a1[g.n] = 2 * r * std::cos(w);
      g.a2[g.n] = r * r;
      g.b0[g.n] = 0.5 * b / (ms[i].mass * fs_);  // (its peak b0 / (1 - r): beta p Q / (rho h w))
      g.out[g.n] = b * ms[i].area * kGlassHeard_;
      g.y1[g.n] = g.y2[g.n] = 0;
      ++g.n;
    }
  }
}

void Flute::selectPipe(int midi) {
  const Design* d = inst_.design;
  if (!d || !d->pipes) return;
  int k = std::clamp(midi - inst_.transpose - d->pipes[0].midi, 0, d->nPipes - 1);  // (a pipe a key: checkDesignRanges)
  if (k == pipe_) return;
  // Another pipe under the lips: it starts from rest; the old one rings on, undriven (its first three
  // harmonics, as the output carried them: the band-passes' state handed to free resonators at its own decay).
  if (ringOn_ && pipe_ >= 0) {
    const double f1 = 440 * std::exp2((d->pipes[pipe_].midi + inst_.transpose - 69) / 12.0);
    const double tau1 = 0.025 * 392 / f1;  // (G4 ~25 ms: a pipe's Q ~31, each harmonic's time 1/h of it)
    for (int h = 0; h < kRingH; ++h) {
      const double w = 2 * M_PI * f1 * (h + 1) / fs_, r = std::exp(-(h + 1) / (tau1 * fs_));
      ghost1_[h] += track_[h].y1;
      ghost2_[h] += track_[h].y2;
      ghostA1_[h] = w < M_PI ? 2 * r * std::cos(w) : 0;
      ghostA2_[h] = w < M_PI ? r * r : 0;
    }
    ghostOn_ = true;
  }
  buildPipe(k);
  std::memset(&bore_.s, 0, sizeof(bore_.s));
  eq_ = el_ = 0;
  std::fill(radPrev_, radPrev_ + kMaxHoles + 2, 0.0f);
  std::fill(radPrev2_, radPrev2_ + kMaxHoles + 2, 0.0f);
  // (The last bottle's glass rings on from where it stands: no step in the window's flow, no click.)
  double ring = 0;
  for (int b = 1; b < kGlassBanks; ++b)
    for (int i = 0; i < glass_[b].n; ++i) ring += glass_[b].out[i] * glass_[b].y1[i];
  {
    static const double kCeil = knob("PJ_GLASS_CEIL", 1.0);  // (as heard: under the ceiling's gain)
    if (kCeil > 0 && glassEnv_ > kCeil) ring *= kCeil / glassEnv_;
  }
  for (int r = 0; r < nRad_; ++r)
    if (radCell_[r] == -1) radPrev_[r] = radPrev2_[r] = float(ring);
  embouchureGeometry();
}

void Flute::trackPipe(int k) {
  const Design* d = inst_.design;
  const double f1 = 440 * std::exp2((d->pipes[k].midi + inst_.transpose - 69) / 12.0);
  for (int h = 0; h < kRingH; ++h) {
    Ring& t = track_[h];
    t = Ring{};
    const double w = 2 * M_PI * f1 * (h + 1) / fs_;
    if (w >= 0.95 * M_PI) continue;
    // (RBJ band-pass, 0 dB at its centre, Q 12: a held note's harmonic within ~1 %, settled in a few cycles)
    const double al = std::sin(w) / (2 * 12), a0 = 1 + al;
    t.b0 = al / a0;
    t.a1 = 2 * std::cos(w) / a0;
    t.a2 = (1 - al) / a0;
  }
}

void Flute::embouchureGeometry() {
  // The lower lip covers part of the hole: the open window is
  // uncovered x 11.6 mm at the top; the undercut makes it wider at the bore.
  const double sw = std::max(4e-6 * inst_.emb * inst_.emb, cur_.uncovered * embLong_);
  const double sbot = M_PI * embRin_ * embRin_;
  const double rw = std::sqrt(sw / M_PI);
  const double a = embA_;
  const double m = kRho * (embChimney_ / std::sqrt(sw * sbot) +
                           innerCorrection(embRin_, embRin_ / a) / sbot + kEmbLen_ * cur_.face / sw);
  esw_ = sw;
  eg_ = 1 / m;
  // Loss in the window: the lower lip over the hole leaves a lossy slit
  // (viscous / turbulent); brings the played resonances' Q to ~25-40.
  ers_ = kEmbR_ * kRho * kC / sw;
  err_ = 1.35 * kRho * kC / sw;            // face and lip flange the window
  ehl_ = sw / (kRho * 0.82 * rw);
  ecnl_ = kVortex_ * kRho / (2 * 0.6 * 0.6 * sw * sw);  // vortex shedding (vena contracta 0.6)
}

// A start's burst of breath from the tongue's opening, the same in time for every note: near its peak as the
// tongue opens (peak 1 at 0.6 ms), half by 7 ms, gone by about 15: the tongue's pocket of air let go, which
// starts the air column ringing. Found by a search of shapes for the bass recorder's F3 .. C4 (free 20-value
// curves, skewed Gaussians in periods, one to eight in ms over 8, 10 and 60 ms, a ring at the note, two pulses):
// later breath or more pulses gained at most 2 ms, and on the notes above bent the pitch; a ring added nothing.
double Flute::pulseAt(double ms) {
  constexpr double kMu = 2.6, kSigma = 5.2, kSkew = -0.6, kPeak = 1.0982;  // (kPeak: the curve's own peak)
  if (ms < 0 || ms > 30) return 0;
  const double z = (ms - kMu) / kSigma;
  return std::exp(-0.5 * z * z) * std::erfc(-kSkew * z / std::sqrt(2.0)) / kPeak;
}

void Flute::startPulse(double amp, double wait) {
  pulseAmp_ = amp;
  pulseT_ = -wait;
}

void Flute::controlStep() {
  const double blockDt = 16 / fs_;
  if (pulseAmp_ > 0) {  // (lines between the control steps, 16 samples of the model's own rate: 0.33 ms at 48 kHz,
                        // 0.17 at 96, 0.67 at 24)
    pulseT_ += blockDt;
    const double to = pulseAmp_ * pulseAt(1e3 * pulseT_);
    pulseStep_ = (to - pulseNow_) / 16;
    if (pulseT_ > 0.03) pulseAmp_ = pulseNow_ = pulseStep_ = 0;
  }
  const double a = 1 - std::exp(-blockDt / 0.002);  // 2 ms smoothing
  auto glide = [a](double& c, double t) { c += a * (t - c); };
  glide(cur_.lung, target_.lung);
  glide(cur_.lipH, target_.lipH);
  glide(cur_.lipWidth, target_.lipWidth);
  glide(cur_.jetLen, target_.jetLen);
  glide(cur_.uncovered, target_.uncovered);
  glide(cur_.y0, target_.y0);
  glide(cur_.agcSwing, target_.agcSwing);
  glide(cur_.breathColour, target_.breathColour);
  glide(cur_.face, target_.face);
  glide(cur_.noise, target_.noise);
  glide(cur_.air, target_.air);
  cur_.glottis += (1 - std::exp(-blockDt / 0.0005)) * (target_.glottis - cur_.glottis);
  const double at = 1 - std::exp(-blockDt / 0.001);
  tongue_ += at * (target_.tongue - tongue_);
  if (duct()) {  // the windway and the window are the instrument's
    const JetParams& j = inst_.design->jet;
    cur_.lipH = j.h;
    cur_.lipWidth = j.width;
    cur_.jetLen = j.w;
    cur_.uncovered = j.window;
    cur_.face = 0;
  }
  embouchureGeometry();
  updateHoles(blockDt);
  holeLosses();
  jetCoefs();
  const double gdb = 4.5 * std::clamp(cur_.breathColour, -1.0, 1.0) + headColDb_;
  if (std::fabs(gdb) > 1e-4) {
    const double fc0 = std::fabs(cur_.breathColour) > 1e-4 ? 1400.0 : 2200.0;
    const double w = 2 * M_PI * std::min(fc0, 0.4 * fs_) / fs_, cw = std::cos(w), sw = std::sin(w);
    const double al = sw / (2 * 0.7), A = fastPow(10.0, gdb / 40.0), sqA = 2 * std::sqrt(A) * al;
    const double a0 = (A + 1) - (A - 1) * cw + sqA;
    colB_[0] = A * ((A + 1) + (A - 1) * cw + sqA) / a0;
    colB_[1] = -2 * A * ((A - 1) + (A + 1) * cw) / a0;
    colB_[2] = A * ((A + 1) + (A - 1) * cw - sqA) / a0;
    colA_[0] = 2 * ((A - 1) - (A + 1) * cw) / a0;
    colA_[1] = ((A + 1) - (A - 1) * cw - sqA) / a0;
    colOn_ = true;
  } else {
    colOn_ = false;
  }
}

// The jet lowpass's step x and the edge hiss's centre a (rad per sample), from
// the jet's speed.
static inline double jetLpX(double kJetLp, double kConv, double ujc, double b, double fs) {
  const double fc = kJetLp * kConv * ujc / (2 * M_PI * b);
  return 2 * M_PI * std::min(fc, 0.4 * fs) / fs;
}
static inline double hissA(double uj, double lipH, double fs) {
  return M_PI * std::clamp(0.12 * uj / std::max(lipH, 2e-4), 1500.0, 7000.0) / fs;
}

void Flute::jetCoefs() {
  const double h = cur_.lipH, W = cur_.jetLen;
  // Bickley half-width at the edge: 0.4 h at the lips, the jet spreads as it
  // goes; an airy (unfocused) embouchure spreads it more.
  jB_ = 0.4 * h + kSpread_ * W * (1 + 0.8 * (cur_.air - 0.35));
  jGain_ = std::exp(std::min(kAlpha_ / h * W, 5.0));
  jCg_ = std::cosh(std::min(kAlpha_ / h * W, 6.0));
  jDd_ = 4 / M_PI * std::sqrt(2 * h * W);
  y0_ = cur_.y0;
  if (pipe_ >= 0 && kPanAero_ > 0) {  // (a pan pipe, a bottle: both stopped; the jet crosses the rim or the neck's)
    // A stopped pipe takes no steady flow: the air the jet entrains out of the pipe as it
    // crosses it must be given back, so the jet's mid-plane passes outside the far rim by h0
    // (Fletcher 2005, eqs. 1-9). The jet leaves the lips (2 b0 = h) as a top-hat, relaxes to a
    // Bickley jet of b1 = 1.5 b0 within delta (longer for a faster jet: ~2 mm at 20 m/s, [G]),
    // then spreads by eps = 0.1 (6 degrees) to b at the rim; alpha = b / b1. The flow drawn
    // from inside: gamma U0 = ((sqrt(alpha) - 1) / 2 + sqrt(alpha) beta) U0, beta ~ 0.175 (the
    // relaxation's share); tanh(h0 / b) = 1 - 2 gamma / sqrt(alpha). A short, fast jet (a high
    // note) spreads less: alpha nearer 1, a larger h0 / b, stronger even harmonics. The player's
    // own aim is a trim on top (PJ_PAN_AIM).
    const double b1 = 0.75 * h, delta = 2e-3 * std::max(uj_, 5.0) / 20;
    const double alpha = 1 + 0.1 * std::max(0.0, W - delta) / b1, ra = std::sqrt(alpha);
    const double gamma = 0.5 * (ra - 1) + 0.175 * ra;
    const double t = std::clamp(1 - 2 * gamma / ra, 0.0, 0.95);
    y0_ = kPanAero_ * jB_ * std::atanh(t) + kPanAim_ * cur_.y0;
  }
  lpX0_ = jetLpX(kJetLp_, kConv_, std::max(uj_, 0.3), jB_, fs_);
  lpE0_ = std::exp(-lpX0_);
  hissA0_ = hissA(uj_, cur_.lipH, fs_);
  hissT0_ = std::tan(hissA0_);
}

void Flute::settle() {
  Tube::settle();
  // The lips and the jet where the new note wants them; the tongue and the
  // glottis where the attack starts (a tongued note: the tongue sealed, as on
  // a flute never played; it did not rest open and have to close first). The
  // breath still comes as an attack does.
  tongue_ = target_.tongue;
  cur_.glottis = target_.glottis;
  cur_.lipH = target_.lipH;
  cur_.lipWidth = target_.lipWidth;
  cur_.jetLen = target_.jetLen;
  cur_.uncovered = target_.uncovered;
  cur_.y0 = target_.y0;
  cur_.agcSwing = target_.agcSwing;
  cur_.breathColour = target_.breathColour;
  cur_.face = target_.face;
  cur_.noise = target_.noise;
  cur_.air = target_.air;
}

void Flute::resetAir() {
  Tube::resetAir();
  // (the player's settings glide to their targets: one not finite once would never come back)
  auto back = [](auto& x, auto to, auto none) { if (!std::isfinite(x)) x = std::isfinite(to) ? to : none; };
  const Embouchure none;
  back(tongue_, target_.tongue, none.tongue);
  back(cur_.lung, target_.lung, none.lung);
  back(cur_.glottis, target_.glottis, none.glottis);
  back(cur_.lipH, target_.lipH, none.lipH);
  back(cur_.lipWidth, target_.lipWidth, none.lipWidth);
  back(cur_.jetLen, target_.jetLen, none.jetLen);
  back(cur_.uncovered, target_.uncovered, none.uncovered);
  back(cur_.y0, target_.y0, none.y0);
  back(cur_.agcSwing, target_.agcSwing, none.agcSwing);
  back(cur_.breathColour, target_.breathColour, none.breathColour);
  back(cur_.face, target_.face, none.face);
  back(cur_.noise, target_.noise, none.noise);
  back(cur_.air, target_.air, none.air);
  eq_ = el_ = ef_ = 0;
  std::memset(roomLpZ_, 0, sizeof(roomLpZ_));
  for (GlassBank& g : glass_) {
    std::fill(g.y1, g.y1 + g.n, 0.0), std::fill(g.y2, g.y2 + g.n, 0.0);
    g.x1 = g.x2 = 0, g.hz[0][0] = g.hz[0][1] = g.hz[1][0] = g.hz[1][1] = 0;
  }
  for (int h = 0; h < kRingH; ++h) {
    track_[h].x1 = track_[h].x2 = track_[h].y1 = track_[h].y2 = 0;
    ghost1_[h] = ghost2_[h] = 0;
  }
  ghostOn_ = false;
  colZ_[0] = colZ_[1] = 0;
  glassEnv_ = glassPrev_ = 0;
  pulseNow_ = pulseStep_ = 0;  // (not pulseAmp_: a note just asked for, the ensemble starts it fresh after)
  pm_ = uj_ = 0;
  xi_ = jl1_ = jl2_ = xiLow_ = dl1_ = dl2_ = agcEnv_ = 0;
  noiseLp_ = noiseHp_ = glotLp_ = edgeLow_ = edgeBand_ = 0;
  std::fill(vHist_, vHist_ + kHist, 0.0f);
  hPos_ = 0;
}

void Flute::process(float* out, int n) {
  processLoop(out, n, [this] { return Flute::sample(); }, [this] { Flute::controlStep(); }, [this] { Flute::settle(); });
}

float Flute::sample() {
  const double dt = 1 / fs_;
  // --- The player: lungs -> mouth -> tongue -> lip slit -> jet.
  const double h = cur_.lipH, W = cur_.jetLen;
  const double aj = 0.8 * h * cur_.lipWidth;  // jet flux area (Bickley: 2b H)
  const double at = tongue_ * kTongueArea;
  const double pf = std::max(0.0, pm_) * at * at / (at * at + aj * aj + 1e-30);
  // Jet inertia: rho l dUj/dt = pf - rho Uj^2 / 2.
  uj_ = (uj_ + dt / (kRho * channel_) * pf) / (1 + dt / (2 * channel_) * uj_);
  const double qj = aj * uj_;
  const double lung = cur_.lung * (1 + pulseNow_);
  pulseNow_ += pulseStep_;
  // Lungs -> trachea (resistance) -> glottis (Bernoulli orifice) -> mouth.
  // The glottis conductance is linearised at the last pressure drop.
  const double ag = std::max(cur_.glottis, 1e-7);
  const double dpg = std::max(std::fabs(lung - pm_), 1.0);
  const double gg = ag * std::sqrt(2 / (kRho * dpg));  // Q = gg * dp
  const double gIn = 1 / (1 / gg + kAirwayR);
  const double cm = kMouthVol / (kRho * kC * kC);
  // Turbulence in a narrow glottis: an "h" hiss as a pressure source in the
  // mouth, ~ rho v^2 / 2 of the glottal jet, strong only when narrow.
  const double vg = gIn * (lung - pm_) / ag;
  glotLp_ += glotA_ * (whiteNoise() - glotLp_);
  const double hiss = kGlotNoise_ * 0.5 * kRho * vg * vg * glotLp_;
  pm_ = (cm / dt * pm_ + gIn * (lung + hiss) - qj) / (cm / dt + gIn);
  // --- The jet: convected disturbance, deflection at the labium, flow split.
  const double ujc = std::max(uj_, 0.3);
  // Dispersive jet: short disturbances convect faster. A pure delay at the
  // fast speed (cp ~ 0.45 Uj, kb >~ 1) plus an all-pass that adds the rest of
  // the delay at low kb (see below).
  double tau = W / ((kJetDisp_ ? kCpHi_ : kConv_) * ujc) * fs_;
  tau = std::min(std::max(tau, 2.0), double(kHist - 4));
  const double rp = hPos_ - tau;
  const int i0 = int(std::floor(rp));
  const double fr = rp - i0;
  const float v0 = vHist_[(i0 + kHist) & (kHist - 1)], v1 = vHist_[(i0 + 1 + kHist) & (kHist - 1)];
  const double vdel = v0 + fr * (v1 - v0);
  const double b = jB_;  // the jet's half-width at the edge
  // Turbulence: white noise band-limited to ~0.2 .. 6 kHz, scaled by the jet speed.
  const double white = whiteNoise();
  noiseLp_ += noiseA_ * (white - noiseLp_);
  noiseHp_ += noiseHpA_ * (noiseLp_ - noiseHp_);
  // A narrow glottis sends turbulent air up to the lips: the lip jet carries
  // more turbulence (the "h" of a breath attack); ~1 when the glottis is open.
  const double glotTurb = 1 + kGlotNoise_ * std::min(25.0, (vg / 10) * (vg / 10));
  const double turb = (noiseLp_ - noiseHp_) * kNoiseGain_ * cur_.noise * uj_ * glotTurb;
  double eta;
  if (kJetModel_ == 1) {
    // Fletcher: the jet follows the acoustic displacement xi of the air in the
    // window, the disturbance grows as cosh(mu x) while it convects to the edge;
    // the edge sees the jet relative to the moving air: eta = cosh(mu W) xi(t - tau) - xi(t).
    // The jet amplifies only disturbances longer than its width (Rayleigh: k b
    // below ~1); shorter ones decay. Two poles at cp / (2 pi b).
    // The history holds the displacement in this model. The jet's own
    // turbulence enters here, so the jet's response shapes it (no 8-24 kHz fizz).
    double xd = kTurbIn_ * turb / (2 * M_PI * 1000);
    if (kJetDisp_) {
      // The sound's disturbance on a dispersive jet (Rayleigh / Bickley: cp
      // rises with kb; de la Cuadra 2007). Its delay at a played note's
      // fundamental stays W / (0.175 Uj), a half period (Fletcher's operating
      // point), but higher harmonics see relatively less delay, so they leave
      // the (2n+1) pi phase locks: no octave below the fundamental's threshold,
      // overblowing only at several times the pressure. A first-order all-pass
      // of time constant T ~ W / Uj adds 2 atan(w T) to the fast convection's
      // delay: the rest of the delay at the reference w = pi cp0 Uj / W, less
      // above it. All-pass: it favours no frequency's gain (poles did: a lower
      // mode won the second register).
      const double K = 2 * kDispT_ * W / ujc * fs_;
      const double c = (1 - K) / (1 + K);
      const double y = c * vdel + dl1_ - c * dl2_;
      dl1_ = vdel;
      dl2_ = y;
      xd += y;
    } else {
      xd += vdel;
    }
    if (kJetLp_ > 0) {  // the jet's width: Rayleigh, k b above ~1 decays
      // 1 - exp(-x) = 1 - exp(-x0) exp(-d) from the block's start, to the second
      // order in d (error < d^3 / 6 < 2e-6); a jump (an attack) exactly.
      const double x = jetLpX(kJetLp_, kConv_, ujc, b, fs_), d = x - lpX0_;
      const double al = std::fabs(d) < 0.02 ? 1 - lpE0_ * (1 - d * (1 - 0.5 * d)) : -std::expm1(-x);
      jl1_ += al * (xd - jl1_);
      jl2_ += al * (jl1_ - jl2_);
      xd = jl2_;
    }
    double cg = jCg_;
    if (kAgc_ > 0) {
      // Growth-limited jet: once the swing reaches ~ its width, the jet rolls up
      // into vortices and stops amplifying (over a few cycles, not within one):
      // the gain falls with the swing's envelope, so the swing stays smooth and
      // the edge, aimed off-centre by y0, makes the harmonics (Fletcher &
      // Douglas 1980), not a clipped square wave.
      const double lin = cg * xd;
      agcEnv_ += agcA_ * (lin * lin - agcEnv_);
      const double a = std::sqrt(2 * agcEnv_) / (kAgc_ * cur_.agcSwing * b);
      cg /= std::sqrt(1 + a * a);
    }
    eta = kEtaSign_ * (cg * xd - kRel_ * xi_);
  } else {
    eta = kEtaSign_ * (h / ujc) * jGain_ * (vdel + turb);
  }
  // Large swings: the jet rolls up into vortices instead of growing on; its
  // swing at the edge saturates at a few millimetres.
  if (kEtaMax_ > 0) eta = kEtaMax_ * fastTanh(eta / kEtaMax_);
  const double fn = fastTanh((eta - y0_) / b);
  const double dd = jDd_;
  const double kj = kRho * dd * b * uj_ / W;
  // --- The bore, then the window branch at the embouchure cell (implicit).
  float pOld, jIn;
  stepBore(&pOld, &jIn);
  {
    const double c = bore_.compliance(ec_), w = 2 / dt;
    const double g = eg_, rs = ers_ + ecnl_ * std::fabs(eq_), rr = err_, hl = ehl_;
    // (w I - A) xbar = w x + e,  x = (p, Q, l)
    const double m00 = w, m01 = 1 / c, m02 = 0;
    const double m10 = -g, m11 = w + g * (rs + rr), m12 = -g * rr;
    const double m20 = 0, m21 = -hl * rr, m22 = w + hl * rr;
    const double r0 = w * pOld + jIn / c;
    const double r1 = w * eq_ - kJetSign_ * g * kj * (fn - ef_) / dt + g * testDp_ * 2 - g * pRoom_;
    testDp_ = 0;
    const double r2 = w * el_;
    // Cramer's rule.
    const double det = m00 * (m11 * m22 - m12 * m21) - m01 * (m10 * m22 - m12 * m20) +
                       m02 * (m10 * m21 - m11 * m20);
    const double x0 = (r0 * (m11 * m22 - m12 * m21) - m01 * (r1 * m22 - m12 * r2) +
                       m02 * (r1 * m21 - m11 * r2)) / det;
    const double x1 = (m00 * (r1 * m22 - m12 * r2) - r0 * (m10 * m22 - m12 * m20) +
                       m02 * (m10 * r2 - r1 * m20)) / det;
    const double x2 = (m00 * (m11 * r2 - r1 * m21) - m01 * (m10 * r2 - r1 * m20) +
                       r0 * (m10 * m21 - m11 * m20)) / det;
    bore_.s.p()[ec_] = float(2 * x0 - pOld);
    eq_ = 2 * x1 - eq_;
    el_ = 2 * x2 - el_;
    ef_ = fn;
  }
  // Acoustic displacement in the window (leaky integral of the velocity, 15 Hz),
  // high-passed at 100 Hz: a slowly drifting flow deflects a real jet only in
  // proportion to its speed (~ v W / Uj), not by a growing displacement. Without
  // this, the jet's mean aim and the window flow formed a slow loop that pumped
  // the tone at ~7 Hz on soft slurs (C5, F#5, G5 ...).
  xi_ = xi_ * (1 - 2 * M_PI * 15 * dt) + dt * eq_ / esw_;
  xiLow_ += 2 * M_PI * kXiHp_ * dt * (xi_ - xiLow_);
  vHist_[hPos_] = float(kJetModel_ == 1 ? xi_ - xiLow_ : eq_ / esw_);
  hPos_ = (hPos_ + 1) & (kHist - 1);
  // --- The glass wall, driven by the air in the body; its flow radiates with the neck's.
  double qg = 0;
  bool anyGlass = false;
  for (const GlassBank& g : glass_) anyGlass |= g.n > 0;
  if (anyGlass) {
    double pb = bore_.s.p()[bore_.footCell()];
    {
      GlassBank& g = glass_[0];
      for (auto& z : g.hz) {  // (transposed direct form II)
        const double y = g.hb0 * pb + z[0];
        z[0] = g.hb1 * pb - g.ha1 * y + z[1];
        z[1] = g.hb0 * pb - g.ha2 * y;
        pb = y;
      }
    }
    for (int b = 0; b < kGlassBanks; ++b) {
      GlassBank& g = glass_[b];
      const double x = b ? 0 : pb, dx = x - g.x2;
      g.x2 = g.x1;
      g.x1 = x;
      for (int k = 0; k < g.n; ++k) {
        const double y = g.b0[k] * dx + g.a1[k] * g.y1[k] - g.a2[k] * g.y2[k];
        g.y2[k] = g.y1[k];
        g.y1[k] = y;
        qg += g.out[k] * y;
      }
    }
  }
  // A ceiling on the glass's sound (PJ_GLASS_CEIL: its flow's change per sample through the
  // window's radiation, 1.0; 0: none). The glass is heard 38 dB louder than it is, and when a
  // partial of the note sits on one of its modes (a jug's 1240 Hz after a leap, at the fuzz's
  // breath) it rang up to 17 x full scale at the output (fuzz seed 2; seed 7 13 x). A held scale
  // at velocity 127 reaches 0.09, random playing 1.5-2 (coincidences too): the ceiling 21 dB over
  // the music. A follower of its peak (1 ms up, 100 ms down) turns the gain down smoothly.
  if (anyGlass) {
    static const double kCeil = knob("PJ_GLASS_CEIL", 1.0);
    double gWin = 0;  // (the window's radiation gain: the glass is heard through it)
    for (int r = 0; r < nRad_; ++r)
      if (radCell_[r] == -1) gWin = radGain_[r];
    const double a = std::fabs(qg - glassPrev_) * gWin;
    glassPrev_ = qg;
    glassEnv_ += (a > glassEnv_ ? glassUpA_ : glassDownA_) * (a - glassEnv_);
    if (kCeil > 0 && glassEnv_ > kCeil) qg *= kCeil / glassEnv_;
  }
  // --- Radiation: d(flow)/dt of each opening, delayed to the listener.
  float y = radiate(eq_ + qg);
  {  // Edge hiss: the turbulent jet on the labium radiates directly (a dipole,
     // intensity ~ U^6), centred near St = f h / Uj ~ 0.12, airier = more.
    // Trapezoidal state-variable band-pass, Q 0.8 (ic1 = edgeBand_, ic2 = edgeLow_);
    // g = tan(a) from the block's start, to the second order in d (a jump: exactly).
    const double a = hissA(uj_, cur_.lipH, fs_), d = a - hissA0_, t2 = 1 + hissT0_ * hissT0_;
    const double g = std::fabs(d) < 0.02 ? hissT0_ + t2 * d * (1 + hissT0_ * d) : std::tan(a), k = 1 / 0.8;
    const double a1 = 1 / (1 + g * (g + k)), a2 = g * a1, a3 = g * a2;
    const double v3 = whiteNoise() - edgeLow_;
    const double v1 = a1 * edgeBand_ + a2 * v3, v2 = edgeLow_ + a2 * edgeBand_ + a3 * v3;
    edgeBand_ = 2 * v1 - edgeBand_;
    edgeLow_ = 2 * v2 - edgeLow_;
    const double bp = v1;
    const double u = uj_ / 25;
    y += float(kEdge_ * 4e-3 * (0.25 + cur_.air * cur_.air * 2) * u * u * u * bp);
  }
  if (ringOn_) {
    // (the sounding pipe's harmonics followed; the last pipe's ringing on)
    for (int h = 0; h < kRingH; ++h) {
      Ring& t = track_[h];
      const double o = t.b0 * (y - t.x2) + t.a1 * t.y1 - t.a2 * t.y2;
      t.x2 = t.x1;
      t.x1 = y;
      t.y2 = t.y1;
      t.y1 = o;
    }
    if (ghostOn_) {
      double g = 0, e = 0;
      for (int h = 0; h < kRingH; ++h) {
        const double o = ghostA1_[h] * ghost1_[h] - ghostA2_[h] * ghost2_[h];
        ghost2_[h] = ghost1_[h];
        ghost1_[h] = o;
        g += o;
        e += o * o;
      }
      y += float(g);
      if (e < 1e-14) ghostOn_ = false;
    }
  }
  if (colOn_) {
    const double o = colB_[0] * y + colZ_[0];
    colZ_[0] = colB_[1] * y - colA_[0] * o + colZ_[1];
    colZ_[1] = colB_[2] * y - colA_[1] * o;
    y = float(o);
  }
  return finish(y);
}

}  // namespace pajupilli
