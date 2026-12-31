#include "tube.h"
#include "windshape.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

#include "knob.h"
#include "vmath.h"

namespace pajupilli {
namespace {

constexpr double kRho = Bore::kRho, kC = Bore::kC;
constexpr double kMu = 1.85e-5;  // dynamic viscosity of air (Pa s)

// The series length t_a of a side hole (negative), in bore units: Dubos et al.
// 1999 (eq. 74), t the chimney height; closed holes use coth.
double seriesLength(double b, double a, double t, bool closed) {
  const double d = b / a, th = std::tanh(1.84 * t / b);
  return -b * d * d / (1.78 * (closed ? 1 / th : th) + 0.940 + 0.540 * d + 0.285 * d * d);
}

double smoothstep(double s) { return s * s * (3 - 2 * s); }

// A target between closed and open: a shaded or half hole.
bool partialOpening(double t) { return t > 0 && t < 1; }

// Pad height (fraction of the full opening) along a stroke, from the stroke time
// `open` (0 closed .. 1 open). A finger or spring pushing a key closed
// accelerates it into the seat (lands at 2 x the mean speed); an opening key
// leaves the seat and settles gently.
double padShape(double open, bool closing) {
  return closing ? 1 - (1 - open) * (1 - open) : smoothstep(open);
}

// Stroke time that gives the pad height s on a stroke (keeps the pad where it
// is when a key reverses mid-stroke).
double padTime(double s, bool closing) {
  if (closing) return 1 - std::sqrt(std::max(0.0, 1 - s));
  double a = 0, b = 1;
  for (int i = 0; i < 30; ++i) {
    const double m = 0.5 * (a + b);
    (smoothstep(m) < s ? a : b) = m;
  }
  return 0.5 * (a + b);
}

}  // namespace

// Inner end correction of a side hole (Dalmont / Nederveen), delta = b / a.
double innerCorrection(double b, double delta) {
  return b * (0.82 - 0.193 * delta - 1.09 * delta * delta + 1.27 * std::pow(delta, 3) -
              0.71 * std::pow(delta, 4));
}

Tube::Tube(const Instrument& inst) : inst_(inst), fs_(inst.fs), bore_(inst.fs) {
  {
    const double r = 48000 / fs_;
    noiseNorm_ = std::sqrt(1 / r);
    dcPole_ = float(fastPow(0.99935, r));
  }
  kOut_ = knob("PJ_OUT", 0.3);
  kSeries_ = knob("PJ_SERIES", 1);  // closed holes' series length t_a (Dubos)
  // Pad pumping, as a share of a rigid pad landing flat: the felt and skin
  // compress and meet the rim unevenly, so most of the last puff leaks; 0.25
  // puts a medium key click ~24 dB under a mezzo-forte note (by ear: 0..1).
  kPadPump_ = knob("PJ_PADPUMP", 0.25);
  kKeyClick_ = knob("PJ_KEYCLICK", 1);
  // The Boehm flutes' keywork by its size (the concert flute 1, the piccolo 0.55, the alto 1.37, the bass 1.84; the owner,
  // 2026-12-24: "the piccolo flaps should be almost without sound whereas alto and bass flaps have substantial mass and can
  // make a sound"): the tick's modes as 1 / size, ringing as much longer, the thud's cup on its felt lower too, and the
  // tick's strength set by what a soft run gives in -play: its loudest 10 ms 58 dB under the notes for the piccolo
  // (29 before), 19 for the alto (24), ~19 for the bass (16; at 14, and its thud 3 dB stronger, "a bit too much", the owner, 2026-12-24). (The bass's heavy keys land slower under the same finger, and
  // its low, long modes fill the room by themselves: at the alto's rule, size^2 more, they stood 5 dB over the notes.) The
  // thud's and the puff's strength go as the size's cube already, by the hole's area and the pad's way; the piccolo's thin
  // pads seat softly: a third of the puff. PJ_KEYMASS=0: as before.
  const double keySize = inst.kind == Kind::kFlute && !inst.design && knob("PJ_KEYMASS", 1) > 0 ? inst.bore : 1.0;
  kKeyClick_ *= keySize > 1.6 ? 0.27 : keySize * keySize;
  if (keySize < 0.8) kPadPump_ *= 1 / 3.0;
  // (and all of it, the tick, the thud and the puff, the bass's 6 dB down, the alto's 4: the owner, 2026-12-24)
  const double keyDown = keySize > 1.6 ? std::pow(10.0, -6 / 20.0) : keySize > 1.2 ? std::pow(10.0, -4 / 20.0) : 1.0;
  kKeyClick_ *= keyDown;
  kPadPump_ *= keyDown;
  kKeySpread_ = knob("PJ_KEYSPREAD", 3) * 1e-3;
  // The landing thud: the pad goes on into its felt and springs back, pushing
  // the air in the (now sealed) hole into the bore, both ways along the tube.
  // Key cup + finger on the felt ring at ~400 Hz, Q ~1.5 (felt is lossy). Only
  // the pad's middle moves with the cup: 0.15 of a rigid piston (by ear) puts
  // a medium thud ~2 dB under the pad's puff, ~28 dB under a mezzo-forte note.
  kThud_ = 0.15 * knob("PJ_THUD", 1) * (keySize > 1.6 ? 0.7 : 1.0) * keyDown;
  {
    const double f = knob("PJ_THUDF", 400) / keySize, q = 1.5;
    // Release: 0.05 mm of felt preload, peak skin speed x0 w (m/s).
    kRelease_ = knob("PJ_RELEASE", 1) * 0.05e-3 * keySize * keySize * 2 * M_PI * f;  // (a lighter key, held lighter)
    thudCos_ = float(std::cos(2 * M_PI * f / fs_));
    thudSin_ = float(std::sin(2 * M_PI * f / fs_));
    thudDecay_ = float(std::exp(-M_PI * f / (q * fs_)));
  }
  {  // key impact modes: key arm / cup and the tube wall (~2.4, 5.3, 8.2 kHz)
    static const double f[kTickModes] = {2400, 5300, 8200}, tau[kTickModes] = {0.004, 0.0025, 0.0015};
    for (int m = 0; m < kTickModes; ++m) {
      const double fm = std::min(f[m] / keySize, 0.45 * fs_);
      tickCos_[m] = std::cos(2 * M_PI * fm / fs_);
      tickSin_[m] = std::sin(2 * M_PI * fm / fs_);
      tickDecay_[m] = std::exp(-1 / (tau[m] * keySize * fs_));
    }
  }
  kRadOnly_ = int(knob("PJ_RADONLY", 0));  // -1 embouchure only, 1 all but the embouchure
  kHalf_ = knob("PJ_HALFHOLE", 0.25);
  // A shaded or half hole ('h', '1'..'9') rests at its own opening, however the finger came:
  // padShape is a stroke's profile, and as an end state it left a 0.6 hole 0.84 open when the
  // finger came down onto it and 0.65 when it came up (the duduk's G4 +124 c after A4, +5 c
  // after G4). The rest opening is the one the calibration has always measured (from rest,
  // as if come up): smoothstep of the target. For a finger that is physical: the digit is
  // how far the fingertip's edge has slid across the hole (tenths of its width), and the
  // area a straight edge uncovers on a round hole, (th - sin th) / 2 pi, is within 0.04 of
  // smoothstep everywhere (0.3: 0.25 against 0.22; 0.6: 0.63 against 0.65). 2: the target
  // read as the area itself (moves every shaded note's calibration). 0: as before.
  kEndShape_ = knob("PJ_HOLE_ENDSHAPE", 1);
}

void Tube::setGeometry(const std::function<double(double)>& diameter, double exciteX, double endX, bool closed) {
  diam_ = diameter;
  endX_ = endX;
  bore_.setBore(diameter, exciteX, endX, closed, inst_.design != nullptr);
  ec_ = bore_.embCell();
}

void Tube::addHole(double x, double b, double t, double padH, double padR, int flags, bool present) {
  Hole& h = hole_[nHoles_++];
  h = Hole();
  h.x = x;
  h.b = b;
  h.t = t;
  h.padH = padH;
  h.padR = padR;
  h.perforated = flags & kPerforated;
  h.finger = flags & kFingerHole;
  h.normallyClosed = flags & kNormallyClosed;
  h.present = present;
}

void Tube::finishHoles() {
  const double dx = bore_.dx(), x0 = bore_.x0();
  const double kHoleComp = knob("PJ_HOLECOMP", 2), kOpenTa = knob("PJ_OPENTA", 0.8);
  for (int i = 0; i < nHoles_; ++i) {
    Hole& h = hole_[i];
    h.cell = h.present ? std::clamp(int((h.x - x0) / dx), ec_ + 1, bore_.footCell() - 1) : -1;
    if (h.present) h.a = 0.5 * diam_(h.x);
  }
  for (int i = 0; i < nHoles_; ++i) {
    Hole& h = hole_[i];
    if (!h.present) continue;
    const double a = h.a, delta = h.b / a;
    const double tm = h.b * delta * (1 + 0.207 * std::pow(delta, 3)) / 8;
    // The grid puts the hole at the cell centre. A hole moved up by d sounds
    // like one with a chimney longer by ~d S_h / S: keep the note. An open
    // hole's series length t_a (negative, Dubos) can't shorten the waveguide's
    // interfaces (stability), but for the first open hole it acts much as the
    // hole moved up by ~|t_a| (kOpenTa): it joins the offset. kHoleComp: with a
    // lattice of open holes below, d S_h / S alone corrects only about half.
    // Both fitted with tools/fitgrid.py against tools/tmm.py: 1.4 cents rms
    // over the first three resonances of every instrument's fingerings.
    const double d = h.x - (x0 + (h.cell + 0.5) * dx);
    const double sh = M_PI * h.b * h.b, sb = M_PI * a * a;
    const double taOpen = seriesLength(h.b, a, h.t, false);
    h.tSeries = std::max(1e-3 * inst_.bore, h.t + innerCorrection(h.b, delta) + tm +
                                                kHoleComp * (d + kOpenTa * taOpen) * sh / sb);
    h.tClosed = h.t + tm - 0.05 * h.b;  // closed chimney, with its matching volume
    h.taClosed = seriesLength(h.b, a, h.t, true);
    h.tRad = 0.6133 * h.b;
  }
  // The cells with holes, for their nonlinear losses (the designed instruments;
  // the flute family is calibrated without them).
  // x2: the flow separates at both ends of the chimney (Dalmont et al. 2002 give a
  // loss per end; by ear and the clarinet's upper clarion). The oboe's 1.5 (its Design): at 2
  // the last open hole of its lowest notes choked, the large flow's loss venting it too little:
  // C#4 slurred to B3 landed 17-27 c flat for 80-200 ms at dynamics 0.5-0.6 (26 of 52 lead-ins),
  // until a kick (a pad's puff, the breath) knocked it loose; at 1.5 all in tune (2026-12-04).
  kHoleNl_ = inst_.design ? knob("PJ_HOLENL", inst_.design->holeNl > 0 ? inst_.design->holeNl : 2) : 0;
  // The flow's amplitude over several periods (ms; 0: each 16-sample block's own mean |q|, as
  // before 2026-12-03). A block is a fraction of a period: its mean |q| swung with the phase
  // the block fell on, the losses stepped every block against the note's period, and the note
  // was modulated at fs / 16 (3 kHz): lines at 3 kHz +- k f0, the shawm's G4 and D5 had
  // 1824 Hz (3000 - 3 x 392, 3000 - 2 x 588) at -8 dB of the note, not periodic.
  kLossTau_ = knob("PJ_HOLENLTAU", 10) * 1e-3;
  nLossCells_ = 0;
  for (int i = 0; i < nHoles_; ++i) {
    if (!hole_[i].present || kHoleNl_ <= 0) continue;
    bool dup = false;
    for (int k = 0; k < nLossCells_; ++k) dup |= lossCell_[k] == hole_[i].cell;
    if (!dup) {
      lossR_[nLossCells_] = lossAcc_[nLossCells_] = lossEnv_[nLossCells_] = 0;
      lossCell_[nLossCells_++] = hole_[i].cell;
    }
  }
}

void Tube::restHoles(const char* pattern) {
  setHoles(pattern);
  for (int i = 0; i < nHoles_; ++i) {
    Hole& h = hole_[i];
    h.open = h.target;
    if (kEndShape_ > 0) {
      h.strokeTarget = h.oFrom = h.target;
      h.sFrom = restShape(h.target);
    }
  }
  updateHoles(0);
}

void Tube::addRadiators(bool window, double windowX) {
  // Listener 1 m in front of the player's face (x along the instrument from
  // the top, y forward). In the second register the embouchure and the open holes
  // move air in antiphase (mode 2): opposite the middle of the flute they cancel
  // the fundamental by ~14 dB and those notes sounded thin.
  const double lx = knob("PJ_LX", 0.0), ly = knob("PJ_LY", 1.0);
  nRad_ = 0;
  int kind = -1;
  auto addRad = [&](int cell, double x) {
    const double dist = std::hypot(x - lx, ly);
    radX_[nRad_] = float(x);
    radKind_[nRad_] = kind;
    radGain1_[nRad_] = float(kRho / (4 * M_PI) * fs_);
    radCell_[nRad_] = cell;
    radDelay_[nRad_] = std::clamp(int(std::lround(dist / kC * fs_)), 0, kOutRing - 1);  // (the ring's length: 7 m at 48 kHz)
    radGain_[nRad_] = float(kRho / (4 * M_PI * dist) * fs_);
    ++nRad_;
  };
  if (window) addRad(-1, windowX);
  kind = -2;
  if (bore_.branch(bore_.footCell()).g > 0) addRad(bore_.footCell(), endX_);
  for (int i = 0; i < nHoles_; ++i) {
    if (!hole_[i].present) continue;
    bool dup = false;
    for (int j = 0; j < i; ++j) dup |= hole_[j].present && hole_[j].cell == hole_[i].cell;
    kind = i;
    if (!dup) addRad(hole_[i].cell, hole_[i].x);
  }
}

void Tube::setHoles(const char* pattern, double fingerSpeed) {
  fingerSpeed_ = std::clamp(fingerSpeed, 0.25, 4.0);
  // Holes left out of the pattern are open (a flute fingering without the 17th
  // hole leaves the B foot's C key open).
  const int n = int(std::strlen(pattern));
  for (int i = 0; i < nHoles_; ++i) {
    if (!hole_[i].present) continue;
    const char c = i < n ? pattern[i] : 'o';
    hole_[i].atRest = hole_[i].open == hole_[i].target;
    // ('1'..'9': a finger shading the hole, its edge that many tenths of the way off it: a player's half-hole
    // slid to tune the note, as the shehnai's komal notes are.)
    hole_[i].target = c == 'x' ? 0 : c == 'h' ? (hole_[i].finger ? kHalf_ : 0.5) : c >= '1' && c <= '9' ? 0.1 * (c - '0') : 1;
    hole_[i].glideStroke = 0;
  }
  findHoverHole();
  if (glide_ != 0) {
    // The holes starting a stroke, in the order the fingers reach them.
    int idx[64], k = 0;
    for (int i = 0; i < nHoles_ && k < 64; ++i) {
      const Hole& h = hole_[i];
      if (!h.present || h.target == h.open) continue;
      // (to or from a partial opening: the way by the openings, as updateHoles reads it)
      const bool partial = kEndShape_ > 0 && (partialOpening(h.target) || partialOpening(h.strokeTarget));
      const bool opening = partial ? restShape(h.target) > holeShape(h, h.open) : h.target > h.open;
      // (A stroke to begin: the hole at rest, or going the other way. Until 2026-12-20 the other way alone: a hole closed since
      // the start counts as opening, so a glide's first opening of it popped open in 10 ms.)
      if (h.closing == opening || h.atRest) idx[k++] = i;
    }
    const bool up = glide_ > 0;
    std::sort(idx, idx + k, [&](int a, int b) { return up ? hole_[a].x > hole_[b].x : hole_[a].x < hole_[b].x; });
    const double g = std::abs(glide_);
    for (int j = 0; j < k; ++j) {
      hole_[idx[j]].glideWait = g * j / k;
      hole_[idx[j]].glideStroke = std::max(0.010, 1.5 * g / k);
    }
    glide_ = 0;
  }
}

// The fingering's first vent: the first open (or shaded) finger hole down the bore under a closed one (the thumb's hole, the
// highest, counts as any). None: no flattement. A vessel (the ocarina: one Helmholtz cavity, every open hole an
// inertance in parallel on it, where it sits nearly indifferent): the smallest open hole, a sub-hole, the finest
// control (its share of the open area the depth).
void Tube::findHoverHole() {
  int prev = -1, found = -1;
  if (static const bool kDbg3 = knob("PJ_FLATT_DEBUG", 0) > 2; kDbg3) {
    if (++saidHoles_ % 500 == 0) {
      std::fprintf(stderr, "%s holes %d:", inst_.name, nHoles_);
      for (int i = 0; i < nHoles_; ++i) std::fprintf(stderr, " [%d x%.0f t%.2f f%d p%d]", i, hole_[i].x * 1e3, hole_[i].target, int(hole_[i].finger), int(hole_[i].present));
      std::fprintf(stderr, "\n");
    }
  }
  if (std::strcmp(inst_.family, "ocarina") == 0) {
    for (int i = 0; i < nHoles_; ++i)
      if (hole_[i].present && hole_[i].finger && hole_[i].target == 1 && (found < 0 || hole_[i].b < hole_[found].b)) found = i;
  }
  double px = -1;
  while (std::strcmp(inst_.family, "ocarina") != 0) {  // (the finger holes in order down the bore)
    int nx = -1;
    for (int i = 0; i < nHoles_; ++i)
      if (hole_[i].present && hole_[i].finger && hole_[i].x > px && (nx < 0 || hole_[i].x < hole_[nx].x)) nx = i;
    if (nx < 0) break;
    if (prev >= 0 && hole_[prev].target == 0 && hole_[nx].target > 0) { found = nx; break; }  // (open, or shaded: its open part)
    prev = nx;
    px = hole_[nx].x;
  }
  if (found != hoverHole_) {
    hoverMoved_ = hoverMoved_ || hoverGap_ > 0;
    hoverHole_ = found;
    if (static const bool kDbg = knob("PJ_FLATT_DEBUG", 0) > 1; kDbg) {
      char t[64] = {};
      for (int i = 0; i < nHoles_ && i < 63; ++i) t[i] = hole_[i].target == 0 ? 'x' : hole_[i].target == 1 ? 'o' : '~';
      std::fprintf(stderr, "%s vent: %s -> hole %d\n", inst_.name, t, found);
    }
  }
}

void Tube::setHover(double near) {
  static const double kMin = knobFrom("PJ_FLATT_GAP", 0.4, 0, true, "a gap (mm)") * 1e-3;  // (the nearest the player may go; its ear sets how near, Player)
  findHoverHole();  // (the fingering may have come by restHoles, or a cut's or a trill's own: found again each block)
  kHoverMin_ = kMin;
  const double g = near <= 0 || hoverHole_ < 0 ? 0 : kHoverFar_ * std::pow(kHoverMin_ / kHoverFar_, std::min(near, 1.0));
  const bool same = std::abs(g - hoverGap_) < 0.002 * std::max(g, hoverGap_);  // (within 0.2 %: no recompute)
  if (!same) {
    hoverGap_ = g;
    hoverMoved_ = true;
  }
  if (static const bool kDbg = knob("PJ_FLATT_DEBUG", 0) > 1; kDbg && hoverHole_ >= 0) {
    if (++saidHover_ % 200 == 0) {
      const Hole& h = hole_[hoverHole_];
      const double g0 = hoverGap_;
      hoverGap_ = 0;
      const Branch b0 = holeBranch(h);
      hoverGap_ = g0;
      const Branch b1 = holeBranch(h);
      std::fprintf(stderr, "%s hover hole %d x %.1f mm b %.2f mm tSeries %.2f mm gap %.2f mm: g %.3g -> %.3g, rs %.3g -> %.3g, open %.2f\n", inst_.name, hoverHole_,
                   h.x * 1e3, h.b * 1e3, h.tSeries * 1e3, g0 * 1e3, b0.g, b1.g, b0.rs, b1.rs, h.open);
    }
  }
}

void Tube::windShape(WindShape* s) const {
  // (from the lips: a flute's lie past its cork. The bore as its cells have it: diam_ is good only while the model is
  // being built, it looks at its maker's own variables)
  const double dx = bore_.dx(), top = inst_.kind == Kind::kFlute ? bore_.x0() + (ec_ + 0.5) * dx : 0.0;
  s->end = float(endX_ - top);
  s->transverse = inst_.kind == Kind::kFlute;
  s->bore.clear(), s->holes.clear();
  constexpr int kPoints = 200;
  for (int i = 0; i <= kPoints; ++i) {
    const double x = top + s->end * i / kPoints;
    const int cell = std::clamp(int((x - bore_.x0()) / dx), 0, bore_.footCell());
    s->bore.push_back(float(std::sqrt(4 * bore_.area(cell) / M_PI)));
  }
  for (int i = 0; i < nHoles_; ++i) {
    const Hole& h = hole_[i];
    if (h.present) s->holes.push_back({float(h.x - top), float(h.b), float(h.padR), h.finger, h.normallyClosed});
  }
}

int Tube::holeOpenings(float* open, int most) const {
  int k = 0;
  for (int i = 0; i < nHoles_ && k < most; ++i)
    if (hole_[i].present) open[k++] = float(std::clamp(holeShape(hole_[i], hole_[i].open), 0.0, 1.0));
  return k;
}

double Tube::holeShape(const Hole& h, double o) const {
  // A key's stroke (to 0 or 1) runs along padShape, its stroke time o its own: the
  // profile's ends are the target's opening either way.
  if (kEndShape_ <= 0 || !partialOpening(h.strokeTarget)) return padShape(o, h.closing);
  // A stroke to a partial opening: o runs on the rest openings' scale from where it starts
  // (oFrom, opening sFrom) to the target, and ends at the target's own opening (restShape)
  // whichever way the finger came. Opening, the rest scale is the opening stroke's own
  // profile (smoothstep), as it always was: the finger rolls back off the hole as far as it
  // goes. (Its whole S over the shorter way instead, a finger settling, moved the duduk's
  // F4 calibration from dynamics 0.40..1.00 to 0.45..0.50: every shading digit's start.)
  // Closing, the finger comes down onto the hole's rim: the stroke's profile (accelerating
  // into its place, u^2, as a pad into its seat) from where it starts to the target's
  // opening; from open that is the old closing curve, ending where it should.
  const double T = h.strokeTarget, sEnd = restShape(T);
  if (o == T || T == h.oFrom) return sEnd;
  if (!h.closing && kEndShape_ < 2) return smoothstep(o);
  const double u = std::clamp((o - h.oFrom) / (T - h.oFrom), 0.0, 1.0);
  const double p = h.closing ? u * u : smoothstep(u);
  return h.sFrom + (sEnd - h.sFrom) * p;
}

double Tube::restShape(double t) const {
  return kEndShape_ >= 2 ? t : smoothstep(t);
}

double Tube::restTime(double s) const {
  return kEndShape_ >= 2 ? s : padTime(s, false);
}

Branch Tube::holeBranch(const Hole& h) const {
  Branch br;
  const double sh = M_PI * h.b * h.b;
  const double vc = sh * h.tClosed;  // closed chimney volume
  const double s = holeShape(h, h.open);
  if (s < 1e-4) { br.vol = vc; return br; }
  if (h.finger) {
    // A finger slides off (or half-holes) the hole: the open part is a smaller
    // hole of the same chimney, the rest stays a closed volume. Its inertance
    // grows as the opening narrows (~1 / area): smooth from closed to open.
    const double be = h.b * std::sqrt(s), she = sh * s;
    const double delta = be / h.a;
    const double ts = h.tSeries + innerCorrection(be, delta) - innerCorrection(h.b, h.b / h.a);
    br.g = she / (kRho * std::max(ts, 1e-4));
    br.rr = 1.5 * kRho * kC / she;
    br.hl = she / (kRho * 0.6133 * be);
    br.vol = vc * (1 - s);
    if (hoverGap_ > 0 && hoverHole_ >= 0 && std::abs(h.x - hole_[hoverHole_].x) < 0.010) {
      // (flattement: the fingertip hovering over the open part, a pad's radial slot, setHover; over a double
      // hole's two halves, both under the one fingertip)
      const double rp = std::max(kHoverPad_, 1.3 * be), lnr = std::log(rp / be);
      br.g = she / (kRho * (std::max(ts, 1e-4) + be * be * lnr / (2 * hoverGap_)));
      br.rs = 6 * kMu * lnr / (M_PI * hoverGap_ * hoverGap_ * hoverGap_);
    }
    return br;
  }
  const double hp = s * h.padH;
  // Pad as a radial slot of height hp between the cup and the rim.
  const double lnr = std::log(h.padR / h.b);
  double dpad = h.b * h.b * lnr / (2 * hp);
  if (h.perforated) {  // Dalmont 2001: the perforation shortens the pad's effect
    const double q = 3.4e-3, e = 3.6e-3;
    const double de = 1.64 * h.b / q - 0.15 * h.b / h.padR - 1.1 + e * h.b / (q * q);
    dpad /= 1 + 5 * fastPow(de, -1.35) * fastPow(hp / h.b, -0.2);
  }
  const double ts = h.tSeries + dpad;
  br.g = sh / (kRho * ts);
  br.rs = 6 * kMu * lnr / (M_PI * hp * hp * hp);
  br.rr = 1.5 * kRho * kC / sh;
  br.hl = sh / (kRho * h.tRad);
  br.vol = vc * dpad / (dpad + h.tSeries + h.tRad);
  return br;
}

double Tube::keyDelay() {
  return kKeySpread_ * keyRng_.unit();
}

void Tube::updateHoles(double dtBlock) {
  bool moved = dtBlock == 0 || hoverMoved_;
  hoverMoved_ = false;
  nPumping_ = 0;
  // Several fingers put down (or lifted) "together" move 0..3 ms apart: each
  // stroke that starts with others in the same direction waits a random delay.
  int closers = 0, openers = 0;
  for (int i = 0; i < nHoles_; ++i) {
    const Hole& h = hole_[i];
    closers += h.target < h.open && !h.closing;
    // (A pad closed since the start opens on its own: a note from silence is
    // fragile at the top of the bass, and the calibration starts from there.)
    openers += h.target > h.open && h.closing;
  }
  for (int i = 0; i < nHoles_; ++i) {
    Hole& h = hole_[i];
    h.padIn = 0;
    if (!h.present) continue;
    // (A target changed to or from a partial opening: the stroke's time is put on the new
    // target's scale, the hole where it is.)
    const bool partial = kEndShape_ > 0 && (partialOpening(h.target) || partialOpening(h.strokeTarget));
    const bool retarget = partial && h.target != h.strokeTarget;
    if (h.open == h.target && !retarget) { h.wait = 0; continue; }
    // A finger pushes a key in ~10 ms (faster when the key is struck harder), a
    // spring moves it back in ~16 ms (Almeida et al. 2009). Normally closed keys
    // (trills, G#, Eb) open by finger and close by spring. Fingers on holes
    // move both ways.
    bool opening = h.target > h.open;
    double sNow = -1;
    if (partial) {
      sNow = holeShape(h, h.open);
      const double sEnd = restShape(h.target);
      if (sNow == sEnd) {  // already there
        h.open = h.oFrom = h.strokeTarget = h.target;
        h.sFrom = sEnd;
        h.wait = 0;
        moved = true;
        continue;
      }
      opening = sEnd > sNow;
    }
    const bool newStroke = h.closing == opening || dtBlock == 0 || h.glideStroke > 0;
    if (newStroke || retarget) {  // a new stroke (or reversal): keep the pad where it is
      if (sNow < 0) sNow = holeShape(h, h.open);
      if (kEndShape_ > 0) {
        h.strokeTarget = h.target;
        h.sFrom = sNow;
      }
      h.closing = !opening;
      // (A stroke to a partial opening: its time runs on the rest openings' scale.)
      h.open = kEndShape_ > 0 && partialOpening(h.target) ? restTime(sNow) : padTime(sNow, h.closing);
      h.oFrom = h.open;
    }
    if (newStroke) {
      const bool byFinger = h.finger || opening == h.normallyClosed;
      // Fingers never land together: each stroke differs by up to +-15 %.
      const double jitter = 1 + 0.3 * (keyRng_.unit() - 0.5);
      h.stroke = (byFinger ? 0.010 / fingerSpeed_ : 0.016) * jitter;
      h.wait = 0;
      if ((h.closing ? closers : openers) > 1 && dtBlock > 0) h.wait = keyDelay();
      if (h.glideStroke > 0) {  // a glide: slowly, one finger after another
        h.stroke = h.glideStroke * jitter;
        h.wait = h.glideWait;
        h.glideStroke = 0;
      }
    }
    if (h.wait > 0) {
      h.wait -= dtBlock;
      continue;
    }
    const double o0 = h.open;
    if (opening && h.held && dtBlock > 0 && kThud_ > 0 && !h.finger) {
      // The pad leaves its seat: the felt the finger (or the spring) held
      // compressed ~0.05 mm springs back and the skin pulls air out of the
      // hole: the thud's mirror, a small suction both ways along the tube.
      // (A pad resting closed since the start is only lightly held.)
      const double sh0 = M_PI * h.b * h.b;
      h.thRe = 0;
      h.thIm = float(kThud_ * kRelease_ * sh0);
      thudLeft_ = int(0.03 * fs_);
    }
    h.held = false;
    const double step = dtBlock / h.stroke;
    h.open = opening ? std::min(h.target, h.open + step) : std::max(h.target, h.open - step);
    moved = true;
    if (dtBlock <= 0) continue;
    // Pad pumping: the air between the pad and the hole's rim can leave only
    // through the slot under the pad; the rest goes into the bore. Near the seat
    // the slot's viscous resistance (~1 / h^3) wins and the stroke's last
    // fraction of a millimetre pushes (or, opening, pulls) a puff into the tube.
    // (A finger: the soft pad of the fingertip, the same way.)
    const double sh = M_PI * h.b * h.b;
    const double a = h.a;
    const double zin = kRho * kC / (2 * M_PI * a * a);  // the bore, both ways
    const double lnr = std::log(h.padR / h.b);
    double vin = 0, hPrev = holeShape(h, o0) * h.padH;
    constexpr int kSub = 8;
    for (int k = 1; k <= kSub; ++k) {
      const double hk = holeShape(h, o0 + (h.open - o0) * k / kSub) * h.padH;
      const double hm = std::max(0.5 * (hk + hPrev), 1e-6);
      const double rs = 6 * kMu * lnr / (M_PI * hm * hm * hm);
      vin += -sh * (hk - hPrev) * rs / (rs + zin);
      hPrev = hk;
    }
    h.padIn = kPadPump_ * (h.finger ? 0.5 : 1) * vin / dtBlock;
    ++nPumping_;
    if (h.finger) continue;  // no felt, no metal
    // The pad lands: a tick from the key and the tube, ~ the landing speed.
    if (h.open == 0 && h.closing && kThud_ > 0) {
      const double v = 2 * h.padH / h.stroke;  // landing speed (m/s)
      h.thRe = float(kThud_ * v * sh);
      h.thIm = 0;
      h.held = true;
      thudLeft_ = int(0.03 * fs_);  // 30 ms: ~-80 dB
    }
    if (h.open == 0 && h.closing && kKeyClick_ > 0) {
      const double v = 2 * h.padH / h.stroke;   // m/s
      const double size = h.padR / 9.5e-3;      // bigger keys ring lower and louder
      for (int m = 0; m < kTickModes; ++m) {
        static const double kAmp[kTickModes] = {1.0, 0.6, 0.35};
        tickIm_[m] += kKeyClick_ * 0.01 * v * size * kAmp[m];
      }
    }
  }
  if (!moved) return;
  for (int i = 0; i < nHoles_; ++i) {
    const int c = hole_[i].cell;
    if (c < 0 || !hole_[i].present) continue;
    bool first = true;
    for (int j = 0; j < i; ++j) first &= !(hole_[j].present && hole_[j].cell == c);
    if (!first) continue;
    bool any = false;
    const Branch sum = cellBranch(c, &any);
    if (!any) {
      bore_.s.q[c] = 0;
      bore_.s.l[c] = 0;
    }
    bore_.setBranch(c, sum);
  }
  bore_.update();
}

Branch Tube::cellBranch(int c, bool* any) {
  Branch sum, part[kMaxHoles];
  int idx[kMaxHoles];
  int n = 0;
  for (int j = 0; j < nHoles_; ++j)
    if (hole_[j].present && hole_[j].cell == c) { idx[n] = j; part[n++] = holeBranch(hole_[j]); }
  for (int j = 0; j < n; ++j) { sum.g += part[j].g; sum.vol += part[j].vol; }
  {  // A closed hole's negative series length, in step with its chimney
    // volume (which keeps the cell within the scheme's stability limit):
    // fading with openness alone, a closing pad made the bass blow up.
    double ta = 0;
    for (int k = 0; k < n; ++k) {
      const Hole& h = hole_[idx[k]];
      ta += h.taClosed * part[k].vol / (M_PI * h.b * h.b * h.tClosed);
    }
    bore_.setSeries(c, kSeries_ * ta);
  }
  *any = sum.g > 0;
  if (sum.g > 0) {
    double il = 0, area = 0;
    for (int j = 0; j < n; ++j) {
      if (part[j].g == 0) continue;
      const double w = part[j].g / sum.g;
      sum.rs += w * w * part[j].rs;
      sum.rr += w * w * part[j].rr;
      il += w * w / part[j].hl;
      area += kRho * kC / part[j].rr * 1.5;  // open area (rr = 1.5 rho c / S)
    }
    sum.hl = 1 / il;
    for (int k = 0; k < nLossCells_; ++k)
      if (lossCell_[k] == c) {
        // Cd 0.6 (vena contracta); the open area of the cell's holes.
        lossK_[k] = kHoleNl_ * kRho / (2 * 0.36 * area * area) * 8 / (3 * M_PI);
        sum.rs += lossR_[k];
      }
  }
  return sum;
}

void Tube::holeLosses() {
  if (kHoleNl_ <= 0) return;
  for (int k = 0; k < nLossCells_; ++k) {
    // Mean |q| over the block x pi / 2: the flow's amplitude.
    const double blk = lossAcc_[k] / 16 * M_PI / 2;
    lossAcc_[k] = 0;
    lossEnv_[k] += (kLossTau_ > 0 ? 1 - std::exp(-16 / (fs_ * kLossTau_)) : 1) * (blk - lossEnv_[k]);
    const double r = lossK_[k] * lossEnv_[k];
    if (std::fabs(r - lossR_[k]) <= 0.1 * lossR_[k] + 1e3) continue;
    lossR_[k] = r;
    bool any = false;
    const Branch b = cellBranch(lossCell_[k], &any);
    if (any) bore_.setBranchNow(lossCell_[k], b);
  }
}

void Tube::settle() {
  for (int i = 0; i < nHoles_; ++i) {
    Hole& h = hole_[i];
    if (!h.present) continue;
    h.open = h.target;
    h.wait = 0;
    if (kEndShape_ > 0) {
      h.strokeTarget = h.oFrom = h.target;
      h.sFrom = restShape(h.target);
    }
  }
  updateHoles(0);
}

void Tube::process(float* out, int n) {
  processLoop(out, n, [this] { return sample(); }, [this] { controlStep(); }, [this] { settle(); });
}

void Tube::resetAir() {
  std::memset(&bore_.s, 0, sizeof(bore_.s));
  // The holes' nonlinear losses live in the coefficients: start them afresh too.
  for (int k = 0; k < nLossCells_; ++k) {
    lossAcc_[k] = lossR_[k] = lossEnv_[k] = 0;
    bool any = false;
    const Branch b = cellBranch(lossCell_[k], &any);
    bore_.setBranchNow(lossCell_[k], b);
  }
  std::fill(outRing_, outRing_ + kOutRing, 0.0f);
  std::fill(radPrev_, radPrev_ + kMaxHoles + 2, 0.0f);
  std::fill(radPrev2_, radPrev2_ + kMaxHoles + 2, 0.0f);
  dcX_ = dcY_ = 0;
  // (the parts sent to the room have filters of their own, fed the same samples: not finite once, they stayed so and the
  // part silent for the rest of the render. What waits for the room keeps its length, in step with the output.)
  std::fill(aimNow_, aimNow_ + kMaxHoles + 2, 0.0f);
  std::fill(aimDcX_, aimDcX_ + kMaxHoles + 2, 0.0f);
  std::fill(aimDcY_, aimDcY_ + kMaxHoles + 2, 0.0f);
  beamLp_[0] = beamLp_[1] = spreadLow_ = 0;
  ringX_[0] = ringX_[1] = ringY_[0] = ringY_[1] = ringAirLp_ = 0;
  for (auto& b : aimBuf_)
    for (float& v : b) if (!std::isfinite(v)) v = 0;
  for (auto& b : spreadBuf_)
    for (float& v : b) if (!std::isfinite(v)) v = 0;
}

void Tube::stepBore(float* pOld, float* jIn) {
  const double dt = 1 / fs_;
  if (roomPos_ < roomN_) pRoom_ = room_[roomPos_++];
  if (roomLpG_ > 0) {
    double x = pRoom_;
    for (auto& z : roomLpZ_) {  // (transposed direct form II)
      const double y = roomLpG_ * x + z[0];
      z[0] = 2 * roomLpG_ * x - roomLpA1_ * y + z[1];
      z[1] = roomLpG_ * x - roomLpA2_ * y;
      x = y;
    }
    pRoom_ = float(x);
  }
  bore_.step(ec_, pOld, jIn, pRoom_);
  for (int k = 0; k < nLossCells_; ++k) lossAcc_[k] += std::fabs(bore_.s.q[lossCell_[k]]);
  if (nPumping_ > 0)  // pads pushing air into the tube (key clicks)
    for (int i = 0; i < nHoles_; ++i) {
      const Hole& hl = hole_[i];
      if (hl.padIn != 0) bore_.s.p()[hl.cell] += float(hl.padIn * dt / bore_.compliance(hl.cell));
    }
  if (thudLeft_ > 0) {  // landing thuds
    --thudLeft_;
    for (int i = 0; i < nHoles_; ++i) {
      Hole& hl = hole_[i];
      if (hl.thRe == 0 && hl.thIm == 0) continue;
      bore_.s.p()[hl.cell] += float(hl.thRe * dt / bore_.compliance(hl.cell));
      const float re = hl.thRe, im = hl.thIm;
      hl.thRe = thudDecay_ * (re * thudCos_ - im * thudSin_);
      hl.thIm = thudDecay_ * (re * thudSin_ + im * thudCos_);
      if (thudLeft_ == 0) hl.thRe = hl.thIm = 0;
    }
  }
}

float Tube::radiate(double windowQ) {
  for (int r = 0; r < nRad_; ++r) {
    const int c = radCell_[r];
    if (kRadOnly_ != 0 && (kRadOnly_ == -1) != (c == -1)) continue;
    float add;
    {
      // d/dt of the mean of the last two flows: a zero at Nyquist, so a pad
      // closing (stiff, trapezoidal) does not click at 24 kHz.
      float q = c == -1 ? float(windowQ) : bore_.s.q[c];
      if (wallOn_ && c == bore_.footCell()) {
        static const bool kSolo = knob("PJ_SAX_WALL_SOLO", 0) > 0;  // (measures: the wall's own sound alone)
        q = kSolo ? wallQ_ : q + wallQ_;
      } else if (wallOn_) {
        static const bool kSolo = knob("PJ_SAX_WALL_SOLO", 0) > 0;
        if (kSolo) q = 0;
      }
      add = radGain_[r] * 0.5f * (q - radPrev2_[r]);
      radPrev2_[r] = radPrev_[r];
      radPrev_[r] = q;
    }
    outRing_[(outPos_ + radDelay_[r]) & (kOutRing - 1)] += add;
    if (aim_) aimNow_[r] = fold_ ? add : add * (radGain1_[r] / radGain_[r]);  // (its sound at 1 m, now)
  }
  const float y = outRing_[outPos_];
  outRing_[outPos_] = 0;
  return y;
}

float Tube::finish(float y) {
  float ticks = 0;
  for (int m = 0; m < kTickModes; ++m) {  // key impact ticks
    const double re = tickRe_[m], im = tickIm_[m];
    tickRe_[m] = tickDecay_[m] * (re * tickCos_[m] - im * tickSin_[m]);
    tickIm_[m] = tickDecay_[m] * (re * tickSin_[m] + im * tickCos_[m]);
    y += float(im);
    ticks += float(im);
  }
  if (aim_) {  // (each opening's sound for the room, DC-blocked as the output; the ticks with the last)
    if (aimBuf_[0].size() >= 1 << 15)  // (nobody takes them: played without a room)
      for (int r = 0; r < nRad_; ++r) aimBuf_[r].clear();
    aimTrim_ += aimTrimA_ * (aimTrimTo_ - aimTrim_);
    for (int r = 0; r < nRad_; ++r) {
      const float v = aimNow_[r] * aimTrim_ + (r == nRad_ - 1 ? ticks : 0.0f);
      aimNow_[r] = 0;
      const float d = v - aimDcX_[r] + dcPole_ * aimDcY_[r];
      aimDcX_[r] = v;
      aimDcY_[r] = d;
      if (r == beamFoot_) {  // (the bell's highs beamed: their own parts)
        float low, band[2];
        beamSplit(float(d * kOut_), &low, band);
        aimBuf_[r].push_back(low);
        for (int b = 0; b < beamBands_; ++b) aimBuf_[nRad_ + b].push_back(band[b]);
      } else {
        aimBuf_[r].push_back(float(d * kOut_));
      }
    }
    if (beamFoot_ >= 0 && aimBuf_[nRad_].size() >= 1 << 15)
      for (int b = 0; b < beamBands_; ++b) aimBuf_[nRad_ + b].clear();
  }
  outPos_ = (outPos_ + 1) & (kOutRing - 1);
  // DC blocker (~5 Hz).
  const float yd = y - dcX_ + dcPole_ * dcY_;
  dcX_ = y;
  dcY_ = yd;
  const float out = float(yd * kOut_);
  if (spread_) {
    if (spreadBuf_[0].size() >= 1 << 15)  // (nobody takes them: played without a room)
      for (auto& b : spreadBuf_) b.clear();
    spreadLow_ += spreadA_ * (out - spreadLow_);
    const float high = out - spreadLow_;
    float sum = 0;
    for (int j = 0; j < kSpread; ++j) {
      spreadW_[j] += spreadX_ * (spreadTo_[j] - spreadW_[j]);
      const float p = spreadW_[j] * high;
      spreadBuf_[j].push_back(p);
      sum += p;
    }
    spreadBuf_[kSpread].push_back(out - sum);  // (the lows, and what the weights leave)
  }
  return out;
}

void Tube::spreadOn(double radius, uint64_t seed, int axis, double floor) {
  spread_ = true;
  spreadRng_.reseed(seed);
  spreadA_ = float(1 - std::exp(-2 * M_PI * 400 / fs_));
  spreadX_ = float(1 - std::exp(-1 / (0.003 * fs_)));
  auto rnd = [this]() { return spreadRng_.sym(); };
  for (int j = 0; j < kSpread; ++j) {
    const double a = 2 * M_PI * (j + 0.1 * rnd()) / kSpread;  // (even round the rim: the drum's image stays where it stands)
    spreadPlace_[3 * j] = float(radius * std::cos(a));
    spreadPlace_[3 * j + 1] = float(radius * std::sin(a));
    spreadPlace_[3 * j + 2] = 0;
    // (its lobe: out round the drum, a little up; strength 0.8)
    double d[3] = {std::cos(a) + 0.15 * rnd(), std::sin(a) + 0.15 * rnd(), 0.5};
    const double nn = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    for (int k = 0; k < 3; ++k) spreadLobe_[4 * j + k] = float(d[k] / nn);
    spreadLobe_[4 * j + 3] = 0.8f;
    if (axis > 0) {
      double u[3] = {0.35 * std::cos(a), 0.35 * std::sin(a), 1};
      if (axis == 2) {
        u[1] = 1; u[2] = 0.35 * std::sin(a);
        // (the bass drum's head stands: its rim round a circle in x and z)
        spreadPlace_[3 * j + 1] = 0;
        spreadPlace_[3 * j + 2] = float(radius * std::sin(a));
      }
      const double un = std::sqrt(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]);
      for (int k = 0; k < 3; ++k) spreadLobe_[4 * j + k] = float(u[k] / un);
      spreadLobe_[4 * j + 3] = float(10 + floor);
    }
    spreadW_[j] = spreadTo_[j] = 1.0f / kSpread;
  }
  spreadLobe_[4 * kSpread + 2] = 1;  // (the middle: no lobe)
}

