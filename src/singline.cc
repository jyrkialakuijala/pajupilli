#include "singline.h"

#include <algorithm>
#include <cmath>

#include "rng.h"

namespace pajupilli {

namespace {

// The rows (SingerDesign.md 4.1). First values: each is its own knob in time, chosen on its merit as it is wired.
// name, unit, lo, hi, tauUp, tauDown, zeta, rest, noise, noiseTau, speedUp, speedDown, jumps
const LineRowDef kRows[int(LineRow::kCount)] = {
    {"L", "", 0, 1, 0.06f, 0.06f, 1.0f, 0.5f, 0.006f, 2.5f, 0, 0, true},
    {"T", "", 0, 1, 0.8f, 0.8f, 1.0f, 0, 0, 0, 0, 0, false},
    {"W", "", 0, 1, 0.012f, 0.07f, 1.0f, 0.4f, 0, 0, 0, 0, true},
    {"H", "", 0, 1, 12, 12, 1.0f, 0, 0, 0, 0, 0, false},
    {"weight", "", 0, 1, 0.11f, 0.11f, 1.0f, 0.5f, 0, 0, 0, 0, true},
    {"air", "", 0, 1, 0.07f, 0.07f, 1.0f, 0, 0, 0, 0, 0, true},
    {"press", "", -1, 1, 0.03f, 0.03f, 1.0f, 0, 0, 0, 0, 0, true},
    {"ring", "", 0, 1, 0.15f, 0.15f, 1.0f, 0.5f, 0, 0, 0, 0, true},
    {"depth", "", -1, 1, 0.2f, 0.2f, 1.0f, 0, 0, 0, 0, 0, true},
    {"open", "", 0, 1, 0.08f, 0.08f, 1.0f, 0.3f, 0, 0, 0, 0, true},
    {"nasal", "", 0, 1, 0.07f, 0.07f, 1.0f, 0, 0, 0, 0, 0, true},
    {"grit", "", 0, 1, 0.1f, 0.1f, 1.0f, 0, 0, 0, 0, 0, true},
    {"cry", "", 0, 1, 0.09f, 0.09f, 1.0f, 0, 0, 0, 0, 0, true},
    {"speech", "", 0, 1, 0.2f, 0.2f, 1.0f, 0, 0, 0, 0, 0, true},
    // (the pitch's own small wander, 2 cents over 0.9 s, and the vibrato's extent 6 % of itself over 0.35 s; the
    // owner, 2026-12-07: "sound before vibrato can be fluctuating a few cents, too, now it is surprising too stable,
    // and in vibrato the frequency is not stable, nor the amplitude ... perhaps like 6 % the vibrato amplitude
    // should change and the mid frequency could fluctuate 3 cents")
    {"p", "c", -2400, 2400, 0.045f, 0.045f, 0.85f, 0, 2.0f, 0.9f, 0, 0, true},
    {"join", "", -1, 1, 0.1f, 0.1f, 1.0f, 0, 0, 0, 0, 0, false},
    {"mu", "", -1, 1, 0.3f, 0.3f, 1.0f, 0, 0, 0, 0, 0, true},
    {"a", "c", 0, 300, 0.1f, 0.1f, 1.0f, 0, 0, 0.35f, 0, 0, true, 0.06f},
    {"K", "", 0, 1, 0.15f, 0.15f, 1.0f, 0.5f, 0, 0, 0, 0, false},
    {"Z", "", 0, 1, 0.07f, 0.07f, 1.0f, 0, 0, 0, 0, 0, false},
    {"D", "ms", -400, 400, 1.5f, 1.5f, 1.0f, 0, 0, 0, 0, 0, true},
    {"B", "", 0, 1, 0.5f, 0.5f, 1.0f, 0, 0, 0, 0, 0, false},
    {"near", "m", 0.02f, 3, 0.6f, 0.6f, 1.0f, 0.3f, 0, 0, 0, 0, false},
    {"turn", "deg", -180, 180, 1.0f, 1.0f, 1.0f, 0, 0, 0, 0, 0, false},
    {"support", "", 0, 1, 0.02f, 0.06f, 1.0f, 1, 0, 0, 0, 0, true},
};

const char* const kOrigins[] = {"words", "notes", "mark", "convention", "reading", "licence", "improvised", "ensemble"};

float pathAt(const LineGesture& g, double t) {
  if (g.path.empty()) return g.target;
  if (t <= g.path.front().first) return g.path.front().second;
  if (t >= g.path.back().first) return g.path.back().second;
  size_t k = 1;
  while (g.path[k].first < t) ++k;
  const auto& a = g.path[k - 1];
  const auto& b = g.path[k];
  const double span = b.first - a.first;
  return span > 0 ? float(a.second + (b.second - a.second) * (t - a.first) / span) : b.second;
}

// A gesture's lead: how long before `from` its window opens (3.3).
double leadOf(const LineGesture& g, const LineRowDef& d) {
  const double tau = g.tau > 0 ? g.tau : 0.5 * (d.tauUp + d.tauDown);
  return g.prep * 2 * d.zeta * tau;
}

// Its activation: smooth (a raised cosine's half) over `edge` at both ends of the window.
double activation(const LineGesture& g, double lead, double t) {
  const double edge = std::max(1e-4, double(g.edge));
  const double a = (t - (g.from - lead)) / edge + 0.5, b = (g.to - t) / edge + 0.5;
  const double u = std::clamp(std::min(a, b), 0.0, 1.0);
  return 0.5 - 0.5 * std::cos(M_PI * u);
}

}  // namespace

const LineRowDef& lineRow(LineRow r) { return kRows[int(r)]; }
const char* originName(Origin o) { return kOrigins[int(o)]; }

void lineStep(double* x, double* v, double u, double tau, double zeta, double h) {
  const double w = 1 / std::max(1e-5, tau), y0 = *x - u, v0 = *v;
  double y, vv;
  if (std::fabs(zeta - 1) < 1e-3) {
    const double e = std::exp(-w * h), c = v0 + w * y0;
    y = (y0 + c * h) * e;
    vv = (v0 - w * c * h) * e;
  } else if (zeta < 1) {
    const double wd = w * std::sqrt(1 - zeta * zeta), e = std::exp(-zeta * w * h);
    const double c = std::cos(wd * h), s = std::sin(wd * h), b = (v0 + zeta * w * y0) / wd;
    y = e * (y0 * c + b * s);
    vv = e * (v0 * c - (zeta * w * b + wd * y0) * s);
  } else {
    const double r = w * std::sqrt(zeta * zeta - 1), l1 = -zeta * w + r, l2 = -zeta * w - r;
    const double a = (v0 - l2 * y0) / (l1 - l2), b = y0 - a;
    const double e1 = std::exp(l1 * h), e2 = std::exp(l2 * h);
    y = a * e1 + b * e2;
    vv = a * l1 * e1 + b * l2 * e2;
  }
  *x = u + y;
  *v = vv;
}

void SingLine::clear() {
  gest_.clear();
  jump_.clear();
  coup_.clear();
  n_ = 0;
  for (int r = 0; r < int(LineRow::kCount); ++r) {
    x_[r].clear();
    v_[r].clear();
    restSet_[r] = false;
  }
}

void SingLine::scaleRow(LineRow r, float k) {
  for (LineGesture& g : gest_)
    if (g.row == r) g.alpha *= k;
}

void SingLine::add(LineGesture g) {
  if (g.to < g.from) std::swap(g.from, g.to);
  gest_.push_back(std::move(g));
}

void SingLine::add(const LineJump& j) {
  if (lineRow(j.row).jumps) jump_.push_back(j);
}

bool SingLine::reaches(int from, int to) const {
  if (from == to) return true;
  for (const Coupling& c : coup_)
    if (c.from == from && reaches(c.to, to)) return true;
  return false;
}

bool SingLine::couple(LineRow from, LineRow to, float gain) {
  if (reaches(int(to), int(from))) return false;
  coup_.push_back({int(from), int(to), gain});
  return true;
}

void SingLine::setRest(LineRow r, float value) {
  rest_[int(r)] = value;
  restSet_[int(r)] = true;
}

void SingLine::solve(double from, double to, uint32_t singer, double wander) {
  from_ = from;
  n_ = std::max(2, int(std::ceil((to - from) / kStep)) + 1);
  std::stable_sort(jump_.begin(), jump_.end(), [](const LineJump& a, const LineJump& b) { return a.at < b.at; });
  for (int r = 0; r < int(LineRow::kCount); ++r) {
    x_[r].clear();
    v_[r].clear();
  }
  // (the order: a row after every row coupled into it; there are no rings, couple())
  std::vector<int> order;
  std::vector<char> placed(int(LineRow::kCount), 0);
  while (order.size() < size_t(LineRow::kCount))
    for (int r = 0; r < int(LineRow::kCount); ++r) {
      if (placed[r]) continue;
      bool ready = true;
      for (const Coupling& c : coup_)
        if (c.to == r && !placed[c.from]) ready = false;
      if (ready) placed[r] = 1, order.push_back(r);
    }
  for (int r : order) {
    const LineRowDef& d = kRows[r];
    std::vector<Coupling> into;
    for (const Coupling& c : coup_)
      if (c.to == r && !x_[c.from].empty()) into.push_back(c);
    // (the row's gestures, by when their windows open, and its jumps)
    struct Act { const LineGesture* g; double lead, open, close; };
    std::vector<Act> acts;
    for (const LineGesture& g : gest_)
      if (int(g.row) == r) {
        const double lead = leadOf(g, d);
        acts.push_back({&g, lead, g.from - lead - g.edge, g.to + g.edge});
      }
    std::vector<const LineJump*> jumps;
    for (const LineJump& j : jump_)
      if (int(j.row) == r) jumps.push_back(&j);
    const bool noisy = wander > 0 && (d.noise > 0 || d.noiseRel > 0) && d.noiseTau > 0;
    if (acts.empty() && jumps.empty() && !noisy && into.empty()) continue;
    std::stable_sort(acts.begin(), acts.end(), [](const Act& a, const Act& b) { return a.open < b.open; });
    const double rest = restSet_[r] ? rest_[r] : d.rest;
    Rng rng(streamSeed(Stream::kSingLineWander, singer, uint64_t(r)));
    const double keep = noisy ? std::exp(-kStep / d.noiseTau) : 0, kick = noisy ? std::sqrt(1 - keep * keep) : 0;  // (the wander of unit size; scaled where it pulls)
    double x = rest, v = 0, noise = 0;
    size_t first = 0, nextJump = 0;
    x_[r].resize(n_);
    v_[r].resize(n_);
    for (int k = 0; k < n_; ++k) {
      const double t = from + k * kStep;
      // (the jumps due by now: the row set, its speed gone)
      while (nextJump < jumps.size() && jumps[nextJump]->at <= t) {
        const LineJump& j = *jumps[nextJump++];
        x = std::clamp(j.relative ? x + j.value : double(j.value), double(d.lo), double(d.hi));
        v = 0;
      }
      x_[r][k] = float(x);
      v_[r][k] = float(v);
      // (the target and the stiffness over the step, at its middle: the blend of 3.3)
      const double tm = t + 0.5 * kStep;
      while (first < acts.size() && acts[first].close < tm) ++first;
      // Each pull is a spring of its own stiffness k = 1 / tau^2 toward its own target; the row feels their sum:
      // the target is the pulls' mean by strength x stiffness, the stiffness their mean by strength. (Up and
      // down apart: a row with two speeds takes the one of the way it is pulled.)
      double sw = 0, kUp = 0, kDown = 0, tUp = 0, tDown = 0;
      for (size_t i = first; i < acts.size() && acts[i].open <= tm; ++i) {
        const Act& a = acts[i];
        if (a.close < tm) continue;
        const double w = a.g->alpha * activation(*a.g, a.lead, tm);
        if (w <= 0) continue;
        const double tu = a.g->tau > 0 ? a.g->tau : d.tauUp, td = a.g->tau > 0 ? a.g->tau : d.tauDown, target = pathAt(*a.g, tm);
        sw += w;
        kUp += w / (tu * tu), tUp += w / (tu * tu) * target;
        kDown += w / (td * td), tDown += w / (td * td) * target;
      }
      // (the rest value takes the share the gestures leave: all of it when none is active, none under a gesture
      // of strength 1, so a gesture's target and speed are its own)
      const double left = std::max(0.0, 1 - sw);
      sw += left;
      kUp += left / (d.tauUp * d.tauUp), tUp += left / (d.tauUp * d.tauUp) * rest;
      kDown += left / (d.tauDown * d.tauDown), tDown += left / (d.tauDown * d.tauDown) * rest;
      if (noisy) {
        // (an Ornstein-Uhlenbeck wander: four uniforms' sum as its normal draw)
        const double z = (rng.sym() + rng.sym() + rng.sym() + rng.sym()) * 0.8660254037844386;
        noise = noise * keep + kick * z;
      }
      // (the couplings, from the rows already solved, at the step's beginning)
      double pull = wander * (d.noise + d.noiseRel * std::fabs(tUp / kUp)) * noise;
      for (const Coupling& c : into) pull += c.gain * (x_[c.from][k] - (restSet_[c.from] ? rest_[c.from] : kRows[c.from].rest));
      const bool up = tUp / kUp + pull >= x;
      const double u = (up ? tUp / kUp : tDown / kDown) + pull;
      const double tau = 1 / std::sqrt((up ? kUp : kDown) / sw);
      lineStep(&x, &v, u, tau, d.zeta, kStep);
      if (d.speedUp > 0) v = std::min(v, double(d.speedUp));
      if (d.speedDown > 0) v = std::max(v, -double(d.speedDown));
      if (x < d.lo) x = d.lo, v = std::max(v, 0.0);
      if (x > d.hi) x = d.hi, v = std::min(v, 0.0);
    }
  }
}

float SingLine::at(LineRow r, double t) const {
  const std::vector<float>& x = x_[int(r)];
  if (x.empty()) return restSet_[int(r)] ? rest_[int(r)] : kRows[int(r)].rest;
  const double q = std::clamp((t - from_) / kStep, 0.0, double(n_ - 1));
  const int k = std::min(int(q), n_ - 2);
  return float(x[k] + (x[k + 1] - x[k]) * (q - k));
}

float SingLine::speed(LineRow r, double t) const {
  const std::vector<float>& v = v_[int(r)];
  if (v.empty()) return 0;
  const double q = std::clamp((t - from_) / kStep, 0.0, double(n_ - 1));
  const int k = std::min(int(q), n_ - 2);
  return float(v[k] + (v[k + 1] - v[k]) * (q - k));
}

void SingLine::trace(std::FILE* f, int every) const {
  std::fprintf(f, "# t");
  for (int r = 0; r < int(LineRow::kCount); ++r)
    if (!x_[r].empty()) std::fprintf(f, " %s", kRows[r].name);
  std::fprintf(f, "\n");
  for (int k = 0; k < n_; k += std::max(1, every)) {
    std::fprintf(f, "%.3f", from_ + k * kStep);
    for (int r = 0; r < int(LineRow::kCount); ++r)
      if (!x_[r].empty()) std::fprintf(f, " %.4f", x_[r][k]);
    std::fprintf(f, "\n");
  }
}

}  // namespace pajupilli
