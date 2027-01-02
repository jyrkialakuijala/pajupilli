// Synth leads from analog circuits (research/synth_leads.md). The first: the
// sawtooth lead (GM 82), its core as simulated in ngspice by tools/circuit.py:
//
//   - An expo converter: a transistor's collector current, exponential in the
//     control voltage, I = Iref exp(Vcv / VT), VT = kT/q: ~18 mV per octave at
//     25 C, and the scale drifts with the voice's temperature.
//   - An op-amp integrator: the current charges C, the output ramps up.
//   - Parasitics that move the pitch (measured in SPICE): the expo
//     transistor's emitter resistance (the top flat), leakage at the summing
//     node (the bottom sharp, more so when warm). Stray capacitance, the op-
//     amp's bandwidth and the reset loop's inductance only shift it.
//   - A comparator with hysteresis (a Schmitt trigger): at the upper threshold
//     it closes a MOSFET across C; the integrator's output slews down (the
//     op-amp's slew rate) to the lower threshold, where the switch opens again.
//     The thresholds come from its resistor divider and the comparator's swing.
//
// Real time (48 kHz; the ladder 2x oversampled inside): the ramp is exact between events; a crossing is found between
// samples, the reset's dead time (the slew) is kept, and the jump is band-
// limited with a polyBLEP (two samples, one sample of delay). Against the
// SPICE netlist (tools/circuit.py saw): the same frequency law, the same
// thresholds, the dead time (0.36 us; -2 c at A7).
//
// Then a 4-pole transistor ladder low-pass (the 1969 transistor ladder; the nonlinear model of
// Huovilainen 2004: each stage a differential pair, tanh at 2 VT), its cutoff
// an exponential current (keyboard, envelope, knob), resonance by feedback;
// an OTA amplifier (CA3080-like: tanh of the input, gain by its bias current);
// envelopes as RC charges (an analog ADSR: attack charges towards 1.3 and
// switches to decay at 1).
//
// Each voice has its own parts: C within 5 %, the divider within 1 %, its own
// temperature (a few tenths of a degree from 25 C, drifting slowly). At power-
// on it tunes itself (as polyphonic analog synths do): it measures its own
// period at every C and trims the control voltage.
//
// The voices share a board (PJ_ANALOG scales all of this; 0: ideal):
//   - Parallel wires: each voice's ramp output runs past the others' summing
//     nodes (~0.5 pF to its neighbours, ~0.1 pF to the rest). A reset's 4.6 V
//     drop pushes a charge into every other integrator (a 2 mV step in its
//     ramp: pulse-coupled oscillators, which pull together near unison, as
//     Mirollo & Strogatz 1990), and the ramps' slopes a small current.
//   - The supply rail (0.3 ohm of regulator and wiring): each sounding voice
//     draws ~5 mA more; the comparator's swing and reference follow the rail
//     (a chord goes a little sharp), with the rectifier's 100 Hz ripple.
//   - The ground (0.5 mohm shared): the outputs' currents lift it under the
//     expo transistors' bases: the voices frequency-modulate each other by
//     a fraction of a cent.
//   - Heat: playing warms the board (~0.6 C per voice at full level, over
//     ~40 s); the expo converters are compensated by a tempco resistor, each
//     within 10 %, so voices drift apart a little after the autotune; the
//     leakage doubles every 10 C.
//   - The parts' own: the expo transistor's 1/f noise (a slow wander of a few
//     hundredths of a cent), the ladder pairs' offsets (~1 mV: even
//     harmonics), the OTA's control feedthrough (a thump on a fast attack)
//     and its bleed when closed (the oscillator never stops: ~-75 dB), mains
//     hum picked up at ~-90 dB.
#pragma once

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>

#include "clockosc.h"
#include "decimator.h"
#include "knob.h"
#include "knobride.h"
#include "riffplan.h"
#include "performer.h"
#include "rng.h"
#include "singer.h"
#include "tube.h"
#include "vmath.h"

