#include "fingering.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>

#include "heard.h"
#include "knob.h"
#include "stops.h"

namespace pajupilli {

namespace {

const char* kNames[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};

// The string a mark names, for this instrument's open strings (low to high); -1: none of them; -2: the director's.
int markString(int v, const StopHand& h) {
  if (v == 99) return -2;
  if (v >= 1 && v <= 4) return 4 - v;  // (I the highest)
  if (v >= 100 && v < 112)
    for (int k = 0; k < 4; ++k)
      if (h.open[k] % 12 == v - 100) return k;
  return -1;
}

}  // namespace

OneStringPlan planOneString(const std::vector<BowedNote>& in, const char* inst, int era, const std::vector<int>& marks) {
  OneStringPlan p;
  const size_t n = in.size();
  p.string.assign(n, -1);
  p.slide.assign(n, 0.0f);
  p.early.assign(n, 0.0);
  p.cut.assign(n, 0.0);
  static const double kOn = knob("PJ_SUL", 1);  // (0: neither the director's nor the score's)
  if (kOn <= 0 || n == 0) return p;
  const StopHand h = stopHand(inst);
  const bool bass = std::strcmp(inst, "contrabass") == 0, fiddle = std::strcmp(inst, "fiddle") == 0;
  const bool cello = std::strcmp(inst, "cello") == 0, viola = std::strcmp(inst, "viola") == 0 || std::strcmp(inst, "classical-viola") == 0;
  // (how far up a string the line goes, semitones: by the era's playing and the instrument)
  const int romTop = cello ? 16 : viola ? 17 : 19;
  const int topPos = era == 2 ? romTop : 12;
  auto off = [&](size_t i) { return in[i].off > 1e8 ? in[i].on + 0.5 : in[i].off; };
  // The notes alone (no other sounding with them over 50 ms: a chord's are the chord planner's).
  std::vector<char> alone(n, 1);
  for (size_t i = 0; i < n; ++i)
    for (size_t j = i + 1; j < n && in[j].on < off(i); ++j)
      if (std::min(off(i), off(j)) - std::max(in[i].on, in[j].on) > 0.05) alone[i] = alone[j] = 0;
  // The score's marks: each note's (-1: none yet; 0: ord.).
  std::vector<int> mark(n, -1);
  for (size_t i = 0; i < n && i < marks.size(); ++i) mark[i] = marks[i];
  // The string a note goes to in the first positions (the highest whose open note is under it, within a fifth up:
  // a violinist's first and third positions), the measure of whether one string changes anything.
  auto natural = [&](int key) {
    int s = 0;
    for (int k = 0; k < 4; ++k)
      if (key >= h.open[k]) s = k;
    return s;
  };
  // Phrases: the notes alone, joined (the next within 0.25 s of the end of this one).
  std::string chosen;
  std::set<int> strange;  // (marks no string of it answers to)
  int sulCount[4] = {};
  for (size_t a = 0; a < n;) {
    if (!alone[a]) { ++a; continue; }
    size_t b = a + 1;
    while (b < n && alone[b] && in[b].on - off(b - 1) <= 0.25 && mark[b] == mark[a]) ++b;
    // [a, b): one phrase
    const size_t len = b - a;
    int lo = 127, hi = 0;
    double sumKey = 0;
    std::vector<double> ioi;
    int joined = 0;
    for (size_t i = a; i < b; ++i) {
      lo = std::min(lo, in[i].key), hi = std::max(hi, in[i].key);
      sumKey += in[i].key;
      ioi.push_back(i + 1 < b ? in[i + 1].on - in[i].on : off(i) - in[i].on);
      if (i + 1 < b && in[i + 1].on - off(i) <= 0.04) ++joined;
    }
    std::sort(ioi.begin(), ioi.end());
    const double med = ioi[ioi.size() / 2], dur = off(b - 1) - in[a].on;
    const double legato = len > 1 ? double(joined) / double(len - 1) : 0.0;
    // A melody, not a bass line or a held accompaniment: mostly steps (the median step a major third or less), four
    // pitches or more, a note under 2 s at the median.
    std::vector<int> steps;
    std::vector<int> pitches;
    for (size_t i = a; i < b; ++i) {
      if (i > a) steps.push_back(std::abs(in[i].key - in[i - 1].key));
      if (std::find(pitches.begin(), pitches.end(), in[i].key) == pitches.end()) pitches.push_back(in[i].key);
    }
    std::sort(steps.begin(), steps.end());
    const bool melodic = !steps.empty() && steps[steps.size() / 2] <= 4 && pitches.size() >= 4 && med < 2.0;
    // How singing (0 .. 1): joined, not fast, a melody.
    const double sing = melodic ? legato * std::clamp((med - 0.18) / 0.4, 0.0, 1.0) : 0.0;
    const int mk = mark[a];
    const int ms = mk > 0 ? markString(mk, h) : -1;
    const bool honoured = mk > 0 && (ms >= 0 || ms == -2);
    if (mk > 0 && !honoured) strange.insert(mk);
    int s = -1;
    const char* why = "";
    if (mk > 0 && ms >= 0) {  // (the score's own string: every note it has)
      s = ms;
      why = "the score's";
    } else {
      // The director's: one string, by the era, for a singing phrase; or the score's una corda, any phrase.
      const bool una = mk > 0 && ms == -2;
      const bool wants = una || (mk != 0 && !fiddle && !bass && len >= 3 && dur >= 1.2 &&
                                 (era == 2 ? sing >= 0.35 : era == 1 ? legato >= 0.7 && med >= 0.45 && sing >= 0.6 : false));
      if (wants) {
        const int lim = una ? romTop : topPos;
        const double mean = sumKey / double(len);
        int nat = 0;
        for (size_t i = a; i < b; ++i) nat = std::max(nat, natural(in[i].key));
        // The lowest string that holds it with a mean no higher than the 13th semitone; else the next that holds it.
        int best = -1;
        // (Classical: not the lowest string: a viola's or a cello's C, a violin's G high up are the Romantics')
        const int from = era == 1 && !una ? 1 : 0;
        for (int k = from; k < 4 && best < 0; ++k)
          if (lo >= h.open[k] && hi - h.open[k] <= lim && mean - h.open[k] <= 13) best = k;
        for (int k = 3; k >= from && best < 0; --k)
          if (lo >= h.open[k] && hi - h.open[k] <= lim) best = k;
        if (best >= 0 && best < nat) s = best, why = una ? "una corda" : era == 2 ? "Romantic cantabile" : "Classical cantabile";
      }
    }
    if (s >= 0) {
      int on = 0;
      for (size_t i = a; i < b; ++i)
        if (in[i].key >= h.open[s] && in[i].key - h.open[s] <= 26) p.string[i] = s, ++on;
      if (on > 0) {
        ++p.phrases;
        p.marked += honoured;
        ++sulCount[s];
        // The shifts on it: the expressive ones slid (see the header).
        const double kSlide = knob("PJ_SUL_SLIDE", 1) * (era == 2 || honoured ? 0.13 : 0.08);
        for (size_t i = a + 1; i < b; ++i) {
          if (p.string[i] != s || p.string[i - 1] != s) continue;
          const int step = in[i].key - in[i - 1].key;
          const double gap = in[i].on - off(i - 1), was = in[i].on - in[i - 1].on, last = off(i) - in[i].on;
          static const bool kLog = std::getenv("PJ_SUL_LOG") != nullptr;  // (tests)
          if (kLog) std::fprintf(stderr, "sul shift %d->%d gap %.3f was %.3f last %.3f\n", in[i - 1].key, in[i].key, gap, was, last);
          if (std::abs(step) < 3 || gap > 0.2 || was < 0.3 || in[i - 1].key == h.open[s] || in[i].key == h.open[s]) continue;
          if (last < (step > 0 ? 0.25 : 0.5)) continue;
          const double secs = std::min(0.3 * was, kSlide * (step > 0 ? 1.0 : 0.7) * (1 + 0.02 * (std::abs(step) - 5)));
          if (secs < 0.04) continue;
          p.slide[i] = float(secs);
          p.early[i] = 0.5 * secs;
          // (the note left sounding into the slide: the finger slides in its bow, the bow turning as it arrives)
          p.cut[i - 1] = std::min(0.0, off(i - 1) - in[i].on);
          ++p.slides;
        }
        if (chosen.size() < 400)
          chosen += strf("%s%.1f s: sul %s (%s, %s%zu notes %s%d-%s%d, legato %.0f %%, %.2f s a note)", chosen.empty() ? "" : "; ", in[a].on,
                         kNames[h.open[s] % 12], why, size_t(on) < len ? strf("%d the string has of ", on).c_str() : "", len, kNames[lo % 12], lo / 12 - 1, kNames[hi % 12], hi / 12 - 1, 100 * legato, med);
      }
    }
    a = b;
  }
  for (int mk : strange) std::fprintf(stderr, "%s: the string mark %d (CC 82) is none of its strings: its own choice there\n", inst, mk);
  if (p.phrases > 0) {
    std::string strings;
    for (int k = 0; k < 4; ++k)
      if (sulCount[k]) strings += strf("%s%d sul %s", strings.empty() ? "" : ", ", sulCount[k], kNames[h.open[k] % 12]);
    p.summary = strf("one string: %d phrases (%s; %d marked), %d slides: %s", p.phrases, strings.c_str(), p.marked, p.slides, chosen.c_str());
  }
  return p;
}

}  // namespace pajupilli
