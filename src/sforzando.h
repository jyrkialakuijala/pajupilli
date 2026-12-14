#pragma once

// The sforzandi as the conductor reads them (the owner, 2026-12-13, on Beethoven's First, II, 3:32-3:43: "the system
// doesn't even understand which notes are sforzandos", "the energy of notes should reduce during the note instead of
// being a legato note of high energy", "the immediate decay is missing").
//
// The work is shared as in an orchestra: the conductor reads the score and decides the accent's weight, its
// character and its balance; each player makes the attack and the fall at once after it on their own instrument.
//
// The conductor (readSforzandi, from the director): a file that rides its level with its expression (CC 11) draws an
// sfp or an sfz there: the level leaps up at a note's start (or rises within a 32nd), and falls back within about a
// beat (0.8 s at most) to where it stood. That is an accent of the note, not a line: the line is the level it falls
// to (the expression held there over the fall), the accent the attack's, liftDb over it. The character by the era
// the director reads: Classical a shock (Beethoven, Haydn, Mozart: let go at once, hold 30 ms, tau 80 ms), Romantic
// a warm lean (hold 50 ms, tau 200 ms), Baroque between. The balance: in a tutti sforzando (four parts or more at
// once) the flutes, which speak at once and pierce, give a little less of their bite (x PJ_SFZ_TUTTI_FLUTE), the
// horns, the strings and the timpani carrying it.
//
// A part whose level is played through the note (a wind's breath, a bow, a bellows: DirInput::cont), which the file's
// expression rides, plays it with that: the conductor draws the expression again in its character
// (Direction::sfzExpr: from the peak, held, then falling in dB as a leaky integrator to its level), its key as written.
//
// Any other part (src/midifile.cc, Ensemble::sforzandoNext): the key struck the lift over the note's own velocity (as
// far as the velocity goes; the rest a gain on the attack alone), its body the note's own velocity, let go by the
// player's means (the air, the bow, the gain) over the conductor's times, scaled by the family (a bow's bite
// shorter, brass's air longer) and by the register (low notes bloom and let go slower: the wave's length).
//
// PJ_SFZ (1; 0: the file's expression as a fader, as before), PJ_SFZ_MIN_DB (3: the least lift read as one),
// PJ_SFZ_TAU (x the times, 1), PJ_SFZ_LOG (each one found, to stderr).

#include "director.h"

namespace pajupilli {

void readSforzandi(const DirInput& in, Direction& d);

}  // namespace pajupilli
