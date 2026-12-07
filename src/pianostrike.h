// The grand's strike place in its middle register (GrandPiano.md 10), chosen by the director: once for the piece by its key
// and mode, or note by note by the roughness of its partials against the notes sounding with it and those coming next.
// The owner, 2026-12-04: he likes the strike at 1/10, "it fits the minor chords", and asked whether minor and major pieces
// could get different places; then: several places (1/7, 1/8, 1/10, 1/12), the most suitable chosen per note.
//
// A hammer at x of the speaking length weakens partial n by sin(n pi x): 1/7 removes partial 7 (a flat seventh), 1/8 the 8th
// (three octaves up: almost free), 1/10 the 10th (a major third three octaves up, which rubs on a minor third), 1/12 the
// 12th (a fifth).
//   - choosePieceStrike (PJ_PIANO_STRIKEMODE): the notes' pitch classes by how long they sound (capped at 2 s), Krumhansl's
//     major and minor profiles at every tonic, and the thirds over the best tonic: minor 1/10 (PJ_PIANO_STRIKEMINOR), major
//     1/8 (PJ_PIANO_STRIKEMAJOR; 7 the other candidate), unclear (the two modes within PJ_PIANO_STRIKEMARGIN of each other,
//     the thirds against the mode, a fit under 0.5) the grand's own 1/8.
//   - planNoteStrikes (PJ_PIANO_STRIKENOTE): each note in the middle register, its partials at each candidate place (sin(n
//     pi x) over a struck string's 1 / n^1.5, inharmonic, the same power at each place: they are played level-matched)
//     against every partial of the notes sounding at its start (all parts; decayed by how long they have sounded) and of
//     those starting in the next 0.6 s or beat (half weight, less the later), a Plomp-Levelt / Sethares roughness. The least
//     rough candidate, by more than PJ_PIANO_STRIKEHYST (2 %) over the key's place now, and only where the harmony at the
//     key changed since its last note: a repeated note keeps its colour (PJ_PIANO_STRIKESTEP 1: one step a change). Only
//     where the setting is consonant (its pitch classes free of seconds, sevenths and the tritone); none in jazz, blues and
//     rock (Direction::jazz, amped), where the roughness is the music's.
#pragma once

#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace pajupilli {

struct StrikeNote {
  double on, off;  // s
  long tick;
  int key, vel;
  int part;        // (channel * 128 + program; the piano part's own notes are planned)
};

struct PieceStrike {
  double n = 0;          // 1/n in the middle register (0: none, the grand's own)
  std::string why;
};
// The piece's place from all its pitched notes (not the drums).
PieceStrike choosePieceStrike(const std::vector<StrikeNote>& all);

struct NoteStrikes {
  std::map<std::pair<int, long>, float> at;  // (key, tick) -> 1/n, every planned note
  // (key, tick) -> why it has its place (for the strike log, PJ_PIANO_STRIKELOG): 'c' chosen, moved there (the least rough,
  // richness and the bowl weighed); 'b' kept, the best; 'y' kept, a better place within the hysteresis; 'd' kept in a
  // dissonant setting; 'h' kept, the harmony at the key unchanged; 'z' kept, nothing sounding; 's' no choice, the style
  std::map<std::pair<int, long>, char> why;
  std::string summary;
};
// One piano part's notes' places (part: its id in StrikeNote::part); `base`: the place the piece has without this (8, or
// the piece's); `style`: false where its roughness is the music's (jazz, blues, rock): every note at base.
NoteStrikes planNoteStrikes(const std::vector<StrikeNote>& all, int part, double base, bool style, double quarter);