void Tube::hit() {
  if (!spread_) return;
  auto rnd = [this]() { return spreadRng_.sym(); };
  double w[kSpread], sum = 0;
  for (int j = 0; j < kSpread; ++j) sum += (w[j] = std::exp(0.9 * (rnd() + rnd())));
  for (int j = 0; j < kSpread; ++j) spreadTo_[j] = float(w[j] / sum);
}

void Tube::aimOn(int backHole) {
  if (spread_ || nRad_ == 0) return;
  if (!aim_ && inst_.kind == Kind::kFlute) {
    // The openings of the piccolo, the alto and the bass flute as loud together as the point they were calibrated as: the
    // mean over every key and six rooms (booth .. church), 2026-12-23, else 1.1, 1.0 and 1.9 dB over it. Key by key they
    // stray from that by 1.3 .. 1.6 dB rms, the concert flute by 1.4 (its own openings untrimmed, as approved).
    const double over = std::strcmp(inst_.name, "piccolo") == 0 ? 1.1 : std::strcmp(inst_.name, "alto") == 0 ? 1.0 : std::strcmp(inst_.name, "bass") == 0 ? 1.9 : 0.0;
    for (int r = 0; r < nRad_; ++r) radGain1_[r] *= float(std::pow(10.0, -over / 20));
  }
  aim_ = true;
  aimTrimA_ = float(1 - std::exp(-1 / (0.01 * fs_)));
  aimBack_ = backHole;
  setPose(50 * M_PI / 180, 0, 0);
}

