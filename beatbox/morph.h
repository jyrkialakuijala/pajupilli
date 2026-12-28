// One beat turning slowly into the next, while the soloist plays on. For an eighth of the time the beat stays as it is; then the next
// one comes in part by part: the hats, the percussion, the synth, the bass, the backbeat, the kick last, each a beat of the bar at a time
// (a beat, not a stroke, so that its figures stay whole), the weak beats first, and pattern B before A. Each part's sound changes halfway through
// its notes. The tempo and the knobs glide. The last four bars are a riser; where it lands the key, and all the rest, are the next beat's.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace beatbox {

enum MorphPart { kMorphHats, kMorphPercussion, kMorphSynth, kMorphBass, kMorphBackbeat, kMorphKick, kMorphParts };

template <int Slots, int Rows, int Steps, int Params> struct Beat {
  std::array<uint8_t, size_t(Slots * Rows * Steps)> cells{};
  std::array<float, size_t(Params)> knobs{};
  int kit = 0, bass = 0, synth = 0, chain = 1;
};

struct Morph {
  static constexpr int kRiserBars = 4;
  static constexpr float kFrom[kMorphParts] = {0.12f, 0.18f, 0.30f, 0.42f, 0.55f, 0.66f}, kTo[kMorphParts] = {0.40f, 0.55f, 0.68f, 0.80f, 0.88f, 1.0f};
  float shift[8][4] = {};  // (each part's beats a little earlier or later, other ones each time)
  template <class Dice> void draw(Dice& rng) { for (auto& a : shift) for (float& x : a) x = 0.10f * float(rng.unit()) - 0.05f; }

  static int partOf(int row) {  // (the drums: kick, snare, clap, rim, closed and open hat, two toms, conga, cowbell, maraca, cymbal; 8 bass notes, 8 of the synth)
    return row == 0 ? kMorphKick : row < 3 ? kMorphBackbeat : row == 4 || row == 5 ? kMorphHats : row < 12 ? kMorphPercussion : row < 20 ? kMorphBass : kMorphSynth;
  }
  static float soundAt(int part) { return 0.5f * (kFrom[part] + kTo[part]); }
  // When a part's beat (0 .. 3) of a pattern is the next one's: 0 .. 1.
  float at(int part, int slot, int beat) const {
    static constexpr float kPlace[4] = {0.94f, 0.36f, 0.65f, 0.08f};  // (the fourth beat first, the first one last)
    return std::clamp(kFrom[part] + (kTo[part] - kFrom[part]) * (kPlace[beat] + shift[part][beat]) - (slot & 1 ? 0.05f : 0), 0.01f, 1.0f);
  }
  // How far it is, `bars` into so many: the riser's bars are its last.
  static float far(double bars, int all) { return float(std::clamp(bars / std::max(1, all), 0.0, 1.0)); }
  static float glide(float m) { const float u = std::clamp((m - 0.125f) / 0.875f, 0.0f, 1.0f); return u * u * (3 - 2 * u); }

  // The slot of the next beat that a pattern turns into: itself, or if the next one does not play it, one that it does.
  static int into(int slot, int chain, int slots) {
    if (chain >> slot & 1) return slot;
    int n = 0;
    for (int k = 0; k < slots; ++k) n += chain >> k & 1;
    if (!n) return slot;
    for (int k = 0, left = slot % n; k < slots; ++k) if (chain >> k & 1 && !left--) return k;
    return slot;
  }
  // The patterns at m, 0 .. 1 (kept through a bar).
  template <int S, int R, int T, int P> void cells(const Beat<S, R, T, P>& from, const Beat<S, R, T, P>& to, float m, uint8_t* out) const {
    static constexpr int kBeat = T / 4;
    for (int s = 0; s < S; ++s) {
      const int t = into(s, to.chain, S);
      bool has[4][kMorphParts];
      for (int b = 0; b < 4; ++b) for (int p = 0; p < kMorphParts; ++p) has[b][p] = m >= at(p, s, b);
      for (int r = 0; r < R; ++r) for (int k = 0; k < T; ++k) out[(s * R + r) * T + k] = has[k / kBeat][partOf(r)] ? to.cells[size_t((t * R + r) * T + k)] : from.cells[size_t((s * R + r) * T + k)];
    }
  }
};

}  // namespace beatbox
