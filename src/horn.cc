#include "horn.h"
#include "lipcontact.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

#include "director.h"
#include "knob.h"
#include "popmode.h"
#include "rng.h"
#include "vmath.h"

namespace pajupilli {
namespace {

constexpr double kRho = Bore::kRho, kC = Bore::kC;
constexpr double kMouthVol = 60e-6;  // mouth cavity (m^3)
constexpr double kAirwayR = 2e5;     // lungs to mouth (Pa s / m^3)

double diameterAt(const Design& d, double x) {
  const double xm = x * 1e3;
  if (xm <= d.bore[0].x) return d.bore[0].d * 1e-3;
  for (int i = 1; i < d.nBore; ++i)
    if (xm <= d.bore[i].x) {
      const BorePoint &a = d.bore[i - 1], &b = d.bore[i];
      return 1e-3 * (a.d + (b.d - a.d) * (xm - a.x) / std::max(1e-9, b.x - a.x));
    }
  return d.bore[d.nBore - 1].d * 1e-3;
}

double smoothstep(double s) { return s * s * (3 - 2 * s); }

}  // namespace

void Horn::Mode::set(double w, double g, double dt) {
  // (I - dt/2 A)^-1 (I + dt/2 A), A = [[0, 1], [-w^2, -g]]; the force enters v.
  const double hd = 0.5 * dt, w2 = w * w;
  const double det = 1 + hd * g + hd * hd * w2;
  const double i00 = (1 + hd * g) / det, i01 = hd / det, i10 = -hd * w2 / det, i11 = 1 / det;
  t00 = i00 + i01 * (-hd * w2);
  t01 = i00 * hd + i01 * (1 - hd * g);
  t10 = i10 + i11 * (-hd * w2);
  t11 = i10 * hd + i11 * (1 - hd * g);
  b0 = i01 * dt;
  b1 = i11 * dt;
}

Horn::Horn(const Instrument& inst) : Tube(inst), lp_(*inst.design->lip) {
  const Design& d = *inst.design;
  // The brassiness in the bore itself (Bore::setNonlinear, PJ_BRASS_NL): the waves steepen as they
  // travel, the lips play against what comes back, the bell radiates what arrives; the grid laid at
  // a Courant number of PJ_BRASS_NLCOURANT (0.86: a compression up to ~15 % faster than c stays
  // stable), the shocks' viscosity PJ_BRASS_NLQ. The side chain (brassy()) is then not used.
  // Default on for trumpet and trombone (heard and approved 2026-12-10: "trumpet and trombone got better");
  // PJ_BRASS_NL=0 turns it off, PJ_BRASS_NL=1 turns it on for all brass.
  const bool nlDefault = std::strcmp(inst.name, "trumpet") == 0 || std::strcmp(inst.name, "rotary-trumpet") == 0 ||
                         std::strcmp(inst.name, "rotary-trumpet-c") == 0 || std::strcmp(inst.name, "trombone") == 0 ||
                         std::strcmp(inst.name, "german-trombone") == 0;
  const bool kNlBore = knob("PJ_BRASS_NL", nlDefault ? 1 : 0) > 0;
  // (the viscosity: 1.2 stays inside the explicit parabolic CFL limit 2 q^2 |dv|/c Courant <= 0.5,
  // whereas 2..3 blew up trombone -fuzz and damped 1-8 kHz)
  static const double kNlCourant = knob("PJ_BRASS_NLCOURANT", 0.86);
  const double kNlQ = knob("PJ_BRASS_NLQ", 1.2);
  nlBore_ = kNlBore;
  if (nlBore_ || knob("PJ_BRASS_GRID", 0) > 0) bore_.setCourant(kNlCourant);  // (PJ_BRASS_GRID: the grid alone, linear)
  {
    const double r = 48000 / fs_;
    glotA_ = 1 - fastPow(1 - 0.35, r);
    noiseA_ = 1 - fastPow(1 - 0.55, r);
    noiseHpA_ = 1 - fastPow(1 - 0.026, r);
  }
  kNoise_ = knob("PJ_LIPNOISE", 0.02);    // turbulence in the lip opening, x the flow
  kSweep_ = knob("PJ_LIPSWEEP", 1);       // the lips' swept flow
  kGlotNoise_ = knob("PJ_GLOTNOISE", 0.5);
  kQ_ = knobFrom("PJ_LIPQ", 1, 0, true, "a factor of the lips' Q");               // the lips' Q, x the design's
  kQExp_ = knob("PJ_LIPQEXP", 0.4);       // ... rising as (fl / 300 Hz)^this above 300 Hz
  kTractQ_ = knobFrom("PJ_TRACTQ", 6, 0, true, "a resonance's Q");       // the vowel's resonance (Embouchure::tract): its Q
  kEps_ = knob("PJ_LIPEPS", 0.02) * 1e-3;  // the opening's smoothing near shut (m)
  contactK_ = lipContactKnob(inst, "PJ_LIPCONTACT", 0);  // (the lips' soft contact: lipcontact.h)
  contactZ_ = lipContactKnob(inst, "PJ_LIPCONTACTZ", 0.5);
  // (PJ_LIPCONTACT_LOUD: a contact that comes with the dynamics, none up to mezzo-forte, this stiffness at ff,
  // over the plain one: blown harder, the lips close harder and meet. Without it they stop dead 0.2 mm past
  // closing, their swing's momentum lost, shut longer each cycle: a loud note flat, more the louder.)
  const FFForm* ff = brassFF(inst);  // (lipcontact.h: the ff form)
  contactLoud_ = lipContactKnob(inst, "PJ_LIPCONTACT_LOUD", ff ? ff->contact : 0);
  contactLoudZ_ = lipContactKnob(inst, "PJ_LIPCONTACT_LOUDZ", ff ? ff->contactZ : 0.5);
  // A valve's press (s): a slurring finger is quick (slower, the half-valve between the notes is a hole in the legato).
  // The tuba's large pistons travel further and weigh more: 18 ms (real valves 10-30 ms, the tuba at the slow end:
  // research/tuba.md 7), never under 12 ms however quick the practised fingers (PJ_VALVEMIN). At the trumpet's 7 ms,
  // and the practice's fingers x1.34 on that, its valve changes clicked: their 2-16 kHz 18-20 dB over the new note's
  // (2026-12-06, the owner: "ventil mechanism for tuba is too loud"). PJ_VALVESTROKE_TUBA=0.007 PJ_VALVEMIN_TUBA=0: as
  // before.
  const bool bigValves = std::strcmp(inst.family, "tuba") == 0;
  const bool wienerHorn = std::strcmp(inst.name, "wiener-horn") == 0;
  kStroke_ = lipContactKnob(inst.name, "PJ_VALVESTROKE", bigValves ? 0.018 : wienerHorn ? 0.009 : 0.007, false);
  kStrokeMin_ = lipContactKnob(inst.name, "PJ_VALVEMIN", bigValves ? 0.012 : 0, false);
  kRelease_ = knob("PJ_VALVEUP", 1.3);    // a valve's spring: the return stroke, x the press
  kMu_ = knobFrom("PJ_LIPMU", 1, 0, true, "a factor of the lips' mass");             // the lips' mass per area, x the design's
  kHk_ = knob("PJ_LIPHK", 1);             // their rest opening, x the design's
  kW_ = knob("PJ_LIPW", 1);               // their width, x the design's
  // The low register's lips (LipParams::lowHz; 0 Hz: none, as before 2026-12-04): the design's, or these.
  lowHz_ = knob("PJ_LOWLIP_HZ", lp_.lowHz);
  lowMu_ = knob("PJ_LOWLIP_MU", lp_.lowMu);
  lowW_ = knob("PJ_LOWLIP_W", lp_.lowW);
  nlLoops_ = knob("PJ_NL_LOOPS", lp_.nlLoops ? 1 : 0) > 0;
  // The second, inward-striking mode: x the design's resonance ratio (0: none), Q, share.
  kIn2_ = knob("PJ_LIP2R", 1) * lp_.r2;
  kInQ_ = knobFrom("PJ_LIP2Q", 1, 0, true, "a factor of the inward lip mode's Q") * lp_.q2;
  kInA_ = knob("PJ_LIP2A", 1) * lp_.a2;
  inA_ = kInA_;
  // The lips at the first cell's centre: the cup's volume there, the throat
  // and backbore from it on.
  const double dx = bore_.dx(), half = 0.5 * dx;
  const Design* dp = &d;
  // The horn player's hand in the bell (research/horns.md 4.3, Dell et al. 2010): the bell's last PJ_HAND_MM
  // (110) narrowed by the hand, its share of the area growing as the square of the way in to PJ_HAND_SHARE (0.45)
  // at the mouth, the aperture with it. It strengthens the resonances above ~450 Hz and lowers and darkens.
  // PJ_HORN_HAND scales it (1; 0: none, bells up, as before 2026-12-03).
  static const double kHand = knob("PJ_HORN_HAND", 1), kHandShare = knob("PJ_HAND_SHARE", 0.45),
                      kHandLen = knob("PJ_HAND_MM", 110) * 1e-3;
  const double hand = std::strcmp(inst.family, "horn") == 0 ? std::clamp(kHand * kHandShare, 0.0, 0.95) : 0.0;
  // (and the main slide pushed in for it, as a hornist tunes with the hand in: PJ_HAND_CUT_MM (32, 14.5 c) of the
  // cylinder after the valves taken out, partials 2..16 then -8 .. +9 c of F's series, where the hand left them
  // -6 .. -23; tools/brass.py's with_hand the same)
  static const double kCut = knob("PJ_HAND_CUT_MM", 32) * 1e-3;
  const double cut = hand > 0 ? kCut * hand / 0.45 : 0.0, cutAt = 1.2;
  const double endX = d.end * 1e-3 - cut;
  auto diam = [dp, hand, endX, cut, cutAt](double x) {
    const double dd = diameterAt(*dp, x < cutAt ? x : x + cut);
    if (hand <= 0 || x <= endX - kHandLen) return dd;
    const double s = std::min(1.0, (x - (endX - kHandLen)) / kHandLen);
    return dd * std::sqrt(1 - hand * s * s);
  };
  setGeometry(diam, half, endX, d.closedEnd);
  // (nonlinear from the backbore's end: the first place the bore is 0.7 of its widest before the bell's
  // last third, the trumpet's 78 mm, its leadpipe)
  int nlFrom = 0;
  if (nlBore_) {
    double wide = 0;
    for (double x = 0; x < 0.6 * endX; x += 0.002) wide = std::max(wide, diam(x));
    double x = 0;
    while (x < endX && diam(x) < 0.7 * wide) x += 0.001;
    nlFrom = std::clamp(int(x / dx + 0.5), 1, bore_.footCell() - 1);
    bore_.setNonlinear(true, kNlQ, nlFrom);
  }
  auto area = [&](double x) { const double r = 0.5 * diam(x); return M_PI * r * r; };
  // The cup, and the half cell of throat below the lips (the cell's own
  // volume, from the profile, stands for the rest of it).
  {
    double v = 0;
    constexpr int kN = 64;
    for (int j = 0; j < kN; ++j) v += area(half + (j + 0.5) / kN * half) * half / kN;
    bore_.addVolume(0, lp_.cup + v - bore_.area(0) * dx);
  }
  // Each interface's mass from the profile itself: rho / S integrated from one
  // cell centre to the next (a throat narrower than its cells has far more
  // mass than its cells' mean area gives).
  for (int i = 0; i + 1 < bore_.footCell(); ++i) {
    double inv = 0;
    constexpr int kN = 32;
    for (int j = 0; j < kN; ++j) inv += dx / kN / area((i + 0.5 + (j + 0.5) / kN) * dx);
    bore_.setInterfaceLength(i, bore_.interfaceArea(i) * inv - dx);
  }
  // The valves: each loop a bore of its own (cylindrical), n cells and two
  // links, so that the path from the port's cell a through the loop to a + 1
  // is the loop's length plus dx (the port's own interface).
  nValves_ = std::min(lp_.nValves, 4);
  for (int k = 0; k < nValves_; ++k) {
    const ValveDef& vd = lp_.valves[k];
    Valve& v = valve_[k];
    const double len = vd.len * 1e-3, dl = vd.d * 1e-3;
    v.a = std::clamp(int(vd.x * 1e-3 / dx - 0.5), 1, bore_.footCell() - 2);
    v.n = std::max(2, int(len / dx));
    v.link = 0.5 * (len - (v.n - 2) * dx);  // dx .. 1.5 dx
    v.area = 0.25 * M_PI * dl * dl;
    v.loop.reset(new Bore(fs_));
    if (nlBore_ || knob("PJ_BRASS_GRID", 0) > 0) v.loop->setCourant(kNlCourant);
    v.loop->setBore([dl](double) { return dl; }, half, v.n * dx, true, true);
    if (nlBore_) v.loop->setNonlinear(true, kNlQ);
    // The links' share of the loop's volume (they carry its mass already).
    const double extraV = 0.5 * (len - v.n * dx) * v.area;
    v.loop->addVolume(0, extraV);
    v.loop->addVolume(v.n - 1, extraV);
    v.loop->update();
    setValveCoefs(v);
  }
  // The slide's cells: those wholly inside its tubes.
  if (lp_.slide) {
    slideA_ = std::max(1, int(std::ceil(lp_.slideX0 * 1e-3 / dx)));
    slideB_ = std::min(bore_.footCell() - 1, int(lp_.slideX1 * 1e-3 / dx));
    slideLen_ = (slideB_ - slideA_) * dx;
  }
  // The room's pressure on the bell under 4 kHz (two poles, PJ_BRASS_ROOMHZ; 0: all of it): its highs
  // pass the bell whole, both ways, and ten horns 0.8 m apart in the hall rang one another up at
  // 11.1 kHz, 400 dB a second, until the guard silenced them (weaknesses.md, summary 1). What a
  // bore takes from the room to play with lies in its low partials.
  if (const double hz = knob("PJ_BRASS_ROOMHZ", 4000); hz > 0 && hz < 0.45 * fs_) {
    const double wr = std::tan(M_PI * hz / fs_), nr = 1 / (1 + M_SQRT2 * wr + wr * wr);
    roomLpG_ = wr * wr * nr;
    roomLpA1_ = 2 * (wr * wr - 1) * nr;
    roomLpA2_ = (1 - M_SQRT2 * wr + wr * wr) * nr;
  }
  if (lp_.nlLen > 0 && !nlBore_) {
    nlCell_ = std::clamp(int(lp_.nlX * 1e-3 / dx), 1, bore_.footCell() - 1);
    // A simple wave's sample at pressure p+ arrives earlier by L beta p+ / (rho c^3) (in samples x fs).
    nlK_ = nlK0_ = knob("PJ_BRASSY", 1) * lp_.nlLen * 1.2 / (kRho * kC * kC * kC) * fs_;
    // The linear wave's time from here to the bell (to line up with it).
    nlD0_ = (endX - (nlCell_ + 0.5) * dx) / kC * fs_;
    // Above the bell's cut-off the wave passes out whole: its flow grows as
    // sqrt(S) along the flare (its power kept).
    const double sc = bore_.area(nlCell_), sb = M_PI * 0.25 * std::pow(diameterAt(d, d.end * 1e-3), 2);
    nlGain_ = std::sqrt(sb / sc) * sc / (kRho * kC);
    // (PJ_TUBA_FF_BRASS=1, PJ_HORN_FF_BRASS=1, OrchestraReview Brass #3: raise tuba/horn side-chain
    // bell corner (3.6 / 3.2 kHz) and smoothly open ff brassiness radiation above mf pressure (> 1200 /
    // 2200 Pa, all of it 3300 Pa on) plus horn cuivre excess above dynHi so ff blooms without moving pp/mf or calibration; 0: prior.)
    const bool tubaFf = std::strcmp(inst.family, "tuba") == 0 && knob("PJ_TUBA_FF_BRASS", 1) > 0;
    const bool hornFf = std::strcmp(inst.family, "horn") == 0 && knob("PJ_HORN_FF_BRASS", 1) > 0;
    nlLpA_ = 1 - std::exp(-2 * M_PI * (tubaFf ? 3600.0 : hornFf ? 3200.0 : 2500.0) / fs_);
    nlLpB_ = 1 - std::exp(-2 * M_PI * std::min(8000.0, 0.3 * fs_) / fs_);
    nlEnvA_ = 1 - std::exp(-1.0 / (0.020 * fs_));
    nlFfBoost_ = tubaFf ? 2.0 : hornFf ? 1.6 : 0.0;
    nlFfLo_ = hornFf ? 2200.0 : 1200.0;
  }
  bore_.update();
  // The bell's radiation load. The bore's own (bore.cc) is Levine-Schwinger at low ka: the end
  // correction's mass 0.6133 a beside a resistance 1.505 rho c / S. Right for a flute's foot
  // (ka = 1 at 5.7 kHz), but above ka ~ 2 it tends to 1.505 rho c / S, not rho c / S: a wide
  // bell (a trombone's: ka = 1 at 510 Hz) reflected 20 % of what should all go out. Silva et
  // al. 2009 fit the unflanged pipe's reflection as -(1 + 0.167 s) / (1 + 1.393 s + 0.457 s^2),
  // s = j ka; as a circuit that is exactly the same mass and resistance (0.613 a, 1.505) with
  // a third branch beside them: 2.979 rho c / S in series with the compliance of 0.125 a of
  // the opening's air. That branch is solved here (the pressure of the last cell, trapezoidal
  // in its own state), its flow taken from the cell after the step and radiated with the rest.
  // The resonances the bores are fitted to move < 1 cent; partials 13..16 by up to +7 cents
  // and -1 dB (tools/brass.py has the same load).
  if (bore_.branch(bore_.footCell()).g > 0) {
    bellCell_ = bore_.footCell();
    const double s = bore_.area(bellCell_), a = std::sqrt(s / M_PI);
    const double r2 = 2.9792 * kRho * kC / s, c2 = 0.12512 * a * s / (kRho * kC * kC);
    bellG_ = 1 / (r2 + 0.5 / (fs_ * c2));
    bellCk_ = 1 / (fs_ * c2);
  }
  addRadiators(bellCell_ >= 0, endX);  // (the branch's flow: Tube's "window" radiator, at the bell)
  // Stopped horn & orchestral straight mute radiation filter (OrchestraReview Brass #5):
  // - horn: 2-pole HP at 950 Hz (-11..-27 dB under 500 Hz) + 2.8 kHz (+10 dB, Q 2.6) nasal buzz;
  //   active via PJ_HORN_STOPPED=1 or runtime CC 67 / MusicXML gestopft/con sord.
  // - trumpet/trombone/tuba: 2-pole HP at 1050 Hz (-13..-29 dB under 500 Hz) + 2.1 kHz (+8 dB, Q 2.2)
  //   straight mute on CC 67 / con sord.
  // - muted-trumpet (GM 60): under PJ_MUTE_STRAIGHT (auto default: non-jazz orchestral pieces,
  //   keeping Miles Davis Harmon mute for jazz/pop/ballads and solo tests), shapes the bell toward
  //   the brighter orchestral straight-mute peak (+5 dB at 2.2 kHz).
  {
    auto mkHp = [this](Biquad& q, double fc, double Q) {
      const double w0 = 2 * M_PI * fc / fs_, c = std::cos(w0), s = std::sin(w0), a = s / (2 * Q), n = 1 + a;
      q.b0 = (1 + c) / (2 * n); q.b1 = -(1 + c) / n; q.b2 = (1 + c) / (2 * n);
      q.a1 = -2 * c / n; q.a2 = (1 - a) / n;
    };
    auto mkPk = [this](Biquad& q, double fc, double Q, double db) {
      const double A = std::pow(10.0, db / 40.0), w0 = 2 * M_PI * fc / fs_, c = std::cos(w0), s = std::sin(w0);
      const double a = s / (2 * Q), n = 1 + a / A;
      q.b0 = (1 + a * A) / n; q.b1 = -2 * c / n; q.b2 = (1 - a * A) / n;
      q.a1 = -2 * c / n; q.a2 = (1 - a / A) / n;
    };
    auto mkHs = [this](Biquad& q, double fc, double Q, double db) {
      const double A = std::pow(10.0, db / 40.0), w0 = 2 * M_PI * fc / fs_, c = std::cos(w0), s = std::sin(w0);
      const double a = s / (2 * Q), sq = 2 * std::sqrt(A) * a, n = (A + 1) - (A - 1) * c + sq;
      q.b0 = A * ((A + 1) + (A - 1) * c + sq) / n; q.b1 = -2 * A * ((A - 1) + (A + 1) * c) / n;
      q.b2 = A * ((A + 1) + (A - 1) * c - sq) / n;
      q.a1 = 2 * ((A - 1) - (A + 1) * c) / n; q.a2 = ((A + 1) - (A - 1) * c - sq) / n;
    };
    auto mkLs = [this](Biquad& q, double fc, double Q, double db) {
      const double A = std::pow(10.0, db / 40.0), w0 = 2 * M_PI * fc / fs_, c = std::cos(w0), s = std::sin(w0);
      const double a = s / (2 * Q), sq = 2 * std::sqrt(A) * a, n = (A + 1) + (A - 1) * c + sq;
      q.b0 = A * ((A + 1) - (A - 1) * c + sq) / n; q.b1 = 2 * A * ((A - 1) - (A + 1) * c) / n;
      q.b2 = A * ((A + 1) - (A - 1) * c - sq) / n;
      q.a1 = -2 * ((A - 1) + (A + 1) * c) / n; q.a2 = ((A + 1) + (A - 1) * c - sq) / n;
    };
    muteIsHorn_ = std::strcmp(inst.family, "horn") == 0;
    muteIsHarmon_ = std::strcmp(inst.name, "muted-trumpet") == 0;
    muteAlpha_ = 1 - std::exp(-1.0 / (0.015 * fs_));
    if (muteIsHorn_) {
      mkHp(muteHp_, 950.0, 0.7071);
      mkPk(mutePk_, 2800.0, 2.6, 10.0);
      if (knob("PJ_HORN_STOPPED", 0) > 0) muteTarget_ = muteNow_ = 1.0;
    } else if (muteIsHarmon_) {
      mkPk(mutePk_, 2200.0, 1.8, 5.0);
      static const int kStraight = [] {
        const char* s = std::getenv("PJ_MUTE_STRAIGHT");
        if (!s || !*s || std::strcmp(s, "auto") == 0) return -1;
        if (std::strcmp(s, "off") == 0 || std::strcmp(s, "0") == 0) return 0;
        return 1;
      }();
      const bool orchStyle = !jazzPiece() && !popPiece() && !balladPiece() && pieceEra() >= 1 && pieceEra() <= 3;
      if (kStraight == 1 || (kStraight < 0 && orchStyle)) muteTarget_ = muteNow_ = 1.0;
    } else {
      mkHp(muteHp_, 1050.0, 0.7071);
      mkPk(mutePk_, 2100.0, 2.2, 8.0);
    }
    // German/orchestral brass variant radiation voicing (OrchestraReview Brass #11; unity DC,
    // applied after bell radiation so calibration and bore tuning stay untouched):
    if ((std::strcmp(inst.name, "rotary-trumpet") == 0 || std::strcmp(inst.name, "rotary-trumpet-c") == 0) &&
        knob("PJ_ROTARY_VOICE", 1) > 0) {
      mkPk(voice_[0], 950.0, 1.0, 2.0);
      mkHs(voice_[1], 3200.0, 0.75, -3.0);
      voiceN_ = 2;
    } else if (std::strcmp(inst.name, "double-horn") == 0 && knob("PJ_DOUBLE_HORN_VOICE", 1) > 0) {
      mkPk(voice_[0], 1650.0, 1.1, 2.2);
      voiceN_ = 1;
    } else if (std::strcmp(inst.name, "wiener-horn") == 0 && knob("PJ_WIENER_HORN_VOICE", 1) > 0) {
      mkPk(voice_[0], 420.0, 1.0, 2.5);
      mkHs(voice_[1], 1900.0, 0.70, -3.2);
      voiceN_ = 2;
    } else if (std::strcmp(inst.name, "german-trombone") == 0 && knob("PJ_GERMAN_TB_VOICE", 1) > 0) {
      mkPk(voice_[0], 580.0, 1.1, 2.0);
      mkHs(voice_[1], 2600.0, 0.75, -3.0);
      voiceN_ = 2;
    } else if (std::strcmp(inst.name, "f-tuba") == 0 && knob("PJ_FTUBA_VOICE", 1) > 0) {
      mkPk(voice_[0], 600.0, 1.0, 2.5);
      mkPk(voice_[1], 85.0, 0.9, -2.0);
      voiceN_ = 2;
    } else if (muteIsHarmon_ && knob("PJ_MUTE_FF_EDGE", 1) > 0) {
      // Harmon/straight mute sub-1 kHz attenuation (-8.5 dB low-shelf under 900 Hz) + cavity presence
      // (+2.5 dB @ 2.4 kHz) so G4's fundamental no longer dominates by +8..10 dB, paired with odd-symmetric
      // ff cavity brassiness in sample() (OrchestraReview Brass #5/#7; 0 restores prior).
      mkLs(voice_[0], 900.0, 0.7071, -8.5);
      mkPk(voice_[1], 2400.0, 1.4, 2.5);
      voiceN_ = 2;
      muteFfEdge_ = true;
    }
  }
  target_.tongue = 0;
  target_.lung = 0;
  target_.reed = 200;
  cur_ = target_;
  controlStep();
}

// The vowel's resonance (Embouchure::tract) at cur_.tractHz: the throat's inertance and loss, a step's share of them.
void Horn::setTract() {
  const double dt = 1 / fs_, cm = kMouthVol / (kRho * kC * kC);
  const double wt = 2 * M_PI * std::min(cur_.tractHz, 0.12 * fs_);
  const double mt = 1 / (wt * wt * cm), rt = std::sqrt(mt / cm) / kTractQ_;
  tractDtOverMt_ = dt / mt;
  tractDen_ = 1 + dt * rt / mt;
}

// One of a section (research/brass_section.md 11.3): no two instruments and mouthpieces alike.
// The cup's volume +-5 %, the lips' Q +-10 % (another player's lips), the brassiness +-12 %
// (another bore's taper, another player's loud buzz).
void Horn::vary(unsigned seat) {
  // (the registry's seed for every seat; before 2026-12-11 the first 8 kept a hand-made (0x5eed << 32) | seat, a re-roll)
  Rng r(streamSeed(Stream::kBrassBuildSeat, seat));
  auto u = [&]() { return r.sym(); };  // (a stream per seat: the seats' draws independent)
  bore_.addVolume(0, 0.05 * lp_.cup * u());
  bore_.update();
  kQ_ *= 1 + 0.10 * u();
  const double nl = 1 + 0.12 * u();
  nlK0_ *= nl;
  nlK_ *= nl;
  // (those are the side chain's, which the trumpets and trombones do not use since 2026-12-10: PJ_BRASS_NLSEAT=1 gives
  // each seat's own steepening to its bore and loops. 0, not yet heard: their seats steepen alike)
  static const bool kNlSeat = knob("PJ_BRASS_NLSEAT", 0) > 0;
  if (kNlSeat && nlBore_) {
    bore_.scaleNonlinear(nl);
    for (int k = 0; k < nValves_; ++k)
      if (valve_[k].loop) valve_[k].loop->scaleNonlinear(nl);
  }
}

void Horn::setValveCoefs(Valve& v) {
  if (v.s <= 1e-3) {
    v.cw = v.cp = 0;
    v.w1 = v.w2 = 0;
    return;
  }
  v.awake = true;
  // As Bore's interfaces: L dw/dt = dp - R w (trapezoidal in R).
  const double L = kRho * v.link / (v.area * v.s), R = 0.5 * kRho * kC / v.area * (1 / v.s - 1);
  const double d = L * fs_ + 0.5 * R;
  v.cw = float((L * fs_ - 0.5 * R) / d);
  v.cp = float(1 / d);
}

void Horn::setHoles(const char* pattern, double fingerSpeed) {
  // (a slide: a practised slur may take its time, src/hornplayer.cc: to ~3.3 x slower)
  fingerSpeed = std::clamp(fingerSpeed, lp_.slide ? 0.08 : 0.25, lp_.slide ? 6.5 : 4.0);
  if (lp_.slide && ((*pattern >= '1' && *pattern <= '7') || (*pattern >= 'A' && *pattern <= 'G'))) {
    // The slide while the note sounds (a slur: the arm hurries, research/trombone.md
    // 6: <= 40..60 ms; the lips retune at once, and at an arm's unhurried 150 ms for
    // the whole reach the note fell 250 cents under a down-slur while the bore
    // lagged): ~50 ms to the next position, 90 ms from 1st to 7th. After a rest the
    // arm has had its time (slideAhead). A glide: the player's own time (a glissando).
    // '1'..'7': the positions; 'A'..'G': the same with the trigger's loop in
    // (the positions further apart).
    // A shaded position: "+12" after the valves, mm of tube more (or less).
    double to = *pattern <= '7' ? lp_.slide[*pattern - '1'] : lp_.slide[7 + *pattern - 'A'];
    ++pattern;
    if (const char* sh = std::strpbrk(pattern, "+-")) to = std::max(0.0, to + std::atof(sh));
    if (to != slideTo_) {
      slideFrom_ = slideNow_;
      slideTo_ = to;
      slideT_ = 0;
      const double reach = std::fabs(to - slideFrom_) / std::max(1.0, lp_.slide[6]);
      slideDur_ = (0.03 + 0.06 * std::sqrt(reach)) / std::sqrt(fingerSpeed);
      if (glide_ != 0) slideDur_ = std::max(slideDur_, std::abs(glide_));
    }
  }
  const int n = int(std::strlen(pattern));
  {
    // The valves' slides, set before the note speaks: a trumpet's ring finger
    // kicks the 3rd slide out for 1+3 and 1+2+3; a shade ("+40" after the
    // valves: mm of tube) pulls the slide of the last valve pressed (a tuba
    // player's for a sharp combination).
    auto down = [&](int k) { return k < n && pattern[k] == 'x'; };
    double extra[4] = {};
    if (nValves_ >= 3 && down(0) && down(2)) extra[2] = down(1) ? lp_.ring123 : lp_.ring13;
    if (!lp_.slide)
      if (const char* sh = std::strpbrk(pattern, "+-"))
        for (int k = nValves_ - 1; k >= 0; --k)
          if (down(k)) { extra[k] += std::atof(sh); break; }
    for (int k = 0; k < nValves_; ++k) {
      Valve& v = valve_[k];
      // (Only out: a loop shorter than its cells would break the Courant limit.)
      const double st = std::max(1.0, 1 + extra[k] * 1e-3 / (v.n * bore_.dx()));
      if (v.loop->stretch(0) == st) continue;
      for (int i = 0; i < v.n; ++i) v.loop->setStretch(i, st);
      v.loop->update();
    }
  }
  for (int k = 0; k < nValves_; ++k) {
    Valve& v = valve_[k];
    const int t = k < n && pattern[k] == 'x';
    if (t == v.target) continue;
    v.target = t;
    // A finger presses in ~7 ms; the spring returns it a little slower.
    v.stroke = std::max(kStrokeMin_, kStroke_ / fingerSpeed) * (t ? 1 : kRelease_);
    // A glide: the valve moves slowly, through half-valve.
    if (glide_ != 0) v.stroke = std::max(v.stroke, std::abs(glide_));
  }
  glide_ = 0;
}

void Horn::settle() {
  // The valves down or up, the lips at the new note's tension.
  for (int k = 0; k < nValves_; ++k) {
    Valve& v = valve_[k];
    if (v.t == v.target) continue;
    v.t = v.target;
    v.s = v.t;
    bore_.setGate(v.a, 1 - v.s);
    setValveCoefs(v);
  }
  if (lp_.slide && slideT_ < 1) {
    slideT_ = 1;
    setSlide(slideTo_);
  }
  bore_.update();
  // The tongue and the glottis where the attack starts (not closing from rest first).
  tongue_ = target_.tongue;
  cur_.glottis = target_.glottis;
  cur_.reed = target_.reed;
  cur_.lipPress = target_.lipPress;
  cur_.lipQ = target_.lipQ;
  cur_.inward = target_.inward;
  cur_.tract = target_.tract;
  cur_.tractHz = target_.tractHz;
  setTract();
  cur_.noise = target_.noise;
  cur_.air = target_.air;
}

void Horn::resetAir() {
  Tube::resetAir();
  for (int k = 0; k < nValves_; ++k) {
    std::memset(&valve_[k].loop->s, 0, sizeof(valve_[k].loop->s));
    valve_[k].w1 = valve_[k].w2 = 0;
    valve_[k].awake = valve_[k].cp != 0;
  }
  out_.x = out_.v = in_.x = in_.v = 0;
  h_ = dp_ = u_ = pm_ = ut_ = 0;
  bellPc_ = bellW_ = 0;
  glotLp_ = noiseLp_ = noiseHp_ = 0;
  nlIn_ = nlOut_ = 0;
  nlMax_ = -1e9;
  nlPrev_ = nlPrev2_ = nlLp1_ = nlLp2_ = nlEnv_ = nlCuivre_ = 0;
  std::memset(nlVal_, 0, sizeof(nlVal_));
  std::memset(nlT_, 0, sizeof(nlT_));
  muteHp_.reset();
  mutePk_.reset();
  voice_[0].reset();
  voice_[1].reset();
}

void Horn::fadeBore(float g) {
  auto fade = [g](BoreState& st) {
    for (float& x : st.pbuf) x *= g;
    for (float& x : st.ubuf) x *= g;
    for (auto& row : st.psi)
      for (float& x : row) x *= g;
    for (float& x : st.q) x *= g;
    for (float& x : st.l) x *= g;
  };
  fade(bore_.s);
  for (int k = 0; k < nValves_; ++k) fade(valve_[k].loop->s);
}

// Still: the flow and the loss states below ~1 mPa of plane-wave pressure,
// the pressure even to ~1 mPa (-130 dB re the bore's few kPa). A shut loop
// keeps the pressure it was cut off at (its air is trapped); stepping a still
// loop changes nothing, so it can stand until the valve opens again.
bool Horn::still(const Bore& b, double area) {
  const float* p = b.s.p();
  const float* u = b.s.u();
  const float zu = float(kRho * kC / area), lim = 1e-3f;
  for (int i = 0; i <= b.footCell(); ++i)
    if (std::fabs(p[i] - p[0]) > lim) return false;
  for (int i = 0; i < b.cells(); ++i) {
    float f = std::fabs(u[i]);
    for (int j = 0; j < kLossSections; ++j) f = std::max(f, std::fabs(b.s.psi[j][i]));
    if (f * zu > lim) return false;
  }
  return true;
}

void Horn::slideAhead(double secs) {
  if (!lp_.slide || slideT_ >= 1 || secs <= 0) return;
  slideT_ = std::min(1.0, slideT_ + secs / slideDur_);
  setSlide(slideFrom_ + (slideTo_ - slideFrom_) * smoothstep(slideT_));
  bore_.update();
}

double Horn::slideHeld() const {
  if (!lp_.slide || slideBendCents_ == 0 || lp_.slide[1] <= 0) return slideNow_;
  const double l0 = lp_.slide[1] / (std::exp2(1 / 12.0) - 1);
  return std::max(0.0, (l0 + slideNow_) * std::exp2(-slideBendCents_ / 1200) - l0);
}

void Horn::setSlide(double mm) {
  slideNow_ = mm;
  if (slideB_ <= slideA_) return;
  // (the wheel's bend: the air column's length, 1st position's from the table's first semitone
  // (171.9 mm for 2^(1/12)), x 2^(-cents/1200), the slide's tube carrying the difference)
  if (slideBendCents_ != 0 && lp_.slide[1] > 0) {
    const double l0 = lp_.slide[1] / (std::exp2(1 / 12.0) - 1);
    mm = std::max(0.0, (l0 + mm) * std::exp2(-slideBendCents_ / 1200) - l0);
  }
  bore_.moveStretch(slideA_, slideB_, 1 + mm * 1e-3 / slideLen_);
  // The slide's tube is more of the narrow bore for the wave to steepen in (7th: 1.2 m more).
  if (lp_.nlLen > 0) nlK_ = nlK0_ * (lp_.nlLen + mm * 1e-3) / lp_.nlLen;
}

void Horn::setSlideBend(double cents) {
  if (!lp_.slide || std::fabs(cents - slideBendCents_) < 0.05) return;
  slideBendCents_ = cents;
  setSlide(slideNow_);
  bore_.update();
}

// Burgers without dispersion: each sample of the outgoing wave travels at
// c + beta u; samples overtaken merge (a shock: the arrival times kept
// monotonic). Returns the warped wave on the output's clock, less the linear.
double Horn::brassy(double pp) {
  const long in = nlIn_++;
  // Arrival times (samples, less the common travel time): earlier by K p+.
  nlMax_ = std::max(nlMax_, in - nlK_ * pp);
  nlT_[in & (kNlRing - 1)] = nlMax_;
  nlVal_[in & (kNlRing - 1)] = float(pp);
  // Read kNlLook samples behind (a compression, arriving early, is in by then).
  const double T = double(in - kNlLook);
  if (T < 1) return 0;
  if (nlOut_ < in - kNlRing + 2) nlOut_ = in - kNlRing + 2;
  while (nlOut_ + 1 < in && nlT_[(nlOut_ + 1) & (kNlRing - 1)] <= T) ++nlOut_;
  const int a = int(nlOut_ & (kNlRing - 1)), b = int((nlOut_ + 1) & (kNlRing - 1));
  const double ta = nlT_[a], tb = nlT_[b];
  const double f = tb > ta ? std::clamp((T - ta) / (tb - ta), 0.0, 1.0) : 1.0;
  const double warped = nlVal_[a] + f * (nlVal_[b] - nlVal_[a]);
  return warped - nlVal_[(in - kNlLook) & (kNlRing - 1)];
}

void Horn::controlStep() {
  const double blockDt = 16 / fs_;
  const double a = 1 - std::exp(-blockDt / 0.002);  // 2 ms smoothing
  auto glide = [a](double& c, double t) { c += a * (t - c); };
  glide(cur_.lung, target_.lung);
  glide(cur_.noise, target_.noise);
  glide(cur_.air, target_.air);
  // The lips retune within a few ms (a slur: the tension moves first).
  cur_.reed *= std::exp((1 - std::exp(-blockDt / 0.004)) * std::log(target_.reed / cur_.reed));
  cur_.glottis += (1 - std::exp(-blockDt / 0.0005)) * (target_.glottis - cur_.glottis);
  tongue_ += (1 - std::exp(-blockDt / 0.001)) * (target_.tongue - tongue_);
  // The lips: resonance fl, rest opening hk / fl, mass mu per area.
  const double fl = std::clamp(cur_.reed, 20.0, 2000.0);
  cur_.lipPress += (1 - std::exp(-blockDt / 0.02)) * (target_.lipPress - cur_.lipPress);
  // (the lips' firmness and the vowel: as quick as the lips' tension)
  cur_.lipQ *= std::exp((1 - std::exp(-blockDt / 0.004)) * std::log(std::max(target_.lipQ, 0.05) / std::max(cur_.lipQ, 0.05)));
  cur_.tract += (1 - std::exp(-blockDt / 0.004)) * (std::clamp(target_.tract, 0.0, 1.0) - cur_.tract);
  cur_.tractHz *= std::exp((1 - std::exp(-blockDt / 0.004)) * std::log(std::max(target_.tractHz, 50.0) / std::max(cur_.tractHz, 50.0)));
  setTract();
  H_ = std::clamp(kHk_ * lp_.hk / fl * cur_.lipPress, 0.0, 3e-3);  // (a tuba's low notes: 2.5 mm)
  cur_.inward += (1 - std::exp(-blockDt / 0.02)) * (target_.inward - cur_.inward);
  inA_ = kInA_ * cur_.inward;
  // The lips' Q: higher as their tension rises (the top notes need a sharper
  // lip to speak; lower down a sharp one splits the slot in two regimes).
  const double q = lp_.q * kQ_ * fastPow(std::max(1.0, fl / 300), kQExp_) * std::clamp(cur_.lipQ, 0.2, 5.0);
  const double wl = 2 * M_PI * fl, g = wl / q;
  // Low notes: more of the lips in the cup, slacker: heavier (Elliott & Bowsher:
  // the vibrating mass falls as the tension rises).
  // Under lowHz (the note's frequency, the lips' over their design ratio) more lip, and wider: the
  // low notes' lips take a breath that would blow slack ones open (weaknesses.md 10.1, the trombone's C2).
  const double lowR = lowHz_ > 0 ? std::max(1.0, lowHz_ * lp_.fl / fl) : 1.0;
  wScale_ = lowR > 1 ? fastPow(lowR, lowW_) : 1.0;
  invMu_ = 1 / (kMu_ * lp_.mu * fastPow(std::max(1.0, 190 / fl), 0.7) * (lowR > 1 ? fastPow(lowR, lowMu_) : 1.0));
  out_.set(wl, g, 1 / fs_);
  // (PJ_LIPCONTACT, lipcontact.h: the lips shut meet as a soft contact, this many times their own
  // stiffness from the closing point on, damped PJ_LIPCONTACTZ of critical; trapezoidal, so the
  // impact falls within the step instead of a stop at a sample)
  if (contactK_ > 0) {
    shutK_ = contactK_ * wl * wl;
    shut_.set(wl * std::sqrt(1 + contactK_), g + 2 * contactZ_ * target_.contactZ * std::sqrt(contactK_) * wl, 1 / fs_);  // (the player's, each block: no state kept from the note before)
  } else if (contactLoud_ > 0) {
    const double K = contactLoud_ * target_.contactLoud;
    shutK_ = K * wl * wl;
    if (K > 0) shut_.set(wl * std::sqrt(1 + K), g + 2 * contactLoudZ_ * std::sqrt(K) * wl, 1 / fs_);
  }
  if (kIn2_ > 0) in_.set(kIn2_ * wl, kIn2_ * wl / kInQ_, 1 / fs_);
  // The valves move: the port shuts as the loop's links open.
  bool moved = false;
  for (int k = 0; k < nValves_; ++k) {
    Valve& v = valve_[k];
    if (v.t == v.target) continue;
    const double step = blockDt / v.stroke;
    v.t = v.target ? std::min(1.0, v.t + step) : std::max(0.0, v.t - step);
    v.s = smoothstep(v.t);
    bore_.setGate(v.a, 1 - v.s);
    setValveCoefs(v);
    moved = true;
  }
  if (lp_.slide && slideT_ < 1) {
    slideT_ = std::min(1.0, slideT_ + blockDt / slideDur_);
    setSlide(slideFrom_ + (slideTo_ - slideFrom_) * smoothstep(slideT_));
    moved = true;
  }
  if (moved) bore_.update();
  // A valve up: once its loop has rung down it stands still (skipped until pressed).
  for (int k = 0; k < nValves_; ++k) {
    Valve& v = valve_[k];
    if (v.cp == 0 && v.awake && still(*v.loop, v.area)) v.awake = false;
  }
  // A pressed valve's loop before the brassiness's read point is more narrow bore for the wave to
  // steepen in, as the slide's tube is (LipParams::nlLoops: the trombone's F loop, 967 mm).
  if (nlLoops_ && lp_.nlLen > 0) {
    double extra = lp_.slide ? slideNow_ * 1e-3 : 0.0;
    for (int k = 0; k < nValves_; ++k)
      if (lp_.valves[k].x < lp_.nlX) extra += valve_[k].s * lp_.valves[k].len * 1e-3;
    nlK_ = nlK0_ * (lp_.nlLen + extra) / lp_.nlLen;
  }
}

void Horn::process(float* out, int n) {
  processLoop(out, n, [this] { return Horn::sample(); }, [this] { Horn::controlStep(); }, [this] { Horn::settle(); });
}

float Horn::sample() {
  const double dt = 1 / fs_;
  // --- The lips: the pressure across them (last sample's) pushes the outward
  // mode open and the inward one shut.
  {
    const double f = dp_ * invMu_;
    if (shutK_ > 0 && out_.x < -H_) {  // (the lips pressed together: the contact's spring)
      const double fc = f - shutK_ * H_;
      const double xn = shut_.t00 * out_.x + shut_.t01 * out_.v + shut_.b0 * fc;
      out_.v = shut_.t10 * out_.x + shut_.t11 * out_.v + shut_.b1 * fc;
      out_.x = xn;
    } else {
      out_.step(f);
    }
    // Shut, they press together: no further than 0.2 mm past closing.
    if (out_.x < -H_ - 0.2e-3) {
      out_.x = -H_ - 0.2e-3;
      if (out_.v < 0) out_.v = 0;
    }
    if (kIn2_ > 0) in_.step(f);
  }
  // The opening, smoothed near shut (softplus over kEps_); the tongue behind
  // the teeth stops the air.
  {
    const double hr = H_ + out_.x - inA_ * in_.x, e = kEps_;
    h_ = (hr > 20 * e ? hr : e * std::log1p(std::exp(hr / e))) * tongue_;
  }
  // --- The mouth: lungs -> glottis -> mouth, drained by the lips' flow.
  const double ag = std::max(cur_.glottis, 1e-7);
  const double dpg = std::max(std::fabs(cur_.lung - pm_), 1.0);
  const double gg = ag * std::sqrt(2 / (kRho * dpg));
  const double gIn = 1 / (1 / gg + kAirwayR);
  const double cm = kMouthVol / (kRho * kC * kC);
  const double vg = gIn * (cur_.lung - pm_) / ag;
  glotLp_ += glotA_ * (whiteNoise() - glotLp_);
  const double hiss = kGlotNoise_ * 0.5 * kRho * vg * vg * glotLp_;
  // The vowel (Embouchure::tract): a share w of the feed through the throat's inertance, the
  // mouth's volume its spring: a resonance at tractHz the lips see (ut_ always integrated, so
  // it is in step when the tongue shapes it).
  const double w = cur_.tract;
  ut_ = (ut_ + tractDtOverMt_ * (cur_.lung + hiss - pm_)) / tractDen_;
  pm_ = (cm / dt * pm_ + (1 - w) * gIn * (cur_.lung + hiss) + w * ut_ - u_) / (cm / dt + (1 - w) * gIn);
  // --- The valve links (from this step's pressures), the bores, the links' flows.
  float* p = bore_.s.p();
  for (int k = 0; k < nValves_; ++k) {
    Valve& v = valve_[k];
    if (v.cp == 0) continue;
    const float* q = v.loop->s.p();
    v.w1 = v.cw * v.w1 + v.cp * (p[v.a] - q[0]);
    v.w2 = v.cw * v.w2 + v.cp * (q[v.n - 1] - p[v.a + 1]);
  }
  float pOld, jIn;
  stepBore(&pOld, &jIn);
  for (int k = 0; k < nValves_; ++k) {
    Valve& v = valve_[k];
    if (!v.awake) continue;
    float d0, d1;
    v.loop->step(0, &d0, &d1, 0);
    if (v.cp == 0) continue;
    bore_.inject(v.a, v.w1);
    v.loop->inject(0, -v.w1);
    v.loop->inject(v.n - 1, v.w2);
    bore_.inject(v.a + 1, -v.w2);
  }
  if (bellCell_ >= 0) {
    const double w = bellG_ * (p[bellCell_] - bellPc_);
    bellPc_ += bellCk_ * w;
    bore_.inject(bellCell_, float(w));
    bellW_ = w;
  }
  // --- The cup with the lips' flow (trapezoidal, the square root in closed form).
  const double c = bore_.compliance(ec_), beta = 0.5 * dt / c;
  const double ur = kSweep_ * wScale_ * lp_.sr * out_.v;  // the lips moving out push air into the cup
  const double A = std::sqrt(2 / kRho) * kW_ * wScale_ * lp_.width * h_;
  // (Tests: a small flow impulse, 1e-8 m^3/s per unit.)
  const double R = pm_ - pOld - beta * (jIn + ur + 1e-8 * testDp_);
  const double bA = beta * A;
  const double s = 0.5 * (-bA + std::sqrt(bA * bA + 4 * std::fabs(R)));
  const double D = R >= 0 ? s * s : -s * s;
  const double u = A * (R >= 0 ? s : -s);
  testDp_ = 0;
  // Turbulence in the opening.
  noiseLp_ += noiseA_ * (whiteNoise() - noiseLp_);
  noiseHp_ += noiseHpA_ * (noiseLp_ - noiseHp_);
  const double un = kNoise_ * (0.5 + cur_.air) * cur_.noise / 0.01 * (noiseLp_ - noiseHp_) * u;
  // Physical cup-pressure cavitation/overpressure guard (PJ_BRASS_CUP_SAFE=1): strictly identity on
  // all normal pp..ff notes (|p_cup| < 25 kPa), C1-smooth floor approaching -85 kPa (above -1 atm
  // vacuum) to stop sub-vacuum blowups and +5.9..7.2 FS spikes on extreme rapid attacks; 0: raw.
  static const bool kCupSafe = knob("PJ_BRASS_CUP_SAFE", 1) > 0;
  double pmid = pm_ - D + beta * un;
  double pNew = 2 * pmid - pOld;
  if (kCupSafe) {
    if (pNew < -45000.0) {
      pNew = -45000.0 - 40000.0 * fastTanh((-45000.0 - pNew) / 40000.0);
      pmid = 0.5 * (pOld + pNew);
    } else if (pNew > 80000.0) {
      pNew = 80000.0 + 40000.0 * fastTanh((pNew - 80000.0) / 40000.0);
      pmid = 0.5 * (pOld + pNew);
    }
  }
  p[ec_] = float(pNew);
  u_ = u + un;
  dp_ = pm_ - pmid;
  float y = radiate(bellW_);
  if (nlCell_ >= 0) {
    const float* pb = bore_.s.p();
    const float* ub = bore_.s.u();
    const int c = nlCell_;
    const double pPlus = 0.5 * (pb[c] + kRho * kC / bore_.area(c) * 0.5 * (ub[c - 1] + ub[c]));
    // The difference's flow out of the bell, radiated as the bell's (d/dt),
    // when the linear wave from here gets there (it was read kNlLook late).
    // A shock is a jump within a sample here; differentiated, a spike. Real
    // ones lose their tops in the bell (the wave spreads, the losses) and
    // radiate ~ -10 dB/oct above a 2..3 kHz transition (Fletcher & Tarnopolsky
    // 1999): a pole at 2.5 kHz and one at 8.
    nlLp1_ += nlLpA_ * (brassy(pPlus) - nlLp1_);
    nlLp2_ += nlLpB_ * (nlLp1_ - nlLp2_);
    double nlMul = 1.0;
    if (nlFfBoost_ > 0 || nlCuivre_ > 0) {
      nlEnv_ += nlEnvA_ * (std::fabs(pPlus) - nlEnv_);
      const double u = std::clamp((nlEnv_ - nlFfLo_) / 3300.0, 0.0, 1.0);
      nlMul = 1.0 + nlFfBoost_ * u * u + 3.5 * nlCuivre_;
    }
    const double q = nlGain_ * nlMul * nlLp2_;
    const int at = std::max(1, radDelay_[0] + int(std::lround(nlD0_)) - kNlLook);
    outRing_[(outPos_ + at) & (kOutRing - 1)] += float(radGain_[0] * 0.5 * (q - nlPrev2_));
    nlPrev2_ = nlPrev_;
    nlPrev_ = q;
  }
  if (muteTarget_ > 1e-4 || muteNow_ > 1e-4) {
    muteNow_ += muteAlpha_ * (muteTarget_ - muteNow_);
    const double dry = y;
    double m = muteIsHarmon_ ? mutePk_.run(dry) : mutePk_.run(muteHp_.run(dry));
    if (muteIsHorn_) m += 0.12 * std::tanh(3.5 * m) * std::fabs(m);  // (stopped horn metallic buzz)
    y = float(dry + muteNow_ * (m - dry));
  }
  for (int s = 0; s < voiceN_; ++s) y = float(voice_[s].run(y));
  if (muteFfEdge_) {
    // Odd-symmetric cavity brassiness at ff (zero DC; near linear while 15 d is small,
    // the harmonics' share greatest about 15 d = 1, and above it nearing a plain gain of 1.18).
    const double d = y, u = 15.0 * d;
    y = float(d + (0.18 / 15.0) * std::tanh(u) * std::fabs(u));
  }
  return finish(y);
}

}  // namespace pajupilli
