// The beatbox: a step sequencer over pajupilli's drum machines (src/drummachine.h), a bass and a synthesizer (src/lead.h,
// src/ebass.h), with an echo, a room, a drive and a duck under the kick. One instance, called from beatbox/page.html: in an
// AudioWorklet 128 samples at a time, and in the page itself for a WAV file.
//
// A pattern: 28 rows (12 drums, 8 bass notes, 8 synth notes, each a degree of the scale) x 16 steps; a cell is 0 off, 1 soft, 2 plain,
// 3 accent, 4 a roll (drums) or a slide into the next note (bass, synth). Four patterns, A..D.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

#include "../src/drummachine.h"
#include "../src/ebass.h"
#include "../src/lead.h"
#include "../src/rng.h"
#include "registry.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#define API extern "C" EMSCRIPTEN_KEEPALIVE
#else
#define API extern "C"
#endif

using namespace pajupilli;

namespace {
constexpr double kFs = 48000;
constexpr int kRows = 28, kSteps = 16, kSlots = 4, kDrums = 12, kNotes = 8, kVoices = 4, kBlock = 128;
constexpr double kAhead = 0.040;  // s: everything sounds this late, so that a player who needs time, or comes early, has it

enum Param { kTempo, kSwing, kHuman, kDrive, kSpace, kEcho, kPump, kDecay, kTone, kTune, kBassCut, kBassRes, kBassGate, kSynthCut, kSynthRes,
             kSynthGate, kRoot, kScale, kChords, kMaster, kLaid, kEnergy, kVary, kCycle, kParams };  // (kLaid -1 pushing .. 0 .. 1 laid back; kEnergy 0.5: as drawn; kVary: how far the variations go, 0 none; kCycle: the bars after which they are back)
float gParam[kParams] = {120, 0, 0.2f, 0.2f, 0.25f, 0.2f, 0.3f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.6f, 0.5f, 0.5f, 0.6f, 9, 0, 0, 0.8f, 0, 0.5f, 0, 8};

// (natural minor, major, dorian, phrygian, the two pentatonics, blues: the semitones of 8 degrees)
constexpr int kScales[7][8] = {{0, 2, 3, 5, 7, 8, 10, 12}, {0, 2, 4, 5, 7, 9, 11, 12}, {0, 2, 3, 5, 7, 9, 10, 12}, {0, 1, 3, 5, 7, 8, 10, 12},
                               {0, 3, 5, 7, 10, 12, 15, 17}, {0, 2, 4, 7, 9, 12, 14, 16}, {0, 3, 5, 6, 7, 10, 12, 15}};
constexpr int kKeys[kDrums] = {36, 38, 39, 37, 42, 46, 43, 48, 63, 56, 70, 49};  // (General MIDI's, as src/drummachine.h has them)
constexpr float kPan[kDrums] = {0, 0, 0.12f, -0.3f, 0.25f, 0.25f, -0.4f, 0.4f, -0.5f, 0.45f, -0.35f, -0.2f};
constexpr float kRoomSend[kDrums] = {0.03f, 0.5f, 0.6f, 0.5f, 0.12f, 0.18f, 0.35f, 0.35f, 0.4f, 0.25f, 0.2f, 0.4f};
constexpr float kBalance[kDrums] = {1.35f, 0.85f, 0.62f, 0.42f, 0.36f, 0.36f, 0.75f, 0.7f, 0.5f, 0.3f, 0.3f, 0.36f};  // (the kick leads)
constexpr float kLevels[5] = {0, 0.42f, 0.74f, 1.0f, 0.62f};

// Where each one sits when the beat is laid back, and when it pushes (s at the knob's end; the drums, then the bass and the
// synth). The kick and the bass stay within 5 ms of each other, so that the low end is one stroke; the backbeat and the
// chords carry the lateness against hats that nearly keep the time.
constexpr double kLate[kDrums + 2] = {0.004, 0.020, 0.017, 0.012, 0.006, 0.006, 0.018, 0.016, 0.012, 0.007, 0.004, 0.005, 0.009, 0.024};
constexpr double kEarly[kDrums + 2] = {0.002, 0.007, 0.008, 0.007, 0.009, 0.009, 0.008, 0.008, 0.007, 0.006, 0.009, 0.004, 0.005, 0.006};
// Each sixteenth's weight in the bar: what energy lifts (over 0) and lets down (under 0).
constexpr float kWeight[kSteps] = {0.5f, -0.9f, 0.05f, -0.7f, 0.4f, -0.9f, 0.1f, -0.7f, 0.45f, -0.9f, 0.05f, -0.7f, 0.4f, -0.9f, 0.15f, -0.6f};

uint8_t gCell[kSlots * kRows * kSteps];
// The bar as it is played: the pattern with this bar's variations over it. A stroke (1..4), kMade added by the variations,
// kAway one of the pattern's own that rests in this bar.
constexpr uint8_t kMade = 8, kAway = 16;
uint8_t gPlayed[kRows * kSteps];
uint8_t gFree[kDrums + 2];  // the tracks the variations may play with (the drums, the bass, the synth); the others stay as drawn
float gMix[kDrums + 2];  // each drum's level, the bass's, the synth's (0 .. 1.5; 0: silent)
float gOut[2 * kBlock];

double tauStep(double tau) { return 1 - std::exp(-1 / (tau * kFs)); }

// Pink noise about -1 .. 1: leaky integrators an octave and more apart.
struct Pink {
  float s[5] = {};
  float next(Rng& r) {
    float a = 0.6f, y = 0;
    for (float& x : s) x += a * (float(r.sym()) - x), y += x * std::sqrt((2 - a) / a), a *= 0.35f;
    return std::clamp(0.62f * y, -1.0f, 1.0f);
  }
};

// The variations. A cycle has a few ideas, drawn at its beginning and put in an order; a bar plays the first so many of them.
// The number follows the bar's place in its phrase of eight, and rises and falls through the cycle: the ideas come in one by
// one and leave one by one. An idea is applied afresh to the pattern in each bar, so it follows every edit.
struct Variations {
  enum Kind { kGhosts, kOpenHats, kFigure, kSixteenths, kKickPush, kKickRest, kHatRest, kClapLayer, kBassOctave, kBassApproach, kBassRest,
              kHarmony, kAnswer, kSynthRest, kGroundwork, kBassLine, kKinds };
  struct Idea { int kind; float u[3]; } idea[kKinds];
  Rng rng;
  uint8_t seen[kRows * kSteps] = {};  // (the pattern as it was when the bar was made)
  int slot = 0, version = 0;
  bool drawn = false;

