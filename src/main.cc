// pajupilli: a physical model of a Boehm concert flute.
//
//   ./pajupilli -note 69 -o a4.wav        play one note (MIDI), print its pitch
//   ./pajupilli -scale                    play C4..C7, print a tuning table
//   ./pajupilli -imp 69                   passive resonances of a fingering
//   ./pajupilli -slur 71 72 -dyn 0.2      slur into a note; print its pitch and level wobble
//   ./pajupilli -inst piccolo ...         piccolo, alto or bass flute, flute-c (default: flute, B foot);
//                                     notes are sounding MIDI pitches
//   ./pajupilli -h                        all options
//   ./pajupilli -live                     play it from the 25-key MIDI controller
//       [-dev hw:0] [-midi controller] [-period 64] [-periods 3] [-transpose 12] [-v] [-selftest]
#include <algorithm>
#include <cmath>
#include <memory>
#include <random>
#if defined(__SSE__)
#include <xmmintrin.h>
#endif
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cctype>
#include <cerrno>
#include <climits>
#include <ctime>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>
#include <vector>

#include "rng.h"
#include "jazzsinger.h"
#include "sing_formant.h"
#include "lyrics_bantu.h"
#include "director.h"
#include "analysis.h"
#include "brasssect.h"
#include "calibrate.h"
#include "midifile.h"
#include "organ.h"
#include "pianoinst.h"
#include "ensemble.h"
#include "lead.h"
#include "flute.h"
#include "live.h"
#include "player.h"
#include "keysout.h"
#include "keysvideo.h"
#include "reed.h"
#include "room.h"
#include "vmath.h"
#include "tuneup.h"
#include "voice.h"
#include "maqam.h"
#include "ebass.h"
#include "fretless.h"

using namespace pajupilli;

namespace {

constexpr int kFs = 48000;

struct Result { double f, clarity, rms, pitchSd = 0, levelWobble = 0; };

Calibration gCal;
const Instrument* gInst = &concertFlute();

// The string ensembles (strings, slow-strings, tremolo-strings, pizzicato-strings) and the orchestra
// hit are many players (src/stringsect.cc, src/orchhit.cc), not one voice: -note, -scale and -seq
// play the whole section in the room, as -play does (its seats' key levels too), and keep it in stereo; what is measured is
// the two sides' mean. (Their Instrument is a placeholder: a single Voice of it would be a sitar.)
const RoomSpec* gRoom = nullptr;
bool sectionInst(const Instrument& in) { return std::strcmp(in.family, "orchestra") == 0; }

// One block of a section's sound: kept in stereo (interleaved), returned as the sides' mean.
std::vector<float> renderSection(Ensemble& ens, int n, std::vector<float>* keep) {
  std::vector<float> l(n), r(n), x(n);
  for (int i = 0; i < n; i += 128) ens.render(l.data() + i, r.data() + i, std::min(128, n - i));
  for (int i = 0; i < n; ++i) {
    x[i] = 0.5f * (l[i] + r[i]);
    if (keep) { keep->push_back(l[i]); keep->push_back(r[i]); }
  }
  return x;
}

Result playNote(int midi, double secs, double dyn, std::vector<float>* keep) {
  if (sectionInst(*gInst)) {
    Ensemble ens(*gInst, gCal, 1, false, gRoom);
    ens.setVelocityGain(true);  // (each seat's key levels, as -play has them)
    const int n = int(secs * kFs);
    ens.noteOn(midi, 90);
    std::vector<float> x = renderSection(ens, n, keep);
    ens.noteOff(midi);
    const int a = n * 2 / 3, len = n - a;
    const double f0 = noteFrequency(midi);
    Result r;
    r.f = estimatePitch(x.data() + a, len, kFs, f0 / 2.2, f0 * 2.2, &r.clarity);
    r.rms = rms(x.data() + a, len);
    return r;
  }
  Voice v(*gInst);
  Performer& pl = v.player();
  pl.setCalibration(gCal);
  pl.setDynamics(dyn);
  if (const char* cv = std::getenv("PJ_NOTE_VIB")) {  // (tests: the director's vibrato cue, this deep)
    Cue c{};
    c.v[kCueLevel] = c.v[kCueLevelEnd] = c.v[kCueSwellPeak] = 0.5f;
    c.v[kCueLength] = c.v[kCueVibRate] = 1;
    c.v[kCueVibDepth] = float(std::atof(cv));
    c.v[kCueVibDelay] = 0.2f;
    if (const char* pe = std::getenv("PJ_NOTE_END")) c.v[kCuePhraseEnd] = float(std::atof(pe));  // (a phrase's last note: 1; the piece's: 2)
    if (const char* er = std::getenv("PJ_NOTE_ERA")) c.v[kCueEra] = float(std::atof(er)), c.v[kCueMelody] = 1;  // (1: a Baroque melody's note)
    pl.direct(c);
  }
  const int n = int(secs * kFs);
  std::vector<float> x(n);
  pl.noteOn(midi, 90);
  v.render(x.data(), n);
  const bool timp = std::strcmp(gInst->name, "timpani") == 0;
  // (Timpani: measure the principal (1,1) mode early before the longer-ringing (2,1)/(3,1)
  // overtones take over the tail, and bound the pitch search around f0; OrchestraReview Percussion #12.)
  const int a = timp ? std::min(n / 2, int(0.08 * kFs)) : n * 2 / 3;
  const int len = timp ? std::max(1, std::min(n - a, int(0.57 * kFs))) : n - a;
  const double f0 = tunedHz(midi);
  const double span = timp ? 1.35 : 2.2;
  Result r;
  r.f = estimatePitch(x.data() + a, len, kFs, f0 / span, f0 * span, &r.clarity);
  // (PJ_PITCH_OCTCHECK=1, OrchestraReview Flute/Clarinet #12: on high-register notes (> 1.2 kHz,
  // e.g. piccolo C#7), breath noise can nudge YIN's first-period dip slightly above 0.15 so it
  // latches onto the 2x sub-octave lag even when the tone is cleanly at f0. Verify via Hann-windowed
  // Goertzel power at f0 vs f0/2 before accepting a sub-octave read; genuine octave-low faults stay flagged.)
  static const bool kOctCheck = knob("PJ_PITCH_OCTCHECK", 1) > 0;
  if (kOctCheck && !timp && f0 > 1200 && r.f > 0 && r.f < 0.6 * f0 && len >= 256) {
    auto gpow = [&](double freq) {
      const double w = 2 * M_PI * freq / kFs, c = 2 * std::cos(w);
      double s1 = 0, s2 = 0;
      const int gn = std::min(len, 4096);
      for (int k = 0; k < gn; ++k) {
        const double s0 = x[a + k] * (0.5 - 0.5 * std::cos(2 * M_PI * k / gn)) + c * s1 - s2;
        s2 = s1;
        s1 = s0;
      }
      return s1 * s1 + s2 * s2 - c * s1 * s2;
    };
    if (gpow(f0) > 4.0 * gpow(0.5 * f0)) {
      double cHi = 0;
      const double fHi = estimatePitch(x.data() + a, len, kFs, f0 / 1.35, f0 * 1.35, &cHi);
      // (Only a reading as clear: noise leaves both lags alike. A synth's real part an octave down, lead-fifths' pair or a
      // sub-oscillator, makes the long period the true one, 1.00 against 0.24 .. 0.70: read at f0 it came out up to 466 c off.)
      if (fHi > 0 && cHi > r.clarity - 0.1) r.f = fHi, r.clarity = cHi;
    }
  }
  r.rms = rms(x.data() + a, len);
  // Steadiness from 0.4 s on: the spread of the pitch over frames of >= 6
  // periods (cents, rms) and the level's (max - min) / mean.
  {
    const int fr = int(std::max(0.05, 6 / f0) * kFs);
    std::vector<double> cs, ls;
    for (int i = int(0.4 * kFs); i + fr <= n; i += fr) {
      const double f = estimatePitch(x.data() + i, fr, kFs, f0 / 1.5, f0 * 1.5);
      if (f > 0) cs.push_back(1200 * std::log2(f / f0));
      ls.push_back(rms(x.data() + i, fr));
    }
    if (cs.size() > 1) {
      double m = 0, v = 0;
      for (double c : cs) m += c;
      m /= cs.size();
      for (double c : cs) v += (c - m) * (c - m);
      r.pitchSd = std::sqrt(v / cs.size());
    }
    if (!ls.empty()) {
      double lm = 0, lmin = 1e9, lmax = 0;
      for (double l : ls) { lm += l; lmin = std::min(lmin, l); lmax = std::max(lmax, l); }
      lm /= ls.size();
      r.levelWobble = lm > 0 ? (lmax - lmin) / lm : 0;
    }
  }
  if (keep) keep->insert(keep->end(), x.begin(), x.end());
  return r;
}

double cents(double f, double ref) { return 1200 * std::log2(f / ref); }

const char* noteName(int m) {
  static const char* n[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "Bb", "B"};
  static char buf[16];
  std::snprintf(buf, sizeof buf, "%s%d", n[m % 12], m / 12 - 1);
  return buf;
}

// Passive resonances seen by the jet: a pressure impulse in the window branch,
// the window flow's spectrum; peaks of |Y|.
void impulse(int midi) {
  auto flp = Voice::makeModel(*gInst);  // at the model's own rate
  Tube& fl = *flp;
  const double fs = fl.fs();
  // PJ_IMPHOLES: any fingering (tools/fitgrid.py).
  const char* holes = std::getenv("PJ_IMPHOLES");
  if (!holes || !*holes) holes = noteInfo(*gInst, midi)->holes;
  if (const char* s = std::getenv("PJ_IMPSEED")) fl.seed(unsigned(std::atoi(s)));  // (an instrument's own draws: as voice s)
  fl.selectPipe(midi);
  fl.setHoles(holes);
  // Let the pads settle and their thuds die away: at 0.1 s the bore still rings
  // louder than the response to the test impulse.
  std::vector<float> tmp(size_t(fs), 0.0f);
  fl.process(tmp.data(), int(tmp.size()));
  const int n = 1 << 16;
  std::vector<double> q(n);
  for (int i = 0; i < n; ++i) {
    fl.testDrive(i == 0 ? 1.0 : 0.0);
    float y;
    fl.process(&y, 1);
    q[i] = fl.testResponse();
    if (std::getenv("PJ_IMPOUT")) q[i] = y;  // the radiated sound instead
    // (PJ_IMPDIP=k: the directional part k (Tube::takeDipole; 0 .. 2 along the axes, 3 .. 7 the second order's), on
    // the radiated sound's scale)
    static const int kDip = std::getenv("PJ_IMPDIP") ? std::atoi(std::getenv("PJ_IMPDIP")) : -1;
    if (kDip >= 0 && kDip < fl.dipoleParts() && fl.dipoleAxes()) q[i] = fl.takeDipole(1, kDip)[0];
  }
  if (const char* dump = std::getenv("PJ_IMPDUMP")) {  // the impulse response (Pa per 1e-8 m^3/s), float64
    if (FILE* f = std::fopen(dump, "wb")) {
      std::fwrite(q.data(), sizeof(double), q.size(), f);
      std::fclose(f);
    }
  }
  // DFT magnitude on a fine grid, peaks below 4 kHz.
  std::printf("%s fingering %s, %s peaks (Hz):", noteName(midi), holes, gInst->reed() || gInst->lip() ? "impedance" : "admittance");
  const double df = 0.5, f0 = 20;  // peaks parabolic in log magnitude (from 20 Hz: a tuba's valved second partial)
  std::vector<double> lm;
  for (double f = f0; f < 4000 / gInst->scale; f += df) {
    // Goertzel
    const double w = 2 * M_PI * f / fs;
    double s1 = 0, s2 = 0;
    const double c = 2 * std::cos(w);
    for (int i = 0; i < n; ++i) { const double s0 = q[i] + c * s1 - s2; s2 = s1; s1 = s0; }
    const double re = s1 - s2 * std::cos(w), im = s2 * std::sin(w);
    lm.push_back(std::log(re * re + im * im + 1e-300));
  }
  // Peaks standing at least 3 dB over the troughs on both sides (not ripples).
  for (int i = 1; i + 1 < int(lm.size()); ++i) {
    if (!(lm[i] > lm[i - 1] && lm[i] >= lm[i + 1])) continue;
    double lo = lm[i], ro = lm[i];
    for (int k = i - 1; k >= 0 && lm[k] <= lm[i]; --k) lo = std::min(lo, lm[k]);
    for (int k = i + 1; k < int(lm.size()) && lm[k] <= lm[i]; ++k) ro = std::min(ro, lm[k]);
    if (lm[i] - std::max(lo, ro) < 0.69) continue;
    const double a0 = lm[i - 1], a1 = lm[i], a2 = lm[i + 1];
    std::printf(" %.2f", f0 + df * (i + 0.5 * (a0 - a2) / (a0 - 2 * a1 + a2)));
    if (std::getenv("PJ_IMPMAG")) std::printf("[%.1f dB]", 10 / std::log(10.0) * lm[i] - 20 * std::log10(1e-8));
  }
  std::printf("  (target %.1f)\n", noteFrequency(midi));
}

}  // namespace

