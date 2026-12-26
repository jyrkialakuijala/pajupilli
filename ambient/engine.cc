// An ambient synthesizer that explores microtonal harmony by itself. Pads whose partials can be moved onto the scale's own steps
// (spectral tuning), pajupilli's flute (src/player.h) and its bowed contrabass (src/bassinst.h), in a long room. One instance, called
// from ambient/page.html: in an AudioWorklet 128 samples at a time, and in the page itself for a WAV file.
//
// The scale: `steps` equal steps to an octave, any real number (8.19, 13.51): the octave itself is mostly not in it.
// The harmony: each next note is chosen by the sensory roughness (Plomp and Levelt's curve in Sethares's form) between the partials
//   that sound, so that the chord's tension comes near the wish: its rank among random chords of the same tuning and timbre, 0..1.
// The progressions: chords as in jazz (2-5-1 ..), their roots moved by the scale's own best fifth and third, their notes the steps
//   nearest the just ones; each chord has its share of the wished tension, and after a resolution the key may move on.
// The bloom: from the contrabass alone (0) to everything (1), by hand or rising and falling by itself, each time to somewhere new.
// The grains: short pieces of what the flute, the contrabass and the pads have just played, tuned to the chord's own notes.
// Two of the knobs are the axes of a plane: from an orchestra (the pads a string section, the flute and the contrabass) to electronics
//   (the pads with a sweeping resonance, a synthesizer's lead and bass in the soloists' place), and from pads to grains alone.
// The third axis, Brightness, is played, not only filtered: the strings by the bridge, the mallets harder, the winds and the brass blown harder.
// The orchestra: at its end of the plane two players of pajupilli's strings, winds, reeds, horns and choir take each pad's note, and mallets,
//   harp and castanets play figures along the chord among the grains (their single notes, played by the models beforehand: tones.py).
// The boredom: it grows with what has become familiar; full, the synthesizer leaves for a new place (its own knobs: the tuning, the
//   timbre, the density ..), far from every place it has been. It never goes back. A knob held by the player stays where it is.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

#include "../src/bassinst.h"
#include "../src/lead.h"
#include "../src/player.h"
#include "../src/rng.h"
#include "../src/room.h"
#include "registry.h"

namespace pajupilli {
extern const Instrument kLeads[];  // (src/lead.cc: the synthesizers, the pads among them)
extern const int kNumLeads;
}

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#define API extern "C" EMSCRIPTEN_KEEPALIVE
#else
#define API extern "C"
#endif

using namespace pajupilli;

namespace {
constexpr double kFs = 48000;
constexpr int kBlock = 128, kPads = 14, kPartials = 24, kHeard = 10, kPlaces = 22, kOwn = 11, kParams = kPlaces + kOwn;
constexpr double kDt = kBlock / kFs;

// The knobs. The first kPlaces are a place, which the synthesizer moves by itself unless held; the rest are the player's own.
enum Param { kSteps, kSpectral, kBright, kHollow, kVowel, kShimmer, kWidth, kBreath, kRegister, kDensity, kPace, kFluteShare, kBassShare, kSpace,
             kGrains, kGrainSize, kScatter, kVibrato, kProgress, kChordTime, kBridge, kElectric,
             kCalm, kTense, kWave, kRestless, kAdventure, kVolume, kBloom, kArcTime, kFollow, kVirtual, kOvertone };
float gParam[kParams] = {8.19f, 0.8f, 0.4f, 0.2f, 0.35f, 0.4f, 0.4f, 0.15f, 0.45f, 0.45f, 0.4f, 0.45f, 0.55f, 0.65f,
                         0.4f, 0.5f, 0.4f, 0.5f, 1, 0.45f, 0.35f, 0.4f, 0.1f, 0.6f, 0.4f, 0.5f, 0.4f, 0.8f, 0, 0.35f};
float gTarget[kParams];
uint8_t gMask[kParams];  // (am_go: glide to a preset, the marked knobs only)
uint8_t gHeld[kPlaces];
float gOut[2 * kBlock];

// ---- The progressions: each chord's root in fifths and major thirds from the key's own note, its kind, its share of the tension
enum Quality { kMajor, kMinor, kDominant, kHalfDim, kOpen, kAltered, kDim7, kRest, kSus };
constexpr double kChordTones[][5] = {{1, 5 / 4.0, 3 / 2.0, 15 / 8.0, 9 / 8.0}, {1, 6 / 5.0, 3 / 2.0, 9 / 5.0, 9 / 8.0}, {1, 5 / 4.0, 7 / 4.0, 9 / 8.0, 3 / 2.0},
                                     {1, 6 / 5.0, 7 / 5.0, 9 / 5.0, 7 / 5.0}, {1, 9 / 8.0, 4 / 3.0, 3 / 2.0, 3 / 2.0},
                                     {1, 5 / 4.0, 7 / 4.0, 17 / 16.0, 11 / 8.0}, {1, 6 / 5.0, 7 / 5.0, 17 / 10.0, 17 / 10.0}, {1, 5 / 4.0, 3 / 2.0, 1, 1}, {1, 4 / 3.0, 3 / 2.0, 7 / 4.0, 9 / 8.0}};
// (axis: thirds of the octave, each rounded to a step by itself, so that three of them close the circle in every tuning; beats: its length)
struct Chord { int fifths, thirds; Quality kind; double tension; int axis = 0; double beats = 1; int low = 0; };  // (low: which of its tones the contrabass takes)
struct Progression { int n; Chord chords[26]; bool pedal; bool stays = false, heard = false; };  // (stays: its key does not move on)
constexpr int kProgressions = 10;
constexpr double kHalf = 0.65;  // (a chord of half a bar: a little longer than half here, for the voices to get there)
constexpr Chord maj(int axis, double beats) { return {0, 0, kMajor, 0.15, axis, beats}; }
constexpr Chord two(int axis) { return {2, 0, kMinor, 0.45, axis, kHalf}; }
constexpr Chord five(int axis) { return {1, 0, kDominant, 0.9, axis, kHalf}; }
constexpr Progression kProgressionsOf[kProgressions] = {
    {0, {}, false},                                                                                                              // free
    {4, {{2, 0, kMinor, 0.45}, {1, 0, kDominant, 0.95}, {0, 0, kMajor, 0.1}, {0, 0, kMajor, 0.2}}, false},                        // 2-5-1
    {4, {{0, 0, kMajor, 0.15}, {3, 0, kMinor, 0.4}, {2, 0, kMinor, 0.5}, {1, 0, kDominant, 0.95}}, false},                        // 1-6-2-5
    {4, {{2, 0, kHalfDim, 0.65}, {1, 0, kDominant, 1}, {0, 0, kMinor, 0.15}, {0, 0, kMinor, 0.25}}, false},                       // minor 2-5-1
    {3, {{-1, 0, kMajor, 0.45}, {-1, 0, kMinor, 0.75}, {0, 0, kMajor, 0.1}}, false},                                              // 4-4m-1
    {4, {{0, 0, kMajor, 0.15}, {0, -1, kMajor, 0.5}, {0, -2, kMajor, 0.7}, {1, 0, kDominant, 0.95}}, false},                       // thirds
    {4, {{0, 0, kMinor, 0.15}, {-2, 0, kMajor, 0.45}, {0, -1, kMajor, 0.65}, {1, 0, kDominant, 0.95}}, false},                     // falling
    {4, {{0, 0, kOpen, 0.1}, {2, 0, kMajor, 0.55}, {-1, 0, kMajor, 0.4}, {-2, 0, kMajor, 0.8}}, true},                             // over a pedal
    // Big Hops: three keys a third of an octave apart (0: B, -1: G, 1: E flat), each reached by its 5 or its 2-5
    {26, {maj(0, kHalf), five(-1), maj(-1, kHalf), five(1), maj(1, 1), two(-1), five(-1), maj(-1, kHalf), five(1), maj(1, kHalf), five(0), maj(0, 1), two(1), five(1),
          maj(1, 1), two(-1), five(-1), maj(-1, 1), two(0), five(0), maj(0, 1), two(1), five(1), maj(1, 1), two(0), five(0)}, false, true},
    {4, {}, false, true, true},                                                                                                    // virtual pitch: see listen()
};

// The turns of a composition (the owner's list, 2026-12-26): the Neapolitan sixth, the deceptive cadence by way of the relative minor's own 5,
// the borrowed flat 6 with a Picardy third, the diminished seventh on the leading note. At the culmination: the sharpened 5, and then not
// home but the turn's own chord. At the end: a dissonance; its release into a chord that expects the home; a dissonance between; the landing.
constexpr Chord sharp5() { return {1, 0, kAltered, 1}; }
constexpr Chord rest() { return {0, 0, kRest, 0}; }
constexpr Progression kClimbs[4] = {
    {2, {sharp5(), {-1, -1, kMajor, 0.8, 0, 1, 1}}, false, true}, {2, {{0, 1, kAltered, 1}, {-1, 1, kMinor, 0.6}}, false, true},
    {2, {sharp5(), {0, -1, kMajor, 0.6}}, false, true}, {2, {sharp5(), {1, 1, kDim7, 1}}, false, true}};
constexpr Progression kLandings[4] = {
    {4, {{-1, -1, kMajor, 0.95, 0, 1, 1}, {1, 0, kSus, 0.35}, sharp5(), rest()}, false, true},
    {4, {{0, 1, kAltered, 1}, {-1, 1, kMinor, 0.3}, sharp5(), rest()}, false, true},
    {4, {{2, 0, kHalfDim, 0.95}, {0, -1, kMajor, 0.3}, sharp5(), rest()}, false, true},
    {4, {{1, 1, kDim7, 1}, {1, 0, kSus, 0.35}, {1, 1, kDim7, 1}, rest()}, false, true}};

constexpr double kTunings[] = {5.51, 6.3, 7.29, 8.19, 9.42, 10.63, 11.46, 13.51, 14.38, 15.39, 16.61, 17.7, 18.81, 21.6};
constexpr double kStepsLo = 5, kStepsHi = 24;
bool leaps(int k) { return k == kSteps || k == kProgress; }  // (set at one moment, not glided)
double unitOf(int k, double v) { return k == kProgress ? v / (kProgressions - 1) : k == kSteps ? std::log(v / kStepsLo) / std::log(kStepsHi / kStepsLo) : v; }

// Its view for the page: see view().
constexpr int kHead = 12, kPer = 6, kVoices = kPads + 2, kTones = 48;
float gView[kHead + kPer * kVoices + 3 + kTones + 1 + kPer], gSpectrum[kPartials];

enum Kind3 { kPad, kFluteVoice, kBassVoice };
double gSlide = 4;  // (s: a note's way to its new place)
struct Note { double hz = 0; int kind = kPad; double steps = 12; int step = 0, tuning = 0;
  double from = 0, to = 0, slid = 1;  // (a slide to the scale's new place for it, 0 .. 1)
  bool slide() {  // (once a block)
    if (slid >= 1) return false;
    slid = std::min(1.0, slid + kDt / gSlide);
    hz = from * std::pow(to / from, slid * slid * (3 - 2 * slid));
    return true;
  }
};

// The partials of each kind as heard for the roughness: the place's own for the pads, a flute's and a bowed string's harmonics.
constexpr float kFluteHeard[kHeard] = {1, 0.4f, 0.16f, 0.06f, 0.02f, 0, 0, 0, 0, 0};
// The contrabass's level by key, E1 .. D4 (dB, ambient/keys.mjs).
constexpr int kBassLo = 28, kBassHi = 62;
constexpr float kBassKeyDb[kBassHi - kBassLo + 1] = {-39.4f, -31.5f, -32.8f, -33.1f, -36.7f, -36.2f, -32.6f, -31.7f, -31.5f, -30.8f, -39.3f, -37.1f, -39.1f, -37.8f, -33.2f, -42.9f, -42.0f, -47.6f, -44.3f, -42.5f, -39.1f, -35.4f, -40.6f, -40.2f, -36.8f, -38.5f, -38.1f, -41.0f, -41.8f, -42.1f, -43.0f, -41.1f, -39.4f, -37.9f, -39.4f};
constexpr float kBassHeard[kHeard] = {0.8f, 1, 0.7f, 0.5f, 0.4f, 0.3f, 0.22f, 0.16f, 0.12f, 0.1f};

// A partial's place in octaves over the fundamental: harmonic, or drawn onto the nearest step.
double partialOctaves(int k, double steps, double spectral) {
  const double h = std::log2(double(k));
  return h + spectral * (std::round(h * steps) / steps - h);
}
// The overtone virtual pitch: the overtones drawn onto the harmonics of the chord's root (a deep one, 27.5 .. 55 Hz), so that all that sounds
// belongs to one low tone that the ear makes up, while the notes stay in the scale.
struct Deep { double hz = 40, pull = 0; };
double partialOctaves(int k, double steps, double spectral, double ground, const Deep& deep) {
  const double o = partialOctaves(k, steps, spectral);
  if (k == 1 || deep.pull < 1e-3) return o;
  const double f = ground * std::exp2(o);
  return o + deep.pull * std::log2(std::max(1.0, std::round(f / deep.hz)) * deep.hz / f);
}

// ---- The orchestra's tones: single notes that pajupilli's own models have played (tones.py), held ones with a loop and struck ones,
// each played back at another speed for the note that is wanted.
enum Player0 { kStrings, kHorn, kBassoon, kClarinet, kOboe, kSax, kFluteTone, kReedOrgan, kChoir, kTrumpet, kTuba, kTrombone, kVibraphone, kMarimba, kXylophone, kGlockenspiel, kCelesta, kHarp, kKalimba, kBells,
               kCastanets, kWoodblock, kAah, kEeh, kUuh, kOoh, kIih, kYyh, kPizzicato, kMusicBox, kCello, kPiccolo, kAltoFlute, kBassFlute, kTimpani, kCymbals, kBassDrum, kSection, kPlayers };  // (kSection: the strings as one voice, on the notes of kStrings)
bool holds(int w) { return w <= kTrombone || (w >= kAah && w <= kYyh); }  // (the others are struck)
uint8_t gPlays[kPlayers] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};  // (who is on: not the trombone, and the singers when chosen)
struct Tone {
  int who = 0, len = 0, head = 0;  // (head: where the loop starts, 0 with none)
  bool straight = false;  // (without vibrato: for a last chord)
  bool bright = false;  // (by the bridge, with hard mallets, blown hard)
  double hz = 0, fs = 24000;
  float over[kHeard] = {};  // (its overtones' levels, the strongest 1)
  std::vector<float> x;  // (and three more samples, for the interpolation)
  double energy = 0;  // (its power summed over its first second, s; 0: not asked yet)
  double inIt() {
    if (energy <= 0) for (int i = 0; i < std::min(len, int(fs)); ++i) energy += double(x[size_t(i)]) * x[size_t(i)] / fs;
    return std::max(energy, 1e-6);
  }
};
std::vector<uint8_t> gPacked;
std::vector<Tone> gTones;
void unpackTones() {
  gTones.clear();
  const uint8_t* p = gPacked.data();
  const size_t size = gPacked.size();
  uint32_t head[2] = {};
  if (size < 8) return;
  std::memcpy(head, p, 8);
  if (head[0] != 0x324E4F54 || size < 8 + 20 * size_t(head[1])) return;
  size_t at = 8 + 20 * size_t(head[1]);
  for (uint32_t i = 0; i < head[1]; ++i) {
    uint32_t row[3];
    float hz[2];
    std::memcpy(row, p + 8 + 20 * i, 12), std::memcpy(hz, p + 20 + 20 * i, 8);
    const size_t blocks = row[1];
    if (at + 33 * blocks > size || !blocks || (row[0] & 255) >= kPlayers) break;
    Tone t;
    t.who = int(row[0] & 255), t.bright = row[0] >> 8 & 1, t.straight = row[0] >> 9 & 1, t.len = int(32 * blocks), t.head = int(row[2]), t.hz = hz[0], t.fs = hz[1], t.x.resize(32 * blocks + 4);
    for (size_t b = 0; b < blocks; ++b) {
      const float g = float(std::pow(10.0, -0.025 * p[at + b]) / 127);
      for (size_t k = 0; k < 32; ++k) t.x[32 * b + k] = g * float(int8_t(p[at + blocks + 32 * b + k]));
    }
    for (int k = 0; k < 4; ++k) t.x[size_t(t.len + k)] = t.head ? t.x[size_t(t.head + k)] : 0;
    if (holds(t.who) && t.hz > 0) {
      const int n = std::min(8192, t.len - t.head);
      float most = 1e-9f;
      for (int k = 0; k < kHeard; ++k) {
        const double w = 2 * M_PI * (k + 1) * t.hz / t.fs, c = std::cos(w), sn = std::sin(w), hc = std::cos(2 * M_PI / n), hs = std::sin(2 * M_PI / n);
        if (w > 3) break;
        double re = 1, im = 0, a = 1, b = 0, x = 0, y = 0;
        for (int i = 0; i < n; ++i) {
          const double v = (1 - a) * t.x[size_t(t.head + i)], q = re * c - im * sn, u = a * hc - b * hs;
          x += v * re, y += v * im, im = re * sn + im * c, re = q, b = a * hs + b * hc, a = u;
        }
        most = std::max(most, t.over[k] = float(std::hypot(x, y)));
      }
      for (float& o : t.over) o /= most;
    }
    gTones.push_back(std::move(t)), at += 33 * blocks;
  }
  gPacked = {};
}
inline float between(const float* x, float f) {  // (a cubic through four samples: from x[1] to x[2])
  return x[1] + 0.5f * f * (x[2] - x[0] + f * (2 * x[0] - 5 * x[1] + 4 * x[2] - x[3] + f * (3 * (x[1] - x[2]) + x[3] - x[0])));
}
bool gStraight = false;  // (the last chord: without vibrato, where there are such notes)
const Tone* toneFor(int who, double hz, bool bright, double* away) {  // (the instrument's nearest note, played bright if it has such, and how far, in octaves)
  const Tone *best = nullptr, *clean = nullptr;
  double far = 9, farClean = 9;
  if (gPlays[who] && gStraight)
    for (const Tone& t : gTones) if (t.who == who && t.straight) if (const double o = std::fabs(std::log2(hz / t.hz)); o < far) far = o, best = &t;
  if (best) { *away = far; return best; }
  if (gPlays[who])
    for (const Tone& t : gTones)
      if (t.who == who && t.hz > 0 && !t.straight) {
        const double o = std::fabs(std::log2(hz / t.hz));
        if (t.bright == bright && o < far) far = o, best = &t;
        if (!t.bright && o < farClean) farClean = o, clean = &t;
      }
  if (!best || far > farClean + 0.25) best = clean, far = farClean;
  *away = far;
  return best;
}
// Crescendo and decrescendo: -1 (soft) .. 1 (loud), from one turning point to the next along a line without corners.
struct Hairpin {
  double from = -0.3, to = -0.3, v = -0.3, t = 0, lasts = 0;
  bool step(Rng& r) {  // (once a block; true: a turning point, the next line begins)
    const bool turn = (t += kDt) >= lasts;
    if (turn) {
      from = v = to, t = 0;
      to = from > 0 ? -0.35 - 0.65 * r.unit() : 0.3 + 0.7 * r.unit();
      lasts = (to > from ? 3.5 : 4.5) + 5.5 * r.unit();
    }
    const double u = t / lasts;
    v = from + (to - from) * u * u * (3 - 2 * u);
    return turn;
  }
};
constexpr double kSwellDb = 5.5, kSwellEven = 1.2;  // (dB at the ends; taken off, so that the mean power stays)

struct Desk { float dark = 0; const Tone* tone = nullptr; double at = 0, sway = 0, wait = 0, cents = 0, turn = 0, rate = 5.3; float l = 0, r = 0; };  // (one instrument or section on a held note)

// ---- The pad: up to 24 partials, each a pair of rotating phasors a little apart, with its own slow life (a 1/f prior for the levels)
struct Pad {
  bool on = false, held = false;
  Note note;
  int id = 0;
  double age = 0, stays = 20, env = 0, env1 = 0, attack = 3, release = 5, drift = 0, side = 0;
  double place[kPartials] = {-1};  // (its partials' places, octaves over the ground: they slide, too, when the scale changes)
  double sweep = 0;  // (the electronic filter's turn)
  Desk desks[2];  // (the orchestra's: two of its players on this note)
  float bowLp[2] = {}, bowLp2[2] = {}, deskGain[2] = {}, deskWas[2] = {};
  alignas(64) float re[2 * kPartials], im[2 * kPartials], amp[2 * kPartials], life[kPartials], life2[kPartials];
  double bp1 = 0, bp2 = 0, breath = 0;
};

// The long room: 16 delay lines through a Hadamard matrix, the lows ringing longer than the highs, four lines slowly moving.
struct LongRoom {
  static constexpr int kN = 16;
  static constexpr int kLen[kN] = {1433, 1601, 1867, 2053, 2251, 2399, 2617, 2797, 3083, 3343, 3581, 3907, 4219, 4603, 5003, 5381};
  std::vector<float> d[kN];
  int p[kN] = {};
  float lp[kN] = {}, gl[kN] = {}, gh[kN] = {}, in = 0.3f, hp[2] = {};
  double turn = 0, t60 = -1;
  LongRoom() { for (int i = 0; i < kN; ++i) d[i].assign(size_t(kLen[i]), 0.0f); }
  void size(double space) {
    const double t = 1.5 * std::pow(10.0, space);  // (1.5 .. 15 s in the lows)
    if (std::fabs(t - t60) < 1e-3) return;
    t60 = t;
    for (int i = 0; i < kN; ++i) gl[i] = float(std::pow(10.0, -3 * kLen[i] / (t * kFs))), gh[i] = float(std::pow(10.0, -3 * kLen[i] / (0.32 * t * kFs)));
    in = float(std::sqrt(1 - std::pow(10.0, -6 * 3000 / (t * kFs))));
  }
  void block(const float* x, float* out, int n) {  // (x: left n, right kBlock on; adds to out alike)
    float shift[4];
    turn += kDt;
    for (int i = 0; i < 4; ++i) shift[i] = float(9 + 8 * std::sin(2 * M_PI * turn * (0.07 + 0.031 * i) + i));
    for (int s = 0; s < n; ++s) {
      float v[kN], a[2] = {x[s], x[kBlock + s]};
      for (int c = 0; c < 2; ++c) hp[c] += 0.006f * (a[c] - hp[c]), a[c] = (a[c] - hp[c]) * in;
      for (int i = 0; i < kN; ++i) {
        float y = d[i][size_t(p[i])];
        if (i < 4) {
          const int whole = int(shift[i]);
          const float f = shift[i] - float(whole);
          const int q = (p[i] + whole) % kLen[i], r = q + 1 == kLen[i] ? 0 : q + 1;
          y = d[i][size_t(q)] * (1 - f) + d[i][size_t(r)] * f;
        }
        lp[i] += 0.28f * (y - lp[i]);
        v[i] = gl[i] * lp[i] + gh[i] * (y - lp[i]);
      }
      out[s] += 0.35f * (v[0] - v[2] + v[4] - v[6] + v[8] - v[10] + v[12] - v[14]);
      out[kBlock + s] += 0.35f * (v[1] - v[3] + v[5] - v[7] + v[9] - v[11] + v[13] - v[15]);
      for (int h = 1; h < kN; h *= 2)
        for (int i = 0; i < kN; i += 2 * h)
          for (int j = i; j < i + h; ++j) { const float b = v[j], c = v[j + h]; v[j] = b + c, v[j + h] = b - c; }
      for (int i = 0; i < kN; ++i) {
        d[i][size_t(p[i])] = a[i & 1] + 0.25f * v[i];
        if (++p[i] == kLen[i]) p[i] = 0;
      }
    }
  }
};

// The picture's room: what follows the light of a picture (GUIDANCE.md: side, height, spread) sounds from a place in one of pajupilli's own rooms
// (src/room.h), a hall 23 x 19 x 9 m with its reflections off every surface: on a round screen, 4.5 m from its two microphones and 65 degrees to
// either side, from the floor nearly to the ceiling. High up the direct sound comes from further away and the ceiling's reflection right after
// it, low down the floor's, which the audience takes. The grains and the struck notes each keep one of the fixed places (one, not shares of two: no comb filter); the
// pads, the strings and the piccolo move.
struct Screen {
  static constexpr int kMovers = 5, kAcross = 5, kUp = 3, kSources = kMovers + kAcross * kUp;
  static constexpr double kAway = 4.5, kTurn = 65 * M_PI / 180, kLow = 0.4, kTop = 7.5, kStage = 1.2, kFastest = 2;  // (m; radians; m, the source's height in Room; m/s: 10 cents of Doppler shift)
  static constexpr double kSeat[kMovers][2] = {{-0.75, 0.35}, {0.25, -0.35}, {-0.25, -0.8}, {0.75, 0.8}, {0, 0}};  // (where the movers sit in the light's spread; the last: its middle)
  RoomSpec spec = hall();
  pajupilli::Room room{spec, places(), kFs};
  alignas(64) float in[kSources][kBlock] = {};
  alignas(64) float back[kSources][kBlock] = {};
  double at[kMovers][2] = {}, side = 0.5, height = 0.5, spread = 0.3;
  bool settled = false;
  // (kWet: the reflections' and the field's power, of what the hall gives: a long tone's own reflections, as loud as its direct sound, took its
  // direction away under 1 kHz, where most of the music is. kInto: as loud, then, as a pair of channels at its usual place)
  static constexpr double kWet = 0.3;
  static constexpr float kInto = 1.2f;
  static std::vector<double> places() {
    std::vector<double> x(kSources, 0.0);
    for (int i = 0; i < kAcross * kUp; ++i) x[size_t(kMovers + i)] = kAway * std::sin(turnOf(i));
    return x;
  }
  static RoomSpec hall() { RoomSpec s{"screen", 4000, 0.8, kAway}; s.wetRatio = kWet; return s; }
  static double turnOf(int i) { return kTurn * (2.0 * (i % kAcross) / (kAcross - 1) - 1); }
  static double up(double height) { return kLow + (kTop - kLow) * height - kStage; }
  Screen() {
    for (int i = 0; i < kSources; ++i) {
      const int k = i - kMovers;
      const float o[3] = {0, k < 0 ? 0.0f : float(kAway * (1 - std::cos(turnOf(k)))), float(k < 0 ? up(0.5) : up(double(k / kAcross) / (kUp - 1)))};
      room.setFar(i, true), room.setParts(i, 1, o);
      if (i < kMovers) at[i][1] = o[2];
    }
  }
  static constexpr double kLong = 0.5;  // (the long room's share beside this one's)
  // What the audience on the floor leaves for the long room (it takes 0.8 of what goes straight there), as an amplitude, 1 half way up.
  static double kept(double height) {
    auto left = [](double h) { const double z = up(h) + kStage; return 1 - 0.8 * 0.5 * (1 - z / std::sqrt(z * z + 142)); };
    return kLong * std::sqrt(left(height) / left(0.5));
  }
  void aim(double x, double h, double wide) {  // (0 .. 1 each; every block)
    side = std::clamp(x, 0.0, 1.0), height = std::clamp(h, 0.0, 1.0), spread = std::clamp(wide, 0.0, 1.0);
    for (int i = 0; i < kMovers; ++i) {
      const double to[2] = {kAway * kTurn * (2 * std::clamp(side + 0.5 * spread * kSeat[i][0], 0.0, 1.0) - 1), up(std::clamp(height + 0.5 * spread * kSeat[i][1], 0.0, 1.0))};
      double go[2], far = 0;
      for (int k = 0; k < 2; ++k) go[k] = (to[k] - at[i][k]) * (settled ? kDt / 0.4 : 1), far += go[k] * go[k];
      const double most = settled && far > 0 ? std::min(1.0, kFastest * kDt / std::sqrt(far)) : 1;
      if (far < 1e-10) continue;
      for (int k = 0; k < 2; ++k) at[i][k] += most * go[k];
      const double turn = at[i][0] / kAway;  // (at: m along the arc, and up)
      const float o[3] = {float(kAway * std::sin(turn)), float(kAway * (1 - std::cos(turn))), float(at[i][1])};
      room.moveParts(i, o);
    }
    settled = true;
    std::memset(in, 0, sizeof in);
  }
  int place(Rng& r, double* x, double* h) const {  // (somewhere in the light: a fixed place, the nearer ones the more often)
    *x = std::clamp(side + 0.5 * spread * r.sym(), 0.0, 1.0), *h = std::clamp(height + 0.5 * spread * r.sym(), 0.0, 1.0);
    const int i = std::min(kAcross - 1, int(*x * (kAcross - 1) + r.unit())), j = std::min(kUp - 1, int(*h * (kUp - 1) + r.unit()));
    return kMovers + j * kAcross + i;
  }
  void block(float* out, int n) {
    const float *src[kSources];
    float *ear[kSources], gain[kSources];
    for (int i = 0; i < kSources; ++i) src[i] = in[i], ear[i] = back[i], gain[i] = 1;
    room.setPartSignals(src);
    room.process(src, n, ear, out, out + kBlock, gain);
  }
};

