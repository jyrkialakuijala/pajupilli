// The director (Director.md): one musical reading of a piece for every part of -play.
//
// A file typed into a notation program has every onset on the grid, one or two velocities, no
// expression: played literally it is mechanical, and each instrument guessing alone does not make
// an ensemble. The director reads the whole song once, before anyone plays, and decides what a
// conductor decides: the style, the phrases and their climaxes, the dynamics arc, the accents,
// the vibrato, the articulation, the ritardando and the fermatas. It knows nothing of pipes,
// reeds or bows: it gives intentions, and each musician carries them out on its instrument.
//
// How it speaks to the musicians:
//   - the time is everyone's: the song's tempo map is rewritten once (ritardando, fermata, the
//     breath before a climax), so the ensemble stays together;
//   - each part has a level curve (0 pp .. 1 ff, 0.5 as written), followed block by block (the
//     crescendos, the terraces, a long note's swell);
//   - each note comes with a cue: a vector of kCueDims numbers (below), handed to the part's
//     players just before the key (Performer::direct). What a player cannot do, it ignores.
//
// It acts only on a file with no performance of its own (quantized, flat velocities, few tempo
// events), or when told to (-director on); a channel with its own expression rides keeps its
// dynamics and gets only the shared time. The vibrato it plans for every part whatever the file
// has (Direction::vib; PJ_DIRECTOR_VIBALL 0: not): each player chooses how to make it. PJ_DIRECTOR (0..2, default 1) scales every
// deviation; PJ_DIRECTOR_DYN, _ACCENT, _VIB, _RIT (1) one kind each; PJ_DIRECTOR_MUTE (1; 0: never,
// 2: always) the mutes, which go on for the thin, quiet phrases of a slow piece (not Baroque); PJ_DIRECTOR_FERMATA (1.6) the
// hold; PJ_DIRECTOR_QUANT (0.9) the quantized share needed. Deterministic: the same file, the
// same reading.
#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "learningbare.h"
#include "iqa.h"
#include "maqam.h"
#include "velline.h"

