// The iqa' (plural iqa'at): the rhythmic cycle of Arabic and Middle Eastern music, and which strokes
// carry it (Director.md, "The iqa'"). A cycle is not a bar with a backbeat: it is a fixed row of two
// strokes, the dum (low, the palm or the fingers near the head's middle) and the tek (high, at the
// rim), with the light ka and the jingles filling between them. A dum may stand off the beat
// (maqsum's on the third beat only, baladi's first two a half beat apart, ayyub's after a dotted one),
// and 2 and 4 are not leaned on as such.
//
// The director reads it once from the drum part (readIqa): what each low stroke (the kick, the
// surdo, the low conga, the low bongo or floor tom) and each high one is on the cycle, against the
// cycles it knows. Where the piece is Middle Eastern but no cycle fits, `on` with n = 0: the drums' own
// pitch says which is a dum and which a tek. What plays from it: the hand drums (src/handdrum.cc),
// the riqq (the tambourine, src/tambplan.cc), the cabasa (src/shaker.cc), the levels of the
// small percussion, the hi-hat and the clap (src/midifile.cc), the director's accents.
#pragma once

#include <string>
#include <utility>
#include <vector>

namespace pajupilli {

struct Iqa {
  enum Role { kNone, kDum, kTek, kBetween };
  bool on = false;       // a Middle Eastern piece
  bool tek62 = false;    // (the file writes its strong teks on key 62, hardly any on 60 or 63: there it is no ka)
  bool congas = false;   // (the file has congas: they, not its bongos, are the darbuka)
  bool metre = false;    // (not Middle Eastern, `on` false: an additive bar's time line alone, readMetre: weights, no strokes or tuning)
  const char* name = ""; // the cycle (n 0: none made out)
  int n = 0;             // its slots ...
  double slot = 0.5;     // ... each so many quarter notes
  double score = 0;      // (how well it fits, up to 1)
  double shift = 0;      // ... the first of them this many quarters into the song
  char role[33] = {};    // 'D', 'T' or '-' per slot
  // The riqq's row, per half slot (2 n of them; research/maqam.md, "The riqq"): D a dum, d one lighter
  // and leaning forward, T a tek, X a tek with the jingles snapped, t a light one, k a ka (a ghost), s a
  // small shake, S an accented one, r a finger roll, '-' nothing.
  char row[65] = {};
  // What the cycle has at a place of the song (quarter notes): kNone if there is no cycle.
  Role at(double beat, bool* first = nullptr) const;
  // The riqq row's stroke at a place ('-': none, or not on the row's grid).
  char stroke(double beat) const;
  // How many quarters that stroke leans ahead of the grid (behind it: negative): a ghost or a
  // shake into a tek or a dum, a forward-leaning dum ahead; the long three's last two behind.
  double lean(double beat) const;
  // How heavy that place is, 0 .. 1 (the cycle's first dum 1, a dum 0.65, a tek 0.4, between 0.05).
  double weight(double beat) const;
};
// The piece being played.
Iqa& iqaPiece();
// drums: (tick, key) of the drum channel.
Iqa readIqa(const std::vector<std::pair<long, int>>& drums, int div, std::string* why);
// An additive bar (5, 7, 9, 11, 13 or 15 eighths or sixteenths, a Balkan or a Greek dance's): which twos and threes it is made of, by
// what falls on each place of it: onsets (tick, how much it says: a low drum, a bass, a chord). `metre` set and the groups' heads in
// `role`, the first and the long one a dum, the others a tek; n 0 where no grouping stands out, or it is all threes (compound).
struct MetreOnset { long tick; double says; };
Iqa readMetre(const std::vector<MetreOnset>& onsets, int div, long barTicks, bool compound, std::string* why);
// Which side of the dum and tek a drum key is on: 1 low (a dum's), -1 high (a tek's), 0 neither.
int iqaSide(int key, bool congas);

}  // namespace pajupilli