  static bool sounds(uint8_t c) { return (c & 7) && !(c & kAway); }
  static bool on(int r, int s) { return sounds(gPlayed[r * kSteps + s]); }
  static int track(int r) { return r < kDrums ? r : r < kDrums + kNotes ? kDrums : kDrums + 1; }
  static bool live(int r) { return gMix[track(r)] > 0 && gFree[track(r)]; }
  static int strokes(int r) { int n = 0; for (int s = 0; s < kSteps; ++s) n += on(r, s); return n; }
  static bool anyOn(int from, int s) { for (int d = 0; d < kNotes; ++d) if (on(from + d, s)) return true; return false; }
  static void add(int r, int s, int v) {
    uint8_t& c = gPlayed[r * kSteps + s];
    if (c || !live(r) || (r >= kDrums && r < kDrums + kNotes && anyOn(kDrums, s))) return;  // (one bass note at a time)
    c = uint8_t(v | kMade);
  }
  static void rest(int r, int s) { if (!live(r)) return; uint8_t& c = gPlayed[r * kSteps + s]; c = c & kMade ? 0 : c & 7 ? c | kAway : 0; }
  static const int* scale() { return kScales[std::clamp(int(gParam[kScale]), 0, 6)]; }
  static int bassAt(int s) {  // the bass's degree at a step: the last note begun, round the bar (-1: no bass)
    for (int k = 0; k < kSteps; ++k) for (int d = 0; d < kNotes; ++d) if (on(kDrums + d, (s - k) & 15)) return d;
    return -1;
  }
  static bool agrees(int d, int with) {  // unison, thirds, fifth, sixths
    if (with < 0) return true;
    const int iv = ((scale()[d] - scale()[with]) % 12 + 12) % 12;
    return iv == 0 || iv == 3 || iv == 4 || iv == 7 || iv == 8 || iv == 9;
  }
  static int near(int d, int with, int avoid) {  // the degree nearest d that agrees with the bass, and is not one to avoid
    for (int k = 0; k < kNotes; ++k)
      for (int e : {d + k, d - k}) if (e >= 0 && e < kNotes && e != avoid && agrees(e, with)) return e;
    return std::clamp(d, 0, kNotes - 1);
  }
  void draw() {
    for (int k = 0; k < kKinds; ++k) { idea[k].kind = k; for (float& u : idea[k].u) u = float(rng.unit()); }
    for (int k = kKinds - 1; k > 0; --k) std::swap(idea[k], idea[int(rng.unit() * (k + 1))]);
    drawn = true;
  }
  void apply(const Idea& i) {
    const int bass = kDrums, syn = kDrums + kNotes, pick4 = int(i.u[0] * 4), pick3 = int(i.u[1] * 3);
    const bool four = on(0, 0) && on(0, 4) && on(0, 8) && on(0, 12), chords = gParam[kChords] > 0.5f;
    switch (i.kind) {
      case kGhosts: {  // soft snares between the backbeats
        constexpr int at[4][3] = {{7, 9, 15}, {3, 7, 10}, {9, 11, 15}, {2, 7, 15}};
        for (int s : at[pick4]) if (!on(2, s) && !on(1, (s + 1) & 15)) add(1, s, 1);
        if (i.u[1] < 0.5f) add(1, 9, 1);
        break;
      }
      case kOpenHats:  // the open hat on the off-beats; the closed one makes room
        for (int s = 2; s < kSteps; s += 4) if (four || s == 14 || (s == 6 && i.u[0] < 0.5f)) { if (!on(5, s) && live(5)) { rest(4, s); if (!on(4, s)) add(5, s, 2); } }
        break;
      case kFigure: {  // a percussion instrument that rests in the pattern, with a figure of its own
        constexpr int rows[5] = {8, 3, 9, 10, 7};
        constexpr unsigned figure[6] = {0x4949, 0x4848, 0x2424, 0x1449, 0x4894, 0x9292};  // (bit s: step s; 3+3+2, tresillo's answers, the clave)
        int r = -1;
        for (int k = 0; k < 5 && r < 0; ++k) { const int q = rows[(int(i.u[1] * 5) + k) % 5]; if (live(q) && strokes(q) == 0) r = q; }
        if (r < 0) break;
        const unsigned f = figure[int(i.u[0] * 6)];
        for (int s = 0; s < kSteps; ++s) if (f >> s & 1) add(r, s, (s & 3) == 3 || i.u[2] < 0.4f ? 1 : 2);
        break;
      }
      case kSixteenths: {  // the sixteenths filled in, softly: the maracas, or the hat when they are busy
        const int r = strokes(10) == 0 && live(10) ? 10 : 4;
        for (int s = 0; s < kSteps; ++s) if (r == 10 ? (s & 1) || (s & 3) == 2 : s & 1) { if (!on(5, s)) add(r, s, 1); }
        break;
      }
      case kKickPush: {  // a kick or two that lean into the next beat, never on a backbeat
        constexpr int at[4] = {10, 7, 11, 14};
        if (strokes(0) == 0) break;
        const int s = four ? (i.u[0] < 0.5f ? 15 : 11) : at[pick4];
        if (!on(1, s) && !on(2, s)) add(0, s, four ? 1 : 2);
        if (!four && i.u[1] < 0.4f && !on(1, 15)) add(0, 15, 1);
        break;
      }
      case kKickRest:  // the last kick that is not on a beat, or in four to the floor the fourth, left out
        if (strokes(0) < 3) break;
        for (int s = kSteps - 1; s > 0; --s) if (on(0, s) && (four ? s == 12 : s & 3)) { rest(0, s); break; }
        break;
      case kHatRest:  // air: the hats out of one quarter of the bar
        if (strokes(4) > 4) for (int s = 0; s < 4; ++s) rest(4, 4 * (1 + pick3) + s);
        break;
      case kClapLayer:  // the clap (or the rim) with the snare's backbeat, the snare with the clap's
        for (int s = 4; s < kSteps; s += 4) {
          if (on(1, s) && !on(2, s)) add(i.u[0] < 0.7f ? 2 : 3, s, 2);
          else if (on(2, s) && !on(1, s)) add(1, s, 1);
        }
        break;
      case kBassOctave:  // the octave as an answer to the root
        for (int s = 0, n = 0; s < kSteps && n < 2; ++s)
          if (on(bass, s)) for (int d = 1; d < kNotes; ++d) if (scale()[d] == 12) { const int t = s + (i.u[0] < 0.6f ? 2 : 3); if (t < kSteps && !anyOn(bass, t)) add(bass + d, t, 2), ++n; }
        break;
      case kBassApproach: {  // the last step leads by a step of the scale into the bar's first note
        int first = -1;
        for (int d = 0; d < kNotes; ++d) if (on(bass + d, 0)) { first = d; break; }
        if (first >= 0) add(bass + (first == 0 || (first < kNotes - 1 && i.u[0] < 0.5f) ? first + 1 : first - 1), 15, 4);
        break;
      }
      case kBassRest:  // one weak note of the bass left out
        if (strokes(bass) + strokes(bass + 7) < 2 && bassAt(0) < 0) break;
        for (int s = kSteps - 1 - int(i.u[0] * 6), k = 0; k < kSteps; ++k, --s) {
          const int t = s & 15;
          if ((t & 1) && anyOn(bass, t)) { for (int d = 0; d < kNotes; ++d) if (on(bass + d, t)) rest(bass + d, t); break; }
        }
        break;
      case kHarmony:  // a second voice a third to a sixth away from each note, that agrees with it and with the bass; chords: an echo of the stab
        for (int s = 0; s < kSteps; ++s)
          for (int d = 0; d < kNotes; ++d) {
            const uint8_t c = gPlayed[(syn + d) * kSteps + s];
            if (!sounds(c) || c & kMade) continue;
            if (chords) { const int t = s + 3; if (t < kSteps && !anyOn(syn, t)) add(syn + d, t, 1); break; }
            const int b = bassAt(s);
            for (int k : {2, 4, -2, 3, -3, 5}) if (const int e = d + (i.u[0] < 0.5f ? k : -k); e >= 0 && e < kNotes && scale()[e] % 12 != scale()[d] % 12 && agrees(e, d) && agrees(e, b)) { add(syn + e, s, (c & 7) == 4 ? 4 : 1); break; }
            break;
          }
        break;
      case kAnswer: {  // the synth answers itself later in the bar, or where it is silent puts a few chord notes between the bass's
        int first[kSteps], n = 0;
        for (int s = 0; s < kSteps; ++s) { first[s] = -1; for (int d = 0; d < kNotes; ++d) if (gPlayed[(syn + d) * kSteps + s] & 7 && !(gPlayed[(syn + d) * kSteps + s] & kMade)) { first[s] = d, ++n; break; } }
        constexpr int shift[3] = {8, 6, 3};
        if (n) {
          for (int s = 0, m = 0; s < kSteps && m < 3; ++s)
            if (const int t = s + shift[pick3]; first[s] >= 0 && t < kSteps && !anyOn(syn, t)) add(syn + near(first[s] + (i.u[0] < 0.5f ? 1 : -1), bassAt(t), first[s]), t, 2), ++m;
        } else {
          constexpr int at[4][3] = {{3, 6, 11}, {2, 10, 13}, {6, 9, 14}, {4, 7, 12}};
          int d = 2 + pick3;
          for (int s : at[pick4]) add(syn + (d = near(d + (i.u[2] < 0.5f ? 1 : -1), bassAt(s), d)), s, s == at[pick4][0] ? 2 : 1);
        }
        break;
      }
      case kSynthRest:  // the synth's last note left out
        for (int s = kSteps - 1, found = 0; s > 0 && !found; --s) for (int d = 0; d < kNotes; ++d) if (on(syn + d, s)) rest(syn + d, s), found = 1;
        break;
      case kGroundwork:  // what a beat stands on, where the pattern has none of it: a kick, a backbeat, hats
        if (strokes(0) == 0) for (int s : {0, i.u[0] < 0.5f ? 8 : 10}) add(0, s, 2);
        if (strokes(1) + strokes(2) == 0) for (int s : {4, 12}) add(live(1) ? 1 : 2, s, 2);
        if (strokes(4) + strokes(5) + strokes(10) == 0) for (int s = 0; s < kSteps; s += 2) add(4, s, s & 2 ? 1 : 2);
        break;
      case kBassLine:  // a pattern without a bass: the root with the kicks, and one other note that agrees with it
        if (bassAt(0) >= 0) break;
        if (strokes(0) == 0) add(bass, 0, 2);
        for (int s = 0; s < kSteps; ++s) if (on(0, s)) add(bass, s, s ? 2 : 3);
        add(bass + near(3 + pick3, 0, 0), i.u[0] < 0.5f ? 14 : 11, 2);
        break;
    }
  }
  // The break before a new phrase. The kick on one always stays; the pattern's own strokes rest to make room, and are back
  // in the next bar. what: 0 a fill on the last beat, 1 the kick and the bass drop out, 2 a stop, 3 a snare build, 4 toms.
  void breakBar(int what, float u) {
    const int bass = kDrums, syn = kDrums + kNotes;
    auto clear = [](int fromRow, int toRow, int fromStep) { for (int r = fromRow; r < toRow; ++r) for (int s = fromStep; s < kSteps; ++s) rest(r, s); };
    switch (what) {
      case 0:
        clear(4, 6, 13);
        if (u < 0.6f) add(7, 12, 2), add(7, 13, 1), add(6, 14, 2), add(6, 15, 3);
        else add(1, 13, 1), add(1, 14, 2), add(1, 15, 4);
        break;
      case 1:
        clear(0, 1, 5), clear(bass, bass + kNotes, 8);
        add(u < 0.5f ? 1 : 2, 14, 2), add(1, 15, 3);
        break;
      case 2:  // (silence from the last beat, or from half a beat after it, and a pick-up)
        clear(0, kRows, u < 0.5f ? 12 : 13);
        if (u < 0.25f || u > 0.75f) add(5, 14, 3); else add(1, 15, 3);
        break;
      case 3:
        clear(0, 1, 8), clear(3, 12, 12), clear(syn, syn + kNotes, 12);
        for (int s = 8; s < kSteps; ++s) if ((s & 1) == 0 || s > 11) add(1, s, s < 11 ? 1 : s < 14 ? 2 : s == 15 && u < 0.5f ? 4 : 3);
        break;
      case 4: {
        constexpr int figure[2][5] = {{8, 11, 12, 14, 15}, {9, 10, 12, 13, 15}};
        clear(4, 6, 8);
        for (int k = 0; k < 5; ++k) add(k < 2 || k == 3 ? 7 : 6, figure[u < 0.5f][k], k == 4 ? 3 : 2);
        break;
      }
    }
  }
  // The phrase of eight bars, by the bar's number & 7. How far the ideas may go: bar 0 the least, a breath at 4, the most at 6;
  // bar 7 leaves its room to the break.
  static constexpr double kForm[8] = {0.1, 0.4, 0.55, 0.65, 0.4, 0.65, 1.0, 0.45};
  static constexpr double kBreak[8] = {0, 0, 0, 0.18, 0, 0.04, 0, 0.88};  // the chance of a break
  struct Version { Idea idea[kKinds]; int n = 0, number = -1; };  // what was played in a bar: the first n of its ideas
  Version past[32];
  int back = 0, wasBack = 0, broke = -1, lastBreak = -1, number = 0;  // (back: this half phrase looks so many bars back; wasBack: and this bar did)
  float lift = 0;  // the energy this bar has over the knob's

