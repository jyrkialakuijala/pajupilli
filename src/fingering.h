// One string for a phrase (sul G, sul D, sul A, sul C; "sul una corda"): a bowed part's singing line kept on one
// lower string, its high notes played far up that string instead of crossing to the next, for the colour of the
// thicker string (darker, fuller, more covered) and the one voice it gives the line, the shifts on it slid as the
// line's own joins (research: Flesch, The Art of Violin Playing I, shifting and portamento; Galamian, Principles,
// ch. 2; the owner, 2026-12-11: "sul G and sul D are important for me, please get them right").
//
// The director's choice from the part (planOneString), or the score's (CC 82 on the part's channel: the string to
// play on, from a MusicXML "sul G", "IV", "sul una corda" ... until "ord."; src/musicxml.cc):
//   0         the player's own choice again (ord., naturale): nor the director's string until the next mark
//   1 .. 4    the string by its number, I the highest (IV: a violin's G)
//   99        one string, the director's (sul una corda)
//   100 + pc  the string by its open note's name, the pitch class (107: sul G, 102: sul D, 109: sul A, 100: sul C)
// The director's own choice, for a melody (mostly steps: the median a major third or less; four pitches or more; a
// note under 2 s at the median), by the era (the piece's, as the director reads it):
//   - Baroque: none (the first positions and the open strings of the time's playing);
//   - Classical: only the most singing phrases (legato through 70 % or more, slow: a median of 0.45 s a note or
//     more, and the share of legato x (median - 0.18 s) / 0.4 s, at most 1, 0.6 or more: at 0.45 s 89 % legato, at
//     70 % 0.52 s), within the 12th semitone of the string (the fifth position on the violin), not on the lowest string;
//   - Romantic: a singing phrase (legato and not fast, in the measure below), up to the 19th semitone (a violin's
//     G string to D5);
//   - jazz, a band, a fiddle: none.
// Which string: the lowest whose highest note the hand reaches by those limits, its notes' mean no higher than the
// 13th semitone (the colour is the reason: as low as it sings), else the next string up; and only where it changes
// something: a note of the phrase would otherwise go to a higher string (by the first positions).
// The shifts on the string (a step of a minor third or more, the notes joined or the bow changing, gap 200 ms or less): an expressive
// slide where the step leads to a note that lasts (0.25 s or more, a fall to one of 0.5 s), from one of 0.3 s or more
// (Romantic 0.13 s, Classical 0.08 s; a fall 0.7 x; at most 30 % of the note it leaves), half of it before the beat
// (the new note begins earlier by half the slide), the note it leaves sounding into it (a gap of the bow's change
// closed): the finger slides at the end of the old bow, and the bow turns as it arrives unless the two are slurred
// (Flesch's B portamento, the old finger sliding, not the new one sliding in from below); the other shifts the
// player's own quick ones.
#pragma once

#include <string>
#include <vector>

#include "director.h"

namespace pajupilli {

struct OneStringPlan {
  std::vector<int> string;    // per note: the string (0 the lowest), -1: the player's own
  std::vector<float> slide;   // per note: the slide into it, s (0: none planned)
  std::vector<double> early;  // per note: how much earlier it begins (s; the slide's half)
  std::vector<double> cut;    // per note: how much earlier it ends (s; < 0: later, sounding into the next one's slide)
  int phrases = 0, marked = 0, slides = 0;
  std::string summary;        // what the director chose, for the log
};
// notes: in time order (BowedNote); inst: violin, viola, cello, contrabass, fiddle; era: 0 Baroque, 1 Classical,
// 2 Romantic, 3 jazz or a band; marks: per note, the CC 82 value in force at its place in the score (-1: none yet).
OneStringPlan planOneString(const std::vector<BowedNote>& notes, const char* inst, int era, const std::vector<int>& marks);

}  // namespace pajupilli
