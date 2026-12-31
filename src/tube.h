// What every instrument here shares: the air column (Bore), its tone holes with
// moving pads or fingers (pad pumping, key clicks, landing thuds), radiation
// from every opening to a listener 1 m away, and the room's sound acting on the
// openings. The excitation (a jet, a reed) is the derived class's sample().
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

#if defined(__FINITE_MATH_ONLY__) && __FINITE_MATH_ONLY__
#error "build with -fno-finite-math-only: the recovery from a model's blow-up (processLoop) tests std::isfinite"
#endif

#include "bore.h"
#include "instrument.h"
#include "knob.h"
#include "rng.h"

namespace pajupilli {

constexpr int kMaxHoles = 32;

// Inner end correction of a side hole (Dalmont / Nederveen), delta = b / a.
double innerCorrection(double b, double delta);
constexpr int kHoles = 17;  // the Boehm flute's (the 17th: the C key of a B foot)

class Tube {
 public:
  Tube(const Instrument& inst);
  virtual ~Tube() = default;
  const Instrument& instrument() const { return inst_; }

  // Fingering, hole 1 .. n: 'o' open, 'x' closed, 'h' half-holed (a finger
  // hole: the finger a quarter off, a key's half), '1'..'9' shaded (the finger that many tenths of its way off); the area
  // open is the smoothstep of that (h 0.16, 3 0.22, 6 0.65: PJ_HOLE_ENDSHAPE, holeShape); left out: open. fingerSpeed scales how fast the
  // fingers move (key velocity: 1 = 10 ms, 2 = 5 ms). Springs take their own time.
  virtual void setHoles(const char* pattern, double fingerSpeed = 1);
  // The next setHoles glides (a portamento) over |s| seconds: the fingers
  // slide off and onto the holes one after another (s > 0, rising: from the
  // bottom hole up; falling: from the top down), keys and valves move slowly.
  void setGlide(double s) { glide_ = s; }
  // Flattement, the finger vibrato (Hotteterre's "flattement", the Baroque recorder's and flute's): a finger
  // shakes over the fingering's first vent, the open hole under the closed ones, without touching it. Its pad
  // over the hole is the keys' radial slot (holeBranch): under a gap g the hole's inertance grows by
  // b^2 ln(rPad / b) / (2 g) and a viscous resistance ~ 1 / g^3 comes with it, the note going flat and a
  // little darker. near: 0 the finger away (~12 mm) .. 1 at its nearest (PJ_FLATT_GAP, 0.4 mm), log-spaced.
  void setHover(double near);
  bool hoverable() const { return hoverHole_ >= 0; }  // (the fingering has a first vent to hover over)
  // A pan flute: the pipe for this note (others: nothing).
  virtual void selectPipe(int /*midi*/) {}
  // Another instrument and player of the same kind: its own noise and key timing.
  virtual void seed(unsigned s) {
    rng_.reseed(familySeed((uint64_t(22222) << 32) | s, Stream::kTubeNoise, s));
    keyRng_.reseed(familySeed((uint64_t(777) << 32) | s, Stream::kTubeKeys, s));
  }

  // Render n mono samples (the pressure at 1 m, Pa, roughly, x outScale()).
  virtual void process(float* out, int n);
  // The room's sound pressure outside (Pa) for the next samples of process(),
  // one per sample at the model's rate; it acts on the open holes, the end and
  // (a flute) the embouchure. The last value holds when it runs out.
  void setRoom(const float* p, int n) { room_ = p; roomN_ = n; roomPos_ = 0; }
  double outScale() const { return kOut_; }  // output = Pa at 1 m * outScale

