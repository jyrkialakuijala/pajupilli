// The jazz drummer's ride and hi-hat, and the swing of a straight-written jazz file (Hihat.md).
//
// The owner (2026-11-28): the ride and the hi-hat were "like bureaucrat playing": every stroke at
// the file's velocity and time. Most General MIDI jazz files give a flat ride (one velocity), often
// quantized and sometimes not even swung. Before the song the drummer reads the ride and hi-hat
// part and plays it (planRide):
//   - the default way, "slight accent on 2 and 4" (the owner): 2 and 4 1 dB over 1 and 3, the
//     skip (the swung off-beat) 6 dB under 1 and 3;
//   - the level follows the band (the pitched parts' velocities over the last bar), up to ±4 dB;
//   - the form: the first beat of every 4 bars +1 dB, of every 8 +1.5; the bar before the 8
//     growing into it;
//   - variation (a flat file only): the skip before 1 or 3 left out in one bar of ten, each
//     stroke ±1 dB (the hand), and its time a little off a quantized grid (2 and 4 tighter: sd
//     3 ms, the rest 6 ms; Hofmann et al. 2017);
//   - the hi-hat's foot on 2 and 4 12 ms ahead of the ride (Hofmann et al. 2017: 9-28 ms), and
//     following the band as the ride does; a stick on the closed hi-hat accented as the ride is.
// A played-in file (its ride's velocities varied) keeps its own accents and times; the drummer
// adds half the band's following and, if its four beats are even, the slight lean on 2 and 4.
// PJ_RIDE_PLAN=0: the file's strokes as they are.
//
// The swing (src/midifile.cc): "all straight written jazz should swung, particularly drums and bass
// together" (the owner). The drummer's ratio by the tempo (drummerSwing: a logistic curve, the owner's), the drums and the bass at it, the other parts at a softer one (soloists swing less).
#pragma once

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "drumkit.h"
#include "rng.h"