// Fuzz: random notes, velocities and controls for `secs`; reports NaN resets
// and the peak. Exit 1 on any non-finite sample or reset.
int fuzz(double secs, unsigned seed) {
  Voice v(*gInst);
  Performer& pl = v.player();
  Tube& fl = v.model();
  const int lo = gInst->lo + gInst->transpose, span = gInst->hi - gInst->lo + 1;
  Rng rng(streamSeed(Stream::kFuzz, seed));  // (src/rng.h, as every random source)
  std::uniform_real_distribution<double> u(0, 1);
  std::vector<float> x(64);
  double peak = 0;
  bool bad = false;
  int held = -1;
  for (long n = 0; n < long(secs * kFs); n += 64) {
    if (u(rng) < 0.02) {
      const int m = lo + int(u(rng) * span);
      const int vel = 1 + int(u(rng) * 126);
      if (std::getenv("PJ_FUZZLOG")) std::fprintf(stderr, "%.3f on %d %d\n", n / double(kFs), m, vel);
      pl.noteOn(m, vel);
      if (held >= 0 && u(rng) < 0.7) pl.noteOff(held);
      held = m;
    }
    if (u(rng) < 0.005 && held >= 0) { pl.noteOff(held); held = -1; }
    if (u(rng) < 0.01) pl.setDynamics(u(rng));
    if (u(rng) < 0.01) pl.setLipRoll(2 * u(rng) - 1);
    if (u(rng) < 0.01) pl.setBreath(u(rng) - 0.5);
    if (u(rng) < 0.005) pl.setFlutter(u(rng) < 0.5 ? 0 : u(rng));
    if (u(rng) < 0.005) pl.setVibrato(0.15 * u(rng));
    if (u(rng) < 0.003) pl.setHold(u(rng) < 0.5);
    v.render(x.data(), 64);
    for (float v : x) { bad |= !std::isfinite(v); peak = std::max(peak, double(std::fabs(v))); }
    static FILE* dump = std::getenv("PJ_FUZZRAW") ? std::fopen(std::getenv("PJ_FUZZRAW"), "wb") : nullptr;
    if (dump) std::fwrite(x.data(), 4, 64, dump);  // (raw float32 at 48 kHz, to look at a peak)
  }
  // (and on size: no instrument's one voice reaches 32, +30 dB, in random playing; the largest,
  // 21, the string ensembles and the orchestra hit. PJ_FUZZ_CEIL)
  static const double kCeil = knob("PJ_FUZZ_CEIL", 32);
  const bool big = peak > kCeil;
  std::printf("fuzz %.0f s seed %u: peak %.3f%s, resets %d, %s\n", secs, seed, peak, big ? " (over the ceiling)" : "", fl.resets(),
              bad || big || fl.resets() ? "FAIL" : "ok");
  return bad || big || fl.resets() ? 1 : 0;
}

// A NaN injected into the window must not silence the flute for good.
// -bodyclick (with -inst NAME, -o OUT.wav, -secs S): the instrument's body answering a click where its strings drive
// it (Tube::testClick: the bridge's centre; the harp's board at its middle string; the piano's at middle C), nothing
// played: 0.25 s of quiet, an impulse of 1e-3 N s, then S seconds (-secs, 1 by default) of the body ringing, mono 48 kHz,
// dry. With PJ_BODY_OUT=1 the same run gives the click as the strings' signal, so the two files' ratio is the body's
// response in nuotintaja/kaikukoppa's units (the owner, 2026-12-13: "add the click method to all resonance bodies").
int bodyClickTest(const char* out, double secs) {
  Voice v(*gInst);
  const int pre = int(0.25 * kFs);
  std::vector<float> x(size_t(pre + secs * kFs), 0.0f);
  v.render(x.data(), pre);
  v.model().testClick(1e-3);
  v.render(x.data() + pre, int(x.size()) - pre);
  double peak = 0;
  for (float s : x) peak = std::max(peak, double(std::fabs(s)));
  std::printf("%s: body click, peak %.3g\n", gInst->name, peak);
  if (out && !writeWav(out, x, kFs, 1)) { std::fprintf(stderr, "cannot write %s\n", out); return 1; }
  return peak > 0 ? 0 : 1;
}

int nanTest() {
  Voice v(*gInst);
  Performer& pl = v.player();
  Tube& fl = v.model();
  // A4 (written) on the flutes; mid-range elsewhere.
  pl.noteOn((gInst->design ? (gInst->lo + gInst->hi) / 2 : 69) + gInst->transpose, 80);
  std::vector<float> x(kFs / 2);
  // (its openings apart, as an aimed wind sends them to the room: each must come back too, not the sum alone)
  const bool aims = !gInst->modal() && !gInst->plucked();
  if (aims) fl.aimOn(-1);
  const int parts = aims ? fl.parts() : 0;
  auto heard = [&] {
    std::vector<double> r(size_t(std::max(parts, 0)));
    for (int j = 0; j < parts; ++j) fl.takePart(64, j);
    std::vector<float> y(512);
    v.render(y.data(), 512);
    for (int j = 0; j < parts; ++j) r[size_t(j)] = rms(fl.takePart(512, j), 512);
    return r;
  };
  v.render(x.data(), int(x.size()));
  const std::vector<double> before = heard();
  fl.testDrive(NAN);
  // (A plucked or struck note does not come back after the reset clears it:
  // the key again.)
  const bool struck = gInst->modal() || gInst->plucked();
  if (struck) {
    v.render(x.data(), 64);
    pl.noteOn((gInst->design ? (gInst->lo + gInst->hi) / 2 : 69) + gInst->transpose, 80);
    x.resize(3 * kFs);  // (a reversed cymbal swells for ~2 s)
  }
  v.render(x.data(), int(x.size()));
  // (A struck sound may be over in 50 ms: its peak, not the second half's level.)
  double r = rms(x.data() + x.size() / 2, int(x.size() / 2));
  if (struck) {
    r = 0;
    for (float s : x) r = std::max(r, double(std::fabs(s)));
  }
  bool finite = true;
  for (float v : x) finite &= std::isfinite(v);
  const std::vector<double> after = heard();
  // (those that sounded: a hole closed since the note's grace holds 1e-12 of it, and nothing after the reset)
  double most = 0;
  for (double b : before) most = std::max(most, b);
  int lost = 0;
  for (int j = 0; j < parts; ++j) lost += !(after[size_t(j)] > 0.1 * before[size_t(j)]) && before[size_t(j)] > 1e-6 * most;
  const bool ok = fl.resets() == 1 && finite && r > 1e-3 && lost == 0;
  std::printf("nan recovery: resets %d, finite %d, rms after %.4f, %d of %d parts to the room lost: %s\n", fl.resets(), finite, r, lost,
              parts, ok ? "ok" : "FAIL");
  return ok ? 0 : 1;
}

// Slur from `from` into `to` (as on the keyboard: overlap, then release) and
// measure the settled note in 20 ms frames: mean pitch, pitch wobble (std of
// cents), level wobble (peak-to-peak / mean) and frames in another register.
// Register map: the note at mezzo-forte, its breath pressure swept slowly
// (log) from x0.25 to x3 and back. Prints the regimes that sound, as the ratio
// of the sounding pitch to the note's, with the pressure range of each.
// A flute: the fundamental from threshold, the next register only well above
// the normal pressure, back down at a lower pressure (hysteresis).
int rampTest(int midi, double secs) {
  Voice voice(*gInst);
  Performer& pl = voice.player();
  pl.setCalibration(gCal);
  pl.setDynamics(0.5);
  pl.setWander(0);
  const double f0 = noteFrequency(midi), lo = 0.25, hi = 3.0;
  const int frame = std::max(1024, int(4 * kFs / f0));
  std::vector<float> x(frame);
  pl.setPressureScale(lo);
  pl.noteOn(midi, 64);
  struct Seg { std::string r; double a, b; };
  for (int dir = 0; dir < 2; ++dir) {
    std::vector<Seg> segs;
    const int n = int(secs * kFs / frame);
    for (int k = 0; k < n; ++k) {
      const double u = double(k) / n, s = dir == 0 ? lo * fastPow(hi / lo, u) : hi * fastPow(lo / hi, u);
      pl.setPressureScale(s);
      voice.render(x.data(), frame);
      std::string r = "-";
      if (rms(x.data(), frame) > 2e-3) {
        double clarity = 0;
        const double f = estimatePitch(x.data(), frame, kFs, f0 * 0.4, f0 * 6, &clarity);
        const double q = f / f0;
        char b[16];
        if (clarity < 0.6 || f <= 0) r = "?";
        else if (std::fabs(q - std::round(q)) < 0.04 * q) std::snprintf(b, sizeof b, "%.0f", q), r = b;
        else std::snprintf(b, sizeof b, "%.2f", q), r = b;
      }
      if (segs.empty() || segs.back().r != r) segs.push_back({r, s, s});
      else segs.back().b = s;
    }
    std::printf("%s %s:", noteName(midi), dir == 0 ? "up  " : "down");
    for (const Seg& g : segs) std::printf(" %s [%.2f-%.2f]", g.r.c_str(), g.a, g.b);
    std::printf("\n");
  }
  return 0;
}

int slurTest(int from, int to, double dyn, double secs, std::vector<float>* keep) {
  Voice voice(*gInst);
  Performer& pl = voice.player();
  pl.setCalibration(gCal);
  pl.setDynamics(dyn);
  pl.setWander(0);  // measure the model, not the player's natural drift
  std::vector<float> a(int(0.4 * kFs)), x(int(secs * kFs));
  pl.noteOn(from, 70);
  voice.render(a.data(), int(a.size()));
  pl.noteOn(to, 70);
  pl.noteOff(from);
  voice.render(x.data(), int(x.size()));
  if (keep) { keep->insert(keep->end(), a.begin(), a.end()); keep->insert(keep->end(), x.begin(), x.end()); }
  const double f0 = noteFrequency(to);
  const int n = int(std::max(0.02, 3 / f0) * kFs);  // 20 ms, >= 3 periods
  std::vector<double> cs, ls;
  int other = 0;
  // Register by the spectrum (a bright note's third harmonic can outweigh its
  // fundamental and fool a pitch tracker): in register if the fundamental is
  // within 25 dB of the strongest of f0 .. 4 f0 and no subharmonic rivals it.
  auto level = [&](const float* y, double f) {  // Hann-windowed Goertzel, power
    const double w = 2 * M_PI * f / kFs, c = 2 * std::cos(w);
    double s1 = 0, s2 = 0;
    for (int k = 0; k < n; ++k) {
      const double s0 = y[k] * (0.5 - 0.5 * std::cos(2 * M_PI * k / n)) + c * s1 - s2;
      s2 = s1;
      s1 = s0;
    }
    return s1 * s1 + s2 * s2 - c * s1 * s2;
  };
  for (int i = int(0.15 * kFs); i + n <= int(x.size()); i += n) {
    const float* y = x.data() + i;
    const double l1 = level(y, f0);
    double lmax = l1;
    for (int h = 2; h <= 4 && h * f0 < 0.45 * kFs; ++h) lmax = std::max(lmax, level(y, h * f0));
    const double sub = std::max(level(y, f0 / 2), level(y, f0 * 1.5));
    // (A subharmonic within 10 dB: another regime. Breath noise in a 20 ms frame
    // reached -14 dB at 1.5 f0 on the piccolo's A6, whose mean there is -33 dB.)
    if (l1 < lmax * 3e-3 || sub > l1 * 0.1) { ++other; continue; }
    const double f = estimatePitch(y, n, kFs, f0 / 1.3, f0 * 1.3);
    const double c = f > 0 ? cents(f, f0) : 1e4;
    if (std::fabs(c) > 300) { ++other; continue; }
    cs.push_back(c);
    ls.push_back(rms(x.data() + i, n));
  }
  double m = 0, v = 0, lm = 0, lmin = 1e9, lmax = 0;
  for (double c : cs) m += c;
  m /= std::max<size_t>(1, cs.size());
  for (double c : cs) v += (c - m) * (c - m);
  v = std::sqrt(v / std::max<size_t>(1, cs.size()));
  for (double l : ls) { lm += l; lmin = std::min(lmin, l); lmax = std::max(lmax, l); }
  lm /= std::max<size_t>(1, ls.size());
  const std::string fromName = noteName(from), toName = noteName(to);
  std::printf("slur %s -> %s dyn %.2f: mean %+.0f cents, wobble %.1f cents, level %.4f wobble %.0f %%, "
              "other register %d/%d frames\n", fromName.c_str(), toName.c_str(), dyn, m, v, lm,
              ls.empty() ? 0.0 : 100 * (lmax - lmin) / lm, other, other + int(cs.size()));
  return 0;
}