  // Tests: a unit drive at the excitation on the next sample (a flute: a
  // pressure in the window; a reed: a volume flow into the mouthpiece), and
  // the response seen there (window flow; mouthpiece pressure).
  virtual void testDrive(double v) { testDp_ = v; }
  // Tests (-bodyclick): an impulse (N s) into the instrument's body where its strings drive it, at the bridge's
  // centre, on the next sample; the instrument woken for it. Its body's response is the sound; with PJ_BODY_OUT the
  // click itself as the strings' signal (src/knob.h). Instruments without a body ignore it.
  virtual void testClick(double impulse) { (void)impulse; }
  // A model that sounds differently to its two sides (the double bass, the
  // metal pipes): the last n samples' difference (left = out + side, right =
  // out - side), taken once; null if it has none.
  virtual const float* takeSide(int /*n*/) { return nullptr; }
  // A model whose sound goes out differently in different directions (the bowed strings' bodies,
  // src/bassbody.h): besides its output (heard alike all round) three parts, each heard along one
  // axis of the instrument and with the opposite sign the other way (k = 0 .. 2; the last n
  // samples, taken once); dipoleAxes(): those axes in the room (3 x 3: x to the listener's right,
  // y towards the listener, z up), or null if it has none. The room gives every reflection its
  // own mix of them (Room::setAxes). Parts 3 .. 7 (dipoleParts() 8): the second order, five more parts, each heard
  // as a quadrupole (Room::lobes2) in the same axes: a body whose modes send each overtone its own way.
  virtual const float* takeDipole(int /*n*/, int /*k*/) { return nullptr; }
  static constexpr int kDirParts = 10;  // (the most directional parts: first order 3, second 5, the top's beams 2)
  virtual int dipoleParts() const { return 3; }
  // Parts 8, 9 (dipoleParts() 10): the top's highs beamed along its normal (Room::setAxes's beam): the two bands' orders,
  // then the normal in the room now (it turns as the player moves the instrument); null: none.
  virtual const float* dipoleBeam() const { return nullptr; }
  // The player turned about the vertical by yaw (radians, towards the listener's right) from facing the listener: its
  // directional parts' axes and beam with it (a section facing its conductor, a quartet the middle of its arc).
  virtual void face(double /*yaw*/) {}
  virtual bool faces() const { return false; }  // (face() turns it)
  // One of many alike in a section: this instrument's own build, fixed for its seat (no two
  // violins have their resonances in the same places).
  virtual void vary(unsigned /*seat*/) {}
  virtual const float* dipoleAxes() const { return nullptr; }
  // How far such an instrument, one without parts, has gone from its place in the room with its player (3: x to the listener's
  // right, y towards the listener, z up; m), or null: it stays (Room::moveSource).
  virtual const float* wentTo() const { return nullptr; }
  // Its parts go farther than a few centimetres (a bird, a helicopter): their paths' lengths exact, not along each path alone.
  void setFar(bool heard = false) { far_ = heard ? 2 : 1; }  // (heard: Room::setFar's)
  int goesFar() const { return far_; }
  // A drum lying flat, its whole sound one point (the brushed snare): its highs up and down (Room::setUpDown).
  virtual bool upDown() const { return false; }
  // A swaying instrument's highs, dealt over its parts now (a cymbal's groups, weights about 1; *np of
  // them, round it from its right): the reverberant field takes them so too (Room::setSway); null: none.
  virtual const float* sway(int* /*np*/) const { return nullptr; }
  // A model made of parts at their own places (a vibraphone's bars): their number, each one's
  // place (3 per part, m from the instrument's centre: x to the listener's right, y towards the
  // listener, z up), and each one's last n samples (taken once, in the output's units, without
  // the instrument's gain: as takeDipole). The parts add up to the output; the room gives every
  // path from the instrument each part's own length.
  virtual int parts() const { return spread_ ? kSpread + 1 : aim_ ? nRad_ + beamBands_ : beamBands_ ? 1 + beamBands_ + (ringChest_ ? 1 : 0) : 0; }
  virtual const float* partPlaces() const { return spread_ ? spreadPlace_ : aim_ || beamBands_ ? aimPlace_ : nullptr; }
  virtual const float* takePart(int n, int j);
  // A drum's sound spread over its rim (spreadOn): below ~400 Hz from its middle (the last part;
  // the lows go out alike all round), above it in kSpread parts round the rim of `radius` (m), each
  // with its own lobe; every hit (hit()) deals the highs out over the lobes anew (x 0.4 .. 2.5
  // about evenly, weights summing to 1: the parts still add up to the output), crossfading in
  // ~3 ms as the new stroke begins. In a room every path takes its own mix: the drum sounds from
  // a place, not a point, and each stroke throws its sound a little differently.
  static constexpr int kSpread = 6;
  // axis: the highs' lobes out round the drum (0), or along the head's axis both ways, little across it
  // (Room::upDown, its floor): 1 up and down (a drum lying, a cymbal), 2 ahead and back (a bass drum), each part's axis
  // leaning out by its own place.
  void spreadOn(double radius, uint64_t seed, int axis = 0, double floor = 0.3);
  void hit();
  // Each part's lobe (4 per part: a unit direction in the instrument's frame, as its places, and
  // a strength a: a path leaving at angle theta to it is heard x (1 + a cos theta)), or null.
  // (a strength below 0: a beam of order n = -a, heard x ((1 + cos theta) / 2)^n: src/room.h)
  virtual const float* partLobes() const { return spread_ ? spreadLobe_ : aim_ || beamBands_ ? aimLobe_ : nullptr; }
  // An instrument held in the hands and aimed by its player (the shakuhachi): every opening
  // radiates from its own place as the instrument is held (aimOn), a part each (the embouchure
  // at the lips, each tone hole, the foot), the room giving each its own paths. setPose: the
  // instrument's axis `down` radians below the horizontal (the top at the lips, the foot ahead
  // and below), swung `side` radians to the listener's right; the face (and the body behind the
  // lips) turned `turn` radians. The lobes: the head behind the embouchure shadows what goes
  // back (its lobe forward of the face), the front holes sound out of the instrument's front
  // (the back hole, backHole, behind it), the foot along the axis. partsMoved(): counts the
  // poses (the room asks again when it changes).
  void aimOn(int backHole);
  void setPose(double down, double side, double turn);
  // A bassoon, folded, on its seat strap (after aimOn, HeldAim::kSeated): the openings at their places on the folded
  // instrument, the boot at the player's right hip, the bell over the left shoulder; setSeated: the bell `side` m to the
  // listener's right and `ahead` m towards the listener from its rest, everything (the reed and the player's head too)
  // turning about the boot's bottom, which stays. The openings keep the weights the instrument was calibrated with
  // (each by its way to a microphone 1 m from the straight bore), so that the notes' balance is as before.
  void foldOn();
  void setSeated(double side, double ahead);
  // A transverse flute (held across, to the player's right): setPose's `down` is then how far
  // its foot dips below the lips, `side` the body's turn to the listener's right (the flute and
  // the face turning with it); its holes look up, a little out.
  void setTransverse(bool t) { transverse_ = t; }
  // A bell that beams its highs (the owner, 2026-11-28: the clarinet, the oboe and the trumpet
  // "very directional with their sound", the whole space reacting as they move): above fc1 (and
  // again above fc2, when bands is 2) the bell's sound goes out in a beam of order n1 (n2) along
  // its axis, the room's every path, direct or off a wall, hearing it by its own angle; below fc1
  // as before. Aimed (aimOn), it is the foot's sound that is split; otherwise the player hands
  // its finished sound over (feedBeam) and poses the bell (setBellPose: the bell's axis `down`
  // radians below the horizontal, swung `side` to the listener's right; the bands sound from the
  // player's place, only their beam turning). Each band is scaled so
  // that straight ahead with the bell refDown below the horizontal it is heard as before.
  // fsFeed (> 0): the sound fed at that rate, not the model's (a resampled model's finished sound, fed by its Voice at
  // the output's rate: Performer::project); its parts then taken at that rate.
  void beamOn(int bands, double fc1, double n1, double fc2, double n2, double lowLobe, double refDown, double fsFeed = 0);
  bool beamAtOut() const { return beamOut_; }
  // An instrument with parts that in a room keeps its own side (takeSide) too: a guitar moved in the lap, its width as before.
  void keepSide() { sideKept_ = true; }
  bool sideKept() const { return sideKept_; }
  int beamBands() const { return beamBands_; }
  void feedBeam(const float* x, int n);
  // A singer's ring sent a little upwards (the owner, 2026-12-08: "could the head resonance be projected slightly
  // more upwards into the space than the rest of the sound"). The sound, handed over from outside at 48 kHz
  // (feedRing: the lead singer's, heard from this seat, Ensemble::setFeed), in two parts from the player's place:
  // the ring, a band round hz (a two-pole band-pass of quality q), a beam of order n whose axis is `up` radians
  // above the horizontal, towards the listener, scaled so that level ahead it is heard as before; and the rest (the
  // sound less the band), all round as a source without parts. The room's every path then takes the ring by its
  // own angle: more of it off the ceiling and the upper walls, less off the floor and from behind.
  // airHz > 0: the rest's highs over airHz (a one-pole split, so the lobe grows with the frequency as a mouth's does)
  // a third part, a beam of order airOrder straight ahead: the sibilants and the voice's air go where the singer
  // faces and raise little of the room, the lows fill it (SingerDesign.md 11.5).
  void ringOn(double hz, double q, double order, double up, double airHz = 0, double airOrder = 0);
  bool ringed() const { return ring_; }
  // The whole of it (after ringChestOn) x m to the listener's right of the player's seat: a singer where no seat is.
  void ringPlace(double x);
  // The chest a part of its own (after ringOn; SingerDesign.md 11.5): all round, `below` m under the mouth. feedRing's
  // chest then is that part's sound, taken out of the mouth's.
  void ringChestOn(double below);
  bool ringChest() const { return ringChest_; }
  void feedRing(const float* x, int n, const float* chest = nullptr);
  // at (m; x to the listener's right, y towards the listener, z up): how far the bell has gone from its rest.
  void setBellPose(double down, double side, const double* at = nullptr);
  // The ring's and the air's beams (ringOn) turned with the singer (SingerDesign.md 11.5, line row 24): down (radians,
  // positive bowed, negative lifted) and side (positive to the listener's right) from facing the microphones; the ring
  // keeps its lift over the head's own. The all-round rest does not turn.
  void setRingPose(double down, double side);
  int partsMoved() const { return aimMoved_; }
  bool aimed() const { return aim_; }
  // The openings' sound for the room (aimOn) x gain, reached in ~10 ms: a note's own trim (Player::aim, the piccolo's).
  void setAimTrim(double gain) { aimTrimTo_ = float(gain); }
  bool folded() const { return fold_; }  // (foldOn)
  // The openings of a model at another rate than the room's, each to be taken to 48 kHz by itself (Voice::partsUp): the
  // bassoon's (foldOn), and the piccolo's, the alto and the bass flute's (the owner, 2026-12-23: "make all piccolo, alto
  // flute and bass flute move too"; PJ_FLUTE_MOVE, 1; 0: a point, as before).
  bool partsUp() const {
    static const bool kFluteMove = knob("PJ_FLUTE_MOVE", 1) > 0;
    return fold_ || (kFluteMove && aim_ && inst_.kind == Kind::kFlute);
  }
  bool transverse() const { return transverse_; }
  // A model that makes its own early sound at the listener (the organ: each
  // pipe its own paths through the church, src/organroom.h): the room then
  // adds only its late field for it. Its last n samples' left and right
  // (in its output's units), added to l and r.
  virtual bool ownEarly() const { return false; }
  virtual void takeEarly(int /*n*/, float* /*l*/, float* /*r*/, float /*g*/) {}
  // ... and its own late field too (the organ's nave, src/organnave.h): the
  // room then hears nothing of it (it comes back in takeEarly).
  virtual bool ownLate() const { return false; }
  // The room the piece is played in (its name, src/room.cc: "church", "hall", ...; nullptr: none given), told once
  // before the first sample: a model with a room of its own keeps it only where it belongs (the organ: in a church).
  virtual void playedIn(const char* /*room*/) {}
  virtual double testResponse() const = 0;
  // Clear all air motion (keys and settings stay); done automatically on NaN.
  [[gnu::cold, gnu::noinline]] virtual void resetAir();
  // A silent instrument picked up for a new note: what the player sets before
  // blowing (the keys, the lips) is in place at once on the next block, not
  // moved there from wherever the last note left it. The breath, the tongue
  // and the air still make the attack.
  void startFresh() { fresh_ = true; }
  int resets() const { return resets_; }
  double fs() const { return fs_; }
  const Bore& bore() const { return bore_; }
  // For -out_mp4's woodwind tile (src/windtile.h), read only: the bore and the holes as built; each hole's opening
  // now (0 closed .. 1 open), in shape's order, at most `most` of them.
  void windShape(struct WindShape* s) const;
  int holeOpenings(float* open, int most) const;

