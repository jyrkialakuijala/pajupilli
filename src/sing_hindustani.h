// North Indian (Hindustani) classical singing: khayal, and a bhajan as its plain case (the owner, 2026-12-08).
// SingerDesign.md 3.3 (gestures), 3.6 (oscillations that are not vibrato), 6.5 (ornaments), 6.8 (tuning), 14
// (khayal's sam); research/singing_hindustani.md.
//
// The raga. The director's reading finds it before anyone plays, as it finds a maqam (src/maqam.h): named in the
// file's name, its titles or track names ("Raga Yaman", "Darbari"), or asked for (PJ_SINGER_RAGA=yaman, or
// darbari:D / darbari:2 with Sa's pitch class; "off": nothing of this file; "plain": the gestures without a raga),
// else, in a piece that is Indian by its titles or its words (Hindi, sargam, a tarana), guessed from the scale over a
// drone's Sa when the scale is one raga's and no other's of the table (Darbari and Bhimpalasi are never guessed:
// their scales are Asavari's and Kafi's). Sa: the drone's (a part on one or two pitch classes: the tanpura's Pa-Sa-
// Sa-Sa or Ma-Sa-Sa-Sa; the one struck most), else the knob's, else the pitch class the raga's scale fits the melody
// on with the most weight on Sa and Pa.
// The tuning: the raga's shrutis over Sa, just intonation against the drone (Sa and Pa fixed, 3/2), one table a
// raga (kRagas in sing_hindustani.cc), set as the piece's tuning for everyone (keyTuning: the drone's strings, the
// singer, any other part), as a maqam's is. PJ_SINGER_RAGA_TUNING=0: equal temperament.
//
// The gestures (the singer's pitch line, in place of the legato and the vibrato of the Western schools):
//   meend:   the slow glide into a note from the one before: down, it lets go early and sinks evenly; up, it lingers
//            and runs in late; a wide one may touch a note of the raga on its way; the raga's own meends (Yaman's
//            Pa-Re through Ga, Darbari's ni-Pa) always, others by the tempo (vilambit most);
//   kan:     a touch of a neighbouring note of the raga at a note's beginning (60-90 ms), the raga's own where it
//            has one (Yaman: Ni before Sa, tivra Ma before Pa; Darbari: Ma before ga);
//   andolan: the slow swing on the raga's own degrees (Darbari's ga and dha, Bhairav's re and dha): one-sided,
//            under the note, 1-2 Hz, begun from the note above, a whole number of swings, ending on the note;
//   gamak:   in a taan (a run of quick notes) each note thrown up from below, heavy; and a held note shaken at
//            5.5-6.5 Hz against its lower neighbour;
//   khatka, murki: a quick turn of three or four of the raga's notes at a note's beginning or end;
//   no vibrato: a held note is straight.
// Which, by rule: the interval, the notes' lengths, the tempo (vilambit: meend and andolan; drut: gamak and the
// taan's articulation), the raga's table, a bhajan's plain manner (few, small), the choices among equals by Rng
// (Stream::kSingerHindustani, by the singer). A note on the cycle's first beat (sam: the bar's first beat as the
// score writes the tala) is landed on exactly: no touch before it, a meend into it complete at the beat; and the
// singer's clock (JazzSinger::leanClock) leaves the written times alone in such a piece. Two joined notes with no
// gesture between them are a quick step (PJ_SINGER_HIND_JOIN_MS, 90), not the Western legato's slow slide.
// PJ_SINGER_HINDUSTANI=0: no gestures (the tuning stays); khayal / bhajan: the manner forced.
// PJ_SINGER_HIND_LOG=1: each note's gesture.
#ifndef PAJUPILLI_SING_HINDUSTANI_H_
#define PAJUPILLI_SING_HINDUSTANI_H_

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "maqam.h"
#include "streams.h"

namespace pajupilli {

struct SungNote;
struct SitarStroke;

// The piece's raga, as the director's reading left it (off: not a piece of this tradition).
struct HindustaniPiece {
  bool on = false;
  int raga = -1;        // into the table (-1: none known: the gestures by the notes the part uses)
  int sa = -1;          // Sa's pitch class (-1: not known)
  bool tuned = false;   // the raga's tuning is the piece's
  bool bhajan = false;  // the plain devotional manner (by the titles; the singer adds its words' say)
  std::string name;
};
HindustaniPiece& hindustaniPiece();

// The reading: the piece's notes and names (the maqam's input), its lyric texts. Sets hindustaniPiece() and, when a
// raga's tuning is to be the piece's, *tuning. Returns the line to print ("": nothing found, nothing changed).
std::string readRaga(const MaqamInput& in, const std::vector<std::string>& lyrics, KeyTuning* tuning);

// A raga's place for a degree (semitones over Sa, 0 .. 11), cents over Sa; its name; how many there are.
int ragaCount();
const char* ragaName(int raga);
double ragaCents(int raga, int degree);
// Its notes: bit d set for d semitones over Sa (0: no such raga).
unsigned ragaMask(int raga);

// One singer's gestures over its part.
class HindPlan {
 public:
  // What to add to the pitch asked of the voice (as Synth::Expr::cents takes it) on note `note`, `u` s into its
  // sung vowel of `len` s; and what to add to the note's own asked pitch (semitones): the voice holds one pitch
  // through a run of joined notes and the plan moves it.
  float cents(int note, double u, double len) const;
  float carry(int note) const;
  bool sam(int note) const;
  std::string summary() const { return summary_; }
  struct Gesture;
 private:
  friend std::shared_ptr<HindPlan> hindustaniPlan(const std::vector<SungNote>&, const std::vector<char>&, const std::vector<int>&, uint32_t, Stream);
  friend std::vector<SitarStroke> sitarStrokes(const std::vector<SungNote>&, int, double, uint32_t);
  std::vector<Gesture> g_;
  std::string summary_;
};

// The plan for a part (null: the piece is not of the tradition, or the gestures are off). newSyl: the note begins a
// syllable with a text; phraseFirst: each phrase's first note. (A part whose words are a bhajan's: the plain manner.)
std::shared_ptr<HindPlan> hindustaniPlan(const std::vector<SungNote>& notes, const std::vector<char>& newSyl, const std::vector<int>& phraseFirst,
                                         uint32_t singer, Stream stream = Stream::kSingerHindustani);

// The same gestures under a sitarist's left hand (gayaki ang): the string stopped at a fret and pulled aside, so only
// ever up from it. A meend begun while the stroke before still sounds (PJ_SITAR_CARRY, 0.8 s) goes on with that
// stroke, if its note also ends within 1.4 s more, before the string has died away: several notes from one; later, or
// into an accented or a longer note, the string is struck anew on the old pitch and
// pulled into the note. A swing or a touch under the note is played from a lower fret, the string pulled up to the
// note (Darbari's ga from Re). The singer's gamak of a taan is left out, and in
// a jhala (jhala.h) every note is struck: each a plain stroke.
struct SitarStroke {
  int first = 0, last = 0;  // the line's notes on this stroke
  int fret = 0;             // the key stopped
  std::vector<std::pair<double, double>> pull;  // (s, cents over the fret), from the stroke on; empty: not pulled
};
// lowest: the lowest key the strings have; reach: how far a pull goes, cents. (Empty: no raga's piece, or no gestures.)
std::vector<SitarStroke> sitarStrokes(const std::vector<SungNote>& line, int lowest, double reach, uint32_t player);

}  // namespace pajupilli

#endif  // PAJUPILLI_SING_HINDUSTANI_H_