const char kUsage[] =
    "pajupilli: physical models of the Boehm flute and other woodwinds.\n"
    "\n"
    "usage: pajupilli [-inst NAME] MODE [options]\n"
    "\n"
    "Instrument:\n"
    "  -inst NAME          flute (default, B foot), flute-c (C foot), piccolo,\n"
    "                      alto or bass; recorder (alto; soprano-, tenor-,\n"
    "                      bass-recorder), ocarina, shakuhachi, panflute;\n"
    "                      clarinet, soprano-sax, alto-sax, tenor-sax, baritone-sax;\n"
    "                      oboe, bassoon, duduk, shawm; horn (in F, valves),\n"
    "                      trumpet, muted-trumpet (Harmon), trombone (slide), tuba;\n"
    "                      sitar, banjo, shamisen, koto, kalimba, fiddle; tinkle-bell,\n"
    "                      agogo, steel-drums, woodblock, taiko, reverse-cymbal;\n"
    "                      vibraphone;\n"
    "                      fret-noise, breath-noise, seashore, bird-tweet, telephone,\n"
    "                      helicopter, applause, gunshot (and the synth leads, pads,\n"
    "                      the double bass: -inst nosuch lists them all).\n"
    "                      Notes are sounding MIDI\n"
    "                      pitches (flute 59..96, piccolo 74..107, alto 55..88,\n"
    "                      bass 48..74; -note out of range prints the range)\n"
    "  -cfoot              the flute with a C foot (no low B key): same as\n"
    "                      -inst flute-c\n"
    "\n"
    "Modes:\n"
    "  -live               play from a MIDI keyboard\n"
    "  -selftest           -live without a keyboard: plays an arpeggio\n"
    "  -inst electric-piano-1:OUTPUT  an electric piano with its output forced:\n"
    "                      preamp, suitcase, di, combo, leslie (the two Leslies);\n"
    "                      electric-piano-2 (the FM piano): di, combo, leslie\n"
    "  -inst drums         (live) the drum kit on the keys and the pads, as General\n"
    "                      MIDI's drum keys: the keyboard's lowest C the bass drum (36)\n"
    "  -pads drums         (live) the pads play the drum kit beside any instrument\n"
    "                      (bank A 36..43, bank B 44..51) instead of breath and flutter\n"
    "  -note M             play one note, print its pitch\n"
    "  -scale              play the whole range, print a tuning table\n"
    "  -demo               a slurred scale and a short phrase\n"
    "  -seq \"EVENTS\"       play key events, print each note's articulation:\n"
    "                      on N V, off N, wait S (overlap = slur; overlapped and\n"
    "                      much harder = tongued legato, much softer = a glide;\n"
    "                      held < 0.12 s = a staccato tongue stop)\n"
    "  -slur A B           slur from A into B, print pitch and level wobble\n"
    "  -imp M              passive resonances of a fingering\n"    "  -ramp M             register map: breath x0.25 .. x3 and back (-secs per way)\n"
    "  -cal                relearn the tuning (cached in ~/.cache/pajupilli)\n"
    "  -fuzz SECS SEED     random playing, check for blow-ups\n"
    "  -brassvoice SPEC    the brass section's voicings (\"mode bigband; chord Dm7 77; chord G7 77\")\n"
    "  -nantest            check recovery from NaN states\n"
    "  -scatter            how much a silent instrument gives back of the room's\n"
    "                      sound, per octave band\n"
    "  -roomimp ROOM       the room at the microphones: room vs direct sound,\n"
    "                      left/right balance and correlation over time\n"
    "  -tuneup [SPEC]      a symphony orchestra tunes: the oboe's A, the woodwinds,\n"
    "                      the brass, the strings in fifths (-o FILE.wav; -pitch\n"
    "                      its A). SPEC: form=ritual|together|widen|narrow,\n"
    "                      secs=45,size=1,\n"
    "                      stir=0.35,detune=1,seed=1,room=concert,\n"
    "                      players=woodwinds+brass+strings\n"
    "  -tuneup_plan FILE   ... who plays what and when, as a table\n"
    "  -play FILE.mid      play a MIDI file: each channel's GM program on its\n"
    "                      instrument (or the nearest built), drums on the\n"
    "                      percussion built; played as it is rendered (or -o)\n"
    "  -maqam M            with -play: the tuning of Arabic and Middle Eastern music: auto (the\n"
    "                      director reads it), off, or a maqam (hijaz, rast, bayati, ...: MANUAL.md)\n"
    "  -director M         with -play: the director (Director.md) reads the whole file first\n"
    "                      and gives every part one reading: phrases, dynamics, accents,\n"
    "                      vibrato, a final ritardando, fermatas. auto (default): only\n"
    "                      for a file with no performance of its own; on; off\n"
    "  -volume DB          with -play: the whole mix up or down (e.g. -volume -6); played live, the\n"
    "                      volume ramps down by itself when the mix reaches the limit and prints\n"
    "                      'volume level N', the -volume N that starts there (PJ_AUTO_VOLUME=0: off)\n"
    "  -start_time T       with -play: begin at T in the song (seconds or m:ss, e.g. 2:35)\n"
    "  -organ NAME         which church organ: large (default), janakkala (40 stops, North German baroque)\n"
    "  -hammer_pos X       where the grand's hammers strike, a share of the string (default 0.125)\n"
    "  -piano_close DB     the grand's close microphones down by DB (e.g. -6), the board heard\n"
    "                      through the room making up the rest (default 0: all close mics)\n"
    "  -piano_mics M       the grand's close microphones: pair (default, a crossed figure-of-eight\n"
    "                      pair) or array (32 mono omnis in a line across the board, crossfaded\n"
    "                      80/20 at the bass end to 20/80 at the treble end)\n"
    "  -tuning \"grand-piano;grand-piano-stretch,organ;tet12\"   a tuning per instrument (quote it: the ; is the shell's)\n"
    "  -tuning NAME        the organ's tuning: jyrki-spectral (default, adaptive by the pipes' partials),\n"
    "                      jyrki-heuristic (adaptive by an interval table), tet12, meantone,\n"
    "                      kirnberger3, neidhardt, lehman\n"
    "  -pianist            with -play: each piano part's sustain pedal planned from\n"
    "                      its notes (research/pedaling.md), the file's own set\n"
    "                      aside: changed with the harmony, sparing in a linear\n"
    "                      texture (PJ_PIANIST_LOG=1: every decision)\n"
    "  -reinstrument R     with -play: FROM=TO[,FROM=TO]: a channel's instrument\n"
    "                      (a name, a family, or * for all but the drums) on\n"
    "                      another (organ: the church organ by its plan), e.g.\n"
    "                      -reinstrument grand-piano=organ,piano=tonewheel;\n"
    "                      electric-piano-1:OUTPUT forces its output (preamp,\n"
    "                      suitcase, di, combo, leslie: the two Leslies; for\n"
    "                      electric-piano-2 di, combo, leslie), e.g.\n"
    "                      -reinstrument grand-piano=electric-piano-1:leslie\n"
    "  -style S            with -play: the director's reading in style S (baroque, classical,\n"
    "                      romantic; french: Baroque with notes inegales; auto: read from\n"
    "                      the rhythm), and the director on\n"
    "  -rubato             with -play: the soloist's own time: the tempo shaped by the\n"
    "                      phrasing (each phrase, its halves and the piece an arch, a breath\n"
    "                      between phrases, leans before dissonances, a deeper final rit.);\n"
    "                      not under a drummer, not a file with its own time; director on\n"
    "  -only LIST          with -play: only these heard: instrument names, families,\n"
    "                      channels (11 or ch11) or drums, e.g. -only choir,oboe,16\n"
    "                      (the piece's tempo and phrasing read from all its parts)\n"
    "  -onlyskip LIST      as -only, and the song from just before their first note\n"
    "  -singer-dynamics    the lead singer practises its dynamics (the level a breath pressure gives,\n"
    "                      by voice and key): writes src/singerdyn_data.h\n"
    "  -singer-vowels      the lead singer practises the words' vowels (each vowel of the French,\n"
    "                      German, Italian, English and Latin readers against its \"ah\", by voice and\n"
    "                      key): writes src/singervowel_data.h; build again to use it\n"
    "  -singer-formants    the lead singer practises its resonances (the tract's first resonance, the\n"
    "                      level and the ring by voice, vowel, key and the mouth's shape, for\n"
    "                      PJ_SINGER_FTUNE): writes src/singerformant_data.h; build again to use it\n"
    "  -singer-intonation [VOICE ...]  the lead singer practises its intonation with its ear off (the\n"
    "                      folds' tension by voice, key, vowel and breath pressure): writes\n"
    "                      src/singerintone_data.h, other voices' rows kept; build again to use it\n"
    "                      (no voice: mezzo and baritone; all: every voice; PJ_SINGER_INTONE_PROBE=1:\n"
    "                      measures what the table built in leaves, writes nothing)\n"
    "  -singer-practice    the lead singer practises its notes and intervals (slurred and\n"
    "                      direct) and writes src/singer_data.h; build again to use it\n"
    "  -polydemo           a line, a held note under a melody, chords, a rolled\n"
    "                      chord; with -ensemble also a chorale (-o to save,\n"
    "                      stereo)\n"
    "\n"
    "Options:\n"
    "  -o FILE.wav         write the sound (48 kHz)\n"
    "  -out_mp4 FILE.mp4   write FILE.wav, then a video of it over pajupilli.png, with the words a singer\n"
    "                      sang karaoke style (FILE.ass; PJ_KARAOKE=0: without) (needs ffmpeg;\n"
    "                      the image is looked for beside the program, then in this folder); with\n"
    "                      piano, harpsichord or organ parts their notes falling onto a keyboard\n"
    "                      instead, the words under it (PJ_NOTES=0: the still image; PJ_NOTES_THEME\n"
    "                      slate, ivory, parchment, sage, night, walnut; PJ_NOTES_FALL 3.2 s;\n"
    "                      PJ_NOTES_FPS 60; PJ_NOTES_TITLE 7 s, 0 none; PJ_NOTES_GLOW 0 none); a\n"
    "                      fragmented MP4: mpv plays it while it is being made, as far as it is\n"
    "                      written (PJ_MP4_FASTSTART=1: one index at the end, playable when done)\n"
    "  -secs S             note length (default 1)\n"
    "  -dyn D              dynamics 0 (piano) .. 1 (forte), default 0.5\n"
    "  -dump FILE          with -note: raw float32 window pressure\n"
    "\n"
    "Live options:\n"
    "  -dev PCM            ALSA device (default: default, via PipeWire)\n"
    "  -midi NAME          MIDI client name to connect to\n"
    "  -period N           frames per period (default 64)\n"
    "  -periods N          periods in the buffer (default 3)\n"
    "  -transpose N        keys to sounding pitch (default: the lowest C plays\n"
    "                      the instrument's lowest octave); with -play: every\n"
    "                      note but the drums N semitones (12: an octave up)\n"
    "  -v                  verbose\n"
    "  -poly N             up to N flutes (default 8; 1 = a single flute): keys\n"
    "                      struck together, or held together over 100 ms, get\n"
    "                      flutes of their own\n"
    "\n"
    "Ensemble and room (live and -polydemo):\n"
    "  (-inst flute, live and -polydemo: a pool of 4 or more is a flute choir,\n"
    "   alto and bass flutes below the flute's range; PJ_FLUTESONLY=1: flutes)\n"
    "  -ensemble [LIST]    a flute choir instead of -poly: bass, alto, two flutes\n"
    "                      and a piccolo (default LIST bass,alto,flute,flute,piccolo);\n"
    "                      notes go to the instrument they suit, chords low to high\n"
    "  -room NAME          dry, studio, smallhall, hall (default), concert or church: the instruments\n"
    "                      play in it and hear it in their bores; stereo out\n"
    "\n"
    "Environment: PJ_NOCAL (skip calibration), PJ_NOCALCACHE (ignore the cache),\n"
    "PJ_TRACE (with -note: print model state per sample)\n"
    "\n"
    "Examples:\n"
    "  pajupilli -live -inst alto\n"
    "  pajupilli -note 69 -o a4.wav\n"
    "  pajupilli -inst piccolo -scale\n";