 protected:
  struct Hole {
    double x;         // centre from the top (m)
    double b;         // radius (m)
    double t;         // chimney height (m)
    double padH;      // key opening (m) (finger: lift)
    double padR;      // key cup radius (m) (finger: half its width)
    bool perforated;  // French (open-hole) key
    bool finger;      // a finger hole
    bool normallyClosed;
    int cell;
    double tSeries;   // chimney + inner + matching length (m), incl. grid offset
    double tRad;      // radiation (outer) end correction (m)
    double open = 0, target = 0;  // pad openness 0..1 (time along the stroke)
    bool closing = false;         // closing stroke: accelerates into the seat
    double stroke = 0.010;        // duration of the current stroke (s)
    double wait = 0;              // the stroke starts after this delay (s)
    float thRe = 0, thIm = 0;     // landing thud: the pad on its felt (flow, m^3/s)
    bool atRest = true;           // (setHoles: it lay where it was sent)
    bool held = false;            // pressed into its felt by a closing stroke
    double padIn = 0;             // air the pad pushes into the bore (m^3/s)
    double tClosed = 0;           // closed chimney length, incl. matching volume (m)
    double taClosed = 0;          // series length of the closed hole (negative, m)
    double a = 0;                 // bore radius at the hole (m)
    bool present = true;          // a piccolo has no C# and D holes (D foot)
    double glideWait = 0, glideStroke = 0;  // a glide's stroke: its delay and time (s)
    // The current stroke (PJ_HOLE_ENDSHAPE): the target it runs to, and its start (stroke
    // time and opening). A partial target (a shaded or half hole) ends at its own opening.
    double strokeTarget = 0, oFrom = 0, sFrom = 0;
  };

