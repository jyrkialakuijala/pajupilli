// The blues, gospel and soul singer's manner: src/sing_soul.h. research/singing_blues_gospel_soul.md has the
// tradition's practice and its sources; SingerDesign.md 17 the build's record.
#include "sing_soul.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>

#include "knob.h"
#include "lyrics.h"
#include "rng.h"
#include "singernumbers_data.h"
#include "streams.h"

namespace pajupilli {

namespace {

std::string gHint;
int gSingers = 1;

const char* mannerName(SoulManner m) {
  return m == SoulManner::kBlues ? "blues" : m == SoulManner::kGospel ? "gospel" : m == SoulManner::kSoul ? "soul" : "none";
}

int mod12(int x) { return ((x % 12) + 12) % 12; }

const char* const kPcName[12] = {"C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};

// The chord the others play in a stretch of the song: its root, whether its third is there and major, whether its
// minor seventh is there (a dominant chord). root < 0: nothing sounds.
struct Chord {
  int root = -1;
  bool major = true, third = false, seventh = false;
  bool majorish() const { return root >= 0 && (major || !third); }  // (a major or dominant chord, or an open fifth)
};

Chord chordIn(const std::vector<HeardNote>& heard, double t0, double t1) {
  double w[12] = {};
  double lowW = 0;
  int low = 999;
  for (const HeardNote& h : heard) {
    // (a struck chord rings on in the ear after its keys are let go, half a second more, at a quarter of its
    // weight: it holds the harmony through a rest, and gives way at once to the next chord struck)
    const double off = std::max(h.off, h.on + 0.25);
    const double a = std::max(t0, h.on), b = std::min(t1, off), r = std::min(t1, off + 0.5);
    const double sounding = std::max(0.0, b - a), ringing = std::max(0.0, r - std::max(a, off));
    if (sounding + ringing <= 0) continue;
    const double x = (sounding + 0.25 * ringing) * std::clamp(h.vel, 1, 127) / 127.0;
    w[mod12(h.pitch)] += x;
    if (h.pitch < low || (h.pitch == low && x > lowW)) low = h.pitch, lowW = x;
  }
  double total = 0;
  for (double x : w) total += x;
  Chord c;
  if (total < 1e-4) return c;
  double best = -1e9;
  for (int r = 0; r < 12; ++r) {
    const double third = std::max(w[(r + 4) % 12], w[(r + 3) % 12]);
    double s = w[r] + 0.7 * w[(r + 7) % 12] + 0.8 * third + 0.25 * w[(r + 10) % 12] - 0.4 * (w[(r + 1) % 12] + w[(r + 6) % 12] + w[(r + 8) % 12]);
    if (low < 999 && mod12(low) == r) s += 0.5 * total / 3;  // (the bass note is most often the root)
    if (w[r] <= 0) s -= total;
    if (s > best) best = s, c.root = r;
  }
  const double m3 = w[(c.root + 4) % 12], n3 = w[(c.root + 3) % 12];
  c.third = std::max(m3, n3) > 0.08 * total;
  c.major = m3 >= n3;
  c.seventh = w[(c.root + 10) % 12] > 0.06 * total;
  return c;
}

// The bars: where a note's bar begins (s; by its place in the bar and the quarter's length there), the bar's
// length (s; 0: not known) and how many quarters it has.
struct Bars {
  double len = 0, quarters = 0, first = 0, quarter = 0.5;
  bool compound = false;  // (12/8, 9/8: the beat a dotted quarter)
  double beat() const { return compound ? 1.5 * quarter : quarter; }
};

Bars barsOf(const std::vector<SungNote>& notes, const std::vector<double>& written) {
  Bars b;
  std::vector<double> starts;
  double qsum = 0;
  int qn = 0;
  for (size_t i = 0; i < notes.size(); ++i)
    if (notes[i].inBar >= 0 && notes[i].beatLen > 0.05) {
      starts.push_back(written[i] - notes[i].inBar * notes[i].beatLen);
      qsum += notes[i].beatLen, ++qn;
    }
  if (starts.empty()) return b;
  b.quarter = qsum / qn;
  std::sort(starts.begin(), starts.end());
  b.first = starts[0];
  double least = 1e9;
  for (size_t i = 1; i < starts.size(); ++i)
    if (starts[i] - starts[i - 1] > 0.3) least = std::min(least, starts[i] - starts[i - 1]);
  if (least > 1e8) return b;
  b.len = least;
  b.quarters = b.len / b.quarter;
  b.compound = std::fabs(b.quarters - 6) < 0.1 || std::fabs(b.quarters - 4.5) < 0.1;
  return b;
}

// The words as one lower-case text, the syllables joined ("trou-" "ble" -> "trouble").
std::string wordsOf(const std::vector<SungNote>& notes, size_t from, size_t to) {
  std::string s;
  for (size_t i = from; i < to && i < notes.size(); ++i) {
    std::string t;
    for (unsigned char ch : notes[i].lyric)
      if (std::isalpha(ch) || ch == '\'' || ch >= 0x80) t += char(std::tolower(ch));
      else if (ch == '-' || ch == '_') t += char(ch);
    if (t.empty()) continue;
    const bool goesOn = t.back() == '-';
    while (!t.empty() && (t.back() == '-' || t.back() == '_')) t.pop_back();
    while (!t.empty() && (t.front() == '-' || t.front() == '_')) t.erase(t.begin());
    s += t;
    if (!goesOn) s += ' ';
  }
  return s;
}

bool hasWord(const std::string& text, const char* word) {
  const std::string w = word;
  for (size_t at = text.find(w); at != std::string::npos; at = text.find(w, at + 1)) {
    const bool l = at == 0 || text[at - 1] == ' ', r = at + w.size() >= text.size() || text[at + w.size()] == ' ';
    if (l && r) return true;
  }
  return false;
}

// The twelve-bar blues in the others' chords: I I(IV) I I | IV IV I I | V IV(V) I I(V), ten of twelve bars at least,
// from one of the first four bars on. Returns the tonic (-1: not found).
int twelveBar(const std::vector<HeardNote>& heard, const Bars& b, double end) {
  if (b.len <= 0) return -1;
  std::vector<int> roots;
  for (double t = b.first; t < end && roots.size() < 64; t += b.len) roots.push_back(chordIn(heard, t, t + b.len).root);
  static const int kForm[12][2] = {{0, 0}, {0, 5}, {0, 0}, {0, 0}, {5, 5}, {5, 5}, {0, 0}, {0, 0}, {7, 7}, {5, 7}, {0, 0}, {0, 7}};
  for (size_t o = 0; o < 4 && o + 12 <= roots.size(); ++o) {
    const int tonic = roots[o];
    if (tonic < 0) continue;
    int fit = 0;
    bool four = false, five = false;
    for (int k = 0; k < 12; ++k) {
      const int d = roots[o + k] < 0 ? -1 : mod12(roots[o + k] - tonic);
      fit += d == kForm[k][0] || d == kForm[k][1];
      four = four || (k >= 4 && k <= 5 && d == 5);
      five = five || (k >= 8 && k <= 9 && d == 7);
    }
    if (fit >= 10 && four && five) return tonic;
  }
  return -1;
}

// Whether the tune is pentatonic: the share of its sounding time on the best five-note (anhemitonic) set.
double pentatonicShare(const std::vector<SungNote>& notes) {
  double w[12] = {}, total = 0;
  for (const SungNote& n : notes) w[mod12(n.key)] += n.off - n.on, total += n.off - n.on;
  double best = 0;
  for (int r = 0; r < 12; ++r) best = std::max(best, w[r] + w[(r + 2) % 12] + w[(r + 4) % 12] + w[(r + 7) % 12] + w[(r + 9) % 12]);
  return total > 0 ? best / total : 0;
}

// Is the piece blues, gospel or soul, and why.
SoulManner soulRecognise(const std::vector<SungNote>& notes, const std::vector<HeardNote>& heard, const Bars& bars, std::string* why) {
  const char* e = std::getenv("PJ_SINGER_MANNER");
  const std::string asked = e ? e : "";
  if (asked == "none" || asked == "0" || asked == "off") return SoulManner::kNone;
  if (asked == "blues") { *why = "PJ_SINGER_MANNER"; return SoulManner::kBlues; }
  if (asked == "gospel") { *why = "PJ_SINGER_MANNER"; return SoulManner::kGospel; }
  if (asked == "soul") { *why = "PJ_SINGER_MANNER"; return SoulManner::kSoul; }
  if (!asked.empty() && asked != "auto") return SoulManner::kNone;  // (another tradition's manner was asked for: src/sing_latam.cc)
  // (English words: the traditions' language)
  std::vector<std::string> texts;
  for (const SungNote& n : notes)
    if (lyricHasLetters(n.lyric)) texts.push_back(n.lyric);
  if (texts.empty()) return SoulManner::kNone;
  const char* lang = std::getenv("PJ_SINGER_LANG");
  if (lang ? std::strcmp(lang, "en") != 0 : guessLyricLanguage(texts) != LyricLang::kEnglish) return SoulManner::kNone;
  std::string title;
  for (unsigned char ch : gHint) title += char(std::tolower(ch));
  auto in = [&](const char* w) { return title.find(w) != std::string::npos; };
  if (in("blues") && !in("rhythm and blues")) { *why = "the title's \"blues\""; return SoulManner::kBlues; }
  if (in("trouble in mind")) { *why = "the title"; return SoulManner::kBlues; }
  for (const char* w : {"gospel", "spiritual", "amazing grace", "swing low", "chariot", "hallelujah", "jordan", "jesus", "jubilee"})
    if (in(w)) { *why = std::string("the title's \"") + w + "\""; return SoulManner::kGospel; }
  for (const char* w : {"soul", "r&b", "rhythm and blues", "motown"})
    if (in(w)) { *why = std::string("the title's \"") + w + "\""; return SoulManner::kSoul; }
  double end = 0;
  for (const SungNote& n : notes) end = std::max(end, n.off);
  for (const HeardNote& h : heard) end = std::max(end, h.off);  // (the form's last bars may be the instrument's alone)
  const int tonic = twelveBar(heard, bars, end);
  if (tonic >= 0) { *why = std::string("the twelve-bar form in ") + kPcName[tonic]; return SoulManner::kBlues; }
  const std::string words = wordsOf(notes, 0, notes.size());
  std::string found;
  int blues = 0, gospel = 0;
  for (const char* w : {"blues", "baby", "trouble", "worried", "lonesome", "mama", "woke", "cryin'", "gonna"})
    if (hasWord(words, w)) { ++blues; if (blues <= 2) found += std::string(found.empty() ? "" : ", ") + "\"" + w + "\""; }
  if (blues >= 2) {
    // (and the blues' harmony: dominant sevenths on the chords, a bar in three at least)
    int dom = 0, all = 0;
    for (double t = bars.first; bars.len > 0 && t < end; t += bars.len) {
      const Chord c = chordIn(heard, t, t + bars.len);
      if (c.root < 0) continue;
      ++all;
      dom += c.majorish() && c.seventh;
    }
    if (all >= 4 && 3 * dom >= all) { *why = "the words " + found + " over dominant seventh chords"; return SoulManner::kBlues; }
  }
  found.clear();
  for (const char* w : {"lord", "jesus", "grace", "glory", "heaven", "chariot", "hallelujah", "amen", "saved", "jordan", "angels", "salvation", "pray", "god", "soul"})
    if (hasWord(words, w)) { ++gospel; if (gospel <= 2) found += std::string(found.empty() ? "" : ", ") + "\"" + w + "\""; }
  if (gospel >= 2 && pentatonicShare(notes) >= 0.97) { *why = "the words " + found + " on a pentatonic tune"; return SoulManner::kGospel; }
  return SoulManner::kNone;
}

// A pentatonic scale's tone k steps from `key` (which is on it). set: the scale's five pitch classes.
int scaleStep(int key, int k, const bool set[12]) {
  int x = key;
  for (int dir = k > 0 ? 1 : -1; k != 0; k -= dir) {
    do x += dir; while (!set[mod12(x)]);
  }
  return x;
}

double smooth(double u) {
  u = std::clamp(u, 0.0, 1.0);
  return u * u * (3 - 2 * u);
}

}  // namespace

void setSoulScoreHint(const std::string& about) { gHint = about; }
int& soulSingers() { return gSingers; }

std::shared_ptr<SoulPlan> soulBefore(std::vector<SungNote>* notesIn, const std::vector<HeardNote>& heard, uint32_t singer) {
  std::vector<SungNote>& notes = *notesIn;
  if (notes.empty()) return nullptr;
  std::vector<double> written;
  for (const SungNote& n : notes) written.push_back(n.on);
  const Bars bars = barsOf(notes, written);
  std::string why;
  const SoulManner manner = soulRecognise(notes, heard, bars, &why);
  if (manner == SoulManner::kNone) return nullptr;
  auto plan = std::make_shared<SoulPlan>();
  plan->manner = manner;
  plan->why = why;
  plan->singer = singer;
  static const int kLead = int(knob("PJ_SOUL_LEAD", 0));
  plan->choir = singer >= 128 || (gSingers >= 3 && int(singer) != kLead);
  plan->note.resize(notes.size());
  for (size_t i = 0; i < notes.size(); ++i) plan->note[i].written = written[i];
  const size_t n = notes.size();
  // (the phrases: a rest of 0.3 s or more, or the director's end)
  std::vector<char> starts(n, 0);
  for (size_t i = 0; i < n; ++i) starts[i] = i == 0 || notes[i - 1].phraseEnd || notes[i].on - notes[i - 1].off > 0.3;
  // (how many times each phrase's words were sung before: a vamp's repeats)
  std::vector<int> again(n, 0);
  {
    std::map<std::string, int> seen;
    for (size_t i = 0; i < n;) {
      size_t j = i + 1;
      while (j < n && !starts[j]) ++j;
      const std::string w = wordsOf(notes, i, j);
      const int k = w.empty() ? 0 : seen[w]++;
      for (size_t q = i; q < j; ++q) again[q] = k;
      i = j;
    }
  }
  if (plan->choir) {
    // The response: on the beat, the backbeat (2 and 4) accented together, each repeat of a vamp a little louder.
    static const double kBack = knob("PJ_SOUL_CHOIR_BACKBEAT", mannerv::PJ_SOUL_CHOIR_BACKBEAT), kRise = knob("PJ_SOUL_CHOIR_RISE", mannerv::PJ_SOUL_CHOIR_RISE);
    for (size_t i = 0; i < n; ++i) {
      SungNote& s = notes[i];
      double up = std::min(3, again[i]) * kRise;
      if (s.inBar >= 0 && bars.len > 0) {
        const double beat = s.inBar / (bars.compound ? 1.5 : 1.0);
        const int k = int(std::lround(beat));
        if (std::fabs(beat - k) < 0.05 && (k % 2) == 1) up += kBack;
      }
      s.vel = std::clamp(int(std::lround(s.vel + up)), 1, 127);
    }
    return plan;
  }
  // The lead: each repeat of a vamp a little louder; and behind the beat: a phrase's first note late (the blues most,
  // 90 ms; soul 50; gospel 35; x 0.7 .. 1.3 by lot), the notes after it catching up (three quarters of the lateness
  // left at each), a note never later than a third of its length. Its end stays (the answering space is the
  // instrument's). PJ_SINGER_MANNER_LAYBACK x it (0: on the beat).
  static const double kLay = knob("PJ_SINGER_MANNER_LAYBACK", 1), kRise = knob("PJ_SOUL_LEAD_RISE", mannerv::PJ_SOUL_LEAD_RISE);
  const double base = (manner == SoulManner::kBlues ? 0.090 : manner == SoulManner::kSoul ? 0.050 : 0.035) * kLay;
  double late = 0;
  for (size_t i = 0; i < n; ++i) {
    SungNote& s = notes[i];
    s.vel = std::clamp(int(std::lround(s.vel + std::min(3, again[i]) * kRise)), 1, 127);
    if (base <= 0) continue;
    if (starts[i]) {
      Rng r(streamSeed(Stream::kSoulDelivery, i, singer & 0xffff));
      late = base * (0.7 + 0.6 * r.unit());
    } else {
      late *= 0.75;
    }
    const double d = std::min(late, 0.33 * (s.off - s.on));
    if (d < 0.008) continue;
    const bool joined = i > 0 && s.on - notes[i - 1].off < 0.05;
    s.on += d;
    plan->note[i].laid = float(d);
    if (joined) notes[i - 1].off = s.on;  // (the note before sung on into it, as it was)
  }
  return plan;
}

void soulAfter(SoulPlan& plan, std::vector<SungNote>* notesIn, const std::vector<HeardNote>& heard, const char* voice) {
  std::vector<SungNote>& notes = *notesIn;
  const size_t n = notes.size();
  if (plan.note.size() != n) return;
  const SoulManner manner = plan.manner;
  if (plan.choir) {
    // (straight tone: no vibrato but a little on the piece's last long note)
    for (size_t i = 0; i < n; ++i) {
      SoulNote& sn = plan.note[i];
      const double len = notes[i].off - notes[i].on;
      sn.vibC = i + 1 == n && len >= 1.2 ? 10.0f : 0.0f;
      sn.vibDelay = float(0.5 * len), sn.vibHz = 5.6f, sn.vibBloom = true;
    }
    std::fprintf(stderr, "  (singer %u, %s: the %s choir's response (%s): straight tone, on the beat, the backbeat accented, no ornaments)\n", unsigned(plan.singer), voice,
                 mannerName(manner), plan.why.c_str());
    return;
  }
  std::vector<double> written;
  for (const SoulNote& s : plan.note) written.push_back(s.written);
  const Bars bars = barsOf(notes, written);
  static const double kBlue = knob("PJ_SINGER_BLUE", 1), kThirdC = knob("PJ_SINGER_BLUE_THIRD_C", mannerv::PJ_SINGER_BLUE_THIRD_C), kSeventhC = knob("PJ_SINGER_BLUE_SEVENTH_C", mannerv::PJ_SINGER_BLUE_SEVENTH_C);
  static const double kFifthC = knob("PJ_SINGER_BLUE_FIFTH_C", mannerv::PJ_SINGER_BLUE_FIFTH_C);
  static const double kRuns = knob("PJ_SINGER_RUNS", 1), kRate = knob("PJ_SINGER_RUN_RATE", 0);
  static const double kScoops = knob("PJ_SINGER_SCOOPS", 1), kFalls = knob("PJ_SINGER_FALLS", 1);
  static const double kVib = knob("PJ_SINGER_MANNER_VIB", 1), kSquall = knob("PJ_SINGER_SQUALL_DB", mannerv::PJ_SINGER_SQUALL_DB);
  double t0 = notes.front().on, t1 = notes.back().off;
  int top = 0, bottom = 127;
  for (const SungNote& s : notes) top = std::max(top, s.key), bottom = std::min(bottom, s.key);
  // (the piece's key: its last chord's root if the piece dwells on it, else the chord of the whole)
  Chord whole = chordIn(heard, t0, t1);
  {
    const Chord last = chordIn(heard, std::max(t0, t1 - 2.0), t1 + 1.0);
    const Chord lastBar = chordIn(heard, std::max(t0, t1 - 0.5), t1 + 1.0);
    if (lastBar.root >= 0 && lastBar.root != whole.root) {
      double on = 0, onWhole = 0;
      for (const HeardNote& h : heard) {
        if (mod12(h.pitch) == lastBar.root) on += h.off - h.on;
        if (mod12(h.pitch) == whole.root) onWhole += h.off - h.on;
      }
      if (on >= 0.5 * onWhole) whole = Chord{lastBar.root, last.major, last.third, last.seventh};
    }
  }
  const int tonic = whole.root;
  std::vector<char> ends(n, 0), starts(n, 0);
  for (size_t i = 0; i < n; ++i) {
    starts[i] = i == 0 || notes[i - 1].phraseEnd || notes[i].on - notes[i - 1].off > 0.3;
    ends[i] = i + 1 == n || notes[i].phraseEnd || notes[i + 1].on - notes[i].off > 0.3;
  }
  std::vector<int> again(n, 0);
  {
    std::map<std::string, int> seen;
    for (size_t i = 0; i < n;) {
      size_t j = i + 1;
      while (j < n && !starts[j]) ++j;
      const std::string w = wordsOf(notes, i, j);
      const int k = w.empty() ? 0 : seen[w]++;
      for (size_t q = i; q < j; ++q) again[q] = k;
      i = j;
    }
  }
  // (a written run: three notes or more in a row quicker than 0.2 s; nothing is added on or beside one)
  std::vector<char> quick(n, 0);
  for (size_t i = 0; i + 2 < n; ++i)
    if (notes[i + 1].on - notes[i].on < 0.2 && notes[i + 2].on - notes[i + 1].on < 0.2) quick[i] = quick[i + 1] = quick[i + 2] = 1;
  std::vector<Chord> chord(n);
  {
    Chord last;
    for (size_t i = 0; i < n; ++i) {
      Chord c = chordIn(heard, notes[i].on - 0.03, std::min(notes[i].off, notes[i].on + 0.6));
      if (c.root < 0) c = last;
      chord[i] = last = c;
    }
  }
  int nThird = 0, nSeventh = 0, nFifth = 0, nRuns = 0, nFlips = 0, nScoops = 0, nFalls = 0, nTalk = 0, nSquall = 0;
  double laid = 0;
  int nLaid = 0;
  for (size_t i = 0; i < n; ++i) {
    SungNote& s = notes[i];
    SoulNote& sn = plan.note[i];
    const Chord& c = chord[i];
    const double len = s.off - s.on;
    Rng rd(streamSeed(Stream::kSoulDelivery, (uint64_t(1) << 24) | i, plan.singer & 0xffff));
    const double u1 = rd.unit(), u2 = rd.unit(), u3 = rd.unit(), u4 = rd.unit();
    if (sn.laid > 0 && starts[i]) laid += sn.laid, ++nLaid;
    const int rel = c.root >= 0 ? mod12(s.key - c.root) : -1;
    const bool gap = i == 0 || s.on - notes[i - 1].off > 0.05;
    // The blue notes, against the chord heard under the note.
    if (kBlue > 0 && c.majorish()) {
      if (rel == 3) {
        // (the minor third over a major or dominant chord: the neutral third, PJ_SINGER_BLUE_THIRD_C, 40, cents over
        // the tempered minor one; begun 15 cents under that one and pushed up over the note's first part, 0.1 to 0.3 s)
        sn.blue = true;
        sn.tune = float(kBlue * kThirdC);
        if (len >= 0.12) sn.from = -(sn.tune + 15), sn.fromS = float(std::clamp(0.45 * len, 0.10, 0.30));
        ++nThird;
      } else if (rel == 10) {
        // (the seventh over a dominant chord: low, towards 7/4, PJ_SINGER_BLUE_SEVENTH_C, 31, cents under the
        // tempered one; over a plain triad half of it, in the blues all of it)
        sn.blue = true;
        sn.tune = -float(kBlue * kSeventhC * (c.seventh || manner == SoulManner::kBlues ? 1.0 : 0.5));
        ++nSeventh;
      }
    }
    if (kBlue > 0 && c.root >= 0 && (rel == 6 || (tonic >= 0 && mod12(s.key - tonic) == 6)) && !sn.blue && len >= 0.1) {
      // (the flat fifth, the chord's or the key's: not a place but a way between the fourth and the fifth; it slides through the note towards
      // the one it goes to, PJ_SINGER_BLUE_FIFTH_C, 45, cents from its start to its place, which is 15 cents on)
      int dir = 0;
      if (i + 1 < n && !ends[i]) dir = notes[i + 1].key > s.key ? 1 : notes[i + 1].key < s.key ? -1 : 0;
      if (dir == 0 && i > 0) dir = notes[i - 1].key < s.key ? 1 : -1;
      if (dir == 0) dir = 1;
      sn.blue = true;
      sn.tune = float(dir * 15 * kBlue);
      sn.from = -float(dir * kFifthC * kBlue);
      sn.fromS = float(0.85 * len);
      ++nFifth;
    }
    if (sn.blue) s.cents = sn.tune;
    // The scoop from below into an accented note (deeper than the classical one): the major third of a dominant
    // chord always from the minor third's side in the blues (90 cents); else an accented note (the bar's first beat
    // or its middle, the director's accent, a phrase's first note, a leap up of a third or more), by lot (the blues
    // one in two, soul 0.4, gospel 0.35; PJ_SINGER_SCOOPS x), 70 to 150 cents over 90 to 160 ms.
    if (kScoops > 0 && sn.from == 0 && len >= 0.22 && !quick[i]) {
      const bool leap = i > 0 && s.key - notes[i - 1].key >= 3;
      const bool accented = s.beat >= 0.75f || s.accent > 0.3f || starts[i] || leap;
      const double chance = (manner == SoulManner::kBlues ? 0.5 : manner == SoulManner::kSoul ? 0.4 : 0.35) * kScoops;
      if (manner == SoulManner::kBlues && rel == 4 && c.majorish() && (c.seventh || whole.seventh) && (gap || leap || s.beat >= 0.5f)) {
        sn.from = -90, sn.fromS = float(std::clamp(0.3 * len, 0.09, 0.16));
        ++nScoops;
      } else if (accented && u1 < chance) {
        sn.from = -float((70 + 80 * u2) * (leap ? 1.0 : 0.8)), sn.fromS = float(std::min(0.4 * len, 0.09 + 0.07 * u2));
        ++nScoops;
      }
    }
    // The vibrato: the blues straight, a vibrato on a phrase's last note from its middle; soul's late and wide at
    // the end of a held note, coming in slowly; gospel's a quick shimmer (6.8 Hz, narrow) soon after the start.
    {
      if (manner == SoulManner::kBlues) {
        if (ends[i] && len >= 0.5) sn.vibC = 32, sn.vibDelay = float(std::min(0.55 * len, std::max(0.2, len - 0.4))), sn.vibHz = 5.6f, sn.vibBloom = true;
        else if (len >= 1.0) sn.vibC = 20, sn.vibDelay = float(0.6 * len), sn.vibHz = 5.6f, sn.vibBloom = true;
        else sn.vibC = 0;
      } else if (manner == SoulManner::kSoul) {
        if (len >= 0.6) sn.vibC = ends[i] ? 55.0f : 35.0f, sn.vibDelay = float(std::clamp(0.55 * len, 0.3, std::max(0.3, len - 0.5))), sn.vibHz = 5.0f, sn.vibBloom = true;
        else sn.vibC = 0;
      } else {
        if (len >= 0.45) sn.vibC = ends[i] && len >= 1.5 ? 28.0f : 20.0f, sn.vibDelay = float(std::max(0.12, 0.25 * len)), sn.vibHz = 6.8f, sn.vibBloom = false;
        else sn.vibC = 0;
      }
      sn.vibC *= float(kVib);
    }
    // The fall-off: a phrase's last note that is not held long lets its pitch drop at its end (the blues one in
    // two, soul 0.35, gospel 0.2; PJ_SINGER_FALLS x), 150 to 350 cents over its last 140 to 220 ms.
    if (kFalls > 0 && ends[i] && len >= 0.2 && len <= 1.0 && u3 < (manner == SoulManner::kBlues ? 0.5 : manner == SoulManner::kSoul ? 0.35 : 0.2) * kFalls) {
      sn.fall = -float(150 + 200 * u4), sn.fallS = float(std::min(0.4 * len, 0.14 + 0.08 * u4));
      ++nFalls;
    }
    // A low quick note half spoken: within two semitones of the part's lowest, under 0.4 s, off the beat.
    if (manner != SoulManner::kSoul && s.key <= bottom + 2 && top - bottom >= 7 && len < 0.4 && s.beat >= 0 && s.beat < 0.5f && !sn.blue && sn.from == 0) {
      sn.talk = true;
      ++nTalk;
    }
    // The runs. Where: a long note (1.1 s and a beat and a half at least) on a chord's tone, not on or beside a
    // written run; at a phrase's end, or held into a lower or higher note a third or more away on a beat. How
    // often: PJ_SINGER_RUNS (1) x the manner's (gospel 0.45, soul 0.35, the blues 0.2) x the song's course (0.6 at
    // its beginning to 1.4 at its end) x 1.25 for each time the phrase's words were sung before. In the chord's
    // major pentatonic (gospel) or the key's minor one (the blues), the first that holds the note; the third and
    // the seventh inflected as the blue notes are. 12 notes a second in gospel (10 to 14 by lot), 11 in soul, 7.5
    // in the blues (PJ_SINGER_RUN_RATE: all). A run at a phrase's end lands on the written note on a beat, with
    // 0.45 s or three tenths of the note left to hold; one into the next note lands on that.
    if (kRuns > 0 && c.root >= 0 && !quick[i] && (i == 0 || !quick[i - 1]) && (i + 1 >= n || !quick[i + 1])) {
      Rng rr(streamSeed(Stream::kSoulRuns, i, plan.singer & 0xffff));
      const double v1 = rr.unit(), v2 = rr.unit(), v3 = rr.unit(), v4 = rr.unit();
      const double course = t1 > t0 ? (s.on - t0) / (t1 - t0) : 0;
      const double heat = (0.6 + 0.8 * course) * std::pow(1.25, std::min(3, again[i]));
      // (the song's last long note, 2 s or more at a phrase's end, always takes one in gospel and soul)
      bool lastLong = manner != SoulManner::kBlues && ends[i] && len >= 2.0;
      for (size_t q = i + 1; q < n && lastLong; ++q) lastLong = !(ends[q] && notes[q].off - notes[q].on >= 2.0);
      const double chance = lastLong ? 1.0 : kRuns * heat * (manner == SoulManner::kGospel ? 0.45 : manner == SoulManner::kSoul ? 0.35 : 0.2);
      const double rate = kRate > 0 ? kRate : manner == SoulManner::kGospel ? 10 + 4 * v2 : manner == SoulManner::kSoul ? 10 + 2 * v2 : 7 + v2;
      const double step = 1 / rate;
      const double beat = (bars.compound ? 1.5 : 1.0) * (s.beatLen > 0.05 ? double(s.beatLen) : bars.quarter);  // (the beat there)
      const bool chordTone = rel == 0 || rel == 7 || (c.major ? rel == 4 : rel == 3) || (c.seventh && rel == 10);
      // (the scales to try, each as pitch classes: the chord's major pentatonic, the key's major, the key's minor)
      bool sets[4][12] = {};
      int nSets = 0;
      auto add = [&](int root, bool minor) {
        if (root < 0) return;
        static const int kMaj[5] = {0, 2, 4, 7, 9}, kMin[5] = {0, 3, 5, 7, 10};
        for (int k = 0; k < 5; ++k) sets[nSets][mod12(root + (minor ? kMin[k] : kMaj[k]))] = true;
        ++nSets;
      };
      if (manner == SoulManner::kBlues) { add(tonic, true); add(c.root, !c.majorish()); add(tonic, false); }
      else if (manner == SoulManner::kGospel) { add(c.root, !c.majorish()); add(tonic, !whole.majorish()); add(tonic, true); }
      else { if (v4 < 0.5 || !c.majorish()) add(tonic, true); add(c.root, !c.majorish()); add(tonic, !whole.majorish()); add(tonic, true); }
      // (a run's tone as cents from the note: its semitones, and the blue inflection against the chord)
      auto centsOf = [&](int key) {
        const int r = mod12(key - c.root);
        double infl = 0;
        if (c.majorish() && r == 3) infl = kBlue * kThirdC;
        if (c.majorish() && r == 10) infl = -kBlue * kSeventhC;
        return float(100.0 * (key - s.key) + infl - (sn.blue ? sn.tune : 0));
      };
      const double bar0 = s.inBar >= 0 && s.beatLen > 0.05 ? sn.written - s.inBar * s.beatLen : sn.written;
      auto onBeat = [&](double t) {
        const double k = (t - bar0) / beat;
        return std::fabs(k - std::lround(k)) * beat < 0.03;
      };
      bool made = false;
      if (len >= std::max(1.1, 1.5 * beat) && chordTone && v1 < chance) {
        const bool intoNext = i + 1 < n && !ends[i] && notes[i + 1].on - s.off < 0.06 && std::abs(notes[i + 1].key - s.key) >= 3 && onBeat(plan.note[i + 1].written);
        // (first the way into the next note, if there is one of three tones or more; else a figure on the note itself)
        for (int pass = intoNext ? 0 : 1; pass < 2 && !made; ++pass)
        for (int q = 0; q < nSets && !made; ++q) {
          const bool* set = sets[q];
          if (!set[mod12(s.key)]) continue;
          if (pass == 0) {
            const int target = notes[i + 1].key;
            if (!set[mod12(target)]) continue;
            const int dir = target > s.key ? 1 : -1;
            std::vector<int> keys;
            for (int k = scaleStep(s.key, dir, set); k != target; k = scaleStep(k, dir, set)) keys.push_back(k);
            // (down: up to the upper neighbour first, then through the note)
            if (dir < 0 && scaleStep(s.key, 1, set) <= top + 2) { keys.insert(keys.begin(), s.key); keys.insert(keys.begin(), scaleStep(s.key, 1, set)); }
            if (keys.size() < 3) continue;
            // (the next note's own syllable has its consonant before the beat: the run's last tone is there 90 ms earlier)
            const double land = plan.note[i + 1].written + plan.note[i + 1].laid - (lyricHasLetters(notes[i + 1].lyric) ? 0.09 : 0.0);
            const double begin = land - step * double(keys.size());
            if (begin < s.on + std::max(0.35, 0.3 * len)) continue;
            for (size_t k = 0; k < keys.size(); ++k) sn.run.push_back({begin + step * double(k), centsOf(keys[k])});
            sn.runKind = "into the next note";
            made = true;
          } else {
            // (the figures, in the scale's steps from the note; each lands on the note itself)
            static const std::vector<std::vector<int>> kFigs = {
                {1, 0, -1}, {2, 1, 0, -1}, {1, 2, 1, 0, -1}, {2, 3, 2, 1, 0, -1}, {3, 2, 1, 0, 1, 0, -1}, {0, 1, 2, 1, 0, -1, -2, -1}};
            const double hold = ends[i] ? std::max(0.45, 0.3 * len) : std::max(0.3, 0.2 * len), earliest = s.on + std::max(0.4, 0.3 * len);
            double land = bar0 + beat * std::floor((s.off - hold - bar0) / beat + 1e-6);
            if (land > s.off - hold + 1e-6) land -= beat;
            {  // (the beat as the band plays it: the others' nearest note beginning within 70 ms, where the tempo has moved)
              double near = 1e9;
              for (const HeardNote& h : heard)
                if (std::fabs(h.on - land) < std::fabs(near)) near = h.on - land;
              if (std::fabs(near) < 0.07) land += near;
            }
            const int room = int(std::floor((land - earliest) / step + 1e-6));
            std::vector<const std::vector<int>*> fit;
            for (const auto& f : kFigs) {
              if (int(f.size()) > room) continue;
              if (manner == SoulManner::kBlues && f.size() > 5) continue;
              bool ok = true;
              for (int d : f) ok = ok && scaleStep(s.key, d, set) <= top + 2;
              if (ok) fit.push_back(&f);
            }
            if (fit.empty()) continue;
            // (the longer figures as the song heats up)
            const size_t pick = std::min(fit.size() - 1, size_t(std::floor(std::min(0.999, v3 * 0.6 + 0.4 * std::min(1.0, heat / 1.6)) * double(fit.size()))));
            const std::vector<int>& f = *fit[pick];
            const double begin = land - step * double(f.size());
            for (size_t k = 0; k < f.size(); ++k) sn.run.push_back({begin + step * double(k), centsOf(scaleStep(s.key, f[k], set))});
            // (a figure that begins with a leap has its first tone longer, by six tenths, where there is room)
            if (int(f.size()) + 1 <= room && std::fabs(sn.run[0].cents) >= 300) sn.run[0].at -= 0.6 * step;
            sn.run.push_back({land, 0.0f});
            sn.runKind = ends[i] ? "at the phrase's end" : "on the held note";
            made = true;
          }
        }
        if (made) {
          // (the voice is slower up than down: measured on runs of 90 ms tones, a rise came out at 0.85 of its size, a
          // fall 5 to 10 % too large; so a rise is asked PJ_SINGER_RUN_UP, 0.18, of itself more and a fall
          // PJ_SINGER_RUN_DOWN, 0.06, less; the landing as it is)
          static const double kUp = knob("PJ_SINGER_RUN_UP", mannerv::PJ_SINGER_RUN_UP), kDown = knob("PJ_SINGER_RUN_DOWN", mannerv::PJ_SINGER_RUN_DOWN);
          // (a rise on top of a rise, the figure's peak, in a tone shorter than 0.13 s: the voice was only half way up
          // it by its end, 80 cents flat on a 90 ms tone (at 1.0 of itself more: 20 to 80 sharp); asked PJ_SINGER_RUN_PEAK, 0.7, of itself more at 90 ms)
          static const double kPeak = knob("PJ_SINGER_RUN_PEAK", mannerv::PJ_SINGER_RUN_PEAK);
          double before = 0, jumpBefore = 0;
          for (size_t k = 0; k < sn.run.size(); ++k) {
            const double meant = sn.run[k].cents, jump = meant - before;
            sn.run[k].meant = float(meant);
            const bool landing = k + 1 == sn.run.size() && meant == 0;
            const double dur = k + 1 < sn.run.size() ? sn.run[k + 1].at - sn.run[k].at : 1.0;
            const double up = jump > 0 && jumpBefore > 0 ? kUp + (kPeak - kUp) * std::clamp((0.13 - dur) / 0.04, 0.0, 1.0) : kUp;
            if (!landing) sn.run[k].cents = float(meant + (jump > 0 ? up * jump : kDown * jump * -1));
            before = meant, jumpBefore = jump;
          }
          ++nRuns;
          sn.fall = 0, sn.fallS = 0;
        }
      }
      // A flip: on a note of 0.4 to 1.3 s on a chord's tone, a little past its middle, the scale's upper neighbour
      // for 85 ms and back (a third as often as a run would come; in gospel and soul).
      if (!made && manner != SoulManner::kBlues && len >= 0.4 && len <= 1.3 && chordTone && s.beat >= 0.5f && v1 < 0.33 * chance) {
        for (int q = 0; q < nSets; ++q) {
          if (!sets[q][mod12(s.key)]) continue;
          const int up = scaleStep(s.key, 1, sets[q]);
          if (up > top + 2) break;
          const double at = s.on + 0.55 * len;
          sn.run.push_back({at, centsOf(up), centsOf(up)});
          sn.run.push_back({at + 0.085, 0.0f, 0.0f});
          sn.runKind = "a flip";
          ++nFlips;
          break;
        }
      }
    }
  }
  // The meant breath (gospel's and soul's quick, heard intake before a big phrase; the blues' smaller): before a
  // phrase of 2 s or more, the breath in raised by PJ_SINGER_BREATH_HIT_DB (6; the blues half of it; 0: as it is).
  {
    static const double kHit = knob("PJ_SINGER_BREATH_HIT_DB", mannerv::PJ_SINGER_BREATH_HIT_DB);
    for (size_t i = 0; i < n; ++i) {
      if (!starts[i]) continue;
      size_t j = i;
      while (j + 1 < n && !starts[j + 1]) ++j;
      if (notes[j].off - notes[i].on >= 2.0) plan.note[i].breathDb = float(kHit * (manner == SoulManner::kBlues ? 0.5 : 1.0));
    }
  }
  // The squall: the highest held note of the song's last 45 % (gospel and soul), its level and brightness raised
  // (PJ_SINGER_SQUALL_DB, 2.5; 0: none). The rasp of a true squall is the false folds', which the voice has not.
  if (kSquall > 0 && manner != SoulManner::kBlues) {
    int best = -1;
    for (size_t i = 0; i < n; ++i) {
      const double len = notes[i].off - notes[i].on;
      if (notes[i].on < t0 + 0.55 * (t1 - t0) || len < 0.5) continue;
      if (best < 0 || notes[i].key > notes[best].key) best = int(i);
    }
    if (best >= 0 && notes[best].key >= top - 2) plan.note[best].peakDb = float(kSquall), ++nSquall;
  }
  char what[600];
  std::snprintf(what, sizeof what,
                "the key %s; %d blue third%s (+%.0f c, bent into), %d low seventh%s (-%.0f c), %d flat fifth%s slid, %d run%s, %d flip%s, %d scoop%s, %d fall-off%s, %d half-spoken, %d squall%s, phrases %.0f ms behind the beat",
                tonic >= 0 ? kPcName[tonic] : "?", nThird, nThird == 1 ? "" : "s", kBlue * kThirdC, nSeventh, nSeventh == 1 ? "" : "s", kBlue * kSeventhC, nFifth, nFifth == 1 ? "" : "s",
                nRuns, nRuns == 1 ? "" : "s", nFlips, nFlips == 1 ? "" : "s", nScoops, nScoops == 1 ? "" : "s", nFalls, nFalls == 1 ? "" : "s", nTalk, nSquall, nSquall == 1 ? "" : "s",
                nLaid ? 1e3 * laid / nLaid : 0.0);
  std::fprintf(stderr, "  (singer %u, %s: sung in the %s manner (%s): %s; PJ_SINGER_MANNER=none: not)\n", unsigned(plan.singer), voice, mannerName(manner), plan.why.c_str(), what);
  if (knob("PJ_SINGER_MANNER_LOG", 0) > 0)
    for (size_t i = 0; i < n; ++i) {
      const SoulNote& sn = plan.note[i];
      std::fprintf(stderr, "soul note %zu: t=%.3f (written %.3f) key %d len %.2f chord %s%s%s rel %d cents %+.0f from %+.0f over %.2f fall %+.0f vib %.0f c from %.2f s at %.1f Hz%s%s%s%s\n", i,
                   notes[i].on, sn.written, notes[i].key, notes[i].off - notes[i].on, chord[i].root >= 0 ? kPcName[chord[i].root] : "-",
                   chord[i].root >= 0 && chord[i].third && !chord[i].major ? "m" : "", chord[i].seventh ? "7" : "", chord[i].root >= 0 ? mod12(notes[i].key - chord[i].root) : -1,
                   notes[i].cents, sn.from, sn.fromS, sn.fall, sn.vibC, sn.vibDelay, sn.vibHz, sn.runKind ? " run: " : "", sn.runKind ? sn.runKind : "", sn.talk ? " talked" : "", starts[i] ? " phrase-start" : "");
      for (const SoulNote::Step& st : sn.run) std::fprintf(stderr, "soul run   at %.3f: %+.0f c (asked %+.0f)\n", st.at, st.meant, st.cents);
    }
}

void soulVib(const SoulPlan& plan, int note, double len, double* depth, double* delay, double* hz, bool* quicken, bool* straight) {
  if (note < 0 || size_t(note) >= plan.note.size()) return;
  const SoulNote& sn = plan.note[size_t(note)];
  if (sn.vibC < 0) return;
  *depth = sn.vibC;
  if (sn.vibC <= 0) return;
  *delay = std::min(double(sn.vibDelay), std::max(0.05, len - 0.25));
  *hz = sn.vibHz;
  if (quicken) *quicken = false;
  if (straight) *straight = sn.vibBloom;
}

void soulShape(const SoulPlan& plan, int note, double tin, double len, double song, puhuja::Synth::Expr* e) {
  if (note < 0 || size_t(note) >= plan.note.size()) return;
  const SoulNote& sn = plan.note[size_t(note)];
  tin = std::max(0.0, tin);
  // (the bend into the note: the way's second half quicker than its first, as a pushed string's)
  if (sn.from != 0 && sn.fromS > 0 && tin < sn.fromS) {
    const double u = tin / sn.fromS;
    e->cents += float(sn.from * (1 - smooth(u)));
  }
  if (sn.talk) {
    e->cents += float(-70 * std::clamp(tin / std::max(0.05, len), 0.0, 1.0));
    e->vibCents = 0;
  }
  if (!sn.run.empty()) {
    // (each tone held from its time on, glided into over a quarter of its length, 25 ms at most; no vibrato from
    // 60 ms before the run to its landing, coming back over 0.3 s after; a small push of the breath on each tone)
    static const double kPulse = knob("PJ_SINGER_RUN_PULSE_DB", 1.0);
    int k = -1;
    for (size_t q = 0; q < sn.run.size(); ++q)
      if (song >= sn.run[q].at) k = int(q);
    if (k >= 0) {
      const double before = k > 0 ? sn.run[size_t(k - 1)].cents : 0.0, now = sn.run[size_t(k)].cents;
      const double next = size_t(k + 1) < sn.run.size() ? sn.run[size_t(k + 1)].at : sn.run[size_t(k)].at + 0.1;
      const double glide = std::min(0.025, 0.25 * (next - sn.run[size_t(k)].at));
      const double since = song - sn.run[size_t(k)].at;
      e->cents += float(before + (now - before) * smooth(since / std::max(1e-3, glide)));
      const bool landed = size_t(k + 1) == sn.run.size() && now == 0;
      e->vibCents *= landed ? float(smooth(since / 0.3)) : 0.0f;
      if (kPulse > 0) e->press *= float(std::exp(2.302585 * (kPulse * std::exp(-since / 0.03) / 20 / 1.5)));
    } else {
      e->vibCents *= float(std::clamp((sn.run[0].at - song) / 0.06 - 1, 0.0, 1.0));
    }
  }
  if (sn.fall != 0 && sn.fallS > 0 && tin > len - sn.fallS) {
    const double u = std::clamp((tin - (len - sn.fallS)) / sn.fallS, 0.0, 1.0);
    e->cents += float(sn.fall * u * u);
    e->press *= float(1 - 0.45 * u);
    e->vibCents *= float(1 - u);
  }
  if (sn.peakDb > 0) {
    // (the squall: up over the note's first 0.15 s, held, easing over its last fifth)
    const double g = smooth(tin / 0.15) * (1 - 0.5 * smooth((tin - 0.8 * len) / std::max(0.05, 0.2 * len)));
    e->press *= float(std::exp(2.302585 * (sn.peakDb * g / 20 / 1.5)));
    e->tilt += float(sn.peakDb * g);
    e->adduct *= float(1 - 0.08 * g);
  }
}

void soulBreath(const SoulPlan& plan, int note, float* pcm, size_t n, double breath) {
  if (note < 0 || size_t(note) >= plan.note.size() || plan.choir) return;
  const double db = plan.note[size_t(note)].breathDb;
  if (db <= 0 || breath < 0.05) return;
  const size_t end = std::min(n, size_t(breath * 48000));
  const double gain = std::exp(2.302585 * db / 20);
  for (size_t i = 0; i < end; ++i) {
    const double left = double(end - i) / 48000;  // (s to the breath's end)
    const double u = std::clamp(1 - left / 0.25, 0.0, 1.0);
    pcm[i] *= float(1 + (gain - 1) * u * u * std::min(1.0, left / 0.008));
  }
}

}  // namespace pajupilli