namespace pajupilli {

// The cue's dimensions.
enum {
  kCueLevel,      // the dynamic level at the note's start (0 pp .. 1 ff; 0.5: as written)
  kCueLevelEnd,   // ... and at its end (a crescendo or diminuendo through the note)
  kCueSwell,      // a long note's swell (messa di voce): how much the level rises inside it
  kCueSwellPeak,  // where its peak falls (share of the note's length)
  kCueAccent,     // emphasis: -1 (light, passing) .. 0 .. +1 (the strongest: a climax, a syncopation)
  kCueVibDepth,   // vibrato: x the player's own depth (0: none, 1: its usual, more at a climax)
  kCueVibDelay,   // ... beginning this long into the note (s)
  kCueVibRate,    // ... x the player's own rate
  kCueLength,     // the note's sounding length x its written one (already applied to the key's release)
  kCueLegato,     // 1: bound to the next note of the part; 0: detached
  kCuePhraseEnd,  // 1: the last note of a phrase (it tapers; a breath follows); 2: of the piece's last phrase
  kCueMute,       // 1: with the mute on (con sordino: the strings' bridge mute; a trumpet's is another
                  //    instrument, so the file player changes the part's program instead)
  kCueOnly,       // 1: a cue of the vibrato and the phrase ends only (Direction::vib: the rest as written)
  kCueTongue,     // a fast run's tonguing, the note's place in its group: 0 none (the player's own), 1 / 2
                  //    the front / back of a pair (ta-ka, da-ga), 3 / 4 / 5 the first / second / third of
                  //    a three (triplets, a compound beat: da-da-ga or da-ga-ga, the player's habit)
  // What a player hears around the note, for its own shaping where the cue gives none (the file
  // player fills them for every cued note, src/midifile.cc; the pan flute's long notes):
  kCueOwnLen,     // the note's sounding length (s)
  kCueOwnBusy,    // the band's activity while it sounds: the other parts' note-ons per second
  kCueOwnRamp,    // 0 .. 1: it leads up: the part's next note higher and harder, the band busier after it
  kCueOwnSize,    // 0 .. 1: how far it may grow, considered (0: a pad's note, a chord's, under a melody)
  kCueSlide,      // a wind's slide into this note from the one before (s; 0: none): the zahfa, src/zahfa.h; a brass section's rip
  // The note's place, for whoever plans a long note's vibrato after the director (src/midifile.cc):
  kCuePhraseStart,  // 1: the first note of a phrase in its part
  kCueClimax,       // 1: the phrase's climax (the melody's highest note in it)
  kCueMelody,       // 1: a note of the part that carries the melody
  kCueVibNear,      // a note given no vibrato only for being short: its length x 1 / the shortest that gets one (under 1; else 0)
  kCueVibWould,     // ... and the depth it would have had
  kCueJoin,         // a flute's note, how it is joined to the one before (src/joins.h): 0 the player's own, 1 slurred,
                    // 2 semi-slurred (the air kept on, the tongue brushing it), 3 tongued
  kCueBow,          // a bowed note's stroke, planned (src/bowing.h): +1 down-bow, -1 up-bow, 0 the player's own (in turn)
  kCueBowLeft,      // ... and its stroke's length from this note's start to the end of the last note slurred to it, x this note's
                    // written length (1: it alone; the player takes it x its sounding length, kCueOwnLen; 0: not planned)
  kCueColour,       // the tone's colour asked for a repetition's sake (a Baroque echo, a rising sequence, a section's second
                    // pass): -1 towards the fingerboard and lighter (sul tasto: inward) .. 0 as is .. +1 nearer the bridge
  kCueStrokes,      // the bowed strokes the phrase's bowing may use, by the era's practice (director.cc strokePalette): bits
                    // 0 detache lance, 1 porte, 2 staccato in one bow / hooked, 3 Viotti, 4 ricochet, 5 coup de talon, 6 gettato,
                    // 7 fingered tremolo, 8 bariolage, 9 martele / colle / fouette, 10 spiccato / sautille; bit 15 set: asked
                    // (0: no director, every stroke the player's own)
  kCueEra,          // the piece's era as the director reads it: 1 Baroque, 2 Classical, 3 Romantic, 4 jazz or a band (0: none)
  kCueIntone,       // a bowed melody's note leaned off its tuning by the line (cents; expressive intonation: a semitone rising
                    // into the next note a little high, one falling a little low; 0: as the ear tunes it)
  kCueTogether,     // a bowed note held with the other bowed parts (src/midifile.cc, an ensemble of two or more): the share of its
                    // length they all sound with it (0 .. 1); their vibratos then listen to each other (the rate's wander narrowed)
  kCueNoteLen,      // the note's own length as the file holds it (s), any part's (a chord's too: kCueOwnLen is a line's only); a
                    // bowed player's bow economy (BowPlayer, PJ_BOW_SAVE)
  kCueExposed,      // a cello's or bowed double bass's note: how much its part is heard alone (0 .. 1, src/midifile.cc): a
                    // player by themselves then shakes wider and with more variety (BowPlayer, PJ_VIB_EXPOSED)
  kCueFeeling,      // ... and how intense the line is there (about -1.2 .. 1.2; 0: neither way)
  kCueFall,         // a brass section's or a saxophone's note the wheel lets fall at a phrase's end: the time the fall takes (s; 0: none), src/midifile.cc fallTime
  kCueDoit,         // ... and where the wheel lifts it instead, a doit: how far up, the same for all its players (semitones; 0: a fall)
  kCueDims
};
struct Cue {
  float v[kCueDims];
};

struct DirNote {  // (not the drums; sorted by tick)
  long tick, tickOff;
  int ch, key, vel;
  int release;  // whose longer notes a Baroque tutti or solo lets go early (Phrasing.md 2.5f): 1 a trumpet's, 2 a double reed's, 0 not
};
struct DirTempo { double t, beat, len; };                  // from t s on (at `beat` quarters), a quarter lasts len s
struct DirInput {
  std::vector<DirNote> notes;
  std::vector<DirTempo> tempo;
  int div = 480;         // ticks a quarter
  long barTicks = 0;     // a bar (0: 4/4 taken)
  int compoundSig = -1;  // the file's first time signature: 1 compound (6/8, 9/8, 12/8), 0 simple (3/4, 2/4, 4/4), -1 none given
  std::vector<std::pair<uint64_t, long>> meters;  // (tick, its bar's ticks) where the bar changes (empty: barTicks throughout)
  bool ownTime = false;  // (its beats found from its notes and its ticks written on them, src/beatgrid.h: the tempo map
                         // is the file's own performance, many events; read as quantized, its time not moved)
  int tonic = -1;
  bool minor = false;
  bool ridden[16] = {};  // the channel has its own expression (CC 11, 1, 2 or pressure)
  bool wind[16] = {};    // the channel is a wind player's (a flute, a reed, a brass: it speaks and breathes)
  bool sings[16] = {};   // ... a held synth lead's (no lungs, but its line parts its phrases as a singer's)
  bool pluck[16] = {};   // ... a harpsichord's (a plucked keyboard: its expression is time, not velocity)
  bool cont[16] = {};    // ... an instrument whose level goes on being played through the note (a breath, a bow, a bellows)
  float contSlope[16] = {};  // ... dB an octave it grows by itself going up
  bool joins[16] = {};   // ... a reed's, a brass player's or a bow's whose joins are planned as the flutes' (src/joins.h)
  bool trumpet[16] = {}; // ... a trumpet's, open or muted (its breaths planned on the air it has: src/breathplan.h); the
                        // trombone's, the tuba's, the horn's too (PJ_BRASS_BREATHS), each with its own air:
  float airScale[16] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};  // ... the air its tone takes, x the trumpet's at a key
  bool rides[16] = {};   // the channel's level is ridden in the file while its notes sound (not one setting)
  bool flute[16] = {};   // ... a flute's (a transverse flute, a recorder, a pan pipe: its high notes blown hard)
  bool tuRu[16] = {};    // ... a flute's, an oboe's or a bassoon's: its quick Baroque steps tongued "tu ru" (src/joins.h; the
                        // bassoon's once its "du" took the slur's embouchure, PJ_BSN_TURU)
  bool dblTongue[16] = {};  // ... an oboe's or a bassoon's: its runs faster than one tongue says double-tongued, "tu-ku" /
                            // "du-gu" (PJ_REED_DOUBLE; the run's groups in kCueTongue, src/reedplayer.cc)
  bool cuts[16] = {};    // ... a tin whistle's: a note said again is cut (a finger lifted, the air kept on), not tongued
  bool keyLegato[16] = {};  // ... a piano's, an electric piano's, a celesta's: a key let up by a finger (its legato overlaps)
  // For the jazz reading: the drum channel's strokes (tick, key), the programs that play notes,
  // and src/midifile.cc's jazz-trio rule (a piano and an upright bass).
  // (The Orchestra kit's strokes by what they are, not by its keys: src/midifile.cc; 0: a kettledrum.)
  std::vector<std::pair<long, int>> drums;
  bool program[128] = {};
  bool jazzBand = false;
  // The file is named by a Baroque catalogue's number (BWV, HWV, TWV, BuxWV, RV: baroqueCatalogue()): the style is the
  // Baroque, and not a band's whatever its programs (a choir's line on saxophones, a continuo on a rock organ).
  bool catalogue = false;
  MaqamInput maqam;  // (for the maqam: what else it hears, src/maqam.h)
  // Each channel's expression (CC 11) as the file rides it: (tick, value), in the file's order. The conductor reads
  // the sforzandi drawn in it (src/sforzando.h).
  std::vector<std::pair<long, int>> expr[16];
};

