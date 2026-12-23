// Flue instruments on the bore waveguide: the air jet across a window drives
// the air column.
//   - The Boehm concert flute (B foot) and its family, resized from it.
//     Geometry: Pearl PF-661 measured by Dickens (UNSW), see research/keywork.md.
//   - Designs (src/designs.cc): a duct forms the jet (recorder, ocarina), or
//     the lips blow across the open top of a pipe (shakuhachi, pan flute).
//   - The blown bottles: a vessel with a neck, and its glass wall.
// Jet: the drive at the edge after Verge / Fabre / de la Cuadra, its bending by Fletcher's displacement (PJ_JETMODEL 1), see research/jet_and_losses.md.
// Player: lungs as a pressure set-point, the mouth one compliance, the tongue a
// valve, the lip slit (or the windway) a Bernoulli orifice with jet inertia
// (research/player_and_controller.md).
#pragma once

#include <cstdint>
#include <string>

#include "tube.h"

namespace pajupilli {

// What the player does with the lips and breath; set any time, smoothed inside.
// A duct instrument keeps its own jet geometry (the lip settings are ignored).
struct Embouchure {
  double lung = 0;          // lung (blowing) pressure set-point (Pa)
  double tongue = 0;        // tongue valve: 0 closed .. 1 open
  double lipH = 0.8e-3;     // lip opening height = jet thickness h (m)
  double lipWidth = 9e-3;   // lip opening width = jet width H (m)
  double jetLen = 8e-3;     // lip to edge W (m)
  double uncovered = 6e-3;  // embouchure hole width left open by the lower lip (m)
  double y0 = 0.1e-3;       // jet offset from the labium edge (m)
  double agcSwing = 1;      // (flute) jet swing AGC ceiling scale (PJ_FLUTE_LOWH3: grows with breath in low octave)
  double breathColour = 0;  // (duct/edge flutes) dynamics-driven spectral tilt (-1 pp .. +1 ff; PJ_DUCT_COLOUR)
  double noise = 0.01;      // turbulence, in units of the jet velocity
  double air = 0.35;        // 0 focused .. 1 airy: unfocused jet, edge hiss
  double glottis = 1.5e-4;  // glottal opening (m^2): 1.5 cm^2 open .. ~3 mm^2 a slit
  double face = 1;          // the face and lip load on the window: extra window
                            // length in units of 2 mm (the instrument's size)
  double reed = 1;          // (reeds) lip force on the reed, x mezzo-forte
  double reedDamp = 1;      // (reeds) the lips' damping on the reed, x (less: rolled out)
  double lipPress = 1;      // (brass) the lips pressed together: their rest opening, x; (reeds) the bite: the reed's rest opening, x
  double lipQ = 1;          // (brass) the lips' firmness: their Q, x (firmer: less damped)
  double inward = 1;        // (brass) the inward lip mode's share, x (PJ_LIP2_DYN)
  double contactZ = 1;      // (brass) the lips' contact damping, x (PJ_LIPCONTACTZ_SOFT)
  double contactLoud = 0;   // (brass) how loud, 0 mezzo-forte and under .. 1 ff: the contact that comes with it (PJ_LIPCONTACT_LOUD)
  // (brass, reeds) The vowel: the tongue shapes the mouth into a resonance (the throat's
  // inertance on the mouth's volume, src/horn.cc), tractHz; tract 0: the open mouth (a plain
  // volume, fed through the airway), 1: tuned. The players use it in a slur (src/slurs.h).
  double tract = 0;
  double tractHz = 1000;
  double tractQ = 0;  // (reeds) its Q (0: PJ_TRACTQ's, 6)
  double tractHiss = 1;  // (reeds) a sharp tract's breath noise scaled by (PJ_TRACTQ / tractQ) to this power (src/reed.cc)
};

class Flute : public Tube {
 public:
  explicit Flute(const Instrument& inst = concertFlute());

  void setEmbouchure(const Embouchure& e) { target_ = e; }
  const Embouchure& embouchure() const { return target_; }
  void selectPipe(int midi) override;
  bool duct() const { return inst_.kind == Kind::kDuct; }

  double testResponse() const override { return eq_; }
  void resetAir() override;
  // Introspection for tests.
  double mouthPressure() const { return pm_; }
  // A tongued start's burst: the lungs' pressure x (1 + amp x a skewed Gaussian in time), from `wait` s
  // on (the tongue's opening). See Flute::pulseAt.
  void startPulse(double amp, double wait);
  double jetVelocity() const { return uj_; }
  double windowFlow() const { return eq_; }
  double jetSplit() const { return ef_; }
  double windowPressure() const { return bore_.s.p()[ec_]; }

 private:
  void embouchureGeometry();
 public:
  void process(float* out, int n) override;
 private:
  void jetCoefs();
  void controlStep() override;
  void settle() override;
  float sample() override;
  double boreDiameter(double x) const;  // at x (m) from the cork face (the flute family)
  void buildDesign();
  void buildPipe(int pipe);

  // The instrument's dimensions (m).
  double cork_, head_, foot_, embLong_, embRin_, embChimney_, embA_;
  bool picc_ = false;  // (the piccolo's own bore: boreDiameter)
  double piccHead_ = 10.4, piccEnd_ = 8.4, footEndMm_ = 0;
  double channel_;  // lip channel or windway: the jet's inertia (m)
  int pipe_ = -1;   // a pan flute's pipe in use
  double noiseA_, noiseHpA_, glotA_;  // noise filters at this rate

