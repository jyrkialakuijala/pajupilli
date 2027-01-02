// A song as the file player (src/midifile.cc) holds it: the file's events, its parts, and PlaySong, what the steps of
// playMidiFile share from the reading to the rendering. Only for the files that playMidiFile is made of: a name
// here is in the namespace playsong, apart from the instruments' own.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "bandroom.h"
#include "banjoplan.h"
#include "basstune.h"
#include "bassplan.h"
#include "bodycourse.h"
#include "brasssect.h"
#include "calibrate.h"
#include "controlline.h"
#include "director.h"
#include "drumkit.h"
#include "ensemble.h"
#include "freeplan.h"
#include "gtrtune.h"
#include "guitarinst.h"
#include "handplan.h"
#include "instrument.h"
#include "jazzplan.h"
#include "jazzsinger.h"
#include "knob.h"
#include "leadecho.h"
#include "organplan.h"
#include "rideplan.h"
#include "riffplan.h"
#include "room.h"
#include "steelplate.h"
#include "tonewheelplan.h"

namespace pajupilli {
namespace playsong {

struct Event {
  double t;      // seconds
  int order;     // (ties: in the file's order)
  uint8_t status, a, b;
  int track = 0;       // (the file's track: an organ part's manuals)
  uint64_t tick = 0;
  float touch = 0;     // (an organ note-on's finger: 0 normal .. 1 the softest, a long high note)
  bool trill = false;  // (an organ note-on in a trill: kept legato, not articulated)
  int cue = -1;        // (a note-on: the director's cue for it, an index into Direction::cues)
  bool skip = false;   // (-start_time: a note over before the start)
  uint8_t foot = 0;    // (the pianist's body: the foot 1 a tap, 2 a stamp, 3 a ball, 4 a heel; a breath 5 in, 6 out, a its length / 20 ms; status 0xa0, b the strength; a trumpeter's 7, 8 the nose: a / 100 s, b / 25 l)
  uint8_t body = 0;    // (a held part's note-on: the velocity its body keeps, Direction::bodyVel; 0: the key's)
  int8_t hand = -1;    // (a harpsichord's note-on: 1 the melody's hand, 0 the accompaniment's; -1 one line: harpsichordHands)
  BodyCourse course{};  // (... and its course over the note, from it: src/bodycourse.h, the busy texture's bell shapes)
  uint8_t air = 0, airLitres = 0;  // (a trumpet's note-on: the breath before it, / 100 s (128: the nose), / 25 l: src/breathplan.h)
  float tight = 0;     // (a hand drum's stroke held tighter: the second closing dum)
  bool dead = false;   // (a bass's dead note: planBassChoices)
  bool cymRoll = false;  // (a crash's stroke in a written-out swell: a mallet's)
  int8_t slap = 0;     // (a conga's stroke: 1 the tumbao's slap, -1 no slap: planHandAccents)
  bool thump = false;  // (a bass's dead note that is a thump on its body)
  bool addedDead = false;  // (a dead note the bassist put in)
  bool shout = false;  // (a brass section's note, or one of three horns' together, written at velocity 100 or over, before the director's hand on its keys)
  float gather = 0;    // (a hand clap with a snare's stroke: s it comes early, the last hands on the snare; tight: how together)
  float ahead = 0;     // (a note-on: s it was moved early to be heard on the beat: noteAhead)
  float hat = -1;      // (a hi-hat stroke: the drummer's foot for it, src/hatplan.h; -1: as written)
  bool stop = false;   // (a tubular bell's note-off: the felt fully down, a clashing harmony comes)
  int lyric = -1;      // (a note-on: its lyric syllable, an index into Song::lyrics; -1: none)
  float sfzLift = 0, sfzHold = 0, sfzTau = 0;  // (a note-on: the conductor's sforzando, dB over its body, s, s: src/sforzando.h)
  bool sfzBite = false;  // (... a bowed part's, its level the ride's: the stroke bites, Performer::sforzandoBite)
};

// The pitch wheel's range as a file sets it, channel by channel (RPN 0, 0: CC 101 and 100 select it,
// CC 6 its semitones, CC 38 its cents; an NRPN's selection or a reset of the controllers takes the
// data entry away from it); -1 until it does: each instrument's own (Performer::bendCents).
// With it the channel's fine tuning (RPN 0, 1: CC 6 and 38 a 14-bit value, 8192 none, +-100 c at its
// ends): the part tuned so many cents off the others, as a sound module tunes it, a constant under the
// wheel (wheel() adds it). 17 files of ~/midifiles set it; past none, Iggy Pop's In the Deathcar detunes
// its parts +1.6 .. +12.5 c against each other, the Beatles' I Will two by -6 c. PJ_FINE_TUNE=0: unread, as
// before 2026-12-05.
struct BendRanges {
  double cents[16];
  double fine[16] = {};
  int fineRaw[16];
  int rpn[16];
  BendRanges() {
    std::fill(cents, cents + 16, -1.0);
    std::fill(rpn, rpn + 16, 0x3fff);
    std::fill(fineRaw, fineRaw + 16, 8192);
  }
  // True if the event changed the channel's fine tuning.
  bool see(const Event& e) {
    if ((e.status & 0xf0) != 0xb0) return false;
    const int ch = e.status & 15;
    if (e.a == 101) rpn[ch] = (rpn[ch] & 0x7f) | e.b << 7;
    else if (e.a == 100) rpn[ch] = (rpn[ch] & 0x3f80) | e.b;
    else if (e.a == 99 || e.a == 98 || e.a == 121) rpn[ch] = 0x3fff;
    else if ((e.a == 6 || e.a == 38) && rpn[ch] == 0) {
      const double c = std::max(0.0, cents[ch]);
      cents[ch] = e.a == 6 ? 100.0 * e.b + std::fmod(c, 100.0) : 100.0 * std::floor(c / 100) + std::min(int(e.b), 99);
    } else if ((e.a == 6 || e.a == 38) && rpn[ch] == 1 && ch != 9) {
      static const bool kFine = knob("PJ_FINE_TUNE", 1) > 0;
      if (!kFine) return false;
      // (the MSB alone sets the coarse half and clears the fine, as the modules take it; the LSB the fine)
      fineRaw[ch] = e.a == 6 ? e.b << 7 : (fineRaw[ch] & 0x3f80) | e.b;
      const double was = fine[ch];
      fine[ch] = (fineRaw[ch] - 8192) * 100.0 / 8192;
      return fine[ch] != was;
    }
    return false;
  }
  // The channel's wheel (-1 .. 1 as the file's 14 bits) in cents, its fine tuning added (range: the
  // wheel's when the file set none).
  double wheel(int ch, double b, double range) const { return b * range + fine[ch]; }
};

struct Song {
  std::vector<Event> ev;
  std::string title;
  std::string composer;  // a score's (its first text in the first track; -out_mp4's title card)
  std::string names;   // every track name and text (for the director: what the piece is called)
  std::vector<std::string> trackName;  // each track's own name (meta event 3; "": none)
  int tonic = -1;      // the key's tonic, a pitch class (-1: not known)
  bool minor = false, keySigned = false;
  int notesTonic = -1;  // the key its notes fit best, whatever its signature: the fit and how far before the next
  bool notesMinor = false;
  double notesFit = 0, notesLead = 0;
  bool gs = false;  // a GS or General MIDI 2 file (else the drum keys below 35 are XG's)
  bool xg = false;  // an XG system-on (the keys below 35 XG's, said)
  std::string drumWhy;  // (how the drum channel was found, when not as written: printed)
  // The tempo map: from `t` seconds on (at `beat` quarter notes), a quarter lasts `len` s.
  struct Tempo { double t, beat, len; };
  std::vector<Tempo> tempo;
  int div = 480;       // ticks a quarter
  long barTicks = 0;   // a bar (the first time signature; 0: none given, 4/4 taken)
  int compoundSig = -1;  // (the first time signature: 1 compound (6/8, 9/8, 12/8, 6/16 ...), 0 simple, -1 none given)
  std::vector<std::pair<uint64_t, long>> meters;  // every time signature: its tick, a bar's ticks (readers sort it)
  bool regridded = false;  // (its beats found from its notes and its ticks written on them: regridSong; the time its own)
  // The lyrics (meta event 5: a syllable at its note, "-" after it when the word goes on), each on its track.
  struct Lyric { uint64_t tick; int track; std::string text; bool lent = false; };  // (lent: a score's line singing another's words, src/musicxml.cc)
  std::vector<Lyric> lyrics;
  bool score = false;  // (read from a MusicXML score: src/musicxml.h)
  // Who sings a track's part, as the score says (src/musicxml.h: "pajupilli voice: baritone; octave down"): the voice
  // ("": the singer's choice) and an octave under the written notes.
  struct VoiceHint { std::string voice; bool octaveDown = false; bool choirSection = false; };
  std::map<std::pair<int, uint64_t>, int> hairpinEnd;  // (track, tick) -> the velocity a hairpin reaches at a sung note's end (src/musicxml.cc)
  std::map<int, VoiceHint> voiceHint;
};

// Each channel's volume (CC 7), expression (CC 11), wheel (-1 .. 1), mod wheel (CC 1), key pressure, breath controller (CC 2) and
// a synthesizer's cutoff and resonance (CC 74, 71: 0 .. 127) as lines without steps.
struct ControlLines { ControlLine vol[16], expr[16], wheel[16], mod[16], press[16], arm[16], cut[16], res[16]; };

// One player of the song: a channel's instrument (or a drum's), as a pool.
struct Part {
  const Instrument* inst;
  std::unique_ptr<Ensemble> ens;
  std::unique_ptr<SteelPlate> plate, live;  // (the riff guitarist's)
  std::vector<RiffNear> nearer;             // (... and where it is exposed, heard nearer: src/riffplan.h)
  size_t nearNext = 0;
  float nearGain = -1, lowMix = -1;         // (its level; its low end's share, when alone)
  double lowX[2][2] = {}, lowY[2][2] = {};
  std::unique_ptr<LeadEcho> echo;           // (a lead synth's, if asked for: src/leadecho.h)
  double echoBeats = 0;
  double under = -1;                        // (a bass under it: Performer::setBassUnder; < 0: not yet set)
  size_t underNext = 0;
  std::vector<SettledNote> settled;         // (its notes' vibrato by the harmony)
  size_t settledNext = 0;
  float gmGain = 1;  // the program's level at the fader (src/gmlevels_data.h)
  // (a floating part (the choir, the strings, the pads in a pop record's larger room): sung in hairpins, its keys at one
  // velocity, the part's median, by its share of the larger room; its line deeper; the file's fader rides eased)
  int hairpinVel = 0;
  double hairpinShare = 0, volS = -1;
  double lineA = -1e9, lineB = 0, lineGain = -1e9, lineAcc = 0, lineAccNow = 0;  // (the volume line: the body's lag, the gain now, dB)
  bool breathLed = false;  // (its breath given by a volume line, block by block)
  float dirGain = 1;  // (a wind: the director's level as the player's loudness, PJ_DIRECTOR_WINDDB)
  // The guard (PJ_PART_CEIL): the part blew up (its air to be reset; it stays silent until its
  // room is quiet, then fades back in), how often, its largest sample so far.
  bool blown = false, resetNow = false;
  int wantsAir = -1;  // (it has a piano the others' sound pushes: Ensemble::wantsOutside; -1 not asked yet)
  int blowups = 0;
  std::vector<std::pair<size_t, size_t>> blownSpans;  // (frames: each blow-up, from 250 ms before the guard caught it)
  float fadeIn = 1, maxPeak = 0;
  float faderG = -1;  // (the fader's gain at the end of the last block: it glides from there; -1 none yet)
  // An organ played by a plan (organ-plan: src/organplan.h): its tracks to
  // the Pedal and the manuals, its registration by the bar.
  std::unique_ptr<OrganPlan> plan;
  size_t planNext = 0;
  std::map<int, int> manualOf;               // track -> division
  std::map<int, std::pair<int, int>> organKey;  // channel * 128 + key -> (division, key)
  std::set<int> organExpr;                   // (the channels whose expression, CC 11, moves: the swell box follows it)
  std::map<int, int> pedalUp;                // track (channel * 1000 + track) -> octaves the Pedal raises it (once a piece)
  struct TremAt { long tick; double sw, pos; };
  std::vector<TremAt> trem;                  // (the tremulants' rates by the beat, from a tick on: PJ_TREM_SYNC)
  size_t tremNext = 0;
  // A Tonewheel by its plan (src/tonewheelplan.h): each note's division, the drawbars for the piece.
  std::unique_ptr<TonewheelPlan> hplan;
  // The brass section (src/brasssect.h): the section the part stands for, the song's harmony per onset.
  std::unique_ptr<BrassPlan> bplan;
  // The plucked double bass: the notes (key, tick) the bassist slaps (bassinst.h: planBassSlaps).
  std::set<std::pair<int, long>> slaps;
  // The grand's strike place per note (key, tick) -> 1/n (src/pianostrike.h, PJ_PIANO_STRIKENOTE).
  std::map<std::pair<int, long>, float> strikes;
  std::map<std::pair<int, long>, char> strikeWhy;  // (why each has its place: NoteStrikes::why, for the strike log)
  // A bass's left hand (bassplan.h): how it plays a note (key, tick).
  std::map<std::pair<int, long>, BassStroke> bassStrokes;
  // A solo bowed part (violin, viola, cello, contrabass, fiddle) read by the director (src/director.h
  // bowedVoices): one instrument (its double stops planned: planBowedChords, each chord note's string
  // and its joining, by (key, tick)), a few players or a section (src/stringsect.cc initBowed).
  BowedChoice bowed;
  bool bowedRead = false;
  std::map<std::pair<int, long>, std::pair<int, bool>> bowHints;
  std::map<std::pair<int, long>, std::pair<int, float>> bowAsked;  // (how to bow a note: CC 85 its stroke + 16 x (8 x its depth - 1), or 16 x (its stroke - 15) from stroke 16 on, CC 83 the phrase's energy; BowPlayer::strokeNext)
  std::map<std::pair<int, long>, std::pair<int, float>> bowSul;  // (one string for a phrase: src/fingering.h; the string, the slide into it)
  std::set<std::pair<int, long>> bowBent;  // (its notes the file bends while they sound, by (key, tick): BowPlayer::bentNext)
  int bowMoved = 0, bowDropped = 0;
  // The lead voice's singer, who reads the part ahead and sings it (src/jazzsinger.h): the part's
  // keys do not go to its ensemble, the singer's sound is heard from a place in it.
  std::unique_ptr<JazzSinger> singer;
  // ... and its harmony singers: the part's chords' lower voices, one singer a line (PJ_SINGER_HARMONY).
  std::vector<std::unique_ptr<JazzSinger>> harmony;
  float singerSide = 0;  // where it stands, -1 .. 1 of the stage's half width
  std::map<int, int> tonewheelDiv;             // channel * 128 + key -> division (held notes)
  size_t rotaryNext = 0;                     // the plan's next Rotary change
  size_t lvibNext = 0;                       // the plan's next lower vibrato tab switch
  size_t percNext = 0;                       // the plan's next percussion switch
  size_t regNext = 0;                        // the plan's next re-registration
  size_t boostNext = 0;                      // the plan's next Rotary nudge
  size_t thinNext = 0;                       // the plan's next trill thinning
  size_t runNext = 0, swellNext = 0;         // the plan's next run switch, expression shape point
  // The plan's added notes (a glissando's) as events (tick, on, pitch, velocity, division), and
  // the next of them; the notes let go early for the percussion (tick, channel * 128 + key).
  std::vector<std::tuple<long, int, int, int, int>> hx;
  size_t hxNext = 0;
  std::vector<std::pair<long, int>> hrel;
  std::map<int, int> tonewheelChans;           // channel -> its notes (a Tonewheel playing several)
  int maxPoly = 1, maxHeld = 1, played = 0;  // (voices: notes held at once, their tails counted)
  double vol = 100 / 127.0, expr = 1;
  std::vector<float> l, r;
};

struct RiffHeard { int ch; RiffBand n; };

// What playMidiFile's steps share, in the order they come to it (each step writes its own and reads the earlier ones').
struct PlaySong {
  std::string path;  // (the file, as it was given)
  bool verbose = false, roomGiven = false;  // (playMidiFile's: every part told of; -room chose the room)
  Song song;
  int med = 0;
  bool wroteAlike[16] = {};  // (a channel all but written at one velocity: the three commonest cover 80 % of its notes)
  std::map<int, Part> parts;  // key: channel * 128 + program (channel 9: 9 * 128 + drum instrument index)
  std::vector<std::string> drumNames;
  bool jazzBand = false, shouts = false, hornsShout = false;  // (hornsShout: told by single horns' parts, not a brass section's)
  double breathAt = 1e18;  // (s: a jazz band's breath before its final note)
  float drumsGain = 1;  // the drums' fader: up in a big band that shouts
  Direction dir;
  int ownCueFrom = 1 << 30;  // (the cues the file player adds of its own, from here: applied whatever the director does)
  std::vector<std::pair<double, float>> dirLevel[16];  // each channel's level curve, in seconds
  std::vector<std::pair<double, float>> ownLevel[16];  // (a wind's or a string's long notes shaped by its player: added to it)
  std::vector<std::pair<double, double>> barJumps;  // (a beat so counted, how far it is ahead of the file's)
  std::vector<Song::Tempo> fileTempo;  // (the tempo map as the file has it)
  long fileBar = 0;  // (... and its bar, ticks)
  bool drumsGridded = false, jazzTime = false, straightTime = false;  // (straightTime: a pop, rock or soul backbeat on the grid)
  BandBeat bandOff;  // (where the band's beat is against the tempo map)
  Grooves grooves;  // (a jazz piece's, by the phrase: planGrooves; and the tune's form: findForm)
  std::string groovesSaid;
  BandLevel bandLoud;  // (a jazz piece's: how loud the band is, by the beat; the drummer and the bassist go with it)
  std::vector<double> swingDepth;  // (the rhythm section's swing course by the beat, where it is swung)
  JazzTime jazzClock;  // (what the jazz guitarist's time leans on: the pocket's course)
  std::map<std::pair<int, uint64_t>, double> jazzLag;  // (a jazz guitar's note: how far behind it the drummer's swing would put it, s)
  int bassChannel = -1;
  bool latinPiece = false;
  bool bassPocketed = false, bassMannered = false;  // (the bass's lean, its quarters' lengths already planned: planPocket, chooseBassManner)
  std::vector<RiffHit> riffHits;
  std::vector<RiffHeard> riffHeard;
  int prog[16] = {};
  std::map<int, int> sounding;  // part -> notes down now
  std::map<int, int> noteOwner;  // channel * 128 + key -> part
  std::map<int, std::vector<BassNote>> bassPart;  // (a synth bass's notes, for the director)
  std::map<int, std::vector<BassNote>> windPart;  // (... a wind's)
  std::map<int, std::vector<BassNote>> synthPart;  // (... a synth lead's, brass's or voice's: one line, one seat?)
  std::map<int, std::vector<std::pair<double, int>>> busy;  // part -> (time, +1 on / -1 tail's end)
  int skipped = 0, unbuilt = 0;
  int organPart = -1;
  int tonewheelPart = -1;  // (one organ: every channel of the Tonewheel family, whatever its program or remap)
  bool stringBand = false, bluegrass = false;
  double bandPicked = 0;
  FreePlan freePlan;
  double tuneFrom = -1;
  const RoomSpec* room = nullptr;  // (the room played in: the one asked for, or the piece's own)
  BandRoom recordRoom;  // (a rock, pop or electronic piece's room)
  RoomSpec jazzRoom;  // (a room between two, by a jazz piece's or a ballad's tempo; below)
  std::map<int, GuitarTuning> guitarTunings;
  std::map<int, BassTuning> bassTunings;
  std::map<int, RiffPlan> riffPlans;
  std::map<int, std::vector<FitPlace>> guitarPlaces;
  std::map<int, JazzPlan> jazzPlans;
  std::map<int, std::vector<BanjoSlur>> banjoSlurs;
  std::map<int, std::vector<BassOrn>> bassOrns;
  std::vector<std::pair<int, std::vector<BassOrnNote>>> bassLines;  // (the lines planned, by channel)
  bool bluesRead = false;  // (the bass's blues reading: the guitars' blue third, their slide)
  std::map<int, HandPlan> handPlans;
  RoomSpec drumRoom;
  bool drumsBack = false;
  std::map<const Instrument*, std::unique_ptr<Calibration>> cals;
  bool saidBack = false;
  std::map<int, double> fileWet;
  std::map<int, double> fileChorus;

