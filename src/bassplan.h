// The bassist's left hand, in two parts.
//
// 1. Slurs (research/bass_slurs.md): which notes of a part are joined to the one before without a
// stroke of the right hand, decided from the whole part before it is played (-play), as the guitarists' are (src/jazzplan.h).
//   - Slurs: hammer-ons and pull-offs of one to four semitones (an upright's hand: two, and mostly high on the neck or off an
//     open string), from the note off the beat into the beat rather than the other way; hardly into the one of the bar, seldom into an accent (one in eight of those that would be);
//     in pairs, three in a row only in a chromatic run.
//   - A half step with time for it: one finger slid (the upright's and the fretless's way, an electric's sometimes).
//   - Chromatic runs: one stroke, then up to three slurs (an electric, a finger a fret), or one finger gliding (an upright, two).
//   - A shift: a half step between quarters of a walk, the finger on its way before the stroke of the next: plucked, arriving from the last note.
//   - A scoop: a note after a rest, or a held one, plucked a half step under and slid up; an electric's major third hammered from the minor.
//   - A skip slurred: a dead note the bassist put in before a beat (planBassChoices) made a soft note a half step from the beat's, slid into it.
// The same figure (its place in the bar, its intervals, its rhythm) is fingered the same way each time, so a groove's slurs are part of
// the groove; the fourth bar of four is its own (a fill). A part's own words are heard: keys held over the next (legato) are slurred more,
// separated ones not at all, a note softer than the one before it more.
// Not where the jazz or blues ornaments play (part 2 below: those parts on the grid), nor a fretless in a jazz band's file.
// PJ_BASS_SLUR scales the slurs (1; 0: no plan at all), _SLIDE, _SCOOP, _SHIFT, _SKIP (PJ_BASS_SLUR_SLIDE ...) the others, PJ_BASS_SLUR_DEBUG=1.
//
// 2. The jazz and blues ornaments and slurs (-play; the owner's texts of 2026-12-01, research/double_bass.md "left hand"): played into the
// file's own notes, no note added, none moved off its pitch. By the style:
//   jazz    a half step slid (low) into the root or the third as a chord arrives, 1 note in 6 of those that may; the skips' quick steps slurred
//           (a half or whole step on one string); a fall at a phrase's end; on the electric now and then a hiccup (main, upper, main; the upright's came out
//           sour, its string not settling back on the note);
//   blues   the minor third lingered on, then up into the major third, where the chord has the flat seventh; slurs as in jazz; its notes short in
//           a shuffle (the space is the groove), long in a slow one, and a little behind the beat.
// Upright: a one-finger slide low on the neck, a hammer higher up. Electric: a hammer. A part on the grid only.
// PJ_BASS_ORN scales how often (0: none), PJ_BASS_SLURS its slurs alone (PJ_BASS_SLUR, part 1's, scales them too: 0 and every note is plucked), PJ_BLUES_SHORT (x) and PJ_BLUES_BACK (ms) the blues's note lengths and time.
#pragma once

#include <string>
#include <vector>

#include "freeplan.h"
#include "riffplan.h"

