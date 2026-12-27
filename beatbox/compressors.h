// The beatbox's chain of compressors: what makes a drum machine's pattern move as a record does.
//
// Each stage is feed-forward and works in octaves of level (6 dB each): the level over a threshold, through a soft knee, times a
// slope (1 - 1 / ratio), followed by leaky integrators. Every one has two of them (Reduction): a quick one that makes the groove and
// a slow one that holds the loudness, as a bus compressor's "auto" release does with its two capacitors.
//
// The groove is in the release: the level has to be back just as the next stroke comes. Too slow and that stroke starts squeezed;
// too quick and the swell between them is gone. An outboard compressor's release is set by ear to one tempo. This one is told, at
// each kick and backbeat, how long it is to the next of them (Chain::stroke), swing and all, and times its release to that.
//
// Punch (the drums):  0. each drum by itself: the kick, the snare and the clap 4 : 1, 16-22 ms attack, the front of the stroke stands
//                        out; the hats and the percussion 2.5 : 1, 3 ms, their spikes smoothed;
//                     1. their bus, 3.3 : 1, 18 ms attack, 1-3 dB: the strokes one kit, the body swelling back in time;
//                     2. under it the same drums without their lows crushed, 12 : 1 in 0.5 ms: ghost strokes, tails, the room of it;
//                     3. a soft clip on the fronts that still stand out, 1-3 dB for a few ms, which the ear hears as weight.
// Glue (the rest):    4. the layers, each under those before it: the bass under the drums, the synth under both, in five bands (split at
//                        130, 500, 2000 and 6000 Hz), giving way only where they clash, as the pattern asks (Chain::stroke);
//                     5. the bass (its lows apart) and the synth evened, 2-4 dB;
//                     6. the room held down by the drums, swelling up between them;
//                     7. the whole mix in the same five bands, 2 : 1, 1.5-3 dB, partly tied together, so that it moves as one.
// At 0 a knob's stages are not run at all, and the sound is what it was without them (to the compiler's rounding, -120 dB).
#pragma once

#include <algorithm>
#include <cmath>

#include "manybands.h"
#include "scenes.h"

