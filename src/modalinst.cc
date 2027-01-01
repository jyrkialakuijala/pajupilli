#include <array>
#include "plate.h"
#include "modalinst.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <functional>
#include <mutex>
#include <numeric>
#include <set>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

#include <sys/stat.h>
#include <unistd.h>

#include "band.h"
#include "cymbal.h"
#include "compass.h"
#include "heard.h"
#include "knob.h"
#include "songclock.h"
#include "sing_hindustani.h"
#include "vmath.h"
#include "vibbar_data.h"
#include "maqam.h"

namespace pajupilli {

namespace {

// Every key a note (the range is the instrument's own).
const NoteInfo kModalNotes[128] = {
#define N {"", 1}
#define N8 N, N, N, N, N, N, N, N
    N8, N8, N8, N8, N8, N8, N8, N8, N8, N8, N8, N8, N8, N8, N8, N8
#undef N8
#undef N
};
const Design kModalDesign = {nullptr, 0, nullptr, 0, kModalNotes, 0, 0, false, nullptr, 0, {}, {}};

double hz(double midi) { return tunedHz(midi); }

// A string on the bridge (at x = 0) and the nut: n modes, inharmonicity B,
// decay t60(f) = 1 / (a + b f^2) style: t60 of mode k = t0 / (1 + (f_k / fc)^2)
// (air and internal losses: the high modes go first), the pluck at `at`
// (share of L from the bridge).
void stringDef(ModalSet::Def& d, double f0, double L, double T, double B, int n, double t0, double fc, double at,
               double split) {
  const double mu = T / (4 * L * L * f0 * f0);  // f0 = sqrt(T / mu) / 2L
  d.n = std::min(n, int(ModalSet::kModes));
  d.modalMass = float(mu * L / 2);
  d.split = float(split);
  for (int k = 1; k <= d.n; ++k) {
    const double f = k * f0 * std::sqrt(1 + B * k * k);
    d.freq[k - 1] = float(f);
    d.t60[k - 1] = float(t0 / (1 + (f / fc) * (f / fc)));
    d.exc[k - 1] = float(stringShape(k, at * L, L));
    d.bridge[k - 1] = float(k * M_PI * T / L);
    d.back[k - 1] = float(-2 / (k * M_PI));
  }
}


// A koto's string meets the body at its ji, the far end from where the tsume plucks it (the
// ryukaku, by the pick, stands on the body's rigid end): each mode's force there and the body's
// push back, (-1)^(k+1) of those at the near end. The vibration is the same; the pull's slow
// force, (L - a)/L of it at the near end, is a/L at the ji (the body was thumped with the whole
// pull, the body's modes under the note louder than the note for its first 30 ms).
// PJ_KOTO_JI_END=0: the near end, as before.
static void atFarEnd(ModalSet::Def& d) {
  static const bool kOn = knob("PJ_KOTO_JI_END", 1) != 0;
  if (!kOn) return;
  for (int k = 1; k < d.n; k += 2) {
    d.bridge[k] = -d.bridge[k];
    d.back[k] = -d.back[k];
  }
}

// An obstacle under a string (a jawari, a sawari): a patch centred x m from
// the bridge, w wide (cosine-weighted), its surface h m (below the string:
// negative), stiffness K (N/m).
void addContact(ModalSet::Def& d, double L, double x, double w, double h, double K) {
  if (d.nc >= ModalSet::kContacts) return;
  const int c = d.nc++;
  constexpr int kPts = 7;
  double gs = 0;
  for (int j = 0; j < kPts; ++j) gs += 0.5 * (1 + std::cos(M_PI * (2.0 * j / (kPts - 1) - 1) * 0.999));
  for (int k = 1; k <= d.n; ++k) {
    double sh = 0;
    for (int j = 0; j < kPts; ++j) {
      const double u = 2.0 * j / (kPts - 1) - 1, g = 0.5 * (1 + std::cos(M_PI * u * 0.999));
      sh += g * stringShape(k, x + 0.5 * w * u, L);
    }
    d.cShape[c][k - 1] = float(sh / gs);
  }
  d.cHeight[c] = float(h);
  d.cK = float(K);
}

// A tine's or a bar's modes driving a support (the bridge): its root force per
// unit modal displacement w_k^2 m g_k, and the support's acceleration drives it
// back by g_k (its participation).
void supportCoupling(ModalSet::Def& d, const float* part) {
  for (int k = 0; k < d.n; ++k) {
    const double w = 2 * M_PI * d.freq[k];
    d.bridge[k] = float(w * w * d.modalMass * part[k]);
    d.back[k] = -part[k];
  }
}

// Struck things: a mode list (ratios to the note, t60 at the note's pitch
// scaled by (f_ref / f)^tExp, amplitudes at the usual strike point,
// radiation weights), retuned per key.
struct ModeList {
  int n;
  const float* ratio;
  const float* t60;
  const float* amp;
  float tExp, fRef;
  float split;  // doublets: each mode's twin x (1 + split)
};

void struckDef(ModalSet::Def& d, const ModeList& m, double f0, double mass, uint64_t seed) {
  Rng r(seed);  // (each mode's side: + or -)
  d = ModalSet::Def();
  d.n = std::min(m.n, int(ModalSet::kModes));
  d.modalMass = float(mass);
  d.split = m.split;
  d.zShare = 1;  // (both of a doublet radiate)
  for (int k = 0; k < d.n; ++k) {
    const double f = f0 * m.ratio[k];
    d.freq[k] = float(f);
    // Scale by note fundamental f0 (matching ModeList contract: per-mode t60 tables are already
    // measured at fRef, so scaling by f0 * ratio[k] double-divided upper modes by their ratio).
    d.t60[k] = float(m.t60[k] * fastPow(m.fRef / std::max(f0, 20.0), m.tExp));
    d.exc[k] = m.amp[k];
    d.rad[k] = m.amp[k];
    d.side[k] = float(0.4 * m.amp[k] * ((r.next() >> 63) ? 1 : -1));
  }
}

}  // namespace

extern const Instrument kModals[] = {
    // GM 105-112: the ethnic family.
    {"sitar", 0, 37, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kModal, &kModalDesign, "sitar"},
    {"banjo", 0, 50, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kModal, &kModalDesign, "banjo"},
    {"shamisen", 0, 48, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kModal, &kModalDesign, "shamisen"},
    {"koto", 0, 48, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kModal, &kModalDesign, "koto"},
    {"kalimba", 0, 48, 88, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kModal, &kModalDesign, "kalimba"},
    // (STK's bowed waveguide, the fiddle until 2026-12-02: the orchestra hit's violins, and to compare)
    {"fiddle-waveguide", 0, 55, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kModal, &kModalDesign, "fiddle"},
    // GM 113-120: the percussive family (melodic tom and synth drum: src/lead.cc).
    {"tinkle-bell", 0, 48, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kModal, &kModalDesign, "bell"},
    {"agogo", 0, 48, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kModal, &kModalDesign, "agogo"},
    {"steel-drums", 0, 52, 90, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kModal, &kModalDesign, "pan"},
    {"woodblock", 0, 48, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kModal, &kModalDesign, "block"},
    {"taiko", 0, 24, 72, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kModal, &kModalDesign, "taiko"},
    {"reverse-cymbal", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kModal, &kModalDesign, "cymbal"},
    // GM 12: the vibraphone (a one mallet maker M55, F3-F6).
    {"vibraphone", 0, 53, 89, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kModal, &kModalDesign, "vibraphone"},
    // (The same vibraphone played with Mike Balter's 25R "jazz" mallets (rattan): very hard.)
    {"vibraphone-25r", 0, 53, 89, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kModal, &kModalDesign, "vibraphone"},
    // GM 121-128: the sound effects (src/sfx.cc).
    {"fret-noise", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kModal, &kModalDesign, "sfx"},
    {"breath-noise", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kModal, &kModalDesign, "sfx"},
    {"seashore", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kModal, &kModalDesign, "sfx"},
    {"bird-tweet", 0, 48, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kModal, &kModalDesign, "sfx"},
    {"telephone", 0, 48, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kModal, &kModalDesign, "sfx"},
    {"helicopter", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kModal, &kModalDesign, "sfx"},
    {"applause", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kModal, &kModalDesign, "sfx"},
    {"gunshot", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kModal, &kModalDesign, "sfx"},
    // Zimbabwean mbira dzavadzimu (OrchestraReview World #7): machachara buzzers, deze calabash
    // resonator and Nyamaropa non-equal tuning (chromatic kalimba stays GM-safe by default).
    {"mbira", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kModal, &kModalDesign, "kalimba"},
};
extern const int kNumModals = int(sizeof kModals / sizeof kModals[0]);

// Sa by the piece (PJ_SITAR_SA, 1): a raga read (src/sing_hindustani.h): its Sa; else the piece's tonic. Where the
// strings reach it (A#2 .. E3 round the usual C#3: tighter would break the main string, slacker would rattle) they are
// tuned to it. F to A: the tonic is Pa, Sa a fifth under it (A#2 .. D3); but a raga's Sa stays Sa: on the open main
// string (the strings' own Sa the raga's Pa), or, in a raga without Pa, on the pancham string (theirs its Ma), the
// chikari on it. No key known (-note, -seq): C#.
SitarTuning sitarTuning() {
  SitarTuning t;
  static const bool kBySong = knob("PJ_SITAR_SA", 1) > 0;
  if (!kBySong) return t;
  const HindustaniPiece& hp = hindustaniPiece();
  const bool raga = hp.on && hp.sa >= 0;
  const int tonic = raga ? hp.sa : SongClock::get().tonic;
  if (tonic < 0) return t;
  const int up = (tonic + 11) % 12;  // semitones over C#
  if (up <= 3) t.shift = up;
  else if (up >= 9) t.shift = up - 12;
  else {
    const unsigned mask = raga ? ragaMask(hp.raga) : 0u;
    if (raga) t.sa = !mask || (mask >> 7 & 1) ? 5 : 7;
    t.shift = up - (raga ? t.sa : 7);
  }
  return t;
}

ModalModel::ModalModel(const Instrument& inst) : Tube(inst), set_(inst.fs) {
  static const char* names[] = {"sitar", "banjo", "shamisen", "koto", "kalimba", "fiddle-waveguide", "tinkle-bell",
                                "agogo", "steel-drums", "woodblock", "taiko", "reverse-cymbal", "vibraphone", "fret-noise",
                                "breath-noise", "seashore", "bird-tweet", "telephone", "helicopter", "applause",
                                "gunshot"};
  type_ = kSitar;
  for (int i = 0; i < int(sizeof names / sizeof names[0]); ++i)
    if (std::strcmp(inst.name, names[i]) == 0) type_ = Type(i);
  if (std::strncmp(inst.name, "vibraphone", 10) == 0) type_ = kVibraphone;  // (and its mallet variants)
  if (std::strcmp(inst.name, "mbira") == 0) type_ = kKalimba;
  build();
  // (PJ_VIB_BARS=0: the vibraphone as one point in the room, its bars' places only in its sides)
  if (type_ == kVibraphone && !sfx && knob("PJ_VIB_BARS", 1) != 0) {
    for (int i = 0; i < kVibBars; ++i) {
      double x, y;
      vibPlace(i, &x, &y);
      static const double kSpread = knob("PJ_VIB_SPREAD", 1);  // (tests: 0 puts every bar at the centre)
      partPlace_.insert(partPlace_.end(), {float(kSpread * x), float(kSpread * y), 0.0f});
    }
    partPlace_.insert(partPlace_.end(), {0.0f, 0.0f, 0.0f});
    part_.resize(kVibBars + 1);
    set_.keepEach(true);
  }
}

// research/vibraphone.md 1: the bars 381 -> 175 mm long and 57 -> 38 mm wide, geometric from F3
// to F6, in one plane on two rows either side of the damper felt: the naturals on the player's
// side, the accidentals beyond them, each bar's middle (over its resonator) half its length and
// ~9 mm (half the gap the felt presses into) from the felt's line, so the rows close in from
// ~39 cm apart at F3 to ~19 cm at F6. Along the frame the naturals in order, ~12 mm apart (the
// 22 under the 1295 mm felt), an accidental over the gap between its two neighbours.
void ModalModel::vibPlace(int i, double* x, double* y) {
  auto len = [](int b) { return 0.381 * fastPow(0.175 / 0.381, b / 36.0); };
  auto wid = [](int b) { return 0.057 * fastPow(0.038 / 0.057, b / 36.0); };
  auto natural = [](int midi) { const int pc = midi % 12; return !(pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10); };
  constexpr double kGap = 0.012, kFelt = 0.018;
  // The naturals' middles along the frame, from F3's left edge.
  double at[kVibBars], edge = 0;
  for (int b = 0; b < kVibBars; ++b) {
    if (!natural(kVibLo + b)) continue;
    at[b] = edge + wid(b) / 2;
    edge += wid(b) + kGap;
  }
  const double span = edge - kGap;
  for (int b = 0; b < kVibBars; ++b)
    if (!natural(kVibLo + b)) at[b] = 0.5 * (at[b - 1] + at[b + 1]);  // (F3 and F6 are naturals)
  *x = at[i] - span / 2;
  *y = (natural(kVibLo + i) ? -1 : 1) * (len(i) / 2 + kFelt / 2);
}

void ModalModel::placeBells(const BellSeats& seats) {
  if (type_ != kTinkle || !part_.empty() || seats.n <= 0) return;
  seats_ = seats;
  std::fill(std::begin(seatOfVib_), std::end(seatOfVib_), static_cast<signed char>(-1));
  seats.rest(&partPlace_, &partLobe_);
  part_.resize(partPlace_.size() / 3);
  set_.keepEach(true);
}

const float* ModalModel::takePart(int n, int j) {
  if (part_.empty()) return Tube::takePart(n, j);
  if (j < 0 || j >= int(part_.size())) return nullptr;
  std::vector<float>& p = part_[j];
  partOut_.assign(n, 0.0f);
  const int have = int(p.size()), m = std::min(n, have);
  std::copy(p.end() - m, p.end(), partOut_.end() - m);
  p.clear();
  return partOut_.data();
}

bool ModalModel::asleep() const {
  if (sfx) return false;
  for (const RevVoice& v : revV)
    if (v.pos >= 0 || v.wait > 0) return false;
  for (const Bowed& b : bowed)
    if (b.active) return false;
  return set_.asleep();
}

void ModalModel::resetAir() {
  Tube::resetAir();
  set_.reset();
  if (sfx) sfx->reset();
  if (rattle_) rattle_->reset();
  for (RevVoice& v : revV) { v.pos = -1; v.wait = 0; v.rel = false; }
  for (Bowed& b : bowed) {
    std::fill(b.neck, b.neck + Bowed::kN, 0.0f);
    std::fill(b.bridge, b.bridge + Bowed::kN, 0.0f);
    b.pos = 0;
    b.vel = b.velTo = b.press = b.pressTo = 0;
    b.lp = 0;
    b.quiet = 0;
    b.active = false;
  }
  dezeZ_[0][0] = dezeZ_[0][1] = dezeZ_[1][0] = dezeZ_[1][1] = 0;
  mbiraPk_ = mbiraTk_ = 0;
  last_ = 0;
  side_.clear();
  for (auto& p : part_) p.clear();
}

const float* ModalModel::takeSide(int n) {
  sideOut_.assign(n, 0.0f);
  const int have = int(side_.size()), m = std::min(n, have);
  std::copy(side_.end() - m, side_.end(), sideOut_.end() - m);
  side_.clear();
  return sideOut_.data();
}

// A string's tension modulation (ModalSet::Def::ea; a banjo's, PJ_BANJO_TENSION): sounding L m, its wire's
// EA over the tension and all the length that stretches (the sounding part and what lies behind the bridge:
// a fretted string slides over its fret, the finger holding little of it back).
static void tensionMod(ModalSet::Def& d, const ModalModel::Str& st, double L) {
  if (st.EA <= 0) return;
  d.ea = float(st.EA / (st.T * (L + st.after)));
  d.tmL = float(L);
  d.tmT = float(st.T);
  d.tmSinB = float(st.sinB);
}

// A sitar string's ring stopped at r x its open frequency, x the open string's: the fingertip takes a share of the
// wave at each return, 4 Z / R of it, f0 times a second: a rate as the tension (f0 Z = T / 2L), `tension` x the main
// string's. PJ_SITAR_FINGER: how much (0.3: a note about 40 dB down after 3 s, research/sitar_shamisen.md 1.5; 1: the
// main string's ring halved at the nut, close to before 2026-12-30: 25 dB down after 1 s).
static double fingerRing(double tension, double r) {
  static const double kFinger = knob("PJ_SITAR_FINGER", 0.3);
  return 1 / (1 + kFinger * tension * (2 * std::sqrt(r) - 1));
}

void ModalModel::stopString(int si, double f) {
  Str& st = strings[si];
  // Preserve banjo open-string bridge-loading pre-compensation when stopping at the nominal open pitch.
  if (type_ == kBanjo && st.fNom > 0 && std::fabs(f / st.fNom - 1.0) <= 1e-4) f = st.f0;
  const double r = f / st.f0, L = st.L / r;
  ModalSet::Def d;
  // (Stopped, a sitar's string ends on a fingertip pressing it to a curved
  // fret: more loss, the more so the higher up; a shamisen's on the bare
  // finger (no frets); a banjo's on a metal fret: none.)
  const double soft = type_ == kSitar ? fingerRing(st.T / strings[0].T, r) : type_ == kShamisen ? 0.7 : 1.0;
  const double t0 = r > 1.0001 ? st.t0 * soft : st.t0;
  // Plucking at a fixed physical distance from the bridge is a larger share (st.pluckAt * r) of the shorter string.
  const double pluckShare = std::clamp(st.pluckAt * r, 0.02, 0.48);
  stringDef(d, f, L, st.T, st.B * r * r, st.n, t0, st.fc, pluckShare, st.split);
  if (type_ == kKoto) atFarEnd(d);
  tensionMod(d, st, L);
  d.one = st.one;
  for (const Str::Contact& c : st.contacts)
    if (c.x < 0.5 * st.L) addContact(d, L, c.x, c.w, c.h, c.K);  // (the bridge's: the nut's is behind the finger)
    else if (r < 1.0001) addContact(d, L, c.x, c.w, c.h, c.K);
  set_.setVib(st.vib, d);
  st.fStop = f;
}

void ModalModel::moveString(int si, double f) {
  Str& st = strings[si];
  if (type_ == kBanjo && st.fNom > 0 && std::fabs(f / st.fNom - 1.0) <= 1e-4) f = st.f0;
  const double r = f / st.f0, L = st.L / r;
  ModalSet::Def d;
  // (Stopped, a sitar's string ends on a fingertip pressing it to a curved
  // fret: more loss, the more so the higher up; a shamisen's on the bare
  // finger (no frets); a banjo's on a metal fret: none.)
  const double soft = type_ == kSitar ? fingerRing(st.T / strings[0].T, r) : type_ == kShamisen ? 0.7 : 1.0;
  const double t0 = r > 1.0001 ? st.t0 * soft : st.t0;
  const double pluckShare = std::clamp(st.pluckAt * r, 0.02, 0.48);
  stringDef(d, f, L, st.T, st.B * r * r, st.n, t0, st.fc, pluckShare, st.split);
  if (type_ == kKoto) atFarEnd(d);
  tensionMod(d, st, L);
  d.one = st.one;
  for (const Str::Contact& c : st.contacts)
    if (c.x < 0.5 * st.L) addContact(d, L, c.x, c.w, c.h, c.K);  // (the bridge's: the nut's is behind the finger)
    else if (r < 1.0001) addContact(d, L, c.x, c.w, c.h, c.K);
  set_.setVibMoved(st.vib, d, st.L * st.f0 / (st.fStop > 0 ? st.fStop : st.f0), L);
  st.fStop = f;
}

float ModalModel::Bowed::step(float* bridgeForce) {
  // Delays: the whole loop is fs / f (less the filter's few samples), split at the bow.
  const double fs = 48000;
  const double safeF = std::isfinite(fNow) ? std::clamp(fNow, 20.0, fs / 12.0) : std::clamp(f, 20.0, fs / 12.0);
  const double base = std::max(8.0, fs / safeF - 2.5);
  const double dB = std::max(1.0, base * beta), dN = std::max(1.0, base - dB);
  auto read = [&](const float* buf, double d) {
    const double p = pos - d;
    const int i = int(std::floor(p));
    const float fr = float(p - i);
    return buf[i & (kN - 1)] * (1 - fr) + buf[(i + 1) & (kN - 1)] * fr;
  };
  // The bridge reflects through a gentle low-pass (its losses), the nut inverts.
  const float fromBridge = read(bridge, dB), fromNut = read(neck, dN);
  lp += 0.55f * (fromBridge - lp);
  const float bridgeRefl = -damp * lp, nutRefl = -damp * fromNut;
  const float stringVel = bridgeRefl + nutRefl;
  float newVel = 0;
  if (press > 1e-4) {
    // STK's bow table: the friction's admittance, falling steeply as the
    // hair slips faster (slope with the pressure).
    const float dv = float(vel) - stringVel;
    const float slope = float(5 - 4 * press);
    const float t = fastPow(std::fabs((dv + 0.001f) * slope) + 0.75f, -4.0f);
    newVel = dv * std::min(1.0f, t);
  }
  pos = (pos + 1) & (kN - 1);
  neck[pos] = bridgeRefl + newVel;
  bridge[pos] = nutRefl + newVel;
  // The force on the bridge: the wave arriving there (and its reflection).
  *bridgeForce = fromBridge - bridgeRefl;
  return stringVel;
}

static bool kMbiraPeak() {
  static const bool k = knob("PJ_MBIRA_PEAK", 0) > 0;  // (tests: the signal's peak, to set PJ_MBIRA_LIFT by)
  return k;
}

float ModalModel::sample() {
  if (type_ == kFiddle) {
    float F = 0;
    for (Bowed& b : bowed) {
      if (!b.active) continue;
      // Speed and pressure glide (the arm).
      b.vel += 0.002 * (b.velTo - b.vel);
      b.press += 0.002 * (b.pressTo - b.press);
      float fb;
      b.step(&fb);
      F += fb;
      if (b.velTo == 0 && b.pressTo == 0 && b.press < 1e-4 && std::fabs(fb) < 1e-6f && std::fabs(b.lp) < 1e-6f) {
        if (++b.quiet >= 4800) b.active = false;
      } else {
        b.quiet = 0;
      }
    }
    set_.push(F * 2.0f);
  }
  float y, sd;
  if (sfx) {
    y = sfx->sample(&sd);
  } else {
    y = set_.sample();
    sd = set_.side();
  }
  if (testDp_ != 0) {  // (tests: a NaN or a kick reaches the modes through a pluck)
    if (!std::isfinite(testDp_)) y = float(testDp_);
    testDp_ = 0;
  }
  for (RevVoice& v : revV) {  // the reversed crash, read backwards at the key's rate
    if (v.pos < 0) continue;
    if (v.wait > 0) { v.wait -= 1; continue; }
    const int i = int(v.pos);
    if (i >= 0 && i < int(rev[0].size())) {
      const double f = v.pos - i;
      double r = 0, rs = 0;
      if (revSinc) {
        // A windowed sinc, its cutoff lowered by the rate where it reads faster than the render
        // (above C4 the crash's highs would fold: at C7, 2.8 x, all over 8.5 kHz came back down).
        const double c = std::min(1.0, 1.0 / v.rate), half = kRevW / c;
        const int a = std::max(0, int(std::ceil(v.pos - half))), b = std::min(int(rev[0].size()) - 1, int(v.pos + half));
        for (int j = a; j <= b; ++j) {
          const double u = std::fabs(c * (v.pos - j)) * kRevRes;
          const int ui = int(u);
          if (ui >= int(revKern.size()) - 1) continue;
          const double h = c * (revKern[ui] + (u - ui) * (revKern[ui + 1] - revKern[ui]));
          for (int l = 0; l < revLayers; ++l) {
            if (v.w[l] == 0) continue;
            r += v.w[l] * h * rev[l][j];
            if (!revSide[l].empty()) rs += v.w[l] * h * revSide[l][j];
          }
        }
      } else {
        const int i1 = std::min(i + 1, int(rev[0].size()) - 1);
        for (int l = 0; l < revLayers; ++l) {
          if (v.w[l] == 0) continue;
          r += v.w[l] * (rev[l][i] * (1 - f) + rev[l][i1] * f);
          if (!revSide[l].empty()) rs += v.w[l] * (revSide[l][i] * (1 - f) + revSide[l][i1] * f);
        }
      }
      // (in over 5 ms: begun at full in the middle of the ring, a click at every swell, until 2026-12-26)
      const double in = v.in * v.in * (3 - 2 * v.in);
      v.in = std::min(1.0, v.in + 1 / (0.005 * fs_));
      y += float(v.gain * v.env * in * r);
      sd += float(v.gain * v.env * in * rs);
      v.pos -= v.rate;
      if (v.rel && (v.env *= revRel) < 1e-4) v.pos = -1;
    } else {
      v.pos = -1;
    }
  }
  if (!std::isfinite(y) || !std::isfinite(sd)) {
    resetAir();
    ++resets_;
    y = 0;
    sd = 0;
  }
  if (dezeOn_) {
    double d = y;
    for (int s = 0; s < 2; ++s) {
      const double o = dezeB_[s][0] * d + dezeZ_[s][0];
      dezeZ_[s][0] = dezeB_[s][1] * d - dezeA_[s][0] * o + dezeZ_[s][1];
      dezeZ_[s][1] = dezeB_[s][2] * d - dezeA_[s][1] * o;
      d = o;
    }
    y = float(d);
  }
  if (type_ == kKalimba && kMbiraPeak()) {
    mbiraPk_ = std::max(mbiraPk_, std::fabs(double(y)));
    if ((mbiraTk_ += 1 / fs_) > 0.25) {
      std::fprintf(stderr, "mbira peak %.4g\n", mbiraPk_);
      mbiraPk_ = mbiraTk_ = 0;
    }
  }
  if (rattle_) y += float(rattleOut_ * rattle_->step(rattleIn_ * y));
  if (!std::isfinite(y) || !std::isfinite(sd)) {
    resetAir();
    ++resets_;
    y = 0;
    sd = 0;
  }
  last_ = y;
  side_.push_back(float(gain * outScale()) * sd);
  const float out = finish(float(gain) * y);
  if (!part_.empty()) {
    if (part_[0].size() >= 1 << 15)  // (nobody takes them: played without a room)
      for (auto& p : part_) p.clear();
    const float g = float(gain * outScale());
    float sum = 0;
    if (seats_.n > 0) {
      float y[BellSeats::kMax] = {};
      for (int i = 0; i < pool; ++i)
        if (seatOfVib_[i] >= 0) y[seatOfVib_[i]] += g * set_.each(i);
      for (int j = 0; j < seats_.n; ++j) part_[size_t(j)].push_back(y[j]), sum += y[j];
      part_.back().push_back(out - sum);
      return out;
    }
    for (int i = 0; i < kVibBars; ++i) {
      const float b = g * set_.each(i);
      part_[i].push_back(b);
      sum += b;
    }
    part_[kVibBars].push_back(out - sum);
  }
  return out;
}

}  // namespace pajupilli

