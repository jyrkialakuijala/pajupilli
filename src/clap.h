// The hand clap (-inst hand-clap; General MIDI's 39 in the Jazz and Standard
// kits): research/clap_claves_surdo.md 1.
//
// A clap is a Helmholtz resonator struck shut: the air cupped between the
// palms (the cavity, a spring) is squeezed out through the gaps between the
// fingers and at the heels of the hands (the openings, a mass) as the hands
// meet in about a millisecond; it rings at the cavity's own pitch (cupped
// hands low, ~0.8 kHz; flat ones high, ~2 kHz), and the hands' soft tissue
// stops it within a few cycles (Fu et al. 2025). Each clap is two contacts:
// the fingers, then the palms 1-3 ms later. Under it, the escaping air's
// turbulence (a hiss, 2-6 kHz, while the hands close) and the palms' soft
// thud.
//
// The hands (the owner, 2026-11-29: "a physical model of hands ... three pairs of hand that clap
// somewhat instantenously -- more same timing when energetic, less coherently when 'laid back'";
// PJ_CLAP_HANDS 1): three people, each with their own pair of hands kept from clap to clap. A clap
// is worked out, not drawn:
//   - The hands: a mass closing at the stroke's speed, stopped by the soft tissue where they meet
//     (a stiffening, very lossy contact). They meet at an angle: one end of the rim first.
//   - The air between them: its volume shrinks as they close and its pressure drives a flow out
//     through what is still open of the rim and through the gaps that stay (between the fingers,
//     at the heels). That flow's inertia against the pocket's spring is the clap's pitch; the
//     tissue and the jet's own loss stop it in a few cycles.
//   - The sound: the flow's rate of change (a small source in the open), the jet's hiss while the
//     air rushes out, and the hands themselves, which ring a little after they meet (the flesh
//     at 120 - 230 Hz, the fingers and bones at 450 - 900 Hz; PJ_CLAP_THUD how loud, PJ_CLAP_RING
//     how long): the clap's low end, and a tail of some tens of ms without any room.
//   - Together: tight when struck hard (a few ms apart), loose when soft (PJ_CLAP_TIGHT,
//     PJ_CLAP_LOOSE: the spread at the hardest and the softest), each person with a habit of
//     their own. The first to land is on the note.
//   - Two claps in a row (the owner: "the first a bit angled and the second one more closed"): a
//     clap is a little angled; one that follows another within PJ_CLAP_PAIR (0.4 s) is flatter
//     and more closed, a larger pocket and a lower pitch. Keys 38 and 40 ask for the angled and
//     the closed clap outright.
// PJ_CLAP_HANDS=0: the earlier group, four people drawn afresh each stroke over ~20 ms.
#pragma once

#include <cstdint>
#include <vector>

#include "performer.h"
#include "rng.h"
#include "tube.h"

namespace pajupilli {

struct Instrument;
bool handClap(const Instrument& inst);  // -inst hand-clap

class ClapModel : public Tube {
 public:
  // seed: whose hands; people: how many (0: PJ_CLAP_PEOPLE)
  explicit ClapModel(const Instrument& inst, uint64_t seed = streamSeed(Stream::kHandClap), int people = 0);
  // A clap of the group: the hands' closing speed (m/s) of the loudest
  // clapper; the others a little softer, later, each their own hands.
  // angle: 0 closed and flat-on .. 1 well angled; < 0: as the hands choose (above). tight: 0 laid
  // back .. 1 together.
  // gather (s, > 0): the clap gathers into a snare's stroke: the last to land lands so long after the call, the loudest, the others
  // before it; 0: the first lands at once.
  void clap(double speed, double angle = -1, double tight = 0.5, double gather = 0);
  // Another voice: its claps' draws its own (the people stay whose they were built).
  void seed(unsigned s) override { Tube::seed(s); rng_.reseed(streamSeed(Stream::kHandClapVoice, s)); }
  double testResponse() const override { return last_; }
  bool asleep() const;
  const float* takeSide(int n) override;
  void resetAir() override;

 private:
  void controlStep() override {}
  float sample() override;
  struct Hit {        // one contact of one clapper's hands
    int wait = 0;     // samples until it starts
    int t = 0, len = 0;    // samples since it started; the squeeze's length
    double amp = 0;   // the volume squeezed out, per unit (scaled)
    double g = 0, k = 0;   // the cavity's SVF (tan(pi f / fs), 1 / Q)
    double ic1 = 0, ic2 = 0, prev = 0;  // its state; the last neck flow
    double ng = 0, nk = 0, n1 = 0, n2 = 0, noise = 0;  // the hiss's band, its level
    double thudW = 0, thudR = 0, tre = 0, tim = 0, thud = 0;  // the palms' thud (a decaying sine)
    double pan = 0;
    bool on = false;
  };
  struct Person {     // one clapper's hands, kept from clap to clap
    double palm = 0, rim = 0;        // the palm's area (m^2), the rim's length (m)
    double pocket = 0, leak = 0;     // the air left when shut (m^3), the gaps that stay (m^2)
    double neck = 0, mass = 0, stiff = 0, Q = 0;
    double habit = 0, pan = 0;       // early or late among the others (-1 .. 1)
    // The clap going on:
    bool on = false;
    int wait = 0, t = 0;
    double x = 0, v = 0, tilt = 0;   // the gap at the end that meets first (m), its speed, the far end's extra gap
    double V0 = 0, Al = 0, Vprev = 0;
    double p = 0, U = 0, Uprev = 0;  // the pocket's pressure (Pa), the flow out (m^3/s)
    double n1 = 0, n2 = 0, ng = 0, t1 = 0, t2 = 0, tg = 0, tk = 0;  // the hiss's band, the flesh's ring
    double b1 = 0, b2 = 0, bg = 0, bk = 0;                           // the fingers' and bones' ring
    double fleshHz = 0, fleshQ = 0, boneHz = 0, boneQ = 0;
    double Fprev = 0;
    double pmax = 0, pmin = 0, v0 = 0;  // (how far the pocket was squeezed and stretched; the closing speed)
  };
  static constexpr int kMaxPeople = 8;
  void say(const Person& h, bool cut) const;
  double hands(Person& h);  // one sample of one person's clap
  double ur();
  double un();
  std::vector<Person> people_;
  double hgain_ = 1;
  long sinceClap_ = 1 << 30;
  std::vector<Hit> hits_;
  double gain_ = 1;
  Rng rng_;
  int asked_ = 0;  // (the people the caller wants, at most kMaxPeople; 0: PJ_CLAP_PEOPLE)
  float last_ = 0, sd_ = 0;
  std::vector<float> side_, sideOut_;
};

class ClapPlayer : public Performer {
 public:
  explicit ClapPlayer(ClapModel& m);
  void noteOn(int midi, int velocity) override;
  void noteOff(int) override {}
  void render(float* out, int n) override;
  void setHold(bool) override {}
  void seed(unsigned) override {}  // (the model's: ClapModel::seed)
  static double speed(int velocity, double dynamics);  // m/s

  // The next clap doubles a snare's stroke, `lead` s after its note-on: how together the hands are (0 .. 1) is the band's, not the key's.
  void gatherNext(double tight, double lead) { tight_ = tight; lead_ = lead; }

 private:
  ClapModel& m_;
  double tight_ = -1, lead_ = 0;
};

}  // namespace pajupilli