// Scattering: a silent flute driven by 1 Pa of room noise in one octave band;
// what it radiates (Pa at 1 m) per Pa of room pressure. A passive instrument
// at 1 m gives back far less than it gets.
int scatter() {
  auto flp = Voice::makeModel(*gInst);
  Tube& fl = *flp;
  const double fs = fl.fs();
  std::vector<float> tmp(int(fs / 5));
  fl.process(tmp.data(), int(tmp.size()));
  Rng rng(streamSeed(Stream::kMainDraw));
  std::normal_distribution<float> nd(0, 1);
  for (double fc = 125; fc < 0.4 * fs && fc <= 16000; fc *= 2) {
    const int n = int(fs);
    std::vector<float> pr(n), y(n);
    // Band: two one-pole sections each way (rough octave).
    double a = 0, b = 0, c = 0, d = 0;
    const double ah = 1 - std::exp(-2 * M_PI * fc * 1.41 / fs), al = 1 - std::exp(-2 * M_PI * fc / 1.41 / fs);
    double e2 = 0;
    for (int i = 0; i < n; ++i) {
      const double x = nd(rng);
      a += ah * (x - a); b += ah * (a - b);
      c += al * (b - c); d += al * (c - d);
      pr[i] = float(b - d);
      e2 += pr[i] * pr[i];
    }
    const float sc = float(1 / std::sqrt(e2 / n));
    for (float& v : pr) v *= sc;
    fl.setRoom(pr.data(), n);
    fl.process(y.data(), n);
    double s2 = 0;
    for (int i = n / 2; i < n; ++i) s2 += double(y[i]) * y[i];
    std::printf("%6.0f Hz: radiates %.4f Pa at 1 m per Pa\n", fc, std::sqrt(s2 / (n / 2)) / fl.outScale());
  }
  return 0;
}

// The room's impulse response at the microphones for a player on the far left
// and one in the middle (five seats, 1 m apart): direct vs room energy, and
// over time the left / right balance and correlation (a diffuse field: even
// and uncorrelated, wherever the player sits).
int roomImpulse(const RoomSpec& rs) {
  if (rs.volume <= 0) { std::printf("no room\n"); return 0; }
  const std::vector<double> x = {-2, -1, 0, 1, 2};
  for (int src : {0, 2}) {
    Room room(rs, x);
    const int B = Room::kBlock, N = kFs * 2 / B * B;
    std::vector<float> L(N), R(N), zero(B, 0.0f), in(B, 0.0f), at[5];
    float* atp[5];
    for (int i = 0; i < 5; ++i) { at[i].assign(B, 0.0f); atp[i] = at[i].data(); }
    const float lg[5] = {1, 1, 1, 1, 1};
    for (int b = 0; b < N / B; ++b) {
      in[0] = b == 0 ? 1.0f : 0.0f;
      const float* srcs[5];
      for (int i = 0; i < 5; ++i) srcs[i] = i == src ? in.data() : zero.data();
      room.process(srcs, B, atp, &L[b * B], &R[b * B], lg);
    }
    // The direct sound: the first 2 ms after it arrives.
    int first = 0;
    while (first < N && std::fabs(L[first]) + std::fabs(R[first]) < 1e-6f) ++first;
    double d = 0, r = 0;
    for (int i = 0; i < N; ++i) (i < first + kFs / 500 ? d : r) += double(L[i]) * L[i] + double(R[i]) * R[i];
    std::printf("player at %+.0f m: room / direct %+.1f dB\n", x[src], 10 * std::log10(r / d));
    std::printf("  side walls: %s\n", room.lateral(src).c_str());
    const double w[][2] = {{20, 50}, {50, 100}, {100, 300}, {300, 1000}};
    for (auto& t : w) {
      double el = 0, er = 0, lr = 0;
      for (int i = first + int(t[0] * kFs / 1000); i < std::min(N, first + int(t[1] * kFs / 1000)); ++i) {
        el += double(L[i]) * L[i]; er += double(R[i]) * R[i]; lr += double(L[i]) * R[i];
      }
      std::printf("  %4.0f-%4.0f ms: left/right %+.1f dB, correlation %+.2f\n", t[0], t[1],
                  10 * std::log10(el / er), lr / std::sqrt(el * er));
    }
  }
  return 0;
}