  void bar(int slotNow, int numberNow) {
    const int cycle = std::clamp(int(gParam[kCycle]), 2, 64), at = numberNow % cycle, place = numberNow & 7;
    slot = slotNow, number = numberNow, ++version, wasBack = 0, broke = -1, lift = 0;
    std::copy_n(gCell + slot * kRows * kSteps, kRows * kSteps, seen);
    std::copy_n(seen, kRows * kSteps, gPlayed);
    if (number == 0) { for (Version& v : past) v.number = -1; back = 0; }
    if (at == 0 || !drawn) draw();
    const double amount = std::clamp(double(gParam[kVary]), 0.0, 1.0);
    // (the cycle's own rise and fall over the phrase's: the pattern itself at its beginning, near it again before its end)
    const double far = amount * std::min(1.0, 1.25 * kForm[place] * std::sin(M_PI * at / cycle));
    Version v;
    std::copy_n(idea, int(kKinds), v.idea);
    v.number = number, v.n = amount < 0.01 ? 0 : std::max(int(std::lround(far * 10)), place && at ? 1 : 0);
    // Now and then a half phrase goes back to what was played 4, 8 or 16 bars ago, in the bars where that was simpler.
    const double turn = rng.unit(), which = rng.unit(), chance = rng.unit(), kind = rng.unit(), u = rng.unit();  // (the same count in every bar)
    if ((number & 3) == 0) { constexpr int lags[4] = {4, 8, 8, 16}; const int l = lags[int(which * 4)]; back = turn < 0.45 && number >= 4 ? (l <= number ? l : 4) : 0; }
    if (back) if (const Version& p = past[(number - back) & 31]; p.number == number - back && p.n < v.n) { v = p, v.number = number, wasBack = back; }
    past[number & 31] = v;
    if (amount < 0.01) return;
    int rests = 0;
    for (int k = 0, used = 0; k < kKinds && used < v.n; ++k) {
      const int kd = v.idea[k].kind;
      if (kd == kKickRest || kd == kHatRest || kd == kBassRest || kd == kSynthRest) { if (rests == 2) continue; ++rests; }
      uint8_t was[kRows * kSteps];
      std::copy_n(gPlayed, kRows * kSteps, was);
      apply(v.idea[k]);
      used += !std::equal(was, was + kRows * kSteps, gPlayed);  // (an idea with nothing to do here gives its turn away)
    }
    clean();
    if (place == 0 && number > 0) {  // the one: clear, with a little air after it, and more energy in the whole bar
      lift = float(0.15 + 0.35 * amount);
      if (!on(0, 0)) add(0, 0, 3);
      if (u < 0.3 + 0.4 * amount) add(11, 0, 2);
      if (chance < 0.6) for (int r = 3; r < 11; ++r) rest(r, 1), rest(r, 3);
    }
    if (chance < kBreak[place] * std::min(1.0, 0.4 + 1.2 * amount)) {
      const int kinds = amount < 0.35 ? 2 : 5;  // (little variation: only the small breaks)
      broke = int(kind * kinds);
      if (broke == lastBreak) broke = (broke + 1) % kinds;
      breakBar(lastBreak = broke, float(u));
    }
  }
  // (the bass's ideas may have come after the synth's: an added synth note that rubs against the bass goes again)
  static void clean() {
    if (gParam[kChords] > 0.5f) return;
    for (int s = 0; s < kSteps; ++s) for (int d = 0; d < kNotes; ++d) if (uint8_t& c = gPlayed[(kDrums + kNotes + d) * kSteps + s]; c & kMade && !agrees(d, bassAt(s))) c = 0;
  }
  // An edit while a bar plays is heard and seen at once.
  void edited() {
    for (int r = 0; r < kRows; ++r) {
      if (!gFree[track(r)])  // (a track just closed to the variations is as drawn from here on)
        for (int s = 0; s < kSteps; ++s) if (uint8_t& c = gPlayed[r * kSteps + s]; c & (kMade | kAway)) c = seen[r * kSteps + s], ++version;
      for (int s = 0; s < kSteps; ++s) {
        const int i = r * kSteps + s;
        const uint8_t c = gCell[slot * kRows * kSteps + i];
        if (c == seen[i]) continue;
        if (c && r >= kDrums && r < kDrums + kNotes) for (int d = 0; d < kNotes; ++d) if (gPlayed[(kDrums + d) * kSteps + s] & kMade) gPlayed[(kDrums + d) * kSteps + s] = 0;
        seen[i] = gPlayed[i] = c, ++version;
      }
    }
  }
};

struct Event { long long at; int kind, a; float v; };  // kind: 0 a drum's stroke, 1 bass on, 2 bass off, 3 synth on, 4 synth off, 5 the step's lamp

// The room: eight delay lines through a Hadamard mix; each line's loss grows with the frequency, so the lows ring longest.
struct Room {
  static constexpr int kN = 8;
  static constexpr int kLen[kN] = {1123, 1327, 1559, 1801, 2089, 2351, 2687, 3001};
  std::vector<float> d[kN];
  int p[kN] = {};
  float lp[kN] = {}, gl[kN], gh[kN], hp = 0;
  Room() { for (int i = 0; i < kN; ++i) d[i].assign(kLen[i], 0), gl[i] = std::pow(10.0f, float(-3 * kLen[i] / (1.5 * kFs))), gh[i] = std::pow(10.0f, float(-3 * kLen[i] / (0.55 * kFs))); }
  void step(float x, float* l, float* r) {
    hp += 0.02f * (x - hp), x -= hp;  // (150 Hz: no kick in the room)
    float v[kN];
    for (int i = 0; i < kN; ++i) { const float y = d[i][p[i]]; lp[i] += 0.32f * (y - lp[i]); v[i] = gl[i] * lp[i] + gh[i] * (y - lp[i]); }
    *l = v[0] - v[2] + v[4] - v[6], *r = v[1] - v[3] + v[5] - v[7];
    for (int h = 1; h < kN; h *= 2)
      for (int i = 0; i < kN; i += 2 * h)
        for (int j = i; j < i + h; ++j) { const float a = v[j], b = v[j + h]; v[j] = a + b, v[j + h] = a - b; }
    for (int i = 0; i < kN; ++i) { d[i][p[i]] = x + 0.35355339f * v[i]; if (++p[i] == kLen[i]) p[i] = 0; }
  }
};

struct Voiced {  // an instrument and its player, asleep once it has been silent for a while
  std::unique_ptr<Tube> m;
  std::unique_ptr<Performer> p;
  float gain = 1;
  int quiet = 1 << 30;
  double lead = 0;
  void render(float* out, int n) {
    if (!p || quiet > kFs / 2) { std::fill(out, out + n, 0.0f); return; }
    p->render(out, n);
    float most = 0;
    for (int i = 0; i < n; ++i) { out[i] = std::isfinite(out[i]) ? out[i] * gain : 0; most = std::max(most, std::fabs(out[i])); }
    quiet = most > 3e-5f ? 0 : quiet + n;
  }
  void on(int key, int vel) { if (p) quiet = 0, p->noteOn(key, vel); }
  void off(int key) { if (p) p->noteOff(key); }
};

const char* const kKits[] = {"analog-kit", "tr-909", "electronic-kit"};
const char* const kBasses[] = {"acid-bass", "synth-bass-1", "synth-bass-2", "electric-bass", "pick-bass", "slap-bass-1"};
const char* const kSynths[] = {"lead-saw", "lead-square", "pad-polysynth", "synth-brass-1", "synth-strings-1", "pad-warm", "fx-crystal", "lead-calliope", "lead-fusion"};

constexpr float kSynthGain[] = {2.0f, 1.7f, 1.8f, 1.7f, 1.8f, 3.6f, 0.65f, 1.9f, 3.2f};  // (each to about the same loudness)

struct Engine {
  Voiced drum[kDrums], bass, synth[kVoices];
  int key[kVoices] = {-1, -1, -1, -1}, bassKey = -1, bassKind = 0, synthKind = 0;
  long long age[kVoices] = {}, now = 0, nextStep = 0;
  int step = 0, slot = 0, chain = 1, lamp = -1, lampSlot = 0;
  bool playing = false;
  Rng noise, dice, sway;
  Pink timing, touch, drift;
  Variations variations;
  int bar = 0;
  std::vector<Event> q;
  Room room;
  std::vector<float> echo[2];
  int echoAt = 0;
  float echoLp[2] = {}, duck = 0, echoLen = 18000, comp = 0, dc[2] = {}, dcX[2] = {}, mixNow[kDrums + 2] = {}, hatLevel = 1, fx[4] = {};