// ---- The grains
constexpr int kTakeLen = 105600, kTakes = 4, kGrainsMost = 72;
struct Take {  // (2.2 s of one note; soft: under 5 kHz, for playing it more than an octave up)
  std::vector<float> x, soft;
  int len = 0, users = 0, made = 0;
  double hz = 0;
  bool ready = false;
};
struct Recorder {  // (what one kind of voice has just played)
  Take takes[kTakes];
  int into = -1, many = 0;
  double hz = 0;
  Recorder() { for (Take& t : takes) t.x.assign(size_t(kTakeLen) + 4, 0.0f), t.soft = t.x; }
  void hear(const float* y, int n, double pitch, bool on) {
    if (into >= 0 && (!on || pitch != hz || takes[into].len + n > kTakeLen)) finish();
    if (!on) return;
    if (into < 0) {
      if (pitch == hz) return;  // (once a note)
      for (int k = 0; k < kTakes; ++k)  // (the oldest that no grain is reading)
        if (!takes[k].users && (into < 0 || takes[k].made < takes[into].made)) into = k;
      if (into < 0) return;
      hz = pitch, takes[into].ready = false, takes[into].len = 0, takes[into].made = ++many;
    }
    std::copy(y, y + n, takes[into].x.begin() + takes[into].len), takes[into].len += n;
  }
  void finish() {
    Take& t = takes[into];
    into = -1;
    if (t.len < 24000) return;
    double e = 1e-12;
    for (int i = 0; i < t.len; ++i) e += double(t.x[size_t(i)]) * t.x[size_t(i)];
    const float g = float(0.1 / std::sqrt(e / t.len));
    float a = 0, b = 0, c = 0;
    for (int i = 0; i < t.len; ++i) { const float v = t.x[size_t(i)] *= g; a += 0.42f * (v - a), b += 0.42f * (a - b), c += 0.42f * (b - c), t.soft[size_t(i)] = c; }
    t.hz = hz, t.ready = t.hz > 0 && g < 1e4f;
  }
};
struct Strike { const Tone* tone = nullptr; double at = 0, ratio = 1; float l = 0, r = 0, lp = 0, soft = 1; int node = -1; float direct = 0, own = 0; };  // (node: its place on the picture's screen; own: its level, whatever the grains' is)
struct Mallets { int who = kVibraphone, left = 0, way = 1; double wait = 1, apart = 0.3, hz = 400, force = 0, stay = 0; };  // (one player: a figure, a rest, the next figure on what comes to hand)

// A grain's window is the ear's own shape in time: a Gaussian that rises five times faster than it falls (the owner, 2026-12-26). Its sound
// is a sine alone (a Gabor function with that window), or a piece of what has just been played, or of one of the orchestra's tones.
constexpr double kFall = 5, kReach = 3.7;  // (the fall's width over the rise's; how many widths of each are played: to -59 dB)
struct Grain {
  bool on = false;
  const float *x = nullptr, *soft = nullptr;  // (none: the sine)
  int* users = nullptr;
  double at = 0, ratio = 1, re = 0, im = 0, c = 1, s = 0;  // (the place read; the sine's phasor and its turn a sample)
  float own = 0;  // (its level, whatever the grains' is)
  double w = 0, up = 1, bend = 1, fall = 1, fallBend = 1;  // (the window, its ratio from sample to sample, and that ratio's own)
  int age = 0, top = 1, len = 1, node = -1;  // (node: its place on the picture's screen, direct its level there)
  float l = 0, r = 0, direct = 0;
  void shape(double rise) {  // (rise: samples, the rising side's standard deviation)
    top = int(std::ceil(kReach * rise)), len = top + int(std::ceil(kReach * kFall * rise));
    const double a = 1 / (rise * rise), b = a / (kFall * kFall);
    w = std::exp(-0.5 * a * top * top), up = std::exp(a * (top - 0.5)), bend = std::exp(-a), fall = std::exp(-0.5 * b), fallBend = std::exp(-b);
  }
  float window() {
    const float now = float(w);
    if (age == top) w = 1, up = fall, bend = fallBend;
    w *= up, up *= bend, ++age;
    return now;
  }
};

// The synthesizer's lead and bass: 20 partials on the scale's steps as the pads' are, gliding from note to note, the brightness opening
// with each note and closing again (a filter's envelope, by partial).
struct Synth {
  static constexpr int kN = 48;
  bool sweeps = false;  // (its filter goes up and down by itself, with a resonance: a voice of its own)
  double swept = 0;
  double place[kN] = {}, phase[kN] = {}, hz = 0, env = 0, open = 0, now = 0;
  float amp[kN] = {};
  bool on = false;
  bool fresh = true;
  void begin(double f) { if (env < 0.01) now = f, fresh = true; hz = f, on = true, open = 1; }
  void end() { on = false; }
  bool sounds() const { return on || env > 1e-4; }
  void add(float* out, int n, double steps, double spectral, double bright, double bend, double gain, const Deep& deep) {
    env += ((on ? 1.0 : 0.0) - env) * kDt / (on ? 0.09 : 0.45), open += (0.3 - open) * kDt / 0.7;
    now *= std::pow(hz / now, std::min(1.0, kDt / 0.05));
    const int many = sweeps ? kN : 20;
    if (sweeps) swept += kDt / 9, swept -= std::floor(swept);
    const double u = 0.5 - 0.5 * std::cos(2 * M_PI * swept), top = sweeps ? now * std::exp2(0.7 + (3.6 + 1.6 * bright) * u) : now * std::exp2(1 + (1.5 + 2.5 * bright) * open);  // (the filter's corner)
    const double slide = fresh ? 1 : kDt / 0.8;
    fresh = false;
    for (int k = 0; k < (env > 1e-4 ? kN : many); ++k) {
      if (k >= many && amp[k] == 0) continue;
      const double f = now * bend * std::exp2(place[k] += (partialOctaves(k + 1, steps, spectral, now, deep) - place[k]) * slide), x = f / top;
      const float a = float(f > 12000 ? 0 : gain * env / ((k + 1) * std::sqrt(1 + x * x * x * x)) * ((k & 1) ? 0.55 : 1) * (!sweeps ? 1 : k >= many ? 0 : 1 + 2.4 * std::exp(-std::log2(x) * std::log2(x) / 0.09)) * (k >= many ? 0 : 1)), da = (a - amp[k]) / float(n);
      const double w = f / kFs;
      double p = phase[k];
      float g = amp[k];
      for (int s = 0; s < n; ++s) p += w, g += da, out[s] += g * float(std::sin(2 * M_PI * p));
      phase[k] = p - std::floor(p), amp[k] = a;
    }
  }
};

// pajupilli's own pad synthesizers (General MIDI 89..96, src/lead.cc: circuits, a phaser, pipes, formants), live, one note each. At most
// kWiresMost sound at once: each costs 2 .. 8 % of a processor. A slow hand keeps them equally loud (their keys and patches differ by 20 dB).
constexpr int kWires = 8, kWiresMost = 4;
struct WirePad {
  std::unique_ptr<Lead> model;
  std::unique_ptr<LeadPlayer> player;
  int pad = -1, key = 60;  // (the pad's place whose note it plays)
  double even = 1, loud = 0.01, rest = 0;
};
constexpr const char* kWireNames[kWires] = {"pad-new-age", "pad-warm", "pad-polysynth", "pad-choir", "pad-bowed", "pad-metallic", "pad-halo", "pad-sweep"};
constexpr double kWireDb[kWires] = {-30, -29.8, -31.5, -20, -26, -40, -26.5, -28};  // (as they come out, a key held at velocity 80)

// A line of recorded notes (the cello beside the contrabass, the piccolo, the alto flute): single notes that pajupilli's instrument has played (a loop each), joined into lines, two bows crossing at each new note.
struct Line {
  struct Bow { const Tone* tone = nullptr; double at = 0, env1 = 0, env = 0; float dark = 0; } bows[2];
  Note note;
  int now = 0, left = 0;  // (left: notes of the phrase)
  bool on = false;
  double age = 0, stays = 3, rest = 5, quick = 1, level = 0, turn = 0, sway = 0, way = 1, tremble = 1;
  void begin(const Note& n, const Tone* t) {
    now ^= 1, bows[now] = Bow(), bows[now].tone = t, note = n, on = true, age = 0;
  }
  void end() { on = false; }
  bool sounds() const { return on || level > 1e-3; }
  void render(float* y, int n, double shake, double loud, double bright, Rng& r) {
    note.slide();
    sway += -sway * kDt / 0.6 + std::sqrt(2 * kDt / 0.6) * r.sym() * 1.732;
    turn += kDt * 5.4 * tremble * (1 + 0.04 * sway), turn -= std::floor(turn);
    const double grown = std::clamp((age - 0.25) / 0.9, 0.0, 1.0), bend = std::exp2((22 * shake * grown * grown * (3 - 2 * grown) * std::sin(2 * M_PI * turn) + 1.2 * sway) / 1200);
    const float open = float(1 - std::exp(-2 * M_PI * std::min(16000.0, (1300 + 2.5 * note.hz) * std::exp2(3 * bright + 1.3 * loud)) / kFs));
    const double gain = std::pow(10.0, (kSwellDb * loud - kSwellEven) / 20);
    std::fill(y, y + n, 0.0f);
    for (Bow& b : bows) {
      if (!b.tone) continue;
      const bool here = on && &b == &bows[now];
      const double tau = (here ? 0.05 : 0.09) * quick, was = b.env;
      b.env1 += ((here ? gain : 0) - b.env1) * kDt / tau, b.env += (b.env1 - b.env) * kDt / tau;
      if (!here && b.env < 1e-4) { b.tone = nullptr; continue; }
      const double end = b.tone->len - 1, back = b.tone->len - b.tone->head;
      if (here) step[&b - bows] = note.hz;
      const double go = step[&b - bows] / b.tone->hz * (b.tone->fs / kFs) * bend;
      for (int s = 0; s < n; ++s) {
        const int k = int(b.at);
        b.dark += open * (between(&b.tone->x[size_t(k)], float(b.at - k)) - b.dark);
        y[s] += float(was + (b.env - was) * s / n) * b.dark;
        if ((b.at += go) >= end - 1) b.at -= back;
      }
    }
    age += n / kFs, level += ((on ? 1 : 0) - level) * n / kFs / (on ? 0.15 : 0.3);
  }
  double step[2] = {110, 110};
};

// One of pajupilli's players at any pitch: the nearest key, played back at the ratio that is left (within half a semitone).
struct Player1 {
  Performer* who = nullptr;
  float ring[kBlock + 4] = {};
  double at = kBlock, ratio = 1, want = 1;
  int key = -1;
  Note note;
  double level = 0, age = 0, stays = 0, rest = 3;  // level: as seen in the picture
  bool on = false;
  Line line;  // (a relative of the instrument, from recorded notes: a flute's piccolo or alto)
  int relative = 0;  // (who, 0: itself)
  Synth synth;  // (its electronic double, for a note at a time)
  bool electric = false, down = false;  // (the note now is the double's; the player's key is down)
  void release(int k) { if (down) who->noteOff(k); down = false; }
  bool legato = false;  // (the contrabass: from note to note in one bow)
  // the vibrato: coming in some time after the note's start, its rate and width never quite even
  double turn = 0, slow = 1, late = 0, swing = 0, bend = 1;
  double vibrato(double depth, Rng& r) {  // (-1 .. 1 x the depth now; once a block)
    swing += -swing * kDt / 0.7 + std::sqrt(2 * kDt / 0.7) * r.sym() * 1.732;
    turn += kDt * 5.1 * (0.94 + 0.12 * late) * (1 + 0.035 * swing);
    turn -= std::floor(turn);
    return depth * slow * (1 + 0.15 * swing) * grown();
  }
  double grown() const { const double u = std::clamp((age - 0.3 - 0.5 * late) / 0.9, 0.0, 1.0); return on && wait <= 0 ? u * u * (3 - 2 * u) : 0; }
  void begin(const Note& n, int velocity, int lo, int hi, double chance = 0.5, bool byWire = false, const Tone* tone = nullptr) {
    const int old = on ? key : -1;
    const double m = 69 + 12 * std::log2(n.hz / 440);
    key = std::clamp(int(std::lround(m)), lo, hi);
    if (legato && (key == 28 || key == 33 || key == 38 || key == 43)) ++key;  // (an open string cannot be shaken: the next key, played back lower)
    want = std::exp2((m - key) / 12 - (legato ? 6 / 1200.0 : 0));  // (the contrabass model stands 5 .. 9 cents sharp)
    if (level < 0.01) ratio = want;
    note = n, age = 0, moved *= 0.5;
    slow = 0.8 + 0.4 * chance, late = chance;
    electric = byWire;
    if (tone && !byWire) { release(old), wait = 0, synth.end(), line.begin(n, tone), line.tremble = 0.93 + 0.14 * chance, on = true; return; }
    line.end();
    if (byWire) { release(old), wait = 0, synth.begin(n.hz), on = true; return; }
    synth.end();
    if (down && legato) { if (old != key) who->noteOn(key, velocity), who->noteOff(old); }
    else if (down || wait > 0) { release(old), wait = 0.16, soon = velocity; }  // (a breath between: the keys moved at once clicked)
    else who->noteOn(key, velocity), down = true;
    on = true;
  }
  void follow() {  // (its note slides)
  if (!note.slide()) return;
    want = std::exp2((69 + 12 * std::log2(note.hz / 440) - key) / 12 - (legato ? 6 / 1200.0 : 0)), synth.hz = line.note.hz = note.hz;
  }
  // The contrabass player's ear: a bow that leans on the string flattens it, now and then by 17 cents; heard, the finger goes after it.
  double earTurn = 0, ear[4] = {}, earWas = 0, sharp = 0, moved = 0;  // (the second harmonic, turned down to 0 Hz; cents: heard, corrected)
  void listen(const float* y, int n) {
    const double w = 2 * M_PI * 2 * note.hz / kFs, a = 2 * M_PI * 5 / kFs;
    for (int s = 0; s < n; ++s) {
      const double c = std::cos(earTurn), i = std::sin(earTurn);
      earTurn += w, ear[0] += a * (y[s] * c - ear[0]), ear[1] += a * (-y[s] * i - ear[1]), ear[2] += a * (ear[0] - ear[2]), ear[3] += a * (ear[1] - ear[3]);
    }
    earTurn = std::fmod(earTurn, 2 * M_PI);
    const double now = std::atan2(ear[3], ear[2]);
    double d = now - earWas;
    d -= 2 * M_PI * std::round(d / (2 * M_PI)), earWas = now;
    if (!on || electric || line.on || note.slid < 1 || age < 0.35) { sharp = 0; return; }
    const double cents = 1731.2 * d / (2 * M_PI * n / kFs) / (2 * note.hz);
    if (std::fabs(cents) > 35) { sharp *= 0.9; return; }  // (the bow turns: no pitch to go by)
    sharp += (cents - sharp) * n / kFs / 0.25, moved = std::clamp(moved - sharp * n / kFs / 0.9, -25.0, 25.0);
  }
  int soon = 0;  // (the velocity of the note after the breath, `wait` s from now)
  double wait = 0, quiet = 0;  // (quiet: s since its key went up; rung out, the model rests)
  void end() { release(key), synth.end(), line.end(), on = false, wait = 0; }
  void render(float* out, int n) {
    if (wait > 0 && (wait -= n / kFs) <= 0) who->noteOn(key, soon), down = true;
    const double aim = want * bend * (legato ? std::exp2(moved / 1200) : 1);
    for (int i = 0; i < n; ++i) {
      if (wait <= 0) ratio += 0.0007 * (aim - ratio);  // (30 ms; not while the last note rings out)
      while (at >= kBlock) { std::copy(ring + kBlock, ring + kBlock + 4, ring); if (down || quiet < 2.5) who->render(ring + 4, kBlock); else std::fill(ring + 4, ring + 4 + kBlock, 0.0f); at -= kBlock; }
      const int k = int(at);
      const float f = float(at - k), a = ring[k], b = ring[k + 1], c = ring[k + 2], e = ring[k + 3];
      out[i] = b + 0.5f * f * (c - a + f * (2 * a - 5 * b + 4 * c - e + f * (3 * (b - c) + e - a)));
      at += ratio;
    }
    if (legato) listen(out, n);
    quiet = down ? 0 : quiet + n / kFs;
    age += n / kFs;
    level += (on ? 1 - level : -level) * n / kFs / (on ? 0.15 : 0.3);
  }
};

// The contrabass by the bridge: the model's string has its overtones, but dark ones, and its bow set down right at the bridge does not
// speak; so the bow goes only part of the way, and what the light bow there brings out is drawn out here: the ground thinner, and
// single overtones of the string's own sound (its 5th .. 19th), each found by a narrow filter, coming and going one after another.
struct BridgeBow {
  static constexpr int kN = 5;
  struct Tone { int k = 5; double amp = 0, to = 0, left = 0, lo = 0, band = 0, e = 0, gain = 0; } t[kN];
  double whole = 0;
  void render(float* y, int n, double hz, double how, Rng& r) {
    if (how < 1e-3 || hz <= 0) return;
    double f[kN], g[kN], power = 0;
    for (int s = 0; s < n; ++s) power += double(y[s]) * y[s] / n;
    whole += (power - whole) * kDt / 0.08;
    for (int i = 0; i < kN; ++i) {
      Tone& q = t[i];
      if ((q.left -= kDt) < 0) {
        if (q.to > 0) q.to = 0, q.left = 0.35;  // (gone first, then another)
        else q.k = 5 + int(14.99 * r.unit() * (0.5 + 0.5 * r.unit())), q.to = 0.35 + 0.65 * r.unit(), q.left = 0.4 + 1.6 * r.unit(), q.e = 0.1 * whole;
      }
      q.amp += (q.to - q.amp) * kDt / 0.12;
      f[i] = 2 * std::sin(M_PI * std::min(5000.0, q.k * hz) / kFs);
      // (its level brought to a share of the whole's, less for the higher; at most 40 dB up)
      g[i] = q.amp * 0.85 * std::pow(5.0 / q.k, 0.35) * std::sqrt(whole / (q.e + 1e-4 * whole + 1e-14));
    }
    for (int s = 0; s < n; ++s) {
      const double x = y[s];
      double sum = 0;
      for (int i = 0; i < kN; ++i) {
        Tone& q = t[i];
        q.lo += f[i] * q.band, q.band += f[i] * (0.4 / q.k * (x - q.band) - q.lo);  // (0.4 of the pitch wide)
        q.e += (q.band * q.band - q.e) * 0.0004, sum += (q.gain += (g[i] - q.gain) * 0.004) * q.band;
      }
      y[s] = float(x * (1 - 0.5 * how) + how * sum);
    }
  }
};

struct Engine {
  Rng dice, noise, life;  // (what it chooses; the breath; the partials' own ways)
  Flute fluteModel{fluteInstrument()};
  BassModel bassModel{contrabassInstrument()};
  Player flutist{fluteModel};
  BowPlayer bassist{bassModel};
  Player1 flute, bass;
  Pad pads[kPads];
  Recorder heard[3];
  Grain grains[kGrainsMost];
  double nextGrain = 0, grainLevel = 0;
  int padKept = 0;  // (the pad the grains are cut from: its id)
  Rng dust;  // (the grains' own chance)
  WirePad wires[kWires];
  double since = 0;  // (s since the composition ended)
  LongRoom room;
  bool playing = false, solo = false;  // (solo: one instrument alone and no room, for check.mjs)
  double fade = 0, now = 0, gain = 1, loud = 0.01;
  int ids = 0;
  // the harmony
  double anchor = 110, tension = 0.3, wish = 0.3, wave = 0, wave1 = 0, nextEvent = 0.1, stepsNow = 8.19;
  float heardPad[kHeard] = {};
  static constexpr int kRing = 128, kChord = 5;
  float ringOf[kRing] = {};
  int ringAt = 0, ringFull = 0, pairAt = 0;
  double chordHz[kChord] = {}, chordSum = 0;
  static constexpr int kIntervals = 48, kPitches = 240;
  float usedInterval[kIntervals] = {}, usedPitch[kPitches] = {};
  // a search for the next note, one candidate a block
  struct Search { bool on = false; int kind = kPad, leaves = -1, at = 0, n = 0; double hz[64], lean[64]; int step[64], bestStep = 0; double best = -1e9, bestHz = 0, bestTension = 0, last = 0; } search;
  int phrase = 0;
  double fluteLast = 0;
  // the boredom and the travel
  double bored = 0, usual[kPlaces] = {}, from[kPlaces] = {}, to[kPlaces] = {}, gone = 1, lasts = 1, before[kPlaces] = {};
  bool retuned = true, arrived = true;
  // the progression
  int tuning = 0, key = 0, chordAt = 0, root = 0, kind = 0;
  double chordLeft = 0;
  bool bassTurn = false, fluteTurn = false;
  uint8_t tone[1024] = {};  // by step + 512: 1 a note of the chord, 2 its root, 3 its third or seventh
  // the bloom's rise and fall, and a glide to a preset
  bool arc = false;
  int stage = 0;  // 0 the contrabass alone, 1 rising, 2 all, 3 falling
  double stageAt = 0, stageLasts = 6, stageFrom = 0, stageTo = 0;
  double goFrom[kParams] = {}, goTo[kParams] = {}, goAt = 1, goLasts = 1;
  uint8_t going[kParams] = {};
  std::vector<std::vector<double>> trail;
  int places = 1;

  explicit Engine(uint64_t seed) {
    std::copy(gParam, gParam + kParams, gNow);
    Rng root(seed);  // (one seed from outside; each stream's own drawn from it)
    dice.reseed(root.next()), noise.reseed(root.next()), life.reseed(root.next()), dust.reseed(root.next());
    for (int i = 0; i < kWires; ++i)
      for (int k = 0; k < kNumLeads; ++k)
        if (!std::strcmp(kLeads[k].name, kWireNames[i])) {
          WirePad& w = wires[i];
          w.model.reset(new Lead(kLeads[k])), w.player.reset(new LeadPlayer(*w.model));
          w.model->seed(unsigned(root.next() >> 33)), w.player->seed(unsigned(root.next() >> 33)), w.even = std::pow(10.0, (-20 - kWireDb[i]) / 20);
        }
    swells.reseed(root.next()), bowing.reseed(root.next()), skins.reseed(root.next()), rosin.reseed(root.next()), chirps.reseed(root.next());
    for (Hairpin& h : ownSwell) h.to = 0.9 * swells.sym(), h.step(swells), h.t = h.lasts * swells.unit();  // (each somewhere in its own)
    flutist.setCalibration(fluteCalibration());
    flutist.seed(unsigned(root.next() >> 33)), bassist.seed(unsigned(root.next() >> 33));
    eye.reseed(root.next()), stairs.reseed(root.next());  // (after all the others: they are as they were without a picture)
    std::fill(guideLines[kSide], guideLines[kSide] + 3 * (kGuideGrid + 1), -1.0f);
    flutist.setTuning(0);
    flutist.direct(Cue{});  // (its own small vibrato off: Player1::vibrato has it)
    bass.legato = true;
    flutist.setDynamics(0.38), bassist.setDynamics(0.4);
    flute.who = &flutist, bass.who = &bassist;
    for (int k = 0; k < kPlaces; ++k) usual[k] = before[k] = unitOf(k, gParam[k]);
    trail.push_back(std::vector<double>(usual, usual + kPlaces));
    stepsNow = home = gParam[kSteps];
    anchor = 98 * std::exp2(dice.unit());
    chord();
  }
  double gNow[kParams];  // the knobs as they sound: each glides to its place (0.2 s), no steps; the tuning is for new notes only
  double P(int k) const { return gNow[k]; }
  void glide() {
    for (int k = 0; k < kParams; ++k) gNow[k] += (gParam[k] - gNow[k]) * (leaps(k) ? 1 : kDt / 0.2);
  }