int run(int argc, char** argv) {
#if defined(__SSE__)
  // Flush denormals to zero: decaying states must not slow the real-time path
  // (fast-math links this in too, the portable build does not).
  _mm_setcsr(_mm_getcsr() | 0x8040);
#elif defined(__aarch64__)
  uint64_t fpcr;
  __asm__ volatile("mrs %0, fpcr" : "=r"(fpcr));
  fpcr |= 1ull << 24;
  __asm__ volatile("msr fpcr, %0" : : "r"(fpcr));
#endif
  int note = -1, imp = -1, slurFrom = -1, slurTo = -1, ramp = -1;
  bool bodyClick = false;
  bool scale = false, demo = false, live = false, cal = false, cfoot = false, polyDemo = false;
  LiveOptions lopt;
  bool kitOnKeys = false, padDrums = false;  // -inst drums; -pads drums
  std::string ensemble;  // instruments, comma-separated
  const RoomSpec* room = findRoom("hall");
  bool roomGiven = false;  // -room: otherwise the hall, an organ the church
  double secs = 1.0, dyn = 0.5;
  const char* out = nullptr;
  std::string playFile;  // -play: a MIDI file
  std::string tuneup;    // -tuneup: its words ("-": the usual)
  const char* tuneupPlan = nullptr;
  const char* dump = nullptr;  // window pressure, raw float32
  std::string seq;  // -seq: "on N V", "off N", "wait S", ...
  if (argc < 2) { std::fputs(kUsage, stderr); return 1; }
  for (int i = 1; i < argc; ++i) {
    const std::string a = argv[i];
    if (a == "-h" || a == "-help" || a == "--help") { std::fputs(kUsage, stdout); return 0; }
    bool missing = false;
    auto next = [&]() {
      if (i + 1 < argc) return argv[++i];
      std::fprintf(stderr, "%s: missing argument\n", a.c_str());
      missing = true;
      return (char*)"";
    };
    if (a == "-inst") {
      const char* nm = next();
      // (The drum kit is every percussion at once: its keys and pads are
      // General MIDI's drum keys; the keyboard's own instrument stays silent.)
      if (std::string(nm) == "drums") { kitOnKeys = padDrums = true; nm = "taiko"; }
      // (electric-piano-1:leslie: an electric piano's output, see keysout.h)
      std::string name = nm;
      if (const size_t colon = name.find(':'); colon != std::string::npos) {
        const std::string word = name.substr(colon + 1);
        name.resize(colon);
        const Instrument* in = findInstrument(name.c_str());
        if (!in || !setKeysOutput(*in, word)) {
          std::fprintf(stderr, "-inst: %s: %s\n", nm, keysOutputHelp());
          return 1;
        }
      }
      gInst = findInstrument(name.c_str());
      if (!gInst) { std::fprintf(stderr, "-inst: the instruments\n%s", instrumentList().c_str()); return 1; }
    }
    else if (a == "-cfoot") cfoot = true;
    else if (a == "-note") note = std::atoi(next());
    else if (a == "-scale") scale = true;
    else if (a == "-cal") cal = true;
    else if (a == "-imp") imp = std::atoi(next());
    else if (a == "-bodyclick") bodyClick = true;
    else if (a == "-slur") { slurFrom = std::atoi(next()); slurTo = std::atoi(next()); }
    else if (a == "-ramp") ramp = std::atoi(next());
    else if (a == "-secs") secs = std::atof(next());
    else if (a == "-dyn") dyn = std::atof(next());
    else if (a == "-demo") demo = true;
    else if (a == "-seq") seq = next();
    else if (a == "-live") live = true;
    else if (a == "-pads") {
      const std::string what = next();
      if (what == "drums") padDrums = true;
      else if (what != "breath") { std::fprintf(stderr, "-pads: drums or breath\n"); return 1; }
    }
    else if (a == "-selftest") { live = true; lopt.selfTest = true; }
    else if (a == "-dev") lopt.device = next();
    else if (a == "-midi") lopt.midiName = next();
    else if (a == "-period") lopt.period = std::atoi(next());
    else if (a == "-periods") lopt.periods = std::atoi(next());
    else if (a == "-transpose") lopt.transpose = std::atoi(next());
    else if (a == "-v") lopt.verbose = true;
    else if (a == "-poly") lopt.poly = std::max(1, std::min(16, std::atoi(next())));
    else if (a == "-singer-practice") return JazzSinger::practise("src/singer_data.h", 0);
    else if (a == "-bantu-ipa") return bantuIpaMain(argc - i - 1, argv + i + 1);  // (-bantu-ipa zu|xh|st|sw WORD...: the words' sounds, src/lyrics_bantu.h)
    else if (a == "-singer-dynamics") return JazzSinger::practiseDynamics("src/singerdyn_data.h");
    else if (a == "-singer-vowels") return JazzSinger::practiseVowels("src/singervowel_data.h");
    else if (a == "-singer-formants") return practiseFormants("src/singerformant_data.h");  // (the resonance aims: src/sing_formant.h)
    else if (a == "-singer-intonation") {  // (the voices named after it, to the next option)
      std::vector<std::string> voices;
      while (i + 1 < argc && argv[i + 1][0] != '-') voices.push_back(argv[++i]);
      return JazzSinger::practiseIntonation("src/singerintone_data.h", voices);
    }
    else if (a == "-singer-voices") { setenv("PJ_SINGER_PRACTICE_VOICES_MODE", "1", 1); return JazzSinger::practise("src/singer_data.h", 0); }  // (which folds suit each voice: src/jazzsinger.cc)  // (the lead singer practises: src/jazzsinger.h)
    else if (a == "-polydemo") polyDemo = true;
    else if (a == "-play") playFile = next();
    else if (a == "-director") {
      if (!setDirectorMode(next())) { std::fprintf(stderr, "-director: on, off or auto\n"); return 1; }
    }
    else if (a == "-maqam") {
      if (!setMaqam(next())) { std::fprintf(stderr, "-maqam: auto, off or a maqam (hijaz, hijazkar, nikriz, saba, bayati, rast, kurd, nahawand), its tonic after a colon if not the piece's (0 = C .. 11 = B)\n"); return 1; }
    }
    else if (a == "-rubato") setDirectorRubato(true);
    else if (a == "-style") {
      if (!setDirectorStyle(next())) { std::fprintf(stderr, "-style: baroque, french, classical, romantic or auto\n"); return 1; }
    }
    else if (a == "-only") setOnly(next());
    else if (a == "-onlyskip") setOnly(next(), true);
    else if (a == "-reinstrument") {
      if (!setReinstrument(next())) return 1;
    }
    else if (a == "-pianist") setPianist(true);
    else if (a == "-volume") setPlayVolume(std::atof(next()));
    else if (a == "-start_time") {  // (seconds, m:ss or h:mm:ss)
      const std::string w = next();
      double t = 0;
      size_t at = 0;
      bool ok = !w.empty();
      while (ok) {
        const size_t e = std::min(w.find(':', at), w.size());
        char* endp = nullptr;
        const std::string part = w.substr(at, e - at);
        const double v = std::strtod(part.c_str(), &endp);
        ok = !part.empty() && *endp == 0 && v >= 0;
        t = t * 60 + v;
        if (e >= w.size()) break;
        at = e + 1;
      }
      if (!ok) { std::fprintf(stderr, "-start_time: seconds or m:ss, e.g. 2:35\n"); return 1; }
      setPlayStart(t);
    }
    else if (a == "-organ") {
      const std::string w = next();
      if (w != "large" && w != "janakkala") { std::fprintf(stderr, "-organ: large or janakkala (the tuning is -tuning)\n"); return 1; }
      setOrganDisposition(w == "janakkala");
    }
    else if (a == "-hammer_pos") {
      const char* v = next();
      char* end = nullptr;
      const double x = std::strtod(v, &end);
      if (end == v || *end || !(x >= 0.03 && x <= 0.5)) {
        std::fprintf(stderr, "-hammer_pos: a share of the string's length, 0.03 to 0.5 (default 0.125)\n");
        return 1;
      }
      setPianoHammerPos(x);
    }
    else if (a == "-tuning") {
      // (NAME: the organ's, as before; or per instrument: "grand-piano;grand-piano-stretch,organ;tet12")
      const std::string spec = next();
      const char* const kOrganNames = "jyrki-spectral, jyrki-heuristic, tet12, meantone, kirnberger3, neidhardt or lehman";
      const char* const kPianoNames = "grand-piano-stretch, grand-piano-stretch-1123, stretch-variable, railsback-4-2, octaves-by-register, partials, tet12, meantone, kirnberger3, neidhardt or lehman";
      for (size_t at = 0; at <= spec.size();) {
        size_t end = spec.find(',', at);
        if (end == std::string::npos) end = spec.size();
        const std::string item = spec.substr(at, end - at);
        at = end + 1;
        const size_t cut = item.find_first_of(";:=");
        const std::string who = cut == std::string::npos ? "organ" : item.substr(0, cut);
        const std::string name = cut == std::string::npos ? item : item.substr(cut + 1);
        if (who == "organ") {
          OrganTemperament t;
          if (!organTuningByName(name, t)) { std::fprintf(stderr, "-tuning: the organ has %s\n", kOrganNames); return 1; }
          setOrganTemperament(t);
        } else if (who == "grand-piano") {
          if (!setPianoTuning(name)) { std::fprintf(stderr, "-tuning: the grand-piano has %s\n", kPianoNames); return 1; }
        } else {
          std::fprintf(stderr, "-tuning: %s has no tuning control yet (grand-piano and organ do)\n", who.c_str());
          return 1;
        }
      }
    }
    else if (a == "-ensemble") {
      ensemble = "bass,alto,flute,flute,piccolo";
      if (i + 1 < argc && argv[i + 1][0] != '-') ensemble = argv[++i];
    }
    else if (a == "-room") {
      room = findRoom(next());
      if (!room) { std::fprintf(stderr, "-room: dry, studio, smallhall, hall, concert or church\n"); return 1; }
      roomGiven = true;
    }
    else if (a == "-seat") {
      const std::string s = next();
      if (s != "conductor" && s != "stalls") { std::fprintf(stderr, "-seat: conductor or stalls\n"); return 1; }
      setenv("PJ_SEAT_POS", s.c_str(), 1);
    }
    else if (a == "-pitch") {
      const double p = std::atof(next());
      if (p < 380.0 || p > 480.0) { std::fprintf(stderr, "-pitch: A4 in Hz (380 .. 480, e.g. 415, 440, 443)\n"); return 1; }
      concertPitch() = p;
    }
    else if (a == "-fuzz") { const double fs = std::atof(next()); return fuzz(fs, unsigned(std::atoi(next()))); }
    else if (a == "-nantest") return nanTest();
    else if (a == "-leadpair") {  // two lead voices on A4, the second detuned: do they pull together?
      const double det = std::atof(next());
      const int others = std::atoi(next());  // more voices sounding (a chord's load), 0..6
      std::vector<std::unique_ptr<Voice>> vs;
      for (int k = 0; k < 2 + others; ++k) {
        vs.emplace_back(new Voice(*findInstrument("lead-saw")));
        vs.back()->seed(unsigned(k + 1));
      }
      vs[0]->player().noteOn(69, 90);
      vs[1]->player().setTuning(det);
      vs[1]->player().noteOn(69, 90);
      for (int k = 0; k < others; ++k) vs[2 + k]->player().noteOn(48 + 7 * k, 90);
      const int n = kFs * 3;
      std::vector<float> x0(n), x1(n), tmp(4);
      for (int j = 0; j < n; j += 4) {
        vs[0]->render(x0.data() + j, 4);
        vs[1]->render(x1.data() + j, 4);
        for (int k = 2; k < int(vs.size()); ++k) vs[k]->render(tmp.data(), 4);
      }
      const int a0 = kFs, len = 2 * kFs;
      const double f0 = estimatePitch(x0.data() + a0, len, kFs, 300, 600), f1 = estimatePitch(x1.data() + a0, len, kFs, 300, 600);
      std::printf("detune %+.2f c, %d more voices: voice 1 %.4f Hz, voice 2 %.4f Hz, apart %+.3f c\n", det, others, f0, f1,
                  1200 * std::log2(f1 / f0));
      return 0;
    }
    else if (a == "-leadcore") {  // the lead's core before its autotune, against tools/circuit.py saw
      Voice v(*findInstrument("lead-saw"));
      Lead& l = static_cast<Lead&>(v.model());
      for (int o = -3; o <= 3; ++o) {
        const double f = l.measure(69 + 12 * o), t = 440 * std::exp2(o);
        std::printf("%+d oct  %8.2f Hz  %+7.1f c  (autotune trim %+.1f c)\n", o, f, 1200 * std::log2(f / t),
                    l.trim(69 + 12 * o));
      }
      return 0;
    }
    else if (a == "-scatter") return scatter();
    else if (a == "-brassvoice") return brassVoiceDemo(next());  // (the brass section's voicer alone: src/brasssect.h)
    else if (a == "-roomimp") {
      const RoomSpec* rs = findRoom(next());
      if (!rs) { std::fprintf(stderr, "-roomimp: dry, studio, smallhall, hall, concert or church\n"); return 1; }
      return roomImpulse(*rs);
    }
    else if (a == "-tuneup") {  // (its words may be left out: src/tuneup.h)
      tuneup = i + 1 < argc && argv[i + 1][0] != '-' ? argv[++i] : "-";
    }
    else if (a == "-tuneup_plan") tuneupPlan = next();
    else if (a == "-piano_close") setenv("PJ_PIANO_CLOSE_DB", next(), 1);
    else if (a == "-piano_mics") {
      const std::string m = next();
      if (m != "array" && m != "pair") { std::fprintf(stderr, "-piano_mics: array or pair\n"); return 1; }
      setenv("PJ_PIANO_ARRAY", m == "array" ? "1" : "0", 1);
    }
    else if (a == "-o") out = next();
    else if (a == "-dump") dump = next();
    else {
      std::fprintf(stderr, "unknown option %s (try -h)\n", a.c_str());
      return 1;
    }
    if (missing) return 1;
  }
  if (!tuneup.empty() || tuneupPlan) return tuneupMain(tuneup.empty() ? "-" : tuneup, out, tuneupPlan);
  if (!playFile.empty()) {
    if (lopt.transpose != LiveOptions::kAutoTranspose) setPlayTranspose(lopt.transpose);
    return playMidiFile(playFile, out, room, lopt.device, lopt.verbose, roomGiven);
  }
  if (!roomGiven && std::strcmp(gInst->family, "organ") == 0) room = findRoom("church");  // an organ plays in a church
  if (!roomGiven && std::strcmp(gInst->family, "choir") == 0) room = findRoom("church");  // a choir sings in a church (src/choir.h)
  if (cfoot && gInst == findInstrument("flute")) gInst = findInstrument("flute-c");
  const int lo = gInst->lo + gInst->transpose, hi = gInst->hi + gInst->transpose;
  gRoom = room;
  if (sectionInst(*gInst) && (cal || imp >= 0 || slurFrom >= 0 || ramp >= 0 || demo || live || polyDemo)) {
    std::fprintf(stderr, "the %s is a section of players: -note, -scale, -seq or -play (not -cal, -imp, -slur, -ramp, -demo, -live, -polydemo)\n",
                 gInst->name);
    return 1;
  }
  if (cal) { calibrate(*gInst, 440, stdout); return 0; }
  auto inRange = [&](int m, const char* what) {
    if (noteInfo(*gInst, m)) return true;
    // (an electric bass tuned down by PJ_EBASS_TUNING: drop D's D1, the five-string's B0; src/basstune.h)
    if ((electricBassInstrument(*gInst) || fretlessBassInstrument(*gInst)) && m >= startBassTuning().open[0] && m < lo) return true;
    std::fprintf(stderr, "%s: the %s plays MIDI %d..%d\n", what, gInst->name, lo, hi);
    return false;
  };
  if (bodyClick) return bodyClickTest(out, secs);
  if (imp >= 0) {
    if (!inRange(imp, "-imp")) return 1;
    impulse(imp);
    return 0;
  }
  if (note >= 0 && !inRange(note, "-note")) return 1;
  if (slurFrom >= 0 && (!inRange(slurFrom, "-slur") || !inRange(slurTo, "-slur"))) return 1;
  if (ramp >= 0 && !inRange(ramp, "-ramp")) return 1;
  if (!knob("PJ_NOCAL", 0) && !sectionInst(*gInst)) {  // (a section calibrates its players: src/stringsect.cc)
    // One note: learn only that one (fast); otherwise the whole range.
    if (note >= 0 && !scale && !demo && !live) gCal = calibrate(*gInst, 440, nullptr, note, note);
    else if (ramp >= 0) gCal = calibrate(*gInst, 440, nullptr, ramp, ramp);
    else {
      // (Cached per build; a first start after a build learns every note:
      // seconds for a flute, ~20 s for the horn. Keys are silent until then.)
      if (live) std::fprintf(stderr, "calibrating the %s (the first start after a build takes a while)...\n", gInst->name);
      gCal = calibrate(*gInst, 440, nullptr);
    }
  }
  // Who plays: one instrument (-poly N of it) or an ensemble, each calibrated.
  std::vector<const Instrument*> members;
  std::vector<std::unique_ptr<Calibration>> cals;
  std::vector<Ensemble::Member> roster;
  if (!ensemble.empty()) {
    for (size_t b = 0; b <= ensemble.size();) {
      size_t e = ensemble.find(',', b);
      if (e == std::string::npos) e = ensemble.size();
      const std::string nm = ensemble.substr(b, e - b);
      const Instrument* in = findInstrument(nm);
      if (!in) { std::fprintf(stderr, "-ensemble: unknown instrument '%s'\n", nm.c_str()); return 1; }
      members.push_back(in);
      b = e + 1;
    }
    for (const Instrument* in : members) {
      const Calibration* c = nullptr;
      for (size_t j = 0; j < roster.size(); ++j)
        if (members[j] == in) c = roster[j].cal;
      if (!c) {
        cals.emplace_back(new Calibration(knob("PJ_NOCAL", 0) ? Calibration() : calibrate(*in, 440, nullptr)));
        c = cals.back().get();
      }
      roster.push_back({in, c});
    }
  }
  // The flute's pool (live, -polydemo) is a flute choir: an alto and a bass
  // flute (two of each from 8 players) join the flutes and take the notes
  // below the flute's range; the flutes lead where several fit. (-poly 1..3:
  // flutes only; -ensemble flute,flute,...: any other mix.)
  if (roster.empty() && gInst == findInstrument("flute") && (live || polyDemo) && lopt.poly >= 4 &&
      !std::getenv("PJ_FLUTESONLY")) {
    const int low = lopt.poly >= 8 ? 2 : 1;
    const Instrument *bass = findInstrument("bass"), *alto = findInstrument("alto");
    for (const Instrument* in : {bass, alto}) {
      cals.emplace_back(new Calibration(knob("PJ_NOCAL", 0) ? Calibration() : calibrate(*in, 440, nullptr)));
      for (int k = 0; k < low; ++k) roster.push_back({in, cals.back().get()});
    }
    for (int k = 0; k < lopt.poly - 2 * low; ++k) roster.push_back({gInst, &gCal});
  }
  auto makeEnsemble = [&](int poly) {
    return roster.empty() ? std::unique_ptr<Ensemble>(new Ensemble(*gInst, gCal, poly, lopt.verbose || polyDemo, room))
                          : std::unique_ptr<Ensemble>(new Ensemble(roster, lopt.verbose || polyDemo, room));
  };
  if (live) {
    auto ens = makeEnsemble(kitOnKeys ? 1 : lopt.poly);
    std::unique_ptr<DrumKit> kit;
    if (padDrums) {
      std::fprintf(stderr, "calibrating the drum kit...\n");
      Kit lk;
      int lp;
      liveKit(&lk, &lp);
      kit.reset(new DrumKit(room, lopt.verbose, 4, lk, lp));
      lopt.kit = kit.get();
      lopt.kitOnKeys = kitOnKeys;
    }
    return runLive(roster.empty() ? *gInst : concertFlute(), lopt, *ens);
  }
  if (polyDemo) {
    // One line, then a held note under a melody, then chords, then a rolled
    // chord: the pool should use 1, 2, 3, then 4 flutes (it prints "playing: 2 x flute" ...).
    auto ensp = makeEnsemble(std::max(2, lopt.poly));
    Ensemble& ens = *ensp;
    std::fprintf(stderr, "ensemble: %s\n", ens.describe().c_str());
    std::vector<float> all;
    auto play = [&](double s) {  // in 64-frame periods, as live
      std::vector<float> l(64), r(64);
      for (int k = 0; k < int(s * kFs) / 64; ++k) {
        ens.render(l.data(), r.data(), 64);
        for (int j = 0; j < 64; ++j) { all.push_back(l[j]); all.push_back(r[j]); }
      }
    };
    const int t = roster.empty() ? gInst->transpose : 0;
    auto say = [&](const char* what) { std::fprintf(stderr, "%5.2f s  %s\n", all.size() / 2.0 / kFs, what); };
    say("a slurred line");
    const int line[] = {72, 74, 76, 77, 79, 77, 76, 74, 72};
    for (int i = 0; i < 9; ++i) { ens.noteOn(line[i] + t, 80); play(0.02); if (i) ens.noteOff(line[i - 1] + t); play(0.23); }
    ens.noteOff(72 + t); play(0.4);
    say("a held C4 under a slurred melody");
    ens.noteOn(60 + t, 70);
    play(0.3);
    const int mel[] = {76, 77, 79, 81, 79, 77, 76};
    for (int i = 0; i < 7; ++i) { ens.noteOn(mel[i] + t, 80); play(0.02); if (i) ens.noteOff(mel[i - 1] + t); play(0.28); }
    ens.noteOff(76 + t); ens.noteOff(60 + t); play(0.5);
    say("chords");
    const int chords[][3] = {{60, 64, 67}, {62, 65, 69}, {64, 67, 72}, {60, 65, 69}, {60, 64, 67}};
    for (auto& c : chords) {
      for (int k = 0; k < 3; ++k) { ens.noteOn(c[k] + t, 75); play(0.01); }
      play(0.6);
      for (int k = 0; k < 3; ++k) ens.noteOff(c[k] + t);
      play(0.1);
    }
    say("a rolled chord: four keys 60 ms apart, held");
    const int roll[] = {60, 64, 67, 72};
    for (int k = 0; k < 4; ++k) { ens.noteOn(roll[k] + t, 75); play(0.06); }
    play(0.8);
    for (int k = 0; k < 4; ++k) ens.noteOff(roll[k] + t);
    play(1.0);
    if (!roster.empty()) {
      say("a chorale, five voices");
      const int ch[][5] = {{48, 55, 64, 72, 79}, {53, 57, 65, 72, 81}, {55, 59, 67, 74, 83},
                           {48, 55, 64, 72, 84}};
      for (auto& c : ch) {
        for (int k : {2, 4, 0, 3, 1}) { ens.noteOn(c[k], 72); play(0.006); }
        play(1.2);
        for (int k = 0; k < 5; ++k) ens.noteOff(c[k]);
        play(0.08);
      }
      say("two low notes together: only the bass reaches E3");
      ens.noteOn(48, 72); play(0.006); ens.noteOn(52, 72);
      play(0.8);
      ens.noteOff(52); ens.noteOff(48);
      play(2.5);  // the room rings on
    }
    say("end");
    std::fprintf(stderr, "state resets: %d\n", ens.resets());
    if (out && !writeWav(out, all, kFs, 2)) { std::fprintf(stderr, "cannot write %s\n", out); return 1; }
    return 0;
  }
  if (ramp >= 0) return rampTest(ramp, secs > 1 ? secs : 4);
  std::vector<float> slurOut;
  if (slurFrom >= 0) {
    slurTest(slurFrom, slurTo, dyn, secs, out ? &slurOut : nullptr);
    if (out && !writeWav(out, slurOut, kFs)) { std::fprintf(stderr, "cannot write %s\n", out); return 1; }
    return 0;
  }
  if (std::getenv("PJ_TRACE") && note >= 0 && gInst->kind == Kind::kFlute) {  // at the model's own rate
    Flute fl(*gInst);
    Player pl(fl);
    pl.noteOn(note, 90);
    for (int i = 0; i < int(secs * fl.fs()); ++i) {
      float y;
      pl.render(&y, 1);
      std::printf("%d %g %g %g %g %g %g\n", i, y, fl.windowFlow(), fl.jetSplit(),
                  fl.windowPressure(), fl.mouthPressure(), fl.jetVelocity());
    }
    return 0;
  }
  std::vector<float> all;
  if (note >= 0 && dump && gInst->kind == Kind::kFlute) {  // at the model's own rate
    Flute fl(*gInst);
    Player pl(fl);
    pl.setDynamics(dyn);
    pl.noteOn(note, 90);
    std::vector<float> pw(int(secs * fl.fs()));
    for (float& v : pw) { float y; pl.render(&y, 1); v = float(fl.windowPressure()); }
    FILE* f = std::fopen(dump, "wb");
    if (!f) { std::fprintf(stderr, "cannot write %s\n", dump); return 1; }
    std::fwrite(pw.data(), 4, pw.size(), f);
    std::fclose(f);
    return 0;
  }
  if (note >= 0) {
    const Result r = playNote(note, secs, dyn, &all);
    std::printf("%s target %.1f Hz: played %.1f Hz (%+.0f cents) clarity %.2f rms %.4f; "
                "pitch wobble %.1f cents, level wobble %.0f %%\n",
                noteName(note), noteFrequency(note), r.f, r.f > 0 ? cents(r.f, noteFrequency(note)) : 0.0,
                r.clarity, r.rms, r.pitchSd, 100 * r.levelWobble);
  }
  if (scale) {
    for (int m = lo; m <= hi; ++m) {
      const Result r = playNote(m, secs, dyn, &all);
      std::printf("%-4s %7.1f %7.1f %+6.0f  clarity %.2f rms %.4f\n", noteName(m),
                  noteFrequency(m), r.f, cents(r.f, noteFrequency(m)), r.clarity, r.rms);
    }
  }
  if (demo) {
    // A scale up and down (slurred), then a tongued phrase with vibrato.
    Voice v(*gInst);
    Performer& pl = v.player();
    pl.setCalibration(gCal);
    pl.setDynamics(dyn);
    auto play = [&](double s) { std::vector<float> x(int(s * kFs)); v.render(x.data(), int(x.size())); all.insert(all.end(), x.begin(), x.end()); };
    // In the instrument's own octave (the piccolo from D: it has no low C).
    // In the instrument's own octave (the piccolo from D: it has no low C);
    // other instruments: from the lowest C (or D) of their range, up to their top.
    int t = gInst->transpose, s0 = gInst->lo > 60 ? 62 : 60;
    if (gInst->design) {
      const int c = (gInst->lo + 11) / 12 * 12;  // the lowest C in the written range
      t += c - 60;
      s0 = 60;
    }
    const int top = gInst->hi + gInst->transpose;
    std::vector<int> up;
    for (int m : {s0, 62, 64, 65, 67, 69, 71, 72, 74, 76, 77, 79, 81, 83, 84})
      if (m + t <= top) up.push_back(m + t);
    int prev = -1;
    for (int m : up) { pl.noteOn(m, 70); if (prev >= 0) pl.noteOff(prev); prev = m; play(0.22); }
    for (int i = int(up.size()) - 2; i >= 0; --i) { pl.noteOn(up[i], 70); pl.noteOff(prev); prev = up[i]; play(0.22); }
    pl.noteOff(prev); play(0.5);
    pl.setVibrato(0.08);
    int tune[][2] = {{72, 4}, {76, 2}, {79, 2}, {84, 6}, {83, 2}, {81, 2}, {79, 2}, {77, 4}, {76, 4}, {74, 2}, {72, 6}};
    if (84 + t > top) t -= 12;  // the phrase an octave lower if the top is out of reach
    for (auto& n : tune) { pl.noteOn(n[0] + t, 90); play(n[1] * 0.16); pl.noteOff(n[0] + t); play(0.03); }
    play(0.8);
  }
  if (!seq.empty() && sectionInst(*gInst)) {
    // A section: its keys, the pedal and time (each player articulates its own: not printed).
    Ensemble ens(*gInst, gCal, 1, false, room);
    ens.setVelocityGain(true);  // (each seat's key levels, as -play has them)
    for (char& c : seq) if (c == ',' || c == ';') c = ' ';
    std::istringstream is(seq);
    std::string w;
    double t = 0;
    auto play = [&](double s) { renderSection(ens, int(s * kFs), &all); t += s; };
    while (is >> w) {
      if (w == "on") {
        int m = 0, vel = 0;
        is >> m >> vel;
        if (!inRange(m, "-seq")) return 1;
        ens.noteOn(m, vel);
        std::printf("%6.3f s  on  %-4s v%d\n", t, noteName(m), vel);
      } else if (w == "off") {
        int m = 0;
        is >> m;
        ens.noteOff(m);
        std::printf("%6.3f s  off %s\n", t, noteName(m));
      } else if (w == "wait") {
        double s = 0;
        is >> s;
        play(s);
      } else if (w == "pedal") {
        int x = 0;
        is >> x;
        ens.sustainPedal(x);
      } else if (w == "pizz") {  // (the pizzicato switch, 0 or 1: -play's and -live's CC 80, a bowed section's keys plucked)
        double x = 0;
        is >> x;
        ens.all(&Performer::setPizzicato, x);
      } else {
        std::fprintf(stderr, "-seq: the %s takes on N V, off N, wait S, pedal CC, pizz X (not %s)\n", gInst->name, w.c_str());
        return 1;
      }
    }
    play(0.6);
    seq.clear();
  }
  if (!seq.empty()) {
    // A sequence of key events: how the player articulates each note.
    Voice v(*gInst);
    Performer& pl = v.player();
    // (PJ_SEQ_SEED: the voice seeded as an ensemble's slot of that number is, for seed sweeps)
    if (const char* sd = std::getenv("PJ_SEQ_SEED")) v.seed(unsigned(std::atoi(sd)));
    pl.setCalibration(gCal);
    pl.setDynamics(dyn);
    for (char& c : seq) if (c == ',' || c == ';') c = ' ';
    std::istringstream is(seq);
    std::string w;
    double t = 0;
    // (a circuit or a tonewheel organ silent until the first key, as a part in -play: src/ensemble.h keyed_)
    bool keyed = !silentBeforeKey(*gInst) || knob("PJ_SYNTH_PREKEY", 0) > 0;
    auto play = [&](double s) {
      std::vector<float> x(int(s * kFs));
      v.render(x.data(), int(x.size()));
      if (!keyed) std::fill(x.begin(), x.end(), 0.0f);
      all.insert(all.end(), x.begin(), x.end());
      t += s;
    };
    while (is >> w) {
      if (w == "on") {
        int m = 0, vel = 0;
        is >> m >> vel;
        // (Below the melody's range an instrument may have drones: those keys are its too.)
        const bool drone = gInst->droneLo >= 0 && m >= gInst->droneLo + gInst->transpose && m < lo;
        if (!drone && !inRange(m, "-seq")) return 1;
        pl.noteOn(m, vel);
        keyed = true;
        std::printf("%6.3f s  on  %-4s v%-3d %s\n", t, noteName(m), vel, pl.articulation());
      } else if (w == "off") {
        int m = 0;
        is >> m;
        pl.noteOff(m);
        std::printf("%6.3f s  off %s\n", t, noteName(m));
      } else if (w == "wait") {
        double s = 0;
        is >> s;
        play(s);
      } else if (w == "knob") {  // (an instrument's own knob, as -live's K1..K8: knob K X, X 0..1)
        int k = 0;
        double x = 0;
        is >> k >> x;
        if (!pl.setKnob(k - 1, x)) std::fprintf(stderr, "-seq: K%d is not this instrument's own\n", k);
      } else if (w == "pedal") {  // (the sustain pedal, 0..127, as -play's CC 64)
        int x = 0;
        is >> x;
        pl.sustainPedal(x);
      } else if (w == "pizz") {  // (the pizzicato switch, 0 or 1: -play's and -live's CC 80 on a bowed string, its keys plucked)
        double x = 0;
        is >> x;
        pl.setPizzicato(x);
      } else if (w == "foot") {  // (the foot controller, 0..127, as -play's CC 4 on the drums: the hi-hat's pedal, 127 down)
        int x = 0;
        is >> x;
        pl.footController(std::clamp(x, 0, 127) / 127.0);
      } else if (w == "wheel") {  // (the flutter, 0..1: -play's CC 1 on the harmonica, the timpani, the electric pianos, the
                                  // fretless, the vibraphone and the tonewheel's rotary; the others' CC 1 is modwheel's)
        double x = 0;
        is >> x;
        pl.setFlutter(x);
      } else if (w == "breath") {  // (added to the dynamics, -1..1: as a volume line moves a wind's breath, or CC 2)
        double x = 0;
        is >> x;
        pl.setBreath(x);
      } else if (w == "modwheel") {  // (the mod wheel as the vibrato, 0..1: -play's CC 1 on the rest, General MIDI's)
        double x = 0;
        is >> x;
        pl.setModWheel(x);
      } else if (w == "expr") {  // (the expression, 0..1, as -play's CC 11: 0.5 as written)
        double x = 0;
        is >> x;
        pl.setBreath(x - 0.5);
      } else if (w == "syl") {  // (the syllable the player says: da, ta, te, ti, to, du; -: its own)
        std::string x;
        is >> x;
        if (!pl.setSyllable(x.c_str())) std::fprintf(stderr, "-seq: syl takes d or t and u, o, a, e or i (not %s)\n", x.c_str());
      } else if (w == "tune") {  // (the tuning by ear asked of the player, cents from equal temperament: Performer::setTuning)
        double x = 0;
        is >> x;
        pl.setTuning(x);
      } else if (w == "bend") {  // (the pitch bend, -1..1, as -play's)
        double x = 0;
        is >> x;
        pl.setLipRoll(x);
      } else {
        std::fprintf(stderr, "-seq: on N V, off N, wait S, pedal CC, pizz X, foot CC, knob K X, wheel X (flutter), modwheel X (vibrato), breath X, expr X, bend X, syl XY, tune C (not %s)\n", w.c_str());
        return 1;
      }
    }
    play(0.6);
  }
  if (out && !all.empty() && !writeWav(out, all, kFs, sectionInst(*gInst) ? 2 : 1)) {
    std::fprintf(stderr, "cannot write %s\n", out);
    return 1;
  }
  return 0;
}

