#include "plate.h"
#include "rng.h"
#include "vmath.h"

#include <elf.h>
#include <link.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#ifdef __AVX512F__
#include <immintrin.h>
#endif

extern char** environ;

namespace pajupilli {

// --- The build cache.
namespace {
std::mutex gCacheMu;
std::map<std::string, std::string>& memCache() {
  static std::map<std::string, std::string> m;
  return m;
}
const std::string& binaryId() { return binaryIdentity(); }
std::string cachePath(const char* kind, const std::string& key) {
  const char* home = std::getenv("HOME");
  if (const char* v = std::getenv("PJ_NOCALCACHE"); (v && *v && std::atof(v) != 0) || !home || binaryId().empty()) return "";
  const std::string cache = std::string(home) + "/.cache", dir = cache + "/pajupilli";
  mkdir(cache.c_str(), 0755);
  mkdir(dir.c_str(), 0755);
  char name[64];
  std::snprintf(name, sizeof name, "/%s-%016llx.bin", kind, static_cast<unsigned long long>(std::hash<std::string>{}(key)));
  return dir + name;
}
const char kMagic[8] = {'p', 'j', 't', 'a', 'b', 'l', 'e', '1'};
}  // namespace

const std::string& binaryIdentity() {
  static const std::string id = [] {
    // The linker's build ID (.note.gnu.build-id, a hash of the program's contents), found in the running
    // program's own note segments.
    std::string hex;
    dl_iterate_phdr(
        [](struct dl_phdr_info* info, size_t, void* out) {
          for (int i = 0; i < info->dlpi_phnum; ++i) {
            const ElfW(Phdr)& ph = info->dlpi_phdr[i];
            if (ph.p_type != PT_NOTE) continue;
            const char* p = reinterpret_cast<const char*>(info->dlpi_addr + ph.p_vaddr);
            const char* end = p + ph.p_memsz;
            const size_t align = ph.p_align == 8 ? 8 : 4;
            auto up = [align](size_t v) { return (v + align - 1) / align * align; };
            while (p + sizeof(ElfW(Nhdr)) <= end) {
              ElfW(Nhdr) nh;
              std::memcpy(&nh, p, sizeof nh);
              const char* name = p + sizeof nh;
              const char* desc = name + up(nh.n_namesz);
              if (desc + nh.n_descsz > end) break;
              if (nh.n_type == NT_GNU_BUILD_ID && nh.n_namesz == 4 && std::memcmp(name, "GNU", 4) == 0 && nh.n_descsz > 0) {
                std::string& h = *static_cast<std::string*>(out);
                char two[3];
                for (unsigned k = 0; k < nh.n_descsz; ++k) {
                  std::snprintf(two, sizeof two, "%02x", static_cast<unsigned char>(desc[k]));
                  h += two;
                }
                return 1;
              }
              p = desc + up(nh.n_descsz);
            }
          }
          return 1;  // (the first entry is the program itself: the libraries after it are not looked at)
        },
        &hex);
    if (!hex.empty()) return "id/" + hex;
    struct stat st;
    if (stat("/proc/self/exe", &st) != 0) return std::string();
    return std::to_string(st.st_size) + "/" + std::to_string(st.st_mtime);
  }();
  return id;
}

bool loadBuildCache(const char* kind, const std::string& key, std::string* blob) {
  const std::string full = std::string(kind) + "\n" + binaryId() + "\n" + key;
  {
    std::lock_guard<std::mutex> lock(gCacheMu);
    auto it = memCache().find(full);
    if (it != memCache().end()) {
      *blob = it->second;
      return true;
    }
  }
  const std::string path = cachePath(kind, key);
  if (path.empty()) return false;
  FILE* f = std::fopen(path.c_str(), "rb");
  if (!f) return false;
  bool ok = false;
  char magic[8];
  uint64_t n = 0;
  if (std::fread(magic, 1, 8, f) == 8 && std::memcmp(magic, kMagic, 8) == 0 && std::fread(&n, sizeof n, 1, f) == 1 && n == full.size()) {
    std::string k(n, '\0');
    if (std::fread(&k[0], 1, n, f) == n && k == full && std::fread(&n, sizeof n, 1, f) == 1 && n < (uint64_t(1) << 32)) {
      blob->assign(n, '\0');
      ok = std::fread(&(*blob)[0], 1, n, f) == n;
    }
  }
  std::fclose(f);
  if (ok) {
    std::lock_guard<std::mutex> lock(gCacheMu);
    memCache()[full] = *blob;
  }
  return ok;
}

void storeBuildCache(const char* kind, const std::string& key, const std::string& blob) {
  const std::string full = std::string(kind) + "\n" + binaryId() + "\n" + key;
  {
    std::lock_guard<std::mutex> lock(gCacheMu);
    memCache()[full] = blob;
  }
  const std::string path = cachePath(kind, key);
  if (path.empty()) return;
  // (written aside and renamed: a reader never sees half a file; unique per call across threads)
  static std::atomic<uint64_t> gTmpSeq{0};
  const std::string tmp = path + ".tmp" + std::to_string(getpid()) + "." + std::to_string(gTmpSeq.fetch_add(1, std::memory_order_relaxed));
  FILE* f = std::fopen(tmp.c_str(), "wb");
  if (!f) return;
  const uint64_t nk = full.size(), nb = blob.size();
  bool ok = std::fwrite(kMagic, 1, 8, f) == 8 && std::fwrite(&nk, sizeof nk, 1, f) == 1 && std::fwrite(full.data(), 1, nk, f) == nk &&
            std::fwrite(&nb, sizeof nb, 1, f) == 1 && std::fwrite(blob.data(), 1, nb, f) == nb;
  ok = std::fclose(f) == 0 && ok;
  if (ok) std::rename(tmp.c_str(), path.c_str());
  else std::remove(tmp.c_str());
}

std::string knobsKey() {
  std::vector<std::string> env;
  for (char** e = environ; *e; ++e)
    if (std::strncmp(*e, "PJ_", 3) == 0) {
      bool skip = false;
      for (const char* k : {"PJ_ORGAN_THREADS=", "PJ_ORGAN_RENDER_THREADS=", "PJ_WIND_LOG=", "PJ_CALDBG=", "PJ_PLAY_THREADS=",
                            "PJ_PLAY_LEAD=", "PJ_THREADS=", "PJ_VOICE_THREADS=", "PJ_PLAY_UNTIL=", "PJ_PLAY_TICK=",
                            "PJ_KERNEL_TIME=", "PJ_TEMPO_SCALE=", "PJ_NOCAL="})
        skip |= std::strncmp(*e, k, std::strlen(k)) == 0;
      if (!skip) env.emplace_back(*e);
    }
  std::sort(env.begin(), env.end());
  std::string out;
  for (const std::string& e : env) out += e + "\n";
  return out;
}

namespace {
constexpr double kPi = 3.14159265358979323846;
double urand(Rng& r) { return r.unit(); }  // 0 .. 1
double jd(int m, double x) {  // J_m'
  return m == 0 ? -std::cyl_bessel_j(1.0, x) : std::cyl_bessel_j(double(m - 1), x) - m / x * std::cyl_bessel_j(double(m), x);
}
double idr(int m, double x) {  // I_m' / I_m
  return m == 0 ? std::cyl_bessel_i(1.0, x) / std::cyl_bessel_i(0.0, x)
                : std::cyl_bessel_i(double(m - 1), x) / std::cyl_bessel_i(double(m), x) - m / x;
}
// The free edge: no bending moment and no shear there. For the shape
// J_m(l r / R) + C I_m(l r / R): the two conditions' terms (the I ones per
// unit I_m(l)), and their determinant, zero at a mode.
struct Edge { double aJ, aI, bJ, bI; };
Edge edge(int m, double l, double nu) {
  const double J = std::cyl_bessel_j(double(m), l), Jp = jd(m, l), Ir = idr(m, l), m2 = double(m) * m;
  Edge e;
  e.aJ = -(l * l * J + (1 - nu) * (l * Jp - m2 * J));
  e.aI = l * l - (1 - nu) * (l * Ir - m2);
  e.bJ = -(l * l * l * Jp + (1 - nu) * m2 * (l * Jp - J));
  e.bI = l * l * l * Ir - (1 - nu) * m2 * (l * Ir - 1);
  return e;
}
double det(int m, double l, double nu) {
  const Edge e = edge(m, l, nu);
  return e.aJ * e.bI - e.aI * e.bJ;
}
}  // namespace

// The tables are a function of the spec and the sample rate alone: built once and kept (in memory, and in
// ~/.cache/pajupilli for the next run: the modes' roots and the nonlinearity's integrals are most of a
// cymbal's set-up, ~0.5 s), loaded as they were stored.
Plate::Plate(double fs, const PlateSpec& spec) : spec_(spec), fs_(fs), dt_(1 / fs) {
  const std::string key = tablesKey();
  std::string blob;
  if (!loadBuildCache("plate", key, &blob) || !getTables(blob)) {
    n_ = maxM_ = nCore_ = nTop_ = nlN_ = nlTop0_ = 0;
    for (auto* a : {&m_, &nc_, &fam_, &kind_, &nlBeg_, &nlGBeg_}) a->clear();
    for (auto* a : {&norm_, &c0_, &s0_, &tab_, &w2_, &alpha_, &kickShare_, &nlG_, &nlGG_, &nlS_}) a->clear();
    for (auto* a : {&nlI_, &nlJ_, &nlGI_}) a->clear();
    freq_.clear();
    build();
    putTables(&blob);
    storeBuildCache("plate", key, blob);
  }
  const int pad = (n_ + 15) / 16 * 16;
  for (auto* a : {&q_, &v_, &f_, &a11_, &a12_, &a21_, &a22_}) a->assign(pad, 0.0f);
  if (spec_.bloomRate > 0) bloomRng_.reseed(streamSeed(Stream::kPlateBloom, spec_.seed));
  if (nlN_ > 0) {
    nlF_.assign(nlN_, 0.0f);
    nlP_.assign(nlN_, 0.0f);
    if (spec_.nlSink > 0) nlRng_.reseed(streamSeed(Stream::kPlateCascade, spec_.seed));
    nlPack();
  }
  coefs();
}

void Plate::instance(uint32_t inst) {
  if (spec_.bloomRate > 0) bloomRng_.reseed(streamSeed(Stream::kPlateBloom, spec_.seed, inst));
  if (nlN_ > 0 && spec_.nlSink > 0) nlRng_.reseed(streamSeed(Stream::kPlateCascade, spec_.seed, inst));
}

void Plate::build() {
  const PlateSpec& spec = spec_;
  const double R = spec.radius, h = spec.thickness;
  const double kappa = h * std::sqrt(spec.E / (12 * spec.rho * (1 - spec.nu * spec.nu)));  // sqrt(D / rho h)
  const double lmax = std::sqrt(2 * kPi * spec.top * R * R / kappa);
  const double fDome = spec.domeRadius > 0 ? std::sqrt(spec.E / spec.rho) / (2 * kPi * spec.domeRadius) : 0;
  struct Mode { double f; int m, nc, fam, kind; double norm, c0, s0, mid; };
  std::vector<Mode> modes;
  Rng rng(streamSeed(Stream::kPlateBuild, spec.seed));
  rng.alike();  // (one cymbal's plate, whichever voice strikes it)
  int fam = 0;
  std::vector<double> famL, famC;  // (each family's root and edge mix: the nonlinearity's shapes)
  for (int m = 0; m < 200; ++m) {
    std::vector<double> roots;
    // (m = 0 and 1 have a root at 0: the plate moving and tilting as a body.)
    double x0 = m < 2 ? 1.0 : std::max(0.6 * m, 1.0), y0 = det(m, x0, spec.nu);
    for (double x = x0 + 0.04; x < lmax + 0.04; x += 0.04) {
      const double y = det(m, x, spec.nu);
      if ((y0 < 0) != (y < 0)) {
        double a = x - 0.04, b = x, ya = y0;
        for (int it = 0; it < 50; ++it) {
          const double mid = 0.5 * (a + b), ym = det(m, mid, spec.nu);
          if ((ya < 0) != (ym < 0)) b = mid; else { a = mid; ya = ym; }
        }
        if (0.5 * (a + b) <= lmax) roots.push_back(0.5 * (a + b));
      }
      y0 = y;
    }
    if (roots.empty()) {
      if (m > 3) break;
      continue;
    }
    maxM_ = m;
    for (size_t i = 0; i < roots.size(); ++i) {
      const double l = roots[i];
      const int nc = int(i) + (m < 2 ? 1 : 0);  // nodal circles
      const Edge e = edge(m, l, spec.nu);
      const double C = -e.aJ / e.aI, Il = std::cyl_bessel_i(double(m), l);
      famL.push_back(l);
      famC.push_back(C);
      tab_.resize(size_t(fam + 1) * (kRadii + 1));
      float* t = &tab_[size_t(fam) * (kRadii + 1)];
      double sum = 0, curv = 0;
      for (int j = 0; j <= kRadii; ++j) {
        const double x = l * j / kRadii;
        const double w = std::cyl_bessel_j(double(m), x) + C * std::cyl_bessel_i(double(m), x) / Il;
        t[j] = float(w);
        const double r = R * j / kRadii;
        const double e = w * w * r * (R / kRadii) * (j == 0 || j == kRadii ? 0.5 : 1.0);
        sum += e;
        const double c = 1 + spec.domeTaper * (0.5 - double(j) / kRadii);  // the curvature there, against the mean
        curv += e * c * c;
      }
      const double mass = spec.rho * h * sum * (m == 0 ? 2 * kPi : kPi);
      double f = l * l * kappa / (2 * kPi * R * R);
      if (nc > 0 || m == 0) f = std::sqrt(f * f + fDome * fDome * curv / sum);
      const double nrm = 1 / std::sqrt(mass), mid = m == 0 ? t[0] * t[0] * nrm * nrm : 0;
      if (m == 0) {
        modes.push_back({f, 0, nc, fam, 0, nrm, 1, 0, mid});
      } else {
        const double th0 = 2 * kPi * urand(rng), d = spec.split * urand(rng);
        modes.push_back({f * (1 - 0.5 * d), m, nc, fam, 1, nrm, std::cos(m * th0), std::sin(m * th0), 0});
        modes.push_back({f * (1 + 0.5 * d), m, nc, fam, 2, nrm, std::cos(m * th0), std::sin(m * th0), 0});
      }
      ++fam;
    }
  }
  std::sort(modes.begin(), modes.end(), [](const Mode& a, const Mode& b) { return a.f < b.f; });
  while (!modes.empty() && modes.back().f > spec.top) modes.pop_back();
  n_ = int(modes.size());
  const int pad = (n_ + 15) / 16 * 16;
  freq_.resize(n_); m_.resize(n_); nc_.resize(n_); fam_.resize(n_); kind_.resize(n_);
  for (auto* a : {&norm_, &c0_, &s0_, &q_, &v_, &f_, &w2_, &alpha_, &a11_, &a12_, &a21_, &a22_}) a->assign(pad, 0.0f);
  double midMean = 0;
  for (const Mode& md : modes) midMean += md.mid / std::max(n_, 1);
  for (int k = 0; k < n_; ++k) {
    const Mode& md = modes[k];
    freq_[k] = md.f; m_[k] = md.m; nc_[k] = md.nc; fam_[k] = md.fam; kind_[k] = md.kind;
    norm_[k] = float(md.norm); c0_[k] = float(md.c0); s0_[k] = float(md.s0);
    const double w = 2 * kPi * md.f;
    w2_[k] = float(w * w);
    alpha_[k] = float((spec.lossA * fastPow(w, 0.6) + spec.lossB) * (1 + spec.felt * md.mid / std::max(midMean * n_ / 8, 1e-12)));
  }
  if (spec.bloomRate > 0) {
    while (nCore_ < n_ && freq_[nCore_] < spec.bloomCore) ++nCore_;
    nTop_ = nCore_;
    while (nTop_ < n_ && freq_[nTop_] < spec.bloomTop) ++nTop_;
    kickShare_.assign(n_, 0.0f);
    double sum = 0;
    for (int k = nCore_; k < nTop_; ++k) sum += 1 / freq_[k];
    for (int k = nCore_; k < nTop_; ++k) kickShare_[k] = float(1 / freq_[k] / sum);
  }
  if (spec.nlCore > 0) nlBuild(famL, famC);
}

// The cache's key: every field of the spec, exactly, and the rate.
std::string Plate::tablesKey() const {
  const PlateSpec& p = spec_;
  std::string k;
  char b[64];
  for (double x : {fs_, p.radius, p.thickness, p.E, p.rho, p.nu, p.domeRadius, p.domeTaper, p.top, p.lossA, p.lossB, p.felt, p.split,
                   p.bloomRate, p.bloomE, p.bloomCore, p.bloomTop, p.bloomHigh, p.bloomPass, p.nlCore, p.nlAiry, p.nlDome, p.nlPrune,
                   p.nlGate, p.nlSink, p.nlSinkPow, p.nlPass}) {
    std::snprintf(b, sizeof b, "%a ", x);
    k += b;
  }
  std::snprintf(b, sizeof b, "%u %d", unsigned(p.seed), p.nlEvery);
  return k + b;
}

void Plate::putTables(std::string* blob) const {
  BlobOut o;
  o.put(n_); o.put(maxM_); o.put(nCore_); o.put(nTop_); o.put(nlN_); o.put(nlTop0_);
  o.put(freq_); o.put(m_); o.put(nc_); o.put(fam_); o.put(kind_);
  o.put(norm_); o.put(c0_); o.put(s0_); o.put(tab_); o.put(w2_); o.put(alpha_); o.put(kickShare_);
  o.put(nlBeg_); o.put(nlGBeg_); o.put(nlI_); o.put(nlJ_); o.put(nlGI_); o.put(nlG_); o.put(nlGG_); o.put(nlS_);
  *blob = std::move(o.s);
}

bool Plate::getTables(const std::string& blob) {
  BlobIn in{blob};
  in.get(n_); in.get(maxM_); in.get(nCore_); in.get(nTop_); in.get(nlN_); in.get(nlTop0_);
  in.get(freq_); in.get(m_); in.get(nc_); in.get(fam_); in.get(kind_);
  in.get(norm_); in.get(c0_); in.get(s0_); in.get(tab_); in.get(w2_); in.get(alpha_); in.get(kickShare_);
  in.get(nlBeg_); in.get(nlGBeg_); in.get(nlI_); in.get(nlJ_); in.get(nlGI_); in.get(nlG_); in.get(nlGG_); in.get(nlS_);
  return in.ok && in.at == blob.size();
}

// Every 16 samples: the core's energy sets its extra loss for the next 16; what the loss took in
// the last 16 goes to the upper modes, each a kick of random size whose energy is on average its
// share (velocity, unit modal mass: 0.5 dv^2).
void Plate::bloom() {
  double e = 0;
  for (int k = 0; k < nCore_; ++k) e += 0.5 * (double(v_[k]) * v_[k] + double(w2_[k]) * q_[k] * q_[k]);
  // (the core drained of what it holds over the threshold only; the burst's modes lose what passes
  // on above them while the cascade runs, and for ~0.15 s after)
  // (drained down to the geometric mean of the threshold and the stroke's own energy, its peak
  // held ~1 s: a harder stroke keeps more of its tail)
  bloomPeak_ = std::max(e, bloomPeak_ * std::exp(-16 * dt_ / 1.0));
  const double floor = bloomPeak_ > spec_.bloomE ? std::sqrt(spec_.bloomE * bloomPeak_) : spec_.bloomE;
  const double a = e > floor ? 1 - floor / e : 0.0;
  bloomG_ = float(std::exp(-spec_.bloomRate * a * dt_));
  bloomAct_ = std::max(a, bloomAct_ * std::exp(-16 * dt_ / 0.15));
  highG_ = float(std::exp(-spec_.bloomHigh * bloomAct_ * dt_));
  if (bloomTaken_ > 0) {
    auto gauss = [this]() {
      float t = 0;
      for (int j = 0; j < 4; ++j) t += 0.5f * bloomRng_.uniform();  // (each in -0.5 .. 0.5)
      return t * 1.7320508f;  // (four uniforms: unit variance)
    };
    for (int k = nCore_; k < nTop_; ++k) v_[k] += float(std::sqrt(2 * spec_.bloomPass * bloomTaken_ * kickShare_[k])) * gauss();
    bloomTaken_ = 0;
  }
}

void Plate::coefs() {
  for (int k = 0; k < n_; ++k) {
    const double a = alpha_[k] * damp_, w0 = std::sqrt(double(w2_[k]));
    const double w = std::sqrt(std::max(w0 * w0 - a * a, 1.0));
    const double g = std::exp(-a * dt_), c = std::cos(w * dt_), s = std::sin(w * dt_);
    a11_[k] = float(g * (c + a / w * s));
    a12_[k] = float(g * s / w);
    a21_[k] = float(-g * (w0 * w0 / w) * s);
    a22_[k] = float(g * (c - a / w * s));
  }
}

void Plate::setDamping(double x) {
  if (x == damp_) return;
  damp_ = x;
  coefs();
}

double Plate::mass() const { return spec_.rho * spec_.thickness * kPi * spec_.radius * spec_.radius; }

void Plate::shape(double r, double theta, float* phi) const {
  const double u = std::clamp(r / spec_.radius, 0.0, 1.0) * kRadii;
  const int i = std::min(int(u), kRadii - 1);
  const float fr = float(u - i);
  float cm[256], sm[256];
  const int mm = std::min(maxM_, 255);
  const float c1 = float(std::cos(theta)), s1 = float(std::sin(theta));
  cm[0] = 1; sm[0] = 0;
  for (int m = 1; m <= mm; ++m) {
    cm[m] = cm[m - 1] * c1 - sm[m - 1] * s1;
    sm[m] = sm[m - 1] * c1 + cm[m - 1] * s1;
  }
  for (int k = 0; k < n_; ++k) {
    const float* t = &tab_[size_t(fam_[k]) * (kRadii + 1) + i];
    const float rad = t[0] + fr * (t[1] - t[0]);
    const int m = std::min(m_[k], mm);
    const float c = cm[m] * c0_[k] + sm[m] * s0_[k], s = sm[m] * c0_[k] - cm[m] * s0_[k];
    phi[k] = norm_[k] * rad * (kind_[k] == 2 ? s : c);
  }
}

void Plate::ringShare(double r, float* share) const {
  const double u = std::clamp(r / spec_.radius, 0.0, 1.0) * kRadii;
  const int i = std::min(int(u), kRadii - 1);
  const float fr = float(u - i);
  for (int k = 0; k < n_; ++k) {
    const float* t = &tab_[size_t(fam_[k]) * (kRadii + 1) + i];
    const float w = norm_[k] * (t[0] + fr * (t[1] - t[0]));
    share[k] = w * w * (m_[k] == 0 ? 1.0f : 0.5f);
  }
}

void Plate::step() {
  const float dt = float(dt_);
  if (nlN_ > 0) {
    if (++nlGateTick_ >= 16) {
      nlGateTick_ = 0;
      nlTick();
    }
    if (nlOn_) {
      // (run every nlEvery samples on the core where it will be midway through them, q + v t, and held:
      // a force found where the core was, held, lags it and feeds it (at 2 it blew up); given at once
      // as a kick it rings at fs / nlEvery)
      if (++nlTick_ >= spec_.nlEvery) {
        nlTick_ = 0;
        nlForce();
      }
      for (int k = 0; k < nlN_; ++k) f_[k] += nlF_[k];
    }
  }
  for (int k = 0; k < n_; ++k) {
    const float v = v_[k] + dt * f_[k], q = q_[k];
    q_[k] = a11_[k] * q + a12_[k] * v;
    v_[k] = a21_[k] * q + a22_[k] * v;
    f_[k] = 0;
  }
  if (nCore_ > 0) {
    if (bloomG_ < 1) {  // (the core's extra loss, on its velocities: what it takes, kept for the kicks)
      const float g = bloomG_, l = 0.5f * (1 - g * g);
      float taken = 0;
      for (int k = 0; k < nCore_; ++k) {
        taken += l * v_[k] * v_[k];
        v_[k] *= g;
      }
      bloomTaken_ += taken;
    }
    if (highG_ < 1)
      for (int k = nCore_; k < n_; ++k) v_[k] *= highG_;
    if (++bloomTick_ == 16) {
      bloomTick_ = 0;
      bloom();
    }
  }
  if (nlSinkG_ < 1) {  // (4c: the core's top half octave's extra loss, what it takes kept for the kicks)
    const float g = float(nlSinkG_), l = 0.5f * (1 - g * g);
    float taken = 0;
    for (int k = nlTop0_; k < nlN_; ++k) {
      taken += l * v_[k] * v_[k];
      v_[k] *= g;
    }
    nlTaken_ += taken;
  }
}

void Plate::reset() {
  bloomTaken_ = 0;
  nlOn_ = false;
  nlTaken_ = 0;
  nlSinkG_ = 1;
  nlHold_ = nlTick_ = nlGateTick_ = 0;
  std::fill(nlF_.begin(), nlF_.end(), 0.0f);
  bloomG_ = highG_ = 1;
  bloomAct_ = bloomPeak_ = 0;
  std::fill(q_.begin(), q_.end(), 0.0f);
  std::fill(v_.begin(), v_.end(), 0.0f);
  std::fill(f_.begin(), f_.end(), 0.0f);
}

double Plate::energy() const {
  double e = 0;
  for (int k = 0; k < n_; ++k) e += 0.5 * (double(v_[k]) * v_[k] + double(w2_[k]) * q_[k] * q_[k]);
  return e;
}

// The nonlinearity's tables (PlateSpec::nlCore; von Karman's plate, as Touze, Thomas and Chaigne's
// modal form of it): the transverse modes w = sum q_k Phi_k (unit modal mass), the stress function F =
// sum eta_n Psi_n (in-plane modes: del^4 Psi = zeta^4 Psi, Psi = dPsi/dr = 0 at the free edge, unit
// square integral), del^4 F = -E h / 2 (L(w, w) + 2 L(w, z0)). The membrane energy is then
// E h / 8 sum_n P_n^2 / zeta_n^4, P_n = q' H_n q + 2 G_n q, H_n,ij = int Psi_n L(Phi_i, Phi_j),
// G_n,i = int Psi_n L(Phi_i, z0); the force on q is minus its gradient (energy kept by construction).
// L(a, b) = a_rr (b_r / r + b_tt / r^2) + b_rr (a_r / r + a_tt / r^2) - 2 (a_rt / r - a_t / r^2)(b_rt / r
// - b_t / r^2): for a(r) A(theta) and b(r) B(theta), a radial part times A B and one times A' B', the
// angular integrals of three cosines exact.
namespace {
double ipr(int m, double x) {  // I_m'
  return m == 0 ? std::cyl_bessel_i(1.0, x) : std::cyl_bessel_i(double(m - 1), x) - m / x * std::cyl_bessel_i(double(m), x);
}
// int_0^2pi cos(m1 t - p1) cos(m2 t - p2) cos(m3 t - p3) dt
double cos3(int m1, double p1, int m2, double p2, int m3, double p3) {
  double s = 0;
  for (int s2 = -1; s2 <= 1; s2 += 2)
    for (int s3 = -1; s3 <= 1; s3 += 2)
      if (m1 + s2 * m2 + s3 * m3 == 0) s += std::cos(p1 + s2 * p2 + s3 * p3);
  return 0.5 * kPi * s;
}
}  // namespace

void Plate::nlBuild(const std::vector<double>& famL, const std::vector<double>& famC) {
  const double R = spec_.radius, h = spec_.thickness;
  while (nlN_ < n_ && nlN_ < 65535 && freq_[nlN_] < spec_.nlCore) ++nlN_;
  if (nlN_ < 2) { nlN_ = 0; return; }
  // The radial grid (midpoints: the 1 / r terms stay finite).
  constexpr int kNr = 400;
  const double dr = R / kNr;
  std::vector<double> rr(kNr);
  for (int j = 0; j < kNr; ++j) rr[j] = (j + 0.5) * dr;
  // The core's families: a, a', a'' (with the mode's normalisation), their order.
  std::vector<int> famIdx(tab_.size() / (kRadii + 1), -1), famM;
  std::vector<std::vector<double>> fa, fa1, fa2;
  std::vector<double> kmax(1, 0.0);
  for (int k = 0; k < nlN_; ++k) {
    const int f = fam_[k];
    if (famIdx[f] >= 0) continue;
    famIdx[f] = int(famM.size());
    const int m = m_[k];
    famM.push_back(m);
    const double l = famL[f], C = famC[f], Il = std::cyl_bessel_i(double(m), l), sc = l / R, nr = norm_[k];
    std::vector<double> a(kNr), a1(kNr), a2(kNr);
    for (int j = 0; j < kNr; ++j) {
      const double x = sc * rr[j], J = std::cyl_bessel_j(double(m), x), I = std::cyl_bessel_i(double(m), x) / Il;
      const double Jp = jd(m, x), Ip = ipr(m, x) / Il;
      const double Jpp = -Jp / x - (1 - double(m) * m / (x * x)) * J, Ipp = -Ip / x + (1 + double(m) * m / (x * x)) * I;
      a[j] = nr * (J + C * I);
      a1[j] = nr * sc * (Jp + C * Ip);
      a2[j] = nr * sc * sc * (Jpp + C * Ipp);
    }
    fa.push_back(a); fa1.push_back(a1); fa2.push_back(a2);
    kmax[0] = std::max(kmax[0], sc);
  }
  // The in-plane modes up to nlAiry x the core's top wavenumber: J_m(x) - J_m(l) / I_m(l) I_m(x), l a
  // root of J_m'(l) I_m(l) - J_m(l) I_m'(l).
  const double lmax = spec_.nlAiry * kmax[0] * R;
  struct Airy { int m; double phase, zeta; int fam; };
  std::vector<Airy> airy;
  std::vector<std::vector<double>> ac;
  for (int m = 0; m < 400; ++m) {
    auto clamp = [m](double x) { return jd(m, x) * std::cyl_bessel_i(double(m), x) - std::cyl_bessel_j(double(m), x) * ipr(m, x); };
    double x0 = std::max(0.5, 0.9 * m), y0 = clamp(x0);
    if (x0 > lmax) break;
    for (double x = x0 + 0.02; x < lmax; x += 0.02) {
      const double y = clamp(x);
      if ((y0 < 0) != (y < 0)) {
        double lo = x - 0.02, hi = x, ylo = y0;
        for (int it = 0; it < 60; ++it) {
          const double md = 0.5 * (lo + hi), ym = clamp(md);
          if ((ylo < 0) != (ym < 0)) hi = md; else { lo = md; ylo = ym; }
        }
        const double l = 0.5 * (lo + hi), k = std::cyl_bessel_j(double(m), l) / std::cyl_bessel_i(double(m), l);
        std::vector<double> c(kNr);
        double sum = 0;
        for (int j = 0; j < kNr; ++j) {
          const double xx = l * rr[j] / R;
          c[j] = std::cyl_bessel_j(double(m), xx) - k * std::cyl_bessel_i(double(m), xx);
          sum += c[j] * c[j] * rr[j] * dr;
        }
        const double nrm = 1 / std::sqrt(sum * (m == 0 ? 2 * kPi : kPi));
        for (double& v : c) v *= nrm;
        const int fi = int(ac.size());
        ac.push_back(c);
        airy.push_back({m, 0.0, l / R, fi});
        if (m > 0) airy.push_back({m, 0.5 * kPi, l / R, fi});
      }
      y0 = y;
    }
  }
  // The dome: its curvature (as the linear plate's, tapered), z0_rr = z0_r / r = -kappa(r).
  std::vector<double> kap(kNr, 0.0);
  if (spec_.domeRadius > 0)
    for (int j = 0; j < kNr; ++j) kap[j] = spec_.nlDome / spec_.domeRadius * (1 + spec_.domeTaper * (0.5 - rr[j] / R));
  // Each core mode's angle: cos(m t - phase).
  std::vector<double> ph(nlN_);
  for (int k = 0; k < nlN_; ++k) {
    const double p0 = std::atan2(double(s0_[k]), double(c0_[k]));
    ph[k] = m_[k] == 0 ? 0.0 : p0 + (kind_[k] == 2 ? 0.5 * kPi : 0.0);
  }
  // The tables, entry by entry: H_n,ij for i <= j; radial integrals kept per (family, family, Airy family).
  struct Entry { int n, i, j; double h; };
  std::vector<Entry> ent, gent;
  std::vector<double> weight;  // (entry's size at an equal share of energy: |H| / (zeta^2 w_i w_j))
  const int nf = int(famM.size());
  std::vector<std::vector<int>> airyOfM;
  for (int a = 0; a < int(airy.size()); ++a) {
    if (int(airyOfM.size()) <= airy[a].m) airyOfM.resize(airy[a].m + 1);
    airyOfM[airy[a].m].push_back(a);
  }
  std::vector<double> X(kNr), Y(kNr);
  std::vector<double> radX, radY;
  std::vector<int> radDone;
  for (int fi = 0; fi < nf; ++fi)
    for (int fj = fi; fj < nf; ++fj) {
      const int mi = famM[fi], mj = famM[fj];
      const double* a = fa[fi].data(); const double* a1 = fa1[fi].data(); const double* a2 = fa2[fi].data();
      const double* b = fa[fj].data(); const double* b1 = fa1[fj].data(); const double* b2 = fa2[fj].data();
      for (int j = 0; j < kNr; ++j) {
        const double r = rr[j];
        X[j] = a2[j] * (b1[j] / r - double(mj) * mj * b[j] / (r * r)) + b2[j] * (a1[j] / r - double(mi) * mi * a[j] / (r * r));
        Y[j] = (a1[j] / r - a[j] / (r * r)) * (b1[j] / r - b[j] / (r * r));
      }
      // (the Airy families of order mi + mj and |mi - mj|: their radial integrals)
      radX.assign(ac.size(), 0.0); radY.assign(ac.size(), 0.0); radDone.assign(ac.size(), 0);
      for (int mn : {mi + mj, std::abs(mi - mj)}) {
        if (mn >= int(airyOfM.size())) continue;
        for (int an : airyOfM[mn]) {
          const int af = airy[an].fam;
          if (radDone[af]) continue;
          radDone[af] = 1;
          double sx = 0, sy = 0;
          const double* c = ac[af].data();
          for (int j = 0; j < kNr; ++j) { sx += c[j] * X[j] * rr[j]; sy += c[j] * Y[j] * rr[j]; }
          radX[af] = sx * dr; radY[af] = sy * dr;
        }
      }
      // (the modes of these two families: every pair i <= j)
      for (int i = 0; i < nlN_; ++i) {
        if (famIdx[fam_[i]] != fi) continue;
        for (int j = 0; j < nlN_; ++j) {
          if (famIdx[fam_[j]] != fj || (fi == fj && j < i)) continue;
          for (int mn : {mi + mj, std::abs(mi - mj)}) {
            if (mn < int(airyOfM.size()))
            for (int an : airyOfM[mn]) {
              const Airy& A = airy[an];
              const double c1 = cos3(A.m, A.phase, mi, ph[i], mj, ph[j]);
              const double c2 = double(mi) * mj * cos3(A.m, A.phase, mi, ph[i] - 0.5 * kPi, mj, ph[j] - 0.5 * kPi);
              const double hv = radX[A.fam] * c1 - 2 * radY[A.fam] * c2;
              if (std::fabs(hv) < 1e-300) continue;
              ent.push_back({an, i, j, hv});
              weight.push_back(std::fabs(hv) / (A.zeta * A.zeta * std::sqrt(double(w2_[i]) * w2_[j])));
            }
            if (mi + mj == std::abs(mi - mj)) break;  // (mi or mj 0: one order)
          }
        }
      }
    }
  // The dome's rows: G_n,i = -int Psi_n kappa del^2 Phi_i (the (m, 0)s, nc 0, left out).
  if (spec_.nlDome > 0 && spec_.domeRadius > 0)
    for (int i = 0; i < nlN_; ++i) {
      const int mi = m_[i];
      if (mi > 0 && nc_[i] == 0) continue;
      if (mi >= int(airyOfM.size())) continue;
      const int fi = famIdx[fam_[i]];
      for (int an : airyOfM[mi]) {
        const Airy& A = airy[an];
        double s = 0;
        const double* c = ac[A.fam].data();
        for (int j = 0; j < kNr; ++j) {
          const double r = rr[j];
          s += c[j] * kap[j] * (fa2[fi][j] + fa1[fi][j] / r - double(mi) * mi * fa[fi][j] / (r * r)) * r;
        }
        const double ang = mi == 0 ? 2 * kPi : kPi * std::cos(A.phase - ph[i]);
        const double g = -s * dr * ang;
        if (std::fabs(g) > 1e-300) gent.push_back({an, i, i, g});
      }
    }
  // (The dome's stiffness as the tables see it, (E h / 2) sum_n (G_n q)^2 / zeta_n^4, is left out of
  // the energy: the linear plate's lift is in its place. Where the tables' would be the stiffer the rest
  // would pull the plate out of shape without bound: each order's rows are scaled so that it stays
  // under 0.85 of the lift, the plate's energy bounded below.)
  {
    const double kp = h * std::sqrt(spec_.E / (12 * spec_.rho * (1 - spec_.nu * spec_.nu)));
    std::vector<double> lift(nlN_);
    for (int k = 0; k < nlN_; ++k) {
      const double l = famL[fam_[k]], wf = l * l * kp / (R * R);
      lift[k] = double(w2_[k]) - wf * wf;
    }
    for (Entry& e : gent)
      if (lift[e.i] <= 0) e.h = 0;
    std::vector<int> pos(nlN_, -1);
    for (int mo = 0; mo <= maxM_; ++mo) {
      std::vector<int> ks;
      for (int k = 0; k < nlN_; ++k)
        if (m_[k] == mo) { pos[k] = int(ks.size()); ks.push_back(k); }
      const int nb = int(ks.size());
      if (nb == 0) continue;
      std::vector<double> A(size_t(nb) * nb, 0.0);
      for (size_t a = 0; a < gent.size(); ++a) {
        if (m_[gent[a].i] != mo) continue;
        for (size_t b = 0; b < gent.size(); ++b) {
          if (gent[b].n != gent[a].n || m_[gent[b].i] != mo) continue;
          const double z2 = airy[gent[a].n].zeta * airy[gent[a].n].zeta;
          const int ia = pos[gent[a].i], ib = pos[gent[b].i];
          A[size_t(ia) * nb + ib] += spec_.E * h * gent[a].h * gent[b].h / (z2 * z2) / std::sqrt(std::max(lift[gent[a].i], 1e-9) * std::max(lift[gent[b].i], 1e-9));
        }
      }
      std::vector<double> x(nb, 1.0), y(nb);
      double lam = 0;
      for (int it = 0; it < 100; ++it) {
        double nrm = 0;
        for (int a = 0; a < nb; ++a) {
          y[a] = 0;
          for (int b = 0; b < nb; ++b) y[a] += A[size_t(a) * nb + b] * x[b];
          nrm += y[a] * y[a];
        }
        nrm = std::sqrt(nrm);
        if (nrm <= 0) break;
        lam = nrm;
        for (int a = 0; a < nb; ++a) x[a] = y[a] / nrm;
      }
      const double sc = lam > 0.85 ? std::sqrt(0.85 / lam) : 1.0;
      for (Entry& e : gent)
        if (m_[e.i] == mo) e.h *= sc;
    }
  }
  // Pruned: the pair entries under nlPrune of the strongest (at an equal share of energy).
  double wmax = 0;
  for (double w : weight) wmax = std::max(wmax, w);
  std::vector<std::vector<Entry>> byN(airy.size()), gByN(airy.size());
  for (size_t e = 0; e < ent.size(); ++e)
    if (weight[e] >= spec_.nlPrune * wmax) byN[ent[e].n].push_back(ent[e]);
  for (const Entry& e : gent) gByN[e.n].push_back(e);
  // (the Airy modes with nothing to do dropped)
  nlBeg_.assign(1, 0);
  nlGBeg_.assign(1, 0);
  for (size_t n = 0; n < airy.size(); ++n) {
    if (byN[n].empty()) continue;
    for (const Entry& e : byN[n]) {
      nlI_.push_back(uint16_t(e.i));
      nlJ_.push_back(uint16_t(e.j));
      nlG_.push_back(float(e.i == e.j ? 0.5 * e.h : e.h));
    }
    for (const Entry& e : gByN[n]) {
      nlGI_.push_back(uint16_t(e.i));
      nlGG_.push_back(float(e.h));
    }
    nlBeg_.push_back(int(nlG_.size()));
    nlGBeg_.push_back(int(nlGG_.size()));
    const double z2 = airy[n].zeta * airy[n].zeta;
    nlS_.push_back(float(-spec_.E * h / (2 * z2 * z2)));
  }
  // 4c: the core's top half octave, and the modes above it to bloomTop.
  nlTop0_ = nlN_;
  while (nlTop0_ > 0 && freq_[nlTop0_ - 1] >= spec_.nlCore / std::sqrt(2.0)) --nlTop0_;
  if (spec_.nlSink > 0) {
    nTop_ = nlN_;
    while (nTop_ < n_ && freq_[nTop_] < spec_.bloomTop) ++nTop_;
    kickShare_.assign(n_, 0.0f);
    double sum = 0;
    for (int k = nlN_; k < nTop_; ++k) sum += 1 / freq_[k];
    for (int k = nlN_; k < nTop_; ++k) kickShare_[k] = float(1 / freq_[k] / sum);
  }
}

// The force's tables packed for a vector run (nlForceVec), where the core and c fit 256 floats each.
// Every sum is taken in the order and the grouping the entry-by-entry loops below take it as compiled
// here (-O3 -ffast-math, AVX-512: Q's and D's two running sums over blocks of four, then the rest; each
// core mode's force over the Airy modes in turn, each one's pair entries (c_n h q_j to mode i, then
// c_n h q_i to mode j), then its dome entries (cg_n G)): the force the same to the bit, sixteen sums at
// a time, ~3x fewer instructions and no read-modify-write chain through memory (renders checked
// bit-identical against the loops: research/cymbals_built.md 8).
void Plate::nlPack() {
  nlVec_ = false;
  nlVN_.clear(); nlVHdr_.clear(); nlRLen_.clear(); nlRMode_.clear();
  nlVB_.clear(); nlRB_.clear(); nlVW_.clear(); nlVS_.clear(); nlRW_.clear(); nlVM_.clear(); nlRM_.clear(); nlRD_.clear();
#if defined(__AVX512F__) && defined(__AVX512BW__) && defined(__AVX512VBMI__)
  const int nA = int(nlS_.size()), nAG = (nA + 15) / 16;
  nlVCg_ = 16 * nAG;
  if (nlN_ < 1 || nlN_ > 255 || nA < 1 || nlVCg_ > 128) return;
  // (64 byte indices: step r of four, lane l at byte 16 (l / 4) + 4 r + l % 4)
  auto quad = [](std::vector<uint8_t>& out, auto idx) {
    uint8_t b[64];
    for (int r = 0; r < 4; ++r)
      for (int l = 0; l < 16; ++l) b[16 * (l / 4) + 4 * r + l % 4] = uint8_t(idx(r, l));
    out.insert(out.end(), b, b + 64);
  };
  // The Airy modes' lanes: the longest together.
  struct Run { int beg, nb, rem; };
  auto runs = [](int beg, int end, int from) { const int L = end - beg; return L >= from ? Run{beg, L / 4, L % 4} : Run{beg, 0, L}; };
  std::vector<int> order(nA);
  for (int n = 0; n < nA; ++n) order[n] = n;
  std::stable_sort(order.begin(), order.end(), [this](int a, int b) { return nlBeg_[a + 1] - nlBeg_[a] > nlBeg_[b + 1] - nlBeg_[b]; });
  std::vector<int> pos(nA);
  nlVN_.assign(16 * nAG, -1);
  nlVS_.assign(16 * nAG, 0.0f);
  for (int p = 0; p < nA; ++p) { nlVN_[p] = order[p]; pos[order[p]] = p; nlVS_[p] = nlS_[order[p]]; }
  for (int b = 0; b < nAG; ++b) {
    Run q[16], d[16];
    int qnb = 0, qrem = 0, dnb = 0, drem = 0;
    for (int l = 0; l < 16; ++l) {
      const int n = nlVN_[16 * b + l];
      q[l] = n < 0 ? Run{0, 0, 0} : runs(nlBeg_[n], nlBeg_[n + 1], 5);
      d[l] = n < 0 ? Run{0, 0, 0} : runs(nlGBeg_[n], nlGBeg_[n + 1], 4);
      qnb = std::max(qnb, q[l].nb); qrem = std::max(qrem, q[l].rem);
      dnb = std::max(dnb, d[l].nb); drem = std::max(drem, d[l].rem);
    }
    nlVHdr_.insert(nlVHdr_.end(), {qnb, qrem, dnb, drem});
    auto mask = [](auto on) {
      uint16_t m = 0;
      for (int l = 0; l < 16; ++l) m |= uint16_t(on(l) ? 1 << l : 0);
      return m;
    };
    // Q's blocks: the four entries' i's, then their j's, as one quad each; their weights; the mask.
    for (int s = 0; s < qnb; ++s) {
      auto e = [&](int l, int u) { return q[l].beg + 4 * s + u; };
      auto on = [&](int l) { return s < q[l].nb; };
      quad(nlVB_, [&](int u, int l) { return on(l) ? nlI_[e(l, u)] : 0; });
      quad(nlVB_, [&](int u, int l) { return on(l) ? nlJ_[e(l, u)] : 0; });
      for (int u = 0; u < 4; ++u)
        for (int l = 0; l < 16; ++l) nlVW_.push_back(on(l) ? nlG_[e(l, u)] : 0.0f);
      nlVM_.push_back(mask(on));
    }
    // Q's rest, one entry a step, four steps a quad.
    for (int s0 = 0; s0 < qrem; s0 += 4) {
      auto e = [&](int l, int r) { return q[l].beg + 4 * q[l].nb + s0 + r; };
      auto on = [&](int l, int r) { return s0 + r < q[l].rem; };
      quad(nlVB_, [&](int r, int l) { return on(l, r) ? nlI_[e(l, r)] : 0; });
      quad(nlVB_, [&](int r, int l) { return on(l, r) ? nlJ_[e(l, r)] : 0; });
      for (int r = 0; r < 4; ++r) {
        for (int l = 0; l < 16; ++l) nlVW_.push_back(on(l, r) ? nlG_[e(l, r)] : 0.0f);
        nlVM_.push_back(mask([&](int l) { return on(l, r); }));
      }
    }
    // D's blocks and rest likewise, one index an entry.
    for (int s = 0; s < dnb; ++s) {
      auto e = [&](int l, int u) { return d[l].beg + 4 * s + u; };
      auto on = [&](int l) { return s < d[l].nb; };
      quad(nlVB_, [&](int u, int l) { return on(l) ? nlGI_[e(l, u)] : 0; });
      for (int u = 0; u < 4; ++u)
        for (int l = 0; l < 16; ++l) nlVW_.push_back(on(l) ? nlGG_[e(l, u)] : 0.0f);
      nlVM_.push_back(mask(on));
    }
    for (int s0 = 0; s0 < drem; s0 += 4) {
      auto e = [&](int l, int r) { return d[l].beg + 4 * d[l].nb + s0 + r; };
      auto on = [&](int l, int r) { return s0 + r < d[l].rem; };
      quad(nlVB_, [&](int r, int l) { return on(l, r) ? nlGI_[e(l, r)] : 0; });
      for (int r = 0; r < 4; ++r) {
        for (int l = 0; l < 16; ++l) nlVW_.push_back(on(l, r) ? nlGG_[e(l, r)] : 0.0f);
        nlVM_.push_back(mask([&](int l) { return on(l, r); }));
      }
    }
  }
  // Each core mode's terms, in the order the entries give them: (c's index, the core's (255: the dome's), weight).
  struct Term { int c, x; float w; };
  std::vector<std::vector<Term>> row(nlN_);
  for (int n = 0; n < nA; ++n) {
    for (int e = nlBeg_[n]; e < nlBeg_[n + 1]; ++e) {
      row[nlI_[e]].push_back({pos[n], nlJ_[e], nlG_[e]});
      row[nlJ_[e]].push_back({pos[n], nlI_[e], nlG_[e]});
    }
    for (int e = nlGBeg_[n]; e < nlGBeg_[n + 1]; ++e) row[nlGI_[e]].push_back({nlVCg_ + pos[n], 255, nlGG_[e]});
  }
  nlRMode_.resize(nlN_);
  for (int k = 0; k < nlN_; ++k) nlRMode_[k] = k;
  std::stable_sort(nlRMode_.begin(), nlRMode_.end(), [&row](int a, int b) { return row[a].size() > row[b].size(); });
  for (int b = 0; b < nlN_; b += 16) {
    const int len = (int(row[nlRMode_[b]].size()) + 3) / 4 * 4;
    nlRLen_.push_back(len);
    auto term = [&](int l, int s) -> const Term* {
      return b + l < nlN_ && s < int(row[nlRMode_[b + l]].size()) ? &row[nlRMode_[b + l]][s] : nullptr;
    };
    for (int s0 = 0; s0 < len; s0 += 4) {
      quad(nlRB_, [&](int r, int l) { const Term* t = term(l, s0 + r); return t ? t->c : 0; });
      quad(nlRB_, [&](int r, int l) { const Term* t = term(l, s0 + r); return t ? t->x : 0; });
      for (int r = 0; r < 4; ++r) {
        uint16_t m = 0, dm = 0;
        for (int l = 0; l < 16; ++l) {
          const Term* t = term(l, s0 + r);
          nlRW_.push_back(t ? t->w : 0.0f);
          m |= uint16_t(t ? 1 << l : 0);
          dm |= uint16_t(t && t->x == 255 ? 1 << l : 0);
        }
        nlRM_.push_back(m);
        nlRD_.push_back(dm);
      }
    }
  }
  nlVec_ = true;
  nlTabQ_.assign(256, 0.0f);
  nlTabC_.assign(256, 0.0f);
  nlA_.assign(16 * nlRLen_.size(), 0.0f);
#endif
}

#if defined(__AVX512F__) && defined(__AVX512BW__) && defined(__AVX512VBMI__)
namespace {
// A table of 256 floats as four planes of 256 bytes (plane p: byte p of each), four registers each.
struct Planes { __m512i b[4][4]; };
__attribute__((always_inline)) inline void planes(const float* t, Planes& out) {
  // (in each register of sixteen floats the bytes put plane by plane, one 128-bit lane each; then the
  // four registers' lanes transposed)
  const __m512i byPlane = _mm512_set_epi8(63, 59, 55, 51, 47, 43, 39, 35, 31, 27, 23, 19, 15, 11, 7, 3,
                                          62, 58, 54, 50, 46, 42, 38, 34, 30, 26, 22, 18, 14, 10, 6, 2,
                                          61, 57, 53, 49, 45, 41, 37, 33, 29, 25, 21, 17, 13, 9, 5, 1,
                                          60, 56, 52, 48, 44, 40, 36, 32, 28, 24, 20, 16, 12, 8, 4, 0);
  for (int c = 0; c < 4; ++c) {
    __m512i y[4];
    for (int k = 0; k < 4; ++k) y[k] = _mm512_permutexvar_epi8(byPlane, _mm512_loadu_si512(t + 64 * c + 16 * k));
    const __m512i t0 = _mm512_shuffle_i64x2(y[0], y[1], _MM_SHUFFLE(1, 0, 1, 0));
    const __m512i t1 = _mm512_shuffle_i64x2(y[0], y[1], _MM_SHUFFLE(3, 2, 3, 2));
    const __m512i t2 = _mm512_shuffle_i64x2(y[2], y[3], _MM_SHUFFLE(1, 0, 1, 0));
    const __m512i t3 = _mm512_shuffle_i64x2(y[2], y[3], _MM_SHUFFLE(3, 2, 3, 2));
    out.b[0][c] = _mm512_shuffle_i64x2(t0, t2, _MM_SHUFFLE(2, 0, 2, 0));
    out.b[1][c] = _mm512_shuffle_i64x2(t0, t2, _MM_SHUFFLE(3, 1, 3, 1));
    out.b[2][c] = _mm512_shuffle_i64x2(t1, t3, _MM_SHUFFLE(2, 0, 2, 0));
    out.b[3][c] = _mm512_shuffle_i64x2(t1, t3, _MM_SHUFFLE(3, 1, 3, 1));
  }
}
// The 64 floats t[x] for the 64 byte indices x (BIG: the table's upper half used), as four steps of
// sixteen (r[s] lane 4 L + k: index byte 16 L + 4 s + k).
template <bool BIG>
__attribute__((always_inline)) inline void look64(const Planes& t, __m512i x, __m512 r[4]) {
  __m512i b[4];
  const __mmask64 hi = BIG ? _mm512_movepi8_mask(x) : 0;
  for (int p = 0; p < 4; ++p) {
    b[p] = _mm512_permutex2var_epi8(t.b[p][0], x, t.b[p][1]);
    if (BIG) b[p] = _mm512_mask_blend_epi8(hi, b[p], _mm512_permutex2var_epi8(t.b[p][2], x, t.b[p][3]));
  }
  const __m512i l01 = _mm512_unpacklo_epi8(b[0], b[1]), h01 = _mm512_unpackhi_epi8(b[0], b[1]);
  const __m512i l23 = _mm512_unpacklo_epi8(b[2], b[3]), h23 = _mm512_unpackhi_epi8(b[2], b[3]);
  r[0] = _mm512_castsi512_ps(_mm512_unpacklo_epi16(l01, l23));
  r[1] = _mm512_castsi512_ps(_mm512_unpackhi_epi16(l01, l23));
  r[2] = _mm512_castsi512_ps(_mm512_unpacklo_epi16(h01, h23));
  r[3] = _mm512_castsi512_ps(_mm512_unpackhi_epi16(h01, h23));
}
__attribute__((always_inline)) inline __m512i load64(const uint8_t* p) { return _mm512_loadu_si512(p); }
}  // namespace

template <bool QBIG, bool CBIG>
void Plate::nlForceVec() {
  Planes tq, tc;
  planes(nlTabQ_.data(), tq);
  const uint8_t* ix = nlVB_.data();
  const float* w = nlVW_.data();
  const uint16_t* mk = nlVM_.data();
  const int nAG = int(nlVHdr_.size() / 4);
  float* c = nlTabC_.data();
  __m512 qi[4], qj[4];
  for (int b = 0; b < nAG; ++b) {
    const int* h = &nlVHdr_[4 * b];
    __m512 a0 = _mm512_setzero_ps(), a1 = _mm512_setzero_ps();
    for (int s = 0; s < h[0]; ++s, ix += 128, w += 64) {
      const __mmask16 m = *mk++;
      look64<QBIG>(tq, load64(ix), qi);
      look64<QBIG>(tq, load64(ix + 64), qj);
      const __m512 p0 = _mm512_mul_ps(qi[0], qj[0]), p1 = _mm512_mul_ps(qi[1], qj[1]);
      const __m512 p2 = _mm512_mul_ps(qi[2], qj[2]), p3 = _mm512_mul_ps(qi[3], qj[3]);
      const __m512 u0 = _mm512_fmadd_ps(p0, _mm512_loadu_ps(w), _mm512_mul_ps(p2, _mm512_loadu_ps(w + 32)));
      const __m512 u1 = _mm512_fmadd_ps(p1, _mm512_loadu_ps(w + 16), _mm512_mul_ps(p3, _mm512_loadu_ps(w + 48)));
      a0 = _mm512_mask_add_ps(a0, m, a0, u0);
      a1 = _mm512_mask_add_ps(a1, m, a1, u1);
    }
    __m512 Q = _mm512_add_ps(a0, a1);
    for (int s0 = 0; s0 < h[1]; s0 += 4, ix += 128) {
      look64<QBIG>(tq, load64(ix), qi);
      look64<QBIG>(tq, load64(ix + 64), qj);
      for (int r = 0; r < 4; ++r, w += 16) Q = _mm512_mask3_fmadd_ps(_mm512_mul_ps(qi[r], qj[r]), _mm512_loadu_ps(w), Q, *mk++);
    }
    Q = _mm512_add_ps(Q, Q);
    a0 = a1 = _mm512_setzero_ps();
    for (int s = 0; s < h[2]; ++s, ix += 64, w += 64) {
      const __mmask16 m = *mk++;
      look64<QBIG>(tq, load64(ix), qi);
      const __m512 u0 = _mm512_fmadd_ps(qi[0], _mm512_loadu_ps(w), _mm512_mul_ps(qi[2], _mm512_loadu_ps(w + 32)));
      const __m512 u1 = _mm512_fmadd_ps(qi[1], _mm512_loadu_ps(w + 16), _mm512_mul_ps(qi[3], _mm512_loadu_ps(w + 48)));
      a0 = _mm512_mask_add_ps(a0, m, a0, u0);
      a1 = _mm512_mask_add_ps(a1, m, a1, u1);
    }
    __m512 D = _mm512_add_ps(a0, a1);
    for (int s0 = 0; s0 < h[3]; s0 += 4, ix += 64) {
      look64<QBIG>(tq, load64(ix), qi);
      for (int r = 0; r < 4; ++r, w += 16) D = _mm512_mask3_fmadd_ps(_mm512_loadu_ps(w), qi[r], D, *mk++);
    }
    const __m512 S = _mm512_loadu_ps(&nlVS_[16 * b]);
    _mm512_storeu_ps(c + 16 * b, _mm512_mul_ps(S, _mm512_fmadd_ps(D, _mm512_set1_ps(2.0f), Q)));
    _mm512_storeu_ps(c + nlVCg_ + 16 * b, _mm512_mul_ps(S, Q));
  }
  planes(c, tc);
  const uint8_t* rx = nlRB_.data();
  const float* rw = nlRW_.data();
  const uint16_t* rm = nlRM_.data();
  const uint16_t* rd = nlRD_.data();
  float* A = nlA_.data();
  __m512 cv[4], xv[4];
  for (size_t b = 0; b < nlRLen_.size(); ++b) {
    __m512 a = _mm512_setzero_ps();
    for (int s0 = 0; s0 < nlRLen_[b]; s0 += 4, rx += 128) {
      look64<CBIG>(tc, load64(rx), cv);
      look64<QBIG>(tq, load64(rx + 64), xv);
      for (int r = 0; r < 4; ++r, rw += 16) {
        const __m512 u = _mm512_loadu_ps(rw);
        const __mmask16 d = *rd++;
        a = _mm512_mask3_fmadd_ps(_mm512_mask_mul_ps(cv[r], __mmask16(~d), cv[r], u), _mm512_mask_blend_ps(d, xv[r], u), a, *rm++);
      }
    }
    _mm512_storeu_ps(A + 16 * b, a);
  }
  float* f = nlF_.data();
  for (int r = 0; r < nlN_; ++r) f[nlRMode_[r]] = A[r];
}
#endif

// The force on the core: -dV/dq, V = E h / 8 sum_n (Q_n^2 + 4 Q_n D_n) / zeta_n^4 (Q_n = q' H_n q, D_n =
// G_n q; the dome's own quadratic part, the linear plate's, left out): f = s_n ((Q_n + 2 D_n) H_n q +
// Q_n G_n), s_n = -E h / (2 zeta_n^4).
void Plate::nlForce() {
#if defined(__AVX512F__) && defined(__AVX512BW__) && defined(__AVX512VBMI__)
  if (nlVec_) {
    float* __restrict q = nlTabQ_.data();
    const float* __restrict q0 = q_.data();
    const float* __restrict v0 = v_.data();
    if (spec_.nlEvery > 1) {
      const float t = float(0.5 * (spec_.nlEvery - 1) * dt_);
      for (int k = 0; k < nlN_; ++k) q[k] = q0[k] + t * v0[k];
    } else {
      for (int k = 0; k < nlN_; ++k) q[k] = q0[k];
    }
    const bool qBig = nlN_ > 128, cBig = 2 * nlVCg_ > 128;
    if (qBig && cBig) nlForceVec<true, true>();
    else if (qBig) nlForceVec<true, false>();
    else if (cBig) nlForceVec<false, true>();
    else nlForceVec<false, false>();
    return;
  }
#endif
  // (entry by entry)
  std::fill(nlF_.begin(), nlF_.end(), 0.0f);
  const float* q = q_.data();
  if (spec_.nlEvery > 1) {
    const float t = float(0.5 * (spec_.nlEvery - 1) * dt_);
    for (int k = 0; k < nlN_; ++k) nlP_[k] = q_[k] + t * v_[k];
    q = nlP_.data();
  }
  float* f = nlF_.data();
  const int nn = int(nlS_.size());
  for (int n = 0; n < nn; ++n) {
    float Q = 0, D = 0;
    for (int e = nlBeg_[n]; e < nlBeg_[n + 1]; ++e) Q += nlG_[e] * q[nlI_[e]] * q[nlJ_[e]];
    Q *= 2;
    for (int e = nlGBeg_[n]; e < nlGBeg_[n + 1]; ++e) D += nlGG_[e] * q[nlGI_[e]];
    const float c = nlS_[n] * (Q + 2 * D), cg = nlS_[n] * Q;
    for (int e = nlBeg_[n]; e < nlBeg_[n + 1]; ++e) {
      const int i = nlI_[e], j = nlJ_[e];
      const float g = c * nlG_[e];
      f[i] += g * q[j];
      f[j] += g * q[i];
    }
    for (int e = nlGBeg_[n]; e < nlGBeg_[n + 1]; ++e) f[nlGI_[e]] += cg * nlGG_[e];
  }
}

double Plate::nlEnergy() const {
  double e = 0;
  for (int n = 0; n < int(nlS_.size()); ++n) {
    double Q = 0, D = 0;
    for (int k = nlBeg_[n]; k < nlBeg_[n + 1]; ++k) Q += 2.0 * nlG_[k] * q_[nlI_[k]] * q_[nlJ_[k]];
    for (int k = nlGBeg_[n]; k < nlGBeg_[n + 1]; ++k) D += double(nlGG_[k]) * q_[nlGI_[k]];
    e += -0.25 * nlS_[n] * (Q * Q + 4 * Q * D);  // (E h / 8 / zeta^4 = -s / 4)
  }
  return e;
}

// Every 16 samples: the gate (the core's rms motion against the thickness, held 0.1 s after it falls
// under), and 4c's sink.
void Plate::nlTick() {
  double s = 0, st = 0;
  for (int k = 0; k < nlN_; ++k) s += double(q_[k]) * q_[k];
  for (int k = nlTop0_; k < nlN_; ++k) st += double(q_[k]) * q_[k];
  const double M = mass(), h = spec_.thickness, w = std::sqrt(s / M) / h;
  if (w > spec_.nlGate) {
    nlOn_ = true;
    nlHold_ = int(0.1 * fs_ / 16);
  } else if (nlOn_ && --nlHold_ <= 0) {
    nlOn_ = false;
    std::fill(nlF_.begin(), nlF_.end(), 0.0f);
  }
  if (spec_.nlSink > 0) {
    const double wt2 = st / M / (h * h);
    nlSinkG_ = nlOn_ ? std::exp(-spec_.nlSink * std::pow(wt2, 0.5 * spec_.nlSinkPow) * dt_) : 1.0;
    if (nlTaken_ > 0) {
      auto gauss = [this]() {
        float t = 0;
        for (int j = 0; j < 4; ++j) t += 0.5f * nlRng_.uniform();
        return t * 1.7320508f;
      };
      for (int k = nlN_; k < nTop_; ++k) v_[k] += float(std::sqrt(2 * spec_.nlPass * nlTaken_ * kickShare_[k])) * gauss();
      nlTaken_ = 0;
    }
  }
}

}  // namespace pajupilli
