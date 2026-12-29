// Every opening, return and glimpse of every scene, at 11 energies and 11 humours, against the rules in scenes.h: it ends on the dominant, leaves the hole
// and the pickup's two beats free, every player's note is in their range, no line's notes overlap, and the band's manner is what it was at the page's
// opening settings. And every ending of every song: it closes on the tune's first chord, no line is louder than the one before it or than the tune.
// scenes_test [show]
#include <numeric>
#include <set>
#include <cstdio>
#include <cstring>
#include "barbershop.h"
#include "endings.h"
#include "phrasing.h"
#include "scenes.h"
using namespace swing;
int main(int argc, char** argv) {
  const bool show = argc > 1 && !std::strcmp(argv[1], "show");
  int bad = 0, seen = 0, notes = 0;
  double least = 1e9, most = 0;
  const auto fail = [&](const char* what, const Character& c, int stage, double at) { if (++bad < 30) std::printf("BAD scene %d energy %.1f humour %.1f stage %d, beat %.2f: %s\n", c.scene, c.energy, c.humour, stage, at, what); };
  // Written ranges as sounding keys: clarinet, altos, tenors, baritone (reeds.h's seats).
  static constexpr int kLow[kReeds] = {50, 49, 49, 44, 44, 37}, kHigh[kReeds] = {91, 81, 81, 76, 76, 69};
  const auto check = [&](const Passage& p, const Character& c, int stage, double tempo, double stop) {
    ++seen;
    if (int(p.chords.size()) != 2 * p.bars) fail("chords", c, stage, 0);
    const Chord last = p.at(4 * p.bars - 0.1);
    if (!p.closes && (last.root != (10 + kKey + 12) % 12 || last.quality != kSeven)) fail("does not end on the dominant", c, stage, 0);
    if (p.closes && (last.root != 3 + kKey || (last.quality != kSix && !(last.quality == kSuspended && stage == kClarinetsNight)))) fail("does not close at home", c, stage, 0);
    for (const Line& l : p.lines) {
      double end = -1;
      for (size_t i = 0; i < l.notes.size(); ++i) {
        const Note& n = l.notes[i];
        ++notes;
        if (n.at < end - 1e-6) fail("notes overlap", c, stage, n.at);
        end = n.at + n.len;
        if (n.at < 0 || end > stop + (l.who == kLatecomer ? 0.4 : 0) + 1e-6) fail("sounds in the hole or the pickup", c, stage, n.at);
        if (l.who == kSolo) { if (n.key < kLow[l.seat] || n.key > kHigh[l.seat]) fail("a soloist's range", c, stage, n.at); continue; }
        if (l.who == kLows) { if (n.key < kLow[kTenor2] || n.key > kHigh[kTenor2] || n.key - 12 < kLow[kBaritone]) fail("the low reeds' range", c, stage, n.at); continue; }
        if (l.who == kHighs) { const auto v = closeUnder(n.key, p.at(n.at)); if (v[0] > kHigh[kAlto1] || v[1] < kLow[kAlto2] || v[2] < kLow[kTenor1] || v[2] > kHigh[kTenor1]) fail("the high reeds' range", c, stage, n.at); continue; }
        if (l.who == kFloat) { if (n.key < 50 || n.key > 91) fail("clarinet's range", c, stage, n.at); continue; }
        if (l.who == kHorn) { if (n.key < 60 || n.key > 82) fail("the trumpet's range", c, stage, n.at); continue; }
        if (l.who == kLatecomer) continue;
        for (int v = 0; v < kVoicings; ++v) {
          const Section s = voiced(n.key, p.at(n.at), l.who == kRiff ? kUnison : Voicing(v));
          for (int k = 0; k < kReeds; ++k) if (s[size_t(k)] >= 0 && (s[size_t(k)] < kLow[k] || s[size_t(k)] > kHigh[k])) fail("a reed's range", c, stage, n.at);
        }
        if (l.who == kCall) {
          const Ring q = barbershop(n.key - 12, p.at(n.at), 46);
          if (q.key[kLowMan] < 40 || q.key[kTopTenor] > 76 || q.key[kLeadMan] > 70) fail("the quartet's range", c, stage, n.at);
        }
      }
    }
    // Nobody has two notes at once, whatever lines they are in (the clarinet is in the calls too, the page's voicing decides).
    static constexpr unsigned kWho[] = {62, 63, 1, 16, 48, 14, 0};
    const auto who = [&](const Line& l) { return l.who == kSolo ? 1u << l.seat : l.who == kHorn ? 1u << kReeds : kWho[l.who]; };
    for (size_t a = 0; a < p.lines.size(); ++a)
      for (size_t b = 0; b < a; ++b)
        if (who(p.lines[a]) & who(p.lines[b]))
          for (const Note& x : p.lines[a].notes) for (const Note& y : p.lines[b].notes) if (x.at < y.at + y.len - 1e-6 && y.at < x.at + x.len - 1e-6) fail("two notes at once for one player", c, stage, x.at);
    // The bass's own bars: within its range, no note over the next, one release and at least two times the same in an opening (one in the shortest).
    if (!p.bass.empty()) {
      if (int(p.bass.size()) != p.bars) fail("the bass's bars", c, stage, 0);
      int same = 0, out = 0;
      for (int b = 0; b < p.bars && b < int(p.bass.size()); ++b) {
        if (p.bass[size_t(b)] != kFigure && p.bass[size_t(b)] != kRelease) continue;
        if (b >= (p.opens ? p.figure.first : 0)) ++(p.bass[size_t(b)] == kFigure ? same : out);
        const auto& bar = p.bass[size_t(b)] == kFigure ? p.figure.bar : p.figure.release;
        const std::vector<int> keys = keysOf(bar, p.at(4 * b), p.at(std::min(4 * b + 4, 4 * p.bars - 1)));
        for (size_t i = 0; i < bar.size(); ++i) {
          if (keys[i] < kBassLow || keys[i] > kBassHigh) fail("the bass's range", c, stage, 4 * b + bar[i].at);
          if (bar[i].at + bar[i].len > (i + 1 < bar.size() ? bar[i + 1].at : 4) - 0.02) fail("the bass's notes overlap", c, stage, 4 * b + bar[i].at);
        }
      }
      if (p.opens && (out != 1 || same < (p.bars > 4 ? 2 : 1))) fail("the bass's bar is not repeated and released", c, stage, same);
    }
    for (const Sound& x : p.sounds) if (x.at < 0 || x.at >= 4 * p.bars || x.level <= 0 || x.level > 1.3 || x.near < 0 || x.near > 1) fail("a sound's place or level", c, stage, x.at);
    (void)tempo;
  };
  for (int d = 0; d < kDances; ++d)
  for (int s = 0; s < kScenes; ++s)
    for (int e = 0; e <= 10; ++e)
      for (int h = 0; h <= 10; ++h) {
        const Character c{e / 10.0, h / 10.0, Scene(s), Dance(d)};
        const double tempo = mannerOf(c).tempo;
        for (int stage = 0; stage <= 3; ++stage) {
          const Passage p = compose(c, tempo, stage, stage == 0);
          if (p.groove.size() != size_t(p.bars) || p.stretch.size() != size_t(p.bars)) fail("bars", c, stage, 0);
          check(p, c, stage, tempo, 4 * p.bars - 2.5);
          double beats = 0;
          for (double x : p.stretch) beats += 4 * x;
          if (stage == 0) least = std::min(least, beats * 60 / tempo), most = std::max(most, beats * 60 / tempo);
          if (stage < 3) check(glimpse(c, tempo, stage), c, stage, tempo, 1.8);
          if (show && d == 0 && (e == 1 || e == 3 || e == 9) && h == 5 && stage != 2) {
            std::printf("scene %d energy %.1f stage %d: %d bars at %.0f\n", s, c.energy, stage, p.bars, tempo);
            for (const Line& l : p.lines) { std::printf("  %-9s", (const char* const[]){"riff", "call", "float", "latecomer", "lows", "highs", "solo", "horn"}[l.who]); for (const Note& n : l.notes) std::printf(" %.2f:%d", n.at, n.key); std::printf("\n"); }
            std::printf("  sounds   "); for (const Sound& x : p.sounds) std::printf(" %.2f:%d", x.at, x.what); std::printf("\n");
          }
        }
      }
  double shortest = 1e9, longest = 0;
  bool chosen[kEndings] = {}, lands[12] = {};
  std::set<double> words;
  for (int d = 0; d < kDances; ++d)
    for (int s = 0; s < kScenes; ++s)
      for (int e = 0; e <= 10; ++e)
        for (int w = 0; w < kEndings; ++w)
          for (int chorus = 0; chorus < (w == kBySong ? 3 : w == kClarinetsNight ? 60 : 1); ++chorus) {
            const Character c{e / 10.0, (s % 11) / 10.0, Scene(s), Dance(d)};
            const double tempo = mannerOf(c).tempo;
            const Passage p = ending(c, tempo, chorus, Ending(w), uint64_t(chorus));  // (the clarinet's: 60 of its trumpet's last words)
            if (w == kBySong) chosen[endingOf(c, chorus)] = true;
            if (p.groove.size() != size_t(p.bars) || p.stretch.size() != size_t(p.bars)) fail("bars", c, w, 0);
            check(p, c, w, tempo, 4 * p.bars);
            double before = 0, beats = 0;
            for (const Line& l : p.lines) { if (l.weight > before + 1e-9 || l.weight > -2 + 1e-9) fail("an ending's line is loud", c, w, l.notes[0].at); before = l.weight; }
            if (w == kClarinetsNight) {
              const Note& n = p.lines.back().notes.back();
              lands[((n.key - kKey) % 12 + 9) % 12] = true, words.insert(std::accumulate(p.lines.back().notes.begin(), p.lines.back().notes.end(), 0.0, [](double a, const Note& b) { return std::fmod(a * 31 + b.key + b.len, 1e9); }));
              if (n.len < 2) fail("the trumpet's last note is short", c, w, n.at);
            }
            for (double x : p.stretch) beats += 4 * x;
            const double secs = beats * 60 / tempo, held = 4 * p.stretch.back() * 60 / tempo;
            shortest = std::min(shortest, secs), longest = std::max(longest, secs);
            if (held < 3 - 1e-6 || held > 5 + 1e-6) fail("the last chord's time", c, w, held);
          }
  for (int w = kOnceMore; w < kEndings; ++w) if (!chosen[w]) ++bad, std::printf("BAD no song chooses ending %d\n", w);
  for (int d : {4, 5, 9, 11, 2}) if (!lands[d]) ++bad, std::printf("BAD the trumpet never lands %d over the root\n", d);
  if (words.size() < 40) ++bad;
  std::printf("the trumpet has %d last words in 60\n", int(words.size()));
  std::printf("endings last %.1f to %.1f s\n", shortest, longest);
  const Manner m = mannerOf(0.34, 0.5);
  if (m.tempo != 92 || std::abs(m.swing - 0.64) > 1e-9 || std::abs(m.late - 0.012) > 1e-9 || m.bounce != 1 || m.connect != 1 || m.phrasing != 1 || m.move != 1 || m.vibrato != 1 || std::abs(m.loose - 0.35) > 1e-9 || std::abs(m.swell - 0.5) > 1e-9) ++bad, std::printf("BAD the manner at the opening settings\n");
  std::printf("%d passages, %d notes, %d wrong; openings last %.1f to %.1f s\n", seen, notes, bad, least, most);
  return bad > 0;
}
