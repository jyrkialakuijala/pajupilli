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
#include <new>
#include <vector>

#include "../src/drummachine.h"
#include "../src/ebass.h"
#include "../src/guitarinst.h"
#include "../src/lead.h"
#include "../src/rng.h"
#include "../src/songclock.h"
#include "../src/tonewheel.h"
#include "amps.h"
#include "morph.h"
#include "onebass.h"
#include "compressors.h"
#include "registry.h"
#include "solohands.h"
#include "soloist.h"
#include "mouth.h"
#include "../src/player.h"
#include "../src/calibrate.h"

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
             kSynthGate, kRoot, kScale, kChords, kMaster, kLaid, kEnergy, kVary, kCycle, kPunch, kGlue, kHome, kScene, kBands, kOver, kSolo = kOver + beatbox::kOvers, kSoloLevel, kRestless, kUsual, kLengthLaw, kIntervalLaw, kReading, kLinger, kAccords, kWildness, kAmpKind, kAmpDrive = kAmpKind + 4, kAmpBlend = kAmpDrive + 4, kSoloRoom = kAmpBlend + 4, kSoloUnder, kOrnate, kMouthy, kLayer, kLayerSound, kParams };  // (kLaid -1 pushing .. 0 .. 1 laid back; kEnergy 0.5: as drawn; kVary: how far the variations go, 0 none; kCycle: the bars after which they are back)
float gParam[kParams] = {120, 0, 0.2f, 0.2f, 0.25f, 0.2f, 0.3f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.6f, 0.5f, 0.5f, 0.6f, 9, 0, 0, 0.8f, 0, 0.5f, 0, 16, 0, 0, 0.5f};  // (kBands: 0 five bands, 1 .. 3: 32, 128, 256; from kOver on: scenes.h's shape)
float gStack[beatbox::kStack];  // a stack of the beat's own (scenes.h)
bool gOwn = false;
const float* stackOfScene(int k) {
  static float all[beatbox::kScenes][beatbox::kStack];
  static const bool made = [] { for (int s = 0; s < beatbox::kScenes; ++s) beatbox::stackOf(beatbox::kSceneOf[s], all[s]); return true; }();
  return all[made ? k : 0];
}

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

