// The players' practice of intervals (tools/intervals.py, research/intervals.md; the owner, 2026-12-10:
// "make all instruments to do a practice round for intonation and volume for all intervals"). Each
// instrument played every interval up and down, slurred and detached, and heard how loud its new note came
// against the same note reached by the other intervals; what it learnt is a level it asks of the new note by
// the interval it came by (src/intervaltrim_data.h).
#pragma once

namespace pajupilli {

struct Instrument;

// The level (dB) the player adds to a note reached from `from` (a key, sounding pitch) by a slur (slur) or
// detached within a phrase; 0 for a note from silence (from < 0), an interval over an octave taken as its
// octave's, an instrument that did not practise. PJ_INTERVAL_TRIM=0: none.
double intervalTrimDb(const Instrument& inst, int from, int to, bool slur);

}  // namespace pajupilli