void Tube::beamOn(int bands, double fc1, double n1, double fc2, double n2, double lowLobe, double refDown, double fsFeed) {
  if (spread_ || bands < 1) return;
  if (aim_) {
    beamFoot_ = -1;
    for (int r = 0; r < nRad_; ++r)
      if (radKind_[r] == -2) beamFoot_ = r;
    if (beamFoot_ < 0) return;
  }
  beamBands_ = std::min(bands, 2);
  beamOut_ = fsFeed > 0 && !aim_;
  const double fc[2] = {fc1, fc2}, nn[2] = {n1, n2};
  const double c = std::cos(refDown);  // (straight ahead, the bell as at rest)
  for (int b = 0; b < beamBands_; ++b) {
    beamA_[b] = float(1 - std::exp(-2 * M_PI * fc[b] / (fsFeed > 0 ? fsFeed : fs_)));
    beamN_[b] = float(std::max(0.5, nn[b]));
    beamG_[b] = float(1 / std::pow(0.5 * (1 + c), beamN_[b]));
  }
  beamLowLobe_ = float(lowLobe);
  if (aim_) setPose(refDown, 0, 0);  // (its rest: the room's reference)
  else setBellPose(refDown, 0);
}

void Tube::beamSplit(float x, float* low, float* band) {
  beamLp_[0] += beamA_[0] * (x - beamLp_[0]);
  *low = beamLp_[0];
  if (beamBands_ == 2) {
    beamLp_[1] += beamA_[1] * (x - beamLp_[1]);
    band[0] = beamG_[0] * (beamLp_[1] - beamLp_[0]);
    band[1] = beamG_[1] * (x - beamLp_[1]);
  } else {
    band[0] = beamG_[0] * (x - beamLp_[0]);
  }
}

