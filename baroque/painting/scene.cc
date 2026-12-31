// A still life for the painter: a violin against books, a lute on its face, a recorder, a sheet of music, oranges and a candle on a Turkish
// carpet, lit by a window high at the left. Distance fields, traced; lengths in metres. scene OUT.ppm ROWS SAMPLES
// SAMPLES 0: the painter's guide instead: red how much a place matters, green what is no backdrop, blue nearness.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "../../src/rng.h"
using pajupilli::Rng;
struct V { double x, y, z; };
static V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static V operator*(V a, double s) { return {a.x * s, a.y * s, a.z * s}; }
static V operator*(V a, V b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
static double dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static V unit(V a) { return a * (1 / std::sqrt(dot(a, a))); }
static V cross(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
static double clamp(double x, double a, double b) { return x < a ? a : x > b ? b : x; }
static double smooth(double a, double b, double x) { x = clamp((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); }
// A place of its own for each thing: u across, v along, w out of its face.
struct Frame { V o, u, v, w; V in(V p) const { p = p - o; return {dot(p, u), dot(p, v), dot(p, w)}; } };
static Frame frame(V o, V along, V face) { V v = unit(along), u = unit(cross(v, face)); return {o, u, v, cross(u, v)}; }
static double box(V p, V h, double r) { const V q{std::fabs(p.x) - h.x + r, std::fabs(p.y) - h.y + r, std::fabs(p.z) - h.z + r}, m{std::max(q.x, 0.0), std::max(q.y, 0.0), std::max(q.z, 0.0)}; return std::sqrt(dot(m, m)) + std::min(std::max({q.x, q.y, q.z}), 0.0) - r; }
static double rod(V p, V a, V b, double ra, double rb) { const V d = b - a, q = p - a; const double t = clamp(dot(q, d) / dot(d, d), 0, 1); const V e = q - d * t; return std::sqrt(dot(e, e)) - (ra + (rb - ra) * t); }
// Half the width of a violin's body at v (0 at the bottom, 0.355 at the top), through the measures of a common pattern.
static double line(const std::vector<std::array<double, 2>>& p, double v) {
  size_t i = 1; while (i + 1 < p.size() && v > p[i][0]) ++i; const double t = clamp((v - p[i - 1][0]) / (p[i][0] - p[i - 1][0]), 0, 1); return p[i - 1][1] + (p[i][1] - p[i - 1][1]) * (3 - 2 * t) * t * t; }
static double waist(double v) {
  if (v < 0 || v > 0.355) return -std::max(-v, v - 0.355);
  if (v < 0.075) return 0.104 * std::sqrt(1 - std::pow(1 - v / 0.075, 2.3)); if (v > 0.285) return 0.084 * std::sqrt(std::max(0.0, 1 - std::pow((v - 0.285) / 0.07, 2.3)));
  static const std::vector<std::array<double, 2>> p{{0.075, 0.104}, {0.128, 0.089}, {0.136, 0.082}, {0.19, 0.055}, {0.236, 0.069}, {0.243, 0.073}, {0.285, 0.084}}; return line(p, v); }
enum { kCarpet, kWall, kViolin, kBlack, kString, kMaple, kLute, kSpruce, kBox, kPaper, kLeather, kPages, kBrass, kWax, kOrange, kFlame, kKinds };
struct Hit { double d = 1e9; int kind = 0; V at{}; };
static const Frame violin = frame({-0.36, 0.035, 0.05}, {-0.30, 0.86, -0.42}, {0.10, 0.44, 0.90}), lute = frame({0.13, 0.004, -0.02}, {0.93, 0.05, 0.36}, {0, -1, 0}),
  recorder = frame({-0.10, 0.018, 0.25}, {0.95, 0.02, -0.28}, {0, 1, 0}), sheet = frame({-0.115, 0.004, 0.235}, {-0.25, 0, -1}, {0, 1, 0}), book1 = frame({-0.46, 0.035, -0.17}, {1, 0, 0.12}, {0, 1, 0}), book2 = frame({-0.44, 0.10, -0.18}, {1, 0, -0.10}, {0, 1, 0}), book3 = frame({-0.47, 0.158, -0.19}, {1, 0, 0.2}, {0, 1, 0});
static const V stick{0.03, 0, -0.20}, flame{0.03, 0.417, -0.20};
static const std::array<V, 3> oranges{{{0.60, 0.040, 0.20}, {0.685, 0.038, 0.155}, {0.505, 0.037, 0.235}}};
static const V window = {-1.5, 1.75, 1.15};
static void near(Hit& h, double d, int kind, V at) { if (d < h.d) h = {d, kind, at}; }
static Hit world(V p) {
  Hit h; near(h, (p.y - 0.004 * std::sin(p.x * 9 + 2 * std::sin(p.z * 5)) * smooth(0.25, 0.42, p.z)) * 0.95, kCarpet, p); near(h, p.z + 0.75, kWall, p);
  { const V q = violin.in(p); const double far = std::sqrt(dot(q - V{0, 0.26, 0}, q - V{0, 0.26, 0})) - 0.36;
    if (far > 0.05) near(h, far, kBlack, q); else {
      const double side = (std::fabs(q.x) - waist(q.y)) * 0.62, arch = 0.0165 * smooth(0, 0.055, -side / 0.62), d = std::max(side, std::fabs(q.z) - 0.017 - arch); near(h, d * 0.75, kViolin, q);
      near(h, box(q - V{0, 0.36, 0.030}, {0.0135, 0.142, 0.0045}, 0.004), kBlack, q); near(h, box(q - V{0, 0.42, 0.018}, {0.011, 0.075, 0.011}, 0.009), kMaple, q);  // fingerboard, neck
      near(h, box(q - V{0, 0.065, 0.043}, {0.009 + 0.010 * smooth(0.02, 0.11, q.y), 0.053, 0.0035}, 0.003) * 0.9, kBlack, q); near(h, box(q - V{0, 0.195, 0.048}, {0.021, 0.0016, 0.017}, 0.001), kMaple, q);  // tailpiece, bridge
      near(h, box(q - V{0, 0.525, 0.012}, {0.0115, 0.034, 0.011}, 0.005), kMaple, q); { const V c = q - V{0, 0.573, 0.006}; const double r = std::hypot(c.y, c.z); near(h, std::max(r - 0.0175 + 0.0022 * std::sin(std::atan2(c.z, c.y) + r * 700), std::fabs(c.x) - 0.010 - 0.008 * smooth(0.016, 0.004, r)) * 0.6, kMaple, q); }  // pegbox, scroll
      for (int i = 0; i < 4; ++i) { const double s = i & 1 ? 1 : -1, y = 0.505 + 0.012 * i; near(h, rod(q, {0, y, 0.013}, {s * 0.036, y, 0.013}, 0.0032, 0.0036), kBlack, q); near(h, (rod(q, {s * 0 + (i - 1.5) * 0.0105, 0.195, 0.0655}, {(i - 1.5) * 0.0052, 0.50, 0.0365}, 0.0009, 0.0009)), kString, q); near(h, rod(q, {(i - 1.5) * 0.0105, 0.195, 0.0655}, {(i - 1.5) * 0.008, 0.112, 0.048}, 0.0009, 0.0009), kString, q); }
    } }
  { V q = lute.in(p); q.z = -q.z; const double far = std::sqrt(dot(q - V{0, 0.28, 0}, q - V{0, 0.28, 0})) - 0.46;  // (w up: the back)
    if (far > 0.05) near(h, far, kLute, q); else {
      const double v = q.y / 0.46, wide = v <= 0 || v >= 1 ? 0 : 0.158 * std::pow(std::sin(M_PI * std::pow(v, 0.62)), 0.72), r = std::hypot(q.x, q.z * 1.06), a = std::atan2(q.z, q.x); double d = r - wide - 0.0011 * std::fabs(std::sin(a * 6.5));
      if (v < 0) d = std::hypot(r, q.y); if (v > 1) d = std::hypot(r, q.y - 0.46); near(h, std::max(d * 0.6, -q.z), kLute, q); near(h, std::max(d * 0.6 - 0.002, std::fabs(q.z + 0.001) - 0.0015), kSpruce, q);
      near(h, box(q - V{0, 0.53, 0.008}, {0.024, 0.115, 0.013}, 0.011), kBlack, q); { const V e = q - V{0, 0.645, 0.012}; const V f{e.x, e.y * 0.17 + e.z * 0.985, e.y * 0.985 - e.z * 0.17}; near(h, box(f - V{0, 0.09, 0}, {0.022 - 0.05 * clamp(f.y, 0, 0.18), 0.095, 0.010}, 0.004) * 0.9, kBlack, q);
        for (int i = 0; i < 6; ++i) { const double y = 0.03 + 0.024 * i; near(h, rod(f, {-0.048, y, 0}, {0.048, y, 0}, 0.0034, 0.0034), kMaple, q); } } } }
  { const V q = recorder.in(p); static const std::vector<std::array<double, 2>> bore{{-0.02, 0.0125}, {0.055, 0.0165}, {0.062, 0.0205}, {0.078, 0.0205}, {0.085, 0.0155}, {0.30, 0.0125}, {0.307, 0.0180}, {0.322, 0.0180}, {0.33, 0.0130}, {0.37, 0.0165}, {0.39, 0.0125}, {0.40, 0.0185}, {0.41, 0.0170}};
    double d = std::max((std::hypot(q.x, q.z) - line(bore, q.y)) * 0.8, std::max(-0.02 - q.y, q.y - 0.41)); near(h, d, kBox, q); }
  { V q = sheet.in(p); q.z -= 0.0025 + 0.05 * std::pow(clamp((q.x + 0.02) / 0.2, 0, 1), 2) * 0.35 + 0.003 * std::sin(q.y * 17 + 1); near(h, std::max(box(q, {0.155, 0.115, 0.0011}, 0.0008) * 0.8, 0.0), kPaper, q); }
  int n = 0; for (const Frame* b : {&book1, &book2, &book3}) { const V q = b->in(p); const double t = n == 0 ? 0.034 : n == 1 ? 0.030 : 0.026, l = n == 0 ? 0.16 : n == 1 ? 0.145 : 0.12, m = n == 0 ? 0.115 : 0.10; near(h, box(q, {m - 0.005, l - 0.005, t - 0.004}, 0.002), kPages, q);
    near(h, box({q.x, q.y, std::fabs(q.z) - t + 0.002}, {m, l, 0.003}, 0.002), kLeather, {q.x, q.y, q.z + 10.0 * n}); near(h, box({q.x - m, q.y, q.z}, {0.006, l, t + 0.001}, 0.005), kLeather, {q.x, q.y, q.z + 10.0 * n}); near(h, box({q.x + m, q.y, q.z}, {0.006, l, t + 0.001}, 0.005), kLeather, {q.x, q.y, q.z + 10.0 * n}); ++n; }
  { const V q = p - stick; const double r = std::hypot(q.x, q.z); static const std::vector<std::array<double, 2>> turned{{0, 0.075}, {0.008, 0.075}, {0.02, 0.058}, {0.032, 0.022}, {0.05, 0.013}, {0.075, 0.027}, {0.10, 0.013}, {0.145, 0.011}, {0.165, 0.024}, {0.185, 0.013}, {0.20, 0.018}, {0.212, 0.043}, {0.218, 0.043}, {0.224, 0.017}, {0.25, 0.018}};
    near(h, std::max((r - line(turned, q.y)) * 0.45, q.y - 0.25), kBrass, q); near(h, std::max(r - 0.0125 - 0.0012 * std::sin(std::atan2(q.z, q.x) * 3 + q.y * 20), q.y - 0.385 + 0.2 * r) * 0.85, kWax, q); near(h, rod(q, {0, 0.38, 0}, {0.001, 0.395, 0}, 0.0013, 0.0013), kBlack, q);
    const V f{q.x, (q.y - 0.417) / 2.6, q.z}; const double w = 0.0105 * (1 - 0.35 * clamp((q.y - 0.40) / 0.05, 0, 1)); near(h, (std::sqrt(dot(f, f)) - w) * 0.9, kFlame, q); }
  for (const V& o : oranges) { const V q = p - o; const double r = std::sqrt(dot(q, q)); near(h, r - 0.0395 - 0.0004 * std::sin(q.x * 900) * std::sin(q.y * 900) * std::sin(q.z * 900) + 0.004 * smooth(0.016, 0, std::hypot(q.x - 0.012, q.z - 0.01)) * (q.y > 0), kOrange, q); }
  return h; }
struct Look { V colour; double shine, sharp; };
static Look look(const Hit& h, V p) {
  const V q = h.at; const auto grain = [](double x) { return 0.5 + 0.5 * std::sin(x + 1.7 * std::sin(x * 0.37) + std::sin(x * 2.3)); };
  switch (h.kind) {
    case kCarpet: { const double x = p.x * 6.5, z = p.z * 6.5, a = std::fabs(x - std::round(x)) + std::fabs(z - std::round(z)); const int n = int(std::floor(a * 9)); const bool odd = (int(std::round(x)) + int(std::round(z))) & 1;
      const V red{0.150, 0.016, 0.010}, blue{0.016, 0.022, 0.040}, gold{0.190, 0.095, 0.026}, dark{0.030, 0.010, 0.008}; V c = n == 0 ? gold : n == 1 ? (odd ? blue : red) : n == 2 ? dark : n == 3 ? gold : n < 6 ? (odd ? red : blue) : n == 6 ? dark : red; const double pile = 0.8 + 0.2 * std::sin(p.x * 1900) * std::sin(p.z * 1900); return {c * pile, 0.0, 8}; }
    case kWall: return {V{0.075, 0.050, 0.030} * (0.12 + 0.75 * smooth(-0.28, 0.10, p.y - 0.18 - 0.42 * p.x) * smooth(0.75, 0.1, p.y - 0.18 - 0.42 * p.x) + 0.05 * std::sin(p.x * 13 + 3 * std::sin(p.y * 9))), 0, 8};
    case kViolin: { const double e = std::fabs(q.x) - waist(q.y); if (std::fabs(q.z) < 0.0145) return {V{0.30, 0.095, 0.025} * (0.7 + 0.5 * grain(q.y * 330)), 0.5, 60};
      // The holes: an S of two eyes and a slant; the purfling: a thin black line along the edge.
      const double s = std::fabs(q.x), v = q.y - 0.195, mid = 0.045 - 0.20 * v * (1 - 260 * v * v) * 1.0, slit = std::fabs(s - mid) - 0.0036 * (1 - std::fabs(v) / 0.05); const bool hole = q.z > 0 && ((std::fabs(v) < 0.031 && slit < 0.0008) || std::hypot(s - 0.0335, v - 0.032) < 0.0046 || std::hypot(s - 0.0565, v + 0.032) < 0.0058);
      if (hole) return {{0.008, 0.004, 0.003}, 0, 8}; if (e > -0.0062 && e < -0.0044) return {{0.03, 0.012, 0.006}, 0.3, 60}; return {V{0.50, 0.125, 0.020} * (0.80 + 0.25 * grain(q.x * 1500)) * (0.72 + 0.4 * smooth(0.0, 0.07, -e)), 0.6, 90}; }
    case kBlack: return {{0.016, 0.012, 0.010}, 0.45, 50};
    case kString: return {{0.62, 0.52, 0.33}, 0.5, 40};
    case kMaple: return {V{0.40, 0.17, 0.055} * (0.75 + 0.4 * grain(q.y * 400)), 0.45, 60};
    case kLute: { const int rib = int(std::floor(std::atan2(q.z, q.x) * 6.5 / M_PI + 20)); const double seam = std::fabs(std::sin(std::atan2(q.z, q.x) * 6.5)); const V c = rib & 1 ? V{0.42, 0.185, 0.055} : V{0.17, 0.048, 0.016}; return {seam < 0.07 ? V{0.62, 0.45, 0.24} : c * (0.8 + 0.3 * grain(q.y * 120 + rib * 2)), 0.55, 70}; }
    case kSpruce: return {{0.62, 0.42, 0.20}, 0.2, 30};
    case kBox: { for (int i = 0; i < 7; ++i) { const double y = 0.13 + 0.027 * i + (i == 6 ? 0.012 : 0), r = i > 4 ? 0.0034 : 0.0044; if (q.z > 0 && std::hypot(q.x, q.y - y) < r) return {{0.012, 0.006, 0.004}, 0, 8}; } if (q.z > 0 && std::fabs(q.x) < 0.006 && std::fabs(q.y - 0.040) < 0.005) return {{0.02, 0.01, 0.006}, 0, 8};
      return {V{0.66, 0.40, 0.145} * (0.85 + 0.2 * grain(q.x * 500 + q.y * 14)), 0.45, 50}; }
    case kPaper: { const V white{0.80, 0.71, 0.53}; const double m = 0.012, v = q.y + 0.10; const int system = int(std::floor(v / 0.034)); const double in = v - system * 0.034; if (std::fabs(q.x) > 0.135 || v < 0 || v > 0.2) return {white, 0, 8};
      const double y = in / 0.0030; if (y < 4.3 && std::fabs(y - std::round(y)) < 0.17) return {white * 0.35, 0, 8}; const int k = int(std::floor((q.x + 0.135) / m)); const double nx = (q.x + 0.135) - (k + 0.5) * m, ny = in - 0.0030 * (0.5 + 0.5 * ((k * 5 + system * 3) % 8)); if (std::hypot(nx * 0.8, ny) < 0.0020 || (std::fabs(nx - 0.0021) < 0.0005 && ny > 0 && ny < 0.011)) return {{0.03, 0.02, 0.015}, 0, 8}; return {white, 0, 8}; }
    case kLeather: { const int b = int(std::round(q.z / 10)); const double z = q.z - 10 * b; const V c = b == 0 ? V{0.17, 0.055, 0.025} : b == 1 ? V{0.075, 0.095, 0.045} : V{0.30, 0.17, 0.075}; const double band = std::fabs(std::fmod(std::fabs(q.y) + 0.02, 0.05) - 0.025); (void)z; return {band < 0.0022 ? V{0.62, 0.40, 0.12} : c, 0.3, 30}; }
    case kPages: return {V{0.68, 0.56, 0.36} * (0.75 + 0.25 * std::sin(q.z * 2600)), 0, 8};
    case kBrass: return {{0.36, 0.20, 0.045}, 1.8, 70};
    case kWax: return {{0.85, 0.74, 0.50}, 0.25, 25};
    case kOrange: return {{0.80, 0.27, 0.025}, 0.3, 30}; }
  return {{1, 1, 1}, 0, 8}; }
static double shade(V p, V to, double far) { double t = 0.004; for (int i = 0; i < 160 && t < far; ++i) { const Hit h = world(p + to * t); if (h.kind != kFlame && h.d < 0.0002) return 0; t += std::max(h.d, 0.0012); } return 1; }
static V guide(V o, V d) {
  double t = 0.5; Hit h; for (int i = 0; i < 220 && t < 6; ++i) { h = world(o + d * t); if (h.d < 0.00025 * t) break; t += h.d; }
  const double matters = h.kind == kWall ? 0.06 : h.kind == kCarpet ? 0.22 : h.kind == kFlame || h.kind == kString || h.kind == kMaple ? 0.95 : h.kind == kViolin || h.kind == kLute || h.kind == kBox ? 0.8 : 0.65; return {matters, h.kind == kWall ? 0.0 : 1.0, clamp(1 - (t - 1.35) / 1.3, 0, 1)}; }
static V trace(V o, V d, Rng& rng) {
  double t = 0.5; Hit h; int i = 0; for (; i < 220 && t < 6; ++i) { h = world(o + d * t); if (h.d < 0.00025 * t) break; t += h.d; } if (t >= 6) return {0.004, 0.003, 0.002};
  const V p = o + d * t; if (h.kind == kFlame) { const double y = (h.at.y - 0.39) / 0.05; return V{2.2, 1.35 - 0.3 * y, 0.45 - 0.2 * y} * (0.8 + 0.5 * y); }
  const double e = 0.0004; const auto f = [&](V q) { return world(q).d; }; const V n = unit({f(p + V{e, 0, 0}) - f(p - V{e, 0, 0}), f(p + V{0, e, 0}) - f(p - V{0, e, 0}), f(p + V{0, 0, e}) - f(p - V{0, 0, e})}); const Look s = look(h, p); V sum{};
  const auto lamp = [&](V at, V power, double shining) { const V l = at - p; const double r2 = dot(l, l), r = std::sqrt(r2); const V u = l * (1 / r); const double c = dot(n, u); if (c <= 0) return; const double open = shade(p + n * 0.0012, u, r - 0.03); if (open <= 0) return; const double half = std::max(0.0, dot(n, unit(u - d))); sum = sum + (s.colour * c + (h.kind == kBrass ? V{1, 0.68, 0.28} : V{1, 0.95, 0.85}) * (s.shine * shining * std::pow(half, s.sharp))) * power * (open / r2); };
  lamp(window + V{0.0, 0.32 * rng.sym(), 0.32 * rng.sym()}, {15.5, 13.6, 10.6}, 0.55); lamp(flame + V{0.008 * rng.sym(), 0.02 * rng.sym(), 0.008 * rng.sym()}, {0.11, 0.058, 0.018}, 0.3);
  // The dim light of the room, less in the hollows.
  double hollow = 0; for (int k = 1; k <= 4; ++k) { const double r = 0.012 * k * k; hollow += (r - world(p + n * r).d) / r / (1 << k); } const double open = clamp(1 - 1.1 * hollow, 0.05, 1); sum = sum + s.colour * V{0.045, 0.034, 0.026} * (open * (0.6 + 0.4 * n.y)); if (h.kind == kWax) sum = sum + V{0.7, 0.33, 0.08} * smooth(0.27, 0.40, h.at.y); return sum; }
int main(int argc, char** argv) {
  const int rows = argc > 2 ? std::atoi(argv[2]) : 200, samples = argc > 3 ? std::atoi(argv[3]) : 2, columns = rows * 8 / 3; std::vector<unsigned char> out(size_t(3) * rows * columns);
  const V eye{0.06, 0.52, 1.75}, at{0.095, 0.232, 0}, z = unit(at - eye), x = unit(cross(z, {0, 1, 0})), y = cross(x, z); Rng rng(1700);
  for (int r = 0; r < rows; ++r) { if (r % (rows / 8) == 0) std::fprintf(stderr, "row %d of %d\n", r, rows);
    for (int c = 0; c < columns; ++c) { V sum{};
      if (!samples) { const V k = guide(eye, unit(z + x * ((c + 0.5 - columns / 2.0) / rows * 0.42) + y * ((rows / 2.0 - r - 0.5) / rows * 0.42))); unsigned char* q = &out[3 * (size_t(r) * columns + c)]; q[0] = (unsigned char)(255 * k.x); q[1] = (unsigned char)(255 * k.y); q[2] = (unsigned char)(255 * k.z); continue; } for (int s = 0; s < samples; ++s) { const double u = (c + rng.unit() - columns / 2.0) / rows * 0.42, v = (rows / 2.0 - r - rng.unit()) / rows * 0.42; const V k = trace(eye, unit(z + x * u + y * v), rng); sum = sum + V{std::min(k.x, 3.0), std::min(k.y, 3.0), std::min(k.z, 3.0)}; }
      const auto tone = [&](double e) { e = e / samples * 1.25; e = e * (1 + e / 9) / (1 + e * 0.75); return (unsigned char)(255 * clamp(std::pow(e, 1 / 2.2), 0, 1)); }; unsigned char* q = &out[3 * (size_t(r) * columns + c)]; q[0] = tone(sum.x); q[1] = tone(sum.y); q[2] = tone(sum.z); } }
  FILE* f = std::fopen(argv[1], "wb"); if (!f) return 1; std::fprintf(f, "P6\n%d %d\n255\n", columns, rows); std::fwrite(out.data(), 1, out.size(), f); return std::fclose(f); }