struct Direction {
  bool acts = false;
  bool self = false;  // (not acting: the wind parts' own reading only, their cues and levels; the time the file's)
  // The vibrato reaches every part (vib), also those the reading leaves alone: a played file's
  // parts, a channel's own expression rides; vibOnly: not acting and no wind's reading, only that.
  bool vib = false, vibOnly = false;
  // (PJ_HEARD: a recording heard, director.cc hearRecording) per note: its key's length x, a
  // detached join (0: as it is); applied also where the director does not act.
  std::vector<float> heardLen;
  bool lines = false;  // (the parts that hold their tone play volume lines, src/volumeline.h: level[], every continuous part's)
  bool lined[16] = {};
  bool rideLined[16] = {};  // (a channel whose level the file rides: its ride moves the breath and the bow too)
  bool gridded = false;  // (the file is quantized: its note lengths are the notation's, free to articulate)
  // An orchestra (Phrasing.md 2.0a): the conductor shapes the phrases, not each player alone. Its
  // strings, winds, brass, harp and timpani, not jazz or a band. Each part's phrase goes to the
  // conductor's high point (the melody's), the volume lines ride the conductor's arc, and the
  // others follow the tune's line more closely. Elsewhere a player shapes their own line.
  // PJ_CONDUCTOR (-1 auto; 0 never; 1 always), the share PJ_CONDUCTOR_SHARE (0.75).
  double conducted = 0;
  std::string condWhy;
  enum Style { kUnknown, kBaroque, kClassical, kRomantic } style = kUnknown;
  std::vector<DirTempo> tempo;                        // the song's new tempo map (if acts)
  std::vector<Cue> cues;                              // one per input note
  // A wind part's key velocities read as a line and accents (src/velline.h; the winds' own reading
  // only): the line goes into the part's level, the key keeps the accent. Per input note, the
  // velocity to play its key with (0: the file's).
  std::vector<int> keyVel;
  // (a held part's note: the velocity its body keeps, the rest of keyVel its attack's alone: the accent spoken at
  // the start and let go within ~0.15 s, not a fader step for the whole note. Phrasing.md 2.0, PJ_VELBODY; 0: as the key)
  std::vector<int> bodyVel;
  // A sforzando, as the conductor reads it (src/sforzando.h), per input note (empty: none): the attack liftDb over the
  // level the note lives at, let go to it after hold s with tau s; the expression the file draws the sforzando with
  // (from .. to ticks) is then the line's level, floor, the attack's lift the player's.
  // (breath: a wind's, its expression drawn again (sfzExpr), its key as written)
  struct Sforzando { float liftDb = 0, hold = 0, tau = 0; int floor = 0; long from = 0, to = 0; bool breath = false; };
  struct SfzExpr { int ch; long tick; int value; };  // (a wind's sforzando: its expression events' new values)
  std::vector<SfzExpr> sfzExpr;
  std::vector<Sforzando> sfz;
  // What each part's velocities carry (src/velline.h judgeVelocities, Phrasing.md 2.0).
  VelInfo velInfo[16];
  // Per input note, a trumpet's breath before it: s (0: none), litres, through the nose (empty: none planned).
  struct Inhale { float secs = 0, litres = 0; bool nose = false; };
  std::vector<Inhale> inhale;
  // Per input note, its key and its release moved later by so many ticks (a trill played alive,
  // the notes inégales); empty or 0: as written.
  std::vector<long> onShift, offShift;
  std::vector<std::pair<long, float>> level[16];      // per channel: (tick, level), linear between
  std::vector<std::pair<long, long>> phrases;         // (start, end) ticks
  std::vector<std::pair<long, double>> fermatas;      // (tick, hold factor)
  std::vector<std::pair<long, bool>> mutes;           // (tick, on): where the mutes go on and come off (the pianist's answer: the soft pedal)
  std::vector<std::pair<long, long>> echoes;          // (a Baroque piece's phrases that echo the one before: start, end)
  // The ornaments the player adds (PJ_ORNAMENTS; director.cc planOrnaments): for an input note, the notes played in its
  // place before it (each its tick and key, in order), and the tick its own note now begins at (its key, its end and
  // its cue as before). The file player writes them in as notes slurred to it, each with its cue (midifile.cc).
  struct Orn { int note; std::vector<std::pair<long, int>> seg; long mainAt; const char* kind; };
  std::vector<Orn> orns;
  std::string summary;                                // what it decided, to print
  // Is it jazz (whatever else the reading says: the style above is the classical one's): the
  // players choose their own ways from it (the electric bass's DI share). What it heard, to print.
  bool jazz = false;
  double swingShare = -1;  // (the off-beats swung, 0 .. 1; -1: too few to tell)
  std::string jazzWhy;
  // Rock, funk or blues (not jazz): the band's overdriven or distorted guitars, a rock organ, a
  // clavinet, a slapped bass; or a shuffle (swung, not jazz). Where the players reach for amps
  // (the electric piano through a valve combo, its DI under it).
  bool amped = false;
  // The music's idiom when it is not the concert's (the classical reading's hairpins, terraces, echoes and ornaments are
  // not its): jazz or a band (amped, a drum kit keeping time, a Hammond, electric or strummed guitars), a folk or
  // traditional tune (its melody on a fiddle, a whistle, a sitar ..., or named a reel, a jig), an Eastern maqam, or an
  // electronic piece (every part a synthesizer's: a sequencer's steps, left as set). Empty: the concert's. The
  // director's own reading (PJ_DIRECTOR_IDIOM, 1; 0: every piece read as before).
  std::string idiom, idiomWhy;
  bool folk = false, machine = false;
  bool oldTime = false;  // a folk piece the old-time and Irish fiddle's manner fits: not a raga, a polka, a strathspey, a koto's or a pan flute's tune
  // Flamenco (OrchestraReview, guitars 7): a nylon guitar's piece named for a palo (soleá, bulerías, alegrías, seguiriya,
  // tangos, rumba, farruca, sevillanas ...) or flamenco: its compás kept, not a Baroque reading; the guitarist's
  // rasgueado, golpe and picado (src/handplan.cc, src/guitarinst.cc). PJ_FLAMENCO: -1 by the name (the default), 1, 0.
  bool flamenco = false;
  // Tango (OrchestraReview, keyboards 5): a bandoneón's piece named tango, milonga or the like: its marcato.
  bool tango = false;
  // A small band (at most three parts besides the drums: a singer, a bass, a keyboard) or a ballad
  // (slow: a quarter of 0.75 s or longer, under 80 a minute): room for a keyboard's rotary
  // speaker (the owner's: the electric piano into its Leslies).
  bool sparse = false, ballad = false;
  // Arabic or Middle Eastern: its maqam, the tuning it sets for the whole band, its iqa' (the
  // file player puts them in force, keyTuning() and iqaPiece(), before any instrument is built).
  MaqamReading maqam;
  Iqa iqa;
  std::string iqaWhy;
};

