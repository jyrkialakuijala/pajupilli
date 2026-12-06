#include "joins.h"

#include <cstdlib>

namespace pajupilli {

std::vector<char> planJoins(const std::vector<JoinNote>& line, JoinStyle style) {
  std::vector<char> out(line.size(), kJoinOwn);
  double slurred = 0;  // (how long the slur has gone on, s)
  int inSlur = 0;      // (... its notes)
  for (size_t k = 0; k < line.size(); ++k) {
    const JoinNote& x = line[k];
    const int leap = std::abs(x.step);
    char j = kJoinOwn;
    if (!x.joined || x.trill || x.repeat) {
      // (left to the player)
    } else if (leap == 0) {
      j = kJoinTongue;  // (the same key again: the tongue)
    } else if (x.sigh) {
      j = kJoinSlur;
    } else if (x.first) {
      j = kJoinTongue;
    } else if (x.vel - x.velBefore >= 20) {
      j = kJoinTongue;  // (the file's own accent)
    } else {
      const bool quick = x.before < 0.12 || x.ioi < 0.09;  // (no room for a brush)
      switch (style) {
        case JoinStyle::kBaroque:
          // Every note said (Hotteterre, Quantz): the good ones "tu", the passing ones a step away "ru";
          // semiquavers by step under a slur from the beat; a leap detached.
          if (leap >= 5) j = kJoinTongue;
          else if (x.beat) j = x.weight >= 0.6 || leap >= 3 ? kJoinTongue : kJoinSemi;
          else if (leap <= 2) j = quick || x.before < 0.22 ? kJoinSlur : kJoinSemi;
          else j = quick ? kJoinSlur : kJoinTongue;
          break;
        case JoinStyle::kBaroqueBow:
          // A string player's Baroque (a bowed solo: Anna Magdalena Bach's copy of the cello suites, Geminiani 1751):
          // a new bow on the beat; the quick notes after it in the same bow, a broken chord's crossings too
          // (bariolage), unless a leap of over a tenth; slower notes slurred in pairs by step, a leap a new bow.
          if (x.beat) j = kJoinTongue;
          else if (x.before < 0.25) j = leap >= 16 ? kJoinTongue : kJoinSlur;
          else j = leap <= 2 && inSlur < 1 ? kJoinSlur : kJoinTongue;
          break;
        case JoinStyle::kClassical:
          // Slurs over the weak beats (slow notes: within the bar), the half bar brushed, the bar tongued.
          if (x.bar) j = leap <= 2 && x.before >= 0.25 ? kJoinSemi : kJoinTongue;
          else if (x.beat) j = (x.before >= 0.4 || x.weight < 0.6) && leap <= 4 && inSlur < 6 ? kJoinSlur : kJoinSemi;
          else j = leap >= 8 ? kJoinTongue : leap >= 5 && x.step > 0 && !quick ? kJoinSemi : kJoinSlur;
          break;
        case JoinStyle::kRomantic:
          // Long slurs, over the bar where the line keeps moving by step; the wide leap brushed.
          if (leap >= 10) j = kJoinSemi;
          else if (x.bar && (leap >= 3 || slurred >= 2.5)) j = kJoinSemi;
          else if (leap >= 6 && x.step > 0 && !quick) j = kJoinSemi;
          else j = kJoinSlur;
          break;
        case JoinStyle::kJazz:
          // The tongue on the off-beat, slurred onto the beat; a wide leap brushed.
          if (quick) j = kJoinSlur;
          else if (leap >= 8) j = kJoinTongue;
          else if (x.offbeat) j = kJoinSemi;
          else j = leap >= 5 && !x.beat ? kJoinSemi : kJoinSlur;
          break;
        case JoinStyle::kPlain:
          // A song's line: the beats brushed, the notes between them slurred by step or third.
          if (x.bar) j = leap >= 5 ? kJoinTongue : kJoinSemi;
          else if (x.beat) j = leap <= 2 && x.before >= 0.3 && inSlur < 3 ? kJoinSlur : kJoinSemi;
          else j = leap >= 8 ? kJoinTongue : leap >= 5 && !quick ? kJoinSemi : kJoinSlur;
          break;
      }
      // A slur is one gesture: no longer than a bow's, 3 s or 16 notes, then the tongue brushes it.
      if (j == kJoinSlur && (slurred >= (style == JoinStyle::kRomantic ? 4.0 : 3.0) || inSlur >= 16)) j = kJoinSemi;
      if (j == kJoinSemi && quick) j = x.beat ? kJoinTongue : kJoinSlur;
    }
    out[k] = j;
    if (j == kJoinSlur) { slurred += x.before; ++inSlur; }
    else { slurred = 0; inSlur = 0; }
  }
  return out;
}

}  // namespace pajupilli
