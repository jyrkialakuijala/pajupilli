#include "compass.h"

#include <algorithm>
#include <cstdlib>

#include "heard.h"

namespace pajupilli {

namespace {
thread_local CompassTally* gScope = nullptr;

std::string keyName(int k) {
  static const char* kNames[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
  return strf("%s%d", kNames[((k % 12) + 12) % 12], k / 12 - 1);
}
}  // namespace

CompassScope::CompassScope(CompassTally* t) : prev_(gScope) { gScope = t; }
CompassScope::~CompassScope() { gScope = prev_; }

void compassNote(Compass what, int key, int lo, int hi, int to) {
  if (!gScope) return;
  CompassTally& t = *gScope;
  int i = int(what);
  bool under = key < lo;
  const bool again = key >= 0 && key < 128 && t.moved[key];
  if (again) {
    // (moved before, the ensemble's octaves: the same note, now where its player has it; counted
    // once, as what became of it, under or over the file's key as first counted)
    const int was = std::abs(t.moved[key]) - 1;
    under = t.moved[key] > 0;
    t.moved[key] = 0;
    --(under ? t.under : t.over)[was];
    if (what == Compass::kFolded && was != i) i = was;  // (a clamp or a drop moved on by octaves: still that)
  }
  // (the farthest key the file asked, as first counted: the notes named, not only counted)
  if (!again && key >= 0 && key < 128) {
    if (under) t.lowest[i] = std::min(t.lowest[i], key);
    else t.highest[i] = std::max(t.highest[i], key);
  }
  ++(under ? t.under : t.over)[i];
  t.lo[i] = lo;
  t.hi[i] = hi;
  if (to >= 0 && to < 128) t.moved[to] = static_cast<signed char>((under ? 1 : -1) * (i + 1));
}

void compassPlain(int key) {
  if (gScope && key >= 0 && key < 128) gScope->moved[key] = 0;
}

void compassChord(bool moved, int n) {
  if (gScope) (moved ? gScope->chordMoved : gScope->chordDropped) += n;
}

bool CompassTally::any() const {
  if (chordMoved > 0 || chordDropped > 0) return true;
  for (int i = 0; i < kKinds; ++i)
    if (under[i] > 0 || over[i] > 0) return true;
  return false;
}

std::string CompassTally::say(int notes) const {
  if (!any()) return "";
  static const char* kUnder[kKinds] = {"not played", "folded up by octaves", "played at it"};
  static const char* kOver[kKinds] = {"not played", "folded down by octaves", "played at it"};
  std::string s = strf("of %d note%s", notes, notes == 1 ? "" : "s");
  bool said = false;
  for (int i = 0; i < kKinds; ++i)
    if (under[i] > 0) {
      s += strf("%s%d under %s, %s (from %s), %s", said ? "; " : ": ", under[i], said ? "it" : "its compass", keyName(lo[i]).c_str(),
                keyName(lowest[i] < 128 ? lowest[i] : lo[i]).c_str(), kUnder[i]);
      said = true;
    }
  for (int i = 0; i < kKinds; ++i)
    if (over[i] > 0) {
      s += strf("%s%d over %s, %s (to %s), %s", said ? "; " : ": ", over[i], said ? "it" : "its compass", keyName(hi[i]).c_str(),
                keyName(highest[i] >= 0 ? highest[i] : hi[i]).c_str(), kOver[i]);
      said = true;
    }
  if (chordMoved > 0 || chordDropped > 0) {
    s += strf("%s%d in chords not as written", said ? "; " : ": ", chordMoved + chordDropped);
    if (chordMoved > 0) s += strf(", %d moved an octave", chordMoved);
    if (chordDropped > 0) s += strf(", %d not played", chordDropped);
  }
  return s;
}

}  // namespace pajupilli