namespace pajupilli {

// The drummer's swing: the long note against the short in a swung beat, at `bpm` quarters a
// minute, on a logistic curve (the owner's model): 1 + 1.6 / (1 + exp(0.025 (bpm - 175))): 2.4 at
// 100, 2.1 at 145, 1.8 at 175, 1.2 at 250, 1.1 at 300; the short note never under 100 ms. PJ_SWING
// scales (ratio - 1); PJ_SWING_TOP, _MID, _STEEP the curve.
double drummerSwing(double bpm);
// The other parts' (soloists, horns, the piano: straighter): the same curve topped at 2.0 with its
// middle at 130 bpm: 1.6 at 120, 1.4 at 145, 1.1 at 210.
double partSwing(double bpm);
// A part's swing by its program and key (the owner's profiles, 2026-11-28):
//   - the keyboards by hand, blended across a split key: the low hand (comping) on the drummer's
//     curve topped at its own ceiling, the high (melody) straighter, topped lower with its middle at
//     155 bpm: piano 2.40 / 1.75 split at C4, drawbar organ 2.50 / 1.60 at 58 (the sharpest),
//     vibraphone 2.30 / 1.70 at 62, celesta 2.00 / 1.45 at 60. At 130 bpm a piano's comping
//     ~2.0, its right hand ~1.5;
//   - the horns (programs 56-79) straightest: topped at 1.7 (1.35 at 130 bpm), and laid back a
//     little (src/midifile.cc, PJ_SWING_LAYBACK_MS);
//   - the rest (guitars, strings, voices): partSwing.
double instrumentSwing(double bpm, int program, int key);
// Where the beat's point p (0 .. 1) goes when the beat is swung at ratio r: the half to r / (1 + r),
// the beat's two halves stretched and squeezed (a note-off with its note); a skip written at `at` (2/3:
// in triplets) goes to the same place.
double swingWarp(double p, double r, double at = 0.5);

// The band's groove, phrase by phrase (8 bars; the owner, 2026-11-28, Hihat.md 3.4): the weight
// on 1 and 3 or on 2 and 4 and the swing with it, changed only at a phrase's start.
//   - grounded ('g'): 1 and 3 (lean -0.6: 1 and 3 0.6 dB over 2 and 4), straighter (the swing's
//     (ratio - 1) x 0.5). Where the bass plays a two-feel (up to 2.6 notes a bar, under its
//     own usual), where the lines are dense (a quarter of the beats with runs, twice the usual), a quiet first phrase (the
//     intro, the head's start), and a quiet phrase after a shout (the band exhaling);
//   - the pocket ('p'): 2 and 4 (lean 1), the swing as it is; the weight growing with the band's
//     level (lean 0.5 .. 1.5: a solo building);
//   - shout ('s'): hard 2 and 4 (lean 2), wider by its loudness (the swing follows the band's
//     level, src/midifile.cc). The loudest quarter of the phrases, 3 dB
//     over the median, not the first.
// The hi-hat's foot with it (a shout's 1 dB up, grounded's 1.6 down). PJ_GROOVES=0: the pocket
// throughout.
struct GroovePhrase {
  double level = -99;     // the band's level, dB against its usual (BandLevel; -99: nobody plays)
  double bassPerBar = 0;  // the bass's notes a bar
  double runShare = 0;    // the beats with sixteenth runs (0 .. 1)
  double bright = 0;      // -1 dark .. 1 bright (brightness)
  double bpm = 120;
};
// The tune's form: where its phrases begin (after a count-off, an intro) and how long its chorus is. All that the rhythm section does by
// "8 bars" (the grooves, the ride's growth into a top and its accents, the pocket, the floats) is counted from here. A blues' phrase is
// its chorus, 12 bars. PJ_FORM 0: eights from the file's first bar.
struct SongForm {
  double bar = 4;   // beats
  int phrase = 8;   // bars
  int first = 0;    // the first chorus's first bar (what is before it: phrases counted back from there, the first one cut short)
  int chorus = 0;   // bars (0: no form that comes round)
  int lead() const { return (phrase - first % phrase) % phrase; }  // (bars missing from the first phrase)
  long at(double beat) const { return std::max(0L, long(std::floor((beat / bar + lead()) / phrase + 1e-9))); }  // which phrase
  double top(long k) const { return std::max(0.0, (double(k) * phrase - lead()) * bar); }                       // where it begins, beats
  int in(long b) const { return int((b + lead()) % phrase); }                                                    // a bar's place in its phrase
};
// Found from the bass (beat, key: the chorus is the distance at which its notes on 1 and 3 come back; the first chorus begins where they
// begin to) and from the cues, each a beat and a weight: the tune's phrases, the crashes, the players' entries.
SongForm findForm(const std::vector<std::pair<double, int>>& bass, const std::vector<std::pair<double, double>>& cues, double beatsPerBar);
// How loud the band is, by the beat: what the drummer and the bassist hear and go with. The powers of all notes sounding (33.3 dB a
// decade of velocity, with their parts' volumes and level lines) added, so that players entering raise it (a mean velocity fell when
// a softer part joined the lead); without the drums and the bass, who follow it and not themselves.
struct BandSound { double beat, off, db; };  // (a stretch of a note, in beats, at one level: dB re velocity 127)
struct BandLevel {
  std::vector<double> sum;  // (the power's running sum by beat)
  double usual = 0;         // (dB: the middle bars', between the 30th and the 70th percentile)
  std::vector<double> go;   // (dB, by beat: how far the players go with it, -kFollow .. kFollow; the last bar's, through a leaky integrator)
  double level(double from, double to) const;  // dB against the usual, the mean power between two beats; -99: nobody plays
  double follow(double beat) const;            // dB (0: none)
  double turn(double border, double beatsPerBar) const;  // -1 .. 1: the four bars after a border against the four before, 5 dB the whole
};
BandLevel bandLevel(const std::vector<BandSound>& sounds, const SongForm& form);
int drumVelocity(int key, int velocity, double db);  // (a drum stroke's velocity for db more, by the kit's own levels)
// What the band feels, for all three players of the rhythm section alike: energy alone would accompany a lament as a lullaby and
// menace as joy. Two values by phrase, dark to bright (the mode its notes fit, `brightness`, a sixth by the tempo) and low to high energy (the
// tempo, the band's level), gliding from the middle of one phrase to the next's; each of the four feelings is the product of its two. What each player does
// with it: PJ_FEEL (1; 0: nothing). PJ_FEEL_BRIGHT, PJ_FEEL_ENERGY (-1 .. 1): that one throughout, for trying.
//   - sorrow (dark, low): the ride's skips 2 dB softer, the swing 15 % shallower, all 3 ms behind, no added ghosts, the bass's quarters longer, the comping
//     chords 1.5 dB softer and held on;
//   - tenderness (bright, low): the skips 1 dB softer, half the ghosts, the comping 0.7 dB softer;
//   - menace (dark, high): the players' spread halved, the bass's quarters a tenth shorter, the comping short and, with the bass drum, 1 dB up, fewer ghosts;
//   - joy (bright, high): the skips 1 dB up, the swing a little wider, more ghosts.
struct Feel { double sorrow = 0, tender = 0, menace = 0, joy = 0; };
Feel feelOf(double bright, double energy);
double brightness(const double (&pitchClasses)[12]);  // (-1 .. 1, by how long each sounds: how much better a major key fits them than a minor one)
struct Groove {
  double lean = 1, swing = 1;
  char kind = 'p';
  double bright = 0, energy = 0;
};
struct Grooves : std::vector<Groove> {
  SongForm form;  // (a groove a phrase of it)
  Feel feelAt(double beat) const;
  char kindAt(double beat) const { const size_t k = size_t(form.at(beat)); return k < size() ? (*this)[k].kind : 'p'; }
};
// The brushes' swirl, how long a turn is (the owner's notes, 2026-11-29; JazzDrumming.md): 0.3 to 0.8 s whatever the tempo (sluggish
// past 1 s, jerky under 0.2), so the note value changes with it: a quarter note to 160, a half note to 380, then a bar. A ballad, under
// ~85 a minute, turns in two beats (2026-12-02, the owner: a swung eighth there, 0.5 s at 61, "way way too much for a ballad"). A dense
// texture moves the first two borders down (to 75 and 150 at the most), a sparse one up (to 90 and 184); a two-feel takes the half note from
// 150 and the quarter from 60. A waltz has no half notes: quarters to 205, then a bar. By 8 bars, each kept unless 10 % past its border.
struct SwirlPhrase { double bpm = 120, onsets = 2; bool twoFeel = false; double beatsPerBar = 4; };  // (onsets: the band's, not the drums', a beat)
double swirlTurn(const SwirlPhrase& p, double before);  // (before: the phrase before's; 0: none)
Grooves planGrooves(const std::vector<GroovePhrase>& phrases, const SongForm& form, std::string* summary);

// The swirl's lag (the owner's notes, 2026-11-29): the hand starts behind the beat, trails through the round and catches up into the
// next, and how far differs through the song: y, 0 tight .. 1 deep, by the beat, dy/dt = (T - y) / 4 beats,
//     T = 0.42 + 0.2 the first solos - 0.35 a shout + 0.25 two-feel - 0.3 (busy melody) + 0.2 (sparse) - 0.15 (loud), walking at most 0.55;
// the last eight bars up to 1; the bass silent for one to four bars, and back (a break), 1; a tension over the four bars before a
// section (an eight of another groove, or louder) + 0.3, let go at its first beat. Its landing: the drummer's own place + 2 + 16 y ms, at most 4 % of a beat.
struct SwirlLagBeat { double melody = 0, level = -1; int bass = 0; bool others = false; };
std::vector<double> planSwirlLag(const std::vector<SwirlLagBeat>& beats, double beatsPerBar, const Grooves& grooves, std::string* summary);

// The director's swing course (the owner, 2026-11-28: "the director needs [to] work out the
// swung ratio using the differential equation for designing the performance in the beginning").
// Before the song, beat by beat, the swing's depth x (the factor on the ratio's swing, ratio - 1)
// follows its target T (the groove, the dynamics, the straight passages):
//     dx/dt = (T - x) / tau,
// asymmetric and causal (the owner: not a Gaussian, which is symmetric and smears a sudden change
// before it happens): flattening fast, tau 60 ms (into a straight passage, a subito piano: the
// band snaps together), deepening slowly, tau 300 ms (back into the pocket over a beat or two)
// (PJ_SWING_TAU_FLAT, PJ_SWING_TAU_SWING). `beatSec`: each beat's length. Returns x at each beat's
// start (held through the beat, so a note and its end move alike).
std::vector<double> swingCourse(const std::vector<double>& target, const std::vector<double>& beatSec);

struct BassPlayed { double t, off; int key, velocity; };  // (a line's note)

// The pocket: what the director, the drummer and the bassist agree about who is ahead and who behind (the
// owner, 2026-11-29: the bassist early and the drummer behind: wide, elastic, surging without rushing; the
// drummer early and the bassist behind: urgent, driven; both early: a climax; both behind: a ballad's
// syrup). Their offsets B and D (ms, late positive) follow, beat by beat through the piece,
//     dB/dt = (T_B - B) / tau - kappa (B + D - 2 m),   dD/dt = (T_D - D) / tau - kappa (B + D - 2 m),
//     T_B = m - 0.35 s + F_B,   T_D = m + 0.65 s + F_D,
// tau four beats, kappa one over two beats (PJ_POCKET_TAU, PJ_POCKET_KAPPA): the second term is the
// tempo kept, the one behind when the other is early. A file's player who already leans (a median over
// 4 ms off the beat in the phrase, what both share taken off as the file's drift) keeps it: it enters as that player's offset, not added to, and the
// other answers. The drive u (-1 .. 1) is the director's: the tempo to come (165 a minute and 70 either
// way), the groove (grounded -0.6, a shout +0.5), the band's level (half) and its rise over the next four bars
// (half). The spread s = -12 u ms, m = +6 in a ballad (85 a minute down to 65), -6 at a climax
// (the spread halved). A straight passage, the end: together (the swing course's depth). PJ_POCKET scales
// all (1; 0: none).
//
// The freedom (the owner): the bassist's least (the spread's smaller share, at most 8 ms; 3 % of a beat), the
// drummer's more (12), the pianist's most (18).
//
// Interplay (the Evans trio: no hierarchy, the pulse implied): in a phrase without a lead where the
// bassist does not walk (fewer than seven beats in ten played, and off the beat) and the ride does not keep the
// time, i = 0 .. 1, each floats on its own: F = i 12 ms x its freedom (bass 0.5, drums 0.8, piano 1.2) x a slow
// random wander (Rng; tau a bar) x sin(pi form) over 4 bars: all meet on beat 1. One of the three, in
// turn, holds the reference (F = 0) each 4 bars. The spread s is (1 - i) of itself.
//
// The pianist has the most freedom of the three (a third offset P, the weakest tether to the other two's
// mean; a pianist who played the file in keeps his own times):
//     dP/dt = (T_P - P) / tau_P - kappa_P (P - (B + D) / 2).
// Comping (a horn, a voice or a guitar leads): early with the drive, -8 u, late (+) under a quiet band
// leaving the soloist air; tau_P 4 beats, kappa_P 0.4. Soloing (a line over C4, nobody else leading): behind,
// +12 ms at a phrase's start, coming up to the beat by its climax (the 4 bars' end) and ahead when it
// drives; tau_P 2, kappa_P 0.1; the left hand half as far. A hit with the band: locked, on the beat.
//
// The pianist as the bassist (the owner, 2026-11-29): in a phrase where no bassist plays and the left hand
// walks (a single low note, E3 or under, on seven beats in ten, or on 1 and 3), that line is the bass: B,
// its 8 ms, the feathered bass drum with it, and no interplay; the right hand stays the pianist's, free.
// (A pianist who played it in is not moved: the left hand's lean is the bassist's, and the drummer answers it.)
//
// The drummer's voices on D: the ride and the stick's hi-hat D; the foot on 2 and 4 on the beat or early
// (0.4 D, not late); the snare's comping 4 ms behind the ride, its accents and hits with the band on
// the beat or 2 ms ahead; the feathered bass drum with the bassist, its bombs (and their crash) 5 ahead;
// the toms' fills free: rushing to their middle when the band drives, dragging when not.
// The hi-hat's foot on 2 and 4 for a jazz drummer whose file has a ride and no hi-hat at all, in the bars the ride keeps (three strokes or more), not the
// last: 4 dB under the ride (9 with brushes, whose strokes have a softer attack); planRide then puts it ahead of the ride and with the groove and the band. PJ_HAT_FEET (1; 0: none).
struct AddedFoot { double t, beat; int velocity; };
std::vector<AddedFoot> planFeet(const std::vector<DrumPlanNote>& notes, const std::vector<DrumTempo>& tempo, double beatsPerBar);
// The drummer and the bassist outside jazz, where the file has them on the grid (a pop, rock, funk or soul backbeat, 4/4; a drum machine
// stays one). Sizes: research/pop_drums.md M.6. PJ_STRAIGHT (1) scales it, 0: as written.
//   - the bass drum: 1 +0.5 dB, 3 +0.3, an off-beat eighth -1, a sixteenth -1.5; the backbeat 0.5 dB SD, half of its power slow; both only for
//     a drum of three velocities at the most (nine tenths of its strokes). The whole kit 0.4 of the phrase's level, 1.5 dB at most, eased over the bar before a change;
//   - the time: a drift shared by the kit and the bass, 3 ms SD, a leaky integrator's of 5 s and one's of 20, none at each phrase's first
//     beat; a stroke's own chance 2 ms SD (a clap has its snare's). Three quarters of both from 150 a minute, less in a full phrase;
//   - the bass (PJ_BASS_AIR, 1): a note that would sound up to the snare on 2 and 4 (or 3, in half time), or at most half a beat past it, let go a
//     tenth of a beat before it (30 .. 60 ms), but in a quiet phrase, under 80 a minute, into a slur, or held for a bar.
struct StraightNote { double t, off; int key, velocity; bool bass; };
struct StraightMove { double dt = 0, off = 0; int velocity = 0; };  // (s, s: when it is let go, before dt)
std::vector<StraightMove> planStraight(const std::vector<StraightNote>& notes, const std::vector<DrumTempo>& tempo, const SongForm& form,
                                       const BandLevel& loud, std::string* summary);
struct PocketNote {
  double t;
  int key, velocity;
  enum Who { kOther, kDrum, kBass, kPiano, kLead } who;  // (kPiano: a pianist on the grid; kLead: a horn, a voice, a guitar)
  bool brush;  // (the brushes' kit: its swirl is a held sweep, left where it is)
  bool keys = false;   // (a piano's, on the grid (kPiano) or played in (kOther, not moved))
  bool dead = false;   // (a bass's dead note: with the ride, on D)
};
struct PocketPlan {
  std::vector<double> dt;   // s, a note's (kOther: 0)
  std::vector<double> bass; // s, the bassist's offset at each beat (the releases move with it)
  std::vector<double> piano; // s, the pianist's (the pedal moves with it)
  std::vector<double> ride, heard, drive, free;  // by beat: the ride's and the bass's offsets as heard (a kept lean too; s), the drive u, how free (0 together .. 1)
};
// The bassist's manner (the owner's notes on five bassists, 2026-11-29; Pocket.md 1.8), chosen for the piece:
//   - the front edge: 3 ms ahead (6 was "possibly too much front given how much we already compensate for bass"), every quarter whole (0.98 of its gap), 4 a little firmer (a medium swing);
//   - springy: 2 ms ahead, 4 another 3; 1 and 3 whole, 2 and 4 cut to 0.72 (quick);
//   - floating: none of its own (the interplay has it), short (0.8) (a trio without a walk);
//   - sculpting: with the drive, 6 ms ahead to 5 behind; whole, 0.9 on 2 and 4 (a piece of changing grooves);
//   - deep: 7 ms behind, all of it ringing (under 95 a minute).
// PJ_BASS_MANNER: 0 chosen (the default), 1 .. 5 that one, -1 none.
struct BassManner {
  enum Kind { kNone, kFront, kSpringy, kFloating, kSculpting, kDeep } kind = kNone;
  double lean = 0, four = 0, follow = 0;  // (ms: behind positive; on 4 more; with the drive)
  double front = 0, back = 0;             // (the lengths on 1 and 3, on 2 and 4: shares of the gap; 0: as written)
  double launch = 0;
  std::string why = "none";
};
BassManner chooseBassManner(const std::vector<PocketNote>& notes, const std::vector<DrumTempo>& tempo, double beatsPerBar,
                            const Grooves& grooves, bool latin);
PocketPlan planPocket(const std::vector<PocketNote>& notes, const std::vector<DrumTempo>& tempo, double beatsPerBar,
                      const Grooves& grooves, const std::vector<double>& depth, bool latin,
                      const BandLevel& loud, std::string* summary, const BassManner* manner = nullptr);

// The horns' and the voices' weight in swung eighths (the owner, 2026-11-29: "off-beats accented, downbeats
// ghosted"; Pocket.md 1.3: da-DAH, not DA-da): in a line of eighths (the neighbours under 0.8 of a beat and over 0.25
// away) the off-beat +1.5 dB and the downbeat -2.5 (PJ_LINE_WEIGHT scales). Kept as they are: a phrase's first
// and last note, its highest, a note of a beat or more, even runs, a straight passage. A line with
// accents of its own (its velocities spread over 8) has half, none where its off-beats are already over its downbeats.
// Returns the velocities, as many as `line`.
std::vector<int> planLineWeight(const std::vector<BassPlayed>& line, const std::vector<DrumTempo>& tempo, const std::vector<double>& depth,
                                int* accented, int* ghosted);

// What the bassist decides about the notes (the owner, 2026-11-29: "give director/bassist the ability to play muted
// notes or even leave out a note"; Pocket.md 1.3), by 8 bars of a walking line (six beats in ten played), at
// 90 .. 240 a minute, not in the last two bars:
//   - dead notes added on the beat's third partial (dum, ka-dum), on the string of the note before, whose pressure is let
//     go for it. The director fixes early in how many of the bars: 37 % (professional bassists' bars that are not four
//     plain quarters: FiloBass, Riley & Dixon 2023) x the tempo (0.85 under 110 a minute, 0.65 over 180) x the band's
//     activity (the busier the more; a piece's own, 0.75 .. 1.3), 15 .. 55 %; more in a shout, none in a grounded
//     phrase or where the file's bassist has three of his own (PJ_BASS_SKIPS scales; 0: none). One in such a bar, two in
//     three of ten; they come in clusters (an excitation dying away over four beats, as in the collection's files:
//     research/gm_compare/work/deadnotes); into 3 or 1 a little rather than into 2 or 4 (PJ_BASS_SKIP_13, 1.25; the owner's
//     notes have only those; the files show no preference of the beat, the harmony or what the others play in the slot).
//     At the instant of the ride's skip, about 35 % of the quarters' loudness (its pull PJ_BASS_DEAD_DEPTH, 0.8,
//     of the last note's). A loud one (in a shout one in three, else one in twelve) is a light thump of the hand on the
//     body (PJ_BASS_THUMPS scales how often, PJ_BASS_THUMP how hard, N a mm of the last pull);
//   - the file's own skip note, soft (6 velocity under the part's median) or short, played dead: the softest three
//     (PJ_BASS_OWNDEAD);
//   - a quarter on 2 or 4 muted before a shift of seven semitones or more, the hand on its way: one
//     (PJ_BASS_DEADS; only a part on the grid);
//   - a quarter on 2 or 4 left out, the line breathing: every other phrase, not next to a muted one, not in a shout
//     (PJ_BASS_OMIT; only a part on the grid: a bassist's own performance keeps its notes).
// `activity`: the rest of the band's notes a beat (the drums not). Each scales its share (1; 0: none).
struct BassChoice {
  enum Kind { kAdd, kThump, kDead, kOmit } kind;
  size_t note;   // (kAdd: the note it leads into; the others: the note itself), an index into `bass`
  double t;      // s (kAdd)
  int velocity;  // (kAdd)
};
std::vector<BassChoice> planBassChoices(const std::vector<BassPlayed>& bass, const std::vector<double>& ride, double activity, bool onGrid, const std::vector<DrumTempo>& tempo,
                                        double beatsPerBar, const Grooves& grooves, const std::vector<double>& depth,
                                        const std::vector<double>& strong, std::string* summary);  // (strong: the drummer's accents and fills, s, sorted: no quarter left out within half a beat of one)

// The snare's ghosts on the beat's middle partial, the chatter felt rather than heard (the owner, 2026-11-29: "add
// for drums: snare ghosts on the middle partial, unless the file has them"; Pocket.md 1.3). By 8 bars, where
// the file's drummer has fewer than two soft strokes there of his own and the ride or the hat keeps the time: eight
// in the pocket, four in a grounded phrase or a shout (PJ_SNARE_GHOSTS scales; 0: none), on beats 1 and 3
// rather, very soft (0.35 of the ride's velocity, 14 .. 30), 70 .. 220 a minute. None under a singer, on
// another snare stroke, under three onsets of the band, in a straight passage or the last two bars. `holes`: the beats the bassist left
// out: every other one is answered rather, the others stay open.
struct SnareGhost { double t; long beat; int velocity; };
std::vector<SnareGhost> planSnareGhosts(const std::vector<PocketNote>& notes, const std::vector<std::pair<double, double>>& sung,
                                        const std::vector<DrumTempo>& tempo, double beatsPerBar, const Grooves& grooves,
                                        const std::vector<double>& depth, const std::vector<long>& holes, std::string* summary);

// The set-ups: a big band's drummer leads into the brass's loud figures and lands under them. A figure: the horns' loud onsets
// (`HornNote::loud`) less than a beat apart, after two beats or more in which no horn or other lead plays (never under a soloist); one in
// four bars at most, and only where the file's drummer has no snare, tom or off-beat bass drum in the 1.5 beats before it (one who fills has
// done it). A figure on the beat: two or three snare strokes in the beat before, on the swung triplet, growing by 9 of velocity a
// stroke; one off the beat: a single stroke, the snare's or the bass drum's, on the beat before it. Under its first and last onsets the bass drum, 15 under
// the brass; where the file has a bass drum or a snare within 40 ms of one, that 2.5 dB up instead (velocity 0: raise what is there).
// PJ_SETUPS: the share of the figures (1; 0: as written).
// A tom fill typed at one velocity (its strokes within 6) is shaped: it grows by 5 dB into what follows, or falls by 4 where the band is
// softer there, the beats a little over the strokes between. A fill: three strokes or more on toms and snare, two of them on toms, half a
// beat apart at the most, no longer than a bar and ending within a beat of a bar line; not where toms are the groove (a third of the bars
// or more). Returns dB by note, 0 where nothing is changed. PJ_FILL_SHAPE: how much (1; 0: as typed).
std::vector<double> planFills(const std::vector<DrumPlanNote>& drums, const std::vector<DrumTempo>& tempo, const SongForm& form, const BandLevel& loud,
                           std::string* summary);
struct HornNote { double t, off; int velocity; bool loud; };  // (the horns' and the other leads', by time)
struct SetupStroke { double t, beat; int key, velocity; };
std::vector<SetupStroke> planSetups(const std::vector<HornNote>& horns, const std::vector<DrumPlanNote>& drums, const std::vector<DrumTempo>& tempo,
                                    double beatsPerBar, const std::vector<double>& depth, std::string* summary);

// The arcs of a decoration (a run, a tremolo): how its notes are spread over its time, the start and the goal kept (the owner, 2026-11-29:
// "other arcs are possible and interesting, not just exponential slow down -- depends on intent and context set by the director";
// Microtiming.md 3.2). The gaps, n of them, summing to 1; `by` scales the departure from even (1: as given):
//   'e' slowing (quick at first, exponentially slower into the goal: an arrival, a relaxing);
//   'q' quickening (into a landing: a pickup, a driving band);
//   'a' the arch (slow, quick, slow: a bloom, a ballad);
//   'v' the hesitation (quick, held back in the middle, quick: a question);
//   'b' broadening (even, then the last third slowing: a goal sung out);
//   'w' feathered (every gap its own: a wash, nothing to count);
//   'r' the rumble (anchored, then rushing a little);
//   '=' even (motoric, brilliant).
enum class Intent { kArrive, kDrive, kBloom, kAsk, kSing, kFloat, kWeigh, kPlain };
char arcFor(Intent intent);
std::vector<double> arcGaps(char kind, size_t n, double by, Rng& rng);
// What the director's reading says there: all 0 .. 1 but `rise` (-1 .. 1).
struct ArcContext {
  bool low = false, high = false, quiet = false, ballad = false, romantic = false;
  bool lands = false;       // (a louder onset on a beat right after it)
  bool held = false;        // (its goal held, or air after it)
  bool up = true;           // (a run's direction)
  double beats = 1;         // (how long)
  double bpm = 120, rise = 0, drive = 0;  // (the level to come; the groove: a shout 1, the pocket 0.5, grounded 0)
};
Intent readIntent(const ArcContext& c, Rng& rng);

// A pianist's tremolos (octave, chord, shimmer, flutter; the owner's notes, 2026-11-29): two keys, or two halves of a
// chord, three semitones apart or more, alternating six times or more, even (within a quarter) and quick (110 ms or under); each by an
// arc chosen from its place. The moved times and velocities of their notes. The arch's chord first and a wait, away by 7 dB; the rumble's
// first note 3 ms behind and heavier; a quickening's top note longer than its rebound (60 : 40).
struct Tremolo { char kind; std::vector<size_t> note; std::vector<double> t, off; std::vector<int> velocity; };
struct DirectorSays { bool ballad = false, romantic = false; const Grooves* grooves = nullptr; double beatsPerBar = 4; };
std::vector<Tremolo> planTremolos(const std::vector<BassPlayed>& piano, const std::vector<DrumTempo>& tempo, const DirectorSays& says, std::string* summary);

// A pianist's parallel movements (planing: one shape slid, quartal, rootless or block) and the way out of them (the owner's notes,
// 2026-11-29; Pocket.md 1.10). Three chords or more of three notes or more, each voice moving the same way by the same step, or by
// one of the scale's (a semitone apart at most), within two beats. Without the dominant's pull, the timing carries it:
//   the float: behind the later of the ride and the bass by `float` (8 ms at 150 a minute; PJ_PARALLEL_FLOAT), coming in over
//     two chords, half in a shout; the top voice a little over, the inner ones softer and 0.3-0.8 ms after;
//   the snap, by what follows: 'p' an anticipation (the and of 2 or 4) 6 ms ahead and firmer; 'o' a top note in common held over, the
//     inner voices on the beat; 'd' a diminished chord light and 5 ms late, then its target 5 ms ahead and firmer; 't' a single
//     line, quickening a little into a beat 1 dead on time; 'c' any other, on the beat, a little firmer.
// Where the rhythm then simplifies (a landing left alone for 0.9 of a beat or more, and longer than the planing's own step) a small
// decoration bridges into the space, the landing itself dead centre (PJ_PARALLEL_ORNAMENT, how often; 0.65):
//   'C' the whole voicing crushed from a half step off, early and light; 'T' the chord on time, then a flicker or a turn of its top voice, a
//   little behind; 'E' two quick single notes about the top, leaning forward, the planing dropped for them; 'R' rolled from the bottom,
//   the top on the beat. On 1 or 3 the landing is firm; on a weak or an off-beat all of it tapers. The pedal is cleared as it lands.
// Sometimes the decoration is itself the point (a slow piece, a grounded phrase, a planing that grew: PJ_PARALLEL_EMPHASIS, 1): heavy,
// a little late, then a soft landing, the left hand under it lighter for two beats:
//   'W' the voicing a half step above on the beat, for about an eighth, pedalled, then the target at 0.6 of it; 'M' a measured trill of the
//   top voice, swelling and slowing into it; 'S' a wide chord swept up late, quickening, its top singing; 'G' a dominant's minor third smeared
//   into its major one.
// The Coltrane cycle (the bass's roots by half bars up a minor third and a fourth in turn, four moves or more; not a parallel movement)
// is the opposite: each key is a deadline. Its pianist by what the file plays: linear (the off-beat chords 4 ms ahead, short and dry, the
// tonics a little firmer, only the enclosure) or modal (three chords in ten stacked in fourths: 7 ms behind, the left hand's fifths and octaves
// heavier; crushes, sweeps and trills). The modal one leans to those decorations elsewhere too, the linear one to turns and enclosures.
// The same voicing struck again and again (a vamp: four hits or more, each within a bar and a quarter; PJ_REPEAT 1): by the bars of a four-bar
// loop (by the hits where it is shorter) the first dead centre, then 5 ms behind, its inner voices softer, the last 5 ms ahead and firmer;
// and decorated more as it goes, once a bar at most (PJ_REPEAT_ORNAMENT 0.5): plain; a crush from a half step under; the voicing slid
// up a step of the scale and back; rolled up into its top. Not all of them every time round.
// Not a texture (two thirds of the chords or more); together at most 22 ms behind.
struct ParallelPlan {
  struct Move { size_t note; double dt; int velocity; double off; };  // (off: the new release, s; < 0: with the note)
  struct Grace { size_t of; double t, off; int key, velocity; };      // (an added note: a slip's, a decoration's)
  std::vector<Move> moves;
  std::vector<Grace> graces;
  std::vector<std::pair<double, double>> bloom;  // (the pedal pressed for a decoration, from and to, s)
  std::vector<double> clear;  // (when the pedal is lifted clean, s: a landing held by its keys)
};
ParallelPlan planParallels(const std::vector<BassPlayed>& piano, const std::vector<BassPlayed>& bassLine, const std::vector<DrumTempo>& tempo, double beatsPerBar, bool ballad,
                           const Grooves& grooves, const std::vector<double>& ride, const std::vector<double>& bass,
                           const std::vector<double>& own, std::string* summary);

// The pianist's soft pedal (research/una_corda.md; PJ_UNACORDA 1; 0: none). The director's word for it is the mute (con sordino: the
// thin, quiet or echoing phrases of a slow piece): the strings answer with theirs, the pianist with the pedal (`veils`, in
// beats). Where the director says nothing (a file with its own performance) the pianist decides, in jazz (`own`), from what
// is heard, by the veil w (0 .. 1), dw/dt = (T - w) / 4 beats,
//     T = 0.15 + 0.5 quiet + 0.3 slow + 0.4 behind a soft lead + 0.25 the tune come again - 0.5 the rise to come - 0.4 busy,
// the rise over the next four bars: the pedal is let go before a build, not after it. Pressed over 0.6 (full
// where slow and alone, else half), let go under 0.35; only where the right hand rests or at a bar's start, four
// bars at least between. A phrase played loud keeps it up whatever the director says.
struct SoftPedal { double t, depth; };
struct Veil { double from, to, depth; };  // (beats)
std::vector<SoftPedal> planSoftPedal(const std::vector<BassPlayed>& piano, const std::vector<BassPlayed>& lead, const std::vector<Veil>& veils,
                                     bool own, const std::vector<DrumTempo>& tempo, double beatsPerBar, std::string* summary);
// The pianist's breath (Pocket.md 1.7; PJ_PIANO_BREATH, 0: none, till it is heard): in before a phrase of the right hand, deeper before a
// long one, and out after it where there is a rest.
struct Breath { double t; bool in; double secs, strength; };
std::vector<Breath> planBreath(const std::vector<BassPlayed>& piano, std::string* summary);

// The pianist's foot (Pocket.md 1.5; the owner's notes, 2026-11-29), on 2 and 4 (of four). It is kept up or not at all: sections of
// 16 bars or more, 40 % of the piece's bars together at least (PJ_FOOT_SHARE), else none; none in rubato (a phrase's notes
// off the file's beats), the first and last eight bars, a ballad (under 85 a minute), over 300, under the soft pedal. The phrases with the most
// reason first (the level, the attacks, the tempo), no more than make the 40 %. One foot a section: energetic, as Monk the right
// foot rocking, the ball on 1 and 3, the heel on 2 and 4 (2 .. 6 ms behind), where the damper pedal leaves it free three beats in
// four; else the left's heel dropped, or the toes (gentle, quick, 3 ms early); over 220 the toes, over 270 once a bar on 4. 4 a little over 2. It
// leans as the hands, or the bass, lean; firmer where the left hand's chord answers on the off-beat. PJ_FOOT_STAMP 1: the flat stamp.
struct FootStroke { double t; int kind; double strength; };  // (kinds: PianoModel::foot)
// Who else plays: alone; with a bass and no drummer (the foot has the drummer's part: it holds back less, its beat is the
// bass's, and it rocks sometimes); in a trio (the toes only: where the brushes' swoosh is on, `swoosh` (s), which the tap blends
// into (the owner): more reason, the hi-hat no hindrance; without it less, and only where the hi-hat does not play 2 and 4).
enum class FootBand { kSolo, kDuo, kTrio };
std::vector<FootStroke> planFoot(const std::vector<BassPlayed>& piano, const std::vector<BassPlayed>& bass, const std::vector<double>& hats,
                                 const std::vector<std::pair<double, double>>& swoosh, FootBand band, const std::vector<std::pair<double, bool>>& softPedal,
                                 const std::vector<std::pair<double, bool>>& damper, const std::vector<DrumTempo>& tempo, double beatsPerBar, std::string* summary);

// Where the band's beat really is: a trio that played its file in drifts from the file's clock together. From the strokes that keep the time
// (`who` 0 the ride, 1 the foot, 2 the bass, 3 the bass drum), each with its weight, followed beat by beat and then smoothed (a bell of
// 2.5 beats), each player's own place against the ride taken off: s, by the beat, how late it is against the tempo map. Empty: no
// telling (under 32 strokes).
struct BandStroke { double t; int who; double weight; };
struct BandBeat {
  std::vector<double> off;      // s, by the beat
  double place[4] = {0, 0, 0, 0};  // s, a player's own place after it (the ride's 0)
  double at(double beat) const {
    if (off.empty() || !std::isfinite(beat)) return 0;
    const double q = std::clamp(beat, 0.0, double(off.size() - 1));
    const size_t k = std::min(off.size() - 1, size_t(q)), k1 = std::min(k + 1, off.size() - 1);
    return off[k] + (q - k) * (off[k1] - off[k]);
  }
};
BandBeat bandBeat(const std::vector<BandStroke>& strokes, const std::vector<DrumTempo>& tempo);

// The ride's repeated figure r---r-r- (a stroke, one half its length on, the skip before the next; the owner, 2026-11-30: "if there is a
// repeating ride pattern of r---r-r- then this pattern must match the swoosh pattern"): found in the ride's strokes (`beats`, against the band's beat),
// its length two beats, or one or four, on any beat. Where three of five in a row are just it (nothing else between its strokes, the skip from 0.7 to 0.94
// of its length); a figure or two varied among them belong to it. The skip where the drummer plays it.
struct RideFigure { double b0, b1, len, phase, skip; };
std::vector<RideFigure> planRidePatterns(std::vector<double> beats, double beatsPerBar);

struct RideStroke {
  int velocity = 0;
  double dt = 0;      // s, the time moved
  bool drop = false;  // not played
};

// A ride played in is made straight (the owner, 2026-11-30: "the ride must be straight and follow more precisely the advice on jazz
// drumming"; PJ_RIDE_STRAIGHT 0.85, how far; 0: as played): each stroke to its place on the band's beat (`band`), the beats on it, the skips at
// the tempo's swing (0.6; 0.4 the drummer's own; straight eighths where the ride's are), a middle partial at a third, a flam under 40 ms one stroke (a ride and its bell are one hand's: the stronger), the foot
// 10 ms ahead of it on 2 and 4; and its levels to the plan's (2 and 4 over 1 and 3, the skip under), a third of its own left, its accents more.
// Left as played: eight bars whose strokes lie over 60 ms off any beat.
// For every drum-channel note on the ride (51, 59, 53) and the hi-hat (42, 44, 46) among `notes`, in
// their order: how it is played. `notes`: the song's note-ons in time order; `beatsPerBar`: the
// meter's quarters; `quantized`: the drums lie on a grid (their time may be loosened);
// `grooves`: a phrase's (8 bars') groove (planGrooves; empty: the pocket); `summary`: what the
// drummer read and chose.
std::vector<RideStroke> planRide(const std::vector<DrumPlanNote>& notes, const std::vector<DrumTempo>& tempo,
                                 double beatsPerBar, bool quantized, const Grooves& grooves,
                                 std::string* summary, const BandLevel& loud, const BandBeat* band = nullptr);

}  // namespace pajupilli
