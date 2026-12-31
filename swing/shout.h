// The band shouts: a short line, spoken with all the breath there is, by those who have nothing in their mouths. Each is ../src/singer.h's tract and folds, driven
// here as a speaker's: a pitch that jumps up and falls, a jaw as wide as the vowel lets it, and consonants (h, t, k, d, y, w; there is no nose, so no m, n). The lines are nobody's titles.
// at, len: beats from the bar's first (the vowel begins there, its consonant before it). from, to: the vowel, 0 u, 1 as in "book", 2 as in "law", 3 "ah", 4 e, 5 i.
// high, low: the pitch where it begins and where it has come at its end, in semitones over the shouter's own.
#pragma once

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

#include "../src/rng.h"
#include "../src/singer.h"

namespace swing {

struct Spoken { double at, len; char begins; double from, to, high, low, force; };
enum Call { kHey, kOhYeah, kTakeItAway, kLines };
inline const std::vector<Spoken>& lineOf(int line) {
  static const std::vector<Spoken> kSaid[kLines] = {
      {{1, 0.70, 'h', 4.15, 4.8, 3, -4, 1}},
      {{0.45, 0.28, 0, 1.6, 0.4, 0, 1, 0.6}, {1, 0.80, 'y', 4.1, 3.75, 4, -4, 1}},
      {{1, 0.26, 't', 4.2, 4.8, 3, 2, 0.95}, {4 / 3.0, 0.26, 'k', 4.6, 4.6, 1, 1, 0.8}, {5 / 3.0, 0.24, 'd', 3.5, 3.4, 1, 1, 0.75}, {2, 0.75, 'w', 4.15, 4.8, 4, -4, 1}}};
  return kSaid[std::clamp(line, 0, int(kLines) - 1)];
}

class Shouter {
 public:
  // hz: the pitch this one shouts at; lengthCm: the tract's
  Shouter(uint64_t seed, uint64_t noise, double lengthCm, bool woman, double hz) : rng_(seed), hz_(hz * std::exp2(0.10 * rng_.sym())) {
    s_.init(kFs, noise, 0);
    pajupilli::Singer::Voicing g;
    g.lengthCm = lengthCm * (1 + 0.02 * rng_.sym()), g.female = woman, g.hump = 0.015 * rng_.sym();
    g.lip = std::exp(0.1 * rng_.sym()), g.mouth = std::exp(0.08 * rng_.sym()), g.pharynx = std::exp(0.08 * rng_.sym()), g.jitter = 2.5, g.shimmer = 2;
    s_.setVoicing(g);
    habit_ = rng_.sym(), rough_ = 0.10 + 0.05 * rng_.sym();
  }
  double habit() const { return habit_; }  // (-1 .. 1: early or late among the others)
  // How far the shouter has leant in to the microphone (0 .. 1): there before the first word, and back in half a second.
  double leans(double dt) { const bool on = line_ || at_ >= 0; return lean_ += (1 - std::exp(-dt / (on ? 0.06 : 0.15))) * ((on ? 1 : 0) - lean_); }
  bool heard() const { return line_ || idle_ <= 0.1 || at_ >= 0; }
  // A line said for this shouter beforehand (crier.h): played, in place of one's own words.
  void start(std::shared_ptr<const std::vector<float>> said) { said_ = std::move(said), at_ = 0; }
  void start(int line, double beat) {  // (at the bar's first beat; beat: s)
    if (!line_ && idle_ > 0.1) s_.reset(), vowel_ = 2, lung_ = 0;
    line_ = &lineOf(line), beat_ = beat, t_ = 0, idle_ = 0, bend_ = 1 + 0.25 * rng_.sym();
  }
  void stop() { line_ = nullptr; if (at_ >= 0) at_ = std::max(at_, long(said_->size()) - kFade); }
  void add(float* x, int n, float gain) {
    for (int k = 0; k < n && at_ >= 0; ++k, ++at_) {
      const long left = long(said_->size()) - at_;
      if (left <= 0) { at_ = -1, said_.reset(); break; }
      x[k] += gain * kAlike * (*said_)[size_t(at_)] * float(std::min(1.0, double(left) / kFade));
    }
    if (!line_ && lung_ < 2) {
      lung_ = 0, idle_ += n / kFs;
      if (idle_ > 0.1) return;
    }
    for (int at = 0; at < n; at += 16) block(x + at, std::min(16, n - at), gain);
  }

