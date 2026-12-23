// The saxophone's brass wall at the bell, as a shell that bends and stretches (an experiment,
// PJ_SAX_WALL; off by default, 2026-12-06).
//
//   - Its modes: the bell's last stretch (about 2.2 bell radii) as a thin brass shell of the
//     bell's mean radius. Two families: the free rim's inextensional ovalling modes (n = 2..6
//     lobes round the rim, the rim moving most, shape (x / L)^2 cos or sin n theta), at the ring's
//     bending frequencies times the rim bead's and the flare's stiffening (PJ_SAX_WALL_RIM, 2: a
//     judgement; a bare ring's n = 2 of an alto's bell sits near 110 Hz, measured brass bells'
//     lowest modes lie at a few hundred Hz); and Donnell's shell modes of one half wave along it
//     (n = 0 the breathing, 0..4 lobes, sin(pi x / L)). Each n > 0 a pair, cos and sin, 0.4 %
//     apart (the bell's ovality). Their loss: a damping ratio of 0.004 (lacquered brass, the
//     guard and the keys on it, the hands).
//   - Driven by the air: the bore's pressure in each cell of the stretch pushes the wall. A
//     round shell's lobed modes take nothing from a round pressure; what drives them is the
//     bell's departure from round (its ovality, the seam, the low B and Bb holes on its side),
//     a share PJ_SAX_WALL_ASYM (0.02) of the surface on the cos modes, 0.3 of that on the sin.
//     The breathing mode takes the whole surface. By reciprocity the same shares give the air
//     the wall's moving surface back: its volume flow drawn from the bore's cells, and pushed
//     into the room outside (added to the bell's radiation).
//   - The geometric nonlinearity, von Karman's (the cymbal's plate): the middle surface stretched by
//     e = |grad w|^2 / 2, its energy (E h / (8 (1 - nu^2))) |grad w|^4 over the surface, summed on a
//     coarse grid (8 x 16) of the shapes' gradients: always positive, so it only hardens and hands energy
//     between the modes (by their products of three: pairs feed sums and differences). Unrelaxed it would
//     be ~3000 x too strong for the rim's lobed modes (a ring's lobed modes are inextensional, the in-plane
//     motion takes it up); scaled so the strongest mode's stretching at a motion of h is the flat plate's,
//     1.5 x its bending stiffness, x PJ_SAX_WALL_MEMB (1). The shell's curvature term (w / R) |grad w|^2 is
//     left out: without the in-plane motion that relaxes it, it softened the lobed modes into collapse.
//     Skipped while the largest motion is under PJ_SAX_WALL_GATE (1e-3) of the linear forces.
//   - PJ_SAX_WALL_GAIN (1: physical): the wall's compliance x it (its modes' stiffness, mass and
//     stretching energy / it, their frequencies kept): it moves x gain for the same pressure, and so
//     gives the room x gain the flow (+20 log10 gain dB of its own sound), its nonlinearity reached at
//     1 / gain the pressure: an exaggeration for the ear. The air column's load by the wall stays at its
//     physical size (PJ_SAX_WALL_LOAD x that; grown, a sample-late compliance on the bell's cells ran away).
//
// Magnitudes (research: Nief, Gautier, Dalmont & Gilbert 2008: a clarinet's or a saxophone's walls
// negligible but in special cases; Kausel, Moore et al. on brass bells: a few dB near the bell's
// resonances; Whitehouse 2003): see weaknesses.md, the saxophones, 2026-12-06.
#pragma once
#include <cstdint>

#include <vector>

#include "bore.h"
#include "learningbare.h"

namespace pajupilli {

class SaxWall {
 public:
  // (not in the calibration's threads, learningBare(): it learns the bare instrument, the wall a load too small to move its
  // settings at its physical size, and the grown wall's cost (sub-steps, the stretching's tables) would make the
  // learning take hours; PJ_SAX_WALL* are not in the calibration's key)
  // cells: the bore's cells over the bell's last stretch, xi their place along it (0 .. 1, 1 the
  // rim), radius and length (m) each; fs the bore's rate.
  SaxWall(double fs, const std::vector<int>& cells, const std::vector<double>& xi, const std::vector<double>& radius,
          double cellLen);
  // One sample, after the bore's step: the wall pushed by the cells' pressures; its flow taken
  // from them (Bore::inject). Returns the flow it pushes into the room outside (m^3/s).
  double step(Bore& bore);
  void reset();
  int modes() const { return n_; }
  double thickness() const { return h_; }
  // The largest motion now over the thickness, and the wall's energy (J): for measures.
  double peakOverH() const;
  double energy() const;
  double frequency(int k) const { return freq_[k]; }
  double gate() const { return gate_; }
  double strength4() const { return s4_; }

 private:
  int n_ = 0, nc_ = 0;
  double h_ = 0, dt_ = 0;
  std::vector<int> cell_;
  std::vector<double> freq_;
  std::vector<float> w2_, dw_, invM_, M_, K_;  // omega^2, 2 zeta omega, 1 / modal mass
  std::vector<float> q_, v_, f_, fa_, coup_;  // motion, velocity; force (the nonlinearity's, the air's); coupling [mode][cell] (m^2)
  double wMax_ = 0;  // the highest mode's omega
  std::vector<float> ww_;  // omega^2 warped for the sub-step warpSub_
  int warpSub_ = 0;
  // the stretching: the modes' gradients along and round at ng_ points of a coarse grid; c4 x 4 x the area per point
  int ng_ = 0;
  std::vector<float> gdx_, gdt_;
  float c4_ = 0, load_ = 1;
  std::vector<float> pc_;
  // (skipped while the largest motion is under gate_ (m): its forces then under PJ_SAX_WALL_GATE of the linear
  // ones; s4_ the strongest mode's alone at a motion of h, over its stiffness)
  double gate_ = 0, s4_ = 0;
 public:
  std::int64_t nlRuns_ = 0;  // (samples the nonlinearity ran: for measures)
};

}  // namespace pajupilli
