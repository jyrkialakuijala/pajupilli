#include "reed.h"
#include "learningbare.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstddef>
#include <string>
#include <vector>

#include "director.h"
#include "knob.h"
#include "popmode.h"
#include "vmath.h"

namespace pajupilli {
namespace {

constexpr double kRho = Bore::kRho, kC = Bore::kC;
constexpr double kMouthVol = 60e-6;  // mouth cavity (m^3)
constexpr double kAirwayR = 2e5;     // lungs to mouth (Pa s / m^3)

double designDiameterAt(const Design& d, double x) {
  const double xm = x * 1e3;
  if (xm <= d.bore[0].x) return d.bore[0].d * 1e-3;
  for (int i = 1; i < d.nBore; ++i)
    if (xm <= d.bore[i].x) {
      const BorePoint &a = d.bore[i - 1], &b = d.bore[i];
      return 1e-3 * (a.d + (b.d - a.d) * (xm - a.x) / std::max(1e-9, b.x - a.x));
    }
  return d.bore[d.nBore - 1].d * 1e-3;
}

}  // namespace

double bagpipePitchHz() {
  // (the A the pipes are tuned to, one parse for the chanter's geometry here and the drones' tuning in
  // src/reedplayer.cc: "475abc" is garbage, not 475 -- strtod to its end; an invalid value is said once)
  static const double hz = [] {
    const std::string word = knobWord("PJ_BAGPIPE_PITCH");
    const char* const bp = word.c_str();
    if (word.empty()) return 440.0;
    if (word == "highland" || word == "band") return 475.0;
    const char* end = nullptr;
    double v = 0;
    if (parseDoubleC(bp, &end, &v) && *end == '\0' && v >= 420.0 && v <= 500.0) return v;
    std::fprintf(stderr, "PJ_BAGPIPE_PITCH=%s not understood (highland, band, or the A in Hz, 420 .. 500): 440 Hz used\n", bp);
    return 440.0;
  }();
  return hz;
}

double bagpipeResampleHz() {
  static const double hz = [] {
    const double a = knob("PJ_BAGPIPE_A", 0);
    if (a == 0) return 0.0;
    if (!(a > 200 && a <= 880)) {  // (75 for 475 is said too)
      std::fprintf(stderr, "PJ_BAGPIPE_A=%g: not a pipe's A (over 200, up to 880 Hz): ignored, the pipes at %g Hz\n", a, bagpipePitchHz());
      return 0.0;
    }
    // (PJ_BAGPIPE_PITCH already builds the pipes at its A, bore, reed and drones: resampled on top, 475 and 475 put
    // the drones at 513. The one that builds the pipes is kept, lens review T526cc133.)
    if (!knobWord("PJ_BAGPIPE_PITCH").empty()) {
      std::fprintf(stderr, "PJ_BAGPIPE_A=%g and PJ_BAGPIPE_PITCH (%g Hz) both set: the pitch is moved once, by PJ_BAGPIPE_PITCH\n", a, bagpipePitchHz());
      return 0.0;
    }
    return a;
  }();
  return hz;
}

double bagpipeSoundingHz() { return bagpipeResampleHz() > 0 ? bagpipeResampleHz() : bagpipePitchHz(); }

namespace {
// The vowel's resonance in the mouth, its Q (Embouchure::tract). At 0 or under it the mouth's resistance is infinite
// or negative and the mouth's pressure runs away to NaN.
double mouthQ() {
  static const double k = knobFrom("PJ_TRACTQ", 6, 0, true, "a resonance's Q");
  return k;
}

// The blades' progressive closing an instrument has by its name, over its design's (the variants share a design):
// where they begin to meet (ReedParams::meetAt) and the contact's stiffness (ReedParams::contact).
void reedLay(const Instrument& inst, double* meetAt, double* contact) {
  // (the bassoons and the duduk have theirs in their designs; these knobs at 0 give them the hard stop back)
  const bool bassoon = std::strcmp(inst.family, "bassoon") == 0, duduk = std::strcmp(inst.name, "duduk") == 0;
  if ((bassoon && knob("PJ_BASSOON_CONTACT", 1) <= 0) || (duduk && knob("PJ_DUDUK_DARK", 1) <= 0)) *meetAt = 1, *contact = 0;
  if (std::strcmp(inst.name, "baroque-oboe") == 0 && knob("PJ_BAROQUE_OBOE", 1) > 0) *meetAt = 0.62, *contact = 0.35;
}
}  // namespace

Reed::Reed(const Instrument& inst) : Tube(inst), rp_(inst.design->reed) {
  const Design& d = *inst.design;
  {
    const double r = 48000 / fs_;
    glotA_ = 1 - fastPow(1 - 0.35, r);
    noiseA_ = 1 - fastPow(1 - 0.55, r);
    noiseHpA_ = 1 - fastPow(1 - 0.026, r);
  }
  kNoise_ = knob("PJ_REEDNOISE", 0.02);   // turbulence in the slit, x the flow
  // (the swept flow and the damping x: a negative runs the reed's solvers backwards -- the trapezoid's
  // det through zero, the implicit step's kk through it, NaN for good -- so a negative is refused with
  // the default, lens review T5753bc50. With both at least 0, det = 1 + hd g + hd^2 w2 is at least 1
  // and kk = 1 + beta ki at least 1, and neither divides by zero.)
  kSweep_ = knobFrom("PJ_REEDSWEEP", 1, 0, false, "a swept flow");  // the reed's swept flow
  kLipH_ = knob("PJ_LIPH", 0.6);          // lip force closes the reed: H ~ (lip)^-kLipH
  kGlotNoise_ = knob("PJ_GLOTNOISE", 0.5);
  // (the resonance x: at 0 the reed's mass is infinite and it never moves, under it the damping is negative)
  kFr_ = knobFrom("PJ_REEDFR", 1, 0, true, "a reed's resonance");  // the reed's resonance, x the design's
  kQr_ = knobFrom("PJ_REEDQ", 1, 0, false, "a damping");  // its damping, x the design's
  // (Experiments: a double reed's duct loss, in place of the design's.)
  psi_ = rp_.psi;
  // (the instrument's own first, then the knob over it: "auto", an empty value or a typo leave the instrument's)
  double layMeet = rp_.meetAt, layContact = rp_.contact;
  reedLay(inst, &layMeet, &layContact);
  // (PJ_CLAR_SCHOOL, german / oehler or classical / boxwood, gives every clarinet without a school of its own one, the
  // A, the E flat and the bass with the plain B flat; boehm, off, auto or unset: none. The oehler- and the classical-clarinet have theirs by name, whatever it says.)
  enum School { kBoehm, kGerman, kClassical };
  School school = kBoehm;
  if (std::strcmp(inst.name, "oehler-clarinet") == 0) school = kGerman;
  else if (std::strcmp(inst.name, "classical-clarinet") == 0) school = kClassical;
  else if (std::strcmp(inst.family, "clarinet") == 0) {
    static const School kSchool = [] {
      const char* e = std::getenv("PJ_CLAR_SCHOOL");
      const std::string v = e ? e : "";
      if (v == "classical" || v == "boxwood") return kClassical;
      if (v == "german" || v == "oehler") return kGerman;
      if (!(v.empty() || v == "auto" || v == "boehm" || v == "off" || v == "0"))
        std::fprintf(stderr, "PJ_CLAR_SCHOOL=%s not understood (boehm, german, classical, off): boehm used\n", e);
      return kBoehm;
    }();
    school = kSchool;
  }
  if (school == kClassical) layMeet = 0.68, layContact = 0.35;
  contact_ = knobFrom("PJ_REEDCONTACT", layContact, 0, false, "a contact stiffness");  // the blades' contact stiffness, x the reed's (0: the hard stop alone)
  contactAt_ = knob("PJ_REEDCONTACTAT", 0.5);  // where the blades start to meet (share of the closure)
  contactD_ = knobFrom("PJ_REEDCONTACTD", 0.5, 0, false, "a damping ratio");   // the contact's damping ratio
  meetAt_ = knob("PJ_REEDMEETAT", layMeet);  // where the blades begin to meet (share of the closure; 1: at the tip only)
  meet_ = knobFrom("PJ_REEDMEET", 1, 0, false, "an exponent of the open share");     // how the open width shrinks past it: (open share)^meet
  if (const double psi = knob("PJ_REEDPSI", -1); psi >= 0 && rp_.sd > 0) psi_ = psi;  // (a double reed's duct: a single reed has none)
  // The reed at the top: the grid's first cell centre (the mouthpiece's or the
  // reed's own volume is the first stretch of the bore profile).
  const double half = 0.5 * kC / (Bore::kCourantMax * fs_);
  const Design* dp = &d;
  // The baritone's lower joint (PJ_BARI_JOINT, 1; 0 as before 2026-12-13): holes 15..22 and the bell further down
  // the bore, by 4..14 mm at the holes and 13 mm at the bell (the cone between them stretched with them). Before, its
  // bottom notes' first resonances stood +14..+19 c (-imp, C#2..F4 written), and neither the lips nor the breath could
  // bring them down (PJ_CALSCAN: C#2 +10..+24 c over the whole player's range): the calibration starved the breath
  // (x0.70..0.85) and put the lips at their floor, and C#2..F2 spoke slowly (C#2 v64 260 ms to 90 %), sat +10..+17 c
  // and fell into their octave (D2 v40). After: -imp +0..+3 c, the notes from x0.85..1.0 breath.
  std::vector<double> jointX, jointS;
  if (std::strcmp(inst.name, "baritone-sax") == 0 && knob("PJ_BARI_JOINT", 1) > 0 && d.nHoles == 22) {
    static const double kShift[] = {0, 4, 10, 14, 12, 11, 11, 12, 13};  // mm, at holes 14 .. 22
    for (int k = 0; k < 9; ++k) {
      jointX.push_back(d.holes[13 + k].x);
      jointS.push_back(kShift[k]);
    }
  }
  // (a point of the design, mm, to where it now is, and back)
  auto moved = [&jointX, &jointS](double x) {
    if (jointX.empty() || x <= jointX[0]) return x;
    for (size_t k = 1; k < jointX.size(); ++k)
      if (x <= jointX[k]) return x + jointS[k - 1] + (jointS[k] - jointS[k - 1]) * (x - jointX[k - 1]) / (jointX[k] - jointX[k - 1]);
    return x + jointS.back();
  };
  auto unmoved = [moved](double y) {
    double lo = y - 50, hi = y;
    for (int it = 0; it < 50; ++it) (moved(0.5 * (lo + hi)) < y ? lo : hi) = 0.5 * (lo + hi);
    return 0.5 * (lo + hi);
  };
  // Highland bagpipe concert pitch scaling (PJ_BAGPIPE_PITCH, bagpipePitchHz above: 440 default,
  // "highland"/475 for modern pipe-band pitch ~+132 c; OrchestraReview World p.2502): the
  // chanter's bore, tone holes and the reed's resonance scaled alike (default 440 leaves bagpipe
  // bit-identical). Not the reed's slit, swept area and stiffness: the same reed on a shorter chanter.
  double bagS = 1.0;
  if (std::strcmp(inst.family, "bagpipe") == 0) {
    bagS = 440.0 / bagpipePitchHz();
    if (std::fabs(bagS - 1.0) > 1e-6) kFr_ /= bagS;
  }
  auto diameter = [dp, unmoved, bagS](double x) { return designDiameterAt(*dp, 1e-3 * unmoved(x * 1e3 / bagS)) * bagS; };
  setGeometry(diameter, half, 1e-3 * moved(d.end) * bagS, d.closedEnd);
  for (int i = 0; i < d.nHoles; ++i) {
    const HoleDef& h = d.holes[i];
    addHole(1e-3 * moved(h.x) * bagS, 0.5e-3 * h.d * bagS, h.t * 1e-3 * bagS, h.padH * 1e-3 * bagS, 0.5e-3 * h.cup * bagS, h.flags);
  }
  finishHoles();
  restHoles(d.notes[0].holes);
  addRadiators(false, 0);
  damUpA_ = 1.0 - std::exp(-1.0 / (0.35 * fs_));
  damDnA_ = 1.0 - std::exp(-1.0 / (0.60 * fs_));
  damLpA_ = 1.0 - std::exp(-2.0 * math::kPi * 520.0 / fs_);
  // The saxophone's bell wall (PJ_SAX_WALL=1 on, 0 -- the default -- none, as before 2026-12-06:
  // src/saxwall.h; lens review Tfbf396d1): the bore's cells over its last 2.2 bell radii.
  if (std::strcmp(inst.family, "sax") == 0 && !learningBare() && knob("PJ_SAX_WALL", 0) > 0) {
    const double dx = bore_.dx(), x0 = bore_.x0(), rEnd = 0.5 * diameter(endX_);
    const double len = 2.2 * rEnd;
    std::vector<int> cells;
    std::vector<double> xi, rad;
    for (int c = bore_.footCell(); c > ec_; --c) {
      const double x = x0 + (c + 0.5) * dx;
      if (x < endX_ - len) break;
      cells.push_back(c);
      xi.push_back(1 - (endX_ - x) / len);
      rad.push_back(0.5 * diameter(x));
    }
    if (!cells.empty()) {
      wall_ = std::make_unique<SaxWall>(fs_, cells, xi, rad, dx);
      wallOn_ = true;
    }
  }
  auto room = [&](double fc) {  // (a filter over the model's band has nothing to do; one with no place left is a fault)
    if (fc <= 0 || fc >= 0.45 * fs_) return false;
    if (mpN_ < kMaxVoiceBiquads) return true;
    std::fprintf(stderr, "%s: more voicing filters than %d places (src/reed.h): the one at %g Hz left out\n", inst.name, kMaxVoiceBiquads, fc);
    return false;
  };
  auto addPeak = [&](double fc, double q, double gdb) {
    if (!room(fc)) return;
    const double w = 2 * math::kPi * fc / fs_, cw = std::cos(w), sw = std::sin(w), al = sw / (2 * q);
    const double A = fastPow(10.0, gdb / 40.0), a0 = 1 + al / A;
    mpB_[mpN_][0] = (1 + al * A) / a0;
    mpB_[mpN_][1] = -2 * cw / a0;
    mpB_[mpN_][2] = (1 - al * A) / a0;
    mpA_[mpN_][0] = -2 * cw / a0;
    mpA_[mpN_][1] = (1 - al / A) / a0;
    ++mpN_;
  };
  auto addHighShelf = [&](double fc, double q, double gdb) {
    if (!room(fc)) return;
    const double w = 2 * math::kPi * fc / fs_, cw = std::cos(w), sw = std::sin(w), al = sw / (2 * q);
    const double A = fastPow(10.0, gdb / 40.0), sqA = 2 * std::sqrt(A) * al;
    const double a0 = (A + 1) - (A - 1) * cw + sqA;
    mpB_[mpN_][0] = A * ((A + 1) + (A - 1) * cw + sqA) / a0;
    mpB_[mpN_][1] = -2 * A * ((A - 1) + (A + 1) * cw) / a0;
    mpB_[mpN_][2] = A * ((A + 1) + (A - 1) * cw - sqA) / a0;
    mpA_[mpN_][0] = 2 * ((A - 1) - (A + 1) * cw) / a0;
    mpA_[mpN_][1] = ((A + 1) - (A - 1) * cw - sqA) / a0;
    ++mpN_;
  };
  // Saxophone mouthpiece voicing by style (PJ_SAX_MOUTHPIECE: auto, jazz/baffle, classical/chamber, off;
  // OrchestraReview Saxophones #10): a baffle lifts 2-4 kHz +4.5 dB in jazz/pop/rock/R&B while a large
  // classical chamber rolls it back -1.5 dB (~5.5-6 dB contrast between jazz and -style classical).
  if (std::strcmp(inst.family, "sax") == 0) {
    enum Piece { kAuto, kOff, kBaffle, kChamber };
    static const Piece kPiece = [] {
      const std::string v = knobWord("PJ_SAX_MOUTHPIECE");
      if (offWord(v.c_str())) return kOff;
      if (v == "jazz" || v == "baffle") return kBaffle;
      if (v == "classical" || v == "chamber") return kChamber;
      if (!(v.empty() || v == "auto" || v == "on" || v == "true" || v == "yes" || v == "1"))
        std::fprintf(stderr, "PJ_SAX_MOUTHPIECE=%s not understood (auto, jazz, baffle, classical, chamber, off): auto used\n", v.c_str());
      return kAuto;
    }();
    const bool baffle = kPiece == kBaffle || (kPiece == kAuto && (jazzPiece() || popPiece() || ampedPiece()));
    const bool chamber = kPiece == kChamber || (!baffle && kPiece == kAuto && pieceEra() >= 1 && pieceEra() <= 3);
    // (The calibration learns the bare instrument: it is kept for the next run under the binary and the knobs, not the piece.
    // Until 2026-12-20 one learned as a jazz piece began was played in every piece after it: the alto's written G#5 1.2 dB
    // softer, its lips x2.40 for 2.07.)
    if ((baffle || chamber) && !learningBare()) addPeak(baffle ? 2900.0 : 3000.0, baffle ? 0.9 : 0.8, baffle ? 4.5 : -1.5);
  }
  // German Oehler & Classical 5-key boxwood clarinet schools (OrchestraReview Flute/Clarinet #10, p.625):
  // Oehler: narrower stiffer reed & darker focused clarion (-4 dB around 3.2 kHz);
  // Classical boxwood (Mozart K. 622 / Lotz): softer progressive reed contact, warm chalumeau (+2 dB @ 760 Hz)
  // and mellow wooden upper roll-off (-5.5 dB shelf above 2.4 kHz). Default boehm leaves clarinet bit-identical.
  if (school == kClassical) {
    kQr_ *= 1.18;
    addPeak(760.0, 1.0, 2.0);
    addHighShelf(2400.0, 0.72, -5.5);
  } else if (school == kGerman) {
    kQr_ *= 1.15;
    addPeak(3200.0, 0.75, -4.0);
  }
  // The bassoon's overtones falling from its 500 Hz formant as a recorded one's do (PJ_BASSOON_WARM, 2026-12-24, the owner:
  // "less buzzy, more flowing, more conversational, more harmonic"; 1 heard and approved the same day; 0: as before). Against recorded notes G2..C#4 ours had
  // 1.5-3 kHz 15-20 dB too strong, 3-6 kHz some 20, and no setting of the reed (its contact, damping, resonance, noise)
  // moved them over 2 dB: two broad shelves, and the 1150 Hz peak and the air above 5.5 kHz going as they come. The
  // level made up (kWarmLevel), so that the parts' balance stays.
  static const double kBassoonWarm = std::clamp(knob("PJ_BASSOON_WARM", 1), 0.0, 1.0);
  // (not while the calibration learns: through it the soft C#4 was given lips that sat 40 c flat)
  const double bassoonWarm = std::strcmp(inst.name, "bassoon") == 0 && !learningBare() ? kBassoonWarm : 0.0;
  // Bassoon progressive reed contact (PJ_BASSOON_CONTACT=1, OrchestraReview Oboe/Bassoon #9): a
  // wired bassoon reed curls progressively onto its lay instead of slamming into a hard stop,
  // softening ff upper-harmonic glare and smoothing loud low-register starts; 0 restores meetAt=1, contact=0.
  // (The numbers are the designs', src/designs.cc; the knob is asked in reedLay above.)
  // Bassoon formant warmth (PJ_BASSOON_FORMANT=1, OrchestraReview Oboe/Bassoon #4) and French
  // basson / contrabassoon voicing (Oboe/Bassoon #11): Heckel bassoon dual-formant contour (+4 dB
  // @ 475 Hz, +2.5 dB @ 1150 Hz); Buffet French basson (+3.5 dB @ 1350 Hz vocal reediness, -2.5 dB
  // @ 220 Hz lighter low end); contrabassoon (+3.5 dB @ 180 Hz sub-bass, +2.0 dB @ 480 Hz).
  // (The knob is the Heckel's alone: the other two are told from it by theirs.)
  if (std::strcmp(inst.name, "bassoon") == 0 && knob("PJ_BASSOON_FORMANT", 1) > 0) {
    addPeak(475.0, 1.4, 4.0);
    addPeak(1150.0, 1.5, 2.5 * (1 - bassoonWarm));
  } else if (std::strcmp(inst.name, "french-bassoon") == 0) {
    addPeak(1350.0, 1.1, 3.5);
    addPeak(220.0, 0.8, -2.5);
  } else if (std::strcmp(inst.name, "contrabassoon") == 0) {
    addPeak(180.0, 1.0, 3.5);
    addPeak(480.0, 1.2, 2.0);
  }
  // Bassoon upper-band reed presence (PJ_BASSOON_AIR=1, OrchestraReview Oboe/Bassoon #8; the Heckel's and the French):
  // gentle +2.5 dB shelf above 5.5 kHz (unity DC, zero pitch shift) lifting upper reed sheen.
  if ((std::strcmp(inst.name, "bassoon") == 0 || std::strcmp(inst.name, "french-bassoon") == 0) && knob("PJ_BASSOON_AIR", 1) > 0)
    addHighShelf(bassoonWarm > 0 ? 2000.0 : 5500.0, bassoonWarm > 0 ? 0.6 : 0.72, bassoonWarm > 0 ? -10.0 * bassoonWarm : 2.5);
  if (bassoonWarm > 0) {
    constexpr double kWarmLevel = 8.4;  // (dB at 1)
    addHighShelf(900.0, 0.6, -10.0 * bassoonWarm);
    for (double& b : mpB_[0]) b *= std::pow(10.0, kWarmLevel * bassoonWarm / 20);
  }
  // English horn pear-bell bulb (PJ_EH_BULB=1, OrchestraReview Oboe/Bassoon #7): the liebesfuss
  // cavity lifts the 400-630 Hz warmth band (+5 dB @ 510 Hz) and eases 2 kHz (-3 dB @ 2050 Hz).
  if (std::strcmp(inst.name, "english-horn") == 0 && knob("PJ_EH_BULB", 1) > 0) {
    addPeak(510.0, 1.35, 5.0);
    addPeak(2050.0, 1.1, -3.0);
  }
  // Oboe bell lip & vent radiation (PJ_OBOE_BELL=1, OrchestraReview Oboe/Bassoon #7) and Viennese
  // / Baroque oboe variants (Oboe/Bassoon #11): Wiener Oboe (+3.5 dB @ 1050 Hz, -3.5 dB @ 2700 Hz,
  // a more damped reed); Baroque oboe (mellow woody +2.5 dB @ 880 Hz, -4.5 dB shelf above 2.1 kHz).
  if (std::strcmp(inst.name, "oboe") == 0 && knob("PJ_OBOE_BELL", 1) > 0) {
    addPeak(1250.0, 1.3, 2.5);
  } else if (std::strcmp(inst.name, "wiener-oboe") == 0) {
    kQr_ *= 1.10;  // (more damping than the oboe's; until 2026-12-20 1.15, at which its top F6 did not speak: 276 c flat, 13 dB down)
    addPeak(1050.0, 1.1, 3.5);
    addPeak(2700.0, 0.9, -3.5);
  } else if (std::strcmp(inst.name, "baroque-oboe") == 0 && knob("PJ_BAROQUE_OBOE", 1) > 0) {
    // (PJ_BAROQUE_OBOE=0: the oboe's reed and no voicing, to measure against. The same bore and keys as the oboe's:
    // a modern oboe voiced darker, not a period instrument's model.)
    addPeak(880.0, 1.0, 2.5);
    addHighShelf(2100.0, 0.75, -4.5);
  }
  // Duduk dark cylindrical character (PJ_DUDUK_DARK=1, OrchestraReview Oboe/Bassoon #10, World #6):
  // huge soft reed closing progressively onto its lay plus warm fundamental-led radiation (+4.5 dB
  // @ 420 Hz, -9 dB high shelf above 1.35 kHz) so the duduk stays mellow rather than zurna-bright.
  if (std::strcmp(inst.name, "duduk") == 0 && knob("PJ_DUDUK_DARK", 1) > 0) {
    addPeak(420.0, 0.9, 4.5);
    addHighShelf(1350.0, 0.7, -9.0);
  }
  // Renaissance shawm outdoor pirouette brilliance (PJ_SHAWM_BRIGHT=1, OrchestraReview Oboe/Bassoon #10):
  // projecting upper spectrum (+6 dB high shelf above 1.8 kHz, +2.5 dB @ 2.8 kHz) clearly above the oboe.
  if (std::strcmp(inst.name, "shawm") == 0 && knob("PJ_SHAWM_BRIGHT", 1) > 0) {
    addHighShelf(1800.0, 0.75, 6.0);
    addPeak(2800.0, 1.2, 2.5);
  }
  target_.tongue = 0;
  target_.lung = 0;
  cur_ = target_;
  controlStep();
}

void Reed::snapTract() {
  cur_.tract = std::clamp(target_.tract, 0.0, 1.0);  // (within the bounds controlStep glides in)
  cur_.tractHz = std::max(target_.tractHz, 50.0);
  cur_.tractQ = target_.tractQ;
  cur_.tractHiss = target_.tractHiss;
  static const double kTractQ = mouthQ();
  tractHissScale_ = cur_.tractQ > 0 ? std::pow(std::min(1.0, kTractQ / cur_.tractQ), cur_.tractHiss) : 1.0;
  mouthSet();
}

// The mouth's numbers for the samples to come: its compliance and the vowel's tube (Embouchure::tract; as src/horn.cc),
// none of them moving within a block.
void Reed::mouthSet() {
  // (experiments: the mouth's volume, x. 0 would leave the cavity no volume: mt = 1 / (wt^2 cm) and
  // rt = sqrt(mt / cm) divide by it, ut_ and pm_ NaN for good -- refused with the default, lens review Tfe24cd0a)
  static const double kMouthMul = knobFrom("PJ_MOUTHVOL", 1, 0, true, "a mouth's volume");
  const double dt = 1 / fs_;
  double cm = kMouthMul * kMouthVol * rp_.mouth / (kRho * kC * kC);
  if (mouthX_ != 1) cm *= mouthX_;  // (a "ku"'s mouth: setMouth)
  static const double kTractQ = mouthQ();
  const double wt = 2 * math::kPi * std::clamp(cur_.tractHz, 50.0, 0.12 * fs_);  // (0 Hz: mt infinite, pm_ NaN for good)
  const double mt = 1 / (wt * wt * cm), rt = std::sqrt(mt / cm) / (cur_.tractQ > 0 ? cur_.tractQ : kTractQ);
  mouthC_ = cm;
  mouthCdt_ = cm / dt;
  vowelDt_ = dt / mt;
  vowelDen_ = 1 + dt * rt / mt;
}

void Reed::resetAir() {
  Tube::resetAir();
  if (wall_) wall_->reset(), wallQ_ = 0;
  x_ = v_ = h_ = dp_ = u_ = pm_ = ut_ = 0;
  played_ = false;  // (reset means reset: the "never blown, the reed is free" passive state again, not the
                    // damped one a first blow latched for the process, lens review T1252f257)
  glotLp_ = noiseLp_ = noiseHp_ = 0;
  if (mouthX_ != 1) setMouth(1);
  primeAt_ = primeLen_ = 0;
  slapAt_ = slapLen_ = 0;
  throatRes_ = 0;
  damEnv_ = damPh_ = damLp_ = damHz_ = damTarget_ = 0;
  // (no breath left over: it blew the reed again, damped, at the next control step)
  cur_.lung = target_.lung = 0;
  prT_ = prN_ = prG_ = prShut_ = prH_ = prK_ = prYY_ = prDD_ = prY_ = prWallPk_ = 0;
  for (int s = 0; s < kMaxVoiceBiquads; ++s) mpZ_[s][0] = mpZ_[s][1] = 0;
}

void Reed::settle() {
  Tube::settle();
  // The tongue and the glottis where the attack starts (not closing from rest first).
  tongue_ = target_.tongue;
  cur_.glottis = target_.glottis;
  cur_.reed = target_.reed;  // the lips on the reed
  cur_.reedDamp = target_.reedDamp;
  cur_.lipPress = target_.lipPress;  // (the rest opening, by the bite)
  cur_.tract = std::clamp(target_.tract, 0.0, 1.0);
  cur_.tractHz = std::max(target_.tractHz, 50.0);
  cur_.tractQ = target_.tractQ;
  cur_.tractHiss = target_.tractHiss;
  static const double kTractQ = mouthQ();
  tractHissScale_ = cur_.tractQ > 0 ? std::pow(std::min(1.0, kTractQ / cur_.tractQ), cur_.tractHiss) : 1.0;
  cur_.noise = target_.noise;
  cur_.air = target_.air;
  mouthSet();
}

void Reed::controlStep() {
  const double blockDt = 16 / fs_;
  const double a = 1 - std::exp(-blockDt / 0.002);  // 2 ms smoothing
  auto glide = [a](double& c, double t) { c += a * (t - c); };
  glide(cur_.lung, target_.lung);
  glide(cur_.reed, target_.reed);
  glide(cur_.reedDamp, target_.reedDamp);
  glide(cur_.lipPress, target_.lipPress);
  glide(cur_.noise, target_.noise);
  glide(cur_.air, target_.air);
  cur_.tract += (1 - std::exp(-blockDt / 0.004)) * (std::clamp(target_.tract, 0.0, 1.0) - cur_.tract);
  cur_.tractHz *= std::exp((1 - std::exp(-blockDt / 0.004)) * std::log(std::max(target_.tractHz, 50.0) / std::max(cur_.tractHz, 50.0)));
  cur_.tractQ = target_.tractQ;
  cur_.tractHiss = target_.tractHiss;
  static const double kTractQ = mouthQ();
  tractHissScale_ = cur_.tractQ > 0 ? std::pow(std::min(1.0, kTractQ / cur_.tractQ), cur_.tractHiss) : 1.0;
  cur_.glottis += (1 - std::exp(-blockDt / 0.0005)) * (target_.glottis - cur_.glottis);
  tongue_ += (1 - std::exp(-blockDt / 0.001)) * (target_.tongue - tongue_);
  // The lips: more force closes the reed (smaller rest opening) and stiffens
  // and damps it; the tongue on the reed damps it further.
  const double lip = std::clamp(cur_.reed, 0.2, 3.0);
  // (and the bite of the dynamics, Embouchure::lipPress: the rest opening alone, src/reedplayer.cc)
  H_ = rp_.h0 * fastPow(lip, -kLipH_) * cur_.lipPress;
  const double fr = rp_.fr * kFr_;
  const double wr = 2 * math::kPi * fr * std::pow(lip, 0.25);
  const double mu = rp_.k / (2 * math::kPi * fr) / (2 * math::kPi * fr);  // mass per area (kg/m^2)
  invMu_ = 1 / mu;
  w2_ = wr * wr;
  kEff_ = mu * w2_;  // (the stiffness per area with the lips: k H the closing pressure)
  // (The tongue rests on the reed once the player has the reed in the mouth;
  // at rest, never blown, the reed is free: the passive response, -imp. After
  // a note, a staccato tongue stop held a lightly damped reed (the shawm's)
  // closed but free to move: its swept flow and the bore rang up from silence.)
  if (cur_.lung > 1) played_ = true;
  g_ = kQr_ * rp_.qr * cur_.reedDamp * std::sqrt(lip) * wr + (played_ ? (1 - tongue_) * 3 * wr : 0);
  const double dt = 1 / fs_, hd = 0.5 * dt;
  const double det = 1 + hd * g_ + hd * hd * w2_;
  // (I - dt/2 A)^-1 (I + dt/2 A), A = [[0, 1], [-w2, -g]]; F enters v.
  const double i00 = (1 + hd * g_) / det, i01 = hd / det, i10 = -hd * w2_ / det, i11 = 1 / det;
  t00_ = i00 + i01 * (-hd * w2_);
  t01_ = i00 * hd + i01 * (1 - hd * g_);
  t10_ = i10 + i11 * (-hd * w2_);
  t11_ = i10 * hd + i11 * (1 - hd * g_);
  b0_ = i01 * dt;
  b1_ = i11 * dt;
  // The same on the lay (x past the contact point): stiffer and more damped.
  if (contact_ > 0) {
    const double w2c = w2_ * (1 + contact_), gc = g_ + 2 * contactD_ * std::sqrt(contact_ * w2_);
    const double detc = 1 + hd * gc + hd * hd * w2c;
    const double j00 = (1 + hd * gc) / detc, j01 = hd / detc, j10 = -hd * w2c / detc, j11 = 1 / detc;
    c00_ = j00 + j01 * (-hd * w2c);
    c01_ = j00 * hd + j01 * (1 - hd * gc);
    c10_ = j10 + j11 * (-hd * w2c);
    c11_ = j10 * hd + j11 * (1 - hd * gc);
    cb0_ = j01 * dt;
    cb1_ = j11 * dt;
  }
  mouthSet();
  updateHoles(blockDt);
  holeLosses();
}

void Reed::process(float* out, int n) {
  processLoop(out, n, [this] { return Reed::sample(); }, [this] { Reed::controlStep(); }, [this] { Reed::settle(); });
}

float Reed::sample() {
  const double dt = 1 / fs_;
  // --- The reed: the pressure across it (last sample's) pushes it shut.
  double rb0 = b0_, rb1 = b1_;  // (how this step's force moves the reed: PJ_REEDIMPLICIT below)
  bool stopped = false;
  {
    // (Experiments. PJ_REEDCONTACT; on by default for the designs that ask it: PJ_BASSOON_CONTACT,
    // PJ_DUDUK_DARK, the classical clarinet and the baroque oboe, src/reed.h.) A double reed's blades
    // need not slam shut: past contactAt of the closure they meet
    // progressively and the reed stiffens and is damped (Avanzini & van
    // Walstijn 2004: a reed curling onto its lay). A spring of contact x the
    // reed's own stiffness from the contact point on (implicit, trapezoidal:
    // stable however stiff). The hard stop below stays the last resort.
    // (On the oboe it took harmonics 6-10 down by 2-5 dB but sent 2-7 of 28
    // notes to another register or a reed squeal.)
    const double f = dp_ * invMu_;
    double x, v;
    const double xc = contactAt_ * H_;
    if (contact_ > 0 && x_ > xc) {
      const double fc = f + contact_ * w2_ * xc;
      x = c00_ * x_ + c01_ * v_ + cb0_ * fc;
      v = c10_ * x_ + c11_ * v_ + cb1_ * fc;
      rb0 = cb0_;
      rb1 = cb1_;
    } else {
      x = t00_ * x_ + t01_ * v_ + b0_ * f;
      v = t10_ * x_ + t11_ * v_ + b1_ * f;
    }
    x_ = x;
    v_ = v;
    // It beats on the lay (the other blade): it stops there.
    if (x_ > H_) {
      x_ = H_;
      if (v_ > 0) v_ = 0;
      stopped = true;
    }
    // Pulled open no further than about twice its rest opening.
    if (x_ < -2 * H_) {
      x_ = -2 * H_;
      if (v_ < 0) v_ = 0;
      stopped = true;
    }
  }
  // The tongue on the reed closes the slit.
  h_ = std::max(0.0, H_ - x_) * tongue_;
  // --- The mouth: lungs -> trachea -> glottis -> mouth, drained by the reed flow.
  const double ag = std::max(cur_.glottis, 1e-7);
  const double dpg = std::max(std::fabs(cur_.lung - pm_), 1.0);
  const double gg = ag * std::sqrt(2 / (kRho * dpg));
  const double gIn = 1 / (1 / gg + kAirwayR);
  const double vg = gIn * (cur_.lung - pm_) / ag;
  glotLp_ += glotA_ * (whiteNoise() - glotLp_);
  const double hiss = kGlotNoise_ * 0.5 * kRho * vg * vg * glotLp_;
  // The vowel (Embouchure::tract; as src/horn.cc): the mouth tuned by the tongue (its numbers: mouthSet).
  const double w = cur_.tract;
  // (A voiced top note's sharp resonance, Embouchure::tractQ: the breath's noise driven into it no more than into
  // the vowels' Q. Driven whole, the resonance gathered it Q-fold into a narrow band at the note: the
  // baritone's F6 wavered in level by 18 %, the calibration found it steady only at dynamics 0.5, lips x2.0 and
  // breath x0.7, 9 dB under its neighbours; scaled, 7 %, dynamics 0.45..1.0, lips x1.5, level with them.
  // The power, Embouchure::tractHiss: 1, PJ_REED_VOICEHISS; the soprano's 0, driven whole, ReedParams::voiceHiss.)
  const double hissT = hiss * tractHissScale_;
  ut_ = (ut_ + vowelDt_ * (cur_.lung + hissT - pm_)) / vowelDen_;
  pm_ = (mouthCdt_ * pm_ + (1 - w) * gIn * (cur_.lung + hiss) + w * ut_ - u_) / (mouthCdt_ + (1 - w) * gIn);
  // --- The bore, then the mouthpiece cell with the reed flow (trapezoidal).
  float pOld, jIn;
  stepBore(&pOld, &jIn);
  const double c = bore_.compliance(ec_), beta = 0.5 * dt / c;
  // Closing pushes air into the mouthpiece. (Experiments. PJ_REEDMEETAT; on by default for the
  // designs that ask it: PJ_BASSOON_CONTACT, PJ_DUDUK_DARK, the classical clarinet and the
  // baroque oboe, src/reed.h.) A double reed's blades meeting from the sides past
  // meetAt of the closure: the parts in contact sweep no more and pass no
  // flow, so the slit narrows and the flow fades out instead of stopping
  // dead at the tip. (On the oboe: 1-3 dB off harmonics 6-10; the reed still
  // crosses the last quarter of its closure within a sample or two.)
  double sweep = kSweep_ * rp_.sr, width = rp_.width;
  if (meetAt_ < 1) {
    const double xc = meetAt_ * H_;
    if (x_ > xc) {
      const double open = std::max(0.0, (H_ - x_) / (H_ - xc + 1e-12));
      sweep *= open;
      width *= fastPow(open, meet_);
    }
  }
  // (Experiments, off by default: PJ_REEDIMPLICIT.) The reed moves by last sample's pressure
  // difference and sweeps its air into this sample's cell: a lightly damped reed whose swept
  // compliance (sr / k) is large against the first cell's rang by itself at ~12.8 kHz (the
  // shawm's old 3.3 mm top, -imp, 2026-12-03; the new top rings again at twice the sweep).
  // Implicit: the swept flow answers this sample's difference D too (the reed's response to a
  // force step, rb1 / mu), solved with the slit's flow in the same quadratic; the reed then
  // corrected by the change of force. Off the stops only.
  static const bool kImplicit = knob("PJ_REEDIMPLICIT", 0) > 0;
  const double ki = kImplicit && !stopped ? sweep * rb1 * invMu_ : 0;
  const double ur = sweep * v_ - ki * dp_;
  // Flow coefficient: Bernoulli through the slit, plus a double reed's duct.
  const double wh = width * h_;
  // (a slit closing under the tongue comes by 1e-162, whose square is 0: the flow there is none)
  const double A = wh > 1e-150 ? std::sqrt(2 / kRho) / std::sqrt(1 / (wh * wh) + psi_ / (rp_.sd * rp_.sd + 1e-30)) : 0;
  // (Tests: a small flow impulse, 1e-8 m^3/s per unit: the holes stay linear.)
  double q = 1e-8 * testDp_;
  if (primeAt_ < primeLen_) {  // the start's few cycles (Hann-shaped)
    const double w = std::sin(math::kPi * primeAt_ / primeLen_);
    q -= primeAmp_ * w * w * std::sin(primeW_ * primeAt_);
    ++primeAt_;
  }
  if (slapAt_ < slapLen_) {  // zero-DC reed slap-tongue suction-release pop
    const double u = (slapAt_ + 0.5) / slapLen_, sw = std::sin(math::kPi * u);
    q -= slapAmp_ * (1.0 - 2.0 * u) * sw * sw;
    ++slapAt_;
  }
  const double R = pm_ - pOld - beta * (jIn + ur + q);
  const double bA = beta * A, kk = 1 + beta * ki;
  const double s = (-bA + std::sqrt(bA * bA + 4 * kk * std::fabs(R))) / (2 * kk);
  const double D = R >= 0 ? s * s : -s * s;
  double u = A * (R >= 0 ? s : -s);
  if (ki != 0) {
    const double df = (D - dp_) * invMu_;
    x_ = std::clamp(x_ + rb0 * df, -2 * H_, H_);
    v_ += rb1 * df;
  }
  testDp_ = 0;
  static const double kProbe = knob("PJ_REEDPROBE", 0);  // (diagnosis: s between prints to stderr; 0 none)
  if (kProbe > 0) {
    prAt_ += dt;
    prT_ += dt;
    prN_ += 1;
    prG_ += pm_ / std::max(1.0, kEff_ * H_);
    prShut_ += h_ <= 0.02 * H_ ? 1 : 0;
    prH_ += H_;
    prK_ += kEff_;
  }
  // Turbulence in the slit: a little noise on the flow.
  noiseLp_ += noiseA_ * (whiteNoise() - noiseLp_);
  noiseHp_ += noiseHpA_ * (noiseLp_ - noiseHp_);
  const double un = kNoise_ * (0.5 + cur_.air) * cur_.noise / 0.01 * (noiseLp_ - noiseHp_) * u;
  const double pmid = pm_ - D + beta * un;
  bore_.s.p()[ec_] = float(2 * pmid - pOld);
  u_ = u + un;
  dp_ = pm_ - pmid;
  if (wall_) wallQ_ = float(wall_->step(bore_));
  double rad = radiate(0);
  for (int s = 0; s < mpN_; ++s) {
    const double o = mpB_[s][0] * rad + mpZ_[s][0];
    mpZ_[s][0] = mpB_[s][1] * rad - mpA_[s][0] * o + mpZ_[s][1];
    mpZ_[s][1] = mpB_[s][2] * rad - mpA_[s][1] * o;
    rad = o;
  }
  if (throatRes_ > 1e-4) {
    // Clarinet throat-tone (written G4..Bb4) right-hand resonance-key warmth
    // (PJ_CLAR_THROAT_RES=1, OrchestraReview Flute/Clarinet p.612; odd-symmetric, zero DC).
    const double u = 4.0 * rad;
    rad += throatRes_ * (0.16 / 4.0) * std::tanh(u) * std::fabs(u);
  }
  const float y = finish(float(rad));
  if (kProbe > 0) {
    prYY_ += double(y) * y;
    prDD_ += (y - prY_) * (y - prY_);
    prY_ = y;
    if (wall_) prWallPk_ = std::max(prWallPk_, wall_->peakOverH());
    if (prT_ >= kProbe) {
      // (the instrument named, as the tongue trace and the project log name theirs: a render with several
      // reed voices interleaves their probes, lens review Tc1a90b64; which of them, and its own time since it was
      // made, lens review T24261e80)
      std::fprintf(stderr, "reedprobe %s@%p %.2f s gamma %.3f shut %.1f %% H %.3f mm k %.2e pm %.0f level %.1f dB bright %.0f Hz\n", instrument().name, static_cast<const void*>(this), prAt_,
                   prG_ / prN_, 100 * prShut_ / prN_, 1e3 * prH_ / prN_, prK_ / prN_, pm_, 10 * std::log10(prYY_ / prN_ + 1e-20),
                   fs_ / (2 * math::kPi) * 2 * std::asin(std::min(1.0, 0.5 * std::sqrt(prDD_ / (prYY_ + 1e-30)))));
      if (wall_)
        std::fprintf(stderr, "wallprobe %s@%p %.2f s peak %.3g of h, energy %.3g J, flow out %.3g m^3/s, nonlinear ran %lld samples\n",
                     instrument().name, static_cast<const void*>(this), prAt_, prWallPk_, wall_->energy(), wallQ_, static_cast<long long>(wall_->nlRuns_));
      prWallPk_ = 0;
      prT_ = prN_ = prG_ = prShut_ = prH_ = prK_ = prYY_ = prDD_ = 0;
    }
  }
  return y;
}

// Armenian duduk dam tonic drone (PJ_DUDUK_DAM, OrchestraReview World #6): soft warm cylindrical
// reed spectrum (odd-dominant + 520 Hz mellow LP) breathing gently under the solo melody.
float Reed::damSample() {
  if (!(damHz_ > 0 && (damTarget_ > 1e-5 || damEnv_ > 1e-5))) return 0;
  damEnv_ += (damTarget_ > damEnv_ ? damUpA_ : damDnA_) * (damTarget_ - damEnv_);
  damPh_ += 2.0 * math::kPi * damHz_ / fs_;
  if (damPh_ > 2.0 * math::kPi) damPh_ -= 2.0 * math::kPi;
  const double raw = std::sin(damPh_) + 0.14 * std::sin(2.0 * damPh_) + 0.32 * std::sin(3.0 * damPh_) + 0.10 * std::sin(5.0 * damPh_);
  damLp_ += damLpA_ * (raw - damLp_);
  return float(damEnv_ * damLp_ * kOut_);
}

}  // namespace pajupilli
