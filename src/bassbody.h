// The double bass's body in real time (research/double_bass.md; designed by
// tools/bassbody.py, which writes bassbody_data.h):
//
//   - the top and the back plate, each a 16 x 8 grid of masses in the outline
//     of a bass (the masses outside it stay at rest: the ribs hold the edge);
//     the bass bar is in the top's masses and stiffness along its line;
//   - the sound post: rigid (its mass in the plates' masses), from the top, a
//     little behind the bridge's treble foot, to the back: its two ends move
//     together, and it passes whatever force that takes;
//   - the air inside: a column of 16 cells along the body, each with its own
//     pressure, the air moving between them (the body's standing waves); the
//     f-holes' plugs open from the bridge's cell.
//
// Each plate is three sets of 8 rows of 16 float32s (one AVX-512 register a
// row): displacement, velocity, and the forces collected each sample (the
// plate's stiffness from 13 neighbours, the feet, the post, the air). Then
// v += F / m dt, w += v dt (leapfrog; the grid's highest resonance, 7.2 kHz,
// is well under the scheme's limit at 48 kHz, fs / pi).
//
// The grid is the body's definition; it runs as its modes (bodymodes.h: the same response from
// the feet's forces to everything read here, within -58 dB, at a thirteenth (the bass, the
// cello) to a sixtieth (the violin's four steps a sample) of the cost). PJ_BODY_GRID=1 runs the
// grid itself.
#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "bassbody_data.h"
#include "bodymodes.h"

