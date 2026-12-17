// The organ's wind (research/church_organ.md §4a): a small lumped network
// from the blower to each division's chest, solved every sample; every
// sounding pipe draws its flow from its chest, and reads the chest's pressure
// back (its jet's speed, its pitch and level then follow the wind by
// themselves: §4a.3).
//
//   - The blower: a centrifugal fan, Q = Qmax sqrt(1 - P / p0) (its pressure
//     falling as the flow rises; shut off at p0 = 1.25 x the working
//     pressure), into a plenum (the main reservoir and the trunks).
//   - A regulator per division: a valve fed from the plenum (its flow ~
//     opening x sqrt(the pressure across it)), its opening following the
//     reservoir's pressure (a stiff spring: ~1 % droop for a hymn's plenum) with
//     the regulator's own mass and damping (a fast second-order valve, the
//     pressure loop around it crossing over at ~4 Hz: on a big chord the chest
//     dips, recovers, and overshoots a little; modern, well damped).
//   - The reservoirs: a compliance each (the regulator's top, its air).
//   - The pallet box (PJ_WIND_BOX, on; 0: the pipes on the reservoir, as before
//     2026-12-04): the regulator feeds each division's pallet box through a
//     conveyance (its air's mass, an inertance), the box a small volume of air
//     (a compliance) with a concussion bellows on it (a spring-loaded pouch
//     through a narrow way: a damper, no loss of pressure held). A key opening
//     draws on the box before the conveyance's air has caught up: the box
//     dips for ~20-50 ms and recovers (the Helmholtz pair of conveyance and box,
//     ~24 Hz, damped by the bellows), the dip the larger the more pipes speak
//     at once; a pedal key's big pipes dip their own (larger) box.
//   - The key channels (groove(), PJ_WIND_GROOVE, 2026-12-04): each key's
//     channel on each chest its own state. A pallet opening fills its channel
//     from the room's pressure to the box's through the pallet (an orifice) in
//     a few ms: that charge, not the pipes' steady flow (which rises over the
//     pallet's and the feet's ~30 ms, slower than the box's quarter period, so
//     the conveyance keeps up), is what dips the box at a chord's attack: ~0.3 %
//     a key, a 4-note hymn chord ~1.1 %, recovered in ~10 ms with a small
//     overshoot. Shut, the channel empties through its pipes. An open channel
//     once full is the box's own air (a compliance added to it, no cost).
//   - The tremulant (PJ_TREM_VENT, on; 0: the old beater, a sine of fixed
//     rate on the reservoir's volume): a vent in the regulator's reservoir,
//     opened and closed by a small pneumatic motor (research §4a.4: "a
//     periodically opened vent ... no rule is written for it"). The motor is a
//     bellows filled from the reservoir through a hole; full, it trips the vent
//     open and empties through it; empty, the vent shuts. Its rate is the
//     motor's fill and empty times: a sagging wind fills it slower (a big
//     chord slows the tremulant); its depth is how much the regulator can
//     make up while the vent is open (a big chord, the valve already wide,
//     deepens it).
// Pressures are relative to the working pressure (1); flows in L/s.
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace pajupilli {

class OrganWind {
 public:
  static constexpr int kDivs = 4;
  struct Params {
    double qMax = 570;      // the blower's free-flow capacity (L/s; ~34 m³/min, a size over the
                            // research's 21-28 m³/min class for 37 stops: the full organ, all 53 stops,
                            // ~290 L/s for a 10-note chord held, sags ~8-10 %, as the user chose; a
                            // plenum or 6 notes ~1-2 %)
    double p0 = 1.25;       // its shut-off pressure
    double plenumC = 120;   // the plenum's compliance (L per unit pressure)
    double chestC = 100;    // a reservoir's (with its regulator's top)
    double valveG = 320;    // a regulator's valve, fully open, across the full headroom (L/s)
    double stiffness = 17;  // the valve's opening per unit of the reservoir's droop (the loop then crosses
                            // over at ~4 Hz: the dip's recovery, the wind's slight wobble)
    double valveHz = 15;    // the valve's own response (its top's mass on the springs)
    double damping = 0.7;   // its damping ratio
    double spillG = 4000;   // the relief valve's flow per unit of overpressure (L/s)
    // The pallet box behind its conveyance (box = false: none, the pipes on the reservoir).
    bool box = true;
    double boxHz = 19;      // the conveyance's air on the box's (Helmholtz): a 3 m trunk of ~0.3 m² into
                            // ~0.7 m³ of chest (the wind box, its channels): ~19 Hz
    double boxZ = 0.0016;   // its impedance sqrt(L / C) (units of pressure per L/s): the dip a sudden
                            // flow makes, before the conveyance's air moves (a manual box ~4 L a unit)
    double boxLitres = 600;  // the box's own air (L; 0: its compliance from boxHz and boxZ, ~0.95 m^3, as before
                             // 2026-12-04): ~0.7 m^3 of chest less its key channels' ~0.1, now their own (groove());
                             // the conveyance (boxHz, boxZ's inertance) the same: ~24 Hz, an impedance ~0.0020
    double pedalBox = 2.5;  // the pedal's chest that many times the volume (its big pipes' channels): its
                            // impedance / 2.5, the same frequency x 1 (its conveyance as much wider)
    double bellowsC = 4.0;  // the concussion bellows' compliance, in the box's
    double bellowsR = 1.0;  // its way's resistance, in the box's impedance (a sudden draw's dip
                            // rebounds by a quarter of itself, once)
    // The tremulant's motor (vent = false: the old beater, a sine on the reservoir's volume).
    bool vent = true;
    double ventG = 340;     // the vent, fully open, at the working pressure (L/s: the swell's chest swung
                            // ~10 % p-p unloaded, ~11 % under a full swell; the flues ~+-2.5 c)
    double ventTime = 0.012;  // the vent's pallet's travel (s)
  };
  void setup(double fs, const Params& pr) {
    fs_ = fs;
    p_ = pr;
    plenum_ = 1.2;
    for (Div& d : div_) d = Div();
    for (auto& row : groove_)
      for (Groove& g : row) g = Groove();
    active_.clear();
    for (int d = 0; d < kDivs; ++d) {
      // (each box: its inertance L and compliance C from its frequency and impedance)
      double z = p_.boxZ / (d == 3 ? p_.pedalBox : 1.0);
      const double w = 2 * M_PI * p_.boxHz;
      div_[d].boxL = z / w;
      div_[d].boxC = 1 / (z * w);
      if (p_.boxLitres > 0) {  // (the box's air its own volume; the conveyance's inertance as it was)
        div_[d].boxC = p_.boxLitres * kLitreC * (d == 3 ? p_.pedalBox : 1.0);
        z = std::sqrt(div_[d].boxL / div_[d].boxC);
      }
      div_[d].bellR = p_.bellowsR * z;
      div_[d].bellC = p_.bellowsC * div_[d].boxC;
    }
  }
  // Reset dynamic wind pressures, flows, grooves, and tremulant motor state while preserving configuration.
  void reset() {
    plenum_ = 1.2;
    minP_ = 1;
    for (Div& d : div_) {
      d.p = d.pb = d.pc = 1;
      d.x = d.x0;
      d.xv = d.demand = d.last = d.charge = d.openC = d.qt = 0;
      d.tremPhase = 0;
      d.motor = 0.4;
      d.ventPos = d.since = d.cycle = 0;
      d.ventOpen = false;
    }
    for (auto& row : groove_)
      for (Groove& g : row) g = Groove();
    active_.clear();
  }
  // The pressure the pipes of division d stand on: its pallet box's (or, with no box, its reservoir's).
  float pressure(int d) const { return float(p_.box ? div_[d].pb : div_[d].p); }
  double reservoir(int d) const { return div_[d].p; }
  double demand(int d) const { return div_[d].last; }
  double plenum() const { return plenum_; }
  double lowest() const { return minP_; }  // the lowest any chest has been
  // The flow drawn from division d this sample (L/s).
  void draw(int d, double q) { div_[d].demand += q; }
  // A key's channel (its groove) on division d's chest (PJ_WIND_GROOVE; never called: none, as before):
  // its pallet opens (open) or shuts over secs (a first-order travel, the pipes' own), its volume
  // litres of air, its pallet's flow fully open across the whole working pressure palletG (L/s; an
  // orifice: ~ the opening x sqrt(the pressure across it)), the pipes drawn on it that empty it once
  // shut, drainG (L/s at the working pressure). Opening, the channel at the room's pressure fills
  // from the box: a charge of its compliance, drawn in the few ms it takes (the dip a chord's attack
  // makes, research §4a.3); its pipes' steady flow the organ draws itself (draw()). Shut, its air
  // leaves through its pipes; a key struck again before it has emptied takes less. charged: opened
  // as already full (a slider drawn under a key held: its pallet had been open all along).
  void groove(int d, int k, bool open, double secs, double litres, double palletG, double drainG, bool charged = false) {
    Groove& g = groove_[d][k & 127];
    const double pb = p_.box ? div_[d].pb : div_[d].p;
    if (g.settled) {  // (back from the box's own air: full, its pallet open)
      g.settled = false;
      div_[d].openC -= g.C;
      g.pg = pb;
      g.x = 1;
    }
    g.open = open;
    g.T = std::max(secs, 1e-3);
    g.C = litres * kLitreC;
    g.G = palletG;
    g.drain = drainG;
    if (open && charged) {
      g.x = 1;
      g.pg = pb;
    }
    if (!g.active && g.C > 0) {
      g.active = true;
      active_.push_back(d * 128 + (k & 127));
    }
  }
  // The air in a litre at the working pressure, per unit of pressure (L): 80 mm WS (785 Pa) against
  // the air's adiabatic stiffness (gamma P0, 141.9 kPa).
  static constexpr double kLitreC = 785.0 / 141855.0;
  // A tremulant on division d (research §4a.4).
  //   The vent (Params::vent): rateHz its rate at the working pressure with no
  //   demand (the motor's fill and empty times set by it), depth its vent's
  //   size x this (1: ventG).
  //   The old beater: a "retained-wind" one working the regulator's top at
  //   rateHz, the reservoir's volume swung by +-depth litres.
  void setTremulant(int d, bool on, double rateHz = 5.5, double depth = 6) {
    Div& v = div_[d];
    v.trem = on;
    v.tremRate = rateHz;
    v.tremDepth = depth;
  }
  // One tremulant for the whole organ (Janakkala's "tremolo"): one motor (the Hauptwerk's) throwing
  // every division's vent open together, so all the wind trembles in one phase. (A real one vents the
  // main wind before the divisions; each division's own vent in step stands in for it.) Off: every
  // division's tremulant off, as setTremulant leaves them.
  void setTremWhole(bool on, double rateHz = 5.5, double depth = 1) {
    whole_ = on;
    for (Div& v : div_) {
      v.trem = on;
      v.tremRate = rateHz;
      v.tremDepth = depth;
    }
  }
  // The tremulant's motor: its rate now (Hz, from its last whole cycle; 0 none yet).
  double tremHz(int d) const { return div_[d].cycle > 0 ? 1 / div_[d].cycle : 0.0; }
  void step() {
    const double dt = 1 / fs_;
    const double w = 2 * M_PI * p_.valveHz;
    double into = 0;
    if (!active_.empty()) stepGrooves(dt);
    for (Div& d : div_) {
      double squeeze = 0;  // (L/s: the old beater pressing the top down, then letting it rise)
      double vent = 0;     // (L/s: the tremulant's vent)
      if (d.trem && !p_.vent) {
        d.tremPhase += d.tremRate * dt;
        d.tremPhase -= std::floor(d.tremPhase);
        squeeze = d.tremDepth * 2 * M_PI * d.tremRate * std::cos(2 * M_PI * d.tremPhase);
      } else if (p_.vent) {
        // The motor: filled from the reservoir through its hole while the vent is shut; at
        // kTrip it throws the vent open and empties through it; at kReset the vent shuts.
        // (Fill from kReset to kTrip at the working pressure: 2 (sqrt(1 - r) - sqrt(1 - t)); empty:
        // 2 (sqrt(t) - sqrt(r)); each half the period at the rate asked.)
        static constexpr double kTrip = 0.85, kReset = 0.4;  // (set near the working pressure: a sagging wind fills it slower)
        const double fillI = 2 * (std::sqrt(1 - kReset) - std::sqrt(1 - kTrip)), emptyI = 2 * (std::sqrt(kTrip) - std::sqrt(kReset));
        if (d.trem && whole_ && &d != &div_[0]) {  // (the whole organ's: its vent with the Hauptwerk's motor)
          d.ventOpen = div_[0].ventOpen;
          d.cycle = div_[0].cycle;
        } else if (d.trem) {
          const double half = 0.5 / std::max(d.tremRate, 0.1);
          if (!d.ventOpen) {
            d.motor += dt * fillI / half * std::sqrt(std::max(d.p - d.motor, 0.0));
            if (d.motor >= kTrip) d.ventOpen = true;
          } else {
            d.motor -= dt * emptyI / half * std::sqrt(std::max(d.motor, 0.0));
            if (d.motor <= kReset) {
              d.ventOpen = false;
              d.cycle = d.since;  // (a whole cycle: from one shutting to the next)
              d.since = 0;
            }
          }
          d.since += dt;
        } else {
          d.ventOpen = false;
          d.motor = kReset;
        }
        d.ventPos += dt / p_.ventTime * ((d.ventOpen ? 1.0 : 0.0) - d.ventPos);
        if (d.ventPos > 1e-6) vent = d.ventPos * p_.ventG * d.tremDepth * std::sqrt(std::max(d.p, 0.0));
      }
      // The regulator: its valve's opening chases the reservoir's droop.
      const double target = std::clamp(d.x0 + p_.stiffness * (1 - d.p), 0.0, 1.0);
      d.xv += dt * (w * w * (target - d.x) - 2 * p_.damping * w * d.xv);
      d.x = std::clamp(d.x + dt * d.xv, 0.0, 1.0);
      const double head = std::max(0.0, plenum_ - d.p);
      const double q = d.x * p_.valveG * std::sqrt(head / (p_.p0 - 1));
      // The relief valve: above its set pressure (+1 %) the reservoir spills
      // (else what the valve lets in, or a tremulant's beater presses, could
      // only leave through the pipes).
      const double spill = d.p > 1.01 ? p_.spillG * (d.p - 1.01) : 0.0;
      if (p_.box) {
        // The conveyance's air (its flow qt), the box (pb), the concussion bellows (pc, through its way).
        d.qt += dt * (d.p - d.pb) / d.boxL;
        const double qc = (d.pb - d.pc) / d.bellR;
        d.pc += dt * qc / d.bellC;
        d.pb += dt * (d.qt - d.demand - d.charge - qc) / (d.boxC + d.openC);
        d.pb = std::max(d.pb, 0.0);
        d.p += dt * (q - d.qt + squeeze - vent - spill) / p_.chestC;
        d.p = std::max(d.p, 0.0);
        minP_ = std::min(minP_, d.pb);
      } else {
        d.p += dt * (q - d.demand - d.charge + squeeze - vent - spill) / (p_.chestC + d.openC);
        d.p = std::max(d.p, 0.0);
        minP_ = std::min(minP_, d.p);
      }
      into += q;
      d.last = d.demand + d.charge;
      d.demand = 0;
      d.charge = 0;
    }
    const double qb = p_.qMax * std::sqrt(std::max(0.0, 1 - plenum_ / p_.p0));
    plenum_ += dt * (qb - into) / p_.plenumC;
    plenum_ = std::clamp(plenum_, 0.0, p_.p0);
  }

 private:
  // The key channels: each pallet's travel, then the channel's fill through it (the orifice's
  // sqrt law solved exactly over the sample, the box's pressure held: stable at any opening), the
  // charge drawn from the box; shut, its pipes empty it (the same law through their mouths).
  void stepGrooves(double dt) {
    for (size_t i = 0; i < active_.size();) {
      const int d = active_[i] >> 7;
      Groove& g = groove_[d][active_[i] & 127];
      g.x += dt / g.T * ((g.open ? 1.0 : 0.0) - g.x);
      if (g.open) {
        const double pb = p_.box ? div_[d].pb : div_[d].p, dp = pb - g.pg;
        const double s = std::max(0.0, std::sqrt(std::fabs(dp)) - g.G * g.x * dt / (2 * g.C));
        const double pg = pb - std::copysign(s * s, dp);
        div_[d].charge += g.C * (pg - g.pg) / dt;
        g.pg = pg;
      } else {
        const double s = std::max(0.0, std::sqrt(std::max(g.pg, 0.0)) - g.drain * dt / (2 * g.C));
        g.pg = s * s;
      }
      // (emptied and shut: gone; full and open: its air the box's own, a compliance added to it, until
      // its pallet shuts: an open channel follows the box within 1e-4 % (its pallet passes ~100 x the
      // flow a chord's dip asks of it), so this costs nothing in a held chord)
      const bool settled = g.open && g.x > 0.999 && std::fabs((p_.box ? div_[d].pb : div_[d].p) - g.pg) < 1e-6;
      if ((!g.open && g.pg < 1e-7 && g.x < 1e-4) || settled) {
        if (settled) {
          g.settled = true;
          div_[d].openC += g.C;
        } else {
          g = Groove();
        }
        g.active = false;
        active_[i] = active_.back();
        active_.pop_back();
      } else {
        ++i;
      }
    }
  }
  struct Groove {
    double x = 0, pg = 0, T = 0.024, C = 0, G = 0, drain = 0;
    bool open = false, active = false, settled = false;
  };
  struct Div {
    double p = 1, x = 0.02, xv = 0, x0 = 0.02, demand = 0, last = 0, charge = 0, openC = 0;
    bool trem = false;
    double tremRate = 5.5, tremDepth = 6, tremPhase = 0;
    // (the pallet box: the conveyance's flow, the box's and the bellows' pressures; their constants)
    double qt = 0, pb = 1, pc = 1, boxL = 1, boxC = 1, bellR = 1, bellC = 1;
    // (the tremulant's motor: its pressure, its vent shut or thrown open, the vent's pallet; its cycle)
    double motor = 0.4, ventPos = 0, since = 0, cycle = 0;
    bool ventOpen = false;
  };
  double fs_ = 48000;
  Params p_;
  double plenum_ = 1.2, minP_ = 1;
  bool whole_ = false;  // (one tremulant for the whole organ: setTremWhole)
  Div div_[kDivs];
  Groove groove_[kDivs][128];
  std::vector<int> active_;  // (the channels with a pallet open or air left: d * 128 + key)
};

}  // namespace pajupilli
