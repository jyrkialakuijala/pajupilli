#include "basstune.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace pajupilli {

namespace {
const BassTuning kBassTunings[] = {
    {"standard", 4, {28, 33, 38, 43, 0}},
    {"dropd", 4, {26, 33, 38, 43, 0}},
    {"five", 5, {23, 28, 33, 38, 43}},
};
const char* const kNote[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
std::string keyName(int k) { return std::string(kNote[((k % 12) + 12) % 12]) + std::to_string(k / 12 - 1); }
}  // namespace

std::string BassTuning::label() const {
  if (strings == 5) return "five-string (B0 E1 A1 D2 G2)";
  if (open[0] == 26) return "drop D (D1 A1 D2 G2)";
  return "standard (E1 A1 D2 G2)";
}

const BassTuning* findBassTuning(const char* name) {
  for (const BassTuning& t : kBassTunings)
    if (std::strcmp(t.name, name) == 0) return &t;
  return nullptr;
}

BassTuning forcedBassTuning(bool* forced) {
  *forced = false;
  const char* e = std::getenv("PJ_EBASS_TUNING");
  if (!e || !*e || std::strcmp(e, "auto") == 0) return BassTuning();
  if (const BassTuning* f = findBassTuning(e)) {
    *forced = true;
    return *f;
  }
  std::fprintf(stderr, "PJ_EBASS_TUNING=%s: no such tuning (auto standard dropd five)\n", e);
  return BassTuning();
}

BassTuning& planBassTuning() {
  static thread_local BassTuning t;
  return t;
}

BassTuneChoice chooseBassTuning(const BassTuneInput& in) {
  BassTuneChoice c;
  const int n = int(in.part.size());
  for (const TuneNote& x : in.part) {
    c.lowest = std::min(c.lowest, x.key);
    if (x.key >= 23 && x.key <= 25) ++c.under;
    else if (x.key == 26 || x.key == 27) ++c.d;
    else if (x.key < 23) ++c.below;
  }
  const double dShare = n ? double(c.d) / n : 0;
  // A modern part: pop or electronic, the active slap bass (GM 38). (A jazz piece is not read as fusion: the user's jazz files
  // put a walking line on GM 34-36 with a D1 or two; a player keeps his four strings and drops the E.)
  const bool modern = in.pop || std::strcmp(in.inst, "slap-bass-2") == 0;
  char b[200];
  const BassTuning* t = findBassTuning("standard");
  if (c.under > 0) {
    t = findBassTuning("five");
    std::snprintf(b, sizeof b, "%d note%s under D1 (down to %s): the low B string", c.under, c.under == 1 ? "" : "s", keyName(std::max(23, c.lowest)).c_str());
  } else if (c.d > 0 && modern) {
    t = findBassTuning("five");
    std::snprintf(b, sizeof b, "D1/D#1 %d times (%.1f %% of %d) in a %s part: the five-string", c.d, 100 * dShare, n,
                  in.pop ? "pop" : "modern slap");
  } else if (c.d > 0 && in.amped) {
    t = findBassTuning("dropd");
    std::snprintf(b, sizeof b, "D1/D#1 %d times (%.1f %% of %d) in a rock part: drop D", c.d, 100 * dShare, n);
  } else if (c.d > 0 && dShare <= 0.10) {
    t = findBassTuning("dropd");
    std::snprintf(b, sizeof b, "D1/D#1 rare, %d times (%.1f %% of %d): the E string tuned down, drop D", c.d, 100 * dShare, n);
  } else if (c.d > 0) {
    t = findBassTuning("five");
    std::snprintf(b, sizeof b, "D1/D#1 often, %d times (%.1f %% of %d): the five-string", c.d, 100 * dShare, n);
  } else {
    std::snprintf(b, sizeof b, "nothing under E1");
  }
  c.t = *t;
  c.why = b;
  if (c.below > 0) {
    char e[96];
    std::snprintf(e, sizeof e, "; %d under B0 still an octave up", c.below);
    c.why += e;
  }
  bool forced;
  const BassTuning f = forcedBassTuning(&forced);
  if (forced) {
    c.summary = f.label() + " (PJ_EBASS_TUNING; the director's: " + c.t.label() + ", " + c.why + ")";
    c.t = f;
  } else {
    c.summary = c.t.label() + " (" + c.why + ")";
  }
  return c;
}

}  // namespace pajupilli