// The director's verdict on the piece being played: jazz or not (false until a file is read).
bool& jazzPiece();
// ... rock, funk or blues (Direction::amped).
bool& ampedPiece();
// ... a small band or a ballad (Direction::sparse, ballad): room for a rotary speaker.
bool& rotaryRoom();
// ... a ballad (Direction::ballad): the jazz guitar's amp keeps its stiff, warm cone (src/guitaramp.cc, the owner 2026-12-14).
inline bool& balladPiece() {
  static bool ballad = false;
  return bareOr(ballad);
}
// ... flamenco (Direction::flamenco): the nylon guitarist's rasgueado, golpe and picado, a flamenco guitar.
bool& flamencoPiece();
// ... tango (Direction::tango): the bandoneón's marcato en cuatro (src/accordion.cc).
bool& tangoPiece();
bool& folkPiece();  // (dir.folk: a folk tune or dance)
// ... its arrastres: (the moved onset, s; how long before its beat, s), drawn by midifile.cc, swelled by the bandoneón.
std::vector<std::pair<double, double>>& tangoDrags();
// ... its era as the director read it (0: not read, 1 Baroque, 2 Classical, 3 Romantic, 4 jazz or a band): the Baroque's
// players string their violins, violas and cellos with gut (src/bassinst.cc).
int& pieceEra();

