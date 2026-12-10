// MusicXML scores read for -play (the owner, 2026-12-06: "let's build a version of pajupilli that can play
// musicxml (and sing as well)"). A score (.mxl: the compressed form, a zip; .musicxml or .xml: the plain one) is
// performed as written and turned into a Standard MIDI File in memory, which the player reads as it reads any
// other: the planners, the director and the players all work on it unchanged.
//
// What of the score is played (MusicXML 4.0 as MuseScore and the OpenScore corpora write it):
//   - the notes, ties joined, in every voice and staff; chords; cue notes left out; a part's transposition;
//   - the form unrolled: repeats (times, else as many as the verses written under them), first and second
//     endings, da capo / dal segno, to coda, fine;
//   - the lyrics: each note's syllable (the verse of that pass through a repeat) as a lyric event (FF 05) on the
//     part's track, "-" after a syllable the word goes on from; a note under a melisma has none;
//   - the tempo: <sound tempo>, metronome marks, rit. / rall. / accel. words where no tempo is written for them,
//     a tempo; fermatas held 1.75 times as long (the whole ensemble waits);
//   - the dynamics: the marks (pp .. ff, fp, sf, sfz, ...) as velocities, hairpins and cresc. / dim. words
//     towards the next mark (or a local swell where none follows), accents; a part with no marks of its own (a
//     singer's, as the songs have them) follows the first part that has them;
//   - the articulation: staccato, staccatissimo, portato, tenuto, slurs (legato), the rest a little detached
//     (a sung part keeps its full lengths: the singer joins its notes);
//   - ornaments: grace notes (on the beat), trills, mordents, turns, tremolos, arpeggiated chords;
//   - the piano's pedal marks as controller 64.
// A part with lyrics (or a voice sound) is sung by the lead singer (General MIDI "Lead 6 (voice)", 85); the
// others play their score instrument's program (piano 0 when none is given). A part "for practice only" is left out.
#ifndef PAJUPILLI_MUSICXML_H_
#define PAJUPILLI_MUSICXML_H_

#include <cstdint>
#include <string>
#include <vector>

namespace pajupilli {

// Whether the file is a MusicXML score (by its name, or a zip or XML file that holds one).
bool isMusicXml(const std::string& path);

// Reads the score and writes it as a Standard MIDI File (format 1, a track a part). false: err says why.
// log: a line or two on what was read (the form, the parts).
// era: the style of its composer's time ("baroque", "classical", "romantic"; "" not known), from the name.
// The staff (1 the top) a note-on of the last score written came from, by its channel, tick and key; 0: not known
// (-out_mp4's hands: src/keysvideo.h).
int scoreStaff(int ch, uint64_t tick, int key);
bool musicXmlToMidi(const std::string& path, std::vector<uint8_t>* smf, std::string* err, std::string* log, std::string* era = nullptr);

// The era of a composer by name ("baroque", "classical", "romantic"; "": not one known).
std::string composerEra(const std::string& composer);

}  // namespace pajupilli

#endif  // PAJUPILLI_MUSICXML_H_
