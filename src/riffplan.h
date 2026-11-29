// The rock guitarist's reading of a riff before playing it (research/riff_guitar.md): an overdriven
// or distortion guitar part made of double stops (fourths and fifths in the middle of the neck, short,
// at a walking tempo) is played with the bare fingers into a wah pedal left standing ("cocked"), not
// with a pick into the stack. A sequencer's file has neither the fingers' damping nor the dead hits
// between the strokes nor the pulls: they are the player's, put back here.
//   - The verdict: the part's double stops, their intervals and register, its tempo, not jazz.
//   - The double stops' place: a fourth a barre on two neighbouring strings (the D and G strings
//     first), a fifth two frets apart or the open G under the B string's third fret.
//   - A double stop written through to the next stroke is let go early (the plucking fingers drop back
//     on the strings): a quarter at 0.6 of it.
//   - The dead hits: on the sixteenths of those gaps, the left hand resting on the strings, with the
//     snare and the hi-hat if they strike there; the same place in a two-bar pattern the same choice.
//   - A quarter-tone pull on a fretted note (of a double stop or alone) that sounds long enough, by what
//     the note is in the harmony: the root and the fifth hardly ever, the notes less settled most (the
//     minor third, the second, the sevenths, the flat fifth). The chord is heard from the band (its
//     pitch classes over a beat, its bass); where the band is silent, the key; the key's blue notes (b3,
//     b5, b7) count in any chord. Each string by its own note. Not on a release: a phrase's last (or
//     long) stroke, the one right after a pulled one.
//   - A part all of one velocity gets the hand's own: the roots and the beats dug in, the passing
//     single notes lighter.
//   - Phrasing, only where the music gives a reason (the same place in the bar is otherwise played the
//     same): under a singing line (the band's onsets from C4 up) tighter, lighter, fewer dead hits; in
//     the line's pauses the answer: more of them, digging in; into a section that grows the last bar
//     rises, into one that thins it eases and its last double stop rings; a section's first stroke
//     leans in and rings longer. PJ_RIFF_PHRASE scales it (0: none).
//   - Exposed: where no line sings over it for two bars or more (its own opening, a break; a fill of
//     less than a bar does not count) the riff is the solo: nearer, PJ_RIFF_NEAR dB (3), eased back under
//     a line. PJ_RIFF_NEAR_ALL=1: as near throughout; PJ_RIFF_NEAR=0: as before.
//   - Alone (exposed, and for two bars or more nothing of the band's below C3, key 48): its low end up
//     PJ_RIFF_LOW dB (5) from 200 Hz down (a shelf, half of it at PJ_RIFF_LOWHZ, 275), on the direct sound. PJ_RIFF_LOW_ALL=1: wherever exposed.
// PJ_RIFF: 0 never, 1 by the verdict, 2 always; PJ_RIFF_GHOST, _PULL, _CUT scale the three (0: none).
#pragma once

#include <string>
#include <vector>

namespace pajupilli {

struct RiffNote { double t, off, beat, offBeat; int key, vel; };  // the part's notes (s; quarters)
struct RiffBand { double t, off; int key; int vel = 96; };                       // the band's other notes (not the drums), by onset
struct RiffHit { double t; bool snare; };                          // the drummer's snare and hi-hat (s)
struct RiffStroke {
  double t;         // the note's onset (s)
  int key;
  double vel = 1;   // x its velocity
  double cut = 0;   // the string damped so many s after the onset (0: as the key says)
  double pull = 0;  // cents
  int string = -1, fret = 0;  // where (-1: the player's choice)
};
struct RiffChuck { double t, strength; };  // a dead hit (strength 0..1)
struct RiffNear { double t, db; bool alone; };  // (from t on; alone: nothing else low either)
struct RiffPlan {
  bool riff = false;
  std::vector<RiffStroke> strokes;  // by onset
  std::vector<RiffChuck> chucks;    // by time
  std::vector<RiffNear> nearer;     // by time: how much nearer it is heard
  std::string summary;
};

// notes by onset; hits by time; quarter: the piece's usual quarter (s); tonic: its key (0 = C; -1: not known).
RiffPlan planRiff(const std::vector<RiffNote>& notes, const std::vector<RiffHit>& hits, double quarter, bool jazz, int tonic = -1,
                  const std::vector<RiffBand>& band = {});

// A line's notes against the harmony, for its vibrato: on the chord's root or fifth (the key's, where the
// band is silent) it is sometimes left out, sometimes later; on the others as usual.
struct SettledNote { double t; int key; char vib; int vel; double off; float tires; };  // (vib 0 as usual, 1 later, 2 none; tires: the cycle its vibrato begins to slow, 0: not)
std::vector<SettledNote> planSettled(const std::vector<RiffBand>& line, const std::vector<RiffBand>& band, double quarter, int tonic, std::string* say);

}  // namespace pajupilli
