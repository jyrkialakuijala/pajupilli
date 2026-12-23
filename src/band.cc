#include "band.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <mutex>
#include <set>
#include <string>

#include "knob.h"
#include "maqam.h"
#include "pianoinst.h"
#include "tails.h"
#include "vmath.h"

namespace pajupilli {

namespace {
bool any(const char* s, std::initializer_list<const char*> names) {
  for (const char* n : names)
    if (std::strcmp(s, n) == 0) return true;
  return false;
}
// How each family's note falls while it rings (dB/s; research/fretless_bass.md 7.4: a piano
// about -8, a TinePiano -6, vibes with the motor off -3), and whether it rings on after its key.
double fallOf(int fam) {
  switch (fam) {
    case kBandPiano: return 8;
    case kBandPluck: return 6;
    case kBandMallet: return 3;
    case kBandBell: return 4;
    case kBandChime: return 2;  // (a tube's strike note ~35 s to -60 dB)
    case kBandBass: return 5;
    default: return 0;
  }
}
// A note's fall (dB/s) by its instrument's measured decay (src/decay_data.h), computed directly from
// raw uncensored columns via decayRateDbPerSec() so fast-decaying high notes never invert to the slow
// family fallback regardless of PJ_TAILS_RATES; PJ_BAND_DECAY=0: the family's for all, as before 2026-12-20.
double fallOf(int fam, const char* name, int key) {
  static const bool kMeasured = knob("PJ_BAND_DECAY", 1) > 0;
  const double own = fallOf(fam);
  if (!kMeasured || !name || own <= 0) return own;
  const double rate = decayRateDbPerSec(name, key);
  return rate > 0 ? rate : own;
}
bool ringsOn(int fam) { return fam == kBandBell || fam == kBandChime; }

// The tubular bells' partials against the strike note, and their levels (dB) at a stroke: a tube's
// (the recorded sets' and the model's, research/tubular_bells.md 3.1), a cast bell's (12.2).
// (Public bandRatio/bandPartial take f0 only; BandNote/bandPull key the split on MIDI pitch 60..79
// matching bars.cc's kTubeLow..kTubeHigh so non-440 concert pitches never flip C4/G5 templates.)
bool chimeTube(double f0) { return f0 > 255 && f0 < 800; }
bool chimeTubePitch(int pitch) { return pitch >= 60 && pitch <= 79; }
const double kTubeR[7] = {0.62, 1.22, 2, 2.95, 4.05, 5.3, 6.6}, kTubeDb[7] = {-24, -18, -4, 0, -1, -8, -20};
const double kCastR[8] = {0.5, 1, 1.205, 1.5, 2, 3.008, 4.174, 5.472}, kCastDb[8] = {-10, -6, -6, -22, 0, -5, -8, -12};
struct BandLogTables {
  double log2Int[25] = {};
  double log2Tube[7] = {};
  double log2Cast[8] = {};
  BandLogTables() {
    for (int k = 1; k <= 24; ++k) log2Int[k] = std::log2(double(k));
    for (int k = 0; k < 7; ++k) log2Tube[k] = std::log2(kTubeR[k]);
    for (int k = 0; k < 8; ++k) log2Cast[k] = std::log2(kCastR[k]);
  }
};
const BandLogTables& bandLogTables() {
  static const BandLogTables t;
  return t;
}
double bandPartialForNote(int fam, double f0, bool tube, int k) {
  if (!std::isfinite(f0) || !(f0 > 0) || k < 1) return 0;
  if (fam == kBandChime) {
    const int lim = tube ? 7 : 8;
    const double r = k <= lim ? (tube ? kTubeR : kCastR)[k - 1] : 1e9;
    if (k > lim || !(r * f0 <= 5000)) return 0;
    return fastPow(10.0, (tube ? kTubeDb : kCastDb)[k - 1] / 20);
  }
  return bandPartial(fam, f0, k);
}
void refreshBandNote(BandNote& n) {
  const double a4c = concertPitchCents();
  const double g0 = tunedHz(n.pitch) * std::exp2(n.cents / 1200.0);
  n.cachedA4Cents = a4c;
  n.cachedCents = n.cents;
  n.cachedTube = chimeTubePitch(n.pitch);
  if (!std::isfinite(g0) || !(g0 > 0)) {
    n.cachedG0 = 0;
    n.cachedNq = 0;
    n.cachedInvQp = 0;
    return;
  }
  n.cachedG0 = g0;
  const int maxK = n.fam == kBandChime ? (n.cachedTube ? 7 : 8) : 24;
  double qp = 0;
  int nq = 0;
  for (int k = 1; k <= maxK; ++k) {
    const double w = bandPartialForNote(n.fam, g0, n.cachedTube, k);
    n.cachedQw[k - 1] = float(w);
    qp += w * w;
    if (w > 0) nq = k;
  }
  n.cachedNq = nq;
  n.cachedInvQp = (nq > 0 && std::isfinite(qp) && qp > 0) ? 1.0 / std::sqrt(qp) : 0.0;
}
}  // namespace

bool& jazzBandFile() {
  static bool jazz = false;
  return jazz;
}

bool& jazzTrioFile() {
  static bool trio = false;
  return trio;
}

int bandFamily(const char* family, const char* name) {
  if (!family) return kBandOther;
  if (any(family, {"drum", "cymbal", "tom", "taiko", "block", "agogo", "sfx", "fx", "timpani"})) return kBandNone;
  // (the timpani: their partials are no harmonic series and die away; until 2026-12-20 they were heard as a held tone)
  if (any(family, {"piano", "harpsichord"})) return kBandPiano;
  if (any(family, {"guitar", "banjo", "koto", "sitar", "shamisen", "dulcimer"})) return kBandPluck;
  if (name && std::strcmp(name, "tubular-bells") == 0) return kBandChime;  // (its family is "bells": first)
  if (any(family, {"harp", "kalimba", "music box", "bells", "bell", "glockenspiel", "pan"})) return kBandBell;
  // (the celesta damped as its key is let go, its plates' fundamental over the boxes)
  if (any(family, {"vibraphone", "marimba", "xylophone", "celesta"})) return kBandMallet;
  if (any(family, {"organ", "tonewheel", "reed organ", "accordion", "harmonica", "bandoneon", "bagpipe"})) return kBandOrgan;
  if (any(family, {"choir", "choir-singer", "voice"})) return kBandChoir;
  if (any(family, {"flute", "recorder", "panflute", "whistle", "ocarina", "shakuhachi", "bottle"})) return kBandFlute;
  if (name && std::strcmp(name, "pizzicato-strings") == 0) return kBandPluck;  // (its family is the orchestra's: plucked, it dies away)
  if (any(family, {"strings", "violin", "viola", "cello", "fiddle", "orchestra"})) return kBandStrings;
  if (any(family, {"brass", "trumpet", "trombone", "tuba", "horn", "brass-section"})) return kBandBrass;
  if (std::strcmp(family, "clarinet") == 0) return kBandClarinet;
  if (any(family, {"sax", "oboe", "bassoon", "duduk", "shawm", "shehnai"})) return kBandReed;
  if (name && std::strcmp(name, "contrabass") == 0) return kBandStrings;  // (bowed: it holds, as the cello)
  if (std::strcmp(family, "bass") == 0) return name && std::strstr(name, "synth") ? kBandOther : kBandBass;
  // (what else there is holds its tone, and is heard as a plain harmonic one: the synthesizers' leads and pads, the
  // electric pianos by their names here. A family nobody has placed is said once, not taken for a held tone in silence.)
  if (!any(family, {"lead", "pad"})) {
    static std::mutex mu;
    static std::set<std::string> said;
    std::lock_guard<std::mutex> lock(mu);
    if (said.insert(family).second)
      std::fprintf(stderr, "band: the family \"%s\" (%s) is not one the listeners know: heard as a held tone (src/band.cc bandFamily)\n", family, name ? name : "?");
  }
  return kBandOther;
}

double bandRatio(int fam, double f0, int k) {
  if (fam != kBandChime || k < 1) return k;
  if (chimeTube(f0)) return k <= 7 ? kTubeR[k - 1] : 1e9;
  return k <= 8 ? kCastR[k - 1] : 1e9;
}

double bandPartial(int fam, double f0, int k) {
  if (!std::isfinite(f0) || !(f0 > 0) || k < 1) return 0;
  if (fam == kBandChime) {
    const bool tube = chimeTube(f0);
    if (k > (tube ? 7 : 8) || !(bandRatio(fam, f0, k) * f0 <= 5000)) return 0;
    return fastPow(10.0, (tube ? kTubeDb : kCastDb)[k - 1] / 20);
  }
  if (!(k * f0 <= 5000)) return 0;
  switch (fam) {
    case kBandChoir: {  // (Ensemble::choirTune's)
      const double band = std::log2(k * f0 / 700);
      return (1.0 / k) * (1 + 2 * std::exp(-band * band / 0.8));
    }
    case kBandFlute: return k <= 3 ? (k == 1 ? 1.0 : k == 2 ? 0.5 : 0.3) : 0.1 / k;
    case kBandBrass: return k * f0 < 2000 ? 1 / std::sqrt(double(k)) : 0.5 / k;
    case kBandClarinet: return k % 2 ? 1.0 / k : k * f0 < 1500 ? 0.1 / k : 0.6 / k;
    case kBandMallet: return k == 1 ? 1.0 : k == 4 ? 0.15 : 0.0;
    case kBandBell: return k == 1 ? 1.0 : 0.5 / k;
    case kBandBass: {
      // (FluidR3's recorded fretless, E1 at 30 ms: dB under the fundamental, research/fretless_bass.md 7.3)
      static const double kDb[16] = {0, -13, -11, -11, -12, -13, -15, -17, -19, -22, -24, -27, -31, -35, -38, -44};
      return k <= 16 ? fastPow(10.0, kDb[k - 1] / 20) : 0.0;
    }
    default: return 1.0 / k;
  }
}

void SoundingSet::on(int ch, int key, int pitch, int velocity, int fam, int ear, bool rings, double cents, const char* name) {
  if (fam == kBandNone) return;
  // (A piano is heard where it is tuned, its stretch and its temperament. Equal-tempered, after the grand's table was made
  // continuous (2026-12-03: every key under A4 2.8 c lower, E3 -4.6 c) a fretless C2 under its E3 leaned to a third
  // 0.69 Hz off the piano's, with it 0.09 Hz. On by default since 2026-12-04, heard and approved; PJ_BAND_PIANOTUNE=0:
  // tempered as before. Until 2026-12-20 the concert grand's stretch for the uprights too, and no temperament.)
  static const bool kPianoTune = knob("PJ_BAND_PIANOTUNE", 1) > 0;
  const bool isHarpsichord = name && std::strstr(name, "harpsichord") != nullptr;
  const bool isPiano = fam == kBandPiano && !isHarpsichord;
  if (cents == kAsGrand) cents = isPiano ? pianoTuningCents(pitch) : 0.0;
  if (ear > 0 || (isPiano && !kPianoTune) || !std::isfinite(cents)) cents = 0;
  const double fall = fallOf(fam, name, pitch);
  if (t_ - group_ > 0.035) {
    group_ = t_;
    recentGroups_[recentGroupHead_] = group_;
    recentGroupHead_ = (recentGroupHead_ + 1) % kRecentGroups;
    if (recentGroupCount_ < kRecentGroups) ++recentGroupCount_;
  }
  for (BandNote& n : n_)
    if (n.ch == ch && n.key == key) {  // (struck again: anew)
      n.group = group_;
      n.pitch = pitch;
      n.at = t_;
      n.byEar = ear > 0;
      n.wind = ear == 2;
      n.level = std::pow(std::clamp(velocity, 1, 127) / 127.0, 1.5);
      n.down = true;
      n.kept = false;
      n.rings = rings;
      // (the channel's program may have changed under a note still ringing: a tuned instrument's note has its own tuning,
      // not what was left there by one that tunes by ear; also heal any corrupted non-finite fields on restrike)
      if (n.fam != fam || ear == 0 || !std::isfinite(n.cents) || !std::isfinite(n.earShare)) n.cents = cents, n.earShare = 0;
      n.fam = fam, n.fall = fall;
      refreshBandNote(n);
      ++version_;
      return;
    }
  BandNote b;
  b.ch = ch;
  b.key = key;
  b.pitch = pitch;
  b.level = std::pow(std::clamp(velocity, 1, 127) / 127.0, 1.5);
  b.fam = fam;
  b.fall = fall;
  b.cents = cents;
  b.at = t_;
  b.group = group_;
  b.byEar = ear > 0;
  b.wind = ear == 2;
  b.rings = rings;
  refreshBandNote(b);
  // Hard cap active band notes to prevent unbounded CPU/memory growth on leaked note-ons (Tb41338f0).
  constexpr size_t kMaxBandNotes = 256;
  if (n_.size() >= kMaxBandNotes) {
    static bool warnedCap = false;
    if (!warnedCap) {
      warnedCap = true;
      std::fprintf(stderr, "SoundingSet::on: reached active note cap %zu (channel %d); evicting quietest/oldest note\n",
                   kMaxBandNotes, ch);
    }
    size_t victim = 0;
    for (size_t i = 1; i < n_.size(); ++i)
      if (n_[i].level < n_[victim].level || (n_[i].level == n_[victim].level && n_[i].at < n_[victim].at)) victim = i;
    n_[victim] = b;
  } else {
    n_.push_back(b);
  }
  ++version_;
}

void SoundingSet::off(int ch, int key) {
  for (size_t i = 0; i < n_.size(); ++i) {
    BandNote& n = n_[i];
    if (n.ch != ch || n.key != key || !n.down) continue;
    n.down = false;
    if (pedalDown(ch) || ringsOn(n.fam) || n.rings) {
      n.kept = true;
      if (n.rings && n.fall <= 0) n.fall = 6;  // (a family that does not fall, ringing on: as the plucked, or it would never leave)
      ++version_;
    } else {
      n_.erase(n_.begin() + i);
      ++version_;
    }
    return;
  }
}

void SoundingSet::pedal(int ch, bool down) {
  constexpr int kMaxPedalCh = 4096;
  if (ch < 0 || ch >= kMaxPedalCh) {
    static bool warnedPedal = false;
    if (!warnedPedal) {
      warnedPedal = true;
      std::fprintf(stderr, "SoundingSet::pedal: channel %d out of range [0, %d): ignored\n", ch, kMaxPedalCh);
    }
    return;
  }
  if (size_t(ch) >= pedal_.size()) pedal_.resize(size_t(ch) + 1, 0);
  pedal_[size_t(ch)] = down ? 1 : 0;
  if (down) return;
  // (The pedal lifts: what it kept is damped.)
  const size_t before = n_.size();
  n_.erase(std::remove_if(n_.begin(), n_.end(), [&](const BandNote& n) { return n.ch == ch && n.kept && !ringsOn(n.fam) && !n.rings; }), n_.end());
  if (n_.size() != before) ++version_;
}

void SoundingSet::step(double dt) {
  if (!std::isfinite(dt) || dt < 0) return;
  t_ += dt;
  const size_t before = n_.size();
  for (BandNote& n : n_)
    if (n.fall > 0) n.level *= fastPow(10.0, -n.fall * dt / 20);
  // (under -40 dB of a velocity-127 note, whatever it was struck at: not heard by the others any more, gone from
  // the set. An absolute floor on purpose: the set is what the band hears, not what sounds.)
  n_.erase(std::remove_if(n_.begin(), n_.end(), [](const BandNote& n) { return !std::isfinite(n.level) || n.level < 0.01; }), n_.end());
  if (n_.size() != before) ++version_;
  // The winds' common healing (drift()).
  double w = 0, wc = 0;
  bool winds = false;
  for (const BandNote& n : n_) {
    if (!std::isfinite(n.level) || !std::isfinite(n.cents) || !std::isfinite(n.earShare)) continue;
    const double lv = std::min(1.0, 4 * n.level);
    if (n.wind) { winds = true; wc += lv * n.earShare * n.cents; }
    w += lv;
  }
  static const double kTau = knobFrom("PJ_WIND_EAR_HEAL", 1.0, 0, false, "a healing time (s)");  // (s; 0: off)
  const double d = winds && w > 0 && kTau > 0 ? -wc / w / kTau : 0.0;
  drift_ = std::isfinite(d) ? d : 0.0;
}

void SoundingSet::setCents(int ch, int key, double cents) {
  if (!std::isfinite(cents)) return;
  for (BandNote& n : n_)
    if (n.ch == ch && n.key == key) {
      n.cents = cents;
      refreshBandNote(n);
    }
}

double SoundingSet::groupOf(double at) const {
  for (const BandNote& n : n_)
    if (n.at == at) return n.group;
  for (int i = 0; i < recentGroupCount_; ++i) {
    const double g = recentGroups_[(recentGroupHead_ - 1 - i + kRecentGroups) % kRecentGroups];
    if (at >= g && at - g <= 0.035) return g;
  }
  return at;
}

const BandNote* SoundingSet::find(int ch, int pitch) const {
  const BandNote* oct = nullptr;
  for (const BandNote& n : n_) {
    if (n.ch != ch) continue;
    if (n.pitch == pitch) return &n;
    if (!oct && (n.pitch - pitch) % 12 == 0) oct = &n;
  }
  return oct;
}

void SoundingSet::setEarShare(int ch, int key, double share) {
  if (!std::isfinite(share)) return;
  share = std::clamp(share, 0.0, 1.0);
  for (BandNote& n : n_)
    if (n.ch == ch && n.key == key) n.earShare = share;
}

double bandPull(const SoundingSet& band, const BandListener& me, double* weight, double* earWeight) {
  if (weight) *weight = 0;
  if (earWeight) *earWeight = 0;
  if (!std::isfinite(me.f0) || !(me.f0 > 0) || !me.pl || !me.pw || !me.pk) return 0;
  double swe = 0;
  const int np = std::clamp(me.np, 0, 32);
  double pw[32];
  double pow2 = 0;
  for (int i = 0; i < np; ++i) {
    if (!std::isfinite(me.pw[i]) || !(me.pw[i] >= 0) || !std::isfinite(me.pl[i]) || !std::isfinite(me.pk[i])) {
      pw[i] = 0;
      continue;
    }
    pw[i] = me.pw[i];
    pow2 += pw[i] * pw[i];
  }
  if (!std::isfinite(pow2) || !(pow2 > 0)) return 0;  // (a listener without finite partials hears no pull)
  const double invNorm = 1.0 / std::sqrt(pow2);
  const double f0 = me.f0;
  double fMe[32] = {};
  double minFMe = 1e30, maxFMe = 0;
  for (int i = 0; i < np; ++i) {
    pw[i] *= invNorm;
    if (pw[i] > 0) {
      fMe[i] = f0 * std::exp2(me.pl[i]);
      minFMe = std::min(minFMe, fMe[i]);
      maxFMe = std::max(maxFMe, fMe[i]);
    }
  }
  const BandLogTables& lt = bandLogTables();
  const double a4c = concertPitchCents();
  double sw = 0, sd = 0;
  const double group = me.at >= 0 ? band.groupOf(me.at) : 0;
  for (const BandNote& o : band.notes()) {
    if (!std::isfinite(o.cents) || !std::isfinite(o.level)) continue;
    if (o.ch == me.self && (!me.hearOwn || (o.pitch == me.pitch && (me.at < 0 || std::fabs(o.at - me.at) <= 0.035)))) continue;
    // (A part tuning by ear, or a listener's own channel via hearOwn, is heard only by the notes after it.)
    if ((o.byEar || o.ch == me.self) && me.at >= 0) {
      // (by groups: until 2026-12-20 by each pair's own 35 ms, where three notes 20 ms apart could hear each other round)
      const bool before = o.group < group ||
                          (o.group == group && (o.pitch < me.pitch || (o.pitch == me.pitch && o.ch < me.self)));
      if (!before) continue;
    }
    double g0, invQp;
    int nq;
    bool tube;
    float localQw[24];
    const float* qw;
    if (o.cachedG0 > 0 && o.cachedCents == o.cents && o.cachedA4Cents == a4c) {
      g0 = o.cachedG0;
      invQp = o.cachedInvQp;
      nq = o.cachedNq;
      tube = o.cachedTube;
      qw = o.cachedQw;
    } else {
      g0 = tunedHz(o.pitch) * std::exp2(o.cents / 1200.0);
      if (!std::isfinite(g0) || !(g0 > 0)) continue;
      tube = chimeTubePitch(o.pitch);
      const int maxK = o.fam == kBandChime ? (tube ? 7 : 8) : 24;
      double qp = 0;
      nq = 0;
      for (int k = 1; k <= maxK; ++k) {
        const double w = bandPartialForNote(o.fam, g0, tube, k);
        localQw[k - 1] = float(w);
        qp += w * w;
        if (w > 0) nq = k;
      }
      invQp = (nq > 0 && std::isfinite(qp) && qp > 0) ? 1.0 / std::sqrt(qp) : 0.0;
      qw = localQw;
    }
    if (nq == 0 || !(invQp > 0)) continue;
    const double rel = 1200 * std::log2(g0 / f0);  // where its fundamental lies against ours (c)
    if (!std::isfinite(rel)) continue;
    // (A faded note pulls less: the beating's depth.)
    const double lv = std::min(1.0, 4 * o.level) * invQp;
    if (o.fam != kBandChime) {
      if (g0 * nq * 1.022 < minFMe || g0 * 0.978 > maxFMe) continue;
      const double invG0 = 1.0 / g0;
      for (int i = 0; i < np; ++i) {
        if (!(pw[i] > 0)) continue;
        const double kEst = fMe[i] * invG0;
        const int kLo = std::max(1, int(std::ceil(kEst * 0.979)));
        const int kHi = std::min(nq, int(std::floor(kEst * 1.022)));
        for (int k = kLo; k <= kHi; ++k) {
          const double qwk = qw[k - 1];
          if (!(qwk > 0)) continue;
          const double delta = rel + 1200 * (lt.log2Int[k] - me.pl[i]);
          if (!(std::fabs(delta) <= 36)) continue;
          const double kq = std::max({me.pk[i], double(k), 1.0});
          const double w = std::min(pw[i], qwk * lv) * std::exp(-(delta / 20) * (delta / 20)) / (kq * kq);
          if (!std::isfinite(w) || !(w > 0)) continue;
          sw += w;
          sd += w * delta;
          if (o.wind) swe += w;
        }
      }
    } else {
      const double* ratios = tube ? kTubeR : kCastR;
      const double* lratios = tube ? lt.log2Tube : lt.log2Cast;
      if (g0 * ratios[nq - 1] * 1.022 < minFMe || g0 * ratios[0] * 0.978 > maxFMe) continue;
      for (int i = 0; i < np; ++i) {
        if (!(pw[i] > 0)) continue;
        for (int k = 1; k <= nq; ++k) {
          const double qwk = qw[k - 1];
          if (!(qwk > 0)) continue;
          const double delta = rel + 1200 * (lratios[k - 1] - me.pl[i]);
          if (!(std::fabs(delta) <= 36)) continue;
          const double kq = std::max({me.pk[i], ratios[k - 1], 1.0});
          const double w = std::min(pw[i], qwk * lv) * std::exp(-(delta / 20) * (delta / 20)) / (kq * kq);
          if (!std::isfinite(w) || !(w > 0)) continue;
          sw += w;
          sd += w * delta;
          if (o.wind) swe += w;
        }
      }
    }
  }
  if (weight) *weight = sw;
  if (earWeight) *earWeight = swe;
  return sw > 0 && std::isfinite(sd) ? sd / sw : 0;
}

}  // namespace pajupilli