  // Geometry, in this order: the bore (diameter at x from the top, the
  // excitation at exciteX, the end), then the holes, then the radiators.
  void setGeometry(const std::function<double(double)>& diameter, double exciteX, double endX, bool closed);  // (Webster for designs)
  void addHole(double x, double b, double t, double padH, double padR, int flags, bool present = true);
  void finishHoles();          // cells, grid compensation, series lengths; holes at rest
  void addRadiators(bool window, double windowX);  // the window (a flue), the end, each hole cell
  void restHoles(const char* pattern);  // the fingers at rest (no strokes)

  void updateHoles(double dtBlock);
  // The branch of every hole at cell c, summed (several holes may share a cell).
  Branch cellBranch(int c, bool* any);
  // Nonlinear losses at the open holes: at playing levels the flow in a small
  // hole separates and sheds vortices (Dalmont et al. 2002; Atig et al. 2004),
  // a resistance ~ rho |u| / (2 Cd^2 S^2). Linearised for the flow's amplitude
  // over each control block (describing function, 8 / 3 pi), per hole cell.
  // (The amplitude smoothed over several periods: lossEnv_, kLossTau_.)
  void holeLosses();
  int nLossCells_ = 0;
  int lossCell_[kMaxHoles];
  double lossAcc_[kMaxHoles] = {}, lossR_[kMaxHoles] = {}, lossK_[kMaxHoles] = {}, lossEnv_[kMaxHoles] = {};
  double kHoleNl_ = 0, kLossTau_ = 0;
  double kHalf_ = 0.25;  // a half-holed finger hole: how far off it the finger is (its area ~0.16 open, restShape)
  double keyDelay();  // a random 0..PJ_KEYSPREAD start delay (s)
  Branch holeBranch(const Hole& h) const;
  // The hole's opening (0 closed .. 1 open: a pad's height, a finger's uncovered area)
  // at stroke time o of its current stroke.
  double holeShape(const Hole& h, double o) const;
  // A partial target's resting opening, and back (PJ_HOLE_ENDSHAPE 1: smoothstep, a finger's
  // travel across the hole read as the area it uncovers; 2: the target as the area).
  double restShape(double t) const;
  double restTime(double s) const;
  double kEndShape_ = 1;  // PJ_HOLE_ENDSHAPE: a partial target rests at its own opening
  // Flattement (setHover): the hole the finger hovers over (-1: none), its gap (m; 0: away), the
  // branches to be recomputed, the nearest gap and the fingertip's pad radius (m).
  int hoverHole_ = -1;
  int saidHoles_ = 0, saidHover_ = 0;  // (PJ_FLATT_DEBUG 2, 3: this one's blocks since it last said)
  double hoverGap_ = 0, kHoverMin_ = 0.4e-3, kHoverFar_ = 12e-3, kHoverPad_ = 6.5e-3;
  bool hoverMoved_ = false;
  void findHoverHole();
  // One bore step with the pads' puffs and thuds; the caller then solves the
  // excitation's cell (pOld, J: see Bore::step).
  void stepBore(float* pOld, float* jIn);
  // Radiation: d(flow)/dt of each opening, delayed to the listener; the window's
  // flow (a flue) is `windowQ`. Returns this sample's pressure (before extras).
  float radiate(double windowQ);
  // Key ticks, DC blocker, output scale.
  template <class SampleFn, class CtrlFn, class SettleFn>
  void processLoop(float* out, int n, SampleFn&& sampleFn, CtrlFn&& ctrlFn, SettleFn&& settleFn) {
    bool finite = true;
    if (fresh_) {
      fresh_ = false;
      settleFn();
      ctl_ = 0;
    }
    for (int i = 0; i < n; ++i) {
      if (ctl_ == 0) ctrlFn();
      ctl_ = (ctl_ + 1) & 15;
      out[i] = sampleFn();
      finite &= std::isfinite(out[i]);
    }
    if (__builtin_expect(!finite, 0)) {
      resetAir();
      std::fill(out, out + n, 0.0f);
      // (and this block's share of what waits for the room, huge where not yet infinite)
      // (aimed, the parts run ahead of the delayed sound checked here, by the longest of its delays: as much more)
      long back = n;
      for (int r = 0; aim_ && r < nRad_; ++r) back = std::max<long>(back, n + radDelay_[r] + 64);
      auto mute = [back](std::vector<float>& b) { std::fill(b.end() - std::min<long>(back, long(b.size())), b.end(), 0.0f); };
      for (auto& b : aimBuf_) mute(b);
      for (auto& b : spreadBuf_) mute(b);
      // (said at the first, and once more where it goes on: a fault that stays is silence for good)
      ++resets_;
      if (resets_ == 1 || resets_ == 100)
        std::fprintf(stderr, "%s: its model ran out of numbers, %s\n", inst_.name,
                     resets_ == 1 ? "a block muted and the air reset" : "100 blocks muted by now: a knob out of its range?");
    }
  }
  float finish(float y);