namespace pajupilli {

// A body's design (tools/bassbody.py -emit): the double bass (bassbody_data.h), the cello
// (cellobody_data.h, tools/bassbody.py -cello) or the viola (violabody_data.h, -viola), the same grid.
struct BodyData {
  const float (*topK)[bassdata::kNY][bassdata::kNX];
  const float (*topInvM)[bassdata::kNX];
  const float (*backK)[bassdata::kNY][bassdata::kNX];
  const float (*backInvM)[bassdata::kNX];
  float nodeArea;
  const float* rowY;
  const float* colX;
  const float* airK;
  const float* slugArea;
  float slugInv, plugArea, plugInvM, postBehind;
  int bridgeI, bassJ, trebleJ;
  // The two sides' difference: up to where the top is small against the wavelength, and where
  // its patches average out (Hz; the bass 250 and 700, a smaller body higher).
  float sideLo, sideHi;
  // Steps per sample: a small body's grid (the viola's) has resonances up to ~15 kHz, at the
  // leapfrog's limit at 48 kHz (fs / pi): two steps of half the time each hold it to 30 kHz.
  int substeps = 1;
  float depth = 0.20f;  // the ribs' height (m): the top's and the back's distance, the air's passage across
  // The air's losses that grow with frequency (s): its motion is driven by the pressure plus
  // this x the pressure's rate of change, which damps a resonance at f to Q = 1 / (2 pi f x this)
  // at most. What the f-holes radiate grows with the frequency squared, and so does what the
  // air loses on the walls of a narrow body. Without it the one slice of air at the f-holes
  // bounces on their plugs with almost no loss (the viola: at 4.9 kHz, Q over 1000): every note
  // with an overtone there (D#4, E4, F4, B4, F5) rang with a metallic shine. 0: none.
  float airHf = 0;
  // The f-holes are long: each opens from this many cells of its half of the air (1: the
  // bridge's cell alone; 3: that and its two neighbours, a quarter, a half and a quarter of the
  // hole: a viola's 78 mm holes over its 26 mm cells). Opening from one thin slice, the hole's
  // air and the slice made a resonance of their own (Viola.md, finding 7).
  int holeCells = 1;
};
extern const BodyData kBassBodyData, kCelloBodyData, kViolaBodyData, kViolinBodyData;

class BassBody {
 public:
  explicit BassBody(double fs, const BodyData& data = kBassBodyData);
  void reset();
  // One sample: the bridge feet's forces on the top (N, outward positive).
  // Returns the body's radiated sound: the acceleration of the volume it
  // displaces (top + back + f-holes: a monopole).
  float step(float bassFoot, float trebleFoot) {
    if (dirty_) prepare();
    if (modes_) return stepModes(bassFoot, trebleFoot);
    float a;
    if (d_.substeps == 1) {
      a = stepOne(bassFoot, trebleFoot);
    } else {
      a = 0;
      float h = 0;
      for (int k = 0; k < d_.substeps; ++k) {
        a += stepOne(bassFoot, trebleFoot);
        h += fhole_;
      }
      fhole_ = h / float(d_.substeps);
      a /= float(d_.substeps);
    }
    feet_[0] = w_[0][d_.bassJ + kPad][d_.bridgeI + kPad];
    feet_[1] = w_[0][d_.trebleJ + kPad][d_.bridgeI + kPad];
    feet_[2] = v_[0][d_.bassJ + kPad][d_.bridgeI + kPad];
    feet_[3] = v_[0][d_.trebleJ + kPad][d_.bridgeI + kPad];
    return a;
  }
  // The feet's motion (for the bridge): displacement and velocity.
  float bassFootW() const { return feet_[0]; }
  float trebleFootW() const { return feet_[1]; }
  float bassFootV() const { return feet_[2]; }
  float trebleFootV() const { return feet_[3]; }
  // Something besides the plates moves the feet too, both alike (Bass: the neck's and the whole body's
  // bending): until the next step, the feet read this much further (m) and faster (m/s).
  void moveFeet(float w, float v) {
    feet_[0] += w; feet_[1] += w;
    feet_[2] += v; feet_[3] += v;
  }
  // What a close microphone at an f-hole hears: the air plugs' own flow's
  // acceleration (not cancelled by the plates, as it is far away).
  float fholeSound() const { return fhole_; }
  // The f-holes' air (the grid's own, or the modes' after setPlugs), for the
  // flow's own losses and turbulence (Bass::setFhole, an exploration): each plug's velocity (m/s, outward;
  // [0] the bass side's), the pressure inside at it (Pa) the step before, and a pressure added at it from
  // the next step on (Pa, outward), held until set again.
  bool grid() const { return !modes_; }
  // The modes with the plugs as inputs and outputs too (BodyModes::plug): the f-holes' flow then runs on the modes.
  void setPlugs(bool on) { plugs_ = on; dirty_ = true; }
  float plugVel(int s) const { return plugV_[s]; }
  float plugPress(int s) const { return plugPh_[s]; }
  float plugArea() const { return d_.plugArea; }
  void pushPlugs(float p0, float p1) { push_[0] = p0; push_[1] = p1; }
  // What differs between the two sides of the bass (add to one ear, take
  // from the other): see step().
  float sideSound() const { return side_; }
  // How the body's motion lies in space: the moments of the volume it displaces (top, back and
  // f-holes), as the sound each sends along its axis over and above the whole volume's (the
  // return value of step(), heard alike all round): k = 0 across the body (towards the treble
  // side), 1 along it (towards the tail), 2 out of the top (the top and the f-holes against the
  // back). A resonance that moves the two halves of the top against each other, or pumps the air
  // in at one f-hole and out at the other, displaces no volume: it is heard only through these,
  // with opposite signs to its two sides. Each resonance has its own share of the four, so each
  // overtone of a note goes out into the room in its own directions.
  float dipole(int k) const { return dip_[k]; }
  // Losses: a decay rate for all motion (1/s), and one that grows with
  // frequency (the wood's internal friction: a share of the stiffness force,
  // as its rate of change; s).
  void setDamping(double rate, double stiff, double air = 14) {
    rate_ = float(rate); stiff_ = float(stiff); airRate_ = float(air);
    dirty_ = true;
  }
  double dampRate() const { return rate_; }
  double dampStiff() const { return stiff_; }
  double dampAir() const { return airRate_; }
  // Another instrument of the same design: its plates this much stiffer (x; its wood
  // resonances move by the square root of it) and its air (the ribs a little higher or lower).
  void setVariation(double plates, double air) { plateK_ = float(plates); airKs_ = float(air); dirty_ = true; }
  double plateVariation() const { return plateK_; }
  // The f-holes' size: their air's inverse mass x h (larger holes, lighter air in them: A0 higher; a luthier's way to
  // move A0, where a stiffer air soon only presses the walls). In the grid and the modes alike.
  void setHoles(double h) { holeK_ = float(h); dirty_ = true; }
  double holeVariation() const { return holeK_; }
  double airVariation() const { return airKs_; }
  // A0, the air's (Helmholtz) resonance, Hz, were the air's stiffness this (x the design's): the mode below 700 Hz that
  // sends the most out of the f-holes (from the modes, bodymodes.h, whether this body runs as them or as its grid).
  double airHz(double air) const;
  void dumpModes(double air) const;
  // B1-, the first strong wood mode at the bridge, Hz: the mode from 1.3 to 2.6 x A0 that moves the bass foot the most
  // (its velocity from the bass foot's force).
  double b1Hz(double air) const;
  // The modes for the damping and build set (found once for each, bodymodes.h; else at the next
  // step). The body is put at rest when they change.
  void prepare();
  bool modal() const { return modes_ != nullptr; }
  // The grid itself (true) or its modes (false), whatever PJ_BODY_GRID says (tests, A/B).
  void setGrid(bool on) { grid_ = on ? 1 : 0; dirty_ = true; }
  int modeCount() const { return modes_ ? modes_->modes : 0; }
  // Each mode's own lobes (PJ_BODY_LOBES; the owner, 2026-12-06: "in all strings instruments, the different overtones
  // from the resonance body resonate in different directions of the concert hall -- this makes an important addition
  // to their livelyhood and beauty"). The grid's moments give each mode a direction only to first order and only as
  // the coarse grid's patches move (the violin's spread across directions under 2.6 dB at any frequency, the cello's
  // 0.1 dB above 4 kHz; a real body's 10 to 20 dB above ~1 kHz, its pattern another from one resonance to the next:
  // Weinreich's directional tone colour, JASA 1997; Bissinger; Meyer). Here each mode is given lobes of its own: to
  // first order (three more shares along the axes of dipole()) and second (five, quadrupoles in the same axes:
  // Room::lobes2), drawn for each instrument (Rng by seed: Stream::kBodyLobes), each order's strength growing with
  // the body's size against the wavelength (ka, a half the top's length): the first g1 = G x / sqrt(1 + x^2), x =
  // ka / 2, the second g2 = G x^2 / (1 + x^2), x = ka / 3; and the mode scaled by 1 / sqrt(1 + g1^2 + g2^2), so its
  // power over all directions is its own as before (what the hall gathers alike: the same timbre; where each
  // overtone goes: its own). gain: G (0: none). The grid (PJ_BODY_GRID) has none.
  void setLobes(uint64_t seed, float gain) { lobeSeed_ = seed; lobeGain_ = gain; buildLobes(); }
  // What the instrument sends into the room, as the modes give it: the shares of the far sound (step()'s), the f-hole
  // microphone's, the bass foot's velocity (a pickup) and its rate of change (the top's microphone). The lobes are of
  // each mode's share of that whole: its overtones go out in its own directions whichever way they were picked up.
  void setLobeMix(float far, float hole, float pickup, float top) {
    if (far == mix_[0] && hole == mix_[1] && pickup == mix_[2] && top == mix_[3]) return;
    mix_[0] = far; mix_[1] = hole; mix_[2] = pickup; mix_[3] = top;
    buildLobes();
  }
  bool lobesWanted() const { return lobeGain_ > 0; }
  float lobe(int k) const { return lobe_[k]; }    // (k 0 .. 7: the parts, on the scale of the mix (setLobeMix))
  // The mix heard alike all round, less what went into the lobes: two first-order shelves (x as is without lobes).
  float shelf(float x) {
    if (lobes_.empty()) return x;
    for (int o = 0; o < 3; ++o) {
      shelfLp_[o] = shelfP_[o] * shelfLp_[o] + (1 - shelfP_[o]) * x;
      x = shelfLp_[o] + shelfA_[o] * (x - shelfLp_[o]);
    }
    return x;
  }