  explicit Engine(uint64_t seed) {
    Rng root(seed);  // (one seed from outside; the four streams' seeds are drawn from it)
    noise.reseed(root.next()), dice.reseed(root.next()), sway.reseed(root.next()), variations.rng.reseed(root.next());
    for (auto& e : echo) e.assign(96000, 0.0f);
    q.reserve(512);
    kit(0), setBass(0), setSynth(0);
  }
  void kit(int k) {
    for (int i = 0; i < kDrums; ++i) {
      if (i == 5) continue;  // (the open hat is the closed one's circuit: they choke each other)
      const Instrument* in = toyInstrument(k == 2 && !(drumMachineKey(false, kKeys[i])) ? "analog-kit" : kKits[k]);
      auto* m = new DrumMachineModel(*in);
      drum[i].m.reset(m), drum[i].p.reset(new DrumMachinePlayer(*m)), drum[i].quiet = 1 << 30, drum[i].gain = 1.2f * kBalance[i];
      m->seed(unsigned(1 + i + 16 * k));
    }
    knobs();
  }
  void knobs() {
    auto two = [](float x) { return std::exp2(2.4 * (x - 0.5)); };
    for (auto& d : drum) if (d.m) static_cast<DrumMachineModel*>(d.m.get())->setKnobs(two(gParam[kDecay]), std::exp2(1.2 * (gParam[kTune] - 0.5)), two(gParam[kTone]));
    auto cc = [](Voiced& v, float cut, float res) { if (v.p) v.p->soundController(74, int(127 * cut)), v.p->soundController(71, int(127 * res)); };
    cc(bass, gParam[kBassCut], gParam[kBassRes]);
    for (auto& s : synth) cc(s, gParam[kSynthCut], gParam[kSynthRes]);
  }
  static Voiced lead(const char* name, unsigned seed) {
    Voiced v;
    auto* m = new Lead(*toyInstrument(name));
    v.m.reset(m), v.p.reset(new LeadPlayer(*m));
    m->seed(seed), v.p->seed(seed);
    return v;
  }
  void setBass(int k) {
    bassKind = k, bassKey = -1;
    const char* n = kBasses[k];
    if (k < 3) {
      bass = lead(n, 101), bass.gain = k == 0 ? 2.3f : 2.1f;
    } else {
      Voiced v;
      const Instrument& in = *toyInstrument(n);
      auto* m = new ElectricBassModel(in);
      v.m.reset(m);
      v.p.reset(k == 3 ? static_cast<Performer*>(new ElectricBassPlayer(*m)) : k == 4 ? static_cast<Performer*>(new PickBassPlayer(*m)) : new SlapBassPlayer(*m, 1));
      m->seed(101), v.p->seed(101);
      v.gain = float(levelTrim(in)) * (k == 5 ? 1.5f : 1.7f), v.lead = std::min(v.p->latency(), kAhead);
      bass = std::move(v);
    }
    knobs();
  }
  void setSynth(int k) {
    synthKind = k;
    for (int i = 0; i < kVoices; ++i) synth[i] = lead(kSynths[k], unsigned(201 + i)), synth[i].gain = kSynthGain[k], key[i] = -1;
    knobs();
  }