  static double smooth(double x) { x = std::clamp(x, 0.0, 1.0); return x * x * (3 - 2 * x); }
  // ---- The soloist: who plays when the ensemble is silent, in the contrabass's place (it is the ensemble's ground)
  enum Solo { kSoloContrabass, kSoloCello, kSoloBassFlute, kSoloSweep, kSoloProfondo, kSolos };
  int soloist = 0, playsGround = 0, soloTone = 0;  // (the chosen one; who has the voice now)
  bool isAlone = true;
  int nextSolo() { const double z = alone(); if (z > 0.6) isAlone = true; else if (z < 0.4) isAlone = false; return isAlone && !led ? soloist : 0; }
  const Tone* soloNote(int who, double hz, double* away) {  // (its recorded note, also if it does not play in the ensemble)
    int w = who == kSoloCello ? kCello : who == kSoloBassFlute ? kBassFlute : -1;
    if (who == kSoloProfondo) {  // (one of the chosen vowels; none chosen: aah and ooh)
      int n = 0;
      for (int v = kAah; v <= kYyh; ++v) if (gPlays[v] && dice.unit() * ++n < 1) w = v;
      if (w < 0) w = dice.unit() < 0.5 ? kAah : kOoh;
    }
    if (w < 0) return nullptr;
    const uint8_t was = gPlays[w];
    gPlays[w] = 1;
    const Tone* t = toneFor(w, hz, false, away);
    gPlays[w] = was, soloTone = w;
    return t;
  }
  double alone() const { return 1 - smooth(P(kBloom) / 0.45); }  // (how much the contrabass is on its own)
  double wild() const { if (led) return led->chords[chordAt].tension > 0.9 ? 0.3 : 0; return std::clamp(P(kAdventure) * (0.35 + 0.8 * P(kBloom)) + 0.3 * smooth((P(kBloom) - 0.75) / 0.25), 0.0, 1.0); }
  Deep deep;  // (the root's, following it in 0.8 s)
  // Where a step sounds: in the scale, or, by the classic virtual pitch, drawn to the nearest harmonic of the chord's root (its 16th .. 32nd
  // in the octave), so that the notes themselves are overtones of one ground.
  static constexpr double kHarmonics[] = {16, 17, 18, 19, 20, 21, 22, 24, 26, 28, 30, 32};
  uint8_t degree[1024] = {};  // (which of the chord's tones it is)
  float just[1024] = {};  // (octaves over the root)
  double hertz(int step) const {
    const double at = step / stepsNow, v = std::max<double>(P(kVirtual), led ? pureTo : pure);
    if (v < 1e-3) return anchor * std::exp2(at);
    if (progression().n && toneOf(step) && step + 512 >= 0 && step + 512 < 1024)  // (a chord's note: the interval that it stands for; after some octaves its step is no longer the nearest)
      return anchor * std::exp2(at + v * (root / stepsNow + just[step + 512] - at));
    const double rel = at - root / stepsNow, in = rel - std::floor(rel);
    double best = 9;
    for (double h : kHarmonics) if (const double d = std::log2(h / 16) - in; std::fabs(d) < std::fabs(best)) best = d;
    return anchor * std::exp2(at + v * best);
  }
  void settle() {  // (what sounds goes to where its step is now: another root, a knob turned)
    const double ground = anchor * std::exp2(root / stepsNow), low = 27.5 * std::exp2(std::log2(ground / 27.5) - std::floor(std::log2(ground / 27.5)));
    deep.hz = low, deep.pull = P(kOvertone) * std::min(1.0, 2 * P(kElectric));
    if (++settles & 31) return;
    auto one = [&](Note& n) {
      if (n.tuning != tuning || (progression().n && !toneOf(n.step))) return;
      const double goal = hertz(n.step);
      if (std::fabs(std::log2(goal / (n.slid < 1 ? n.to : n.hz))) > 0.0004) n.from = n.hz, n.to = goal, n.slid = 0;
    };
    for (Pad& p : pads) if (p.on && p.held) one(p.note);
    if (flute.on && !solo) one(flute.note);
    if (bass.on && !solo) one(bass.note);
    if (cello.on && !solo) one(cello.note);
  }
  int settles = 0;
  double pureTo = 0, pure = 0;  // (0 .. 1: the chord's notes on harmonics of its root, whatever the scale: the landing of a composition)
  double tuned() const { return (1 - pure) * P(kSpectral) * std::min(1.0, 2 * P(kElectric)); }  // (the spectral tuning as heard: an orchestra's overtones are harmonic)
  double wired() const { return smooth((P(kElectric) - 0.25) / 0.65); }  // (how often a solo note is the synthesizer's)
  bool shaky(const Pad& p) const { for (const Desk& d : p.desks) if (d.tone && ((d.tone->who == kStrings && !d.tone->straight) || d.tone->who == kChoir || d.tone->who == kOboe || d.tone->who == kBassoon)) return true; return false; }  // (its notes were recorded with vibrato)
  int padsWanted() const { if (landed()) return 5; return int(std::lround((2 + 5 * P(kDensity)) * std::clamp((P(kBloom) - 0.1) / 0.45, 0.0, 1.0))); }
  double grainsWanted() const { if (guided()) return P(kGrains); if (landed()) return 0.5 * P(kGrains) * std::min(1.0, 4 * P(kBloom)); return P(kGrains) * smooth((P(kBloom) - 0.25) / 0.4); }

  // ---- The chord now
  const Progression* led = nullptr;  // (a composition's turn: it goes before the chosen progression)
  const Progression& progression() const { if (led) return *led; return kProgressionsOf[std::clamp(int(std::lround(gParam[kProgress])), 0, kProgressions - 1)]; }
  double chordSecs() const { if (led) return 6; const Progression& g = progression(); return 4 * std::exp2(4 * P(kChordTime)) * (g.n && !g.heard ? g.chords[std::min(chordAt, g.n - 1)].beats : 1); }
  int octaves(double o) const { return int(std::lround(stepsNow * o)); }
  void chord() {
    std::memset(tone, 0, sizeof tone);
    const Progression& g = progression();
    if (!g.n) return;
    chordAt = std::min(chordAt, g.n - 1);
    if (g.heard) listen();
    const Chord& c = g.heard ? heardChord : g.chords[chordAt];
    if (!g.heard) root = key + c.fifths * octaves(std::log2(1.5)) + c.thirds * octaves(std::log2(1.25)) + octaves(c.axis / 3.0);
    kind = c.kind;
    tones();
  }
  void tones() {  // (the chord's places in the scale)
    std::memset(tone, 0, sizeof tone);
    const Chord& c = progression().heard ? heardChord : progression().chords[chordAt];
    for (int t = 4; t >= 0; --t) {
      double near = 16;
      for (double h : kHarmonics) if (std::fabs(h - 16 * kChordTones[c.kind][t]) < std::fabs(near - 16 * kChordTones[c.kind][t])) near = h;
      for (int m = -10; m <= 10; ++m) {
        const int k = root + int(std::lround(stepsNow * (std::log2(kChordTones[c.kind][t]) + m))) + 512;
        if (k < 0 || k >= 1024) continue;
        tone[k] = t == 0 ? 2 : t == 1 || kChordTones[c.kind][t] > 1.7 ? 3 : std::max<uint8_t>(tone[k], 1);
        just[k] = float(std::log2(near / 16) + m), degree[k] = uint8_t(t);
      }
    }
  }
  // The next chord out of what is sounding: the virtual pitches (Terhardt) of all the partials heard now, the fundamentals that the ear
  // makes up for them, compete for the root; the strongest mostly wins, if it is one of the last three roots or far from them. Its kind is the one whose
  // notes are the most there already, leaning to as much tension as is wished for.
  Chord heardChord{0, 0, kMajor, 0.2};
  double rootWas[4] = {-9, -9, -9, -9}, virtualHz = 0;  // (octaves; its place in the scale's hertz)
  int rootsAt = 0;
  static double cyclic(double o) { return std::fabs(o - std::round(o)); }
  void listen() {
    Note all[kVoices + 1];
    const int m = sounding(all);
    double hz[(kVoices + 1) * kHeard], loudness[(kVoices + 1) * kHeard];
    int n = 0;
    for (int i = 0; i < m; ++i) {
      const float* l = all[i].kind == kPad ? heardPad : all[i].kind == kFluteVoice ? kFluteHeard : kBassHeard;
      for (int k = 0; k < kHeard; ++k)
        if (l[k] > 0.02f) hz[n] = all[i].hz * std::exp2(all[i].kind == kPad ? partialOctaves(k + 1, all[i].steps, tuned(), all[i].hz, deep) : std::log2(k + 1.0)), loudness[n++] = std::sqrt(l[k]);
    }
    if (!n) { root = 0, heardChord = {0, 0, kMajor, 0.2}; return; }
    const int lo = int(std::ceil(stepsNow * std::log2(36 / anchor))), hi = int(std::floor(stepsNow * std::log2(150 / anchor)));
    double strength[128], apart[128], again[128], most = 1e-9, farthest = 0.05;
    const int many = std::min(128, hi - lo + 1);
    for (int c = 0; c < many; ++c) {
      const double f = anchor * std::exp2((lo + c) / stepsNow);
      double sum = 0;
      for (int i = 0; i < n; ++i) {
        const double h = std::round(hz[i] / f);
        if (h < 1 || h > 12) continue;
        const double cents = 1200 * std::log2(hz[i] / (h * f));
        sum += loudness[i] * std::pow(0.86, h - 1) * std::exp(-0.5 * cents * cents / (22 * 22));
      }
// (from the last three roots, octaves aside: exactly one of them again, or far from them all, not beside one; the very last less gladly)
      double near = 0.5, last = 0.5;
      for (int b = 0; b < 3; ++b) { const double d = cyclic(std::log2(f) - rootWas[(rootsAt + 3 - b) & 3]); near = std::min(near, d); if (b == 0) last = d; }
      apart[c] = near, again[c] = near < 0.005 ? (last < 0.005 ? 0.35 : 0.85) : 0, farthest = std::max(farthest, near);
      strength[c] = sum;
    }
    for (int c = 0; c < many; ++c) {
      const double u = apart[c] / farthest;
      strength[c] *= again[c] > 0 ? again[c] : u * u * u, most = std::max(most, strength[c]);
    }
    double best = -1e9;
    for (int c = 0; c < many; ++c) {
      const double score = strength[c] / most - (0.03 + 0.14 * wild()) * std::log(-std::log(std::clamp(dice.unit(), 1e-9, 1 - 1e-9)));
      if (score > best) best = score, root = lo + c;
    }
    virtualHz = anchor * std::exp2(root / stepsNow), rootWas[rootsAt] = std::log2(virtualHz), rootsAt = (rootsAt + 1) & 3;
    static constexpr double kTension[] = {0.2, 0.35, 0.65, 0.85, 0.1};
    const double want = 0.5 + 0.5 * std::tanh(1.6 * wave);
    best = -1e9;
    for (int q = 0; q < 5; ++q) {
      double in = 0, sum = 0;
      for (int i = 0; i < n; ++i) {
        double near = 9;
        for (double t : kChordTones[q]) near = std::min(near, cyclic(std::log2(hz[i] / virtualHz) - octaves(std::log2(t)) / stepsNow));
        in += loudness[i] * std::exp(-0.5 * near * near / (0.02 * 0.02)), sum += loudness[i];
      }
      const double score = 2 * in / sum - 0.9 * std::fabs(kTension[q] - want) + 0.15 * dice.unit();
      if (score > best) best = score, heardChord = {0, 0, Quality(q), kTension[q]};
    }
  }
  int toneOf(int step) const { return step > -512 && step < 512 ? tone[step + 512] : 0; }
  bool stray(const Note& n) const { return progression().n && (n.tuning != tuning || !toneOf(n.step)); }
  void nextChord() {
    const Progression& g = progression();
    if (!g.n) return;
    if (++chordAt >= g.n) {
      chordAt = 0;
      if (plan.on && key != 0 && dice.unit() < 0.7) key = 0;  // (a composition is in a key: it goes out of it and comes back)
      else if (!g.stays && dice.unit() < (plan.on ? 0.4 : 1) * (0.3 + 0.6 * wild())) {  // (the key moves on: its 1 is the next key's 2, or its 5, or its third)
        const double d = dice.unit();
        key -= d < 0.45 ? 2 * octaves(std::log2(1.5)) - octaves(1) : d < 0.75 ? octaves(std::log2(1.5)) : octaves(std::log2(1.25));
        while (key < -octaves(1)) key += octaves(1);
      }
    }
    chordLeft = chordSecs() * (0.9 + 0.2 * dice.unit());
    bassTurn = true, fluteTurn = flute.on && dice.unit() < 0.75;
    nextEvent = std::min(nextEvent, 0.12);
    chord();
  }

  // ---- What the pads' partials are now
  void spectrum() {
    const double tilt = 2.3 - 1.7 * shine(), hollow = P(kHollow), centre = 1.2 + 2.6 * P(kVowel);  // (centre: octaves over the fundamental)
    double e = 0;
    for (int k = 1; k <= kPartials; ++k) {
      const double o = std::log2(double(k)), hump = std::exp(-0.5 * (o - centre) * (o - centre) / 0.16);
      double a = std::pow(double(k), -tilt) * (1 + 3.0 * shine() * hump + 0.8 * hump);
      if (!(k & 1)) a *= 1 - 0.92 * hollow;
      gSpectrum[k - 1] = float(a), e += a * a;
    }
    const float g = float(1 / std::sqrt(e));
    for (float& a : gSpectrum) a *= g;
    for (int k = 0; k < kHeard; ++k) heardPad[k] = gSpectrum[k];
  }

  // The roughness between two notes: over their partials, the curve of two sines (Sethares 1993).
  double rough(const Note& a, const Note& b) const {
    double sum = 0, hzA[kHeard], hzB[kHeard];
    const float *la = a.kind == kPad ? heardPad : a.kind == kFluteVoice ? kFluteHeard : kBassHeard, *lb = b.kind == kPad ? heardPad : b.kind == kFluteVoice ? kFluteHeard : kBassHeard;
    for (int k = 0; k < kHeard; ++k)
      hzA[k] = a.hz * std::exp2(a.kind == kPad ? partialOctaves(k + 1, a.steps, tuned(), a.hz, deep) : std::log2(k + 1.0)), hzB[k] = b.hz * std::exp2(b.kind == kPad ? partialOctaves(k + 1, b.steps, tuned(), b.hz, deep) : std::log2(k + 1.0));
    for (int i = 0; i < kHeard; ++i)
      for (int j = 0; j < kHeard; ++j) {
        const double lo = std::min(hzA[i], hzB[j]), x = 0.24 / (0.0207 * lo + 18.96) * std::fabs(hzA[i] - hzB[j]);
        if (x < 1.6) sum += std::min(la[i], lb[j]) * (std::exp(-3.5 * x) - std::exp(-5.75 * x));
      }
    return sum;
  }
  // A chord's roughness as its rank among random chords of this tuning and timbre (always renewed: one pair a block).
  double rank(double r) const {
    int under = 0;
    for (int i = 0; i < ringFull; ++i) under += ringOf[i] < r;
    return ringFull ? double(under) / ringFull : 0.5;
  }
  double centre() const { return 130 * std::exp2(2.2 * P(kRegister)); }
  double onScale(double hz) const { return anchor * std::exp2(std::round(stepsNow * std::log2(hz / anchor)) / stepsNow); }
  void sample() {
    if (pairAt == 0) {
      chordSum = 0;
      for (double& hz : chordHz) hz = onScale(centre() * std::exp2(1.3 * dice.sym()));
    }
    int i = 0, j = pairAt;
    while (j >= kChord - 1 - i) j -= kChord - 1 - i, ++i;
    j += i + 1;
    chordSum += rough({chordHz[i], kPad, stepsNow}, {chordHz[j], kPad, stepsNow});
    if (++pairAt == kChord * (kChord - 1) / 2) {
      ringOf[ringAt] = float(chordSum / pairAt);
      ringAt = (ringAt + 1) % kRing, ringFull = std::max(ringFull, ringAt ? ringAt : kRing), pairAt = 0;
    }
  }
  int sounding(Note* out, int but = -1) const {
    int n = 0;
    for (int i = 0; i < kPads; ++i)
      if (pads[i].on && pads[i].held && i != but) out[n++] = pads[i].note;
    if (flute.on && but != -2) out[n++] = flute.note;
    if (bass.on && but != -3) out[n++] = bass.note;
    if (cello.on && but != -4) out[n++] = cello.note;
    return n;
  }
  static int intervalBin(double a, double b) { const double o = std::fabs(std::log2(a / b)); return int((o - std::floor(o)) * kIntervals) % kIntervals; }
  static int pitchBin(double hz) { return std::clamp(int(24 * std::log2(hz / 27.5)), 0, kPitches - 1); }

  // ---- The next note
  void seek(int kind, int leaves) {
    Search& s = search;
    s = Search();
    s.on = true, s.kind = kind, s.leaves = leaves;
    double lo, hi, mid;
    if (kind == kPad) mid = (leaves >= 0 ? pads[leaves].note.hz : centre() * std::exp2(1.1 * dice.sym())) * std::exp2(0.4 * rising), lo = centre() * std::exp2(0.6 * rising - 1.5), hi = centre() * std::exp2(0.6 * rising + 1.5);  // (with a rising tension each voice looks for a higher note)
    else if (kind == kFluteVoice && flute.relative) {
      lo = flute.relative == kPiccolo ? 620 : flute.relative == kAltoFlute ? 200 : 135, hi = flute.relative == kPiccolo ? 1150 : flute.relative == kAltoFlute ? 640 : 400;
      mid = fluteLast > lo && fluteLast < hi ? fluteLast : std::sqrt(lo * hi);
    } else if (kind == kFluteVoice) lo = 275, hi = 1180, mid = fluteLast > 0 ? std::clamp(fluteLast, 330.0, 990.0) : 440 * std::exp2(0.6 * dice.sym());
    else {
      static constexpr double kLo[kSolos] = {41, 65, 131, 41, 52}, kHi[kSolos] = {104, 262, 400, 165, 150}, kMid[kSolos] = {55, 110, 196, 73, 82};
      const int w = nextSolo();
      lo = kLo[w], hi = kHi[w], mid = bass.note.hz > lo && bass.note.hz < hi && !bassTurn ? bass.note.hz : kMid[w];
    }  // (its low strings, alone too: the owner, 2026-12-26)
    const int a = int(std::ceil(stepsNow * std::log2(lo / anchor))), b = int(std::floor(stepsNow * std::log2(hi / anchor))), all = std::max(1, b - a + 1);
    Note others[kVoices + 1];
    const int m = sounding(others, kind == kPad ? leaves : kind == kFluteVoice ? -2 : -3);
    const double leap = kind == kPad ? (progression().n ? 0.35 : 0.55) + 1.6 * wild() : kind == kFluteVoice ? 0.3 + 0.7 * wild() : 0.6;  // (octaves)
    const Progression& g = progression();
    const int pedal = bassAim > -999 ? bassAim : g.pedal ? key : g.n && !g.heard ? root + octaves(std::log2(kChordTones[kind][g.chords[std::min(chordAt, g.n - 1)].low])) : root;
    for (int t = 0; t < all && s.n < 64; ++t) {
      if (dice.unit() > 64.0 / all) continue;
      const double hz = hertz(a + t), far = std::fabs(std::log2(hz / mid)) / leap;
      bool taken = false;
      double habit = 1.2 * usedPitch[pitchBin(hz)];
      for (int i = 0; i < m; ++i) {
        taken = taken || std::fabs(std::log2(hz / others[i].hz)) < 0.03;
        habit += usedInterval[intervalBin(hz, others[i].hz)] / m;
      }
      if (taken || (leaves >= 0 && std::fabs(std::log2(hz / pads[leaves].note.hz)) < 0.01)) continue;
      double fit = 0;
      if (g.n) {  // (the chord's own notes; the more daring, the more others beside them)
        const int in = toneOf(a + t), off = std::abs(a + t - pedal), o = octaves(1);
        fit = !in ? -4.5 * (1 - 0.7 * wild()) : in == 3 ? 0.4 : 0;
        if (kind == kPad && landed() && in != 2 && hz < (in == 3 ? 230 : 150)) fit -= 2.5;  // (low down only the root, and open: a third there growls)
        if (kind == kPad && landed()) for (int i = 0; i < m; ++i) {  // (a whole chord: what is not there yet)
          const double d = cyclic(std::log2(hz / others[i].hz));
          if (d < 0.03 && others[i].kind != kBassVoice) fit -= in == 2 ? 0.8 : in == 3 ? 3 : 1.5;
        }
        if (kind == kBassVoice && bassTurn && nextSolo() != 0) fit += in == 2 ? 0.8 : 0;  // (a melody, not a ground)
        else if (kind == kBassVoice && bassTurn) fit = off % std::max(1, o) == 0 || std::abs(off - octaves(std::round(off / stepsNow))) == 0 ? 3 : fit - 2;
      }
      s.hz[s.n] = hz, s.step[s.n] = a + t, s.lean[s.n++] = fit - 0.6 * far * far - 0.9 * habit + (kind == kPad ? 3.5 * rising * std::min(1.0, std::log2(hz / (leaves >= 0 ? pads[leaves].note.hz : centre()))) : 0);  // (a rising tension: upwards)
    }
  }
  void consider() {
    Search& s = search;
    if (!s.on) return;
    if (s.at < s.n) {
      Note all[kVoices + 1];
      int m = sounding(all, s.kind == kPad ? s.leaves : s.kind == kFluteVoice ? -2 : -3);
      if (s.at == 0) {  // (the roughness that stays, whoever comes: once)
        s.last = 0;
        for (int i = 0; i < m; ++i) for (int j = i + 1; j < m; ++j) s.last += rough(all[i], all[j]);
      }
      double r = s.last;
      const Note c{s.hz[s.at], s.kind, stepsNow};
      for (int i = 0; i < m; ++i) r += rough(c, all[i]);
      const double k = m ? rank(r / (0.5 * m * (m + 1))) : 0;
      // (drawn by chance among the good ones: a Gumbel's draw is a softmax's)
      const double warmth = 0.12 + 0.5 * wild(), gumbel = -std::log(-std::log(std::clamp(dice.unit(), 1e-9, 1 - 1e-9)));
      const double score = (m ? (landed() ? -16 : -7) * std::fabs(k - wish) : 0) + s.lean[s.at] + warmth * gumbel;
      if (score > s.best) s.best = score, s.bestHz = c.hz, s.bestStep = s.step[s.at], s.bestTension = k;
      ++s.at;
      return;
    }
    s.on = false;
    if (!s.n) { if (s.kind == kBassVoice) bassTurn = false; if (s.kind == kPad && s.leaves >= 0) pads[s.leaves].held = false; return; }
    Note got{s.bestHz, s.kind, stepsNow, s.bestStep, tuning}, others[kVoices + 1];
    tension = s.bestTension;
    const int m = sounding(others);
    for (int i = 0; i < m; ++i) usedInterval[intervalBin(got.hz, others[i].hz)] += 0.6f / float(m);
    usedPitch[pitchBin(got.hz)] += 0.5f;
    const double slow = std::exp2(1.6 * (0.5 - P(kPace)));
    if (s.kind == kPad) {
      if (s.leaves >= 0) pads[s.leaves].held = false;
      sound(got, slow);
    } else if (s.kind == kFluteVoice) {
double away = 9;
      const Tone* kin = flute.relative ? toneFor(flute.relative, got.hz, bowing.unit() < brightly(), &away) : nullptr;
      flute.begin(got, 58 + int(22 * dice.unit()), 59, 88, dice.unit(), dice.unit() < wired(), away < 0.6 ? kin : nullptr);
      flute.stays = (1.3 + 4.5 * dice.unit()) * slow, fluteLast = got.hz;
    } else {
      const double z = alone();
      const int who = playsGround = nextSolo();
      double far1 = 9;
      const Tone* t = soloNote(who, got.hz, &far1);
      bass.synth.sweeps = who == kSoloSweep;
      if (who == 0) cueBass();
      bass.begin(got, 52 + int(20 * dice.unit()), kBassLo, kBassHi, dice.unit(), who == kSoloSweep || (who == 0 && P(kBloom) > 0.2 && dice.unit() < wired()), far1 < 0.6 ? t : nullptr);
      bass.stays = ((7 + 9 * dice.unit()) * (1 - z) + (1 + 4.5 * dice.unit() * dice.unit()) * z + (bassTurn ? 1.5 * z : 0)) * slow, bassTurn = false;
    }
  }
  void cueBass() {  // (the hand's own vibrato follows the knob, too; the wheel adds to it)
    Cue c{};
    c.v[kCueVibDepth] = float(1.2 * shake()), c.v[kCueVibDelay] = float(0.25 + 0.4 * dice.unit()), c.v[kCueVibRate] = float(0.95 + 0.1 * dice.unit());
    bassist.direct(c);
    // (now and then by the bridge, sul ponticello)
    bridgeTo = dice.unit() < gParam[kBridge] * smooth(P(kBright) / 0.25) ? 0.55 + 0.45 * dice.unit() : 0;
  }
  double bridge = 0, bridgeTo = 0;
  BridgeBow byBridge;
  void sound(const Note& n, double slow) {
    Pad* p = nullptr;
    for (Pad& q : pads) if (!q.on) { p = &q; break; }
    if (!p) for (Pad& q : pads) if (!q.held && (!p || q.env < p->env)) p = &q;
    if (!p || (p->on && p->env > 0.02)) return;  // (all still ringing: the next time)
    p->on = p->held = true, p->note = n, p->id = ++ids, p->age = p->env = p->env1 = p->breath = p->bp1 = p->bp2 = 0;
    p->stays = (12 + 16 * dice.unit()) * slow;
    p->attack = (0.7 + 1.5 * dice.unit()) * slow, p->release = (1.2 + 1.6 * dice.unit()) * slow, p->side = 0;
    if (progression().n) p->attack = std::min(p->attack, 0.16 * chordSecs()), p->release = std::min(p->release, 0.25 * chordSecs());
    p->side = dice.sym(), seat(*p), plug(*p);
    for (int k = 0; k < kPartials; ++k) p->place[k] = partialOctaves(k + 1, p->note.steps, P(kSpectral), p->note.hz, deep);
    for (int k = 0; k < kPartials; ++k) {
      for (int s = 0; s < 2; ++s) { const double a = M_PI * life.sym(); p->re[k + s * kPartials] = float(std::cos(a)), p->im[k + s * kPartials] = float(std::sin(a)), p->amp[k + s * kPartials] = 0; }
      p->life[k] = p->life2[k] = 0;
    }
  }

