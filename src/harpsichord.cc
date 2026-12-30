#include "harpsichord.h"

#include <atomic>
#include <cctype>
#include <initializer_list>
#include <string>
#include "director.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <set>

#include "harpsichordboard_data.h"
#include "knob.h"
#include "streams.h"
#include "rng.h"
#include "organ.h"
#include "songclock.h"
#include "vmath.h"
#include "maqam.h"

namespace pajupilli {

namespace {
constexpr double kPi = math::kPi;
constexpr int kChoirs = HarpsichordPlayer::kChoirs, kKeys = HarpsichordPlayer::kKeys, kLow = HarpsichordPlayer::kLow;

// A value given at some keys (MIDI numbers), between them along the logarithm.
double along(const int* at, const double* v, int n, int midi) {
  if (midi <= at[0]) return v[0];
  for (int i = 0; i + 1 < n; ++i)
    if (midi <= at[i + 1]) return v[i] * fastPow(v[i + 1] / v[i], double(midi - at[i]) / (at[i + 1] - at[i]));
  return v[n - 1];
}
// Parse PJ_HPSI_STOPS: nullptr if unset or empty (empty behaves as unset, never muting all choirs).
const char* hpsiStopsGiven() {
  const char* s = std::getenv("PJ_HPSI_STOPS");
  return s && *s ? s : nullptr;
}

// Parse PJ_HPSI_COUPLE: -1 auto/unset, 0 off/upper, 1 on/coupled; unknown values warn once and fall back to auto.
int hpsiCoupleMode() {
  static const int mode = [] {
    const char* s = std::getenv("PJ_HPSI_COUPLE");
    if (!s || !*s || std::strcmp(s, "auto") == 0) return -1;
    if (offWord(s) || std::strcmp(s, "upper") == 0) return 0;
    if (std::strcmp(s, "1") == 0 || std::strcmp(s, "on") == 0 || std::strcmp(s, "true") == 0 ||
        std::strcmp(s, "yes") == 0 || std::strcmp(s, "coupled") == 0)
      return 1;
    std::fprintf(stderr, "PJ_HPSI_COUPLE=%s not understood (auto, 0/off/upper, 1/on/coupled): auto used\n", s);
    return -1;
  }();
  return mode;
}

// Parse PJ_HPSI_BUFF: -1 auto/unset, 0 off, 1 front/on, 2 back, 3 both; unknown values warn once and fall back to auto.
int hpsiBuffMode() {
  static const int mode = [] {
    const char* s = std::getenv("PJ_HPSI_BUFF");
    if (!s || !*s || std::strcmp(s, "auto") == 0) return -1;
    if (offWord(s)) return 0;
    if (std::strcmp(s, "1") == 0 || std::strcmp(s, "on") == 0 || std::strcmp(s, "true") == 0 ||
        std::strcmp(s, "yes") == 0 || std::strcmp(s, "front") == 0)
      return 1;
    if (std::strcmp(s, "back") == 0) return 2;
    if (std::strcmp(s, "both") == 0) return 3;
    std::fprintf(stderr, "PJ_HPSI_BUFF=%s not understood (auto, 0/off, 1/on/front, back, both): auto used\n", s);
    return -1;
  }();
  return mode;
}

bool hpsiPlanActive(const char* name) {
  return knob("PJ_HPSI_PLAN", 1) != 0 && !hpsiStopsGiven() && hpsiCoupleMode() < 0 &&
         std::strcmp(name, "harpsichord-8") != 0 && std::strcmp(name, "harpsichord-full") != 0;
}
}  // namespace

bool harpsichord(const Instrument& inst) { return std::strncmp(inst.name, "harpsichord", 11) == 0; }

PianoDesign harpsichordDesign(const char* name) {
  if (!name) name = "harpsichord";
  static std::mutex phiMu;
  std::lock_guard<std::mutex> lk(phiMu);
  static std::vector<float> phi;  // [string][resonance]: the board's share at each string's bridge point
  const PianoDesign grand = grandDesign();
  PianoDesign des = grand;
  des.name = "harpsichord";
  des.pedalNoise = 0;  // (a jack's cloth is no piano damper; no pedal)
  // (The grand's physics review of 2026-12-18 (GrandPiano.md 14), where it holds for a harpsichord: the jacks' cloth grips
  // the string, not the bridge (gripOff), and the pitch's rise at a strong pluck spares the stiffness share (glideStiff,
  // small on thin wire). Its board's lowest resonances are damped as computed (tools/harpsichordboard.py). Not here: the
  // keys' levels (none set: the sympathy was reciprocal already), the hammer's tilt and vowels, the unisons (its choirs
  // are tuned as registers). PJ_HPSI_REVIEW=0: the two as before.)
  if (knob("PJ_HPSI_REVIEW", 1) != 0) des.gripOff = des.glideStiff = true;
  des.keys = kChoirs * kKeys;
  // Its own boards (tools/harpsichordboard.py): the main board under the 8' and 4' bridges, the
  // 16' its own strip by the bentside, each string on its own bridge. PJ_HPSI_GRANDBOARD=1: the
  // first form's, for comparison: the grand's board, each string on the bridge point of the
  // piano key of its pitch, its share x PJ_HPSI_BOARD (2.0 there; 1.0 on its own boards), and
  // the grand's microphones.
  static const bool kGrandBoard = knob("PJ_HPSI_GRANDBOARD", 0) != 0;
  static_assert(harpsichordboard::kKeys == kChoirs * kKeys, "a share for every string");
  double a4 = knobFrom("PJ_HPSI_A4", 440, 200, false, "a pitch in 200..880 Hz");
  if (a4 > 880) {
    static bool saidA4 = false;
    if (!saidA4) {
      saidA4 = true;
      std::fprintf(stderr, "PJ_HPSI_A4=%g: over 880 Hz: the default 440 used\n", a4);
    }
    a4 = 440;
  }
  const double voice = knobFrom("PJ_HPSI_VOICE", 1.0, 0, true, "a positive voicing scale");
  const double boardK = knobFrom("PJ_HPSI_BOARD", kGrandBoard ? 2.0 : 1.0, 0, false, "a non-negative board scale");
  // (the brilliance, by ear, 2026-11-24: plucked a fifth nearer the nut, PJ_HPSI_PLUCKAT 0.8, and the
  // wire's loss x0.75, PJ_HPSI_LOSS: 2-8 kHz +1.5 .. 4.5 dB at the pluck, +3.5 .. 6.5 dB as it rings;
  // PJ_HPSI_PLECTRUM scales the tongue's stiffness)
  const double lossK = knobFrom("PJ_HPSI_LOSS", 0.75, 0, true, "a positive wire loss scale");
  const double pluckAt = knobFrom("PJ_HPSI_PLUCKAT", 0.8, 0, true, "a positive pluck position scale");
  const double plectrumK = knobFrom("PJ_HPSI_PLECTRUM", 1.0, 0, true, "a positive plectrum stiffness scale");
  // The tuning (OrchestraReview, keyboards 2): a historical temperament, Werckmeister III (1691) by default, as a
  // harpsichordist tunes for a Baroque evening (every key playable, the near keys' thirds sweeter); PJ_HPSI_TUNING
  // names another (meantone, kirnberger3, neidhardt, lehman, tet12 or equal) or just: just on the song's key (a MIDI
  // file's; alone: C; PJ_HPSI_TONIC 0 = C .. 11 = B), as before 2026-12-14 (its D-A a wolf of 680 c in C).
  static const double kJust[12] = {1, 16.0 / 15, 9.0 / 8, 6.0 / 5, 5.0 / 4, 4.0 / 3, 45.0 / 32, 3.0 / 2, 8.0 / 5, 5.0 / 3, 9.0 / 5, 15.0 / 8};
  const char* tuning = std::getenv("PJ_HPSI_TUNING");
  if (tuning && (!*tuning || std::strcmp(tuning, "auto") == 0)) tuning = nullptr;
  const bool just = tuning && std::strcmp(tuning, "just") == 0;
  OrganTemperament temper = kWerckmeister3;
  if (tuning && !just && !organTuningByName(tuning, temper)) {
    if (std::strcmp(tuning, "equal") == 0) {
      temper = kTet12;
    } else {
      static std::set<std::string> saidTune;
      if (saidTune.insert(tuning).second)
        std::fprintf(stderr, "PJ_HPSI_TUNING=%s not understood (werckmeister3, meantone, kirnberger3, neidhardt, lehman, tet12, equal, just): werckmeister3 used\n", tuning);
      temper = kWerckmeister3;
    }
  }
  // The two 8' choirs tuned to each other by ear, never exactly: the front one 0.3-0.9 c off the back, either way, key
  // by key (OrchestraReview, keyboards 3: in unison their sum swayed with the pluck's phase). PJ_HPSI_UNISON (c; 0: alike).
  static const double kUnison = knob("PJ_HPSI_UNISON", 0.6);
  int tonic = SongClock::get().tonic >= 0 ? SongClock::get().tonic : 0;
  if (const char* te = std::getenv("PJ_HPSI_TONIC"); te && *te) {
    const double tv = knob("PJ_HPSI_TONIC", double(tonic));
    const long long ti = std::llround(std::fmod(tv, 12.0));
    tonic = int(((ti % 12) + 12) % 12);
  }
  // The scales (research/harpsichord_clavi.md 2.2, harpsichord.md 3): Taskin's 8' and 4' shortened
  // to Hass's c'' = 340 mm; the 16' a guess for a 2.74 m case. Length and wire by key.
  static const int k8[] = {29, 36, 48, 60, 72, 84, 89};
  static const double l8[] = {1.764, 1.617, 1.178, 0.711, 0.357, 0.179, 0.135}, d8[] = {0.55e-3, 0.49e-3, 0.40e-3, 0.30e-3, 0.25e-3, 0.21e-3, 0.20e-3};
  static const int k4[] = {29, 48, 72, 89};
  static const double l4[] = {1.000, 0.605, 0.163, 0.058}, d4[] = {0.35e-3, 0.28e-3, 0.22e-3, 0.18e-3};
  static const int k16[] = {29, 48, 60, 72, 89};
  static const double l16[] = {2.300, 1.900, 1.150, 0.620, 0.250}, d16[] = {1.0e-3, 0.60e-3, 0.45e-3, 0.35e-3, 0.28e-3};
  const int nb = kGrandBoard ? grand.board.n : harpsichordboard::kModes;
  phi.assign(size_t(des.keys) * nb, 0.0f);
  for (int c = 0; c < kChoirs; ++c) {
    for (int n = 0; n < kKeys; ++n) {
      PianoKey& s = des.key[c * kKeys + n];
      s = PianoKey();
      const int midi = kLow + n;
      const double t = n / (kKeys - 1.0);
      // Tuned before playing, to a key: just intonation on its tonic (every
      // interval from the tonic a ratio of small numbers, every octave
      // alike, the tonic itself where equal temperament has it), or equal.
      const int step = ((midi - tonic) % 12 + 12) % 12;
      // (the pitch it sounds at, the concert pitch or the maqam in it once: tunedHz and temperamentCentsOf have
      // them. Until 2026-12-30 the concert pitch came three times, here, in temperamentCentsOf and in piano.cc's
      // keyCents: at -pitch 415 A4 sounded at 369 Hz.)
      const double tuned = tunedToMaqam() ? a4 / 440 * tunedHz(midi)
                           : just       ? a4 * (concertPitch() / 440) * std::exp2((midi - step - 69) / 12.0) * kJust[step]
                                        : a4 * std::exp2((midi - 69 + temperamentCentsOf(temper, midi) / 100) / 12.0);
      double unison = 1;
      if (c == 1 && kUnison > 0) {
        Rng r(streamSeed(Stream::kHpsiUnison, uint32_t(midi)));
        const double u = r.unit(), side = r.unit() < 0.5 ? -1 : 1;
        unison = std::exp2(side * kUnison * (0.5 + u) / 1200);
      }
      const double pitch = tuned * unison * (c == 2 ? 2.0 : c == 3 ? 0.5 : 1.0);
      double L, d;
      bool brass;
      if (c < 2) { L = 0.952 * along(k8, l8, 7, midi); d = along(k8, d8, 7, midi); brass = midi < 48; }
      else if (c == 2) { L = 0.952 * along(k4, l4, 4, midi); d = along(k4, d4, 4, midi); brass = midi < 48; }
      else { L = along(k16, l16, 5, midi); d = along(k16, d16, 5, midi); brass = midi < 72; }
      const double rho = brass ? 8500 : 7850, E = brass ? 100e9 : 190e9;
      s.strings = 1;
      s.f1 = pitch / std::exp2(keyCents(c * kKeys + n + 21) / 1200);  // (piano.cc adds its key's keyCents to every string)
      s.len = L;
      s.mu = rho * kPi * d * d / 4;
      s.tension = s.mu * (2 * L * pitch) * (2 * L * pitch);
      s.B = kPi * kPi * kPi * E * d * d * d * d / (64 * s.tension * L * L);
      if (c == 3 && midi < 48) s.B *= 0.15;  // (the 16' bass overspun: a thin core under a wrap of the same mass)
      // Where its row plucks: an eighth of the string from the nut in the bass to a third in the
      // treble (x PJ_HPSI_PLUCKAT); on a French double (Taskin 1769, PJ_HPSI_NASAL_UPPER=1,
      // OrchestraReview Keyboards p.1822) the upper-manual front 8' (c == 1) plucks 15 mm nearer
      // the nut for its genuinely brighter, thinner nasal echo colour (0: +15 mm further, as before);
      // the 4' and the 16' their own.
      static const bool kNasalUpper = knob("PJ_HPSI_NASAL_UPPER", 1) > 0;
      double beta = c == 2 ? 0.15 + 0.20 * t : c == 3 ? 0.10 + 0.15 * t : 0.125 + 0.20 * t;
      if (c == 1) beta = kNasalUpper ? std::max(0.065, beta - 0.015 / L) : beta + 0.015 / L;
      s.strike = std::min(beta * pluckAt, 0.5);
      // The plectrum: a Delrin tongue of 1200 N/m that lets go at 1.2 N in
      // the treble to 2.5 N in the bass (more for the 16', less for the 4').
      s.pluckK = 1200 * plectrumK;
      s.pluckLimit = voice * (c == 2 ? 0.7 : c == 3 ? 1.4 : 1.0) * (2.5 - 1.3 * t);
      // (The lower manual's back 8' voiced lighter, its quills letting go 2 dB under the upper's solo 8' (the owner,
      // 2026-12-18, of the hands apart: "accompaniment shouldn't be level matched but slightly lower in volume, like 2 db
      // lower"): the string's swing goes with the force it is let go at. With the registration plan on (PJ_HPSI_PLAN),
      // x 10^(PJ_HPSI_ACC_DB / 20), -2; excluded for harpsichord-8 and harpsichord-full where plan_ is off.)
      const bool planVoice = hpsiPlanActive(name);
      if (c == 0 && planVoice) s.pluckLimit *= std::pow(10.0, knob("PJ_HPSI_ACC_DB", -2.0) / 20);
      s.pluckSide = 0.33;  // (the string leaves 1 mm sideways to 3 mm up)
      // (the quill's tip: soft for its first PJ_HPSI_TIP mm, 0.4; the force begun with a corner
      // rang the string's low modes for the 5-12 ms the jack pushes, a thump before the snap: a
      // felt hammer's attack, not a quill's)
      s.pluckSoft = knob("PJ_HPSI_TIP", 0.4) * 1e-3;
      // (the quill's snap off the string, by ear 2026-11-25: the low strings' short-lived high
      // transients; PJ_HPSI_SNAP samples of the release force into their high modes at the bass's
      // lowest key, less up to middle C, none above)
      // (... over the low and middle strings: in full to PJ_HPSI_SNAP_FULLKEY (G2), none from
      // PJ_HPSI_SNAP_TOPKEY (F#4); and from lower down each string's own spectrum: from its
      // PJ_HPSI_SNAP_FROM-th partial (6), in full from its PJ_HPSI_SNAP_TO-th (16), no higher than
      // 1.5 and 5 kHz: a low string's many overtones, there at the pluck and soon gone)
      static const double kSnapFull = knob("PJ_HPSI_SNAP_FULLKEY", 43), kSnapTop = knob("PJ_HPSI_SNAP_TOPKEY", 66);
      static const double kSnapFrom = knob("PJ_HPSI_SNAP_FROM", 6), kSnapTo = knob("PJ_HPSI_SNAP_TO", 16);
      // (PJ_HPSI_SNAP 14: it was 24 on the modes above 1.5 kHz alone; under C2 a little less, as
      // the string's pitch^0.7: the lowest strings have the most modes in the band)
      s.pluckSnap = knob("PJ_HPSI_SNAP", 14) * std::clamp((kSnapTop - midi) / std::max(1.0, kSnapTop - kSnapFull), 0.0, 1.0) *
                    std::clamp(std::pow(pitch / 65.4, 0.7), 0.5, 1.0);
      s.pluckSnapLo = std::min(1500.0, kSnapFrom * pitch);
      s.pluckSnapHi = std::max(s.pluckSnapLo + 100, std::min(5000.0, kSnapTo * pitch));
      // (the lowest two octaves, to F3: more yet of the harmonics far up, past the 60th: the
      // snap x (1 + PJ_HPSI_SNAP_TILT) from five times its full partial on (the 80th), rising from twice it; none
      // of that from C4. A long bass string's pluck has a hundred partials at first.)
      s.pluckSnapTilt = knob("PJ_HPSI_SNAP_TILT", 1.5) * std::clamp((60.0 - midi) / 7.0, 0.0, 1.0);
      s.mh = 1e-3; s.K = 1e9; s.p = 2.5;  // (no hammer)
      // The wire's own loss: thin wire in air, more by frequency than a piano's.
      s.loss = lossK * 0.34 * std::exp2(2.0 * t) * (c == 2 ? 1.4 : c == 3 ? 0.9 : 1.0);
      // The partials' decay by their number (by ear, 2026-11-25: the low ones, to the 7th, ring on;
      // above, they die faster): less loss in proportion to frequency (PJ_HPSI_LOSS2, x0.4 of the
      // earlier), more as its square, turning at the PJ_HPSI_TURN-th partial (7.5) of the string's
      // own pitch: there PJ_HPSI_HIDAMP more (0.3 1/s; at twice that partial four times as much).
      static const double kLin = knob("PJ_HPSI_LOSS2", 0.4), kHi = knob("PJ_HPSI_HIDAMP", 0.3);
      static const double kTurn = knobFrom("PJ_HPSI_TURN", 7.5, 0, true, "a positive partial number");
      s.b2 = lossK * 3.0e-4 * kLin;
      s.b3 = std::max(lossK * 3e-8, kHi / ((kTurn * pitch) * (kTurn * pitch)));
      // The damper: a flag of cloth in the jack's top, just beyond the plectrum.
      s.hasDamper = true;
      s.damper = std::min(s.strike + 0.02, 0.6);
      s.damperLen = 0.012;
      // (the cloth is held by the jack, which hangs on it by its own weight: PJ_HPSI_JACK g, 8.
      // Left at the model's least, a 1 g head, a bass string threw it off again and again: a
      // released note under C3 rang on for half a second, its level wobbling.)
      s.damperMass = knobFrom("PJ_HPSI_JACK", 8, 0, true, "a positive jack mass (g)") * 1e-3;
      s.damperRate = 250 * (1 + 1.5 * (1 - t));  // (the bass strings' cloth is thicker)
      s.top = c == 3 ? 8000 : 12000;
      // Its place on the soundboard: its own bridge point (or, PJ_HPSI_GRANDBOARD, the bridge point
      // of the piano key of its pitch on the grand's).
      const size_t at = size_t(c * kKeys + n) * nb;
      if (kGrandBoard) {
        const int pk = std::clamp(int(std::lround(69 + 12 * std::log2(pitch / 440))) - 21, 0, 87);
        for (int m = 0; m < nb; ++m) phi[at + m] = float(boardK * grand.board.phi[size_t(pk) * nb + m]);
      } else {
        for (int m = 0; m < nb; ++m) phi[at + m] = float(boardK * harpsichordboard::kPhi[at + m]);
      }
    }
  }
  des.board.phi = phi.data();
  if (!kGrandBoard) {
    des.board.n = harpsichordboard::kModes;
    des.board.patches = harpsichordboard::kPatches;
    des.board.freq = harpsichordboard::kFreq;
    des.board.loss = harpsichordboard::kLoss;
    des.board.patchVol = harpsichordboard::kPatchVol;
    des.board.patchPos = harpsichordboard::kPatchPos;
    // The microphones: the grand's crossed pair (its pattern and angle), over the board towards
    // the bentside, as a harpsichord is recorded with its lid open: PJ_HPSI_MICX (m from the belly
    // rail), PJ_HPSI_MICY (from the spine), PJ_HPSI_MICZ (over the board), PJ_HPSI_MICPAT.
    const double mx = knob("PJ_HPSI_MICX", 0.45), my = knob("PJ_HPSI_MICY", 0.55), mz = knob("PJ_HPSI_MICZ", 0.80);
    for (int c = 0; c < 2; ++c) {
      const double sgn = c ? 1 : -1;
      des.mic[c] = {mx, my + sgn * 0.085, mz, sgn * std::fabs(des.mic[c].angleDeg), knob("PJ_HPSI_MICPAT", des.mic[c].pattern)};
    }
  }
  des.hammerWidth = 0.001;   // (a plectrum's width)
  // (a key plucked again while its string still rings, by the owner's ear, 2026-11-26: the new
  // pluck is not only added to the old swing. The quill's tip rests against the string for a
  // moment before it bends, and stops part of what swings into it there: PJ_HPSI_REPLUCK, 0.6, of
  // the energy of a partial that moves fully at the pluck point and is on the quill's side of the
  // string during the touch (-4 dB), less by the partial's share of motion at that point, none of
  // one with a node there or swinging away; over PJ_HPSI_REPLUCK_MS, 1.5, as a hammer on the
  // grand's ringing string. 0: off, the pluck only added, as before.)
  des.repluck = knob("PJ_HPSI_REPLUCK", 0.6);
  des.repluckTime = knob("PJ_HPSI_REPLUCK_MS", 1.5) * 1e-3;
  des.sideTuneCents = knob("PJ_HPSI_SIDETUNE", 14);  // the bridge pin: the two directions 0.8 % apart
  des.top = 12000;
  // (the strings nobody plays, ringing in sympathy: their overtones to 5 kHz only. All 244 strings
  // are computed while anything sounds, and at their full 12 kHz that was four fifths of the
  // harpsichord's cost. PJ_HPSI_SYMTOP 0: all of them, as before.)
  des.symTop = knob("PJ_HPSI_SYMTOP", 5000);
  des.topTreble = 12000;
  return des;
}

namespace {
std::atomic<int> gHpsiStyle{0};
}  // namespace

void setHarpsichordStyle(int style) { gHpsiStyle = style; }

int harpsichordStyleOf(const std::string& composer, const std::string& title) {
  std::string raw = composer + " " + title;
  std::string s;
  s.reserve(raw.size());
  for (size_t i = 0; i < raw.size(); ++i) {
    const unsigned char u = static_cast<unsigned char>(raw[i]);
    if (u >= 'A' && u <= 'Z') {
      s.push_back(char(u - 'A' + 'a'));
    } else if (u == 0xC3 && i + 1 < raw.size() && static_cast<unsigned char>(raw[i + 1]) == 0x89) {
      s.append("\xc3\xa9");  // UTF-8 'É' -> 'é'
      ++i;
    } else if (u == 0xC9 || u == 0xE9) {
      s.append("\xc3\xa9");  // Latin-1/CP1252 'É'/'é' -> UTF-8 'é'
    } else {
      s.push_back(raw[i]);
    }
  }
  const auto has = [&](std::initializer_list<const char*> w) {
    for (const char* x : w)
      if (s.find(x) != std::string::npos) return true;
    return false;
  };
  if (has({"couperin", "rameau", "anglebert", "chambonni", "royer", "duphly", "forqueray", "balbastre", "marchand",
           "clerambault", "cl\xc3\xa9rambault", "daquin", "le roux", "jacquet", "armand-louis", "dandrieu", "ordre"}))
    return 1;
  if (has({"scarlatti", "frescobaldi", "pasquini", "galuppi", "marcello", "durante", "soler", "seixas", "byrd", "bull",
           "gibbons", "farnaby", "sweelinck", "zipoli", "rossi", "merula", "storace", "picchi", "fitzwilliam"}))
    return 2;
  return 0;
}

HarpsichordPlayer::HarpsichordPlayer(PianoModel& m) : Performer(m), m_(m) {
  const char* name = m.instrument().name;
  if (!std::strcmp(name, "harpsichord-8")) on_[1] = false;
  if (!std::strcmp(name, "harpsichord-full")) on_[2] = on_[3] = true;
  if (const char* st = hpsiStopsGiven()) {  // e.g. "16,8,8,4": the first 8 the back row, the second the front
    std::fill(on_, on_ + kChoirs, false);
    int eights = 0;
    for (const char* p = st; *p;) {
      const int v = std::atoi(p);
      int c = -1;
      if (v == 8) c = std::min(eights++, 1);
      else if (v == 4) c = 2;
      else if (v == 16) c = 3;
      if (c >= 0) on_[c] = true;
      while (*p && *p != ',') {
        if (*p == 'b' && c >= 0) buff_[c] = true;  // (e.g. "8b,8": the back 8' buffed)
        ++p;
      }
      if (*p) ++p;
    }
  }
  // (The registration plan (the owner, 2026-12-18, of a large concert harpsichord: "the player designs a registration
  // plan before playing ... terraced", by the style, the texture, the structure): PJ_HPSI_PLAN, on unless the stops or
  // a non-auto coupler are given (PJ_HPSI_STOPS, PJ_HPSI_COUPLE) or harpsichord-8 / harpsichord-full is asked for.)
  plan_ = hpsiPlanActive(name);
  if (plan_) {
    std::fill(on_, on_ + kChoirs, true);
    if (knob("PJ_HPSI_MANUALS", 1) <= 0) {
      static bool saidMan = false;
      if (!saidMan) {
        saidMan = true;
        std::fprintf(stderr, "PJ_HPSI_MANUALS=0 is overridden by PJ_HPSI_PLAN=1 (set PJ_HPSI_PLAN=0 to disable the registration plan)\n");
      }
    }
  }
  // (the rows switched off: their dampers taken as holding, their strings left out of the
  // sympathetic ringing, not computed. PJ_HPSI_OFFROWS 1: ringing along, as before.)
  static const bool kOffRows = knob("PJ_HPSI_OFFROWS", 0) != 0;
  if (!kOffRows)
    for (int c = 0; c < kChoirs; ++c)
      for (int n = 0; n < kKeys; ++n) m_.piano().sympathetic(c * kKeys + n, on_[c]);
}

int HarpsichordPlayer::keyOf(int midi) const {
  while (midi < kLow) midi += 12;
  while (midi > kLow + kKeys - 1) midi -= 12;
  return midi - kLow;
}

void HarpsichordPlayer::noteOn(int midi, int velocity) {
  const int n = keyOf(midi);
  down_[n] = true;
  articulate(midi, velocity, false);
  note_ = midi;
  blowing_ = true;
  // The key's speed is the jacks': 0.15 .. 0.5 m/s. It hardly changes the
  // sound; it sets how soon each row lets go. The rows are staggered: the
  // back 8' first, then the 4', the front 8', the 16', each a little later
  // (a slow key spreads them further).
  const double v = std::clamp(velocity, 1, 127) / 127.0, speed = 0.15 + 0.35 * v;
  static const int order[kChoirs] = {0, 2, 1, 3};
  // The manuals, by the director's terraces (PJ_HPSI_MANUALS, 1): a two-manual harpsichord's
  // forte ritornellos on the lower manual, the two 8' coupled (and the 4', the 16' where drawn);
  // its echoes and quiet episodes on the upper, the front 8' alone, brighter and thinner. The
  // director's level holds through a phrase, so the hands change keyboards only between them.
  // Explicit manual coupler (PJ_HPSI_COUPLE: auto, 1 coupled always, 0 uncoupled upper solo) and
  // buff/lute stop (PJ_HPSI_BUFF: auto, 0 off, 1/front, back, both; OrchestraReview Keyboards #12).
  static const bool kManuals = knob("PJ_HPSI_MANUALS", 1) > 0;
  static const float kTutti = float(knob("PJ_HPSI_TUTTI", 0.72));
  const int kCouple = hpsiCoupleMode();
  const int kBuffMode = hpsiBuffMode();
  bool use[kChoirs];
  static const bool kRegisterPedal = knob("PJ_HPSI_PEDAL", 0) > 0;
  for (int c = 0; c < kChoirs; ++c) use[c] = on_[c];
  // (and in its quietest echoes, the director's level under PJ_HPSI_BUFF_LEVEL (0.3), the upper manual's 8' with the
  // buff drawn: a lute's short notes, now and then (the owner, 2026-12-15, of the stop: "B is a good lute stop/buff");
  // 0: never)
  static const double kBuffLevel = knob("PJ_HPSI_BUFF_LEVEL", 0.3);
  bool buffNow = false;
  lastManual_ = 0;
  if (plan_) {
    // The plan (PJ_HPSI_PLAN, above), by the director's terraces, which hold through a phrase (its stops change between
    // phrases, at a new terrace, not within one):
    //   - an echo, a quiet episode (level under 0.46): the upper manual's nasal 8' alone, the buff in the quietest;
    //   - the middle: the hands apart (harpsichordHands), the melody's on the upper's nasal 8', the accompaniment's on
    //     the lower's warm 8'; one line, or hands not told apart: the two 8's coupled (Italian: the warm 8' alone);
    //   - the tutti (PJ_HPSI_TUTTI, 0.72): the lower coupled, 8' 8' 4' (German), 8' 8' (French: no 4', no 16'), 8' 4'
    //     (Italian); the German its 16' at the climaxes (from PJ_HPSI_16AT, 0.85), unless the bass runs (4 notes a
    //     second or more over the last 2 s: the 16' would rumble).
    static const float k16At = float(knob("PJ_HPSI_16AT", 0.85));
    const int style = gHpsiStyle;
    const float L = cued_ ? cue_.v[kCueLevel] : 0.5f;
    if (n < 19 || hand_ == 0) {  // (a bass note: under C3, or the accompaniment's hand)
      bassRate_ = bassRate_ * std::exp(-(clock_ - bassT_) / 2.0) + 0.5;
      bassT_ = clock_;
    }
    if (std::fabs(L - planL_) > 0.02f) {
      planL_ = L;
      plan16_ = style == 0 && L >= k16At && bassRate_ * std::exp(-(clock_ - bassT_) / 2.0) < 4.0;
    }
    std::fill(use, use + kChoirs, false);
    if (L < 0.46f) {
      use[1] = true;
      lastManual_ = 1;
      buffNow = kBuffMode < 0 && L < kBuffLevel;
    } else if (L < kTutti) {
      if (hand_ >= 0) use[hand_ == 1 ? 1 : 0] = true, lastManual_ = hand_ == 1 ? 1 : 0;
      else if (style == 2) use[0] = true;
      else use[0] = use[1] = true;
    } else {
      use[0] = true;
      use[1] = style != 2;
      use[2] = style != 1;
      use[3] = plan16_;
    }
  } else if (kCouple == 0 && on_[1]) {
    std::fill(use, use + kChoirs, false);
    use[1] = true;
    lastManual_ = 1;
  } else if (kCouple != 1 && kManuals && cued_ && on_[0] && on_[1] && cue_.v[kCueLevel] < 0.46f) {
    std::fill(use, use + kChoirs, false);
    use[1] = true;
    buffNow = kBuffMode < 0 && cue_.v[kCueLevel] < kBuffLevel;
    lastManual_ = 1;
  } else if (kCouple != 1 && kManuals && hand_ >= 0 && on_[0] && on_[1] && !(cued_ && cue_.v[kCueLevel] >= kTutti)) {
    // (Melody and accompaniment, the hands apart (the owner, 2026-12-18): the melody's hand on the upper manual, its
    // front 8' (nearer the nut on this double: the nasal solo voice), the accompaniment's on the lower uncoupled, its
    // back 8' alone (with the coupler in it would be the two 8's against the melody's one); the forte tutti (the
    // director's level from PJ_HPSI_TUTTI, 0.72) both hands on the lower coupled, the echoes both on the upper, above.)
    std::fill(use, use + kChoirs, false);
    use[hand_ == 1 ? 1 : 0] = true;
    lastManual_ = hand_ == 1 ? 1 : 0;
  }
  // Apply register pedal (PJ_HPSI_PEDAL=1) after plan/manual selection so holding the pedal always adds 4' and 16'.
  if (kRegisterPedal && hold_) use[2] = use[3] = true;
  // Per-stroke quill micro-variation (PJ_HPSI_QUILLVAR=1, OrchestraReview Keyboards p.1817):
  // real plectra vary slightly in release speed (+-4 %) and inter-row stagger (+-0.18 ms) from
  // stroke to stroke instead of repeating bit-identically (0: bit-identical as before).
  static const double kQuillVar = [] {
    const double q = knobFrom("PJ_HPSI_QUILLVAR", 1.0, 0.0, false, "a non-negative micro-variation scale");
    if (q > 20.0) {
      std::fprintf(stderr, "PJ_HPSI_QUILLVAR=%g: clamped to 20\n", q);
      return 20.0;
    }
    return q;
  }();
  rows_[n] = 0;
  for (int c = 0; c < kChoirs; ++c) rows_[n] += use[c];
  int row = 0;
  for (int i = 0; i < kChoirs; ++i) {
    const int c = order[i];
    if (!use[c]) continue;
    const double sp = std::max(0.01, kQuillVar > 0 ? speed * (1.0 + 0.04 * kQuillVar * rng_.sym()) : speed);
    const double jitter = kQuillVar > 0 && row > 0 ? 0.00018 * kQuillVar * rng_.sym() : 0.0;
    const bool bf = buff_[c] || (kBuffMode == 1 && c == 1) || (kBuffMode == 2 && c == 0) ||
                    (kBuffMode == 3 && c < 2) || (kBuffMode < 0 && buffNow && c == 1);
    const Due entry{std::max(0.0, row * 0.0006 / sp + jitter), c * kKeys + n, sp, bf};  // (0.6 mm of key travel between rows)
    bool replaced = false;
    for (Due& d : due_)
      if (d.key == entry.key) {
        d = entry;
        replaced = true;
        break;
      }
    if (!replaced) due_.push_back(entry);
    ++row;
  }
}

void HarpsichordPlayer::noteOff(int midi) {
  const int n = keyOf(midi);
  const bool wasDown = down_[n];
  down_[n] = false;
  // The jacks fall back: every choir's damper for this key lands (those of
  // the rows that are off never left).
  const int choirs = rows_[n];  // (the rows this key plucked, including any added by PJ_HPSI_PEDAL)
  for (int c = 0; c < kChoirs; ++c) {
    m_.piano().damperHeight(c * kKeys + n, 0);  // (a buffed pluck's felt back to resting)
    m_.piano().damper(c * kKeys + n, true);
  }
  for (size_t i = 0; i < due_.size();) {
    if (due_[i].key % kKeys == n) {
      due_[i] = due_.back();
      due_.pop_back();
    } else {
      ++i;
    }
  }
  // Wooden jack-return tick on release: jack falls ~6 ms onto the rail while the pivoted tongue
  // flicks past the string (research/harpsichord.md §9; PJ_HPSI_JACKTICK=0: off).
  static const double kTick = knob("PJ_HPSI_JACKTICK", 1.0);
  if (wasDown && kTick > 0 && choirs > 0) {
    const double u = n / double(kKeys - 1);
    const double scale = kTick * 0.0014 * std::sqrt(double(choirs));
    ticks_[tickNext_] = {0.006, 0.0, 420.0 + 200.0 * u, 2400.0 + 800.0 * u, scale, true};
    tickNext_ = (tickNext_ + 1) % kMaxTicks;
  }
}

void HarpsichordPlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  bool anyTick = false;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    tick(m / fs_);
    clock_ += m / fs_;
    for (size_t j = 0; j < due_.size();) {
      if ((due_[j].in -= m / fs_) <= 0) {
        // (a buffed row: its damper stays on the strings, the felt resting lightly, PJ_HPSI_BUFF_H of its weight
        // carried (OrchestraReview, keyboards 12: the buff or lute stop, a short, muted, lute-like note))
        static const double kBuffH = knob("PJ_HPSI_BUFF_H", 0.85);
        if (due_[j].buff) m_.piano().damperHeight(due_[j].key, kBuffH);
        else m_.piano().damper(due_[j].key, false);
        m_.piano().strike(due_[j].key, due_[j].speed);
        due_[j] = due_.back();
        due_.pop_back();
      } else {
        ++j;
      }
    }
    m_.piano().setVoicing(std::exp2(brightness_ - 1) * hardness_);  // (the plectra's voicing)
    m_.process(out + i, m);
    anyTick = false;
    for (const JackTick& tk : ticks_) anyTick |= tk.on;
    if (anyTick) {
      const double dt = 1.0 / fs_;
      for (int s = 0; s < m; ++s) {
        double add = 0;
        for (JackTick& tk : ticks_) {
          if (!tk.on) continue;
          if (tk.in > 0) {
            tk.in -= dt;
            continue;
          }
          const double t = tk.t;
          tk.t += dt;
          if (t > 0.035) {
            tk.on = false;
            continue;
          }
          add += tk.amp * (std::exp(-t / 0.0035) * std::sin(2 * kPi * tk.fRail * t) +
                           0.45 * std::exp(-t / 0.0018) * std::sin(2 * kPi * tk.fTongue * t));
        }
        out[i + s] += float(add);
      }
      anyTick = false;
      for (const JackTick& tk : ticks_) anyTick |= tk.on;
    }
  }
  blowing_ = !m_.piano().asleep() || !due_.empty() || anyTick;
}

}  // namespace pajupilli
