// The room the instruments play in: a reverberant space of its own that they
// all sound into and that sounds back into them.
//
// - The room is a shoebox (2.604 : 2.134 : 1, no small integer ratios) of the given volume. The players sit
//   on a line across the stage near the front wall (high instruments on the
//   left); the listener is a pair of microphones 2 m apart further into the
//   room, aimed out to the sides (55 degrees, between omni and cardioid).
// - Early sound: the direct sound and the reflections off the six surfaces up
//   to second order (image sources: 24 per player and microphone), each 1/r,
//   r/c late and reflected sqrt(1 - alpha) per wall (alpha = A / S; hard side
//   walls, an absorbing audience floor), picked up by the microphone facing
//   them: a player on the left is heard off the right wall in the right
//   channel (the stage mirrored), within the first tens of milliseconds.
// - The reverberant field is a feedback delay network: 32 delay lines (lengths
//   around the room's mean free path 4V/S; PJ_ROOM_DENSE=0: 16, as before), mixed by an orthogonal matrix
//   (Hadamard / sqrt(lines)), each line losing what the walls and the air absorb in its
//   length (Sabine RT60, shorter at high frequencies). Each player feeds it
//   through three allpass diffusers (an echo becomes a dense burst) along its
//   own random direction over the lines, and every listener (the microphones,
//   the players) takes its own random combination: the field soon comes from
//   everywhere, the same for a player on the left as on the right. Its level
//   follows diffuse-field theory: p_rev^2 / p(1 m)^2 = 16 pi / A, with the
//   absorption area A = 0.161 V / RT60.
// - Each player hears the reverberant field plus every other player's direct
//   sound (1/r, delayed by r/c). That pressure acts on its open holes,
//   embouchure and foot, playing or not: a silent flute in the pool rings in
//   sympathy.
//
// The instruments are computed in blocks (kBlock samples); what they hear in a
// block is what the room had at the end of the one before. The direct paths are
// shortened by one block for that; the room's own field arrives later than a
// block anyway.
#pragma once

#include <cmath>
#include <string>
#include <vector>

#include "snaregate.h"

