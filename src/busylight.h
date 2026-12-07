// A busy texture lightens its held notes (the owner, 2026-12-06: "If a lot of things are happening in a song
// spectrally, like in the active parts of bwv0248f.mid, it would be nice to lighten the sustained parts of the
// notes instead of keeping them heavy and thick throughout"; Phrasing.md 2.5b).
//
// The director's knowledge, planned from the score before anyone plays (not an audio follower):
//   - the busy line: onsets a second across the parts (a drum stroke half), over a triangle of +-1 s, and the
//     voices moving (the parts with an onset within +-0.75 s); each ramped (PJ_BUSY_LIGHTEN_RATE 6 .. 24 a second,
//     PJ_BUSY_LIGHTEN_VOICES 3 .. 9 parts), their geometric mean (both needed: many notes of few parts is a run,
//     many parts holding still is a chord), smoothed both ways over ~1 s (a line, not a switch);
//   - the note's crowd: the other parts' notes sounding with it, each by its share of the note's time, weighted by
//     how near in pitch (1 at the unison, 0 an octave and more away): its spectrum among theirs. 0.4 of the
//     lightening whatever the crowd (the texture's own), the rest from 0.5 .. 2.5 voices near it;
//   - the note's length: the sustained notes inside the texture, short to medium, lighten fully up to
//     PJ_BUSY_LIGHTEN_LONG0 (0.8 s), not at all from PJ_BUSY_LIGHTEN_LONG1 (1.6 s) on. A long note keeps the
//     approved long-note shaping (src/longnote.h: over a busy band it expands; under it, it sinks; the held last
//     note; the vibrato's place) -- the boundary between the two rules is the note's length, crossed smoothly;
//   - its role: the melody's notes half (the tune stays present over its texture), a phrase's climax 0.3.
// What lightens: the note's body only, after its attack (the key's velocity spoken for PJ_VELBODY_HOLD, then let go
// within ~0.15 s: Direction::bodyVel, Performer::bodyNext): each family by its own means -- the bow's speed, the
// breath's pressure, the reed's and the lips' drive (fewer upper partials), the choir's lungs, the sections' gain.
// A note slurred into from the one before (no attack of its own) is lightened whole, its key too: a slur's first
// note speaks, the rest go on light, no bump at each note. At most PJ_BUSY_LIGHTEN_DB (2.5 dB) through the
// instrument's own velocity curve (src/voicing.h voicedVelocity). PJ_BUSY_LIGHTEN (1; 0: off; other values scale).
// Only the instruments that hold their tone (strings, winds, brass, choir, the bellows), not the organs (no touch)
// nor the synthesizers, the lead singer, the plucked or the struck.
#pragma once

#include <cstdint>
#include <utility>
#include <vector>