namespace pajupilli {

// What lies between the core (the vibrator: the expo converter and the
// ramp) and the ladder (the resonator) in each lead: its sound circuit, and
// how the player drives it. Levels 0 = the part is absent.
struct LeadPatch {
  const char* name;
  // Sources off the core: the ramp; a comparator on it (a pulse; its
  // threshold swept by its own triangle, depth of the width); the ramp
  // rectified into a triangle and shaped by a differential pair (a sine);
  // flip-flops dividing the resets by 2 and by 4 (exact octaves below).
  double saw = 1, pulse = 0, pw = 0.5, pwm = 0, sine = 0, sub = 0, sub2 = 0;
  // A second core: its level, its interval (semitones, the CV's pre-set),
  // and the window of soft sync from the first core's reset (share of the
  // ramp: 0 = free).
  double second = 0, secondSemis = 0, syncWin = 0;
  // Hard sync (syncWin 1), swept: the second core's pitch up by the filter envelope (semitones at a full key; a soft key 0.3
  // of it) and by the file's volume line (semitones a unit of it); the note stays, the overtones move.
  double syncEnv = 0, syncBend = 0;
  double detune = 0;  // the two cores this far apart (semitones), split around the note
  // Noise from a reverse-biased junction: breath (band-passed, then a delay-
  // line comb at the note's period: pitched breath), its comb feedback; a
  // chiff (a resonant filter pinged by a burst at each attack).
  double breath = 0, comb = 0, chiff = 0;
  // Shapers: a ring modulator (the ramp times the /2 square), an asymmetric
  // diode overdrive, a mid-scoop notch after it, a sine wavefolder.
  double ring = 0, drive = 0, notch = 0, fold = 0;
  // A formant bank (4 band-passes, "oo" to "ah" with the key's speed), a
  // bucket-brigade chorus after the amplifier, a slow pitch wobble (cents).
  double formants = 0, chorus = 0, wobble = 0;
  double chorusHz = 0.5;  // (the paired chorus's sweep: PJ_CHORUS_STEREO=2)
  // Scat (the formant bank sings syllables): each attack a voiced stop (d or
  // b: a closure, a burst, the formants gliding in from the stop's locus) and
  // a vowel chosen by the key's speed: u, a, i, ei.
  double scat = 0;
  // The player: the amplifier's envelope (attack, decay s; sustain), the
  // cutoff's offset (semitones), the filter envelope's and the resonance's share.
  double ampA = 0.004, ampD = 0.35, ampS = 0.75, cutoff = 0, fltEnv = 1, resScale = 1;
  // ... the release (x the release knob's), the filter envelope's attack, decay
  // and sustain, a pitch envelope (semitones at a full-velocity strike, falling
  // with its time constant, s: a drum's skin).
  double relMul = 1, fltA = 0.006, fltD = 0.25, fltS = 0.25, pitchEnv = 0, pitchTau = 0.05;
  // 303-style accent: from velocity ~100 up, opens the filter envelope and VCA by a step
  // (>= 2: full 303 wow-circuit with shortened decay and resonance kick).
  double accent = 0;
  // The filter's output between the ladder's fourth pole (0: 24 dB an octave) and its second (1: 12, open and airy), the
  // feedback from the fourth as ever; x PJ_LADDER_TAP (1; 0: the fourth, as before 2026-12-30). The cutoff goes 7 semitones down with it: the same -3 dB point;
  // tapDb: its level made even with the fourth pole's.
  double tap = 0, tapDb = 0;
  // Diode-ladder character (0: transistor ladder; > 0: 303-style high-pass feedback + 18 dB/oct stage-0).
  double diode = 0;
  // The pads' parts (GM 89-96):
  //   - bell: the core's sine times the second core's sine (a ring modulator
  //     on two inharmonic cores: the partials at the sum and the difference),
  //     struck at each attack and dying away with bellTau (s), after the ladder;
  //   - xfmr: an output transformer whose core saturates with its flux (the
  //     voltage's integral: low notes compress, the bass thickens);
  //   - hpf: an RC high-pass before the ladder (Hz);
  //   - ensemble: three bucket-brigade lines from one input, their delays
  //     swept by a slow and a fast LFO, 120 degrees apart (a string machine's);
  //   - bow: a slip noise near each reset of the ramp (a bow letting go of the
  //     string once a period); body: the formant bank at fixed wood resonances;
  //   - xring: a Gilbert cell multiplying the ramp by the second core's ramp;
  //   - echo: a bucket-brigade delay after the amplifier, regenerating (its
  //     time in ms, its feedback), its clock's low-pass and compander in the loop;
  //   - phaser: six all-pass stages (JFETs as variable resistors) swept by a
  //     slow LFO (Hz), fed back, mixed with the dry: moving notches.
  double bell = 0, bellTau = 1.2, xfmr = 0, hpf = 0, ensemble = 0, bow = 0, body = 0, xring = 0;
  double echo = 0, echoMs = 300, echoFb = 0.5, phaser = 0, phaserRate = 0.15;
  // Singers (src/singer.h) in place of the core and the ladder: puhuja's
  // vocal tract on a glottis at the note's pitch, this many per voice.
  int singers = 0;
  // Metal pipes (pad-metallic): four tubes hanging from their tops, tuned to
  // 1, 1.2, 2.5 x the note and the key's own top ratio (1 .. 3; the upper three -9, -12, -12 dB),
  // each ringing in its bending modes (a free-free tube's: 1, 2.76, 5.40 x its own), joined at the
  // top (the ends move in every mode: the joint passes them all on); on each attack two struck by
  // felt hammers and two bowed: stick-slip friction against a bow moving at the envelope's speed.
  double pipes = 0;
  // A glass plate (-inst fx-crystal): 16 x 16, its edges joined into a torus,
  // its mass varying along x (tools/glass.py: its 64 lowest modes), struck
  // by a felt hammer at a random place at each attack; no core, no ladder.
  double plate = 0;
  // A cascade of formant resonators (pad-halo): five two-pole resonators at
  // the ranges of human speech, each feeding the next (a cascade formant
  // synthesizer's vocal tract); what each adds is heard from its own place,
  // left to right; the room's sound reaches back into all of them.
  double cascade = 0;
  // The vibrato knob's position at start (live: K6, 0..1 of its travel); -1:
  // the program's usual (0.05 of depth, ~42/127).
  double vibKnob = -1;
  // Up to three staircase oscillators, on clocks of their own or the instrument's, in place of the core (src/clockosc.h): the mixer's
  // level into the ladder (0: none); the glide of a slur (s).
  double fusion = 0, glide = 0;
  double makeup = 1;  // the output stage's gain after the amplifier (a clean, quiet mix brought up without its hum)
  // The key's speed into the sine's rounding pair and the breath (a whistle blown harder: the wave squarer,
  // more steam in it): the pair's drive 1.6 + velShape max(0, v - 0.4), the breath x (1 + velShape (v - 0.6)). 0: none.
  double velShape = 0;
  // The key's speed into the cutoff, semitones a unit of velocity about 0.6, the whole note (the filter envelope's
  // reach goes as velocity^2 and passes; this stays): 0 none.
  double velCut = 0;
  bool velBal = false;  // (GM 39/40/81/82: wider cutoff & ~10-12 dB VCA velocity span, PJ_SYNTH_VELBAL)
  ClockOscBank::Osc osc[ClockOscBank::kOsc] = {};
};

// A lead's default vibrato depth for the live start (Performer::setVibrato's
// units), or -1 for the program's usual.
double leadDefaultVibrato(const Instrument& inst);
// How clearly harmonic a lead's sound is, 0..1 (1: one clean periodic tone;
// less with detuned or chorused oscillators, ensembles, formant cascades,
// singers; least for a bell, metal pipes, glass, a drum's falling skin): the
// ensemble's just intonation moves its top note less the lower this is.
double leadClarity(const Instrument& inst);

struct LeadBoard;

class Lead : public Tube {
 public:
  explicit Lead(const Instrument& inst, bool isolated = false);
  ~Lead() override;
  // Controls, per block: the control voltage as a note (fractional MIDI,
  // sounding), cutoff (as a note, fractional), resonance 0..1, the amplifier's
  // gain 0..1 (from the envelope), the gate (envelopes run here).
  struct Controls {
    double note = 69, cutoff = 100, res = 0.3, level = 0;
    double vibDepth = 0, vibRate = 5;  // the LFO's depth (semitones, peak) and nominal rate (Hz)
    int strike = 0;    // counts the attacks (a chiff pings on each)
    double vel = 0.5;  // the attacking key's speed 0..1
    double vowel = 2, breath = 0.35;  // singers: the vowel (0 u, 1 o, 2 a, 3 e, 4 i), breathiness 0..1
    double sync = 0;                  // the second core above its interval (semitones: LeadPatch::syncEnv, syncBend)
    double blow = 0;                  // the volume line on the exciters (-1 .. 1 over its usual +-0.4; PJ_LINE_DRIVE)
    double width = 0;                 // the cores' detuning and the chorus's or ensemble's share, -1 .. 1.5 (PJ_LINE_SYNTHWIDTH)
    double ensDepth = 1;              // the ensemble's fast sweep, x its own depth (PJ_ENS_VIB)
    double detune = 1, drive = 1;     // (the knob rider's, on the clock fusion: x its detune, x its mixer)
    double attack = 0;                // the steps' LFOs reach further (src/clockosc.h, setAttack)
    bool shaped = false;              // the wave's knobs turned (src/clockosc.h, Shape)
    ClockOscBank::Shape shape;
    bool gate = false;                // a key (or the hold pedal) down: the crystal's damper off
    double peak = 0;                  // the level without the envelope (the bell's own amplifier)
    double fltOpen = 1;               // the filter envelope's reach in this note, 0..1 (the phaser's depth)
  };
  const LeadPatch& patch() const { return *patch_; }
  void setBassUnder(double u) { bassUnder_ = u; }  // (0 .. 1, gliding: the mixer's high-pass to 180 Hz, the octave below to a third)
  void setChorusSend(double g) { send_ = g; }  // (0 .. 1: the wet beside the dry; steady through a file)
  int boardIx() const { return boardIx_; }  // (its synthesizer's board, src/lead.cc)
  void setControls(const Controls& c) { ctl_ = c; }
  void reserveSide(int n) { sideCap_ = std::max<size_t>(1u << 17, n > 0 ? size_t(n) + 64 : 0); }
  void seed(unsigned s) override;
  double testResponse() const override { return bank_ ? bankLast_ : bowString_ ? bsOut_ : v_; }
  const float* takeSide(int n) override;
  void resetAir() override;
  // The core's frequency at a control voltage (as a note, no trim), measured
  // by running the core alone for a few periods (the autotune; tests).
  double measure(double note) { return measureC(note, C_); }
  double measureC(double note, double C);
  // The per-note trim from the autotune (cents added to the control voltage).
  double trim(double note) const;
  double temperature() const { return tempC_; }
  // The ladder's Q at a resonance r (feedback 4r around four one-pole
  // stages, linear: the poles at -1 + (4r)^(1/4) e^(+-i pi/4)); infinite at
  // r = 1, where it starts to oscillate. There is no separate Q: in a ladder
  // the resonance is the Q.
  static double ladderQ(double r) {
    if (r >= 1) return std::numeric_limits<double>::infinity();
    const double a = std::pow(4 * std::max(0.0, r), 0.25) * std::sqrt(0.5), re = 1 - a;
    return std::hypot(re, a) / (2 * re);
  }