  // The drums' program as the drum kits know it. (An XG file's program 48 is its own Symphony kit, not the timpani's.)
  int kitProg(int program) const { return song.xg && orchestraKit(program) ? 0 : program; }
  // The drummer: brushes for a Brush kit; the jazz drummer for a file's Jazz kit (believed, PopDrums.md 8:
  // PJ_KIT_JAZZ=0 as before, by the band alone) or a jazz group; sticks for the Orchestra kit and the rest.
  Kit kitOf(int program) const {
    static const bool kJazzKit = knob("PJ_KIT_JAZZ", 1) > 0;
    if (orchestraKit(kitProg(program)) || machineKit(program)) return Kit::kStandard;  // (the Orchestra kit, the machines: sticks)
    if (brushKitWanted() || kitFor(program) == Kit::kBrush) return Kit::kBrush;
    if (kJazzKit && kitFor(program) == Kit::kJazz) return Kit::kJazz;
    return jazzBand && !shouts ? Kit::kJazz : Kit::kStandard;
  }
};

// The steps, in the order playMidiFile takes them, each in a file of its own. (false: there is nothing to play.)
void planDrums(PlaySong& play);  // src/playdrums.cc
void planDirection(PlaySong& play);  // src/playdirect.cc
void planSwing(PlaySong& play);  // src/playswing.cc
void planJazz(PlaySong& play);  // src/playjazz.cc
void planTiming(PlaySong& play);  // src/playtiming.cc
void planColours(PlaySong& play);  // src/playcolours.cc
bool planParts(PlaySong& play);  // src/playparts.cc
void planHands(PlaySong& play);  // src/playhands.cc
void buildEnsembles(PlaySong& play);  // src/playensembles.cc
void placeParts(PlaySong& play);  // src/playplaces.cc
void planMotors(PlaySong& play);  // src/playmotors.cc

int partOf(PlaySong& play, int ch, int key, int* playKey);  // src/playparts.cc

// src/playread.cc:
constexpr int kRate = 48000, kBlock = 64;
constexpr int kNoShift = 1000;  // (a reinstrumented singer's transposition: none given, the singer's own choice)
struct LineMeans { double breath, gainDb; };
std::string unaccented(const std::string& s);
bool linesOn();
bool synthHolds(const Instrument& w);
bool holdsTone(const Instrument& w);
bool planJoinsFor(const Instrument& w);
double lineSlope(const Instrument& w);
LineMeans lineMeans(const Instrument& w, double lv, int key);
double windBreathShare(const char* inst);
bool fallsTogether(const Instrument& in);
double fallTime(const std::vector<Event>& ev, size_t i, double range, double lead);
int doitHeight(const Cue& c, uint64_t tick, double secs);
bool ripsInto(uint64_t tick);
ControlLine::Manner wheelManner();
void controlLines(const Song& song, ControlLines* lines);
bool readSong(const std::string& path, Song* song, std::string* err);
const Instrument* forProgram(int prog);
int reinstrumentShift(int prog, std::string* voice);
bool isTonewheel(const Instrument* in);
bool reinstrumented(int prog, const Instrument* now);
bool fileTonewheel(int prog);
void planPianists(Song& song, bool baroque, bool keepMarked);
void harpsichordHands(Song& song);
void pianoHands(Song& song);
int partMedianKey(const Song& song, int ch, int prog);
int partMedianVel(const Song& song, int ch, int prog);
bool partIsLine(const Song& song, int ch, int prog, double most = 1.1);
bool leadPlaysChords(const Song& song, int ch, int prog);
double ownReleaseT60(const Instrument& inst);
void planVibes(Song& song);
OrganCompany organCompany(const Song& song);
unsigned foldDoubledPiano(Song* song, double room, unsigned* keptOut);
void regridSong(Song& song);
extern const char* const kGm[128][3];
extern std::vector<std::pair<std::string, const Instrument*>> gReinstrument;
extern bool gJazzUpright;
extern bool gOrchestraFile;
extern bool gOrchestralPiece;
extern bool gExprRides[16];
extern bool gJazzTrio;
extern const Instrument* gBaroqueFlute;
extern const Instrument* gRecorderSlot[128];
extern int gPlayTranspose;
extern std::vector<std::string> gOnly;
extern bool gOnlySkip;
extern bool gPianist;
extern double gPlayVolumeDb;
extern double gPlayStart;

}  // namespace playsong
}  // namespace pajupilli