 private:
  static constexpr int kLobeOut = 8;  // (the eight parts)
  struct alignas(64) LobeGroup { BodyModes::v16 wr[kLobeOut], wi[kLobeOut]; };
  std::vector<LobeGroup> lobes_;
  uint64_t lobeSeed_ = 0;
  float lobeGain_ = 0;
  float mix_[4] = {1, 0, 0, 0};
  float lobe_[kLobeOut] = {};
  // The part of the body's sound no mode carries (the feet's own path to the outputs and the low-passes' states: the
  // many overlapping modes above the grid's, damped and at once; PJ_BODY_LOBES_RES): octave bands from the first
  // order's onset, each with lobes of its own (resDir_), so the early, damped sound goes out in directions too, not
  // only the modes that ring up after it. resLp_: the bands' one-pole edges, resS_ their states.
  static constexpr int kResBands = 6;
  int nRes_ = 0;
  float resDir_[kResBands][kLobeOut] = {}, resLp_[kResBands] = {}, resS_[kResBands] = {}, res8Prev_ = 0;
  void resLobes(float r0, float r1, float r8) {
    if (nRes_ == 0) return;
    const float x = mix_[0] * r0 + mix_[1] * r1 + mix_[2] * r8 + mix_[3] * float(fs_) * (r8 - res8Prev_);
    res8Prev_ = r8;
    for (int b = 0; b < nRes_; ++b) resS_[b] += resLp_[b] * (x - resS_[b]);
    for (int b = 0; b < nRes_; ++b) {
      const float band = (b + 1 < nRes_ ? resS_[b + 1] : x) - resS_[b];
      for (int o = 0; o < kLobeOut; ++o) lobe_[o] += band * resDir_[b][o];
    }
  }
  // (each output's high-pass, two poles at its order's onset: a mode's tail far under its own resonance is the
  // body's quasi-static motion, shared, not its lobes; the first order's and the change to the whole at ka = 2,
  // the second's at ka = 3. A biquad: b0 b1 b2 a1 a2, and its states)
  float hp_[2][5] = {}, hpS_[kLobeOut][2] = {};
  float shelfP_[3] = {}, shelfA_[3] = {1, 1, 1}, shelfLp_[3] = {};
  void lobeFilter(float* y);
  void easeModes();  // (PJ_VIOLIN_EASE)
  void buildLobes();
  const BodyData& d_;
  float stepOne(float bassFoot, float trebleFoot);
  float stepModes(float bassFoot, float trebleFoot);
  float stepModesPlugs(float* phi, float bassFoot, float trebleFoot);  // (setPlugs)
  std::shared_ptr<const BodyModes> modes_;
  std::vector<BodyModes::v16> zr_, zi_;  // the modes' states (re, im), 16 a group
  float phi_[BodyModes::kGlobal] = {};
  float feet_[4] = {};
  double fs_ = 48000;
  int grid_ = -1;  // (-1: PJ_BODY_GRID)
  bool dirty_ = true;
  static constexpr int kPad = 2;
  static constexpr int kRows = bassdata::kNY + 2 * kPad, kCols = bassdata::kNX + 2 * kPad;
  // [plate: 0 top, 1 back][row][column], padded with masses at rest.
  alignas(64) float w_[2][kRows][kCols] = {};
  alignas(64) float v_[2][kRows][kCols] = {};
  alignas(64) float f_[2][bassdata::kNY][bassdata::kNX] = {};
  alignas(64) float fPrev_[2][bassdata::kNY][bassdata::kNX] = {};
  float fhole_ = 0, side_ = 0, side1_ = 0, dipPrev_ = 0, sideA_ = 0, sideB_ = 0;
  // The air in two halves side by side, the bass side's and the treble side's ([side]): each a
  // column of cells with its own f-hole's plug, and the air free to cross between the halves.
  // The air slugs between the cells: [i + 1] between cells i and i + 1 ([0] and [16]: walls).
  float plugW_[2] = {}, plugV_[2] = {};
  float plugPh_[2] = {}, push_[2] = {};  // (pushPlugs)
  bool plugs_ = false;  // (setPlugs)
  float slugW_[2][bassdata::kNX + 1] = {}, slugV_[2][bassdata::kNX + 1] = {};
  float crossW_[bassdata::kNX] = {}, crossV_[bassdata::kNX] = {}, crossInv_[bassdata::kNX] = {};  // from the bass side to the treble side
  float crossArea_ = 0, holeY_ = 0;
  bool sides_ = true;  // (PJ_AIR_SIDES 0: one column of air and one plug for both f-holes, as before)
  float dip_[3] = {}, dip1_[3] = {}, momPrev_[3] = {};
  float plateK_ = 1, airKs_ = 1, holeK_ = 1;
  float pressPrev_[2][bassdata::kNX + 1] = {};
  float dt_, rate_ = 18, stiff_ = 3e-6f, airRate_ = 14;
};

}  // namespace pajupilli
