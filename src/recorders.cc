#include "recorders.h"

#include <algorithm>
#include <cmath>

#include "knob.h"

namespace pajupilli {

const char* const kRecorderNames[kRecorders] = {"soprano-recorder", "alto-recorder", "tenor-recorder", "bass-recorder"};

namespace {

bool gTreble = false;  // (this choice's: chooseRecorders's treble)

int sounding(const Instrument& in, int written) { return written + in.transpose; }

// (a key beyond every recorder, by octaves into the four's whole compass)
int within(int key) {
  static const Instrument* const top = findInstrument(kRecorderNames[0]);
  static const Instrument* const bottom = findInstrument(kRecorderNames[kRecorders - 1]);
  while (key < sounding(*bottom, bottom->lo)) key += 12;
  while (key > sounding(*top, top->hi)) key -= 12;
  return key;
}

// The notes a .. b - 1, their compass in one instrument or parted where the player can breathe.
int choose(std::vector<RecorderNote>& n, size_t a, size_t b) {
  if (a >= b) return 0;
  int lo = 127, hi = 0;
  for (size_t i = a; i < b; ++i) {
    lo = std::min(lo, within(n[i].key));
    hi = std::max(hi, within(n[i].key));
  }
  if (const int w = recorderFor(lo, hi, gTreble); w >= 0) {
    for (size_t i = a; i < b; ++i) n[i].which = w;
    return 1;
  }
  // The best breath: the longest silence between two notes; with none, after the longest note
  // (its end at most a slur's overlap into the next, 50 ms). The pieces' own lengths count
  // a little: a cut at the edge of the phrase leaves a note by itself.
  size_t cut = 0;
  double best = -1e9, end = -1e9, longest = 0;
  for (size_t i = a; i + 1 < b; ++i) {
    end = std::max(end, n[i].off);
    longest = n[i].off - n[i].on;
    const double gap = n[i + 1].on - end;
    if (gap < -0.05 || n[i + 1].on <= n[i].on + 0.03) continue;  // (held over it, or one chord)
    const double share = double(std::min(i + 1 - a, b - i - 1)) / double(b - a);
    // (a silence before any join, however long the note before it; a slur's overlap or a joined note is no breath)
    const double score = (gap > 0.03 ? 10 + gap : 0.0) + 0.3 * std::min(longest, 2.0) + 0.2 * share + (n[i].last ? 1 : 0);
    if (score > best) { best = score; cut = i + 1; }
  }
  if (cut > a) return choose(n, a, cut) + choose(n, cut, b);
  for (size_t i = a; i < b; ++i) n[i].which = recorderFor(within(n[i].key), within(n[i].key), gTreble);
  return 1;
}

}  // namespace

int recorderFor(int lo, int hi, bool treble) {
  static const int kPlain[kRecorders] = {0, 1, 2, 3}, kTreble[kRecorders] = {1, 0, 2, 3};
  for (int j = 0; j < kRecorders; ++j) {
    const int k = (treble ? kTreble : kPlain)[j];
    if (const Instrument* in = findInstrument(kRecorderNames[k]); in && lo >= sounding(*in, in->lo) && hi <= sounding(*in, in->hi)) return k;
  }
  return -1;
}

int chooseRecorders(std::vector<RecorderNote>* notes, bool whole, bool treble) {
  std::vector<RecorderNote>& n = *notes;
  if (n.empty()) return 0;
  gTreble = treble && knob("PJ_RECORDER_TREBLE", 1) > 0;
  if (whole) {
    int lo = 127, hi = 0;
    for (const RecorderNote& x : n) lo = std::min(lo, within(x.key)), hi = std::max(hi, within(x.key));
    if (const int w = recorderFor(lo, hi, gTreble); w >= 0) {
      for (RecorderNote& x : n) x.which = w;
      return 1;
    }
  }
  static const double kBreath = knob("PJ_RECORDER_BREATH", 0.4);
  int phrases = 0;
  size_t a = 0;
  double end = -1e9;
  bool last = false;
  for (size_t i = 0; i < n.size(); ++i) {
    if (i > a && n[i].on > n[i - 1].on + 0.03 && (n[i].on - end >= kBreath || (last && n[i].on - end >= -0.05))) {
      phrases += choose(n, a, i);
      a = i;
      last = false;
    }
    end = std::max(end, n[i].off);
    last = n[i].last || (last && n[i].on <= n[i - 1].on + 0.03);  // (any note of a chord)
  }
  return phrases + choose(n, a, n.size());
}

}  // namespace pajupilli