uint8_t gCell[kSlots * kRows * kSteps];  // (the patterns as they are now: the page's, or on their way to the next beat's)
using Beat = beatbox::Beat<kSlots, kRows, kSteps, kParams>;
Beat gBeat = [] { Beat b; std::copy(gParam, gParam + kParams, b.knobs.begin()); return b; }(), gNext;  // what the page asks for, and the beat it turns into (morph.h)
int gMorphBars = 0, gMorphId = 0;  // (0: it stays; a number for each next beat)
bool switches(int p) { return p == kRoot || p == kScale || p == kChords || p == kCycle || p == kScene || p == kBands || p == kSolo || (p >= kAmpKind && p < kAmpKind + 4) || p == kSoloUnder || p == kLayerSound; }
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
// At the cycle's end the beat comes towards home, kHome of the way (1: the pattern itself): the rest of the ideas stay and begin the
// next cycle, with new ones after them. Each cycle keeps the same share, a leaky integrator: the beat wanders, never farther and farther.
struct Variations {
  enum Kind { kGhosts, kOpenHats, kFigure, kSixteenths, kKickPush, kKickRest, kHatRest, kClapLayer, kBassOctave, kBassApproach, kBassRest,
              kHarmony, kAnswer, kSynthRest, kGroundwork, kBassLine,
              kBassTurn, kBassPush, kSynthTurn, kSynthShift, kKinds };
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
  int kept = 0, most = 0;  // (the ideas kept from the last cycle, the first in the order; the most a bar of this one has had)
  void towardsHome(double home) {
    Idea was[kKinds];
    std::copy_n(idea, int(kKinds), was);
    int n = std::min(most, int(kKinds));
    const int keep = std::min(n, int(std::lround((1 - home) * n)));
    for (int left = n; left > keep; --left) {  // (any of them may go, the old and the new; the others keep their order)
      const int out = std::min(left - 1, int(rng.unit() * left));
      std::copy(was + out + 1, was + left, was + out);
    }
    draw();
    for (int k = keep - 1; k >= 0; --k) {
      int at = 0;
      while (idea[at].kind != was[k].kind) ++at;
      std::copy_backward(idea, idea + at, idea + at + 1);
      idea[0] = was[k];
    }
    kept = keep, most = 0;
  }
  static int noteAt(int from, int s) { for (int d = 0; d < kNotes; ++d) if (on(from + d, s)) return d; return -1; }
  static void move(int from, int d, int s, int e, int t) {  // the note d at step s, to e at t: it rests, and the other sounds as hard as it
    if (e < 0 || e >= kNotes || !live(from) || gPlayed[(from + e) * kSteps + t] || (t != s && anyOn(from, t))) return;
    const int v = gPlayed[(from + d) * kSteps + s] & 7;
    rest(from + d, s), add(from + e, t, v);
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
      case kBassTurn: {  // the line turns: one or two notes of the bar's second half go to another step of the scale; the root on one stays
        for (int s = 8 + int(i.u[1] * 4), n = i.u[2] < 0.5f ? 1 : 2; s < kSteps && n; ++s)
          if (const int d = noteAt(bass, s); d >= 0) move(bass, d, s, near(d + (i.u[0] < 0.5f ? 2 : -2), bassAt(0), d), s), --n;
        break;
      }
      case kBassPush:  // a bass note on a beat comes a sixteenth early
        for (int k = 0; k < 3; ++k)
          if (const int s = 4 + 4 * ((pick3 + k) % 3), d = noteAt(bass, s); d >= 0 && !anyOn(bass, s - 1)) { move(bass, d, s, d, s - 1); break; }
        break;
      case kSynthTurn:  // the phrase ends elsewhere: its last note, or its last two, on other notes that agree with the bass
        for (int s = kSteps - 1, n = i.u[1] < 0.5f ? 1 : 2; s > 0 && n; --s)
          if (const int d = noteAt(syn, s); d >= 0) move(syn, d, s, near(d + (i.u[0] < 0.5f ? 1 : -1) * (i.u[2] < 0.6f ? 1 : 2), bassAt(s), d), s), --n;
        break;
      case kSynthShift:  // one note of the synth a sixteenth or an eighth late, or early
        for (int k = 0; k < kSteps - 1; ++k) {
          const int s = 1 + (int(i.u[0] * 15) + k) % 15, t = s + (i.u[1] < 0.4f ? -1 : i.u[1] < 0.75f ? 1 : 2), d = noteAt(syn, s);
          if (d >= 0 && t < kSteps && !anyOn(syn, t)) { move(syn, d, s, near(d, bassAt(t), -1), t); break; }
        }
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
    const double home = std::clamp(double(gParam[kHome]), 0.0, 1.0);
    if (number == 0) kept = most = 0;
    if (at == 0 && number && drawn) towardsHome(home); else if (at == 0 || !drawn) draw();
    const double amount = std::clamp(double(gParam[kVary]), 0.0, 1.0);
    // (the cycle's own rise and fall over the phrase's: the pattern itself at its beginning, near it again before its end)
    const double from = kept ? 1 - home : 0;  // (where the cycle's rise begins)
    const double far = amount * std::min(1.0, 1.25 * kForm[place] * (from + (1 - from) * std::sin(M_PI * at / cycle)));
    Version v;
    std::copy_n(idea, int(kKinds), v.idea);
    v.number = number, v.n = amount < 0.01 ? 0 : std::max(int(std::lround(far * 10)), place && at ? 1 : 0);
    if (kept && amount >= 0.01) v.n = std::max(v.n, place ? kept : (3 * kept + 3) / 4);  // (a phrase's first bar still the simplest)
    most = std::max(most, v.n);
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

struct Event { long long at; int kind, a; float v; };  // kind: 0 a drum's stroke, 1 bass on, 2 bass off, 3 synth on, 4 synth off, 5 the step's lamp, 12 and 13 the synth under the electric bass on and off

// The room: eight delay lines through a Hadamard mix; each line's loss grows with the frequency, so the lows ring longest.
struct Room {
  static constexpr int kN = 8;
  static constexpr int kLen[kN] = {1123, 1327, 1559, 1801, 2089, 2351, 2687, 3001};
  std::vector<float> d[kN];
  int p[kN] = {};
  float lp[kN] = {}, gl[kN], gh[kN], hp = 0;
  explicit Room(double low = 1.5, double high = 0.55) { for (int i = 0; i < kN; ++i) d[i].assign(kLen[i], 0), gl[i] = std::pow(10.0f, float(-3 * kLen[i] / (low * kFs))), gh[i] = std::pow(10.0f, float(-3 * kLen[i] / (high * kFs))); }  // (s to -60 dB)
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

// The alto flute's model runs at 36 kHz: its sound brought up to 48 kHz, 4 : 3, by a windowed sinc of 24 of its samples.
struct Raise {
  static constexpr int kTaps = 24;
  float z[2 * kTaps] = {}, in[kBlock] = {}, h[4][kTaps];
  int at = 0, phase = 0;
  Raise() {
    for (int p = 0; p < 4; ++p) {
      double sum = 0;
      for (int k = 0; k < kTaps; ++k) {
        const double x = k - (kTaps / 2 - 1) - p / 4.0, w = 0.5 + 0.5 * std::cos(M_PI * x / (kTaps / 2 + 0.5)), y = 0.94 * M_PI * x;
        sum += h[p][k] = float(w * (std::fabs(y) < 1e-9 ? 1 : std::sin(y) / y));
      }
      for (float& x : h[p]) x = float(x / sum);
    }
  }
  int needs(int n) const { return (phase + 3 * n) / 4; }
  void run(float* out, int n) {
    for (int i = 0, k = 0; i < n; ++i) {
      if ((phase += 3) >= 4) phase -= 4, z[at] = z[at + kTaps] = in[k++], at = (at + 1) % kTaps;
      float y = 0;
      for (int j = 0; j < kTaps; ++j) y += h[phase][j] * z[at + j];
      out[i] = y;
    }
  }
};
struct Voiced {  // an instrument and its player, asleep once it has been silent for a while
  std::unique_ptr<Tube> m;
  std::unique_ptr<Performer> p;
  std::unique_ptr<Raise> raise;  // (nullptr: its model runs at 48 kHz)
  float gain = 1;
  int quiet = 1 << 30;
  double lead = 0;
  void render(float* out, int n) {
    if (!p || quiet > kFs / 2) { std::fill(out, out + n, 0.0f); return; }
    if (raise) p->render(raise->in, raise->needs(n)), raise->run(out, n); else p->render(out, n);
    float most = 0;
    for (int i = 0; i < n; ++i) { out[i] = std::isfinite(out[i]) ? out[i] * gain : 0; most = std::max(most, std::fabs(out[i])); }
    quiet = most > 3e-5f ? 0 : quiet + n;
  }
  void on(int key, int vel) { if (p) quiet = 0, p->noteOn(key, vel); }
  void off(int key) { if (p) p->noteOff(key); }
};

constexpr float kUnderGain[3] = {0.78f, 0.75f, 1.2f};  // (each synth bass under the electric one: its fundamental as loud as the string's)
const char* const kKits[] = {"analog-kit", "PJ909", "electronic-kit"};
const char* const kBasses[] = {"acid-bass", "synth-bass-1", "synth-bass-2", "electric-bass"};  // (from the fourth on one bass, by the hand that plays it: onebass.h)
constexpr float kHandGain[beatbox::kHands] = {1, 1.88f, 0.68f};  // (a player evens out his hands: within 1.5 dB of each other)
const char* const kSolos[] = {"lead-fusion", "lead-square", "lead-chiff", "lead-calliope", "lead-voice", "lead-charang", "distortion-guitar", "rock-organ", "flute", "alto"};
constexpr float kHeadGain[beatbox::kAmpKinds] = {1, 3.0f, 1.95f, 2.75f, 1, 0.32f, 0.91f};  // (the guitar through each amplifier as loud as through its own)
constexpr float kSoloGain[] = {5.86f, 2.8f, 4.17f, 2.99f, 4.28f, 4.64f, 1.39f, 7.57f, 1.9f, 3.85f};  // (each to about the same loudness: solo.mjs)
const char* const kSynths[] = {"lead-saw", "lead-square", "pad-polysynth", "synth-brass-1", "synth-strings-1", "pad-warm", "fx-crystal", "lead-calliope", "lead-fusion"};

constexpr float kSynthGain[] = {2.0f, 1.7f, 1.8f, 1.7f, 1.8f, 3.6f, 0.65f, 1.9f, 3.2f};  // (each to about the same loudness)

struct Engine {
  Voiced drum[kDrums], bass, synth[kVoices], solo;
  beatbox::Soloist<Rng> soloist;  // (soloist.h)
  int soloKind = 0, soloKey = -1, soloBar = 0;
  Voiced under;  // (a synth bass under the electric one: the same notes, the fundamental its own)
  int underKind = -1, underKey = -1;
  float underNow = 0, underSwell = 0, splitHz = 90, split[4] = {};
  struct Stroke { int key = 60, next = -1, under = -1; double secs = 0.1; bool slide = false; unsigned chord = 0; beatbox::Touch how; };  // (a note to come; next: the key slurred into, -1 none; chord: the harmony's keys, a bit each of the 12)
  Stroke strokes[64];
  int strokeNext = 0, strokeNow = -1, down[8] = {}, downs = 0;  // (the keys held, which a bend makes other than the notes heard)
  float roll = 0, rollFrom = 0, rollTo = 0, pull = 0, held = 0, sinceOn = 0, bendSecs = 0.1f, shake = 0;
  float toneNow = 0, toneTo = 0, gritNow = 0, gritTo = 0, levelNow = 1, levelTo = 1, potNow = -1, trebleNow = -1, in2 = 1e-6f, out2 = 1e-6f, tilt[2] = {};
  beatbox::Amp amps[4] = {beatbox::Amp(kFs), beatbox::Amp(kFs), beatbox::Amp(kFs), beatbox::Amp(kFs)};  // (the drums', the bass's, the synth's, the soloist's)
  int headKind = 0, headDrive = 10;  // (the amplifier the guitar is plugged into, 0 its own; Drive in twentieths)
  GuitarModel* guitar = nullptr;
  TonewheelModel* organ = nullptr;
  beatbox::MouthFlute* flute = nullptr;
  beatbox::Mouth mouth{kFs};
  // A flute's ornament under way: fingers to move, each at its time after the note's start; to: the key; over: held over the one before it (a trill's upper note).
  struct Finger { float at; int key; bool over; } fingers[96];
  int fingersAll = 0, fingerNext = 0;
  std::array<double, 9> upperBars{};
  double handAt = 7;  // (the guitarist's left hand: a fret, eased)
  long long stopped = 0;  // (when: an organ hums on, and is faded out a second later)
  // The organist's other hand and arms: a chord held on the lower manual, and what lies along the keys, each key counted once for all of them.
  struct Grip { int n = 0, key[10] = {}; };
  Grip grips[16], gripNow;
  int gripNext = 0, gripUntil = 0, gripRoot = -1;
  struct Arm { bool on = false; int div = 0, lo = 0, hi = -1; bool whites = false; double t = 0, secs = 1; float from = 0, to = 0, wide = 1, wider = 1; } armOf[2];
  beatbox::Gesture gestures[32];
  double gestureSecs[32] = {};
  int gestureNext = 0;
  unsigned char pressed[2][128] = {};
  float loudOrgan = 1e-4f, squeeze = 1;  // (the organ's own compressor: many keys are not to be many times as loud)
  double shakeAt = 0;  // (the vibrato's phase, turns)
  int slurOn = -1;    // (the string that rings on into the next note)
  float soloNow = 0, rise = 1, riseBy = 0, riseLoud = 0, riseA = 0, riseB = 0;  // (the riser: noise through a band going up, cut as the new begins)
  Rng hiss;
  int key[kVoices] = {-1, -1, -1, -1}, bassKey = -1, bassKind = 0, synthKind = 0;
  long long age[kVoices] = {}, now = 0, nextStep = 0;
  int step = 0, slot = 0, chain = 1, lamp = -1, lampSlot = 0;
  bool playing = false;
  Rng noise, dice, sway;
  Pink timing, touch, drift;
  Variations variations;
  beatbox::Chain chainOf;  // (the compressors)
  beatbox::ManyBands many;  // (the layers giving way in more than five bands; 0: not in use)
  float out = 1;            // (silent for a moment while the number of bands, and with it the delay, changes)
  int wait = 0;
  int bar = 0;
  std::vector<Event> q;
  Room room;
  // The soloist's own reverb, before it comes into the mix: for a single line; chords would smear in it, and the organ has its room.
  Room hall{2.2, 1.0};
  std::vector<float> before = std::vector<float>(1200, 0.0f);  // (25 ms: the note first, then its room)
  int beforeAt = 0, hallQuiet = 1 << 30;
  float sent = 0, underKick = 0, underBy = 0;  // (how much goes there now; the kick's shadow 0 .. 1, its depth in octaves of level)
  int kicked = 0;
  std::vector<float> echo[2];
  int echoAt = 0;
  float echoLp[2] = {}, duck = 0, echoLen = 18000, comp = 0, dc[2] = {}, dcX[2] = {}, mixNow[kDrums + 2] = {}, hatLevel = 1, fx[4] = {};

  explicit Engine(uint64_t seed) {
    Rng root(seed);  // (one seed from outside; the four streams' seeds are drawn from it)
    noise.reseed(root.next()), dice.reseed(root.next()), sway.reseed(root.next()), variations.rng.reseed(root.next()), soloist.rng.reseed(root.next()), hiss.reseed(root.next()), soloist.hand.reseed(root.next());
    for (auto& e : echo) e.assign(96000, 0.0f);
    q.reserve(512);
    kit(0), setBass(0), setSynth(0);
  }
  void kit(int k) { for (int i = 0; i < kDrums; ++i) setDrum(i, k); knobs(); }
  void setDrum(int i, int k) {
    if (i == 5) return;  // (the open hat is the closed one's circuit: they choke each other)
    const Instrument* in = toyInstrument(k == 2 && !(drumMachineKey(false, kKeys[i])) ? "analog-kit" : kKits[k]);
    auto* m = new DrumMachineModel(*in);
    drum[i].m.reset(m), drum[i].p.reset(new DrumMachinePlayer(*m)), drum[i].quiet = 1 << 30, drum[i].gain = 1.2f * kBalance[i], kitNow[i] = k;
    m->seed(unsigned(1 + i + 16 * k));
  }
  void knobs() {
    auto two = [](float x) { return std::exp2(2.4 * (x - 0.5)); };
    for (auto& d : drum) if (d.m) static_cast<DrumMachineModel*>(d.m.get())->setKnobs(two(gParam[kDecay]), std::exp2(1.2 * (gParam[kTune] - 0.5)), two(gParam[kTone]));
    auto cc = [](Voiced& v, float cut, float res) { if (v.p) v.p->soundController(74, int(127 * cut)), v.p->soundController(71, int(127 * res)); };
    cc(bass, gParam[kBassCut], gParam[kBassRes]), cc(under, gParam[kBassCut], gParam[kBassRes]);
    for (auto& s : synth) cc(s, gParam[kSynthCut], gParam[kSynthRes]);
  }
  static Voiced lead(const char* name, unsigned seed) {
    Voiced v;
    auto* m = new Lead(*toyInstrument(name));
    v.m.reset(m), v.p.reset(new LeadPlayer(*m));
    m->seed(seed), v.p->seed(seed);
    return v;
  }
  static Voiced bassOf(int k) {
    Voiced v;
    if (k < 3) { v = lead(kBasses[k], 101), v.gain = k == 0 ? 2.3f : 2.1f; return v; }
    const Instrument& in = *toyInstrument(kBasses[3]);
    auto* m = new beatbox::OneBass(in);
    v.m.reset(m), v.p.reset(new beatbox::BassHands(*m));
    m->seed(101), v.p->seed(101);
    handTo(v, k);
    return v;
  }
  static void handTo(Voiced& v, int k) {  // the electric bass to the fingers, the pick or the thumb
    static_cast<beatbox::BassHands*>(v.p.get())->take(k - 3);
    v.gain = 1.7f * float(levelTrim(*toyInstrument(kBasses[3]))) * kHandGain[k - 3], v.lead = std::min(v.p->latency(), kAhead);
  }
  void setBass(int k) {
    if (bassKind >= 3 && k >= 3 && bass.p) handTo(bass, k); else bass = bassOf(k);
    bassKind = k, bassKey = -1, knobs();
  }

  // The synth bass under the electric one, as in a studio: it has the fundamental, at an even level, the electric bass what is over it.
  // It comes after the bass's amplifier, and swells in behind the string's attack.
  bool layered() const { return bassKind >= 3 && gParam[kLayer] > 0; }
  void underSound() {
    const int k = std::clamp(int(gParam[kLayerSound] + 0.5f), 0, 2);
    if (k == underKind) return;
    under = bassOf(k), under.gain *= kUnderGain[k], underKind = k, underKey = -1, knobs();
  }
  void layer(float* x, int n) {
    const float to = layered() ? gParam[kLayer] : 0;
    if (to <= 0 && underNow < 1e-4f) { underNow = 0; if (underKey >= 0) under.off(underKey), underKey = -1; return; }
    static float y[kBlock];
    static const float kEase = float(tauStep(0.02)), kSwell = float(tauStep(0.018));
    under.render(y, n);
    // (the lows are taken from the bass as far as the knob is up; the synth is kept dark, the more so the lower its Cutoff)
    const float a = 1 - std::exp(float(-2 * M_PI / kFs) * splitHz), dark = 1 - std::exp(float(-2 * M_PI / kFs) * 150 * std::exp2(3 * gParam[kBassCut]));
    for (int s = 0; s < n; ++s) {
      underNow += kEase * (to - underNow), underSwell += kSwell * (1 - underSwell);
      split[0] += a * (x[s] - split[0]), split[1] += a * (split[0] - split[1]);
      split[2] += dark * (y[s] - split[2]), split[3] += dark * (split[2] - split[3]);
      x[s] += underNow * (underSwell * split[3] - split[1]);
    }
  }

  // ---- The next beat (morph.h). A sound that goes rings out under the new one.
  struct Leaving { Voiced v; float level = 0; int kind = -1; };
  Leaving gone[kDrums + 1 + kVoices];  // (the drums, the bass, the synth's voices)
  Voiced spare;                        // (the electric bass takes 5 to 10 ms to build: made beforehand, and kept)
  int kitNow[kDrums] = {};
  beatbox::Morph morph;
  int morphBar = -1, morphId = 0, landed = 0;  // (bars into it, -1: not begun)
  float morphNow = 0;
  bool arrived = false;  // (this bar is the next beat's first)
  bool turning() const { return morphBar >= 0 && gMorphBars > 0; }
  void ready() { if (!spare.p) spare = bassOf(3); }  // (before it plays)
  void leave(int i, Voiced& v, int kind = -1) {
    Leaving& g = gone[i];
    keep(g), g.v = std::move(v), g.level = 1, g.kind = kind;
  }
  void keep(Leaving& g) { if (g.kind >= 3 && !spare.p) spare = std::move(g.v); g.v = {}, g.kind = -1, g.level = 0; }
  void ringOut(int i, float* x, int n) {
    Leaving& g = gone[i];
    if (!g.v.p) return;
    static float y[kBlock];
    static const float kLess = float(std::exp(-1 / (0.6 * kFs)));
    g.v.render(y, n);
    for (int s = 0; s < n; ++s) x[s] += (g.level *= kLess) * y[s];
    if (g.level < 1e-3f || g.v.quiet > kFs / 2) keep(g);
  }
  void sounds(float m) {  // each part's sound: this beat's, or the next one's
    bool changed = false;
    auto has = [&](int part) { return m >= beatbox::Morph::soundAt(part); };
    for (int i = 0; i < kDrums; ++i) {
      const int k = has(beatbox::Morph::partOf(i)) ? gNext.kit : gBeat.kit;
      if (i != 5 && k != kitNow[i]) leave(i, drum[i]), setDrum(i, k), changed = true;
    }
    if (const int k = has(beatbox::kMorphBass) ? gNext.bass : gBeat.bass; k != bassKind) {
      if (bassKey >= 0) bass.off(bassKey);
      if (bassKind >= 3 && k >= 3) handTo(bass, k);  // (the same bass, another hand)
      else {
        Voiced v = k >= 3 && spare.p ? std::move(spare) : bassOf(k);
        if (k >= 3) handTo(v, k);
        leave(kDrums, bass, bassKind), bass = std::move(v);
      }
      bassKind = k, bassKey = -1, changed = true;
    }
    if (const int k = has(beatbox::kMorphSynth) ? gNext.synth : gBeat.synth; k != synthKind) {
      for (int i = 0; i < kVoices; ++i) { if (key[i] >= 0) synth[i].off(key[i]); leave(kDrums + 1 + i, synth[i]), synth[i] = lead(kSynths[k], unsigned(201 + i)), synth[i].gain = kSynthGain[k], key[i] = -1; }
      synthKind = k, changed = true;
    }
    if (changed) knobs();
  }
  // What the page asks for, as far on its way to the next beat as it is.
  void settle() {
    if (!turning()) { std::copy(gBeat.cells.begin(), gBeat.cells.end(), gCell), std::copy(gBeat.knobs.begin(), gBeat.knobs.end(), gParam); return; }
    morph.cells(gBeat, gNext, morphNow, gCell);
    const float by = beatbox::Morph::glide(beatbox::Morph::far(morphBar + step / double(kSteps), gMorphBars));
    for (int p = 0; p < kParams; ++p) {
      const float a = gBeat.knobs[size_t(p)], b = gNext.knobs[size_t(p)];
      gParam[p] = p == kChords ? (morphNow >= beatbox::Morph::soundAt(beatbox::kMorphSynth) ? b : a) : switches(p) || a == b ? a : p == kTempo ? a * std::pow(b / a, by) : a + by * (b - a);
    }
  }
  int soloIn() const { return soloKind ? soloBar % kLongBars : bar % kLongBars; }  // (bars into the phrase)
  void nextBar() {  // as a bar begins
    if (gMorphBars > 0 && morphId != gMorphId) { if (morphBar >= 0) backHome(); if (soloIn() == 0) morphId = gMorphId, morphBar = 0, morphNow = 0, morph.draw(sway); }
    else if (turning() && ++morphBar >= gMorphBars) land();
    else if (gMorphBars == 0 && morphBar >= 0) backHome();
    if (turning()) morphNow = beatbox::Morph::far(morphBar, gMorphBars), sounds(morphNow);
    settle();
    if (turning() && morphBar == gMorphBars - beatbox::Morph::kRiserBars) put(nextStep / kFs + kAhead, 8, int(beatbox::Morph::kRiserBars * kSteps * stepLength() * kFs), 0);
  }
  void mark() {  // for the page: what is not in its own pattern is added, what is gone from it rests
    for (int i = 0; i < kRows * kSteps; ++i) {
      const uint8_t mine = gBeat.cells[size_t(slot * kRows * kSteps + i)], now = gCell[slot * kRows * kSteps + i];
      uint8_t& c = gPlayed[i];
      if (mine != now && (c & 7) && !(c & kAway)) c |= kMade;
      if (mine && !now && !c) c = mine | kAway;
    }
  }
  void backHome() { morphBar = -1, morphNow = 0, sounds(0), settle(), knobs(); }
  void land() {
    sounds(1);
    gBeat = gNext, chain = gBeat.chain, gMorphBars = 0, morphBar = -1, morphNow = 0, ++landed;
    for (slot = 0; slot < kSlots - 1 && !(chain >> slot & 1);) ++slot;
    settle(), knobs(), arrived = true;
  }
  void setSolo(int k) {  // (0: none)
    soloKind = k, soloKey = strokeNow = slurOn = -1, downs = 0, guitar = nullptr, organ = nullptr, flute = nullptr, fingersAll = fingerNext = 0, mouth.quiet(), dropAll(), potNow = trebleNow = -1, roll = rollTo = pull = 0;
    if (!k) return;
    const char* name = kSolos[k - 1];
    headKind = 0, headDrive = 10, headDirt = 2, swap = 1;
    if (!std::strcmp(name, "distortion-guitar")) {
      Voiced v;
      guitar = new GuitarModel(*toyInstrument(name));
      v.m.reset(guitar);
      setenv("PJ_GUITAR_VIBRATO", "0", 1);  // (the vibrato is the soloist's own: the player's off, for this one alone)
      v.p.reset(new GuitarPlayer(*guitar));
      unsetenv("PJ_GUITAR_VIBRATO");
      v.p->seed(301);
      solo = std::move(v);
    } else if (!std::strcmp(name, "rock-organ")) {
      Voiced v;
      organ = new TonewheelModel(*toyInstrument(name));
      v.m.reset(organ), v.p.reset(new TonewheelPlayer(*organ));
      organ->seed(301), v.p->seed(301);
      TonewheelRegistration reg = organ->registration();
      reg.lower = {7, 2, 8, 3, 0, 0, 0, 0, 0};  // (darker and softer than the upper)
      reg.rotaryFast = false;
      static_cast<TonewheelPlayer*>(v.p.get())->setRegistration(reg);
      upperBars = {double(reg.upper[0]), double(reg.upper[1]), double(reg.upper[2]), double(reg.upper[3]), double(reg.upper[4]), double(reg.upper[5]), double(reg.upper[6]), double(reg.upper[7]), double(reg.upper[8])};
      float none = 0;
      organ->takeEarly(0, &none, &none, 1);  // (from now on heard in its room, by two microphones)
      solo = std::move(v);
    } else if (!std::strcmp(name, "flute") || !std::strcmp(name, "alto")) {
      Voiced v;
      const Instrument& in = *toyInstrument(name);
      flute = new beatbox::MouthFlute(in);
      v.m.reset(flute);
      auto* p = new Player(*flute);
      v.p.reset(p), p->setCalibration(toyCalibration(in));
      if (in.fs < 48000) v.raise.reset(new Raise);
      flute->seed(301), p->seed(301);
      solo = std::move(v);
    } else {
      solo = lead(name, 301);
    }
    solo.gain = kSoloGain[k - 1];
  }
  // The guitarist reads his fingering by the song's clock: it runs only while he plays, so that the bass hears nothing of it.
  struct Clocked {
    SongClock& c = SongClock::get();
    bool was = c.playing;
    double then = c.now;
    Clocked(bool on, double t) { if (on) c.playing = true, c.now = t; }
    ~Clocked() { c.playing = was, c.now = then; }
  };
  bool inScale(int k) const {
    const int* sc = kScales[std::clamp(int(gParam[kScale]), 0, 6)];
    const int pc = (((k - int(gParam[kRoot])) % 12) + 12) % 12;
    for (int d = 0; d < 8; ++d) if (sc[d] % 12 == pc) return true;
    return false;
  }
  // Where on the neck: near the hand, and on a string where the next note can be slurred into, if it is to be.
  void finger(const Stroke& s, int key) {
    static constexpr int kOpen[6] = {40, 45, 50, 55, 59, 64};
    JazzPlan plan;
    JazzStroke j;
    j.t = SongClock::get().now, j.key = key;
    j.place = std::clamp(-0.8 * double(s.how.feel[beatbox::kFeelTouch]), -1.0, 1.0);
    int best = -1;
    double least = 1e9;
    const int was = slurOn;
    if (was >= 0 && key - kOpen[was] >= 1 && key - kOpen[was] <= 21 && std::abs(key - down[0]) <= 7) {
      best = was, j.how = std::abs(key - down[0]) <= 3 && !s.slide ? JazzStroke::kSlur : JazzStroke::kSlide, j.secs = 0.05;
    } else {
      for (int k = 0; k < 6; ++k) {
        const int f = key - kOpen[k];
        if (f < 1 || f > 21) continue;
        double c = std::fabs(f - handAt) + (f > 15 ? 0.5 * (f - 15) : 0);
        if (s.next >= 0 && (s.next - kOpen[k] < 1 || s.next - kOpen[k] > 21)) c += 6;
        if (soloist.way.kind >= beatbox::kPowers) c += (s.how.deep ? 6 : 1) * std::max(0, 3 - k) + (s.how.deep ? 0 : std::max(0, f - 17));  // (high up the thick strings sound sharp, and nobody bends them)
        if (c < least) least = c, best = k;
      }
    }
    if (best >= 0) j.string = best, j.fret = key - kOpen[best], handAt += 0.5 * (j.fret - handAt);
    j.joins = best >= 0 && s.next >= 0 && std::abs(s.next - key) <= 7;
    slurOn = j.joins ? best : -1;
    plan.on = true, plan.strokes.push_back(j);
    static_cast<GuitarPlayer*>(solo.p.get())->setPlan(plan);
  }
  void hold(int div, int key, int vel) {
    if (key < 36 || key > 96) return;
    solo.quiet = 0;
    if (!pressed[div][key]++) static_cast<TonewheelPlayer*>(solo.p.get())->noteOnManual(div, key, vel);
  }
  void drop(int div, int key) {
    if (key < 36 || key > 96 || !pressed[div][key]) return;
    if (!--pressed[div][key]) static_cast<TonewheelPlayer*>(solo.p.get())->noteOffManual(div, key);
  }
  void dropAll() {  // (the counts; the keys themselves too if there is an organ)
    for (int d = 0; d < 2; ++d) for (int k = 0; k < 128; ++k) { if (pressed[d][k] && organ) static_cast<TonewheelPlayer*>(solo.p.get())->noteOffManual(d, k); pressed[d][k] = 0; }
    gripNow.n = 0, gripUntil = 0, gripRoot = -1;
    for (Arm& a : armOf) a.on = false, a.hi = -1, a.lo = 0;
  }
  void soloOn(int key, int vel) { if (organ) hold(TonewheelModel::kUpper, key, vel); else solo.on(key, vel); }
  void soloOff(int key) { if (organ) drop(TonewheelModel::kUpper, key); else solo.off(key); }
  void letGo() { for (int k = 0; k < downs; ++k) soloOff(down[k]); downs = 0; }
  // The chord at a step as a bit for each of the 12 keys, its root's degree in *root; richer (a seventh, a ninth) with tension.
  unsigned chordAt(int in, int st, float tension, int* root) const {
    const int* sc = kScales[std::clamp(int(gParam[kScale]), 0, 6)];
    const int octave = octaveOf(sc);
    int n = 3;
    const int on = rootAt(in, st, &n);
    unsigned bits = 0;
    for (const int d : {0, 2, 4, 6, 8}) if (d < 5 || tension > (d == 6 ? 0.45f : 0.7f)) bits |= 1u << ((sc[(on + d) % octave] + int(gParam[kRoot])) % 12);
    if (root) *root = on;
    return bits;
  }
  void arms(double dt) {
    static constexpr bool kWhite[12] = {true, false, true, false, true, true, false, true, false, true, false, true};
    for (Arm& a : armOf) {
      if (!a.on && a.hi < a.lo) continue;
      int lo = 0, hi = -1;
      if (a.on && (a.t += dt) < a.secs) {
        const float u = float(a.t / a.secs);
        lo = std::clamp(int(36 + 60 * (a.from + (a.to - a.from) * u)), 36, 96), hi = std::min(96, lo + int(a.wide + (a.wider - a.wide) * u) - 1);
      } else a.on = false;
      for (int k = lo; k <= hi; ++k) if ((k < a.lo || k > a.hi) && (!a.whites || kWhite[k % 12])) hold(a.div, k, 90);
      for (int k = a.lo; k <= a.hi; ++k) if ((k < lo || k > hi) && (!a.whites || kWhite[k % 12])) drop(a.div, k);
      a.lo = lo, a.hi = hi;
    }
  }
  void sweep(int at) {
    const beatbox::Gesture& g = gestures[at];
    Arm& a = armOf[g.upper ? 0 : 1];
    a.on = false, arms(0);  // (off what it lay on)
    a = {}, a.on = true, a.div = g.upper ? TonewheelModel::kUpper : TonewheelModel::kLower, a.whites = g.whites, a.secs = gestureSecs[at], a.from = g.from, a.to = g.to, a.wide = float(g.wide), a.wider = float(g.wider);
    shake = 1;
  }
  void grip(int at) {  // the left hand's next chord: the fingers the two have in common stay down
    const Grip& g = grips[at];
    for (int k = 0; k < g.n; ++k) hold(TonewheelModel::kLower, g.key[k], 80);
    for (int k = 0; k < gripNow.n; ++k) drop(TonewheelModel::kLower, gripNow.key[k]);
    gripNow = g;
  }
  void strike(int at, int vel) {
    const Stroke& s = strokes[at];
    const beatbox::Touch& how = s.how;
    const auto& y = how.feel;
    Clocked clock(guitar, double(now) / kFs);
    int keys[8] = {s.key}, n = 1, bend = 0;
    const float accords = std::clamp(gParam[kAccords], 0.0f, 1.0f);
    const bool whole = guitar && s.next < 0 && slurOn < 0 && !s.slide && s.secs > 0.2 && s.under < 0 && (how.chord || (how.deep == 0 && !how.neck && hiss.unit() < 0.7 * accords));  // (a chord rather than a bend)
    if (flute || how.deep == 12) ;
    else if (s.under >= 40 && guitar) keys[n++] = s.under;
    else if (how.deep > 0 && guitar) bend = how.deep;
    else if (how.bend > 0 && !organ && slurOn < 0 && !whole) bend = inScale(s.key - 2) || !inScale(s.key - 1) ? 2 : 1;  // (from the note under it in the scale)
    else if (organ && s.secs > 0.1 && s.secs < 3 && hiss.unit() < 0.15 + 0.65 * accords + (how.climax ? 0.3 : 0)) {  // locked hands: the chord hung under the tune
      const int most = 1 + int((0.6 + 0.4 * hiss.unit()) * 5 * accords + 0.5);
      for (int k = s.key - 3; k > s.key - 20 && k >= 48 && n <= most; --k) if (s.chord >> (k % 12) & 1) keys[n++] = k;
      if (how.tension > 0.55f) { const beatbox::Stop more = beatbox::stopFor(s.key, how.tension, 0.3f, false, 48, [&](int k) { return inScale(k); }, hiss); for (int k = 0; k < more.n && n < 8; ++k) keys[n++] = s.key - more.down[k]; }
    } else if (guitar && !s.slide && slurOn < 0 && s.next < 0 && how.split < 2 && how.neck < 1) {
      const float heavy = 0.5f * (y[beatbox::kFeelLoud] + y[beatbox::kFeelGrit]);
      if (whole || hiss.unit() < 0.05 + 0.6 * accords + 0.20 * heavy + 0.18 * how.tension + (how.climax ? 0.3 : 0) + (s.secs > 0.3 ? 0.12 : -0.05)) {
        if (y[beatbox::kFeelGrit] < -0.2f && how.tension < 0.5f) {  // turned down it is clean enough for a whole chord
          for (int k = s.key - 3; k > s.key - 17 && k >= 40 && n < 4; --k) if (s.chord >> (k % 12) & 1) keys[n++] = k;
        } else {
          const beatbox::Stop more = beatbox::stopFor(s.key, how.tension, 1, heavy > -0.1f, 40, [&](int k) { return inScale(k); }, hiss);
          for (int k = 0; k < more.n; ++k) keys[n++] = s.key - more.down[k];
        }
      }
    }
    for (int k = 1; k < n; ++k) for (int i = k + 1; i < n; ++i) if (keys[i] == keys[k]) keys[i--] = keys[--n];  // (each key once)
    // what else sounds now: the synth and the bass
    int others[kVoices + 1], m = 0;
    for (int k : key) if (k >= 0) others[m++] = k;
    if (bassKey >= 0) others[m++] = bassKey + 12;
    pull = organ || flute ? 0 : beatbox::pullFor(keys, n, others, m, how.tension);
    const bool joined = downs == 1 && n == 1 && !bend && std::fabs(roll) < 0.3f && (slurOn >= 0 || s.slide || strokes[std::max(strokeNow, 0)].next >= 0);
    if (!joined) letGo();
    if (joined && s.slide && !guitar && !flute) solo.p->portamento(down[0], 0.10);
    if (how.deep > 0 && slurOn >= 0) letGo(), slurOn = -1;
    const int first = flute ? ornament(s) : s.key - bend;
    if (guitar) {
      if (n == 1) finger(s, first); else slurOn = -1, static_cast<GuitarPlayer*>(solo.p.get())->setPlan({});
    }
    shakeAt = 0;
    roll = how.pull == beatbox::kLetDown ? 0.5f * float(bend) : 0, solo.p->setLipRoll(roll), solo.p->setModWheel(organ ? (shake > 0.5f ? 1 : 0) : 0);
    solo.p->setBrightness(1 + 0.6 * y[beatbox::kFeelBright]);
    solo.p->setDynamics(0.5 + 0.35 * y[beatbox::kFeelLoud]);
    const int was = downs ? down[0] : -1;
    if (was != first) soloOn(first, vel); else if (joined) letGo(), soloOn(first, vel);
    for (int k = 1; k < n; ++k) soloOn(keys[k], std::max(1, vel - 8));
    if (joined && was != first) soloOff(was);
    down[0] = first, downs = n;
    for (int k = 1; k < n; ++k) down[k] = keys[k];
    rollFrom = 0, rollTo = 0.5f * float(bend) - (bend && how.deep ? 0.07f : 0), sinceOn = 0,  // (a string struck hard is a little sharp: a held bend is tuned by ear)
    soloKey = s.key, strokeNow = at;
    if (how.deep > 0) bendSecs = float(std::min(0.4 * s.secs, 0.10 + 0.07 * how.deep)); else bendSecs = float(std::min(0.45 * s.secs, 0.07 + 0.10 * double(how.bend) + 0.05 * std::max(0.0f, y[beatbox::kFeelLate])));
    toneTo = y[beatbox::kFeelBright], gritTo = y[beatbox::kFeelGrit];
    levelTo = std::exp2(0.45f * y[beatbox::kFeelLoud] + (guitar || organ ? 1.3f * (how.v - 0.7f) : 0));
    if (organ && soloist.way.kind < beatbox::kWild) shake = how.climax || how.tension > 0.62f || (y[beatbox::kFeelClimax] > 0.3f && how.tension > 0.35f) ? 1 : how.tension < 0.2f ? 0 : shake;  // (the Leslies: up for the climax, down again as it lets go)
    if (flute) {
      if (how.tongue == beatbox::kBlownS) mouth.say(beatbox::kSs, 0.5f * how.v, std::min(0.16, 0.6 * s.secs));
      if (how.tongue == beatbox::kHardT) mouth.say(beatbox::kTs, 0.55f * how.v, 0.08);
    }
    if (!guitar && !organ && !flute) solo.p->soundController(74, 64 + 20 * y[beatbox::kFeelBright]);
  }
  int beside(int key, int way) const { for (int k = 1; k < 4; ++k) if (inScale(key + way * k)) return key + way * k; return key + way; }  // (the scale's next note)
  // The fingers' moves for a flute's note, from its ornament; the key it begins with.
  int ornament(const Stroke& s) {
    fingersAll = fingerNext = 0;
    const int up = beside(s.key, 1), low = beside(s.key, -1);
    const float quick = float(std::min(0.24 * s.secs, 0.055 + 0.018 * hiss.unit())), len = float(s.secs);  // (one touch)
    auto to = [&](float at, int key, bool over = false) { if (fingersAll < 96) fingers[fingersAll++] = {at, key, over}; };
    switch (s.how.ornament) {
      case beatbox::kLowerMordent: to(quick, low), to(2 * quick, s.key); return s.key;
      case beatbox::kUpperMordent: to(quick, up), to(2 * quick, s.key); return s.key;
      case beatbox::kTurn: to(quick, s.key), to(2 * quick, low), to(3 * quick, s.key); return up;
      case beatbox::kGrace: to(0.8f * quick, s.key); return s.how.feel[beatbox::kFeelBend] > 0 ? low : up;
      case beatbox::kSlideUp: to(quick, low), to(2 * quick, s.key); return beside(low, -1);
      case beatbox::kTrill: {  // quicker and quicker, from the note itself or from over it; a long one closes with a turn
        float at = len > 0.5f ? 0.12f + 0.10f * float(hiss.unit()) : 0.05f, half = 1 / (2 * (5.6f + 1.2f * float(hiss.unit())));
        const float end = len - (len > 0.6f ? 0.20f : 0.07f);
        while (at + 2 * half < end) to(at, up, true), to(at + half, s.key, true), at += 2 * half, half = std::max(half * 0.94f, 1 / (2 * 8.2f));
        if (len > 0.6f) to(at, low), to(at + 0.065f, s.key);
        return s.key;
      }
      default: return s.key;
    }
  }
  void moveFingers() {
    for (; fingerNext < fingersAll && downs && fingers[fingerNext].at <= sinceOn; ++fingerNext) {
      const Finger& f = fingers[fingerNext];
      const int was = down[downs - 1];
      if (f.key == was) continue;
      if (f.over && downs == 2 && f.key == down[0]) { solo.off(down[1]), downs = 1; continue; }  // (the upper finger down again)
      solo.on(f.key, 84);
      if (f.over) down[downs++] = f.key;
      else { for (int k = 0; k < downs; ++k) solo.off(down[k]); down[0] = f.key, downs = 1; }
    }
  }
  static int ampKind(int who) { return std::clamp(int(gParam[kAmpKind + who] + 0.5f), 0, beatbox::kAmpKinds - 1); }
  void amplify(int who, float* x, int n) {
    const int kind = who == 3 && guitar ? 0 : ampKind(who);  // (the guitar's is what it is plugged into: plugIn)
    amps[who].set(kind);
    if (kind) amps[who].process(x, n, gParam[kAmpDrive + who], std::clamp(gParam[kAmpBlend + who], 0.0f, 1.0f));
  }
  // The guitarist's distortion: less, neutral, more. With his own amplifier: a British combo behind a compressor pedal, a crunch
  // stack, the high-gain head; with one chosen on the page: its gain turned down.
  int dirtHeld = -1, headDirt = 2;  // (0 .. 2: held there, for the tests; what the amplifier stands at)
  float swap = 1;                   // (the sound faded for a moment while the amplifier is changed)
  static constexpr float kDirtUp[3] = {1.14f, 0.72f, 1};  // (as loud as with all of it)
  int dirt() const { return dirtHeld >= 0 ? dirtHeld : soloist.way.kind == beatbox::kFireworks ? 2 : soloist.dirt; }  // (the fireworks want all of it)
  void plugIn() {  // another amplifier, or its gain turned, built where the old one stands
    const int chosen = ampKind(3), drive = int(20 * std::clamp(gParam[kAmpDrive + 3], 0.0f, 1.0f) + 0.5f);
    if (chosen == headKind && drive == headDrive && (headDirt == dirt() || swap > 0)) return;
    headKind = chosen, headDrive = drive, headDirt = dirt();
    using G = GuitarAmp;
    const int kind = chosen || headDirt == 2 ? chosen : headDirt ? beatbox::kCrunchStack : beatbox::kBritish30;
    G::Preset p = kind == beatbox::kCleanCombo ? G::cleanCombo() : kind == beatbox::kBritish30 ? G::british30() : kind == beatbox::kCrunchStack ? G::crunchStack() : kind == beatbox::kBassStack || kind == beatbox::kFliptop ? beatbox::ampOf(kind) : G::slo();
    const double at = drive / 20.0 + (chosen ? 0.2 * (headDirt - 2) : headDirt ? 0 : -0.2), by = std::exp2(6 * (at - 0.5));
    p.volume = std::min(1.0, p.volume * by);
    if (kind == beatbox::kBritish30) p.stage[1].divider = std::min(1.0, p.stage[1].divider * by);
    if (!chosen && headDirt == 0) p.compRatio = 6, p.compAt = 0.02;
    G* amp = guitar->amp();
    amp->~G();
    new (amp) G(kFs, p);
    potNow = trebleNow = -1, solo.gain = kSoloGain[soloKind - 1] * kHeadGain[kind] * (chosen ? 1 : kDirtUp[headDirt]);
  }
  // The pedal under the guitarist's foot, after the amplifier: three formants that go from u by a to i, as loud as without it.
  float vowelAt = 0, vowelIn = 0, talkAt = 0, vowels[3][2] = {}, sungIn = 1e-6f, sungOut = 1e-6f;
  void sing(float* x, int n) {
    const Stroke* s = strokeNow >= 0 ? &strokes[strokeNow] : nullptr;
    const beatbox::Vowel says = s ? s->how.vowel : beatbox::kNoVowel;
    const float dt = float(n / kFs), beat = float(4 * stepLength());
    auto smooth = [](float u) { u = std::clamp(u, 0.0f, 1.0f); return u * u * (3 - 2 * u); };
    auto swing = [](float turns) { return 0.5f - 0.5f * float(std::cos(2 * M_PI * turns)); };
    talkAt += dt / (2 * beat), talkAt -= std::floor(talkAt);
    float to = vowelAt;
    if (says == beatbox::kWah) to = 1.15f * smooth(sinceOn / 0.32f) * (1 - 0.6f * smooth((sinceOn - 0.5f * float(s->secs)) / (0.5f * float(s->secs))));
    if (says == beatbox::kUuh) to = 0.9f * (1 - smooth((sinceOn - 0.05f) / 0.25f));
    if (says == beatbox::kWahWah) to = 1.2f * swing(sinceOn < 2 * beat ? sinceOn / beat : 2 * (sinceOn - 2 * beat) / beat);
    if (says == beatbox::kTalking) to = 2 * swing(s->secs > 2 * beat ? 1.5f * sinceOn / beat : talkAt);
    vowelAt += (1 - std::exp(-dt / 0.02f)) * (to - vowelAt), vowelIn += (1 - std::exp(-dt / 0.03f)) * ((says ? 0.9f : 0.0f) - vowelIn);
    if (vowelIn < 1e-3f) return;
    static constexpr float kHz[3][3] = {{320, 760, 300}, {780, 1220, 2250}, {2250, 2550, 3000}}, kLoud[3][3] = {{1, 1, 0.8f}, {0.7f, 0.9f, 1}, {0.12f, 0.45f, 0.8f}};
    static const float kEven = float(tauStep(0.06));
    float g[3], a[3], loud[3];
    const int k = vowelAt < 1 ? 0 : 1;
    const float u = std::clamp(vowelAt - float(k), 0.0f, 1.0f), damp = 1 / 5.0f;
    for (int f = 0; f < 3; ++f) g[f] = float(std::tan(M_PI * kHz[f][k] * std::pow(kHz[f][k + 1] / kHz[f][k], u) / kFs)), a[f] = 1 / (1 + g[f] * (g[f] + damp)), loud[f] = damp * (kLoud[f][k] + u * (kLoud[f][k + 1] - kLoud[f][k]));
    for (int i = 0; i < n; ++i) {
      float wet = 0.10f * x[i];
      for (int f = 0; f < 3; ++f) {  // (a state-variable filter's band, trapezoidal)
        float* z = vowels[f];
        const float band = a[f] * (z[0] + g[f] * (x[i] - z[1])), low = z[1] + g[f] * band;
        z[0] = 2 * band - z[0], z[1] = 2 * low - z[1], wet += loud[f] * band;
      }
      sungIn += kEven * (x[i] * x[i] - sungIn), sungOut += kEven * (wet * wet - sungOut);
      x[i] += vowelIn * (wet * std::min(6.0f, std::sqrt((sungIn + 1e-9f) / (sungOut + 1e-9f))) - x[i]);
    }
  }
  // The solo's sound for n samples, in the middle and to the sides: the hand on the string and on the guitar's knobs, then what the reading asks of the tone.
  static constexpr float kOneKey = 0.02f, kOrganUp = 1.65f;  // (its power with one key down, after the gain; the level made up)
  void playSolo(float* mid, float* side, int n) {
    std::fill(side, side + n, 0.0f);
    if (!soloKind) { std::fill(mid, mid + n, 0.0f); return; }
    const float dt = float(n / kFs), slow = 1 - std::exp(-dt / 0.03f);
    sinceOn += dt;
    if (!organ) {
      const float u = std::clamp(sinceOn / std::max(bendSecs, 0.02f), 0.0f, 1.0f), in = std::min(1.0f, sinceOn / 0.05f);
      const beatbox::Touch* how = strokeNow >= 0 ? &strokes[strokeNow].how : nullptr;
      const float secs = how ? float(strokes[strokeNow].secs) : 1, back = std::clamp((sinceOn - 0.55f * secs) / std::max(0.05f, 0.2f * secs), 0.0f, 1.0f), rise = u * u * (3 - 2 * u), fall = back * back * (3 - 2 * back);
      const beatbox::Pull way = how ? how->pull : beatbox::kUp;
      roll = rollTo * (way == beatbox::kLetDown ? 1 - fall : way == beatbox::kUpAndBack ? rise * (1 - fall) : rise) + in * pull / 200;
      if (how && way == beatbox::kCurl && !how->neck) roll += how->curl / 200 * std::min(1.0f, sinceOn / std::max(0.1f, 0.7f * secs));
      if (guitar && how && how->neck) {  // the hand along the neck: from a fifth or more under the note, or away from it, a fret after another
        const float long1 = std::min(0.40f, 0.45f * secs), frets = how->neck > 0 ? 9 * (1 - std::clamp(sinceOn / long1, 0.0f, 1.0f)) : 12 * std::pow(std::clamp((sinceOn - secs + long1) / long1, 0.0f, 1.0f), 1.5f), whole = std::floor(frets), part = std::clamp((frets - whole - 0.6f) / 0.4f, 0.0f, 1.0f);
        roll -= 0.5f * (whole + part);
      }
      if (guitar && how && downs) {  // the finger's vibrato: a string can only be pushed up, and one already bent only let down
        shakeAt += dt * how->rate;
        const float deep = (downs > 1 ? 0.35f : 1) * (18 + 52 * how->shake) * (how->shake > 0 ? 1 : 0) * std::clamp((sinceOn - std::max(how->wait, rollTo > 0 ? bendSecs : 0)) / 0.18f, 0.0f, 1.0f), wave = 0.5f - 0.5f * float(std::cos(2 * M_PI * shakeAt));
        roll += (rollTo > 0 && rise > 0.5f && fall < 0.5f ? -deep : deep) * wave / 200;
      }
      solo.p->setLipRoll(roll);
      solo.p->setModWheel(!guitar && how && downs ? 0.7f * how->shake * std::clamp((sinceOn - how->wait) / 0.3f, 0.0f, 1.0f) : 0);
    } else solo.p->setModWheel(shake > 0.5f ? 1 : 0);
    toneNow += slow * (toneTo - toneNow), gritNow += slow * (gritTo - gritNow);
    if (flute) {
      moveFingers();
      const beatbox::Tongue says = strokeNow >= 0 && downs ? strokes[strokeNow].how.tongue : beatbox::kClear;
      solo.p->setFlutter(says == beatbox::kRolled ? 0.85 * std::clamp((sinceOn - 0.03f) / 0.05f, 0.0f, 1.0f) : 0);
      flute->hiss = says == beatbox::kBlownS ? 0.9f : 0;
    }
    if (guitar) plugIn();
    if (guitar) {  // the volume knob: turned down it drives the amplifier less; the treble with it
      const GuitarSpec& g = guitar->guitar().spec();
      const GuitarSpec::Pickup& p = g.pickups[g.select[0]];
      const int c = g.select[1] >= 0 ? 2 : 1;
      const float pot = float(std::exp2(5.5 * (0.4 + 0.3 * headDirt) * std::min(0.0, double(gritNow) - 0.35)));
      if (std::fabs(pot - potNow) > 0.01f * pot) potNow = pot, guitar->amp()->connect({p.L / c, p.R / c, p.C * c, g.pots * pot});
      const float treble = 0.6f + 0.3f * toneNow;
      if (std::fabs(treble - trebleNow) > 0.01f) trebleNow = treble, guitar->amp()->setTone(treble, 0.5, 0.6);
    }
    if (organ) arms(dt);
    { Clocked clock(guitar, double(now) / kFs); solo.render(mid, n); }
    if (guitar) for (int s = 0; s < n; ++s) swap = std::clamp(swap + (headDirt == dirt() ? 1 : -1) / float(0.006 * kFs), 0.0f, 1.0f), mid[s] *= swap;
    if (guitar) sing(mid, n);
    if (flute) mouth.add(mid, n);
    if (organ) {
      float l[kBlock] = {}, r[kBlock] = {};
      organ->takeEarly(n, l, r, solo.gain);
      for (int s = 0; s < n; ++s) if (std::isfinite(l[s] + r[s])) mid[s] = 0.5f * (l[s] + r[s]), side[s] = 0.5f * (l[s] - r[s]); else mid[s] = 0;
      // the organ's compressor: from one key's level on, 6 : 1; a cluster is caught as it lands (8 ms), and let go in 0.35 s
      static const float kAttack = float(tauStep(0.008)), kRelease = float(tauStep(0.35)), kEase = float(tauStep(0.003));
      for (int s = 0; s < n; ++s) {
        const float p = mid[s] * mid[s] + side[s] * side[s];
        loudOrgan += (p > loudOrgan ? kAttack : kRelease) * (p - loudOrgan);
        const float to = loudOrgan > kOneKey ? std::pow(kOneKey / loudOrgan, 0.5f * (1 - 1 / 6.0f)) : 1;
        squeeze += kEase * (kOrganUp * to - squeeze), mid[s] *= squeeze, side[s] *= squeeze;
      }
    }
    amplify(3, mid, n);
    const float push = guitar ? 0 : std::max(0.0f, gritNow + 0.1f), shelf = std::exp2(0.6f * toneNow) - 1;
    static const float kLevel = float(tauStep(0.02)), kEven = float(tauStep(0.05)), kTilt = float(1 - std::exp(-2 * M_PI * 1500 / kFs));
    float* x[2] = {mid, side};
    for (int s = 0; s < n; ++s) {
      levelNow += kLevel * (levelTo - levelNow);
      if (push > 0.01f) {  // more dirt, no louder: the level before and after, leaky
        const float dry = mid[s], pre = 1.5f + 6 * push, wet = std::tanh(pre * dry);
        in2 += kEven * (dry * dry - in2), out2 += kEven * (wet * wet - out2);
        mid[s] = dry + std::min(1.0f, 1.4f * push) * (wet * std::sqrt((in2 + 1e-9f) / (out2 + 1e-9f * pre * pre)) - dry);
      }
      for (int c = 0; c < 2; ++c) tilt[c] += kTilt * (x[c][s] - tilt[c]), x[c][s] = levelNow * (x[c][s] + shelf * (x[c][s] - tilt[c]));
    }
  }
  // The key of a degree of the soloist's, 0 the root over middle C; on a strong step, or held, one of the harmony's: the synth's last
  // chord or note in this bar, or else the bass's, with the third and the fifth on it.
  int soloKeyOf(int degree, bool strong) const {
    const int* sc = kScales[std::clamp(int(gParam[kScale]), 0, 6)];
    const int octave = octaveOf(sc);
    auto semis = [&](int d) { const int o = d >= 0 ? d / octave : -((octave - 1 - d) / octave); return 12 * o + sc[d - o * octave]; };
    if (strong) {
      int on = -1, n = 3;
      for (int part = 1; part >= 0 && on < 0; --part)
        for (int s = step; s >= 0 && on < 0; --s) for (int d = 0; d < kNotes; ++d) if (cell(kDrums + part * kNotes + d, s)) { on = d; n = part && gParam[kChords] <= 0.5f ? 1 : 3; break; }
      if (on >= 0) {
        bool fits[12] = {};
        for (int j = 0; j < 3; ++j) if (n == 3 || j != 1) fits[((semis(on + 2 * j) % 12) + 12) % 12] = true;
        for (const int by : {0, -1, 1, -2, 2, -3, 3}) if (fits[((semis(degree + by) % 12) + 12) % 12]) { degree += by; break; }
      }
    }
    return (soloKind == 9 ? 72 : 60) + int(gParam[kRoot]) - (gParam[kRoot] > 6 ? 12 : 0) + semis(degree);
  }
  static constexpr int kLongBars = beatbox::Soloist<Rng>::kLong / kSteps, kNear = beatbox::Soloist<Rng>::kNear;
  int slotAfter(int bars) const {
    int s = slot;
    for (; bars > 0; --bars) for (int k = 1; k <= kSlots; ++k) if (chain >> ((s + k) & 3) & 1) { s = (s + k) & 3; break; }
    return s;
  }
  int rootAt(int in, int st, int* n) const {  // the last note of a pattern's synth, or else its bass, by a step: a chord's root (n 3) or a note alone (1)
    for (int part = 1; part >= 0; --part)
      for (int s = st; s >= 0; --s) for (int d = 0; d < kNotes; ++d) if (gCell[((in * kRows) + kDrums + part * kNotes + d) * kSteps + s]) { *n = part && gParam[kChords] <= 0.5f ? 1 : 3; return d; }
    return 0;
  }
  // How well a degree sits in what a pattern's synth, or else its bass, plays at a step: 1 a note of the chord, 0.3 a semitone from one, 0.6 the rest.
  float harmony(int in, int st, int degree) const {
    const int* sc = kScales[std::clamp(int(gParam[kScale]), 0, 6)];
    const int octave = octaveOf(sc);
    auto pc = [&](int d) { return sc[((d % octave) + octave) % octave]; };
    int n = 3;
    const int on = rootAt(in, st, &n);
    float best = 0.6f;
    for (int j = 0; j < 3; ++j) if (n == 3 || j != 1) {
      const int apart = std::abs(pc(degree) - pc(on + 2 * j));
      if (apart == 0) return 1;
      if (apart == 1 || apart == 11) best = 0.3f;
    }
    return best;
  }
  static int octaveOf(const int* sc) { int n = 0; while (n < 8 && sc[n] < 12) ++n; return n; }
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
    put(t + many.delay / kFs, 5, step | slot << 8, 0);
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
        const float hit = force(c == 4 ? 0.8f : kLevels[c], 0.08f, kDrums);
        const double off = at + (c == 4 ? len * 1.12 : len * (0.25 + 1.0 * gParam[kBassGate]) * 0.8 * held);
        put(at, 1, k, hit), put(off, 2, k, 0);
        if (layered() && !(bassKind == 5 && 127 * hit < 39.5f)) put(at + bass.lead, 12, k, 0), put(off + bass.lead, 13, k, 0);  // (a slapped dead note has no pitch to double)
        break;  // (one bass note at a time: the lowest)
      }
    if (soloKind) {
      const int bar = soloBar % kLongBars, at = bar * kSteps + step;
      soloist.law = {std::exp2(std::round(3 * std::clamp(gParam[kUsual], 0.0f, 1.0f))), 3 * std::clamp(gParam[kLengthLaw], 0.0f, 1.0f), 3 * std::clamp(gParam[kIntervalLaw], 0.0f, 1.0f)};
      soloist.restless = std::clamp(gParam[kRestless], 0.0f, 1.0f), soloist.drive = std::clamp(gParam[kEnergy], 0.0f, 1.0f), soloist.vary = std::clamp(gParam[kReading], 0.0f, 1.0f);
      soloist.strings = guitar ? 1 : 0;
      soloist.wind = flute ? 1 : 0, soloist.ornate = std::clamp(gParam[kOrnate], 0.0f, 1.0f), soloist.mouthy = std::clamp(gParam[kMouthy], 0.0f, 1.0f);
      soloist.linger = std::clamp(gParam[kLinger], 0.0f, 1.0f), soloist.wild = organ || guitar ? std::clamp(gParam[kWildness], 0.0f, 1.0f) : 0;
      auto hear = [&](int j, int bars) {  // the harmony of the j-th phrase to come, so many bars from here, as the patterns are now
        int slots[kLongBars];
        for (int k = 0; k < kLongBars; ++k) slots[k] = slotAfter(bars + k);
        soloist.hear(j, [&](int s, int d) { return harmony(slots[s / kSteps], s % kSteps, d); });
      };
      const int octave = octaveOf(kScales[std::clamp(int(gParam[kScale]), 0, 6)]);
      if (at == 0) {
        if (!soloist.begun()) {
          soloist.begin(octave);
          for (int j = 0; j < kNear; ++j) hear(j, kLongBars * j);
          for (int k = 0; k < 6; ++k) soloist.think(60, 0);
        }
        if (arrived) { soloist.setOctave(octave); for (int j = 0; j < kNear; ++j) hear(j, kLongBars * j); }  // (another key, other chords)
        if (const int left = gMorphBars - morphBar; turning() && left % kLongBars == 0) soloist.lead(left / kLongBars - 1);  // (his riser is to be the morph's)
        soloist.take();
        if (soloist.way.kind == beatbox::kRiser) put(t, 8, int(kLongBars * kSteps * len * kFs), 0);
        if (organ) organ->setUpperGoal(soloist.way.kind == beatbox::kHeld ? std::array<double, 9>{8, 8, 8, 0, 0, 0, 0, 5, 8} : upperBars);  // (the held note sings over the arms)
      } else {
        soloist.setOctave(octave);
      }
      hear(at % kNear, kLongBars * (at % kNear + 1) - bar);  // (everything may have changed: heard again, and thought over again, at every step)
      soloist.think(48, 16);
      for (size_t i = 0; i < soloist.now.size(); ++i) if (soloist.now[i].step == at) {
        const beatbox::SoloNote& s = soloist.now[i];
        const beatbox::Touch& how = soloist.touch[i];
        auto keyFor = [&](size_t k) { const beatbox::SoloNote& o = soloist.now[k]; return soloKeyOf(o.degree, soloist.touch[k].tension < 0.45f && ((o.step & 3) == 0 || o.len >= 4)); };
        const double when = t + 0.5 * lean(kDrums + 1) + early(soloist.way.kind == beatbox::kFugue || soloist.way.kind == beatbox::kClimbs ? 0.003 : 0.012) + room * how.late;
        const bool on = s.slide || how.slur;
        if (const int split = std::min(how.split, int(len * s.len / 0.05)); split > 1) {  // several notes in the time of one, hammered and pulled
          const double each = len * s.len / split;
          const int then = i + 1 < soloist.now.size() && soloist.now[i + 1].len == 1 ? soloKeyOf(soloist.now[i + 1].degree, false) : -1;
          auto keyOf = [&](int k) { int key = soloKeyOf(s.degree + (k ? how.by[k - 1] : 0), false); while (key > 85) key -= 12; return key; };
          for (int k = 0; k < split; ++k) {
            strokes[strokeNext] = {keyOf(k), k + 1 < split ? keyOf(k + 1) : then > 85 ? then - 12 : then, -1, each, false, 0, how};
            put(when + k * each, 6, strokeNext, force(how.v * (k ? 0.9f : 1), 0.06f, kDrums + 1)), put(when + (k + 1) * each + 0.3 * len, 7, strokeNext, 0);
            strokeNext = (strokeNext + 1) & 63;
          }
          continue;
        }
        Stroke& k = strokes[strokeNext];
        k = {keyFor(i), on && i + 1 < soloist.now.size() ? keyFor(i + 1) : -1, how.under ? soloKeyOf(s.degree - how.under, false) : -1, len * s.len, i > 0 && soloist.now[i - 1].slide, chordAt(slot, step, how.tension, nullptr), how};
        if (soloist.way.kind == beatbox::kHeld) while (k.key + 12 <= 93) k.key += 12;
        if (how.deep == 12) while (k.key < 88) k.key += 12;  // (over the top fret: a harmonic, a squeal)
        else if (guitar) { while (k.key > 85) k.key -= 12, k.under -= k.under >= 0 ? 12 : 0; while (k.next > 85) k.next -= 12; }
        if (k.next == k.key) k.next = -1;
        put(when, 6, strokeNext, force(how.v, soloist.way.kind == beatbox::kFugue ? 0.04f : 0.10f, kDrums + 1)), put(when + len * (s.len - 0.12 + (on ? 0.3 : 0)) * (on ? 1 : std::min(1.1f, how.hold)), 7, strokeNext, 0);
        strokeNext = (strokeNext + 1) & 63;
      }
      if (flute) for (const beatbox::Box& b : soloist.boxes) if (b.step == at) put(t + early(0.006), 11, b.what, b.v);
      if (organ) {
        for (const beatbox::Gesture& g : soloist.arms) if (g.step == at) gestures[gestureNext] = g, gestureSecs[gestureNext] = len * g.len * 0.96, put(t + early(0.012), 9, gestureNext, 0), gestureNext = (gestureNext + 1) & 31;
        // the left hand: chords from the beats on, held while the harmony stays
        const bool wild = soloist.way.kind >= beatbox::kRiser;
        const float accords = std::clamp(gParam[kAccords], 0.0f, 1.0f), tense = 0.5f + 0.5f * soloist.feel[beatbox::kFeelTension];
        int root = 0;
        const unsigned chord = chordAt(slot, step, tense, &root);
        if (gripUntil > 0) --gripUntil;
        if (!wild && accords > 0 && (step & 1) == 0 && (gripUntil == 0 || root != gripRoot) && hiss.unit() < accords * (gripUntil > 0 ? 1.4 : (step & 7) == 0 ? 1.1 : (step & 3) == 0 ? 0.5 : 0.12)) {
          static constexpr int kHeldFor[5] = {4, 8, 8, 12, 16};
          Grip& g = grips[gripNext];
          g.n = 0;
          const int many = 3 + int(5 * accords * (0.5 + 0.5 * hiss.unit()));
          for (int k = 45 + int(6 * hiss.unit()); k <= 74 && g.n < many; ++k) if (chord >> (k % 12) & 1) g.key[g.n++] = k;
          gripUntil = std::min(kHeldFor[std::min(4, int(5 * hiss.unit()))], kLongBars * kSteps - at), gripRoot = root;
          put(t + 0.5 * lean(kDrums + 1) + early(0.012), 10, gripNext, 0);
          gripNext = (gripNext + 1) & 15;
        } else if (gripUntil == 0 || (wild && gripRoot >= 0)) {
          if (gripRoot >= 0) grips[gripNext].n = 0, put(t - 0.006, 10, gripNext, 0), gripNext = (gripNext + 1) & 15;
          gripRoot = -1, gripUntil = 0;
        }
      }
      if (step == kSteps - 1) ++soloBar;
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
  // From a kick or a backbeat now to the next one (s), by the bar as it is played: the compressors come back in that time. The step
  // that sounds now is the one kAhead ago; in the bar's last steps the next one's beginning is taken from this bar's.
  double untilNext() const {
    const double len = stepLength(), at = double(now - nextStep) / kFs / len - kAhead / len + step;  // (steps into the bar)
    const int here = int(std::floor(at + 0.35));
    for (int k = 1; k <= 8; ++k) {
      const int st = (here + k) & 15;
      for (int r = 0; r < 3; ++r) if (cell(r, st) > 1) return len * (k + 0.66 * gParam[kSwing] * ((st & 1) - (here & 1)));
    }
    return 8 * len;
  }
  const float* stack() const {  // the beat's own, or its scene's, and the knobs over it
    const float* over = gParam + kOver;
    static float shaped[beatbox::kStack];
    const float* as = base();
    if (std::all_of(over, over + beatbox::kOvers, [](float x) { return x <= 0; })) return as;
    std::copy(as, as + beatbox::kStack, shaped), beatbox::shape(shaped, over);
    return shaped;
  }
  int sceneNow() const {
    const int to = std::clamp(int(gParam[kScene]), 0, beatbox::kScenes - 1);
    return to ? to : beatbox::sceneFor(4 * stepLength(), cell(0, 0) > 1 && cell(0, 4) > 1 && cell(0, 8) > 1 && cell(0, 12) > 1);
  }
  const float* base() const { return gOwn ? gStack : stackOfScene(sceneNow()); }
  float soloDip() const {  // dB the soloist gives a kick: by the scene, as far as it is heard, or as asked for
    static constexpr float kAsked[4] = {0, 0, 3, 8};
    const int asked = std::clamp(int(gParam[kSoloUnder] + 0.5f), 0, 3);
    const float breath = std::clamp(gParam[kOver + beatbox::kBreathing], 0.0f, 1.0f);
    return asked ? kAsked[asked] : gParam[kGlue] * (beatbox::kSoloUnder[sceneNow()] + 12 * breath * std::sqrt(breath));
  }
  void advance() {
    if (step == 0) {
      nextBar(), variations.bar(slot, bar++);
      if (turning() && morphBar == gMorphBars - 1 && variations.broke < 0) variations.breakBar(variations.broke = int(5 * sway.unit()), float(sway.unit()));
      if (arrived) Variations::add(11, 0, 3);
      if (turning()) mark();
    } else if (turning()) {
      settle();
      if (step % 4 == 0) knobs();
    }
    plan();
    if (step == 0) arrived = false;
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
        if (e.a == 0) duck = 1, kicked = int(0.030 * kFs);
        if (e.a <= 2) chainOf.follow(stack(), 4 * stepLength()), chainOf.stroke(untilNext(), e.a == 0);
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
      case 12: {
        if (!layered()) break;
        underSound();
        const int was = underKey;
        if (was >= 0) under.p->portamento(was, 0.12); else underSwell = 0.25f;
        underKey = e.a, under.on(e.a, 90);  // (even: the electric bass has the dynamics)
        if (was >= 0 && was != e.a) under.off(was);
        splitHz = std::clamp(float(1.4 * 440 * std::exp2((e.a - 69) / 12.0)), 60.0f, 140.0f);
        break;
      }
      case 13: if (underKey == e.a) under.off(e.a), underKey = -1; break;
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
      case 6: {
        if (soloKind) strike(e.a, vel);
        break;
      }
      case 9: if (organ) sweep(e.a); break;
      case 10: if (organ) grip(e.a); break;
      case 11: if (flute) mouth.say(e.a, e.v, e.a >= beatbox::kSs ? 1.6 * stepLength() : 0.25); break;
      case 8: rise = 0, riseBy = 1 / float(std::max(e.a, 4800)); break;
      case 7: if (soloKind && strokeNow == e.a) { Clocked clock(guitar, double(now) / kFs); letGo(), soloKey = strokeNow = -1; } break;
      case 5: lamp = e.a & 255, lampSlot = e.a >> 8; break;
    }
  }
  void stop() {
    if (playing) stopped = now;
    playing = false, q.clear(), lamp = -1;
    if (soloKind) letGo(), dropAll();
    soloKey = strokeNow = slurOn = -1, shake = 0, soloBar = 0, rise = 1, soloist.restart();
    if (morphBar >= 0) backHome();
    morphId = -1, arrived = false;
    if (bassKey >= 0) bass.off(bassKey), bassKey = -1;
    if (underKey >= 0) under.off(underKey), underKey = -1;
    for (int i = 0; i < kVoices; ++i) if (key[i] >= 0) synth[i].off(key[i]), key[i] = -1;
  }
  static constexpr float kHall = 0.21f;
  void segment(float* outL, float* outR, int n) {
    static float x[kBlock], L[kBlock], R[kBlock], send[kBlock], ech[kBlock], low[kBlock];
    std::fill(L, L + n, 0.0f), std::fill(R, R + n, 0.0f), std::fill(send, send + n, 0.0f), std::fill(ech, ech + n, 0.0f), std::fill(low, low + n, 0.0f);
    static const float kSmooth = float(tauStep(0.008)), kDuckA = float(tauStep(0.11)), kCompA = float(tauStep(0.004)), kCompR = float(tauStep(0.16));
    const bool glued = chainOf.gluing(gParam[kGlue]);
    chainOf.ease(n);
    const float* dips[4];  // (the hats and the percussion, the bass, the synth, the echo and the room)
    const bool dipped = glued && chainOf.dips(n, dips);
    static const float kUnder = float(tauStep(0.004)), kSend = float(tauStep(0.05));
    const float shadow = soloDip() / 6.02f, freed = float(tauStep(std::max(0.03, stack()[beatbox::kDipBack] * 4 * stepLength()))), sendTo = !soloKind ? 0 : organ ? 0.15f : downs > 1 ? 0.35f : 1;
    static constexpr int kCounts[4] = {0, 32, 128, 256};
    const int bands = glued ? kCounts[std::clamp(int(gParam[kBands]), 0, 3)] : 0;
    if (bands != many.bands && (now == 0 || !playing)) many.set(bands), out = 1, wait = 0;
    for (int i = 0; i < kDrums; ++i) {
      if (i == 5) continue;
      drum[i].render(x, n), ringOut(i, x, n);
      chainOf.drum(i, x, n, gParam[kPunch]);
      if (dipped && i > 2) for (int s = 0; s < n; ++s) x[s] *= dips[0][s];
      const float to = i == 4 ? hatLevel : gMix[i], pl = std::sqrt(0.5f * (1 - kPan[i])) * 1.4142f, pr = std::sqrt(0.5f * (1 + kPan[i])) * 1.4142f;
      for (int s = 0; s < n; ++s) {
        mixNow[i] += kSmooth * (to - mixNow[i]);
        const float y = x[s] * mixNow[i];
        L[s] += pl * y, R[s] += pr * y, send[s] += kRoomSend[i] * y;
      }
    }
    chainOf.drums(L, R, n, gParam[kPunch]);
    if (ampKind(0) || amps[0].kind()) {  // (one amplifier for the kit: what is in the middle goes through it)
      for (int s = 0; s < n; ++s) x[s] = 0.5f * (L[s] + R[s]), L[s] -= x[s], R[s] -= x[s];
      amplify(0, x, n);
      for (int s = 0; s < n; ++s) L[s] += x[s], R[s] += x[s];
    }
    bass.render(x, n), ringOut(kDrums, x, n);
    amplify(1, x, n);
    layer(x, n);
    for (int s = 0; s < n; ++s) mixNow[kDrums] += kSmooth * (gMix[kDrums] - mixNow[kDrums]), low[s] = x[s] * mixNow[kDrums];
    static float mid[kBlock];
    std::fill(mid, mid + n, 0.0f);
    static constexpr float kPlace[kVoices] = {-0.35f, 0.35f, -0.12f, 0.12f};
    static float side[kBlock], line[kBlock], wide[kBlock];
    playSolo(line, wide, n);
    std::fill(side, side + n, 0.0f);
    for (int v = 0; v < kVoices; ++v) {
      synth[v].render(x, n), ringOut(kDrums + 1 + v, x, n);
      for (int s = 0; s < n; ++s) mid[s] += x[s], side[s] += kPlace[v] * x[s];
    }
    amplify(2, mid, n);
    for (int s = 0; s < n; ++s) {
      mixNow[kDrums + 1] += kSmooth * (gMix[kDrums + 1] - mixNow[kDrums + 1]);
      const float g = mixNow[kDrums + 1];
      for (int k = 0; k < 4; ++k) fx[k] += kSmooth * (gParam[kDrive + k] - fx[k]);  // (the drive, the space, the echo, the pump)
      duck -= kDuckA * duck;
      const float down = 1 - 0.85f * fx[3] * duck;
      float m = mid[s] * g * down, sd = side[s] * g * down, b = low[s] * (1 - 0.6f * fx[3] * duck);
      chainOf.many = many.bands > 0;
      if (glued) chainOf.parts(gParam[kGlue], L[s], R[s], &b, &m, &sd);
      soloNow += kSmooth * ((soloKind && (playing || now < stopped + 48000) ? gParam[kSoloLevel] * gParam[kSoloLevel] : 0) - soloNow);
      if (rise < 1 || riseLoud > 1e-5f) {
        rise = std::min(1.0f, rise + riseBy);
        riseLoud += (rise < 1 ? kSmooth : 5 * kSmooth) * ((rise < 1 ? 0.30f * rise * rise : 0) - riseLoud);
        const float f = std::min(1.0f, float(2 * M_PI / kFs) * 250 * std::exp2(4.8f * rise));
        riseA += f * riseB, riseB += f * (float(2 * hiss.unit() - 1) - riseA - 0.7f * riseB);
        line[s] += riseLoud * riseB;
      }
      underKick += kicked > 0 ? --kicked, kUnder * (1 - underKick) : -freed * underKick, underBy += kSmooth * (shadow - underBy);
      const float lit = soloNow * (underBy > 1e-4f ? std::exp2(-underBy * underKick) : 1);
      float ownSide = lit * wide[s];
      float own = lit * line[s];  // (the soloist: only a kick, in some scenes, pushes it down)
      float pump = down, dip[3] = {1, 1, 1};
      if (dipped) for (int k = 0; k < 3; ++k) dip[k] = dips[k + 1][s];
      if (many.bands) {
        float* others[] = {&L[s], &R[s], &send[s], &pump, &chainOf.key(s), &own, &ownSide, &dip[0], &dip[1], &dip[2]};
        many.step(chainOf.ask(), 0.5f * (L[s] + R[s]), &b, &m, &sd, others);
      }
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
      echo[0][echoAt] = 0.9f * (m + sd) + 0.7f * own + 0.52f * echoLp[1];
      echo[1][echoAt] = 0.52f * echoLp[0];
      if (++echoAt == 96000) echoAt = 0;
      float rl, rr;
      room.step(send[s] + 0.45f * m + 0.3f * fx[2] * (e[0] + e[1]), &rl, &rr);
      const float w = 0.55f * fx[1] * (glued ? chainOf.room(s) : 1);
      float el = 0.75f * fx[2] * e[0] * pump + w * rl, er = 0.75f * fx[2] * e[1] * pump + w * rr;
      if (dipped || many.bands) b *= dip[0], m *= dip[1], sd *= dip[1], el *= dip[2], er *= dip[2];
      float yl = L[s] + b + m + sd + el, yr = R[s] + b + m - sd + er;
      // the mix's compressor: leaky integrators on its level, then the drive's soft clip, even with its knob
      if (glued) chainOf.mix(&yl, &yr);
      // the soloist, last: over the mix as it is by now, through its own reverb
      yl += own + ownSide, yr += own - ownSide;
      sent += kSend * (sendTo - sent);
      hallQuiet = std::fabs(own) > 1e-5f ? 0 : hallQuiet + 1;
      if (hallQuiet < 4 * 48000) {
        const float late = before[beforeAt];
        before[beforeAt] = sent * own;
        if (++beforeAt == 1200) beforeAt = 0;
        float hl, hr;
        hall.step(late, &hl, &hr);
        const float wet = kHall * gParam[kSoloRoom];
        yl += wet * hl, yr += wet * hr;
      }
      const float lev = std::max(std::fabs(yl), std::fabs(yr));
      comp += (lev > comp ? kCompA : kCompR) * (lev - comp);
      const float over = comp > 0.5f ? std::pow(comp / 0.5f, -0.45f * (1 - 0.6f * chainOf.glue())) : 1, pre = (1 + 5 * fx[0] * fx[0]) * over, post = 1 / (1 + 1.9f * fx[0]);
      float* y[2] = {&yl, &yr};
      for (int c = 0; c < 2; ++c) {
        float z = std::tanh(*y[c] * pre) * post;
        dc[c] = z - dcX[c] + 0.9993f * dc[c], dcX[c] = z;
        *y[c] = std::clamp(1.15f * gParam[kMaster] * dc[c], -0.99f, 0.99f);
      }
      if (bands != many.bands || out < 1) {
        if (wait > 0) --wait;
        else if (bands == many.bands) out = std::min(1.0f, out + 1 / 240.0f);
        else if ((out -= 1 / 240.0f) <= 0) out = 0, many.set(bands), wait = many.delay;
        yl *= out, yr *= out;
      }
      outL[s] = yl, outR[s] = yr;
    }
    if (many.bands) chainOf.gave(many);
  }
  void render(int n) {
    if (!turning()) settle();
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

API void bb_init(uint32_t a, uint32_t b) { for (float& m : gMix) m = 1; for (uint8_t& f : gFree) f = 1; gMorphBars = 0; gE.reset(new Engine(uint64_t(a) << 32 | b)); }
API uint8_t* bb_cells() { return gBeat.cells.data(); }
API float* bb_params() { return gBeat.knobs.data(); }
API float* bb_mix() { return gMix; }
API uint8_t* bb_free() { return gFree; }
API float* bb_out() { return gOut; }
API void bb_changed() { gE->settle(), gE->knobs(), gE->variations.edited(); if (gOwn) gE->chainOf.follow(gE->stack(), 4 * gE->stepLength()); }  // (after a write to bb_params)
API void bb_kit(int k) { gBeat.kit = std::clamp(k, 0, 2); if (gE->turning()) gE->sounds(gE->morphNow); else gE->settle(), gE->kit(gBeat.kit); }
API void bb_bass(int k) { gBeat.bass = std::clamp(k, 0, 5); if (gE->turning()) gE->sounds(gE->morphNow); else gE->settle(), gE->setBass(gBeat.bass); }
API void bb_synth(int k) { gBeat.synth = std::clamp(k, 0, 8); if (gE->turning()) gE->sounds(gE->morphNow); else gE->settle(), gE->setSynth(gBeat.synth); }
// The beat this one turns into (morph.h): its patterns and settings written first, then this. bars 0: none. Another id: begun anew.
API uint8_t* bb_next_cells() { return gNext.cells.data(); }
API float* bb_next_params() { return gNext.knobs.data(); }
API void bb_next(int kit, int bass, int synth, int chain, int bars, int id) {
  gNext.kit = std::clamp(kit, 0, 2), gNext.bass = std::clamp(bass, 0, 5), gNext.synth = std::clamp(synth, 0, 8), gNext.chain = chain & 15 ? chain & 15 : 1;
  gMorphBars = bars > 0 ? std::clamp(bars, 8, 256) : 0, gMorphId = id;
}
API void bb_ready() { gE->ready(); }                      // (the sounds that take long to build, before it plays)
API int bb_landed() { return gE->landed; }                // (how often a next beat has become the beat)
API int bb_morph() { return gE->turning() ? gE->morphBar : -1; }  // (bars into it)
API int bb_sounds() { int n = gE->bassKind << 4 | gE->synthKind << 8; for (int i = 0; i < kDrums; ++i) n |= i == 5 ? 0 : gE->kitNow[i] << (12 + (beatbox::Morph::partOf(i) == beatbox::kMorphKick ? 0 : beatbox::Morph::partOf(i) == beatbox::kMorphHats ? 2 : 4)); return n; }
API float bb_now(int p) { return gParam[std::clamp(p, 0, kParams - 1)]; }  // (a setting as it is now)
API void bb_solo(int k) { gE->settle(), gE->setSolo(std::clamp(k, 0, int(sizeof(kSolos) / sizeof(kSolos[0])))); }
API int bb_solo_way() { return gE->soloKind && gE->playing ? gE->soloist.way.kind | gE->soloist.way.ago << 4 | gE->soloist.way.dual << 12 : -1; }  // (beatbox::SoloPlan)
API int bb_solo_plan(int j) { const beatbox::SoloPlan& p = gE->soloist.planned(std::clamp(j, 0, beatbox::Soloist<Rng>::kWindow - 1)); return gE->soloKind && gE->playing && gE->soloist.begun() ? p.kind | p.ago << 4 | p.dual << 12 : -1; }  // (the j-th phrase to come)
API float* bb_solo_feel() { static float f[beatbox::kFeels]; std::copy(gE->soloist.feel.begin(), gE->soloist.feel.end(), f); return f; }  // (soloist.h: Feel)
API float bb_solo_bend() { return gE->rollTo * 200 + gE->pull; }  // (cents over the key held: the bend's end and the tuning)
API int bb_solo_dirt() { return gE->soloKind && gE->guitar ? gE->dirtHeld >= 0 ? gE->dirtHeld : gE->soloist.dirt : -1; }  // (a guitar's distortion: 0 less, 1 neutral, 2 more)
API void bb_solo_dirt_hold(int k) { gE->dirtHeld = k; }  // (-1: he chooses)
API float bb_solo_roll() { return gE->roll * 200; }  // (cents the strings are bent now)
API int bb_solo_held(int k) { return k < gE->downs ? gE->down[k] : -1; }
API int bb_solo_keys(int div) { int n = 0; for (int k = 0; k < 128; ++k) n += gE->pressed[div & 1][k] > 0; return n; }  // (the organ's keys down on a manual: 0 the upper, 1 the lower)
API int bb_solo_key() { return gE->soloKey; }
API void bb_chain(int mask, int slot) { gE->chain = mask & 15 ? mask & 15 : 1; gBeat.chain = gE->chain; if (slot >= 0) gE->slot = slot & 3; }
API void bb_play(int on) {
  gE->settle();
  if (on) { gE->stop(), gE->bar = 0, gE->playing = true, gE->step = 0, gE->nextStep = gE->now; } else gE->stop();
}
API float bb_taken(int k) { return gE->chainOf.taken(k); }  // (dB a compressor takes now: compressors.h)
API float* bb_meters() { static float m[beatbox::Chain::kMeters + 1]; gE->chainOf.meters(m), m[beatbox::Chain::kMeters] = gE->soloKind ? 6.02f * gE->underBy * gE->underKick : 0; return m; }  // (the last: what a kick takes from the soloist)
API float* bb_curves() { static float c[2 * beatbox::ManyBands::kPoints]; std::copy(gE->many.bassCurve, gE->many.bassCurve + beatbox::ManyBands::kPoints, c), std::copy(gE->many.synthCurve, gE->many.synthCurve + beatbox::ManyBands::kPoints, c + beatbox::ManyBands::kPoints); return c; }
API const float* bb_shaped() { gE->settle(); return gE->stack(); }  // (what is followed: the scene or the beat's own, under the knobs over it)
API float* bb_stack() { return gStack; }  // (the beat's own stack, followed while bb_own is on)
API void bb_own(int on) { gOwn = on != 0; }
API const float* bb_scene(int k) { return stackOfScene(std::clamp(k, 1, beatbox::kScenes - 1)); }
API int bb_scene_for(float tempo, int floor) { return beatbox::sceneFor(60.0 / std::clamp(tempo, 40.0f, 240.0f), floor); }
API int bb_lamp() { return gE->lamp < 0 ? -1 : gE->lamp | gE->lampSlot << 8; }
API uint8_t* bb_played() { return gPlayed; }  // the bar now playing (kMade, kAway), of the pattern bb_played_slot, new at each version
API int bb_played_slot() { return gE->variations.slot; }
API int bb_played_version() { return gE->variations.version; }
API int bb_bar_number() { return gE->variations.number; }
API int bb_bar_back() { return gE->variations.wasBack; }  // this bar goes back so many bars (0: it does not)
API int bb_bar_break() { return gE->variations.broke; }  // the break in it (-1: none)
API void bb_try_bar(int slot, int number) { gE->settle(), gE->variations.bar(slot & 3, number); }  // (a bar made and not played: vary.mjs)
API void bb_hit(int row, int degree) {  // (one sound now, to hear a row or a note)
  gE->settle();
  const double t = gE->now / kFs;
  if (row < kDrums) gE->put(t, 0, row, 0.8f);
  else if (row == kDrums) { const int k = gE->noteOf(degree, 24), key = k < 28 ? k + 12 : k; gE->put(t, 1, key, 0.8f), gE->put(t + 0.25, 2, key, 0); }
  else { const int k = 48 + int(gParam[kRoot]) + kScales[std::clamp(int(gParam[kScale]), 0, 6)][degree & 7]; gE->put(t, 3, k, 0.8f), gE->put(t + 0.3, 4, k, 0); }
}
API void bb_render(int n) { gE->render(std::clamp(n, 1, kBlock)); }
API double bb_dice() { return gE->dice.unit(); }  // 0 .. 1, for the page's chance (xoshiro256**: src/rng.h)
