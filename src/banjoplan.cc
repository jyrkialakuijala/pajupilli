#include "banjoplan.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "knob.h"
#include "rng.h"

namespace pajupilli {
namespace {

double smooth(double x, double a, double b) {
  x = std::clamp((x - a) / (b - a), 0.0, 1.0);
  return x * x * (3 - 2 * x);
}

// The fingers of a phrase (0 thumb, 1 index, 2 middle): low strings and the drone the thumb's, high ones the
// fingers', none twice running when quick, the thumb on the beats.
std::vector<int> fingersOf(const std::vector<BanjoStroke>& all, const std::vector<BanjoSlur>& slur, std::size_t from0, std::size_t to) {
  std::vector<BanjoStroke> st;
  std::vector<int> at;
  for (std::size_t j = from0; j < to; ++j)
    if (slur.empty() || slur[j].how == BanjoSlur::kPick) { st.push_back(all[j]); at.push_back(int(j - from0)); }
  const std::size_t a = 0, e = st.size();
  const std::size_t n = e - a;
  std::vector<std::vector<double>> c(n, std::vector<double>(3, 1e9));
  std::vector<std::vector<int>> from(n, std::vector<int>(3, 0));
  auto own = [&](std::size_t j, int f) {
    const BanjoStroke& s = st[a + j];
    const int k = s.keys[0];
    const double beat = s.b - std::floor(s.b + 1e-6);
    static const double kLow[3] = {0, 0.5, 1.5}, kMid[3] = {0.5, 0, 0.6}, kHigh[3] = {0.8, 0.4, 0}, kDrone[3] = {0, 0.8, 0.4};
    const double* t = k == 67 ? kDrone : k < 59 ? kLow : k < 62 ? kMid : kHigh;
    return t[f] - (f == 0 && beat < 0.03 ? 0.3 : 0.0);
  };
  for (std::size_t j = 0; j < n; ++j)
    for (int f = 0; f < 3; ++f) {
      if (j == 0) { c[0][f] = own(0, f); continue; }
      const bool quick = (st[a + j].b - st[a + j - 1].b) * st[a + j].spb < 0.3;
      for (int g = 0; g < 3; ++g) {
        const double x = c[j - 1][g] + own(j, f) + (g == f && quick ? 1.5 : 0.0);
        if (x < c[j][f]) { c[j][f] = x; from[j][f] = g; }
      }
    }
  std::vector<int> out(n, 0);
  int f = int(std::min_element(c[n - 1].begin(), c[n - 1].end()) - c[n - 1].begin());
  for (std::size_t j = n; j-- > 0;) { out[j] = f; f = from[j][f]; }
  std::vector<int> whole(to - from0, 0);  // (a slurred note: no finger; 0)
  for (std::size_t j = 0; j < n; ++j) whole[std::size_t(at[j])] = out[j];
  return whole;
}

// Where a pair may be slurred: the highest string both lie on near enough (-1: none). Not the fifth, nor its G (the drone).
int slurString(int from, int to) {
  static const int kOpen[5] = {67, 50, 55, 59, 62};
  const int iv = std::abs(to - from);
  if (iv < 1 || iv > 3 || from == 67 || to == 67) return -1;
  for (int s = 4; s >= 1; --s)
    if (kOpen[s] <= std::min(from, to)) return std::max(from, to) - kOpen[s] <= 17 ? s : -1;
  return -1;
}

}  // namespace

BanjoPlan planBanjo(const std::vector<BanjoStroke>& st, double bar, const FreePlan& free, int seed, bool straight, bool slurs) {
  BanjoPlan plan;
  plan.dt.assign(st.size(), 0.0);
  std::vector<double>& dt = plan.dt;
  plan.slurs.assign(st.size(), BanjoSlur{});
  const double slurK = slurs ? knob("PJ_BANJO_SLUR", 1) : 0.0;
  int hammers = 0, pulls = 0, slides = 0;
  if (st.size() < 4) return plan;
  const double phraseK = knob("PJ_BANJO_PHRASE", 1), timeK = straight ? std::max(0.0, knob("PJ_BANJO_TIME", 1)) : 0.0;
  const bool timed = straight && knob("PJ_BANJO_TIME", 1) > 0;  // (else the first and last strokes only, as before)
  const double endK = knob("PJ_BANJO_END", 1) * phraseK;
  std::vector<double> iois;
  for (std::size_t k = 1; k < st.size(); ++k) iois.push_back(st[k].b - st[k - 1].b);
  std::nth_element(iois.begin(), iois.begin() + iois.size() / 2, iois.end());
  const double usual = iois[iois.size() / 2];
  Rng rng(streamSeed(Stream::kBanjoPlan, seed)), hand(streamSeed(Stream::kBanjoHand, seed));
  int rolls = 0, melodic = 0, claw = 0, pinches = 0, stretched = 0;
  for (std::size_t a = 0, k = 0; k < st.size(); ++k) {
    const double next = k + 1 < st.size() ? st[k + 1].b : 1e9;
    const bool rest = next - st[k].end > 0.45 && next - st[k].b > 1.3 * usual;
    const bool seam = st[k].b - st[a].b >= 2 * bar - 1e-6 && next - st[k].b > 1.45 * usual;
    const bool last = k + 1 == st.size();
    if (!rest && !seam && !last) continue;
    const std::size_t n = k - a + 1;
    if (n >= 4) {
      // The left hand's.
      if (slurK > 0) {
        std::size_t quickN = 0, chordsN = 0;
        for (std::size_t j = a; j <= k; ++j) { chordsN += st[j].keys.size() > 1; quickN += j < k && st[j + 1].b - st[j].b < 0.55; }
        const bool solo = !(chordsN * 2 >= n && quickN * 2 < n);
        const double share = slurK * (free.at(st[a].b + 1) ? 1.0 : 0.5);
        for (std::size_t j = a + 1; solo && j <= k; ++j) {
          if (st[j].keys.size() != 1 || st[j - 1].keys.size() != 1 || plan.slurs[j - 1].how != BanjoSlur::kPick) continue;
          const int x = st[j - 1].keys[0], y = st[j].keys[0], s = slurString(x, y);
          const double ioi = (st[j].b - st[j - 1].b) * st[j].spb;
          if (s < 0 || ioi < 0.065 || ioi > 0.45 || st[j].b - st[j - 1].end > 0.5 * (st[j].b - st[j - 1].b)) continue;
          if (st[j].vel > st[j - 1].vel + 12) continue;
          static const int kOpen[5] = {67, 50, 55, 59, 62};
          const int fx = x - kOpen[s], fy = y - kOpen[s];
          const double beat = st[j].b - std::floor(st[j].b + 1e-6);
          double pr = beat < 0.03 ? 0.35 : 0.7;
          if (std::abs(y - x) == 3) pr *= 0.5;
          if (fy == 0 || fx == 0) pr *= 1.35;       // (an open string: the easiest)
          if (std::max(fx, fy) > 7) pr *= 0.6;       // (far up the neck)
          // (the same lick the same way: drawn by the notes and their place in the bar)
          Rng r(streamSeed(Stream::kBanjoLick, uint32_t(x), uint32_t(y), uint32_t(std::lround(4 * (st[j].b - bar * std::floor(st[j].b / bar + 1e-6))))));
          if (r.unit() >= share * pr) continue;
          BanjoSlur& q = plan.slurs[j];
          q.key = y;
          q.from = x;
          q.string = s;
          const bool slide = y > x && y - x <= 2 && fx >= 1 && ioi > 0.11 && r.unit() < (j == k || st[j + 1].b - st[j].b > st[j].b - st[j - 1].b + 0.1 ? 0.6 : 0.3);
          if (slide) {
            q.how = BanjoSlur::kSlide;
            q.secs = std::min(0.3 * ioi, 0.028 * (y - x) + 0.012 * r.unit() + 0.012);
            ++slides;
          } else if (y > x) { q.how = BanjoSlur::kHammer; ++hammers; }
          else { q.how = BanjoSlur::kPull; ++pulls; }
          BanjoSlur& p0 = plan.slurs[j - 1];
          p0.key = x;
          p0.string = s;
          p0.joins = true;
        }
      }
      if (timeK > 0) {
        // What the phrase is.
        std::size_t chords = 0, quick = 0, bums = 0, claws = 0;
        for (std::size_t j = a; j <= k; ++j) {
          chords += st[j].keys.size() > 1;
          if (j < k && st[j + 1].b - st[j].b < 0.55) ++quick;
          if (j + 2 <= k) {
            const double x = st[j + 1].b - st[j].b, y = st[j + 2].b - st[j + 1].b;
            if (std::fabs(x - 1) < 0.05) { ++bums; claws += std::fabs(y - 0.5) < 0.05 && std::find(st[j + 2].keys.begin(), st[j + 2].keys.end(), 67) != st[j + 2].keys.end(); }
          }
        }
        const bool backup = chords * 2 >= n && quick * 2 < n;
        const bool clawed = bums >= 3 && claws * 10 >= bums * 6;
        const bool rolled = quick * 2 >= n;
        if (clawed) {
          ++claw;
          for (std::size_t j = a; j <= k; ++j) {
            const double pos = st[j].b - 2 * std::floor(st[j].b / 2 + 1e-6);  // (bum on 0, ditty on 1 and 1.5)
            const double deep = smooth(st[j].spb, 0.42, 0.6);
            if (std::fabs(pos - 1) < 0.06) dt[j] += timeK * 0.001 * (17 + 2.5 * hand.sym());
            else if (std::fabs(pos - 1.5) < 0.06) dt[j] += timeK * 0.001 * (-5 + 25 * deep + 2 * hand.sym());  // (the drone: early when driving, late when deep)
            else if (pos < 0.06) dt[j] += timeK * 0.001 * (2 + 1.5 * hand.sym());
          }
        } else if (!backup && rolled) {
          const std::vector<int> fing = fingersOf(st, plan.slurs, a, k + 1);
          std::vector<double> ui;
          for (std::size_t j = a; j < k; ++j) if (st[j + 1].b - st[j].b < 0.55) ui.push_back(st[j + 1].b - st[j].b);
          std::nth_element(ui.begin(), ui.begin() + ui.size() / 2, ui.end());
          const double med = ui[ui.size() / 2], unit = med < 0.3 ? 0.25 : 0.5;
          const bool triplets = std::fabs(med * 3 - std::round(med * 3)) < 0.05 && std::fabs(med * 4 - std::round(med * 4)) > 0.1;
          double wSum = 0;
          const double lay = 10 + 10 * hand.unit();  // (a melodic phrase's start, ms)
          for (std::size_t j = a; j <= k; ++j) {
            // How linear the line is just here: its steps of a half or a whole tone.
            int steps = 0, all = 0;
            for (std::size_t q = std::max(a + 1, j >= 6 ? j - 6 : 0); q <= std::min(k, j + 6); ++q) {
              const int iv = std::abs(st[q].keys.back() - st[q - 1].keys.back());
              ++all;
              steps += iv >= 1 && iv <= 2;
            }
            const double w = all ? smooth(double(steps) / all, 0.4, 0.65) : 0;
            wSum += w;
            const double pair = 2 * unit * st[j].spb, bpm16 = 60 / (4 * unit * st[j].spb);
            // (the tempo as of sixteenths: 57 % to 130 a minute, 52.5 at 150, even from 190)
            const double ratio = bpm16 <= 130 ? 0.57 : bpm16 <= 150 ? 0.57 - 0.045 * (bpm16 - 130) / 20 : std::max(0.5, 0.525 - 0.025 * (bpm16 - 150) / 40);
            const long pos = std::lround(st[j].b / unit);
            const bool on = std::fabs(st[j].b / unit - double(pos)) < 0.06, up = !triplets && on && (pos & 1);
            const double bounce = up ? std::min(22.0, 1000 * (ratio - 0.5) * pair) : 0.0;
            const double swung = up ? std::min(26.0, 1000 * 1.25 * (ratio - 0.5) * pair) : 0.0;
            const int f = fing[j - a];
            const double finger = f == 0 ? 0.0 : (f == 1 ? 11.0 : 13.0) + 1.5 * hand.sym();
            const double roll = std::max(finger, (f == 0 ? 0.5 * bounce : bounce) * (1 + 0.1 * hand.sym()));
            const double into = std::clamp((st[j].b - st[a].b) / bar, 0.0, 1.0);
            const double line = std::max(lay * (1 - into), swung);
            double ms = (1 - w) * roll + w * line;
            const double beat = st[j].b - std::floor(st[j].b + 1e-6);
            if (st[j].keys.size() > 1) {
              const long at = std::lround(st[j].b) % std::lround(bar);
              if (beat < 0.03 && (at & 1)) { ms = 17.5 + 2.5 * hand.sym(); ++pinches; }
            }
            dt[j] += timeK * 0.001 * ms;
          }
          (wSum * 2 > double(n) ? melodic : rolls)++;
        }
        // Back in on the beat: a phrase that begins on one, dead on.
        const double beat = st[a].b - std::floor(st[a].b + 1e-6);
        if (beat < 0.03 && !backup && !clawed) dt[a] *= 0.0;
      }
      const bool ends = rest || seam;
      if (phraseK > 0 && ends && free.at(st[a].b + 1)) {  // (+1: its pickup)
        const double early = 0.001 * phraseK * knob("PJ_BANJO_EARLY", 10) * (1 + 0.1 * rng.sym());
        const double late = 0.001 * phraseK * knob("PJ_BANJO_LATE", 5) * ((rest ? 1.7 : 1.25) + 0.25 * rng.sym());
        if (timed) {
          const double beat = st[a].b - std::floor(st[a].b + 1e-6);
          if (beat >= 0.03 || timeK <= 0) { dt[a] = -early; dt[a + 1] -= 0.3 * early; }
          // The ending: slower and slower.
          const bool pinch = st[k].keys.size() > 1;
          const double size = 0.001 * endK * (rest ? 1.0 : 0.85 + 0.15 * smooth(next - st[k].b, 0.75, 2.0));  // (a long last note is an end too)
          const double fin = size * ((pinch ? 25.0 : 30.0) + 5 * rng.sym());
          const double want[3] = {fin, 0.67 * fin, 0.5 * fin};
          for (std::size_t q = 0; q < 3 && k - q > a + 1; ++q) {
            // (only notes near the end: a quarter away each at most; never a third of the way over to the next)
            if (q && st[k - q + 1].b - st[k - q].b > 1.05) break;
            const double room = 0.3 * ((k - q + 1 < st.size() ? st[k - q + 1].b : st[k - q].b + 1) - st[k - q].b) * st[k - q].spb;
            dt[k - q] = std::max(dt[k - q], std::min(want[q], std::max(room, 0.01)));
          }
          ++stretched;
        } else {
          dt[a] -= early;
          dt[a + 1] -= 0.3 * early;
          dt[k] += late;
          dt[k - 1] += 0.3 * late;
        }
        ++plan.phrases;
      }
    }
    if (n >= 4 && slurK > 0)
      for (std::size_t j = a + 1; j <= k; ++j) {
        const BanjoSlur& q = plan.slurs[j];
        if (q.how == BanjoSlur::kPick) continue;
        const double ioi = (st[j].b - st[j - 1].b) * st[j].spb;
        const bool cadence = j + 3 > k && (rest || seam) && free.at(st[a].b + 1) && phraseK > 0 && timed;
        if (q.how == BanjoSlur::kPull) {
          const double held = 0.001 * (cadence ? 20 + 5 * hand.sym() : 7.5 + 2.5 * hand.sym());
          dt[j] = std::max(dt[j], std::min(dt[j - 1] + held, 0.25 * ioi + std::max(0.0, dt[j - 1])));
        } else if (q.how == BanjoSlur::kHammer) {
          // (a hammer goes as fast as it is thrown: with the note before it, not with the fingers)
          if (!cadence) dt[j] = std::max(dt[j - 1], 0.5 * (dt[j] + dt[j - 1]));
        } else {
          dt[j] = (cadence ? std::max(dt[j], dt[j - 1] + 0.015) : std::max(dt[j - 1], 0.5 * dt[j])) - q.secs;
        }
      }
    a = k + 1;
  }
  if (knob("PJ_BANJO_DEBUG", 0) > 0)
    for (std::size_t k = 0; k < st.size(); ++k) std::fprintf(stderr, "BANJO %.3f %d %zu %.1f\n", st[k].b, st[k].keys.back(), st[k].keys.size(), 1000 * dt[k]);
  char say[200];
  if (timed) std::snprintf(say, sizeof say, "%d phrases of rolls, %d of melody, %d clawhammer; %d pinches late; %d endings stretched", rolls, melodic, claw, pinches, stretched);
  else std::snprintf(say, sizeof say, "%d phrases, their first strokes early, their last late", plan.phrases);
  plan.summary = say;
  if (hammers + pulls + slides > 0) {
    std::snprintf(say, sizeof say, "; the left hand: %d hammered, %d pulled off, %d slid", hammers, pulls, slides);
    plan.summary += say;
  }
  return plan;
}

}  // namespace pajupilli