  static uint8_t cell(int row, int st) { const uint8_t c = gPlayed[row * kSteps + st]; return c & kAway ? 0 : c & 7; }
  void put(double at, int kind, int a, float v) { q.push_back({(long long)(at * kFs), kind, a, v}); }
  int noteOf(int degree, int low) const {
    const int root = low + int(gParam[kRoot]);
    return root + kScales[std::clamp(int(gParam[kScale]), 0, 6)][degree];
  }
  double stepLength() const { return 15.0 / std::clamp(double(gParam[kTempo]), 40.0, 240.0); }

  void plan() {  // the events of one step, planned as it begins
    const double len = stepLength(), human = gParam[kHuman], laid = std::clamp(double(gParam[kLaid]), -1.0, 1.0);
    const float base = std::clamp(2 * gParam[kEnergy] - 1, -1.0f, 1.0f);  // (-1 calm .. 0 as drawn .. 1 driving)
    // (laid back: the odd sixteenths lie a little later too; the slow drift is one for the whole band, what players share)
    const double t = nextStep / kFs + ((step & 1) ? len * (0.66 * gParam[kSwing] + 0.07 * std::max(laid, 0.0)) : 0) + kAhead + 0.005 * human * drift.next(sway);
    const double room = std::min(1.0, len / 0.11);  // (at a fast tempo the same lean is a smaller one)
    auto lean = [&](int who) { return room * (laid > 0 ? laid * kLate[who] : laid * kEarly[who]); };
    auto early = [&](double most) { return human * (1 - 0.3 * base) * most * timing.next(noise); };  // (energy tightens the hands)
    // How hard: the cell's own level; with energy the bar's weights on it, without it all nearer to one soft level; then the hand's chance.
    // (a phrase's first bar has a little more energy, on the tracks the variations may play with)
    auto force = [&](float level, float spread, int track) {
      const float drive = gFree[track] ? std::min(base + variations.lift, 1.0f) : base;
      const float weak = (step & 1) ? 1 - 0.12f * float(human * human) : 1;  // (the other hand)
      level = drive > 0 ? level * std::exp2(drive * (0.12f + 0.5f * kWeight[step])) : level - 0.6f * drive * (0.55f - level);
      return std::clamp(level * weak * (1 + spread * float(human * (1 + 0.8 * human)) * touch.next(noise)), 0.05f, 1.0f);
    };
    put(t, 5, step | slot << 8, 0);
    for (int r = 0; r < kDrums; ++r)
      if (const int c = cell(r, step)) {
        const float v = force(kLevels[c], 0.22f, r);
        const double at = t + lean(r) + early(r == 0 ? 0.004 : 0.010);
        if (c == 4) {
          const int n = r == 4 || r == 10 ? 4 : 3;
          for (int k = 0; k < n; ++k) put(at + k * len / n, 0, r, v * (0.72f + 0.28f * k / (n - 1)));
        } else put(at, 0, r, v);
      }
    for (int d = 0; d < kNotes; ++d)
      if (const int c = cell(kDrums + d, step)) {
        const double at = t + lean(kDrums) + early(0.006) - bass.lead, held = 1 + 0.15 * laid - 0.2 * base;
        const int k = noteOf(d, 24) + (noteOf(d, 24) < 28 ? 12 : 0);
        put(at, 1, k, force(c == 4 ? 0.8f : kLevels[c], 0.08f, kDrums));
        put(at + (c == 4 ? len * 1.12 : len * (0.25 + 1.0 * gParam[kBassGate]) * 0.8 * held), 2, k, 0);
        break;  // (one bass note at a time: the lowest)
      }
    for (int d = 0; d < kNotes; ++d)
      if (const int c = cell(kDrums + kNotes + d, step)) {
        const double at = t + lean(kDrums + 1) + early(0.008), off = at + len * (c == 4 ? 4.0 : 0.3 + 3.2 * gParam[kSynthGate] * gParam[kSynthGate]);
        const int* sc = kScales[std::clamp(int(gParam[kScale]), 0, 6)];
        const int n = gParam[kChords] > 0.5f ? 3 : 1;
        const float v = force(kLevels[c], 0.08f, kDrums + 1);
        for (int j = 0; j < n; ++j) {
          const int deg = d + 2 * j, k = 57 - 9 + int(gParam[kRoot]) + (deg < 7 ? sc[deg] : 12 + sc[std::min(deg - 7, 7)]);
          put(at + (0.002 + 0.006 * std::max(laid, 0.0)) * j, 3, k, v * (n > 1 ? 0.8f : 1)), put(off, 4, k, 0);
        }
      }
  }
  void advance() {
    if (step == 0) variations.bar(slot, bar++);
    plan();
    const double len = stepLength();
    nextStep += (long long)(len * kFs);
    if (++step == kSteps) {
      step = 0;
      for (int k = 1; k <= kSlots; ++k) if (chain >> ((slot + k) & 3) & 1) { slot = (slot + k) & 3; break; }
    }
  }
  void fire(const Event& e) {
    const int vel = std::clamp(int(127 * e.v + 0.5f), 1, 127);
    switch (e.kind) {
      case 0: {
        Voiced& d = drum[e.a == 5 ? 4 : e.a];
        if (gMix[e.a] <= 0) break;
        if (e.a == 4 || e.a == 5) hatLevel = gMix[e.a];
        d.on(kKeys[e.a], vel);
        if (e.a == 0) duck = 1;
        break;
      }
      case 1: {
        const int was = bassKey;
        bassKey = e.a;
        if (bassKind < 3 && was >= 0) bass.p->portamento(was, 0.12);  // (still held: a slide into this one)
        bass.on(e.a, vel);
        if (was >= 0 && was != e.a) bass.off(was);
        break;
      }
      case 2: if (bassKey == e.a) bass.off(e.a), bassKey = -1; break;
      case 3: {
        int v = 0;
        for (int i = 0; i < kVoices; ++i) if (key[i] == e.a) { v = i; goto have; }
        for (int i = 1; i < kVoices; ++i) if ((key[i] < 0) != (key[v] < 0) ? key[i] < 0 : age[i] < age[v]) v = i;
      have:
        if (key[v] >= 0) synth[v].off(key[v]);
        key[v] = e.a, age[v] = now, synth[v].on(e.a, vel);
        break;
      }
      case 4: for (int i = 0; i < kVoices; ++i) if (key[i] == e.a) synth[i].off(e.a), key[i] = -1; break;
      case 5: lamp = e.a & 255, lampSlot = e.a >> 8; break;
    }
  }
  void stop() {
    playing = false, q.clear(), lamp = -1;
    if (bassKey >= 0) bass.off(bassKey), bassKey = -1;
    for (int i = 0; i < kVoices; ++i) if (key[i] >= 0) synth[i].off(key[i]), key[i] = -1;
  }
  void segment(float* outL, float* outR, int n) {
    static float x[kBlock], L[kBlock], R[kBlock], send[kBlock], ech[kBlock], low[kBlock];
    std::fill(L, L + n, 0.0f), std::fill(R, R + n, 0.0f), std::fill(send, send + n, 0.0f), std::fill(ech, ech + n, 0.0f), std::fill(low, low + n, 0.0f);
    static const float kSmooth = float(tauStep(0.008)), kDuckA = float(tauStep(0.11)), kCompA = float(tauStep(0.004)), kCompR = float(tauStep(0.16));
    for (int i = 0; i < kDrums; ++i) {
      if (i == 5) continue;
      drum[i].render(x, n);
      const float to = i == 4 ? hatLevel : gMix[i], pl = std::sqrt(0.5f * (1 - kPan[i])) * 1.4142f, pr = std::sqrt(0.5f * (1 + kPan[i])) * 1.4142f;
      for (int s = 0; s < n; ++s) {
        mixNow[i] += kSmooth * (to - mixNow[i]);
        const float y = x[s] * mixNow[i];
        L[s] += pl * y, R[s] += pr * y, send[s] += kRoomSend[i] * y;
      }
    }
    bass.render(x, n);
    for (int s = 0; s < n; ++s) mixNow[kDrums] += kSmooth * (gMix[kDrums] - mixNow[kDrums]), low[s] = x[s] * mixNow[kDrums];
    static float mid[kBlock];
    std::fill(mid, mid + n, 0.0f);
    static constexpr float kPlace[kVoices] = {-0.35f, 0.35f, -0.12f, 0.12f};
    static float side[kBlock];
    std::fill(side, side + n, 0.0f);
    for (int v = 0; v < kVoices; ++v) {
      synth[v].render(x, n);
      for (int s = 0; s < n; ++s) mid[s] += x[s], side[s] += kPlace[v] * x[s];
    }
    for (int s = 0; s < n; ++s) {
      mixNow[kDrums + 1] += kSmooth * (gMix[kDrums + 1] - mixNow[kDrums + 1]);
      const float g = mixNow[kDrums + 1];
      for (int k = 0; k < 4; ++k) fx[k] += kSmooth * (gParam[kDrive + k] - fx[k]);  // (the drive, the space, the echo, the pump)
      duck -= kDuckA * duck;
      const float down = 1 - 0.85f * fx[3] * duck;
      const float m = mid[s] * g * down, sd = side[s] * g * down, b = low[s] * (1 - 0.6f * fx[3] * duck);
      // the echo: three sixteenths, side to side, darker each time
      const float want = float(std::min(3 * stepLength() * kFs, 95000.0));
      echoLen += 0.0004f * (want - echoLen);
      const float at = echoAt - echoLen + 96000;
      const int i0 = int(at);
      const float f = at - i0;
      float e[2];
      for (int c = 0; c < 2; ++c) {
        const float a = echo[c][i0 % 96000], z = echo[c][(i0 + 1) % 96000];
        e[c] = a + f * (z - a);
        echoLp[c] += 0.28f * (e[c] - echoLp[c]);
      }
      echo[0][echoAt] = 0.9f * (m + sd) + 0.52f * echoLp[1];
      echo[1][echoAt] = 0.52f * echoLp[0];
      if (++echoAt == 96000) echoAt = 0;
      float rl, rr;
      room.step(send[s] + 0.45f * m + 0.3f * fx[2] * (e[0] + e[1]), &rl, &rr);
      const float w = 0.55f * fx[1];
      float yl = L[s] + b + m + sd + 0.75f * fx[2] * e[0] * down + w * rl, yr = R[s] + b + m - sd + 0.75f * fx[2] * e[1] * down + w * rr;
      // the mix's compressor: leaky integrators on its level, then the drive's soft clip, even with its knob
      const float lev = std::max(std::fabs(yl), std::fabs(yr));
      comp += (lev > comp ? kCompA : kCompR) * (lev - comp);
      const float over = comp > 0.5f ? std::pow(comp / 0.5f, -0.45f) : 1, pre = (1 + 5 * fx[0] * fx[0]) * over, post = 1 / (1 + 1.9f * fx[0]);
      float* y[2] = {&yl, &yr};
      for (int c = 0; c < 2; ++c) {
        float z = std::tanh(*y[c] * pre) * post;
        dc[c] = z - dcX[c] + 0.9993f * dc[c], dcX[c] = z;
        *y[c] = std::clamp(1.15f * gParam[kMaster] * dc[c], -0.99f, 0.99f);
      }
      outL[s] = yl, outR[s] = yr;
    }
  }
  void render(int n) {
    if (playing) while (nextStep < now + n) advance();
    int done = 0;
    while (done < n) {
      long long to = now + (n - done);
      for (size_t i = 0; i < q.size();) {
        if (q[i].at <= now) { const Event e = q[i]; q.erase(q.begin() + long(i)); fire(e); i = 0; }
        else to = std::min(to, q[i].at), ++i;
      }
      const int m = int(to - now);
      segment(gOut + done, gOut + kBlock + done, m);
      done += m, now += m;
    }
  }
};
std::unique_ptr<Engine> gE;
}  // namespace

