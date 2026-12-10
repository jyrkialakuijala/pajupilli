// The singer's line (SingerDesign.md 3, 4.1): what the singer means, as rows that all obey one equation.
//
//   tau^2 x'' + 2 zeta tau x' + x = x*(t) + n(t)
//
// x* and tau are blended from the row's rest value and the gestures active on it (3.3); n is the row's own small
// wander (3.8); a jump sets a row at an instant, with no lead and no inertia (3.4). The whole part is solved before
// it is sung (3.10), at 5 ms, each row by the exact step of its equation for a target held over the step: stable
// for any stiffness.
//
// Adding a row: a line in kRows (src/singline.cc) and its name in LineRow. The integrator, the trace and the
// tests take every row from the table.
#ifndef PAJUPILLI_SINGLINE_H_
#define PAJUPILLI_SINGLINE_H_

#include <cstdint>
#include <cstdio>
#include <utility>
#include <vector>

namespace pajupilli {

// The rows of 4.1, in its order. (The vibrato's wheel, 3.6, is src/vibwheel.h: led by kUrge.)
enum class LineRow : int {
  kLevel,      // L: the dynamic meant, pppp 0 .. ffff 1
  kTension,    // T: toward the phrase's goal
  kEmphasis,   // W: a syllable's or an accent's push
  kHeat,       // H: the piece's own build
  kWeight,     // the palette: thick to thin fold
  kAir,        // breath in the tone
  kPress,      // flow to pressed
  kRing,       // the singer's formant; twang
  kDepth,      // covered and dark to bright and high
  kOpen,       // the mouth: megaphone to closed
  kNasal,      // the nose as a colour
  kGrit,       // roughness
  kCry,        // the tilt: sob, cry
  kSpeech,     // sung to spoken
  kPitch,      // p: the pitch against the tuned note, cents
  kJoin,       // detached, legato, carried
  kUrge,       // mu: the vibrato's urge
  kExtent,     // a: the vibrato's extent, cents (its phase and rate are the wheel's, src/vibwheel.h)
  kConsonant,  // K: consonant energy
  kOrnament,   // Z: ornament activity
  kLean,       // D: the lean against the reference, ms
  kBreath,     // B: the breath's urge
  kNear,       // closeness to the microphone, m
  kTurn,       // facing, degrees
  kSupport,    // (the body's, here until the body has its rows: the breath's pressure held, 1; let go, 0)
  kCount
};

// A row as declared (3.1).
struct LineRowDef {
  const char* name;
  const char* unit;
  float lo, hi;          // its range
  float tauUp, tauDown;  // its own time constant, s, toward a higher and a lower target (the body's two speeds)
  float zeta;            // damping: 1 no overshoot, under 1 a small one
  float rest;            // where it goes when nothing pulls: it takes the share the gestures leave (1 - their strengths)
  float noise, noiseTau; // its wander: size (its unit), time scale (s); 0: none
  float speedUp, speedDown;  // limits (unit / s); 0: none
  bool jumps;            // whether it may jump
  float noiseRel = 0;    // its wander as a share of where it is pulled (a vibrato's extent: +-6 % of itself), beside noise
};
const LineRowDef& lineRow(LineRow r);

// Where a gesture or a jump came from (3.3): read by the trace and by the tests that ask who allowed it.
enum class Origin : uint8_t { kWords, kNotes, kMark, kConvention, kReading, kLicence, kImprovised, kEnsemble };
const char* originName(Origin o);

// A gesture (3.3): a pull on one row over a window of the song's time. Its target is a value, or a short path
// of (time, value) points with straight lines between and the ends held.
struct LineGesture {
  LineRow row = LineRow::kLevel;
  double from = 0, to = 0;  // s of the song
  float target = 0;
  std::vector<std::pair<double, float>> path;  // (if not empty: instead of target)
  float alpha = 1;  // strength: 1 takes the row whole, 0.5 half way from its rest; several share by strength
  float tau = 0;    // its own stiffness, s (0: the row's)
  // Preparation: the window opens prep x 2 zeta tau before `from` (1: the row arrives on time; 0: it starts on
  // time and arrives late, as a written hairpin does).
  float prep = 1;
  float edge = 0.02f;  // its activation rises and falls over this, s
  Origin origin = Origin::kReading;
  int ref = -1;  // (the note, mark or syllable it came from)
};

// A jump (3.4): the row set at an instant. relative: moved by value instead of set to it. Its speed is zeroed.
struct LineJump {
  LineRow row = LineRow::kLevel;
  double at = 0;
  float value = 0;
  bool relative = false;
  Origin origin = Origin::kMark;
  int ref = -1;
};

class SingLine {
 public:
  static constexpr double kStep = 0.005;  // s
  void clear();
  void add(LineGesture g);
  void add(const LineJump& j);
  // Every gesture on a row so far weighed by k (its strength x k): another's pull added after takes the rest.
  void scaleRow(LineRow r, float k);
  // A coupling (3.7): gain x (the row `from` - its rest value) added to the row `to`'s target. The rows are
  // solved in an order that has `from` before `to`; a coupling that would close a ring is refused (false).
  bool couple(LineRow from, LineRow to, float gain);
  // A row's rest value for this singer (the cascade's: a style, a persona), instead of the table's.
  void setRest(LineRow r, float value);
  // Solves every row that has a gesture, a jump or a wander over [from, to] (s of the song). singer: whose
  // wander (the render's singer number; each row its own stream). wander: x the rows' noise (0: none).
  void solve(double from, double to, uint32_t singer, double wander = 1);
  bool solved() const { return n_ > 0; }
  // A row at a time of the song (between the steps: a straight line; outside the solved span: its ends).
  // A row nothing acted on: its rest value.
  float at(LineRow r, double t) const;
  float speed(LineRow r, double t) const;  // its rate of change, unit / s
  bool active(LineRow r) const { return !x_[int(r)].empty(); }
  const std::vector<LineGesture>& gestures() const { return gest_; }
  const std::vector<LineJump>& jumps() const { return jump_; }
  // The trace: a line a step, "t row row ...", the active rows only; every `every`th step.
  void trace(std::FILE* f, int every = 4) const;

 private:
  std::vector<LineGesture> gest_;
  std::vector<LineJump> jump_;
  struct Coupling { int from, to; float gain; };
  std::vector<Coupling> coup_;
  bool reaches(int from, int to) const;
  float rest_[int(LineRow::kCount)];
  bool restSet_[int(LineRow::kCount)] = {};
  double from_ = 0;
  int n_ = 0;
  std::vector<float> x_[int(LineRow::kCount)], v_[int(LineRow::kCount)];
};

// One exact step of tau^2 x'' + 2 zeta tau x' + x = u over h, u and tau held (x, v in and out).
void lineStep(double* x, double* v, double u, double tau, double zeta, double h);

// A vibrato's extent (cents) as its urge grows from -1 to 1: from 0.5 cents, doubling, then bending into the full
// extent (src/jazzsinger.cc; the lead singer's and the choir's seats').
float vibGrown(float extent, float urge);

}  // namespace pajupilli

#endif  // PAJUPILLI_SINGLINE_H_