void Tube::ringOn(double hz, double q, double order, double up, double airHz, double airOrder) {
  if (spread_ || aim_ || beamBands_) return;
  beamBands_ = airHz > 0 ? 2 : 1, beamOut_ = true, ring_ = true;
  ringAirA_ = airHz > 0 ? 1 - std::exp(-2 * M_PI * airHz / 48000.0) : 0.0;
  beamN_[1] = float(std::max(0.25, airOrder)), beamG_[1] = 1;  // (straight ahead: 1 on its axis)
  // (the band: a two-pole band-pass, 1 and in phase at hz, so that the rest, the sound less the band, has nothing there
  // and the two together are the sound itself)
  const double w = 2 * M_PI * hz / 48000.0, al = std::sin(w) / (2 * std::max(0.3, q));
  ringB_ = al / (1 + al), ringA1_ = -2 * std::cos(w) / (1 + al), ringA2_ = (1 - al) / (1 + al);
  beamN_[0] = float(std::max(0.25, order));
  beamG_[0] = float(1 / std::pow(0.5 * (1 + std::cos(up)), beamN_[0]));
  ringUp_ = up;
  beamLowLobe_ = 0;
  const float axis[2][3] = {{0, 1, 0}, {0, float(std::cos(up)), float(std::sin(up))}};
  for (int j = 0; j < 2; ++j) {
    for (int c = 0; c < 3; ++c) aimPlace_[3 * j + c] = 0, aimLobe_[4 * j + c] = axis[j][c];
    aimLobe_[4 * j + 3] = j == 1 ? -beamN_[0] : 0.0f;  // (0: all round; below 0: a beam of that order, src/room.h setParts)
  }
  if (beamBands_ == 2) {
    for (int c = 0; c < 3; ++c) aimPlace_[6 + c] = 0, aimLobe_[8 + c] = axis[0][c];
    aimLobe_[11] = -beamN_[1];
  }
  ++aimMoved_;
}