// A file's name holds a Baroque catalogue's number: BWV, HWV, TWV, BuxWV (any letters before them, "jsbwv532"), RV
// (not inside a word); a number after it, spaces, '_', '-' or '.' between.
bool baroqueCatalogue(const std::string& path);

// -director on|off|auto (default auto). False: not one of those.
bool setDirectorMode(const std::string& mode);
bool directorOff();  // (-director off: the file played as written)
// -style baroque|classical|romantic|auto: the reading's style forced, not read from the rhythm;
// a style given also turns the director on (as -director on), unless it is off. False: no such style.
bool setDirectorStyle(const std::string& style);
// A score's era (src/musicxml.h: from its composer), the reading's style unless -style gave one; the director
// acts (a score is not a performance of its own), unless -director off. false: not a style.
bool hintDirectorStyle(const std::string& style);
void setDirectorRubato(bool on);  // -rubato: the soloist's own time, the tempo shaped by the phrasing
Direction direct(const DirInput& in);

// A synth bass's part read (the owner, 2026-11-29: "perhaps the director decides if the synth bass are polyphonic"): one
// line, played as a monosynth's (its overlaps slurred), or more than one. Chords: the share of the notes struck within 30 ms of
// another; held: those another note joins for at least 0.12 s and half of the shorter. Over 2 % of either: polyphonic. (A chord in a
// part read as a line still gets its own voices.) PJ_BASS_MONO: 1 always a line, 0 never.
struct BassNote { double on, off; int key; };
struct BassVoices { bool mono = false; double chords = 0, held = 0; std::string why; };
BassVoices bassVoices(std::vector<BassNote> notes);

