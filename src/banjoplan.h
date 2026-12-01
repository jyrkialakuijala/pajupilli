// The banjo player's time (a part on the grid, in a string band: the program is a synth's pluck in much pop; src/midifile.cc moves the notes). The owner's texts of 2026-12-01 (research/
// banjo_koto.md 6): a pluck all attack sits a little behind the beat, or sounds rushed. Read stroke by stroke:
//   - a roll: the thumb on the beat, the index and middle 10-15 ms behind; the upbeat of each pair late (57 % when slow,
//     even when fast; at most 22 ms: the fingers' lateness and the bounce are one thing, not added);
//   - a melodic line (steps): its phrase begins 10-20 ms behind and has caught up within a bar, its upbeats swung a little more;
//   - clawhammer (a quarter and two eighths, the drone on the "and"): the beat anchored, the pair after it 15-25 ms late;
//   - a pinch on 2 or 4 in a solo: 15-20 ms late. Backup chops: as written (with the fiddle's and the bass's).
// A phrase's end, where the director's plan is free: the last three strokes 15, 20, 25-35 ms late (a pinch 20-30), less at a seam
// without a silence or a long note; the next phrase back on the beat at 0 (a pickup into it leans ahead: the owner's 10 ms).
// PJ_BANJO_TIME scales the time (0: as before, the first and last strokes only), PJ_BANJO_END the endings, PJ_BANJO_PHRASE both the phrase's ends.
#pragma once

#include <string>
#include <vector>

#include "freeplan.h"

namespace pajupilli {

// The left hand (a string band; PJ_BANJO_SLUR scales how often, 0: none): a note a half step to a minor third from the one
// before it, on one string at most a hand's reach up it (open ones gladly), hammered, pulled off or slid to instead of picked: into an
// upbeat mostly, never two running, not the first note of a phrase; half as often where the director asks for normal picking. The same
// lick the same way. A pull-off leaves 5-10 ms late, in a free phrase's last three notes 15-25 (the sigh); a slide starts early, arriving
// on its note. The picking fingers are dealt over the picked notes only.
struct BanjoSlur {
  enum How { kPick, kHammer, kPull, kSlide };
  double t = 0;       // the onset (s, after the plan's moves; a slide's start)
  int key = 0, from = 0;  // (from: the key it leaves)
  How how = kPick;
  int string = -1;    // 0 the fifth .. 4 the first, in src/modalinst.cc's order (-1: the player's choice)
  bool joins = false; // it sounds on into the next
  double secs = 0;    // a slide's length
};

struct BanjoStroke {
  double b, end, spb;     // the onset and the release (quarters as written), a quarter's length there (s)
  std::vector<int> keys;
  int vel = 100;
};
struct BanjoPlan {
  std::vector<double> dt;  // per stroke (s)
  std::vector<BanjoSlur> slurs;  // per stroke (t 0 here: the file player fills it)
  int phrases = 0;
  std::string summary;
};
BanjoPlan planBanjo(const std::vector<BanjoStroke>& st, double barBeats, const FreePlan& free, int seed, bool straight, bool slurs = false);  // (straight: a string band, unswung; slurs: a string band)

}  // namespace pajupilli