namespace beatbox {

constexpr double kRate = 48000;
inline float leak(double tau) { return float(1 - std::exp(-1 / (tau * kRate))); }

struct Reduction {  // octaves taken off, in two leaky integrators
  float quick = 0, slow = 0;
  float to(float want, float attack, float release, float share) {
    static const float kUp = leak(0.35), kDown = leak(1.4);
    const float s = share * want, q = want - slow;
    slow += (s > slow ? kUp : kDown) * (s - slow);
    quick += (q > quick ? attack : release) * (q - quick);
    return std::max(quick + slow, 0.0f);
  }
};

struct Compressor {
  float from, slope, share;  // (the threshold, log2 of the amplitude; 1 - 1 / ratio; the slow integrator's share)
  Reduction r;
  float now = 0;
  float want(float level) const {  // octaves
    const float over = std::log2(std::max(level, 1e-6f)) - from;  // (the knee is an octave wide)
    return slope * (over <= -0.5f ? 0 : over >= 0.5f ? over : 0.5f * (over + 0.5f) * (over + 0.5f));
  }
  // `up`: octaves of make-up gain; `amount`: how much of it all is done (AmountOf).
  float take(float octaves, float attack, float release, float up = 0, float amount = 1) { return now = r.to(octaves, attack, release, share), std::exp2(amount * (up - now)); }
  float gain(float level, float attack, float release, float up = 0, float amount = 1) { return take(want(level), attack, release, up, amount); }
  void rest() { r = {}, now = 0; }
};

inline float split(double hz) { return leak(1 / (2 * M_PI * hz / 0.644)); }  // (two in a row are -3 dB at hz)

struct Low {  // two leaky integrators in a row: the band under the split; what is left is the band over it, and the two add up to the whole
  float a = 0, b = 0;
  float of(float x) { static const float k = leak(1 / (2 * M_PI * 200)); return of(x, k); }  // (-3 dB at 130 Hz)
  float of(float x, float k) { a += k * (x - a), b += k * (a - b); return b; }
};

struct Bands {  // five, each the difference of two low passes: they add up to the whole exactly, with no phase turned
  Low l[4];
  void of(float x, float* b) {
    static const float kSplit[4] = {split(130), split(500), split(2000), split(6000)};
    float under = 0;
    for (int k = 0; k < 4; ++k) { const float y = l[k].of(x, kSplit[k]); b[k] = y - under, under = y; }
    b[4] = x - under;
  }
};

// What a stack asks for (scenes.h), in octaves and rates.
struct Way {
  float bass[5] = {}, synth[5] = {}, under[5] = {}, back = 0, dip[2][4] = {}, dipBack = 0, squeeze = 0, crushed = 1.5f, clip = 1.35f, room = 1.9f;
};
inline float clash(float over, float own) { const float a = 4 * over * over; return a / (a + own * own + 1e-6f); }

inline float softClip(float x, float top) {  // straight up to half of `top`, then bending to it
  const float a = std::fabs(x), h = 0.5f * top;
  return a <= h ? x : std::copysign(h + h * std::tanh((a - h) / h), x);
}

class Chain {
 public:
  Chain() { std::fill(amount_, amount_ + kAmountCount, 1.0f), std::fill(toAmount_, toAmount_ + kAmountCount, 1.0f); }  // (all there also before the first stroke)
  // The stack to follow from now on; `beat` s long.
  void follow(const float* stack, double beat) {
    constexpr float o = 1 / 6.02f;
    for (int k = 0; k < 5; ++k) to_.bass[k] = o * stack[kDrumsOnBass + k], to_.synth[k] = o * stack[kDrumsOnSynth + k], to_.under[k] = o * stack[kBassOnSynth + k];
    to_.back = leak(std::clamp(stack[kBack] * beat, double(stack[kBackFrom]), double(stack[kBackTo])));
    for (int t = 0; t < 4; ++t) to_.dip[0][t] = o * stack[kKickOn + t], to_.dip[1][t] = o * stack[kSnareOn + t];
    to_.dipBack = leak(std::max(stack[kDipBack] * beat, 0.03));
    to_.squeeze = o * stack[kSqueeze], to_.crushed = stack[kCrushed], to_.clip = stack[kClip], to_.room = stack[kSwell];
    std::copy(stack + kAmounts, stack + kStack, toAmount_);
    if (!begun_) way_ = to_, std::copy(toAmount_, toAmount_ + kAmountCount, amount_), begun_ = true;
  }
  // The amounts on their way, once for each n samples.
  void ease(int n) {
    const float by = float(1 - std::exp(-n / (0.03 * kRate)));
    for (int k = 0; k < kAmountCount; ++k) amount_[k] += by * (toAmount_[k] - amount_[k]);
    swell_ = std::log2(std::max(way_.room, 0.1f));
  }
  // A kick or a backbeat now; `next` s to the next of them.
  void stroke(double next, bool kick) {
    dipFor_[kick ? 0 : 1] = int(0.030 * kRate);
    back_ = leak(std::clamp((next - 0.03) / 3.0, 0.035, 0.30));
  }

