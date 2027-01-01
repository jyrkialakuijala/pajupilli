// The kick's length tied to the rhythm: the director's choice for a piece (planKickLength, -play;
// printed on stderr). In a groove, the drummer's bass drum is
// a magical one, as a modern record's kick sounds: its body flat through a note value of the piece,
// a sixteenth, an eighth, a dotted eighth, a quarter (in a triplet groove a triplet eighth, two
// thirds of a quarter), exactly, at the tempo now (SongClock), then dropping quickly. A hand no
// drummer has: from the stroke it holds the heads' modes under PJ_KICK_LEN_HOLDHZ without their
// loss (PJ_KICK_LEN_HOLD of it taken away), the beater's click and the rest dying as they do; over
// the value's last PJ_KICK_LEN_FADE ms it comes down on both heads, their loss rising (a half
// cosine) until the body has lost PJ_KICK_LEN_DEPTH dB more than it would have, the high modes
// first; it stays on until the next stroke lifts it. Not a gate: the drum itself stops. A drum
// machine's kick the same way: the 808's bridged-T's loss (its decay control) held, then let down,
// the electronic kit's VCA envelope held, then its fall made quick.
//   Never on the orchestra's bass drum, a jazz kick (an open drum's ring is its sound), a brushed
//   kit's, a ballad's. Only in a groove (16 kicks or more, 0.4 a beat or more). Held (PJ_KICK_LEN_HOLD over
//   0, the default), every such groove's kick is as long as the value, whatever its ring; with
//   PJ_KICK_LEN_HOLD 0 only where the ring is longer than x0.8 the kicks' usual distance (a kick that dies
//   away before the next is left alone). The value:
//   of the grid's within the kicks' shortest common distance (one in ten of their distances or more),
//   60 ms or more (not held: shorter than the drum's ring), the one nearest PJ_KICK_LEN_MS (150) ms.
//   It sounds "commercial" (the owner, 2026-12-12: more interesting, and more commercial): on by default,
//   off where the record is meant as a played one: folk, bluegrass or a string band, punk, a garage band
//   (midifile.cc reads them: the file's name and tracks' words, the instruments, the tempo).
//   PJ_KICK_LEN (1): 0 never, 1 by the rule, 2 wherever such a kick plays a groove, its ring short or
//   not, an open (jazz) kick's too outside a jazz piece, a played record's too; a jazz piece's is left open whatever
//   the mode.
//   PJ_KICK_LEN_BEATS (0): this value of the quarter note for every piece the rule (or 2) takes.
//   PJ_KICK_LEN_HOLD (1): the share of the body's loss the hand takes away through the value (0: the
//   drum's own decay, then the hand). PJ_KICK_LEN_HOLDHZ (150) Hz.
//   PJ_KICK_LEN_FADE (12) ms: the drop (at most a third of the value, at least 4 ms).
//   PJ_KICK_LEN_DEPTH (43) dB: what the drop has taken by the end.
#pragma once

#include <string>
#include <vector>

namespace pajupilli {

struct KickLengthInput {
  std::vector<double> beats;  // the kick's strokes (35, 36), in quarter notes, in order
  std::vector<int> keys;      // ... their keys, one a stroke: as many as beats (otherwise no plan)
  const char* inst = nullptr; // what plays them: "analog-kit", "electronic-kit", or the chosen kick (src/kick.cc)
  bool jazz = false, ballad = false, classical = false, brushes = false;
  const char* played = nullptr;  // a played record's style, where the kick rings as it is (folk, bluegrass, punk, a garage band; nullptr: none)
  double bpm = 120;
};
// Plans it for the piece; what it chose, to print.
std::string planKickLength(const KickLengthInput& in);
// The length for a stroke on this instrument now (s; 0: let it ring): the planned note value at the
// tempo SongClock keeps (the planned tempo's where the clock is not running).
double kickLengthNow(const char* inst);

// The hand's schedule for one stroke: through the value the body's loss x (1 - hold), the rest x 1;
// over the drop both rise to x top at the end, and stay.
struct KickHand {
  long t = -1, from = 0, to = 0;  // samples since the stroke (-1: no hand), the drop's start and end
  double top = 1, hold = 0, holdHz = 150;
  // How much of the heads' stretch is left (x their tension's rise): the held body keeps its level, and the stroke's sharpness with it, so
  // the stretch relaxes here at the pace of the unheld drum's loss and the note still falls; 1 at a stroke, eased from where it was over
  // 2 ms. PJ_KICK_LEN_GLIDE 0: always 1, the pitch held too.
  double relax = 1, relaxFrom = 1, alpha = 0, fs = 48000;
  // A stroke (len: s; 0: no hand) on a drum whose slowest low mode loses `alpha` nepers a second.
  void plan(double len, double loss, double rate);
  // n samples on: the loss's factor above holdHz and under it (1, 1: free).
  void step(double* x, double* xLow, int n = 1);
  bool on() const { return t >= 0; }
};

}  // namespace pajupilli