  // A synthesizer for the note, if the plane is that way and one is free.
  void plug(Pad& p) {
    const int place = int(&p - pads);
    int free[kWires], n = 0, busy = 0;
    for (int i = 0; i < kWires; ++i) {
      if (wires[i].pad == place) wires[i].player->noteOff(wires[i].key), wires[i].pad = -1;
      if (wires[i].pad >= 0) ++busy;
      else if (wires[i].player) free[n++] = i;
    }
    if (!n || busy >= 1 + int(std::lround((kWiresMost - 1) * smooth(P(kElectric)))) || P(kElectric) < 0.12) return;
    WirePad& w = wires[free[std::min(n - 1, int(dice.unit() * n))]];
    const double m = 69 + 12 * std::log2(p.note.hz / 440);
    w.pad = place, w.key = std::clamp(int(std::lround(m)), 28, 100), w.rest = 0;
    w.player->setLipRoll(std::clamp(0.5 * (m - w.key), -1.0, 1.0)), w.player->noteOn(w.key, 80);
  }
  const WirePad* wireOf(const Pad& p) const { for (const WirePad& w : wires) if (w.pad == int(&p - pads)) return &w; return nullptr; }
  // ---- The picture's light: where the sounds that follow it are
  std::unique_ptr<Screen> screen;  // (none: everything has its usual place)
  Rng eye;
  void watch() {
    if (!screen) return;
    const double u = plan.on ? std::clamp(plan.at / plan.length, 0.0, 1.0) : 1;
    screen->aim(Plan::read(guideLines[kSide], kGuideGrid, u), Plan::read(guideLines[kHeight], kGuideGrid, u), Plan::read(guideLines[kSpread], kGuideGrid, u));
  }
  struct Way { float *l, *r, g, wetL, wetR; };  // (where a pair of channels goes, its level there, and those of what goes into the long room)
  Way way(float* dry, int which) {
    if (!screen) return {dry, dry + kBlock, 1, 1, 1};
    const double x = 0.8 * (2 * screen->side - 1), k = Screen::kept(screen->height);
    return {screen->in[2 * (which & 1)], screen->in[2 * (which & 1) + 1], Screen::kInto, float(k * std::sqrt(1 - x)), float(k * std::sqrt(1 + x))};
  }
  template <class Q> void seatIn(Q* q, double lean, double side) {  // (a grain or a struck note)
    double k = 1;
    if (screen) {
      double x, h;
      q->node = screen->place(eye, &x, &h), q->direct = float(Screen::kInto * lean), side = 0.95 * (2 * x - 1), k = Screen::kept(h);
    }
    q->l = float(k * lean * std::sqrt(0.5 * (1 - side))), q->r = float(k * lean * std::sqrt(0.5 * (1 + side)));
  }
  void synths(float* dry, float* wet, int n) {
    for (WirePad& w : wires) {
      if (w.pad < 0) continue;
      Pad& p = pads[w.pad];
      if (!p.on) { w.player->noteOff(w.key), w.pad = -1; continue; }
      if (P(kElectric) < 0.01) continue;
      w.player->setVibrato(0.7 * shake());
      w.player->soundController(74, int(std::lround(64 + 70 * (shine() - 0.4))));
      float one[kBlock];
      w.player->render(one, n);
      const float* apart = w.model->takeSide(n);  // (its chorus: left less right)
      double e = 0;
      for (int s = 0; s < n; ++s) e += double(one[s]) * one[s];
      if (p.held && p.env > 0.3) w.loud += (e / n * w.even * w.even - w.loud) * kDt / 2, w.even = std::clamp(w.even * std::exp(0.5 * std::log(0.01 / (w.loud + 1e-6)) * kDt / 4), 0.3, 60.0);
      const double base = padBase(p) * std::sqrt(smooth(P(kElectric)) * wireShare()) * w.even;
      const float g = float(kDeskGain * base), a = float(std::sqrt(0.5 * (1 - 0.7 * p.side))), b = float(std::sqrt(0.5 * (1 + 0.7 * p.side))), dg = (g - float(w.rest)) / kBlock, sent = float(0.25 + 0.75 * P(kSpace));
      const Way to = way(dry, w.pad);
      for (int s = 0; s < n; ++s) {
        const float h = float(w.rest) + dg * float(s), y = h * one[s], z = apart ? 0.35f * h * apart[s] : 0;
        const float l = a * y + z, rr = b * y - z;
        to.l[s] += to.g * l, to.r[s] += to.g * rr, wet[s] += sent * to.wetL * l, wet[kBlock + s] += sent * to.wetR * rr;
      }
      w.rest = g;
    }
  }
  double wireShare() const { return 0.75 - std::max(0.35 * P(kSpectral), 0.6 * P(kOvertone)); }  // (their power beside the partials that are tuned to the scale: those come forward with the spectral tuning)
  double lastly = 1, lastWas = 1;  // (the last chord's fading)
  double push = 1, pushWas = 1;  // (a composition's intensity as loudness, -4.5 .. 4.5 dB, after the hand on the level, which would even it out)
  double behind = 1;  // (the pads' level while the bass flute is in front)
  double padBase(const Pad& p) const {
    return 0.085 * std::pow(p.note.hz / 220, -0.45) * p.env * std::sqrt(4 / (2 + 5 * P(kDensity))) * std::max(0.03, std::cos(0.5 * M_PI * grainLevel)) * behind;  // (stepping back for the grains)
  }

  bool finished() const { return over && since > 5; }  // (the room has rung out)

  // Who plays the note: two of those that have it, mostly the strings and a wind or a reed beside them.
  double brightly() const { return smooth((shine() - 0.3) / 0.5); }  // (how often a note is played bright)
  void seat(Pad& p) {
    for (int d = 0; d < 2; ++d) {
      p.desks[d] = Desk(), p.deskGain[d] = p.deskWas[d] = p.bowLp[d] = p.bowLp2[d] = 0;
      const bool bright = dice.unit() < brightly();
      double away, weight[kPlayers] = {}, all = 0;
      for (int w = 0; w < kPlayers; ++w) {
        if (!holds(w) || (landed() && (w == kChoir || w == kOboe || w == kBassoon)) || (d == 1 && p.desks[0].tone && p.desks[0].tone->who == w)) continue;
        if (toneFor(w, p.note.hz, bright, &away) && away < (bright ? 0.45 : 0.32)) weight[w] = w == kStrings ? (d ? 1.5 : 5) : w == kHorn ? 2.5 : w >= kAah ? 2 : 1;
        all += weight[w];
      }
      if (all <= 0) continue;
      double at = dice.unit() * all;
      int pick = 0;
      while (pick < kPlayers - 1 && (at -= weight[pick]) >= 0) ++pick;
      while (pick > 0 && weight[pick] <= 0) --pick;
      Desk& k = p.desks[d];
      const double side = std::clamp(0.8 * dice.sym() + (d ? 0.3 : -0.3), -0.9, 0.9), part = d ? 0.8 : 1;
      k.tone = toneFor(pick, p.note.hz, bright, &away), k.wait = d ? 0.35 * dice.unit() * p.attack : 0, k.cents = 3.5 * dice.sym(), k.turn = dice.unit(), k.rate = 5.3 + 0.5 * dice.sym();
      k.l = float(part * std::sqrt(0.5 * (1 - side))), k.r = float(part * std::sqrt(0.5 * (1 + side)));
    }
  }

  // ---- The struck ones: figures along the chord on the bars and strings of the orchestra, and now and then castanets
  static constexpr int kPlucks = 12;  // (how many struck and plucked instruments)
  Mallets mallets[3];
  Strike strikes[96];
  int64_t struckNow = 0;
  void strike(float* dry, float* wet, int n) {
    const double amount = gTones.empty() ? 0 : grainsWanted() * (1 - 0.92 * smooth((P(kElectric) - 0.15) / 0.75)), slow = std::exp2(1.8 * (P(kGrainSize) - 0.5));
    struck += (amount - struck) * kDt / 0.3, featureLeft -= kDt;
    if (playing && !solo && amount > 0.02)
      for (Mallets& m : mallets) {
        if ((m.wait -= kDt) > 0) continue;
        if (featureLeft < 0) {  // (for a while one of them stands out: the harp the most often)
          featured = dust.unit() < 0.4 ? kHarp : dust.unit() < 0.3 ? -1 : int(kVibraphone + 12 * dust.unit());
          if (featured > kBells) featured = featured == kCastanets ? kPizzicato : kMusicBox;
          featureLeft = 12 + 22 * dust.unit();
        }
        if (m.left <= 0) {  // (another figure, on another instrument)
          static constexpr double kShare[kPlucks] = {0.2, 0.16, 0.09, 0.05, 0.08, 0.08, 0.06, 0.03, 0.05, 0.03, 0.2, 0.1};  // (vibraphone .. woodblock, pizzicato, music box)
          auto whoOf = [](int w) { return w < 10 ? kVibraphone + w : kPizzicato + w - 10; };
          double all = 0, at = dust.unit();
          for (int w = 0; w < kPlucks; ++w) all += gPlays[whoOf(w)] ? kShare[w] * (whoOf(w) == featured ? 9 : 1) : 0;
          if (all <= 0) { m.wait = 1; continue; }
          m.who = -1;
          for (int w = 0; w < kPlucks; ++w) if (gPlays[whoOf(w)]) { m.who = whoOf(w); if ((at -= kShare[w] * (whoOf(w) == featured ? 9 : 1) / all) < 0) break; }
          const bool clicks = m.who == kCastanets;
          m.left = m.who == kBells ? 1 : clicks ? 3 + int(6 * dust.unit()) : 3 + int(13 * dust.unit()), m.way = dust.unit() < 0.5 ? 1 : -1;
          m.apart = clicks ? 0.075 + 0.05 * dust.unit() : 0.13 * std::exp2(1.6 * dust.unit()) * slow, m.force = 0;
          if (m.who == kHarp) m.left += int((m.who == featured ? 14 : 5) * dust.unit()), m.apart *= m.who == featured ? 0.6 : 0.8;  // (it runs)
          const double mid = m.who == kGlockenspiel ? 1900 : m.who == kXylophone ? 1000 : m.who == kMarimba || m.who == kPizzicato ? 260 : m.who == kMusicBox ? 900 : 480;
          m.hz = mid * std::exp2((0.6 + 0.8 * P(kScatter)) * dust.sym()), m.wait = 3.2 * dust.unit() * (1.25 - amount);
          continue;
        }
        m.force += -0.35 * m.force + 0.6 * dust.sym();  // (its loudness wanders)
        hit(m), --m.left;
        m.wait = m.left ? m.apart * (1 + 0.12 * dust.sym()) * (dust.unit() < 0.12 ? 2 : 1) : (0.2 + 3.5 * dust.unit() * dust.unit()) * (1.4 - amount) * slow;
      }
    drums(amount, slow), quicken(), climber(), piccolos(dry, wet, n, amount);
    const float level = float(kStrikeGain * std::sin(0.5 * M_PI * struck));
    const float soft = float(1 - std::exp(-2 * M_PI * 2200 * std::exp2(3 * shine()) / kFs));
    for (Strike& q : strikes) {
      if (!q.tone) continue;
      const float* x = q.tone->x.data();
      const double end = q.tone->len - 1;
      for (int s = 0; s < n; ++s) {
        const int k = int(q.at);
        q.lp += (q.soft > 1 ? 1 : soft) * (between(x + k, float(q.at - k)) - q.lp);
        const float y = (q.soft > 1 ? kStrikeGain : q.own > 0 ? q.own : level) * q.lp;
        if (q.node >= 0 && screen) screen->in[q.node][s] += 0.6f * q.direct * y;
        else dry[s] += 0.6f * q.l * y, dry[kBlock + s] += 0.6f * q.r * y;
        wet[s] += 0.7f * q.l * y, wet[kBlock + s] += 0.7f * q.r * y;
        if ((q.at += q.ratio) >= end || q.at < 0) { q.tone = nullptr; break; }
      }
    }
  }
  double struck = 0, featureLeft = 0;

  // ---- The arpeggio that climbs while the tension rises: wave after wave, each beginning a note higher than the one
  // before, faster and louder as it goes. Dark players begin, brighter ones join them on the way (kStage), and at the electronic side short tones of the
  // scale's own overtones, more and stronger ones as it goes. On the culmination it goes on high up and lightly, up and down: the glitter on the chord.
  Rng stairs;
  struct Climb { bool on = false, high = false; int who[3] = {-1, -1, -1}, way = 1; double foot = 0, hz = 0, wait = 0, top = 0, force = 0, begun = 0, sharp = 0; bool all = false; } stair;  // (who: dark, middle, bright; all: up to the culmination)
  double onStair = 0;  // (Hz, the note just struck: for check.mjs)
  // Its own way from rest to dissonance (the owner, 2026-12-26): it begins on the root and its octaves alone, then come thirds, fourths and fifths,
  // sixths and small sevenths, and towards the top great sevenths, seconds and ninths, elevenths, the tritone and the small second. The scales
  // have none of these: a step counts as the interval over the root that it is the nearest to. The mildest go as the sharp ones come.
  double sharpness(double hz) const {  // (0: the root .. 1)
    static constexpr double kOver[][2] = {{0, 0}, {112, 1}, {204, 0.78}, {316, 0.24}, {386, 0.2}, {498, 0.28}, {551, 0.86}, {600, 0.95}, {702, 0.3}, {814, 0.5}, {884, 0.45}, {969, 0.55}, {1018, 0.6}, {1088, 0.75}, {1200, 0}};
    const double o = std::log2(hz / ground()), cents = 1200 * (o - std::floor(o));
    double near = 1e9, is = 0;
    for (const auto& x : kOver) if (std::fabs(cents - x[0]) < near) near = std::fabs(cents - x[0]), is = x[1];
    return is < 0.01 && near > 50 ? 1 : is;  // (a step so near the root is a small second)
  }
  double ground() const { return progression().n ? hertz(root) : bass.note.hz > 0 ? bass.note.hz : deep.hz; }
  // How far on that way it is now: from 0 where this climb began to the tension where it ends, and to 1 when that is the culmination.
  double sharpen(double begun, bool* all) const {
    double end = plan.at, top = plan.lead(Plan::kTension, plan.at);
    *all = plan.at < plan.peak && plan.peak - plan.at < plan.before();
    if (*all) end = plan.peak, top = 1;
    else for (double t = plan.at; t < plan.at + 40 && t < plan.length - plan.rests && t < end + 6; t += 0.5) {
      const double x = plan.lead(Plan::kTension, t);
      if (x > top) top = x, end = t;
      if (x < top - 0.1) break;
    }
    return top * std::clamp((plan.at - begun) / std::max(end - begun, 3.0), 0.0, 1.0);
  }
  double nextUp(double hz, int way) const {  // (the chord's next note, for the glitter; without a progression the next of those that sound, in any octave; 0: none)
    if (progression().n) {
      const int k = nextTone(int(std::lround(stepsNow * std::log2(hz / anchor))), way, 1);
      return k > -9999 ? hertz(k) : 0;
    }
    Note all[kVoices + 1];
    double best = 0;
    for (int i = sounding(all) - 1; i >= 0; --i) {
      const double o = way * std::log2(all[i].hz / hz), x = all[i].hz * std::exp2(way * (std::ceil(0.03 - o)));  // (at least 0.03 octaves away)
      if (best <= 0 || way * (x - best) < 0) best = x;
    }
    return best;
  }
  double nextStair(double hz, double sharp) const {  // (the scale's next note upwards that is allowed at this stage, or the root itself in the next octave)
    const double base = ground(), home = base * std::exp2(std::floor(std::log2(hz / base) + 0.02) + 1);  // (later on it passes by the root)
    for (int k = int(std::floor(stepsNow * std::log2(hz / anchor) + 0.05)) + 1; ; ++k) {
      const double x = hertz(k), is = sharpness(x);
      if (x > home * 0.98 && (sharp < 0.4 || x > 2 * hz)) return home;
      if (x > hz * 1.01 && is <= sharp && is >= sharp - 0.5) return x;
    }
  }
  void climber() {
    Climb& c = stair;
    const double full = smooth((P(kBloom) - 0.1) / 0.35), force = std::max(rising, 0.8 * summit) * full;
    const bool high = summit > 0.35 && plan.at >= plan.peak;
    onStair = 0;
    if (!playing || solo || landed() || force < (c.on ? 0.08 : 0.2)) { c.on = false; return; }
    if (!c.on || (high && !c.high)) {
      // By their spectra as measured on their own tones (the A-weighted centre, for the note and its octave): marimba, pizzicato and harp are
      // dark, celesta and music box a little brighter, xylophone, glockenspiel and vibraphone the brightest, more so with hard mallets.
      struct Often { int who; double often; };
      static constexpr Often kStage[4][5] = {{{kMarimba, 0.4}, {kPizzicato, 0.25}, {kHarp, 0.35}}, {{kCelesta, 0.6}, {kMusicBox, 0.4}}, {{kVibraphone, 0.35}, {kGlockenspiel, 0.4}, {kXylophone, 0.25}},
                                             {{kHarp, 0.25}, {kVibraphone, 0.05}, {kCelesta, 0.35}, {kMusicBox, 0.1}, {kGlockenspiel, 0.25}}};  // (the last: the glitter)
      auto pick = [&](const Often (&from)[5]) {
        double sum = 0;
        int who = -1;
        for (const Often& o : from) sum += gPlays[o.who] ? o.often : 0;
        double at = stairs.unit() * sum;
        for (const Often& o : from) if (o.often > 0 && gPlays[o.who]) { who = o.who; if ((at -= o.often) < 0) break; }
        return who;
      };
      c = Climb(), c.on = true, c.high = high;
      if (high) c.who[0] = pick(kStage[3]);
      else for (int i = 0; i < 3; ++i) c.who[i] = pick(kStage[i]);
      c.begun = plan.at;
      const double low = (high ? 950 : c.who[0] >= 0 ? 140 : 200) * std::exp2(0.3 * stairs.sym()), base = ground();
      c.foot = high ? low : base * std::exp2(std::round(std::log2(low / base))), c.hz = high ? low : 0.99 * c.foot;  // (it begins on the root)
      c.top = c.foot * std::exp2(1.3 + 0.5 * stairs.unit()), c.wait = high ? 0.35 : 0.1;
    }
    if ((c.wait -= kDt) > 0) return;
    c.sharp = c.high ? 0 : sharpen(c.begun, &c.all);
    double hz = c.high ? nextUp(c.hz, c.way) : nextStair(c.hz, c.sharp);
    if (hz <= 0) { c.wait = 0.3; return; }
    if (c.high) {
      if (hz > 3400 || hz < 900) c.way = hz > 3400 ? -1 : 1, hz = nextUp(c.hz, c.way);
      else if (stairs.unit() < 0.12) c.way = -c.way;
    } else if (hz > c.top) {  // (the next wave, a note higher; at the very top it stays with short ones)
      const double foot = nextStair(c.foot, c.sharp);
      if (foot < 900 && foot < 1.5 * c.foot) c.foot = foot;  // (while there is the root alone it begins there again)
      c.top = std::min(3200.0, c.foot * std::exp2(1.3 + 0.5 * stairs.unit())), hz = c.foot;  // (1.3 .. 1.8 octaves)
    }
    if (hz <= 0) { c.wait = 0.3; return; }
    c.hz = onStair = hz, c.force += -0.4 * c.force + 0.3 * stairs.sym();
    const double along = c.high ? 0.3 : std::clamp(std::log2(hz / c.foot) / std::log2(c.top / c.foot), 0.0, 1.0);
    // Its level is so far under all that sounds, whoever plays it and whatever else there is: from a note's energy, how many there are in a second,
    // and the power of the whole. With the room it is about -6 dB, the two
    // of the end together somewhat more.
    const double pace = c.high ? 11.5 : 3 * std::exp2(1.74 * c.sharp), wire = smooth(P(kElectric)), side = 0.6 * std::sin(2.3 * std::log2(hz));  // (3 .. 10 notes a second)
    const double share = quietly & 64 ? 0 : std::pow(10.0, ((c.high ? -17.5 : -11 + 3 * std::min(1.0, 1.4 * c.sharp)) + 5 * (along - 0.4) + 3 * c.force) / 20) * smooth(force / 0.35), wanted = share * share * 2 * whole / pace;
    c.wait = (1 + 0.06 * stairs.sym()) * (!c.high && along <= 0 ? 1.25 : 1) / pace;
    const double hard = c.high ? brightly() : smooth((c.sharp - 0.15) / 0.6) * (0.3 + 0.7 * brightly());  // (soft mallets first)
    auto play = [&](int who, double at, double power) {
      double away = 9;
      const Tone* t = toneFor(who, at, stairs.unit() < hard, &away);
      if (!t || away >= 0.55) return;
      for (Strike& q : strikes) {
        if (q.tone) continue;
        q = Strike(), q.tone = t, q.ratio = at / t->hz * (t->fs / kFs), q.own = float(kStrikeGain), struckNow |= 1LL << who;
        seatIn(&q, std::min(kClimbMost, std::sqrt(power / (0.36 * const_cast<Tone*>(t)->inIt()))), side);
        return;
      }
    };
    if (wire < 0.97) {
      // The dark one steps back as the others come, but stays; the bright one is an octave higher. Who has no such note leaves its part to the rest.
      const double x = c.sharp, late = c.high ? 0 : smooth((x - 0.55) / 0.2);
      double part[3] = {1 - 0.75 * smooth((x - 0.35) / 0.4), smooth((x - 0.25) / 0.2) * (1 - 0.4 * smooth((x - 0.6) / 0.3)), 0.9 * late}, sum = 0;
      for (int i = 0; i < 3; ++i) {
        double away = 9;
        if (c.who[i] < 0 || (c.high && i) || !toneFor(c.who[i], (i == 2 ? 2 : 1) * hz, false, &away) || away >= 0.55) part[i] = 0;
        sum += part[i];
      }
      for (int i = 0; i < 3; ++i) if (part[i] > 0.01) play(c.who[i], (i == 2 ? 2 : 1) * hz, part[i] / std::max(sum, 0.2) * (1 + 0.5 * late) * wanted * (1 - wire));
    }
    // (nearly a sine at first, up to five overtones later)
    const double fall = c.high ? -1.6 + 0.8 * shine() : -3.2 + 2 * c.sharp + 0.6 * shine();
    double sum = 0;
    for (int k = 1; k <= (c.high ? 3 : 5); ++k) sum += std::pow(double(k), 2 * fall);
    if (wire > 0.03) for (int k = 1; k <= (c.high ? 3 : 5); ++k) for (Grain& g : grains) {
      if (g.on) continue;
      const double f = hz * std::exp2(partialOctaves(k, stepsNow, P(kSpectral), hz, deep)), turn = 2 * M_PI * f / kFs;
      if (f > 9000) break;
      g = Grain(), g.shape(kFs * 0.022 / k), g.c = std::cos(turn), g.s = std::sin(turn), g.re = 1, g.im = 0, g.own = 1;
      seatIn(&g, std::min(kClimbMost, std::sqrt(wanted * wire / sum / (0.49 * 0.12 * g.len / kFs))) * std::pow(double(k), fall), side), g.on = true;  // (0.12: the window's mean square and the sine's)
      break;
    }
  }
  double whole = 0;  // (the power of all that sounds, a channel's mean over about a second)