  // One drum by itself (the row i: 0 the kick, 1 the snare, 2 the clap, then the hats and the percussion), before its place in the mix.
  // Its level is told against its own peaks (a leaky integrator let go in 2 s), so that a soft kit is shaped as a loud one is. The
  // kick, the snare and the clap at 4 : 1 let the front pass and hold the body; the others at 2.5 : 1 have their spikes smoothed.
  void drum(int i, float* x, int n, float want) {
    Single& d = single_[i];
    const int k = i == 0 ? 0 : i <= 2 ? 1 : 2;
    if (!(want > 0) && punch_ < 1e-4f) { d.c.rest(), d.peak = d.level = 0; return; }
    static const float kA[3] = {leak(0.022), leak(0.016), leak(0.003)}, kR[3] = {leak(0.080), leak(0.055), leak(0.045)}, kForget = leak(2);
    static const float kFall[3] = {leak(0.020), leak(0.008), leak(0.004)};  // (the level holds from one crest of the wave to the next)
    static constexpr float kUp[3] = {0.32193f, 0.32193f, 0.16350f}, kFrom[3] = {-1.27f, -1.92f, -1.20f}, kSlope[3] = {0.75f, 0.75f, 0.6f};
    d.c.from = kFrom[k], d.c.slope = kSlope[k];
    float p = punch_;  // (as drums() moves it, after these)
    for (int s = 0; s < n; ++s) {
      const float a = std::fabs(x[s]);
      p += smooth_ * (want - p);
      d.peak = std::max(a, d.peak - kForget * d.peak), d.level = std::max(a, d.level - kFall[k] * d.level);
      x[s] *= 1 + p * (d.c.gain(d.level / std::max(d.peak, 1e-4f), kA[k], kR[k], kUp[k], amount_[k]) - 1);
    }
  }
  void drums(float* L, float* R, int n, float want) {
    for (int s = 0; s < n; ++s) key_[s] = std::max(std::fabs(L[s]), std::fabs(R[s]));
    if (!(want > 0) && punch_ < 1e-4f) { punch_ = clipped_ = 0, bus_.rest(), crushed_.rest(), dl_ = dr_ = {}; return; }
    static const float kA = leak(0.018), kFastA = leak(0.0005), kFastR = leak(0.055);
    float in = 1e-6f, out = 1e-6f;
    for (int s = 0; s < n; ++s) {
      punch_ += smooth_ * (want - punch_);
      way_.crushed += smooth_ * (to_.crushed - way_.crushed), way_.clip += smooth_ * (to_.clip - way_.clip);
      const float hl = L[s] - dl_.of(L[s]), hr = R[s] - dr_.of(R[s]);
      const float g = bus_.gain(key_[s], kA, back_, 0.48543f, amount_[kOfBus]), c = way_.crushed * punch_ * crushed_.gain(std::max(std::fabs(hl), std::fabs(hr)), kFastA, kFastR);
      const float m = 1 + punch_ * (g - 1);
      const float l = m * L[s] + c * hl, r = m * R[s] + c * hr;
      const float bend = punch_ * amount_[kOfClip];
      L[s] = l + bend * (softClip(l, way_.clip) - l), R[s] = r + bend * (softClip(r, way_.clip) - r);
      in = std::max(in, std::max(std::fabs(l), std::fabs(r))), out = std::max(out, std::max(std::fabs(L[s]), std::fabs(R[s])));
    }
    clipped_ = std::max(std::log2(in / out), clipped_ * float(std::exp(-n / (0.05 * kRate))));
  }
  bool gluing(float want) {
    if (want > 0 || glue_ >= 1e-4f) return true;
    glue_ = 0;
    for (Compressor* c : {&bassLow_, &bassHigh_, &synth_, &room_}) c->rest();
    for (int k = 0; k < 5; ++k) mix_[k].rest();
    left_ = right_ = {};
    drumBands_ = bassBands_ = midBands_ = sideBands_ = {};
    for (int k = 0; k < 5; ++k) drumLevel_[k] = bassLevel_[k] = synthLevel_[k] = 0;
    return false;
  }
  // How far a layer dips after a kick, a snare or a clap, for the next n samples, by layer (kKickOn); false: none does.
  bool dips(int n, const float** to) {
    static const float kDown = leak(0.004);
    float most = 0;
    for (int f = 0; f < 2; ++f) for (int k = 0; k < 4; ++k) most = std::max(most, std::max(way_.dip[f][k], to_.dip[f][k]));
    if (most < 1e-4f) { for (auto& f : way_.dip) std::fill(f, f + 4, 0.0f); return false; }
    way_.dipBack = to_.dipBack;
    for (int s = 0; s < n; ++s) for (int f = 0; f < 2; ++f) {
      dip_[f] += dipFor_[f] > 0 ? --dipFor_[f], kDown * (1 - dip_[f]) : -way_.dipBack * dip_[f];
      dipNow_[f][s] = dip_[f];
    }
    bool same = false;
    for (int k = 0; k < 4; ++k) {
      same = k && way_.dip[0][k] == was_[0] && way_.dip[1][k] == was_[1] && to_.dip[0][k] == to_.dip[0][k - 1] && to_.dip[1][k] == to_.dip[1][k - 1];
      if (same) { for (int f = 0; f < 2; ++f) way_.dip[f][k] = way_.dip[f][k - 1]; to[k] = to[k - 1]; continue; }  // (as the layer before it: a scene's dip is one for all)
      float &a = way_.dip[0][k], &b = way_.dip[1][k];
      was_[0] = a, was_[1] = b;
      for (int s = 0; s < n; ++s) {
        a += smooth_ * (to_.dip[0][k] - a), b += smooth_ * (to_.dip[1][k] - b);
        dipping_[k][s] = std::exp2(-glue_ * (a * dipNow_[0][s] + b * dipNow_[1][s]));
      }
      to[k] = dipping_[k];
    }
    return true;
  }
  // One sample of the bass and the synth (mid, side), under the drums' (L, R): before the echo and the room take from them. Each layer
  // gives way to those over it, band by band, only where they are as loud as it is, and by no more than its share (Way).
  void parts(float want, float L, float R, float* b, float* m, float* sd) {
    static const float kA = leak(0.012), kR = leak(0.12), kKeyA = leak(0.0015), kOwnA = leak(0.005), kOwnR = leak(0.06);
    glue_ += smooth_ * (want - glue_);
    way_.back = to_.back;
    for (float Way::*f : {&Way::squeeze, &Way::room}) way_.*f += smooth_ * (to_.*f - way_.*f);
    for (int k = 0; k < 5; ++k) way_.bass[k] += smooth_ * (to_.bass[k] - way_.bass[k]), way_.synth[k] += smooth_ * (to_.synth[k] - way_.synth[k]), way_.under[k] += smooth_ * (to_.under[k] - way_.under[k]);
    float d[5], bb[5], mb[5], sb[5];
    drumBands_.of(0.5f * (L + R), d), bassBands_.of(*b, bb), midBands_.of(*m, mb), sideBands_.of(*sd, sb);
    const float high = *b - bb[0], gl = 1 + glue_ * (bassLow_.gain(std::fabs(bb[0]), kA, kR, 0.48543f, amount_[kOfBass]) - 1), gh = 1 + glue_ * (bassHigh_.gain(std::fabs(high), kA, kR, 0.37851f, amount_[kOfBass]) - 1);
    const float g = 1 + glue_ * (synth_.gain(std::fabs(*m) + std::fabs(*sd), kA, kR, 0.48543f, amount_[kOfSynth]) - 1);
    float yb = 0, ym = 0, ys = 0;
    for (int k = 0; k < 5; ++k) {
      if (many) { yb += (k ? gh : gl) * bb[k], ym += g * mb[k], ys += g * sb[k]; continue; }  // (they give way after this, in many bands: manybands.h)
      const float a = std::fabs(d[k]), c = std::fabs(bb[k]), e = std::fabs(mb[k]) + std::fabs(sb[k]);
      drumLevel_[k] += (a > drumLevel_[k] ? kKeyA : way_.back) * (a - drumLevel_[k]);
      bassLevel_[k] += (c > bassLevel_[k] ? kOwnA : kOwnR) * (c - bassLevel_[k]);
      synthLevel_[k] += (e > synthLevel_[k] ? kOwnA : kOwnR) * (e - synthLevel_[k]);
      bassGives_[k] = way_.bass[k] * clash(drumLevel_[k], bassLevel_[k]);
      underDrums_[k] = way_.synth[k] * clash(drumLevel_[k], synthLevel_[k]), underBass_[k] = way_.under[k] * clash(0.5f * bassLevel_[k], synthLevel_[k]);
      synthGives_[k] = std::max(underDrums_[k], underBass_[k]);
      const float db = std::exp2(-glue_ * bassGives_[k]), ds = g * std::exp2(-glue_ * synthGives_[k]);
      yb += (k ? gh : gl) * db * bb[k], ym += ds * mb[k], ys += ds * sb[k];
    }
    *b = yb, *m = ym, *sd = ys;
  }
  float room(int s) { static const float kA = leak(0.003); return 1 + glue_ * (room_.gain(key_[s], kA, back_, swell_, amount_[kOfRoom]) - 1); }
  // The mix in five bands (Bands). What a band is to
  // give is partly what all of them are (kTied): apart, they would pull the mix's colour about at every stroke.
  void mix(float* l, float* r) {
    static const float kA[5] = {leak(0.040), leak(0.032), leak(0.025), leak(0.018), leak(0.012)};  // (longer waves, longer attacks)
    constexpr float kTied = 0.35f;
    float bl[5], br[5], want[5], all = 0;
    left_.of(*l, bl), right_.of(*r, br);
    for (int k = 0; k < 5; ++k) {
      all += want[k] = mix_[k].want(std::exp2(way_.squeeze) * std::max(std::fabs(bl[k]), std::fabs(br[k])));
    }
    float yl = 0, yr = 0;
    for (int k = 0; k < 5; ++k) {
      const float g = 1 + glue_ * (mix_[k].take(want[k] + kTied * (0.2f * all - want[k]), kA[k], back_, 0.67807f, amount_[kOfMix] * amount_[kOfBand + k]) - 1);
      yl += g * bl[k], yr += g * br[k];
    }
    *l = yl, *r = yr;
  }
  float glue() const { return glue_; }
  bool many = false;
  ManyBands::Ask ask() const { return {way_.bass, way_.synth, way_.under, way_.back, glue_}; }
  void gave(const ManyBands& m) { std::copy(m.bassGives, m.bassGives + 5, bassGives_), std::copy(m.underDrums, m.underDrums + 5, underDrums_), std::copy(m.underBass, m.underBass + 5, underBass_); for (int k = 0; k < 5; ++k) synthGives_[k] = std::max(underDrums_[k], underBass_[k]); }
  float& key(int s) { return key_[s]; }  // (the drums' level that holds the room down)
  float taken(int k) const {  // dB: the drums' bus, crushed; the bass's lows, highs; the synth, the room; the mix's five bands, from the lowest; the kick, the snare, the clap, the hats
    const Compressor* c[] = {&bus_, &crushed_, &bassLow_, &bassHigh_, &synth_, &room_, &mix_[0], &mix_[1], &mix_[2], &mix_[3], &mix_[4], &single_[0].c, &single_[1].c, &single_[2].c, &single_[4].c};
    if (k >= 15) return 6.02f * glue_ * (k == 18 ? way_.dip[0][1] * dip_[0] : k == 15 ? bassGives_[0] : k == 16 ? bassGives_[2] : synthGives_[2]);  // (the bass's lows and middle, the synth's middle: giving way; the dip under the kick)
    return 6.02f * c[std::clamp(k, 0, 14)]->now;
  }
  // The same for the page's flow chart, dB as heard, knobs and amounts told in: the three kinds of drums, their bus, the crushed copy,
  // the clip, the bass, the synth, the room, the mix's five bands; by band what the bass gives the drums, the synth the drums, the
  // synth the bass; what a kick and what a snare dips, layer by layer.
  static constexpr int kMeters = 9 + 5 + 15 + 8;
  void meters(float* m) const {
    const float p = 6.02f * punch_, g = 6.02f * glue_;
    float hats = 0;
    for (int i = 3; i < 12; ++i) hats = std::max(hats, single_[i].c.now);
    const float one[9] = {p * amount_[kOfKick] * single_[0].c.now, p * amount_[kOfSnare] * std::max(single_[1].c.now, single_[2].c.now), p * amount_[kOfHats] * hats, p * amount_[kOfBus] * bus_.now,
                          way_.crushed > 0.01f ? p * crushed_.now : 0, 6.02f * clipped_, g * amount_[kOfBass] * std::max(bassLow_.now, bassHigh_.now), g * amount_[kOfSynth] * synth_.now, g * amount_[kOfRoom] * room_.now};
    m = std::copy(one, one + 9, m);
    for (int k = 0; k < 5; ++k) *m++ = g * amount_[kOfMix] * amount_[kOfBand + k] * mix_[k].now;
    for (const float* by : {bassGives_, underDrums_, underBass_}) for (int k = 0; k < 5; ++k) *m++ = g * by[k];
    for (int f = 0; f < 2; ++f) for (int k = 0; k < 4; ++k) *m++ = g * way_.dip[f][k] * dip_[f];
  }

