// The instruments. The winds: the flute family (resized concert flutes, src/flute.cc) and those described by a Design
// (src/designs.cc): a bore profile, tone holes, fingerings and an excitation (a jet from a duct or the lips, or a reed).
// The rest (strings, drums, keyboards, circuits, voices) by name alone: their models are their own files'
// (Voice::makeModel chooses). And what -play asks of any of them: levels, velocities, how early they start.
#pragma once

#include <string>

namespace pajupilli {

// How the air column is set into motion.
enum class Kind {
  kFlute,     // transverse flute: the lips form the jet across an embouchure hole
  kDuct,      // a duct (windway) forms the jet: recorder, ocarina
  kEndBlown,  // the lips blow across the rim of the open top: shakuhachi, pan flute
  kReed,      // a single reed on a mouthpiece: clarinet, saxophones
  kDoubleReed, // a double reed: oboe, bassoon, duduk, shawm
  kLip,        // the lips buzzing in a cup mouthpiece: horn (src/brass.cc)
  kCircuit,    // an analog circuit: the synth leads (src/lead.cc)
  kString,     // a model of its own with one voice for all its keys, chosen by name: strings first (src/bass.cc), and pianos,
               // organs, drums, choirs, sections, effects
  kModal       // modes of strings, tines, bells, heads: the ethnic and percussive families (src/modal.cc)
};

struct NoteInfo {
  const char* holes;  // exact length nHoles (Boehm flute: +1 optional 17th B-foot C hole on C4..C7), 'o' open, 'x' closed, 'h' half-holed, '1'..'9' tenths open
                      // (a brass's, Horn::setHoles: a slide's position first, '1'..'7', or 'A'..'G' with the trigger's loop in; then a
                      // letter a valve, 'x' pressed; then "+12" or "-5", mm of tube more or less)
  int harmonic;       // which resonance of the fingering sounds (1..9 woodwinds; 1..16 brass). Where a fingering is shaded or vented its
                      // resonances do not count off so plainly, and the top rows' numbers are the register's: the player reads
                      // them only for the first or a higher one, and whether one note's is higher than another's
  // An instrument's own note (the shakuhachi's open fingerings and their
  // overblown octaves): played with the lips at rest and the breath as it
  // comes, at the pitch the bore gives, not lipped to equal temperament.
  bool natural = false;
};

// A point of the bore profile: x from the top of the air column (the cork face,
// the reed tip or the top of a pipe), diameter, both in mm. Linear in between.
struct BorePoint { double x, d; };

enum HoleFlags {
  kFingerHole = 1,      // covered by a finger (no pad); 'h' leaves a quarter of it open
  kNormallyClosed = 2,  // a key that a spring holds closed (opened by a finger)
  kPerforated = 4,      // a French (open-hole) key
};

// A tone hole: x of its centre (mm from the top), diameter, chimney height
// (wall), the pad's opening and its cup diameter (mm; a finger hole: how far
// the finger lifts, and the finger's width).
struct HoleDef { double x, d, t, padH, cup; int flags; };

// A pipe of a pan flute: its sounding note, length (mm, top to the stopper) and bore.
// One pipe per note (a pan flute), or a bottle: a neck (length, diameter; 0:
// none) over the body; len from the top to the closed end (mm).
struct PipeDef { int midi; double len, d, neck = 0, neckD = 0; };

// (ReedParams, JetParams and LipParams are filled by position, src/designs.cc and src/brass.cc: a new field goes at the end, with
// a default, never between two; checkDesignRanges holds each of a reed's and a jet's to what it may be.)
// A reed: Bernoulli flow through the slit, the reed a damped mass-spring.
struct ReedParams {
  double width;   // slit width (m)
  double h0;      // rest opening with the lips at mezzo-forte (m)
  double k;       // stiffness per area (Pa/m): closing pressure = k h0
  double fr, qr;  // resonance (Hz) and damping (1 / Q) with the lips on it
  double sr;      // area the reed sweeps (m^2): flow from its motion
  double psi;     // double reed: head loss in the reed's duct, in units of its
  double sd;      //   area sd (m^2) (0: a single reed). (psi is 0 in every design: the duct's loss is off, PJ_REEDPSI
                  //   tries it, and sd then only marks the double reeds)
  double press;   // mezzo-forte mouth pressure at the lowest note (Pa)
  double pressHi; // ... at the top of the range (Pa)
  double vib;     // vibrato: from the breath (oboe, bassoon), or the jaw (sax): 0..1; -1: played straight (the
                  // clarinets, the bagpipe: no vibrato unless the file's wheel asks, then the jaw's whole, reedplayer.cc)
  // How the reed closes on the lay: where the blades begin to meet (share of
  // the closure; 1: at the tip only, the opening's width unchanged until
  // shut), and the blades' contact stiffness there (x the reed's; 0: the hard
  // stop alone). Meeting gradually, the flow is not cut at once: fewer high
  // harmonics (a dark, soft-reed sound).
  double meetAt = 1, contact = 0;
  // The top notes: the player relaxes the jaw and takes less reed (the lips
  // rolled out): less lip on the blades, their damping x roll at the top
  // note, from x1 a whole tone below.
  double roll = 1;
  // A skilled player's start: as the tongue leaves the reed, the air column
  // is already set ringing at the note (m^3/s, the peak of a few cycles of
  // flow at its pitch into the mouthpiece; 0: none). The note then speaks in
  // its register at once, not after the reed has found it.
  double prime = 0;
  // The ear: how long into a note the player listens before tuning it with
  // the lips (s). A reed's attack starts flat of the note and settles within
  // ~0.1 s by itself; lips that chase it from the first periods tighten past
  // the note's state into its octave.
  double earStart = 0;
  // The breath vibrato's depth, x the director's (an oboist's is narrow: the pressure's pulse moves
  // the double reed's overtones, a shimmer; 1: as any wind's).
  double vibScale = 1;
  // The note the breath line reaches pressHi at (0: the compass's top). Kept where the compass grew past it
  // (2026-12-11: the bassoon's tenor notes, the alto's palm E6), so that the notes below keep their breath
  // and their calibration: with the line stretched to G#4 the bassoon's E4 learned other lips and fell an octave
  // in a piece.
  int pressTop = 0;
  // The first written note the player voices (the mouth tuned to it, src/reedplayer.cc; 0: none): the top notes
  // built past the old compass, whose fingerings' first resonance is the stronger.
  int voiceFrom = 0;
  // The voiced notes' mouth resonance's Q (0: PJ_REED_VOICEQ's): the soprano's, sharper.
  double voiceQ = 0;
  // The breath's noise into the voiced resonance scaled by (the vowels' Q / its Q) to this power (-1: PJ_REED_VOICEHISS's,
  // 1; src/reed.cc). The soprano's 0, driven whole: scaled, its D#6 and E6 found softer lips and fell an octave in 6
  // and 9 of 28 ways (re-tongued, slurred into); whole, 1 each.
  double voiceHiss = -1;
  // The player's mouth behind the reed, x the usual volume: a small instrument's player holds the tongue higher. The
  // E flat clarinet's 0.56, as its bore's area to the B flat's: with the usual mouth ten of its top twelve notes did not speak.
  double mouth = 1;
  // The voiced notes' softest breath, a share of the dynamics (0: the family's, PJ_REED_VOICEFLOOR, PJ_CLAR_VOICEFLOOR;
  // ReedPlayer::voicedLo). The E flat clarinet's 0.85: at the family's 0.6 its written E6 and F#6 fell to a third of the note.
  double voiceFloor = 0;
};

// A duct or the lips at an open end: the jet and the window it crosses.
struct JetParams {
  double h;        // jet thickness at the exit (m): windway height (duct)
  double width;    // jet width (m)
  double w;        // exit to edge (m): window length (duct), nominal (lips)
  double window;   // window (or uncovered rim) width along the edge (m)
  double chimney;  // window's depth (m)
  double channel;  // windway length (jet inertia, m)
  double y0;       // edge offset (m)
  double press;    // mezzo-forte pressure at the lowest note (Pa) ...
  double pressHi;  // ... and at the top (Pa)
};

// A valve (brass): where it sits on the bore (mm from the lips), the length
// its loop adds when pressed (mm), the loop's bore (mm), and how many
// semitones it lowers (for the fingering tables).
struct ValveDef { double x, len, d; int semis; };

// The lips in a cup mouthpiece (Elliott & Bowsher 1982; research/horns.md):
// an outward-striking valve, h'' + (wl / Q) h' + wl^2 (h - H) = (pm - p) / mu,
// the player tuning its resonance fl to each note (a little below the
// partial: the note sounds above it); H = hk / fl; Bernoulli flow through the
// opening w h, plus the swept flow sr dh/dt.
struct LipParams {
  double cup;      // cup volume (m^3), lumped at the lips
  double mu;       // lip mass per area (kg/m^2)
  double q;        // the lip resonance's Q
  double width;    // lip opening width (m)
  double hk;       // rest opening H = hk / fl (m Hz)
  double sr;       // area the lips sweep (m^2)
  double k;        // mezzo-forte mouth pressure per Hz of the note (Pa/Hz) ...
  double pressLo;  // ... but no less than this (Pa) ...
  double pressHi;  // ... nor more (Pa)
  double fl;       // lip resonance / the note's frequency, before calibration
  // The second, inward-striking mode (Cullen et al. 2000, Newton et al. 2008:
  // human lips show both): its resonance / fl, its Q, its share of the opening.
  // It pulls the pitch down towards the bore's resonance (one outward mode
  // alone plays 50..200 cents sharp of it) and lets the upper register speak.
  double r2, q2, a2;
  const ValveDef* valves;
  int nValves;
  // A trombone's slide: the tubes between slideX0 and slideX1 (mm from the
  // lips, cylindrical) lengthen by slide[k] mm of tube in position k + 1 (the
  // notes' patterns then start with the position, '1'..'7', the trigger
  // valves after it).
  const double* slide = nullptr;
  double slideX0 = 0, slideX1 = 0;
  // Brassiness (research/horns.md 6.2, N1): the steepening of the outgoing
  // wave over this length (m) of the narrow bore, read at x (mm from the lips).
  double nlLen = 0, nlX = 0;
  // A trumpet's 3rd-valve slide, kicked out for 1+3 and 1+2+3 (mm of tube
  // added to valve 3's loop): those combinations are sharp otherwise.
  double ring13 = 0, ring123 = 0;
  // Louder, the player presses the lips together (and the mouthpiece on
  // them): the rest opening x e^(-dynH (dyn - 0.5)), so they still shut each
  // cycle under the higher breath (the brassy, loud buzz).
  double dynH = 0;
  // The breath from pp to ff: x e^(dynP (dyn - 0.5)) (0: the player's own, 1.2).
  double dynP = 0;
  // The low register's lips (Elliott & Bowsher 1982, Yoshikawa 1995: more and heavier lip in the cup
  // for a low note): below the note frequency lowHz the lips' mass per area x (lowHz / f)^lowMu, their
  // width (and the area they sweep) x (lowHz / f)^lowW, and the breath x (lowHz / f)^lowP, so that
  // the low notes are blown with lips that take the breath (0: none). nlLoops: a pressed valve's loop
  // before the brassiness's read point is more narrow bore for the wave to steepen in, as the slide is.
  double lowHz = 0, lowMu = 0, lowW = 0, lowP = 0;
  bool nlLoops = false;
};

struct Design {
  const BorePoint* bore;
  int nBore;
  const HoleDef* holes;
  int nHoles;
  const NoteInfo* notes;  // written lo..hi
  double excite;          // the window centre or the reed, mm from the top. A reed's and a duct's: half a cell of the model's line at
                          // the rate the instrument was made at, c / (2 fs), where the exciter couples (a scaled size's its parent's
                          // x its factor, whatever its rate): not a measure of the instrument. The Baroque flute's is one.
  double end;             // the open (or stopped) end, mm from the top
  bool closedEnd;         // stopped pipe / vessel
  const PipeDef* pipes;   // a pan flute: one pipe per note (holes unused)
  int nPipes;
  ReedParams reed;
  JetParams jet;
  const LipParams* lip = nullptr;  // brass: the lips and valves (the notes'
                                   // patterns are valves, 'x' pressed; harmonic:
                                   // the partial)
  const NoteInfo* alt = nullptr;   // an alternate fingering per note (holes
                                   // nullptr: none); the calibration chooses
  double holeNl = 0;               // the side holes' nonlinear loss, x Dalmont's per end
                                   // (0: the common 2, src/tube.cc)
};

// A member of the flute family: the concert flute resized. Along the bore
// everything scales with the pitch (`scale`); bore, holes and pads with the
// real instrument's bore (`bore`); the embouchure hole, the lips and the jet
// with about sqrt(scale) (`emb`). The model runs at 48 kHz / scale so the
// air column keeps its 96 cells; Voice resamples to 48 kHz.
// Other instruments: `design` gives the geometry; scale and emb size the player.
struct Instrument {
  const char* name;
  int transpose;     // sounding minus written pitch (semitones)
  int lo, hi;        // written range (MIDI); the fingerings are the flute's
  double scale;      // lengths along the bore, vs the concert flute
  double bore;       // bore, tone hole and pad diameters
  double emb;        // embouchure hole, lip opening, jet
  double fs;         // the model's sample rate (Hz)
  double foot;       // embouchure centre to the open end, concert-flute mm
  bool dFoot;        // no C and C# keys (holes 15, 16)
  bool bFoot;        // a B foot: a C hole (17) and the tube on to B3
  double head;       // head shortened by (mm, own size): keeps the scale with
                     // an embouchure hole relatively smaller (alto, bass) or
                     // bigger (piccolo) than the flute's
  double gain;       // on the model's output, to bring it to the instrument's level as if miked:
                     // the bass flute's model is the quietest and takes the most (x3), the
                     // piccolo's the loudest (x0.7); not the instruments' own loudness
  Kind kind = Kind::kFlute;
  const Design* design = nullptr;
  const char* family = "flute";  // the ensemble's label ("flute 2", "sax 1")
  // Below lo, down to droneLo: drones, not the melody (a bagpipe's drones,
  // tuned each to its one pitch under the chanter's range); -1: none (a
  // note below lo is folded up by octaves).
  int droneLo = -1;
  // The breath's noise (a flute's: the jet's turbulence and the hiss at its edge), x this: 1 as
  // the model makes it; the Baroque flute's narrow jet and small hole, 0.5 (-6 dB).
  double noise = 1;
  // A brass section's seat (brasssect.cc): its lips as at HEAD whatever PJ_BRASS_STEADY says
  // (lipcontact.h, plainLips): the section's stabs and balance were tuned on them.
  bool plainLips = false;
  bool reed() const { return kind == Kind::kReed || kind == Kind::kDoubleReed; }
  bool lip() const { return kind == Kind::kLip; }
  bool circuit() const { return kind == Kind::kCircuit; }
  bool plucked() const { return kind == Kind::kString; }
  bool modal() const { return kind == Kind::kModal; }
  // One voice takes every key (its player gives the keys to its strings,
  // tines or bars); nothing to calibrate (tuned by their lengths).
  bool oneVoice() const { return plucked() || modal(); }
};

// Silent until its part's first key (src/ensemble.h keyed_, -seq likewise): a synthesizer's circuits
// (their oscillators' bleed, the mains hum) and a tonewheel organ (its wheels' leak through the
// closed contacts, its hum) are heard from the first key on, not over a piece's silent start.
// weaknesses.md 2.7. PJ_SYNTH_PREKEY=1: from the start, as before; PJ_ORGAN_PREKEY=1 the organs alone.
bool silentBeforeKey(const Instrument& in);

// By name; nullptr if unknown.
const Instrument* findInstrument(const std::string& name);
// The name whose measured rows (levels, velocity and key curves, slurs) an instrument takes: its own; another's of the same
// construction under another name (the fiddle the violin's); or, until its own are measured, a near one's of another bore
// (the rotary C trumpet the trumpet's, the F tuba the tuba's), for which those rows were never measured. Not its
// fingerings, which go by its design.
const char* calibName(const char* inst);
// The same instrument for a brass section's seat: plainLips set (one copy each, kept for the run).
const Instrument& plainLips(const Instrument& inst);
double levelTrim(const Instrument& inst);  // the factor that brings it to the common loudness
double gmLevelDb(const char* inst);       // -play: its GM program's level against the piano, over that (dB)
// (-play) A MIDI file's velocity as loudness: the gain (dB, 0 at velocity 90,
// where the levels are trimmed, but the saxes', the English horn's, the clarinet's and the bassoon's rows, 0.6 to 2.4 dB
// under it there: velgain_data.h) that puts this instrument's own response to
// velocity on General MIDI's curve (tools/velcurve.py).
// key: the note's (-1: none), for its place on the keyboard: gmKeyDb's is added. Not given whole: the two together
// are held at +6 dB; the GM synth basses 1 and 2, lead-square and lead-saw get 0.35 of the velocity's (the rest is
// their filter's); a bagpipe's is its velocity 100's, whatever the key's (PJ_BAGPIPE_FLAT_VEL).
double velocityGainDb(const Instrument& inst, int velocity, int key = -1);
// The same for a player of the brass section: the velocity's row is the seat's own instrument's as the section blows it
// ("NAME+seat"), the key's the section's.
double seatVelocityGainDb(const Instrument& seat, const Instrument& section, int velocity, int key = -1);
int velocityByDb(int velocity, double db);  // (the velocity db louder on General MIDI's curve, 1..127)
// (-play) What the player asks of a key against the instrument's others (dB, src/gmkeys_data.h, whose header tells the
// kinds of rows: the SoundFonts' shape, a correction of the model toward it, a piano's evening). Edited by hand: do
// not emit it again over the file. PJ_NOGMKEYS=1: none.
double gmKeyDb(const Instrument& inst, int key);
// Whether that is a gain on the voice (a voice a note: winds, synths; a
// one-line bowed string) or, for one voice sounding every key (a piano's,
// a pluck's), a velocity remapped to the stroke that sounds that loud.
bool velocityAsGain(const Instrument& inst);
// (-play) How long before its note an instrument's player wants the note
// (s): the maracas' woosh from the chest before the slap that falls on the
// note, the orchestra hit's run-up, and whatever else instruments.cc's noteLead
// gives a lead (the bowed strings' and their sections' timed pizzicato under
// PJ_PIZZ_FILE, the fretless and slap basses, the brass section, the tambourine,
// the harp: each by its own knob, told there). A file player that sends such notes that much early sets
// setNoteLeadsApplied(true) (ScopedNoteLeads; one for the whole process, its scopes not to overlap between threads); the player then lands its sound that much after
// the note it gets. The same answer live, when nothing comes early: ask noteLeadsApplied() too.
double noteLead(const Instrument& inst);
bool noteLeadsApplied();
void setNoteLeadsApplied(bool on);
struct ScopedNoteLeads {
  bool prev;
  explicit ScopedNoteLeads(bool on) : prev(noteLeadsApplied()) { setNoteLeadsApplied(on); }
  ~ScopedNoteLeads() { setNoteLeadsApplied(prev); }
  ScopedNoteLeads(const ScopedNoteLeads&) = delete;
  ScopedNoteLeads& operator=(const ScopedNoteLeads&) = delete;
};
// (-play) A bowed key let go quickly is a short stroke, a staccato or a spiccato, as a file means it
// (General MIDI has its own pizzicato, program 46, and the switch, CC 80: Performer::setPizzicato).
// PJ_PIZZ_FILE=1: a file's short keys plucked, every key PJ_PIZZ_MS late for it, as before 2026-12-03.
bool fileBowsShortKeys();
// The same live (-live, -seq, -note, -scale): every key acted on at once, a short key a short stroke,
// since 2026-12-05. PJ_PIZZ_LIVE=1: the violin's, the viola's, the cello's and the string sections'
// players pluck a key let go within PJ_PIZZ_MS (100 ms) and wait that long on every key and release
// for it, as before.
bool liveBowsShortKeys();
// Which of the two holds now (noteLeadsApplied: a file's).
bool bowsShortKeys();
// (-play) How long before its note an instrument's player plays key at velocity, its sound early too
// (s), so that it is heard on the beat: the basses (each its own equation: a double bassist 33 .. 19 ms,
// an electric one 8 .. 0, with a pick 13 .. 0; the bass drums 6) and the pianos (not the electric grand: E1 26 ms at the softest, a half at 64, a
// quarter at 127, halving an octave). Unlike noteLead, nothing waits it out.
double noteAhead(const Instrument& inst, int key, int velocity);
// (of which the finger's pull before it lets the string go (s): a plucked double bass's 15 ms)
double notePull(const Instrument& inst);
// A solo brass player's start ahead of the beat (s), by its own speaking time: the key to its sound within
// 10 dB of its held level, as the brass section's seats start (src/brasssect.cc speakTime). 0 for others.
double brassSpeakAhead(const Instrument& inst, int key, int velocity);
// A violinist's, a violist's or a cellist's start ahead of the beat (s; a fiddler's as the violinist's), by its own speaking time
// (tools/bowahead.py: the key to its sound within 10 dB of its held level, as -play plays it): the violin 10 .. 27 ms, the viola
// 12 .. 25 ms, the cello 14 .. 25 ms loud and 45 .. 62 ms soft (the table's own least and most). The file player takes it whole after a rest, a share of it on a
// new stroke straight out of the last note, none on a slur (src/midifile.cc). PJ_BOW_AHEAD scales it (1; 0: none, as before
// 2026-12-09). 0 for others (the contrabass's is its noteAhead).
double bowSpeakAhead(const Instrument& inst, int key, int velocity);
// (-play) A slow-speaking part's start after a rest, early by its own build time (s; Phrasing.md 3.1 item 2): the slow
// strings, the synth strings 1, the warm, bowed, sweep and choir pads, the soundtrack and the goblins, each the time
// its sound takes to come within 10 dB of its full level (measured in -play, by velocity), at most PJ_PAD_AHEAD_MAX (0.7 s);
// 0 for the others. PJ_PAD_AHEAD scales it (1; 0: none).
double padSpeakAhead(const Instrument& inst, int velocity);
// A key or string let go sooner than this after its stroke (s; 0: at once): the stroke is already under way, at its own velocity,
// and a finger cannot call it back (the owner, 2026-11-29): the release waits for it.
double strokeHold(const Instrument& inst);
int velocityRemap(const Instrument& inst, int velocity, int key = -1, double extraDb = 0);  // (extraDb: more asked of the stroke, src/intervaltrim.h)
const Instrument& concertFlute();
// All names, comma-separated (for messages).
std::string instrumentNames();

// Written MIDI 59 (B3, B foot) .. 96 (C7) on the Boehm flute; nullptr outside.
const NoteInfo* noteInfo(int midi);
// A sounding note on an instrument: its fingering, or nullptr outside its range.
const NoteInfo* noteInfo(const Instrument& inst, int midi);
// Fingering k of a sounding note (0: the standard one, 1: the alternate);
// nullptr if there is none. A key whose standard fingering is not the design's table's (PJ_TRYFINGER's, or one mended
// in noteInfo) has that for both: the design's alternate belongs to the other.
const NoteInfo* noteInfo(const Instrument& inst, int midi, int k);
double noteFrequency(int midi, double a4 = 440.0);

}  // namespace pajupilli