 public:
  void process(float* out, int n) override;
 private:
  void controlStep() override;
  float sample() override;
  // A patch whose triangle has a twin (its sides' difference kept, 0 while there is none).
  bool sided() const {
    for (const ClockOscBank::Osc& o : patch_->osc)
      if (o.twin) return true;
    return false;
  }
  double coreStep(double& out);  // one sample of the core: the band-limited ramp
  void autotune();

  Controls ctl_;
  // The core's parts.
  double C_ = 1e-9, r3_ = 100e3, r4_ = 574.5e3, vref_ = 2.257, vsw_ = 13.32, slew_ = 13e6;
  double vhi_ = 5, vlo_ = 0.3, iref_ = 0;  // thresholds, current at A4 and 25 C
  double tempC_ = 25, tempDrift_ = 0;
  double re_ = 1.5, leak_ = 1e-9;  // the expo transistor's emitter resistance (ohm), leakage (A)
  double coreCurrent(double note, double tempC) const;
  // The board (shared by the patch's voices, or isolated for probes) and this voice's own imperfections.
  LeadBoard& board();
  const LeadBoard& board() const;
  std::unique_ptr<LeadBoard> ownBoard_;
  LeadBoard* board_ = nullptr;
  int boardIx_ = -1, id_ = -1;
  double kAnalog_ = 1;
  double tcErr_ = 0;      // the expo's tempco compensation error (share of VT's drift left)
  double vos_[5] = {};    // the ladder pairs' offsets (V)
  double ft_ = 0, bleed_ = 0;  // the OTA's control feedthrough (V at full level), closed bleed
  double jackA_ = 0, jack_ = 0, jackS_ = 0;  // the output jacks' coupling capacitors: the charge on them (mid, side)
  const LeadPatch* tapGainFor_ = nullptr;
  double tapGain_ = 1;    // (LeadPatch::tapDb)
  double cvNoise_ = 0;    // 1/f-like wander of the CV (semitones)
  // Each core's own slow drift (cents): pink, three leaky integrators (0.3, 3, 30 s) of one size, and what the autotune left
  // of it (PJ_LEAD_DRIFT x 1 c rms, within 1 c): two cores' beating never repeats. None in the basses (steady) and at seed 0.
  Rng driftRng_{0};
  double drift_[2][3] = {}, driftRest_[2] = {}, driftAmt_ = 0;
  double coreDrift(int core, double dt);  // semitones
  // The filter's own wander (cutoff in semitones, resonance in its units): not
  // a random walk but kicks of Laplace-distributed size at random moments (a
  // few a second), each pulled back by a PID loop, so the setting is right on
  // average (the integral term: no lasting bias) and is never left drifting.
  struct Wander {
    double x = 0, integ = 0, pend = 0;
    // One control block: a kick (0 most of the time), then the PID's pull;
    // the derivative term, taken implicitly, resists fast change. (A kick is a part settling, not a
    // switch: it comes in over ~5 ms. Taken in one block, the pads' gain stepped a few times a
    // second, -15 to -20 dB re their level, the most of warm's and bowed's top over 9 kHz:
    // review/pads.md 3.)
    void step(double kick, double dt) {
      constexpr double kp = 4, ki = 4, kd = 0.5;  // critically damped, ~0.5 s
      pend += kick;
      const double in = pend * (1 - std::exp(-dt / 0.005));
      pend -= in;
      integ += x * dt;
      x += (in - dt * (kp * x + ki * integ)) / (1 + kd);
    }
  } fcWander_, resWander_;
  double kWander_ = 1;
  // The voice's own vibrato LFO, free-running from power-on: a quadrature
  // oscillator (two integrators in a loop), i.e. a rotating complex number
  // z, turned by its angle each block; an amplitude loop holds |z| at 1. Each
  // note gets its own rate (uniform within 15 % of the setting), and the angle
  // and the depth wander slowly (~10 % and ~20 %, smooth, over seconds: the integrators' leakage
  // and temperature), so the voices' vibratos drift in and out of phase.
  VibWheel lfo_;  // (the wheel of src/vibwheel.h, a circuit's body)
  double lfoDepthMul_ = 1;  // its depth trimmer (the amount's resistor, within 25 %)
  double lfoStep(double rate, double dt);  // the output, Re z, -1..1
  double wanderKick(double rate, double dt);  // a Laplace kick (unit std over time) or 0
  double vhiNow_ = 5, vloNow_ = 0.3;  // thresholds on the present rail
  double xtalk_ = 0;      // the others' slopes through the wires (dV/dt on this ramp)
  // The sound circuit (LeadPatch): simple_ = the plain sawtooth (lead-saw).
  const LeadPatch* patch_;
  LeadPatch ownPatch_{""};  // (a patch changed by a knob: PJ_STRINGS_ENSEMBLE)
  std::unique_ptr<ClockOscBank> bank_;
  bool simple_ = true;
  double sound(double saw);           // the core's outputs through the patch's circuit, volts around 0
  double post(double y);              // after the ladder (volts): the chiff, the chorus
  void events(double slope, double vStart, double vPre, double d, bool reset);  // pulse, flip-flops
  // Pulse and flip-flops: naive level (+-1), band-limited output.
  double pw_ = 0.5, pwmPh_ = 0, pwmHz_ = 0.6, pulseHi_ = -1, pulseOut_ = 0;
  double bassUnder_ = 0, underLp_ = 0, underA_ = 0;  // (setBassUnder)
  double ensDepth_ = 1;  // (Controls::ensDepth, over 0.5 s)
  double ff1_ = 1, ff2_ = 1, ff1Out_ = 0, ff2Out_ = 0;
  // The second core (its own capacitor and trim), soft-synced.
  double C2_ = 1e-9, v2_ = 0.3, dead2_ = 0, slope2_ = 0, out2_ = 0, tune2_[11] = {};
  double syncMean_ = 0;  // (the cut ramp's mean off the ramp's middle, a share of the ramp)
  // Noise: breath band, the comb (pitched breath), the chiff's burst and resonator.
  double brLp_ = 0, brHp_ = 0, chiffEnv_ = 0, chiffA_ = 0, chiffB_ = 0, chiffG_ = 0, combLen_ = 100;
  int lastStrike_ = 0, bankStrike_ = 0;
  std::vector<float> comb_;
  int combPos_ = 0;
  double wob1_ = 0, wob2_ = 0;
  // Formants: 4 state-variable band-passes (trapezoidal), their g and 1/Q.
  double fmA_[4] = {}, fmB_[4] = {}, fmG_[4] = {}, fmK_[4] = {}, fmGain_[4] = {1.0, 0.7, 0.35, 0.2};
  // Scat: the syllable (vowel, its glide target, the stop: 0 d, 1 b), the
  // time since its strike, the closure's length, the source's gate, the burst.
  int scV_ = 0, scV2_ = 0, scC_ = 0;
  // (the syllable's vowel and the one it glides to: formants, levels; an a until the first)
  double scF_[2][4] = {{800, 1250, 2650, 3500}, {800, 1250, 2650, 3500}}, scG_[2][4] = {{1.0, 0.9, 0.45, 0.25}, {1.0, 0.9, 0.45, 0.25}};
  double scT_ = 1, scClose_ = 0.015, srcGain_ = 1, burst_ = 0;
  void scatFormants(double dt, double f0, double* F, double* G);
  static void scatVowel(double p, double* F, double* G);  // (on the line u - a - i)
  // The notch (a biquad, fixed), the chorus's delay line and its two LFOs.
  double nb_[5] = {}, nz_[2] = {};
  std::vector<float> bbd_;
  int bbdPos_ = 0;
  double chPh1_ = 0, chPh2_ = 0.37, bbdLp_ = 0;
  struct PairChorus {
    std::vector<float> line;
    int pos = 0;
    double ph = 0, lp = 0, hp = 0, hpA = 0;
    double step(double x, double fs, double hz, double* side);
    void reset() { std::fill(line.begin(), line.end(), 0.0f); lp = hp = 0; }
  };
  PairChorus pair_, sendPair_;  // (the patch's own; the file's send)
  double send_ = 0;
  // The pads' parts: the second core runs (for its own sound, a bell or a
  // ring); the bell's strike; the transformer's flux; the high-pass; the
  // ensemble's LFOs; the echo line; the phaser's stages.
  std::vector<Singer> singers_;
  static constexpr int kPipeModes = 12;
  int nPipe_ = 0;
  double pRe_[kPipeModes] = {}, pIm_[kPipeModes] = {}, pC_[kPipeModes] = {}, pS_[kPipeModes] = {},
         pR_[kPipeModes] = {}, pG_[kPipeModes] = {}, pW_[kPipeModes] = {};
  int pK_[kPipeModes] = {};  // each mode's pipe
  // Stereo: the left and the right microphones' projections of each mode,
  // the pipes' difference this sample, the side signal kept for the mixer.
  double pL_[kPipeModes] = {}, pRt_[kPipeModes] = {}, pipeSide_ = 0, pipeMid_ = 0;
  // Precomputed pipe mode invariants (lead.cc: avoids cosh/sinh/exp/fastPow per 16-sample block).
  double pipeR_[3] = {}, pipeG_[3] = {};
  double pipeL_[kPipeModes] = {}, pipeRt_[kPipeModes] = {}, pipeHW_[kPipeModes] = {};
  // The felt hammers: at each attack two pipes (chosen at random) are struck,
  // the others bowed. Each struck pipe: where along it (share from the top),
  // the hammer's time on it (s; negative: not yet), its contact time (s),
  // its strength; each mode's shape at the hammer.
  bool hit_[4] = {};
  double pipeTop_ = 3.5;
  // The cascade: its resonators' coefficients and states, each formant's slow
  // wander, the side signal (what each adds, at its place).
  static constexpr int kCasc = 5;
  double cA_[kCasc] = {}, cB_[kCasc] = {}, cC_[kCasc] = {}, cY1_[kCasc] = {}, cY2_[kCasc] = {}, cWander_[kCasc] = {};
  double cascSide_ = 0;
  double cBwMul_[kCasc] = {1, 1, 1, 1, 1};
  double cPan_[kCasc] = {0, -0.3, 0.7, -0.8, 0.8};
  double cF_[kCasc] = {500, 1500, 2500, 3500, 4500};  // the formants on this key (Hz, before velocity and pitch)  // each resonator's place on this key (left negative)
  // The compressor: the main oscillator's envelope (the cascade's input),
  // each resonator's contribution's envelope, each one's gain.
  double cEnvSrc_ = 0, cEnv_[kCasc] = {}, cGain_[kCasc] = {1, 1, 1, 1, 1}, cGainT_[kCasc] = {1, 1, 1, 1, 1};
  // The cascade's leveller (its gain, its target), and the samples since
  // this attack (the envelopes' memory grows with it, up to 1.5 s).
  double cLev_ = 1, cLevT_ = 1, cAge_ = 0;
  double cAttA_ = 0, cGainA_ = 0, cLevA_ = 0;  // (per-instance sample-rate time constants, not function-local statics)
  // ... and the whole sound's envelope, kept per control block (16 samples)
  // for the resonators' delayed views of it; each one's delay.
  static constexpr int kTotRing = 4096;  // blocks (~1.4 s at 48 kHz)
  float cTotRing_[kTotRing] = {};
  int cTotPos_ = 0, cTotSub_ = 0;
  double cEnvTot_ = 0, cDelay_[kCasc] = {0.23, 0.37, 0.51, 0.29, 0.44};  // s  // this attack's widths: the key's own, a little chance, the velocity
  // the highest pipe's tuning on the key struck (pipeTopRatio)
  // The glass plate: its modes (rotations), their decay, the two pickups'
  // view of each, the hammer (its weights into the modes, its time, contact,
  // strength), the last sample's difference for the sides.
  static constexpr int kGlassMax = 64;
  int nGlass_ = 0;
  double gRe_[kGlassMax] = {}, gIm_[kGlassMax] = {}, gC_[kGlassMax] = {}, gS_[kGlassMax] = {}, gR_[kGlassMax] = {};
  double gL_[kGlassMax] = {}, gRt_[kGlassMax] = {}, gG_[kGlassMax] = {};
  // Two felt hammers (their weights into the modes, times, contacts,
  // strengths) and the bow (each mode's shape at the bow's place).
  double gHW_[2][kGlassMax] = {}, gHamT_[2] = {1, 1}, gHamDur_[2] = {0.002, 0.002}, gHamAmp_[2] = {};
  double gBW_[kGlassMax] = {}, glassSide_ = 0;
  double gHomeX_[2] = {-1, -1}, gHomeY_[2] = {-1, -1};  // (each hammer's spot, the player's: chosen once)
  void glassControl(double dt);
  // The room's pressure at this instrument's place (Pa; src/room.h: the
  // reverberant field and the others' direct sound), one per sample; 0 dry.
  // The room's energy budget (pad-metallic, fx-crystal): what the modes have
  // given the room lately; the room may give back at most 90 % of it.
  double roomCredit_ = 0;
  // The bows' direction (pad-metallic: one per pipe; fx-crystal: the first):
  // +1 or -1, the bow's present share of it (it turns in ~60 ms), the time
  // to its next turn (5-9 s, each bow its own).
  double bowDir_[4] = {1, 1, 1, 1}, bowNow_[4] = {1, 1, 1, 1}, bowTurn_[4] = {7, 7, 7, 7};
  void bowStep(int k, double dt) {
    if ((bowTurn_[k] -= dt) <= 0) {
      bowDir_[k] = -bowDir_[k];
      bowTurn_[k] = 5 + 4 * (0.5 + 0.5 * urand());
    }
    bowNow_[k] += (1 - std::exp(-dt / 0.06)) * (bowDir_[k] - bowNow_[k]);
  }
  // pad-bowed's string (PJ_BOWED_STRING=1): a waveguide at the core's rate, its two parts either side of
  // the bow (the neck's, the bridge's: velocity waves), the bridge's loss a one-pole low-pass and a gain a
  // round trip; the bow on it by friction (the bow table, as the pipes' and the glass's). bsLen_: the
  // loop's length less the filter's delay (core samples); bsPress_: the bow's weight (by the velocity).
  bool bowString_ = false;
  std::vector<float> bsNeck_, bsBridge_;
  int bsPos_ = 0;
  double bsLen_ = 100, bsLp_ = 0, bsA_ = 0.5, bsG_ = 0.98, bsPress_ = 0.5, bsOut_ = 0;
  void bowStart(int k) {  // a new note: either way, its own timer
    bowDir_[k] = bowNow_[k] = urand() < 0 ? -1 : 1;
    bowTurn_[k] = 5 + 4 * (0.5 + 0.5 * urand());
  }
  double roomScale(double eOut, double lin, double quad) {
    const double outPos = std::max(0.0, eOut);
    roomCredit_ = roomCredit_ * roomLeak_ + 0.9 * outPos;
    roomOut_ += outPos;
    const double eIn = lin + quad;
    roomWanted_ += eIn;
    if (eIn <= 0 || eIn <= roomCredit_) {
      roomCredit_ -= eIn;
      roomIn_ += eIn;
      return 1.0;
    }
    double s = 0.0;
    if (quad > 1e-30) {
      const double disc = lin * lin + 4.0 * quad * std::max(0.0, roomCredit_);
      s = (-lin + std::sqrt(std::max(0.0, disc))) / (2.0 * quad);
    } else if (lin > 1e-30) {
      s = roomCredit_ / lin;
    }
    s = std::clamp(s, 0.0, 1.0);
    const double actual = lin * s + quad * s * s;
    roomCredit_ = std::max(0.0, roomCredit_ - actual);
    roomIn_ += actual;
    return s;
  }
  double roomLeak_ = 1, roomOut_ = 0, roomIn_ = 0, roomWanted_ = 0;  // (and totals: tests)
  double roomP() {
    if (roomPos_ < roomN_) pRoom_ = room_[roomPos_++];
    return pRoom_;
  }
  double glassSample();
  double hPos_[4] = {0.5, 0.5, 0.5, 0.5}, hamT_[4] = {1, 1, 1, 1}, hamDur_[4] = {0.005, 0.005, 0.005, 0.005},
         hamAmp_[4] = {}, hW_[kPipeModes] = {};
  std::vector<float> side_, sideOut_;
  size_t sideCap_ = 1u << 17;
  double pipeJoint_ = 0;
  bool core2_ = false;
  double inharm_ = 1;
  double bellEnv_ = 0, flux_ = 0, xfA_ = 0, hpLp_ = 0, hpA_ = 0, ensS_ = 0, ensF_ = 0.21;
  std::vector<float> echo_;
  int echoPos_ = 0;
  double echoLp1_ = 0, echoLp2_ = 0, echoPh_ = 0, echoLpA_ = 0;
  double apZ_[6] = {}, apA_ = 0, phY_ = 0, phPh_ = 0;
  double echoStep(double x);
  // The core's state.
  double v_ = 0.3, dead_ = 0;
  double slope_ = 0;  // dV/dt this block
  // Kept for the per-sample code: the sample's time, 1 / C, whether the patch has any of the
  // shapers after the mix (scat, breath, formants, drive, fold, the high-pass), whether it
  // uses the flip-flops (sub, sub2, ring).
  double dt_ = 1.0 / 48000, invC_ = 1e9;
  bool shaped_ = false, flipflops_ = false;
  // The circuit's own rate: the core, the sound circuit and the ladder run at os_ x the output's
  // (PJ_LEAD_OS, 2; the overdrive and the wavefolder 2 x that), brought back by dec_ (the bell's
  // product by decB_); the clocked oscillators (their own 4x), the singers and the glass at 1.
  int os_ = 1;
  double fsC_ = 48000, dtC_ = 1.0 / 48000, noiseOs_ = 1, brA1_ = 0.45, brA2_ = 0.06;
  Decimator dec_, decB_;
  // The amplifier's curve at 2x too (an oversampled voice's): up_, the curve, otaDec_; what goes
  // beside it (the closed bleed, the halo's side) as late (otaLag_ samples, a ring).
  bool otaOs_ = false;
  Interp2 up_;
  Decimator otaDec_;
  int otaLag_ = 0, lagPos_ = 0;
  std::vector<double> lagY_, lagS_, lagC_;
  // The chorus's wet in the sides, the dry in the middle (PJ_CHORUS_STEREO), and the 3-phase
  // string-machine ensemble's quadrature stereo spread (PJ_ENS_STEREO): their side now.
  double sineK_ = 1.6, sineKT_ = 1.6, sineTanhK_ = std::tanh(1.6), breathVel_ = 1;  // (velShape)
  double strikeVel_ = 0.6, blow_ = 0, grit_ = 1;
  double width_ = 0, wetMul_ = 1, dryMul_ = 1;  // (Controls::width)  // (Controls::blow)
  bool chorusStereo_ = false, chorusPair_ = false, ensStereo_ = false, xfmrPost_ = false;  // (and the transformer past the amplifier: PJ_XFMR_POST)
  double chSide_ = 0, chEc_ = 0, chEy_ = 0, chEa_ = 0, xfDc_ = 0, xfDcA_ = 0;
  // The ladder's late feedback made up (PJ_LADDER_COMP): its cutoff and resonance placed where an
  // ideal ladder's are (the resonance at the cutoff, r 1 the edge of oscillation); the resonance
  // as the ladder takes it (resEff_: its passband's make-up).
  bool ladderComp_ = true;
  double stepRate_ = 96000;
  double diodeHpA_ = 0;
  double bankLast_ = 0;
  // Per-instance cached knobs read in Lead::Lead() for in-process test isolation and bounded validation.
  double kProbeFc_ = 0, kProbeR_ = -1, kProbeIn_ = 1;
  bool kPulseDc_ = false, kPhaserEnv_ = true;
  double kPhaserFloor_ = 0.15;
  double kFusionDrive_ = 1.0, kBowedBeta_ = 0.127, kBowedSpeed_ = 0.22, kBowedStrLevel_ = 2.2, kBowedPhK_ = 3.0;
  double kBowForce_ = 50, kPipeJoint_ = 0.15, kPipeUpper_ = 0.5, kFeltDamp_ = 0.4;
  double kRoomCouple_ = 3e-5, kRoomDamp_ = 1.0;
  double kHaloRoom_ = 0.025, kHaloComp_ = 1.0, kHaloWhole_ = 2.0, kHaloLevel_ = 0.75;
  double kChorusMid_ = 0.0, kChorusSide_ = 0.5;
  double kGlassPitch_ = 1.0, kGlassPairT60_ = 0.35, kGlassBow_ = 50.0;
  float kGlassWidth_ = 0.8f, kPipeWidth_ = 0.8f;
  double kBellLv_ = 0.67;
  // The bell (pad-new-age) past the amplifier, struck (PJ_BELL_POST): its sample, its amplifier's
  // gain gliding to the strike, the main amplifier's level at the key's release.
  bool bellPost_ = true;
  double bellRaw_ = 0, bellGain_ = 0, lvOff_ = 0;
  bool gateWas_ = false;
  double vLate_ = 0.3, vBack_[2] = {0.3, 0.3};  // the ramp as late as its band-limited output (one or two back)
  // A band-limited step train (the ramp's resets, the pulse's edges, the flip-flops, the second
  // core): the naive signal, and each step's residual spread about it: the two-sample polyBLEP (the
  // integrated linear B-spline, one sample late), or with four the cubic B-spline's over four
  // samples (two late; at 2x a C7 ramp's folded content 55 -> 83 dB down, tools: blepsim).
  struct Blep {
    bool four = false;
    double z[3] = {}, c[4] = {};
    void push(double x) { z[0] = z[1]; z[1] = z[2]; z[2] = x; }
    // A step of h, d of this sample after it.
    void step(double h, double d) {
      d = std::clamp(d, 0.0, 1.0);
      const double e = 1 - d;
      if (!four) {
        c[1] += h * d * d / 2;
        c[2] -= h * e * e / 2;
        return;
      }
      const double u = d - 1, d2 = d * d, e2 = e * e, u2 = u * u;
      c[0] += h * d2 * d2 / 24;
      c[1] += h * (0.5 + 2 * u / 3 - u * u2 / 3 - u2 * u2 / 8);
      c[2] -= h * (0.5 - 2 * d / 3 + d * d2 / 3 - d2 * d2 / 8);
      c[3] -= h * e2 * e2 / 24;
    }
    double out() {
      if (!four) {
        const double o = z[1] + c[1];
        c[1] = c[2];
        c[2] = 0;
        return o;
      }
      const double o = z[0] + c[0];
      c[0] = c[1];
      c[1] = c[2];
      c[2] = c[3];
      c[3] = 0;
      return o;
    }
    void reset(double v) {
      z[0] = z[1] = z[2] = v;
      c[0] = c[1] = c[2] = c[3] = 0;
    }
  } bR_, bP_, bF1_, bF2_, b2_;
  // Autotune: cents per C (MIDI 0, 12, ... 120), interpolated.
  double tune_[11] = {};
  // Ladder (4 stages, stepped at stepRate_), amplifier.
  double yR_[4] = {}, wR_[4] = {}, y4PrevR_ = 0, fbLpR_ = 0;  // the right's ladder (a twin: src/clockosc.h)
  bool stereo_ = false;  // (a twin's right: its own ladder and amplifier)
  double xR_ = 0;  // the right's drive this sample
  double y_[4] = {}, w_[4] = {}, y4Prev_ = 0, fbLp_ = 0, g_ = 0.1, res_ = 0.3, vt2_ = 0.0514;
  // (the ladder's cutoff and resonance move sample by sample to the block's settings: per block they stepped)
  double dG_ = 0, dRes_ = 0;
  double level_ = 0;
  Rng rng_{streamSeed(Stream::kLeadBow)};
  double urand() { return rng_.sym(); }  // -1 .. 1
};

class LeadPlayer : public Performer {
 public:
  explicit LeadPlayer(Lead& l);
  void noteOn(int midi, int velocity) override;
  void noteOff(int midi) override;
  void render(float* out, int n) override;
  void setHold(bool h) override;
  void setMute(double x) override { mute_ = std::clamp(x, 0.0, 1.0); }
  // A file's sound controllers, about the patch as it is (64): CC 74 the cutoff +-24 semitones, CC 71
  // the resonance knob +-0.5, CC 73 and 72 the attack and release times x 1/16 .. 16 (2 a 16th),
  // CC 75 the filter envelope's decay x 1/4 .. 4, the amplifier's by its square root.
  void soundController(int cc, double v) override {
    const double d = (std::clamp(v, 0.0, 127.0) - 64) / 64.0;
    if (cc == 74) ctlCut_ = 24 * d;
    else if (cc == 71) ctlRes_ = 0.5 * d;
    else if (cc == 73) ctlAtk_ = std::exp2(4 * d);
    else if (cc == 72) ctlRel_ = std::exp2(4 * d);
    else if (cc == 75) ctlDec_ = std::exp2(2 * d);
    else if (cc == 93) lead_.setChorusSend((lead_.patch().chorus > 0 || lead_.patch().ensemble > 0 ? 0.4 : 0.8) * std::clamp(v, 0.0, 127.0) / 127);
  }
  void seed(unsigned s) override;
  void portamento(int fromKey, double secsPerOctave) override { portaFrom_ = fromKey; portaRate_ = secsPerOctave; }
  // The bass + lead's own knobs (research/wave_morph.md): K1 falling saw .. triangle .. rising saw, K4 triangle .. sine ..
  // square, K5 the 62 LFOs' depth, K6 noise, K7 Ah, K8 Eh, K3 Oh.
  bool setKnob(int k, double x) override;
  // (-play: src/knobride.h) Each of its settings' loudness made up: probed on a nominal voice at the part's keys.
  void setRide(const KnobRide& r);
  void setSettled(std::vector<SettledNote> n, double later) { settled_ = std::move(n); settledLater_ = later; }
  const KnobRide& ride() const { return ride_; }
  // The resonance knob (K3, 0..1) to the ladder's resonance (0..1.05).
  static double resonance(double knob) { return 1.05 * fastPow(std::clamp(knob, 0.0, 1.0), 0.6); }

