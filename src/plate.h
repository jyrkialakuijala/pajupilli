// A cymbal: a thin round bronze plate with a free edge, as its modes.
//
//   - The modes are the free round plate's: (m, n), m nodal diameters and n
//     nodal circles, shaped [J_m(k r) + C I_m(k r)] cos or sin (m theta),
//     their frequencies rising as the square of k (a plate is stiff, not
//     stretched: the high modes lie far closer together than a drum head's).
//   - The dome: every mode that stretches the plate's middle surface (all
//     but the (m, 0)s, which only bend it) is lifted by the dome's own
//     stiffness, sqrt(E / rho) / (2 pi Rs) for a dome of radius Rs. Below
//     that pitch only the (m, 0) modes are left, as on a real cymbal.
//   - Every m > 0 mode is a pair a little apart (the hammering), each turned
//     to its own angle.
//   - The whole plate also moves as a body (on its felts): its height and
//     its two tilts are whoever holds it's to move (hihat.h).
//
// (A first form: the flat plate's shapes with the dome as a correction. The
// plate's true profile and taper, ring by ring, is research/cymbal_plan.md
// step 1.)
#pragma once

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "rng.h"
#include "surface.h"

namespace pajupilli {

// A build's tables kept for the next (in memory, and in ~/.cache/pajupilli/<kind>-*.bin as the
// calibrations are, PJ_NOCALCACHE: not on disk), keyed on this binary and key (every input, exactly):
// loaded as they were stored.
bool loadBuildCache(const char* kind, const std::string& key, std::string* blob);
void storeBuildCache(const char* kind, const std::string& key, const std::string& blob);
// Every PJ_ knob set in the environment, sorted, as a part of such a key: for a build that reads knobs of its own
// (all of them, but those that cannot touch a model: the threads, the logs, the timers, the file's tempo).
// This binary, for the caches of what it computes (~/.cache/pajupilli): the linker's build ID, a hash of the
// program's contents, so that the same program linked again, touched, or built in another tree finds its caches;
// its size and time where there is no build ID (they told every new link apart, the same program's too: a
// rebuild cost an orchestral piece's first render 107 s of calibration). Empty when unknown: the disk is not used.
const std::string& binaryIdentity();
std::string knobsKey();
// (their bytes: numbers and vectors of numbers in turn)
struct BlobOut {
  std::string s;
  template <class T> void put(const T& x) { s.append(reinterpret_cast<const char*>(&x), sizeof x); }
  template <class T> void put(const std::vector<T>& v) {
    put(uint64_t(v.size()));
    s.append(reinterpret_cast<const char*>(v.data()), v.size() * sizeof(T));
  }
};
struct BlobIn {
  const std::string& s;
  size_t at = 0;
  bool ok = true;
  template <class T> void get(T& x) {
    if (!ok || at + sizeof x > s.size()) { ok = false; return; }
    std::memcpy(&x, s.data() + at, sizeof x);
    at += sizeof x;
  }
  template <class T> void get(std::vector<T>& v) {
    uint64_t n = 0;
    get(n);
    if (!ok || n > (s.size() - at) / sizeof(T)) { ok = false; return; }
    v.resize(n);
    std::memcpy(v.data(), s.data() + at, n * sizeof(T));
    at += n * sizeof(T);
  }
};

struct PlateSpec {
  double radius = 0.178;      // m (14")
  double thickness = 1.2e-3;  // m, the mean
  double E = 110e9, rho = 8600, nu = 0.33;  // B20 bronze
  double domeRadius = 0.8;    // m (0: flat)
  // A cymbal is not a ball's cap: it is most curved at the bell and nearly
  // flat towards the edge. domeTaper: the curvature falls from (1 + taper/2)
  // of the mean at the middle to (1 - taper/2) at the edge (0: the same all
  // over, which piles every stretching mode up just above one pitch); each
  // mode is lifted by the curvature where it moves.
  double domeTaper = 0;
  double top = 16000;         // modes up to here (Hz)
  // Loss (1/s): lossA w^0.6 + lossB (w: rad/s); the felt at the middle takes
  // more from the modes that move there (x (1 + felt x their share)).
  // (Left to ring, a cymbal dies slowly: about 5 s to -60 dB at 1 kHz, 3 s at
  // 10 kHz with these. What stops it sooner is what touches it.)
  double lossA = 0.0025, lossB = 0.6, felt = 3;
  double split = 0.006;       // a pair's members this far apart (a share, at random up to it)
  uint32_t seed = 1;
  // The bloom (a hard crash: research/cymbal_plan.md step 4c, the cascade in a simple form). The
  // plate's low modes (below bloomCore Hz), struck hard, stretch the middle surface and hand
  // their energy on to the high ones. Here: while the core holds more than bloomE (J) it loses
  // an extra bloomRate x e / (1 + e) (1/s, e = its energy / bloomE) besides its own loss, and
  // exactly what that takes is given to the modes from bloomCore to bloomTop Hz as random
  // kicks, the more to the lower of them (each x 1 / f: a falling spectrum). Struck softly, or
  // once it has calmed, the plate is linear: the long tail is the plate's own. bloomRate 0: off.
  double bloomRate = 0, bloomE = 1e-3, bloomCore = 2500, bloomTop = 12000, bloomHigh = 0, bloomPass = 1;
  // The plate's own nonlinearity (research/cymbal_plan.md step 4b, 4c; 0: off, linear as before). The
  // modes below nlCore Hz (the core) stretch the middle surface as von Karman's plate does: the
  // stretch's stress function as the free plate's in-plane (Airy) modes, clamped biharmonic shapes up
  // to nlAiry x the core's top wavenumber, each driven by every pair of core modes (L(w, w)) and by
  // each mode against the dome (L(w, z0), nlDome x the dome's own curvature, the (m, 0)s left out: in
  // the linear plate they only bend), pushing back on them (L(w, F)): energy flows between the core's
  // modes, from the low ones struck hard to its top. The membrane energy's quadratic part is the
  // dome's linear stiffness, already in the plate's pitches: left out. The tables' weakest entries
  // (under nlPrune of the strongest, at a mode's equal share of energy) are dropped. Run every
  // nlEvery samples (on the core as it will be midway, the force held; 8 blows up), and only while the
  // core's rms motion is over nlGate of the thickness (a soft stroke: the linear plate). (With the
  // bloom: not both.)
  // 4c, the cascade above the core: the core's top half octave loses an extra nlSink x (its rms
  // motion / thickness)^nlSinkPow (1/s), and nlPass of what that takes is given to the modes from
  // nlCore to bloomTop Hz as random kicks falling as 1 / f.
  double nlCore = 0, nlAiry = 2.2, nlDome = 1, nlPrune = 0.01, nlGate = 0.1, nlSink = 0, nlSinkPow = 4, nlPass = 0.3;
  int nlEvery = 4;
};

class Plate : public Surface {
 public:
  Plate(double fs, const PlateSpec& spec);
  // This plate's own draws (the bloom's and the cascade's), by the instrument's instance: no two
  // plates of one spec (two voices of one cymbal, a reverse cymbal's crash) on one stream.
  void instance(uint32_t inst);
  int modes() const override { return n_; }
  double radius() const override { return spec_.radius; }
  void shape(double r, double theta, float* phi) const override;
  const float* q() const override { return q_.data(); }
  const float* v() const override { return v_.data(); }
  float* force() override { return f_.data(); }
  double frequency(int k) const { return freq_[k]; }
  int diameters(int k) const { return m_[k]; }
  int circles(int k) const { return nc_[k]; }
  // How much each mode moves on the circle at r, the mean square round it
  // (into share[modes()]); and a loss there: each mode loses rate x its
  // share, for this sample (something rubbing on the plate all round).
  void ringShare(double r, float* share) const;
  void rub(const float* share, float rate) {
    for (int k = 0; k < n_; ++k) f_[k] -= rate * share[k] * v_[k];
  }
  // A mode's own loss (1/s), to fit measured decays; retune() after setting.
  double loss(int k) const { return alpha_[k]; }
  void setLoss(int k, double a) { alpha_[k] = float(a); }
  void retune() { coefs(); }
  double mass() const;        // kg, the whole plate
  void step();                // one sample: the forces pushed, then the modes' swing
  void reset();
  double energy() const;      // J
  // All losses times x (a hand on it: the choke).
  void setDamping(double x);

