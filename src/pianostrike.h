// The grand's strike place in its middle register (GrandPiano.md 10), chosen by the director: once for the piece by its key
// and mode, or note by note by the roughness of its partials against the notes sounding with it and those coming next.
// The owner, 2026-12-04: he likes the strike at 1/10, "it fits the minor chords", and asked whether minor and major pieces
// could get different places; then: several places (1/7, 1/8, 1/10, 1/12), the most suitable chosen per note.
//
// A hammer at x of the speaking length weakens partial n by sin(n pi x): 1/7 removes partial 7 (a flat seventh), 1/8 the 8th
// (three octaves up: almost free), 1/10 the 10th (a major third three octaves up, which rubs on a minor third), 1/12 the
// 12th (a fifth).
//   - choosePieceStrike (PJ_PIANO_STRIKEMODE): the notes' pitch classes by how long they sound (capped at 2 s), Krumhansl's
//     major and minor profiles at every tonic, and the thirds over the best tonic: minor 1/10 (PJ_PIANO_STRIKEMINOR), major
//     1/8 (PJ_PIANO_STRIKEMAJOR; 7 the other candidate), unclear (the two modes within PJ_PIANO_STRIKEMARGIN of each other,
//     the thirds against the mode, a fit under 0.5) the grand's own 1/8.
//   - planNoteStrikes (PJ_PIANO_STRIKENOTE): each note in the middle register, its partials at each candidate place (sin(n
//     pi x) over a struck string's 1 / n^1.5, inharmonic, the same power at each place: they are played level-matched)
//     against every partial of the notes sounding at its start (all parts; decayed by how long they have sounded) and of
//     those starting in the next 0.6 s or beat (half weight, less the later), a Plomp-Levelt / Sethares roughness. The least
//     rough candidate, by more than PJ_PIANO_STRIKEHYST (2 %) over the key's place now, and only where the harmony at the
//     key changed since its last note: a repeated note keeps its colour (PJ_PIANO_STRIKESTEP 1: one step a change). Only
//     where the setting is consonant (its pitch classes free of seconds, sevenths and the tritone); none in jazz, blues and
//     rock (Direction::jazz, amped), where the roughness is the music's.
#pragma once

#include <map>
#include <string>
#include <utility>
#include <vector>

namespace pajupilli {

struct StrikeNote {
  double on, off;  // s
  long tick;
  int key, vel;
  int part;        // (channel * 128 + program; the piano part's own notes are planned)
};

struct PieceStrike {
  double n = 0;          // 1/n in the middle register (0: none, the grand's own)
  std::string why;
};
// The piece's place from all its pitched notes (not the drums).
PieceStrike choosePieceStrike(const std::vector<StrikeNote>& all);

struct NoteStrikes {
  std::map<std::pair<int, long>, float> at;  // (key, tick) -> 1/n, every planned note
  std::string summary;
};
// One piano part's notes' places (part: its id in StrikeNote::part); `base`: the place the piece has without this (8, or
// the piece's); `style`: false where its roughness is the music's (jazz, blues, rock): every note at base.
NoteStrikes planNoteStrikes(const std::vector<StrikeNote>& all, int part, double base, bool style, double quarter);

// The roughness of one note's partials at the place 1/n against a context (for tools and the log): the tested rows.
double strikeRoughness(int key, double n, const std::vector<std::pair<int, double>>& context);

}  // namespace pajupilli
