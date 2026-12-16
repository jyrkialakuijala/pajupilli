// The maqam (Director.md, "The maqam"): Arabic and other Middle Eastern music is not in twelve
// equal semitones. The director reads the piece for it before anyone plays, names its maqam and its
// tonic, and sets one tuning for the whole band: how far each of the twelve keys of the octave lies
// from equal temperament. Every instrument is then built, strung, fretted and calibrated to it
// (tunedHz, keyCents), and those who tune by ear among themselves (the pajupilli intonation, the
// winds', strings' and singers' ears, the guitarist's mending) leave it alone: just major thirds are
// not a maqam's.
#pragma once

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include "iqa.h"

namespace pajupilli {

// The tuning of the piece being played (off until the director sets one; all 0: equal temperament).
struct KeyTuning {
  bool on = false;
  double cents[12] = {};  // by pitch class (0 = C), against equal temperament
  // (a named maqam's: its tonic's pitch class and its name, for those who play in its steps: src/sing_tarab.h)
  int tonic = -1;
  const char* maqam = "";
};
KeyTuning& keyTuning();
inline bool tunedToMaqam() { return keyTuning().on; }
// Concert pitch (A4 in Hz, default 440; set by -pitch or PJ_PITCH: e.g. 443 for German/Austrian
// orchestral pitch, 415 for Baroque; OrchestraReview Together #7).
double& concertPitch();
inline double concertPitchCents() {
  const double a = concertPitch();
  return a == 440.0 ? 0.0 : 1200.0 * std::log2(a / 440.0);
}
// A key's offset (cents); a pitch between two keys (a glide): between theirs.
inline double keyCents(int midi) {
  const KeyTuning& k = keyTuning();
  return (k.on ? k.cents[((midi % 12) + 12) % 12] : 0.0) + concertPitchCents();
}
inline double keyCentsAt(double midi) {
  if (!keyTuning().on) return concertPitchCents();
  const double f = std::floor(midi + 1e-9), u = std::max(0.0, midi - f);
  return keyCents(int(f)) + (u > 0 ? u * (keyCents(int(f) + 1) - keyCents(int(f))) : 0.0);
}
// The frequency of a key (or of a place between two) in the piece's tuning.
inline double tunedHz(double midi) { return 440 * std::exp2((midi - 69 + keyCentsAt(midi) / 100) / 12); }

// A blown instrument (not one with drones): its lips, its calibration and its practised slurs stay equal
// temperament's, and the tube's length does the tuning (Voice: the whole instrument a little longer or
// shorter for that note, as a clarinettist takes another tube; 3.5 % for a quarter tone): nothing to train anew.
inline double tubeCents(int midi) { return keyCents(midi); }
inline double blownHz(double midi) { return 440 * std::exp2((midi - 69) / 12); }  // (what such a tube itself plays)

// What the reading hears.
struct MaqamInput {
  struct Note { long tick, tickOff; int ch, key; int program; int bend; bool moved = false; };  // (bend: the wheel at its start, -8192 .. 8191, moved: turned within it; no drums)
  std::vector<Note> notes;
  std::vector<std::pair<long, int>> drums;  // (tick, key)
  std::string text;  // the file's name, its folder's, the titles and the track names
  int div = 480;
  bool jazz = false;
  Iqa iqa;           // the drums' cycle
};
struct MaqamReading {
  bool eastern = false;   // Arabic or Middle Eastern
  bool ownTones = false;  // ... whose file bends its own quarter tones: they are kept, nothing retuned
  // ... but for those it always bends alike: they are the tuning's, for every instrument (a wind's lips
  // and a piano's keys do not reach a quarter tone on the wheel), and the wheel lets go of them.
  bool absorbed[12] = {};
  std::string maqam;      // "hijaz", ... (empty: none that moves the tuning)
  int tonic = -1;
  KeyTuning tuning;       // (on: to be set)
  std::string why;        // to print
};
// PJ_DIRECTOR_MAQAM: a name forces that maqam ("rast", or "rast:2" on D), "off" equal temperament
// (the director still says what it heard), auto or unset: read.
MaqamReading readMaqam(const MaqamInput& in);
// -maqam auto|off|NAME[:TONIC]. False: no such.
bool setMaqam(const std::string& s);

}  // namespace pajupilli