// How complicated a synth bass's line is (the owner, 2026-12-01: the new patches are better for "simpler bass lines with repeated
// notes", the old, clean ones can be "if bass lines are complicated and the cleanliness of the bass helps in keeping things simple").
// Octaves count as the same note. PJ_BASS_CLEAN 1 / 0: always / never clean.
struct BassLine { bool clean = false; double moving = 0, names = 0, changes = 0, low = 0; std::string why; };
BassLine bassLine(std::vector<BassNote> notes);
// A solo bowed program's part (violin, viola, cello, contrabass, fiddle: GM 41-44, 111) read once, at the start:
// one instrument, its chords as double stops; a few players dividing it (divisi, desks); or the
// instrument's section (research/solo_or_section.md; Player.md). From the part itself (how many notes
// sound together and how often; whether one hand stops them on neighbouring strings; unisons; lines
// moving on their own; held chords), the track's name, the style, and what else the file has.
// PJ_SOLO_STRINGS=one|few|section|auto (auto).
struct BowedNote { double on, off; int key, vel; };
struct BowedSetup {
  const char* inst = "violin";
  std::string name;          // the track's name ("": none)
  bool orchestral = false;   // an orchestra's winds, brass, timpani or harp in the file
  bool folk = false;         // a string band, bluegrass
  bool jazz = false, pop = false;
  bool ensemblePart = false;  // a string ensemble part (GM 49-52) plays too
  int bowedParts = 1;        // the file's parts on the solo bowed programs, this one too
  int otherParts = 0;        // ... and the others (drums aside)
  bool fullBand = false;     // an orchestra's full winds: timpani, trumpets, trombones or a tuba, or four wind and brass
                             // parts round two violin parts (not a wind septet's, octet's or nonet's chamber band)
  int era = 1;               // the director's: 0 Baroque, 1 Classical, 2 Romantic and later
  int notes = 0;             // this part's notes
  struct Sibling { std::string name; int notes; };
  std::vector<Sibling> siblings;  // the file's other parts on this instrument
};
struct BowedChoice {
  enum Kind { kOne, kFew, kSection } kind = kOne;
  int players = 1;           // (a section: 0, the section's own size; or an orchestra's by its era)
  bool orchestra = false;    // a section for being an orchestra's string part (its size by the era)
  bool chords = false;       // notes together at all (none: one instrument, every key as before)
  double together = 0;       // the share of onsets with two or more notes sounding
  double three = 0;          // ... three or more
  double stoppable = 1;      // of those, the share one hand stops (src/stops.h)
  double lines = 0;          // the share of onsets against a note held from before (lines moving on their own)
  double unisons = 0;        // notes struck on a key already sounding (two players' unison), a share of the notes
  double held = 0;           // the median length of the chords of three or more (s)
  int most = 1;              // the most notes sounding together
  std::string why;
};
BowedChoice bowedVoices(const std::vector<BowedNote>& notes, const BowedSetup& s);
// The one player's chords (BowedChoice::kOne), as players play them (research/solo_or_section.md):
//   - two notes together: a double stop on two neighbouring strings, fingered as one hand stops it;
//     one the hand cannot: the lower note an octave up (or down), else the upper an octave down,
//     else the lower one left out;
//   - three or four: broken, the lower two first, a moment, then the upper two held (the middle note
//     of three held through: the bow rolls from one pair to the next); loud and short, three at once,
//     pressed through, the lowest let go; soft and long, four rolled from the bottom, the top two held;
//     more than four: the inner notes doubling another's name left out first;
//   - a note struck against one held from before (another voice): with it, under the bow on the next
//     string, if the hand reaches both; a chord against a held note: the held one let go.
// Per note (in the order given): its key (-1: not played), on and off (s), its planned string (-1:
// the player's), and whether it joins the strings sounding (BowPlayer::planNext).
struct BowedEdit { int key; double on, off; int string = -1; bool join = false; };
struct BowedPlan {
  std::vector<BowedEdit> edit;
  int stops = 0, broken = 0, crushed = 0, rolled = 0, joined = 0, moved = 0, dropped = 0, letGo = 0;
  std::string summary;
};
BowedPlan planBowedChords(const std::vector<BowedNote>& notes, const char* inst, uint64_t seed);
// A level curve at a tick.
float levelAt(const std::vector<std::pair<long, float>>& curve, long tick);

}  // namespace pajupilli