  Embouchure target_, cur_;
  // Embouchure window branch (scalar): flow out of the bore Q, radiation flow l.
  double eq_ = 0, el_ = 0, ef_ = 0;
  double eg_ = 0, ers_ = 0, err_ = 0, ehl_ = 0, esw_ = 1e-4, ecnl_ = 0;
  // Mouth and jet.
  double pm_ = 0, uj_ = 0, tongue_ = 0;
  double pulseAmp_ = 0, pulseT_ = 0, pulseNow_ = 0, pulseStep_ = 0;  // (the burst, its slope a sample)
  static double pulseAt(double ms);
  static constexpr int kHist = 2048;
  float vHist_[kHist] = {};
  int hPos_ = 0;
  double noiseLp_ = 0, noiseHp_ = 0, glotLp_ = 0, kGlotNoise_;
  // Knobs.
  int kJetModel_;
  double kRel_, kSpread_, kJetLp_, kEtaMax_, kEmbR_, xi_ = 0, jl1_ = 0, jl2_ = 0;
  double kXiHp_, xiLow_ = 0, kVortex_ = 1;
  int kJetDisp_ = 1;
  double kCpHi_ = 0.45, kDispT_ = 0, dl1_ = 0, dl2_ = 0;
  double kAgc_ = 0, agcA_ = 0, agcEnv_ = 0;
  double kTurbIn_, kEdge_, edgeLow_ = 0, edgeBand_ = 0;
  double kJetSign_, kEtaSign_, kEmbLen_, kAlpha_, kConv_, kNoiseGain_;
  // Per block (jetCoefs): the jet's width at the edge, its growth, the edge
  // force's scale; the jet lowpass's exp(-x) and the edge hiss's tan(a) at the
  // block's start, followed through the block by their series in uj.
  double jB_ = 1e-3, jGain_ = 1, jCg_ = 1, jDd_ = 0;
  double lpX0_ = 0, lpE0_ = 1, hissA0_ = 0, hissT0_ = 0;
  double y0_ = 0, kPanAero_ = 1, kPanAim_ = 0.25;  // the jet's offset at the edge (m): see jetCoefs
  // A bottle's glass wall (thin lead crystal): its shell modes (circumferential n lobes, m half
  // waves along the body; Soedel's formula for a closed cylinder) driven by the air's pressure
  // inside through the wall's asymmetries (blown glass is never even: each mode a split pair,
  // beating), radiating as a flow beside the neck's. Bank 0 the bottle at the lips, banks 1 and 2
  // the last two, still ringing. PJ_GLASS scales the coupling (0: no wall), PJ_GLASS_H the wall's
  // thickness, PJ_GLASS_Q the damping, PJ_GLASS_DB how much louder than a real one it is heard,
  // PJ_GLASS_HAND the hand that holds it (0: none), PJ_GLASS_TUNE the lowest glass tone
  // in the note's frequencies (0: by PJ_GLASS_KEY: on the piece's key, 1, or as the thickness gives it, 0).
  void buildGlass(const PipeDef& p, int midi);
 public:
  // (Set on a thread, the bottles made there have no glass: the calibration's, its ear on the air. With the glass tuned to 14.4
  // of the note it heard the glass: F4 38 c off, its lip half closed.)
  static thread_local bool glassSilent;
 private:
  static constexpr int kGlassModes = 16;
  struct GlassBank {
    int n = 0;
    // (each mode a band-pass b0 (x - x2) / (1 - a1 z^-1 + a2 z^-2): the wall's velocity, nothing
    // at DC nor at Nyquist)
    double a1[kGlassModes], a2[kGlassModes], b0[kGlassModes], out[kGlassModes];
    double y1[kGlassModes], y2[kGlassModes], x1 = 0, x2 = 0;
    // (the drive's high-pass, two Butterworth sections at 0.6 x the lowest mode: the boost is for
    // the ringing, not the wall's push at the note far below it)
    double hb0 = 0, hb1 = 0, ha1 = 0, ha2 = 0, hz[2][2] = {};
  };
  // (the bottle at the lips, then the last two put down, ringing on undriven: a third taken up no
  // longer cuts the first's ring off)
  static constexpr int kGlassBanks = 3;
  GlassBank glass_[kGlassBanks];
  double glassEnv_ = 0, glassPrev_ = 0;  // (the glass's radiated flow rate, its peak followed: the ceiling's gain)
  double glassUpA_ = 0, glassDownA_ = 0;
  double kGlass_ = 1, kGlassH_ = 1, kGlassQ_ = 1, kGlassHand_ = 1, kGlassTune_ = 0, kGlassKey_ = 1, kGlassHeard_ = 1;
  // The pipe put down rings on (research/panflute.md 6: ~25 ms at G4): band-passes follow the sounding pipe's
  // first three harmonics in the output, and at a change of pipe their state rings on in free resonators at the
  // old pipe's own decay (PJ_PIPE_RINGON; 0: cut dead, as before 2026-12-03).
  static constexpr int kRingH = 3;
  struct Ring { double b0 = 0, a1 = 0, a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0; };
  Ring track_[kRingH];
  double ghost1_[kRingH] = {}, ghost2_[kRingH] = {}, ghostA1_[kRingH] = {}, ghostA2_[kRingH] = {};
  bool ringOn_ = false, ghostOn_ = false;
  void trackPipe(int k);
  // Duct/edge-flute breath-colour high-shelf (PJ_DUCT_COLOUR: unity DC, zero pitch shift, bypass at 0)
  // plus concert-flute headjoint voicing tilt (PJ_FLUTE_HEAD: modern/wood/soldered).
  bool colOn_ = false;
  double headColDb_ = 0;
  double colB_[3] = {1, 0, 0}, colA_[2] = {0, 0}, colZ_[2] = {0, 0};
};

}  // namespace pajupilli