void Tube::ringChestOn(double below) {
  if (!ring_ || ringChest_) return;
  ringChest_ = true;
  const int k = 1 + beamBands_;
  aimPlace_[3 * k] = 0, aimPlace_[3 * k + 1] = 0, aimPlace_[3 * k + 2] = float(-below);
  aimLobe_[4 * k] = 0, aimLobe_[4 * k + 1] = 1, aimLobe_[4 * k + 2] = 0, aimLobe_[4 * k + 3] = 0;  // (all round)
  ++aimMoved_;
}

void Tube::ringPlace(double x) {
  if (!ring_) return;
  for (int j = 0; j < parts(); ++j) aimPlace_[3 * j] += float(x);
  setFar(true);
  ++aimMoved_;
}

void Tube::feedRing(const float* x, int n, const float* chest) {
  if (!ring_) return;
  if (aimBuf_[0].size() >= 1 << 15)  // (nobody takes them: played without a room)
    for (int b = 0; b < parts(); ++b) aimBuf_[b].clear();
  for (int i = 0; i < n; ++i) {
    // (nothing not finite into the ring's own state: it would not come out again)
    const float c = ringChest_ && chest && std::isfinite(chest[i]) ? chest[i] : 0.0f;
    if (ringChest_) aimBuf_[1 + beamBands_].push_back(c);
    const double in = std::isfinite(x[i]) ? double(x[i]) - c : 0.0, y = ringB_ * (in - ringX_[1]) - ringA1_ * ringY_[0] - ringA2_ * ringY_[1];
    ringX_[1] = ringX_[0], ringX_[0] = in, ringY_[1] = ringY_[0], ringY_[0] = y;
    double rest = in - y;
    if (beamBands_ == 2) {  // (the air: the rest's highs, ahead)
      ringAirLp_ += ringAirA_ * (rest - ringAirLp_);
      aimBuf_[2].push_back(float(rest - ringAirLp_));
      rest = ringAirLp_;
    }
    aimBuf_[0].push_back(float(rest));
    aimBuf_[1].push_back(float(beamG_[0] * y));
  }
}