namespace {

// The logo for -out_mp4: beside the program, else in the current folder. Empty: neither.
std::string findLogo() {
  char self[PATH_MAX];
  const ssize_t n = readlink("/proc/self/exe", self, sizeof self - 1);
  if (n > 0) {
    std::string path(self, n);
    path.resize(path.rfind('/') + 1);
    path += "pajupilli.png";
    if (access(path.c_str(), R_OK) == 0) return path;
  }
  return access("pajupilli.png", R_OK) == 0 ? "pajupilli.png" : "";
}

// The words for -out_mp4, karaoke style (the owner, 2026-12-08: "make the mp4 output to include the actual
// [words] being sang as a karaoke style thing with some animation"): the lead singer's syllables as they were
// sung (src/jazzsinger.h: karaokeSyllables; of several singers the one with the most syllables), written as ASS
// subtitles which ffmpeg burns into the picture. A line a phrase (a breath to a breath). The line comes up
// white when the one before is done (3 s before its first syllable at most), each syllable fills with gold from
// left to right through its own sung time; the line to come waits under it,
// smaller and grey. Returns the file written, empty: no words were sung (or PJ_KARAOKE=0).
std::string writeKaraoke(const std::string& wav, int* wordsTop) {
  *wordsTop = 1080;
  if (const char* e = std::getenv("PJ_KARAOKE"))
    if (!std::strcmp(e, "0")) return "";
  // The singers with words, from the highest (by their notes' middle); a lead's harmony singers sing its syllables
  // and are not shown. A choir (the owner, 2026-12-08: "Karaoke-style visualizations for SATB music (even with
  // further SATB divisi)"): where the voices sing the same words together they share a row; a voice with other
  // words, or the same at another time, has its own row under it, each row filling by its own singer's time. The
  // rows are named when there is more than one: S A T B, numbered in a divisi (S1 S2), by the voices' kind.
  struct Singer { std::vector<KaraokeSyl> syl; double mean = 0; bool woman = false; std::string label; };
  std::vector<Singer> singers;
  {
    const std::vector<KaraokeSyl> all = karaokeSyllables();
    for (size_t a = 0; a < all.size();) {
      size_t b = a;
      while (b < all.size() && all[b].singer == all[a].singer) ++b;
      if (all[a].singer < 128) {
        Singer g;
        g.syl.assign(all.begin() + long(a), all.begin() + long(b));
        for (const KaraokeSyl& k : g.syl) g.mean += k.key;
        g.mean /= double(g.syl.size());
        const std::string& v = g.syl[0].voice;
        g.woman = v == "soprano" || v == "coloratura" || v == "mezzo" || v == "contralto";
        singers.push_back(std::move(g));
      }
      a = b;
    }
  }
  if (singers.empty()) return "";
  std::stable_sort(singers.begin(), singers.end(), [](const Singer& a, const Singer& b) { return a.woman != b.woman ? a.woman : a.mean > b.mean; });
  {
    size_t women = 0;
    for (const Singer& g : singers) women += g.woman;
    const size_t men = singers.size() - women;
    auto name = [](size_t k, size_t n, const char* hi, const char* lo) {  // (the k-th of n, from the top: the upper half the higher voice)
      if (n == 1) return std::string(hi);
      const size_t upper = (n + 1) / 2, lower = n - upper;
      const bool up = k < upper;
      const size_t in = up ? upper : lower, at = up ? k : k - upper;
      return std::string(up ? hi : lo) + (in > 1 ? std::to_string(at + 1) : std::string());
    };
    for (size_t k = 0; k < singers.size(); ++k)
      singers[k].label = k < women ? name(k, women, "S", "A") : name(k - women, men, "T", "B");
    // (one woman or one man alone by the voice: a mezzo or a contralto an A, a baritone or a bass a B)
    if (women == 1 && singers[0].syl[0].voice == "contralto") singers[0].label = "A";
    if (men == 1 && (singers[women].syl[0].voice == "baritone" || singers[women].syl[0].voice == "bass" || singers[women].syl[0].voice == "profondo")) singers[women].label = "B";
  }
  auto clean = [](const std::string& t) {  // (the score's joining marks off; ASS's own signs out of the way)
    std::string out;
    for (char c : t)
      if (c != '{' && c != '}' && c != '\\' && c != '_' && c != '\n' && c != '\r') out += c;
    while (!out.empty() && (out.back() == '-' || out.back() == ' ')) out.pop_back();
    while (!out.empty() && (out.front() == '-' || out.front() == ' ')) out.erase(out.begin());
    return out;
  };
  // A singer's lines: a new one only where it begins a phrase, after a breath: a line is a phrase. One too long for
  // a row is wrapped into two by the renderer, still one line: the owner, 2026-12-08, "broken rows don't suggest a
  // broken phrase".
  struct Span { size_t a, b; double start, end; };
  auto linesOf = [](const std::vector<KaraokeSyl>& syl) {
    std::vector<Span> lines;
    for (size_t i = 0; i < syl.size(); ++i) {
      if (lines.empty() || (syl[i].phrase && syl[i].word)) lines.push_back({i, i, syl[i].at, 0});
      lines.back().b = i + 1;
      lines.back().end = std::max(lines.back().end, syl[i].at + syl[i].len);
    }
    return lines;
  };
  // The windows: the highest singer's lines; then, for what the others sing outside them, the next singer's lines
  // there, and so on. In a window each singer's syllables are those begun in it.
  struct Row { std::vector<size_t> who; std::vector<KaraokeSyl> syl; bool goesOn = false; };
  struct Window { double start, end; std::vector<Row> rows; };
  std::vector<Window> windows;
  {
    std::vector<std::vector<char>> taken(singers.size());
    for (size_t g = 0; g < singers.size(); ++g) taken[g].assign(singers[g].syl.size(), 0);
    for (size_t lead = 0; lead < singers.size(); ++lead) {
      std::vector<KaraokeSyl> left;
      for (size_t i = 0; i < singers[lead].syl.size(); ++i)
        if (!taken[lead][i]) left.push_back(singers[lead].syl[i]);
      if (left.empty()) continue;
      if (lead > 0) left[0].phrase = left[0].word = true;
      for (size_t i = 1; lead > 0 && i < left.size(); ++i)  // (a stretch cut off by a window is a line of its own)
        if (left[i].at - (left[i - 1].at + left[i - 1].len) > 2.5) left[i].phrase = left[i].word = true;
      for (const Span& l : linesOf(left)) {
        Window w;
        w.start = l.start, w.end = l.end;
        const double from = l.start - 0.3, to = l.end - 0.05;
        for (size_t g = lead; g < singers.size(); ++g) {
          Row r;
          r.who.push_back(g);
          const std::vector<KaraokeSyl>& gs = singers[g].syl;
          size_t i0 = gs.size(), i1 = 0;
          for (size_t i = 0; i < gs.size(); ++i) {
            if (taken[g][i] || gs[i].at < from || gs[i].at >= to) continue;
            i0 = std::min(i0, i), i1 = std::max(i1, i);
          }
          if (i0 == gs.size()) continue;
          // (a word is not cut between two lines: one begun up to 8 s before the window by a voice that enters
          // ahead of the highest, "Ple-" under the sopranos' "Pleni", is this row's, and so is its end up to 4 s
          // after it)
          while (i0 > 0 && !gs[i0].word && !taken[g][i0 - 1] && gs[i0 - 1].at > from - 8) --i0;
          while (i1 + 1 < gs.size() && !gs[i1 + 1].word && !taken[g][i1 + 1] && gs[i1 + 1].at < to + 4) ++i1;
          size_t lastI = i1;
          for (size_t i = i0; i <= i1; ++i) {
            if (taken[g][i]) continue;
            taken[g][i] = 1;
            r.syl.push_back(gs[i]);
            w.start = std::min(w.start, gs[i].at);
            w.end = std::max(w.end, gs[i].at + gs[i].len);
          }
          r.goesOn = lastI + 1 < gs.size() && !gs[lastI + 1].word;
          // (with a row above that sings the same words at the same times: one row)
          bool joined = false;
          for (Row& above : w.rows) {
            bool same = above.syl.size() == r.syl.size();
            for (size_t i = 0; same && i < r.syl.size(); ++i)
              same = clean(above.syl[i].text) == clean(r.syl[i].text) && std::fabs(above.syl[i].at - r.syl[i].at) < 0.3;
            if (same) { above.who.push_back(g); joined = true; break; }
          }
          if (!joined) w.rows.push_back(std::move(r));
        }
        // (a row whose every syllable another row sings at the same time, a divisi's second line that sings a part
        // of what its section sings: with that row)
        for (size_t a = 0; a < w.rows.size();) {
          bool folded = false;
          for (size_t b = 0; b < w.rows.size() && !folded; ++b) {
            if (b == a || w.rows[b].syl.size() < w.rows[a].syl.size()) continue;
            bool all = true;
            for (const KaraokeSyl& k : w.rows[a].syl) {
              bool found = false;
              for (const KaraokeSyl& o : w.rows[b].syl) found = found || (clean(o.text) == clean(k.text) && std::fabs(o.at - k.at) < 0.3);
              all = all && found;
            }
            if (!all) continue;
            w.rows[b].who.insert(w.rows[b].who.end(), w.rows[a].who.begin(), w.rows[a].who.end());
            std::sort(w.rows[b].who.begin(), w.rows[b].who.end());
            folded = true;
          }
          if (folded) w.rows.erase(w.rows.begin() + long(a));
          else ++a;
        }
        if (!w.rows.empty()) windows.push_back(std::move(w));
      }
    }
    std::stable_sort(windows.begin(), windows.end(), [](const Window& a, const Window& b) { return a.start < b.start; });
  }
  if (windows.empty()) return "";
  const std::string path = wav.substr(0, wav.rfind('.')) + ".ass";
  std::FILE* f = std::fopen(path.c_str(), "w");
  if (!f) return "";
  std::fprintf(f, "[Script Info]\nScriptType: v4.00+\nPlayResX: 1080\nPlayResY: 1080\nWrapStyle: 0\nScaledBorderAndShadow: yes\n\n"
                  "[V4+ Styles]\nFormat: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, "
                  "BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding\n"
                  // (sung: gold; to come: white; a dark outline and a soft shadow against the picture)
                  "Style: Sung,DejaVu Sans,49,&H0030C8FF,&H00FFFFFF,&H00101010,&H80000000,1,0,0,0,100,100,0,0,1,3,1.5,8,30,30,0,1\n"
                  "Style: Next,DejaVu Sans,34,&H50D0D0D0,&H50D0D0D0,&H60101010,&H80000000,0,0,0,0,100,100,0,0,1,2.5,1,8,30,30,0,1\n\n"
                  "[Events]\nFormat: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text\n");
  auto stamp = [](double t) {
    t = std::max(0.0, t);
    const long cs = std::lround(t * 100);
    char b[32];
    std::snprintf(b, sizeof b, "%ld:%02ld:%02ld.%02ld", cs / 360000, cs / 6000 % 60, cs / 100 % 60, cs % 100);
    return std::string(b);
  };
  auto plain = [&](const Row& r) {
    std::string t;
    for (size_t i = 0; i < r.syl.size(); ++i) {
      if (i > 0 && r.syl[i].word) t += " ";
      t += clean(r.syl[i].text);
    }
    if (r.goesOn) t += "-";
    return t;
  };
  std::vector<double> shown(windows.size());  // (when each window's rows come up)
  for (size_t k = 0; k < windows.size(); ++k) {
    shown[k] = std::max(0.0, windows[k].start - 3);
    if (k > 0) shown[k] = std::min(std::max(shown[k], windows[k - 1].end + 0.3), windows[k].start - 0.05);
    shown[k] = std::max(0.0, shown[k]);
  }
  size_t count = 0, most = 1;
  // (windows on the screen at one time, voices entering one after another: the later one's rows under the earlier's)
  std::vector<double> offAt(windows.size());
  std::vector<size_t> base(windows.size(), 0), deep(windows.size(), 0);
  for (size_t k = 0; k < windows.size(); ++k) {
    offAt[k] = k + 1 < windows.size() ? std::min(windows[k].end + 0.6, std::max(shown[k + 1], windows[k].end)) : windows[k].end + 1.0;
    for (bool moved = true; moved;) {  // (the highest free place for its rows)
      moved = false;
      for (size_t j = 0; j < k; ++j)
        if (offAt[j] > shown[k] + 0.01 && base[k] < base[j] + windows[j].rows.size() && base[j] < base[k] + windows[k].rows.size()) base[k] = base[j] + windows[j].rows.size(), moved = true;
    }
    deep[k] = base[k] + windows[k].rows.size();
    for (size_t j = 0; j < k; ++j)
      if (offAt[j] > shown[k] + 0.01) deep[j] = std::max(deep[j], deep[k]), deep[k] = std::max(deep[k], deep[j]);
  }
  std::string letters;  // (the sections there are: S A T B)
  for (const Singer& g : singers)
    if (letters.find(g.label[0]) == std::string::npos) letters += g.label[0];
  for (size_t k = 0; k < windows.size(); ++k) {
    const Window& w = windows[k];
    const double off = offAt[k];
    const size_t rows = w.rows.size(), depth = deep[k];
    most = std::max(most, depth);
    // (one row: as a song's; more: smaller, from a little higher, a row's height apart)
    const int size = depth <= 1 ? 49 : depth == 2 ? 42 : depth <= 4 ? 36 : depth <= 6 ? 30 : 25;
    const int step = int(std::lround(size * 1.42));
    // (... and many rows, a fugue's entries: begun higher, so that the lowest stays on the picture)
    const int top = std::min(depth <= 1 ? 770 : depth <= 4 ? 750 : 725, 1045 - int(depth) * step);
    *wordsTop = std::min(*wordsTop, top + int(base[k]) * step - size / 4);
    // (who sings a row: a section whole, of those of it that sing in this window, by its letter alone; no names
    // where one row is every section's)
    std::vector<char> sings(singers.size(), 0);
    for (const Row& r : w.rows)
      for (size_t g : r.who) sings[g] = 1;
    auto whoOf = [&](const Row& r, size_t* sections) {
      std::string who;
      *sections = 0;
      for (char L : letters) {
        size_t in = 0, of = 0;
        std::string each;
        for (size_t g = 0; g < singers.size(); ++g) {
          if (singers[g].label[0] != L || !sings[g]) continue;
          ++of;
          if (std::find(r.who.begin(), r.who.end(), g) != r.who.end()) ++in, each += (each.empty() ? "" : " ") + singers[g].label;
        }
        if (in == 0) continue;
        ++*sections;
        who += (who.empty() ? "" : " ") + (in == of ? std::string(1, L) : each);
      }
      return who;
    };
    size_t sections0 = 0;
    whoOf(w.rows[0], &sections0);
    const bool named = singers.size() > 1 && !(depth == 1 && sections0 == letters.size());
    for (size_t ri = 0; ri < rows; ++ri) {
      const Row& r = w.rows[ri];
      char head[160];
      std::snprintf(head, sizeof head, "{\\an8\\pos(540,%d)\\fs%d\\fad(250,200)}", top + int(base[k] + ri) * step, size);
      std::string text = head;
      if (named) {  // (who sings the row: grey, smaller, not filled)
        size_t sections = 0;
        const std::string who = whoOf(r, &sections);
        std::snprintf(head, sizeof head, "{\\fs%d\\b0\\1c&HC8C8C8&\\2c&HC8C8C8&}%s   {\\fs%d\\b1\\1c&H30C8FF&\\2c&HFFFFFF&}", int(std::lround(size * 0.62)), who.c_str(), size);
        text += head;
      }
      double t = shown[k];
      for (size_t i = 0; i < r.syl.size(); ++i) {
        char b[160];
        if (r.syl[i].at > t + 0.005) {  // (the wait before it: nothing fills)
          std::snprintf(b, sizeof b, "{\\k%ld}", std::lround((r.syl[i].at - t) * 100));
          text += b;
          t += std::lround((r.syl[i].at - t) * 100) / 100.0;
        }
        if (i > 0 && r.syl[i].word) text += " ";
        const double len = std::max(0.05, std::min(r.syl[i].len, (i + 1 < r.syl.size() ? r.syl[i + 1].at : w.end) - r.syl[i].at));
        // (the fill through its time. No swell: the owner, 2026-12-08, "make the text not to pulsate with size")
        std::snprintf(b, sizeof b, "{\\kf%ld}", std::lround(len * 100));
        text += b;
        text += clean(r.syl[i].text);
        t += std::lround(len * 100) / 100.0;
        ++count;
      }
      if (r.goesOn) text += "-";  // (the word goes on in the next line)
      std::fprintf(f, "Dialogue: 1,%s,%s,Sung,,0,0,0,,%s\n", stamp(shown[k]).c_str(), stamp(off).c_str(), text.c_str());
    }
    // (the line to come, under the one being sung, from when that one came up: where both are a single row)
    const double from = k > 0 ? std::max(shown[k - 1], w.start - 8) : shown[k];
    if (k > 0 && shown[k] - from > 0.4 && depth == 1 && deep[k - 1] == 1)
      std::fprintf(f, "Dialogue: 0,%s,%s,Next,,0,0,0,,{\\an8\\pos(540,930)\\fad(300,150)}%s\n", stamp(from).c_str(), stamp(shown[k]).c_str(), plain(w.rows[0]).c_str());
  }
  std::fclose(f);
  std::fprintf(stderr, "wrote %s (%zu sung syllables of %zu singer%s in %zu lines, %zu rows at most)\n", path.c_str(), count, singers.size(), singers.size() == 1 ? "" : "s", windows.size(), most);
  return path;
}

// The still logo with the sound under it, and the words where a singer sang some. (ffmpeg is run directly: no shell
// to read the file names.)
bool makeVideo(const std::string& wav, const std::string& mp4) {
  // (the keyboard parts' falling notes, when there were some: src/keysvideo.h)
  const bool keys = keysVideoHasNotes();
  const std::string logo = keys ? std::string("-") : findLogo();
  if (logo.empty()) {
    std::fprintf(stderr, "-out_mp4: pajupilli.png not found; the sound is in %s\n", wav.c_str());
    return false;
  }
  // (the words: the filter is given the file by a name of plain letters in the temporary folder, a link to it, so
  // that nothing in the sound's own name needs the filter's escaping)
  int wordsTop = 1080;
  const std::string words = writeKaraoke(wav, &wordsTop);
  std::string vf = "scale=1080:1080,format=yuv420p", link, tmpDir;
  if (!words.empty()) {
    char real[PATH_MAX];
    const char* tmp = std::getenv("TMPDIR");
    std::string dirTmpl = std::string(tmp && *tmp ? tmp : "/tmp") + "/pajupilli_XXXXXX";
    if (char* made = mkdtemp(&dirTmpl[0])) {
      tmpDir = made;
      link = tmpDir + "/karaoke.ass";
    }
    bool plain = !link.empty();
    for (char c : link) plain = plain && (std::isalnum(static_cast<unsigned char>(c)) || c == '/' || c == '_' || c == '.' || c == '-');
    if (plain && realpath(words.c_str(), real) && symlink(real, link.c_str()) == 0) vf = "scale=1080:1080,ass=" + link + ",format=yuv420p";
    else {
      std::fprintf(stderr, "-out_mp4: the words could not be given to ffmpeg; the video is without them (%s has them)\n", words.c_str());
      if (!tmpDir.empty()) rmdir(tmpDir.c_str());
      tmpDir.clear();
      link.clear();
    }
  }
  auto cleanLink = [&] {
    if (!link.empty()) unlink(link.c_str());
    if (!tmpDir.empty()) rmdir(tmpDir.c_str());
  };
  if (keys) {
    const bool ok = keysVideoRender(wav, mp4, link, wordsTop);
    cleanLink();
    return ok;
  }
  const char* args[] = {"ffmpeg", "-y", "-nostdin", "-hide_banner", "-loglevel", "error",
                        "-loop", "1", "-framerate", "30", "-i", logo.c_str(), "-i", wav.c_str(),
                        "-vf", vf.c_str(),
                        "-c:v", "libx264", "-preset", "medium", "-tune", link.empty() ? "stillimage" : "animation", "-crf", "18",
                        "-c:a", "aac", "-b:a", "320k", "-ar", "48000",
                        "-shortest", "-movflags", "+faststart", mp4.c_str(), nullptr};
  std::fflush(nullptr);
  const pid_t pid = fork();
  if (pid == 0) {
    execvp("ffmpeg", const_cast<char* const*>(args));
    _exit(127);
  }
  int status = -1;
  if (pid < 0) {
    status = -1;
  } else {
    while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
  }
  cleanLink();
  if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
    std::fprintf(stderr, "wrote %s\n", mp4.c_str());
    return true;
  }
  if (WIFEXITED(status) && WEXITSTATUS(status) == 127)
    std::fprintf(stderr, "-out_mp4: ffmpeg not found; the sound is in %s\n", wav.c_str());
  else
    std::fprintf(stderr, "-out_mp4: ffmpeg failed; the sound is in %s\n", wav.c_str());
  return false;
}

}  // namespace