// The score (2026-12-07). The roughness alone is nearly a straight line in the spectrum's richness (over eight Yamaha
// pieces each place's mean roughness over 1/8's 0.83-0.96 at 1/5, 1.05-1.21 at 1/20): it takes the dullest place in
// range (1/5 80 % of the notes over 1/5 .. 1/20; 1/8 97 % over 1/8 .. 1/24). So each place is scored
//   r - PJ_PIANO_STRIKERICH (0.4) q + PJ_PIANO_STRIKEPRIOR (0.1) log2 (n / centre)^2,
// r its roughness over the piece's place's, q ln (its effective number of partials, e^ the entropy of their powers, over
// the piece's place's): the owner, "favor the more rich spectra". The bowl round PJ_PIANO_STRIKECENTRE (the piece's
// place when the key chose one, else 1/12, inside 1/8 .. 1/24) keeps the nearly straight score from jumping to an end.
// Over 1/8 .. 1/24 the places taken: 1/8 19 % (with the dissonant settings' kept notes), 1/11-1/13 22 %, 1/14-1/17 50 %,
// 1/18-1/19 7 %, 1/20 and up under 1 %. PJ_PIANO_STRIKESTATS 1: the means and the places taken, printed.
// The per-note chooser's candidates (with `base` among them): every 1/n in the range, or with PJ_PIANO_STRIKESET=old the
// first four, 1/7, 1/8, 1/10, 1/12.
// The range: PJ_PIANO_STRIKEMIN .. PJ_PIANO_STRIKEMAX, every whole n between (the owner, 2026-12-07: "hammer can be
// 1/8..1/24 spectral choise"; rows to 1/5 .. 1/32, past them the end rows).
constexpr int kStrikeNLo = 8, kStrikeNHi = 24;
constexpr double kStrikeCentreDefault = 12;  // (the bowl's centre without a piece's place, by measurement)
int strikeNLo();
int strikeNHi();
// A place 1/n held to the range (the owner, 2026-12-07: "make setting PJ_PIANO_STRIKEMIN to a value to be respected"): the
// nearest end. Every middle place goes through it: the chooser's, the piece's by its key, PJ_PIANO_MIDSTRIKE's and the
// grand's own 1/8 (unplanned and live keys too: with PJ_PIANO_STRIKEMIN 10 no middle key strikes at 1/8).
double strikeClamp(double n);
// The middle's own place, 1/n at full share, when nothing is planned: PJ_PIANO_MIDSTRIKE, or 8, held to the range; 0 when
// that is the grand's own 1/8 (as built).
double strikeMidOwn();
constexpr double kStrikePriorDefault = 0.1;   // (PJ_PIANO_STRIKEPRIOR's default, by measurement)
constexpr double kStrikeRichDefault = 0.4;   // (PJ_PIANO_STRIKERICH's default, by measurement)
// The hammer's nearest place to the string's end at a MIDI key (21 .. 108): 1/n with n at most 2 x its speaking length
// over the felt's footprint (Piano::hammerPatch), the footprint's half kept off the termination: 99 (none) in the bass,
// 24 at G6, 20 at C7, 14 at C8. Computed from the grand as built (PJ_PIANO_STRIKELIMITS=1 prints it).
constexpr int kPianoStrikeNMax[88] = {
    99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 96, 91, 87, 83, 79, 76, 73, 70, 67, 64, 62, 59, 57, 55, 53, 51, 49, 47, 45, 44, 42, 40, 39, 38, 36, 35, 34,
    33, 32, 31, 30, 29, 27, 26, 25, 25, 24, 23, 22, 21, 21, 20, 20, 19, 18, 18, 17, 17, 16, 16, 15, 15, 14, 14, 14};
inline double strikeKeyLimit(int midi, double n) {
  return midi < 21 || midi > 108 ? n : std::min(n, double(kPianoStrikeNMax[midi - 21]));
}
// The grand's own strike place at a MIDI key (a share of the speaking length from its far end from the bridge): the
// Steinway D's per key (PJ_PIANO_STRIKETABLE=steinwayd, the default; src/pianostriketable.h), or PJ_PIANO_STRIKE (0.125)
// for every key (=flat, or PJ_PIANO_STRIKE set).
bool strikeTableOn();
double strikeOwnX(int midi);
bool strikeSetOld();
std::vector<double> strikeCandidates(double base);

// The roughness of one note's partials at the place 1/n against a context (for tools and the log): the tested rows.
double strikeRoughness(int key, double n, const std::vector<std::pair<int, double>>& context);

}  // namespace pajupilli