 private:
  void build();
  std::string tablesKey() const;
  void putTables(std::string* blob) const;
  bool getTables(const std::string& blob);
  void coefs();
  PlateSpec spec_;
  double fs_, dt_, damp_ = 1;
  int n_ = 0, maxM_ = 0;
  std::vector<double> freq_;
  std::vector<int> m_, nc_, fam_, kind_;
  std::vector<float> norm_, c0_, s0_, tab_;
  std::vector<float> q_, v_, f_, w2_, alpha_, a11_, a12_, a21_, a22_;
  static constexpr int kRadii = 128;
  // (the bloom: the core's modes [0, nCore_), the kicked ones [nCore_, nTop_) and each one's share
  // of what is handed on; the core's extra loss per sample now; the energy taken, not yet given)
  int nCore_ = 0, nTop_ = 0, bloomTick_ = 0;
  std::vector<float> kickShare_;
  float bloomG_ = 1, highG_ = 1;
  double bloomAct_ = 0, bloomPeak_ = 0;
  double bloomTaken_ = 0;
  Rng bloomRng_{streamSeed(Stream::kPlateBloom)};
  void bloom();
  // (the nonlinearity: the core's modes [0, nlN_); per Airy mode its pair table's entries [nlBeg_[n],
  // nlBeg_[n + 1]) of (i, j, g) (g: H_ij, half on the diagonal), its dome row's entries likewise, its
  // weight -E h / (2 zeta^4); the force held between runs, the core midway; the gate; the cascade's top band [nlTop0_,
  // nlN_), the energy it took, the kicked modes' shares (kickShare_ over [nlN_, nTop_)))
  int nlN_ = 0, nlTick_ = 0, nlGateTick_ = 0, nlTop0_ = 0, nlHold_ = 0;
  bool nlOn_ = false;
  std::vector<int> nlBeg_, nlGBeg_;
  std::vector<uint16_t> nlI_, nlJ_, nlGI_;
  std::vector<float> nlG_, nlGG_, nlS_, nlF_, nlP_;
  double nlSinkG_ = 1, nlTaken_ = 0;
  // (the force's tables packed for a vector run (nlPack, nlForceVec; nlVec_ false: the entries one by
  // one). The core and c are looked up as tables of 256 floats by 8-bit indices, 64 at a time (each
  // float's four bytes as four planes of 256: two-register byte permutes), the 64 as four steps of
  // sixteen lanes (byte 16 L + 4 r + k: step r, lane 4 L + k). The Airy modes sixteen to a group (lane l
  // of group b: nlVN_[16 b + l], -1 none), each group's Q's and D's steps (nlVHdr_: blocks of four, then
  // the rest, for Q and D): indices nlVB_ (Q: the i's and the j's), weights nlVW_, the lanes that take
  // them nlVM_; c: the groups' c_n, then their cg_n from nlVCg_. The core modes sixteen to a group
  // likewise (nlRMode_, the most terms first, nlRLen_ steps, a multiple of four), each step a term: c's
  // and the core's indices (nlRB_), the weight, the lanes that take it (nlRM_) and those whose term is
  // the dome's (nlRD_: x its weight, not the core).)
  bool nlVec_ = false;
  int nlVCg_ = 0;
  std::vector<int> nlVN_, nlVHdr_, nlRLen_, nlRMode_;
  std::vector<uint8_t> nlVB_, nlRB_;
  std::vector<float> nlVW_, nlVS_, nlRW_, nlTabQ_, nlTabC_, nlA_;
  std::vector<uint16_t> nlVM_, nlRM_, nlRD_;
  void nlPack();
  template <bool QBIG, bool CBIG> void nlForceVec();
  Rng nlRng_{streamSeed(Stream::kPlateCascade)};
  void nlBuild(const std::vector<double>& famL, const std::vector<double>& famC);
  void nlForce();
  void nlTick();
 public:
  // The nonlinearity's size: core modes, Airy modes, table entries; running now.
  int nlModes() const { return nlN_; }
  int nlAiry() const { return int(nlS_.size()); }
  int nlEntries() const { return int(nlG_.size() + nlGG_.size()); }
  bool nlRunning() const { return nlOn_; }
  // The key its tables are kept by (loadBuildCache): every input to them, exactly.
  std::string key() const { return tablesKey(); }
  // Its membrane energy now (J).
  double nlEnergy() const;
};

}  // namespace pajupilli