 private:
  static constexpr double kFs = 48000;
  static constexpr long kFade = 960;
  static constexpr float kAlike = 4.4f;  // (a line said beforehand has an rms of 0.85: this much louder it is as loud as one's own words)
  std::shared_ptr<const std::vector<float>> said_;
  long at_ = -1;
  void block(float* x, int n, float gain) {
    const double dt = n / kFs;
    double breath = 0, open = 0, place = 0.85, area = 0, high = pitchTo_;
    if (line_) {
      // Whose moment it is: a syllable has it from its consonant's beginning, kBefore ahead of its vowel, to its end.
      const Spoken* now = nullptr;
      for (const Spoken& s : *line_) if (t_ >= s.at * beat_ - before(s.begins)) now = &s;
      if (now) {
        const double t = t_ - now->at * beat_, len = now->len * beat_, way = std::clamp(t / len, 0.0, 1.0);
        breath = t < len ? now->force : 0;
        high = now->high + (now->low - now->high) * bend_ * way * way, vowelTo_ = now->from + (now->to - now->from) * way * way * (3 - 2 * way);
        if (t < 0) switch (now->begins) {
          case 'h': open = 1; break;
          case 't': open = 1, area = t < -0.050 ? 0.02 : 0; break;                                       // (shut, and then only air)
          case 'k': open = t > -0.045 ? 0.8 : 0.4, place = 0.66, area = t < -0.028 ? 0.02 : 0; break;
          case 'd': area = t > -0.030 ? 0.03 : 0; break;                                                  // (as in "it a..": one touch of the tongue)
          case 'y': vowelTo_ = 5; break;
          case 'w': vowelTo_ = 0, place = 1, area = 0.5; break;
        }
        if (&*now == &line_->back() && t > len + 0.02) line_ = nullptr;
      }
      t_ += dt;
    }
    s_.setConstriction(place, area);
    const auto to = [&](double& v, double want, double tau) { v += (1 - std::exp(-dt / tau)) * (want - v); };
    to(open_, open, 0.008), to(vowel_, vowelTo_, 0.022), to(pitchTo_, high, 0.025);
    to(lung_, breath > 0 ? 3600 * breath : 0, breath * 3600 > lung_ ? 0.025 : 0.045);
    to(drift_, 1.2 * rng_.sym(), 0.02);
    s_.setJaw(0.6 - 0.45 * std::clamp((vowel_ - 3) / 1.6, 0.0, 1.0)),  // (wide for the dark vowels; the bright ones would lose their second resonance)
    s_.setWhisper(open_), s_.setEffort(1);
    s_.control(hz_ * std::exp2((pitchTo_ + drift_) / 12), vowel_, lung_ * (area > 0 && area < 0.1 ? 0.5 : 1), rough_, 0, 5, 60, dt);
    for (int k = 0; k < n; ++k) { const float y = gain * float(s_.sample()); x[k] += std::fabs(y) < 1e3f ? y : 0; }
  }
  static double before(char c) { return c == 't' ? 0.095 : c == 'k' ? 0.070 : c == 'h' ? 0.075 : c == 'w' ? 0.075 : c == 'y' ? 0.110 : c == 'd' ? 0.030 : 0.0; }

  pajupilli::Rng rng_;
  pajupilli::Singer s_;
  const std::vector<Spoken>* line_ = nullptr;
  double hz_, habit_ = 0, rough_ = 0.1, beat_ = 0.6, t_ = 0, idle_ = 1, bend_ = 1;
  double lung_ = 0, vowel_ = 2, vowelTo_ = 2, lean_ = 0, open_ = 0, pitchTo_ = 0, drift_ = 0;
};

}  // namespace swing