void Tube::feedBeam(const float* x, int n) {
  if (aim_ || !beamBands_ || ring_) return;  // (a ring's sound comes from outside: feedRing)
  if (aimBuf_[0].size() >= 1 << 15)  // (nobody takes them: played without a room)
    for (int b = 0; b <= beamBands_; ++b) aimBuf_[b].clear();
  for (int i = 0; i < n; ++i) {
    float low, band[2];
    beamSplit(x[i], &low, band);
    aimBuf_[0].push_back(low);
    for (int b = 0; b < beamBands_; ++b) aimBuf_[1 + b].push_back(band[b]);
  }
}

void Tube::setBellPose(double down, double side, const double* at) {
  if (aim_ || !beamBands_ || ring_) return;
  const double cd = std::cos(down), sd = std::sin(down), cs = std::cos(side), ss = std::sin(side);
  const double u[3] = {ss * cd, cs * cd, -sd};
  for (int j = 0; j <= beamBands_; ++j) {
    for (int c = 0; c < 3; ++c) {
      // (at the player's place, as before: the bell 45 cm ahead moved a held note's harmonics
      // through the reflections' combs, a G4 4 dB down, and a moving bell flanged; the beam turns)
      // (at: only its small way from its rest, the trombone's within 10 cm, slowly, as the bassoon's)
      aimPlace_[3 * j + c] = at ? float(at[c]) : 0.0f;
      aimLobe_[4 * j + c] = float(u[c]);
    }
    aimLobe_[4 * j + 3] = j == 0 ? beamLowLobe_ : -beamN_[j - 1];
  }
  ++aimMoved_;
}