// -out_mp4 FILE is -o with FILE's name as a .wav, and the video made from it afterwards.
int main(int argc, char** argv) {
  std::vector<char*> args(argv, argv + argc);
  std::string mp4, wav;
  for (int i = 1; i < argc; ++i) {
    if (!std::strcmp(argv[i], "-o") && std::find_if(argv + 1, argv + argc, [](const char* a) { return !std::strcmp(a, "-out_mp4"); }) != argv + argc) {
      std::fprintf(stderr, "-out_mp4 and -o: give one (-out_mp4 writes the .wav too)\n");
      return 1;
    }
    if (std::strcmp(argv[i], "-out_mp4")) continue;
    if (i + 1 >= argc) { std::fprintf(stderr, "-out_mp4: which file?\n"); return 1; }
    mp4 = argv[i + 1];
    const size_t dot = mp4.rfind('.'), slash = mp4.rfind('/');
    const bool hasExt = dot != std::string::npos && (slash == std::string::npos || dot > slash);
    wav = (hasExt ? mp4.substr(0, dot) : mp4) + ".wav";
    if (!hasExt) mp4 += ".mp4";
    if (wav == mp4) { std::fprintf(stderr, "-out_mp4: %s is a .wav name\n", mp4.c_str()); return 1; }
    args[i] = const_cast<char*>("-o");
    args[i + 1] = &wav[0];
    break;
  }
  struct timespec started{};
  clock_gettime(CLOCK_REALTIME, &started);
  if (!mp4.empty() && knob("PJ_NOTES", 1) > 0) keysVideoEnable(true);  // (the keyboards' falling notes: src/keysvideo.h)
  args.push_back(nullptr);
  const int code = run(argc, args.data());
  if (code != 0 || mp4.empty()) return code;
  struct stat st;
  if (stat(wav.c_str(), &st) != 0 || st.st_mtim.tv_sec < started.tv_sec ||
      (st.st_mtim.tv_sec == started.tv_sec && st.st_mtim.tv_nsec < started.tv_nsec)) {  // (a mode with no sound to write: not an older file's)
    std::fprintf(stderr, "-out_mp4: this mode wrote no sound, so no video\n");
    return 1;
  }
  return makeVideo(wav, mp4) ? 0 : 1;
}
