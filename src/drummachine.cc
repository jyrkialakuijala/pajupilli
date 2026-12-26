#include "drummachine.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "kicklength.h"
#include "knob.h"
#include "vmath.h"

namespace pajupilli {

bool analogKit(const Instrument& inst) { return std::strcmp(inst.name, "analog-kit") == 0; }
bool pj909Kit(const Instrument& inst) { return std::strcmp(inst.name, "PJ909") == 0; }
bool electronicKit(const Instrument& inst) { return std::strcmp(inst.name, "electronic-kit") == 0; }
bool drumMachine(const Instrument& inst) { return analogKit(inst) || pj909Kit(inst) || electronicKit(inst); }

bool drumMachineKey(bool analog, int key) {
  static const int kAnalog[] = {35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 56, 62, 63, 64, 70, 75};
  static const int kElectronic[] = {36, 38, 40, 41, 43, 45, 47, 48, 50, 52};
  if (analog) return std::find(std::begin(kAnalog), std::end(kAnalog), key) != std::end(kAnalog);
  return std::find(std::begin(kElectronic), std::end(kElectronic), key) != std::end(kElectronic);
}

namespace {

constexpr double kPi = 3.14159265358979323846;

// tan(x) for the small arguments of a resonator under 1 kHz (x < 0.07: error under 1e-7).
inline float smallTan(float x) {
  const float x2 = x * x;
  return x * (1 + x2 * (1.0f / 3 + x2 * (2.0f / 15)));
}

// A two-pole filter as an analog circuit's (the state-variable form, integrated by the trapezoid
// rule: its poles where the circuit's are, stable while its frequency moves). The bridged-T
// networks are band-passes of this order; tick() gives the band-pass (its gain at the centre: Q).
struct Svf {
  float g = 0, k = 1, a1 = 1, a2 = 0, s1 = 0, s2 = 0, lp = 0;
  void set(double hz, double q, double fs) { setG(float(std::tan(kPi * std::min(hz, 0.45 * fs) / fs)), float(q)); }
  void setG(float gg, float q) {
    g = gg;
    k = 1 / q;
    a1 = 1 / (1 + g * (g + k));
    a2 = g * a1;
  }
  float tick(float x) {
    const float v1 = a1 * s1 + a2 * (x - s2), v2 = s2 + g * v1;
    s1 = 2 * v1 - s1;
    s2 = 2 * v2 - s2;
    lp = v2;
    return v1;
  }
  float bp(float x) { return k * tick(x); }  // (unity gain at the centre)
  float hp(float x) {
    const float b = tick(x);
    return x - k * b - lp;
  }
  float low(float x) {
    tick(x);
    return lp;
  }
  float energy() const { return s1 * s1 + s2 * s2; }
  void clear() { s1 = s2 = lp = 0; }
};

// An RC section: low-pass, or its complement, the high-pass of a coupling capacitor.
struct Rc {
  float a = 1, y = 0;
  void set(double hz, double fs) { a = float(1 - std::exp(-2 * kPi * hz / fs)); }
  float lp(float x) { return y += a * (x - y); }
  float hp(float x) { return x - lp(x); }
};

// A capacitor discharging through a resistor: v *= r each sample.
inline float decayOf(double tau, double fs) { return float(std::exp(-1 / (tau * fs))); }

// The envelope generator of the 808's voices: the trigger charges a capacitor through a diode
// (it follows the pulse less the diode's drop, through the charging resistance), which then
// discharges through the decay resistor.
struct Eg {
  float v = 0, att = 1, rel = 0;
  void set(double tauAtt, double tauRel, double fs) {
    att = float(1 - std::exp(-1 / (tauAtt * fs)));
    rel = decayOf(tauRel, fs);
  }
  float tick(float in) {
    const float t = in - 0.6f;
    if (t > v) v += att * (t - v);
    else v *= rel;
    return v;
  }
};

// The diode across a pulse shaper's output: negative voltages held near one drop.
inline float diodeClip(float x) {
  if (x >= 0) return x;
  return -0.6f * float(fastTanh(-x / 0.6f));
}

// softplus: the transistor's collector current past its knee (Werner et al. 2014, eq. 8).
inline float softplus(float x) { return x > 20 ? x : float(std::log1p(std::exp(x))); }

// The machine's accent: the trigger's height (4 .. 14 V) and, as the level knob, the rest of
// General MIDI's curve (v^(5/3) in amplitude overall, for the circuits that are linear).
// (A circuit whose level does not follow the trigger's height takes all of the curve: full.)
struct Accent {
  float volts, level, full;
  explicit Accent(double v) {
    // (Over 1: the accent bus driven past the full trigger, as far as PJ_DM_ACCENT_TOP lets
    // DrumMachinePlayer::noteOn go (1: not at all).)
    v = std::clamp(v, 0.0, 1.15);
    volts = float(4 + 10 * v);
    full = float(fastPow(std::max(v, 1e-4), 5.0 / 3.0));
    level = full * 14 / volts;
  }
};

// The 1-ms trigger pulse.
struct Trigger {
  int n = 0;
  float volts = 0;
  void fire(float v, double fs) {
    volts = v;
    n = int(std::lround(1e-3 * fs));
  }
  float tick() {
    if (n <= 0) return 0;
    --n;
    return volts;
  }
};

}  // namespace

// The six Schmitt-trigger oscillators (an HD14584 hex inverter: 5 V squares at a 47.98 % duty
// cycle) that all of the 808's metal shares, the cymbal's two band-passes after their sum, and
// the noise source; computed once a sample while some metal rings.
struct DrumMachineModel::Shared {
  double fs, dt;
  Rng rng{streamSeed(Stream::kDrumMachineNoise)};  // (the machine's one noise source; by the voice: DrumMachineModel::seed)
  double ph[6] = {0.11, 0.53, 0.29, 0.87, 0.41, 0.67};  // (where the free-running oscillators are)
  float sum6 = 0, cow = 0, band1 = 0, band2 = 0;
  Svf bp1, bp2;
  bool metal = false;
  explicit Shared(double f) : fs(f), dt(1 / f) {
    bp1.set(3440, 1.4, fs);
    bp2.set(7100, 1.9, fs);
  }
  float noise() { return rng.uniform(); }
  static float blep(double t, double d) {  // (the square's step, band-limited)
    if (t < d) {
      t /= d;
      return float(t + t - t * t - 1);
    }
    if (t > 1 - d) {
      t = (t - 1) / d;
      return float(t * t + t + t + 1);
    }
    return 0;
  }
  void metalTick() {
    static const double kHz[6] = {205.3, 304.4, 369.6, 522.7, 540.0, 800.0};
    constexpr double kDuty = 0.4798;
    float s = 0, c = 0;
    for (int i = 0; i < 6; ++i) {
      const double d = kHz[i] * dt;
      double p = ph[i] + d;
      if (p >= 1) p -= 1;
      ph[i] = p;
      double q = p + 1 - kDuty;
      if (q >= 1) q -= 1;
      const float y = (p < kDuty ? 1.0f : -1.0f) + blep(p, d) - blep(q, d);
      s += y;
      if (i >= 4) c += y;
    }
    sum6 = s;
    cow = c;
    band1 = bp1.bp(s);
    band2 = bp2.bp(s);
  }
};

struct DrumMachineModel::Circuit {
  virtual ~Circuit() = default;
  virtual void trigger(double v) = 0;
  // A stroke on a circuit still sounding goes on from where its wave is: what the new start leaves out dies away in 1 ms.
  float was = 0, left = 0;
  bool join = false;
  virtual float tick(Shared& s) = 0;
  virtual bool quiet() const = 0;  // rung down below hearing: can sleep
  virtual void clear() = 0;
  virtual void choke() {}
  virtual void hand(double) {}  // (a kick: the magical hand's length for the stroke just triggered, s; src/kicklength.h)
  virtual void setParams(double, double, double) {}  // decayMul, tuneMul, toneMul
  double keyTune = 1;  // (the file's own tuning of the key, NRPN 18h: x tuneMul)
  // The stroke's own drift (the electronic kit's oscillators): its pitch, its bend's depth, its decay time, its level.
  double dPitch = 1, dDepth = 1, dDecay = 1, dLevel = 1;
  bool awake = false, metal = false;
  float gain = 1;  // the key's level (at the output: the kit's levels, MANUAL.md)
};

namespace {

using Circuit = DrumMachineModel::Circuit;
using Shared = DrumMachineModel::Shared;

constexpr float kQuiet = 1e-12f;  // (state energy, volts^2: -120 dB re 1 V)

// ---- The analog drum machine -------------------------------------------------------------------

// The bass drum (Werner, Abel & Smith, DAFx 2014): the trigger's 1-ms pulse through the pulse
// shaper (a differentiator: up at once, settling to a third; its negative step held by a diode)
// rings the bridged-T network, a band-pass in the feedback buffer's loop (the decay control sets
// its Q). An envelope generator (Q41, Q42), up with the pulse and down some 5 ms after it, grounds
// Q43's collector meanwhile: the network's effective resistance falls and its centre frequency and
// Q rise, more than an octave (the click); as it falls, C39-R161-D52 give the network a
// retriggering pulse. Leakage through R161: on the network's deep negative swings Q43 draws a
// collector current (a softplus past a knee, the paper's fit) that again lowers the resistance,
// so a loud note starts a little sharp and sighs down as it decays: a hard accent bends more.
// Then the tone control (a passive low-pass) and the output's coupling capacitor.
struct BassDrum808 : Circuit {
  double fs, baseHz, baseT60, baseToneHz;
  float f0, q0, w0;  // centre (Hz), Q, pi f0 / fs
  Trigger trig;
  Rc shapeLp, rpLp, tone, coupling;
  Svf bt;
  float venv = 0, envAtt, envRel, vcomm = 0, level = 0;
  float kIn, kRp, kComm, kSigh;
  KickHand hd;  // (the magical hand: the network's loss held, then let down; src/kicklength.h)
  double alpha;
  BassDrum808(double fs_, double hz, double t60, double toneHz)
      : fs(fs_), baseHz(hz), baseT60(t60), baseToneHz(toneHz), f0(float(hz)) {
    alpha = 6.9078 / t60;
    q0 = float(kPi * hz * t60 / 6.9078);
    w0 = float(kPi * hz / fs);
    shapeLp.set(1 / (2 * kPi * 0.3e-3), fs);   // the shaper's 0.3 ms
    rpLp.set(1 / (2 * kPi * 2.0e-3), fs);      // C39 with R161: 2 ms
    tone.set(toneHz, fs);
    coupling.set(6, fs);
    envAtt = float(1 - std::exp(-1 / (0.15e-3 * fs)));
    envRel = decayOf(1.6e-3, fs);              // (down some 5 ms after the pulse)
    kIn = float(knob("PJ_DM_BD_IN", 0.035));
    kRp = float(knob("PJ_DM_BD_RP", 1.0));
    kComm = float(knob("PJ_DM_BD_COMM", 140));
    kSigh = float(knob("PJ_DM_BD_SIGH", 0.022));
    bt.setG(smallTan(w0), q0);
  }
  void setParams(double decayMul, double tuneMul, double toneMul) override {
    const double hz = baseHz * tuneMul * keyTune, t60 = std::max(0.08, baseT60 * decayMul);
    f0 = float(hz);
    alpha = 6.9078 / t60;
    q0 = float(kPi * hz * t60 / 6.9078);
    w0 = float(kPi * hz / fs);
    tone.set(std::clamp(baseToneHz * toneMul, 200.0, 0.45 * fs), fs);
  }
  void trigger(double v) override {
    const Accent a(v);
    trig.fire(a.volts, fs);
    level = a.level;
  }
  void hand(double len) override { hd.plan(len, alpha, fs); }
  float tick(Shared&) override {
    double hx = 1, hl = 1;
    if (hd.on()) hd.step(&hx, &hl);
    const float p = trig.tick();
    const float shaped = diodeClip(0.33f * p + 0.67f * (p - shapeLp.lp(p)));
    if (p > 0) venv += envAtt * (p * (1 / 14.0f) - venv);              // (Q42's collector: up with the pulse's height)
    else venv *= envRel;
    const float sw = std::clamp((venv - 0.03f) * 6.0f, 0.0f, 1.0f);    // Q43 saturated .. off
    const float rp = std::min(0.0f, venv - rpLp.lp(venv));            // (the falling edge: D52 passes it)
    const float ic = softplus(14.315f * (-vcomm - 0.556f)) / 14.315f;  // leakage through R161
    const float f = (1 + 1.25f * sw) * (1 + kSigh * ic);
    // (the hand's loss no further than critical: past it one of the network's poles slows, a tail under the drop)
    bt.setG(smallTan(w0 * f), std::max(std::min(0.5f, q0), q0 * (1 + 0.5f * sw) / float(std::max(hl, 1e-3))));
    const float y = bt.tick(kIn * shaped + kRp * rp);
    vcomm = kComm * y;
    return coupling.hp(tone.lp(y)) * level * gain;
  }
  bool quiet() const override { return trig.n == 0 && venv < 1e-4f && bt.energy() < kQuiet && (!hd.on() || hd.t >= hd.to); }
  void clear() override {
    hd.t = -1;
    bt.clear();
    shapeLp.y = rpLp.y = tone.y = coupling.y = 0;
    venv = vcomm = 0;
  }
};

// A bridged-T voice: one or two networks (fixed: no transistor in their loop) rung by the shaped
// pulse; the toms with a little noise under the stroke (their own envelope), the rim shot through a
// swing-type VCA held open by a short envelope and driven into its curve.
struct Ringer808 : Circuit {
  double fs;
  Trigger trig;
  Rc shapeLp, coupling, noiseLp;
  Svf bt[2];
  float mix[2] = {1, 0};
  int n = 1;
  float level = 0, kIn = 0.05f, noiseMix = 0;
  Eg noiseEg, gateEg;
  bool rim = false;
  // A tom's or a conga's network (fall > 0) begins sharp of its rest and falls to it: `fall` the most, at a full stroke, the
  // time constant fallRel's. tuned: it follows the tune and the decay.
  bool tuned = false;
  double baseHz, baseT60;
  float fall = 0, fallNow = 0, fallRel = 0, w0 = 0, q0 = 1;
  void drum(float f, double tau) { tuned = true; fall = f; fallRel = decayOf(tau, fs); setParams(1, 1, 1); }
  void setParams(double decayMul, double tuneMul, double) override {
    if (!tuned) return;
    const double hz = std::clamp(baseHz * tuneMul * keyTune, 20.0, 2000.0), t60 = std::clamp(baseT60 * decayMul, 0.05, 3.0);
    w0 = float(kPi * hz / fs);
    q0 = float(kPi * hz * t60 / 6.9078);
    bt[0].set(hz, q0, fs);
  }
  Ringer808(double fs_, double hz, double t60, double hz2 = 0, double t602 = 0, float mix2 = 0) : fs(fs_), baseHz(hz), baseT60(t60) {
    bt[0].set(hz, kPi * hz * t60 / 6.9078, fs);
    if (hz2 > 0) {
      bt[1].set(hz2, kPi * hz2 * t602 / 6.9078, fs);
      n = 2;
      mix[0] = 1 - mix2;
      mix[1] = mix2;
    }
    shapeLp.set(1 / (2 * kPi * 0.2e-3), fs);
    coupling.set(hz > 1000 ? 120 : 25, fs);
    noiseLp.set(1500, fs);
    noiseEg.set(0.3e-3, 0.018, fs);
    gateEg.set(0.1e-3, 0.006, fs);
  }
  void trigger(double v) override {
    const Accent a(v);
    trig.fire(a.volts, fs);
    level = a.level;
    fallNow = fall * float(std::clamp(v, 0.0, 1.15));
  }
  float tick(Shared& s) override {
    if (fallNow > 0) {
      fallNow *= fallRel;
      if (fallNow < 1e-4f) fallNow = 0, bt[0].setG(smallTan(w0), q0);
      else bt[0].setG(smallTan(w0 * (1 + fallNow)), q0);
    }
    const float p = trig.tick();
    const float x = kIn * diodeClip(0.3f * p + 0.7f * (p - shapeLp.lp(p)));
    float y = 0;
    for (int i = 0; i < n; ++i) y += mix[i] * bt[i].bp(x) / bt[i].k * 0.1f;
    if (noiseMix > 0) y += noiseMix * noiseEg.tick(p) * noiseLp.lp(s.noise()) * 0.1f;
    if (rim) {  // (the swing VCA: open while its envelope is up, the transistor's curve on the swing)
      const float e = gateEg.tick(p) * (1 / 13.4f);
      y = float(fastTanh(3 * y)) / 3 * e;
    }
    return coupling.hp(y) * level * gain;
  }
  bool quiet() const override {
    return trig.n == 0 && bt[0].energy() + bt[1].energy() < kQuiet && noiseEg.v < 1e-5f && (!rim || gateEg.v < 1e-5f);
  }
  void clear() override {
    bt[0].clear();
    bt[1].clear();
    shapeLp.y = coupling.y = noiseLp.y = 0;
    noiseEg.v = gateEg.v = 0;
    fallNow = 0;
    if (tuned) bt[0].setG(smallTan(w0), q0);
  }
};

// The snare: two bridged-T networks (the revised 808's 173.3 Hz, Q 16.3 and 336 Hz, Q 9.9: the
// service notes' "238 and 476 Hz" were the first runs') mixed by the tone control, and the
// snappy: the noise through a high-pass, under its own envelope.
struct Snare808 : Circuit {
  double fs;
  Trigger trig;
  Rc shapeLp, coupling, noiseLp;
  Svf lo, hi, noiseHp;
  Eg snappy;
  float tone, snap, level = 0;
  Snare808(double fs_, float toneMix, float snappyMix) : fs(fs_), tone(toneMix), snap(snappyMix) {
    lo.set(173.3, 16.3, fs);
    hi.set(336.0, 9.9, fs);
    noiseHp.set(1800, 0.8, fs);
    noiseLp.set(11000, fs);
    shapeLp.set(1 / (2 * kPi * 0.2e-3), fs);
    coupling.set(40, fs);
    snappy.set(0.4e-3, 0.050, fs);
  }
  void trigger(double v) override {
    const Accent a(v);
    trig.fire(a.volts, fs);
    level = a.level;
  }
  float tick(Shared& s) override {
    const float p = trig.tick();
    const float x = 0.05f * diodeClip(0.3f * p + 0.7f * (p - shapeLp.lp(p)));
    const float body = (1 - tone) * lo.tick(x) / lo.k * 0.1f + tone * hi.tick(x) / hi.k * 0.1f;
    const float nz = noiseLp.lp(noiseHp.hp(s.noise())) * snappy.tick(p) * (1 / 13.4f);
    return coupling.hp(body + snap * 0.12f * nz) * level * gain;
  }
  bool quiet() const override { return trig.n == 0 && lo.energy() + hi.energy() < kQuiet && snappy.v < 1e-5f; }
  void clear() override {
    lo.clear();
    hi.clear();
    noiseHp.clear();
    shapeLp.y = coupling.y = noiseLp.y = 0;
    snappy.v = 0;
  }
};

// The hand clap: the noise through a band-pass; a sawtooth envelope that the trigger restarts
// three times about 10 ms apart (the hands), then a slower envelope (two RC sections in a row:
// up in some ms, down over a third of a second) for the room's tail.
struct Clap808 : Circuit {
  double fs;
  Svf bp;
  Rc coupling, tailLp;
  int t = 1 << 30;
  float saw = 0, sawRel, tail1 = 0, tail2 = 0, tailRel, tailAtt, level = 0, volts = 0;
  int burst[4];
  Clap808(double fs_) : fs(fs_) {
    bp.set(1100, 1.5, fs);
    coupling.set(150, fs);
    tailLp.set(3000, fs);
    sawRel = decayOf(2.4e-3, fs);
    tailRel = decayOf(0.060, fs);
    tailAtt = float(1 - std::exp(-1 / (0.006 * fs)));
    const double ms[4] = {0, 10.3, 20.9, 31.2};
    for (int i = 0; i < 4; ++i) burst[i] = int(ms[i] * 1e-3 * fs);
  }
  void trigger(double v) override {
    const Accent a(v);
    volts = a.volts - 0.6f;
    level = a.level;
    t = 0;
    tail1 = std::max(tail1, volts);
  }
  float tick(Shared& s) override {
    for (int i = 0; i < 3; ++i)
      if (t == burst[i]) saw = std::max(saw, volts * (i == 0 ? 1.0f : 0.85f));
    ++t;
    saw *= sawRel;
    tail1 *= tailRel;
    tail2 += tailAtt * (tail1 - tail2);
    const float nz = bp.bp(s.noise());
    const float y = nz * saw + tailLp.lp(nz) * 0.45f * tail2;
    return coupling.hp(y * (1 / 13.4f) * 0.1f) * level * gain;
  }
  bool quiet() const override { return t > burst[3] && saw < 1e-5f && tail2 < 1e-5f && tail1 < 1e-5f; }
  void clear() override {
    bp.clear();
    coupling.y = tailLp.y = 0;
    saw = tail1 = tail2 = 0;
  }
};

// The maracas: the noise through a high-pass (and the noise source's own roll-off) under a short envelope that swells for a ms or two.
struct Maracas808 : Circuit {
  double fs;
  Trigger trig;
  Svf hp;
  Rc lp;
  Eg eg;
  float e2 = 0, att, level = 0;
  Maracas808(double fs_) : fs(fs_) {
    hp.set(5000, 0.8, fs);
    lp.set(9000, fs);
    eg.set(0.2e-3, 0.009, fs);
    att = float(1 - std::exp(-1 / (1.5e-3 * fs)));
  }
  void trigger(double v) override {
    const Accent a(v);
    trig.fire(a.volts, fs);
    level = a.level;
  }
  float tick(Shared& s) override {
    e2 += att * (eg.tick(trig.tick()) - e2);
    return lp.lp(hp.hp(s.noise())) * e2 * (1 / 13.4f) * 0.1f * level * gain;
  }
  bool quiet() const override { return trig.n == 0 && eg.v < 1e-5f && e2 < 1e-5f; }
  void clear() override {
    hp.clear();
    lp.y = 0;
    eg.v = e2 = 0;
  }
};

// The cowbell (Werner, Abel & Smith, AES 2014): oscillators 5 and 6 (800 and 540 Hz) summed,
// through a band-pass (2.64 kHz, broad), a swing VCA and a high-pass. Its envelope capacitor has a
// second one, through a resistor, beside it: the level falls fast at first (the attack's edge),
// then slowly.
struct Cowbell808 : Circuit {
  double fs;
  Trigger trig;
  Svf bp;
  Rc coupling, smooth;
  float fast = 0, slow = 0, fastRel, slowRel, level = 0;
  Cowbell808(double fs_) : fs(fs_) {
    metal = true;
    bp.set(2640, 0.6, fs);
    coupling.set(250, fs);
    smooth.set(1 / (2 * kPi * 0.2e-3), fs);
    fastRel = decayOf(0.004, fs);
    slowRel = decayOf(0.085, fs);
  }
  void trigger(double v) override {
    const Accent a(v);
    trig.fire(a.volts, fs);
    level = a.level;
  }
  float tick(Shared& s) override {
    const float in = smooth.lp(trig.tick()) - 0.6f;
    if (in > fast) fast = slow = in;
    else {
      fast *= fastRel;
      slow *= slowRel;
    }
    const float e = (0.62f * fast + 0.38f * slow) * (1 / 13.4f);
    return coupling.hp(bp.bp(s.cow) * e) * 0.1f * level * gain;
  }
  bool quiet() const override { return trig.n == 0 && fast < 1e-5f && slow < 1e-5f; }
  void clear() override {
    bp.clear();
    coupling.y = smooth.y = 0;
    fast = slow = 0;
  }
};

// The hi-hats: the six oscillators' upper band (7.1 kHz) through a swing VCA, its envelope after
// the attack smoother, and a high-pass. A closed hat's trigger discharges the open hat's envelope.
struct Hat808 : Circuit {
  double fs;
  Trigger trig;
  Rc smooth;
  Svf hp;
  Eg eg;
  float rel, chokeRel, level = 0;
  Hat808(double fs_, double tau) : fs(fs_) {
    metal = true;
    smooth.set(1 / (2 * kPi * 0.15e-3), fs);
    hp.set(6800, 0.9, fs);
    eg.set(0.1e-3, tau, fs);
    rel = eg.rel;
    chokeRel = decayOf(0.002, fs);
  }
  void trigger(double v) override {
    const Accent a(v);
    trig.fire(a.volts, fs);
    level = a.level;
    eg.rel = rel;
  }
  void choke() override { eg.rel = chokeRel; }
  float tick(Shared& s) override {
    const float e = eg.tick(smooth.lp(trig.tick())) * (1 / 13.4f);
    return hp.hp(s.band2 * e) * 0.1f * level * gain;
  }
  bool quiet() const override { return trig.n == 0 && eg.v < 1e-5f && hp.energy() < kQuiet; }
  void clear() override {
    hp.clear();
    smooth.y = 0;
    eg.v = 0;
  }
};

// The cymbal (Werner, Abel & Smith, ICMC 2014): three bands, each its own VCA and envelope and
// Sallen-Key high-pass: the lower band-pass's (3.44 kHz) long, the upper's (7.1 kHz) middling, and
// its top through the third-order high-pass resonant at 10.5 kHz, short.
struct Cymbal808 : Circuit {
  double fs;
  Trigger trig;
  Rc smooth, hp3b;
  Svf hp1, hp2, hp3;
  Eg eg[3];
  float level = 0;
  Cymbal808(double fs_) : fs(fs_) {
    metal = true;
    smooth.set(1 / (2 * kPi * 0.15e-3), fs);
    hp1.set(2400, 0.7, fs);
    hp2.set(5200, 0.7, fs);
    hp3.set(10500, 1.4, fs);
    hp3b.set(10500, fs);
    eg[0].set(0.3e-3, 0.30, fs);
    eg[1].set(0.2e-3, 0.11, fs);
    eg[2].set(0.1e-3, 0.035, fs);
  }
  void trigger(double v) override {
    const Accent a(v);
    trig.fire(a.volts, fs);
    level = a.level;
  }
  float tick(Shared& s) override {
    const float in = smooth.lp(trig.tick());
    const float e0 = eg[0].tick(in), e1 = eg[1].tick(in), e2 = eg[2].tick(in);
    const float y = hp1.hp(s.band1 * e0) + 0.6f * hp2.hp(s.band2 * e1) + 0.5f * hp3b.hp(hp3.hp(s.band2 * e2));
    return y * (1 / 13.4f) * 0.1f * level * gain;
  }
  bool quiet() const override {
    return trig.n == 0 && eg[0].v < 1e-5f && eg[1].v < 1e-5f && eg[2].v < 1e-5f && hp1.energy() + hp2.energy() + hp3.energy() < kQuiet;
  }
  void clear() override {
    hp1.clear();
    hp2.clear();
    hp3.clear();
    smooth.y = hp3b.y = 0;
    for (Eg& e : eg) e.v = 0;
  }
};

// ---- The electronic kit ------------------------------------------------------------------------

// A VCO of the mid-80s machines: a triangle core, shaped toward a sine by a cubic curve
// (a third harmonic 30 dB down); its period is the frequency's, nothing more.
struct Vco {
  double ph = 0;
  float tick(double hz, double dt) {
    ph += hz * dt;
    ph -= std::floor(ph);
    const float tri = float(ph < 0.25 ? 4 * ph : ph < 0.75 ? 2 - 4 * ph : 4 * ph - 4);
    // (the third harmonic 30 dB down, PJ_ED_SHAPE 0.277; at a third the curve's slope is nought at the peaks and it is 38 down, as before)
    static const float c = float(std::clamp(knob("PJ_ED_SHAPE", 0.277), 0.0, 1.0 / 3)), k = 1 / (1 - c);
    return k * tri * (1 - c * tri * tri);
  }
};

// The kick: the VCO reset by the trigger, its pitch from an RC envelope (three and a half times the
// rest pitch at a hard stroke, falling in ~30 ms, then a slower few per cent), the VCA's envelope
// up in a fraction of a ms and down over half a second, and the attack: a short pulse and a burst of
// high-passed noise.
struct EKick : Circuit {
  double fs, dt;
  Vco vco;
  float bend = 0, bend2 = 0, amp = 0, ampT = 0, click = 0, level = 0, depth = 0;
  float bendRel, bend2Rel, ampRel, ampAtt, clickRel;
  int pulse = 0;
  Rc clickHp, pulseLp, coupling;
  KickHand hd;  // (the magical hand: the VCA's envelope held, then its fall quick; src/kicklength.h)
  double decayMul = 1, tuneMul = 1;
  float relNow = 0;  // (the stroke's own ampRel)
  void setParams(double d, double t, double) override { decayMul = std::clamp(d, 0.25, 4.0), tuneMul = t; }
  EKick(double fs_) : fs(fs_), dt(1 / fs_) {
    bendRel = decayOf(0.030, fs);
    bend2Rel = decayOf(0.14, fs);
    ampRel = decayOf(0.11, fs);
    ampAtt = float(1 - std::exp(-1 / (0.25e-3 * fs)));
    clickRel = decayOf(0.0012, fs);
    clickHp.set(1500, fs);
    pulseLp.set(2500, fs);
    coupling.set(12, fs);
  }
  void trigger(double v) override {
    const Accent a(v);
    level = a.full;
    const float acc = (a.volts - 4) / 10;
    if (amp < 0.05f) vco.ph = 0;  // (the trigger resets the VCO; ringing on, it runs on)
    bend = 1;
    bend2 = 1;
    depth = (2.0f + 0.6f * acc) * float(dDepth);
    level *= float(dLevel);
    relNow = float(std::pow(double(ampRel), 1 / (dDecay * decayMul)));
    ampT = 1;
    click = 1;
    pulse = int(0.5e-3 * fs);
  }
  void hand(double len) override { hd.plan(len, 1 / 0.11, fs); }
  float tick(Shared& s) override {
    bend *= bendRel;
    bend2 *= bend2Rel;
    double hx = 1, hl = 1;
    if (hd.on()) hd.step(&hx, &hl);
    const double hz = 52.0 * tuneMul * keyTune * dPitch * (1 + depth * bend) * (1 + 0.05 * bend2);
    amp += ampAtt * (ampT - amp);
    ampT *= hl == 1 ? relNow : float(std::exp(std::log(double(relNow)) * hl));
    click *= clickRel;
    const float p = pulse > 0 ? (--pulse, 1.0f) : 0.0f;
    const float y = vco.tick(hz, dt) * amp + 0.35f * clickHp.hp(s.noise()) * click + 0.5f * pulseLp.lp(p);
    return coupling.hp(y) * 0.5f * level * gain;
  }
  bool quiet() const override { return amp < 1e-5f && ampT < 1e-5f && click < 1e-5f && pulse == 0 && std::fabs(pulseLp.y) < 1e-6f; }
  void clear() override {
    hd.t = -1;
    amp = ampT = click = 0;
    clickHp.y = pulseLp.y = coupling.y = 0;
  }
};

// A small room's reverb (four damped combs, two all-passes) for the gated snare, its output shut
// by a gate a quarter second after the stroke.
struct GateVerb {
  static constexpr int kC = 4, kA = 2;
  std::vector<float> comb[kC], ap[kA];
  int ci[kC] = {}, ai[kA] = {};
  float damp[kC] = {};
  void init(double fs) {
    static const double cms[kC] = {25.3, 26.9, 29.0, 30.7}, ams[kA] = {11.6, 9.2};
    for (int i = 0; i < kC; ++i) comb[i].assign(size_t(cms[i] * 1e-3 * fs), 0.0f);
    for (int i = 0; i < kA; ++i) ap[i].assign(size_t(ams[i] * 1e-3 * fs), 0.0f);
  }
  float tick(float x) {
    float y = 0;
    for (int i = 0; i < kC; ++i) {
      float& d = comb[i][size_t(ci[i])];
      damp[i] += 0.3f * (d - damp[i]);
      y += d;
      d = x + 0.84f * damp[i];
      if (++ci[i] == int(comb[i].size())) ci[i] = 0;
    }
    y *= 0.25f;
    for (int i = 0; i < kA; ++i) {
      float& d = ap[i][size_t(ai[i])];
      const float o = d - 0.5f * y;
      d = y + 0.5f * o;
      y = o;
      if (++ai[i] == int(ap[i].size())) ai[i] = 0;
    }
    return y;
  }
  void clear() {
    for (auto& c : comb) std::fill(c.begin(), c.end(), 0.0f);
    for (auto& a : ap) std::fill(a.begin(), a.end(), 0.0f);
    std::fill(std::begin(damp), std::end(damp), 0.0f);
  }
};

// The snare: two VCOs (180 and 324 Hz) bent down a little by the stroke, and the noise through a
// VCF (a two-pole low-pass whose cut-off its envelope sweeps from 9 kHz to 2.5 kHz) and a VCA. The
// gated one: the same with more noise, into the room, which the gate shuts after 0.24 s.
struct ESnare : Circuit {
  double fs, dt;
  Vco v1, v2;
  Svf vcf;
  Rc noiseHp, coupling;
  float bend = 0, a1 = 0, a2 = 0, an = 0, sweep = 0, level = 0, noiseMix, toneMix;
  float bendRel, a1Rel, a2Rel, anRel, sweepRel, gateRel;
  bool gated;
  GateVerb verb;
  int t = 1 << 30, hold;
  float gate = 0;
  ESnare(double fs_, bool gated_) : fs(fs_), dt(1 / fs_), gated(gated_) {
    bendRel = decayOf(0.010, fs);
    a1Rel = decayOf(0.045, fs);
    a2Rel = decayOf(0.028, fs);
    anRel = decayOf(gated ? 0.075 : 0.060, fs);
    sweepRel = decayOf(0.045, fs);
    gateRel = decayOf(0.010, fs);
    noiseHp.set(350, fs);
    coupling.set(40, fs);
    noiseMix = gated ? 1.0f : 0.8f;
    toneMix = gated ? 0.45f : 0.55f;
    hold = int(0.24 * fs);
    if (gated) verb.init(fs);
  }
  void trigger(double v) override {
    const Accent a(v);
    level = a.full;
    bend = 0.4f + 0.25f * (a.volts - 4) / 10;
    a1 = a2 = an = sweep = 1;
    t = 0;
    gate = 1;
  }
  float tick(Shared& s) override {
    bend *= bendRel;
    a1 *= a1Rel;
    a2 *= a2Rel;
    an *= anRel;
    sweep *= sweepRel;
    const float tone = v1.tick(180.0 * (1 + bend), dt) * a1 + 0.6f * v2.tick(324.0 * (1 + bend), dt) * a2;
    vcf.set(2500 + 6500 * sweep, 0.9, fs);
    const float nz = noiseHp.hp(vcf.low(s.noise())) * an;
    float y = toneMix * tone + noiseMix * nz;
    if (gated) {
      if (t >= hold) gate *= gateRel;
      ++t;
      y += 1.1f * verb.tick(y) * gate;
    }
    return coupling.hp(y) * 0.5f * level * gain;
  }
  bool quiet() const override { return a1 < 1e-5f && an < 1e-5f && (!gated || gate < 1e-5f); }
  void clear() override {
    vcf.clear();
    noiseHp.y = coupling.y = 0;
    a1 = a2 = an = 0;
    if (gated) verb.clear();
  }
};

// The pad's synth tom (the hexagonal pads' drum synthesizers): the VCO swept down from about 1.7
// times its pitch by an RC envelope (~0.12 s), the VCA's envelope down over a second, and noise
// through a VCF under a short envelope of its own.
struct ETom : Circuit {
  double fs, dt, f0;
  Vco vco;
  Svf vcf;
  Rc coupling;
  float bend = 0, depth = 0, amp = 0, ampT = 0, nz = 0, level = 0;
  float bendRel, ampRel, ampAtt, nzRel;
  double decayMul = 1, tuneMul = 1;
  float relNow = 0;  // (the stroke's own ampRel)
  void setParams(double d, double t, double) override { decayMul = std::clamp(d, 0.25, 4.0), tuneMul = t; }
  ETom(double fs_, double hz) : fs(fs_), dt(1 / fs_), f0(hz) {
    bendRel = decayOf(0.12, fs);
    ampRel = decayOf(0.20 * std::pow(100 / hz, 0.3), fs);
    ampAtt = float(1 - std::exp(-1 / (0.5e-3 * fs)));
    nzRel = decayOf(0.025, fs);
    vcf.set(std::min(16 * hz, 4000.0), 0.8, fs);
    coupling.set(20, fs);
  }
  void trigger(double v) override {
    const Accent a(v);
    level = a.full;
    if (amp < 0.05f) vco.ph = 0;
    bend = 1;
    depth = (0.55f + 0.3f * (a.volts - 4) / 10) * float(dDepth);
    level *= float(dLevel);
    relNow = float(std::pow(double(ampRel), 1 / (dDecay * decayMul)));
    ampT = 1;
    nz = 1;
  }
  float tick(Shared& s) override {
    bend *= bendRel;
    amp += ampAtt * (ampT - amp);
    ampT *= relNow;
    nz *= nzRel;
    const float y = vco.tick(f0 * tuneMul * keyTune * dPitch * (1 + depth * bend), dt) * amp + 0.25f * vcf.low(s.noise()) * nz;
    return coupling.hp(y) * 0.5f * level * gain;
  }
  bool quiet() const override { return amp < 1e-5f && ampT < 1e-5f && nz < 1e-5f; }
  void clear() override {
    amp = ampT = nz = 0;
    vcf.clear();
    coupling.y = 0;
  }
};

// The reverse cymbal: a crash's bands swelling to a sudden end 1.5 s after the stroke (each band
// as it would have decayed, backwards: the highs, which die first, come last).
struct ReverseCymbal : Circuit {
  double fs;
  static constexpr int kB = 5;
  Svf bp[kB];
  float rise[kB], amp[kB] = {}, mix[kB];
  int t = 1 << 30, len;
  float endRel, level = 0, end = 0;
  ReverseCymbal(double fs_) : fs(fs_) {
    static const double hz[kB] = {2900, 4600, 6300, 8400, 11000}, q[kB] = {2.5, 2.2, 2.0, 1.8, 1.5};
    static const double tau[kB] = {0.55, 0.42, 0.32, 0.24, 0.18}, m[kB] = {1.0, 0.9, 0.8, 0.7, 0.55};
    for (int i = 0; i < kB; ++i) {
      bp[i].set(hz[i], q[i], fs);
      rise[i] = float(std::exp(1 / (tau[i] * fs)));
      mix[i] = float(m[i]);
    }
    len = int(1.5 * fs);
    endRel = decayOf(0.006, fs);
  }
  void trigger(double v) override {
    const Accent a(v);
    level = a.full;
    t = 0;
    end = 1;
    static const double tau[kB] = {0.55, 0.42, 0.32, 0.24, 0.18};
    for (int i = 0; i < kB; ++i) amp[i] = float(std::exp(-1.5 / tau[i]));
  }
  float tick(Shared& s) override {
    if (t >= len) end *= endRel;
    ++t;
    const float n = s.noise();
    float y = 0;
    for (int i = 0; i < kB; ++i) {
      if (t < len) amp[i] = std::min(1.0f, amp[i] * rise[i]);
      y += mix[i] * amp[i] * bp[i].bp(n);
    }
    return y * end * 0.3f * level * gain;
  }
  bool quiet() const override { return t > len && end < 1e-5f; }
  void clear() override {
    for (Svf& b : bp) b.clear();
    end = 0;
  }
};

// Each key's level at the output (x the accent's): set so that a stroke at velocity 100 is as loud
// against a piano as the SoundFonts' Standard kit's same key (src/drumcal_data.h's targets, taken
// between velocities 96 and 127; the measurement in MANUAL.md, "The drum machines"), then all of
// it shiftDbNow() lower: where the Standard kit plays, the median of its keys under those targets against
// today's piano. The piano has risen 7.4 dB since the targets were measured and the band's levels were
// kept, so the kit is held to the piano as it was (tools/gmcompare.py KIT_PIANO_AS_SET): with the table
// of 2026-12-04 its median is 7.3 dB under (with the table before, PJ_DRUMCAL_TABLE=0, it was 8.2: the default goes
// with the table, shiftDbNow; a table emitted anew has its own to find). PJ_DM_SHIFT: dB. The TR-909 kit has the 808's gains, its circuits being
// the 808's: not measured by itself.
double shiftDbNow() { return knob("PJ_DRUMCAL_TABLE", 1) > 0 ? -7.3 : -8.2; }
float analogGain(int key) {
  switch (key) {
    case 35: return 5.248f;
    case 36: return 9.441f;
    case 37: return 94.41f;
    case 38: return 24.27f;
    case 39: return 248.3f;
    case 40: return 20.89f;
    case 41: return 323.6f;
    case 43: return 248.3f;
    case 45: return 229.1f;
    case 47: return 226.5f;
    case 48: return 211.3f;
    case 50: return 138.0f;
    case 42: return 83.18f;
    case 44: return 102.3f;
    case 46: return 40.74f;
    case 49: return 37.58f;
    case 56: return 42.66f;
    case 62: return 39.36f;
    case 63: return 113.5f;
    case 64: return 421.7f;
    case 70: return 76.74f;
    case 75: return 78.52f;
    default: return 1.0f;
  }
}
float electronicGain(int key) {
  switch (key) {
    case 36: return 6.918f;
    case 38: return 13.65f;
    case 40: return 8.61f;
    case 41: return 8.128f;
    case 43: return 9.016f;
    case 45: return 8.318f;
    case 47: return 7.852f;
    case 48: return 6.761f;
    case 50: return 6.31f;
    case 52: return 5.821f;
    default: return 1.0f;
  }
}

}  // namespace

DrumMachineModel::DrumMachineModel(const Instrument& inst)
    : Tube(inst), analog_(analogKit(inst) || pj909Kit(inst)), sh_(new Shared(inst.fs)), c_(53) {
  const double fs = inst.fs;
  const bool is909 = pj909Kit(inst);
  const double shiftDb = knob("PJ_DM_SHIFT", shiftDbNow()), shift = std::pow(10.0, shiftDb / 20);
  auto put = [&](int key, Circuit* c) {
    // (the 808's low conga no higher than with the shift before: 1 dB more would peak at 1.67 at velocity 127)
    const double sh = analog_ && key == 64 ? std::pow(10.0, std::min(shiftDb, -8.2) / 20) : shift;
    c->gain = float((analog_ ? analogGain(key) : electronicGain(key)) * sh);
    c_[size_t(key - 35)].reset(c);
  };
  if (analog_) {
    // TR-909 techno voicing (OrchestraReview Drums #12, program 26, GS's Dance, and 30, its TR-909): punchier shorter-decay kick with
    // brighter attack click, snappier bright snare, tighter toms, and crisp shimmering hi-hats.
    put(35, new BassDrum808(fs, is909 ? 54.0 : 49.5, is909 ? 0.65 : 1.6, is909 ? 4200 : 2500));
    put(36, new BassDrum808(fs, is909 ? 62.0 : 56.0, is909 ? 0.35 : 0.75, is909 ? 5500 : 4000));
    {
      auto* r = new Ringer808(fs, is909 ? 510 : 455, 0.030, is909 ? 1850 : 1667, 0.025, 0.55);
      r->rim = true;
      r->kIn = 0.12f;
      put(37, r);
    }
    put(38, new Snare808(fs, is909 ? 0.78f : 0.45f, is909 ? 0.90f : 0.55f));
    put(39, new Clap808(fs));
    put(40, new Snare808(fs, is909 ? 0.88f : 0.65f, is909 ? 0.95f : 0.8f));
    // The toms and congas fall to their pitch: the 808's networks by their own swing's diodes, some 1.75 semitones at the
    // hardest, the 909's by its trigger's sweep, 6. PJ_DM_TOMFALL x (0: one fixed pitch, as before).
    static const float kFallAmt = float(knobFrom("PJ_DM_TOMFALL", 1.0, 0.0, false, "a tom's fall"));
    const float kFall808 = 0.106f * kFallAmt, kFall909 = 0.41f * kFallAmt;
    static const int tomKey[6] = {41, 43, 45, 47, 48, 50};
    static const double tomHz808[6] = {82, 100, 123, 152, 183, 222}, tomT60_808[6] = {0.60, 0.55, 0.48, 0.43, 0.38, 0.34};
    static const double tomHz909[6] = {92, 114, 138, 168, 204, 246}, tomT60_909[6] = {0.38, 0.35, 0.31, 0.28, 0.25, 0.22};
    for (int i = 0; i < 6; ++i) {
      auto* r = new Ringer808(fs, is909 ? tomHz909[i] : tomHz808[i], is909 ? tomT60_909[i] : tomT60_808[i]);
      r->noiseMix = is909 ? 0.10f : 0.06f;
      if (is909) r->drum(kFall909, 0.040 * std::pow(100 / tomHz909[i], 0.2));
      else r->drum(kFall808, tomT60_808[i] / 13.8);  // (with the square of the ring's own swing)
      put(tomKey[i], r);
    }
    put(42, new Hat808(fs, is909 ? 0.016 : 0.012));
    put(44, new Hat808(fs, is909 ? 0.010 : 0.008));
    put(46, new Hat808(fs, is909 ? 0.145 : 0.095));
    put(49, new Cymbal808(fs));
    put(56, new Cowbell808(fs));
    static const double congaHz[3] = {410, 285, 190}, congaT60[3] = {0.17, 0.21, 0.25};
    for (int i = 0; i < 3; ++i) {
      auto* r = new Ringer808(fs, congaHz[i], congaT60[i]);
      r->drum(kFall808, congaT60[i] / 13.8);
      put(62 + i, r);
    }
    put(70, new Maracas808(fs));
    put(75, new Ringer808(fs, 2500, 0.045));
  } else {
    put(36, new EKick(fs));
    put(38, new ESnare(fs, false));
    put(40, new ESnare(fs, true));
    static const int tomKey[6] = {41, 43, 45, 47, 48, 50};
    static const double tomHz[6] = {78, 95, 115, 138, 164, 196};
    for (int i = 0; i < 6; ++i) put(tomKey[i], new ETom(fs, tomHz[i]));
    put(52, new ReverseCymbal(fs));
  }
  out_ = float(knob("PJ_DM_OUT", 1.0));
}

DrumMachineModel::~DrumMachineModel() = default;

// (Each machine its own noise: two of them in a piece, the 808 and the 909, hissed the same samples before
// 2026-12-18, both from one number written here.)
void DrumMachineModel::seed(unsigned s) {
  Tube::seed(s);
  sh_->rng.reseed(streamSeed(Stream::kDrumMachineNoise, s));
  driftRng_.reseed(streamSeed(Stream::kPadDrift, s));
}

void DrumMachineModel::resetAir() {
  Tube::resetAir();
  for (Circuit* c : awake_) {
    c->clear();
    c->awake = false;
  }
  awake_.clear();
  sh_->bp1.clear();
  sh_->bp2.clear();
  sh_->metal = false;
  last_ = 0;
}

bool DrumMachineModel::asleep() const { return awake_.empty(); }

void DrumMachineModel::setKnobs(double decayMul, double tuneMul, double toneMul) {
  decayMul_ = decayMul;
  tuneMul_ = tuneMul;
  toneMul_ = toneMul;
  for (auto& c : c_)
    if (c) c->setParams(decayMul, tuneMul, toneMul);
}

void DrumMachineModel::tuneKey(int key, double mul) {
  if (key < 35 || key >= 35 + int(c_.size()) || !c_[size_t(key - 35)]) return;
  Circuit& c = *c_[size_t(key - 35)];
  c.keyTune = std::clamp(mul, 0.25, 4.0);
  c.setParams(decayMul_, tuneMul_, toneMul_);
}

// The electronic kit's oscillators and envelopes wander with their warmth and supply: about 1/f, a sum of leaky
// integrators (0.5, 2, 8 and 30 s) moved on to each stroke. The pitch 4 cents rms, most of it the kit's together, the bend's depth
// and the decay time 2 %, the level 0.2 dB. PJ_ED_DRIFT x (0: every stroke the same, as before).
void DrumMachineModel::drift(int key, Circuit& c) {
  static const double kDrift = knobFrom("PJ_ED_DRIFT", 1.0, 0.0, false, "a drift");
  if (kDrift <= 0) return;
  static const double tau[4] = {0.5, 2, 8, 30};
  const auto step = [&](Wander& w) {
    const double dt = w.at < 0 ? 1e9 : (clock_ - w.at) / instrument().fs;
    double sum = 0;
    for (int i = 0; i < 4; ++i) {
      const double keep = std::exp(-dt / tau[i]);
      w.x[i] = keep * w.x[i] + std::sqrt(1 - keep * keep) * 1.2247 * (driftRng_.sym() + driftRng_.sym());  // (rms 1)
      sum += 0.5 * w.x[i];
    }
    w.at = clock_;
    return kDrift * std::clamp(sum, -3.0, 3.0);
  };
  Wander* w = wander_[size_t(key - 35)].data();
  const double all = step(kitWander_), own = step(w[0]);
  c.dPitch = std::exp2(4 * (0.9 * all + 0.44 * own) / 1200);
  c.dDepth = 1 + 0.02 * step(w[1]);
  c.dDecay = 1 + 0.02 * step(w[2]);
  c.dLevel = std::pow(10.0, 0.2 * step(w[3]) / 20);
}

void DrumMachineModel::hit(int key, double v) {
  if (key < 35 || key >= 35 + int(c_.size()) || !c_[size_t(key - 35)]) return;
  Circuit* c = c_[size_t(key - 35)].get();
  if (analog_ && (key == 42 || key == 44) && c_[46 - 35]->awake) c_[46 - 35]->choke();  // (the closed hat shuts the open)
  if (!analog_) drift(key, *c);
  c->join = !analog_ && c->awake;
  c->trigger(v);
  if (key == 35 || key == 36) c->hand(kickLengthNow(instrument().name));  // (src/kicklength.h)
  if (!c->awake) {
    c->awake = true;
    awake_.push_back(c);
  }
}

float DrumMachineModel::sample() {
  ++clock_;
  float y = 0;
  if (!awake_.empty()) {
    Shared& s = *sh_;
    bool metal = false;
    for (const Circuit* c : awake_) metal |= c->metal;
    if (metal) s.metalTick();
    else if (s.metal) s.bp1.clear(), s.bp2.clear();
    s.metal = metal;
    // (the electronic kit's oscillator, reset by a stroke while the last one rang, jumped: until 2026-12-26)
    static const float kLeft = float(std::exp(-1 / (0.001 * instrument().fs)));
    for (Circuit* c : awake_) {
      float z = c->tick(s);
      if (c->join) c->left = c->was - z, c->join = false;
      if (c->left != 0) z += c->left, c->left = std::fabs(c->left) < 1e-7f ? 0 : c->left * kLeft;
      c->was = z;
      y += z;
    }
    // (asleep once rung down: every so often, a circuit checked)
    if ((++tick_ & 63) == 0)
      for (size_t i = 0; i < awake_.size(); ++i)
        if (awake_[i]->quiet()) {
          awake_[i]->clear();
          awake_[i]->was = awake_[i]->left = 0;
          awake_[i]->awake = false;
          awake_[i] = awake_.back();
          awake_.pop_back();
          break;
        }
  }
  last_ = out_ * y;
  return finish(last_);
}

DrumMachinePlayer::DrumMachinePlayer(DrumMachineModel& m) : Performer(m), m_(m) {}

void DrumMachinePlayer::soundController(int cc, double value) {
  const double u = (std::clamp(value, 0.0, 127.0) - 64) / 64.0;
  if (cc == 99) { nrpnMsb_ = int(value); return; }
  if (cc == 98) { nrpnLsb_ = int(value); return; }
  if (cc == 100 || cc == 101) { nrpnMsb_ = nrpnLsb_ = -1; return; }  // (an RPN: the data is not ours)
  if (cc == 6) {
    static const bool kKeyTune = knob("PJ_DM_KEYTUNE", 1) > 0;
    if (kKeyTune && nrpnMsb_ == 0x18 && nrpnLsb_ >= 0) m_.tuneKey(nrpnLsb_, std::exp2(std::clamp(value - 64, -24.0, 24.0) / 12.0));
    return;
  }
  if (cc == 75 || cc == 72) decayMul_ = std::exp2(2.0 * u);       // Decay: 0.25x .. 4x
  else if (cc == 74) toneMul_ = std::exp2(2.0 * u);                // Tone/Brightness: 0.25x .. 4x
  // (no pitch: until 2026-12-20 CC 71 and 76 turned it, which are General MIDI 2's resonance and vibrato rate, and a file's
  // resonance retuned its kick)
  else return;
  m_.setKnobs(decayMul_, tuneMul_, toneMul_);
}

bool DrumMachinePlayer::setKnob(int k, double x) {
  static const bool kKnobs = knob("PJ_DM_KNOBS", 1) > 0;
  if (!kKnobs || electronicKit(m_.instrument())) return false;  // (none of its circuits takes them: the common knobs keep theirs)
  const double u = 2.0 * std::clamp(x, 0.0, 1.0) - 1.0;
  if (k == 0) decayMul_ = std::exp2(2.0 * u);       // K1: decay (0.25x .. 4x)
  else if (k == 1) toneMul_ = std::exp2(2.0 * u);   // K2: tone/brightness (0.25x .. 4x)
  else if (k == 2) tuneMul_ = std::exp2(0.5 * u);   // K3: tune (+-6 semitones)
  else return false;
  m_.setKnobs(decayMul_, tuneMul_, toneMul_);
  return true;
}

void DrumMachinePlayer::noteOn(int midi, int velocity) {
  articulate(midi, velocity, false);
  note_ = midi;
  blowing_ = true;
  // (PJ_DM_ACCENT_CURVE=1, OrchestraReview Drums #12: authentic TR-808/909 global accent bus drive
  // above v104 so accented machine hits punch cleanly through the groove; 0 restores linear v / 127.)
  static const bool kAccCurve = knob("PJ_DM_ACCENT_CURVE", 1) > 0;
  double v = velocity / 127.0;
  // (The curve reaches 1.14 at velocity 127, and the full trigger, 1, at 117: held to 1 until 2026-12-18, every
  // velocity from 117 up was one stroke. Now what lies over 0.95 (velocity 113 up) is laid on 0.95 .. PJ_DM_ACCENT_TOP,
  // so each velocity keeps its own stroke. The top 1.07 by the owner's ear, 2026-12-18 ("mid is ok", between 1 and
  // 1.14): the accented bars of a groove 0.3 .. 0.9 dB louder than at 1. 1: velocity 127 as loud as before that day,
  // 113 .. 126 up to 0.5 dB softer. 1.14: the curve as written, velocity 127 about 2 dB louder (3 on the toms).)
  static const double kAccTop = std::clamp(knob("PJ_DM_ACCENT_TOP", 1.07), 1.0, 1.15);
  if (kAccCurve && velocity >= 105) {
    v *= 1.0 + 0.14 * (velocity - 104) / 23.0;
    if (v > 0.95) v = 0.95 + (v - 0.95) * (kAccTop - 0.95) / (1.14 - 0.95);
  }
  m_.hit(midi, v);
}

void DrumMachinePlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    tick(m / fs_);
    m_.process(out + i, m);
  }
  blowing_ = !m_.asleep();
}

}  // namespace pajupilli