API void bb_init(uint32_t a, uint32_t b) { for (float& m : gMix) m = 1; for (uint8_t& f : gFree) f = 1; gE.reset(new Engine(uint64_t(a) << 32 | b)); }
API uint8_t* bb_cells() { return gCell; }
API float* bb_params() { return gParam; }
API float* bb_mix() { return gMix; }
API uint8_t* bb_free() { return gFree; }
API float* bb_out() { return gOut; }
API void bb_changed() { gE->knobs(), gE->variations.edited(); }  // (after a write to bb_params)
API void bb_kit(int k) { gE->kit(std::clamp(k, 0, 2)); }
API void bb_bass(int k) { gE->setBass(std::clamp(k, 0, 5)); }
API void bb_synth(int k) { gE->setSynth(std::clamp(k, 0, 8)); }
API void bb_chain(int mask, int slot) { gE->chain = mask & 15 ? mask & 15 : 1; if (slot >= 0) gE->slot = slot & 3; }
API void bb_play(int on) {
  if (on) { gE->stop(), gE->bar = 0, gE->playing = true, gE->step = 0, gE->nextStep = gE->now; } else gE->stop();
}
API int bb_lamp() { return gE->lamp < 0 ? -1 : gE->lamp | gE->lampSlot << 8; }
API uint8_t* bb_played() { return gPlayed; }  // the bar now playing (kMade, kAway), of the pattern bb_played_slot, new at each version
API int bb_played_slot() { return gE->variations.slot; }
API int bb_played_version() { return gE->variations.version; }
API int bb_bar_number() { return gE->variations.number; }
API int bb_bar_back() { return gE->variations.wasBack; }  // this bar goes back so many bars (0: it does not)
API int bb_bar_break() { return gE->variations.broke; }  // the break in it (-1: none)
API void bb_try_bar(int slot, int number) { gE->variations.bar(slot & 3, number); }  // (a bar made and not played: vary.mjs)
API void bb_hit(int row, int degree) {  // (one sound now, to hear a row or a note)
  const double t = gE->now / kFs;
  if (row < kDrums) gE->put(t, 0, row, 0.8f);
  else if (row == kDrums) { const int k = gE->noteOf(degree, 24), key = k < 28 ? k + 12 : k; gE->put(t, 1, key, 0.8f), gE->put(t + 0.25, 2, key, 0); }
  else { const int k = 48 + int(gParam[kRoot]) + kScales[std::clamp(int(gParam[kScale]), 0, 6)][degree & 7]; gE->put(t, 3, k, 0.8f), gE->put(t + 0.3, 4, k, 0); }
}
API void bb_render(int n) { gE->render(std::clamp(n, 1, kBlock)); }
API double bb_dice() { return gE->dice.unit(); }  // 0 .. 1, for the page's chance (xoshiro256**: src/rng.h)