namespace pajupilli {

struct LightNote {
  double on, off;        // s
  int ch, key;
  bool drum = false;     // (counts half in the onsets, never lightened)
  bool holds = false;    // an instrument that holds its tone, to be lightened
  bool melody = false, climax = false;
};
struct LightStats {
  int notes = 0, lightened = 0;
  double sumDb = 0, most = 0;
  double busyShare = 0;  // the share of the piece's time with the busy line over 0.5
  double step = 0.05;    // s
  std::vector<float> line;  // the busy line (0..1), one value a step from 0 s
};
// Per note, the dB its body is lightened by (0 or negative).
std::vector<double> planBusyLight(const std::vector<LightNote>& notes, LightStats* st = nullptr);

// The bell shapes (the owner on the lightened chorus of bwv0248f, 2026-12-06: the oboes "could be more bell like,
// the same for choir"; Phrasing.md 2.5c). The lightening of a double reed's, a clarinet's or a choir's note
// (General MIDI 68-71, 52-54) is not a step down to a lower plateau but the body's course over the note: a slur
// group (an attacked note and the notes slurred on from it) as one gesture.
//   PJ_BELL_SHAPE 1 (the default): the bell's: the attack speaks at the key's velocity, then the body falls away
//     and rings off: front-loaded (in dB 1 - e^(-u / PJ_BELL_CURVE), u the group's time 0..1, PJ_BELL_CURVE 0.6),
//     to PJ_BELL_DEPTH (1.7) x the note's lightening at its end, x sqrt(length / 0.37 s) within 0.8 .. 1.5 (a
//     longer group falls further, a shorter one less: the decay a rate, not a size), at most PJ_BELL_MAX (6) dB.
//     Its mean ~1.1 x the lightening's step (a quarter's group: 0.63 x 1.7). Measured dry on the first oboe of
//     bwv0248f (0-60 s; against the note unlightened): its quarters -0.3 dB 60-90 ms in, falling to -3.0 at the
//     end (the step: -0.5 .. -1.8), its longer notes -0.8 .. -4.3; its eighths, mostly inside slurs, -1.8 .. -2.7.
//     The tenors' quarters (the choir) rise to +0.9 dB at ~180 ms (their onset firmer, bellOnset) and fall to -2.0.
//   2: the swell (messa di voce): from 1.8 x the lightening up to 0.3 x of it at 40 % of the group, down to 1.8 x
//     again at its end (PJ_BELL_SWELL_LOW 1.8, PJ_BELL_SWELL_TOP 0.3, PJ_BELL_SWELL_AT 0.4). Measured likewise:
//     the oboe's longer notes -2.9 .. -1.1 (at 40 %) .. -2.5 dB, the tenors' quarters -3.0 .. -0.4 .. -2.9.
//   0: the lightening's step (src/busylight.h as built first; bit for bit).
// The course is the body's velocity (src/bodycourse.h) through each instrument's own curve: the reeds' air
// (src/windplayer.h, their bite) and velocity gain, the singers' lungs; led by PJ_BELL_LEAD (0.04 s, the air's and
// the gain's lag) and PJ_BELL_LEAD_CHOIR (0.08 s, the lungs' fall). A group's first note's gain goes to its key at
// once (10 ms, not a slur's 60): out of the last one's fall the attack speaks.
// db: the group's lightening (<= 0, planBusyLight's, weighted by its notes' lengths); len: the group's (s);
// u: 0..1 of it. Returns the body's dB against its velocity's.
// The swell's first note is begun softly, its key where the course begins; the bell's speaks at its own.
// bellOnset: x the onset's time of a group's first note, where the player has one of its own (a singer's lungs: the
// choir's notes rose ~200 ms into a quarter, a swell of their own): the bell's firmer by its lightening, x 1 -
// PJ_BELL_ONSET (0.4) from 1.25 dB on (measured on the tenors' quarter notes, dry: the bell's start then as loud
// as the note unlightened, 60-120 ms in); the swell's as it was.
//   3 (the default since 2026-12-06): chosen by the director, group by group (bellChoose; the owner heard both on the
//     oboes: "I like both oboes decay and oboes swell"). The swell where there is time for a rise and a fall: a group
//     of 1.5 beats (PJ_BELL_SWELL_BEATS) within 0.5 .. 0.6 s (PJ_BELL_SWELL_FROM, _UPTO) and longer (the
//     swell measured whole on notes from ~0.5 s; bwv0248f's quarter is 0.75 s, its eighths' runs the texture), x 0.75 at a
//     phrase's climax; the bell for shorter ones, a slurred fast run's (its notes under 0.25 s on average,
//     PJ_BELL_SWELL_NOTE), a note struck again on its key, a phrase's last note under a second (a cadence's falls
//     away), two notes slurred falling (a sigh). The choir the same since the owner heard both on it too ("choir-decay
//     and choir-swell were both nice"). The group's time is its written one less 5 % (a full bar's held
//     note, 0.6 s written, sounds 0.595). bwv0248f's first 95 s:
//     the oboes' long notes of a bar and the rising pairs swell, their figures, runs and sighs ring off.
int bellShape();
bool bellProgram(int program);
struct BellGroup {
  double len = 0, beat = 0.5, meanNote = 0;  // s: the group's, the tempo's beat there, its notes' average
  bool climax = false, cadence = false, repeated = false, choir = false;
  bool sigh = false;  // (two notes slurred, the second lower: a sigh, falling)
};
int bellChoose(const BellGroup& g);  // 1 the bell, 2 the swell (0: none)
double bellDb(double db, double len, double u, int kind, double depthMul = 1, double curve = -1);
double bellOnset(double db, int kind);
// The choir's bell (the owner, 2026-12-06: "choir decay should have a bit of an impulse in the beginning, like 3-5 %
// more of a hump before the 'decay' starts, like diaphragm/body tension giving an impulse"): a group's first note,
// as the bell shapes it, gets PJ_BELL_IMPULSE (0.04) more pressure in its lungs for a moment, a raised cosine
// PJ_BELL_IMPULSE_AT (0.02 s) .. + PJ_BELL_IMPULSE_LEN (0.12 s) after the key (its peak ~80 ms in, as the onset's
// pressure arrives: an abdominal impulse's 50-100 ms rise, the appoggio's accent), then into the fall.
// Its size planned by the start (the owner, again: "choir-decay could get a more active beginning, at least
// sometimes"): strength 1 the baseline, x 1 + 0.4 for each of a phrase's first note (0.4 s and more of rest before
// it), a new entry (2 s and more, or the part's first), a downbeat (0.5), a leap up of a fourth or more (0.5), an
// accented key (0.5, its velocity 8 or more over its body or the director's accent), up to PJ_BELL_IMPULSE_MAX (2.2)
// x; a note struck again on its key (a repeated figure) half. No chance in it.
double bellImpulse(int kind, bool choir, double strength = 1);

// The meter's and the roles' hierarchy (the owner on the chorus with the bells, 2026-12-06: "the beat becomes too
// steady 1-2-3-4 beat like a highschool marching band ... there should likely be variation between different
// instruments doing 'decay' emphasis and others doing just pianissimo with less accentuation, and there should be
// some 'lightness' in interpretation instead of 'steadiness'"; Phrasing.md 2.5d). PJ_METER (1; 0: every note alike).
//   meterWeight: a note's place, relative stress (the Baroque good and bad notes): a bar's 1 1.0; in four, 3 0.75, 2
//     and 4 0.45 / 0.5; in three 0.4, 0.5; an off-beat 0.3, finer 0.2; the upbeat into a bar 0.5 (crisp, leaning in).
//     A short bar (3/8, at most a dotted quarter: one beat in it) is the beat: the bars go in fours, 1.0, 0.45, 0.75,
//     0.5, its eighths under its own.
//   planRoles: each held part's role at each moment (0.5 s steps over +-1 s): 1 the one carrying the line, 0
//     accompanying: 1 - (the best's score - its) / 0.8, smoothed over the neighbouring steps; a part doubling another
//     at its onsets and pitch classes 0.6 under it (the wind before the string, the lower channel on a tie).
//   meterShape: the carrier: its key +-1 dB by its place (PJ_METER_ACCENT 2.4 dB x (w - 0.55)), its body fuller on a
//     strong beat (x 1.25 - 0.5 w of the lightening), its bell longer and gentler there (depth x 1.4 - 0.75 w, the
//     curve 0.3 + 0.5 w: a light beat's falls quickly); the accompaniment: a third of the accent, lighter bodies (x 1.45
//     - 0.2 w), a smooth course (depth x 0.3, curve 0.9). A rising line's bells x 0.7, an upbeat's x 0.4 (it leans on);
//     the choir's impulse x (0.8 + 0.5 w)(0.75 + 0.25 r). The roles: the busiest part 1 (its onsets, a chord one; the
//     figure goes there), a new entry (after a second's silence, for 2 s) 0.8, the melody's share 0.6, the highest 0.5.
//   Off-beat phrase beginnings (the owner's, approved: an off-beat start gets a clear attack but a light body and a
//   short ring, leaning to the next downbeat; the full bell only tied over a strong beat or marked), a note after
//   0.2 s and more of its part's silence, off the bar's 1 and its half-bar anchor, by its case (MeterStart):
//     kPickup: within a beat of the next strong beat, leading in: a clean start (+0.2 dB x role), light (x 1.5 of the
//       lightening), no ring (the bell x 0.35, flat: leaning on); the bell lands on the arrival.
//     kAnswer: an entry after a rest on the beat (a motif after an eighth's rest): crisp (+0.5 dB x role) but light
//       (x 1.3) and a quick bell (x 1.3, the curve 0.25): heard by its clarity, not its weight.
//     kSyncope: held over the next strong beat: it is that beat's bell: a clean strike (+0.4 x role), fuller (x 0.8),
//       the swell where the hidden beat falls.
//     kRhetoric: a leap of a fifth and more into it (over a rest under 0.8 s), or the director's accent (over 0.5): crisp (+0.9 x role), an immediate taper
//       (the bell x 1.4, the curve 0.2).
//   An accompanying part's (role 0) off-beat start nearly disappears: its key -1 dB (kRhetoric -0.6).
enum MeterStart { kOnBeat = 0, kPickup, kAnswer, kSyncope, kRhetoric };
struct MeterShape {
  double keyDb = 0, body = 1, depth = 1, curve = -1, impulse = 1;
  bool swell = false;  // (kSyncope: the swell asked)
};
struct MeterPlace {
  double w = 0.55;
  bool upbeat = false;
  uint64_t barStart = 0;
  long bar = 0, beat = 0, pos = 0;
};
bool meterOn();
double meterWeight(uint64_t tick, int div, const std::vector<std::pair<uint64_t, long>>& meters, long barTicks, bool* upbeat = nullptr,
                   MeterPlace* place = nullptr);
std::vector<double> planRoles(const std::vector<LightNote>& notes);
MeterShape meterShape(double w, double role, bool rising, bool upbeat, int start = kOnBeat);

}  // namespace pajupilli