  // ---- The strings as a section: four parts, first and second violins, violas and cellos, long joined notes. Their notes
  // are chosen together (voices()): the melody moves the most, the others hold what is common or go the shortest way, now and then one stays
  // behind for a while, a suspension. Each part has its own vibrato and pitch. In a composition it climbs with the build, is at its
  // highest on the culmination, and holds the last chord.
  static constexpr int kParts = 4;
  Line desk[kParts];
  Rng rosin;
  double partHz[kParts] = {}, partWait[kParts] = {}, partCents[kParts] = {};
  int partStep[kParts] = {}, melody = 0, melodyWay = 1;
  double melodyLeft = 0, melodyRest = 5, melodyLevel = 0;
  bool melodyOn = false, atHome = false;  // (atHome: voiced for the last chord)
  double climb() const { return plan.on ? std::max({plan.build(plan.at), 0.8 * plan.lush(plan.at), 0.7 * rising}) : 0; }
  void section(float* dry, float* wet, int n) {
    const bool may = playing && !solo && gPlays[kSection] && wired() < 0.95 && P(kBloom) > (melodyOn ? 0.12 : 0.25), must = plan.on && (climb() > 0.25 || led);
    if (melodyOn && !may) { melodyOn = false, melodyRest = 3; for (Line& l : desk) l.end(); }
    if (!melodyOn && may && !(landed() && plan.length - plan.at < 8) && ((melodyRest -= kDt) < 0 || (must && melodyRest < 20))) melodyOn = true, melody = 5 + int(6 * rosin.unit()), melodyLeft = 0;
    if (melodyOn) {
      const double slow = std::exp2(1.6 * (0.5 - P(kPace)));
      bool off = false;  // (a part whose note is no longer the chord's)
      if (progression().n) for (const Line& l : desk) off = off || (l.on && (l.note.tuning != tuning || !toneOf(l.note.step)));
      if (landed() && !off && atHome) melodyLeft = 1;  // (the last chord stays)
      if ((melodyLeft -= kDt) < 0 || (off && desk[0].age > 0.4 && partWait[0] <= 0)) {
        if (--melody < 0 && !must) { melodyOn = false, melodyRest = (5 + 16 * rosin.unit()) * slow; for (Line& l : desk) l.end(); }
        else voiceParts(slow);
      }
    }
    if (!melodyOn && !desk[0].sounds() && !desk[1].sounds() && !desk[2].sounds() && !desk[3].sounds()) return;
    if (desk[0].on) struckNow |= 1LL << kSection;
    const double orchestral = (1 - wired()) * std::min(1.0, 4 * P(kBloom));
    melodyLevel += (orchestral - melodyLevel) * kDt / 0.5;
    static constexpr float kSide[kParts] = {-0.6f, -0.2f, 0.2f, 0.55f}, kPart[kParts] = {1, 0.75f, 0.8f, 0.85f};
    for (int i = 0; i < kParts; ++i) {
      if (partWait[i] > 0 && (partWait[i] -= kDt) <= 0 && melodyOn) {
        double away;
        const uint8_t inPads = gPlays[kStrings];
        gPlays[kStrings] = 1;  // (their notes, also when they are not in the pads)
        const Tone* t = toneFor(kStrings, partHz[i], rosin.unit() < brightly(), &away);
        gPlays[kStrings] = inPads;
        if (t) {
          Note x{partHz[i] * std::exp2(partCents[i] / 1200), kBassVoice, stepsNow, partStep[i], tuning};
          desk[i].begin(x, t), desk[i].quick = 1.6;
        }
      }
      if (!desk[i].sounds()) continue;
      alignas(64) float one[kBlock];
      desk[i].render(one, n, 0.5 * shake(), std::clamp(0.7 * swellOf(kStrings) + 0.9 * climb() + (plan.on ? plan.intensity(plan.at) - 0.5 : 0), -1.0, 1.4), shine(), rosin);
      const float g = (quietly & 4 ? 0 : float(kSectionGain * melodyLevel)) * kPart[i], a = g * (0.5f - 0.5f * kSide[i]) * 1.4f, b = g * (0.5f + 0.5f * kSide[i]) * 1.4f;
      const Way to = way(dry, i);
      for (int s = 0; s < n; ++s) to.l[s] += 0.75f * to.g * a * one[s], to.r[s] += 0.75f * to.g * b * one[s], wet[s] += 0.5f * to.wetL * a * one[s], wet[kBlock + s] += 0.5f * to.wetR * b * one[s];
    }
  }
  // How much two parts melt into one at an interval of so many steps of this scale: 0 .. 1. The scales have no fifths or octaves, but the reason
  // of the old rules holds in them, too: an interval in a valley of the roughness, smoother than those half a step beside it, makes one sound of
  // two notes, and two parts that go side by side in it are heard as one. The deepest valley of each scale is 1.
  float melted[80] = {};
  double meltedOf = 0;
  double melts(int steps) {
    if (std::fabs(meltedOf - stepsNow) > 1e-6) {
      meltedOf = stepsNow;
      auto at = [&](double d) { return rough({220, kBassVoice, stepsNow}, {220 * std::exp2(d / stepsNow), kBassVoice, stepsNow}); };
      float most = 1e-9f;
      melted[0] = 0;
      for (int d = 1; d < 80; ++d) melted[d] = float(std::max(0.0, 0.5 * (at(d - 0.5) + at(d + 0.5)) - at(d))), most = std::max(most, melted[d]);
      for (float& x : melted) x /= most;
      melted[0] = 1;
    }
    return melted[std::clamp(std::abs(steps), 0, 79)];
  }
  void voiceParts(double slow) {
    static constexpr double kLow[kParts] = {330, 230, 140, 80}, kTop[kParts] = {1750, 1000, 620, 340}, kMiddle[kParts] = {0, 420, 265, 150}, kInertia[kParts] = {0.15, 1, 1.1, 0.8};
    static constexpr int kMany = 7;
    const double up = climb(), goal = 540 * std::exp2(1.3 * up + 0.25 * std::sin(0.9 * melody)), was = partHz[0] > 0 ? partHz[0] : goal;
    if (std::fabs(std::log2(goal / was)) > 0.2) melodyWay = goal > was ? 1 : -1;
    else if (rosin.unit() < 0.35) melodyWay = -melodyWay;
    const bool chords = progression().n, changed = !chords || desk[1].note.tuning != tuning || !toneOf(partStep[1]) || !toneOf(partStep[2]) || !toneOf(partStep[3]) || !desk[0].on;
    Note all[kVoices + 1];
    const int m = sounding(all);
    struct Could { double hz, cost; int step, in, what; } could[kParts][kMany];
    int many[kParts] = {};
    for (int i = 0; i < kParts; ++i) {  // (each part's best few by itself)
      const double old = partHz[i] > 0 ? partHz[i] : kMiddle[i], want = i ? kMiddle[i] * std::exp2(0.5 * up) : was * std::exp2(0.2 * melodyWay);
      auto offer = [&](double hz, int step, int in) {
        if (hz < kLow[i] || hz > kTop[i] || (i == 3 && bass.on && hz < 1.4 * bass.note.hz)) return;
        const double leap = std::fabs(std::log2(hz / old)), far = std::fabs(std::log2(hz / want));
        double c = i ? kInertia[i] * leap + 0.35 * far * far : 1.5 * far + (leap < 0.02 ? 0.5 : 0);
        c += (leap > 0.9 ? 0.4 : 0) + 0.06 * rosin.unit();
        if (i && !changed && leap < 0.02) c -= 0.12 * rosin.unit();
        Could x{hz, c, step, in, chords && step > -512 && step < 512 ? degree[step + 512] : ((step % 997) + 997) % 997};
        for (int k = 0; k < many[i]; ++k) if (x.cost < could[i][k].cost) std::swap(x, could[i][k]);
        if (many[i] < kMany) could[i][many[i]++] = x;
      };
      if (chords) for (int k = int(std::ceil(stepsNow * std::log2(kLow[i] / anchor))); k <= int(std::floor(stepsNow * std::log2(kTop[i] / anchor))); ++k) { if (toneOf(k)) offer(hertz(k), k, toneOf(k)); }
      else for (int j = 0; j < m; ++j) for (int o = -3; o <= 4; ++o) offer(all[j].hz * std::exp2(o), all[j].step + octaves(o), 1);  // (no chords: what sounds, in every octave)
      if (!many[i]) { melodyLeft = 1; return; }
    }
    // together: no part over another, the telling notes there, few twice, none side by side in an interval that melts
    double most = 1e9;
    int best[kParts] = {}, at[kParts];
    for (at[0] = 0; at[0] < many[0]; ++at[0]) for (at[1] = 0; at[1] < many[1]; ++at[1]) for (at[2] = 0; at[2] < many[2]; ++at[2]) for (at[3] = 0; at[3] < many[3]; ++at[3]) {
      double c = 0;
      bool telling = !chords;
      for (int i = 0; i < kParts; ++i) c += could[i][at[i]].cost, telling = telling || could[i][at[i]].in == 3;
      if (c >= most) continue;
      if (!telling) c += 0.6;
      for (int i = 0; i < kParts && c < most; ++i) for (int j = i + 1; j < kParts; ++j) {
        const Could &a = could[i][at[i]], &b = could[j][at[j]];
        const double over = std::log2(a.hz / b.hz);
        if (over < 0.08) { c += 3; continue; }
        if (j == i + 1 && over > (j == 3 ? 1.6 : 1.05)) c += 0.5 * (over - 1);
        if (a.what == b.what) c += a.in == 2 ? 0.16 : 0.4;  // (the same tone of the chord twice; the root the least bad)
        if (partHz[i] > 0 && partHz[j] > 0) {
          const double go = std::log2(a.hz / partHz[i]), go2 = std::log2(b.hz / partHz[j]);
          if (go * go2 > 0 && std::fabs(go) > 0.02 && std::fabs(go2) > 0.02) {  // (the same way: side by side in an interval that melts, or leaping into one)
            const int now1 = a.step - b.step, was1 = partStep[i] - partStep[j];
            c += now1 == was1 ? 0.8 * melts(now1) : std::fabs(go) > 0.3 ? 0.25 * melts(now1) : 0;
          }
        }
      }
      if (c < most) most = c, std::copy(at, at + kParts, best);
    }
    const int late = changed && !landed() && !led && rosin.unit() < 0.35 ? 1 + int(1.999 * rosin.unit()) : -1;
    for (int i = 0; i < kParts; ++i) {
      const Could& x = could[i][best[i]];
      const bool same = desk[i].on && partHz[i] > 0 && std::fabs(std::log2(x.hz / partHz[i])) < 0.005 && desk[i].note.tuning == tuning && !landed();
      partStep[i] = x.step;
      if (same) continue;  // (a common note is held)
      partHz[i] = x.hz, partCents[i] = landed() ? 0 : 3 * rosin.sym(), desk[i].tremble = 0.92 + 0.14 * rosin.unit();
      partWait[i] = 0.01 + (i ? 0.02 + 0.08 * rosin.unit() : 0) + (i == late ? 0.5 + 0.8 * rosin.unit() : 0);
    }
    melodyLeft = (1.4 + 3.6 * rosin.unit()) * slow * (1 - 0.45 * up), atHome = landed();
  }

  // ---- The piccolo among the grains: short wild phrases on the chord's notes, a second or so each, then a rest. A phrase is a run, leaps,
  // a trill between two notes or one note tongued again and again and then thrown up or down; it hurries or slackens, and may turn into another.
  Line piccolo;
  int flourish = 0;
  int quietly = 0;  // (unheard: for a measurement)
  Rng chirps;
  struct Phrase { int left = 0, shape = 0, way = 1, k = 0, back = 0; double wait = 6, apart = 0.09, hurry = 1, sounds = 0, force = 0; } chirp;
  int nextTone(int k, int way, int skip) const {
    int found = 0;
    for (int j = 0; j < 60 && found < skip; ++j) if (toneOf(k += way)) ++found;
    return found == skip ? k : -9999;
  }
  void piccolos(float* dry, float* wet, int n, double amount) {
    static constexpr double kLow = 700, kHigh = 2700;
    Phrase& c = chirp;
    // On the culmination, as in an orchestra's hit (src/orchhit.cc): it runs up the chord, is there just after the others, and falls down again.
    if (plan.on && playing && gPlays[kPiccolo] && plan.at >= plan.peak && plan.at - kDt < plan.peak) {
      flourish = 1, c.k = octaves(std::log2(1050 / anchor)), c.left = 99, c.wait = 0.04, c.way = 1;
    }
    if (flourish) {
      if (!plan.on || !playing || !gPlays[kPiccolo]) { flourish = 0, piccolo.end(), c.left = 0; return; }
      c.sounds -= kDt;
      if (piccolo.on && c.sounds < 0) piccolo.end();
      if ((c.wait -= kDt) < 0) {
        int k = nextTone(c.k, c.way, 1);
        double hz = k > -9999 ? hertz(k) : 0, away = 9;
        const bool top = c.way > 0 && (hz > 3100 || hz <= 0);
        if (top) c.way = -1, k = c.k, hz = hertz(k);
        if (hz < 1000 && c.way < 0) flourish = 0, c.left = 0, c.wait = 3;
        else if (const Tone* t = toneFor(kPiccolo, hz, true, &away); t && away < 0.62) {
          c.k = k, c.wait = top ? 0.5 : c.way > 0 ? 0.045 : 0.085, c.sounds = 0.9 * c.wait, c.force = top ? 1.2 : 0.9, lastGrain = hz;
          piccolo.begin({hz, kFluteVoice, stepsNow}, t), piccolo.quick = 0.14;
        } else flourish = 0, c.left = 0, c.wait = 3;
      }
    }
    const bool may = flourish || (playing && !solo && gPlays[kPiccolo] && amount > 0.12 && !landed());
    if (!may) c.left = 0;
    if (piccolo.on && (flourish == 0 && ((c.sounds -= kDt) < 0 || !may))) piccolo.end();
    if (may && !flourish && (c.wait -= kDt) < 0) {
      if (c.left <= 0) {  // (another phrase)
        c.left = 4 + int(10 * chirps.unit()), c.shape = int(3.999 * chirps.unit()), c.way = chirps.unit() < 0.6 ? 1 : -1;
        c.apart = 0.06 * std::exp2(1.1 * chirps.unit()), c.hurry = std::exp2(0.12 * chirps.sym()), c.force = 0.3 * chirps.sym();
        c.k = octaves(std::log2(900 * std::exp2(chirps.unit()) / anchor));
        const int near1 = nextTone(c.k, -1, 1);
        c.k = near1 > -9999 ? near1 : c.k, c.back = nextTone(c.k, c.way, 1);
      }
      int k = c.k;
      if (c.shape == 0) k = nextTone(k, c.way, 1);
      else if (c.shape == 1) k = nextTone(k, chirps.unit() < 0.5 ? 1 : -1, 2 + int(4 * chirps.unit()));
      else if (c.shape == 2) k = c.back, c.back = c.k;
      else if (c.left <= 2) k = nextTone(k, c.way, 3);
      if (chirps.unit() < 0.1) c.shape = int(3.999 * chirps.unit()), c.back = nextTone(c.k, c.way, 1);
      double hz = k > -9999 ? hertz(k) : 0, away = 9;
      if (hz > kHigh || hz < kLow) c.way = hz > kHigh ? -1 : 1, k = nextTone(c.k, c.way, 1), hz = k > -9999 ? hertz(k) : 0;  // (it turns round)
      const Tone* t = hz >= kLow && hz <= kHigh ? toneFor(kPiccolo, hz, chirps.unit() < brightly(), &away) : nullptr;
      --c.left;
      const bool last = c.left <= 0;
      const double lasts = last && chirps.unit() < 0.4 ? 0.2 + 0.25 * chirps.unit() : c.apart * (1 + 0.12 * chirps.sym());
      if (t && away < 0.5) {
        c.k = k, c.force = 0.7 * c.force + 0.6 * chirps.sym(), c.sounds = lasts * (c.shape == 3 ? 0.55 : 0.8), lastGrain = hz;
        piccolo.begin({hz, kFluteVoice, stepsNow}, t), piccolo.quick = 0.14;
      }
      c.wait = lasts, c.apart = std::clamp(c.apart * c.hurry, 0.05, 0.2);
      if (last) c.wait += (2.5 + 11 * chirps.unit() * chirps.unit()) * (1.7 - amount);
    }
    if (!piccolo.sounds()) return;
    if (piccolo.on) struckNow |= 1LL << kPiccolo;
    alignas(64) float one[kBlock];
    piccolo.render(one, n, 0, c.force, shine(), chirps);
    const Way to = way(dry, 0);
    for (int s = 0; s < n; ++s) {
      const float x = (quietly & 1 ? 0 : kPiccoloGain * (flourish ? 1.7f : 1)) * one[s];
      if (screen) screen->in[Screen::kMovers - 1][s] += 0.94f * Screen::kInto * x;
      else dry[s] += 0.5f * x, dry[kBlock + s] += 0.8f * x;
      wet[s] += 0.45f * to.wetL * x, wet[kBlock + s] += 0.4f * to.wetR * x;
    }
  }

  // ---- The timpani's rolls, the rhythms of prime numbers, the cymbals' clash
  // A roll is single strokes, the sticks in turn, faster as it grows; in a composition it is begun so that its top is on a coming spike of the
  // intensity, and the longest one leads to the culmination, where the cymbals are. A rhythm has two layers: either p and q even strokes in the
  // same time (two different primes: they meet at its beginning only), or both walk on one pulse in steps of 2, 3, 5 or 7 of it, each step
  // chosen by a chaotic map (x <- 3.93 x (1 - x)), which gives the strokes their force, too.
  Rng skins;
  struct Roll { bool on = false, last = false; double t = 0, lasts = 1, fall = 1, wait = 0, rest = 6, look = 0, top = 0.7; } roll;
  struct Layer { Mallets m; int p = 5, done = 0; double chaos = 0.3; } layer[2];
  bool beating = false, walks = false;
  double beatAt = 0, beatLasts = 0, beatRest = 3, span = 3, pulse = 0.13;
  int64_t sticks = 0;
  const Tone* otherStick(const Tone* t) {  // (the drum's other stroke, if it has one)
    if (++sticks & 1) return t;
    for (const Tone& o : gTones) if (&o != t && o.who == t->who && o.bright == t->bright && std::fabs(std::log2(o.hz / t->hz)) < 0.02) return &o;
    return t;
  }
  double drumHz() {  // (the chord's root in the timpani's range, or else the note next to it)
    double best = 0, far = 9;
    for (int k = octaves(std::log2(80 / anchor)); k <= octaves(std::log2(200 / anchor)); ++k) {
      if (!toneOf(k)) continue;
      const double d = std::fabs(std::log2(hertz(k) / 105)) + (toneOf(k) == 2 ? 0 : 2);
      if (d < far) far = d, best = hertz(k);
    }
    return best > 0 ? best : bass.note.hz > 0 ? bass.note.hz * std::exp2(std::round(std::log2(105 / bass.note.hz))) : 105;
  }
  void stroke(double lean, bool loud) {
    double away;
    const double hz = drumHz();
    const Tone* t = toneFor(kTimpani, hz, loud, &away);
    if (!t) return;
    for (Strike& q : strikes) {
      if (q.tone) continue;
      t = otherStick(t);
      q = Strike(), q.tone = t, q.ratio = hz / t->hz * (t->fs / kFs) * std::exp2(0.002 * skins.sym());
      const double side = -0.25 + 0.12 * ((sticks & 1) ? 1 : -1);
      q.l = float(lean * std::sqrt(0.5 * (1 - side))), q.r = float(lean * std::sqrt(0.5 * (1 + side)));
      if (roll.last) q.soft = 2;  // (into the culmination also when there are no grains)
      struckNow |= 1LL << kTimpani;
      return;
    }
  }
  // The build's pulse: in the same time first 2 strokes, then 3, 5, 7, 11, 13, always higher and louder.
  struct Pulse { Mallets m; double wait = 0, span = 2.4; int beat = 0; bool on = false, backwards = false; } pulsed;
  void quicken() {
    const double span = plan.before(), left = plan.on ? plan.peak - plan.at : -1, u = 1 - left / (0.75 * span);
    if (left <= 0 || u < 0) { pulsed.on = pulsed.backwards = false; return; }
    if (!pulsed.on) {
      static constexpr int kWho[] = {kPizzicato, kMarimba, kXylophone, kVibraphone};
      pulsed = Pulse(), pulsed.on = true, pulsed.m.who = kWho[int(3.999 * skins.unit())], pulsed.m.stay = 0.6, pulsed.span = std::clamp(span / 14, 1.2, 2.6);
      for (int w : kWho) if (!gPlays[pulsed.m.who]) pulsed.m.who = w;
    }
    if (!pulsed.backwards && gPlays[kCymbals]) {  // (the cymbals backwards, their stroke on the culmination)
      const Tone* t = nullptr;
      for (const Tone& o : gTones) if (o.who == kCymbals && (!t || o.len > t->len)) t = &o;
      if (t && left * t->fs < t->len - 4) {
        for (Strike& q : strikes) if (!q.tone) { q = Strike(), q.tone = t, q.at = left * t->fs, q.ratio = -t->fs / kFs, q.soft = 2, q.l = q.r = float(0.4 * kClash); break; }
        pulsed.backwards = true;
      }
    }
    if ((pulsed.wait -= kDt) > 0) return;
    static constexpr int kPrimes[] = {2, 3, 5, 7, 11, 13};
    const int p = kPrimes[std::min(5, int(6 * u))];
    pulsed.m.way = 1, pulsed.m.force = -1.2 + 1.7 * u + (pulsed.beat++ % p ? 0 : 0.4), pulsed.m.hz = 200 * std::exp2(2.2 * u + 0.25 * skins.sym());
    if (gPlays[pulsed.m.who]) hit(pulsed.m);
    pulsed.wait += pulsed.span / p;
  }
  // How much of a symphony orchestra's climax the culmination is, 0 .. 1: all of it when it is orchestral and its energy is high.
  double grand() const { return plan.on ? smooth((0.7 - P(kElectric)) / 0.35) * smooth((plan.intensity(plan.peak) - 0.4) / 0.35) : 0; }
  void boom(double lean) {  // (the concert bass drum: one stroke, on the culmination, where the timpani's roll ends)
    if (!gPlays[kBassDrum] || lean < 0.05) return;
    const Tone* t = nullptr;
    int n = 0;
    for (const Tone& o : gTones) if (o.who == kBassDrum && skins.unit() * ++n < 1) t = &o;
    if (!t) return;
    Strike* q = &strikes[1];
    for (Strike& k : strikes) if (!k.tone) { q = &k; break; }
    *q = Strike(), q->tone = t, q->ratio = t->fs / kFs, q->soft = 2, q->l = float(lean * 0.74), q->r = float(lean * 0.67);
    struckNow |= 1LL << kBassDrum;
  }
  void clash(double lean) {  // (the plates: not darkened, and as loud with grains as without)
    if (!gPlays[kCymbals]) return;
    const Tone* t = nullptr;
    int n = 0;
    for (const Tone& o : gTones) if (o.who == kCymbals && skins.unit() * ++n < 1) t = &o;
    if (!t) return;
    Strike* q = &strikes[0];
    for (Strike& k : strikes) if (!k.tone) { q = &k; break; }
    *q = Strike(), q->tone = t, q->ratio = t->fs / kFs * std::exp2(0.03 * skins.sym()), q->soft = 2;
    q->l = float(lean * 0.68), q->r = float(lean * 0.73);
    struckNow |= 1LL << kCymbals;
  }
  // The s from now to the top of a coming spike (0: none near).
  double spike() const {
    double best = 0, high = plan.intensity(plan.at) + 0.06;
    for (double d = 2; d < 6.5; d += 0.25) {
      const double t = plan.at + d, x = plan.intensity(t);
      if (t < plan.length && x > high && x > plan.intensity(t - 0.7) && x >= plan.intensity(t + 0.7)) best = d, high = x;
    }
    return best;
  }
  void drums(double amount, double slow) {
    if (!playing || solo) { roll.on = beating = false; return; }
    roll.rest -= kDt;
    const bool up1 = plan.on && plan.at < plan.peak;  // (to the culmination, and softer to the landing)
    const double left = !plan.on ? -1 : up1 ? plan.peak - plan.at : plan.length - plan.rests - plan.at;
    const bool finale = left > 0 && left < (up1 ? 4 + 3 * grand() : 3.5);
    if (gPlays[kTimpani] && finale && !roll.last) roll = Roll(), roll.on = roll.last = true, roll.lasts = std::max(0.3, left), roll.fall = 1.2, roll.top = up1 ? 0.7 + 0.8 * grand() : 0.6;
    if (gPlays[kTimpani] && !roll.on && !finale && !landed() && amount > 0.1 && roll.rest < 0 && (roll.look -= kDt) < 0) {
      roll.look = 0.25;
      const double to = plan.on ? spike() : 1.8 + 3.5 * skins.unit();
      if (to > 0 && skins.unit() < 0.3 + 0.7 * amount)
        roll.on = true, roll.last = false, roll.t = roll.wait = 0, roll.lasts = to, roll.fall = 0.5 + 1.6 * skins.unit(), roll.top = 0.45 + 0.4 * skins.unit();
    }
    if (roll.on) {
      roll.t += kDt;
      const double up = roll.t / roll.lasts, x = up < 1 ? 0.12 + 0.88 * std::pow(up, 1.7) : std::max(0.0, 1 - (roll.t - roll.lasts) / roll.fall);
      if (x <= 0.03 || !gPlays[kTimpani]) roll.on = roll.last = false, roll.rest = (7 + 16 * skins.unit()) * (1.7 - amount);
      else if ((roll.wait -= kDt) <= 0) {
        stroke(0.75 * roll.top * x * std::exp2(0.25 * skins.sym()), x * roll.top > 0.75);
        roll.wait += (1 + 0.07 * skins.sym()) / (10 + 5 * x);
      }
    }
    // the rhythms
    if (!beating) {
      if (amount > 0.15 && !landed() && (beatRest -= kDt) < 0) begin(amount, slow);
      return;
    }
    beatAt += kDt;
    bool more = false;
    for (Layer& l : layer) {
      if (beatAt > beatLasts || amount < 0.05) continue;
      more = true;
      if ((l.m.wait -= kDt) > 0) continue;
      l.chaos = 3.93 * l.chaos * (1 - l.chaos);
      const bool first = !walks && l.done % l.p == 0;
      l.m.force = first ? 0.7 : 1.6 * l.chaos - 1.3;
      ++l.done;
      if (first || l.chaos > 0.1) hit(l.m);  // (and some are left out)
      static constexpr int kPrimes[] = {2, 3, 5, 7};
      l.m.wait += walks ? pulse * kPrimes[std::min(3, int(4 * l.chaos * l.chaos))] : span / l.p;
    }
    if (!more) beating = false, beatRest = (2 + 9 * skins.unit()) * (1.6 - amount);
  }
  void begin(double amount, double slow) {
    static constexpr int kWho[] = {kTimpani, kMarimba, kWoodblock, kPizzicato, kXylophone, kCastanets, kVibraphone, kKalimba}, kHits[] = {3, 5, 7, 11, 13, 17};
    static constexpr double kOften[] = {0.34, 0.16, 0.12, 0.14, 0.07, 0.05, 0.07, 0.05};
    walks = skins.unit() < 0.45, span = (2.4 + 2.4 * skins.unit()) * std::sqrt(slow), pulse = (0.1 + 0.07 * skins.unit()) * std::sqrt(slow);
    beatLasts = walks ? 4 + 6 * skins.unit() : span * (skins.unit() < 0.5 ? 2 : 3) - 0.01, beatAt = 0;
    int was = -1, other = -1;
    for (Layer& l : layer) {
      double all = 0;
      for (int w = 0; w < 8; ++w) all += gPlays[kWho[w]] && kWho[w] != was ? kOften[w] : 0;
      if (all <= 0) { beatRest = 5; return; }
      double at = skins.unit() * all;
      int who = -1;
      for (int w = 0; w < 8; ++w) if (gPlays[kWho[w]] && kWho[w] != was) { who = kWho[w]; if ((at -= kOften[w]) < 0) break; }
      do l.p = kHits[int(5.999 * skins.unit())]; while (l.p == other);
      was = who, other = l.p;
      l.m = Mallets(), l.m.who = who, l.m.wait = 0, l.done = 0, l.chaos = 0.1 + 0.8 * skins.unit();
      l.m.stay = who == kTimpani ? 0.8 : 0.45;
      l.m.hz = who == kTimpani ? drumHz() : (who == kXylophone ? 1000 : who == kMarimba || who == kPizzicato ? 260 : 480) * std::exp2(0.5 * skins.sym());
      l.m.way = skins.unit() < 0.5 ? 1 : -1;
    }
    beating = true;
  }
  int featured = -1;
  void hit(Mallets& m) {
    Strike* q = nullptr;
    for (Strike& k : strikes) if (!k.tone) { q = &k; break; }
    if (!q) return;
    *q = Strike();
    const bool bright = dust.unit() < brightly();
    double lean = std::exp2(0.9 * m.force - 0.3), hz = m.hz;
    if (!gPlays[m.who]) return;
    if (m.who == kCastanets) {
      for (const Tone& t : gTones) if (t.who == kCastanets && (!q->tone || dust.unit() < 0.4)) q->tone = &t;
      if (!q->tone) return;
      q->ratio = q->tone->fs / kFs * std::exp2(0.12 * dust.sym()), lean *= 0.35;
    } else {
      // the next note of the chord that way; without a progression, a note that sounds, in the octave at hand
      if (progression().n) {
        int k = int(std::lround(stepsNow * std::log2(hz / anchor)));
        const int skip = dust.unit() < 0.15 + 0.4 * P(kScatter) ? 2 : 1;
        if (!(m.stay > 0 && dust.unit() < m.stay)) for (int j = 0, found = 0; j < 40 && found < skip; ++j) if (toneOf(k += m.way)) ++found;
        while (!toneOf(k) && k > -400) --k;
        hz = hertz(k);
      } else {
        Note all[kVoices + 1];
        const int n = sounding(all);
        if (!n) return;
        const double at = all[std::min(n - 1, int(dust.unit() * n))].hz;
        hz = at * std::exp2(std::round(std::log2(hz * std::exp2(0.25 * m.way) / at)));
      }
      double away;
      q->tone = toneFor(m.who, hz, bright, &away);
      if (!q->tone) return;
      if (away > 0.45) {  // (off the end of the bars: turn round, an octave back)
        m.way = hz > q->tone->hz ? -1 : 1, hz *= std::exp2(-std::round(std::log2(hz / q->tone->hz)));
        q->tone = toneFor(m.who, hz, bright, &away);
        if (away > 0.55) { q->tone = nullptr; m.hz = hz; return; }
      } else if (dust.unit() < 0.18) m.way = -m.way;
      if (m.who == kTimpani) q->tone = otherStick(q->tone);
      m.hz = hz, q->ratio = hz / q->tone->hz * (q->tone->fs / kFs), lastGrain = hz;
      lean *= std::min(1.0, std::pow(700 / hz, 0.35));
    }
    if (m.who == featured) lean *= 1.45;
    else if (featured >= 0 && m.who != kTimpani) lean *= 0.8;
    struckNow |= 1LL << m.who;
    const double side = std::clamp((0.3 + 0.6 * P(kScatter)) * std::sin(2.3 * std::log2(m.hz) + 1.7 * m.who) + 0.15 * dust.sym(), -0.95, 0.95);
    if (m.who == kTimpani) q->l = float(lean * std::sqrt(0.5 * (1 - side))), q->r = float(lean * std::sqrt(0.5 * (1 + side)));  // (it stands on the stage)
    else seatIn(q, lean, side);
  }

