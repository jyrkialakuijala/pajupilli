#include "cowbellplan.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>

#include "knob.h"

namespace pajupilli {

namespace {

// Is there a time in the sorted v within w (s) of t?
bool near(const std::vector<double>& v, double t, double w) {
  auto it = std::lower_bound(v.begin(), v.end(), t - w);
  return it != v.end() && *it <= t + w;
}

}  // namespace

std::vector<CowbellStroke> planCowbell(const std::vector<DrumPlanNote>& notes, const std::vector<DrumTempo>& tempo, std::string* summary,
                                       double barBeats, bool compound) {
  // (PJ_COWBELL_METER 0: every bar four quarters from the song's start, as before)
  if (barBeats < 0.5 || knob("PJ_COWBELL_METER", 1) <= 0) barBeats = 4, compound = false;
  std::vector<int> idx;
  for (int i = 0; i < int(notes.size()); ++i)
    if (notes[i].drum && notes[i].key == 56) idx.push_back(i);
  const int n = int(idx.size());
  std::vector<CowbellStroke> out(n);
  for (int j = 0; j < n; ++j) out[j].velocity = notes[idx[j]].velocity;
  if (n == 0 || knob("PJ_COWBELL_PLAN", 1) <= 0) return out;

  // The tempo map: the quarter notes at a time, and how long one lasts there.
  auto seg = [&](double t) -> const DrumTempo* {
    const DrumTempo* s = nullptr;
    for (const DrumTempo& x : tempo)
      if (x.t <= t) s = &x;
    return s ? s : tempo.empty() ? nullptr : &tempo[0];
  };
  auto beatAt = [&](double t) {
    const DrumTempo* s = seg(t);
    return s ? s->beat + (t - s->t) / s->len : t / 0.5;
  };
  auto beatLen = [&](double t) {
    const DrumTempo* s = seg(t);
    return s ? s->len : 0.5;
  };

  // What the band plays, for listening: the clave, the bass drum, the snare, the bass's notes.
  std::vector<double> clave, kick, snare, bass, pitched;
  std::vector<std::pair<double, int>> pitchedVel;
  int latinN = 0;
  for (const DrumPlanNote& x : notes) {
    if (x.drum) {
      if (x.key == 75) clave.push_back(x.t);
      if (x.key == 35 || x.key == 36) kick.push_back(x.t);
      if (x.key == 38 || x.key == 40) snare.push_back(x.t);
      latinN += (x.key >= 60 && x.key <= 66) || x.key == 75 || x.key == 73 || x.key == 74;
    } else {
      if (x.key < 48) bass.push_back(x.t);
      pitchedVel.push_back({x.t, x.velocity});
    }
  }
  const bool latin = latinN >= 16;           // a Latin band's percussion: the bell is held in the hand
  const bool backbeat = snare.size() >= 16;  // a kit's groove with a snare

  // The file's velocities: do they say something (two levels or more, apart), or are they flat?
  std::map<int, int> hist;
  double mean = 0;
  for (int j = 0; j < n; ++j) { ++hist[out[j].velocity]; mean += out[j].velocity; }
  mean /= n;
  int most = 0;
  for (const auto& [v, c] : hist) most = std::max(most, c);
  double sd = 0;
  for (int j = 0; j < n; ++j) sd += (out[j].velocity - mean) * (out[j].velocity - mean);
  sd = std::sqrt(sd / n);
  const bool flat = most >= 0.85 * n || sd < 3;

  // Where the notes lie on the file's grid: sixteenths, triplets, or neither (a transcription).
  std::vector<double> beat(n), ph(n);
  int offGrid = 0, trip = 0;
  for (int j = 0; j < n; ++j) {
    beat[j] = beatAt(notes[idx[j]].t);
    ph[j] = beat[j] - std::floor(beat[j]);
    const double d16 = std::fabs(ph[j] * 4 - std::round(ph[j] * 4)) / 4, d3 = std::fabs(ph[j] * 3 - std::round(ph[j] * 3)) / 3;
    offGrid += std::min(d16, d3) > 0.05;
    trip += d3 < 0.03 && d16 > 0.06;
  }
  const bool triplets = trip > 0.3 * n;
  const bool transcription = flat && offGrid > 0.35 * n;

  // A time-line, the asymmetric cycle a whole ensemble hangs on (the 12/8 bell and its five-stroke clave, the son and the rumba
  // clave, the tresillo, the cinquillo; from any of its strokes): even, open and at one place, only the bar's first on the mouth.
  // PJ_COWBELL_TIMELINE 0: ranked by the bar's beats, as any bell.
  bool timeline = false;
  if (static const bool kLine = knob("PJ_COWBELL_TIMELINE", 1) > 0; kLine && !transcription) {
    static const std::vector<std::vector<int>> kLines = {{2, 2, 1, 2, 2, 2, 1}, {2, 2, 3, 2, 3}, {3, 3, 4, 2, 4}, {3, 4, 3, 2, 4}, {3, 3, 2}, {2, 1, 2, 1, 2}};
    for (const double step : {1 / 4.0, 1 / 3.0, 1 / 2.0})
      for (const std::vector<int>& line : kLines) {
        const int m = int(line.size());
        std::vector<int> gap;  // (in steps; 0: off them)
        for (int j = 1; j < n; ++j) {
          const double g = (beat[j] - beat[j - 1]) / step;
          gap.push_back(std::fabs(g - std::round(g)) < 0.2 && g < 9 ? int(std::lround(g)) : 0);
        }
        std::vector<char> in(gap.size(), 0);
        for (int j = 0; j + m <= int(gap.size()); ++j)
          for (int r = 0; r < m; ++r) {
            bool same = true;
            for (int i = 0; i < m && same; ++i) same = gap[j + i] == line[(r + i) % m];
            if (same) std::fill(in.begin() + j, in.begin() + j + m, 1);
          }
        timeline |= int(gap.size()) >= 4 * m && std::count(in.begin(), in.end(), 1) >= 0.7 * gap.size();
      }
  }

  // Two notes within 25 ms: a doubled note is played once, the louder of the two (of equals the first); a softer note
  // before a louder one, where the velocities say something, is a flam's grace, and both are played.
  std::vector<char> drop(n, 0), grace(n, 0);
  for (int j = 1, last = 0; j < n; ++j) {
    const double d = notes[idx[j]].t - notes[idx[last]].t;
    if (d < 0.025) {
      if (!flat && !transcription && d >= 0.005 && out[j].velocity > out[last].velocity) grace[last] = 1;
      else if (out[j].velocity > out[last].velocity) drop[last] = 1;
      else { drop[j] = 1; continue; }
    }
    last = j;
  }
  // A transcription's isolated note (fewer than three others within four bars): off the beat it is likely misheard, skipped.
  std::vector<char> lone(n, 0);
  if (transcription)
    for (int j = 0; j < n; ++j) {
      int around = 0;
      for (int k = 0; k < n; ++k) around += k != j && std::fabs(beat[k] - beat[j]) < 16;
      if (around < 3) lone[j] = 1, drop[j] |= std::fabs(ph[j] - std::round(ph[j])) > 0.08;
    }
  auto played = [&](int j, int way) {  // (the next stroke really played either way, a grace no stroke of its own; n or -1: none)
    for (j += way; j >= 0 && j < n && (drop[j] || grace[j]);) j += way;
    return j;
  };

  // Each note's weight as an accent (S): its place in the bar (4/4 from the
  // song's start), what it lands with, the file's velocity.
  std::vector<double> S(n);
  std::vector<int> beatInBar(n), sub(n);  // sub: 0 the beat, 2 the "&", 1 / 3 the sixteenths (triplets: 1, 2)
  for (int j = 0; j < n; ++j) {
    const double t = notes[idx[j]].t, bl = beatLen(t);
    const int div = triplets ? 3 : 4;
    int g = int(std::lround(ph[j] * div));
    const long b = long(std::floor(beat[j])) + (g == div);
    g %= div;
    // (the quarter's place in its bar: `inBar` quarters after the bar line)
    const double inBar = b - std::floor((b + 1e-6) / barBeats) * barBeats;
    beatInBar[j] = int(std::lround(inBar));
    sub[j] = triplets ? (g == 0 ? 0 : g == 2 ? 2 : 1) : g;
    static const double kBeat[4] = {1.0, 0.6, 0.85, 0.6};
    double w = sub[j] == 0 ? barBeats == 4 ? kBeat[beatInBar[j] & 3] : beatInBar[j] == 0 ? 1.0 : 0.6 : sub[j] == 2 ? 0.4 : 0.2;
    if (compound && !triplets) {  // (6/8, 9/8, 12/8: the dotted quarters the beats, the eighths between them light)
      const double at = beat[j] - std::floor((beat[j] + 0.06) / barBeats) * barBeats, e = at * 2, near8 = std::round(e);
      const long i8 = long(near8);
      w = std::fabs(e - near8) > 0.12 ? 0.2 : i8 == 0 ? 1.0 : i8 % 3 == 0 ? 0.8 : 0.4;
    }
    if (transcription) w = 0.5;  // (the file's grid is not the music's)
    if (latin && near(clave, t, 0.03)) w += 0.35;
    if (near(kick, t, 0.03)) w += 0.2;
    if (const int p = played(j, -1); p < 0 || t - notes[idx[p]].t > 0.9 * bl) w += 0.15;  // the first after a gap
    if (!flat) {
      // (an accent against the bell's own strokes within two bars either side, not the whole song's mean: a loud
      // section is a level, not an accent on every stroke. PJ_COWBELL_LOCALMEAN 0: the song's, as before)
      static const bool kLocal = knob("PJ_COWBELL_LOCALMEAN", 1) > 0;
      double m1 = mean, s1 = sd;
      if (kLocal) {
        double a = 0, a2 = 0;
        int c = 0;
        const double reach = 2 * barBeats;
        for (int k = 0; k < n; ++k)
          if (!drop[k] && std::fabs(beat[k] - beat[j]) <= reach) a += out[k].velocity, a2 += double(out[k].velocity) * out[k].velocity, ++c;
        if (c >= 4) m1 = a / c, s1 = std::sqrt(std::max(0.0, a2 / c - m1 * m1));
      }
      w += 0.35 * std::clamp((out[j].velocity - m1) / std::max(8.0, s1), -2.0, 2.0);
    }
    S[j] = w;
  }

  // The bandsman's level: what the pitched parts play around a moment (a second either side).
  auto bandVel = [&](double t) {
    double sum = 0;
    int c = 0;
    auto it = std::lower_bound(pitchedVel.begin(), pitchedVel.end(), std::make_pair(t - 1, -1));
    for (; it != pitchedVel.end() && it->first <= t + 1; ++it) { sum += it->second; ++c; }
    return c >= 3 ? sum / c : 90.0;
  };

  // (the band's usual level about the bell's strokes: their median)
  double usual = 90;
  {
    std::vector<double> bv;
    for (int j = 0; j < n; ++j)
      if (!drop[j]) bv.push_back(bandVel(notes[idx[j]].t));
    if (!bv.empty()) {
      std::nth_element(bv.begin(), bv.begin() + bv.size() / 2, bv.end());
      usual = bv[bv.size() / 2];
    }
  }

  int count[4] = {}, muted = 0, skipped = 0, rings = 0;
  for (int j = 0; j < n; ++j) {
    const double t = notes[idx[j]].t, bl = beatLen(t);
    CowbellStroke& o = out[j];
    if (drop[j]) { o.skip = true; ++skipped; continue; }
    // Ranked among the notes of its bar (a transcription: of two beats either side).
    double lower = 0;
    int others = 0;
    const double b0 = transcription ? beat[j] - 2 : std::floor((beat[j] + 0.125) / barBeats) * barBeats, b1 = transcription ? beat[j] + 2 : b0 + barBeats;
    for (int k = 0; k < n; ++k) {
      if (k == j || drop[k] || grace[k] || beat[k] < b0 - 0.125 || beat[k] >= b1 - 0.125) continue;
      ++others;
      lower += S[k] < S[j] - 1e-6 ? 1 : S[k] <= S[j] + 1e-6 ? 0.5 : 0;
    }
    const double q = others ? lower / others : std::clamp(S[j], 0.0, 1.0);
    const double score = 0.5 * q + 0.5 * std::clamp(S[j], 0.0, 1.0);
    int place = score >= 0.72 ? 0 : score >= 0.55 ? 1 : score >= 0.35 ? 2 : 3;
    double vel = o.velocity;
    // A rock or funk groove: on the snare's backbeat the bell locks with it, softer and nearer the crown.
    const bool onSnare = backbeat && !latin && near(snare, t, 0.03);
    if (onSnare) place = std::min(3, place + 1);
    if (lone[j]) place = 2, vel *= 0.7;  // (on the beat: played soft on the body)
    if (grace[j]) place = 2;              // (a flam's grace: light, on the body)
    // The hand: on a held bell the lower fingers press the face or lift off, a choice of its own
    // beside mouth or top (four tones: open or muted, mouth or top): open for an accent, or a
    // note with room to ring (a beat or more to the next); pressed for the in-between notes
    // that come quick (half a beat or less), so they do not smear; lightly between. A kit's
    // bell (mounted, taped inside) has no hand: a little muted off the mouth. The last
    // stroke before a rest rings.
    const int next = played(j, 1);
    const double gap = grace[j] ? 0 : next < n ? (notes[idx[next]].t - t) / bl : 99;
    int mute;
    if (latin) mute = score >= 0.72 || gap >= 0.9 ? 0 : gap <= 0.55 && score < 0.55 ? 2 : 1;
    else mute = place >= 2 ? 1 : 0;
    if (timeline && !grace[j]) mute = 0, place = sub[j] == 0 && beatInBar[j] == 0 ? 0 : 1;
    if (gap > 1.9) { mute = 0; ++rings; }  // (a tenth of a beat's room: a hand's timing, a sum's rounding)
    // The level: the file's own where it says something; else the stroke's role, near the band's.
    if (flat) {
      static const double kRole[4] = {1.0, 0.92, 0.85, 0.78};
      // (and with the band as it grows and falls, half its way. PJ_COWBELL_FOLLOW 0: only not over it, as before)
      static const double kFollow = knob("PJ_COWBELL_FOLLOW", 0.5);
      const double band = bandVel(t);
      vel = std::min(vel + kFollow * (band - usual), band + 25) * (timeline ? 1.0 : kRole[place]);
      if (place == 0 && sub[j] == 0 && beatInBar[j] == 0 && !transcription) vel *= 1.06;
      if (onSnare && !timeline) vel *= 0.92;
    }
    o.velocity = std::clamp(int(std::lround(vel)), 1, 127);
    o.key = (latin ? kKeyCowbellStroke0 : kKeyCowbellMounted0) + 4 * place + mute;
    ++count[place];
    muted += mute > 0;
  }
  if (summary) {
    char buf[400];
    std::snprintf(buf, sizeof buf,
                  "  (the cowbell: %d notes, %s, %s%s%s%s; mouth %d, lip %d, body %d, crown %d; %d muted (%s), %d left to ring, %d skipped)",
                  n, latin ? "held in the hand (a Latin band)" : "mounted on the kit", flat ? "flat velocities" : "the file's velocities as its accents",
                  transcription ? ", a transcription (off the grid)" : "", triplets ? ", on triplets" : "", timeline ? ", a time-line" : "", count[0], count[1], count[2], count[3],
                  muted, latin ? "the hand" : "the tape inside", rings, skipped);
    *summary = buf;
  }
  return out;
}

}  // namespace pajupilli