namespace pajupilli {

struct BassSlurNote {
  double t, off;       // (s, as heard: the advance taken away)
  double beat;         // (quarters as written)
  int key, vel;
  bool dead = false;   // a dead note
  bool added = false;  // (put in by the bassist: may be made a slurred skip)
  bool slap = false;   // (an accent of its own: never joined to)
};
struct BassStroke {
  enum How { kPluck, kSlur, kSlide, kScoop };
  How how = kPluck;
  int string = -1;       // (-1: the player's choice)
  double from = 0;       // a slide's or scoop's start (semitones from the note)
  double secs = 0.012;   // how long the left hand takes
  bool hammer = false;   // (a scoop: hammered, not slid)
  bool joins = false;    // the string sounds on past its key into the next
  double shift = 0, shiftIn = 0, shiftSecs = 0;  // the finger on its way to the next note: semitones, when (s after the onset), how long
  double lead = 0;       // the event so much before it is to be heard (s; kSlur, kSlide, kScoop)
  int key = -1;          // (a slurred skip: the key it has now)
  bool planned() const { return how != kPluck || string >= 0 || joins || shift != 0; }
};
// What the instrument's hand does: how much of each (0: none), the widest slur, its strings.
struct BassHand {
  double slur = 0, slide = 0, scoop = 0, shift = 0, skip = 0;
  int reach = 2, top = 67, run = 2;
  bool upright = false, fretless = false, third = false;
  bool any() const { return slur > 0 || slide > 0 || scoop > 0 || shift > 0 || skip > 0; }
};
BassHand bassHand(const char* instrument);
struct BassPlan {
  std::vector<BassStroke> strokes;  // one for each note
  std::string summary;
};
BassPlan planBassSlurs(const std::vector<BassSlurNote>& notes, const std::vector<RiffBand>& band, double quarter, double barBeats,
                       const BassHand& hand, const FreePlan& free);

// What the hands did for a key, for -out_mp4's fingerboard (src/keysvideo.h): its string and its stop (semitones over
// the open string), the open strings, the plucking finger, and how the note began. Kept only while `recording`.
struct BassTouch {
  enum Kind { kPluck, kSlur, kSlide, kSlap, kDead, kHarmonic, kThump, kPop, kPick };
  int key = -1, string = -1, fret = 0, strings = 4, finger = 0, kind = kPluck;
  int open[5] = {};
};

// A player that is told, before a key, how the plan plays it.
struct SlurringBass {
  virtual ~SlurringBass() = default;
  void strokeNext(const BassStroke& s) { nextStroke_ = s; }
  static inline bool recording = false;
  std::vector<BassTouch> takeTouches() { std::vector<BassTouch> t; t.swap(touches_); return t; }

 protected:
  void touched(int key, int string, int fret, const int* open, int strings, int finger, int kind) {
    if (!recording) return;
    BassTouch t;
    t.key = key, t.string = string, t.fret = fret, t.strings = strings, t.finger = finger, t.kind = kind;
    for (int k = 0; k < strings && k < 5; ++k) t.open[k] = open[k];
    touches_.push_back(t);
  }
  std::vector<BassTouch> touches_;
  BassStroke takeStroke() { const BassStroke s = nextStroke_; nextStroke_ = BassStroke(); return s; }
  BassStroke nextStroke_;
};

// The jazz and blues ornaments (2).
struct BassOrn {
  enum Kind { kGrace, kSlur, kFall, kHiccup };
  double t = 0;       // the onset (s)
  int key = 0;
  Kind kind = kGrace;
  int from = 0;       // a grace's start (semitones from the key); a slur's key before
  double wait = 0;    // s on the first pitch
  double secs = 0.02; // the move (a hammer 12 ms, a slide longer); a fall's length
  double at = 0;      // a fall: s after the onset
};
struct BassOrnNote { double t, off, beat; int key, vel; bool dead; };
struct BassOrnPlan {
  std::vector<BassOrn> orn;                 // by onset
  std::vector<double> shorten;              // per note: x its length (1: as written)
  double back = 0;                          // the whole part, s late (blues)
  bool blues = false;
  std::string summary;
};
// band: the other players' notes (t, off, key); beatLen: a quarter (s); bar: quarters; style: 1 jazz, 2 blues (else none); electric: frets.
struct BassOrnBand { double t, off; int key; };
BassOrnPlan planBassOrn(const std::vector<BassOrnNote>& notes, const std::vector<BassOrnBand>& band, double beatLen, double bar, int style, bool electric, int seed);
// Blues: the chords' roots on I, IV and V mostly, the flat seventh in most of the bars with chords; or, the band sparse or none, the bass's
// bars nearly all on them and the blue notes of the tonic (b3, b5, b7) a tenth of the notes, against a major third or with the b5.
bool readsBlues(const std::vector<BassOrnNote>& bass, const std::vector<BassOrnBand>& band, double bar, std::string* why);

}  // namespace pajupilli