  // The cello's line: it comes in after the contrabass has begun a note, a chord's note above it, mostly near its own last one and against the
  // contrabass's direction; phrases of a few notes, then it listens.
  Line cello;
  Rng bowing;
  double lastBassHz = 0, bassWay = 0;
  void family() {  // (who of the flutes plays the phrase that begins: of the phrases the piccolo has only one in fifty, low and faint: its place is among the grains, piccolos(); the alto flute somewhat more, the bass flute a sixth: that one in front, the pads stepping back)
    const double u = bowing.unit();
    flute.relative = 0;
    if (u < 0.02 && gPlays[kPiccolo]) flute.relative = kPiccolo;
    else if (u < 0.2 && gPlays[kBassFlute]) flute.relative = kBassFlute;
    else if (u > 0.74 && gPlays[kAltoFlute]) flute.relative = kAltoFlute;
    double away = 9;
    if (flute.relative && !toneFor(flute.relative, 500, false, &away)) flute.relative = 0;
  }
  void duet() {
    if (bass.on && bass.note.hz != lastBassHz && bass.note.slid >= 1) { if (lastBassHz > 0 && std::fabs(std::log2(bass.note.hz / lastBassHz)) > 0.03) bassWay = bass.note.hz > lastBassHz ? 1 : -1; lastBassHz = bass.note.hz; }
    if (solo) return;
    const bool may = playing && gPlays[kCello] && playsGround != kSoloCello && P(kBloom) > 0.05 && P(kBassShare) > 0.02;
    if (!may) { if (cello.on) cello.end(); return; }
    const double slow = std::exp2(1.6 * (0.5 - P(kPace)));
    if (cello.on) {
      if (cello.age < cello.stays && !(stray(cello.note) && cello.age > 0.5)) return;
      if (--cello.left <= 0) { cello.end(), cello.rest = (2.5 + 9 * bowing.unit() * bowing.unit()) * slow * (1 + 2 * wired()); return; }
    } else {
      if ((cello.rest -= kDt) > 0 || !bass.on || bass.age < 0.5) return;
      cello.left = 2 + int(4.5 * bowing.unit());
    }
    Note all[kVoices + 1];
    const int m = sounding(all, -4), lo = int(std::ceil(stepsNow * std::log2(82 / anchor))), hi = int(std::floor(stepsNow * std::log2(430 / anchor)));
    const double was = cello.note.hz > 0 ? cello.note.hz : 165;
    double most = -1e9;
    Note pick;
    for (int k = lo; k <= hi; ++k) {
      if (progression().n && !toneOf(k)) continue;
      const Note c{hertz(k), kBassVoice, stepsNow, k, tuning};
      const double leap = std::log2(c.hz / was), over = bass.on ? std::log2(c.hz / bass.note.hz) : 1;
      if (over < 0.4 || std::fabs(leap) < 0.02) continue;
      double r1 = 0;
      for (int i = 0; i < m; ++i) r1 += rough(c, all[i]);
      const double score = -1.1 * r1 / std::max(1, m) * (1.4 - tension) - 2.2 * std::fabs(std::fabs(leap) - 0.17) - 0.5 * std::fabs(std::log2(c.hz / 185)) + (leap * bassWay < 0 ? 0.35 : 0) - (cyclic(over) < 0.02 ? 0.5 : 0)
                         - 0.22 * std::log(-std::log(std::clamp(bowing.unit(), 1e-9, 1 - 1e-9)));
      if (score > most) most = score, pick = c;
    }
    double away;
    const Tone* t = most > -1e8 ? toneFor(kCello, pick.hz, bowing.unit() < brightly(), &away) : nullptr;
    if (!t || away > 0.5) { cello.end(), cello.rest = 2; return; }
    cello.begin(pick, t), cello.stays = (1.6 + 4.2 * bowing.unit() * (0.4 + bowing.unit())) * slow, cello.tremble = 0.93 + 0.14 * bowing.unit();
  }

  // A line that is like itself at every size: an arc to its culmination, on it smaller arcs with culminations of their own, on them smaller
  // ones, each generation about a third as long and `keep` times as high (1: a pink spectrum), until they would be shorter than `least` s.
  // At the culmination all the generations have theirs, so that nothing else is as high. 0 .. 1, without corners.
  struct Arc { double a, b, c, h; };
  static double hill(double x) { x = std::clamp(x, 0.0, 1.0); return x * x * (3 - 2 * x); }
  static void fractal(float* out, int n, double length, double peak, double least, double keep, bool whole, Rng& r, double deep = 0, double before = 0, double after = 0) {
    std::vector<Arc> now{{-before, length + after, peak, 1}}, next;
    std::vector<double> sum(size_t(n) + 1, deep > 0 ? 1.0 : 0.0);  // (deep: the generations multiply, each hollow this share down; or else they add)
    double all = 0, high = 1;
    for (int g = 0; g < 7; ++g) {
      if (g > 0 || whole) {
        all += high;
        size_t i = 0;
        for (int k = 0; k <= n; ++k) {
          const double t = length * k / n;
          while (i + 1 < now.size() && t > now[i].b) ++i;
          const Arc& q = now[i];
          const double y = q.h * (t < q.c ? hill((t - q.a) / (q.c - q.a)) : hill((q.b - t) / (q.b - q.c)));
          if (deep > 0) sum[size_t(k)] *= 1 - deep * high * (1 - y);
          else sum[size_t(k)] += high * y;
        }
        high *= keep;
      }
      if (length / double(now.size()) < 1.7 * least) break;
      next.clear();
      for (const Arc& q : now) {
        const int parts = q.b - q.a < 2 * least ? 1 : std::min(int((q.b - q.a) / least), 2 + int(2.3 * r.unit()));
        double w[5], total = 0, at = q.a;
        double kept[5], best = 9;
        for (int go = 0; go < 14; ++go) {  // (cut so that a culmination does not lie at the edge of its arc)
          double all1 = 0, from = q.a, worst = 0;
          for (int i = 0; i < parts; ++i) all1 += w[i] = 0.6 + 0.8 * r.unit();
          for (int i = 0; i < parts; ++i) {
            const double long1 = (q.b - q.a) * w[i] / all1;
            if (q.c >= from && q.c < from + long1) worst = std::fabs((q.c - from) / long1 - 0.6);
            from += long1;
          }
          if (worst < best) best = worst, total = all1, std::copy(w, w + parts, kept);
        }
        std::copy(kept, kept + parts, w);
        for (int i = 0; i < parts; ++i) {
          const double to = i == parts - 1 ? q.b : at + (q.b - q.a) * w[i] / total, long1 = to - at;
          const bool here = q.c >= at && q.c < to;  // (its parent's culmination is in it: its own, too)
          next.push_back({at, to, here ? std::clamp(q.c, at + 0.02 * long1, to - 0.02 * long1) : at + long1 * (0.45 + 0.35 * r.unit()), here ? 1 : 0.45 + 0.5 * r.unit()});
          at = to;
        }
      }
      now.swap(next);
    }
    for (int k = 0; k <= n; ++k) out[k] = float(deep > 0 ? sum[size_t(k)] : sum[size_t(k)] / std::max(all, 1e-9));
  }

  // ---- A composition: so long, with its culmination there. One fractal line of intensity rises to it and falls to the end; five more
  // such lines, slower ones, each with its culmination at another time, lead the tension, the brightness, the electronics, the grains and the
  // motion; the other
  // knobs travel along a few directions at right angles to each other through their space (each direction a mixture of them all), and how far
  // along each is a sum of slow waves, from the whole piece's length down to a minute or so, with a pink spectrum. The farther the intensity,
  // the farther from the middle. Of 16 such journeys the one is played that comes back near itself the least. Time runs faster around the
  // culmination. The scale and the chords change at a few joints, one of them the culmination itself.
  struct Plan {
    static constexpr int kWays = 5, kWaves = 10, kGrid = 256, kMost = 12, kFine = 8192, kLines = 5, kCoarse = 1024;
    static constexpr double kHome = 0.54;  // (the intensity of the last chord)
    bool guided = false;  // (its lines are given, not made up)
    double rests = 20, close = 1;  // (s from the landing to the end; the size of what leads to it)
    int climb = 0, landing = 1;
    enum { kTension, kBrightness, kWire, kDust, kMotion };
    float heat[kFine + 1] = {}, line[kLines][kCoarse + 1] = {};
    static double read(const float* x, int n, double u) {
      const double at = std::clamp(u, 0.0, 1.0) * n;
      const int k = std::min(n - 1, int(at));
      return x[k] + (x[k + 1] - x[k]) * (at - k);
    }
    // The build to the culmination (0 .. 1, a smaller one to the landing), the wide chord on it, the last chord's falling apart.
    bool climbing = false;  // (the contrabass before the culmination: up step by step, or else a pedal on the 5)
    double before() const { return std::min(40.0, 0.35 * peak); }
    double build(double t) const {
      const double land = length - rests, a = t < peak ? hill((t - peak + before()) / before()) : 1 - hill((t - peak) / 5);
      return std::max(a, 0.5 * (t < land ? hill((t - land + 9 * close) / (9 * close)) : 1 - hill((t - land) / 4)));
    }
    double lush(double t) const { return hill((t - peak + 1.5) / 3) * (1 - hill((t - peak - 8) / 20)); }
    double out(double t) const { return hill((t - length + rests) / (0.6 * rests)); }
    static double rise(double u) { return hill(u); }
    double lead(int j, double t) const { return read(line[j], kCoarse, t / length); }
    bool on = false, mine = true;  // (mine: the bloom is the plan's, until the player takes it)
    double at = 0, length = 540, peak = 334, base[kPlaces] = {}, lean[kPlaces] = {}, begin[kPlaces] = {}, way[kWays][kPlaces] = {}, amp[kWays][kWaves] = {}, phase[kWays][kWaves] = {}, warp[kGrid + 1] = {};
    int waves = 5, joints = 0, joint = 0, progress[kMost] = {};
    double start[kMost] = {}, steps[kMost] = {};
    float bloom = 0;
    void shape() {  // (the pads begin; the grains build up to the culmination; there both carry the chord, for the grains are its notes, too; long ones speak the last chord)
      for (int k = 0; k <= kCoarse; ++k) {
        const double t = length * k / kCoarse, b = build(t), w = lush(t), o = out(t), begin1 = 1 - hill(t / (0.12 * length));
        auto to = [&](int j, double x, double share) { line[j][k] += float(share * (x - line[j][k])); };
        to(kDust, 0.05, 0.85 * begin1), to(kDust, 1, 0.9 * b), to(kDust, 0.5, 0.8 * w), to(kDust, 0.6, o);
        to(kBrightness, 1, 0.6 * b), to(kBrightness, 0.75, 0.6 * w), to(kBrightness, 0.1, 0.8 * o), to(kMotion, 1, 0.7 * b), to(kMotion, 0.1, 0.8 * o), to(kTension, 1, 0.8 * b), to(kTension, 0, o);
      }
    }
    double intensity(double t) const { return read(heat, kFine, t / length); }
    void heats(Rng& r) {
      fractal(heat, kFine, length, peak, std::clamp(length / 60, 7.0, 12.0), 0.96, false, r, 0.62);
      for (int k = 0; k <= kFine; ++k) {  // (the spikes reach up to a broad arc, each hollow between at every size about half down)
        const double t = length * k / kFine, arc = t < peak ? hill(t / peak) : hill((length - t) / (length - peak));
        heat[k] = float(std::pow(arc, 0.55) * std::pow(heat[k], 0.5));
        // (into the landing: up to it once more, and down from it to the contrabass)
        const double land = length - rests, first = land - 26 * close, in = hill((t - first) / (6 * close));
        const double end = t < land ? 0.34 + (kHome - 0.34) * hill((t - land + 9 * close) / (9 * close)) : kHome * std::pow(hill((length - t) / rests), 0.8);
        heat[k] = float(heat[k] + in * (end - heat[k]));
      }
    }
    void lines(Rng& r) {
      int order[kLines] = {0, 1, 2, 3, 4};
      for (int i = kLines - 1; i > 0; --i) std::swap(order[i], order[std::min(i, int((i + 1) * r.unit()))]);
      for (int j = 0; j < kLines; ++j) {
        fractal(line[j], kCoarse, length, length * (0.05 + 0.9 * (order[j] + 0.2 + 0.6 * r.unit()) / kLines), std::max(14.0, length / 20), 0.5, true, r, 0, length * 0.9 * r.unit(), length * 0.9 * r.unit());  // (its great arc begins before the piece and ends after it: it need not start or end low)
        if (r.unit() < (j == kWire || j == kDust ? 0.5 : 0.25)) for (float& x : line[j]) x = 1 - x;  // (or a hollow instead of a summit)
        float lo = 1, hi = 0;
        for (float x : line[j]) lo = std::min(lo, x), hi = std::max(hi, x);
        for (float& x : line[j]) x = (x - lo) / std::max(hi - lo, 1e-6f);
      }
    }
    double turned(double t) const {  // (the time as the waves run, 0 .. 1)
      const double x = std::clamp(t / length, 0.0, 1.0) * kGrid;
      const int k = std::min(kGrid - 1, int(x));
      return warp[k] + (warp[k + 1] - warp[k]) * (x - k);
    }
    void place(double t, double* x) const {
      const double w = turned(t), a = intensity(t), far = 0.3 + 0.5 * a;
      double c[kWays] = {};
      for (int j = 0; j < kWays; ++j) for (int n = 0; n < waves; ++n) c[j] += amp[j][n] * std::cos(M_PI * (n + 1) * w + phase[j][n]);
      for (int k = 0; k < kPlaces; ++k) {
        double y = base[k] + lean[k] * (a - 0.4);
        for (int j = 0; j < kWays; ++j) y += far * way[j][k] * c[j];
        x[k] = 0.5 + 0.5 * std::tanh(2.2 * (y - 0.5));
      }
      const double motion = lead(kMotion, t), b = build(t), wide = lush(t), o = out(t);
      auto to = [&](int k, double y, double share) { x[k] += share * (y - x[k]); };
      to(kGrainSize, 0.15, 0.8 * b), to(kGrainSize, 0.95, o), to(kScatter, 0.95, 0.8 * b), to(kRegister, 0.85, 0.7 * b), to(kRegister, 0.45, 0.6 * wide);
      to(kWidth, 0.95, std::max(0.8 * b, 0.9 * wide)), to(kDensity, 0.95, std::max(0.6 * b, 0.9 * wide)), to(kBassShare, 0.95, std::max({b, wide, o})), to(kSpace, 0.85, 0.8 * o);
      x[kBright] = 0.05 + 0.72 * lead(kBrightness, t) + 0.2 * a, x[kElectric] = 0.03 + 0.94 * lead(kWire, t), x[kGrains] = 0.03 + 0.94 * lead(kDust, t);
      if (guided) x[kBright] = lead(kBrightness, t), x[kElectric] = lead(kWire, t), x[kGrains] = lead(kDust, t);
      x[kPace] = 0.12 + 0.68 * motion + 0.18 * a, x[kChordTime] = 0.7 - 0.45 * motion - 0.1 * a;
    }
  };
  Plan plan;
  static constexpr int kDrawn = 320, kThin = 96;
  // Guidance (GUIDANCE.md): tension, brightness, electronic, grains, motion and solo over the whole length, and the cues' times (s).
  static constexpr int kGuideGrid = 2048, kGuideCues = 512;
  enum { kSide = 6, kHeight, kSpread, kGuided };  // (its last three lines: where the picture's light is; -1: no picture)
  float guideLines[kGuided][kGuideGrid + 1] = {}, guideAt[kGuideCues] = {};
  bool guided() const { return plan.on && plan.guided; }
  float drawn[1 + kDrawn + Plan::kLines * kThin + 1 + 2 * Plan::kMost + 3] = {};
  bool over = false;
  // Small waves on a guidance line between its cues: pink, each octave of periods, 24 s down to 1.5 s, with the same power; none on a cue, and
  // the smaller the nearer the line is to 0 or 1, which stay what they are. The highest cue stays the highest (most).
  void ripple(float* x, int n, double length, int cues, double most) {
    static constexpr int kSizes = 5;
    static constexpr double kDepth = 0.45;  // (rms, a share of x (1 - x): 0.11 on the middle)
    const double least = std::max(1.5, 3 * length / n);
    double from[kSizes], to[kSizes], turn[kSizes];
    for (int i = 0; i < kSizes; ++i) from[i] = swells.sym(), to[i] = swells.sym(), turn[i] = swells.unit();
    for (int k = 0, c = 0; k <= n; ++k) {
      const double t = length * k / n;
      double sum = 0;
      for (int i = 0; i < kSizes; ++i) {
        turn[i] += length / n / (0.5 * least * (1 << i));  // (from a crest to a hollow: half a period)
        if (turn[i] >= 1) turn[i] -= std::floor(turn[i]), from[i] = to[i], to[i] = swells.sym();
        sum += from[i] + (to[i] - from[i]) * hill(turn[i]);
      }
      while (c < cues && guideAt[c] <= t) ++c;
      const double before = c ? t - guideAt[c - 1] : 1e9, after = c < cues ? guideAt[c] - t : 1e9, gap = c && c < cues ? guideAt[c] - guideAt[c - 1] : 6;
      const double near = hill(std::min(before, after) / std::min(3.0, 0.3 * gap)), rms = std::sqrt(kSizes * 0.25);
      const double y = x[k] + near * kDepth * x[k] * (1 - x[k]) * std::clamp(sum / rms, -2.0, 2.0);
      x[k] = float(std::clamp(y, 0.0, std::max(most, double(x[k]))));
    }
  }
  void compose(double length, double peak, int cues = 0) {  // (cues: how many of guideAt, with guideLines: guided)
    if (length <= 0) { plan.on = false; return; }
    Plan p;
    p.length = std::clamp(length, 60.0, 10800.0), p.peak = std::clamp(peak, 0.1 * p.length, 0.95 * p.length);
    p.length = std::max(p.length, p.peak + p.rests + 15);  // (the last chord has its time: rather a somewhat longer piece)
    if (cues > 0) {  // (to the second as long as it says: the last chord takes what there is)
      p.guided = true, p.length = std::clamp(length, 30.0, 10800.0), p.peak = std::clamp(peak, 0.1 * p.length, 0.95 * p.length);
      p.rests = std::min(20.0, 0.5 * (p.length - p.peak));
    }
    p.close = std::clamp((p.length - p.peak - p.rests - 3) / 35, 0.02, 1.0);
    p.climbing = swells.unit() < 0.5, p.climb = int(3.999 * swells.unit()), p.landing = (p.climb + 1 + int(2.999 * swells.unit())) & 3;
    tonic = anchor * std::exp2(key / stepsNow), led = nullptr;
    screen.reset(p.guided && guideLines[kSide][0] >= 0 ? new Screen : nullptr);
    if (p.guided) {
      for (int k = 0; k <= Plan::kFine; ++k) p.heat[k] = float(1 - Plan::read(guideLines[5], kGuideGrid, double(k) / Plan::kFine));
      for (int j = 0; j < Plan::kLines; ++j) for (int k = 0; k <= Plan::kCoarse; ++k) p.line[j][k] = float(Plan::read(guideLines[j], kGuideGrid, double(k) / Plan::kCoarse));
      const float top = *std::max_element(p.heat, p.heat + Plan::kFine + 1);
      ripple(p.heat, Plan::kFine, p.length, cues, 0.97 * top);
      for (auto& line : p.line) ripple(line, Plan::kCoarse, p.length, cues, 1);
    } else p.heats(swells);
    for (int k = 0; k < Plan::kGrid; ++k) p.warp[k + 1] = p.warp[k] + 0.55 + 0.9 * p.intensity((k + 0.5) / Plan::kGrid * p.length);
    for (double& w : p.warp) w /= p.warp[Plan::kGrid];
    p.waves = std::clamp(int(std::lround(p.length / 75)), 3, Plan::kWaves);
    std::fill(p.base, p.base + kPlaces, 0.5);
    p.base[kBreath] = 0.3, p.base[kSpace] = 0.6, p.base[kBassShare] = 0.6;
    p.lean[kDensity] = 0.45, p.lean[kFluteShare] = 0.25, p.lean[kSpace] = -0.15, p.lean[kShimmer] = 0.15;
    for (int k = 0; k < kPlaces; ++k) p.begin[k] = gParam[k];
    auto led = [](int k) { return k == kBright || k == kElectric || k == kGrains || k == kPace || k == kChordTime; };
    auto draw = [&](Plan& q) {
      if (!q.guided) q.lines(swells), q.shape();
      for (int j = 0; j < Plan::kWays; ++j) {
        double sum = 0, e = 0;
        for (int k = 0; k < kPlaces; ++k) q.way[j][k] = leaps(k) || led(k) ? 0 : swells.sym() + swells.sym() + swells.sym();
        for (int i = 0; i < j; ++i) {  // (at right angles to those before)
          sum = 0;
          for (int k = 0; k < kPlaces; ++k) sum += q.way[j][k] * q.way[i][k];
          for (int k = 0; k < kPlaces; ++k) q.way[j][k] -= sum * q.way[i][k];
        }
        for (double y : q.way[j]) e += y * y;
        for (double& y : q.way[j]) y /= std::sqrt(e + 1e-12);
        e = 0;
        for (int n = 0; n < q.waves; ++n) q.amp[j][n] = (0.6 + 0.8 * swells.unit()) / std::sqrt(n + 1.0), q.phase[j][n] = M_PI * swells.sym(), e += 0.5 * q.amp[j][n] * q.amp[j][n];
        for (int n = 0; n < q.waves; ++n) q.amp[j][n] /= std::sqrt(e);
      }
    };
    double most = -1;
    for (int c = 0; c < 16; ++c) {
      Plan q = p;
      draw(q);
      double x[16][kPlaces], score = 0;
      for (int i = 0; i < 16; ++i) q.place((i + 0.5) / 16 * q.length, x[i]);
      for (int i = 0; i < 16; ++i) {
        double near = 9;
        for (int j = 0; j < 16; ++j) if (std::abs(i - j) > 1) near = std::min(near, apart(x[i], x[j]));
        score += near;
      }
      if (score > most) most = score, plan = q;
    }
    // the joints
    const int n = std::clamp(int(std::lround(plan.length / 85)), 3, Plan::kMost - 1);
    double used[Plan::kMost];
    int top = 1;
    const double wPeak = plan.turned(plan.peak);
    for (int i = 0; i < n; ++i) used[i] = i ? (i + 0.35 * swells.sym()) / n : 0;
    for (int i = 1; i < n; ++i) if (std::fabs(used[i] - wPeak) < std::fabs(used[top] - wPeak)) top = i;
    used[top] = wPeak, plan.joints = n, plan.joint = 0;
    for (int i = 0; i < n; ++i) {
      double t = 0;
      while (t < plan.length && plan.turned(t) < used[i] - 1e-9) t += plan.length / 2048;
      plan.start[i] = i == top ? plan.peak : std::min(t, plan.length - plan.rests - 30 * plan.close), plan.steps[i] = i ? 0 : home, plan.progress[i] = i ? 0 : int(std::lround(gParam[kProgress]));
    }
    if (plan.guided) for (int i = 1; i < n; ++i) {  // (the scale changes on a cue, if one is near)
      if (i == top) continue;
      const double lo = plan.start[i - 1] + 8, hi = std::min(i + 1 < n ? plan.start[i + 1] - 8 : 1e9, plan.length - plan.rests - 28 * plan.close);
      double near = 0.12 * plan.length, to = plan.start[i];
      for (int c = 0; c < std::min(cues, kGuideCues); ++c) if (guideAt[c] > lo && guideAt[c] < hi && std::fabs(guideAt[c] - plan.start[i]) < near) near = std::fabs(guideAt[c] - plan.start[i]), to = guideAt[c];
      plan.start[i] = to;
    }
    for (int i = 1; i < n; ++i) {
      double best = -1;
      for (double q : kTunings) {  // (one that has not been, preferably far from the last)
        double near = 9;
        for (int j = 0; j < i; ++j) near = std::min(near, std::fabs(std::log2(q / plan.steps[j])));
        const double score = near < 0.03 ? 0 : std::min(near, 0.35) + 0.3 * swells.unit();
        if (score > best) best = score, plan.steps[i] = q;
      }
      static constexpr int kHeights[] = {8, 9, 5, 0};  // (at the culmination: major thirds, virtual pitch, thirds, free)
      do plan.progress[i] = i == top ? kHeights[int(3.999 * swells.unit())] : i == n - 1 ? (swells.unit() < 0.5 ? 1 : 7) : int(swells.unit() * (kProgressions - 0.001)); while (plan.progress[i] == plan.progress[i - 1]);
    }
    plan.on = true, over = arc = false, gone = goAt = 1, stageAt = stageLasts, plan.bloom = gParam[kBloom], bored = 0;
    if (plan.guided) { gParam[kBloom] = plan.bloom = float(plan.intensity(0)); if (!playing) lastly = 0; }
    drawn[0] = float(plan.length);
    float* d = drawn + 1;
    for (int i = 0; i < kDrawn; ++i) *d++ = float(plan.intensity(i / (kDrawn - 1.0) * plan.length));
    for (int j = 0; j < Plan::kLines; ++j) for (int i = 0; i < kThin; ++i) *d++ = float(plan.lead(j, i / (kThin - 1.0) * plan.length));
    *d++ = float(n);
    for (int i = 0; i < n; ++i) *d++ = float(plan.start[i] / plan.length), *d++ = float(plan.steps[i]);
    d = drawn + 826, d[0] = float(plan.length - plan.rests), d[1] = float(plan.climb), d[2] = float(plan.landing);
  }
  // ---- A rising tension and the culminations, as they are heard. rising: 0 .. 1, how much the tension goes up from 2 s ago to 5 s from now
  // (in a composition its course is known), and the build to the culmination; the pads and the strings go higher with it, and an arpeggio
  // climbs (climber()). glow: 1 on the culmination, less on the smaller summits, where the tension and the intensity are both high: brighter,
  // with more shimmer and more of the highest octaves, over what the knobs say; they stay as they are, and one that is held is left alone.
  double rising = 0, glow = 0, summit = 0;
  void courses() {
    double up = 0, top = 0, most = 0;
    if (plan.on && playing && !solo && !landed()) {
      auto tense = [&](double t) { return plan.lead(Plan::kTension, std::clamp(t, 0.0, plan.length - plan.rests)); };
      const double free = 1 - Plan::rise((plan.at - plan.length + plan.rests + 36 * plan.close) / 8);  // (not to the landing: the turn there has its own dissonance)
      up = smooth((tense(plan.at + 5) - tense(plan.at - 2) - 0.1) / 0.4) * free;
      if (plan.at < plan.peak) up = std::max(up, 0.9 * plan.build(plan.at));
      most = Plan::rise((plan.at - plan.peak + 2.5) / 2.5) * (1 - Plan::rise((plan.at - plan.peak - 5) / 14));
      top = std::max(most, 0.6 * free * smooth((std::sqrt(tense(plan.at) * plan.intensity(plan.at)) - 0.55) / 0.35));
    }
    rising += (up - rising) * kDt / 0.6, glow += (top - glow) * kDt / 0.5, summit += (most - summit) * kDt / 0.3;
  }
  double shine() const { return gHeld[kBright] ? P(kBright) : P(kBright) + (1 - P(kBright)) * (0.2 * rising * (1 - glow) + 0.6 * glow); }  // (the brightness as heard)
  double glitter() const { return gHeld[kShimmer] ? P(kShimmer) : P(kShimmer) + std::max(0.0, 0.95 - P(kShimmer)) * 0.8 * glow; }

