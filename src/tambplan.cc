#include "tambplan.h"
#include "iqa.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "knob.h"
#include "rng.h"
#include "streams.h"

namespace pajupilli {

namespace {

// Is there a time in the sorted v within [t - before, t + after]?
bool near(const std::vector<double>& v, double t, double before, double after) {
  auto it = std::lower_bound(v.begin(), v.end(), t - before);
  return it != v.end() && *it <= t + after;
}
int countIn(const std::vector<double>& v, double t0, double t1) {
  return int(std::lower_bound(v.begin(), v.end(), t1) - std::lower_bound(v.begin(), v.end(), t0));
}

}  // namespace

std::vector<TambPlanned>& tambourinePlan() {
  static std::vector<TambPlanned> plan;
  return plan;
}

const TambPlanned* plannedTambourine(double t) {
  const std::vector<TambPlanned>& p = tambourinePlan();
  const TambPlanned* best = nullptr;
  double bd = 0.03;
  auto it = std::lower_bound(p.begin(), p.end(), t - 0.03, [](const TambPlanned& a, double x) { return a.t < x; });
  for (; it != p.end() && it->t <= t + 0.03; ++it)
    if (!it->skip && std::fabs(it->t - t) <= bd) { bd = std::fabs(it->t - t); best = &*it; }
  return best;
}

std::vector<TambPlanned> planTambourine(const std::vector<DrumPlanNote>& notes, const std::vector<DrumTempo>& tempo,
                                        const TambDirection& dir, std::string* summary) {
  std::vector<int> idx;
  for (int i = 0; i < int(notes.size()); ++i)
    if (notes[i].drum && notes[i].key == 54) idx.push_back(i);
  const int n = int(idx.size());
  std::vector<TambPlanned> out(n);
  for (int j = 0; j < n; ++j) {
    out[j].t = notes[idx[j]].t;
    out[j].velocity = notes[idx[j]].velocity;
  }
  if (n == 0) return out;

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

  // Listening: what the band plays.
  std::vector<double> hats, ride, crash, snare, shakers, upper, pitchedT;
  std::vector<int> pitchedV;
  for (const DrumPlanNote& x : notes) {
    if (x.drum) {
      if (x.key == 42 || x.key == 44 || x.key == 46) hats.push_back(x.t);
      if (x.key == 51 || x.key == 53 || x.key == 59) ride.push_back(x.t);
      if (x.key == 49 || x.key == 57 || x.key == 52 || x.key == 55) crash.push_back(x.t);
      if (x.key == 38 || x.key == 40) snare.push_back(x.t);
      if (x.key == 69 || x.key == 70 || x.key == 82) shakers.push_back(x.t);
    } else {
      pitchedT.push_back(x.t);
      pitchedV.push_back(x.velocity);
      if (x.key >= 60) upper.push_back(x.t);  // (the tune's register: the voice, the lead)
    }
  }
  double songBand = 64;
  if (!pitchedV.empty()) {
    double s = 0;
    for (int v : pitchedV) s += v;
    songBand = s / pitchedV.size();
  }
  // How hard the band plays around a moment (its keys' mean velocity, a second either side).
  auto bandVel = [&](double t) {
    auto a = std::lower_bound(pitchedT.begin(), pitchedT.end(), t - 1.0) - pitchedT.begin();
    auto b = std::lower_bound(pitchedT.begin(), pitchedT.end(), t + 1.0) - pitchedT.begin();
    if (b - a < 3) return songBand;
    double s = 0;
    for (auto k = a; k < b; ++k) s += pitchedV[k];
    return s / double(b - a);
  };
  const double lastBand = pitchedT.empty() ? -1 : pitchedT.back();

  int plan = int(knob("PJ_TAMB_PLAN", 1));
  // The velocities: intent (several levels, apart) or nothing (one value).
  int vlo = 127, vhi = 0;
  std::vector<int> seen;
  for (int j = 0; j < n; ++j) {
    vlo = std::min(vlo, out[j].velocity);
    vhi = std::max(vhi, out[j].velocity);
    if (std::find(seen.begin(), seen.end(), out[j].velocity) == seen.end()) seen.push_back(out[j].velocity);
  }
  const bool intent = seen.size() >= 3 && vhi - vlo >= 20;
  // On the file's grid (a sixteenth's 0.06 beat) or a transcription's.
  int onGrid = 0;
  for (int j = 0; j < n; ++j) {
    const double q = beatAt(out[j].t) * 4;
    onGrid += std::fabs(q - std::round(q)) < 0.25;
  }
  const bool gridded = onGrid >= 0.7 * n;
  const bool transcribed = !intent && !gridded;

  int nStray = 0, nDouble = 0, nShakerLike = 0, nShakerSoft = 0, nThin = 0, nShakeRoll = 0, nThumbRoll = 0, nDown = 0, nUp = 0,
      nBack = 0, nHead = 0, nLeg = 0, nTwist = 0, nChoke = 0, nLeadIn = 0;
  if (plan <= 0) {
    for (TambPlanned& p : out) {  // (the old single stroke at the file's velocity)
      p.g.drive = TambGesture::kHead;
      p.g.striker = TambGesture::kFingers;
    }
    if (summary) *summary = "  (the tambourine: PJ_TAMB_PLAN=0, every note one stroke)";
    return out;
  }

  // Doubled notes (two within 25 ms): one.
  for (int j = 1; j < n; ++j)
    if (out[j].t - out[j - 1].t < 0.025 && !out[j - 1].skip) { out[j].skip = true; ++nDouble; }

  auto live = [&](int j) { return !out[j].skip; };
  auto prevT = [&](int j) {
    for (int k = j - 1; k >= 0; --k)
      if (live(k)) return out[k].t;
    return -1e9;
  };
  auto nextT = [&](int j) {
    for (int k = j + 1; k < n; ++k)
      if (live(k)) return out[k].t;
    return 1e9;
  };
  std::vector<double> tt;
  for (int j = 0; j < n; ++j) tt.push_back(out[j].t);

  // A transcription's stray notes: alone within two bars either side, perhaps a misheard sound,
  // perhaps real: kept, but as a player unsure of them would, soft and small (the fingertips
  // at the rim); a little more on a strong beat with the band playing out.
  std::vector<double> strayV(n, 0);
  for (int j = 0; j < n; ++j) {
    if (!transcribed || !live(j)) continue;
    const double b = beatLen(out[j].t);
    const int around = countIn(tt, out[j].t - 8 * b, out[j].t + 8 * b);
    if (around < 4) {
      const double q = beatAt(out[j].t);
      const bool strong = std::fabs(q - std::round(q)) < 0.12;
      strayV[j] = strong && bandVel(out[j].t) >= 60 && !dir.jazz ? 45 : 30;
      ++nStray;
    }
  }

  // Runs of fast notes: a roll (5 or more, each within 85 ms or a third of a beat of the last).
  for (int j = 0; j < n;) {
    if (!live(j)) { ++j; continue; }
    int e = j;
    for (int k = j + 1; k < n; ++k) {
      if (!live(k)) continue;
      const double gap = out[k].t - out[e].t;
      if (gap > std::min(0.085, beatLen(out[k].t) / 3)) break;
      e = k;
    }
    int cnt = 0;
    for (int k = j; k <= e; ++k) cnt += live(k);
    if (cnt >= 5) {
      const double b = beatLen(out[j].t);
      const double dur = out[e].t - out[j].t + (out[e].t - out[j].t) / (cnt - 1);
      TambGesture& g = out[j].g;
      const bool loud = (intent ? out[j].velocity : bandVel(out[j].t)) >= 80;
      g.drive = (dur > 1.5 * b || loud) && !(dir.classical && dur <= 1.5 * b) ? TambGesture::kShakeRoll : TambGesture::kThumbRoll;
      g.dur = float(dur);
      g.tilt = 0.9f;
      g.height = loud ? 0.6f : 0.45f;
      g.speed = 1;
      g.speed2 = intent ? float(std::clamp(double(out[e].velocity) / std::max(1, out[j].velocity), 0.5, 2.0))
                        : bandVel(out[e].t + 1) > bandVel(out[j].t) + 5 ? 1.3f : 1.0f;
      if (!intent) out[j].velocity = int(std::clamp(bandVel(out[j].t) - 10, 35.0, 100.0));
      if (dir.riqq) g.drive = TambGesture::kRash;
      (g.drive == TambGesture::kThumbRoll ? nThumbRoll : nShakeRoll)++;
      for (int k = j + 1; k <= e; ++k) out[k].skip = true;
      j = e + 1;
      continue;
    }
    j = e + 1;
  }
  // A transcription whose tambourine sounds with a shaker's notes again and again (30 % or more):
  // the transcriber heard one sound twice; those notes are the shaker's, not played.
  int withShaker = 0;
  for (int j = 0; j < n; ++j) withShaker += live(j) && transcribed && near(shakers, out[j].t, 0.02, 0.02);
  const bool shakersHeard = transcribed && withShaker >= 0.3 * n;
  if (shakersHeard)
    for (int j = 0; j < n; ++j)
      if (live(j) && near(shakers, out[j].t, 0.02, 0.02)) { out[j].skip = true; ++nShakerLike; }
  std::vector<bool> isRoll(n, false);
  for (int j = 0; j < n; ++j)
    isRoll[j] = live(j) && (out[j].g.drive == TambGesture::kShakeRoll || out[j].g.drive == TambGesture::kRash || out[j].g.drive == TambGesture::kThumbRoll);

  // The riqq: its phrases (about four bars), and how it is held in each.
  const Iqa& iq = iqaPiece();
  auto timeAt = [&](double q) {
    const DrumTempo* s = tempo.empty() ? nullptr : &tempo[0];
    for (const DrumTempo& x : tempo)
      if (x.beat <= q) s = &x;
    return s ? s->t + (q - s->beat) * s->len : q * 0.5;
  };
  const double cycQ = iq.n > 0 ? iq.n * iq.slot : 4;
  const double phraseQ = cycQ * std::max(1.0, std::ceil(16 / cycQ - 1e-6)), shiftQ = iq.n > 0 ? iq.shift : 0;
  struct RiqqPhrase { float damp = 0; bool soft = false, saj = false; double notes = 0, pitched = 0, hats = 0; double vel = 0; };
  std::vector<RiqqPhrase> phrases;
  int nDum = 0, nTek = 0, nKa = 0, nShake = 0, nRash = 0, nFill = 0, nSoft = 0, nSaj = 0;
  const int phrase0 = 1;  // (one before the first: a pickup)
  if (dir.riqq) {
    const int last = int(std::floor((beatAt(tt.back()) - shiftQ) / phraseQ));
    phrases.resize(std::max(0, last) + phrase0 + 2);
    std::vector<double> dens;
    std::vector<double> quick(hats);
    quick.insert(quick.end(), shakers.begin(), shakers.end());
    std::sort(quick.begin(), quick.end());
    for (int k = 0; k < int(phrases.size()); ++k) {
      RiqqPhrase& p = phrases[k];
      const double t0 = timeAt(shiftQ + (k - phrase0) * phraseQ), t1 = timeAt(shiftQ + (k - phrase0 + 1) * phraseQ);
      p.notes = countIn(tt, t0 - 0.03, t1 - 0.03) / phraseQ;
      p.pitched = countIn(pitchedT, t0 - 0.03, t1 - 0.03) / phraseQ;
      p.hats = countIn(quick, t0 - 0.03, t1 - 0.03) / phraseQ;
      for (int j = 0; j < n; ++j)
        if (tt[j] >= t0 - 0.03 && tt[j] < t1 - 0.03) p.vel = std::max(p.vel, double(out[j].velocity));
      if (p.pitched > 0 && p.notes > 0) dens.push_back(p.pitched);
    }
    std::sort(dens.begin(), dens.end());
    const double mid = dens.empty() ? 0 : dens[dens.size() / 2];
    bool soft = false;
    for (int k = 0; k < int(phrases.size()); ++k) {
      RiqqPhrase& p = phrases[k];
      const double t0 = timeAt(shiftQ + (k - phrase0) * phraseQ), len = beatLen(t0);
      // Soft (the fingers on the jingles) where the strokes come fast: the row's a second, or the
      // written notes'; let go again only when clearly slower; a loud band wants it more open. Nawakht's
      // two dums always.
      double rate = p.notes / len;
      if (iq.n > 0) {
        int s = 0;
        for (int i = 0; i < 2 * iq.n; ++i) s += iq.row[i] != '-' && iq.row[i] != 'r';
        if (iq.n == 9 && iq.slot * len < 0.26) s = 2 * iq.n;  // (all the sixteenths: riqqRow)
        rate = std::max(rate, s / (cycQ * len));
      }
      const bool out4 = bandVel(t0 + 2 * len) >= std::max(songBand + 8, 80.0);
      soft = rate > (soft ? 5.0 : 5.8) * (out4 ? 1.2 : 1.0) || std::strcmp(iq.name, "nawakht") == 0;
      p.soft = soft;
      // The jingles alone, no skin, under a thin place: the band's notes less than half as many as in
      // the middle of the song, and not louder.
      p.saj = mid > 0 && p.pitched > 0 && p.pitched < 0.5 * mid && bandVel(t0 + 0.5 * phraseQ * len) <= songBand + 2;
      p.damp = p.soft ? (out4 ? 0.7f : 1.0f) : 0.0f;
      if (p.notes > 0) { nSoft += p.soft; nSaj += p.saj; }
    }
  }
  auto riqqPhrase = [&](double q) -> const RiqqPhrase& {
    const int k = int(std::floor((q + 0.06 - shiftQ) / phraseQ)) + phrase0;
    return phrases[std::clamp(k, 0, int(phrases.size()) - 1)];
  };
  // The strong strokes' velocity there.
  auto riqqMain = [&](double q, double v) { return intent ? riqqPhrase(q).vel : std::max(v, 45.0); };
  // (9/8 at a dance tempo: the sixteenths all played, the ghosts filling every space)
  auto riqqRow = [&](double q) {
    const char c = iq.stroke(q);
    if (c == '-' && iq.n == 9 && iq.slot * beatLen(timeAt(q)) < 0.26) {
      const double s = (q - shiftQ) / (0.5 * iq.slot);
      if (std::fabs(s - std::round(s)) < 0.2) return 'k';
    }
    return c;
  };
  std::vector<double> lows, highs;
  bool congas = false;
  for (const DrumPlanNote& x : notes) congas |= x.drum && x.key >= 62 && x.key <= 64;
  for (const DrumPlanNote& x : notes)
    if (x.drum && x.key != 54) {
      const int side = iqaSide(x.key, congas);
      if (side > 0) lows.push_back(x.t);
      if (side < 0) highs.push_back(x.t);
    }
  auto riqqStroke = [&](double q, double t, double vel) -> char {
    if (iq.n > 0) {
      const char c = riqqRow(q);
      return c == '-' || c == 'r' ? 'k' : c;
    }
    const bool lo = near(lows, t, 0.03, 0.03), hi = near(highs, t, 0.03, 0.03);
    // (its own velocities, where they mean something: a weak note among the phrase's is a ghost whatever else
    // sounds, an accent a dum on the half bar, else a tek)
    const double q2 = q / 2, rel = intent ? vel / std::max(1.0, riqqPhrase(q).vel) : 0.8;
    const bool half = std::fabs(q2 - std::round(q2)) < 0.06, into = near(highs, t + 0.25 * beatLen(t), 0.03, 0.03);
    const double q16 = q * 4;
    const bool odd = int(std::lround(q16)) & 1;
    if (rel < 0.62) return into || odd ? 'k' : 's';
    if (lo && !hi) return 'D';
    if (hi) return 'T';
    if (intent && rel >= 0.85) return half ? 'D' : std::fabs(q - std::round(q)) < 0.12 ? 'T' : 'S';
    if (lows.empty() && highs.empty() && !intent) {
      const double q4 = q * 2;
      if (std::fabs(q4 - std::round(q4)) < 0.12) return half ? 'D' : 'T';
    }
    return into || odd ? 'k' : 's';
  };
  // A stroke's gesture and its velocity: the strong ones 85-100 % of the strong velocity, the
  // ghosts 30-50 %; velocities that mean something are kept, a ghost's no higher than 55 %.
  auto riqqGesture = [&](TambGesture& g, char c, const RiqqPhrase& p, double& v, bool free, double strong) {
    g.height = 0.5f;
    g.tilt = p.soft ? 0.8f : 0.9f;
    g.damp = p.damp;
    g.speed = g.speed2 = 1;
    double k = 1;
    switch (c) {
      case 'D': g.drive = TambGesture::kDum; k = 1.0; break;
      case 'd': g.drive = TambGesture::kDum; k = 0.86; break;
      case 'T': g.drive = TambGesture::kTek; k = 0.92; break;
      case 'X': g.drive = TambGesture::kTek; k = 1.0; g.damp = 0; g.tilt = 0.95f; break;  // (opened)
      case 't': g.drive = TambGesture::kTek; k = 0.6; break;
      case 'k': g.drive = TambGesture::kKa; k = 0.42; break;
      case 'S': g.drive = TambGesture::kTwist; k = 0.8; g.damp *= 0.5f; break;
      default:
        g.drive = p.soft ? TambGesture::kSaj : TambGesture::kAir;
        g.dir = nShake % 2 ? -1 : 1;
        k = 0.45;
        break;
    }
    if (p.saj) {  // (no skin: the brass alone, under the voice)
      if (c != 's' && c != 'S') g.drive = TambGesture::kSaj;
      g.damp = 0;
      k *= 0.8;
    }
    if (free) v = strong * k;
    else if (c == 'k' || c == 's') v = std::min(v, 0.55 * strong);
    (c == 'D' || c == 'd' ? nDum : c == 'T' || c == 'X' || c == 't' ? nTek : c == 'k' ? nKa : nShake)++;
  };

  // Which backbeat in each bar: the one with less of the tune around it (both where the band plays out).
  auto tuneAround = [&](double t, double b) { return countIn(upper, t - 0.5 * b, t + 0.5 * b); };

  for (int j = 0; j < n; ++j) {
    if (!live(j) || isRoll[j]) continue;
    TambPlanned& p = out[j];
    TambGesture& g = p.g;
    const double t = p.t, b = beatLen(t);
    const double q = beatAt(t), q16 = q * 4;
    const int pos16 = ((int(std::lround(q16)) % 16) + 16) % 16;
    const double off = std::fabs(q16 - std::round(q16));
    const bool onBeat = pos16 % 4 == 0 && off < 0.35, odd = pos16 % 2 == 1, backbeat = (pos16 == 4 || pos16 == 12) && off < 0.35;
    const double gp = (t - prevT(j)) / b, gn = (nextT(j) - t) / b;
    const double band = bandVel(t);
    const bool bandLoud = band >= std::max(songBand + 8, 80.0);
    const bool crashHere = near(crash, t, 0.03, 0.03);
    const bool shakerHere = transcribed && near(shakers, t, 0.02, 0.02);
    const bool groove = gp <= 0.6 || gn <= 0.6;
    g.speed = g.speed2 = 1;
    // How hard: the file's where it means something; else the band's loudness and the meter.
    double v = intent ? p.velocity : std::clamp(band - 12, 35.0, 100.0);
    if (strayV[j] > 0) v = std::min(v, strayV[j]);
    if (dir.jazz) v -= 10;
    if (dir.amped) v += 6;
    if (shakerHere) { v *= 0.6; ++nShakerSoft; }
    g.height = float(std::clamp(0.35 + 0.4 * (v - 40) / 70, 0.2, 0.85)) + (dir.amped ? 0.1f : 0.0f);
    g.tilt = 0.5f;
    if (dir.riqq) {
      // The riqq (planned from its row below): the stroke at this place of the cycle; without a
      // cycle what the other drums play there (a low one: a dum, a high one: a tek), else a ghost.
      const char c = riqqStroke(q, t, p.velocity);
      riqqGesture(g, c, riqqPhrase(q), v, !intent, riqqMain(q, v));
      g.push = float(iqaPiece().lean(q) * b);
    } else if (groove) {
      const double hatsNow = countIn(hats, t - 0.5 * b, t + 0.5 * b);
      // (the hi-hat already on sixteenths and the tambourine too: the in-between ones left to the hats)
      if (odd && hatsNow >= 4 && gn <= 0.3 && !intent) { p.skip = true; ++nThin; continue; }
      // (jazz: the ride and the hats hold that band; the tambourine only on the beats and the ands)
      if (dir.jazz && odd && !intent) { p.skip = true; ++nThin; continue; }
      if (dir.classical) {
        // The concert tambourine's fast strokes: loud, the fist and the knee in turn; soft, both
        // hands' fingertips with the instrument on the thigh.
        if (v >= 85) {
          if (pos16 % 2 == 0) { g.drive = TambGesture::kHead; g.striker = TambGesture::kFist; g.place = 0.8f; ++nHead; }
          else { g.drive = TambGesture::kAgainst; g.striker = TambGesture::kKnee; ++nLeg; }
          g.height = 0.3f;
        } else {
          g.drive = TambGesture::kHead;
          g.striker = TambGesture::kFingertips;
          g.fingers = 2;
          g.place = 0.15f;
          g.height = 0.2f;
          g.tilt = 0.4f;
          ++nHead;
        }
      } else {
        // The pop player's motion: down on the beats and the ands, up between; the backbeat with
        // the snare struck against the other hand's heel.
        const bool withSnare = backbeat && near(snare, t, 0.035, 0.035);
        bool stopped = false;
        if (withSnare) {
          // (one of 2 and 4 unless the band plays out: the one with less of the tune around it)
          const double other = t + (pos16 == 4 ? 2 : -2) * b;
          const bool otherToo = backbeat && countIn(tt, other - 0.1 * b, other + 0.1 * b) > 0 && near(snare, other, 0.035, 0.035);
          stopped = bandLoud || dir.amped || !otherToo || tuneAround(t, b) < tuneAround(other, b) ||
                    (tuneAround(t, b) == tuneAround(other, b) && pos16 == 12);
        }
        if (stopped) {
          g.drive = TambGesture::kAgainst;
          g.striker = TambGesture::kHeel;
          v += intent ? 4 : 10;
          g.height = std::min(0.95f, g.height + 0.15f);
          ++nBack;
        } else {
          g.drive = TambGesture::kAir;
          g.dir = odd ? -1 : 1;
          g.tilt = 0.65f;
          if (!intent) v += onBeat ? 4 : odd ? -6 : 0;
          if (odd && tuneAround(t, b) >= 3) v -= 6;  // (the tune busy: the in-between ones recede)
          (odd ? nUp : nDown)++;
        }
        g.lift = gp * b >= 0.2 && !odd ? 0.5f : 0.0f;
      }
    } else {
      // Alone: a stroke chosen by its strength; on the head for the concert tambourine and soft
      // strokes, a stopped hit or a twist for the pop player's accents.
      if (!intent) v += onBeat && pos16 == 0 ? 8 : backbeat ? 4 : off > 0.35 || odd ? -6 : 0;
      g.drive = TambGesture::kHead;
      if (v <= 45) { g.striker = TambGesture::kFingertips; g.fingers = v <= 30 ? 1 : 2; g.place = 0.1f; g.tilt = 0.45f; }
      else if (v <= 75) { g.striker = TambGesture::kFingers; g.place = 0.5f; }
      else if (v <= 100 || dir.classical) { g.striker = v <= 100 ? TambGesture::kFist : TambGesture::kPalm; g.place = v <= 100 ? 0.8f : 0.9f; }
      else { g.drive = TambGesture::kAgainst; g.striker = TambGesture::kHeel; g.lift = 0.6f; }
      if (crashHere && !dir.classical) { g.drive = TambGesture::kTwist; g.lift = 0.6f; }
      (g.drive == TambGesture::kHead ? nHead : g.drive == TambGesture::kTwist ? nTwist : nBack)++;
    }
    if (crashHere) { v -= 8; g.lift = 0; }  // (the crash covers it)
    // What follows: the song's last note choked when the band stops with it; before the band's
    // general rest (nothing for two beats) held still.
    if (lastBand > 0 && t >= lastBand - 0.1 && nextT(j) > 1e8) {
      g.follow = TambGesture::kStop;
      g.stopAfter = float(0.6 * b);
      if (g.drive == TambGesture::kAir) { g.drive = TambGesture::kHead; g.striker = TambGesture::kPalm; g.place = 0.8f; }
      ++nChoke;
    } else if (!near(pitchedT, t, -0.05, 2 * b) && gn > 2) {
      g.follow = TambGesture::kStop;
      g.stopAfter = float(0.5 * b);
      ++nChoke;
    }
    p.velocity = int(std::clamp(std::lround(v), 1L, 127L));
  }

  // Lead-ins: where a run begins after two bars' rest and the band grows louder there (or a
  // crash marks it), a shake of a beat into it, the first stroke struck. At most twice; not in
  // a classical reading or jazz.
  std::vector<TambPlanned> added;
  if (!dir.classical && !dir.jazz && !dir.riqq) {
    for (int j = 0; j < n && nLeadIn < int(knob("PJ_TAMB_LEADINS", 2)); ++j) {
      if (!live(j) || isRoll[j]) continue;
      const double t = out[j].t, b = beatLen(t);
      if (t - prevT(j) < 8 * b || countIn(tt, t, t + 8 * b) < 8) continue;
      if (!(bandVel(t + 2) >= bandVel(t - 2) + 6 || near(crash, t, 0.03, 0.03))) continue;
      TambPlanned a;
      a.t = t - b;
      a.added = true;
      a.velocity = std::max(30, out[j].velocity - 10);
      a.g.drive = TambGesture::kShakeRoll;
      a.g.dur = float(b - 0.03);
      a.g.speed = 0.6f;
      a.g.speed2 = 1.1f;
      a.g.tilt = 0.9f;
      a.g.height = 0.6f;
      a.g.follow = TambGesture::kHold;  // (no ending stroke: the run's first is it)
      added.push_back(a);
      TambGesture& g = out[j].g;
      g.drive = TambGesture::kAgainst;
      g.striker = TambGesture::kHeel;
      g.lift = 0;
      out[j].velocity = std::min(127, out[j].velocity + 6);
      ++nLeadIn;
    }
  }
  // The riqq's own weaving: the row's strokes the file did not write, where it plays at all (the
  // cycle has a note of its own), and the finger rolls.
  static const double kFillKnob = knob("PJ_RIQQ_FILL", 1);
  if (dir.riqq && iq.n > 0 && kFillKnob > 0) {
    const double first = tt.front(), endT = tt.back();
    const double h = 0.5 * iq.slot;
    const long c0 = long(std::floor((beatAt(first) - shiftQ) / cycQ)), c1 = long(std::floor((beatAt(endT) - shiftQ) / cycQ));
    const int perPhrase = std::max(1, int(std::lround(phraseQ / cycQ)));
    std::vector<std::pair<double, double>> rolls;  // (s: from, to)
    auto addRoll = [&](double q0, double q1, double from, double to, double level) {
      const double t0 = timeAt(q0), t1 = timeAt(q1);
      if (t1 - t0 < 0.18 || t0 < first || t1 > endT + 0.05) return;
      const RiqqPhrase& p = riqqPhrase(q0);
      TambPlanned a;
      a.t = t0;
      a.added = true;
      double v = riqqMain(q0, std::clamp(bandVel(t0) - 8, 35.0, 100.0)) * level;
      a.velocity = int(std::clamp(std::lround(v), 8L, 127L));
      a.g.drive = TambGesture::kRash;
      a.g.dur = float(t1 - t0 - 0.045);
      a.g.speed = float(from);
      a.g.speed2 = float(to);
      a.g.tilt = 0.9f;
      a.g.height = 0.5f;
      a.g.damp = 0.6f * p.damp;
      a.g.follow = TambGesture::kHold;
      for (int j = 0; j < n; ++j)
        if (live(j) && tt[j] > t0 - 0.03 && tt[j] < t1 - 0.04) out[j].skip = true;
      rolls.push_back({t0, t1});
      added.push_back(a);
      ++nRash;
    };
    for (long cy = c0; cy <= c1; ++cy) {
      const double q0 = shiftQ + double(cy) * cycQ, t0 = timeAt(q0), t1 = timeAt(q0 + cycQ);
      const int here = countIn(tt, t0 - 0.03, t1 - 0.03);
      const bool endOfPhrase = (((cy % perPhrase) + perPhrase) % perPhrase) == perPhrase - 1;
      const RiqqPhrase& p = riqqPhrase(q0);
      if (here == 0 || p.notes < 0.4) continue;
      // The rolls first. The row's own (samai's last two, whispered, every cycle).
      for (int i = 0; i < 2 * iq.n; ++i)
        if (iq.row[i] == 'r' && (i == 0 || iq.row[i - 1] != 'r')) {
          int e = i;
          while (e < 2 * iq.n && iq.row[e] == 'r') ++e;
          addRoll(q0 + i * h, q0 + e * h, 0.7, 1.15, 0.28);
        }
      // Into the next phrase's downbeat, swelling: aqsaq's long three, else the last quarter (at most
      // 0.8 s). Where something is played on that downbeat; every other phrase unless the band grows there.
      const double down = q0 + cycQ, tDown = timeAt(down);
      const bool lands = near(tt, tDown, 0.04, 0.04) || near(pitchedT, tDown, 0.04, 0.04);
      const long ph = long(std::floor((q0 - shiftQ) / phraseQ + 1e-6));
      // (the band over a phrase's half after it against the half before)
      const double span = 0.5 * phraseQ * beatLen(tDown);
      auto meanVel = [&](double from, double to) {
        const auto i0 = std::lower_bound(pitchedT.begin(), pitchedT.end(), from) - pitchedT.begin();
        const auto i1 = std::lower_bound(pitchedT.begin(), pitchedT.end(), to) - pitchedT.begin();
        double sum = 0;
        for (auto i = i0; i < i1; ++i) sum += pitchedV[i];
        return i1 > i0 ? sum / double(i1 - i0) : songBand;
      };
      const double rise = meanVel(tDown - 0.03, tDown + span) - meanVel(tDown - span, tDown - 0.03);
      if (endOfPhrase && lands && !p.saj && !std::strchr(iq.row, 'r') && (ph % 2 != 0 || rise >= 4) && rise > -8) {
        const double len = iq.n == 9 ? 2 * iq.slot : std::min(std::max(1.0, 2 * h), 0.8 / beatLen(tDown));
        addRoll(down - len, down, 0.4, p.soft ? 0.85 : 1.0, 0.75);
      }
      // A long held note: nothing new from the band for three beats and something after: the last
      // beat and a half of it, once a cycle.
      else if (!p.saj && !std::strchr(iq.row, 'r')) {
        auto it = std::upper_bound(pitchedT.begin(), pitchedT.end(), t0 - 0.03);
        for (; it != pitchedT.end() && *it < t1 - 0.03; ++it) {
          if (it == pitchedT.begin()) continue;
          const double bl = beatLen(*it), gap = *it - *(it - 1);
          if (gap >= 3 * bl && gap < 9 * bl) {
            const double qe = beatAt(*it);
            addRoll(qe - std::min(1.5, 0.9 / bl), qe, 0.35, 0.9, 0.7);
            break;
          }
        }
      }
      // The ghosts and shakes between. What other quick voices already fill (hi-hat, shakers on
      // sixteenths) is left to them, but for the kas into a tek or dum; a busy tune keeps the small shakes out.
      // No two phrases alike: bare (only the kas into a stroke of the cycle), the row, or a thicker one, by how loud the band is and
      // by chance; in the third cycle one light stroke left out or turned to the other kind; the last one thickened where no roll leads on;
      // the whole a little louder or softer by the phrase. PJ_RIQQ_VARY 0: the row in every cycle.
      static const bool kVary = knob("PJ_RIQQ_VARY", 1) > 0;
      Rng own(streamSeed(Stream::kRiqqFill, uint64_t(std::max(0L, ph + 1))));
      const double from = shiftQ + double(ph) * phraseQ, mood = (meanVel(timeAt(from), timeAt(from + phraseQ)) - songBand) / 8 + own.sym(),
                   ghosts = kVary ? std::pow(10.0, 1.5 * own.sym() / 20) : 1.0;
      int dense = !kVary ? 1 : mood < -0.35 ? 0 : mood > 0.35 ? 2 : 1;
      const long inPhrase = ((cy % perPhrase) + perPhrase) % perPhrase;
      bool led = false;
      for (const auto& [a, e] : rolls) led |= e > t0 && a < t1 + 0.05;
      if (kVary && endOfPhrase && perPhrase > 1 && !led) dense = 2;
      std::vector<int> light;
      for (int i = 0; i < 2 * iq.n; ++i)
        if (const char c = riqqRow(q0 + i * h); c == 'k' || c == 's') light.push_back(i);
      const int pick = int(own.unit() * double(light.size()));
      const int changed = kVary && perPhrase > 2 && inPhrase == std::min(2, perPhrase - 1) && !light.empty() ? light[size_t(pick) % light.size()] : -1;
      const bool leftOut = own.unit() < 0.7;
      for (int i = 0; i < 2 * iq.n; ++i) {
        const double q = q0 + i * h, t = timeAt(q);
        char c = riqqRow(q);
        if (i == changed) c = leftOut ? '-' : c == 'k' ? 's' : 'k';
        if (dense == 0 && c == 's') c = '-';
        if (dense == 0 && c == 'k' && !std::strchr("DdTtX", riqqRow(q + h))) c = '-';
        // (thick: the kas split, or, where that is too quick for a finger, a lighter ka in the row's empty places)
        const bool between = dense == 2 && c == '-' && (i & 1) && i != changed && 0.5 * h * beatLen(t) < 0.085;
        if (between) c = 'k';
        if (c == '-' || c == 'r' || c == 'D' || c == 'T' || c == 'X') continue;  // (the strong strokes are the file's to write)
        if (t < first || t > endT) continue;
        const double lean = iq.lean(q) * beatLen(t);
        if (c == 's' && (p.hats >= 3 || tuneAround(t, beatLen(t)) >= 4)) continue;
        if (c == 'k' && p.hats >= 3 && lean <= 0) continue;
        bool room = true;
        for (const auto& [a, e] : rolls) room &= t < a - 0.06 || t > e - 0.06;
        if (!room || near(tt, t, 0.075, 0.075)) continue;
        TambPlanned a;
        a.t = t;
        a.added = true;
        double v = std::clamp(bandVel(t) - 8, 35.0, 100.0);
        riqqGesture(a.g, c, p, v, true, kFillKnob * riqqMain(q, v));
        a.g.push = float(lean);
        v *= ghosts * (between ? 0.75 : 1.0);
        a.velocity = int(std::clamp(std::lround(v), 6L, 127L));
        added.push_back(a);
        ++nFill;
        if (const double half = 0.5 * h * beatLen(t); dense == 2 && c == 'k' && half >= 0.085 && !near(tt, t + half, 0.06, 0.06)) {  // (the ka split)
          a.t += half;
          a.velocity = std::max(6, int(0.8 * a.velocity));
          added.push_back(a);
          ++nFill;
        }
      }
    }
  }
  std::stable_sort(added.begin(), added.end(), [](const TambPlanned& a, const TambPlanned& b) { return a.t < b.t; });
  // Its fast strokes (under 0.14 s apart): the hands in turn (a ka after a ka is the strong hand's),
  // and the fingers stay within a centimetre of the skin: the quicker, the less speed they have
  // (full at 0.14 s, 60 % at 0.07).
  if (dir.riqq) {
    std::vector<TambPlanned*> all;
    for (TambPlanned& a : out)
      if (!a.skip) all.push_back(&a);
    for (TambPlanned& a : added) all.push_back(&a);
    std::sort(all.begin(), all.end(), [](const TambPlanned* a, const TambPlanned* b) { return a->t < b->t; });
    bool holding = false;  // (the last stroke was the holding hand's)
    for (size_t i = 0; i < all.size(); ++i) {
      TambGesture& g = all[i]->g;
      const double gap = i ? all[i]->t - all[i - 1]->t : 9;
      if (g.drive == TambGesture::kKa) g.dir = holding && gap < 0.14 ? -1 : 1;
      if (gap < 0.14 && (g.drive == TambGesture::kKa || g.drive == TambGesture::kTek || g.drive == TambGesture::kSaj))
        g.speed *= float(std::clamp(0.6 + 0.4 * (gap - 0.07) / 0.07, 0.6, 1.0));
      holding = g.drive == TambGesture::kKa && g.dir > 0;
    }
  }
  for (const TambPlanned& a : added) out.push_back(a);

  if (summary) {
    char buf[700];
    int kept = 0;
    for (int j = 0; j < n; ++j) kept += live(j);
    std::snprintf(buf, sizeof buf,
                  "  (the tambourine: %d notes, read as %s%s; played %d: %d stray kept soft; skipped %d doubled, %d in between left to the hats (or jazz's ride); "
                  "%d left to the shaker (heard twice), %d softer with its note; rolls %d shaken, %d with the thumb; in the groove %d down, %d up, %d backbeats "
                  "against the hand; strokes on the head %d, against the leg %d, twists %d; choked %d; lead-in shakes added %d)",
                  n, intent ? "its velocities meant" : transcribed ? "a transcription (flat, off the grid)" : "flat velocities on the grid",
                  dir.riqq ? ", a riqq on its iqa'" : dir.classical ? ", the concert tambourine" : dir.jazz ? ", jazz" : dir.amped ? ", rock or funk" : "", kept, nStray, nDouble, nThin,
                  nShakerLike, nShakerSoft, nShakeRoll, nThumbRoll, nDown, nUp, nBack, nHead, nLeg, nTwist, nChoke, nLeadIn);
    *summary = buf;
    if (dir.riqq) {
      std::snprintf(buf, sizeof buf,
                    "\n  (the riqq: %d dums, %d teks, %d kas, %d shakes, of these %d woven in between the file's notes; %d finger rolls; "
                    "of its phrases %d with the fingers on the jingles, %d on the jingles alone)",
                    nDum, nTek, nKa, nShake, nFill, nRash, nSoft, nSaj);
      *summary += buf;
    }
  }
  return out;
}

}  // namespace pajupilli
