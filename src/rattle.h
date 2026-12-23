// Rattles on a vibrating board: the mbira's machachara (bottle caps or shells loose on a wire over the
// soundboard), driven by the board's motion, each a small mass resting on it under its preload (gravity and
// the wire's tilt), lifting off when the board falls away faster than the preload pulls it, flying and landing:
// the impacts a Hunt-Crossley contact (k d^1.5 (1 + lambda d'), restitution e: lambda = 3 (1 - e) / (2 v_ref)),
// its surface's roughness a small random share of each landing's force (the caps never land twice alike). Each landing
// rings the cap's thin shell (a resonance of a few kHz, Q ~8), the sizzle that is heard. The buzz starts only
// where the board's acceleration passes the preload (a soft pluck rings clean) and stops as the note decays
// under it, before the tone does.
//
// Run 4x oversampled (the contact's stiffness; the impacts' spectrum), in SI units: the board's acceleration
// (m/s^2) comes in, a pressure share goes out. Rattles sit apart on the board: each sees the board's motion
// with its own small weight (its place on the board's modes).
#pragma once

#include <algorithm>
#include <cmath>

#include "rng.h"

namespace pajupilli {

struct alignas(64) RattleBank {
  static constexpr int kMax = 16, kOver = 4;
  int n = 0;
  double T = 1.0 / (48000.0 * kOver);
  // state (SI): the board under each rattle (its velocity, displacement), the rattle's, its shell's ring
  alignas(64) double vb[kMax] = {}, yb[kMax] = {}, vr[kMax] = {}, yr[kMax] = {};
  alignas(64) double s1[kMax] = {}, s2[kMax] = {}, fPrev[kMax] = {};
  alignas(64) double df1[kMax] = {}, df2[kMax] = {};  // the force's change, one and two steps back (the shell's band-pass)
  alignas(64) double rough[kMax] = {};  // this landing's roughness (x the force), drawn as it touches down
  bool touching[kMax] = {};
  // each rattle's constants
  alignas(64) double w[kMax] = {}, g[kMax] = {}, invM[kMax] = {}, k[kMax] = {}, lam[kMax] = {}, damp[kMax] = {};
  alignas(64) double ra1[kMax] = {}, ra2[kMax] = {}, rg[kMax] = {};
  double leak = 0, sigma = 0.15, aPrev = 0;
  Rng rng;

  // fs: the model's rate; seed: its stream (streamSeed, Stream::kMbiraRattle); count rattles.
  void setup(double fs, uint64_t seed, int count) {
    rng.reseed(seed);
    n = std::clamp(count, 0, kMax);
    T = 1.0 / (fs * kOver);
    leak = std::exp(-2 * M_PI * 12.0 * T);  // (the board's drift taken out under 12 Hz)
    for (int i = 0; i < n; ++i) {
      const double m = 0.8e-3 * (1 + 0.5 * rng.uniform());       // 0.4 .. 1.2 g: shells and caps
      const double ge = 4.5 * (1 + 0.35 * rng.uniform());          // preload, m/s^2 (the wire's tilt)
      const double e = 0.6 + 0.12 * rng.uniform();                 // restitution
      invM[i] = 1 / m;
      g[i] = ge;
      k[i] = 2.5e6 * (1 + 0.4 * rng.uniform());                   // N / m^1.5
      lam[i] = 3 * (1 - e) / (2 * 0.5);
      damp[i] = 1 / (1 + T * 25.0);                                // the air and the wire, c / m = 25 / s
      w[i] = (i % 2 ? -1 : 1) * (0.7 + 0.3 * rng.unit());           // (its place on the board)
      // the shell's ring: 2.5 .. 6.5 kHz, Q ~8
      const double f = 2500 * std::pow(2.6, rng.unit()), q = 8 * (1 + 0.25 * rng.uniform());
      const double r = std::exp(-M_PI * f / q * T), th = 2 * M_PI * f * T;
      ra1[i] = 2 * r * std::cos(th);
      ra2[i] = -r * r;
      rg[i] = (1 - r) * std::sqrt(f / 4000.0);
      // at rest on the board, pressed in by its preload
      yr[i] = -std::pow(m * ge / k[i], 2.0 / 3.0);
      yb[i] = vb[i] = vr[i] = s1[i] = s2[i] = fPrev[i] = df1[i] = df2[i] = 0;
      rough[i] = 1;
      touching[i] = true;
    }
    aPrev = 0;
  }

  // Clear dynamic rattle state (on NaN/Inf recovery or air reset) while keeping geometry and constants.
  void reset() {
    for (int i = 0; i < n; ++i) {
      const double m = invM[i] > 0 ? 1.0 / invM[i] : 0.8e-3;
      yr[i] = k[i] > 0 ? -std::pow(m * g[i] / k[i], 2.0 / 3.0) : -1e-6;
      yb[i] = vb[i] = vr[i] = s1[i] = s2[i] = fPrev[i] = df1[i] = df2[i] = 0;
      rough[i] = 1;
      touching[i] = true;
    }
    aPrev = 0;
  }

  // One output sample: the board's acceleration a (m/s^2) now; returns the rattles' sound (N/s: the
  // shells' ring of the contact forces' change, to be scaled by the caller).
  double step(double a) {
    double out = 0;
    for (int s = 1; s <= kOver; ++s) {
      const double as = aPrev + (a - aPrev) * s / kOver;
      for (int i = 0; i < n; ++i) {
        vb[i] = leak * vb[i] + T * w[i] * as;
        yb[i] = leak * yb[i] + T * vb[i];
        const double d = yb[i] - yr[i];
        double fc = 0;
        if (d > 0) {
          if (!touching[i]) rough[i] = 1 + sigma * rng.uniform();  // (a landing: where on its rim it lands)
          touching[i] = true;
          const double hc = std::max(0.0, 1 + lam[i] * (vb[i] - vr[i]));
          fc = k[i] * d * std::sqrt(d) * hc * rough[i];
        } else {
          touching[i] = false;
        }
        vr[i] = (vr[i] + T * (fc * invM[i] - g[i])) * damp[i];
        yr[i] += T * vr[i];
        // (a rattle thrown off: never further than 2 mm from the board, the wire holds it)
        if (yr[i] - yb[i] > 2e-3) { yr[i] = yb[i] + 2e-3; vr[i] = std::min(vr[i], vb[i]); }
        const double df = (fc - fPrev[i]) / T;
        fPrev[i] = fc;
        // (a band-pass: its zeros at DC and the top, so that a rattle riding the board, its force smooth with the
        // board's motion, rings nothing; only a landing's sharp edge does)
        const double y = ra1[i] * s1[i] + ra2[i] * s2[i] + rg[i] * (df - df2[i]) * T;
        df2[i] = df1[i];
        df1[i] = df;
        s2[i] = s1[i];
        s1[i] = y;
        out += y;
      }
    }
    aPrev = a;
    if (!std::isfinite(out)) {  // (never: but a model's rattle must not take the note down with it)
      for (int i = 0; i < n; ++i) { yb[i] = vb[i] = vr[i] = s1[i] = s2[i] = fPrev[i] = 0; yr[i] = -1e-6; }
      return 0;
    }
    return out / kOver;
  }
};

}  // namespace pajupilli
