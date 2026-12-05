// A chord's voicing (Phrasing.md 2.1): a pianist does not strike a chord's keys alike. The hand's
// weight goes to the fifth finger: the top note, the tune's, sounds over the others; the inner notes
// (the harmony) are played lighter; the bass between, carrying the harmonic rhythm.
//
// For every instrument whose key velocity is the note's loudness and whose player can voice by touch (voicingKind:
// the keyboards, mallets, synthesizers as one player; the sections and split parts at PJ_VOICING_SECTION; not the
// guitars: their strumming hand voices its own strokes, src/guitarinst.cc), per part:
//   - a chord is the part's notes struck within 30 ms of its first;
//   - its top note leads where nothing of the part sounds above it (a held melody note over a chord
//     struck under it makes the chord's top an inner voice; one the pedal holds too, while its tail is
//     within 15 dB of its start), its lowest is the bass where the chord
//     has three notes or more (an octave doubling it too, in a chord of four or more), the rest inner;
//     in a part of chords (a tenth of its onsets or more), its single notes too: the tune's (nothing
//     higher held over it) as a chord's top, one under a held higher note as an inner voice, so the
//     melody is as loud alone as over a chord;
//   - in dB, the part that carries the piece's melody (the highest one, as the director's): top +3,
//     inner -2.5, bass -0.5 (pianists strike the melody harder than the voices under it: Repp 1996,
//     "Patterns of note onset asynchronies in expressive piano performance", JASA 100; Goebl 2001,
//     "Melody lead in piano performance", JASA 110, its early onset mostly the faster hammer's; the
//     amounts here chosen by ear, PJ_VOICING scales them); an accompanying part a third of that at its
//     top (comping does not sing its shell's top), the inner -1.5;
//   - a part whose chords the file voices already (a played file: its top keys louder than the others,
//     by 2 velocity units or more on average) is left as it is; a flat or jittered one is voiced;
//   - the dB become each instrument's own velocity (src/decay_data.h: its level at 40, 64, 100 and 127),
//     so a vibraphone and a grand are voiced alike to the ear.
// Across the parts (PJ_VOICING_ACROSS): lines in their own parts that strike together, three or more for 60 % of each
// one's onsets (a chorale in four parts, a quartet), balanced the same way by each note's rank among those sounding
// as it starts, at PJ_VOICING_SECTION. The dB are applied again where the director gives a held part's keys new
// velocities (src/midifile.cc takeKeyVel), to its body's too.
// PJ_VOICING (1: as above; 0: off; other values scale the dB).
#pragma once

#include <utility>
#include <vector>

namespace pajupilli {

struct VoiceNote {
  double t, off;  // (s)
  int ch, key, vel;
};

struct VoicedPart {
  const char* name = nullptr;  // the instrument (its row in src/decay_data.h); null: not voiced
  bool melody = false;         // the part carries the piece's melody
  std::vector<std::pair<double, double>> pedal;  // (down, up) s: the sustain pedal's
};

// Whether a note struck at `on`, its key let go at `off`, still sounds at t over what is struck then:
// its key held, or let go under the pedal down from then to t, and not died away under -15 dB by t
// (the instrument's tail, src/tails.h; a held key counts however faded: the hand keeps the tune).
bool soundsOver(const char* name, int key, double on, double off, double t, const std::vector<std::pair<double, double>>& pedal);

struct VoicingStats { int chords = 0, parts = 0, played = 0, across = 0; bool acrossPlayed = false; };

// The notes sorted by t. Returns each note's change (dB; 0: none).
std::vector<double> planVoicing(const std::vector<VoiceNote>& notes, const VoicedPart part[16], VoicingStats* st = nullptr);

// Whether an instrument's chords are voiced so (by its name): 0 not (its own hand plans: the guitars, the
// banjo, the brass section; one wind or one bellows for every key: the organs, the accordion, the harmonica, the bagpipe; no
// touch: the harpsichord, the music box; percussion, effects), 1 one player's (the keyboards, mallets,
// synthesizers), 2 several players' (a section, a divisi part: PJ_VOICING_SECTION of the amounts, 0.67), 3 a
// line only (the solo bowed strings: balanced across the parts, a quartet's, not within their double stops).
int voicingKind(const char* name);
bool voicedInstrument(const char* name);

// Whether its velocity moves its level enough to voice by (6 dB or more from 40 to 127, rising: not the shawm's,
// fx-crystal's, fx-goblins', as src/velresponse_data.h has them).
bool velocityVoices(const char* name);

// A velocity moved by db on the instrument's own curve.
int voicedVelocity(const char* name, int vel, double db);

// An instrument's level at a velocity (dB against velocity 100; as a file plays it, src/velresponse_data.h, else
// its struck note's, src/decay_data.h, else General MIDI's curve, 33.3 dB a decade), and its inverse.
double velocityDb(const char* name, double vel);
double velocityForDb(const char* name, double db);

}  // namespace pajupilli