namespace pajupilli {

struct RoomSpec {
  const char* name;
  double volume;    // m^3
  double rt60;      // s, mid frequencies
  double listener;  // listener distance from the players (m)
  // A gated reverb (Phil Collins, the 80s snare and toms): the reverberant
  // field at the microphones (the ambience mics), compressed hard (its body
  // held up, not decaying), passes through a gate keyed by the dry sound:
  // each hit opens it for `gate` seconds (s; 0: none), then it shuts fast.
  double gate = 0;
  // The players this many metres further back from the microphones than the stage's line (as far
  // as the stage's depth allows), the mix's loudness kept: less direct sound against the room.
  // And the grand's room microphones (ambienceArray) hear them too.
  double back = 0;
  bool ambience = false;
  // The reflections' and the reverberation's power at the microphones over the direct sound's, x this (the direct
  // sound as it was): a synth lead's room made wetter than its distance can (the owner, 2026-12-05: "perhaps just 7x the wet
  // sound in relation to the dry sound"; src/midifile.cc PJ_LEAD_WETX).
  double wetRatio = 1;
  bool floating = false;  // (a floating part's own larger room (src/midifile.cc): its reverb is the room's, no send fixed by the instrument)
  double stageX = 0;      // (the part's place across the stage, m from centre, - left .. + right; OrchestraConfiguration.md)
};
// "dry" (no room), "studio", "smallhall", "hall" (default), "concert" (a symphony hall), "church"; nullptr if unknown.
const RoomSpec* findRoom(const std::string& name);

class Room {
 public:
  static constexpr int kBlock = 32;  // samples per block (0.67 ms)
  static constexpr int kLines = 32;  // (at most: nl_ of them in use)
  // x: each source's place across the stage (m, left negative).
  Room(const RoomSpec& spec, const std::vector<double>& x, double fs = 48000);
  // One block of n <= kBlock samples. src[i]: source i's sound at 1 m (Pa).
  // atSource[i]: the room's pressure at source i (Pa) for the next block.
  // left/right: the listener (Pa; the direct sound plus the room about as loud
  // as a source alone at 1 m), added to; each source's early sound (direct and
  // reflections) times listenGain[i] (a microphone's balance).
  void process(const float* const* src, int n, float* const* atSource, float* left, float* right,
               const float* listenGain);
  // A source whose sound differs with direction (Tube::takeDipole): its three axes in the room
  // (3 x 3: x to the listener's right, y towards the listener, z up). Every path from it to a
  // microphone, direct or off the walls, leaves it in its own direction (a reflection's as
  // mirrored by its walls) and carries the three parts by how much of each axis lies along it:
  // what moves the two halves of a top against each other reaches the left wall and the right
  // with opposite signs, and nothing straight ahead. The reverberant field takes the three
  // parts' power (a third of each: its mean over all directions).
  // parts: 3, or 8 (Tube::dipoleParts): five more, the second order in those axes (lobes2), each path taking them by its
  // direction as it leaves, the reverberant field a fifth of each's power.
  // parts 10: two more, the top's highs beamed along its normal (beam: their orders n, two; and the normal, three: a path at
  // angle theta to it takes each by sqrt(2 n + 1) ((1 + cos theta) / 2)^n, its mean power over all directions 1; the
  // reverberant field the whole of each part's power). setBeamAxis turns the normal (the player moving it), the paths'
  // gains ramped across the next process().
  void setAxes(int s, const float* axes, int parts = 3, const float* beam = nullptr);
  void setBeamAxis(int s, const float* axis);
  static constexpr int kDirParts = 10;
  // The second order's five parts' gains on a path leaving along u (in the source's axes, unit): real spherical
  // harmonics of order 2 whose squares sum to 1 in every direction (each's mean power over all directions a fifth).
  static void lobes2(const float* u, float* q) {
    q[0] = 1.7320508f * u[0] * u[1];
    q[1] = 1.7320508f * u[1] * u[2];
    q[2] = 1.7320508f * u[0] * u[2];
    q[3] = 0.8660254f * (u[0] * u[0] - u[1] * u[1]);
    q[4] = 0.5f * (3 * u[2] * u[2] - 1);
  }
  // A source that sends its highs along an axis, both ways, and little in the plane across it (a
  // drum's head, up and down; the axis in the room's frame, as setAxes): above fc (one pole) each
  // early path takes them by its own angle, upDown(); the reverberant field the whole sound as
  // before (the power's total is kept). Below fc alike all round. (A source with parts has them in its lobes.)
  void setUpDown(int s, const float* axis, double floor, double fc);
  // A source swaying (a cymbal on its tilter, the owner 2026-11-29: "it sends the energy in different places of the
  // room with its sway, changing the reverberation dynamics"): its highs (over ~1 kHz) go into the reverberant
  // field along np directions of their own over the delay lines, weighted as they are dealt now (w,
  // about 1 each; round the source, the first to the listener's right, the second on towards them):
  // the place in the hall they go to turns with them, and what goes towards the audience (which takes half
  // of it) loses level. Weights of 1: the level as before.
  void setSway(int s, const float* w, int np);
  // ... the gain of a path at cos `c` to the axis: `floor` across it against 1 along it, the mean power over all directions 1.
  static double upDown(double c, double floor) {
    const double f2 = floor * floor;
    return std::sqrt((f2 + (1 - f2) * c * c) / (f2 + (1 - f2) / 3));
  }
  // The sources' three parts for the next process() ([3 * source + k], n samples each; null: none).
  void setDipoles(const float* const* dip) { dip_ = dip; }
  // A source made of parts at their own places (a vibraphone's bars; Tube::parts): np parts at
  // places (3 each, m from the source: x to the listener's right, y towards the listener, z up).
  // Each path to a microphone, direct or off the walls, then takes each part by its own length
  // (the path's direction as it leaves the source, along the part's offset: the bass bar's
  // reflection off the left wall comes a little sooner than the treble's), instead of the
  // source's own sound; the network and the other players still hear the source's whole sound.
  // lobes (4 each, or null): each part's direction and strength a: a path leaving at angle theta
  // to it carries the part x (1 + a cos theta); a from 10 up: upDown() about it, the floor a - 10
  // (a drum's head); a below 0, a beam of order n = -a (a bell's
  // highs): x ((1 + cos theta) / 2)^n, and its share in the reverberant field as it points:
  // what goes into the hall ahead the audience takes, what goes into the stage stays (partRev).
  void setParts(int s, int np, const float* places, const float* lobes = nullptr);
  // Source s's parts (setParts) moved to new places, their lobes turned (a shakuhachi aimed by
  // its player): every path takes its new length and gain over the next process(), the gain
  // ramped and a path whose delay changed crossfaded from the old delay into the new one.
  void moveParts(int s, const float* places, const float* lobes = nullptr);
  // Source s, one without parts (a bowed string's body with its directional parts), gone to `at` (m from its place, as places)
  // with its player: every path from it, the scattered ones with their mirror's, takes its new length, crossfaded over the next
  // process(). Its directions stay (a few centimetres in metres). False: not yet (before the first process()).
  bool moveSource(int s, const float* at);
  // Source s's parts go metres, not centimetres: their paths' lengths from where they are (partPaths). heard: the
  // microphones' pattern, too, takes each path from where the part is, not from the source's first place.
  void setFar(int s, bool heard = false);
  // The parts' sound for the next process() ([partFrom(s) + j], n samples each; null: none).
  void setPartSignals(const float* const* p) { part_ = p; }
  int partFrom(int s) const { return partFrom_.empty() ? 0 : partFrom_[s]; }
  int partCount() const { return partFrom_.empty() ? 0 : partFrom_.back(); }
  int sources() const { return int(x_.size()); }
  // The microphones' gain on everything the room delivers (early and late):
  // an instrument bringing its own early sound to the listener takes it too.
  float micGain() const { return micGain_; }
  // Of the energy a steady source at the stage's centre brings to the microphones, the share
  // that comes straight from it (the rest: the room's reverberant field; a dry room: all direct).
  double directShare() const { return directShare_; }
  const RoomSpec& spec() const { return spec_; }
  // Room microphones for a recording (a grand's): count omnis around the stage's centre, each at
  // its own angle (the golden angle apart, kept within the walls: a mic that would stand outside
  // turns towards the hall at the same distance) and its own distance, near .. far spread evenly
  // (a van der Corput sequence, independent of the angles). Each hears the sources' direct sound
  // and first reflections and the reverberant field by its own tap; every mic goes to both
  // channels, weighted by where it stands across: left 0.5 (1 - x / far), right 0.5 (1 + x / far).
  // Mixed in under the main pair, which stays as it was: PJ_ROOM_AMB_DB (-10) on all of the array,
  // PJ_ROOM_AMB_EARLY_DB more on its direct sound and reflections (a channel's: the mics' weighted
  // mean). False: the room is too small for them (the far distance
  // straight out, the near one to each side): nothing changes.
  bool ambienceArray(int count, double near, double far, bool say = true);
  int ambienceMics() const { return ambMics_; }
  // A drum gated (src/snaregate.h), keyed by the sources' dry sound in a band: what the room gives
  // back at the microphones (the reverberant field), or the close sound (the direct and the
  // reflections) alone. closeGains(): the close gate's gain over the last process() (null: none),
  // for what the caller adds of the drum itself.
  void setGate(const DrumGate& g);
  const float* closeGains() const { return gate_.on && gate_.close ? gateBuf_.data() : nullptr; }
  // Source s's first reflections off the side walls: when, and how much louder
  // in the right channel than the left.
  std::string lateral(int s) const;

