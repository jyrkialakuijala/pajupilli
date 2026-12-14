#include "joins.h"

#include "knob.h"

#include <cstdlib>

namespace pajupilli {

std::vector<char> planJoins(const std::vector<JoinNote>& line, JoinStyle style, bool tuRu) {
  std::vector<char> out(line.size(), kJoinOwn);
  double slurred = 0;  // (how long the slur has gone on, s)
  int inSlur = 0;      // (... its notes)
  int inBeat = 0;      // (the note's place in its beat: 0 on it)
  int inHalf = 0;      // (... in its half bar)
  for (size_t k = 0; k < line.size(); ++k) {
    const JoinNote& x = line[k];
    inBeat = x.beat || k == 0 ? 0 : inBeat + 1;
    inHalf = (x.beat && x.weight >= 0.55) || k == 0 ? 0 : inHalf + 1;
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
        case JoinStyle::kBaroque: {
          // Every note said (Hotteterre, Quantz): the good ones "tu", the passing ones a step away "ru";
          // a leap detached. The semiquavers by step said too, "tu ru" (OrchestraReview, the oboist: "the 16th run
          // was slurred although the director printed 'articulation: detached'"); only an ornament's notes, quicker
          // than 0.12 s, under one slur (PJ_BAROQUE_RU 0: the old way, a run's semiquavers slurred from the beat).
          // (the flutes', recorders' and the oboe's: the owner on an oboe run, "possibly better, more colourful"; the
          // bassoon's "likely worse ... breaks here and there", 2026-12-14, until its "du" took the slur's embouchure
          // instead of a start from silence (src/reedplayer.cc, duShape; PJ_BSN_TURU). On a reed the semi-join is
          // "du" (reedplayer.cc: kArtTongueLegato -> kDu), the tip brushing the reed with the air going on: never an "r",
          // whose backward tongue chokes the oboe's small, stiff, high-pressure reed and drops its pitch.)
          // A reed's run quicker than one tongue says (x.dbl, the director's: PJ_REED_DOUBLE) is double-tongued, "du-gu",
          // its quick steps and thirds said, not slurred as an ornament's.
          static const bool kRuKnob = knob("PJ_BAROQUE_RU", 1) > 0;
          const bool dbl = x.dbl && kRuKnob && tuRu;
          if (leap >= 5) j = kJoinTongue;
          else if (x.beat) j = x.weight >= 0.6 || leap >= 3 ? kJoinTongue : kJoinSemi;
          else if (leap <= 2) j = kRuKnob && tuRu ? (x.before < 0.12 && !dbl ? kJoinSlur : kJoinSemi) : quick || x.before < 0.22 ? kJoinSlur : kJoinSemi;
          else j = dbl ? kJoinSemi : quick ? kJoinSlur : kJoinTongue;
          break;
        }
        case JoinStyle::kBaroqueBow:
          // A string player's Baroque (a bowed solo: Anna Magdalena Bach's copy of the cello suites, Geminiani 1751):
          // a new bow on the beat; the quick notes after it in the same bow, a broken chord's crossings too
          // (bariolage), unless a leap of over a tenth; slower notes slurred in pairs by step, a leap a new bow.
          // The quick notes' bowing by the phrase (the owner, 2026-12-07: "too much is played as a slur on the same
          // string": a cellist varies it, passage by passage): the beat's in one bow, in pairs, each its own, or three
          // and one (bowPattern).
          if (x.bowPattern == 4 && x.before < 0.25) j = inHalf == 0 || inHalf == 3 || (inHalf > 3 && inHalf % 2 == 0) || leap >= 16 ? kJoinTongue : kJoinSlur;
          else if (x.bowPattern == 6 && x.before < 0.25) j = inHalf % 3 == 0 || leap >= 16 ? kJoinTongue : kJoinSlur;
          else if (x.bowPattern == 5 && x.before < 0.25) j = inHalf == 0 || leap >= 16 ? kJoinTongue : kJoinSlur;
          else if (x.beat) j = kJoinTongue;
          else if (x.before < 0.25) {
            const bool slur = x.bowPattern == 1 ? inBeat % 2 == 1 : x.bowPattern == 2 ? false : x.bowPattern == 3 ? inBeat <= 2 : true;
            j = leap >= 16 || !slur ? kJoinTongue : kJoinSlur;
          }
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
      // (but a reed's double-tongued run, said in the Baroque, "du-gu": the double tongue is what makes the room)
      if (j == kJoinSemi && quick && !(x.dbl && tuRu && style == JoinStyle::kBaroque)) j = x.beat ? kJoinTongue : kJoinSlur;
    }
    out[k] = j;
    if (j == kJoinSlur) { slurred += x.before; ++inSlur; }
    else { slurred = 0; inSlur = 0; }
  }
  return out;
}

}  // namespace pajupilli
