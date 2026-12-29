// The reed section's arranger: a melody note and a chord become five notes, one for each player.
//
// The five players are lead alto (who also has the clarinet), second alto, two tenors and baritone. Four ways to write for them:
//   unison   the altos on the melody, the tenors and the baritone an octave under it
//   close    four-way close: the lead alto on the melody, the next three chord notes right under it, the baritone on the melody an octave down
//   drop-2   the same with its second voice an octave lower: wider, softer
//   Miller   the lead alto's player on the clarinet with the melody, a tenor on it an octave down, the two altos and the other tenor on the
//            three chord notes between them; the baritone's player rests (on the records that player had an alto or a tenor)
//
// Four-way close: the chord's four notes (a triad has its sixth added). A melody note outside the chord takes the place of the one it stands for:
// the 9 the root's, the 13 the fifth's, a minor chord's 11 the third's or the fifth's. Any other is a passing note, on a diminished chord hung from it. No semitone right under
// the melody: a major seventh under its root becomes the sixth.
#pragma once

#include <algorithm>
#include <array>

namespace swing {

enum Quality { kSix, kMinorSeven, kSeven, kDim, kMinorSix, kMajorSeven, kSuspended };  // (suspended: the fourth in the third's place, and the sixth)
struct Chord { int root; Quality quality; };  // (root: a pitch class)

enum ReedSeat { kClarinet, kAlto1, kAlto2, kTenor1, kTenor2, kBaritone, kReeds };
enum Voicing { kUnison, kClose, kDrop2, kMiller, kVoicings };
using Section = std::array<int, kReeds>;  // each instrument's MIDI key, -1: silent

inline std::array<int, 4> tonesOf(Quality q) {
  switch (q) {
    case kSix: return {0, 4, 7, 9};
    case kMinorSeven: return {0, 3, 7, 10};
    case kSeven: return {0, 4, 7, 10};
    case kDim: return {0, 3, 6, 9};
    case kMinorSix: return {0, 3, 7, 9};
    case kMajorSeven: return {0, 4, 7, 11};
    case kSuspended: return {0, 5, 7, 9};
  }
  return {0, 4, 7, 9};
}

// The melody and the three notes under it, from the top down.
inline std::array<int, 4> closeUnder(int lead, Chord c) {
  std::array<int, 4> t = tonesOf(c.quality);
  const int over = (((lead - c.root) % 12) + 12) % 12;
  if (c.quality == kMajorSeven && over == 0) t[3] = 9;
  if (std::find(t.begin(), t.end(), over) == t.end()) {
    const bool minor = c.quality == kMinorSeven || c.quality == kMinorSix;
    if (over == 2 && c.quality != kDim) t[0] = 2;                             // the 9
    else if (over == 9 && c.quality != kDim) t[2] = 9;                        // the 13
    else if (over == 5 && minor) t[2] = 5;                                    // the 11
    else return {lead, lead - 3, lead - 6, lead - 9};                         // a passing note
  }
  std::array<int, 4> v{lead, 0, 0, 0};
  int n = 1;
  for (int k = lead - 1; n < 4 && k > lead - 12; --k)
    if (std::find(t.begin(), t.end(), (((k - c.root) % 12) + 12) % 12) != t.end()) v[n++] = k;
  return v;
}

inline Section voiced(int lead, Chord c, Voicing how) {
  Section s;
  s.fill(-1);
  const std::array<int, 4> v = closeUnder(lead, c);
  switch (how) {
    case kUnison: s[kAlto1] = s[kAlto2] = lead, s[kTenor1] = s[kTenor2] = s[kBaritone] = lead - 12; break;
    case kClose: s[kAlto1] = v[0], s[kAlto2] = v[1], s[kTenor1] = v[2], s[kTenor2] = v[3], s[kBaritone] = lead - 12; break;
    case kDrop2: s[kAlto1] = v[0], s[kAlto2] = v[2], s[kTenor1] = v[3], s[kTenor2] = v[1] - 12, s[kBaritone] = lead - 12;
      if (s[kBaritone] > s[kTenor2]) std::swap(s[kBaritone], s[kTenor2]);
      break;
    default: s[kClarinet] = v[0], s[kAlto1] = v[1], s[kAlto2] = v[2], s[kTenor1] = v[3], s[kTenor2] = lead - 12; break;
  }
  return s;
}

}  // namespace swing
