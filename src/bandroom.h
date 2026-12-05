// Where a band of amplifiers and machines is heard (-play, no -room given): electronic music, pop and
// rock are records, mixed in a studio; some ballads belong in a small hall, the slowest in the
// hall (the owner, 2026-12-01: "most electronic music/pop/rock should be mixed in studio or some
// ballads in small hall, slowest ballads perhaps large hall"). Counted on the file before anything
// plays. Design and what it does to a collection: research/band_room.md.
//   PJ_BAND_ROOM (1): 0 the rooms as before (pop alone in the studio).
#pragma once

#include <string>
#include <vector>

#include "room.h"

namespace pajupilli {

struct BandRoomInput {
  int notes[128] = {};        // the melodic channels' note-ons by General MIDI program (0 ..)
  int drums[128] = {};        // the drum channel's strokes by key
  int kit = 0;                // the drum channel's program (its most used)
  struct Stroke { double t; int vel; };
  std::vector<Stroke> backs;  // the snare's and the claps' strokes, in seconds
  double quarter = 0.5;       // a quarter note's length over the piece, seconds
  double drumSecs = 0;        // from the first drum stroke to the last
  bool pop = false;           // the pop verdict (popmode.h)
  bool jazz = false;          // the director's, or a piano and an upright bass
};
struct BandRoom {
  bool studio = false;  // a band's record: the room is `room`
  RoomSpec room;        // the studio, the small hall, the hall, or a room between two of them
  double bpm = 0;       // the tempo as felt: the backbeat's, two beats apart, where there is one
  double gentle = 1;    // 0 .. 1: no distorted guitars, no busy drums over the backbeat
  double dist = 0;      // the distorted guitars' share of the notes
  std::string why;      // to print
};
BandRoom bandRoom(const BandRoomInput& in);
// The lead singer's room (the owner, 2026-12-01: "always interpolate the spaces, for pop -- sometimes it may
// make sense to put the lead singer to a 2x larger hall than the rest of the band"): the band's room,
// its volume x 1 .. PJ_SINGER_ROOM (2; 1: the band's), by the tempo felt (whole under 84 a minute, none from
// 120), how quickly they sing (notes a second: whole up to 2.5, none from 5) and the distorted guitars.
// Its decay follows the rooms' own law of volume; the microphones as far as keeps the share of direct sound.
RoomSpec singerRoom(const BandRoom& band, double notesPerSecond, double* times);
// A room `times` the band's volume (its decay by the rooms' law of volume, at most 2.2 s or the band's own; the
// microphones as far as keeps the share of direct sound): the singer's above, and the synth pads' and leads'
// (the owner, 2026-12-05: "pads and lead instruments for pop and rock ... about 2.5x larger space to reverberate
// (while bass/drums benefit from the smaller hall)"; PJ_PADLEAD_ROOM, 2.5; 1: the band's).
RoomSpec widerRoom(const BandRoom& band, double times);

}  // namespace pajupilli
