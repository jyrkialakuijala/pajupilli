// The tarab manner: sing_tarab.h.
#include "sing_tarab.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "jazzsinger.h"
#include "knob.h"
#include "lyrics_arabic.h"
#include "maqam.h"
#include "rng.h"
#include "singernumbers_data.h"
#include "zahfa.h"

namespace pajupilli {
namespace {

// The maqamat's own degrees, as keys over the tonic (src/maqam.cc's names; rast's and nahawand's seventh both
// ways, as they rise and fall; bayati's and saba's neutral second on either key, as the director tuned it).
struct Scale { const char* name; int deg[9]; };
const Scale kScales[] = {
    {"hijaz", {0, 1, 4, 5, 7, 8, 10, -1}},      {"hijazkar", {0, 1, 4, 5, 7, 8, 11, -1}}, {"nikriz", {0, 2, 3, 6, 7, 9, 10, -1}},
    {"saba", {0, 1, 3, 4, 7, 8, 10, -1}},       {"bayati", {0, 1, 3, 5, 7, 8, 10, -1}},   {"rast", {0, 2, 4, 5, 7, 9, 10, 11, -1}},
    {"kurd", {0, 1, 3, 5, 7, 8, 10, -1}},       {"nahawand", {0, 2, 3, 5, 7, 8, 10, 11, -1}},
};

const char* const kKeyName[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};

float interp(const std::vector<TarabNote::Pt>& v, float t) {
  if (v.empty()) return 0;
  if (t <= v.front().t) return v.front().c;
  if (t >= v.back().t) return v.back().c;
  for (size_t k = 1; k < v.size(); ++k)
    if (t <= v[k].t) {
      const float d = v[k].t - v[k - 1].t;
      const float u = d > 1e-6f ? (t - v[k - 1].t) / d : 1.0f;
      const float e = u * u * (3 - 2 * u);  // (eased: the voice does not turn a corner)
      return v[k - 1].c + (v[k].c - v[k - 1].c) * e;
    }
  return v.back().c;
}

}  // namespace

std::shared_ptr<TarabPlan> tarabPlan(std::vector<SungNote>* notesIn, const std::vector<char>& newSyl, bool arabicWords, unsigned singer) {
  static const double kAsk = knob("PJ_SINGER_TARAB", -1);
  const bool maqam = tunedToMaqam();
  if (kAsk == 0 || (kAsk < 0 && !maqam && !arabicWords)) return nullptr;
  std::vector<SungNote>& notes = *notesIn;
  const int n = int(notes.size());
  if (n == 0) return nullptr;
  static const double kOrn = knob("PJ_TARAB_ORNAMENTS", 1), kQafla = knob("PJ_TARAB_QAFLA", 1), kRit = knob("PJ_TARAB_QAFLA_RIT", 1);
  static const double kLead = knob("PJ_TARAB_LEADING_C", mannerv::PJ_TARAB_LEADING_C);
  static const bool kLog = knob("PJ_TARAB_LOG", 0) > 0;
  auto pc = [](int key) { return ((key % 12) + 12) % 12; };
  auto lenOf = [&](int i) { return notes[size_t(i)].off - notes[size_t(i)].on; };

  // The maqam's steps.
  bool in[12] = {};
  int tonic = maqam ? keyTuning().tonic : -1;
  const Scale* named = nullptr;
  if (maqam && tonic >= 0)
    for (const Scale& s : kScales)
      if (std::strcmp(s.name, keyTuning().maqam) == 0) named = &s;
  if (named) {
    for (int k = 0; named->deg[k] >= 0; ++k) in[(tonic + named->deg[k]) % 12] = true;
  } else {
    double h[12] = {}, all = 0;
    for (const SungNote& s : notes) { h[pc(s.key)] += std::min(2.0, s.off - s.on); all += std::min(2.0, s.off - s.on); }
    for (int k = 0; k < 12; ++k) in[k] = all > 0 && h[k] >= 0.03 * all;
    if (tonic < 0) tonic = pc(notes.back().key);  // (a maqam's melody ends on its tonic)
    in[tonic] = true;
  }
  // (the next degree above or below a key: keys away; 0: none within an augmented second)
  auto neighbour = [&](int key, int dir) {
    for (int s = 1; s <= 3; ++s)
      if (in[pc(key + dir * s)]) return dir * s;
    return 0;
  };
  auto centsOf = [&](int key, int step) { return float(100.0 * step + keyCents(key + step) - keyCents(key)); };

  auto plan = std::make_shared<TarabPlan>();
  plan->note.assign(size_t(n), TarabNote());
  std::vector<char> phraseEnd(size_t(n), 0), phraseStart(size_t(n), 0), melisma(size_t(n), 0), layali(size_t(n), 0), taken(size_t(n), 0);
  std::vector<float> tailDur(size_t(n), 0.0f);
  for (int i = 0; i < n; ++i) {
    phraseEnd[size_t(i)] = i + 1 == n || notes[size_t(i + 1)].on - notes[size_t(i)].off > 0.25 || notes[size_t(i)].phraseEnd;
    phraseStart[size_t(i)] = i == 0 || notes[size_t(i)].on - notes[size_t(i - 1)].off > 0.25 || notes[size_t(i - 1)].phraseEnd;
  }
  if (newSyl.size() == size_t(n)) {
    // (each syllable's notes; a layali's words: leil, 'ein and theirs, and a "ya" or a last syllable beside them)
    std::vector<std::pair<int, int>> groups;
    std::vector<int> kind;
    for (int i = 0; i < n;) {
      int j = i + 1;
      while (j < n && !newSyl[size_t(j)] && !phraseStart[size_t(j)]) ++j;
      groups.push_back({i, j});
      kind.push_back(newSyl[size_t(i)] ? arabicLayaliWord(notes[size_t(i)].lyric) : 0);
      i = j;
    }
    for (size_t g = 0; g < groups.size(); ++g) {
      bool lay = kind[g] == 2;
      if (kind[g] == 1) lay = (g + 1 < groups.size() && kind[g + 1] == 2) || (g > 0 && kind[g - 1] == 2);
      for (int k = groups[g].first; k < groups[g].second; ++k) { melisma[size_t(k)] = groups[g].second - groups[g].first >= 2; layali[size_t(k)] = lay; }
    }
  }
  Rng rng(streamSeed(Stream::kTarab, singer));
  int nMordent = 0, nTurn = 0, nAbove = 0, nSlide = 0, nTawir = 0, nQafla = 0, nLead = 0, nLayali = 0;
  // (PJ_TARAB_LOG: a gesture, its steps in cents, and its time in the note: from a to b seconds)
  auto say = [&](int i, const char* what, float c1, float c2, double a = 0, double b = 0) {
    if (!kLog) return;
    std::fprintf(stderr, "tarab: note %d at %.3f s key %d (%s) %.2f s: %s", i, notes[size_t(i)].on, notes[size_t(i)].key, kKeyName[pc(notes[size_t(i)].key)], lenOf(i), what);
    if (c1 != 0) std::fprintf(stderr, " %+.0f c", c1);
    if (c2 != 0) std::fprintf(stderr, " and %+.0f c", c2);
    if (b > a) std::fprintf(stderr, " [%.3f to %.3f s of it]", a, b);
    std::fprintf(stderr, "\n");
  };
  // (a slide's shape, by src/zahfa.cc: a tail against the note's end)
  auto slideTail = [&](int i, double cents, double dur) {
    Slide s;
    s.kind = Slide::kZahfa;
    s.t0 = 0, s.t1 = 1, s.cents = cents;
    TarabNote& t = plan->note[size_t(i)];
    t.tail.clear();
    for (int k = 8; k >= 0; --k) t.tail.push_back({float(dur * (1 - k / 8.0)), float(cents * s.at(k / 8.0))});
    tailDur[size_t(i)] = float(dur);
    // (the note it arrives on: a phrase's last one keeps this note's asked pitch, the arrival held on the pitch
    // line through it, so that no join of the singer's own comes under the slide; another is come into quickly,
    // the slide having done the way. PJ_TARAB_CARRY=0: a quick join there too, which measured a slow second
    // arrival, 0.8 s long, on the last note.)
    static const bool kCarry = knob("PJ_TARAB_CARRY", 1) > 0;
    if (i + 1 < n) {
      TarabNote& to = plan->note[size_t(i + 1)];
      if (kCarry && phraseEnd[size_t(i + 1)]) to.carry = float(-cents), to.base = float(cents);
      else t.quickOut = to.quickIn = true;
    }
  };
  auto mordent = [&](int i, float h0, float step, float c, int times) {
    std::vector<TarabNote::Pt>& h = plan->note[size_t(i)].head;
    const float g = 0.025f;
    float t = h0;
    h.push_back({t, 0});
    for (int k = 0; k < times; ++k) {
      h.push_back({t + g, c});
      h.push_back({t + step, c});
      h.push_back({t + step + g, 0});
      t += 2 * step;
      if (k + 1 < times) h.push_back({t, 0});
    }
    return h.back().t;
  };

  // The qafla.
  for (int e = 0; e < n && kQafla > 0; ++e) {
    if (!phraseEnd[size_t(e)] || e < 2 || phraseStart[size_t(e)] || phraseStart[size_t(e - 1)]) continue;
    const int down = notes[size_t(e - 1)].key - notes[size_t(e)].key;
    if (pc(notes[size_t(e)].key) != tonic || down < 1 || down > 4 || lenOf(e) < 0.3 || lenOf(e - 1) < 0.15) continue;
    if (notes[size_t(e)].on - notes[size_t(e - 1)].off > 0.08) continue;
    const double u = rng.unit(), u2 = rng.unit();
    // (the last two notes a little late)
    if (kRit > 0) {
      const double r1 = kRit * std::min(0.045, 0.05 * lenOf(e - 2));
      double r2 = r1 + kRit * std::min(0.065, 0.09 * lenOf(e - 1));
      r2 = std::min(r2, std::max(0.0, lenOf(e) - 0.25));
      const double r1c = std::min(r1, r2);
      const bool joined = notes[size_t(e - 2)].off >= notes[size_t(e - 1)].on - 0.02;
      notes[size_t(e - 1)].on += r1c;
      if (joined) notes[size_t(e - 2)].off = notes[size_t(e - 1)].on;
      notes[size_t(e)].on += r2;
      notes[size_t(e - 1)].off = notes[size_t(e)].on;
      if (kLog) std::fprintf(stderr, "tarab: qafla at %.3f s: the last two notes %.0f and %.0f ms late\n", notes[size_t(e)].on, 1000 * r1c, 1000 * r2);
    }
    const double len1 = lenOf(e - 1);
    float headEnd = 0;
    const int up = neighbour(notes[size_t(e - 1)].key, 1);
    if (len1 >= 0.3 && up && u < 0.75) {
      const float c = centsOf(notes[size_t(e - 1)].key, up);
      headEnd = mordent(e - 1, 0.05f, float(0.07 + 0.015 * u2), c, 1);
      say(e - 1, "the qafla's turn with the upper neighbour", c, 0, 0.05, headEnd);
      ++nMordent;
    }
    {
      const double cents = -100.0 * down + keyCents(notes[size_t(e)].key) - keyCents(notes[size_t(e - 1)].key);
      double dur = std::min(0.55 * len1, 0.55) * (0.85 + 0.3 * u2);
      dur = std::min(dur, len1 - headEnd - 0.03);
      if (dur >= 0.08) {
        slideTail(e - 1, cents, dur);
        say(e - 1, "the qafla's slide into the tonic", float(cents), 0, len1 - dur, len1);
        ++nSlide;
      }
    }
    const int lo = neighbour(notes[size_t(e)].key, -1);
    if (lenOf(e) >= 0.6 && lo && u2 < 0.4) {
      float c = centsOf(notes[size_t(e)].key, lo);
      if (c > -125) c += float(kLead);  // (the leading tone, raised toward the tonic)
      plan->note[size_t(e)].head = {{0, c}, {0.07f, c}, {0.1f, 0}};
      say(e, "the tonic touched from the degree under it", c, 0, 0, 0.1);
    }
    plan->note[size_t(e)].stop = true;
    taken[size_t(e)] = taken[size_t(e - 1)] = 1;
    ++nQafla;
  }

  // The slides and the bent notes, by the instruments' rules.
  {
    std::vector<SlideNote> line;
    SlideMeans means;
    means.up = means.down = 200;
    for (const SungNote& s : notes) line.push_back({s.on, s.off, s.key, means});
    for (const Slide& s : planSlides(line, tonic, 256u + singer)) {
      const int i = s.note;
      if (i < 0 || i >= n) continue;
      TarabNote& t = plan->note[size_t(i)];
      if (s.kind == Slide::kZahfa) {
        if (!t.tail.empty() || i + 1 >= n) continue;
        const double dur = std::min(s.t1 - s.t0, lenOf(i) - 0.05);
        if (dur < 0.06) continue;
        slideTail(i, s.cents, dur);
        say(i, s.cadence ? "a slide down into the tonic" : "a slide into the next note", float(s.cents), 0, lenOf(i) - dur, lenOf(i));
        ++nSlide;
        TarabNote& to = plan->note[size_t(i + 1)];
        if (!to.stop && lenOf(i + 1) >= 0.6) { to.vibDepth = 22, to.vibDelay = 0.15f, to.vibHz = 5.6f; }  // (the hazzah)
      } else if (!t.stop && !taken[size_t(i)] && t.head.empty()) {
        const double a = s.t0 - notes[size_t(i)].on, b = s.t1 - notes[size_t(i)].on;
        if (b - a < 0.1 || a < 0.05) continue;
        Slide sh = s;
        sh.t0 = 0, sh.t1 = 1;
        for (int k = 0; k <= 8; ++k) t.head.push_back({float(a + (b - a) * k / 8.0), float(s.cents * sh.at(k / 8.0))});
        taken[size_t(i)] = 1;
        say(i, "bent and let back (ta'wir)", float(s.cents), 0, a, b);
        ++nTawir;
      }
    }
  }

  // The ornaments.
  bool before = false;
  for (int i = 0; i < n; ++i) {
    const double u1 = rng.unit(), u2 = rng.unit(), u3 = rng.unit();  // (drawn for every note)
    const double len = lenOf(i);
    const bool was = before;
    before = false;
    nLayali += layali[size_t(i)] != 0;
    if (kOrn <= 0 || taken[size_t(i)] || plan->note[size_t(i)].stop || !plan->note[size_t(i)].head.empty() || len < 0.22) continue;
    if (!melisma[size_t(i)] && len < 0.5) continue;
    double p = melisma[size_t(i)] ? 0.5 : 0.3;
    if (layali[size_t(i)]) p *= 1.5;
    if (was) p *= 0.4;
    if (u1 >= std::min(0.9, kOrn * p)) continue;
    const double avail = len - tailDur[size_t(i)] - 0.04;
    const int key = notes[size_t(i)].key, up = neighbour(key, 1), lo = neighbour(key, -1);
    const float cu = up ? centsOf(key, up) : 0, cl = lo ? centsOf(key, lo) : 0;
    const float step = float(0.08 + 0.02 * u3);
    float h0 = float(0.06 + 0.04 * u3);
    if (!melisma[size_t(i)] && len >= 1.0 && u3 > 0.5) h0 = float(0.25 * len);  // (a long note: turned later)
    if (phraseStart[size_t(i)] || (newSyl.size() == size_t(n) && newSyl[size_t(i)])) h0 = std::max(h0, 0.18f);
    else if (i > 0) {
      // (a note sung on in its vowel: the singer glides into it slowly, about 250 cents a second and half of the way
      // after the note's beginning, with the manner or without; the ornament waits for the arrival, or its
      // neighbours measured 50 to 100 cents off their steps. PJ_TARAB_ORN_AFTER_CS 500: cents of the step a second
      // of waiting, and 0.15 s.)
      static const double kAfter = std::max(1.0, knob("PJ_TARAB_ORN_AFTER_CS", mannerv::PJ_TARAB_ORN_AFTER_CS));
      h0 = std::max(h0, float(std::fabs(centsOf(notes[size_t(i - 1)].key, key - notes[size_t(i - 1)].key)) / kAfter + 0.15));
    }  // (after the consonant and the voice's way in)
    enum { kNone, kUp, kLow, kTurn, kDouble, kAbove } kind = kNone;
    if (avail >= h0 + 4 * step + 0.05 && len >= 0.45) kind = u2 < 0.4 ? kTurn : u2 < 0.6 ? kDouble : u2 < 0.85 ? kUp : kLow;
    else if (avail >= h0 + 2 * step + 0.03) kind = u2 < 0.5 ? kUp : u2 < 0.75 ? kLow : kAbove;
    else if (avail >= 0.16) kind = kAbove;
    if ((kind == kUp || kind == kDouble || kind == kAbove || kind == kTurn) && !up) kind = lo ? kLow : kNone;
    if (kind == kLow && !lo) kind = up ? kUp : kNone;
    if (kind == kTurn && !lo) kind = kUp;
    if (kind == kAbove && phraseStart[size_t(i)]) kind = kUp;
    if (kind == kAbove && !(newSyl.size() == size_t(n) && newSyl[size_t(i)])) kind = kNone;  // (no clean beginning inside a vowel: the glide above)
    std::vector<TarabNote::Pt>& h = plan->note[size_t(i)].head;
    switch (kind) {
      case kUp: say(i, "a mordent with the upper neighbour", cu, 0, h0, mordent(i, h0, step, cu, 1)); ++nMordent; break;
      case kLow: say(i, "a mordent with the lower neighbour", cl, 0, h0, mordent(i, h0, step, cl, 1)); ++nMordent; break;
      case kDouble: say(i, "a doubled mordent with the upper neighbour", cu, 0, h0, mordent(i, h0, step, cu, 2)); ++nMordent; break;
      case kTurn: {
        const float g = 0.025f;
        h = {{h0, 0}, {h0 + g, cu}, {h0 + step, cu}, {h0 + step + g, 0}, {h0 + 2 * step, 0}, {h0 + 2 * step + g, cl}, {h0 + 3 * step, cl}, {h0 + 3 * step + g, 0}};
        say(i, "a turn: the upper neighbour, the note, the lower", cu, cl, h0, h0 + 3 * step + g);
        ++nTurn;
        break;
      }
      case kAbove:
        h = {{0, cu}, {step, cu}, {step + 0.03f, 0}};
        say(i, "begun from the upper neighbour", cu, 0, 0, step + 0.03);
        ++nAbove;
        break;
      case kNone: continue;
    }
    // (a note sung on in its vowel is come into quickly when it is ornamented: the singer's own slow way from the
    // note before, up to 0.7 s, otherwise lies under the ornament, whose neighbours then measured 50 to 100 cents
    // off their steps. PJ_TARAB_ORN_QUICK=0: not.)
    static const bool kOrnQuick = knob("PJ_TARAB_ORN_QUICK", 1) > 0;
    if (kOrnQuick && !phraseStart[size_t(i)] && !(newSyl.size() == size_t(n) && newSyl[size_t(i)])) {
      plan->note[size_t(i)].quickIn = true;
      if (i > 0) plan->note[size_t(i - 1)].quickOut = true;
    }
    before = true;
  }

  // The leading tone.
  for (int i = 0; i + 1 < n && kLead != 0; ++i) {
    if (notes[size_t(i + 1)].on - notes[size_t(i)].off > 0.08 || lenOf(i) >= 1.2 || !plan->note[size_t(i)].tail.empty()) continue;
    const int step = notes[size_t(i + 1)].key - notes[size_t(i)].key;
    if (step != 1) continue;
    const float c = centsOf(notes[size_t(i)].key, 1);
    if (c < 60 || c > 125) continue;
    plan->note[size_t(i)].lift = float(kLead);
    say(i, "a leading tone raised toward its target, by", float(kLead), 0, 0.6 * lenOf(i), lenOf(i));
    ++nLead;
  }

  char why[200];
  if (maqam && named) std::snprintf(why, sizeof why, "maqam %s on %s", named->name, kKeyName[tonic]);
  else if (maqam) std::snprintf(why, sizeof why, "the piece's own quarter tones, the part's notes as the steps, the tonic %s", kKeyName[tonic]);
  else std::snprintf(why, sizeof why, "%s, no maqam tuned: the part's own notes as the steps, tempered, the tonic %s; -maqam NAME names one",
                     arabicWords ? "the words are Arabic" : "asked", kKeyName[tonic]);
  std::fprintf(stderr, "  (the singer: the tarab manner (%s): %d ornaments in the maqam's steps (%d mordents, %d turns, %d notes begun from above), %d slides, %d bent notes, "
                       "%d qaflas, %d leading tones raised%s)\n",
               why, nMordent + nTurn + nAbove, nMordent, nTurn, nAbove, nSlide, nTawir, nQafla, nLead, nLayali ? "; a layali's words: more ornaments" : "");
  return plan;
}

bool tarabOrnamentsOut(const std::vector<std::string>& texts) {
  if (texts.empty() || knob("PJ_SINGER_TARAB", -1) == 0 || knob("PJ_TARAB_DIRECTOR_ORNAMENTS", 0) > 0) return false;
  const char* e = std::getenv("PJ_SINGER_LANG");
  if (e && *e) return std::strncmp(e, "ar", 2) == 0 && (e[2] == 0 || e[2] == '-');
  return arabicGuess(texts, nullptr);
}

float tarabCarry(const TarabPlan& p, int index) { return index >= 0 && index < int(p.note.size()) ? p.note[size_t(index)].carry : 0.0f; }
bool tarabQuick(const TarabPlan& p, int index, bool out) {
  if (index < 0 || index >= int(p.note.size())) return false;
  return out ? p.note[size_t(index)].quickOut : p.note[size_t(index)].quickIn;
}

size_t tarabTextCut(const std::string& text, size_t n) {
  n = std::min(n, text.size());
  while (n > 0 && n < text.size() && (static_cast<unsigned char>(text[n]) & 0xC0) == 0x80) --n;
  return n;
}

float tarabAim(const TarabPlan& p, int index, double t, double len) {
  if (index < 0 || index >= int(p.note.size())) return 0;
  const TarabNote& n = p.note[size_t(index)];
  float c = n.base;
  if (!n.head.empty()) c += interp(n.head, float(t));
  if (!n.tail.empty()) {
    // (seconds before the end: the tail's points are in that time, the end first)
    const float tb = float(std::max(0.0, len - t));
    if (tb <= n.tail.back().t) c += interp(n.tail, tb);
  }
  if (n.lift != 0 && len > 0) {
    const double u = std::clamp(t / len, 0.0, 1.0);
    c += float(n.lift * u * u * (3 - 2 * u));
  }
  static const int kAimLog = int(knob("PJ_TARAB_AIM_LOG", -1));  // (a note's pitch line as asked, for checking)
  if (kAimLog == index) std::fprintf(stderr, "tarab aim: note %d at %.3f s of %.3f: %+.1f c\n", index, t, len, c);
  return c;
}

void tarabVib(const TarabPlan& p, int index, double len, double* depth, double* delay, double* hz, bool* quicken, bool* straight) {
  static const bool kOn = knob("PJ_TARAB_VIB", 1) > 0;
  static const double kCents = knob("PJ_TARAB_VIB_C", mannerv::PJ_TARAB_VIB_C), kHz = knob("PJ_TARAB_VIB_HZ", mannerv::PJ_TARAB_VIB_HZ);
  if (!kOn || index < 0 || index >= int(p.note.size())) return;
  const TarabNote& n = p.note[size_t(index)];
  if (*depth <= 0 && len < 0.9) return;
  double d = 0, at = 0, f = kHz;
  if (n.vibDepth >= 0 && len >= 0.6) {  // (the hazzah on a slide's arrival)
    d = n.vibDepth, at = n.vibDelay, f = n.vibHz;
  } else if (n.stop) {  // (a qafla's tonic: plain, a trace late in a long one)
    if (len >= 1.5) d = 0.7 * kCents, at = 0.7 * len;
  } else if (len >= 0.9) {
    d = kCents, at = std::max(0.55 * len, 0.5);
  }
  if (!n.head.empty() && d > 0) at = std::max(at, double(n.head.back().t) + 0.15);
  if (at > len - 0.25) d = 0;
  *depth = d;
  *delay = at;
  *hz = f;
  if (quicken) *quicken = false;
  if (straight) *straight = false;
}

}  // namespace pajupilli