namespace pajupilli {

namespace {

// The waveguide fiddle's string with the finger lifted: its reflection's loss, twice a period, for 60 dB in 0.2 s at any
// pitch (0.99 whatever the note: about that at the top, 1.75 s on the low G).
float fiddleLift(double hz) { return float(std::exp(-6.91 / 0.2 / (2 * std::max(20.0, hz)))); }


uint64_t fnv1a64(const void* data, size_t len, uint64_t h = 14695981039346656037ULL) {
  const auto* p = static_cast<const unsigned char*>(data);
  for (size_t i = 0; i < len; ++i) h = (h ^ uint64_t(p[i])) * 1099511628211ULL;
  return h;
}

struct RevCacheHeader {
  char magic[8];
  uint32_t endianTag;
  uint32_t layers;
  uint32_t samples;
  uint32_t rateHz;
  uint64_t keyHash;
  uint64_t payloadHash;
};

// The reverse cymbal's rendered crash (three strokes, ~0.9 s of work) kept in ~/.cache/pajupilli:
// keyed deterministically (FNV-1a) on binaryIdentity(), integer sample rate, and only the knobs that
// affect reverse-cymbal / cymbal / plate synthesis; PJ_NOCALCACHE bypasses it.
std::string revCymbalCache(double fs, uint64_t* hashOut) {
  const char* home = std::getenv("HOME");
  struct stat st;
  if (knob("PJ_NOCALCACHE", 0) != 0 || !home || home[0] != '/' || stat("/proc/self/exe", &st) != 0) return "";
  char rateBuf[32];
  std::snprintf(rateBuf, sizeof rateBuf, "%lld", static_cast<long long>(std::llround(fs)));
  std::string key = binaryIdentity() + "/" + rateBuf;
  std::vector<std::string> env;
  for (char** e = environ; *e; ++e)
    if (std::strncmp(*e, "PJ_REVCYM_", 10) == 0 || std::strncmp(*e, "PJ_CYM", 6) == 0 ||
        std::strncmp(*e, "PJ_PLATE", 8) == 0)
      env.emplace_back(*e);
  std::sort(env.begin(), env.end());
  for (const std::string& e : env) key += "\n" + e;
  const uint64_t h = fnv1a64(key.data(), key.size());
  if (hashOut) *hashOut = h;
  const std::string cache = std::string(home) + "/.cache", dir = cache + "/pajupilli";
  mkdir(cache.c_str(), 0755);
  mkdir(dir.c_str(), 0755);
  char name[48];
  std::snprintf(name, sizeof name, "/revcymbal-%016llx.bin", static_cast<unsigned long long>(h));
  return dir + name;
}

// --- Mode lists of the struck things (research/bells_blocks.md,
// steelpan_taiko.md; replaced by the measured ones where found).
// research/bells_blocks.md. A small tuned English handbell: the note (2,0)
// and its twelfth (3,0) (Rossing & Perrin, Hansen 2013's chart), the cluster
// above; Q ~2000 (a long ring; decay ~1/f). Doublets 0.1 %.
const float kBellRatio[] = {1, 3.0f, 4.8f, 5.4f, 5.9f, 7.4f, 7.6f, 9.0f, 10.2f, 11.7f};
const float kBellT60[] = {4.5f, 1.6f, 1.0f, 0.9f, 0.8f, 0.65f, 0.63f, 0.5f, 0.45f, 0.4f};
const float kBellAmp[] = {1, 0.7f, 0.35f, 0.3f, 0.25f, 0.2f, 0.18f, 0.15f, 0.12f, 0.1f};

// Below C5 a church bell, tuned (Hemony, Simpson; research/bells_blocks.md
// §1.3), relative to the prime (the key): the hum an octave below, the
// tierce a minor third above (1.2), the quint, the nominal an octave above,
// the deciem, undeciem, superquint and octave nominal. The hum and the prime
// ring longest, the tierce nearly as long (the minor-third colour of the
// decay); the upper partials die in a second or two; the nominal is the
// loudest at the strike. Cast, less round than a turned handbell: wider
// doublets (0.3 %: beats of ~1 Hz at C4).
const float kChurchRatio[] = {0.5f, 1, 1.2f, 1.5f, 2, 2.5f, 2.67f, 3.0f, 4.0f};
const float kChurchT60[] = {2.5f, 2.0f, 1.8f, 0.6f, 1.2f, 0.5f, 0.5f, 0.6f, 0.4f};
const float kChurchAmp[] = {0.6f, 0.8f, 0.9f, 0.25f, 1, 0.25f, 0.2f, 0.45f, 0.35f};

// An agogo bell: a thin conical iron shell. Its partials as measured on a
// recorded pair (FluidR3's General MIDI agogos, 1000 and 1499 Hz: the same
// ratios on both; research/triangle_cowbell.md 3): 2.0, 2.25, 2.55 (weak),
// 3.73 and 5.12 the strongest (-20, -15 dB), 6.46, 7.45, 7.94; their T60s
// 0.3 - 0.8 s whatever the pitch (the samples' own, a little longer). The amp
// is each mode's shape at the stroke and its radiation alike: the sound
// ~ amp^2 f, so amp = sqrt(10^(dB/20) / ratio), then each fitted on the
// model's own stroke (the stick's contact takes the upper ones down). The
// oval mouth splits each pair (3 %: a roughness more than a beat).
const float kAgogoRatio[] = {1, 2.0f, 2.25f, 2.55f, 3.73f, 5.12f, 6.46f, 7.45f, 7.94f};
const float kAgogoT60[] = {0.7f, 0.35f, 0.31f, 0.5f, 0.65f, 0.6f, 0.45f, 0.5f, 0.4f};
const float kAgogoAmp[] = {1, 0.37f, 0.36f, 0.166f, 0.184f, 0.24f, 0.13f, 0.116f, 0.194f};

// A wood (temple) block: the lip and the cavity under it (a bass-reflex pair,
// 1 : 1.15, Yuasa's mokugyo), the lip's partials (3.65, 5.34, 7.91: the
// Taiwanese temple blocks); wood's Q ~60-100, the cavity's ~20.
const float kBlockRatio[] = {1, 1.15f, 3.65f, 5.34f, 7.91f};
const float kBlockT60[] = {0.2f, 0.06f, 0.06f, 0.04f, 0.03f};
const float kBlockAmp[] = {1, 0.8f, 0.4f, 0.25f, 0.15f};

// research/steelpan_taiko.md. A tenor pan's note: modes at 1, 2, 4 x (the
// octave and the double octave tuned in; Monteil et al. 2015's G3: damping
// 0.0045 / 0.001 / 0.001), more above (4.8, 5.85, 7.7). Q constant over the
// pan (Maloney: 100..300 and more for the tuned ones).
const float kPanRatio[] = {1, 2, 4, 4.8f, 5.85f, 7.7f};
const float kPanT60[] = {0.9f, 2.0f, 1.0f, 0.3f, 0.25f, 0.2f};  // at 440 Hz (x 440 / f)
const float kPanAmp[] = {1, 0.5f, 0.3f, 0.15f, 0.1f, 0.06f};
// The band's lower pan under it (E3..B3, the lowest notes of a double second): the same
// 1 : 2 : 4 notes as Monteil et al. measured them on one (G3, the in-phase pairs, Q constant:
// T60 1.14, 1.34, 1.55 s; ~5 f1 0.21 / 0.52 s on F3, ~6 f1 0.73, ~8 f1 0.30 / 0.42 s).
const float kPanLowRatio[] = {1, 1.973f, 3.994f, 4.831f, 5.848f, 7.71f};
const float kPanLowT60[] = {1.14f, 1.34f, 1.55f, 0.35f, 0.73f, 0.36f};  // at G3, 197.5 Hz (x 197.5 / f)

// A nagado-daiko (48 cm; Suzuki et al. 2009): 1 : 1.567 : 2.138 : 2.266 :
// 2.611 : 2.734 : 2.985 : 3.295; the lowest split by the two heads through
// the air (0.975 and 1.059 x: Suzuki & Hwang 2008); the fundamental falls
// 44 dB/s, the next 22 dB/s (Nishio 1999).
const float kTaikoRatio[] = {0.975f, 1.059f, 1.567f, 2.138f, 2.266f, 2.611f, 2.734f, 2.985f, 3.295f};
const float kTaikoT60[] = {1.35f, 1.2f, 2.8f, 1.0f, 0.9f, 0.7f, 0.6f, 0.5f, 0.45f};
const float kTaikoAmp[] = {1, 0.6f, 0.35f, 0.4f, 0.25f, 0.2f, 0.15f, 0.12f, 0.1f};

}  // namespace

// Each instrument to the common loudness (tools/levels.py's measure: BS.1770,
// three notes at the default dynamics), dB: their raw levels span 50 dB (a
// koto's heavy body, a bell's light shell), more than the trims' +-18. The
// struck and the brightly plucked are then held down so the hardest hit
// peaks near full scale (a woodblock's click at the median loudness peaked
// at 5.6, a crash's at 7.7): sitar -2.3, banjo -10.6, shamisen -4.9, bell
// -2.5, agogo -7.5, pan -1.4, woodblock -15, reverse cymbal -17.7 dB. (The agogo: its bell made
// heavier and its partials as recorded, 2026-11-16: +10.2 dB, held down so
// velocity 127 peaks near full scale.) The
// sound effects measured over a 3 s held key (a helicopter spins up, a wave
// takes seconds); applause and the gunshot (all peak) held down likewise. (The koto: +2.0 dB,
// 2026-11-26, its body now fed at the ji and less below 100 Hz. The sitar: -2.0 dB, 2026-12-30, its stopped
// strings ringing longer.)
static const double kModalLevel[21] = {18.4, 9.5, 3.3, 35.8, 24.4, -15.8, 37.2, 30.8, 23.7, 28.8, 1.7, 35.7,
                                       -11.9, 49.4, 34.9, -16.0, 1.4, 8.5, 28.8, 21.8, 22.7};

static ModalSet::Def S_def(ModalSet& S, int i) { return S.def(i); }

void ModalModel::build() {
  if (type_ >= kFretNoise) sfx.reset(new Sfx(Sfx::Type(type_ - kFretNoise), fs_));
  else build1();
  gain *= fastPow(10.0, kModalLevel[type_] / 20);
}

void ModalModel::build1() {
  ModalSet& S = set_;
  strings.clear();
  auto addString = [&](double f0, double L, double T, double B, int n, double t0, double fc, double at,
                       double split) {
    ModalSet::Def d;
    stringDef(d, f0, L, T, B, n, t0, fc, at, split);
    Str st;
    st.f0 = f0;
    st.L = L;
    st.T = T;
    st.mu = T / (4 * L * L * f0 * f0);
    st.pluckAt = at;
    st.vib = int(strings.size());
    st.B = B;
    st.n = n;
    st.t0 = t0;
    st.fc = fc;
    st.split = split;
    S.setVib(st.vib, d);
    strings.push_back(st);
    return st.vib;
  };
  auto body = [&](std::initializer_list<float> f, std::initializer_list<float> t60, std::initializer_list<float> m,
                  std::initializer_list<float> rad, std::initializer_list<float> side) {
    S.setBody(int(f.size()), f.begin(), t60.begin(), m.begin(), rad.begin(), side.begin());
  };
  switch (type_) {
    case kSitar: {
      // research/sitar_shamisen.md. Sa = C#3. The main string (baaj) is Ma,
      // F#3, steel 0.305 mm, 0.88 m (~61 N, B 1.8e-5); the jod (Sa, C#3); the
      // bass drones (C#2, G#2, bronze); two chikari (C#4, C#5), shorter. The
      // losses as the tanpura's fit (t60 11 s at 130 Hz, 3 s at 2.6 kHz).
      // Each plays over the jawari: a broad bone bridge curving away from
      // the string, gap a x^2 with a = 0.6 m^-1 (Vyasarayani's measured 0.58;
      // steeper, 1.2 and more, the string soon leaves it and the buzz is only
      // in the attack; at 0.6 it blooms ~0.3 s in, the centroid up from ~1 to
      // ~2.6 kHz, and fades over seconds), three patches 3..13 mm from its
      // edge, ~1e8 N/m each (steel on bone): the string wraps on and off it
      // each period. (Four patches cost a fifth more; three keep the bloom.)
      struct SD { int midi; double L, T, B; int n; } main[] = {{54, 0.88, 61, 1.8e-5, 64}, {49, 0.88, 40, 1.5e-5, 48},
                                                             {37, 0.88, 35, 3e-5, 32}, {44, 0.88, 40, 3e-5, 32},
                                                             {61, 0.60, 30, 1.2e-5, 32}, {73, 0.45, 28, 1e-5, 16}};
      // Sa by the piece (sitarTuning): the strings tuned so are the same strings: tension x r^2, stiffness's
      // share / r^2.
      const SitarTuning tuned = sitarTuning();
      const int shift = tuned.shift, tonic = knob("PJ_SITAR_SA", 1) > 0 ? SongClock::get().tonic : -1;
      const bool minor = SongClock::get().minor;
      if (tuned.sa) {  // (Sa on the main string or the pancham: the chikari up to it, and with the main string's the pancham down to it)
        auto to = [](SD& d, int semis) {
          const double q = std::exp2(semis / 6.0);
          d.midi += semis, d.T *= q, d.B /= q;
        };
        to(main[4], tuned.sa), to(main[5], tuned.sa);
        if (tuned.sa == 5) to(main[3], -2);
      }
      const double r = std::exp2(shift / 12.0);
      static const double kJaw = knob("PJ_JAWARI", 1);  // the jawari's curve, x (0: none)
      for (const SD& m : main) {
        const int i = addString(hz(m.midi + shift), m.L, m.T * r * r, m.B / (r * r), m.n, 11, 1600, 0.22, 0.002);
        ModalSet::Def d = S_def(S, i);
        d.one = m.midi < 49;  // (the drones: y only)
        strings[i].one = d.one;
        for (int c = 0; c < 3; ++c) {
          const double x = 0.003 + 0.005 * c, h = -0.6 * x * x * kJaw, K = 1.3e8 * (kJaw > 0);
          addContact(d, m.L, x, 0.005, h, K);
          strings[i].contacts.push_back({x, 0.004, h, K});
        }
        S.setVib(i, d);
      }
      // The tarafs (0.23 mm steel), tuned to the raga's notes (C#4 .. F5),
      // under the main strings: they ring in sympathy through the bridge. A piece's key known: its scale's
      // notes (major, or minor with the raised 7th as well, as Kafi and Asavari players add it), from the
      // 7th under the high Sa up, 13 strings (each 18 N as in the C# set, x r^2 with the shift).
      int taraf[13] = {61, 62, 63, 64, 66, 68, 70, 71, 73, 74, 75, 76, 77};
      // (a raga read (src/sing_hindustani.h): its own notes over its Sa, as the sitarist tunes them for the
      // evening's raga: Yaman's tivra Ma, not the major scale's shuddha one)
      const HindustaniPiece& hp = hindustaniPiece();
      const unsigned rmask = hp.on && hp.sa >= 0 ? ragaMask(hp.raga) : 0u;
      if (rmask) {
        int m = 61 + shift - 2, n = 0;
        for (; n < 13; ++m)
          if (rmask & (1u << (((m - hp.sa) % 12 + 12) % 12))) taraf[n++] = m;
        static bool said = false;
        if (!said) {
          said = true;
          std::string k;
          for (int t : taraf) k += " " + std::to_string(t);
          std::fprintf(stderr, "  (the sitar's tarafs on raga %s's notes:%s)\n", hp.name.c_str(), k.c_str());
        }
      } else if (tonic >= 0) {
        static const int kMaj[] = {0, 2, 4, 5, 7, 9, 11}, kMin[] = {0, 2, 3, 5, 7, 8, 10, 11};
        const int* sc = minor ? kMin : kMaj;
        const int ns = minor ? 8 : 7;
        auto inScale = [&](int m) {
          const int pc = ((m - tonic) % 12 + 12) % 12;
          for (int j = 0; j < ns; ++j)
            if (sc[j] == pc) return true;
          return false;
        };
        int m = 61 + shift - 2, n = 0;  // (from just under the high Sa)
        while (!inScale(m)) ++m;
        for (; n < 13; ++m)
          if (inScale(m)) taraf[n++] = m;
      }
      // Sitar sympathetic taraf halo polish (PJ_SITAR_TARAF_RING=1, OrchestraReview World #1):
      // longer sympathetic sustain (11 vs 8 s); 0: prior 8 s.
      static const bool kTarafRing = knob("PJ_SITAR_TARAF_RING", 1) > 0;
      for (int t : taraf) {
        const int i = addString(hz(t), 0.55, 18 * r * r, 1e-5, 16, kTarafRing ? 11.0 : 8.0, 1600, 0.12, 0.003);
        ModalSet::Def d = S_def(S, i);
        d.one = true;  // (y only: they ring along, never plucked)
        strings[i].one = true;
        S.setVib(i, d);
      }
      // The gourd and the top (tabli): no measurement; a high-pass like the
      // tanpura's body.
      body({180, 320, 520, 800, 1150, 1700, 2500, 3600}, {0.08f, 0.09f, 0.08f, 0.07f, 0.06f, 0.05f, 0.04f, 0.03f},
           {0.4f, 0.25f, 0.18f, 0.15f, 0.13f, 0.12f, 0.12f, 0.12f}, {0.3f, 0.6f, 0.9f, 1, 1, 0.9f, 0.8f, 0.6f},
           {0.3f, -0.4f, 0.5f, -0.3f, 0.3f, -0.2f, 0.2f, -0.2f});
      gain = 2.0;
      break;
    }
    case kBanjo: {
      // A Deering Eagle II (Woodhouse, Politzer & Mansour 2021; research/
      // banjo_koto.md): open G, the 5th string 0.50 m, the others 0.67 m;
      // tensions as measured; the modes die in 100-200 ms below 1 kHz.
      static const float hm = float(knobFrom("PJ_BANJO_HEAD", 8.0, 0, true, "a positive banjo head mass factor"));
      // Open-string Mylar-head bridge-loading pitch pre-compensation (PJ_BANJO_OPENTUNE=1,
      // OrchestraReview World #12): compensates coupled-head susceptance shift on the 5 undriven
      // open strings so sympathetic open strings ring dead in tune; 0 restores uncompensated f0.
      static const bool kBanjoTune = knob("PJ_BANJO_OPENTUNE", 1) > 0;
      auto banjoHz = [&](int midi, double L, double T) {
        const double f0 = hz(midi);
        if (!kBanjoTune) return f0;
        static const double kHF[14] = {277.0, 550.0, 580.0, 831.0, 842.0, 978.0, 1084.0, 1320.0, 1549.0, 1771.0, 1991.0, 600.0, 3000.0, 5000.0};
        static const double kHT[14] = {0.0238267, 0.2, 0.189655, 0.158845, 0.15677, 0.157464, 0.142066, 0.133333, 0.113622, 0.0993789, 0.0883978, 0.022, 0.00366667, 0.0022};
        static const double kHM[14] = {0.008, 0.006, 0.006, 0.006, 0.006, 0.006, 0.006, 0.006, 0.006, 0.006, 0.006, 0.0022, 0.01, 0.01};
        const double w0 = 2 * M_PI * f0;
        double sum = 0.0;
        for (int m = 0; m < 14; ++m) {
          const double wm = 2 * M_PI * kHF[m], gm = 2 * std::log(1000.0) / kHT[m];
          const double diff = wm * wm - w0 * w0;
          sum += diff / ((kHM[m] * hm) * (diff * diff + (gm * w0) * (gm * w0)));
        }
        const double dw = std::clamp(-(T / L) * sum, -0.04, 0.04);
        return f0 / (1.0 + dw);
      };
      auto addBanjo = [&](int midi, double L, double T, double B, double at) {
        const int idx = addString(banjoHz(midi, L, T), L, T, B, 48, 1.4, 2500, at, 0.002);
        strings[idx].fNom = hz(midi);
        strings[idx].openMidi = midi;
      };
      addBanjo(67, 0.50, 54.5, 3e-5, 0.14);     // 5th: g4
      addBanjo(50, 0.67, 56.5, 5.6e-5, 0.104);  // 4th: D3 (wound)
      addBanjo(55, 0.67, 45.7, 3e-5, 0.104);    // 3rd: G3
      addBanjo(59, 0.67, 51.9, 2.5e-5, 0.104);  // 2nd: B3
      addBanjo(62, 0.67, 60.7, 1.4e-5, 0.104);  // 1st: D4
      // Each string's tension moves with its own swing and with the bridge (research/banjo_koto.md 1.2,
      // 10: Politzer's "ring"): steel, E 200 GPa, the plain diameters 0.24 / 0.25 (the wound 4th's core) /
      // 0.33 / 0.28 / 0.25 mm; 5 cm behind the bridge to the tailpiece, the break angle 12.5 degrees (the
      // Deering's). A hard stroke starts sharp and settles as it dies (the glide); the bridge's motion
      // frequency-modulates every string, the strings' stretch pulls the bridge at twice their
      // frequencies. PJ_BANJO_TENSION: EA x (0: none, as before 2026-12-05).
      static const double kTension = knob("PJ_BANJO_TENSION", 1);
      if (kTension > 0) {
        const double dia[5] = {0.24e-3, 0.25e-3, 0.33e-3, 0.28e-3, 0.25e-3};
        for (int i = 0; i < 5; ++i) {
          Str& st = strings[i];
          st.EA = kTension * 200e9 * M_PI * dia[i] * dia[i] / 4;
          st.after = 0.05;
          st.sinB = std::sin(12.5 * M_PI / 180);
          ModalSet::Def d = S_def(S, st.vib);
          tensionMod(d, st, st.L);
          S.setVib(st.vib, d);
        }
      }
      // The head (Mylar, 268 mm, 5.33 kN/m) at the bridge: its lowest mode
      // (290 Hz with the air, Q ~3: it radiates hard), the higher ones sharp
      // (Q 50..80; Stephey & Moore's list); the 2.2 g bridge on the head's
      // stiffness (~20 kN/m): the 500-800 Hz formant; the bridge hills (3, 5 kHz).
      // The bridge stands off-centre on the head (as the shamisen's koma, PJ_SHAMISEN_KOMA=8): it meets a heavier
      // effective mass (PJ_BANJO_HEAD, 8.0) than the centre's 8 g, so the open strings are not pulled 20-33 c flat.
      body({277.0f, 550.0f, 580.0f, 831.0f, 842.0f, 978.0f, 1084.0f, 1320.0f, 1549.0f, 1771.0f, 1991.0f, 600.0f, 3000.0f, 5000.0f},
           {0.0238267f, 0.2f, 0.189655f, 0.158845f, 0.15677f, 0.157464f, 0.142066f, 0.133333f, 0.113622f, 0.0993789f, 0.0883978f, 0.022f, 0.00366667f, 0.0022f},
           {0.008f * hm, 0.006f * hm, 0.006f * hm, 0.006f * hm, 0.006f * hm, 0.006f * hm, 0.006f * hm, 0.006f * hm, 0.006f * hm, 0.006f * hm, 0.006f * hm, 0.0022f * hm, 0.01f * hm, 0.01f * hm},
           {1.0f * hm, 0.9f * hm, 0.9f * hm, 0.8f * hm, 0.8f * hm, 0.8f * hm, 0.7f * hm, 0.7f * hm, 0.6f * hm, 0.6f * hm, 0.5f * hm, 0.5f * hm, 0.4f * hm, 0.3f * hm},
           {0.3f * hm, -0.4f * hm, 0.4f * hm, -0.4f * hm, 0.4f * hm, -0.3f * hm, 0.3f * hm, -0.3f * hm, 0.3f * hm, -0.2f * hm, 0.2f * hm, 0.1f * hm, -0.2f * hm, 0.2f * hm});
      gain = 1.0;
      break;
    }
    case kShamisen: {
      // research/sitar_shamisen.md. Silk, 0.80 m: 0.90 / 0.65 / 0.40 mm,
      // honchoshi C3 F3 C4 (~39, 35, 30 N); silk's losses (t60 ~3.5 s at
      // 131 Hz). The first string skips the nut and lies on the sawari, a
      // small ridge ~10 mm from it, just at the string's height: it buzzes.
      addString(hz(48), 0.80, 39, 3e-5, 48, 3.5, 2500, 0.08, 0.003);
      {
        ModalSet::Def d = S_def(S, 0);
        addContact(d, 0.80, 0.80 - 0.010, 0.002, -0.02e-3, 1.5e7);
        strings[0].contacts.push_back({0.80 - 0.010, 0.002, -0.02e-3, 1.5e7});
        S.setVib(0, d);
      }
      // Traditional shamisen tunings (PJ_SHAMISEN_TUNING: honchoshi [default C3-F3-C4], niagari [C3-G3-C4],
      // sansagari [C3-F3-Bb3], or auto by SongClock key in -play).
      int s2Midi = 53, s3Midi = 60;
      double s2T = 35, s2B = 3e-5, s3T = 30, s3B = 3e-5;
      if (const char* stune = std::getenv("PJ_SHAMISEN_TUNING"); stune && *stune) {
        bool niagari = std::strcmp(stune, "niagari") == 0;
        bool sansagari = std::strcmp(stune, "sansagari") == 0;
        const bool honchoshi = std::strcmp(stune, "honchoshi") == 0;
        const bool isAuto = std::strcmp(stune, "auto") == 0;
        if (!niagari && !sansagari && !honchoshi && !isAuto) {
          static std::mutex mu;
          static std::set<std::string> said;
          std::lock_guard<std::mutex> lock(mu);
          if (said.insert(stune).second)
            std::fprintf(stderr, "PJ_SHAMISEN_TUNING=%s unrecognized (expected honchoshi, niagari, sansagari, or auto): honchoshi used\n", stune);
        }
        if (isAuto) {
          const SongClock& clk = SongClock::get();
          if (clk.playing && clk.tonic >= 0) {
            if (clk.tonic == 10 || (clk.minor && clk.tonic == 5)) sansagari = true;
            else if (clk.tonic == 7 || (!clk.minor && clk.tonic == 0)) niagari = true;
          }
        }
        if (niagari) {
          s2Midi = 55;
          const double r2 = std::exp2(2.0 / 12.0);
          s2T *= r2 * r2;
          s2B /= r2 * r2;
        } else if (sansagari) {
          s3Midi = 58;
          const double r3 = std::exp2(-2.0 / 12.0);
          s3T *= r3 * r3;
          s3B /= r3 * r3;
        }
      }
      addString(hz(s2Midi), 0.80, s2T, s2B, 48, 3.2, 2500, 0.08, 0.003);
      addString(hz(s3Midi), 0.80, s3T, s3B, 48, 3.0, 2500, 0.08, 0.003);
      // The skin (Kokubun 2012): its first mode 151.7 Hz (Q ~50), the higher
      // ones a square membrane's; the frame 570, 631, 672 Hz; the whole
      // instrument 67.6, 85.4 Hz. The bridge (koma) is light on the skin.
      // The skin's modes as the koma feels them (PJ_SHAMISEN_KOMA, x their mass, x their radiation: the
      // skin's sound for a force at the koma the same): the koma stands near the skin's lower edge, where
      // each mode moves a fraction of its middle's swing, so it meets a heavier skin than the modes'
      // own masses. At 1 (as before 2026-12-11) the 151.7 Hz mode pulled the low string's fundamental
      // flat of its harmonics (C3 -79 c, D3 -150 c, against +5..+46) and its open strings held the
      // played string's old pitch under a wheel bend; at 8 C3's fundamental lies within 7 c of them.
      static const float q = float(knobFrom("PJ_SHAMISEN_KOMA", 8.0, 0, true, "a positive shamisen koma mass factor"));
      body({67.6f, 85.4f, 151.7f, 240, 303, 339, 387, 443, 570, 631, 672, 900},
           {0.5f, 0.4f, 0.72f, 0.4f, 0.3f, 0.28f, 0.25f, 0.22f, 0.1f, 0.1f, 0.1f, 0.08f},
           {0.2f, 0.2f, 0.006f * q, 0.006f * q, 0.006f * q, 0.007f * q, 0.007f * q, 0.008f * q, 0.03f, 0.03f, 0.03f, 0.01f},
           {0.2f, 0.2f, 1 * q, 0.9f * q, 0.9f * q, 0.8f * q, 0.8f * q, 0.7f * q, 0.5f, 0.5f, 0.5f, 0.6f},
           {0.1f, -0.1f, 0.3f * q, -0.4f * q, 0.4f * q, -0.3f * q, 0.3f * q, -0.3f * q, 0.2f, -0.2f, 0.2f, -0.2f});
      gain = 1.0;
      break;
    }
    case kKoto: {
      // Thirteen strings at ~147 N, 1.2 g/m (polyester; Chinen et al. 2011),
      // each as long as its pitch needs (0.2..1.3 m: the ji, the movable
      // bridges, set for hirajoshi on D: MIDI 50 55 57 58 62 63 67 69 70 74
      // 75 79 81). Plucked 3 cm from the fixed bridge (the tsume).
      const int tune[13] = {50, 55, 57, 58, 62, 63, 67, 69, 70, 74, 75, 79, 81};
      const double c = std::sqrt(147 / 1.2e-3);
      for (int t : tune) {
        const double L = c / (2 * hz(t));
        const int i = addString(hz(t), L, 147, 1e-4, 48, 4, 3000, std::min(0.25, 0.03 / L), 0.002);
        strings[i].openMidi = t;
        ModalSet::Def d = S_def(S, i);
        atFarEnd(d);
        S.setVib(i, d);
      }
      // The kiri body, 1.8 m (Coaldrake: the air mode 84 Hz, the top's 100 Hz,
      // a 50 Hz component; Ando's 132, 181, 211 Hz), Q ~30..40 (no measurement).
      // PJ_KOTO_LOW: the 50 and 84 Hz modes' radiation, x, the 100 Hz top's by its square root
      // (below the lowest string, they gave the pluck a boom: by ear, less of it).
      static const float kLow = float(knobFrom("PJ_KOTO_LOW", 0.35, 0, false, "a non-negative koto low-body radiation factor"));
      body({50.0f, 84.0f, 100.0f, 132.0f, 181.0f, 211.0f, 300.0f, 450.0f, 700.0f, 1100.0f}, {1.32f, 1.04762f, 0.88f, 0.666667f, 0.486188f, 0.417062f, 0.293333f, 0.195556f, 0.125714f, 0.08f},
           {1.8f, 1.2f, 1.2f, 1.0f, 0.9f, 0.9f, 0.75f, 0.75f, 0.6f, 0.6f}, {0.6f * kLow, 1.2f * kLow, std::sqrt(kLow), 0.9f, 0.9f, 0.8f, 0.7f, 0.6f, 0.5f, 0.4f},
           {0.2f, -0.2f, 0.4f, -0.3f, 0.3f, -0.4f, 0.3f, -0.3f, 0.2f, -0.2f});
      gain = 1.5;
      // (The tsume let go faster on harder strokes (PJ_KOTO_SLIP, kotoStroke): +2.7 LU at velocity
      // 96 (K-weighted, D3 E4 E5), all of it the brighter attack; held to the old loudness there.)
      if (knob("PJ_KOTO_SLIP", 0.125) > 0) gain *= std::pow(10.0, -2.7 / 20);
      break;
    }
    case kFiddle: {
      // research/kalimba_fiddle.md. G3 D4 A4 E5, 325 mm; mass per length
      // 2.8 / 1.29 / 0.72 / 0.41 g/m (steel strings, a fiddler's).
      const int tune[4] = {55, 62, 69, 76};
      const double mu[4] = {2.8e-3, 1.29e-3, 0.72e-3, 0.41e-3};
      // (The strings are bowed waveguides, not modes: a modal string's sharp
      // Helmholtz corner needs modes that turn too far in one sample for the
      // friction's solve; the waveguide keeps the corner.)
      for (int i = 0; i < 4; ++i) {
        Str st;
        st.f0 = hz(tune[i]);
        st.L = 0.325;
        st.mu = mu[i];
        st.T = mu[i] * 4 * 0.325 * 0.325 * st.f0 * st.f0;
        st.pluckAt = 0.08;
        st.vib = i;
        strings.push_back(st);
        bowed[i].f = bowed[i].fNow = st.f0;
      }
      // The body at the bridge (Woodhouse 2014's mobilities): A0 275 Hz Q 20
      // (0.02 m/s/N), CBR ~420, B1- 470, B1+ 540 (Q ~35, 0.13 m/s/N), more
      // above; the bridge on the top: the "bridge hill" ~2.5 kHz, Q 3.5.
      body({275, 420, 470, 540, 700, 1000, 1400, 2500, 4000}, {0.16f, 0.16f, 0.16f, 0.14f, 0.09f, 0.07f, 0.05f, 0.003f, 0.01f},
           {0.58f, 0.38f, 0.09f, 0.08f, 0.15f, 0.15f, 0.15f, 0.001f, 0.01f}, {1.5f, 0.5f, 1, 1, 0.8f, 0.8f, 0.8f, 0.6f, 0.5f},
           {0.2f, -0.4f, 0.4f, -0.3f, 0.3f, -0.3f, 0.2f, -0.2f, 0.2f});
      gain = 1.0;
      break;
    }
    case kKalimba: {
      // research/kalimba_fiddle.md: sixteen tines, retuned per key (a
      // chromatic kalimba). Spring steel over a bridge and a pressure bar:
      // the first overtone ~5.9 x the fundamental (Chapman: 5.3..6.8, below
      // the ideal cantilever's 6.27: the part behind the bridge), the next
      // ~16.5 x; the fundamental rings ~3.4 s, the overtones 0.1..0.4 s.
      // (PJ_KALIMBA_POOL: 24 tines before stealing, 16 before; avoids pitch-warped steals on busy runs.)
      static const int kKalimbaPool = knobInt("PJ_KALIMBA_POOL", 24, 1, ModalSet::kMaxVib);
      pool = kKalimbaPool;
      // (The pressure bar holds the tine: a small share of its root force
      // reaches the box.)
      static const float part[3] = {0.25f, 0.13f, 0.08f};
      static const float ratio[3] = {1, 5.9f, 16.5f};
      for (int i = 0; i < pool; ++i) {
        ModalSet::Def d;
        d.n = 3;
        d.modalMass = 2e-3f;
        d.split = 0.0005f;
        d.zShare = 0.2f;
        for (int k = 0; k < 3; ++k) {
          d.freq[k] = float(hz(60) * ratio[k]);
          d.t60[k] = k == 0 ? 3.4f : k == 1 ? 0.35f : 0.12f;
          d.exc[k] = float(cantileverShape(k + 1, 0.95, 1) / 2);
          d.rad[k] = 0.05f;
        }
        supportCoupling(d, part);
        S.setVib(i, d);
        Str st;
        st.vib = i;
        strings.push_back(st);
      }
      // The box: its air at ~400 Hz (a 30 mm hole), Q ~20; the board above.
      body({400, 900, 1500}, {0.11f, 0.06f, 0.04f}, {0.5f, 0.8f, 0.8f}, {1.5f, 0.6f, 0.4f}, {0.3f, -0.3f, 0.3f});
      gain = 1.0;
      // The machachara (Shona: bottle caps or shells loose on a wire over the board; rattle.h): the mbira's buzz,
      // heard on every note played over the board's lift-off, gone from a soft one and as a note decays
      // (PJ_MBIRA_BUZZ: how many rattles, 0: a kalimba's clean board). The board's acceleration a unit of the model's
      // signal gives: PJ_MBIRA_LIFT, the signal at which it reaches the rattles' mean preload (4.5 m/s^2); the
      // rattles' sound: PJ_MBIRA_RATTLE (a gain; 25: the halo ~22 dB under a mezzo-forte tine at the pluck, ~14 dB in
      // its ring, the shells' landings stopping as the board falls under their preload).
      {
        const bool isMbira = std::strcmp(inst_.name, "mbira") == 0;
        const int kN = knobInt("PJ_MBIRA_BUZZ", isMbira ? 8 : 0, 0, RattleBank::kMax);
        const double kLift = knobFrom("PJ_MBIRA_LIFT", 0.01, 0, true, "a positive mbira lift-off threshold");
        const double kOut = knob("PJ_MBIRA_RATTLE", 25);
        if (kN > 0) {
          rattle_ = std::make_unique<RattleBank>();
          rattle_->setup(fs_, streamSeed(Stream::kMbiraRattle, 0xffff), kN);
          rattleIn_ = 4.5 / kLift;
          rattleOut_ = kOut;
        }
        // Deze calabash gourd resonator (PJ_MBIRA_DEZE; default 1 on -inst mbira, 0 on chromatic kalimba)
        // and Shona Nyamaropa non-equal tuning + per-instrument spread drawn once from streamSeed
        // (PJ_MBIRA_NYAMAROPA; OrchestraReview World #7).
        if (knob("PJ_MBIRA_DEZE", isMbira ? 1 : 0) > 0) {
          auto mkPk = [this](int idx, double fc, double q, double gdb) {
            const double w = 2 * M_PI * fc / fs_, cw = std::cos(w), sw = std::sin(w), al = sw / (2 * q);
            const double A = fastPow(10.0, gdb / 40.0), a0 = 1 + al / A;
            dezeB_[idx][0] = (1 + al * A) / a0;
            dezeB_[idx][1] = -2 * cw / a0;
            dezeB_[idx][2] = (1 - al * A) / a0;
            dezeA_[idx][0] = -2 * cw / a0;
            dezeA_[idx][1] = (1 - al / A) / a0;
          };
          mkPk(0, 215.0, 2.6, 5.0);
          mkPk(1, 485.0, 3.2, 2.8);
          dezeOn_ = true;
        }
        if (knob("PJ_MBIRA_NYAMAROPA", isMbira ? 1 : 0) > 0) {
          static const double kNyamaropa[12] = {0, -14, -10, +18, -16, -8, -12, +4, -10, -14, +16, -18};
          const uint32_t seed = uint32_t(knobInt("PJ_MBIRA_SEED", 1, 0, 1000000000));
          Rng tr(streamSeed(Stream::kMbiraTuning, seed));
          for (int pc = 0; pc < 12; ++pc) mbiraCents_[pc] = kNyamaropa[pc] + 8.0 * tr.sym();
          hasMbiraTuning_ = true;
        }
      }
      break;
    }
    case kVibraphone: {
      // research/vibraphone.md: a one mallet maker M55, 37 bars F3-F6 of 2024
      // aluminium, 12.7 mm thick, 381 -> 175 mm long, arched underneath to
      // tune the overtones; a closed tube under each, tuned to the bar.
      // Each bar one vibrator (y only: the mallet strikes down), its modes:
      //   0-3 bending: 1 : 4 : 10 : ~18 low; the third tuned flatter (9.6)
      //       from D#4, only the fundamental tuned from G#5 (the arch does
      //       less on a short bar: towards the flat bar's 2.76 : 5.40 : 8.93);
      //   4   the first torsion (struck off the centre line): ~7 x at F3,
      //       ~2.7 x at F6; 5 the first lateral, ~12 x .. 4.7 x (barely struck);
      //   6   the air in the tube, 5 c under the bar (a closed quarter-wave
      //       tube: only its fundamental is near any of the bar's modes; Q
      //       ~89 at F3 .. ~12 at F6), coupled to bending 1 by a spring
      //       k = 2 w kappa, the low bars near critical coupling: the tube
      //       takes ~80 % of the fundamental's energy and radiates it (alone
      //       25 s at F3, with the tube open ~3.5 s).
      // The bars alone ring T60 ~ 25 s x (175 / f)^0.75.
      for (int i = 0; i < kVibBars; ++i) {
        const int midi = kVibLo + i;
        const double f = hz(midi), u = i / double(kVibBars - 1);  // 0 at F3, 1 at F6
        // (its place along the frame, -1 at F3's end .. 1 at F6's: the sides follow it)
        double px, py_;
        vibPlace(i, &px, &py_);
        {
          double x0, x1, yy;
          vibPlace(0, &x0, &yy);
          vibPlace(kVibBars - 1, &x1, &yy);
          px = (2 * px - (x0 + x1)) / (x1 - x0);
        }
        auto lerp = [](double a, double b, double t) { return a + (b - a) * std::clamp(t, 0.0, 1.0); };
        auto logl = [](double a, double b, double t) { return a * fastPow(b / a, std::clamp(t, 0.0, 1.0)); };
        double r[6];
        r[0] = 1;
        r[1] = midi <= 79 ? 4.0 : lerp(4.0, 3.1, (midi - 79) / 10.0);
        r[2] = midi <= 62 ? 10.0 : midi <= 67 ? 9.6 : lerp(9.6, 6.2, (midi - 67) / 22.0);
        r[3] = lerp(18.0, 10.0, u);
        r[4] = logl(7.0, 2.7, u);
        r[5] = logl(12.0, 4.7, u);
        // Struck between the centre and the edge: bending 2 (a node at the
        // centre) and the torsion come in part.
        static const float excDrawn[6] = {1.0f, 0.55f, 0.5f, 0.3f, 0.3f, 0.05f};
        // Each bar a dipole: its low modes radiate little (the tube does
        // that); higher, more.
        static const float radDrawn[6] = {0.12f, 0.45f, 0.5f, 0.4f, 0.15f, 0.08f};
        float exc[6], rad[6], sup[6];
        // The bar computed (PJ_VIB_COMPUTED, on since 2026-12-05, heard: "after was consistently better in all"; 0: drawn, as before): tools/vibbar.py, src/vibbar_data.h. Each
        // bar an arched Timoshenko beam, its arch tuned as the makers tune (1 : 4 : 10 to D4, 9.6 to G4, 4 to
        // G5, the fundamental alone above); its ratios (bending 2-4, torsion, lateral), its shapes at the stroke
        // (0.38 of the length from the end, 0.15 of the width off the centre line), its radiation (the two faces
        // of an unbaffled strip) and its cords' damping of each bending overtone (a dashpot at the
        // fundamental's nodes, F3's second mode at the design's 0.2 of the free bar's ring). The bar's own
        // radiation keeps the drawn second mode's level on the mean (PJ_VIB_CRAD x that), the fundamental's
        // thus 0.045 where it was drawn 0.12 (the tube's carries it, 6). The lateral mode, which a vertical
        // stroke hardly drives, keeps its drawn 0.05.
        static const bool kComputed = knob("PJ_VIB_COMPUTED", 1) > 0;
        static const double kCRad = [] {
          double m = 0;
          for (const vibbar::Bar& b : vibbar::kBars) m += b.rad[1];
          return knob("PJ_VIB_CRAD", 1.0) * 0.45 * vibbar::kN / m;
        }();
        const vibbar::Bar& vb = vibbar::kBars[i];
        for (int k = 0; k < 6; ++k) {
          exc[k] = kComputed && k < 5 ? vb.exc[k] : excDrawn[k];
          // (PJ_VIB_CBEND4, 1: the fourth bending mode's sound x this. Computed it radiates +24 dB over the
          // second per unit speed, above coincidence (~1 kHz on 12.7 mm aluminium); on the low bars, 17 x the
          // fundamental (F3: 3 kHz), it carries a hard stroke's loudness: F3 +17 dB from velocity 96 to 124,
          // its partial +11 dB over the fundamental at 127 (the fonts' -47..-65). Kept as approved; a trial.)
          static const double kBend4 = knob("PJ_VIB_CBEND4", 1.0);
          rad[k] = kComputed ? float(kCRad * vb.rad[k] * (k == 3 ? kBend4 : 1.0)) : radDrawn[k];
          sup[k] = kComputed ? vb.sup[k] : 1.0f;
          if (kComputed) r[k] = vb.r[k];
        }
        ModalSet::Def d;
        d.one = true;
        d.n = 7 + kVibHigh;
        d.modalMass = float(0.12 * fastPow(175 / f, 0.6));  // kg (a 0.5 kg bar at F3)
        // On the instrument the bar hangs on cords through holes at its
        // fundamental's nodes: the overtones' nodes lie elsewhere, so the cords
        // and their felts damp them (a free bar's overtones ring 6-10 s,
        // research 2.1; mounted, they fade while the tube carries the
        // fundamental on): their T60 x PJ_VIB_SUPPORT (0.2, a design value).
        // The bright start of a hard stroke that turns into the tone: "blium".
        static const double kSupport = knobFrom("PJ_VIB_SUPPORT", 0.2, 0, true, "a positive vibraphone support damping factor");
        for (int k = 0; k < 6; ++k) {
          const double fk = f * r[k];
          d.freq[k] = float(fk);
          // (computed: each bending overtone's own share at the cords, x PJ_VIB_SUPPORT / 0.2; the torsion and
          // lateral, which the cords on the centre line hardly hold, the design's)
          d.t60[k] = float(25 * std::pow(175 / fk, 0.75) * (k == 0 ? 1.0 : kComputed ? sup[k] * kSupport / 0.2 : kSupport));
          d.exc[k] = exc[k];
          d.rad[k] = rad[k];
          d.side[k] = float(0.3 * rad[k] * (k % 2 ? 1 : -1));
        }
        // (each tube cut by hand: 5 c flat on the mean, its own +-3 c, as the marimba's tubes are each
        // a little off; exactly -5 c on every key until 2026-12-03. PJ_VIB_TUBESPREAD 0: none)
        static const double kTubeSpread = knob("PJ_VIB_TUBESPREAD", 3);
        const double tubeC = -5 + kTubeSpread * Rng(streamSeed(Stream::kVibraphoneTube, uint32_t(i))).sym();
        const double fa = f * std::exp2(tubeC / 1200.0), Q = 89 * fastPow(f / 175, -0.963);
        d.freq[kVibAir] = float(fa);
        d.t60[kVibAir] = float(6.91 / (M_PI * fa / Q));
        d.exc[kVibAir] = 0;
        static const double kAirRad = knob("PJ_VIBAIR", 6);  // the tube's mouth: a monopole
        d.rad[kVibAir] = float(kAirRad);
        d.side[kVibAir] = float(kAirRad * 0.4 * -px);  // low bars left, high right (the player's view; left = out + side)
        for (int k = 0; k < 6; ++k) d.side[k] += float(rad[k] * 0.4 * -px);
        // The bar's dense high modes (bending beyond the fourth, torsion's
        // overtones), ~6-16 kHz: only a hard mallet's short contact reaches
        // them, and they die in a fraction of a second (radiation and the
        // metal's losses grow fast up there): the bright "bl" of a hard stroke
        // that turns at once into the ringing tone. Their decay is a design
        // value (no measurement found): PJ_VIB_HIGHT60 at 8 kHz, ~f^-0.5.
        static const double kHiT60 = knobFrom("PJ_VIB_HIGHT60", 0.15, 0, true, "a positive vibraphone high-mode T60 (s)"),
                            kHiExc = knob("PJ_VIB_HIGHEXC", 0.35);
        // (each a little off the 1.32 ladder, +-3 %, the bar's own draw; a sine of the index until 2026-12-03)
        Rng scatter(streamSeed(Stream::kVibraphoneScatter, uint32_t(i)));
        // (PJ_VIB_COMPUTED: the bar's own next eight modes, bending 5-8, torsion 2-3, lateral 2-3, their
        // shapes at the stroke and radiation computed, x PJ_VIB_CHIGH (0.35: the first 40 ms above 5 kHz as the
        // drawn ones gave on the mean of F3, C4, C5, C6, -35 dB); their decay still the design's)
        static const double kCHigh = knob("PJ_VIB_CHIGH", 0.35);
        int nModes = 7;
        for (int k = 0; k < kVibHigh; ++k) {
          const double fk = kComputed ? f * vb.hr[k] : f * r[3] * fastPow(1.32, k + 1) * (1 + 0.03 * scatter.sym());
          if (fk > 17000.0) continue;  // drop ultrasonic modes instead of piling degenerate oscillators at 17 kHz
          const int m = nModes++;
          d.freq[m] = float(fk);
          d.t60[m] = float(kHiT60 * std::sqrt(8000 / fk));
          d.exc[m] = kComputed ? float(kCHigh * vb.hexc[k]) : float(kHiExc * (k % 2 ? 0.7 : 1.0) / (1 + 0.15 * k));
          d.rad[m] = kComputed ? float(kCRad * vb.hrad[k]) : 0.5f;
          d.side[m] = float(d.rad[m] * 0.4 * -px * (k % 2 ? 1 : -1));
        }
        d.n = nModes;
        d.nl = 1;
        d.lin[0] = {0, kVibAir, float(7e3 * fastPow(f / 175, 1.739))};
        S.setVib(i, d);
        Str st;
        st.vib = i;
        st.f0 = f;
        strings.push_back(st);
      }
      gain = 1.0;
      break;
    }
    case kTinkle:
    case kAgogo:
    case kWoodblock:
    case kTaiko: {
      // (GM 113's bells: 24, PJ_TINKLE_POOL; 12 before. A handbell's hum rings 4.5 s: of 12, a run of
      // eight new keys a second gave the next one a bell 1.5 s from its stroke, still at about -20 dB,
      // whose ring then moved to the new pitch; of 24, 3 s on, ~-40 dB.)
      static const int kTinklePool = knobInt("PJ_TINKLE_POOL", 24, 1, ModalSet::kMaxVib);
      static const int kAgogoPool = knobInt("PJ_AGOGO_POOL", 16, 1, ModalSet::kMaxVib);
      static const int kBlockPool = knobInt("PJ_BLOCK_POOL", 16, 1, ModalSet::kMaxVib);
      static const int kTaikoPool = knobInt("PJ_TAIKO_POOL", 10, 1, ModalSet::kMaxVib);
      pool = type_ == kTaiko ? kTaikoPool : type_ == kTinkle ? kTinklePool : type_ == kAgogo ? kAgogoPool : kBlockPool;
      // (A mezzo-forte hit near a tenth of full scale.)
      gain = type_ == kTinkle ? 0.0008 : type_ == kAgogo ? 0.017 : type_ == kWoodblock ? 0.03 : 0.4;
      for (int i = 0; i < pool; ++i) {
        ModalSet::Def d;
        d.n = 1;
        d.freq[0] = 440;
        d.t60[0] = 0.1f;
        S.setVib(i, d);
        Str st;
        st.vib = i;
        strings.push_back(st);
      }
      break;
    }
    case kSteelpan: {
      // One note area per key (C4..F#6), all on one pan: they share its
      // skirt (a light body: the octave notes ring in sympathy). Each note's
      // modes 0, 1, 2 coupled as Monteil et al. measured (G3: alpha5..8 =
      // 0.24, 0.34, 0.88, 0.53 in mm and time x the fundamental): the octave
      // takes the energy within ~20 ms and gives it back, the steel pan's bloom.
      // (PJ_PAN_VOICE, 1: Trinidadian steel pan per-register 3rd partial — octave+fifth 3x on low
      // notes E3..E4 with x0*x1 <-> x2 quadratic coupling, double-octave 4x from F4 up — plus
      // velocity-compressing rubber-tip contact in noteOn. OrchestraReview World #11; 0: 4x everywhere.)
      static const bool kPanVoice = knob("PJ_PAN_VOICE", 1) > 0;
      const float kPan3Ratio[6] = {1, 2, 3, 4.8f, 5.85f, 7.7f};
      const float kPanLow3Ratio[6] = {1, 1.973f, 2.99f, 4.831f, 5.848f, 7.71f};
      const ModeList m{6, kPanRatio, kPanT60, kPanAmp, 1.0f, 440, 0.002f};
      const ModeList m3{6, kPan3Ratio, kPanT60, kPanAmp, 1.0f, 440, 0.002f};
      for (int k = 0; k < 31; ++k) {
        ModalSet::Def d;
        const bool third = kPanVoice && k < 5;  // C4..E4: 1 : 2 : 3
        const double f = hz(60 + k), w = 2 * M_PI * f;
        struckDef(d, third ? m3 : m, f, 0.015, streamSeed(Stream::kStruckTube, uint32_t(k)));
        // x0'' += -c5 x0 x1, x1'' += -c6 x0^2 - c7 x1 x2, x2'' += -c8 x1^2 (or x0 x1 <-> x2 for 3x).
        const double w2 = w * w * 1000;
        d.nq = 4;
        d.quad[0] = {0, 0, 1, float(0.24 * w2)};
        d.quad[1] = {1, 0, 0, float(0.34 * w2)};
        if (third) {
          d.quad[2] = {1, 0, 2, float(0.45 * w2)};
          d.quad[3] = {2, 0, 1, float(0.45 * w2)};
        } else {
          d.quad[2] = {1, 1, 2, float(0.88 * w2)};
          d.quad[3] = {2, 1, 1, float(0.53 * w2)};
        }
        static const float part[6] = {0.1f, 0.06f, 0.04f, 0.02f, 0.02f, 0.02f};
        supportCoupling(d, part);
        S.setVib(k, d);
        Str st;
        st.f0 = f;
        st.vib = k;
        strings.push_back(st);
      }
      // A steel band's lower pan plays what is under the tenor (the instrument's keys from E3: a
      // file's steel drums part that goes there): a double second's lowest notes, E3..B3, vibrators
      // 31..38. Its notes larger (a note's area ~ 1 / f on a tenor, Mayers' sizes: modal mass x
      // C4 / f), struck with a fatter, softer rubber tip (Kronman: big notes a soft stick, the
      // contact near the fundamental's period: noteOn). Its skirt answers 27-37 dB under a note,
      // the tenor's 19 (Rossing et al.): here the one skirt, each low note on it 12 dB less (x 0.25).
      // Its larger notes radiate more, and a band's lower pan is played to stand with the tenor: each
      // note's radiation x 1.62 (f / E3)^0.5 (PJ_PAN_LOWRAD, PJ_PAN_LOWTILT; fitted: in -play E3..B3
      // at -24.4..-24.6 dB at velocity 90, C4..D#4 at -24.4..-25.2; without it 4-6 dB under, falling).
      static const float kLowRad = float(knob("PJ_PAN_LOWRAD", 1.62)), kLowTilt = float(knob("PJ_PAN_LOWTILT", 0.5));
      const ModeList low{6, kPanVoice ? kPanLow3Ratio : kPanLowRatio, kPanLowT60, kPanAmp, 1.0f, 197.5f, 0.002f};
      for (int k = 0; k < 8; ++k) {
        ModalSet::Def d;
        const double f = hz(52 + k), w = 2 * M_PI * f;
        struckDef(d, low, f, 0.015 * hz(60) / f, streamSeed(Stream::kStruckTubeLow, uint32_t(k)));
        for (int m = 0; m < d.n; ++m) d.rad[m] *= kLowRad * float(std::pow(f / hz(52), kLowTilt));
        const double w2 = w * w * 1000;
        d.nq = 4;
        d.quad[0] = {0, 0, 1, float(0.24 * w2)};
        d.quad[1] = {1, 0, 0, float(0.34 * w2)};
        if (kPanVoice) {
          d.quad[2] = {1, 0, 2, float(0.45 * w2)};
          d.quad[3] = {2, 0, 1, float(0.45 * w2)};
        } else {
          d.quad[2] = {1, 1, 2, float(0.88 * w2)};
          d.quad[3] = {2, 1, 1, float(0.53 * w2)};
        }
        static const float part[6] = {0.025f, 0.015f, 0.01f, 0.005f, 0.005f, 0.005f};
        supportCoupling(d, part);
        S.setVib(31 + k, d);
        Str st;
        st.f0 = f;
        st.vib = 31 + k;
        strings.push_back(st);
      }
      // The skirt and the drum's shell, ~19 dB under a note.
      body({180, 330, 610}, {0.3f, 0.2f, 0.15f}, {2.0f, 2.0f, 2.0f}, {0.2f, 0.2f, 0.2f}, {0.2f, -0.2f, 0.2f});
      gain = 0.05;
      break;
    }
    case kRevCymbal: {
      // research/bells_blocks.md 4: a 16 in crash, rendered once and kept
      // backwards (the swell; as GM modules play it). Its modes are dense
      // (~14 Hz apart: 192 of them here, log-spread from its lowest, ~81 Hz,
      // to 14 kHz), the damping measured as xi = 8e-3 w^-0.4 (t60 18 s at
      // 100 Hz, 4.5 s at 1 kHz, 1.7 s at 5 kHz); struck by a stick for ~1 ms.
      ModalSet c(fs_);
      Rng r(streamSeed(Stream::kModalChurchBells));
      auto rnd = [&]() { return r.unit(); };
      const bool kCrash = knob("PJ_REVCYM_CRASH", 1) > 0;  // (the crash's layers, below: the bank not needed)
      for (int v = 0; v < 3 && !kCrash; ++v) {
        ModalSet::Def d;
        d.n = ModalSet::kModes;
        d.modalMass = 0.05f;
        d.zShare = 1;
        d.split = 0.002f;
        for (int k = 0; k < d.n; ++k) {
          const double f = 81 * fastPow(14000.0 / 81, (v + 3.0 * k + rnd()) / (3.0 * d.n));
          d.freq[k] = float(f);
          d.t60[k] = float(4.5 * fastPow(1000 / f, 0.6));
          const double size = rnd(), sign = rnd();  // (in this order: a product's is the compiler's)
          d.exc[k] = float(0.6 + 0.4 * size) * (sign < 0.5 ? -1 : 1);
          // (The energy moves up the modes in the first 100 ms of a real
          // crash; here the highs are struck and radiate the more.)
          d.rad[k] = float(fastPow(f / 1000, 0.8));
          d.side[k] = float(0.5 * d.rad[k] * (rnd() < 0.5 ? -1 : 1));
        }
        c.setVib(v, d);
      }
      const int n = int(3.0 * fs_);
      // Each swell lets go at its note-off over PJ_REVCYM_REL s to -60 dB (research/bells_blocks.md
      // 4.3: "releases quickly (~50-100 ms)"; 0: cut at once, as before).
      // (Read through a windowed sinc, PJ_REVCYM_SINC 1: 8 zero crossings a side, Blackman; 0: linear.)
      revSinc = knob("PJ_REVCYM_SINC", 1) > 0;
      if (revSinc) {
        revKern.resize(kRevW * kRevRes + 2);
        for (std::size_t k = 0; k < revKern.size(); ++k) {
          const double t = double(k) / kRevRes;
          const double sinc = t < 1e-9 ? 1.0 : std::sin(M_PI * t) / (M_PI * t);
          const double x = std::min(1.0, t / kRevW);
          revKern[k] = float(sinc * (0.42 + 0.5 * std::cos(M_PI * x) + 0.08 * std::cos(2 * M_PI * x)));
        }
      }
      const double rel = knob("PJ_REVCYM_REL", 0.08);
      revRel = rel > 0 ? std::exp(-6.91 / (rel * fs_)) : 0;
      if (kCrash) {
        // The kit's 16 in thin crash (src/cymbal.h, the cascade of a hard stroke in it), struck with
        // the shoulder on its edge as a drummer crashes it, at the cymbal player's stick speeds for
        // velocities 40, 88 and 127 (0.6, 2.5, 5.1 m/s: src/cymbal.cc stickSpeed); its two
        // microphones kept as mid and side. Each layer to the same rms over the 2.2 s a swell reads,
        // so velocity colours the swell (a harder stroke's shine) and the level stays velocity's own.
        revLayers = 3;
        // (the old bank's rms over the same 2.2 s, its peak at 0.3: PJ_REVCYM_RMS)
        const double kRms = knob("PJ_REVCYM_RMS", 0.01048);
        const double speeds[3] = {0.06 + 5.0 * std::pow(40 / 127.0, 1.9), 0.06 + 5.0 * std::pow(88 / 127.0, 1.9), 5.06};
        // (each layer on its own thread: ~0.9 s of work at construction, ~0.3 s waited)
        uint64_t keyHash = 0;
        const std::string path = revCymbalCache(fs_, &keyHash);
        const uint32_t rateHz = uint32_t(std::llround(fs_));
        if (!path.empty()) {
          if (FILE* f = std::fopen(path.c_str(), "rb")) {
            RevCacheHeader hdr{};
            bool ok = std::fread(&hdr, sizeof hdr, 1, f) == 1 &&
                      std::memcmp(hdr.magic, "PJRC0001", 8) == 0 &&
                      hdr.endianTag == 0x01020304u &&
                      hdr.layers == 3u &&
                      hdr.samples == uint32_t(n) &&
                      hdr.rateHz == rateHz &&
                      hdr.keyHash == keyHash;
            uint64_t ph = 14695981039346656037ULL;
            for (int l = 0; l < 3 && ok; ++l) {
              rev[l].resize(n);
              revSide[l].resize(n);
              ok = std::fread(rev[l].data(), sizeof(float), n, f) == size_t(n) &&
                   std::fread(revSide[l].data(), sizeof(float), n, f) == size_t(n);
              if (ok) {
                ph = fnv1a64(rev[l].data(), size_t(n) * sizeof(float), ph);
                ph = fnv1a64(revSide[l].data(), size_t(n) * sizeof(float), ph);
                for (int i = 0; i < n && ok; ++i)
                  ok = std::isfinite(rev[l][i]) && std::fabs(rev[l][i]) <= 10.0f &&
                       std::isfinite(revSide[l][i]) && std::fabs(revSide[l][i]) <= 10.0f;
              }
            }
            if (ok) ok = (ph == hdr.payloadHash) && (std::fgetc(f) == EOF);
            std::fclose(f);
            if (ok) {
              gain = 1.0;
              break;
            }
            static std::atomic<bool> refused{false};
            if (!refused.exchange(true))
              std::fprintf(stderr, "reverse-cymbal: the cache %s is damaged or another build's: rendered again\n", path.c_str());
          }
        }
        const CymbalSpec spec = cymbalSpec(2);
        // Pre-allocate before launching threads so workers cannot throw std::bad_alloc on resize.
        for (int l = 0; l < 3; ++l) {
          rev[l].assign(n, 0.0f);
          revSide[l].assign(n, 0.0f);
        }
        auto renderLayer = [&](int l) {
          // (the Cymbal's instance number seeds only its brush, unused here: the three strokes 200 + l,
          // apart from every other brush's: the kit's cymbals 31 .. 36, hi-hat 7, snare 1, 2, toms by key)
          Cymbal cy(fs_, spec, 200u + uint32_t(l));
          cy.stick(speeds[l], 0.9 * cy.plate().radius(), 2 * M_PI * 0.1, true);
          for (int i = 0; i < n; ++i) {
            rev[l][i] = cy.sample();
            revSide[l][i] = cy.side();
          }
          double e = 0;
          const int m = std::min(n, int(2.2 * fs_));
          for (int i = 0; i < m; ++i) e += double(rev[l][i]) * rev[l][i];
          const double rms = std::sqrt(e / m) + 1e-12;
          const float g = float(kRms / rms);
          for (int i = 0; i < n; ++i) rev[l][i] *= g, revSide[l][i] *= g;
        };
        std::thread th[3];
        std::exception_ptr workerErr[3];
        struct JoinGuard {
          std::thread* threads;
          ~JoinGuard() { for (int i = 0; i < 3; ++i) if (threads[i].joinable()) threads[i].join(); }
        } guard{th};
        for (int l = 0; l < 3; ++l) {
          try {
            th[l] = std::thread([&, l]() {
              try { renderLayer(l); }
              catch (...) { workerErr[l] = std::current_exception(); }
            });
          } catch (const std::system_error&) {
            renderLayer(l);  // fall back synchronously on calling thread under thread-limit pressure
          }
        }
        for (int l = 0; l < 3; ++l)
          if (th[l].joinable()) th[l].join();
        for (int l = 0; l < 3; ++l)
          if (workerErr[l]) std::rethrow_exception(workerErr[l]);
        if (!path.empty()) {
          static std::atomic<unsigned> revTmpSeq{0};
          const std::string tmp = path + ".tmp" + std::to_string(getpid()) + "." +
                                  std::to_string(revTmpSeq.fetch_add(1, std::memory_order_relaxed));
          uint64_t ph = 14695981039346656037ULL;
          for (int l = 0; l < 3; ++l) {
            ph = fnv1a64(rev[l].data(), size_t(n) * sizeof(float), ph);
            ph = fnv1a64(revSide[l].data(), size_t(n) * sizeof(float), ph);
          }
          RevCacheHeader hdr{};
          std::memcpy(hdr.magic, "PJRC0001", 8);
          hdr.endianTag = 0x01020304u;
          hdr.layers = 3u;
          hdr.samples = uint32_t(n);
          hdr.rateHz = rateHz;
          hdr.keyHash = keyHash;
          hdr.payloadHash = ph;
          bool saved = false;
          if (FILE* f = std::fopen(tmp.c_str(), "wb")) {
            bool ok = std::fwrite(&hdr, sizeof hdr, 1, f) == 1;
            for (int l = 0; l < 3 && ok; ++l)
              ok = std::fwrite(rev[l].data(), sizeof(float), n, f) == size_t(n) &&
                   std::fwrite(revSide[l].data(), sizeof(float), n, f) == size_t(n);
            ok = std::fclose(f) == 0 && ok;
            if (ok && std::rename(tmp.c_str(), path.c_str()) == 0) saved = true;
            else std::remove(tmp.c_str());
          }
          if (!saved) {
            static std::atomic<bool> warned{false};
            if (!warned.exchange(true))
              std::fprintf(stderr, "reverse-cymbal: failed to save cache %s (continuing without disk cache)\n", path.c_str());
          }
        }
        gain = 1.0;
        break;
      }
      for (int v = 0; v < 3; ++v) c.strike(v, 0.05, 4, 2e9, 1.5);
      rev[0].resize(n);
      revSide[0].resize(n);
      double peak = 1e-9;
      for (int i = 0; i < n; ++i) {
        rev[0][i] = c.sample();
        revSide[0][i] = c.side();
        peak = std::max(peak, double(std::fabs(rev[0][i])));
      }
      for (float& x : rev[0]) x = float(x / peak * 0.3);
      for (float& x : revSide[0]) x = float(x / peak * 0.3);
      if (knob("PJ_REVCYM_PRINTRMS", 0) > 0) {
        double e = 0;
        const int m = int(2.2 * fs_);
        for (int i = 0; i < m; ++i) e += double(rev[0][i]) * rev[0][i];
        std::fprintf(stderr, "reverse cymbal: old bank rms over 2.2 s %.5f\n", std::sqrt(e / m));
      }
      gain = 1.0;
      break;
    }
    default:
      break;  // (the sound effects: sfx.cc)
  }
}

ModalPlayer::ModalPlayer(ModalModel& m) : Performer(m), m_(m), s_(m.set()) {
  std::fill(keyOf_, keyOf_ + ModalSet::kMaxVib, -1);
  std::fill(tunedTo_, tunedTo_ + ModalSet::kMaxVib, -1);
  std::fill(vibOf_, vibOf_ + 128, -1);
  std::fill(sinceOn_, sinceOn_ + ModalSet::kMaxVib, 1e9);
  if (m_.type() == ModalModel::kKoto)
    for (int i = 0; i < 13; ++i) kotoOpen_[i] = m_.strings[i].openMidi;
}

double ModalPlayer::bendCents() const {
  if (m_.type() == ModalModel::kSitar) return 500;
  if (m_.type() == ModalModel::kKoto && knob("PJ_KOTO_WHEEL_HOLD", 1) > 0) return 200;
  if ((m_.type() == ModalModel::kShamisen || m_.type() == ModalModel::kBanjo) && knob("PJ_MODAL_WHEEL200", 1) > 0)
    return 200;
  return 100;
}

double ModalPlayer::wheelHoldCents() const {
  const double safeRoll = std::isfinite(roll_) ? roll_ : 0.0;
  const ModalModel::Type t = m_.type();
  if (t == ModalModel::kSitar) return 500.0 * std::max(0.0, safeRoll);
  if (t == ModalModel::kKoto) {
    static const bool kWheelHold = knob("PJ_KOTO_WHEEL_HOLD", 1) > 0;
    return kWheelHold ? 200.0 * safeRoll : 0.0;
  }
  if (t == ModalModel::kBanjo || t == ModalModel::kShamisen) {
    static const bool kWheel200 = knob("PJ_MODAL_WHEEL200", 1) > 0;
    return kWheel200 ? 200.0 * safeRoll : 0.0;
  }
  return 0.0;
}

void ModalPlayer::setKotoPlan(const KotoPlan& plan) {
  kotoPlan_ = plan.steps;
  for (auto& s : kotoPlan_)  // (MIDI keys: the tuner counts them by pitch class)
    for (int& o : s.open) o = std::clamp(o, 0, 127);
  kotoStrokes_ = plan.strokes;
  kotoAt_ = kotoStrokeAt_ = 0;
}

// The finger for a key at `now`: the part's fingering (kotoplan.h), the stroke at this key nearest
// in time within 40 ms; live (or none found), the thumb, the index pulling through a fast run up,
// thumb and index in turn on a repeated key.
int ModalPlayer::kotoFingerFor(int midi, double now) {
  int f = -1;
  if (!kotoStrokes_.empty()) {
    if (kotoStrokeAt_ >= kotoStrokes_.size() ||
        (kotoStrokeAt_ > 0 && kotoStrokes_[kotoStrokeAt_ - 1].t >= now - 0.04)) {
      auto it = std::lower_bound(kotoStrokes_.begin(), kotoStrokes_.end(), now - 0.04,
                                 [](const KotoStroke& s, double t) { return s.t < t; });
      kotoStrokeAt_ = size_t(it - kotoStrokes_.begin());
    }
    while (kotoStrokeAt_ < kotoStrokes_.size() && kotoStrokes_[kotoStrokeAt_].t < now - 0.04) ++kotoStrokeAt_;
    double bd = 1e9;
    for (size_t i = kotoStrokeAt_; i < kotoStrokes_.size() && kotoStrokes_[i].t <= now + 0.04; ++i) {
      if (kotoStrokes_[i].key != midi) continue;
      const double d = std::fabs(kotoStrokes_[i].t - now);
      if (d < bd) { bd = d; f = kotoStrokes_[i].finger; }
    }
  }
  if (f < 0) {
    const double ioi = now - kotoLastT_;
    if (midi == kotoLastKey_ && ioi >= 0 && ioi < 0.3) f = kotoLastFinger_ == kKotoThumb ? kKotoIndex : kKotoThumb;
    else if (ioi >= 0 && ioi < 0.12 && midi > kotoLastKey_) f = kKotoIndex;
    else f = kKotoThumb;
  }
  kotoLastT_ = now;
  kotoLastKey_ = midi;
  kotoLastFinger_ = f;
  return f;
}

// The kalimba's thumbnail leaves the tine smoothly (PJ_KALIMBA_SMOOTH, 1): the release an erfc
// (ModalSet::smoothRelease), not a line, whose sinc nulls at 1/slip fell on the short tines' first
// overtone (5.9 x: 6.2-7.8 kHz from C6 up, against 1/slip = 3.7-6.7 kHz) at every velocity: above C6
// a hard pluck was no brighter than a soft one (the attack's centre 127/40 1.00-1.07, the middle
// 1.3-1.9). 0: the line, as before 2026-12-05.
static bool kalimbaSmooth() {
  static const bool k = knob("PJ_KALIMBA_SMOOTH", 1) > 0;
  return k;
}

// A pick's let-go (a tsume, a metal fingerpick, a mizrab, a bachi): the string slides off the edge as
// fast as the hand moves on, the slip's time ~ the edge's width over the pick's speed, the speed ~ the
// stroke's velocity (amp^(1/1.6), the director's line in it). The slip's share of its time at velocity 96
// under the default line (amp 0.36), 0.5 .. 4. A linear system's colour else the same at every velocity.
static double pluckSlip(double amp) {
  static const double kRef = std::pow(std::pow(96 / 127.0, 1.6) * 0.7, 1 / 1.6);
  return std::clamp(kRef / std::pow(std::max(amp, 1e-4), 1 / 1.6), 0.5, 4.0);
}

// A stroke (research/koto_expressive.md 4): where each finger meets string si, with what, which way,
// and how fast it lets go. Distances from the fixed bridge, as players place the hand there: the
// thumb's tsume furthest (4 cm), the index's 3, the middle's nearest (2.2: the brightest, the
// thinnest); the ivory corner ~3 mm wide. The index and middle pull the string toward the player,
// pressing into it as they go (steeper toward the board: 0.75, 0.8 rad from it); the thumb pushes
// it away, the other way along the board, a little flatter (0.69 rad: 8 % under the index's; the
// strokes either way sound nearly alike, by the owner's ear, 2026-11-27; it was 0.45, too
// different). The left hand's bare finger, 10 cm in, 15 mm of flesh (the high partials
// smoothed away), slower on and off the string, softer. Each stroke rests on the next string the
// way it moves (the thumb's the lower, away; the others' the higher), taking from it, if it rang
// with its key let go, as a re-pluck takes. PJ_KOTO_FINGERS=0: one stroke for all (the index's place, as before).
void ModalPlayer::kotoStroke(int si, int vib, int finger, double amp, int key) {
  ++kotoStruck_, kotoStruckOn_ = si, kotoStruckBy_ = finger;  // (-out_mp4)
  static const bool kOn = knob("PJ_KOTO_FINGERS", 1) != 0;
  static const double kRest = std::clamp(knob("PJ_KOTO_REST", 0.6), 0.0, 1.0), kRepluck = std::clamp(knob("PJ_KOTO_REPLUCK", 0.6), 0.0, 1.0);
  struct F { double x, w, angle, rise, hold, slip, force; };
  static const F kF[4] = {{0.040, 0.003, M_PI - 0.69, 0.002, 0.001, 0.0003, 0.9},
                          {0.030, 0.003, 0.75, 0.002, 0.001, 0.0003, 1.0},
                          {0.022, 0.003, 0.80, 0.002, 0.001, 0.0003, 1.05},
                          {0.100, 0.015, 0.50, 0.004, 0.002, 0.0025, 0.75}};
  const F& f = kOn ? kF[std::clamp(finger, 0, 3)] : F{0.03, 0, 0.6, 0.002, 0.001, 0.0003, 1.0};
  const ModalSet::Def& d = s_.def(vib);
  // (the contact's width, a raised cosine: each mode by its shape averaged under it)
  auto shape = [&](int s, int n, float* exc) {
    const double L = std::sqrt(147 / 1.2e-3) / (2 * hz(kotoOpen_[s]));
    const double x = std::min(f.x, 0.25 * L);
    constexpr int kPts = 7;
    std::fill(exc, exc + ModalSet::kModes, 0.0f);
    for (int k = 1; k <= n; ++k) {
      double sh = 0, gs = 0;
      for (int j = 0; j < kPts; ++j) {
        const double u = 2.0 * j / (kPts - 1) - 1, g = 0.5 * (1 + std::cos(M_PI * u * 0.999));
        sh += g * stringShape(k, std::max(1e-4, x + 0.5 * f.w * u), L);
        gs += g;
      }
      exc[k - 1] = float(sh / gs);
    }
  };
  float exc[ModalSet::kModes];
  shape(si, d.n, exc);
  s_.setExcitation(vib, exc);
  // (A string still ringing: the tsume stops part of what swings into it, by where it
  // meets the string and each partial's phase then (ModalSet::pluck). PJ_KOTO_REPLUCK: the
  // energy taken from a partial that swings fully there, 0.6 (-4 dB) by the owner's ear,
  // 2026-11-26; 0: the new pluck only added to the old ring, as before.)
  // (The let-go, faster on a harder stroke (pluckSlip). PJ_KOTO_SLIP: the tsume's slip at velocity 96, ms
  // (0.125: hard ivory; velocity 127 ~0.095, 40 ~0.3; the left hand's flesh by the same ratio); 0: 0.3 ms
  // at every velocity, as before 2026-12-05 (the attack 7-17 dB short of the fonts above 6 kHz, its colour
  // the same at every velocity).)
  static const double kSlip = knob("PJ_KOTO_SLIP", 0.125);
  const double slip = kSlip > 0 ? f.slip * (kSlip / 0.3) * pluckSlip(amp) : f.slip;
  s_.pluck(vib, 6.25 * amp * f.force, f.rise, f.hold, slip, f.angle, kRepluck);
  // The rest stroke.
  if (!kOn || kRest <= 0) return;
  const int rs = finger == kKotoThumb ? si - 1 : finger == kKotoLeft ? -1 : si + 1;
  if (rs < 0 || rs >= 13) return;
  const int rv = m_.strings[rs].vib;
  const int rk = keyOf_[rv];
  if (rk == key || (rk >= 0 && held_[rk]) || sinceOn_[rv] < 0.03 || s_.energy(rv) < 1e-12) return;
  // (as the piano's hammer and the re-pluck: the partials that swing where the tsume lands lose
  // the most, (1 - PJ_KOTO_REST) ^ |the shape there| of their energy left; those with a node there
  // ring on)
  shape(rs, s_.def(rv).n, exc);
  s_.setExcitation(rv, exc);
  s_.touch(rv, kRest, f.rise + f.hold + slip);
}

// The band's pull on a koto note (research/koto_expressive.md 2): string si sounding `key`, its
// partials as its stiffness has them at the ji's place; the others' notes and its own ringing
// strings heard (the order of hearing: src/band.h). fileKey: the key as the file has it (the
// registry's name for the note).
double ModalPlayer::kotoPull(int si, int key, int fileKey, double* weight, bool hearOwn) const {
  *weight = 0;
  if (!band_) return 0;
  const ModalModel::Str& st = m_.strings[si];
  const double fOpen = st.fStop > 0 ? st.fStop : st.f0;
  const double B = st.B * (fOpen / st.f0) * (fOpen / st.f0);
  const double f0 = hz(key);
  double pl[16], pw[16], pk[16];
  int np = 0;
  for (int k = 1; k <= 16 && k * f0 < 5000; ++k) {
    pl[np] = std::log2(k * std::sqrt(1 + B * k * k));
    pw[np] = bandPartial(kBandPluck, f0, k);
    pk[np] = k;
    ++np;
  }
  BandListener me;
  me.self = self_;
  me.f0 = f0;
  me.pl = pl;
  me.pw = pw;
  me.pk = pk;
  me.np = np;
  me.hearOwn = hearOwn;
  if (const BandNote* own = band_->find(self_, fileKey)) {
    me.at = own->at;
    me.pitch = own->pitch;
  } else {
    me.at = band_->now();
    me.pitch = fileKey;
  }
  return bandPull(*band_, me, weight);
}

// The tuner (research/koto_expressive.md 2): the ji placed before playing, string against string,
// each by the clearest beat it makes with a string already tuned: the pair of partials, k and k'
// of the two strings, that coincide in the lowest order (an octave's 2:1 before a fifth's 3:2 before
// a fourth's 4:3), the stiffer short strings' partials sharp of k f0 as the strings have them (so a
// high octave comes out stretched). Coincidences above PJ_KOTO_TUNE_ORDER (4: Ando's players tune by
// octaves, fifths and fourths) beat too fast and faint to tune by: a third is not tuned pure. A
// string none of the tuned reach so is set "by musical sense" (Ando): a semitone above a tuned
// string PJ_KOTO_SEMI c (90, the narrow semitone Ando measured), or below one by as much; else at
// its tempered pitch against its nearest. Strings whose ji did not move keep their tuning; a koto
// fresh begins at the pitch class most of its strings have, the whole then centred on the band's
// pitch.
void ModalPlayer::kotoTune(const int open[13]) {
  static const int kOrder = int(std::clamp(knob("PJ_KOTO_TUNE_ORDER", 4), 1.0, 8.0));
  static const double kSemi = knob("PJ_KOTO_SEMI", 90);
  bool tuned[13];
  int nt = 0;
  for (int i = 0; i < 13; ++i) nt += tuned[i] = kotoTunedFor_[i] == open[i];
  // (a partial of string i, c above its fundamental: its stiffness at this length)
  auto partial = [&](int i, int k) {
    const ModalModel::Str& st = m_.strings[i];
    const double r = hz(open[i]) / st.f0, B = st.B * r * r;
    return 1200 * std::log2(k * std::sqrt(1 + B * k * k));
  };
  auto set = [&](int i, double c) {
    kotoJi_[i] = std::clamp(c, -30.0, 30.0);
    kotoTunedFor_[i] = open[i];
    tuned[i] = true;
    ++nt;
  };
  const bool fresh = nt == 0;
  if (fresh) {
    int count[12] = {}, ref = 0;
    for (int i = 0; i < 13; ++i) ++count[open[i] % 12];
    for (int i = 0; i < 13; ++i)
      if (count[open[i] % 12] > count[open[ref] % 12]) ref = i;
    set(ref, 0);
  }
  static const bool kLog = knob("PJ_KOTO_LOG", 0) > 0;
  while (nt < 13) {
    int bi = -1, bj = -1, bk = 0, bl = 0;
    double bw = 0;
    for (int i = 0; i < 13; ++i) {
      if (tuned[i]) continue;
      for (int j = 0; j < 13; ++j) {
        if (!tuned[j]) continue;
        const double d = 100.0 * (open[i] - open[j]);
        for (int k = 1; k <= kOrder; ++k)
          for (int l = 1; l <= kOrder; ++l) {
            if (std::gcd(k, l) != 1) continue;
            // (partial k of i on partial l of j: i's fundamental l/k of j's, near enough the tempered)
            if (std::fabs(d - 1200 * std::log2(double(l) / k)) > 30) continue;
            const int q = std::max(k, l);
            const double w = 1.0 / (q * q * q) - 1e-6 * std::fabs(d);
            if (w > bw) { bw = w; bi = i; bj = j; bk = k; bl = l; }
          }
      }
    }
    if (bi >= 0) {
      set(bi, 100.0 * open[bj] + kotoJi_[bj] + partial(bj, bl) - partial(bi, bk) - 100.0 * open[bi]);
      if (kLog)
        std::fprintf(stderr, "koto tune: string %d (%d) %d:%d on string %d (%d): %+.1f c\n", bi + 1, open[bi], bl, bk,
                     bj + 1, open[bj], kotoJi_[bi]);
      continue;
    }
    // (none within reach of a clear beat: by musical sense)
    int si = -1, sj = -1;
    double c = 0;
    for (int i = 0; i < 13 && si < 0; ++i)
      for (int j = 0; j < 13 && si < 0; ++j)
        if (!tuned[i] && tuned[j] && open[i] - open[j] == 1) si = i, sj = j, c = kotoJi_[j] + kSemi - 100;
    for (int i = 0; i < 13 && si < 0; ++i)
      for (int j = 0; j < 13 && si < 0; ++j)
        if (!tuned[i] && tuned[j] && open[j] - open[i] == 1) si = i, sj = j, c = kotoJi_[j] - (kSemi - 100);
    if (si < 0)
      for (int i = 0; i < 13; ++i) {
        if (tuned[i]) continue;
        int near = -1;
        for (int j = 0; j < 13; ++j)
          if (tuned[j] && (near < 0 || std::abs(open[j] - open[i]) < std::abs(open[near] - open[i]))) near = j;
        si = i, sj = near, c = kotoJi_[near];
        break;
      }
    set(si, c);
    if (kLog)
      std::fprintf(stderr, "koto tune: string %d (%d) by sense from string %d (%d): %+.1f c\n", si + 1, open[si], sj + 1,
                   open[sj], kotoJi_[si]);
  }
  // (fresh, the whole set to the band's pitch: the chain of pure fifths climbs, 13 c by the fifth
  // fifth; the koto tunes its reference so its strings lie about the band's, not one end on it)
  if (fresh) {
    double mean = 0;
    for (int i = 0; i < 13; ++i) mean += kotoJi_[i] / 13;
    for (int i = 0; i < 13; ++i) kotoJi_[i] -= mean;
  }
}

// A koto note (research/koto_expressive.md 3, 6): the string whose ji has it open, or one or two
// semitones below it (pressed behind the ji); the ji where the plan has it by now; the pluck tuned
// by ear; the press made before the pluck when the left hand had the time; the pressing finger
// taking from each partial by how much it swings where the finger is.
void ModalPlayer::kotoNote(int midi, double amp, int& vib) {
  // PJ_KOTO_JI: tuned by ear (1) or equal-tempered (0; the press's lean stays: PJ_KOTO_LEAN=0 too for none); PJ_KOTO_JI_LIM: how far (c) a ji is
  // nudged, and a press deepened or eased; PJ_KOTO_LEAN: the players' lean (a semitone's press a
  // little over, a whole tone's under: +4, -6 c, x this); PJ_KOTO_PRESS_EARLY: how long (s) the left
  // hand needs to press before the pluck (else it is late, the pitch scooped); PJ_KOTO_PRESS_DAMP:
  // the pressing finger's loss (1/s) on a partial swinging fully there, at a whole tone's press;
  // PJ_KOTO_PRESS_AT: where it presses, m behind the ji.
  static const double kJi = knob("PJ_KOTO_JI", 1), kLimOpen = std::max(0.0, knob("PJ_KOTO_JI_LIM", 12)), kLean = knob("PJ_KOTO_LEAN", 1),
                      kEarly = knob("PJ_KOTO_PRESS_EARLY", 0.1), kPressDamp = knob("PJ_KOTO_PRESS_DAMP", 4),
                      kPressAt = knob("PJ_KOTO_PRESS_AT", 0.12);
  constexpr double kHalf = 0.0005;  // (the band's pull followed as w / (w + kHalf), as the fretless's)
  const SongClock& clk = SongClock::get();
  const double now = clk.playing ? clk.now : clock_;
  const int key = kotoFold(midi);
  // The left hand's inflection the part's plan read for this key (kotoplan.cc, PJ_KOTO_INFLECT): the string the
  // last key sounds, still ringing, pressed up to it (ato-oshi: the press over PJ_KOTO_ATO_S, 0.15 s, the players'
  // lean in it) or let down to it (oshi-hanashi: over PJ_KOTO_HANASHI_S, 0.12 s, "smoothly"), no pluck.
  // (the last key's string: its key held, or let go at this moment, as a file's legato notes meet)
  int pv = kotoLastKey_ >= 0 ? vibOf_[kotoLastKey_] : -1;
  if (pv < 0 && kotoLastKey_ >= 0)
    for (int i = 0; i < 13; ++i)
      if (lastKey_[i] == kotoLastKey_ && keyOf_[i] < 0 && sinceOn_[i] < 0.65 && (pv < 0 || sinceOn_[i] < sinceOn_[pv])) pv = i;
  if (!kotoStrokes_.empty() && pv >= 0) {
    if (kotoStrokeAt_ >= kotoStrokes_.size() ||
        (kotoStrokeAt_ > 0 && kotoStrokes_[kotoStrokeAt_ - 1].t >= now - 0.04)) {
      auto it = std::lower_bound(kotoStrokes_.begin(), kotoStrokes_.end(), now - 0.04,
                                 [](const KotoStroke& s, double t) { return s.t < t; });
      kotoStrokeAt_ = size_t(it - kotoStrokes_.begin());
    }
    while (kotoStrokeAt_ < kotoStrokes_.size() && kotoStrokes_[kotoStrokeAt_].t < now - 0.04) ++kotoStrokeAt_;
    int how = kKotoPluck;
    double bd = 1e9;  // (the first of two as near, as kotoFingerFor)
    for (size_t i = kotoStrokeAt_; i < kotoStrokes_.size() && kotoStrokes_[i].t <= now + 0.04; ++i)
      if (kotoStrokes_[i].key == midi && std::fabs(kotoStrokes_[i].t - now) < bd) {
        bd = std::fabs(kotoStrokes_[i].t - now);
        how = kotoStrokes_[i].how;
      }
    const int si = pv;
    const int press = key - kotoOpen_[si];
    if (how != kKotoPluck && (keyOf_[pv] == kotoLastKey_ || keyOf_[pv] < 0) && s_.energy(pv) > 1e-12 && press >= 0 &&
        press <= 2 && (how == kKotoAtoOshi ? press > 0 : true)) {
      static const double kAto = knob("PJ_KOTO_ATO_S", 0.15), kHanashi = knob("PJ_KOTO_HANASHI_S", 0.12),
                          kLean = knob("PJ_KOTO_LEAN", 1), kPressDamp = knob("PJ_KOTO_PRESS_DAMP", 4),
                          kPressAt = knob("PJ_KOTO_PRESS_AT", 0.12);
      const double cents = press == 0 ? kotoJi_[si] : press == 1 ? 4 * kLean : -6 * kLean;
      const double ratio = hz(key) * std::exp2(cents / 1200) / hz(kotoOpen_[si]);
      const double wCents = wheelHoldCents();
      const double dur = how == kKotoAtoOshi ? kAto : kHanashi;
      s_.retune(pv, ratio * std::exp2(wCents / 1200.0), dur);
      kotoRatio_[pv] = ratio;
      kotoCents_[midi] = cents;
      lastCents_[pv] = wCents;
      glideUntil_[pv] = clock_ + dur;
      // (the pressing finger's loss, as kotoNote's below: by the press now)
      if (press > 0 && kPressDamp > 0) {
        const ModalSet::Def& d = s_.def(pv);
        const double Ls = std::sqrt(147 / 1.2e-3) / (2 * hz(kotoOpen_[si]));
        const double force = (ratio * ratio - 1) / (std::exp2(4.0 / 12) - 1);
        float rate[ModalSet::kModes] = {};
        for (int k = 0; k < d.n; ++k) {
          const double sh = std::sin(M_PI * (k + 1) * kPressAt / Ls);
          rate[k] = float(kPressDamp * force * sh * sh);
        }
        s_.dampModes(pv, rate);
      } else {
        s_.dampModes(pv, nullptr);
      }
      static const bool kLogI = knob("PJ_KOTO_LOG", 0) > 0;
      if (kLogI)
        say(stderr, "koto: key %d on string %d (open %d) %s, press %d: %+.1f c\n", midi, si + 1, kotoOpen_[si],
            how == kKotoAtoOshi ? "pressed up after the pluck" : "the press let down", press, cents);
      if (vibOf_[kotoLastKey_] == pv) vibOf_[kotoLastKey_] = -1;
      if (press > 0) pressAt_ = now;
      kotoLastT_ = now;
      kotoLastKey_ = midi;
      vib = pv;
      return;
    }
  }
  int open[13];
  std::copy(kotoOpen_, kotoOpen_ + 13, open);
  if (!kotoPlan_.empty()) {
    if (kotoAt_ >= kotoPlan_.size() || (kotoAt_ > 0 && now + 0.02 < kotoPlan_[kotoAt_].t)) kotoAt_ = 0;
    while (kotoAt_ + 1 < kotoPlan_.size() && kotoPlan_[kotoAt_ + 1].t <= now + 0.02) ++kotoAt_;
    std::copy(kotoPlan_[kotoAt_].open, kotoPlan_[kotoAt_].open + 13, open);
  }
  // The string: open the best, a semitone's press, then a whole tone's; a string still sounding
  // another held key only if there is no other.
  int best = -1;
  double bc = 1e9;
  for (int i = 0; i < 13; ++i) {
    const int d = key - open[i];
    if (d < 0 || d > 2) continue;
    double c = d == 0 ? 0 : d == 1 ? 1 : 2.5;
    const int kv = m_.strings[i].vib;
    if (keyOf_[kv] >= 0 && keyOf_[kv] != midi && held_[keyOf_[kv]]) c += 5;
    if (c < bc) { bc = c; best = i; }
  }
  if (best < 0) {  // nothing within reach: the nearest string's ji moved to it
    for (int i = 0; i < 13; ++i) {
      const int kv = m_.strings[i].vib;
      const bool busy = keyOf_[kv] >= 0 && keyOf_[kv] != midi && held_[keyOf_[kv]];  // (as above: only if there is no other)
      const double c = std::abs(key - open[i]) + (busy ? 1000 : 0);
      if (c < bc) { bc = c; best = i; }
    }
    open[best] = key;
  }
  vib = m_.strings[best].vib;
  if (keyOf_[vib] >= 0 && keyOf_[vib] != midi) vibOf_[keyOf_[vib]] = -1;
  s_.damp(vib, 0);
  // (its ji where it is to be: the string made again at that length, the tension the same)
  if (kotoOpen_[best] != open[best]) {
    m_.stopString(best, hz(open[best]));
    kotoOpen_[best] = open[best];
  }
  if (kJi > 0 && !tunedToMaqam() && !std::equal(open, open + 13, kotoTunedFor_)) kotoTune(open);
  const int press = key - open[best];
  // An open string as the tuner left it (kotoTune: by fifths, fourths and octaves); nudged half way
  // only when the rest of the band disagrees by more than 6 c (as experts correct a fifth in
  // performance; its own strings not heard there: the tuning is theirs already. Tuned at its
  // first pluck by whatever then rang, a third against a ringing string came out just, -14 c, not
  // the koto's). A press is set anew each time, by ear against all that sounds, its own strings too.
  double cents = 0, want = 0, w = 0;
  if (kJi > 0 && !tunedToMaqam()) {  // (a maqam: the ji are placed to it)
    if (press == 0) cents = kotoJi_[best];
    if (band_) {
      want = kotoPull(best, key, midi, &w, press > 0);
      const double lim = press > 0 ? 2 * kLimOpen : kLimOpen;  // (a press is eased or deepened further than a ji is nudged)
      if (press > 0) {
        cents = std::clamp(want * w / (w + kHalf), -lim, lim);
      } else if (w > 0) {
        const double ear = std::clamp(kotoJi_[best] + (want - kotoJi_[best]) * w / (w + kHalf), -lim, lim);
        if (std::fabs(ear - kotoJi_[best]) > 6) kotoJi_[best] += 0.5 * (ear - kotoJi_[best]);
        cents = kotoJi_[best];
      }
    }
  }
  if (press == 1) cents += 4 * kLean;
  else if (press == 2) cents -= 6 * kLean;
  static const bool kLog = knob("PJ_KOTO_LOG", 0) > 0;  // (each pluck: its string, press, tuning with the press's lean)
  if (kLog)
    say(stderr, "koto: key %d string %d (open %d) press %d, the band pulls %+.1f c (w %.5f): %+.1f c\n", midi,
                 best + 1, open[best], press, want, w, cents);
  kotoCents_[midi] = cents;
  const double ratio = hz(key) * std::exp2(cents / 1200) / hz(open[best]);
  kotoRatio_[vib] = ratio;
  const double wCents = wheelHoldCents();
  const double wRatio = ratio * std::exp2(wCents / 1200.0);
  lastCents_[vib] = wCents;
  if (press > 0) {
    // Pressed before the pluck, as players do: the note starts at its pitch, the finger settling a
    // few cents into it. Late (the left hand just pressed another string, or this string sounded
    // the note before only now), the press lands with the pluck: the pitch scoops up into it.
    const bool late = now - pressAt_ < kEarly || sinceOn_[vib] < kEarly;
    if (late) {
      s_.retune(vib, (1 + 0.6 * (ratio - 1)) * std::exp2(wCents / 1200.0));  // (the scoop the press's, the wheel's bend whole)
      s_.retune(vib, wRatio, 0.05);
      glideUntil_[vib] = clock_ + 0.05;
    } else {
      s_.retune(vib, wRatio * std::exp2(-3.0 / 1200));
      s_.retune(vib, wRatio, 0.04);
      glideUntil_[vib] = clock_ + 0.04;
    }
    pressAt_ = now;
  } else {
    s_.retune(vib, wRatio);
    glideUntil_[vib] = 0;
  }
  // The pressing finger on the string 10..15 cm behind the ji: each partial loses by its mode's
  // swing there (sin^2 of its place on the sounding length's shape, carried over the ji), the more
  // the harder the press (the tension it adds, as a share of a whole tone's).
  if (press > 0 && kPressDamp > 0) {
    const ModalSet::Def& d = s_.def(vib);
    const double Ls = std::sqrt(147 / 1.2e-3) / (2 * hz(open[best]));
    const double force = (ratio * ratio - 1) / (std::exp2(4.0 / 12) - 1);
    float rate[ModalSet::kModes] = {};
    for (int k = 0; k < d.n; ++k) {
      const double sh = std::sin(M_PI * (k + 1) * kPressAt / Ls);
      rate[k] = float(kPressDamp * force * sh * sh);
    }
    s_.dampModes(vib, rate);
  } else {
    s_.dampModes(vib, nullptr);
  }
  kotoStroke(best, vib, kotoFingerFor(midi, now), amp, midi);
}

void ModalPlayer::seed(unsigned s) { rng_.reseed(familySeed((uint64_t(s) << 32) | 4711, Stream::kModalPlayer, s)); }

void ModalPlayer::setMotorPlan(const std::vector<MotorStep>& plan) {
  motor_ = plan;
  motorTh_.assign(plan.size(), 0.0);
  motorCorr_.assign(plan.size(), 0.0);
  motorFrom_.assign(plan.size(), 0.0);
  motorAt_ = 0;
  // Track both the angle and the instantaneous achieved rate at each step boundary using the
  // exact integral evaluated by motorAngle(), so steps closer than kMotorGlide remain C1-continuous.
  double th = 0;
  for (size_t k = 0; k < plan.size(); ++k) {
    if (k == 0) {
      motorFrom_[0] = plan[0].hz;
    } else {
      const double dt = std::max(0.0, plan[k].t - plan[k - 1].t), g = std::min(dt, kMotorGlide);
      const double from = motorFrom_[k - 1], to = plan[k - 1].hz;
      th = motorTh_[k - 1] + M_PI * (from * g + 0.5 * (to - from) * g * g / kMotorGlide + to * (dt - g));
      if (plan[k - 1].locked && k > 1) th -= motorCorr_[k - 1] * (1.0 - g / kMotorGlide);
      motorFrom_[k] = from + (to - from) * (g / kMotorGlide);
    }
    if (plan[k].locked) {
      const double off = std::remainder(th, M_PI);  // (how far past the nearest opening)
      motorTh_[k] = th - off;
      motorCorr_[k] = -off;
    } else {
      motorTh_[k] = th;
    }
  }
}

// The disc angle at t: the step's start angle, its rate gliding in from the achieved rate at the
// step boundary over kMotorGlide, and a locked step's correction to the grid fading in over the same.
double ModalPlayer::motorAngle(double t) {
  if (motorAt_ >= motor_.size() || (motorAt_ > 0 && t < motor_[motorAt_].t)) motorAt_ = 0;
  while (motorAt_ + 1 < motor_.size() && motor_[motorAt_ + 1].t <= t) ++motorAt_;
  const size_t k = motorAt_;
  const double u = std::max(0.0, t - motor_[k].t);
  const double from = motorFrom_[k], to = motor_[k].hz;
  const double g = std::min(u, kMotorGlide);
  // (the rate's integral: linear from `from` to `to` over the glide, then `to`)
  double th = motorTh_[k] + M_PI * (from * g + 0.5 * (to - from) * g * g / kMotorGlide + to * (u - g));
  // (a locked step: the grid's angle, reached as the glide ends; until then the shaft's own)
  if (motor_[k].locked && k > 0) th -= motorCorr_[k] * (1 - std::min(1.0, u / kMotorGlide));
  return std::fmod(th, 2 * M_PI);
}

bool ModalPlayer::setKnob(int k, double x) {
  if (m_.type() != ModalModel::kVibraphone || (k != 3 && k != 4)) return false;
  if (k == 3) fanDepth_ = x;
  else fanRate_ = 0.7 + 4.3 * x;
  return true;
}

// The damper bar on a let-go bar: fully up its felt grips (25 /s: ~0.3 s), fully down none;
// between, a lighter touch (the grip ~ the press squared: half way ~1/4 of it, ~1 s).
double ModalPlayer::barDamp() const { return 25 * (1 - pedalFree_) * (1 - pedalFree_); }

void ModalPlayer::sustainPedal(int cc) {
  if (m_.type() != ModalModel::kVibraphone) { Performer::sustainPedal(cc); return; }
  // (the pedal's travel: up to ~16 the bar presses fully, from ~100 it is off the bars)
  pedalFree_ = std::clamp((cc - 16) / 84.0, 0.0, 1.0);
  for (int v = 0; v < ModalModel::kVibBars; ++v)
    if (released_[v]) s_.damp(v, barDamp());
}

void ModalPlayer::setHold(bool h) {
  if (m_.type() == ModalModel::kVibraphone) { sustainPedal(h ? 127 : 0); return; }
  hold_ = h;
  if (h) return;
  for (int k = 0; k < 128; ++k)
    if (pendingOff_[k] || (!held_[k] && vibOf_[k] >= 0)) {
      pendingOff_[k] = false;
      noteOff(k);
    }
}

// The string for a key: the highest whose open note is not above it, free if
// possible (the low positions); the strings beyond the playable ones (a
// sitar's chikari and tarafs) are not fingered.
int ModalPlayer::pickString(int midi) const {
  const double f = hz(midi);
  auto openHz = [](const ModalModel::Str& st) { return st.fNom > 0 ? st.fNom : st.f0; };
  int playable = int(m_.strings.size());
  if (m_.type() == ModalModel::kSitar) {
    // The main string and the jod; under the jod's open note the bass strings, the pancham and the kharaj (the low
    // Sa), as in the mandra of an alap (PJ_SITAR_LOW, 1; 0: not fingered).
    static const bool kLow = knob("PJ_SITAR_LOW", 1) > 0;
    if (kLow && f < openHz(m_.strings[1]) * 0.9999) return f < openHz(m_.strings[3]) * 0.9999 ? 2 : 3;
    playable = 2;
  }
  if (m_.type() == ModalModel::kBanjo) playable = 5;
  int best = -1;
  for (int i = 0; i < playable; ++i) {
    const ModalModel::Str& st = m_.strings[i];
    const double of = openHz(st);
    if (of > f * 1.0001) continue;
    if (m_.type() == ModalModel::kBanjo && i == 0 && std::fabs(12 * std::log2(f / of)) > 0.01) continue;  // the 5th: open only
    // (a string only the pedal keeps ringing is free to take: its key is up, no finger is on it. Counted as
    // taken, each note under the pedal went to a lower string stopped higher up: softer and sooner gone.
    // Not the sitar: plucked anew while it rings under the pedal, its main string's peak doubled)
    const bool sitar = m_.type() == ModalModel::kSitar;
    auto taken = [&](int vib) { return keyOf_[vib] >= 0 && (sitar || held_[keyOf_[vib]]); };
    if (best < 0 || (!taken(st.vib) && taken(m_.strings[best].vib)) ||
        (taken(st.vib) == taken(m_.strings[best].vib) && of > openHz(m_.strings[best])))
      best = i;
  }
  if (best < 0) {  // below every string: the lowest, tuned down (a scordatura)
    best = 0;
    for (int i = 1; i < playable; ++i)
      if (openHz(m_.strings[i]) < openHz(m_.strings[best])) best = i;
  }
  return best;
}

// (-out_mp4: the koto's strings, HeldHands)
bool ModalPlayer::heldNow(std::vector<float>* v) const {
  if (m_.type() != ModalModel::kKoto) return false;
  v->clear();
  for (int s = 0; s < 13; ++s) {
    const int vib = m_.strings[size_t(s)].vib;
    const double ratio = kotoRatio_[vib] > 0 ? kotoRatio_[vib] : 1;
    v->push_back(keyOf_[vib] >= 0 ? float(std::max(0.0, 12 * std::log2(ratio) + lastCents_[vib] / 100)) : 0.0f);
    v->push_back(float(std::sqrt(std::max(0.0, s_.energy(vib)))));
    v->push_back(float(kotoOpen_[s]));
  }
  v->insert(v->end(), {float(kotoStruck_), float(kotoStruckOn_), float(kotoStruckBy_)});
  return true;
}

// The string of the picture (from the player's lowest) for the model's: the sitar's played strings alone, its main one the last.
static int sitarShown(int si) { static const int kAt[6] = {5, 4, 2, 3, 0, 1}; return si < 6 ? kAt[si] : -1; }

// (-out_mp4: the banjo's strings, the short fifth first; the sitar's; the shamisen's)
void ModalPlayer::handsNow(PluckFrame* f) const {
  if (m_.type() == ModalModel::kSitar || m_.type() == ModalModel::kShamisen) {
    const bool sitar = m_.type() == ModalModel::kSitar;
    for (int s = 0; s < std::min(sitar ? 6 : 3, int(m_.strings.size())); ++s) {
      const ModalModel::Str& st = m_.strings[size_t(s)];
      const int at = sitar ? sitarShown(s) : s;
      f->fret[at] = st.fStop > 0 ? float(std::max(0.0, 12 * std::log2(st.fStop / st.f0))) : 0.0f;
      f->down[at] = f->fret[at] > 0.3f && keyOf_[st.vib] >= 0;
      // (pulled aside, the sitar's meend: what it sounds over the fret it is on)
      if (sitar && f->down[at] && st.fStop > 0) f->bend[at] = float(std::max(0.0, 1200 * std::log2(hz(keyOf_[st.vib]) / st.fStop) + lastCents_[st.vib]));
      f->swing[at] = float(std::sqrt(std::max(0.0, s_.energy(st.vib))) / std::max(20.0, st.fStop > 0 ? st.fStop : st.f0));
    }
    return;
  }
  if (m_.type() != ModalModel::kBanjo) return;
  for (int s = 0; s < std::min(5, int(m_.strings.size())); ++s) {
    const ModalModel::Str& st = m_.strings[size_t(s)];
    f->fret[s] = st.fStop > 0 ? float(std::max(0.0, 12 * std::log2(st.fStop / st.f0))) : 0.0f;
    f->down[s] = f->fret[s] > 0.3f && keyOf_[st.vib] >= 0;
    f->swing[s] = float(std::sqrt(std::max(0.0, s_.energy(st.vib))) / std::max(20.0, st.fStop > 0 ? st.fStop : st.f0));
  }
}

bool ModalPlayer::struckShape(StruckShape* s) const {
  if (m_.type() != ModalModel::kVibraphone) return false;
  s->name = m_.instrument().name, s->pieces = ModalModel::kVibBars, s->low = ModalModel::kVibLo;
  return true;
}

void ModalPlayer::struckNow(StruckFrame* f) const {
  if (m_.type() != ModalModel::kVibraphone) return;
  f->ring.resize(size_t(ModalModel::kVibBars));
  for (int v = 0; v < ModalModel::kVibBars; ++v) f->ring[size_t(v)] = float(std::sqrt(std::max(0.0, s_.energy(v))));
  f->felt = float(hold_ ? 0.0 : 1 - pedalFree_), f->fan = float(1 - fanDepth_ * (1 - std::fabs(std::cos(fanPh_))));
}

int ModalPlayer::nextInPool() {
  // The quietest of the pool (a ringing one keeps ringing; a held key's
  // only a little preferred: stopping a loud one dead is a click).
  int best = 0;
  double e = 1e30;
  for (int k = 0; k < m_.pool; ++k) {
    const int i = (next_ + k) % m_.pool;
    double ei = s_.energy(i) * (keyOf_[i] >= 0 && held_[keyOf_[i]] ? 4 : 1);
    // (Struck this moment, its energy still to come: not free.)
    if (tookAt_[i] > 0 && clock_ + 1 - tookAt_[i] < 0.02) ei += 1e20;
    if (ei < e) { e = ei; best = i; }
  }
  next_ = (best + 1) % m_.pool;
  tookAt_[best] = clock_ + 1;
  return best;
}

// The plan's stroke for a key struck now (the song's clock; live: none).
const BanjoSlur* ModalPlayer::banjoNow(int key) {
  const SongClock& clk = SongClock::get();
  if (banjo_.empty() || !clk.playing) return nullptr;
  const double now = clk.now;
  if (banjoAt_ >= banjo_.size() || banjo_[banjoAt_].t > now + 0.04) banjoAt_ = 0;
  while (banjoAt_ < banjo_.size() && banjo_[banjoAt_].t < now - 0.04) ++banjoAt_;
  const BanjoSlur* best = nullptr;
  for (std::size_t i = banjoAt_; i < banjo_.size() && banjo_[i].t <= now + 0.04; ++i)
    if (banjo_[i].key == key && (!best || std::fabs(banjo_[i].t - now) < std::fabs(best->t - now))) best = &banjo_[i];
  return best;
}

// The left hand's finger on string si, already at its new length. A hammer: the string thrown onto the fret, a push
// close to its new end, stopped short by the metal. A pull-off: plucked sideways where the finger left it.
// PJ_BANJO_HAMMER, PJ_BANJO_PULL: each one's force, x.
void ModalPlayer::banjoTouch(int si, BanjoSlur::How how, double amp, double oldLen) {
  const ModalModel::Str& st = m_.strings[si];
  const double len = st.L * st.f0 / (st.fStop > 0 ? st.fStop : st.f0);
  static const double kHammer = knob("PJ_BANJO_HAMMER", 1), kPull = knob("PJ_BANJO_PULL", 1);
  const bool pull = how == BanjoSlur::kPull;
  const double at = pull ? std::min(oldLen, 0.97 * len) : len - 0.012;
  float shape[ModalSet::kModes] = {};
  const int n = s_.def(st.vib).n;
  for (int k = 1; k <= n; ++k) shape[k - 1] = float(stringShape(k, at, len));
  s_.setExcitation(st.vib, shape);
  if (pull) s_.pluck(st.vib, 3 * kPull * amp, 0.0015, 0.0005, 0.0003, 0.3 + 0.1 * urand());
  else s_.pluck(st.vib, (how == BanjoSlur::kSlide ? 7.0 : si == 1 ? 5.2 : 8.8) * 1.15 * (si == 4 ? 1.12 : 1.0) * std::pow(len / st.L, 1.5) * kHammer * amp, 0.001, 0.0, 0.0005, 1.2 + 0.1 * urand());  // (the wound string's a little less)
}

// The sitar's or the shamisen's left hand on string si, already at its new length: a pull-off, plucked
// sideways where the finger left it (oldLen); a hammer, the string thrown onto the fret (the sitar's) or the
// bare neck (the shamisen's), a push close to its new end. The banjo's (banjoTouch) forces, by how much harder
// each instrument's right hand plucks than the banjo's (x2, x1.67); the sitar's hammer x1.4 more (its long
// string). Most of a left-hand note is the string's own ring carried to its new length (its first 80 ms against
// the same key struck at the same velocity: the sitar's hammer -1.4 dB, pull-off +2.6; the shamisen's -5.2,
// -3.5; with no finger's force at all within 1 dB of these). PJ_LEFT_TOUCH: x.
void ModalPlayer::fingerTouch(int si, bool pull, double amp, double oldLen) {
  const ModalModel::Str& st = m_.strings[si];
  const double len = st.L * st.f0 / (st.fStop > 0 ? st.fStop : st.f0);
  static const double kTouch = knob("PJ_LEFT_TOUCH", 1);
  const bool sitar = m_.type() == ModalModel::kSitar;
  const double scale = kTouch * (sitar ? 2.0 : 5.0 / 3.0);
  const double at = pull ? std::min(oldLen, 0.97 * len) : len - 0.012;
  float shape[ModalSet::kModes] = {};
  const int n = s_.def(st.vib).n;
  for (int k = 1; k <= n; ++k) shape[k - 1] = float(stringShape(k, at, len));
  s_.setExcitation(st.vib, shape);
  if (pull) s_.pluck(st.vib, 3 * scale * amp, 0.0015, 0.0005, 0.0003, 0.3 + 0.1 * urand());
  else s_.pluck(st.vib, 8.8 * 1.15 * (sitar ? 1.4 : 1.0) * scale * std::pow(len / st.L, 1.5) * amp, 0.001, 0.0, 0.0005,
                1.2 + 0.1 * urand());
}

// The struck instruments tune each stroke by ear as the bars do (src/barsinst.cc; the owner,
// 2026-11-26: struck pitched instruments "should tune with jyrki-spectral usually"): the
// vibraphone, the steel pan, the kalimba and the bells of GM 113, their own partials (each mode
// as struck and radiated: its excitation x its radiation x its frequency) pulled to the band's.
bool ModalPlayer::foldsKeys() const {
  static const bool kFold = knob("PJ_MODAL_FOLD", 1) > 0;
  const ModalModel::Type t = m_.type();
  return kFold && (t == ModalModel::kVibraphone || t == ModalModel::kKalimba || t == ModalModel::kTinkle);
}

double ModalPlayer::strikeCents(const ModalSet::Def& d, int fileKey) const {
  static const bool kTune = knob("PJ_BARS_TUNE", 1) > 0;
  static const double kLim = knob("PJ_BELLS_TUNE_LIM", 15);
  if (!kTune || !band_ || tunedToMaqam() || d.n <= 0 || d.freq[0] <= 0) return 0;
  double pl[32], pw[32], pk[32];
  int np = 0;
  for (int k = 0; k < d.n && np < 32; ++k) {
    if (d.freq[k] > 5000) continue;
    const double r = d.freq[k] / d.freq[0], w = std::fabs(double(d.exc[k]) * d.rad[k]) * d.freq[k];
    if (w <= 0) continue;
    pl[np] = std::log2(r);
    pw[np] = w;
    pk[np] = std::max(1.0, r);
    ++np;
  }
  if (np == 0) return 0;
  BandListener me;
  me.self = self_;
  me.f0 = d.freq[0];
  me.pl = pl;
  me.pw = pw;
  me.pk = pk;
  me.np = np;
  me.hearOwn = true;
  if (const BandNote* own = band_->find(self_, fileKey)) {
    me.at = own->at;
    me.pitch = own->pitch;
  } else {
    me.at = band_->now();
    me.pitch = fileKey;
  }
  double w = 0;
  const double c = bandPull(*band_, me, &w);
  return w > 0 ? std::clamp(c, -kLim, kLim) : 0.0;
}

void ModalPlayer::noteOn(int midi, int velocity) {
  if (midi < 0 || midi > 127) return;
  const int fileKey = midi;
  const ModalModel::Type t = m_.type();
  const Instrument& in = m_.instrument();
  // (The vibraphone, the kalimba and the bells of GM 113 too: a key outside the compass is played
  // octaves in, as the bars fold theirs (src/barsinst.cc), not left silent; PJ_MODAL_FOLD 0: silent.)
  if ((t == ModalModel::kSteelpan || foldsKeys()) && (midi < in.lo || midi > in.hi)) {
    // (a key passed on as written, a slur onto the held pan: by octaves, as its other keys; noteOff the same)
    compassNote(Compass::kFolded, midi, in.lo, in.hi);
    while (midi < in.lo) midi += 12;
    while (midi > in.hi) midi -= 12;
  }
  if (midi < in.lo || midi > in.hi) { compassNote(Compass::kSilent, midi, in.lo, in.hi); return; }
  held_[midi] = true;
  pendingOff_[midi] = false;
  note_ = midi;
  blowing_ = true;
  const double v = std::clamp(velocity / 127.0, 0.02, 1.0);
  const double dyn = std::clamp(0.4 + 0.6 * dyn_ + breathCtl_, 0.2, 1.6);
  // A struck or plucked thing: the hardest key the hardest hit, the stroke's
  // speed (or the pluck's force) ~ velocity^1.6 from nothing. The A-weighted
  // level then spans ~30 dB from velocity 16 to 127, as a General MIDI player
  // does (tools/velcurve.py: the faster stroke's shorter contact is also
  // brighter, so ^2 gave 36-48 dB; with a floor, as before, a pianissimo key
  // was still struck at a fifth of full speed: 4-16 dB).
  // (Struck hard bars, bells and the taiko's head: a softer stroke stays on
  // them longer, its strike darker, A-weighted the quieter: 47-55 dB at ^1.6;
  // their stroke's speed ~ velocity^1.2, the bells' ~ velocity.)
  const bool stiff = t == ModalModel::kVibraphone || t == ModalModel::kTinkle || t == ModalModel::kTaiko;
  // (The vibraphone's mallet also hardens with the velocity, brighter and
  // louder on top: its speed ~ velocity^1.2 keeps the ~30 dB.)
  static const double kVibExp = knob("PJ_VIB_VELEXP", 1.2);
  const double ex = t == ModalModel::kTinkle ? 1.0 : t == ModalModel::kVibraphone ? kVibExp : stiff ? 1.2 : 1.6;
  const double amp = std::min(1.0, fastPow(v, ex) * dyn);
  if (m_.sfx) {
    // (A hard key while the hall applauds: someone shouts "bravo"; the
    // applause goes on.)
    if (velocity >= 100 && m_.sfx->applauding()) {
      held_[midi] = false;
      m_.sfx->bravo(v);
      return;
    }
    m_.sfx->noteOn(midi, std::min(1.0, v * dyn), v);
    return;
  }
  // A key already sounding: let it go first.
  if (vibOf_[midi] >= 0) keyOf_[vibOf_[midi]] = -1;
  int vib = -1;
  switch (t) {
    case ModalModel::kFiddle: {
      // The bow: a new stroke on the key's string (the lower positions), the
      // other way; the last string's bow lifts. Speed and pressure from the
      // key (STK's units: speed 0.03..0.23, pressure 0..1, here 0.3..0.85).
      const int si = pickString(midi);
      vib = si;
      if (keyOf_[vib] >= 0 && keyOf_[vib] != midi) vibOf_[keyOf_[vib]] = -1;
      for (int k = 0; k < 4; ++k)
        if (k != si) { m_.bowed[k].velTo = 0; m_.bowed[k].pressTo = 0; m_.bowed[k].damp = fiddleLift(m_.bowed[k].f); }
      ModalModel::Bowed& b = m_.bowed[si];
      b.f = b.fNow = hz(midi);
      b.beta = std::clamp(0.08 * m_.strings[si].f0 / b.f * 1.3, 0.05, 0.14);
      b.active = true;
      b.quiet = 0;
      b.damp = 0.995f;
      bowDir_ = -bowDir_;
      bowKey_ = midi;
      bowClock_ = 0;
      b.velTo = bowDir_ * (0.05 + 0.18 * v);
      b.pressTo = 0.3 + 0.55 * std::min(1.0, amp);
      break;
    }
    case ModalModel::kSitar:
    case ModalModel::kBanjo:
    case ModalModel::kShamisen: {
      // A sitar's meend: a soft key above a held one on the main string,
      // within a fifth, is the string pulled sideways along its fret up to
      // it (the tension rising), no new stroke.
      // (Down as well (PJ_SITAR_MEEND_DOWN, 1): below the held one within a fifth, the pull let back, as a
      // player does from a string pulled before the stroke; 0: a new stroke, as before 2026-12-05.)
      if (t == ModalModel::kSitar && velocity <= 45) {
        static const bool kDown = knob("PJ_SITAR_MEEND_DOWN", 1) > 0;
        const int mv = m_.strings[0].vib, held = keyOf_[mv];
        const double fs0 = m_.strings[0].fStop > 0 ? m_.strings[0].fStop : m_.strings[0].f0;
        const double targetF = hz(midi);
        const bool withinFret = targetF >= m_.strings[0].f0 * 0.9999 &&
                                std::fabs(12.0 * std::log2(targetF / fs0)) <= 7.01;
        if (held >= 0 && withinFret && (midi > held || (kDown && midi < held)) && std::abs(midi - held) <= 7 && sinceOn_[mv] < 4) {
          vibOf_[held] = -1;
          keyOf_[mv] = midi;
          vibOf_[midi] = mv;
          velOf_[midi] = velOf_[held];
          lastKey_[mv] = midi;
          const double wCents = wheelHoldCents();
          const double dur = 0.12 + 0.03 * std::abs(midi - held);
          s_.retune(mv, (targetF / fs0) * std::exp2(wCents / 1200.0), dur);
          lastCents_[mv] = wCents;
          glideUntil_[mv] = clock_ + dur;
          return;
        }
      }
      // The left hand on the string the right hand last struck (research/sitar_shamisen.md 1.4, 2.4-2.5; the
      // sitar's krintan, the shamisen's suri, hajiki and uchi). PJ_PLUCK_LEFTHAND 0: every key a stroke, as
      // before 2026-12-05.
      //  - The shamisen's suri: a key held, a new one a whole tone or less from it, reachable on its string, no
      //    harder than it, after it has sounded 0.1 s: the finger slides along the bare neck, no stroke.
      //  - A key lighter than the stroke (8 under its velocity or more) within 0.2 s of the string's last note,
      //    1-4 semitones from it, reachable on it: the left finger alone. Lower: it leaves the string plucking it
      //    sideways (a pull-off: hajiki, krintan's fall); higher: it comes down hard behind the fret or onto the
      //    neck (a hammer: uchi, krintan's rise).
      if (t != ModalModel::kBanjo && strokeSi_ >= 0) {
        static const bool kLeft = knob("PJ_PLUCK_LEFTHAND", 1) > 0;
        const int si0 = strokeSi_;
        const ModalModel::Str& s0 = m_.strings[si0];
        // (its key let go just before, as a file's notes often are: the finger still there)
        const int v0 = s0.vib, k0 = keyOf_[v0] >= 0 ? keyOf_[v0] : sinceOn_[v0] <= 0.2 ? lastKey_[v0] : -1;
        const int d = k0 >= 0 ? midi - k0 : 0;
        const bool reach = hz(midi) >= s0.f0 * 0.9999 && (t == ModalModel::kShamisen || si0 < 2);
        if (kLeft && k0 >= 0 && d != 0 && reach && s_.energy(v0) > 1e-12) {
          const double fNow = s0.fStop > 0 ? s0.fStop : s0.f0, oldLen = s0.L * s0.f0 / fNow;
          if (t == ModalModel::kShamisen && keyOf_[v0] == k0 && held_[k0] && std::abs(d) <= 2 && velocity <= velOf_[k0] &&
              sinceOn_[v0] >= 0.1) {
            vibOf_[k0] = -1;
            keyOf_[v0] = midi;
            vibOf_[midi] = v0;
            velOf_[midi] = velOf_[k0];
            lastKey_[v0] = midi;
            const double wCents = wheelHoldCents();
            const double dur = 0.1 + 0.03 * std::abs(d);
            s_.retune(v0, (hz(midi) / fNow) * std::exp2(wCents / 1200.0), dur);
            lastCents_[v0] = wCents;
            glideUntil_[v0] = clock_ + dur;
            return;
          }
          if (std::abs(d) <= 4 && velocity <= strokeVel_ - 8 && sinceOn_[v0] <= 0.2) {
            if (keyOf_[v0] == k0) vibOf_[k0] = -1;
            s_.damp(v0, 0);
            liftAt_[v0] = 0;
            m_.moveString(si0, hz(midi));
            s_.retune(v0, 1);
            fingerTouch(si0, d < 0, amp, oldLen);
            keyOf_[v0] = midi;
            vibOf_[midi] = v0;
            velOf_[midi] = velocity;
            sinceOn_[v0] = 0;
            lastKey_[v0] = midi;
            lastCents_[v0] = 0;
            return;
          }
        }
      }
      velOf_[midi] = velocity;
      const BanjoSlur* q = t == ModalModel::kBanjo ? banjoNow(midi) : nullptr;
      const int si = q ? q->string : pickString(midi);
      const ModalModel::Str& st = m_.strings[si];
      vib = st.vib;
      if (t == ModalModel::kBanjo) {
        slide_[si].to = -1;
        if (q && q->how != BanjoSlur::kPick && rang_[si] == q->from && sinceOn_[vib] > 0.03 && s_.energy(vib) > 0) {
          // The left hand: no pick. The string rings on at its new length, struck or plucked by the finger there.
          if (keyOf_[vib] >= 0) vibOf_[keyOf_[vib]] = -1;
          s_.damp(vib, 0);
          liftAt_[vib] = 0;
          glideUntil_[vib] = 0;
          const double oldLen = st.L * st.f0 / (st.fStop > 0 ? st.fStop : st.f0);
          if (q->how == BanjoSlur::kSlide) {
            const int steps = std::abs(midi - q->from);
            if (steps > 0)
              slide_[si] = {q->from, midi, clock_ + q->secs / steps, q->secs / steps, amp};
          } else {
            m_.moveString(si, hz(midi));
            banjoTouch(si, q->how, amp, oldLen);
            plucked(si, PluckTouch::kLeft);
          }
          keyOf_[vib] = midi;
          vibOf_[midi] = vib;
          sinceOn_[vib] = 0;
          lastCents_[vib] = 0;
          rang_[si] = midi;
          ringTo_[si] = q->joins ? clock_ + 1.0 : 0;
          return;
        }
        rang_[si] = midi;
        ringTo_[si] = q && q->joins ? clock_ + 1.0 : 0;
      }
      if (keyOf_[vib] >= 0 && keyOf_[vib] != midi) vibOf_[keyOf_[vib]] = -1;
      s_.damp(vib, 0);
      liftAt_[vib] = 0;
      glideUntil_[vib] = 0;
      // The finger stops the string (its exc: the pluck place, now a larger
      // share of the shorter string, made with it).
      m_.stopString(si, hz(midi));
      // Sync lastCents_ with the freshly stopped string so a held pitch wheel is applied immediately
      // instead of being silently dropped by the delta guard in render() (PJ_MODAL_WHEEL200=1).
      {
        const double holdC = wheelHoldCents();
        lastCents_[vib] = 0;
        if (std::fabs(holdC) >= 0.2) {
          const bool openBanjo = t == ModalModel::kBanjo && st.fNom > 0 &&
                                 std::fabs(hz(midi) / st.fNom - 1.0) <= 1e-4 &&
                                 (st.fStop <= 0 || std::fabs(st.fStop / st.f0 - 1.0) <= 1e-4);
          const double base = openBanjo ? 1.0 : hz(midi) / (st.fStop > 0 ? st.fStop : st.f0);
          s_.retune(vib, base * std::exp2(holdC / 1200));
          lastCents_[vib] = holdC;
        }
      }
      {
        const double F = (t == ModalModel::kSitar ? 6 : t == ModalModel::kShamisen ? 5 : 3) * 1.25 * amp;
        // (The pick's let-go faster on a harder stroke (pluckSlip): 0.2 ms at velocity 96 as before, ~0.15 at
        // 127, ~0.5 at 40. PJ_PICK_SLIPVEL 0: 0.2 ms at every velocity, the colour the same, as before 2026-12-05.)
        static const bool kSlipVel = knob("PJ_PICK_SLIPVEL", 1) > 0;
        const double rise = t == ModalModel::kBanjo ? 0.002 : 0.0015, slip = 0.0002 * (kSlipVel ? pluckSlip(amp) : 1.0);
        // The way of the stroke (PJ_PLUCK_WAYS, 1; 0: every stroke the same way, as before 2026-12-05). The
        // sitar's mizrab alternates da (inward, the main stroke) and ra (outward, the other way along the top,
        // 2.5 dB lighter: research/sitar_shamisen.md 1.4): a stroke within 0.35 s of a da is a ra, any other a
        // da. The shamisen's bachi strikes down through the string; a stroke within 0.25 s of a down one, on its
        // string or the next, no harder: the sukui, scooped up with the blade's back (the other way, 0.6 of
        // the force, the rounder edge's slip x2, the skin not met).
        static const bool kWays = knob("PJ_PLUCK_WAYS", 1) > 0;
        const bool soon = kWays && !strokeUp_ && clock_ - strokeAt_ < (t == ModalModel::kSitar ? 0.35 : 0.25);
        const bool up = t == ModalModel::kSitar ? soon
                        : t == ModalModel::kShamisen && soon && velocity <= strokeVel_ && std::abs(si - strokeSi_) <= 1;
        const double angle = 0.5 + 0.3 * urand();
        if (up && t == ModalModel::kShamisen) s_.pluck(vib, 0.6 * F, rise, 0.001, 2 * slip, angle + M_PI);
        else if (up) s_.pluck(vib, 0.75 * F, rise, 0.001, slip, M_PI - angle);
        else s_.pluck(vib, F, rise, 0.001, slip, angle);
        if (t == ModalModel::kBanjo) plucked(si, PluckTouch::kFingers);  // (-out_mp4)
        else plucked(t == ModalModel::kSitar ? sitarShown(si) : si, PluckTouch::kPick, up ? -1 : 1);
        const double prevStroke = strokeAt_;
        strokeAt_ = clock_;
        strokeVel_ = velocity;
        strokeSi_ = si;
        strokeUp_ = up;
        // The shamisen's bachi meets the skin a moment after the string (its snap). PJ_SHAMISEN_TATAKI (1): as
        // hard as the stroke: a soft one stops short of the skin (none under velocity ~32, 0.4 of the mf hit at
        // 64, 1.07 at 127), the bachi's speed sets when (1 ms at velocity 96, its 1 cm to fall over the hand's
        // speed) and how long (Hertz: 0.8 ms x (96 / velocity)^0.2); 0: the same share of every stroke, as
        // before 2026-12-05.
        if (t == ModalModel::kShamisen && !up) {
          // (PJ_SHAMISEN_SKIN: the hit's force, x.)
          static const bool kTataki = knob("PJ_SHAMISEN_TATAKI", 1) > 0;
          static const double kSkin = knob("PJ_SHAMISEN_SKIN", 1);
          if (kTataki) {
            const double u = std::clamp((v - 0.25) / 0.6, 0.0, 1.0), share = u * u * (3 - 2 * u) / 0.934;
            const double sp = std::max(v, 0.1) / (96 / 127.0);
            if (share > 0.01)
              s_.knock(-6 * kSkin * amp * share, 0.0008 * std::pow(sp, -0.2), std::min(0.003, 0.001 / sp));
          } else {
            s_.knock(-6 * kSkin * amp, 0.0008, 0.001);
          }
        }
        if (t == ModalModel::kSitar) {
          // The chikari (strings[4..5]) sound in the gaps of the melody, both in one sweep of the mizrab, never on
          // top of its stroke: the next stroke takes the hand back. In a jhala (JhalaEar; PJ_SITAR_JHALA, x its
          // loudness; 0: none) the gap is filled to pulses of 0.09 .. 0.2 s: da ra, or da ra ra ra. Any other loud
          // stroke (over 90) is answered once, if it is left to ring for 0.45 s.
          static const double kJhala = knob("PJ_SITAR_JHALA", 1.0);
          const double gap = clock_ - prevStroke;
          if (gap > 0.03 && int(m_.strings.size()) >= 6) {  // (not a chord's second note)
            if (jhala_.stroke(gap, velocity) && kJhala > 0) {
              const int pulses = gap < 0.36 ? 2 : 4;
              chikariStep_ = gap / pulses;
              chikariLeft_ = pulses - 1;
              chikariAmp_ = 0.8 * kJhala * amp;
            } else {
              chikariStep_ = 0.45;
              chikariLeft_ = velocity > 90 ? 1 : 0;
              chikariAmp_ = amp;
              // (an alap: a raga's softer stroke left to ring is marked by a light sweep 1.2 s on and one more as long
              // after, not while the string is being pulled: render(). PJ_SITAR_ALAP: x their loudness, 0: none)
              static const double kAlap = knob("PJ_SITAR_ALAP", 1.0);
              if (kAlap > 0 && !chikariLeft_ && velocity > 40 && hindustaniPiece().on && hindustaniPiece().sa >= 0) {
                chikariStep_ = 1.2;
                chikariLeft_ = 2;
                chikariAmp_ = 0.8 * kAlap * amp;
              }
            }
            chikariNext_ = chikariLeft_ > 0 ? clock_ + chikariStep_ : -1;
          }
        }
      }
      break;
    }
    case ModalModel::kKoto:
      kotoNote(midi, amp, vib);
      break;
    case ModalModel::kKalimba: {
      // The same key again is the same tine, plucked again: the thumb's nail on it takes most of its
      // ring first (as the koto's and the harp's strings); not a second tine at that pitch beside the
      // first (PJ_KALIMBA_SAME 0: another tine, as before).
      static const bool kSame = knob("PJ_KALIMBA_SAME", 1) > 0;
      int own = -1;
      for (int i = 0; i < m_.pool; ++i)
        if (tunedTo_[i] == midi) own = i;
      if (kSame && own >= 0) {
        static const double kSlipVel = knob("PJ_KALIMBA_SLIPVEL", 0.5);
        const double slip = 0.00015 * std::pow(127.0 / std::clamp(velocity, 1, 127), kSlipVel);
        tookAt_[own] = clock_ + 1;
        vib = own;
        s_.pluck(vib, 3.125 * amp, 0.02, 0.002, slip, 1.4, 0.8);
        if (kalimbaSmooth()) s_.smoothRelease(vib);
        break;
      }
      vib = nextInPool();
      if (keyOf_[vib] >= 0) vibOf_[keyOf_[vib]] = -1;
      tunedTo_[vib] = midi;
      if (s_.energy(vib) < 1e-6) s_.silence(vib);
      ModalSet::Def d = s_.def(vib);
      const double r = hz(midi) / d.freq[0];
      for (int k = 0; k < d.n; ++k) d.freq[k] = float(d.freq[k] * r);
      // Shorter tines (higher) ring a little shorter — fundamental and overtones alike
      // (PJ_KALIMBA_SCALE 1: scale modes 1..2 with (262/f)^0.5; 0: fixed 0.35 / 0.12 s as before).
      const double kf = hz(midi);
      d.t60[0] = float(3.4 * fastPow(262 / kf, 0.4));
      static const bool kKalimbaScale = knob("PJ_KALIMBA_SCALE", 1) > 0;
      if (kKalimbaScale) {
        const double sc = fastPow(262 / kf, 0.5);
        d.t60[1] = float(std::clamp(0.35 * sc, 0.06, 0.70));
        d.t60[2] = float(std::clamp(0.12 * sc, 0.025, 0.25));
      }
      {
        const double c = (m_.hasMbiraTuning() ? 0.0 : strikeCents(d, fileKey)) + m_.mbiraCents(midi), q = std::exp2(c / 1200);
        for (int k = 0; k < d.n; ++k) d.freq[k] = float(d.freq[k] * q);
        kotoCents_[fileKey] = c;
      }
      static const float part[3] = {0.25f, 0.13f, 0.08f};
      supportCoupling(d, part);
      s_.setVib(vib, d);
      // A slow press, the nail's quick release: quicker the harder the thumb flicks it, (127/v)^0.5 x
      // 0.15 ms (0.31 at velocity 30), so a soft pluck lets the upper modes go more gently
      // (PJ_KALIMBA_SLIPVEL: the exponent; 0 = one release for all).
      static const double kSlipVel = knob("PJ_KALIMBA_SLIPVEL", 0.5);
      const double slip = 0.00015 * std::pow(127.0 / std::clamp(velocity, 1, 127), kSlipVel);
      s_.pluck(vib, 3.125 * amp, 0.02, 0.002, slip, 1.4);
      if (kalimbaSmooth()) s_.smoothRelease(vib);
      break;
    }
    case ModalModel::kTinkle:
    case ModalModel::kAgogo:
    case ModalModel::kWoodblock:
    case ModalModel::kTaiko: {
      // (GM 113's bells: a key whose bell still hangs tuned to it strikes that bell again, ringing
      // or not, not another bell at the same pitch; PJ_TINKLE_SAME 0: another, as before)
      // (The taiko's too: a roll meets the skin it left moving; PJ_TAIKO_SAME 0: another drum for each stroke, as before)
      static const bool kSameBell = knob("PJ_TINKLE_SAME", 1) > 0, kSameSkin = knob("PJ_TAIKO_SAME", 1) > 0;
      int own = -1;
      if ((t == ModalModel::kTinkle && kSameBell) || (t == ModalModel::kTaiko && kSameSkin))
        for (int i = 0; i < m_.pool; ++i)
          if (tunedTo_[i] == midi) own = i;
      if (own >= 0) {
        vib = own;
        if (keyOf_[vib] >= 0 && keyOf_[vib] != midi) vibOf_[keyOf_[vib]] = -1;
        tookAt_[vib] = clock_ + 1;
      } else {
        vib = nextInPool();
        if (keyOf_[vib] >= 0) vibOf_[keyOf_[vib]] = -1;
        tunedTo_[vib] = midi;
        if (t == ModalModel::kTinkle) m_.bellTuned(vib, midi);
      }
      // (Another bell: the quietest one's last ring is cut, if it is all but
      // gone; still ringing, its motion carries over into the new tuning:
      // stopped dead, the sound would click.)
      if (own < 0 && s_.energy(vib) < 1e-6) s_.silence(vib);
      ModalSet::Def d;
      double mallet = 0.02, K = 1e8, alpha = 1.5, speed = 3.0 * amp, mass = 0.01;
      if (t == ModalModel::kTinkle && midi < 72) {
        // A church bell (below C5), struck by a soft felt hammer (felt
        // stiffens as it is pressed, F ~ c^2.5; a few ms on the bell: the
        // strike blooms, no click), much lighter than the bell (one clean
        // blow: a hammer as heavy as the bell's modal mass would bounce on the
        // rim and comb out the tierce).
        mass = 0.05;
        struckDef(d, {9, kChurchRatio, kChurchT60, kChurchAmp, 1.0f, 1000, 0.003f}, hz(midi), mass, rng_.next());
        for (int k = 0; k < d.n; ++k) d.rad[k] *= 3.5f;  // (as loud as the handbells above)
        mallet = 0.02; K = 1e9; alpha = 2.5;
      } else if (t == ModalModel::kTinkle) {
        mass = 0.005;
        struckDef(d, {10, kBellRatio, kBellT60, kBellAmp, 1.0f, 1000, 0.001f}, hz(midi), mass, rng_.next());
        mallet = 0.01; K = 5e9;  // the clapper: contact ~0.1 ms
      } else if (t == ModalModel::kAgogo) {
        // (The bell's modal mass against the stick's tip: a tip as heavy as
        // the bell rode its fundamental for half a cycle, the partials gone;
        // the many modes of a real shell make its point stiff, the contact
        // short.)
        static const double bellMass = knobFrom("PJ_AGOGO_MASS", 0.08, 0, true, "a positive agogo bell mass"),
                            tip = knobFrom("PJ_AGOGO_TIP", 0.006, 0, true, "a positive agogo stick tip mass");
        mass = bellMass;
        struckDef(d, {9, kAgogoRatio, kAgogoT60, kAgogoAmp, 0.0f, 800, 0.03f}, hz(midi), mass, rng_.next());
        // A wooden tip on the metal: ~0.15 ms (K 3e8), shorter the harder the stroke (Hertz,
        // v^-0.2), so a hard one brings out the upper partials: the first 30 ms' centre at C5
        // 595 -> 628 Hz from velocity 30 to 127 (with K 3e9, ~0.05 ms, every stroke the same
        // colour); the gain 0.02 -> 0.017 for the level it gained (PJ_AGOGO_K).
        static const double tipK = knobFrom("PJ_AGOGO_K", 3e8, 0, true, "a positive agogo contact stiffness");
        // (PJ_AGOGO_VELHARD 1: wooden stick tip compresses onto denser grain with velocity, anchored at
        // calibration v90 so soft strokes stay warm and hard strokes brighten ~1.5x; 0: fixed tipK.)
        static const bool kAgogoVelHard = knob("PJ_AGOGO_VELHARD", 1) > 0;
        mallet = tip;
        K = kAgogoVelHard ? tipK * fastPow(std::clamp(velocity / 90.0, 0.25, 1.8), 2.5) : tipK;
      } else if (t == ModalModel::kWoodblock) {
        mass = 0.03;
        struckDef(d, {5, kBlockRatio, kBlockT60, kBlockAmp, 1.0f, 800, 0}, hz(midi), mass, rng_.next());
        // The stick on wood ~0.5 ms (a harder, shorter contact clicks: its
        // step in velocity spreads over every band); the lip's upper partials
        // a little down too: the knock's click ~8 dB under what it was.
        // (PJ_BLOCK_VELHARD 1: stick tip stiffens with velocity anchored at v90 and hard strokes excite
        // the slit lip's upper modes crisper without collapsing soft high notes; 0: fixed K=5e7 and 0.8.)
        static const bool kBlockVelHard = knob("PJ_BLOCK_VELHARD", 1) > 0;
        const float lipVel = kBlockVelHard ? float(fastPow(std::clamp(velocity / 90.0, 0.4, 1.6), 0.45)) : 1.0f;
        for (int k = 2; k < d.n; ++k) {
          d.exc[k] *= 0.8f * lipVel;
          d.rad[k] *= 0.8f;
        }
        mallet = 0.02;
        K = kBlockVelHard ? 5e7 * fastPow(std::clamp(velocity / 90.0, 0.68, 1.8), 2.2) : 5e7;
      } else {
        // The head (cowhide ~3.4 kg/m^2, 48 cm): ~0.3 kg moving at its centre;
        // the bachi (~170 g) in contact 3-6 ms; a hard hit stretches the head:
        // up to a semitone sharp at first (tension modulation, settling in
        // ~0.25 s).
        // (PJ_TAIKO_KA, 1: upper keys >= 70 play the oak bachi rim stroke "ka" (centroid > 1.5 kHz);
        // hold_ damps head strokes into a short "tsuku". OrchestraReview World #10; 0: head only.)
        static const bool kTaikoKa = knob("PJ_TAIKO_KA", 1) > 0;
        if (kTaikoKa && midi >= 70) {
          static const float kKaRatio[6] = {1.0f, 1.62f, 2.38f, 3.15f, 4.22f, 5.45f};
          static const float kKaT60[6] = {0.075f, 0.055f, 0.042f, 0.032f, 0.025f, 0.018f};
          static const float kKaAmp[6] = {0.65f, 1.0f, 0.85f, 0.55f, 0.35f, 0.2f};
          mass = 0.04;
          const double kf = 820.0 * std::exp2((midi - 70) / 12.0);
          struckDef(d, {6, kKaRatio, kKaT60, kKaAmp, 0.0f, 1000, 0.005f}, kf, mass, rng_.next());
          mallet = 0.03; K = 2e8; speed = 3.2 * amp;
        } else {
          mass = 0.3;
          // (PJ_TAIKO_RECIPE 1: the two (0,1) modes' decays in research/steelpan_taiko.md 2.6's order,
          // the in-phase dipole 2.5 s, the radiating monopole 1.35 s; 0: 1.35 and 1.2 s, as before)
          static const bool kRecipe = knob("PJ_TAIKO_RECIPE", 1) > 0;
          float t60[9];
          std::copy(kTaikoT60, kTaikoT60 + 9, t60);
          if (kRecipe) t60[0] = 2.5f, t60[1] = 1.35f;
          struckDef(d, {9, kTaikoRatio, t60, kTaikoAmp, 0.0f, 100, 0.002f}, hz(midi), mass, rng_.next());
          // Where the bachi falls, a share of the radius from the middle: 0.1 for a usual stroke, half as far for one 16 over the player's
          // running mean, twice for one 16 under it, and a slow wander. The table is taken to be at 0.1; the modes' shares go by J_m(j r / R),
          // so an accent is round and deep, a soft filling stroke leaner and more pitched. PJ_TAIKO_PLACE: how much (1; 0: one place).
          static const double kPlace = std::clamp(knob("PJ_TAIKO_PLACE", 1), 0.0, 2.0);
          if (kPlace > 0) {
            static const struct { int m; double j; } kMode[9] = {{0, 2.405}, {0, 2.405}, {1, 3.832}, {2, 5.136}, {0, 5.520}, {3, 6.380}, {1, 7.016}, {4, 7.588}, {2, 8.417}};
            if (taikoMean_ < 0) taikoMean_ = velocity;
            taikoWander_ = 0.8 * taikoWander_ + 0.2 * rng_.sym();
            const double r = std::clamp(0.1 * std::exp2(kPlace * (std::clamp((taikoMean_ - velocity) / 16.0, -1.5, 1.0) + 0.6 * taikoWander_)), 0.03, 0.25);
            taikoMean_ += 0.15 * (velocity - taikoMean_);
            for (int k = 0; k < 9; ++k)
              d.exc[k] *= float(std::clamp(std::cyl_bessel_j(double(kMode[k].m), kMode[k].j * r) / std::cyl_bessel_j(double(kMode[k].m), kMode[k].j * 0.1), 0.2, 2.5));
          }
          // Hard-stroke bachi head tension glide (PJ_TAIKO_GLIDE=1, OrchestraReview World #10):
          // calibrate glideRef to the v120 modal displacement (~0.8 mm) so a fortissimo don starts
          // ~45-55 c sharp and settles over ~0.25 s instead of 7-8 c; 0 restores 3e-3f.
          static const bool kTaikoGlide = knob("PJ_TAIKO_GLIDE", 1) > 0;
          d.glide = 0.12f;
          d.glideRef = kTaikoGlide ? 1.15e-3f : 3e-3f;
          // The bachi: a heavy oak one, 0.32 kg (the owner, 2026-12-26, between 0.25 and 0.35), its wood on the hide (K 2.7e7: research/steelpan_taiko.md 2.3). Its
          // blow is in the skin's upper modes, gone in 0.05-0.2 s, and in the stick's own bending (free-free: 510 Hz x 1,
          // 2.7, 5.1, 8.0, the hand's flesh damping it), the same whichever drum it strikes. (Until 2026-12-26 nine modes
          // to 3.3 x the pitch and no stick; its attack was the clicks of the skin's retuning.) PJ_TAIKO_BACHI (kg),
          // PJ_TAIKO_K, PJ_TAIKO_SLAP (the upper modes), PJ_TAIKO_STICK (the wood; 25: the owner's choice by ear, 12 dB under the first); 0.17, 3e6, 0, 0:
          // as before. PJ_TAIKO_DB: as loud on a phrase as before the stick.
          static const double kBachi = knobFrom("PJ_TAIKO_BACHI", 0.32, 0, true, "a positive bachi mass"),
                              kHide = knobFrom("PJ_TAIKO_K", 2.7e7, 0, true, "a positive contact stiffness"),
                              kSlap = knob("PJ_TAIKO_SLAP", 1.35), kStick = knob("PJ_TAIKO_STICK", 25),
                              kLevel = std::pow(10.0, knob("PJ_TAIKO_DB", -5.5) / 20);
          if (kSlap > 0 || kStick > 0) {
            static const float kUpRatio[3] = {4.35f, 6.1f, 8.7f}, kUpT60[3] = {0.22f, 0.12f, 0.07f}, kUpAmp[3] = {0.16f, 0.15f, 0.13f};
            static const float kWoodHz[4] = {510, 1377, 2600, 4080}, kWoodT60[4] = {0.05f, 0.03f, 0.018f, 0.012f},
                               kWoodAmp[4] = {0.05f, 0.09f, 0.10f, 0.09f};
            if (kStick > 0) d.stiff = 4;
            Rng side(rng_.next());
            for (int k = 0; k < (kStick > 0 ? 7 : 3); ++k) {
              const bool wood = k >= 3;
              const int n = d.n++;
              const float a = wood ? float(kStick) * kWoodAmp[k - 3] : float(kSlap) * kUpAmp[k];
              d.freq[n] = wood ? kWoodHz[k - 3] : float(hz(midi) * kUpRatio[k]);
              d.t60[n] = wood ? kWoodT60[k - 3] : kUpT60[k];
              d.exc[n] = wood ? kWoodAmp[k - 3] : a;  // (how far its tip moves; how loud the wood is is its own)
              d.rad[n] = a;
              d.side[n] = 0.4f * a * ((side.next() >> 63) ? 1 : -1);
            }
            for (int k = 0; k < d.n; ++k) d.rad[k] *= float(kLevel), d.side[k] *= float(kLevel);
          }
          mallet = kBachi; K = kHide; speed = 7.5 * amp;
        }
        s_.damp(vib, kTaikoKa && midi < 70 && hold_ ? 10.0 : 0.0);
      }
      if (own < 0) {
        if (t == ModalModel::kTinkle) {
          const double c = strikeCents(d, fileKey), q = std::exp2(c / 1200);
          for (int k = 0; k < d.n; ++k) d.freq[k] = float(d.freq[k] * q);
          kotoCents_[fileKey] = c;
        }
        s_.setVib(vib, d);
      }
      s_.strike(vib, mallet, speed, K, alpha);
      break;
    }
    case ModalModel::kVibraphone: {
      // research/vibraphone.md: a yarn mallet (~22 g; the wound head stiffens
      // as it is pressed, alpha 2.5): K 2.6e10 a medium one (1.5 ms on the
      // bar), the hardness knob from soft (2.3e9, 3 ms) to hard (~3e11, 0.7 ms).
      // The mallet's material follows the velocity: a soft stroke lands on the
      // yarn alone (softer, longer on the bar, darker), a hard one goes
      // through it to the firm core (harder, shorter, brighter): x0.75 of the
      // hardness at the softest, ~x1.05 at velocity 90, x1.35 at 127
      // (PJ_VIB_VELHARD: how much; 0 = one mallet for all).
      vib = midi - ModalModel::kVibLo;
      if (vib < 0 || vib >= ModalModel::kVibBars) { compassNote(Compass::kSilent, midi, ModalModel::kVibLo, ModalModel::kVibLo + ModalModel::kVibBars - 1); return; }
      s_.damp(vib, 0);
      released_[vib] = false;
      if (s_.energy(vib) < 1e-6) s_.retune(vib, std::exp2(strikeCents(s_.def(vib), fileKey) / 1200));  // (a bar at rest: tuned by ear)
      kotoCents_[fileKey] = 1200 * std::log2(s_.ratio(vib));
      {
        // The mallets: Mike Balter's Pro Vibe series, PJ_VIB_MALLET 21 (yellow
        // cord, hard), 22 (green, medium hard), 23 (blue, medium: the default),
        // 24 (red, soft), 25 (silver, "jazz": very hard, its thin
        // cord over the core firm from the first touch, alpha 2.0; the
        // instrument vibraphone-25r). Hardness factors on K^(1/3.5).
        static const int kMallet = knobInt("PJ_VIB_MALLET", 23, 21, 25);
        const int mallet = std::strcmp(m_.instrument().name, "vibraphone-25r") == 0 ? 25 : kMallet;
        // (All but the softest made harder, so a stroke's bright transient
        // changes quickly into the tone: the "blium".)
        const double base = mallet == 21 ? 2.0 : mallet == 22 ? 1.7 : mallet == 24 ? 0.6 : mallet == 25 ? 2.3 : 1.4;
        const double alpha = mallet == 25 ? 2.0 : 2.5;
        static const double kVel = knob("PJ_VIB_VELHARD", 1.0);
        // (PJ_VIB_SOFT_WARM=1, OrchestraReview Percussion #3: soften soft-velocity yarn contact
        // slightly so pp/mp vibraphone chords glow warmly without metallic clack while mf/ff keep
        // crisp attack; 0 restores -0.25 + 0.6 * w * w.)
        static const bool kSoftWarm = knob("PJ_VIB_SOFT_WARM", 1) > 0;
        const double w = std::clamp(velocity, 1, 127) / 127.0;
        const double h = std::max(0.05, hardness_ * base * (1 + kVel * (kSoftWarm ? -0.35 + 0.70 * w * w : -0.25 + 0.6 * w * w)));
        // (alpha 2.0 against 2.5: K rescaled to the same force at 0.2 mm.)
        const double K = 2.6e10 * std::pow(h, 3.5) * fastPow(2e-4, 2.5 - alpha);
        // Where the mallet lands: never twice on the same spot. The drawn shares (exc) are the free
        // bar's bending shapes at 0.44 of its length (the second mode's share there 0.54 of the
        // first's, drawn 0.55); each stroke lands within +-PJ_VIB_SPOT of the length of it (0.015:
        // +-5 mm on a 35 cm bar), the bending modes' shares following their shapes (the second's
        // +-3 dB there, the fourth's +-2), and off the bar's middle line by a little more or less
        // (the torsion's two modes x1 +-0.3). 0: always the same spot, as before.
        static const double kSpot = knob("PJ_VIB_SPOT", 0.015);
        if (kSpot > 0) {
          static const double kBeta[4] = {4.7300, 7.8532, 10.9956, 14.1372};
          auto phi = [](int n, double x) {
            const double b = kBeta[n], sg = (std::cosh(b) - std::cos(b)) / (std::sinh(b) - std::sin(b));
            return std::cosh(b * x) + std::cos(b * x) - sg * (std::sinh(b * x) + std::sin(b * x));
          };
          const double x0 = 0.44, x = x0 + kSpot * rng_.sym(), tw = 1 + 0.3 * rng_.sym();
          const ModalSet::Def& dv = s_.def(vib);
          float shape[ModalSet::kModes];
          std::copy(dv.exc, dv.exc + ModalSet::kModes, shape);
          for (int k = 0; k < 4; ++k) shape[k] = float(shape[k] * std::fabs(phi(k, x) / phi(k, x0)));
          shape[4] = float(shape[4] * tw);
          shape[5] = float(shape[5] * tw);
          s_.setExcitation(vib, shape);
        }
        // (The yarn's first touch: a linear stiffness beside the law, PJ_VIB_YARNK N/m. The bare law
        // has none at the first touch, so a soft stroke stayed on the bar ever longer and its force
        // rose smoothly from nothing: on the short top bars, whose periods are a few tenths of a
        // millisecond, such a stroke gave next to nothing (velocity 16: F6 -88 dB against F3's -43).)
        static const double kYarnK = knob("PJ_VIB_YARNK", 3e5);  // (a 22 g head on it alone: 0.85 ms at most)
        // (the 25R's thin cord over its firm core: stiffer at the first touch, PJ_VIB_CORDK x the yarn's)
        static const double kCord = knob("PJ_VIB_CORDK", 1.0);
        s_.strike(vib, 0.022, 2.5 * amp, K, alpha, mallet == 25 ? kYarnK * kCord : kYarnK);
        struck(vib, std::min(1.0, double(velocity) / 127));
      }
      break;
    }
    case ModalModel::kSteelpan: {
      // (the tenor C4..F#6, the lower pan E3..B3: build1)
      vib = midi >= 60 ? midi - 60 : midi >= 52 ? 31 + midi - 52 : -1;
      if (vib < 0 || vib >= 39) { compassNote(Compass::kSilent, midi, 52, 90); return; }
      s_.damp(vib, 0);
      if (s_.energy(vib) < 1e-6) s_.retune(vib, std::exp2(strikeCents(s_.def(vib), fileKey) / 1200));  // (a note at rest: tuned by ear)
      kotoCents_[fileKey] = 1200 * std::log2(s_.ratio(vib));
      // A rubber-tipped stick (~30 g, Hertz ~5e6 at v80: 1.5 ms on the note); the lower pan's
      // fatter tip ~2e6. Under PJ_PAN_VOICE (1), the rubber sleeve compresses onto the wood core
      // with velocity (0.25..1.8)^2.2 so soft strokes stay mellow (~3.4 ms at v40) and hard strokes
      // brighten crisply (~0.97 ms at v120; OrchestraReview World #11). 0: fixed K.
      static const bool kPanVoice = knob("PJ_PAN_VOICE", 1) > 0;
      const double baseK = vib < 31 ? 5e6 : 2e6;
      const double velK = kPanVoice ? baseK * fastPow(std::clamp(velocity / 80.0, 0.25, 1.8), 2.2) : baseK;
      s_.strike(vib, 0.03, 2.6 * amp, velK, 1.5);
      {
        // A long note rolled (PJ_PAN_ROLL, 1), as a pannist sustains one: the two sticks in turn while it is held,
        // a note the director says sounds 0.95 s or more (kCueOwnLen: longer than a beat but at the slowest tempi); 13 strokes a second at C4 to 18 at F#6 on
        // the tenor, 10 on the lower pan (its notes ring longer); a phrase's last note's roll slowing out
        // (src/roll.h; PJ_BAR_ROLL_END).
        static const bool kRoll = knob("PJ_PAN_ROLL", 1) > 0, kEnd = knob("PJ_BAR_ROLL_END", 1) > 0;
        const double len = cued_ ? double(cue_.v[kCueOwnLen]) : 0;
        if (kRoll && len >= 0.95) {
          const double u = std::clamp((midi - 60) / 30.0, 0.0, 1.0);
          if (!panRoll_.joins(clock_)) rollV_ = 0;
          panRoll_.begin(clock_, midi, len, midi >= 60 ? 13 + 5 * u : 10, kEnd && cue_.v[kCuePhraseEnd] > 0.5f);
          rollV_ = std::max(rollV_, v);
        } else {
          panRoll_.stop();
        }
      }
      break;
    }
    case ModalModel::kRevCymbal: {
      // The swell: the crash backwards from 2.2 s before its hit, faster for higher keys. (With the
      // release on, the swell still sounding is let go, not cut, and the new one takes the other voice.)
      ModalModel::RevVoice* v = &m_.revV[0];
      if (m_.revRel > 0) {
        for (ModalModel::RevVoice& o : m_.revV)
          if (o.pos >= 0) o.rel = true;
        if (m_.revV[0].pos >= 0) v = m_.revV[1].pos < 0 || m_.revV[1].env < m_.revV[0].env ? &m_.revV[1] : &m_.revV[0];
      }
      v->rate = std::exp2((midi - 60) / 24.0);
      v->pos = std::min(double(m_.rev[0].size() - 1), 2.2 * m_.fs() * v->rate);
      v->wait = 0;
      v->in = 0;
      v->planned = false;
      {  // (the swell planned to its target: from further back in the crash, or later where the crash is too short)
        const SongClock& clk = SongClock::get();
        if (clk.playing && !revPlan_.empty()) {
          if (revPlanAt_ >= revPlan_.size() ||
              (revPlanAt_ > 0 && revPlan_[revPlanAt_ - 1].on >= clk.now - 0.03)) {
            auto it = std::lower_bound(revPlan_.begin(), revPlan_.end(), clk.now - 0.03,
                                       [](const RevSwell& r, double t) { return r.on < t; });
            revPlanAt_ = size_t(it - revPlan_.begin());
          }
          while (revPlanAt_ < revPlan_.size() && revPlan_[revPlanAt_].on < clk.now - 0.03) ++revPlanAt_;
          for (size_t ri = revPlanAt_; ri < revPlan_.size() && revPlan_[ri].on <= clk.now + 0.03; ++ri) {
            const RevSwell& r = revPlan_[ri];
            if (std::fabs(r.on - clk.now) < 0.03) {
              const double want = r.swell * m_.fs() * v->rate, have = double(m_.rev[0].size() - 1);
              v->pos = std::min(want, have);
              v->wait = std::max(0.0, (want - have) / v->rate);
              v->planned = true;
              break;
            }
          }
        }
      }
      // Honor voiceKey(midi, db) directly as a linear gain scaling so layer blend follows velocity alone
      // and direct callers of Performer::voiceKey() get the exact requested dB shift.
      v->gain = (0.3 + amp) * fastPow(10.0, revKeyDb_[midi] / 20.0);
      v->env = 1;
      v->rel = false;
      // The layers: soft, middle, hard strokes, at velocities 40, 88 and 127 (equal-power crossfade
      // between uncorrelated crash layers to avoid -3 dB dips at intermediate velocities; blends by
      // unremapped file velocity in -play when rawVelocity() was supplied).
      const int blendVel = revRawVel_ >= 0 ? revRawVel_ : velocity;
      revRawVel_ = -1;
      v->w[0] = 1; v->w[1] = v->w[2] = 0;
      if (m_.revLayers == 3) {
        const double at[3] = {40, 88, 127}, x = std::clamp(double(blendVel), at[0], at[2]);
        const int l = x < at[1] ? 0 : 1;
        const double u = (x - at[l]) / (at[l + 1] - at[l]);
        v->w[0] = 0;
        v->w[l] = float(std::cos(u * 0.5 * M_PI));
        v->w[l + 1] = float(std::sin(u * 0.5 * M_PI));
      }
      vibOf_[midi] = -1;
      return;
    }
    default:
      return;
  }
  if (vib >= 0) {
    keyOf_[vib] = midi;
    vibOf_[midi] = vib;
    sinceOn_[vib] = 0;
    lastKey_[vib] = midi;
  }
}

void ModalPlayer::noteOff(int midi) {
  if (midi < 0 || midi > 127) return;
  if (m_.type() == ModalModel::kSteelpan || foldsKeys()) {  // (as noteOn folds it)
    const Instrument& in = m_.instrument();
    while (midi < in.lo) midi += 12;
    while (midi > in.hi) midi -= 12;
  }
  held_[midi] = false;
  if (hold_) { pendingOff_[midi] = true; return; }
  pendingOff_[midi] = false;
  if (m_.sfx) {
    m_.sfx->noteOff(midi);
    return;
  }
  const int vib = vibOf_[midi];
  if (m_.type() == ModalModel::kRevCymbal) {
    for (ModalModel::RevVoice& v : m_.revV) {
      if (v.planned) continue;  // (a swell timed to its target goes on to it)
      if (m_.revRel > 0) v.rel = true;
      else v.pos = -1;
    }
    return;
  }
  if (vib < 0) return;
  vibOf_[midi] = -1;
  if (keyOf_[vib] != midi) return;
  keyOf_[vib] = -1;
  switch (m_.type()) {
    case ModalModel::kFiddle:
      m_.bowed[vib].velTo = 0;
      m_.bowed[vib].pressTo = 0;
      m_.bowed[vib].damp = fiddleLift(m_.bowed[vib].f);  // the finger lifts: the string dies in ~0.2 s
      if (bowKey_ == midi) bowKey_ = -1;
      break;
    case ModalModel::kBanjo:
      if (vib < 5) slide_[vib].to = -1;
      if (vib < 5 && clock_ < ringTo_[vib]) { ringTo_[vib] = clock_ + 0.25; break; }  // (it rings on into the slur to come)
      [[fallthrough]];
    case ModalModel::kShamisen:
      s_.damp(vib, 25);  // the left hand lifts
      liftLater(vib);
      break;
    case ModalModel::kSitar:
      s_.damp(vib, 2.5);  // the finger leaves the fret, lying on: a slow fade
      break;
    case ModalModel::kSteelpan:
      panRoll_.release(midi);
      s_.damp(vib, 3);
      break;
    case ModalModel::kVibraphone:
      released_[vib] = true;
      s_.damp(vib, barDamp());  // the damper bar, as far as the pedal lets it
      break;
    default:
      break;  // the rest ring on
  }
}

void ModalPlayer::liftLater(int vib) {
  static const double kLift = knob("PJ_MODAL_LIFT", 0.12);
  if (kLift > 0 && vib >= 0 && vib < ModalSet::kMaxVib) liftAt_[vib] = clock_ + kLift;
}

// The roll's strokes due: each a little lighter than the note's first (x0.75), with the director's line (dyn_) now.
void ModalPlayer::rollStrokes() {
  int from, to;
  double scale;
  static const bool kLog = knob("PJ_ROLL_LOG", 0) > 0;  // (each stroke, for the tests)
  while (panRoll_.due(clock_, rng_, &from, &to, &scale)) {
    const double dyn = std::clamp(0.4 + 0.6 * dyn_ + breathCtl_, 0.2, 1.6);
    const double amp = std::min(1.0, 0.75 * scale * fastPow(rollV_, 1.6) * dyn);
    static const bool kPanVoice = knob("PJ_PAN_VOICE", 1) > 0;
    for (int i = from; i < to; ++i) {
      const int midi = panRoll_.keys()[i], vib = vibOf_[midi];
      if (vib < 0 || !held_[midi]) continue;
      const double baseK = vib < 31 ? 5e6 : 2e6;
      const double velK = kPanVoice ? baseK * fastPow(std::clamp(rollV_ * scale * 127.0 / 80.0, 0.25, 1.8), 2.2) : baseK;
      s_.strike(vib, 0.03, 2.6 * amp, velK, 1.5);
      if (kLog) std::fprintf(stderr, "panstroke %.4f key %d roll\n", clock_, midi);
    }
  }
}

void ModalPlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    const double bdt = m / m_.fs();
    clock_ += bdt;
    for (int v = 0; v < ModalSet::kMaxVib; ++v) sinceOn_[v] += bdt;
    if (panRoll_.active()) rollStrokes();
    if (chikariNext_ > 0 && clock_ >= chikariNext_) {  // (the sitar's)
      const double a = chikariAmp_ * (0.93 + 0.07 * urand());
      for (int c = 4; c < 6; ++c) s_.pluck(m_.strings[c].vib, a, 0.0014, 0.0008, 0.0002, 0.7);
      chikariNext_ = --chikariLeft_ > 0 ? chikariNext_ + chikariStep_ * (1 + 0.02 * urand()) : -1;
    }
    if (m_.type() == ModalModel::kBanjo)
      for (int si = 0; si < 5; ++si) {
        // (A slide: fret by fret, the finger pressed on; a string that rang on for a slur that never came.)
        Slide& sl = slide_[si];
        if (sl.to >= 0 && (keyOf_[si] < 0 || sl.key == sl.to)) sl.to = -1;
        if (sl.to >= 0 && clock_ >= sl.next) {
          sl.key += sl.to > sl.key ? 1 : -1;
          const ModalModel::Str& st = m_.strings[si];
          const double oldLen = st.L * st.f0 / (st.fStop > 0 ? st.fStop : st.f0);
          m_.moveString(si, hz(sl.key));
          banjoTouch(si, BanjoSlur::kSlide, sl.amp, oldLen);
          sl.next += sl.every;
          if (sl.key == sl.to) sl.to = -1;
        }
        if (ringTo_[si] > 0 && clock_ >= ringTo_[si]) {
          ringTo_[si] = 0;
          if (keyOf_[si] < 0) {
            s_.damp(si, 25);
            liftLater(si);
          }
        }
      }
    // A string the finger has let go of, once it has stopped it (0.12 s at 25 /s: 26 dB down): open again,
    // undamped, free to ring in sympathy with the others (and the shamisen's first to its sawari), as a
    // string is once no finger is on it. Before 2026-12-03 it stayed damped and stopped until plucked again.
    if (m_.type() == ModalModel::kBanjo || m_.type() == ModalModel::kShamisen)
      for (size_t si = 0; si < m_.strings.size(); ++si) {
        const int v = m_.strings[si].vib;
        if (v < 0 || v >= ModalSet::kMaxVib || liftAt_[v] <= 0 || clock_ < liftAt_[v]) continue;
        liftAt_[v] = 0;
        if (keyOf_[v] >= 0) continue;  // (struck again meanwhile)
        s_.damp(v, 0);
        const ModalModel::Str& st = m_.strings[si];
        if (st.fStop > 0 && std::fabs(st.fStop / st.f0 - 1) > 1e-4) m_.moveString(int(si), st.f0);
      }
    // The bend (joystick): a sitar's meend pulls the string sideways (only up,
    // to a fourth); the others a semitone either way; a fiddle's vibrato.
    if (keyOf_[0] >= 0 || true) {
      const ModalModel::Type t = m_.type();
      if (t == ModalModel::kSitar || t == ModalModel::kBanjo || t == ModalModel::kShamisen || t == ModalModel::kFiddle ||
          t == ModalModel::kKoto) {
        vib_.turn(bdt, 5.5);  // (the fiddle's wheel, vibwheel.h: the plain turn, read as a sine)
        const double safeRoll = std::isfinite(roll_) ? roll_ : 0.0;
        for (int k = 0; k < 128; ++k) {
          const int v = vibOf_[k];
          if (v < 0) continue;
          if (t == ModalModel::kFiddle) {
            const double rawC = 100 * safeRoll + 100 * vibOut() * vibOrWheel() * 4 * vib_.im() * std::min(1.0, sinceOn_[v] / 0.4);
            const double cents = std::isfinite(rawC) ? std::clamp(rawC, -2400.0, 2400.0) : 0.0;
            m_.bowed[v].fNow = std::clamp(m_.bowed[v].f * std::exp2(cents / 1200), 20.0, m_.fs() / 12.0);
            continue;
          }
          // Do not abort active timed glides (sitar meend, shamisen suri, koto press/ato-oshi) or
          // jump mid-fret during a banjo slide.
          if (clock_ < glideUntil_[v]) continue;
          if (t == ModalModel::kBanjo && v < 5 && slide_[v].to >= 0) continue;
          const ModalModel::Str& sv = m_.strings[v];
          const bool openBanjo = t == ModalModel::kBanjo && sv.fNom > 0 &&
                                 std::fabs(hz(k) / sv.fNom - 1.0) <= 1e-4 &&
                                 (sv.fStop <= 0 || std::fabs(sv.fStop / sv.f0 - 1.0) <= 1e-4);
          const double base = t == ModalModel::kKoto ? kotoRatio_[v]
                              : openBanjo ? 1.0
                                          : hz(k) / (sv.fStop > 0 ? sv.fStop : sv.f0);
          static const double kKotoSpan = knob("PJ_KOTO_WHEEL_HOLD", 1) > 0 ? 200.0 : 100.0;
          static const double kPluckSpan = knob("PJ_MODAL_WHEEL200", 1) > 0 ? 200.0 : 100.0;
          double cents = t == ModalModel::kSitar ? 500 * std::max(0.0, safeRoll)
                         : t == ModalModel::kKoto ? kKotoSpan * safeRoll
                         : (t == ModalModel::kShamisen || t == ModalModel::kBanjo) ? kPluckSpan * safeRoll
                                                                                  : 100 * safeRoll;
          // (A file's mod wheel, General MIDI's vibrato, on the plucked four: the left hand pressing or pulling
          // the string and letting it back, never under the note (a koto's yuri behind the ji, a sitar's pull),
          // up to PJ_MODAL_WHEEL cents at the full wheel (40, as the guitars'; 0: not read, as before 2026-12-04),
          // eased in over the note's first 0.4 s as the fiddle's.)
          static const double kPluckWheel = knob("PJ_MODAL_WHEEL", 40.0);
          if (modWheel_ > 0)
            cents += kPluckWheel * modWheel_ * (0.5 - 0.5 * vib_.re()) * std::min(1.0, sinceOn_[v] / 0.4);
          if (!std::isfinite(cents)) continue;
          // Only when the bend moves (a meend's or an oshide's glide runs on).
          if (std::fabs(cents - lastCents_[v]) < 0.2) continue;
          lastCents_[v] = cents;
          s_.retune(v, base * std::exp2(cents / 1200));
          if (chikariNext_ > 0 && chikariStep_ > 1) chikariNext_ = std::max(chikariNext_, clock_ + 0.7);  // (an alap's: the pull first)
        }
      }
    }
    // The vibraphone's fan: discs on a shaft over the tubes' mouths, open
    // twice a turn: the opening a rectified sine (open, the tube couples to
    // its bar fully; closed, ~15 %). The motor runs by default at the
    // slowest tremolo, 0.7 Hz; the mod wheel speeds it up to 5 Hz (live:
    // K5 its speed, K4 how deep, 0 the discs left open). (Not the voice's
    // vibrato: a vibist sets the motor and leaves it.)
    if (m_.type() == ModalModel::kVibraphone) {
      // (Tests: PJ_FAN the depth, PJ_FANHZ the tremolo's rate, in place of the knobs; PJ_VIB_MODWHEEL=1: also honour modWheel_.)
      static const double kFan = knob("PJ_FAN", -1), kFanHz = knob("PJ_FANHZ", -1), kFanPh = knob("PJ_FANPH", 0);
      static const bool kVibMod = knob("PJ_VIB_MODWHEEL", 1) > 0;
      const double wheel = std::max(flutter_, kVibMod ? modWheel_ : 0.0);
      const double depth = std::clamp(kFan >= 0 ? kFan : fanDepth_, 0.0, 1.0);
      const double rate = kFanHz >= 0 ? kFanHz : std::min(5.0, fanRate_ + 4.3 * std::clamp(wheel, 0.0, 1.0));
      const SongClock& clk = SongClock::get();
      if (!motor_.empty() && kFanHz < 0 && clk.playing) fanPh_ = motorAngle(clk.now);
      else if (depth > 0 && rate > 0) fanPh_ = std::fmod(fanPh_ + M_PI * rate * bdt, 2 * M_PI);
      // Two shafts, the naturals' and the accidentals', on one belt: in step, but the accidentals'
      // set apart by how its pulley was tightened (PJ_FAN_ROWS rad of disc angle, ~11 degrees) and
      // swaying a little against the other once a turn (the belt's give); each disc a few degrees
      // off its shaft's angle (its set screw: PJ_FAN_DISC rad at most, fixed for its seat).
      static const double kRows = knob("PJ_FAN_ROWS", 0.2), kDisc = knob("PJ_FAN_DISC", 0.06);
      const double rowAcc = kRows + 0.15 * kRows * std::sin(fanPh_);
      static const auto kDiscAt = [] {  // (each bar's own draw, once)
        std::array<double, ModalModel::kVibBars> a{};
        for (int v = 0; v < ModalModel::kVibBars; ++v) a[v] = Rng(streamSeed(Stream::kVibBars, uint32_t(v))).sym();
        return a;
      }();
      static const bool kVibFanPhys = knob("PJ_VIB_FAN_PHYS", 1) > 0;
      for (int v = 0; v < ModalModel::kVibBars; ++v) {
        const int pc = (ModalModel::kVibLo + v) % 12;
        const bool acc = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
        const double disc = kDisc * kDiscAt[v];
        const double open = 0.15 + 0.85 * std::fabs(std::cos(fanPh_ + kFanPh + disc + (acc ? rowAcc : 0)));
        const double closed = depth * (1.0 - open);
        s_.setCoupling(v, float(1.0 - closed));
        if (kVibFanPhys && s_.vibAwake(v)) {
          // Closing the butterfly disc constricts the resonator tube mouth: lowers quarter-wave tube
          // resonance ~35 c (pulling the coupled bar fundamental) and adds viscous orifice damping.
          const float fScale = float(std::exp2(-35.0 * closed / 1200.0));
          const float t60Air = s_.def(v).t60[ModalModel::kVibAir];
          const float extraLoss = t60Air > 0 ? float(1.5 * closed * closed * (6.907755 / t60Air)) : 0.0f;
          s_.setModeMod(v, ModalModel::kVibAir, fScale, extraLoss);
        }
      }
    }
    m_.process(out + i, m);
  }
  bool pending = panRoll_.active() || chikariNext_ > 0;
  for (int si = 0; si < 5 && !pending; ++si)
    if (slide_[si].to >= 0 || ringTo_[si] > 0) pending = true;
  for (int v = 0; v < ModalSet::kMaxVib && !pending; ++v)
    if (liftAt_[v] > 0) pending = true;
  blowing_ = pending || !m_.asleep();
}

}  // namespace pajupilli