  double glide_ = 0;  // setGlide
  virtual void controlStep() = 0;
  virtual float sample() = 0;
  // startFresh: the settings jump to their targets (the keys here; each model
  // its own lips or embouchure on top).
  virtual void settle();
  bool fresh_ = false;

  const Instrument& inst_;
  double fs_;
  Bore bore_;
  Hole hole_[kMaxHoles];
  int nHoles_ = 0;
  int ec_ = 0;  // the excitation's cell
  std::function<double(double)> diam_;  // bore diameter (m) at x (m) from the top
  double endX_ = 0;
  double holeT_ = 0;  // default chimney (flute: tube wall + drawn chimney)
  // Radiators.
  int nRad_ = 0;
  int radCell_[kMaxHoles + 2];
  int radDelay_[kMaxHoles + 2];
  float radGain_[kMaxHoles + 2];
  float radPrev_[kMaxHoles + 2] = {}, radPrev2_[kMaxHoles + 2] = {};
  static constexpr int kOutRing = 1024;
  float outRing_[kOutRing] = {};
  int outPos_ = 0;
  Rng rng_{uint64_t(22222) << 32};
  double noiseNorm_ = 1;
  double whiteNoise() { return rng_.sym() * 1.732 * noiseNorm_; }
  float dcX_ = 0, dcY_ = 0, dcPole_ = 0.99935f;
  // (spreadOn: the rim's parts, their places and lobes, the weights now and dealt for this hit,
  // the lows' one pole, the parts' samples waiting for the room)
  bool spread_ = false;
  float spreadPlace_[3 * (kSpread + 1)] = {}, spreadLobe_[4 * (kSpread + 1)] = {};
  float spreadW_[kSpread] = {}, spreadTo_[kSpread] = {}, spreadLow_ = 0, spreadA_ = 0, spreadX_ = 0;
  Rng spreadRng_{1};
  std::vector<float> spreadBuf_[kSpread + 1], spreadOut_;
  // (aimOn: each radiator's place along the instrument (m from the top) and kind (-1 the
  // embouchure, -2 the foot, else its hole), its gain at 1 m, this sample's sound, its DC
  // blocker; the parts' places and lobes as posed, their samples waiting for the room)
  bool aim_ = false;
  bool transverse_ = false, fold_ = false;
  int aimBack_ = -1, aimMoved_ = 0;
  float aimTrim_ = 1, aimTrimTo_ = 1, aimTrimA_ = 0;  // (setAimTrim)
  float radX_[kMaxHoles + 2] = {}, radGain1_[kMaxHoles + 2] = {}, aimNow_[kMaxHoles + 2] = {};
  int radKind_[kMaxHoles + 2] = {};
  float aimDcX_[kMaxHoles + 2] = {}, aimDcY_[kMaxHoles + 2] = {};
  float aimPlace_[3 * (kMaxHoles + 4)] = {}, aimLobe_[4 * (kMaxHoles + 4)] = {};
  std::vector<float> aimBuf_[kMaxHoles + 4];
  // (beamOn: the bands, their one poles' coefficients and states, orders, gains; the low part's
  // lobe; the foot's radiator when aimed)
  int beamBands_ = 0, beamFoot_ = -1;
  bool beamOut_ = false, ring_ = false, sideKept_ = false;
  int far_ = 0;  // (setFar: 1, 2 heard)
  double ringUp_ = 0;  // (ringOn: the ring's beam over the horizontal, radians)
  bool ringChest_ = false;  // (ringChestOn)
  double ringB_ = 0, ringA1_ = 0, ringA2_ = 0, ringX_[2] = {}, ringY_[2] = {}, ringAirA_ = 0, ringAirLp_ = 0;  // (ringOn: the band's filter)
  float beamA_[2] = {}, beamLp_[2] = {}, beamN_[2] = {}, beamG_[2] = {}, beamLowLobe_ = 0;
  void beamSplit(float x, float* low, float* band);
  int ctl_ = 0;
  double testDp_ = 0;
  // (a wall's own flow into the room at the open end: src/saxwall.h, PJ_SAX_WALL; wallOn_ false: none)
  bool wallOn_ = false;
  float wallQ_ = 0;
  const float* room_ = nullptr;
  int roomN_ = 0, roomPos_ = 0;
  float pRoom_ = 0;
  // (A bottle: the room's pressure low-passed under its glass's modes, two sections, gain roomLpG_ 0: off. The glass is heard
  // far louder than it is, src/flute.cc, so a room that returned it to the air would make it howl.)
  double roomLpG_ = 0, roomLpA1_ = 0, roomLpA2_ = 0, roomLpZ_[2][2] = {};
  int resets_ = 0;
  int kRadOnly_;
  double kOut_;
  double kSeries_ = 1;
  double fingerSpeed_ = 1, kPadPump_, kKeyClick_, kKeySpread_, kThud_, kRelease_;
  float thudCos_ = 1, thudSin_ = 0, thudDecay_ = 0;
  int thudLeft_ = 0;  // samples until every thud has died out
  int nPumping_ = 0;
  Rng keyRng_{uint64_t(777) << 32};
  // Key impact: a few damped modes of the key and the tube wall.
  static constexpr int kTickModes = 3;
  double tickRe_[kTickModes] = {}, tickIm_[kTickModes] = {}, tickCos_[kTickModes] = {},
         tickSin_[kTickModes] = {}, tickDecay_[kTickModes] = {};
};

}  // namespace pajupilli