 private:
  void gate(bool on, bool retrigger);
  Lead& lead_;
  bool shaped_ = false;
  ClockOscBank::Shape shape_;
  KnobRide ride_;
  void setBassUnder(double u) override { lead_.setBassUnder(u); }
  void setLevelRide(double db) override { rideTo_ = db; rideOn_ = true; }  // (a file's own CC 11, dB about 100)
  double rideTo_ = 0, rideA_ = 0, rideB_ = 0;
  bool rideOn_ = false, rideHas_ = false;
  double vibT_ = 0, bendSlow_ = 0;  // (the vibrato's clock, held back while the wheel is on its way to the note: PJ_VIB_AFTER_BEND)
  // A phrase's end let fall: the wheel's (the synth brass, PJ_SYNTHBRASS_FALL) or a lead's own as its key goes up (PJ_LEAD_FALL).
  void stepFall(double dt);
  void fallAtRelease();
  Rng fallRng_{streamSeed(Stream::kLeadSpread)};  // (the voice's own, from seed())
  double fallAt_ = -1, fallSecs_ = 0.2, fallTo_ = 0;    // (the time since it began, s, -1: none; how long it takes; how far, semitones)
  bool fallOwn_ = false, fellLast_ = false, wheelSeen_ = false;  // (a lead's own; its last phrase end fell; the file moves the wheel itself)
  double fallBend_ = 0, fallCut_ = 0, fallDb_ = 0, fallRoll_ = 0;  // (beside the wheel's bend, semitones; the filter's and the level's share; the wheel a step ago)
  double held_ = 1;  // (this note's part of a held one, 0 a stab .. 1: PJ_PAD_STAB)
  double lineVib_ = 0, endCut_ = 0;  // (the line on the vibrato, 150 ms behind; the filter closing over a phrase's last note)
  double ctlCut_ = 0, ctlRes_ = 0, ctlAtk_ = 1, ctlRel_ = 1, ctlDec_ = 1;  // (soundController)
  // This voice's own parts (PJ_VOICE_SPREAD): the filter's trim (semitones), its envelope's reach and its resonance, the
  // filter's and the amplifier's envelope capacitors.
  double trimCut_ = 0, trimEnv_ = 1, trimRes_ = 0, capFlt_ = 1, capAmp_ = 1;
  double mute_ = 0;                                           // (setMute / CC 67 soft pedal, PJ_SYNTH_MUTE)
  std::vector<SettledNote> settled_;  // (the roots and fifths' vibrato, src/riffplan.h: none or later)
  double settledLater_ = 0.4;
  void settle(int midi);
  bool probing_ = false;  // (a probe: the ride's first point held, no song)
  int stackTop_ = 0, stack_[128] = {};
  bool gate_ = false;
  // The control voltage's glide (an RC lag), as a note.
  double cv_ = 69, glideTau_ = 0;
  int portaFrom_ = -1;     // (the file's portamento: the next key slides from here, portaRate_ s an octave)
  double portaRate_ = 0;
  double tuneNow_ = 0;  // the just-intonation offset applied (cents), slewed
  int strike_ = 0;
  // The filter envelope's reach (semitones at a full-velocity key; ~ velocity^2,
  // so soft keys barely open it): PJ_FLTENV (cached once per process).
  static double defaultFltEnv() {
    static const double k = knob("PJ_FLTENV", 24);
    return k;
  }
  const double kFltEnv_ = defaultFltEnv();
  double formantNow_ = 0;  // this key's filter offset (semitones), slewed between keys
  // Envelopes: amplifier and filter (RC: attack towards 1.3, decay to sustain, release to 0).
  struct Env {
    double v = 0;
    bool attack = false;
    void step(bool gate, double a, double d, double s, double r, double dt);
  } amp_, flt_;
  double fltPeak_ = 0;  // the filter envelope's highest in this note (the phaser's depth)
  double velAmt_ = 0.5, sinceOnClock_ = 0;
  double noteVibDepth_ = 1, noteVibRate_ = 1;  // this note's vibrato (a new one each attack) ...
  WheelBloom noteBloom_{0.35, 0.6, 1, 1, 0.9, false};  // ... and its coming in (src/vibwheel.h)
  Rng rng_{4242};  // (kept: src/rng.h)
  double urand() { return rng_.sym(); }  // -1 .. 1
};

}  // namespace pajupilli