void Tube::setRingPose(double down, double side) {
  if (!ring_) return;
  const double e = ringUp_ - down, cs = std::cos(side), ss = std::sin(side);
  const double ring[3] = {ss * std::cos(e), cs * std::cos(e), std::sin(e)}, air[3] = {ss * std::cos(down), cs * std::cos(down), -std::sin(down)};
  for (int c = 0; c < 3; ++c) {
    aimLobe_[4 + c] = float(ring[c]);
    if (beamBands_ == 2) aimLobe_[8 + c] = float(air[c]);
  }
  ++aimMoved_;
}

void Tube::foldOn() {
  if (!aim_) return;
  fold_ = true;
  setSeated(0, 0);
}

void Tube::setSeated(double side, double ahead) {
  if (!aim_ || !fold_) return;
  using V = std::array<double, 3>;  // (x the listener's right, y towards the listener, z up; from the lips at rest)
  auto cross = [](const V& a, const V& b) { return V{a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; };
  auto unit = [](V v) { const double n = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); for (double& c : v) c /= n; return v; };
  auto along = [](const V& p, const V& d, double k) { return V{p[0] + k * d[0], p[1] + k * d[1], p[2] + k * d[2]}; };
  const double k = endX_ / BassoonFold::kEnd;
  // At rest: the wing joint's top ahead of the lips, the axis up, 22 degrees to the listener's right and 13 ahead; the
  // boot's bottom then 0.28 m to the listener's left of the lips and 0.86 m under them.
  static const V up0 = unit({std::tan(22 * M_PI / 180), std::tan(13 * M_PI / 180), 1});
  const V wing = {0.05 * k, 0.25 * k, -0.06 * k}, boot = along(wing, up0, -(BassoonFold::kTurn - BassoonFold::kCrook) * k);
  const V front0 = unit({-up0[0] * up0[1], 1 - up0[1] * up0[1], -up0[2] * up0[1]}), across0 = cross(front0, up0);
  // The turn that takes the bell there (Rodrigues; the axis's two directions never near opposite).
  const V up = unit(along({side, ahead, 0}, up0, BassoonFold::kBell * k)), w = cross(up0, up);
  const double c = up0[0] * up[0] + up0[1] * up[1] + up0[2] * up[2];
  auto turned = [&](const V& v) { const V a = cross(w, v); return along(along(v, a, 1), cross(w, a), 1 / (1 + c)); };
  const V front = turned(front0);
  for (int r = 0; r < nRad_; ++r) {
    const double x = radX_[r] / k;
    V p;  // (from the boot's bottom, at rest)
    if (x < BassoonFold::kCrook) {  // (on the bocal: from the lips to the wing joint)
      const double u = x / BassoonFold::kCrook;
      for (int i = 0; i < 3; ++i) p[i] = u * wing[i] - boot[i];
    } else if (x <= BassoonFold::kTurn) {
      p = along({0, 0, 0}, up0, (BassoonFold::kTurn - x) * k);
    } else {
      p = along(along({0, 0, 0}, across0, BassoonFold::kGap * k), up0, (x - BassoonFold::kTurn) * k);
    }
    const bool bell = radKind_[r] == -2;
    if (!bell) p = along(p, front0, 0.022 * k);  // (a hole opens on the wood)
    const V at = turned(p), &dir = bell ? up : front;
    for (int i = 0; i < 3; ++i) aimPlace_[3 * r + i] = float(boot[i] + at[i]), aimLobe_[4 * r + i] = float(dir[i]);
    aimLobe_[4 * r + 3] = bell ? 0.25f : 0.2f;
  }
  ++aimMoved_;
}

