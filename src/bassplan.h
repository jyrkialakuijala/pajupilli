// The bassist's left hand (src/bassplan.cc; research/bass_slurs.md): which notes of a part are joined to the one before without a
// stroke of the right hand, decided from the whole part before it is played (-play), as the guitarists' are (src/jazzplan.h).
//   - Slurs: hammer-ons and pull-offs of one to four semitones (an upright's hand: two, and mostly high on the neck or off an
//     open string), from the note off the beat into the beat rather than the other way; hardly into the one of the bar, never into an accent;
//     in pairs, three in a row only in a chromatic run.
//   - A half step with time for it: one finger slid (the upright's and the fretless's way, an electric's sometimes).
//   - Chromatic runs: one stroke, then up to three slurs (an electric, a finger a fret), or one finger gliding (an upright, two).
//   - A shift: a half step between quarters of a walk, the finger on its way before the stroke of the next: plucked, arriving from the last note.
//   - A scoop: a note after a rest, or a held one, plucked a half step under and slid up; an electric's major third hammered from the minor.
//   - A skip slurred: a dead note the bassist put in before a beat (planBassChoices) made a soft note a half step from the beat's, slid into it.
// The same figure (its place in the bar, its intervals, its rhythm) is fingered the same way each time, so a groove's slurs are part of
// the groove; the fourth bar of four is its own (a fill). A part's own words are heard: keys held over the next (legato) are slurred more,
// separated ones not at all, a note softer than the one before it more.
// Not where the jazz or blues ornaments play (src/bassorn.h: those parts on the grid), nor a fretless in a jazz band's file.
// PJ_BASS_SLUR scales the slurs (1; 0: no plan at all), _SLIDE, _SCOOP, _SHIFT, _SKIP (PJ_BASS_SLUR_SLIDE ...) the others, PJ_BASS_SLUR_DEBUG=1.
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

// A player that is told, before a key, how the plan plays it.
struct SlurringBass {
  virtual ~SlurringBass() = default;
  void strokeNext(const BassStroke& s) { nextStroke_ = s; }

 protected:
  BassStroke takeStroke() { const BassStroke s = nextStroke_; nextStroke_ = BassStroke(); return s; }
  BassStroke nextStroke_;
};

}  // namespace pajupilli
