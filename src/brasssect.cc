// The brass section (General MIDI 62): the voicer, the plan from the song, and the section's
// playing. See src/brasssect.h.
#include "brasssect.h"
#include "heard.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <sstream>

#include "director.h"
#include "ensemble.h"
#include "hornplayer.h"
#include "knob.h"
#include "popmode.h"
#include "rng.h"
#include "vmath.h"

namespace pajupilli {

namespace {

// ---- The seats (research 11.1), top to bottom: a voicing never crosses them ----
//   name        label kind         range    at ease  place (m)
const BrassSeatDef kPopSeats[] = {
    {"trumpet", "tp1", kBrTrumpet, 58, 82, 65, 81, -0.5},
    {"trumpet", "tp2", kBrTrumpet, 55, 81, 60, 78, -1.2},
    {"trumpet", "tp3", kBrTrumpet, 54, 79, 58, 76, -1.9},
    {"trombone", "tb1", kBrTrombone, 40, 74, 46, 70, 0.7},
    {"trombone", "tb2", kBrTrombone, 38, 72, 43, 67, 1.5},
};
// (the trumpets in the back row, the trombones in front of them: two rows across the stage, the
// leads in the middle; the bass trombone at the end)
const BrassSeatDef kBigBandSeats[] = {
    {"trumpet", "tp1", kBrTrumpet, 58, 82, 67, 81, -0.3},
    {"trumpet", "tp2", kBrTrumpet, 55, 81, 62, 79, 0.6},
    {"trumpet", "tp3", kBrTrumpet, 54, 79, 60, 77, -1.2},
    {"trumpet", "tp4", kBrTrumpet, 54, 77, 58, 74, 1.5},
    {"trombone", "tb1", kBrTrombone, 41, 74, 48, 70, 0.3},
    {"trombone", "tb2", kBrTrombone, 40, 72, 45, 67, -0.6},
    {"trombone", "tb3", kBrTrombone, 40, 70, 43, 65, 1.2},
    {"trombone", "tb4", kBrTrombone, 36, 65, 38, 60, -1.5},
};
// (US seating: the horns left of centre, the trumpets in the middle, the trombones and tuba right)
const BrassSeatDef kOrchestralSeats[] = {
    {"trumpet", "tp1", kBrTrumpet, 58, 82, 62, 79, 0.2},
    {"trumpet", "tp2", kBrTrumpet, 55, 79, 60, 77, 0.9},
    {"horn", "hn1", kBrHorn, 45, 77, 53, 74, -0.9},
    {"horn", "hn3", kBrHorn, 45, 77, 52, 72, -1.6},
    {"horn", "hn2", kBrHorn, 43, 72, 48, 67, -2.3},
    {"horn", "hn4", kBrHorn, 41, 70, 45, 65, -3.0},
    {"trombone", "tb1", kBrTrombone, 40, 72, 46, 67, 1.7},
    {"trombone", "tb2", kBrTrombone, 40, 70, 43, 65, 2.4},
    {"trombone", "tb3", kBrTrombone, 36, 65, 38, 60, 3.1},
    {"tuba", "tuba", kBrTuba, 28, 58, 31, 53, 3.8},
};
// (European seating, OrchestraReview Brass #11: horns left & back, trumpets + trombones + tuba together on the right)
const BrassSeatDef kOrchestralSeatsEuro[] = {
    {"trumpet", "tp1", kBrTrumpet, 58, 82, 62, 79, 1.0},
    {"trumpet", "tp2", kBrTrumpet, 55, 79, 60, 77, 1.6},
    {"horn", "hn1", kBrHorn, 45, 77, 53, 74, -1.2},
    {"horn", "hn3", kBrHorn, 45, 77, 52, 72, -1.9},
    {"horn", "hn2", kBrHorn, 43, 72, 48, 67, -2.6},
    {"horn", "hn4", kBrHorn, 41, 70, 45, 65, -3.3},
    {"trombone", "tb1", kBrTrombone, 40, 72, 46, 67, 2.2},
    {"trombone", "tb2", kBrTrombone, 40, 70, 43, 65, 2.8},
    {"trombone", "tb3", kBrTrombone, 36, 65, 38, 60, 3.4},
    {"tuba", "tuba", kBrTuba, 28, 58, 31, 53, 4.0},
};
constexpr int kMaxBrassSeats = 10;
static_assert(sizeof kPopSeats / sizeof kPopSeats[0] <= kMaxBrassSeats, "kPopSeats exceeds kMaxBrassSeats");
static_assert(sizeof kBigBandSeats / sizeof kBigBandSeats[0] <= kMaxBrassSeats, "kBigBandSeats exceeds kMaxBrassSeats");
static_assert(sizeof kOrchestralSeats / sizeof kOrchestralSeats[0] <= kMaxBrassSeats, "kOrchestralSeats exceeds kMaxBrassSeats");
static_assert(sizeof kOrchestralSeatsEuro / sizeof kOrchestralSeatsEuro[0] <= kMaxBrassSeats, "kOrchestralSeatsEuro exceeds kMaxBrassSeats");

// ---- Chords ----
struct ChordQ { const char* sym; int pcs[4]; int n; };
const ChordQ kBrassChords[] = {
    {"", {0, 4, 7}, 3},       {"m", {0, 3, 7}, 3},       {"7", {0, 4, 7, 10}, 4},  {"maj7", {0, 4, 7, 11}, 4},
    {"m7", {0, 3, 7, 10}, 4}, {"m7b5", {0, 3, 6, 10}, 4}, {"dim7", {0, 3, 6, 9}, 4}, {"dim", {0, 3, 6}, 3},
    {"6", {0, 4, 7, 9}, 4},   {"m6", {0, 3, 7, 9}, 4},   {"sus4", {0, 5, 7}, 3},    {"7sus4", {0, 5, 7, 10}, 4},
};
constexpr int kNumChords = int(sizeof kBrassChords / sizeof kBrassChords[0]);
enum { kQMaj, kQMin, kQDom7, kQMaj7, kQMin7, kQHalfDim, kQDim7, kQDim, kQ6, kQMin6, kQSus4, kQ7Sus4 };

unsigned maskOf(int q) {
  unsigned m = 0;
  for (int i = 0; i < kBrassChords[q].n; ++i) m |= 1u << kBrassChords[q].pcs[i];
  return m;
}
int thirdOf(int q) {  // (semitones over the root; -1: none)
  const unsigned m = maskOf(q);
  return m >> 4 & 1 ? 4 : m >> 3 & 1 ? 3 : -1;
}

const char* const kFlat[12] = {"C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"};
std::string noteStr(int k) { return k < 0 ? "-" : std::string(kFlat[k % 12]) + std::to_string(k / 12 - 1); }
int pcOf(int k) { return ((k % 12) + 12) % 12; }

// How long a seat's instrument takes to speak (s): the soloists' table (brassSpeakAhead, src/instruments.cc), by key and
// velocity. (Until 2026-12-20 a table of the section's own, measured at velocity 100 on lips the seats no longer have:
// the horn's low notes 34 ms where they take 100 and more.) The section's own correction on it, from the stab
// measure (tools/test.py brass_section): on the solo table's word the trombones land 11-16 ms before the trumpets
// in the section (their attack crosses the stab's landmark that much earlier against its solo speaking time), so
// their estimate is 10 ms less and they start that much later; the trumpets are the reference.
double speakTime(const Instrument& inst, BrassKind kind, int note, int velocity) {
  const double off = kind == kBrTrombone ? -0.010 : 0.0;
  return std::max(0.0, brassSpeakAhead(inst, note, velocity) + off);
}

// What PJ_BRASS_MODE asks (src/brasssect.h's kinds of section): -1 none (unset, empty, auto).
int brassModeAsked() {
  static const int kMode = [] {
    const char* m = std::getenv("PJ_BRASS_MODE");
    const std::string s = m ? m : "";
    if (s.empty() || s == "auto") return -1;
    if (s == "bigband" || s == "1") return int(kBrassBigBand);
    if (s == "orchestral" || s == "2") return int(kBrassOrchestral);
    if (s == "pop" || s == "0") return int(kBrassPop);
    std::fprintf(stderr, "PJ_BRASS_MODE=%s: not pop, bigband, orchestral or auto: by the music\n", m);
    return -1;
  }();
  return kMode;
}

// What PJ_BRASS_SEATING asks: the European places, or with them the German instruments too.
enum { kSeatAuto = -1, kSeatUs, kSeatEuropean, kSeatGerman };
int brassSeatingAsked() {
  static const int kSeat = [] {
    const char* m = std::getenv("PJ_BRASS_SEATING");
    const std::string s = m ? m : "";
    if (s.empty() || s == "auto") return int(kSeatAuto);
    if (s == "us" || s == "0") return int(kSeatUs);
    if (s == "european" || s == "1") return int(kSeatEuropean);
    if (s == "german") return int(kSeatGerman);
    std::fprintf(stderr, "PJ_BRASS_SEATING=%s: not us, european, german or auto: by the piece\n", m);
    return int(kSeatAuto);
  }();
  return kSeat;
}

// The low interval limits (research 5.1, the user's "no close thirds below about E3/F3"): an
// interval of d semitones (1..11) whose lower note is under this is mud.
const int kLowLimit[12] = {0, 55, 53, 53, 52, 47, 48, 34, 43, 41, 41, 41};

bool lowLimitsOk(std::vector<int> v) {
  std::sort(v.begin(), v.end());
  v.erase(std::unique(v.begin(), v.end()), v.end());
  for (size_t i = 0; i + 1 < v.size(); ++i) {
    const int d = v[i + 1] - v[i];
    if (d < 12 && v[i] < kLowLimit[d]) return false;
  }
  return true;
}

// The chord heard in pitch-class weights w (a bass pitch class, -1: none): the best template;
// false if none is clear (at least three of its notes present, little outside it).
bool recognise(const double w[12], int bass, int* root, int* quality) {
  double total = 0, top = 0;
  for (int i = 0; i < 12; ++i) { total += w[i]; top = std::max(top, w[i]); }
  if (total <= 0) return false;
  double best = -1e9;
  for (int r = 0; r < 12; ++r)
    for (int q = 0; q < kNumChords; ++q) {
      const ChordQ& c = kBrassChords[q];
      double in = 0;
      int present = 0;
      unsigned m = 0;
      for (int i = 0; i < c.n; ++i) {
        const int pc = (r + c.pcs[i]) % 12;
        m |= 1u << pc;
        in += w[pc];
        present += w[pc] > 0.12 * top;
      }
      const double out = total - in;
      const bool third = thirdOf(q) >= 0 && w[(r + thirdOf(q)) % 12] > 0.12 * top;
      if (present < 3 && !(present >= 2 && third && bass == r)) continue;
      if (present < c.n - 1) continue;  // (a seventh chord with two of its notes missing is not one)
      if (out > 0.2 * total) continue;
      const double s = in - 1.5 * out + (bass == r ? 0.3 * total : 0) - 0.04 * total * c.n +
                       (present == c.n ? 0.05 * total : -0.1 * total);
      if (s > best) { best = s; *root = r; *quality = q; }
    }
  return best > -1e9;
}

// The parts' tones for voicing under a lead at li semitones over the root: the chord's own, a
// tension in the lead replacing what it stands for (9 for the root, 13 for the fifth, 11 on minor
// for the fifth); n parts. Empty: the lead is not one of them (a passing note).
std::vector<int> voicingTones(int q, int li, int n) {
  std::vector<int> t;
  switch (q) {
    case kQMaj: case kQ6:
      if (n >= 4) t = li == 11 ? std::vector<int>{0, 4, 7, 11} : std::vector<int>{0, 4, 7, 9};
      else t = li == 9 ? std::vector<int>{4, 7, 9} : li == 11 ? std::vector<int>{4, 7, 11} : std::vector<int>{0, 4, 7};
      break;
    case kQMaj7:
      // (the 6 for the 7 unless the lead is the 7 itself: no 7 against the root a second apart)
      t = li == 11 ? std::vector<int>{0, 4, 7, 11} : std::vector<int>{0, 4, 7, 9};
      if (n < 4) t = li == 11 ? std::vector<int>{4, 7, 11} : std::vector<int>{0, 4, 7};
      break;
    case kQDom7:
      t = n >= 4 ? std::vector<int>{0, 4, 7, 10} : std::vector<int>{4, 7, 10};
      if (n < 4 && li == 0) t = {0, 4, 10};
      break;
    case kQMin:
      if (n >= 4) t = li == 9 ? std::vector<int>{0, 3, 7, 9} : li == 11 ? std::vector<int>{0, 3, 7, 11} : std::vector<int>{0, 3, 7, 10};
      else t = {0, 3, 7};
      break;
    case kQMin7:
      t = n >= 4 ? std::vector<int>{0, 3, 7, 10} : std::vector<int>{3, 7, 10};
      if (n < 4 && li == 0) t = {0, 3, 10};
      break;
    // (three parts: the tone left out comes back when it is the lead)
    case kQMin6: t = n >= 4 ? std::vector<int>{0, 3, 7, 9} : li == 7 ? std::vector<int>{3, 7, 9} : std::vector<int>{0, 3, 9}; break;
    case kQHalfDim: t = n >= 4 ? std::vector<int>{0, 3, 6, 10} : li == 0 ? std::vector<int>{0, 3, 6} : std::vector<int>{3, 6, 10}; break;
    case kQDim7: case kQDim:
      t = n >= 4 ? std::vector<int>{0, 3, 6, 9} : li == 9 && q == kQDim7 ? std::vector<int>{3, 6, 9} : std::vector<int>{0, 3, 6};
      break;
    // (a plain sus4 in four parts: the 9 the fourth, no seventh the chord has not, unless the lead is it)
    case kQSus4: t = n < 4 ? std::vector<int>{0, 5, 7} : li == 10 ? std::vector<int>{0, 5, 7, 10} : std::vector<int>{0, 2, 5, 7}; break;
    case kQ7Sus4: t = n >= 4 ? std::vector<int>{0, 5, 7, 10} : li == 10 ? std::vector<int>{0, 5, 10} : std::vector<int>{0, 5, 7}; break;
    default: return {};
  }
  auto has = [&](int pc) { return std::find(t.begin(), t.end(), pc) != t.end(); };
  if (has(li)) return t;
  // Tensions: the 9 for the root (any chord but the diminished), the 13 for the fifth (major,
  // dominant), the 11 for the fifth on minor.
  auto swap = [&](int from, int to) {
    for (int& x : t)
      if (x == from) { x = to; return true; }
    return false;
  };
  const bool minor = q == kQMin || q == kQMin7 || q == kQMin6;
  if (li == 2 && q != kQDim7 && q != kQDim && q != kQHalfDim && (swap(0, 2) || (n < 4 && (swap(7, 2) || true)))) {
    if (!has(2)) t.push_back(2);
    return t;
  }
  if (li == 9 && (q == kQDom7 || q == kQMaj7) && swap(7, 9)) return t;
  if (li == 5 && minor && swap(7, 5)) return t;
  return {};
}

// Single source of truth for European/German orchestral seating and German instrument routing
// (strictly gated on mode == kBrassOrchestral so PJ_BRASS_SEATING=german never affects pop or big band).
bool orchestralEuroSeating(int mode) {
  if (mode != kBrassOrchestral) return false;
  static const bool kEuroSeat = knob("PJ_BRASS_EURO_SEAT", 1) > 0;
  if (!kEuroSeat) return false;
  const int s = brassSeatingAsked();
  if (s == kSeatUs) return false;
  if (s >= kSeatEuropean) return true;
  return pieceEra() >= 1 && pieceEra() <= 3 && !jazzPiece() && !popPiece();
}
bool orchestralGermanInstruments(int mode) {
  if (!orchestralEuroSeating(mode)) return false;
  static const bool kGermanInst = knob("PJ_BRASS_SECT_GERMAN", 1) > 0;
  if (!kGermanInst) return false;
  const int s = brassSeatingAsked();
  return s == kSeatGerman || (s == kSeatAuto && (pieceEra() == 2 || pieceEra() == 3));
}

}  // namespace

int brassLowLimit(int d) { return d >= 1 && d <= 11 ? kLowLimit[d] : 0; }

const BrassSeatDef* brassSeats(int mode, int* n) {
  if (mode == kBrassBigBand) { *n = int(sizeof kBigBandSeats / sizeof kBigBandSeats[0]); return kBigBandSeats; }
  if (mode == kBrassOrchestral) {
    if (orchestralEuroSeating(mode)) {
      *n = int(sizeof kOrchestralSeatsEuro / sizeof kOrchestralSeatsEuro[0]);
      return kOrchestralSeatsEuro;
    }
    *n = int(sizeof kOrchestralSeats / sizeof kOrchestralSeats[0]);
    return kOrchestralSeats;
  }
  *n = int(sizeof kPopSeats / sizeof kPopSeats[0]);
  return kPopSeats;
}

const char* brassModeName(int mode) {
  return mode == kBrassBigBand ? "big band" : mode == kBrassOrchestral ? "orchestral" : "pop";
}

bool parseBrassChord(const std::string& s, int* root, int* quality) {
  if (s.empty()) return false;
  static const int kL[7] = {9, 11, 0, 2, 4, 5, 7};  // A..G
  const char c = char(std::toupper(static_cast<unsigned char>(s[0])));
  if (c < 'A' || c > 'G') return false;
  int r = kL[c - 'A'];
  size_t i = 1;
  if (i < s.size() && (s[i] == '#' || s[i] == 'b')) { r += s[i] == '#' ? 1 : -1; ++i; }
  const std::string q = s.substr(i);
  for (int k = 0; k < kNumChords; ++k)
    if (q == kBrassChords[k].sym) { *root = (r + 12) % 12; *quality = k; return true; }
  return false;
}

std::string brassChordName(int root, int quality) {
  if (root < 0 || quality < 0) return "?";
  return std::string(kFlat[root]) + kBrassChords[quality].sym;
}

// ---- The voicer ----

BrassVoicer::BrassVoicer(int mode) : mode_(mode) { s_ = brassSeats(mode, &n_); }

// Monotone dealing of the keys (top down) over the seats (top down): every key at least one
// player, the spare ones doubling the lead, then the bottom (never an added octave, nor a low
// third), or resting; the lead seat on the top key when it reaches it. Least total cost: the
// comfort of each seat on its note, the motion from where it was, the trumpets on top and the low
// brass at the bottom. unison: per seat, may it play key 0 (a lone key: those at ease on it).
double BrassVoicer::deal(const std::vector<Key>& keys, const std::vector<int>& prev, const std::vector<bool>* unison,
                         std::vector<int>* out, std::vector<int>* srcOut) const {
  const int K = int(keys.size()), P = n_;
  constexpr double kInf = 1e18;
  out->assign(P, -1);
  if (srcOut) srcOut->assign(P, -1);
  if (K == 0) return 0;
  // dp[c][m]: c keys covered, m players on key c - 1 so far. At most `cap` players a key (the
  // lead one more): a chord's notes are shared out, not all spares on the lead.
  const int cap = (P + K - 1) / K;
  auto capOf = [&](int j) { return cap + (j == 0 ? 1 : 0); };
  const int M = P + 1;
  std::vector<double> dp((K + 1) * M, kInf), nd((K + 1) * M);
  std::vector<std::vector<int>> from(P, std::vector<int>((K + 1) * M, -1));  // the state it came from
  std::vector<std::vector<int>> choice(P, std::vector<int>((K + 1) * M, -9));  // -1 rest, 0 double, 1 next
  dp[0] = 0;
  const int bottom = keys[K - 1].k;
  auto playCost = [&](int s, int j) {
    const BrassSeatDef& d = s_[s];
    const int k = keys[j].k;
    if (k < d.lo || k > d.hi) return kInf;
    if (unison && j == 0 && !(*unison)[s]) return kInf;
    if (d.kind == kBrTuba && (j != K - 1 || k > 53)) return kInf;     // (the tuba: the bottom, low down)
    if (keys[j].octave && d.kind == kBrTrumpet) return kInf;          // (an octave under the lead: the low brass)
    double c = 1.5 * (std::max(0, d.easyLo - k) + std::max(0, k - d.easyHi));
    // (the motion: from where it was, beyond the nearest key it could have taken; whether it
    // plays at all is not the motion's to decide)
    if (s < int(prev.size()) && prev[s] >= 0) {
      int near = 1000;
      for (const Key& q : keys) near = std::min(near, std::abs(q.k - prev[s]));
      c += 0.15 * (std::abs(k - prev[s]) - near);
    }
    if (K >= 2 && !(K == 2 && keys[1].octave)) {  // (the trumpets on top, the horns in the middle, the low brass under)
      const double rel = double(j) / (K - 1);
      const double target = d.kind == kBrTrumpet ? 0 : d.kind == kBrHorn ? 0.45 : d.kind == kBrTrombone ? 0.85 : 1.0;
      c += (mode_ == kBrassOrchestral ? 0.8 : 0.3) * std::fabs(rel - target);
    }
    return c;
  };
  auto restCost = [&](int s) {
    const BrassSeatDef& d = s_[s];
    if (d.kind == kBrTuba) return bottom <= 50 ? 1.5 : 0.0;
    if (std::strcmp(d.label, "tb4") == 0) return bottom <= 55 ? 1.0 : 0.3;  // (the bass trombone)
    return mode_ == kBrassOrchestral ? 0.8 : 1.0;
  };
  // (doubling: the lead first (and its octave), then the bottom; an inner note in pairs in the
  // orchestra's horns)
  auto dupCost = [&](int j) {
    double c = j == 0 || keys[j].octave ? 0.2 : j == K - 1 ? 0.5 : mode_ == kBrassOrchestral ? 0.35 : 1.0;
    if (keys[j].lowThird) c += 3;
    if (keys[j].added && !keys[j].octave) c += 0.3;
    return c;
  };
  for (int s = 0; s < P; ++s) {
    std::fill(nd.begin(), nd.end(), kInf);
    // (the lead seat takes the top key if it reaches it)
    const bool leadSeat = s == 0 && playCost(0, 0) < kInf;
    for (int c = 0; c <= K; ++c)
      for (int m = 0; m < M; ++m) {
        const double v = dp[c * M + m];
        if (v >= kInf) continue;
        auto put = [&](int c2, int m2, double x, int ch) {
          if (x < nd[c2 * M + m2]) { nd[c2 * M + m2] = x; choice[s][c2 * M + m2] = ch; from[s][c2 * M + m2] = c * M + m; }
        };
        if (!leadSeat) {
          put(c, m, v + restCost(s), -1);
          if (c >= 1 && m < capOf(c - 1)) {
            const double pc = playCost(s, c - 1);
            if (pc < kInf) put(c, m + 1, v + pc + dupCost(c - 1), 0);
          }
        }
        if (c < K && (!leadSeat || c == 0)) {
          const double pc = playCost(s, c);
          if (pc < kInf) put(c + 1, 1, v + pc, 1);
        }
      }
    dp.swap(nd);
  }
  int end = -1;
  for (int m = 0; m < M; ++m)
    if (dp[K * M + m] < kInf && (end < 0 || dp[K * M + m] < dp[end])) end = K * M + m;
  if (end < 0) return kInf;
  const double total = dp[end];
  for (int s = P - 1, st = end; s >= 0; --s) {
    const int ch = choice[s][st];
    if (ch != -1) {
      (*out)[s] = keys[st / M - 1].k;
      if (srcOut) (*srcOut)[s] = keys[st / M - 1].src;
    }
    st = from[s][st];
  }
  return total;
}

// A sparse onset voiced under its lead (and the other given key, if a dyad): the candidates of
// the mode, each dealt; the cheapest that keeps every practical rule.
bool BrassVoicer::harmonise(int lead, int leadSrc, int other, int otherSrc, const BrassHint& h, const std::vector<int>& prev,
                            std::vector<int>* out, std::vector<int>* srcOut, std::string* how) const {
  if (h.root < 0 || h.quality < 0 || mode_ == kBrassOrchestral) return false;
  const int n = mode_ == kBrassBigBand ? 4 : 3;
  const int li = pcOf(lead - h.root);
  const std::vector<int> tones = voicingTones(h.quality, li, n);
  if (tones.empty()) return false;
  // Close position: the chord's tones under the lead, each once, within the octave.
  std::vector<int> close{lead};
  for (int p = lead - 1; p > lead - 12 && int(close.size()) < n; --p) {
    const int pc = pcOf(p - h.root);
    if (pc == li) continue;
    if (std::find(tones.begin(), tones.end(), pc) == tones.end()) continue;
    bool dup = false;
    for (int q : close) dup |= pcOf(q - h.root) == pc;
    if (!dup) close.push_back(p);
  }
  if (int(close.size()) < n) return false;
  std::vector<int> drop2 = close;
  drop2[1] -= 12;
  std::vector<int> drop24 = drop2;
  if (n >= 4) drop24[3] -= 12;
  const int third = h.quality >= 0 && thirdOf(h.quality) >= 0 ? (h.root + thirdOf(h.quality)) % 12 : -1;
  struct Cand { std::vector<int> v; std::string name; double cost; };
  std::vector<Cand> cands;
  auto down = [](std::vector<int> v) { for (int& x : v) x -= 12; return v; };
  auto join = [](std::vector<int> a, const std::vector<int>& b) { a.insert(a.end(), b.begin(), b.end()); return a; };
  if (mode_ == kBrassBigBand) {
    const double pc = lead >= 74 ? 0 : 0.8, pd = lead >= 74 ? 0.6 : 0;
    cands.push_back({join(close, down(close)), "4-way close, the trombones 8vb", pc});
    cands.push_back({join(drop2, down(drop2)), "drop-2, the trombones 8vb", pd});
    cands.push_back({join(close, down(drop2)), "4-way close, the trombones drop-2 8vb", pc + 0.3});
    cands.push_back({join(drop24, down(drop24)), "drop-2-4, the trombones 8vb", pd + 0.5});
    cands.push_back({join(close, {lead - 12}), "4-way close, the lead 8vb", pc + 1.0});
    cands.push_back({join(drop2, {lead - 12}), "drop-2, the lead 8vb", pd + 1.0});
    // (the trombones on the inner parts 8vb, the lead not doubled: where its octave would rub)
    const std::vector<int> inner(close.begin() + 1, close.end()), innerD(drop2.begin() + 1, drop2.end());
    cands.push_back({join(close, down(inner)), "4-way close, the trombones on the inner parts 8vb", pc + 0.6});
    cands.push_back({join(drop2, down(innerD)), "drop-2, the trombones on the inner parts 8vb", pd + 0.6});
    cands.push_back({close, "4-way close, no doubling", pc + 1.4});
    cands.push_back({drop2, "drop-2, no doubling", pd + 1.4});
  } else {
    const double pc = 0, pd = lead >= 76 ? 0.2 : 0.6;
    cands.push_back({join(close, {lead - 12}), "3-part close, the lead 8vb", pc});
    cands.push_back({join(drop2, {lead - 12}), "drop-2, the lead 8vb", pd});
    cands.push_back({close, "3-part close", pc + 0.4});
    cands.push_back({drop2, "drop-2", pd + 0.4});
  }
  double best = 1e17;
  for (Cand& c : cands) {
    std::vector<int> v = c.v;
    std::sort(v.begin(), v.end(), std::greater<int>());
    v.erase(std::unique(v.begin(), v.end()), v.end());
    if (v[0] != lead) continue;
    if (other >= 0 && std::find(v.begin(), v.end(), other) == v.end()) continue;
    if (!lowLimitsOk(v)) continue;
    // (no minor second or ninth between any two voices: a voicing, not a cluster)
    bool bad = false;
    for (size_t i = 0; i < v.size(); ++i)
      for (size_t j = i + 1; j < v.size(); ++j) bad |= v[i] - v[j] == 1 || v[i] - v[j] == 13;
    if (bad) continue;
    std::vector<Key> keys;
    int thirds = 0, lowThird = 0;
    for (int k : v) {
      const bool isThird = third >= 0 && pcOf(k) == third;
      thirds += isThird;
      lowThird += isThird && k < 60;
      const int ksrc = k == lead ? leadSrc : k == other ? otherSrc : -1;
      keys.push_back({k, ksrc < 0, false, k == lead - 12, ksrc});
    }
    double cost = c.cost + (thirds > 1 && lowThird ? 3 : 0);
    std::vector<int> o, so;
    const double d = deal(keys, prev, nullptr, &o, srcOut ? &so : nullptr);
    if (d >= 1e17) continue;
    cost += d;
    if (cost < best) {
      best = cost;
      *out = o;
      if (srcOut) *srcOut = so;
      if (how) *how = c.name;
    }
  }
  return best < 1e17;
}

std::vector<int> BrassVoicer::voice(const std::vector<int>& keysIn, const BrassHint& h, const std::vector<int>& prev,
                                    std::string* how, std::vector<int>* srcOut) const {
  std::vector<int> origKs = keysIn;
  std::sort(origKs.begin(), origKs.end(), std::greater<int>());
  origKs.erase(std::unique(origKs.begin(), origKs.end()), origKs.end());
  std::vector<int> out(n_, -1);
  if (srcOut) srcOut->assign(n_, -1);
  if (origKs.empty()) {
    if (how) *how = "rest";
    return out;
  }
  auto lostSuffix = [&](const std::vector<int>& o) {
    std::string lost;
    for (int k : origKs) {
      if (std::find(o.begin(), o.end(), k) != o.end()) continue;
      int at = -1;
      for (int x : o)
        if (x >= 0 && pcOf(x) == pcOf(k) && (at < 0 || std::abs(x - k) < std::abs(at - k))) at = x;
      lost += ", " + noteStr(k) + (at >= 0 ? " at " + noteStr(at) : " left out");
    }
    return lost;
  };
  int lo = 127, hi = 0;
  for (int i = 0; i < n_; ++i) { lo = std::min(lo, s_[i].lo); hi = std::max(hi, s_[i].hi); }
  // (a key beyond every seat: into the section's range by octaves, preserving its originating input key)
  struct Folded { int k, src; };
  std::vector<Folded> fk;
  fk.reserve(origKs.size());
  for (int orig : origKs) {
    int k = orig;
    while (k > hi) k -= 12;
    while (k < lo) k += 12;
    fk.push_back({k, orig});
  }
  // Prefer an exact in-range key over an octave-folded duplicate on the same folded pitch.
  std::sort(fk.begin(), fk.end(), [](const Folded& a, const Folded& b) {
    if (a.k != b.k) return a.k > b.k;
    return std::abs(a.src - a.k) < std::abs(b.src - b.k);
  });
  fk.erase(std::unique(fk.begin(), fk.end(), [](const Folded& a, const Folded& b) { return a.k == b.k; }), fk.end());
  std::vector<int> ks;
  ks.reserve(fk.size());
  for (const Folded& f : fk) ks.push_back(f.k);
  const int lead = fk[0].k, leadSrc = fk[0].src;
  // The third of the harmony (the song's, or the keys' own): not doubled low down.
  int root = h.root, quality = h.quality;
  if (root < 0 && ks.size() >= 3) {
    double w[12] = {};
    for (int k : ks) w[pcOf(k)] += 1;
    if (!recognise(w, pcOf(ks.back()), &root, &quality)) root = quality = -1;
  }
  const int third = root >= 0 && quality >= 0 && thirdOf(quality) >= 0 ? (root + thirdOf(quality)) % 12 : -1;
  const bool octaveDyad = ks.size() == 2 && (ks[0] - ks[1]) % 12 == 0;
  // A sparse onset the song lets us voice.
  if (h.harmonise && (ks.size() == 1 || (ks.size() == 2 && !octaveDyad))) {
    std::string hw;
    std::vector<int> so;
    if (harmonise(lead, leadSrc, ks.size() == 2 ? fk[1].k : -1, ks.size() == 2 ? fk[1].src : -1, h, prev, &out,
                  srcOut ? &so : nullptr, &hw)) {
      if (how) *how = hw + lostSuffix(out);
      if (srcOut) *srcOut = so;
      return compact(out, srcOut);
    }
    // A passing note between voiced ones (big band): the whole voicing moves with the lead
    // (planing), if it was voiced a step away.
    int pl = -1, distinct = 0;
    std::vector<int> pv;
    for (int p : prev)
      if (p >= 0) { pl = std::max(pl, p); if (std::find(pv.begin(), pv.end(), p) == pv.end()) pv.push_back(p); }
    distinct = int(pv.size());
    if (mode_ == kBrassBigBand && ks.size() == 1 && distinct >= 4 && pl >= 0 && std::abs(lead - pl) <= 2 && lead != pl &&
        h.len >= 0 && h.len < 0.4) {
      std::vector<Key> keys;
      for (int p : pv) keys.push_back({p + lead - pl, p != pl, false, false, p == pl ? leadSrc : -1});
      std::sort(keys.begin(), keys.end(), [](const Key& a, const Key& b) { return a.k > b.k; });
      std::vector<int> v;
      for (const Key& k : keys) v.push_back(k.k);
      std::vector<int> o, so;
      if (lowLimitsOk(v) && deal(keys, prev, nullptr, &o, srcOut ? &so : nullptr) < 1e17) {
        if (how) *how = "planed (a passing note)" + lostSuffix(o);
        if (srcOut) *srcOut = so;
        return compact(o, srcOut);
      }
    }
  }
  std::vector<Key> keys;
  for (const Folded& f : fk) keys.push_back({f.k, false, third >= 0 && pcOf(f.k) == third && f.k < 60, false, f.src});
  static const bool kOctave = knob("PJ_BRASS_OCTAVE", 1) > 0;
  std::string what = keys.size() == 1 ? "unison" : octaveDyad ? "octaves" : "dealt";
  // Big band: a close chord of two to four keys in the trumpets, the trombones on it an octave
  // down (the section's own doubling), where that is no mud.
  if (mode_ == kBrassBigBand && kOctave && h.octaves && !octaveDyad && keys.size() >= 2 && keys.size() <= 4 &&
      ks.front() - ks.back() <= 12 && ks.back() - 12 >= 45) {
    std::vector<int> all = ks;
    for (int k : ks) all.push_back(k - 12);
    if (lowLimitsOk(all)) {
      for (int k : ks) keys.push_back({k - 12, true, third >= 0 && pcOf(k) == third && k - 12 < 60, true, -1});
      what = "dealt, the trombones 8vb";
    }
  }
  // A lone key: a unison of those at ease on it; in a line, the trombones (or horns) an octave
  // under a lead at G4 or above (research 5.1).
  std::vector<bool> uni(n_, true);
  if (keys.size() == 1) {
    const int k = lead;
    // (a line going on keeps its players: one on it stays until the line is PJ_BRASS_LINEKEEP semitones past its
    // part of the register, one off it joins only that far inside; measured 2026-12-11, a line over C4 D4 Eb4 took
    // the trumpets in and the trombones out by half steps, the section's level jumping 5-10 dB between them; 0: as
    // before)
    static const int kKeep = int(knob("PJ_BRASS_LINEKEEP", 3));
    bool going = false;
    for (int s = 0; s < n_ && s < int(prev.size()); ++s) going |= prev[s] >= 0;
    going &= h.line;
    bool any = false;
    for (int s = 0; s < n_; ++s) {
      const BrassSeatDef& d = s_[s];
      int lo = 0, hi = 127;
      if (mode_ == kBrassOrchestral) {
        if (d.kind == kBrTrumpet) lo = 62;
        else if (d.kind == kBrHorn) lo = 48, hi = 74;
        else if (d.kind == kBrTrombone) hi = 62;
        else hi = 50;
      } else {
        if (d.kind == kBrTrumpet) lo = 60;
        else hi = std::strcmp(d.label, "tb4") == 0 ? 62 : 70;
      }
      const int m = !going ? 0 : s < int(prev.size()) && prev[s] >= 0 ? -kKeep : kKeep;
      const bool on = k >= (lo > 0 ? lo + m : 0) && k <= (hi < 127 ? hi - m : 127);
      uni[s] = on && k >= d.lo && k <= d.hi;
      any |= uni[s];
    }
    if (!any) std::fill(uni.begin(), uni.end(), true);
    if (kOctave && h.line && h.octaves && lead >= 67 && lead - 12 >= 52) {
      keys.push_back({lead - 12, true, false, true, -1});
      for (int s = 0; s < n_; ++s)  // (the low brass all on the octave)
        if (s_[s].kind == kBrTrombone || (s_[s].kind == kBrHorn && lead > 72)) uni[s] = false;
      what = "unison, the low brass 8vb";
    }
  }
  std::vector<int> o, so;
  std::vector<int>* const sp = srcOut ? &so : nullptr;
  double c = int(keys.size()) <= n_
                 ? deal(keys, prev, keys.size() == 1 || (keys.size() == 2 && keys[1].octave) ? &uni : nullptr, &o, sp)
                 : 1e18;
  if (c >= 1e17 && keys.size() == 2 && keys[1].octave) {  // (no one for the octave: the unison alone)
    keys.pop_back();
    what = "unison";
    c = deal(keys, prev, &uni, &o, sp);
  }
  if (c >= 1e17 && int(keys.size()) <= n_) c = deal(keys, prev, nullptr, &o, sp);
  // (too many keys for the seats or for a register: inner keys go, an octave's duplicate first, then smallest upper gap)
  while (c >= 1e17 && keys.size() > 2) {
    int drop = -1;
    for (int j = int(keys.size()) - 2; j >= 1 && drop < 0; --j)
      for (int i = 0; i < int(keys.size()); ++i)
        if (i != j && pcOf(keys[i].k) == pcOf(keys[j].k)) { drop = j; break; }
    if (drop < 0) {
      int gap = 1000;
      for (int j = 1; j + 1 < int(keys.size()); ++j)
        if (keys[j - 1].k - keys[j].k < gap) { gap = keys[j - 1].k - keys[j].k; drop = j; }
    }
    keys.erase(keys.begin() + drop);
    if (int(keys.size()) <= n_) c = deal(keys, prev, nullptr, &o, sp);
  }
  if (c >= 1e17) {
    // (nobody reaches a key: each to the nearest seat that does, by octaves)
    for (Key& k : keys) {
      int best = k.k, bd = 1000;
      for (int s = 0; s < n_; ++s)
        for (int o2 = -24; o2 <= 24; o2 += 12)
          if (k.k + o2 >= s_[s].lo && k.k + o2 <= s_[s].hi && std::abs(o2) < bd) { bd = std::abs(o2); best = k.k + o2; }
      k.k = best;
    }
    std::sort(keys.begin(), keys.end(), [](const Key& a, const Key& b) { return a.k > b.k; });
    c = deal(keys, prev, nullptr, &o, sp);
    // (two keys only one seat reaches, e.g., E1 & B1 in tuba alone or Bb5 & Ab5 in tp1 alone:
    // try moving the upper one up 1-2 octaves, or symmetrically the lower one down 1-2 octaves)
    for (int up = 12; c >= 1e17 && keys.size() == 2 && up <= 24; up += 12) {
      std::vector<Key> t = keys;
      t[0].k += up;
      if ((c = deal(t, prev, nullptr, &o, sp)) < 1e17) keys = t;
    }
    for (int down = 12; c >= 1e17 && keys.size() == 2 && down <= 24; down += 12) {
      std::vector<Key> t = keys;
      t[1].k -= down;
      if ((c = deal(t, prev, nullptr, &o, sp)) < 1e17) keys = t;
    }
    if (c >= 1e17 && keys.size() > 1) {
      keys.resize(1);
      c = deal(keys, prev, nullptr, &o, sp);
    }
  }
  if (how) *how = what + lostSuffix(o);
  if (srcOut) *srcOut = so;
  return compact(o, srcOut);
}

// Within each instrument's row the notes from its first seat down, the resting seats last (two
// seats on one note are the same to the listener; the row reads as an arranger writes it).
std::vector<int> BrassVoicer::compact(std::vector<int> o, std::vector<int>* srcOut) const {
  for (int a = 0; a < n_;) {
    int b = a;
    while (b < n_ && s_[b].kind == s_[a].kind) ++b;
    std::vector<std::pair<int, int>> v;
    for (int i = a; i < b; ++i)
      if (o[i] >= 0) v.push_back({o[i], srcOut ? (*srcOut)[i] : -1});
    std::sort(v.begin(), v.end(), [](const auto& x, const auto& y) { return x.first > y.first; });
    // (not if a note would leave its seat's range: the bass trombone's low notes stay its own)
    bool fits = true;
    for (int i = a; i < b && i - a < int(v.size()); ++i) fits &= v[i - a].first >= s_[i].lo && v[i - a].first <= s_[i].hi;
    if (fits)
      for (int i = a; i < b; ++i) {
        o[i] = i - a < int(v.size()) ? v[i - a].first : -1;
        if (srcOut) (*srcOut)[i] = i - a < int(v.size()) ? v[i - a].second : -1;
      }
    a = b;
  }
  return o;
}

const BrassHint* BrassPlan::find(int key, double on) const {
  const std::pair<int, long long> q{key, std::llround(on * 1e6)};
  auto it = std::lower_bound(hints.begin(), hints.end(), q, [](const auto& a, const std::pair<int, long long>& b) { return a.first < b; });
  // (within a millisecond: the times are the same events')
  for (auto j = it; j != hints.end() && j->first.first == key && j->first.second <= q.second + 1000; ++j)
    if (std::llabs(j->first.second - q.second) <= 1000) return &j->second;
  if (it != hints.begin()) {
    auto j = std::prev(it);
    if (j->first.first == key && std::llabs(j->first.second - q.second) <= 1000) return &j->second;
  }
  return nullptr;
}

// ---- The plan: the part and the song read once (research 4.3) ----

// Where another part plays something of its own (from, to; quarter notes): the phrases of the parts that play one note at
// a time, three notes or more with under 1.5 quarters of rest between them. Not a phrase that goes with the section: half
// its notes or more struck together with the brass, or with two other such parts (a saxophone section). Nor a riff: half its
// notes or more the same key as so many quarters (1 .. 8) before.
static std::vector<std::pair<double, double>> soloPhrases(const std::vector<const BrassNoteIn*>& own, const std::vector<const BrassNoteIn*>& others, int div) {
  std::vector<std::pair<double, double>> out;
  std::map<int, std::vector<const BrassNoteIn*>> by;
  double t0 = 1e18, t1 = -1e18;
  long k0 = 0, k1 = 0;
  for (const auto* list : {&own, &others})
    for (const BrassNoteIn* n : *list) {
      if (n->on < t0) t0 = n->on, k0 = n->tick;
      if (n->on > t1) t1 = n->on, k1 = n->tick;
    }
  if (div <= 0 || k1 <= k0 || t1 <= t0) return out;
  const double perSec = double(k1 - k0) / div / (t1 - t0);  // (quarters a second, over the piece: for the notes' lengths)
  for (const BrassNoteIn* n : others) {
    const int p = n->prog;
    if (n->ch == 9 || (p >= 32 && p <= 39) || (p >= 47 && p <= 51) || p == 55 || p == 58 || (p >= 61 && p <= 63) || p >= 88) continue;
    by[n->ch].push_back(n);
  }
  auto near = [&](const std::vector<long>& v, long k) {
    auto it = std::lower_bound(v.begin(), v.end(), k - div / 12);
    return it != v.end() && *it <= k + div / 12;
  };
  std::vector<long> brass;
  for (const BrassNoteIn* n : own) brass.push_back(n->tick);
  std::sort(brass.begin(), brass.end());
  std::map<int, std::vector<long>> lines;
  for (auto& [ch, v] : by) {
    std::sort(v.begin(), v.end(), [](const BrassNoteIn* a, const BrassNoteIn* b) { return a->tick < b->tick; });
    size_t chord = 0;
    for (size_t i = 1; i < v.size(); ++i) chord += v[i]->tick - v[i - 1]->tick < div / 12;
    if (10 * chord < v.size())
      for (const BrassNoteIn* n : v) lines[ch].push_back(n->tick);
  }
  for (const auto& [ch, ticks] : lines) {
    const auto& v = by[ch];
    for (size_t i = 0; i < v.size();) {
      size_t j = i, with = 0;
      double end = 0;
      for (;; ++j) {
        const double at = double(v[j]->tick) / div;
        end = std::max(end, at + (v[j]->off - v[j]->on) * perSec);
        int others2 = 0;
        for (const auto& [c2, t2] : lines) others2 += c2 != ch && near(t2, v[j]->tick);
        with += near(brass, v[j]->tick) || others2 >= 2;
        if (j + 1 >= v.size() || double(v[j + 1]->tick) / div >= end + 1.5) break;
      }
      size_t riff = 0;
      for (int q = 1; q <= 8; ++q) {
        size_t same = 0;
        for (size_t a = i, b = i; b <= j; ++b) {
          while (v[a]->tick < v[b]->tick - long(q) * div - div / 12) ++a;
          for (size_t c = a; c < b && v[c]->tick <= v[b]->tick - long(q) * div + div / 12; ++c)
            if (v[c]->key == v[b]->key) { ++same; break; }
        }
        riff = std::max(riff, same);
      }
      if (j - i + 1 >= 3 && 2 * with < j - i + 1 && 2 * riff < j - i + 1) out.push_back({double(v[i]->tick) / div, end});
      i = j + 1;
    }
  }
  return out;
}

BrassPlan planBrassSection(const std::vector<BrassNoteIn>& notes, int div, int style) {
  BrassPlan P;
  std::vector<const BrassNoteIn*> own, others;
  for (const BrassNoteIn& n : notes) (n.self ? own : others).push_back(&n);
  if (own.empty()) return P;
  std::sort(own.begin(), own.end(), [](const BrassNoteIn* a, const BrassNoteIn* b) { return a->on < b->on; });
  // The onsets: notes within 30 ms of the first.
  std::vector<std::vector<const BrassNoteIn*>> groups;
  for (const BrassNoteIn* n : own) {
    if (groups.empty() || n->on - groups.back()[0]->on > 0.030) groups.emplace_back();
    groups.back().push_back(n);
  }
  std::vector<double> durs, lows;
  for (const BrassNoteIn* n : own) { durs.push_back(n->off - n->on); lows.push_back(n->key); }
  std::sort(durs.begin(), durs.end());
  std::sort(lows.begin(), lows.end());
  const double med = durs[durs.size() / 2], low2 = lows[size_t(0.02 * (lows.size() - 1))];
  int g1 = 0, g3 = 0, g45 = 0, oct = 0, wide = 0, multi = 0, sparse = 0;
  for (auto& g : groups) {
    std::vector<int> k;
    for (auto* n : g) k.push_back(n->key);
    std::sort(k.begin(), k.end());
    k.erase(std::unique(k.begin(), k.end()), k.end());
    g1 += k.size() == 1;
    g3 += k.size() >= 3;
    g45 += k.size() >= 4 && k.size() <= 5;
    if (k.size() == 2 && (k[1] - k[0]) % 12 == 0) ++oct;
    if (k.size() >= 2) { ++multi; wide += k.back() - k.front() > 12; }
    sparse += k.size() == 1 || (k.size() == 2 && (k[1] - k[0]) % 12 != 0);
  }
  const double G = double(groups.size());
  // The band around it.
  bool sax = false, piano = false, abass = false, ebass = false, strings = false, timpani = false, drums = false, guitar = false;
  for (const BrassNoteIn* n : others) {
    const int p = n->prog;
    if (n->ch == 9) { drums = true; continue; }
    sax |= p >= 64 && p <= 67;
    piano |= p <= 7;
    abass |= p == 32;
    ebass |= p >= 33 && p <= 39;
    strings |= (p >= 40 && p <= 45) || (p >= 48 && p <= 51);
    timpani |= p == 47;
    guitar |= p >= 24 && p <= 31;
  }
  // Swing: the off-beat eighths on the triplet's third, not half-way.
  int at50 = 0, at67 = 0;
  for (const BrassNoteIn& n : notes) {
    if (div <= 0) break;
    const double ph = double(n.tick % div) / div;
    at50 += std::fabs(ph - 0.5) < 0.04;
    at67 += std::fabs(ph - 0.667) < 0.04;
  }
  const bool swing = at67 > 12 && at67 > 1.5 * at50;
  // Which section (research 4.3, its table).
  double orch = 0, big = 0, pop = 1.5;
  if (style == Direction::kBaroque || style == Direction::kClassical || style == Direction::kRomantic) orch += 3;
  if (med > 0.4) orch += 1;
  if (multi > 0 && wide > 0.3 * multi) orch += 1;
  if (low2 < 45) orch += 1;
  if (strings || timpani) orch += 1;
  if (drums) orch -= 1.5;
  if (ebass || guitar) orch -= 1;
  if (g45 > 0.4 * G) big += 3;
  else if (g3 > 0.4 * G) big += 1;
  if (sax) big += 1;
  if (piano && abass) big += 1;
  if (swing) big += 1.5;
  if (ebass || guitar) big -= 0.5;
  if (drums) pop += 0.5;
  if (ebass || guitar) pop += 0.5;
  if (med < 0.25) pop += 1;
  P.mode = orch > pop && orch >= big ? kBrassOrchestral : big > pop ? kBrassBigBand : kBrassPop;
  if (brassModeAsked() >= 0) P.mode = brassModeAsked();
  // Its own octaves written: then none are added.
  P.octaves = oct < 0.15 * G;
  // The harmony under each onset: the other channels' notes sounding over it (weighted by how
  // long, the lowest note as the bass), as a chord if one is clear.
  std::vector<const BrassNoteIn*> oth;
  for (const BrassNoteIn* n : others)
    if (n->ch != 9) oth.push_back(n);
  std::sort(oth.begin(), oth.end(), [](const BrassNoteIn* a, const BrassNoteIn* b) { return a->on < b->on; });
  double maxLen = 0;
  for (const BrassNoteIn* n : oth) maxLen = std::max(maxLen, n->off - n->on);
  struct G2 { int root = -1, q = -1; bool known = false; };
  std::vector<G2> harm(groups.size());
  double known = 0, fit = 0, sparseLen = 0;
  for (size_t gi = 0; gi < groups.size(); ++gi) {
    const BrassNoteIn* lead = groups[gi][0];
    double len = 0;
    for (auto* n : groups[gi]) {
      if (n->key > lead->key) lead = n;
      len = std::max(len, n->off - n->on);
    }
    const double t0 = lead->on, t1 = lead->on + std::max(0.12, std::min(len, 0.6));
    // (what sounded over the onset; failing a clear chord there, also at half weight what sounded
    // in the half second before it: a comping piano's chord still holds after its keys are up)
    auto first = std::lower_bound(oth.begin(), oth.end(), t0 - 0.5 - maxLen, [](const BrassNoteIn* a, double t) { return a->on < t; });
    G2& h = harm[gi];
    for (int pass = 0; pass < 2 && !h.known; ++pass) {
      double w[12] = {};
      int bass = -1, bassKey = 999;
      for (auto it = first; it != oth.end() && (*it)->on < t1; ++it) {
        const BrassNoteIn* n = *it;
        double ov = std::max(0.0, std::min(t1, n->off) - std::max(t0 - 0.02, n->on));
        if (pass) ov += 0.5 * std::max(0.0, std::min(t0 - 0.02, n->off) - std::max(t0 - 0.5, n->on));
        if (ov <= 0) continue;
        w[pcOf(n->key)] += ov * n->vel / 100.0;
        if (n->key < bassKey) { bassKey = n->key; bass = pcOf(n->key); }
      }
      if (bass >= 0) w[bass] *= 1.5;
      h.known = recognise(w, bass, &h.root, &h.q);
    }
    std::vector<int> k;
    for (auto* n : groups[gi]) k.push_back(n->key);
    std::sort(k.begin(), k.end());
    k.erase(std::unique(k.begin(), k.end()), k.end());
    const bool sp = k.size() == 1 || (k.size() == 2 && (k[1] - k[0]) % 12 != 0);
    if (!sp) continue;
    sparseLen += len;
    if (!h.known) continue;
    known += len;
    if (!voicingTones(h.q, pcOf(lead->key - h.root), 4).empty()) fit += len;
  }
  // Voiced only where the part supports it: mostly sparse, the song's chords clear under most of
  // it, and the line on their notes (a blues line's flat third over a major chord is not).
  static const double kHarm = knob("PJ_BRASS_HARMONISE", 1);
  P.harmonise = kHarm > 0 && P.mode != kBrassOrchestral && G >= 8 && sparse >= 0.7 * G && sparseLen > 0 &&
                known >= 0.6 * sparseLen && fit >= 0.75 * known;
  if (kHarm >= 2 && P.mode != kBrassOrchestral) P.harmonise = true;
  const bool lines = g1 >= 0.5 * G;
  // Under a solo a big band's brass plays backgrounds, and shouts between its phrases, or where the tune is its own (the
  // owner, 2026-12-29). PJ_BRASS_UNDER_SOLO=0: as written.
  static const bool kUnder = knob("PJ_BRASS_UNDER_SOLO", 1) > 0;
  std::vector<std::pair<double, double>> solos;
  if (kUnder && P.mode == kBrassBigBand) solos = soloPhrases(own, others, div);
  const double quarters = groups.size() > 1 && groups.back()[0]->on > groups[0][0]->on && div > 0
                              ? double(groups.back()[0]->tick - groups[0][0]->tick) / div / (groups.back()[0]->on - groups[0][0]->on) : 2.0;
  // (a phrase that sounds where the note begins, or over a quarter of it)
  auto under = [&](const BrassNoteIn* n) {
    const double a = double(n->tick) / std::max(1, div), len = std::max(0.1, (n->off - n->on) * quarters);
    for (const auto& [s, e] : solos)
      if ((a >= s && a < e) || std::min(e, a + len) - std::max(s, a) > 0.25 * len) return true;
    return false;
  };
  int backed = 0;
  for (size_t gi = 0; gi < groups.size(); ++gi) {
    const bool solo = std::any_of(groups[gi].begin(), groups[gi].end(), under);
    backed += solo;
    bool shout = false;
    double off = 0;
    for (const BrassNoteIn* n : groups[gi]) shout |= n->shout, off = std::max(off, n->off);
    if (P.mode == kBrassBigBand && !solo && shout) P.shouts.push_back({groups[gi][0]->on, off});
    for (const BrassNoteIn* n : groups[gi]) {
      BrassHint h;
      h.root = harm[gi].known ? harm[gi].root : -1;
      h.quality = harm[gi].known ? harm[gi].q : -1;
      h.len = n->off - n->on;
      h.solo = solo;
      h.line = lines && groups[gi].size() == 1;
      h.octaves = P.octaves;
      h.harmonise = P.harmonise && harm[gi].known && (P.mode == kBrassBigBand ? h.len >= 0.08 : h.len >= 0.3);
      P.hints.push_back({{n->key, std::llround(n->on * 1e6)}, h});
    }
  }
  std::sort(P.hints.begin(), P.hints.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
  char b[512];
  std::snprintf(b, sizeof b,
                "the brass section: %s%s (%d onsets: %.0f %% single, %.0f %% of 3+ keys; median note %.2f s; %s%s%s%s); %s%s",
                brassModeName(P.mode), brassModeAsked() >= 0 ? ", by PJ_BRASS_MODE" : "", int(G), 100 * g1 / G, 100 * g3 / G, med, swing ? "swung, " : "",
                sax ? "saxes, " : "", strings || timpani ? "strings, " : "", drums ? "drums" : "no drums",
                P.harmonise ? "sparse onsets voiced under the song's chords" : "the keys as written",
                P.octaves ? "" : " (its own octaves: none added)");
  P.summary = b;
  if (backed > 0) P.summary += "; " + std::to_string(backed) + " onsets under a solo: not shouted";
  return P;
}

// ---- -brassvoice ----

int brassVoiceDemo(const std::string& spec) {
  int mode = kBrassPop;
  std::vector<int> prev;
  std::stringstream all(spec);
  std::string step;
  int stepsRun = 0;
  while (std::getline(all, step, ';')) {
    std::istringstream is(step);
    std::string w;
    BrassHint h;
    std::vector<int> keys;
    bool any = false, hadStepHint = false;
    while (is >> w) {
      if (w == "mode") {
        std::string arg;
        if (!(is >> arg)) { std::fprintf(stderr, "-brassvoice: mode expects pop, bigband or orchestral\n"); return 1; }
        if (arg != "pop" && arg != "bigband" && arg != "orchestral") { std::fprintf(stderr, "-brassvoice: mode pop, bigband or orchestral, not %s\n", arg.c_str()); return 1; }
        const int m = arg == "bigband" ? kBrassBigBand : arg == "orchestral" ? kBrassOrchestral : kBrassPop;
        if (m != mode) prev.clear();
        mode = m;
      } else if (w == "chord") {
        std::string arg;
        if (!(is >> arg)) { std::fprintf(stderr, "-brassvoice: chord expects a chord symbol (e.g. C, Dm7, G7)\n"); return 1; }
        if (!parseBrassChord(arg, &h.root, &h.quality)) { std::fprintf(stderr, "-brassvoice: not a chord: %s\n", arg.c_str()); return 1; }
        h.harmonise = true;
        hadStepHint = true;
      } else if (w == "line") { h.line = true; hadStepHint = true; }
      else if (w == "noline") { h.line = false; hadStepHint = true; }
      else if (w == "len") {
        std::string tok;
        if (!(is >> tok)) { std::fprintf(stderr, "-brassvoice: len expects a non-negative number of seconds\n"); return 1; }
        const char* end = nullptr;
        double val = 0;
        if (!parseDoubleC(tok.c_str(), &end, &val) || *end != '\0' || !std::isfinite(val) || val < 0.0) {
          std::fprintf(stderr, "-brassvoice: len wants a non-negative number of seconds, not %s\n", tok.c_str());
          return 1;
        }
        h.len = val;
        hadStepHint = true;
      } else {
        char* end = nullptr;
        const long k = std::strtol(w.c_str(), &end, 10);
        if (end == w.c_str() || *end || k < 0 || k > 127) { std::fprintf(stderr, "-brassvoice: neither a key 0..127 nor a word it knows: %s\n", w.c_str()); return 1; }
        keys.push_back(int(k));
        any = true;
      }
    }
    if (!any) {
      if (hadStepHint) {
        std::fprintf(stderr, "-brassvoice: step has chord/line/len hint without any keys\n");
        return 1;
      }
      continue;
    }
    ++stepsRun;
    BrassVoicer v(mode);
    if (prev.size() != size_t(v.seats())) prev.assign(v.seats(), -1);
    std::string how;
    const std::vector<int> o = v.voice(keys, h, prev, &how);
    int motion = 0;
    for (int s = 0; s < v.seats(); ++s)
      if (o[s] >= 0 && prev[s] >= 0) motion += std::abs(o[s] - prev[s]);
    std::printf("%s | %s | keys", brassModeName(mode), brassChordName(h.root, h.quality).c_str());
    for (int k : keys) std::printf(" %d", k);
    std::printf(" -> %s:", how.c_str());
    for (int s = 0; s < v.seats(); ++s) std::printf(" %s %s%s", v.seat(s).label, noteStr(o[s]).c_str(), s + 1 < v.seats() ? "," : "");
    std::printf(" | motion %d | notes", motion);
    for (int s = 0; s < v.seats(); ++s) std::printf(" %d", o[s]);
    std::printf("\n");
    prev = o;
  }
  if (stepsRun == 0) {
    std::fprintf(stderr, "-brassvoice: spec contains no keys\n");
    return 1;
  }
  return 0;
}

// ---- The instrument ----

namespace {
const NoteInfo kBrassNotes[128] = {
#define N {"", 1}
#define N8 N, N, N, N, N, N, N, N
    N8, N8, N8, N8, N8, N8, N8, N8, N8, N8, N8, N8, N8, N8, N8, N8
#undef N8
#undef N
};
const Design kBrassDesign = {nullptr, 0, nullptr, 0, kBrassNotes, 0, 0, false, nullptr, 0, {}, {}};
}  // namespace

// (sounding E1 .. C7: what no seat reaches is played by octaves where one does)
extern const Instrument kBrassSection = {"brass-section", 0, 28, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0,
                                         Kind::kString, &kBrassDesign, "brass-section"};

bool brassSectionInstrument(const Instrument& inst) { return std::strcmp(inst.family, "brass-section") == 0; }

BrassSectionModel::BrassSectionModel(const Instrument& inst) : Tube(inst) {
  static const Calibration cal;
  ens_.reset(new Ensemble(inst, cal, 1, knob("PJ_BRASS_SHOW", 0) > 0, nullptr));
}
BrassSectionModel::~BrassSectionModel() = default;
void BrassSectionModel::resetAir() {
  Tube::resetAir();
  ens_->resetAir();
}

void BrassSectionPlayer::noteOn(int midi, int velocity) {
  m_.ensemble().noteOn(midi, velocity);
  note_ = midi;
  blowing_ = true;
}
void BrassSectionPlayer::noteOff(int midi) { m_.ensemble().noteOff(midi); }
void BrassSectionPlayer::setHold(bool h) { m_.ensemble().setHold(h); }
void BrassSectionPlayer::setMute(double x) {
  static const bool kCtl = knob("PJ_BRASS_SECT_CTL", 1) > 0;
  if (!kCtl) return;
  mute_ = std::clamp(x, 0.0, 1.0);
  m_.ensemble().all(&Performer::setMute, mute_);
}

void BrassSectionPlayer::render(float* out, int n) {
  Ensemble& e = m_.ensemble();
  e.all(&Performer::setDynamics, dyn_);
  e.all(&Performer::setBreath, breathCtl_);
  e.all(&Performer::setLipRoll, roll_);
  e.all(&Performer::setAir, air_);
  e.all(&Performer::setFlutter, flutter_);
  static const bool kCtl = knob("PJ_BRASS_SECT_CTL", 1) > 0;
  if (kCtl) e.all(&Performer::setModWheel, modWheel_);
  e.render(out, n);
  // Still sounding while a seat is (its keys, its tails): an outer ensemble lets the voice go after.
  blowing_ = e.busy();
  // (the Voice applies the section's level trim: the section's ensemble does too)
  const float g = float(1 / levelTrim(inst_));
  for (int i = 0; i < n; ++i) out[i] *= g;
}

// ---- The section's playing (Ensemble) ----

constexpr double kRipStart = 0.05;  // s: how long a rip stays on the note it starts from

struct BrassState {
  const Instrument* inst = nullptr;
  // (the room kept by value: the section is built again when the piece's plan names its manner (setBrassMode), long
  // after initBrass, and the caller's RoomSpec, a part's own seated room in -play, is gone by then. Until 2026-12-18
  // a pointer to it was kept: the rebuild read freed stack, a wrong room without a word or a crash in Room::Room.)
  RoomSpec roomSpec{};
  bool hasRoom = false;
  int mode = kBrassPop;
  std::unique_ptr<BrassVoicer> voicer;
  struct Seat {
    struct Pending {
      double at = 0;
      double queuedAt = -1e9;
      int note = -1;
      int src = -1;
      int vel = 64, body = 0;
      bool lead = false, added = false;
      bool stab = false;  // (a release: of a short note, by the tongue)
      double len = 0;     // (a note: its length, s, where a file tells it)
      double rip = 0;     // (... and the time of a rip up into it, s; 0: none)
      double under = 0;   // (... and how far under its own level a solo puts it, dB)
    };
    int slot = 0;
    int cur = -1, want = -1;  // the note it plays; the latest planned target (-1: none)
    int src = -1;             // the key held down that its latest planned note stands for (-1: voicing's own)
    int curSrc = -1;          // the key held down for cur
    bool curAdded = false;    // whether cur is an added voicing/doubling voice (for live keysW)
    double at = 0;            // ... from when (legacy mirror of queue.back().at)
    std::deque<Pending> queue;
    bool solo = false;        // (another part's solo over its note: no shake)
    int vel = 64, body = 0;   // (body: bodyNext's, its accent the attack's; 0: as vel)
    double habit = 0;         // its own lateness (s)
    double noteAt = -1e9;     // when its note began
    double endAt = -1e9;      // ... and when its last one ended
    double rip = 0;           // the rip up into its note still to come: the time it takes (s)
    double ripSecs = 0, ripFrom = -1e9;  // ... and under way: the time it takes, and when it left
    double bendDelay = 0, bendSpeed = 1, roll = 0;
    double downAt = -1e9;     // when the bend last took it a semitone down
    double fallAt = -1e9, bent = 0;  // when its fall began; the bend it follows
    bool fallEnds = false;    // ... on a phrase's last note
    double fallSecs = 0;      // ... all the way, a fifth, in this time (0: as the bend goes)
    int way = -1;             // ... down; 1: up, a doit
    double gone = 0;          // when it set out for the fifth
    double len = 0;           // its note's length (s; 0: not told)
    double shake = 0;         // the lead's shake now (HornPlayer::setShake)
    double fade = 0;          // how far its breath has gone out in it (0 .. 1), kept through the note's tail
    int shift = 0;            // semitones it has glided away from its note (a fall, a doit)
    double vg = 1, vgTo = 1;  // its gain (the lead on top; velocity's, -play), now and its goal
    double vgFull = 0, vgBody = 0;  // (... the attack's and the body's: bodyNext; 0: none)
    double vib = 0;           // its vibrato now (setVibrato)
    double dynAt = 1;         // the expression at its attack (1: CC 11 at its full, as B.expr starts)
    bool lead = false, added = false;
  };
  std::vector<Seat> seats;
  double pressT[128] = {};
  double ivDb[128] = {};       // (the interval practice's trim of the key as it came, src/intervaltrim.h: on its seats' gain)
  bool ghost[128] = {};
  double groupT = -1e9;
  int groupN = 0, lastGroupN = 1;
  BrassHint hint;
  bool hinted = false;
  std::vector<int> committed;
  double commitT = -1;
  double cueVib = -1;         // the director's vibrato depth (x the player's; -1: none given)
  bool phraseEnd = false;     // the director: the notes now are a phrase's last
  double noteLen = 0;         // ... and their length (s)
  double rip = 0;             // ... and the time of a rip up into them (s; 0: none), if they are the notes for one
  double ripAt = -1e9;        // when the trumpets last ripped
  double fallSecs = 0;        // ... and the time their fall takes, planned (kCueFall; 0: none)
  int doit = 0;               // ... or a doit's height, the same for every player (kCueDoit, semitones; 0: a fall)
  std::vector<std::pair<double, double>> bends;  // (s, bend) as it came
  double bendX = 0;
  double gain = 1, keysW = 1, g = 0;
  double dyn = 0.5, expr = 1;
  double lead = 0;  // (-play: the keys come this early, noteLead)
  bool verbose = false, built = false;
  int seat0 = -1;   // (this section's first seat number, kMaxSeats of them: the same when it is built again for another mode)
  Rng rng{2062};
  std::string lastShow, pendingShow;
  std::map<std::string, std::unique_ptr<Calibration>> cals;
  double rnd() { return rng.unit(); }
  double gauss() { return (rnd() + rnd() + rnd() + rnd() - 2) * 1.73; }
};

void Ensemble::initBrass(const Instrument& inst, const RoomSpec* room) {
  lo_ = inst.lo;
  hi_ = inst.hi;
  brass_ = std::make_shared<BrassState>();
  BrassState& B = *brass_;
  B.inst = &inst;
  B.hasRoom = room != nullptr;
  if (room) B.roomSpec = *room;
  B.verbose = verbose_ || knob("PJ_BRASS_SHOW", 0) > 0;
  B.lead = noteLeadsApplied() ? noteLead(inst) : 0;
  brassBuild(brassModeAsked() >= 0 ? brassModeAsked() : int(kBrassPop));
}

void Ensemble::setBrassMode(int mode) {
  if (!brass_ || (brass_->built && brass_->mode == mode)) return;
  brassBuild(mode);
}

// The section's players (one ensemble, kids_[0]), each its own (vary) on its own instrument.
void Ensemble::brassBuild(int mode) {
  BrassState& B = *brass_;
  // Build all fallible state into locals first so any exception leaves the existing working section intact.
  std::unique_ptr<BrassVoicer> newVoicer(new BrassVoicer(mode));
  const int n = newVoicer->seats();
  if (n > kMaxBrassSeats) throw std::logic_error("brass section: more seats than kMaxBrassSeats");
  const int seat0 = B.seat0 >= 0 ? B.seat0 : int(takeSeats(kMaxBrassSeats));  // (this render's: src/rng.h)
  Rng newRng(seat0 ? streamSeed(Stream::kBrassSectionState, seat0) : 2062);    // (the first section keeps 2062)
  std::vector<BrassState::Seat> newSeats(n);
  std::vector<Member> members;
  members.reserve(n);
  const bool germanInst = orchestralGermanInstruments(mode);
  static const bool kSectFf = knob("PJ_BRASS_SECT_FF", 1) > 0;
  for (int i = 0; i < n; ++i) {
    const BrassSeatDef& d = newVoicer->seat(i);
    const char* instName = d.inst;
    if (germanInst) {
      const char* alt = d.kind == kBrTrumpet ? "rotary-trumpet"
                        : d.kind == kBrHorn ? "double-horn"
                        : d.kind == kBrTrombone ? "german-trombone"
                                                : nullptr;
      if (alt && findInstrument(alt)) instName = alt;
    }
    const Instrument* baseIn = findInstrument(instName);
    if (!baseIn) throw std::logic_error(std::string("brass section: unknown instrument ") + instName);
    const Instrument* in = kSectFf ? baseIn : &plainLips(*baseIn);
    auto& c = B.cals[instName];
    if (!c) c.reset(new Calibration(knob("PJ_NOCAL", 0) ? Calibration() : calibrate(*in, 440, nullptr)));
    Member m{in, c.get()};
    m.x = d.x;  // (single coordinate source: kPopSeats / kBigBandSeats / kOrchestralSeats / kOrchestralSeatsEuro)
    members.push_back(m);
    BrassState::Seat& s = newSeats[i];
    s.slot = i;
    // (its habit: up to 3 ms early or late, the lead on time; how it follows a bend: later, its own speed)
    s.habit = i == 0 ? 0 : 0.003 * (2 * newRng.unit() - 1);
    s.bendDelay = i == 0 ? 0 : 0.003 + 0.017 * newRng.unit();
    s.bendSpeed = 1 + 0.15 * (2 * newRng.unit() - 1);
  }
  Section newSec;
  newSec.ens.reset(new Ensemble(members, false, B.hasRoom ? &B.roomSpec : nullptr));
  newSec.ens->quiet_ = true;
  newSec.ens->mixFixed_ = true;  // (the section's own balance: brassRender)
  // (the held chord tuned by its partials, as the organ's keys: the overtones lock. At full
  // strength: the spectral pull is itself mild, a close major third about 5 c narrow, an open one
  // 9 c, a seventh left near tempered. PJ_BRASS_JI_SPECTRAL=0, PJ_BRASS_JI=0.5: the interval
  // table at half strength, as before)
  newSec.ens->spectral_ = knob("PJ_BRASS_JI_SPECTRAL", 1) != 0;
  newSec.ens->jiScale_ = knob("PJ_BRASS_JI", newSec.ens->spectral_ ? 1.0 : 0.5);
  newSec.lo = lo_;
  newSec.hi = hi_;
  newSec.gain = 1;
  newSec.stops = true;
  unsigned seat = unsigned(seat0);
  for (Slot& f : newSec.ens->f_) {
    ++seat;
    f.v->player().vary(seat);
    static const bool kBuild = knob("PJ_BRASS_BUILD", 1) > 0;  // (0: every instrument the same)
    if (kBuild) f.v->model().vary(seat);
  }
  // Commit cleanly and clear any active performance/key state from a previous mode.
  for (int k = 0; k < 128; ++k) {
    if (sheld_[k] > 0) sectionTrimOff(k);
    sheld_[k] = 0;
    sacc_[k] = 0;
    B.ghost[k] = false;
    B.ivDb[k] = 0;
    B.pressT[k] = 0;
  }
  B.hinted = false;
  B.groupT = -1e9;
  B.groupN = 0;
  B.lastGroupN = 1;
  B.commitT = -1;
  B.bends.clear();
  B.bendX = 0;
  B.g = 0;
  B.keysW = 1;
  B.pendingShow.clear();
  B.lastShow.clear();
  B.seat0 = seat0;
  B.mode = mode;
  B.voicer = std::move(newVoicer);
  B.rng = newRng;
  B.seats = std::move(newSeats);
  B.committed.assign(n, -1);
  kids_.clear();
  kids_.push_back(std::move(newSec));
  // A key at about one trumpet's level, +2 dB (research 6.4; measured on a unison key).
  B.gain = knob("PJ_BRASS_GAIN", 1.08) * levelTrim(*B.inst);  // (-play: a unison G4 2 dB over the trumpet at velocity 100; 0.72 while -play sounded the trumpet a tone low)
  B.built = true;
  if (knob("PJ_BRASS_DEBUG", 0) > 0)
    for (Slot& f : kids_[0].ens->f_)
      if (auto* hp = dynamic_cast<HornPlayer*>(&f.v->player())) say(stderr, "brass: seat cents %+.1f\n", hp->seatCents());
  if (B.verbose) {
    std::string who;
    for (int i = 0; i < n; ++i) who += std::string(i ? ", " : "") + B.voicer->seat(i).label + " " + members[i].inst->name;
    say(stderr, "brass: the %s section: %s\n", brassModeName(mode), who.c_str());
  }
}

void Ensemble::brassHint(const BrassHint& h) {
  if (!brass_) return;
  brass_->hint = h;
  brass_->hinted = true;
}

void Ensemble::brassCue(const Cue& c) {
  if (!brass_) return;
  brass_->cueVib = c.v[kCueVibDepth];
  brass_->phraseEnd = c.v[kCuePhraseEnd] > 0.5f || c.v[kCueFall] != 0;
  brass_->fallSecs = c.v[kCueFall];
  brass_->doit = int(std::lround(c.v[kCueDoit]));
  brass_->noteLen = c.v[kCueNoteLen];
  brass_->rip = c.v[kCueSlide];
}

void Ensemble::brassBend(double x) {
  BrassState& B = *brass_;
  if (x == B.bendX) return;
  B.bendX = x;
  B.bends.push_back({now_, x});
  if (B.bends.size() > 512) B.bends.erase(B.bends.begin(), B.bends.begin() + 256);
}

void Ensemble::brassExpression(double x) {
  if (brass_) brass_->expr = x;
}

void Ensemble::brassOn(int key, int velocity) {
  BrassState& B = *brass_;
  if (key < 0 || key > 127) return;
  if (B.voicer && B.voicer->seats() > 0) {  // (a key beyond every seat: the voicing folds it by octaves)
    int lo = 127, hi = 0;
    for (int i = 0; i < B.voicer->seats(); ++i) lo = std::min(lo, B.voicer->seat(i).lo), hi = std::max(hi, B.voicer->seat(i).hi);
    if (key < lo || key > hi) compassNote(Compass::kFolded, key, lo, hi);
  }
  // (a key struck again: its old note goes first)
  if (sheld_[key] > 0) brassOff(key);
  // (the interval's trim on the seats' gain, not the velocity: a seat slurring on the same breath keeps its level
  // whatever the velocity; measured 2026-12-11, the velocity's trim moved the slurred leaps 0.14 dB a dB)
  B.ivDb[key] = sectionTrimDb(key);
  // An onset: keys within 35 ms of the first are one chord.
  if (now_ - B.groupT > 0.035) {
    B.lastGroupN = B.groupN > 0 ? B.groupN : B.lastGroupN;
    B.groupT = now_;
    B.groupN = 0;
  }
  ++B.groupN;
  sheld_[key] = std::clamp(velocity, 1, 127);
  sacc_[key] = bodyNow_ > 0 ? velocity - bodyNow_ : 0;
  B.pressT[key] = now_;
  B.ghost[key] = false;
  // A key while others are held from before, more than the lines lately played: the nearest of
  // them (a step or two away) is the line moving on (a legato's overlap), not another line. One line
  // playing: whatever it leaps, the key held from before is that line (PJ_BRASS_LEAPJOIN; measured
  // 2026-12-11, a legato leap of a fifth or more was dealt as a chord for the overlap, the old key's seats
  // kept on it and the new one's few: such leaps came 3-4 dB off the line's level; 0: as before).
  {
    static const bool kLeapJoin = knob("PJ_BRASS_LEAPJOIN", 1) > 0;
    const int lines = std::max(B.lastGroupN, B.groupN);
    int held = 0, near = -1, nd = kLeapJoin && lines <= 1 ? 128 : 6;
    for (int k = 0; k < 128; ++k)
      if (sheld_[k] > 0 && !B.ghost[k]) {
        ++held;
        if (k != key && now_ - B.pressT[k] > 0.035 && std::abs(k - key) < nd) { nd = std::abs(k - key); near = k; }
      }
    if (held > lines && near >= 0) B.ghost[near] = true;
  }
  brassAssign();
  B.hinted = false;
}

void Ensemble::brassOff(int key) {
  sectionTrimOff(key);
  BrassState& B = *brass_;
  if (key < 0 || key > 127 || sheld_[key] == 0) return;
  sheld_[key] = 0;
  if (B.ghost[key]) { B.ghost[key] = false; return; }  // (its line moved on already)
  // The players on it stop; the others play on (no one moves to another key on a release).
  bool any = false;
  for (int k = 0; k < 128; ++k) any |= sheld_[k] > 0 && !B.ghost[k];
  if (!any) { brassAssign(); return; }
  // (the voicing's added notes go with the lead: they stop if it was the lead's key)
  bool wasTop = true;
  for (int k = key + 1; k < 128; ++k) wasTop &= !(sheld_[k] > 0 && !B.ghost[k]);
  for (BrassState::Seat& s : B.seats) {
    if (s.want < 0) continue;
    const bool keep = s.added ? !wasTop : s.src != key;
    if (keep) continue;
    const bool stab = now_ + B.lead - s.at < 0.3;
    const double offAt = now_ + B.lead + (stab ? 0.002 + 0.005 * std::fabs(B.gauss()) : 0.010 + 0.025 * B.rnd());
    BrassState::Seat::Pending ev{offAt, now_, -1, -1, 64, 0, false, false, stab};
    // Keep any earlier scheduled onset (short note < B.lead); only overwrite transitions queued at the same instant.
    while (!s.queue.empty() && s.queue.back().queuedAt == now_) s.queue.pop_back();
    if (!s.queue.empty() && ev.at < s.queue.back().at + 0.001) ev.at = s.queue.back().at + 0.001;
    s.queue.push_back(ev);
    s.want = -1;
    s.added = false;
    s.at = ev.at;
  }
}

// The held keys voiced and dealt to the seats (brasssect.h).
void Ensemble::brassAssign() {
  BrassState& B = *brass_;
  const int n = int(B.seats.size());
  // What the seats were doing before this moment: the voice leading's starting point.
  if (now_ > B.commitT) {
    for (int i = 0; i < n; ++i) B.committed[i] = B.seats[i].want >= 0 ? B.seats[i].want : B.seats[i].cur;
    B.commitT = now_;
  }
  std::vector<int> keys;
  int topVel = 64, top = -1, topAcc = 0;
  for (int k = 0; k < 128; ++k)
    if (sheld_[k] > 0 && !B.ghost[k]) {
      keys.push_back(k);
      if (k > top) { top = k; topVel = sheld_[k]; topAcc = sacc_[k]; }
    }
  BrassHint h;
  if (B.hinted) h = B.hint;
  else h.line = B.groupN <= 1 && B.lastGroupN <= 1;  // (live, -seq: a run of single keys is a line)
  std::string how;
  std::vector<int> srcs(n, -1);
  const std::vector<int> v = keys.empty() ? std::vector<int>(n, -1) : B.voicer->voice(keys, h, B.committed, &how, &srcs);
  // Its weight in the mix: the keys, and a third of a key for each note the voicing added.
  {
    std::vector<int> d;
    std::vector<bool> dGiven;
    for (int i = 0; i < n; ++i) {
      const int x = v[i];
      if (x < 0) continue;
      auto it = std::find(d.begin(), d.end(), x);
      if (it == d.end()) {
        d.push_back(x);
        dGiven.push_back(srcs[i] >= 0);
      } else if (srcs[i] >= 0) {
        dGiven[size_t(it - d.begin())] = true;
      }
    }
    int given = 0, added = 0;
    for (bool g : dGiven) (g ? ++given : ++added);
    B.keysW = std::max(1.0, fastPow(std::max(1, given), 0.7) + 0.3 * added);  // (a power, brassRender: four keys +4.2 dB over one)
  }
  const bool longish = h.len > 0 ? h.len >= 0.5 : topVel < 64;
  // Each section's moment for this onset (trumpets, horns, trombones, tuba).
  double moment[4];
  for (double& m : moment) m = 0.004 * (2 * B.rnd() - 1);
  // The first trumpet's instrument: the seat every other seat's timing is referenced to (below).
  const Instrument* tpInst = nullptr;
  for (int j = 0; j < n && !tpInst; ++j)
    if (B.voicer->seat(j).kind == kBrTrumpet) tpInst = &kids_[0].ens->f_[B.seats[j].slot].v->instrument();
  bool leadSet = false;
  // A big band's trumpets rip up into a high, loud, held note after a rest, where the director says so, and seldom. (Only
  // from a file, whose keys come early enough to be on the note at its beat.)
  const bool rips = B.rip > 0 && B.mode == kBrassBigBand && !h.solo && B.lead >= 0.15 && top >= 74 && topVel >= 92 && B.noteLen >= 0.4 &&
                    (B.ripAt == now_ || now_ - B.ripAt > 8);
  for (int i = 0; i < n; ++i) {
    BrassState::Seat& s = B.seats[i];
    const int w = v[i];
    const int src = srcs[i];
    const bool isLead = w >= 0 && src == top && !leadSet;
    if (isLead) leadSet = true;
    const bool isAdded = w >= 0 && src < 0;
    if (w >= 0) s.src = src;
    const bool prevFromEarlier = (!s.queue.empty() && s.queue.back().queuedAt < now_) || (s.queue.empty() && s.cur == w);
    const bool restarting = w >= 0 && s.want == w && src >= 0 && B.pressT[src] == now_ && prevFromEarlier;
    if (w == s.want && !restarting) {
      s.lead = isLead;
      s.added = isAdded;
      if (!s.queue.empty() && s.queue.back().note == w) {
        s.queue.back().lead = isLead;
        s.queue.back().added = isAdded;
        s.queue.back().src = src;
      }
      continue;
    }
    const bool wasRest = s.want < 0 && s.cur < 0;
    s.lead = isLead;
    s.added = isAdded;
    if (w < 0) {
      if (s.want < 0) continue;
      const bool stab = now_ + B.lead - s.at < 0.3;
      const double offAt = now_ + B.lead + (stab ? 0.002 + 0.005 * std::fabs(B.gauss()) : 0.010 + 0.025 * B.rnd());
      BrassState::Seat::Pending ev{offAt, now_, -1, -1, 64, 0, false, false, stab};
      while (!s.queue.empty() && s.queue.back().queuedAt == now_) s.queue.pop_back();
      if (!s.queue.empty() && ev.at < s.queue.back().at + 0.001) ev.at = s.queue.back().at + 0.001;
      s.queue.push_back(ev);
      s.want = -1;
      s.at = ev.at;
      continue;
    }
    const BrassKind kind = B.voicer->seat(i).kind;
    const double mom = moment[kind];
    int keyVel = src >= 0 ? sheld_[src] : topVel;
    // (under a solo a background, below the soloist: softly blown, its accents left a little, and, the louder it is written,
    // up to PJ_BRASS_UNDER_DB lower: eight players at velocity 73 still covered one trumpet)
    static const double kUnderDb = std::clamp(knob("PJ_BRASS_UNDER_DB", 7.0), 0.0, 24.0);
    const double under = h.solo ? kUnderDb * std::clamp((keyVel - 60) / 40.0, 0.0, 1.0) : 0.0;
    if (h.solo && keyVel > 60) keyVel = 60 + (keyVel - 60) / 4;
    // Its velocity: the key's, its own a little (+-4 %); the voicing's added notes 8 % softer, under the lead. (Shares of the
    // key's, the level's curve being the velocity's logarithm: the fixed 4 and 8 of before took 0.9 dB off an added note at a
    // key of 127 but 3 dB at 40, and the low brass's octave sank under a soft G4.)
    const int vel = std::clamp(int(std::lround(keyVel * (1 + 0.04 * (2 * B.rnd() - 1) - (isAdded ? 0.08 : 0)))), 1, 127);
    const int acc = src >= 0 ? sacc_[src] : topAcc;  // (a voiced note: the top key's accent)
    const int body = acc != 0 ? std::clamp(vel - acc, 1, 127) : 0;
    const bool fresh = wasRest || s.want < 0 || restarting;
    // Played from a file the keys come B.lead early: each player starts its instrument's speaking
    // time before the beat (the trumpet's 30 ms, the horn's 80 and more), so the section lands together
    // on it, as a soloist does; live, as they come. (Timed against the first trumpet's speaking
    // time, as it was before the speakTime-by-instrument rework: without that reference each seat
    // landed its own speaking time after the beat and the stabs smeared (span 20 -> 34 ms).)
    const double ahead = fresh ? B.lead - speakTime(kids_[0].ens->f_[s.slot].v->instrument(), kind, w, vel) + (tpInst ? speakTime(*tpInst, kBrTrumpet, w, vel) : 0.0) : B.lead;
    double d;
    if (!fresh) d = isLead ? 0 : 0.003 * B.rnd();  // (a change of note on the same breath)
    else if (isLead) d = longish ? std::max(0.0, 0.004 + 0.004 * B.gauss()) : 0;
    else if (longish) d = std::max(0.0005, 0.010 + 0.015 * B.gauss() + s.habit + mom);
    else d = std::max(0.002, 0.004 + 0.006 * B.gauss() + s.habit + mom);  // (the others after the lead)
    d = std::max(0.0, d + ahead);
    const bool rip = rips && kind == kBrTrumpet && s.cur < 0 && now_ - s.endAt > 0.35;
    if (rip) d = std::max(0.0, d - B.rip - kRipStart + 0.03), B.ripAt = now_;  // (at its top when it would have spoken)
    // Replace only events queued at the exact same timestamp (chord keys arriving one-by-one at now_),
    // preserving earlier scheduled transitions so short notes < B.lead are never dropped.
    while (!s.queue.empty() && s.queue.back().queuedAt == now_) s.queue.pop_back();
    if (restarting) {
      if (d <= 0.005 && s.queue.empty() && s.cur >= 0) {
        // Live immediate re-attack: release old note immediately as before.
        kids_[0].ens->drive(s.slot, s.cur + s.shift, 0, false);
        s.cur = -1;
        s.shift = 0;
      } else {
        // File lookahead re-attack: schedule release right before the new attack instead of cutting off ~140 ms early.
        const double offAt = std::max(now_, now_ + d - 0.015);
        BrassState::Seat::Pending offEv{offAt, now_, -1, -1, 64, 0, false, false};
        if (!s.queue.empty() && offEv.at < s.queue.back().at + 0.001) offEv.at = s.queue.back().at + 0.001;
        s.queue.push_back(offEv);
      }
    }
    BrassState::Seat::Pending onEv{now_ + d, now_, w, src, vel, body, isLead, isAdded};
    onEv.len = B.noteLen;
    onEv.rip = rip ? B.rip : 0;
    onEv.under = under;
    if (!s.queue.empty() && onEv.at < s.queue.back().at + 0.001) onEv.at = s.queue.back().at + 0.001;
    s.queue.push_back(onEv);
    s.vel = vel;
    s.solo = h.solo;
    s.body = body;
    s.want = w;
    s.at = onEv.at;
  }
  if (B.verbose && !keys.empty()) {
    char at[32];
    std::snprintf(at, sizeof at, " (at %.3f s)", now_ + B.lead);
    std::string line = "brass: ";
    if (B.hint.root >= 0 && B.hinted) line += brassChordName(B.hint.root, B.hint.quality) + " ";
    line += "keys";
    for (int k : keys) line += " " + noteStr(k);
    line += at;
    line += " -> " + how + ":";
    for (int i = 0; i < n; ++i)
      if (v[i] >= 0) line += std::string(" ") + B.voicer->seat(i).label + " " + noteStr(v[i]);
    B.pendingShow = line;  // (printed as it is played: a chord's keys arrive one by one)
  }
}

void Ensemble::brassRender(float* left, float* right, int n) {
  if (n <= 0) return;
  BrassState& B = *brass_;
  Ensemble& kid = *kids_[0].ens;
  float hitL[128], hitR[128];
  static const double kLeadDb = knob("PJ_BRASS_LEAD_DB", 1.5);
  static const double kVib = knob("PJ_BRASS_VIB", 0.6);  // (the lead's depth without a director's cue)
  if (!B.pendingShow.empty()) {
    if (B.pendingShow != B.lastShow) say(stderr, "%s\n", B.pendingShow.c_str());
    B.lastShow = B.pendingShow;
    B.pendingShow.clear();
  }
  static const double kRange = knob("PJ_BRASS_BEND_RANGE", 2);  // (General MIDI's bend: +-2 semitones)
  // The whole semitones a seat on this note is to be glided by its bend now, from `was`; 0 where its range ends.
  auto glideTo = [&](const BrassState::Seat& s, int note, int was) {
    const double semis = s.roll * kRange;
    if (std::fabs(semis - was) <= 0.65) return was;
    const int to = int(std::lround(semis));
    const BrassSeatDef& d = B.voicer->seat(s.slot);
    return note + to >= d.lo && note + to <= d.hi ? to : was;
  };
  int topKey = -1;
  for (int k = 0; k < 128; ++k)
    if (sheld_[k] > 0 && !B.ghost[k]) topKey = k;
  for (int done = 0; done < n;) {
    const int m = std::min(n - done, 128);
    const double dt = m / 48000.0;
    int sounding = 0;
    int sPitch[kMaxBrassSeats];
    bool sGiven[kMaxBrassSeats];
    int sDistinct = 0;
    for (BrassState::Seat& s : B.seats) {
      while (!s.queue.empty() && now_ >= s.queue.front().at) {
        const BrassState::Seat::Pending ev = s.queue.front();
        s.queue.pop_front();
        if (ev.note == s.cur) {
          if (ev.note >= 0) { s.curSrc = ev.src; s.curAdded = ev.added; }
          continue;
        }
        // To its new note before it leaves the old one: a slur on the same breath.
        if (ev.note >= 0) {
          const bool fresh = s.cur < 0;
          if (fresh) s.dynAt = B.expr;
          kid.f_[s.slot].v->player().setDynamics(std::clamp(B.dyn + 0.6 * (B.expr - s.dynAt), 0.0, 1.0));
          // (the bend already held when the note starts: played at the bent key from the start, not struck and then glided)
          // (a rip: from a fifth below, softer; the player goes up its partials: HornPlayer)
          const int to = ev.rip > 0 ? -7 : glideTo(s, ev.note, 0);
          s.rip = ev.rip;
          // (a slur onto the very note the bend had taken it to: let go first, the same key)
          if (s.cur >= 0 && s.cur + s.shift == ev.note + to) kid.drive(s.slot, s.cur + s.shift, 0, false), s.cur = -1;
          kid.drive(s.slot, ev.note + to, ev.vel, true, ev.body);
          s.noteAt = now_;
          s.downAt = -1e9;
          s.fallSecs = s.fade = 0;
          s.vel = ev.vel;
          s.len = ev.len;
          s.body = ev.body;
          s.curSrc = ev.src;
          s.curAdded = ev.added;
          Slot& f = kid.f_[s.slot];
          double g = fastPow(10.0, ((ev.lead ? kLeadDb : 0.0) - ev.under) / 20);
          static const bool kRows = knob("PJ_BRASS_KEYROWS", 1) > 0;
          // (The velocity's row is the seat's own instrument's: a trombone's level rises 8 dB more than a trumpet's over the
          // keys' velocities and a horn's 6 dB less, and one row for all, the plain lips' of 2026-12-11, left the section 31 dB
          // from velocity 40 to 127. The key's stays the section's. PJ_BRASS_SEATVEL=0: one row for all.)
          static const bool kSeatVel = knob("PJ_BRASS_SEATVEL", 1) > 0;
          auto velDb = [&](int vel) {
            const int key = kRows ? ev.note : -1;
            return !velGain_ ? 0.0 : kSeatVel ? seatVelocityGainDb(f.v->instrument(), *B.inst, vel, key) : velocityGainDb(*B.inst, vel, key);
          };
          g *= fastPow(10.0, velDb(ev.vel) / 20);
          const int trimOf = ev.src >= 0 ? ev.src : topKey;  // (a note of the voicing's own: the top key's trim)
          if (trimOf >= 0 && B.ivDb[trimOf] != 0) g *= fastPow(10.0, B.ivDb[trimOf] / 20);
          s.vgTo = g;
          s.vgBody = 0;
          if (velGain_ && ev.body > 0) s.vgFull = g, s.vgBody = g * fastPow(10.0, (velDb(ev.body) - velDb(ev.vel)) / 20);
          if (fresh || !f.v->player().busy()) s.vg = ev.rip > 0 ? 0.4 * g : g;
          if (s.cur >= 0) kid.drive(s.slot, s.cur + s.shift, 0, false);
          s.shift = to;
        } else {
          if (s.cur >= 0) kid.drive(s.slot, s.cur + s.shift, 0, false);
          // (a stab: short, and no note after it, as far as the player sees, B.lead; in a line the next one's tongue ends it)
          if ((ev.stab || (s.fallSecs > 0 && s.way > 0)) && s.cur >= 0 && s.queue.empty())
            if (auto* hp = dynamic_cast<HornPlayer*>(&kid.f_[s.slot].v->player())) hp->endWithTongue();
          s.shift = 0;
          s.endAt = now_;
          s.curSrc = -1;
          s.curAdded = false;
        }
        s.cur = ev.note;
      }
      Slot& f = kid.f_[s.slot];
      Performer& p = f.v->player();
      if (s.cur >= 0) {
        ++sounding;
        int idx = -1;
        for (int j = 0; j < sDistinct; ++j)
          if (sPitch[j] == s.cur) { idx = j; break; }
        if (idx < 0 && sDistinct < kMaxBrassSeats) {
          sPitch[sDistinct] = s.cur;
          sGiven[sDistinct] = !s.curAdded;
          ++sDistinct;
        } else if (idx >= 0 && !s.curAdded) {
          sGiven[idx] = true;
        }
      }
      if (s.vgBody > 0) {  // (bodyNext: the attack's accent held a moment, then let go to the body)
        static const double kHold = knobFrom("PJ_VELBODY_HOLD", 0.04, 0, false, "a hold time (s)");
        static const double kTau = knobFrom("PJ_VELBODY_TAU", 0.1, 0, true, "a decay time (s)");
        const double age = now_ - s.noteAt, w = age < kHold ? 1.0 : std::exp(-(age - kHold) / kTau);
        s.vgTo = s.vgBody + (s.vgFull - s.vgBody) * w;
        if (w < 1e-3) s.vgTo = s.vgBody, s.vgBody = 0;
      }
      s.vg += (1 - std::exp(-dt / 0.06)) * (s.vgTo - s.vg);
      static const int kOnly = int(knob("PJ_BRASS_ONLY", 0));  // (tests: one seat heard, 1 .. n; the others play on)
      f.vg = kOnly > 0 && s.slot + 1 != kOnly ? 0.0 : s.vg;
      // Vibrato (research 6.3): none under 0.6 s; then the lead a little, the other trumpets less
      // and later; the horns, trombones and tuba none; in a unison the lead's alone.
      const BrassKind kind = B.voicer->seat(s.slot).kind;
      double want = 0;
      if (s.cur >= 0) {
        const double age = now_ - s.noteAt;
        const double base = 0.05 * (B.cueVib >= 0 ? B.cueVib : kVib);
        bool uni = true;
        for (const BrassState::Seat& o : B.seats)
          if (o.cur >= 0 && pcOf(o.cur) != pcOf(s.cur)) uni = false;
        if (s.lead && kind != kBrTuba) want = 0.5 * base * std::clamp((age - 0.6) / 0.3, 0.0, 1.0);
        else if (kind == kBrTrumpet && !uni) want = 0.2 * base * std::clamp((age - 0.9) / 0.4, 0.0, 1.0);
        if (kind == kBrTrombone || kind == kBrTuba || (kind == kBrHorn && !s.lead)) want = 0;
      }
      s.vib += (1 - std::exp(-dt / 0.05)) * (want - s.vib);
      p.setVibrato(s.vib);
      // In a big band the lead trumpet shakes a long, high, loud note (PJ_BRASS_SHAKE, 0.35:
      // HornPlayer::setShake; 0: never).
      static const double kShake = std::clamp(knob("PJ_BRASS_SHAKE", 0.35), 0.0, 0.6);
      const bool shakes = B.mode == kBrassBigBand && kind == kBrTrumpet && s.lead && !s.solo && s.cur >= 77 && s.vel >= 90 &&
                          B.fallSecs == 0 && s.len >= 1.2 && now_ - s.noteAt > 0.35;
      s.shake += (1 - std::exp(-dt / 0.06)) * ((shakes ? kShake : 0) - s.shake);
      if (auto* hp = dynamic_cast<HornPlayer*>(&p)) hp->setShake(s.shake > 0.01 ? s.shake : 0);
      // (... a small solo over the others, louder and, blown harder, brighter: the owner, 2026-12-28)
      static const double kShakeDb = std::clamp(knob("PJ_BRASS_SHAKE_DB", 5), 0.0, 12.0);
      const double solo = kShake > 0 ? s.shake / kShake : 0;
      f.vg *= fastPow(10.0, kShakeDb * solo / 20);
      // The bend (a fall, a doit): each player follows it a moment later, at its own speed.
      double bx = 0;
      for (auto it = B.bends.rbegin(); it != B.bends.rend(); ++it)
        if (it->first <= now_ - s.bendDelay) { bx = it->second; break; }
      // PJ_BRASS_FALL=0: as before 2026-12-27.
      static const bool kFall = knob("PJ_BRASS_FALL", 1) > 0;
      // At a phrase's end the players fall together in pitch, all by the same interval, a fifth (PJ_BRASS_FALL_TO, 7 semitones;
      // 0: as far as the wheel, as inside a phrase), on their way until the key's release and softer as they go. One glide, slower at first: a semitone at a
      // time each step began a glide of 0.1 s again before the last had got anywhere, the valves half open, and the players
      // lost 10 dB and only half a semitone in 0.15 s, then landed 100 c apart (the owner: "fall about the same each in
      // pitch, not just in pressure, landing about a fifth down in the planned time").
      static const int kTo = int(std::lround(std::clamp(knob("PJ_BRASS_FALL_TO", 7), 0.0, 12.0)));
      // (off = -0.02, fallTime's: the wheel's smoothed line lies a hair under 0 long before it falls)
      constexpr double kOff = -0.02;
      if (bx < kOff && s.bent >= kOff) s.fallAt = now_, s.fallEnds = B.phraseEnd;
      // (a doit, the wheel up: the same the other way, as far as the director says, every player alike: the lowest of what their
      // instruments reach; slow and then ever faster, and stopped by the tongue at its top: the owner, 2026-12-28)
      const int way = B.doit > 0 ? 1 : -1;
      if (way * bx > -kOff && way * s.bent <= -kOff) s.way = way, s.fallSecs = kFall && (way > 0 || kTo > 0) && s.cur >= 0 && s.shift == 0 ? B.fallSecs : 0;
      if (s.way * bx <= -kOff) s.fallSecs = 0;
      s.bent = bx;
      // (A fall on a phrase's last note starts slowly and then goes faster: the player follows the bend 0.1 s later at its start,
      // 0.025 s after ~0.2 s. Heard 2026-12-27: much better there, the plain one better where the phrase goes on; so too played
      // live, or without a director, who says where it ends. 0: the plain one everywhere.)
      static const double kEase = knobFrom("PJ_BRASS_FALL_EASE", 0.1, 0, false, "a time (s)");
      const double since = (now_ - s.fallAt) / 0.12, ease = bx < 0 && s.fallEnds ? kEase * std::exp(-since * since) : 0;
      s.roll += (1 - std::exp(-dt / ((0.025 + ease) * s.bendSpeed))) * (bx - s.roll);
      // Past a semitone the player glides down (or up) the valves or the slide a semitone at a
      // time, the lips bending the rest (their roll reaches ~30 c): a fall through the notes.
      const double semis = s.roll * kRange;
      if (s.cur >= 0) {
        int to = glideTo(s, s.cur, s.shift);
        double secs = 0;
        if (s.fallSecs > 0) {
          // (its instrument's lowest note, not the seat's: a fall is no written note)
          if (s.way < 0) to = std::min(0, std::max(s.cur - kTo, f.lo) - s.cur);
          else if (s.shift == 0) {
            to = B.doit;
            for (const BrassState::Seat& o : B.seats)
              if (o.cur >= 0) to = std::clamp(kid.f_[o.slot].hi - o.cur, 0, to);
          } else to = s.shift;
          // (the whole of the time there is; their own speeds, by halves)
          secs = std::max(0.1, s.fallSecs) * (s.way > 0 ? 0.9 : 1 + 0.5 * (s.bendSpeed - 1));  // (a doit's together, home before the key goes up)
          if (to != s.shift) s.fallSecs = secs, s.gone = now_;
          secs = s.fallSecs;
        }
        if (s.rip > 0 && now_ - s.noteAt < kRipStart) to = s.shift;
        else if (s.rip > 0) secs = s.ripSecs = s.rip, s.rip = 0, s.ripFrom = now_;
        if (to != s.shift) {
          p.forceGlideNext(secs, s.fallSecs > 0 && s.way > 0 ? -2.5 : 1.2);
          kid.drive(s.slot, s.cur + to, s.vel, true);  // (explicit glide preserving breath dynamics)
          kid.drive(s.slot, s.cur + s.shift, 0, false);
          s.downAt = to < s.shift ? now_ : -1e9;
          s.shift = to;
        }
      }
      double rest = s.rip > 0 ? 0 : semis - s.shift;
      // Down a semitone, the lips lead into the new note from below, as in a slur, and come up to what is left of the bend
      // after it. Until 2026-12-27 they were raised at once, by up to 12 %, while the valves still went down: the trumpets
      // stayed on the note's sharp side (a fall of two semitones from C5 ended 60 c over it). The dip is the trumpets' and
      // the tuba's; the trombones, on their slides, fell right without.
      const double dip = kind == kBrTrumpet || kind == kBrTuba ? 0.3 : 0;
      if (kFall && kind != kBrTrombone) {
        const double age = (now_ - s.downAt) / 0.12, off = std::exp(-age * age);
        if (rest > 0) rest *= 1 - off;
        rest -= dip * off;
      }
      if (const double a = now_ - s.ripFrom; a < 0.6) {
        // Up a rip as up a doit (below): without, the second trumpet stopped on the F#5 under its A flat, and stayed there.
        const double w = std::clamp((a / s.ripSecs - 0.35) / 0.5, 0.0, 1.0), v = std::max(0.0, a - 0.95 * s.ripSecs) / 0.035;
        rest += 2 * w * w * (3 - 2 * w) * std::exp(-v * v);
      }
      if (s.fallSecs > 0) {
        // The fifth's glide: the lips lead it down by half a semitone, early, and let go just before the landing. Without,
        // the trumpets above A4 and the trombones above D4 stayed on the partial over it, 200 to 300 c high.
        const double a = now_ - s.gone, u = std::clamp(3 * a / s.fallSecs, 0.0, 1.0), v = std::max(0.0, a - 0.9 * s.fallSecs) / 0.05;
        // (up, the trumpets' by 2: with less they stopped at the partial under the director's height, the trombones there)
        // (... and only once the glide has begun to run: from the start, they were half-way up in a third of the time)
        const bool late = s.way > 0 && kind == kBrTrumpet;
        const double w = late ? std::clamp((a / s.fallSecs - 0.35) / 0.5, 0.0, 1.0) : u;
        rest = (s.way < 0 ? -0.5 : late ? 2 : 0.5) * w * w * (3 - 2 * w) * std::exp(-v * v);
      }
      const double lips = s.fallSecs > 0 ? 0 : std::clamp(rest, -0.3, 0.3);
      p.setLipRoll(lips / 0.3);  // (the rest, by the lips: 30 c a unit)
      // (... and what the roll does not reach by the player's aim, at most what is left to the next semitone: until
      // 2026-12-20 a bend of 0.3 to 0.65 semitone sounded as 30 c, then jumped)
      if (auto* hp = dynamic_cast<HornPlayer*>(&p)) hp->setBendCents(100 * std::clamp(rest - lips, s.fallSecs > 0 ? -0.5 : -0.4, s.fallSecs > 0 ? 2.0 : 0.4));
      // (the fall's breath going out: PJ_BRASS_FALL_FADE dB at its landing, the player's own dynamics a little down with it; the
      // half-open valves take ~8 dB besides. With 12 it sank 20 dB on its way and was lost in the room's ring of the held note)
      static const double kFade = std::clamp(knob("PJ_BRASS_FALL_FADE", 3), 0.0, 40.0);
      if (s.fallSecs > 0 && s.cur >= 0) s.fade = std::clamp((now_ - s.gone) / s.fallSecs, 0.0, 1.0);
      else if (s.cur >= 0) s.fade *= std::exp(-dt / 0.05);  // (the wheel back while the note is held)
      f.vg *= fastPow(10.0, -kFade * s.fade * s.fade / 20);
      // A swell inside a held note (CC 11) moves the breath too: darker and brighter with it.
      p.setDynamics(std::clamp(B.dyn + 0.6 * (B.expr - s.dynAt) - 0.02 * kFade * s.fade + 0.25 * solo, 0.0, 1.0));
    }
    // The section's level: recompute live keysW from currently sounding seats so partial chord
    // releases do not leave B.keysW stale and surge surviving seats by +6..+10 dB.
    if (sounding > 0) {
      int liveGiven = 0, liveAdded = 0;
      for (int j = 0; j < sDistinct; ++j) (sGiven[j] ? ++liveGiven : ++liveAdded);
      const double liveKeysW = std::max(1.0, fastPow(std::max(1, liveGiven), 0.7) + 0.3 * liveAdded);
      const double target = B.gain * std::sqrt(liveKeysW / sounding);
      if (B.g <= 0) B.g = target;
      B.g += (1 - std::exp(-dt / 0.03)) * (target - B.g);
    }
    kid.render(hitL, hitR, m);
    const float g = float(B.g);
    for (int i = 0; i < m; ++i) {
      left[done + i] = g * hitL[i];
      right[done + i] = g * hitR[i];
    }
    now_ += dt;
    done += m;
  }
}

void Ensemble::brassSetDynamics(double d) {
  if (brass_) brass_->dyn = d;
}

}  // namespace pajupilli