void Tube::setPose(double down, double side, double turn) {
  if (!aim_ || fold_) return;
  // The axis (top to foot), the instrument's front (where its front holes look: out and up),
  // the face's forward (it bows with the instrument, by 0.7 of its tilt past 45 degrees).
  const double cd = std::cos(down), sd = std::sin(down), cs = std::cos(side), ss = std::sin(side);
  double u[3] = {ss * cd, cs * cd, -sd}, f[3] = {ss * sd, cs * sd, cd};
  const double bow = 0.7 * (down - M_PI / 4);
  double h[3] = {std::sin(turn) * std::cos(bow), std::cos(turn) * std::cos(bow), -std::sin(bow)};
  if (transverse_) {
    // (held across: the axis to the player's right, the listener's left when facing them; the
    // foot dipping by `down`; the face forward; the holes up, a little out)
    const double u1[3] = {-cs * cd, ss * cd, -sd}, h1[3] = {std::sin(turn), std::cos(turn), 0};
    const double n = std::sqrt(0.09 + 1.0);
    const double f1[3] = {0.3 * ss / n, 0.3 * cs / n, 1 / n};
    for (int c = 0; c < 3; ++c) { u[c] = u1[c]; h[c] = h1[c]; f[c] = f1[c]; }
  }
  for (int r = 0; r < nRad_; ++r) {
    const int k = radKind_[r];
    const double x = radX_[r];
    // (a hole opens on the bore's surface, ~12 mm off its axis; the embouchure at the lips)
    const double off = k >= 0 ? (k == aimBack_ ? -0.012 : 0.012) : 0.0;
    const double* dir = k == -1 ? h : k == -2 ? u : f;
    const double sg = k >= 0 && k == aimBack_ ? -1 : 1;
    const float a = k == -1 ? 0.35f : k == -2 ? 0.25f : 0.2f;
    for (int c = 0; c < 3; ++c) {
      aimPlace_[3 * r + c] = float(x * u[c] + off * f[c]);
      aimLobe_[4 * r + c] = float(sg * dir[c]);
    }
    aimLobe_[4 * r + 3] = a;
  }
  if (beamFoot_ >= 0)  // (the bell's beamed highs: at the foot, along the axis)
    for (int b = 0; b < beamBands_; ++b) {
      const int j = nRad_ + b;
      for (int c = 0; c < 3; ++c) {
        aimPlace_[3 * j + c] = aimPlace_[3 * beamFoot_ + c];
        aimLobe_[4 * j + c] = float(u[c]);
      }
      aimLobe_[4 * j + 3] = -beamN_[b];
    }
  ++aimMoved_;
}

const float* Tube::takePart(int n, int j) {
  if ((aim_ || beamBands_) && j >= 0 && j < parts()) {
    std::vector<float>& p = aimBuf_[j];
    spreadOut_.assign(n, 0.0f);
    const int have = int(p.size()), m = std::min(n, have);
    std::copy(p.end() - m, p.end(), spreadOut_.end() - m);
    p.clear();
    return spreadOut_.data();
  }
  if (!spread_ || j < 0 || j > kSpread) return nullptr;
  std::vector<float>& p = spreadBuf_[j];
  spreadOut_.assign(n, 0.0f);
  const int have = int(p.size()), m = std::min(n, have);
  std::copy(p.end() - m, p.end(), spreadOut_.end() - m);
  p.clear();
  return spreadOut_.data();
}

}  // namespace pajupilli
