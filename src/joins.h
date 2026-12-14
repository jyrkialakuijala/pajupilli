// How a flute's notes are joined in a line: slurred, semi-slurred or tongued (the director's
// kCueJoin). A flute's line is neither all slurred nor all tongued; the joins say where its
// groups begin, what leans and what leads.
//   - Slurred: the fingers (or the lips) alone, the air going on.
//   - Semi-slurred: the air going on, the tongue brushing it ("lu", "ru", "du": portato, the
//     Baroque "ti-ri"'s ri, the jazz "doodle"). The level dips 4-6 dB for ~20 ms.
//   - Tongued: the tongue closes, the line joined all the same.
// Only between notes the file joins (a gap under a 32nd and 30 ms, or an overlap as short). Read from the notes'
// own order, so the same figure is always said the same way.
#pragma once

#include <vector>

namespace pajupilli {

enum Join { kJoinOwn, kJoinSlur, kJoinSemi, kJoinTongue };
enum class JoinStyle { kBaroque, kClassical, kRomantic, kJazz, kPlain, kBaroqueBow };

struct JoinNote {
  bool joined = false;    // to the note before (else it begins anew: kJoinOwn)
  int step = 0;           // semitones from the note before (signed)
  double ioi = 0.5;       // s to the part's next note (its own length, if none)
  double before = 0.5;    // s from the note before
  double weight = 0;      // the place in the bar: 1 the downbeat, 0.6 the half bar, 0.35 a beat, 0.1 half a beat, 0
  bool bar = false, beat = false;  // begins a bar, a beat
  bool offbeat = false;   // half way between two beats (jazz)
  bool first = false;     // a phrase's first note
  bool sigh = false;      // resolves the leaning note before it (always slurred)
  bool trill = false;     // inside a trill (its own ways: left alone)
  bool repeat = false;    // a portato group's repeated note (shaped by its own rule: left alone)
  bool dbl = false;       // a reed's double-tongued run (the director's, PJ_REED_DOUBLE): said, not slurred as an ornament
  int vel = 64, velBefore = 64;
  // A bowed Baroque solo's phrase, how its beats' quick notes are bowed (JoinStyle::kBaroqueBow; the director's draw):
  // 0 the beat's in one bow, 1 slurred in pairs, 2 each its own, 3 three slurred and one its own; over the half bar (from
  // a beat weighing 0.6 or more): 4 three slurred, one its own, then pairs (3+1+2+2, the Prelude's of Becker and
  // Fournier), 5 all in one bow (a scale's sweep), 6 in threes (3+3+2).
  int bowPattern = 0;
};
// Per note, a Join.
// tuRu: a Baroque line's quick steps said "tu ru" (a flute's, a recorder's: PJ_BAROQUE_RU), not slurred from the beat.
std::vector<char> planJoins(const std::vector<JoinNote>& line, JoinStyle style, bool tuRu = false);

}  // namespace pajupilli