  void onward() {  // (once a block)
    courses();
    if (!plan.on || !playing) return;
    plan.at += kDt;
    if (plan.at >= plan.peak && plan.at - kDt < plan.peak) clash(kClash), boom(kBoom * grand());
    if (plan.at >= plan.length) {
      plan.on = playing = false, over = true, since = 0;
      if (plan.mine) gParam[kBloom] = 0.04f;  // (what is played next begins with the contrabass)
      flute.end(), bass.end(), cello.end(), piccolo.end();
      for (Pad& p : pads) p.held = false;
      return;
    }
    double x[kPlaces];
    plan.place(plan.at, x);
    const double in = smooth(plan.at / (plan.guided ? 1.5 : 8));
    for (int k = 0; k < kPlaces; ++k) {
      if (leaps(k) || gHeld[k]) continue;
      gParam[k] = float(plan.begin[k] + (x[k] - plan.begin[k]) * in);
    }
    if (std::fabs(gParam[kBloom] - plan.bloom) > 1e-4) plan.mine = false;
    const double heat1 = landed() && !plan.guided ? Plan::kHome : plan.intensity(plan.at);  // (all stay on the last chord; it fades as one: lastly)
    if (plan.mine) gParam[kBloom] = plan.bloom = plan.at < 8 && !plan.guided ? float(plan.bloom * (1 - kDt / 2) + kDt / 2 * heat1) : float(plan.bloom + (heat1 - plan.bloom) * kDt / 1.2);
    if (plan.joint + 1 < plan.joints && plan.at >= plan.start[plan.joint + 1]) {
      const int i = ++plan.joint;
      ++places;
      if (!gHeld[kSteps]) gParam[kSteps] = float(plan.steps[i]);
      if (!gHeld[kProgress]) gParam[kProgress] = float(plan.progress[i]);
    }
  }

  void events() {
    // the wish: between calm and tense, a slow wave without a period (noise through two leaky integrators)
    const double tau = 8 * std::pow(12.0, P(kWave)), q = kDt / tau;
    wave1 += -q * wave1 + std::sqrt(2 * q) * dice.sym() * 1.732, wave += q * 2 * (wave1 - wave);
    const double lo = std::min(P(kCalm), P(kTense)), hi = std::max(P(kCalm), P(kTense));
    const Progression& g = progression();
    const double w = 0.5 + 0.5 * std::tanh(1.6 * wave), part0 = g.n ? 0.8 * (g.heard ? heardChord : g.chords[std::min(chordAt, g.n - 1)]).tension + 0.2 * w : w;
    const double part = plan.on ? 0.35 * part0 + 0.4 * plan.lead(Plan::kTension, plan.at) + 0.25 * plan.intensity(plan.at) : part0;  // (within the wishes)
    wish = led ? led->chords[chordAt].tension * (guided() ? std::max(0.35, plan.lead(Plan::kTension, plan.at)) : std::max(hi, 0.5)) : guided() ? plan.lead(Plan::kTension, plan.at) : lo + (hi - lo) * part * std::min(1.0, 0.3 + P(kBloom));
    if (playing && g.n && (chordLeft -= kDt) < 0) nextChord();
    const float forget = float(std::exp(-kDt / 45));
    for (float& u : usedInterval) u *= forget;
    for (float& u : usedPitch) u *= forget;
    sample();
    consider();
    if (!playing || solo || search.on) return;
    const double z = alone();
    if (landed()) {  // (it stays: the voices go one by one, the contrabass last)
      if (fluteTurn && flute.on && stray(flute.note)) { fluteTurn = false; seek(kFluteVoice, -1); return; }
      if (bassTurn || !bass.on) { if (bass.on || (bass.rest -= kDt) < 0) bass.rest = 1, bassTurn = true, seek(kBassVoice, -1); if (search.on) return; }
      bass.stays = 1e9;
      if (flute.on && !stray(flute.note)) flute.stays = 1e9;
      if (cello.on && !stray(cello.note)) cello.stays = 1e9;
    }
    if (bass.on && bass.age > 0.6 && !landed() && nextSolo() != playsGround) bassTurn = true;  // (another takes over)
    if (bassTurn && bass.on) { seek(kBassVoice, -1); return; }
    if (fluteTurn) { fluteTurn = false; if (flute.on && stray(flute.note)) { seek(kFluteVoice, -1); return; } }
    if (bass.on && bass.age > bass.stays) {
      if (dice.unit() < 0.8 * z) { seek(kBassVoice, -1); return; }  // (on its own it plays lines, not only the ground)
      bass.end(), bass.rest = (0.4 + 9 * dice.unit()) * (1.4 - P(kBassShare)) * (1 - 0.9 * z);
    }
    if (flute.on && flute.age > flute.stays) {
      if (phrase > 0) { --phrase; seek(kFluteVoice, -1); return; }
      flute.end(), flute.rest = (3 + 14 * dice.unit()) * (1.35 - P(kFluteShare));
    }
    if (!bass.on && (P(kBassShare) > 0.02 || P(kBloom) < 0.12 || isAlone) && (bass.rest -= kDt) < 0) { bass.rest = 1; seek(kBassVoice, -1); return; }
    if (!flute.on && !landed() && P(kFluteShare) > 0.02 && P(kBloom) > 0.25 && (flute.rest -= kDt) < 0) { flute.rest = 1, phrase = int(4 * dice.unit() * dice.unit() + P(kFluteShare)); family(); seek(kFluteVoice, -1); return; }
    if ((nextEvent -= kDt) > 0) return;
    int held = 0, oldest = -1, astray = -1;
    for (int i = 0; i < kPads; ++i)
      if (pads[i].on && pads[i].held) { ++held; if ((stray(pads[i].note) || (landed() && shaky(pads[i]))) && (astray < 0 || pads[i].age > pads[astray].age)) astray = i; if (oldest < 0 || pads[i].age - pads[i].stays > pads[oldest].age - pads[oldest].stays) oldest = i; }
    const int want = padsWanted();
    const double slow = std::exp2(2.4 * (0.5 - P(kPace)));
    nextEvent = (held < want ? 0.9 : 2.6) * slow * (1 - 0.45 * rising) * (0.5 + dice.unit());
    if (led && astray >= 0) {  // (in a turn the new chord first, quickly)
      nextEvent = 0.06 + 0.12 * dice.unit();
      if (held > want + 1) pads[astray].held = false;
      else seek(kPad, astray);
      return;
    }
    if (held > want) { pads[oldest].held = false, nextEvent = std::min(nextEvent, 1.6); return; }
    if (astray >= 0) { nextEvent = (0.2 + 0.4 * dice.unit()) * std::clamp(chordSecs() / 12, 0.35, 1.5); seek(kPad, astray); return; }  // (the new chord, one voice after another)
    if (held < want) seek(kPad, -1);
    else if (held && !landed()) seek(kPad, oldest);
  }

  // ---- The boredom, and where to go
  void travel(bool pushed) {
    double here[kPlaces];
    for (int k = 0; k < kPlaces; ++k) here[k] = from[k] = unitOf(k, P(k));
    double best = -1e9;
    for (int t = 0; t < 40; ++t) {
      double c[kPlaces];
      for (int k = 0; k < kPlaces; ++k) c[k] = gHeld[k] ? here[k] : dice.unit() < 0.7 ? 0.04 + 0.92 * dice.unit() : here[k];
      if (!gHeld[kSteps]) c[kSteps] = unitOf(kSteps, dice.unit() < 0.6 ? kTunings[int(dice.unit() * 13.999)] : std::round(100 * kStepsLo * std::pow(kStepsHi / kStepsLo, dice.unit())) / 100);
      if (!gHeld[kProgress]) c[kProgress] = std::min(kProgressions - 1, int(dice.unit() * kProgressions)) / double(kProgressions - 1);
      if (!gHeld[kChordTime]) c[kChordTime] = 0.15 + 0.6 * c[kChordTime];
      if (!gHeld[kVibrato]) c[kVibrato] = 0.25 + 0.6 * c[kVibrato];
      if (!gHeld[kRegister]) c[kRegister] = 0.1 + 0.75 * c[kRegister];
      if (!gHeld[kDensity]) c[kDensity] = 0.15 + 0.8 * c[kDensity];
      if (!gHeld[kSpace]) c[kSpace] = 0.35 + 0.6 * c[kSpace];
      double nearest = 1e9;
      for (const auto& past : trail) nearest = std::min(nearest, apart(c, past.data()));
      bool been = false;  // (a tuning is not come back to: none within a fifth of a step of one before)
      for (const auto& past : trail) been = been || std::fabs(kStepsLo * (std::pow(kStepsHi / kStepsLo, past[kSteps]) - std::pow(kStepsHi / kStepsLo, c[kSteps]))) < 0.2;
      const double score = nearest - (been && !gHeld[kSteps] ? 1 : 0) - 0.5 * std::fabs(apart(c, here) - 0.42);  // (far from all that has been, a middling way from here)
      if (score > best) best = score, std::copy(c, c + kPlaces, to);
    }
    trail.push_back(std::vector<double>(to, to + kPlaces));
    if (trail.size() > 400) trail.erase(trail.begin());
    ++places, gone = 0, lasts = pushed ? 9 : 22 + 26 * dice.unit(), retuned = arrived = false;
  }
  static double apart(const double* a, const double* b) {  // (the tuning counts as three)
    double e = 2 * (a[kSteps] - b[kSteps]) * (a[kSteps] - b[kSteps]);
    for (int k = 0; k < kPlaces; ++k) e += (a[k] - b[k]) * (a[k] - b[k]);
    return std::sqrt(e / (kPlaces + 2));
  }
  void retune(double steps) {  // the new scale is hung on a note that sounds: a common tone, and the way back is lost
    Note all[kVoices + 1];
    if (plan.on) anchor = tonicNear();
    else if (const int n = sounding(all)) anchor = all[std::min(n - 1, int(dice.unit() * n))].hz;
    stepsNow = home = steps, settled = 0, tries = tryAt = 0, ringFull = std::min(ringFull, 40), ringAt = pairAt = 0;
    ++tuning, key = 0, chordAt = 0, chordLeft = chordSecs(), search.on = false, bassTurn = true;
    chord();
  }
  // ---- The scale that follows the players: the number of steps, near the chosen one, in which the chord as it is played now is the least
  // rough. Every instrument's own overtones count (measured), so it changes with who is playing. The chord's root stays where it is; the
  // notes that sound slide to their nearest places, or, with none near, give way to new ones.
  static constexpr int kTry = 41;
  double home = 8.19, fit[kTry] = {}, sweepOf[kTry] = {}, settled = 0;
  int tryAt = 0, tries = 0, tick = 0, many = 0;
  double ideal[9] = {}, pivotHz = 110;
  float loudness[9][kHeard] = {};
  double tryOf(int c) const { return std::max(kStepsLo - 0.5, home + 0.05 * (c - kTry / 2)); }
  int nowAt() const { return std::clamp(int(std::lround((stepsNow - home) / 0.05)) + kTry / 2, 0, kTry - 1); }
  double pivot() const {  // (Hz: the chord's root; without chords the lowest note)
    if (progression().n) return anchor * std::exp2(root / stepsNow);
    Note all[kVoices + 1];
    const int n = sounding(all);
    double low = n ? 1e9 : anchor;
    for (int i = 0; i < n; ++i) low = std::min(low, all[i].hz);
    return low;
  }
  void look() {  // (the notes now, each as the just interval it stands for, and its overtones)
    static constexpr double kJust[] = {1, 9 / 8.0, 6 / 5.0, 5 / 4.0, 4 / 3.0, 3 / 2.0, 5 / 3.0, 7 / 4.0, 15 / 8.0};
    many = 0, pivotHz = pivot();
    const bool chords = progression().n;
    auto take = [&](double hz, const float* l) {
      if (many >= 9) return;
      const double o = std::log2(hz / pivotHz);
      double best = 9;
      for (int t = 0; t < (chords ? 5 : 9); ++t) {
        const double j = std::log2(chords ? kChordTones[kind][t] : kJust[t]), at = j + std::round(o - j);
        if (std::fabs(at - o) < best) best = std::fabs(at - o), ideal[many] = at;
      }
      std::copy(l, l + kHeard, loudness[many++]);
    };
    if (bass.on) take(bass.note.hz, kBassHeard);
    if (flute.on) take(flute.note.hz, kFluteHeard);
    const double wire = gTones.empty() ? 1 : P(kElectric);
    for (const Pad& p : pads) {
      if (!p.on || !p.held) continue;
      float l[kHeard];
      for (int k = 0; k < kHeard; ++k) {
        l[k] = float(std::sqrt(wire)) * heardPad[k];
        for (const Desk& d : p.desks) if (d.tone) l[k] = std::max(l[k], float(std::sqrt(1 - wire)) * d.tone->over[k]);
      }
      take(p.note.hz, l);
    }
  }
  double roughIn(double steps) const {
    double sum = 0, hz[9][kHeard];
    for (int i = 0; i < many; ++i)
      for (int k = 0; k < kHeard; ++k) hz[i][k] = pivotHz * std::exp2(std::round(steps * ideal[i]) / steps + partialOctaves(k + 1, steps, tuned()));
    for (int a = 0; a < many; ++a)
      for (int b = 0; b < a; ++b)
        for (int i = 0; i < kHeard; ++i)
          for (int j = 0; j < kHeard; ++j) {
            const double x = 0.24 / (0.0207 * std::min(hz[a][i], hz[b][j]) + 18.96) * std::fabs(hz[a][i] - hz[b][j]);
            if (x < 1.6) sum += std::min(loudness[a][i], loudness[b][j]) * (std::exp(-3.5 * x) - std::exp(-5.75 * x));
          }
    return sum;
  }
  // ---- A composition's key and its turns
  int bassAim = -9999;  // (the contrabass's step in the build, whatever the chords over it)
  double stillness = 0;  // (the last chord has no vibrato)
  double shake() const { return P(kVibrato) * (1 - stillness); }
  double tonic = 110;  // (Hz: its home, in every one of its scales)
  double tonicNear() const { return tonic * std::exp2(std::round(std::log2(anchor / tonic))); }
  void goHome() {
    const double to = tonicNear();
    if (std::fabs(std::log2(to / anchor)) > 1e-5) anchor = to, ++tuning, search.on = false;
    key = 0;
  }
  bool landed() const { return led && led == &kLandings[plan.landing] && chordAt == 3; }
  void turns() {
    const Progression* now1 = nullptr;
    int at = 0;
    if (plan.on && playing) {
      const double t = plan.at, c = plan.close, land = plan.length - plan.rests, q = std::min(1.0, plan.length / 120);
      if (t >= land - 26 * c) now1 = &kLandings[plan.landing], at = t < land - 18 * c ? 0 : t < land - 7 * c ? 1 : t < land ? 2 : 3;
      else if (t >= plan.peak - 5 * q && t < plan.peak + 9 * q) now1 = &kClimbs[plan.climb], at = t < plan.peak ? 0 : 1;
    }
    if (now1 != led || (led && chordAt != at)) {
      const bool other = now1 != led;
      led = now1, chordAt = at;
      if (other) goHome();
      search.on = false, chordLeft = led ? 1e9 : chordSecs(), bassTurn = true, fluteTurn = flute.on, nextEvent = 0.03, cello.stays = 0, melodyLeft = 0, atHome = false;
      if (landed()) phrase = 0, bass.rest = 0, beating = false;
      pureTo = !led ? 0 : landed() ? 1 : led->chords[chordAt].tension < 0.5 ? 0.7 : 0;  // (new notes are born there; those that sound slide)
      chord();
    }
    // the build: a pedal on the 5, or step by step up to it; then the contrabass is silent for some seconds, and is there again on the culmination
    int aim = -9999;
    if (plan.on && playing) {
      const double left = plan.peak - plan.at, span = plan.before(), gap = std::min(4.0, 0.12 * span);
      if (left > 0 && left < 0.8 * span) {
        aim = key + octaves(std::log2(1.5)) - (plan.climbing ? int(std::min(4.0, 5 * left / (0.8 * span))) : 0);
        if (left < gap) { if (bass.on) bass.end(); bass.rest = 9, bassTurn = false; }
        else if (aim != bassAim) bassTurn = true, bass.rest = bass.on ? bass.rest : 0;
        else if (bass.on) bass.stays = std::max(bass.stays, bass.age + 1);
      } else if (bassAim > -999) bassTurn = true, bass.rest = 0;
    }
    bassAim = aim;
    stillness = landed() ? std::min(1.0, stillness + kDt / 0.15) : over ? stillness : 0;
    gSlide = led ? 1.5 : 4, gStraight = landed();
    const double to = pureTo = !led ? 0 : landed() ? 1 : led->chords[chordAt].tension < 0.5 ? 0.7 : 0;
    pure += (to - pure) * kDt / 0.4;
    if (pure < 1e-4) pure = 0;
  }
  void follow() {
    if (led) { tries = tryAt = 0; return; }
    settled += kDt;
    if (gParam[kFollow] < 0.5f) {
      tries = tryAt = 0;
      if (std::fabs(stepsNow - home) > 1e-4) lean(home);
      return;
    }
    if (!playing || (++tick & 3)) return;
    if (tryAt == 0) { look(); if (many < 3) return; }
    sweepOf[tryAt] = roughIn(tryOf(tryAt));
    if (++tryAt < kTry) return;
    tryAt = 0, ++tries;
    double mean = 1e-9;
    for (double x : sweepOf) mean += x / kTry;
    const double w = std::max(1.0 / tries, kTry * 4 * kDt / 5);  // (a memory of 5 s)
    int best = nowAt();
    auto cost = [&](int c) { const double d = 0.05 * (c - kTry / 2); return fit[c] + 0.06 * d * d; };  // (not too far from the chosen)
    for (int c = 0; c < kTry; ++c) fit[c] += w * (sweepOf[c] / mean - fit[c]);
    for (int c = 0; c < kTry; ++c) if (cost(c) < cost(best)) best = c;
    if (tries > 4 && settled > 6 && cost(best) < cost(nowAt()) - 0.02) lean(std::round(100 * tryOf(best)) / 100);
  }
  void lean(double steps) {
    const Progression& g = progression();
    anchor = pivot(), stepsNow = steps, settled = 0, ++tuning, root = key = 0;
    if (g.n) {
      if (!g.heard) { const Chord& c = g.chords[chordAt]; key = -(c.fifths * octaves(std::log2(1.5)) + c.thirds * octaves(std::log2(1.25)) + octaves(c.axis / 3.0)); }
      tones();
    }
    ringFull = std::min(ringFull, 40), ringAt = pairAt = 0, search.on = false;
    auto move = [&](Note& n) {
      const double at = stepsNow * std::log2(n.hz / anchor);
      int best = 0;
      double away = 0.75;
      for (int k = int(std::floor(at)) - 1; k <= int(std::ceil(at)) + 1; ++k)
        if ((!g.n || toneOf(k)) && std::fabs(k - at) < away) away = std::fabs(k - at), best = k;
      if (away < 0.75) n.step = best, n.steps = stepsNow, n.tuning = tuning, n.from = n.hz, n.to = hertz(best), n.slid = 0;
    };
    for (Pad& p : pads) if (p.on && p.held) move(p.note);
    if (flute.on) move(flute.note);
    if (bass.on) move(bass.note);
    if (cello.on) move(cello.note);
  }
  void slides() {
    for (Pad& p : pads) if (p.on && p.note.slide()) for (WirePad& w : wires) if (w.pad == int(&p - pads)) w.player->setLipRoll(std::clamp(0.5 * (69 + 12 * std::log2(p.note.hz / 440) - w.key), -1.0, 1.0));
    flute.follow(), bass.follow();
  }

  void boredom() {
    if (playing && !plan.on) {
      double z[kPlaces], moved = 0;
      const double r = P(kRestless), full = 420 * std::pow(0.05, r);  // (s: 7 minutes .. 20 s, all being familiar)
      for (int k = 0; k < kPlaces; ++k) {
        z[k] = unitOf(k, P(k)), moved += std::fabs(z[k] - before[k]), before[k] = z[k];
        usual[k] += kDt / (0.35 * full) * (z[k] - usual[k]);
      }
      const double familiar = std::exp(-apart(z, usual) / 0.12);
      if (gone >= 1) bored += r < 0.02 ? 0 : kDt / full * (0.35 + 0.65 * familiar);
      else bored += -kDt / 3 * bored;
      bored = std::clamp(bored - 0.35 * moved, 0.0, 1.0);  // (a knob turned by the player is news, too)
      if (bored >= 1) travel(false);
    }
    if (gone < 1) {
      gone = std::min(1.0, gone + kDt / lasts);
      const double u = gone * gone * (3 - 2 * gone);
      for (int k = 1; k < kPlaces; ++k) {
        if (leaps(k) || (going[k] && goAt < 1)) continue;
        if (gHeld[k]) from[k] = to[k] = gParam[k];  // (taken in hand on the way: let go, it stays there)
        else gParam[k] = float(from[k] + (to[k] - from[k]) * u);
      }
      if (!retuned && gone > 0.3) {
        retuned = true;
        if (!gHeld[kSteps]) gParam[kSteps] = float(std::round(100 * kStepsLo * std::pow(kStepsHi / kStepsLo, to[kSteps])) / 100);
        if (!gHeld[kProgress]) gParam[kProgress] = float(std::lround(to[kProgress] * (kProgressions - 1)));
      }
    }
    if (std::fabs(home - gParam[kSteps]) > 1e-4) retune(gParam[kSteps]);
    if (shown != gParam[kProgress]) shown = gParam[kProgress], chordAt = 0, chordLeft = chordSecs(), bassTurn = true, chord();
    turns();
  }

  float shown = -1;  // (the progression that chord() was last made for)

  // ---- The bloom by itself, and the glide to a preset
  void enter(int to, double lasts) { stage = to, stageAt = 0, stageLasts = lasts, stageFrom = gParam[kBloom], stageTo = to == 1 || to == 2 ? 1 : 0; }
  void bloom() {
    if (!playing || plan.on) return;
    if (stageAt < stageLasts) {
      stageAt += kDt;
      if (stage == 1 || stage == 3) gParam[kBloom] = float(stageFrom + (stageTo - stageFrom) * smooth(stageAt / stageLasts));
    } else if (arc) {
      const double round = 60 * std::pow(15.0, P(kArcTime)) * (0.75 + 0.5 * dice.unit());  // (s: 1 .. 15 minutes, never the same twice)
      enter((stage + 1) & 3, round * (stage == 0 ? 0.45 : stage == 1 ? 0.18 : stage == 2 ? 0.25 : 0.12));
      if (stage == 2) clash(0.6 * kClash);  // (the bloom is full)
      if (stage == 0) travel(true);  // (while the contrabass is alone the place changes: it blooms into another)
    }
  }
  void go(double secs) {
    goAt = 0, goLasts = std::max(0.05, secs);
    for (int k = 0; k < kParams; ++k) going[k] = gMask[k], goFrom[k] = gParam[k], goTo[k] = gTarget[k];
    for (int k = 0; k < kPlaces; ++k) if (going[k]) from[k] = to[k] = unitOf(k, goTo[k]);
    for (int k : {int(kSteps), int(kProgress)}) if (going[k]) gParam[k] = float(goTo[k]);
    if (going[kBloom]) stageAt = stageLasts;
  }
  void glideOn() {
    if (goAt >= 1) return;
    goAt = std::min(1.0, goAt + kDt / goLasts);
    for (int k = 0; k < kParams; ++k) if (going[k] && !leaps(k)) gParam[k] = float(goFrom[k] + (goTo[k] - goFrom[k]) * smooth(goAt));
  }

  // ---- The grains
  void cloud(float* dry, float* wet, int n) {
    const double amount = grainsWanted(), size = 0.025 * std::pow(24.0, P(kGrainSize)), scatter = P(kScatter);
    const double over = std::min(1 + (13 + 8 * wired()) * amount, (85 + 60 * wired()) * size);  // (how many at once)
    grainLevel += (amount - grainLevel) * kDt / 0.3;
    if (playing && !solo && amount > 0.01 && (nextGrain -= kDt) < 0) {
      nextGrain = std::max(0.0, -std::log(1 - 0.999 * dust.unit()) * size / over);
      spawn(size, scatter);
    }
    // (0.24: the window's mean square over its length)
    const float level = float(kGrainGain * std::sin(0.5 * M_PI * grainLevel) * (1 - 0.65 * struck) / std::sqrt(0.24 * over));
    for (Grain& g : grains) {
      if (!g.on) continue;
      const float* x = g.ratio > 1.8 && g.soft ? g.soft : g.x;
      for (int s = 0; s < n && g.age < g.len; ++s) {
        float y = (g.own > 0 ? g.own : level) * g.window();
        if (x) {
          const int k = int(g.at);
          y *= between(x + k, float(g.at - k)), g.at += g.ratio;
        } else {
          const double re = g.re * g.c - g.im * g.s;
          g.im = g.re * g.s + g.im * g.c, g.re = re, y *= float(g.im);
        }
        if (g.node >= 0 && screen) screen->in[g.node][s] += 0.7f * g.direct * y;
        else dry[s] += 0.7f * g.l * y, dry[kBlock + s] += 0.7f * g.r * y;
        wet[s] += 0.9f * g.l * y, wet[kBlock + s] += 0.9f * g.r * y;
      }
      if (g.age >= g.len) { if (g.users) --*g.users; g.on = false; }
    }
  }
  double lastGrain = 0;
  void spawn(double size, double scatter) {
    Grain* g = nullptr;
    for (Grain& q : grains) if (!q.on) { g = &q; break; }
    if (!g) return;
    // its pitch: a note of the chord near where the chance falls; without a progression, one that sounds, some octaves off
    double hz = centre() * std::exp2(0.7 + (0.35 + 1.5 * scatter) * dust.sym());
    if (progression().n) {
      const int near = int(std::lround(stepsNow * std::log2(hz / anchor)));
      int best = near;
      for (int d = 0; d < 24; ++d) { if (toneOf(near + d)) { best = near + d; break; } if (toneOf(near - d)) { best = near - d; break; } }
      hz = hertz(best);
    } else {
      Note all[kVoices + 1];
      const int m = sounding(all);
      if (!m) return;
      const double at = all[std::min(m - 1, int(dust.unit() * m))].hz;
      hz = onScale(at * std::exp2(std::round(std::log2(hz / at))));
    }
    lastGrain = hz;
    const double side = std::clamp((0.35 + 0.65 * scatter) * dust.sym(), -1.0, 1.0), wire = smooth(P(kElectric));
    double lean = std::min(1.0, std::pow(700 / hz, 0.4)) * (0.6 + 0.4 * dust.unit()), rise = kFs * size * (0.6 + 0.8 * dust.unit()) / (kReach * (1 + kFall));
    auto place = [&] { seatIn(g, lean, side), g->on = true; };
    if (dust.unit() < 0.6 * wire) {  // a Gabor function: on the note or one of its overtones (as the pads' are tuned), shorter the higher, as the ear's bands are wide
      int k = 1;
      while (k < 9 && dust.unit() < 0.25 + 0.45 * shine()) ++k;
      const double f = std::min(9000.0, hz * std::exp2(partialOctaves(k, stepsNow, P(kSpectral), hz, deep))), band = (4.37e-3 * 700 + 1) / (4.37e-3 * f + 1);
      const double turn = 2 * M_PI * f / kFs, phase = M_PI * dust.sym();
      *g = Grain(), g->shape(std::max(rise * std::pow(band, 0.6), 12.0));
      g->c = std::cos(turn), g->s = std::sin(turn), g->re = std::cos(phase), g->im = std::sin(phase);
      lean *= 0.1414 * std::pow(double(k), -0.35), place();
      return;
    }
    if (dust.unit() < 0.35 + 0.4 * wire) {  // a piece of one of the orchestra's tones
      const Tone* t = nullptr;
      double away = 9;
      for (int tries = 0; tries < 8 && (!t || away > 0.45); ++tries) t = toneFor(std::min(kPlayers - 1, int(dust.unit() * kPlayers)), hz, dust.unit() < brightly(), &away);
      if (t && away <= 0.45) {
        const double ratio = hz / t->hz * (t->fs / kFs);
        *g = Grain(), g->shape(std::max(12.0, std::min(rise, (t->len - 40) / ratio / (kReach * (1 + kFall)) - 1)));
        const double room = std::max(0.0, t->len - 4 - g->len * ratio);
        g->x = t->x.data(), g->ratio = ratio, g->at = room * (t->head ? dust.unit() : 0.12 * dust.unit());
        lean *= t->head ? 1 : 0.7, place();
        return;
      }
    }
    Take* take = nullptr;
    double best = 1e9;
    for (Recorder& r : heard) for (Take& t : r.takes) if (t.ready) {
      const double o = std::log2(hz / t.hz), cost = std::fabs(o) + 1.8 * dust.unit();
      if (o < 2.7 && o > -1.6 && cost < best) best = cost, take = &t;
    }
    if (!take) return;
    const double ratio = hz / take->hz;
    *g = Grain(), g->shape(std::max(12.0, std::min(rise, (take->len - 40) / ratio / (kReach * (1 + kFall)) - 1)));
    g->x = take->x.data(), g->soft = take->soft.data(), g->users = &take->users, ++take->users, g->ratio = ratio;
    g->at = std::max(0.0, take->len - 6 - g->len * ratio) * dust.unit(), place();
  }