 private:
  template <int NL>
  void block(const float* const* src, int o, int n, float* const* atSource, float* left, float* right,
             const float* listenGain);
  // The network's lines in use (PJ_ROOM_DENSE): 32, or 16 as before. With 16 the treble's level from key to key
  // in the rooms jumped by the network's own sparse modes, shared by both microphones (weaknesses.md).
  int nl_ = kLines;
  std::vector<int> quiet_;      // [source] samples of silence so far (up to forget_)
  int forget_ = 0;              // silence after which a player's rings and diffusers hold nothing
  std::vector<int> tapFrom_;    // [source] its first path in early_ (and one past the last source's)
  std::vector<float> din_;      // [source][kBlock] the block through the diffusers
  RoomSpec spec_;
  std::vector<double> x_;
  double fs_;
  // The network.
  static constexpr int kLineRing = 16384;
  std::vector<float> line_;     // [line][kLineRing]
  int len_[kLines], pos_ = 0;
  float b0_[kLines], a1_[kLines], lp_[kLines] = {};
  float bassC_[kLines] = {}, bass_[kLines] = {}, bassA_ = 0;  // (the bass's longer decay: a low shelf in each line's loop)
  float inGain_, micGain_ = 1, micDiffuse_ = 1, wetGain_ = 1;
  double directShare_ = 1;
  // The microphones' pattern a + (1 - a) cos (0.6: between omni and cardioid,
  // 14 dB down at the back) and their angle out from the stage (55 degrees).
  static constexpr double kMicPattern = 0.6, kMicAngle = 55 * 3.14159265358979 / 180;
  std::vector<float> inDir_;    // [source][line], unit length
  std::vector<float> outDir_;   // [tap][line], unit length; taps: sources, then left, right
  // Input diffusers: three allpasses per source.
  static constexpr int kDiff = 3, kDiffRing = 1024;
  int diffLen_[kDiff];
  std::vector<float> diff_;     // [source][kDiff][kDiffRing]
  // Each source's recent sound, for the direct paths and the reflections.
 public:
  static constexpr int kRing = 16384, kSpan = kRing + kBlock;  // (its first block again past its end)
 private:
  std::vector<float> ring_;     // [source][kSpan]
  // (PJ_ROOM_EMIT: the early sound on its way to each microphone, [microphone][kSpan]: a source's block is added
  // where it will arrive, each path at its delay ahead of now; a run past the ring's end stands in its last block
  // and is folded to the start as it is read)
  std::vector<float> eRing_;
  std::vector<int> emitPlain_;  // (a source's mirror paths, as numbers among its paths: scratch)
  int rpos_ = 0;
  std::vector<int> dDelay_;     // between players: [to][from] samples
  std::vector<float> dGain_;
  // The gate (RoomSpec::gate): the input's envelope, its recent peak, the hold left, the gain.
  float gateFast_ = 0, gateSlow_ = 0, gatePeak_ = 0, gateHold_ = 0, gateGain_ = 0;
  // (setGate: its key's band-pass and envelopes, the hold left, the gain)
  struct Gate {
    bool on = false, close = false;
    float b0 = 0, a1 = 0, a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
    float fast = 0, slow = 0, peak = 0, stroke = 0, gain = 1, open = 1, shut = 1, thresh = 0.1f, stay = 0.06f, drop = 0;
    float kFast = 0, kSlow = 0, kPeak = 0, kOpen = 0, kShut = 0;
    int hold = 0, left = 0;
    float step(float in);
  } gate_;
  std::vector<float> gateBuf_;  // (the close gate's gain, sample by sample)
  float compEnv_ = 0, compPeak_ = 0;  // the ambience's compressor: its level, its recent peak
  struct Tap {
    int src, mic, delay;
    float gain;
    int u, w, z;              // the image (walls hit)
    float n[3] = {0, 0, 0};   // the path's direction as it leaves the source
    float dg[kDirParts] = {};  // the source's directional parts' gains on it (3, 8 or 10: setAxes)
    float dgFrom[2] = {};      // (the beam parts' gains at the start of a turning call: setBeamAxis)
    float up = 0;             // (setUpDown: the highs' gain on it, less 1)
    bool scattered = false;   // (a part of a wall's scattered cluster, not the mirror path)
  };
  const float* const* dip_ = nullptr;
  // Parts (setParts): [source] the first part's index (and one past the last source's); each
  // part's ring and how long since it last sounded; for each of a source's taps (in early_'s
  // order), each part's delay and gain.
  const float* const* part_ = nullptr;
  std::vector<int> partFrom_;
  std::vector<float> pring_;      // [part][kSpan]
  std::vector<int> pquiet_;       // [part]
  std::vector<int> pDelay_;       // [part][tap of its source]
  std::vector<float> pGain_;
  std::vector<int> pTap_;         // [source] its parts' first entry in pDelay_ / pGain_
  // (moveParts: where the paths were at the start of this process() and where they go next;
  // [source] 1 moved since, 2 moving in this call; the call's length)
  std::vector<int> pDelayFrom_, pDelayNext_;
  std::vector<float> pGainFrom_, pGainNext_;
  // (... the same delays unrounded: a source that goes metres, setFar, is heard through a delay that glides (sendGlide), not
  // from sample to sample)
  std::vector<float> pExact_, pExactFrom_, pExactNext_;
  std::vector<char> pMove_;
  int rampN_ = 1;
  // (a beamed part's share in the reverberant field, and its first pose's: partRev)
  std::vector<float> pRev_, pRevRef_, pRevG_, pNorm_;  // (pNorm_: [part] its early paths' gain, setParts)
  void partRev(int s, const float* lobes, bool first);
  void partPaths(int s, int np, const float* places, const float* lobes, std::vector<int>& dl, std::vector<float>& gn, std::vector<float>& exact) const;
  size_t partTapAt(int s) const;
  std::vector<char> far_;       // [source] (setFar)
  bool glides(int s) const { return size_t(s) < far_.size() && far_[size_t(s)]; }
  // (moveSource: [source] 0 never moved, 1 standing where it went, 2 moved since the last process(), 3 moving in this one; [tap]
  // its delay and its gain's factor now, and at the start of the call)
  std::vector<char> went_;
  std::vector<int> wDelay_, wDelayFrom_;
  std::vector<float> wGain_, wGainFrom_;
  std::vector<char> hasDip_;    // [source]: its directional parts (0: none, 3, 8, 10)
  std::vector<float> beamOrd_;  // [2 * source + b]: its beam parts' orders (setAxes)
  std::vector<char> beamMove_;  // [source]: 1 its beam turned since the last process(), 2 turning in this one
  std::vector<float> beamAxis_;  // [3 * source + k]: the axis beamGains last computed for (a block that turns it
                                 // no more does not recompute its pow's)
  void beamGains(int s, const float* axis);
  // (setSway: [source] how many; [source][part][line] their directions; [source][line] the mix now; the one pole's state)
  static constexpr int kSway = 16;
  std::vector<int> swN_;
  std::vector<float> swE_, swDir_, swLp_;
  float swA_ = 0;
  std::vector<float> upA_, upLp_, upRing_;  // (setUpDown: [source] the one pole (0: none), its state; [source][kSpan] the highs)
  std::vector<float> dring_;    // [kDirParts * source + k][kSpan]
  std::vector<float> inDirDip_; // [kDirParts * source + k][line], unit length
  std::vector<Tap> early_;      // to the microphones: direct and reflections
  struct AmbTap { int src, delay; float gl, gr; };
  std::vector<AmbTap> amb_;     // the room microphones' direct sound and first reflections, mixed to left and right
  std::vector<int> ambFrom_;    // [source] its first entry in amb_ (and one past the last source's)
  int ambMics_ = 0;
  alignas(64) float ambDir_[2 * kLines] = {};  // the array's reverberant field, left and right (its level in it)
  double wid_ = 0, len_m_ = 0, hei_ = 0, ys_ = 0, alpha_ = 0, yb_ = 0;
  int lead_ = 0;  // (yb_: the players' own depth, ys_ the stage's; the shoebox, the stage's depth, the walls' absorption)
  // (the early sound's side signal high-passed, PJ_ROOM_BASSMONO: two Butterworth sections and their states; on: a corner)
  double sideB_[2][3] = {}, sideA_[2][2] = {}, sideZ_[2][2] = {};
  bool sideHp_ = false;
  // (... and the late field's, PJ_ROOM_BASSMONO_LATE: its own corner and states)
  double lateB_[2][3] = {}, lateA_[2][2] = {}, lateZ_[2][2] = {};
  bool lateHp_ = false;
};

}  // namespace pajupilli
