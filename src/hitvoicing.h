// The orchestra hit's chord, voiced by listening: which player takes which note of the chord the held keys make, so that the
// whole is least rough to the ear (Plomp and Levelt, over the players' own spectra), the added notes lie where the bass's
// harmonic series has them, and everyone moves little from the chord before. No sound, no state: a plan (src/orchhit.cc plays it).
#pragma once

namespace pajupilli {

enum class HitFamily { kWood, kHorn, kBrass, kStrings, kBass };

struct HitSeat {
  const char* name;  // the player
  int inst;          // whose spectrum: kHitSpectra's inst
  int lo, hi;        // its compass here (MIDI keys)
  int home;          // where it sits in a hit on C
  HitFamily family;
  int reach;         // the widest slur (semitones)
};
constexpr int kHitSeats = 18;
extern const HitSeat kHitSeat[kHitSeats];

// The chord a set of keys makes. Pitch classes as bits, C the lowest.
struct HitChord {
  int pcs = 0;       // all of them
  int root = 0, bass = 0;
  int guide = 0;     // third and seventh: what kind of chord it is
  int added = 0;     // 9th, 11th, 13th: played softer
  double cents[12] = {};  // each pitch class from equal temperament: whole-number ratios over the root
  double planned[12] = {};  // (... as the voicing hears them)
  char name[24] = "";
  bool chord = false;     // (a single pitch class, or no chord known: false, and cents 0)
};
HitChord hitChord(const int* keys, int n);

// Every player's key for the chord, from the keys they had (prev; a first chord: their homes, hitHomes).
void hitHomes(int bassPc, int pos[kHitSeats]);
void hitVoice(const HitChord& chord, const int prev[kHitSeats], int pos[kHitSeats]);
double hitRoughness(const HitChord& chord, const int pos[kHitSeats]);

enum class HitMove { kHold, kSlur, kStrike };
// How a player gets to its note of the next chord: gap, the new start less the old release (s, negative: they overlap); rise,
// of the velocity. The new root and, in the winds, a new third, seventh or added note are struck; the rest holds or slurs.
HitMove hitMove(int seat, int from, int to, double gap, int rise, const HitChord& was, const HitChord& now);

}  // namespace pajupilli