  // ---- The sound
  // The orchestra's swells: each instrument's own, and one for all; now the one, now the other, crossing over in about 2 s.
  Hairpin allSwell, ownSwell[kPlayers + 2];  // (the last two: the flute and the contrabass that play the lines)
  double together = 0, together1 = 0, togetherTo = 0;
  Rng swells;
  void swelling() {
    if (allSwell.step(swells) && allSwell.to > 0) togetherTo = swells.unit() < 0.5 ? 1 : 0;  // (decided as a crescendo begins)
    together1 += (togetherTo - together1) * kDt / 0.9, together += (together1 - together) * kDt / 0.9;
    for (Hairpin& h : ownSwell) h.step(swells);
  }
  double swellOf(int who) const { return ownSwell[who].v + together * (allSwell.v - ownSwell[who].v); }

  void pad(Pad& p, float* dry, float* wet, int n) {
    p.age += kDt;
    const double goal = p.held ? 1 : 0, tau = p.held ? p.attack : p.release;
    p.env1 += (goal - p.env1) * std::min(1.0, 2 * kDt / tau), p.env += (p.env1 - p.env) * std::min(1.0, 2 * kDt / tau);
    if (!p.held && p.env < 2e-5) { p.on = false; return; }
    const double f0 = p.note.hz, shimmer = glitter(), apartHz = 0.05 + 1.1 * P(kWidth) * P(kWidth);
    p.drift += -p.drift * kDt / 3 + std::sqrt(2 * kDt / 3) * life.sym() * 1.2;  // (cents, about 1)
    const double base = padBase(p),
                 q = kDt / (1.4 - shimmer), kick = std::sqrt(2 * q) * 1.732;
    const bool kept = p.id == padKept;
    float mono[kBlock];
    alignas(64) float wr[2 * kPartials], wi[2 * kPartials], step[2 * kPartials], gl[2 * kPartials], gr[2 * kPartials];
    int used = 0;
    // from the orchestra's two desks on the note to electronics: the knobs' own spectrum, with a resonance that sweeps through it
    const double wire = P(kElectric), bows = gTones.empty() ? 0 : 1 - wire, wires1 = std::sqrt((1 - bows) * (wireOf(p) ? 1 - smooth(wire) * wireShare() / std::max(1e-3, 1 - bows) : 1));
    double own[kPartials], eo = 1e-9;
    p.sweep += kDt * 2 * M_PI * (0.05 + 0.03 * p.side);
    const double at = 1.9 + 1.5 * std::sin(p.sweep + 5 * p.side);
    for (int k = 0; k < kPartials; ++k) {
      const double o = std::log2(k + 1.0);
      own[k] = gSpectrum[k] * (1 + 3.5 * wire * wire * std::exp(-0.5 * (o - at) * (o - at) / 0.05));
      eo += own[k] * own[k];
    }
    eo = wires1 / std::sqrt(eo);
    for (int k = 0; k < kPartials; ++k) {
      p.life[k] += float(-q * p.life[k] + kick * life.sym()), p.life2[k] += float(2 * q * (p.life[k] - p.life2[k]));
      const double hz = f0 * std::exp2((p.place[k] += (partialOctaves(k + 1, p.note.steps, P(kSpectral), f0, deep) - p.place[k]) * kDt / 0.8) + p.drift / 1200), top = std::clamp((14000 - hz) / 4000, 0.0, 1.0);
      const double level = base * own[k] * eo * top * std::exp(1.5 * shimmer * p.life2[k] * std::min(1.0, 0.35 + 0.16 * k));
      if (top > 0 && (wires1 > 1e-3 || p.amp[k] > 1e-6f)) used = k + 1;
      const double beat = apartHz * std::sqrt(k + 1.0) * 0.5, place = 0.75 * std::sin(1.7 * k + 3 * p.side);
      for (int s = 0; s < 2; ++s) {
        const int i = k + s * kPartials;
        const double w = 2 * M_PI * (hz + (s ? beat : -beat)) / kFs, side = std::clamp(0.35 * p.side + (s ? place : -place), -1.0, 1.0);
        wr[i] = float(std::cos(w)), wi[i] = float(std::sin(w));
        step[i] = float((level - p.amp[i]) / kBlock);
        gl[i] = float(std::sqrt(0.5 * (1 - side))), gr[i] = float(std::sqrt(0.5 * (1 + side)));
        const float m = 1.5f - 0.5f * (p.re[i] * p.re[i] + p.im[i] * p.im[i]);  // (back to the unit circle)
        p.re[i] *= m, p.im[i] *= m;
      }
    }
    const Way to = way(dry, int(&p - pads));
    const double wet1 = 0.25 + 0.75 * P(kSpace), air = P(kBreath) * P(kBreath) * 0.5 * base, fc = 2 * std::sin(M_PI * std::min(6000.0, 2 * f0) / kFs);
    alignas(64) float players[2 * kBlock] = {};
    for (Desk& d : p.desks) {
      if (!d.tone || bows < 1e-4) continue;
      if ((d.wait -= kDt) > 0) continue;
      double shake = 0;  // (a singer's vibrato: about +-60 cents at the knob's end, growing in after the note has begun)
      if (d.tone->who >= kAah && d.tone->who <= kYyh) d.turn += kDt * d.rate * (1 + 0.05 * d.sway), shake = 60 * this->shake() * smooth((p.age - 0.5) / 1.6) * std::sin(2 * M_PI * d.turn);
      d.sway += -d.sway * kDt / 0.6 + std::sqrt(2 * kDt / 0.6) * life.sym() * 1.732;
      const double step1 = f0 / d.tone->hz * (d.tone->fs / kFs) * std::exp2((shake + d.cents * (0.6 + P(kWidth)) + 1.5 * d.sway + p.drift) / 1200);
      const float* x = d.tone->x.data();
      const double end = d.tone->len - 1, back = d.tone->len - d.tone->head;
      const double loud = swellOf(d.tone->who);
      const float gain1 = float(kDeskGain * base * std::sqrt(bows) * std::pow(10.0, (kSwellDb * loud - kSwellEven) / 20));
      const float open = float(1 - std::exp(-2 * M_PI * std::min(16000.0, (1500 + 2 * f0) * std::exp2(3 * shine() + 1.3 * loud)) / kFs));  // (louder is brighter, too)
      p.deskGain[&d - p.desks] += 0.5f * (gain1 - p.deskGain[&d - p.desks]);
      const float g = p.deskGain[&d - p.desks], was = p.deskWas[&d - p.desks], dg = (g - was) / float(kBlock);
      for (int s = 0; s < n; ++s) {
        const int k = int(d.at);
        d.dark += open * (between(x + k, float(d.at - k)) - d.dark);
        const float y = (was + dg * float(s)) * d.dark;
        players[s] += d.l * y, players[kBlock + s] += d.r * y;
        if ((d.at += step1) >= end - 1) d.at -= back;
      }
      p.deskWas[&d - p.desks] = g;
    }
    const float soft = float(1 - std::exp(-2 * M_PI * std::min(16000.0, 1100 * std::exp2(4.2 * shine()) + f0) / kFs));  // (the Brightness: how hard they play)
    for (int s = 0; s < n; ++s) {
      float l = 0, r = 0;
      for (int half = 0; half < 2; ++half) {
        float *re = p.re + half * kPartials, *im = p.im + half * kPartials, *amp = p.amp + half * kPartials;
        const float *cr = wr + half * kPartials, *ci = wi + half * kPartials, *st = step + half * kPartials, *a = gl + half * kPartials, *b = gr + half * kPartials;
        for (int k = 0; k < used; ++k) {
          const float x = re[k] * cr[k] - im[k] * ci[k], y = re[k] * ci[k] + im[k] * cr[k];
          re[k] = x, im[k] = y, amp[k] += st[k];
          l += amp[k] * a[k] * y, r += amp[k] * b[k] * y;
        }
      }
      p.breath += (air - p.breath) * 0.001;
      const double x = noise.sym();
      p.bp1 += fc * (x - p.bp2 - 0.16 * p.bp1), p.bp2 += fc * p.bp1;
      const float br = float(p.breath * p.bp1);
      l += br, r += br;
      for (int c = 0; c < 2; ++c) p.bowLp[c] += soft * (players[c * kBlock + s] - p.bowLp[c]), p.bowLp2[c] += soft * (p.bowLp[c] - p.bowLp2[c]);
      l += p.bowLp2[0], r += p.bowLp2[1], mono[s] = l + r;
      to.l[s] += to.g * l, to.r[s] += to.g * r, wet[s] += float(wet1) * to.wetL * l, wet[kBlock + s] += float(wet1) * to.wetR * r;
    }
    if (kept) heard[kPad].hear(mono, n, f0, p.held && p.env > 0.35 && p.note.slid >= 1 && n == kBlock);
  }

  void render(int n) {  // (n: kBlock, but for a last short one)
    now += kDt;
    swelling(), onward(), bloom(), glideOn(), glide(), spectrum(), boredom(), follow(), settle(), slides(), events(), duet(), watch();
    alignas(64) float dry[2 * kBlock] = {}, wet[2 * kBlock] = {}, one[kBlock];
    bool any = false;
    for (Pad& p : pads) any = any || (p.on && p.held && p.id == padKept && heard[kPad].hz != p.note.hz) || (p.on && p.id == padKept && heard[kPad].into >= 0);
    if (!any) for (Pad& p : pads) if (p.on && p.held && p.id > padKept) { padKept = p.id; break; }  // (each new pad once, in turn)
    for (Pad& p : pads) if (p.on) pad(p, dry, wet, n);
    const double z = alone(), fade2 = std::sin(now * 0.29);
    const double swell = 0.05 * std::sin(now * 0.41) + 0.05 * std::sin(now * 0.173 + 1);
    if (flute.on || flute.level > 1e-3) {
      const double v = flute.vibrato(shake(), life), at = std::sin(2 * M_PI * flute.turn);
      flute.bend = std::exp2(14 * v * at / 1200), flutist.setBreath(0.16 * v * at);  // (the breath and the pitch swing together)
      flutist.setDynamics(std::max(0.16, 0.36 + 0.5 * swell + 0.15 * swellOf(kPlayers) + 0.3 * (P(kBright) - 0.4))), flute.render(one, n);
      if (flute.line.sounds()) {
        alignas(64) float two[kBlock];
        flute.line.render(two, n, 0.7 * shake(), swellOf(kPlayers), shine(), life);
        const float g = flute.relative == kPiccolo ? 0.09f : flute.relative == kBassFlute ? 0.6f : 0.34f;
        for (int s = 0; s < n; ++s) one[s] += g * two[s];
      }
      if (flute.synth.sounds()) flute.synth.add(one, n, stepsNow, P(kSpectral), shine(), flute.bend, 0.036, deep);
      heard[kFluteVoice].hear(one, n, flute.note.hz, flute.on && flute.age > 0.35 && flute.note.slid >= 1 && n == kBlock);
      for (int s = 0; s < n; ++s) { const float x = kFluteGain * one[s]; dry[s] += 0.85f * x, dry[kBlock + s] += 0.62f * x, wet[s] += 0.42f * x, wet[kBlock + s] += 0.55f * x; }
    }
    if (bass.on || bass.level > 1e-3) {
      bassist.setModWheel(std::clamp(0.75 * bass.vibrato(shake(), life), 0.0, 1.0));  // (the player's own left hand)
      bridge += (std::max(bridgeTo, smooth((P(kBright) - 0.3) / 0.65)) - bridge) * kDt / 0.3;  // (the brighter, the nearer, in the middle of a note, too)
       // (the arm carries the bow there, it does not jump)
      bassist.setBrightness(1 + 0.6 * bridge);
      bassist.setDynamics(0.4 + 0.5 * swell + 0.15 * swellOf(kPlayers + 1) + z * (0.08 + 0.08 * fade2)), bass.render(one, n);
      byBridge.render(one, n, bass.note.hz, bass.electric ? 0 : bridge, life);
      heard[kBassVoice].hear(one, n, bass.note.hz, bass.on && bass.age > 0.4 && bass.note.slid >= 1 && n == kBlock);
      const float even = float(kBassGain * (1 + 0.7 * z) * std::pow(10.0, 0.8 * (-34 - kBassKeyDb[std::clamp(bass.key, kBassLo, kBassHi) - kBassLo]) / 20));
      for (int s = 0; s < n; ++s) { bassEven += (even - bassEven) * 0.0004f; one[s] *= bassEven; }
      if (bass.line.sounds()) {
        alignas(64) float two[kBlock];
        const bool sings = soloTone >= kAah && soloTone <= kYyh;
        bass.line.render(two, n, (sings ? 1.7 : 1) * shake(), 0.5 * swell + 0.3 * swellOf(kPlayers + 1), P(kBright), life);
        const float g = sings ? 1.0f : soloTone == kCello ? 1.0f : 1.05f;
        for (int s = 0; s < n; ++s) one[s] += g * two[s];
      }
      if (bass.synth.sounds()) bass.synth.add(one, n, stepsNow, P(kSpectral), 0.5 * P(kBright), std::exp2(9 * bass.vibrato(shake(), life) * std::sin(2 * M_PI * bass.turn) / 1200), 0.085, deep);
      for (int s = 0; s < n; ++s) { const float x = one[s]; dry[s] += 0.62f * x, dry[kBlock + s] += 0.78f * x, wet[s] += 0.35f * x, wet[kBlock + s] += 0.3f * x; }
    }
    push += ((plan.on ? std::pow(10.0, 9 * ((landed() && !plan.guided ? Plan::kHome : plan.intensity(plan.at)) - 0.5) / 20) : over ? push : 1) - push) * kDt / 0.8;
    behind += ((flute.on && flute.line.on && flute.relative == kBassFlute ? 0.6 : 1) - behind) * kDt / 1.2;
    if (cello.sounds()) {
      cello.render(one, n, shake(), swellOf(kCello), shine(), bowing);
      const float g = float(kCelloGain * (1 - 0.6 * wired()));
      for (int s = 0; s < n; ++s) { const float x = g * one[s]; dry[s] += 0.8f * x, dry[kBlock + s] += 0.5f * x, wet[s] += 0.42f * x, wet[kBlock + s] += 0.42f * x; }
    }
    section(dry, wet, n), synths(dry, wet, n), cloud(dry, wet, n);
    strike(dry, wet, n);
    if (over) since += kDt;
    room.size(P(kSpace));
    if (!solo) room.block(wet, dry, n);
    if (quietly & 32) std::memset(dry, 0, sizeof dry);  // (for check.mjs: what is on the picture's screen, alone)
    if (screen) screen->block(dry, n);
    const bool open = playing || (over && !finished());  // (a composition rings out)
    double e = 0;
    for (int s = 0; s < n; ++s) e += double(dry[s]) * dry[s] + double(dry[kBlock + s]) * dry[kBlock + s];
    loud += (e / (2 * n) - loud) * kDt / 6, whole += (e / (2 * n) - whole) * kDt / 1.0;
    // The last chord: whole for some seconds, then ever faster (in dB, a parabola) down to -54 dB at the end.
    if (landed()) { const double x = std::clamp((plan.at - plan.length + plan.rests - 4) / (plan.rests - 4), 0.0, 1.0); lastly = std::pow(10.0, -54 * x * x / 20); }
    else if (guided() && plan.at < 3) lastly += (Plan::rise(plan.at / 3) - lastly) * kDt / 0.02;  // (it fades in)
    else if (!over) lastly += (1 - lastly) * kDt / 0.3;
    if (!over && lastly > 0.999) gain += (std::clamp(0.09 / std::sqrt(loud + 1e-5), 0.12, 2.2) - gain) * kDt / (loud > 0.012 ? 1.5 : 5);  // (a slow hand on the level)
    const float air = gHeld[kBright] ? 0 : float(0.8 * glow);
    for (int s = 0; s < n; ++s) {
      fade += ((open ? 1 : 0) - fade) / (kFs * (open ? 0.05 : 0.25));
      const float g = float((lastWas + (lastly - lastWas) * s / n) * (pushWas + (push - pushWas) * s / n) * gain * fade * 1.6 * P(kVolume) * P(kVolume));
      for (int c = 0; c < 2; ++c) {  // (a shelf from about 4 kHz on: up to 5 dB more on the culmination)
        const float x = dry[c * kBlock + s];
        airLp[c] += 0.408f * (x - airLp[c]);
        gOut[c * kBlock + s] = 0.95f * std::tanh(g * (x + (airWas + (air - airWas) * s / n) * (x - airLp[c])));
      }
    }
    pushWas = push, lastWas = lastly, airWas = air;
  }
  static constexpr float kFluteGain = 1.35f, kBassGain = 2.0f, kGrainGain = 4.0f, kDeskGain = 7.0f, kStrikeGain = 1.0f, kCelloGain = 0.6f, kPiccoloGain = 0.33f, kSectionGain = 0.62f;
  static constexpr double kClash = 2.2, kBoom = 3.0, kClimbMost = 4;
  float bassEven = kBassGain, airLp[2] = {}, airWas = 0;

  void view() {
    const float head[kHead] = {float(now), float(bored), float(tension), float(wish), float(stepsNow), float(places), float(gone), float(anchor), float(ringFull), float(lastGrain), float(progression().n ? chordAt : -1), float((flute.electric ? 1 : 0) + (bass.electric ? 2 : 0))};
    std::copy(head, head + kHead, gView);
    float* v = gView + kHead;
    auto put = [&](int id, const Note& n, double level, int kind, bool held) { const float x[kPer] = {float(id), float(kind), float(n.hz), float(level), float(n.steps), held ? 1.0f : 0.0f}; std::copy(x, x + kPer, v), v += kPer; };
    for (const Pad& p : pads) put(p.id, p.note, p.on ? p.env : 0, kPad, p.held);
    put(-1, flute.note, flute.level, kFluteVoice, flute.on), put(-2, bass.note, bass.level, kBassVoice, bass.on);
    int many = 0;  // (the chord's notes, 32 Hz .. 2.4 kHz, for the picture)
    for (int k = octaves(std::log2(32.7 / anchor)); k <= octaves(std::log2(2400 / anchor)) && many < kTones; ++k) if (toneOf(k)) v[1 + many++] = float(hertz(k)) * (toneOf(k) == 2 ? -1 : 1);
    v[0] = float(many);
    int64_t here = struckNow;  // (who of the orchestra is playing: a bit each)
    struckNow = 0;
    if (P(kElectric) < 0.95) for (const Pad& p : pads) if (p.on && p.held && p.env > 0.05) for (const Desk& d : p.desks) if (d.tone && d.wait <= 0) here |= 1LL << d.tone->who;
    if (flute.on && flute.line.on) here |= 1LL << flute.relative;
    if (cello.on) here |= 1LL << kCello;
    if (bass.on && bass.line.on) here |= 1LL << soloTone;
    v[1 + kTones] = float(here & 0xfffffLL), v[2 + kTones] = float(here >> 20);
    v[3 + kTones] = float(finished() ? 3 : over ? 2 : plan.on ? plan.at / plan.length : -1);
    v += 4 + kTones, put(-3, cello.note, cello.level, kBassVoice, cello.on);
  }
};
std::unique_ptr<Engine> gE;
// Stop is the end of what was playing: it fades out, and then a new engine takes its place, with the knobs and the soloist as they are.
bool gStale = false;
float gRest[2] = {};  // (where the old one's sound was cut, if the new one has to begin before the silence: gone in 0.01 s, no click)
void fresh() {
  if (!gStale) return;
  gStale = false;
  for (int c = 0; c < 2; ++c) gRest[c] = gOut[c * kBlock + kBlock - 1];
  if (gE->arc) gParam[kBloom] = 0;  // (it begins with the soloist)
  std::unique_ptr<Engine> e(new Engine(gE->dice.next()));
  e->arc = gE->arc, e->soloist = gE->soloist, e->quietly = gE->quietly;
  gE = std::move(e);
}
}  // namespace

API void am_init(uint32_t a, uint32_t b) { gStale = false, gRest[0] = gRest[1] = 0; gE.reset(new Engine(uint64_t(a) << 32 | b)); }
API uint8_t* am_players() { return gPlays; }
API uint8_t* am_space(uint32_t n) { gPacked.resize(n); return gPacked.data(); }  // (room for tones.bin; then am_tones, before am_init)
API int am_tones() { unpackTones(); return int(gTones.size()); }
API float* am_params() { return gParam; }
API uint8_t* am_held() { return gHeld; }
API float* am_out() { return gOut; }
API float am_swell(int who) { return float(gE->swellOf(std::clamp(who, 0, kPlayers + 1))); }  // (-1 .. 1)
API double am_gain() { const Engine& e = *gE; return e.tries > 4 ? e.fit[Engine::kTry / 2] - e.fit[e.nowAt()] : 0; }  // (how much less rough than in the chosen scale, a share)
API float* am_view() { gE->view(); return gView; }
API float* am_spectrum() { return gSpectrum; }
API void am_quietly(int on) { gE->quietly = on; }
API double am_tonic() { return gE->anchor * std::exp2(gE->key / gE->stepsNow); }
API float am_section(int i) { return gE->desk[i & 3].on ? float(gE->desk[i & 3].note.hz) : 0; }
API double am_melts(int steps) { return gE->melts(steps); }
API int am_part(int i) { return gE->partStep[i & 3]; }
API double am_partial(int pad, int k) { const Pad& p = gE->pads[pad % kPads]; return p.on && p.held && p.age > 5 && p.note.tuning == gE->tuning && gE->toneOf(p.note.step) ? p.note.hz * std::exp2(p.place[k % kPartials]) : 0; }  // (Hz, as it sounds)
API double am_ground() { return gE->deep.hz; }  // (the root that the overtones are drawn to)
API void am_soloist(int who) { gE->soloist = std::clamp(who, 0, int(Engine::kSolos) - 1); }  // (contrabass, cello, bass flute, sweeping synthesizer, basso profondo)
API float am_climb(int what) { return what == 0 ? float(gE->onStair) : what == 1 ? float(gE->rising) : what == 2 ? float(gE->glow) : float(gE->sharpness(std::max(gE->onStair, 1.0))); }  // (for check.mjs: the arpeggio's note, struck in this block; how much the tension rises; the glow; that note's sharpness over the root)
API float am_piccolo() { return gE->piccolo.on ? float(gE->piccolo.note.hz) : 0; }  // (for check.mjs)
API void am_play(int on) {
  if (on) fresh();
  else if (gE->playing || gE->over) gStale = true;
  gE->playing = on != 0, gE->over = false;
  if (!on) gE->flute.end(), gE->bass.end(), gE->cello.end(), gE->piccolo.end();
}
API void am_push() { fresh(); if (!gE->plan.on) gE->travel(true); }  // (somewhere new, now)
API void am_render(int n) {
  n = std::clamp(n, 1, kBlock);
  if (gStale && gE->fade < 1e-3) fresh();
  gE->render(n);
  for (int c = 0; c < 2; ++c) if (std::fabs(gRest[c]) > 1e-6f) for (int k = 0; k < n; ++k) gOut[c * kBlock + k] += gRest[c] *= float(1 - 1 / (0.01 * kFs)); else gRest[c] = 0;
}
API void am_compose(double length, double peak) { if (length > 0) fresh(); gE->compose(length, peak); }  // (s, and where its culmination is; 0: no more)
API float* am_guide_lines() { fresh(); return gE->guideLines[0]; }  // (nine lines of 2049: tension, brightness, electronic, grains, motion, solo; side, height, spread, or -1)
API float* am_guide_cues() { fresh(); return gE->guideAt; }
API void am_guide(double length, double peak, int cues) { gE->compose(length, peak, std::clamp(cues, 1, 512)); }
API float* am_plan() { return gE->drawn; }  // (the length, 320 places of the intensity, 96 of each of the five lines, the joints: how many, where, and their steps; at 826 the landing, the culmination's turn and the ending's)
API double am_dice() { return gE->dice.unit(); }
API float* am_target() { return gTarget; }
API uint8_t* am_mask() { return gMask; }
API void am_go(double secs) { fresh(); gE->go(secs); }  // (glide the marked knobs to am_target's values)
API void am_arc(int on) { gE->arc = on != 0; if (!on) gE->stageAt = gE->stageLasts; }  // (rise and fall by itself)
API void am_stage(int stage, double secs) { fresh(); gE->enter(stage & 3, secs); }  // (1: grow to all, 3: back to the contrabass)
API void am_only(int kind, double hz) {  // (one note of the flute (1) or the contrabass (2), for check.mjs)
  if (kind == 3) {
    double away;
    gE->solo = true, gE->cello.begin({hz, kBassVoice, 12}, toneFor(kCello, hz, false, &away));
    return;
  }
  Player1& p = kind == 1 ? gE->flute : gE->bass;
  gE->solo = true, gE->cueBass();
  p.begin({hz, kind, 12}, 70, kind == 1 ? 59 : kBassLo, kind == 1 ? 88 : kBassHi), p.stays = 1e9;
}