 private:
  struct Single {
    Compressor c{-1.3f, 0.75f, 0.0f, {}};
    float peak = 0, level = 0;
  };
  const float smooth_ = leak(0.008);
  Single single_[12];
  float back_ = leak(0.10), punch_ = 0, glue_ = 0, key_[128] = {};
  Low dl_, dr_;
  Bands drumBands_, bassBands_, midBands_, sideBands_, left_, right_;
  Way way_, to_;
  bool begun_ = false;
  int dipFor_[2] = {};
  float dip_[2] = {}, dipNow_[2][128] = {}, dipping_[4][128] = {}, was_[2] = {};
  float amount_[kAmountCount], toAmount_[kAmountCount], swell_ = 0, clipped_ = 0;
  float drumLevel_[5] = {}, bassLevel_[5] = {}, synthLevel_[5] = {}, bassGives_[5] = {}, synthGives_[5] = {}, underDrums_[5] = {}, underBass_[5] = {};
  Compressor bus_{-1.78f, 0.70f, 0.25f, {}}, crushed_{-5.0f, 0.92f, 0.0f, {}};
  Compressor bassLow_{-3.6f, 0.75f, 0.6f, {}}, bassHigh_{-3.6f, 0.65f, 0.4f, {}}, synth_{-3.2f, 0.55f, 0.4f, {}}, room_{-3.2f, 0.65f, 0.0f, {}};
  Compressor mix_[5] = {{-2.81f, 0.6f, 0.4f, {}}, {-3.39f, 0.5f, 0.35f, {}}, {-4.23f, 0.5f, 0.3f, {}}, {-5.23f, 0.5f, 0.3f, {}}, {-5.48f, 0.5f, 0.3f, {}}};
};

}  // namespace beatbox
