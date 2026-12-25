// The lead singer (General MIDI "Lead 6 (voice)"): a jazz singer who scats the part.
//
// The voice is puhuja's (src/puhuja: the speech synthesizer's string folds on its transmission-line
// tract), sung instead of spoken: each note a syllable, its consonant before the beat, its vowel
// on the note's pitch for the note's length. A speech synthesizer needs to know a sound's length
// before it begins it, so the singer reads the part ahead: it is given the whole part (-play) and
// sings it phrase by phrase, each phrase rendered a little before it is heard. Played live, with
// no part to read, there is no such singer (the choir's lead singers sing instead: src/choir.h).
//
// What it sings (the syllables) follows what the author asked for (2026-11-25):
//   the consonant is the articulation, the vowel the colour;
//   fast and swung lines: plosives (d, b, t, p);  triplets and rubato: liquids and glides (l, w, y:
//   "doo-dl-ah");  ghost notes: a nasal ("dn");  joy: an open "ah";  intimacy: "oo", "oh" on soft
//   consonants;  urgency: k, g and diphthongs;  a ballad: mostly vowels;  bebop: sharp consonants on
//   bright vowels;  the figures "doo-bah", "doo-wee", "dah-ba", "doo-dl-ah";
//   other styles: Baroque "la", "ti", "di" on pure a and e;  Classical: one pure vowel;  Romantic:
//   open a, o with liquids;  folk: "diddle-um".
//
// Its pitch: the folds are a physical model, their pitch not a number to set. Two controls hold
// it, as the author described a singer's: what the singer knows (the tension a pitch takes, learnt
// once by singing a scale: puhuja's setTensionMap) and what it hears (puhuja's pitch controller,
// tightened: setPitchControl). The larynx stays low and still (setLarynx).
//
// Its voice: one of nine, basso profondo to coloratura soprano, chosen by the part's range (or asked for:
// -reinstrument flute=voice-lead:soprano, PJ_SINGER_VOICE). They differ as singers do: the folds'
// mass (a soprano's about half a baritone's), the pitch above which less and less of the fold
// swings (the passaggio; puhuja's setFoldMass, the mass following the pitch within 3 ms), and the
// tract's length. With the speaker's heavy folds alone the voice held its pitch only to about D4.
// A part outside every voice is moved by octaves (-reinstrument flute=voice-lead:-12 asks for a
// transposition; :soprano:-12 for both).
//
// Its tuning: by the spectra ("jyrki-spectral", as the organ's and the winds' by ear: src/band.h's
// bandPull), each note placed where its partials meet those of the other parts' notes sounding
// then, at most PJ_SINGER_TUNE_LIM cents (15) from equal temperament. The singer reads the others'
// notes ahead as it reads its own. PJ_SINGER_TUNING=tet12: equal temperament. The scale it learns
// its folds' tension on is sung off the tempered pitches too (a third of its notes 15 cents high,
// a third as much low), as the tuning will ask.
//
// Its drama, hairpins and vibrato are the director's (the note's cue): the level through each
// note is the breath's pressure (PJ_SINGER_DRAMA_DB from pp to ff, 14; a swell on top), the
// vibrato the director's share of the singer's own (PJ_SINGER_VIB cents either way, 30, at
// PJ_SINGER_VIB_HZ, 5.4), beginning when the director says. Without a director the singer's own
// habit: the long notes' vibrato coming in late, no hairpins.
//
// Weighted and unweighted syllables (the author, 2026-11-26): a syllable is sung with weight (the
// breath pressed for it before it begins) or without (no new push: it rides on the breath of the
// one before, easing). The syllables fall into words (a scat figure is one: "doo-bah",
// "doo-dl-ah"), and each word has one weighted syllable:
//   - a word's last syllable is most often unweighted, a phrase's last one above all;
//   - a syllable on the bar's first beat is often weighted;
//   - the rest is the language's. Latin (the Baroque, Classical and Romantic styles): the syllable
//     before the last if it is long, else the one before that; a word of two, the first. English
//     (jazz, a ballad, bebop, folk): where speech has the stress, the content words' main
//     syllables, set on the strong beats and the melody's peaks; the others light and reduced, not
//     lengthened and not punched even on a longer note.
// The singer scats: its "content" is the syllables with a full vowel, its reduced ones the "ba",
// "dl", "dn", "um". (English words' own rules, for a singer of lyrics: two-syllable nouns and
// adjectives on the first, verbs and prepositions on the second; -tion, -sion, -ic: the syllable
// before; -cy, -ty, -phy, -gy, -al: two before the end; a compound noun on its first part, a
// compound verb on its second. puhuja's English reader has the dictionary's stresses.)
// In the mix (the author, 2026-11-26: a jazz lead vocal's natural intimacy, standing in the band's
// room; the practice of the mixing desk taken as a hint, done with the room we have):
//   - at the centre of the stage, in the hall every part shares (the choir's middle seat); two
//     lead singers a tenth of the stage either side;
//   - close: a microphone near the voice blended in, its direct and early sound PJ_SINGER_NEAR_DB
//     (6 dB) over what the hall's main microphones have of it, the reverberation it raises as it
//     was. The voice stays in front and the room blooms behind it, which a desk does with a
//     reverb's pre-delay;
//   - held level gently, as a hand on the fader would: 2 : 1 above PJ_SINGER_COMP_DB (-18 dB),
//     slowly (PJ_SINGER_COMP ratio; 1: none);
//   - (off: a reverberation plate of its own, a steel sheet's modes from 200 Hz to 6 kHz fed 50 ms
//     late. The hall does this better; PJ_SINGER_PLATE_DB -16 turns it on, PJ_SINGER_PLATE_T60,
//     PJ_SINGER_PLATE_PREDELAY.)
// Practised (./pajupilli -singer-practice, src/singer_data.h; PJ_SINGER_PRACTISED=0: not used):
// each note's trim by its vowel, and the way from note to note by the interval, slurred and direct.
// Stress in scat (the author, 2026-11-26) comes less from the lungs than from the larynx and the
// mouth, the three working apart. So a weighted syllable in the jazz styles also has: the folds
// pressed a little together (brighter, a longer closed phase: puhuja's Expr::adduct 0.85), the
// mouth a little more open, its stop consonant held longer and let go harder (the pressure
// built behind the closure, not in the chest), and only a brief, small pulse of breath at its
// beginning (1.5 dB over 60 ms; PJ_SINGER_PULSE_DB). An unweighted one has the folds let apart
// (1.25, a ghost note 1.4: breathy, darker). An accented short note before a rest is a "bop" or
// a "dat": closed by a stop.
// The play: the level and the colour swing through the song as two lightly damped springs (a
// differential equation, integrated over the notes), pushed at every phrase and harder when the
// phrase has been sung before, so a repeated phrase comes mf, then p, then f, in another colour,
// its accents elsewhere (src/jazzsinger.cc plan(); PJ_SINGER_PLAY).
// The syllables, after the great scat singers: d and b before "oo" and "ee" above all ("doo",
// "dee", "dih", "boo", "bee"), "dn" and "dm" for ghost notes, "dl" to connect; in bebop mostly d,
// with an l or a flipped r now and then; playing: "bibby bibby doo dap", "zoyt", "shah".
// A lexicon of the scat singers' words is drawn from where a word fits the notes (its stops on
// short notes, its sung consonants on quick ones, "dwee" and "oop" on a rise, "dow" on a fall), the
// common ones always, the rare ones as the play rises; a phrase sung again draws anew. Quick and
// unweighted syllables' vowels go towards the neutral vowel (puhuja's Expr::neutral). In swing the
// weighted syllables lie 18 ms behind the beat (PJ_SINGER_LAYBACK_MS).
// The shortest notes (under 0.2 s, PJ_SINGER_PLAIN_UNDER) are sung plainly, "doo-bah-dah" and its
// turns, most of them with the mouth left open (no closing consonant, the air let out), and carry
// no stress of their own: by the author's ear they were nervous otherwise.
// A classical singer keeps the jaw open throughout (PJ_SINGER_CLASSICAL_OPEN 0.3).
// Two schools of the one voice: the classical styles sing with the larynx low and a vibrato all
// through the note (5.8 Hz); the jazz styles, after the African traditions jazz singing comes
// from, with the larynx at speech level (PJ_SINGER_JAZZ_LARYNX -0.5 cm: brighter, forward) and a
// straight tone whose vibrato is a late ornament.
// No long note stands still (the author, 2026-11-26: "something should be changing -- the vowel
// color, the opening of the mouth, the lung pressure, air flow"): a note of 0.6 s or more develops,
// the breath, the mouth's opening, the folds' closure and the vowel's clarity moving together, the
// way the play is going there: growing if the level is on its way up, receding if on its way
// down, else out and back (a swell), rarely in and out again. PJ_SINGER_DEVELOP (1): how much.
// And rarely, where a scat note would be too long (1.3 s or more, about one in four, more when the
// play is up), it begins with a turn on its upper neighbour: up, up, the note, up, and home
// ("--_-____", 85 ms a step; PJ_SINGER_TURN 0: never).
// A man scatting holds a long note straight and lets the vibrato come about half-way through it
// (four times in five; from the note's beginning 15 times in a hundred; none but a trace at the
// very end 5 times), deeper over rich harmony (x 0.75 .. 1.35) and when little else plays (the
// soloist heard alone: x 1.3 down to 0.7 under a busy band). The director's depth still counts.
// PJ_SINGER_WEIGHT_DB (3): a weighted syllable's breath over an unweighted one's (0, with
// PJ_SINGER_REDUCE=0 and PJ_SINGER_STRESS_SCOOP=0: all syllables alike). By the author's ear,
// 2026-11-26: weighted is better.
#ifndef PAJUPILLI_JAZZSINGER_H_
#define PAJUPILLI_JAZZSINGER_H_

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "lyrics.h"
#include "rng.h"
#include "sing_finnic.h"
#include "sing_zh.h"
#include "sing_latam.h"
#include "sing_african.h"
#include "singline.h"

struct SingerTrim;  // (a practised note: src/singer_data.h)

namespace pajupilli {

struct IberiaPlan;  // (flamenco cante, fado: src/sing_iberia.h)

struct SoulPlan;  // (the blues, gospel and soul manner: src/sing_soul.h)
struct FormantAim;  // (the resonance aims: src/sing_formant.h)
struct TarabPlan;  // (the Arabic singer's manner over the maqam: src/sing_tarab.h)

struct SungNote {
  double on = 0, off = 0;  // s from the start of the rendering
  int key = 60, vel = 80;
  float accent = 0;        // the director's emphasis, -1 .. 1 (0: none given)
  bool phraseEnd = false;  // the director's phrase end
  bool sectionBreath = false;  // (JazzSinger::together: the singers sing on together here, and breathe before it as one)
  float cents = 0;         // its tuning against equal temperament (the singer's own: tune())
  // The director's reading of the note (src/director.h's cue; cued: one was given): the level at
  // its start and its end (0 pp .. 1 ff, 0.5 as written: the drama and the hairpins), a long
  // note's swell and where it peaks, the vibrato (x the singer's own depth and rate, and when in
  // the note it begins, s).
  // Where it falls in the bar: 1 the bar's first beat, 0.75 its middle in an even metre, 0.5 another
  // beat, 0.2 off the beat; < 0: not known.
  float beat = -1;
  // ... in quarter notes after the bar's first beat (< 0: not known), and a quarter note's length there (s).
  float inBar = -1, beatLen = 0;
  bool cued = false;
  float level = 0.5f, levelEnd = 0.5f, swell = 0, swellPeak = 0.5f;
  float vibDepth = 1, vibDelay = 0.25f, vibRate = 1;
  // How rich the harmony is under the note (0 a unison or an octave .. 1 five pitch classes or
  // more in the other parts), and how much the others play around it (their notes a second).
  float harm = 0.3f, busy = 4;
  // Its lyric syllable as the file gives it ("zo-": the word goes on; "": none, a melisma's note goes on with the
  // syllable before it). A part with lyrics sings its words (src/lyrics.h) instead of scat.
  std::string lyric;
  bool lent = false;       // its syllable another line's, lent to this one (a hymn's lower voices): sung as backing
  int velEnd = 0;          // the velocity a written hairpin reaches by its end (src/musicxml.cc; 0: none)
  bool reentry = false;    // a held note's piece after a breath taken inside it (setScore): its vowel on, begun softly
};

// A note of another part, as the singer hears it (its tuning: below).
struct HeardNote {
  double on = 0, off = 0;  // s from the start of the rendering
  int ch = 0, pitch = 60, vel = 80;
  int fam = 0;             // BandFamily (src/band.h)
  float cents = 0;         // its tuning, where known (another singer's under this one: JazzSinger::together)
  bool voice = false;      // another singer's note
};

class JazzSinger {
 public:
  enum Style { kJazz, kBallad, kBebop, kBaroque, kClassical, kRomantic, kFolk, kOpera, kAuto };
  // A style by its name (the style files' names: jazz, ballad, ...); kAuto: none of them.
  static Style styleNamed(const char* name);
  ~JazzSinger() { if (eachDump_) std::fclose(eachDump_); }
  JazzSinger() = default;
  JazzSinger(const JazzSinger&) = delete;
  JazzSinger& operator=(const JazzSinger&) = delete;
  // A style's licence for one layer (SingerDesign.md 6.4; src/singerstyle_data.h): its level (0 as written ...
  // 3 improvised) and its density, events a phrase. kAuto: jazz's.
  static int licenceOf(Style s, int layer, double* density = nullptr);
  // The part, and when the other parts' notes begin (how busy the accompaniment is around each
  // note). style kAuto: jazz, a ballad or bebop by how fast the part moves (PJ_SINGER_STYLE:
  // jazz, ballad, bebop, baroque, classical, romantic, folk).
  // heard: the other parts' notes (for the tuning; none: equal temperament).
  void setScore(std::vector<SungNote> notes, std::vector<double> others, std::vector<HeardNote> heard = {}, Style style = kAuto);
  // The cents each note is sung at against equal temperament, in the part's order (for the tests).
  std::vector<float> tuning() const;
  bool hasScore() const { return !phrase_.empty(); }
  // Whether it sings words (its notes had lyrics), and in which language.
  bool singsWords() const { return !lyr_.empty(); }
  const char* language() const { return lyricLanguageName(lang_); }
  // The next n samples (48 kHz, mono), in order from the start of the rendering.
  void render(float* out, int n);
  // Where the singer faces after the samples last rendered (SingerDesign.md 11.5, line row 24: the turn and the nod):
  // down (radians: positive bowed, negative lifted) and side (positive to the listener's right), from facing the
  // microphones; false: not turning (PJ_SINGER_POSE=0, or nothing sung yet).
  bool pose(double* down, double* side) const;
  // The chest's own sound in the n samples last rendered (SingerDesign.md 11.5: the trachea's walls through the chest,
  // a radiator of its own under the mouth), already in render()'s output; null: none (PJ_SINGER_CHEST off).
  const float* chestBlock() const { return chestBlk_.empty() ? nullptr : chestBlk_.data(); }
  static bool chestOn();
  // The plate's return for the n samples last rendered, added to the part's two channels.
  // side: -1 .. 1, where the singer stands (a duet's two a little apart).
  void halo(float* l, float* r, int n, float side = 0);
  // What it sings, a phrase a line: "doo bah doo wee | ..." (for the log and the tests).
  std::string words() const;
  // ... as words, the weighted syllables in capitals: "DOO-bah DAH doo-DL-ah".
  std::string weighted() const;
  int transposed() const { return shift_; }  // semitones the part was moved by (octaves)
  // The part moved by this many semitones instead of the singer's own choice (before setScore).
  // The notes are then sung where they fall, also outside the range the voice holds steadily.
  void setShift(int semitones) { asked_ = true; shift_ = semitones; }
  bool shiftAsked() const { return asked_; }
  // The voice: profondo (basso profondo), bass, baritone, tenor, countertenor, contralto (alto), mezzo, soprano, coloratura
  // (before setScore; not set: the one whose range holds the part best). false: no such voice.
  bool setVoice(const std::string& name);
  const char* voiceName() const;
  // What the singer is told of its place in the band (before setScore): the part was written for a bass
  // instrument; a solo line (an instrument or another singer) sounds in a higher register. With either of the two a
  // basso profondo or a bass sings a plucked bass's syllables ("dum", "dzum", "djum", "tzum": plan()).
  void setBassPlace(bool bassPart, bool soloAbove) { bassPart_ = bassPart; soloAbove_ = soloAbove; }
  // How many lead singers sing the piece: one of three or more is a choir's singer, not a soloist (its vibrato).
  void setEnsemble(int singers) { ensemble_ = singers; }
  // What the piece is called (its title, names and file's path; before setScore): a Latin American manner is
  // recognised by it and the words' language (src/sing_latam.h). latam(): the manner chosen (after setScore).
  // name: the same without the path's folders, for what a folder's name must not decide (a yodel).
  void setAbout(const std::string& about, const std::string& name) { about_ = about; name_ = name; }
  const LatamPlan& latam() const { return latam_; }
  bool singsBass() const { return bassSyl_; }
  // Which singer of the rendering this is (before setScore; 0: the first, or the only one): the choices drawn by
  // lot (syllables, modes, vibrato, colours) and the voice's noise and drift are then its own. Without it two
  // singers draw the same at the same note of their parts.
  void setSinger(int k) { salt_ = uint32_t(k); }
  // Its share of an African choir's manner (before setScore; src/sing_african.h).
  void setManner(const SingManner& m) { manner_ = m; }
  // A harmony singer beside a lead (before setScore; the lead's score set first): on every note it
  // begins together with the lead (within 20 ms) it sings the lead's syllable and follows the lead's
  // play (level, colour, mischief), so the two sing one word in two parts; its own notes elsewhere.
  void follow(const JazzSinger* lead) { lead_ = lead; }
  // Singers of several parts keep one clock (before setScore): this one takes `first`'s lean (leanClock) instead of
  // finding its own: on a note the two begin together the same, between them what lies between.
  void shareClock(const JazzSinger* first) { clockLead_ = first; }
  // The file's pitch wheel on the part: (s from the start of the rendering, cents), in time order, each in force
  // until the next. Sung as it says (PJ_SINGER_BEND, 1; 0: not read, as before 2026-12-04): the pitch line follows
  // it, its steps rounded by the voice as every pitch change is.
  void setBend(std::vector<std::pair<double, float>> b) { bend_ = std::move(b); }
  // The notes as the singer will sing them (after setScore: one voice, moved by its octaves).
  const std::vector<SungNote>& sung() const { return note_; }
  // Ensemble call order: call setScore() on every singer first, then together() (which may re-plan parts via
  // setScore() and clears any prior meet()/blend() state), then meet() and blend().
  // Two singers' vibratos finding each other on a note they hold together (VibratoWheel.md 7; the author,
  // 2026-12-01: "it can be fun when two singers lock their vibratos"). After both have their scores and
  // before either sings: looks through the notes the two hold together with a vibrato each, chooses some
  // (the piece's last always, a phrase's last one in two, others one in four; PJ_SINGER_MEET x those,
  // 0: never), and on each has both drawn to one wheel turning at the middle of their two rates. With 2 s
  // or more of shared vibrato they find each other in the hearing; with less they are drawn from the
  // notes' beginning, before either vibrato is in, and come in together. Never exactly: each of the two
  // voices' rates wanders (PJ_SINGER_VIB_WANDER, 4 %), and the pull only keeps them near each other. Returns how many.
  static int meet(JazzSinger& a, JazzSinger& b, uint64_t seed);
  // A quartet's vibrato on the notes it holds together (the owner, 2026-12-08: "if singing in harmony with the same
  // note in SATB quartet, everyone else can ramp down vibrato amplitude by 20 % but soprano only 5 %"). For three
  // or four singers: a note of 0.4 s or more through which every other singer sings too (0.7 of it or more) has its
  // vibrato eased down over its first PJ_SINGER_HARMONY_RAMP seconds (0.5) to PJ_SINGER_HARMONY_VIB (0.8) of its
  // extent, the highest voice's to PJ_SINGER_HARMONY_VIB_TOP (0.95); a note sung alone or against moving parts keeps
  // the whole of it. These singers then leave the choir's general share (PJ_SINGER_CHOIR_VIB) aside. Returns the
  // notes eased. (PJ_SINGER_HARMONY_VIB=0: not done, the choir's share as before.)
  static int blend(const std::vector<JazzSinger*>& singers);
  // Singers hear each other's notes: the balance and the roles, the harmony, the tuning from the lowest voice up
  // (src/jazzsinger.cc). Called once after every singer's setScore(), and before meet() and blend(). Returns the notes whose pitch moved.
  static int together(const std::vector<JazzSinger*>& singers);
  std::string range() const;  // "C4-C6"
  int outside() const { return outside_; }  // notes outside the voice's range as sung

  // How the voice goes from one note to the next, as practised (-singer-practice): when the pitch
  // leaves the first note (ms before its end) and when it is on the second (ms after its
  // beginning), how far it aims past the second at first (cents, in the leap's direction) and for
  // how long (ms), and the breath eased or pressed at the arrival (dB, fading over 80 ms).
  struct Way { float leaveMs = 35, arriveMs = 35, over = 0, overMs = 60, dipDb = 0; };
  // The practice (./pajupilli -singer-practice): as the winds practise their slurs and starts
  // (tools/slurs.py), each voice sings every note of its range on every vowel until the vowels
  // agree: the pitch trimmed onto the note, the breath set so that every vowel is as loud on a
  // pitch as the others (a loud vowel on less breath: the least effort), a vowel opened where the
  // pitch climbs past its first resonance. Then every interval, slurred (vowel to vowel) and
  // direct (a consonant between), a note sung again and a note begun after a rest, each into notes
  // of 0.12, 0.2, 0.27, 0.35 and 0.6 s as a song has them (the author, 2026-11-27: "the singers for
  // voice-lead could practice intervals and slurs"), up and down, from every sixth note of the
  // range, on four occasions (other vowels, another consonant, unweighted): sung plainly and
  // heard, then sung again aiming past the note by what was missed, fading; the aim kept if the
  // note is clearly nearer its pitch for it on the whole and on no occasion much further. Used in a song
  // under PJ_SINGER_WAYS.
  // (PJ_SINGER_PRACTICE_ONLY=ways: these alone, the notes left as they are in the file;
  // PJ_SINGER_PRACTICE_VOICE: one voice; PJ_SINGER_PRACTICE_OUT: write here instead of outPath;
  // PJ_SINGER_PRACTICE_JOBS: how many processes.)
  // Writes src/singer_data.h (jobs processes; 0: one a core). Returns 0 if it went well.
  static int practise(const char* outPath, int jobs);
  // The dynamics practice (./pajupilli -singer-dynamics; SingerDesign.md 5.3, PracticingSinging.md 4): each voice
  // (PJ_SINGER_PRACTICE_VOICE: one; else the mezzo and the baritone) sings a held "ah" on every key of its
  // range at eleven breath pressures from a tenth to 2.6 times the usual, in the classical school, through the
  // singing's own path; the level and the brightness it comes out at are written to src/singerdyn_data.h. With
  // that table a wanted level becomes the pressure that gives it (PJ_SINGER_DYN).
  static int practiseDynamics(const char* outPath);
  // The vowels' practice (./pajupilli -singer-vowels): each vowel the words' readers know (French's u, eu and nasal
  // vowels, German's ü and ö, the English ones ...), as the words sing it, held on every key of the mezzo and the
  // baritone at the usual breath; its level against the practice's "ah" is written to src/singervowel_data.h, and a
  // sung word's vowel is evened by its own row there instead of the nearest of the six of src/singerdyn_data.h.
  static int practiseVowels(const char* outPath);
  // A held note for a practice kept outside this file (the resonance aims', src/sing_formant.h): `voice`'s `key` on
  // the vowel `nucleus` (a e i o u) for `secs` at the breath pressure `press`, as the dynamics practice sings
  // it. aim: the practice's hold on the mouth's shape (null: none). vowelAt: where the vowel begins in the sound
  // returned (s); lo, hi: the voice's range. firstAt: where the vowel came in a first, learning pass (< 0: not
  // known, the pass is sung and it is written; else the pass is left out). word, lang: sung on this word, read in
  // this language (a LyricLang; null: the bare vowel), and then sig, code: its vowel as the vowels' practice
  // numbers it and its letter. Empty: no such voice.
  static std::vector<float> heldNote(const std::string& voice, int key, char nucleus, float press, double secs, FormantAim* aim, double* vowelAt, int* lo, int* hi, double* firstAt = nullptr, const char* word = nullptr, int lang = -1, int* sig = nullptr, char* code = nullptr);
  // The intonation practice (./pajupilli -singer-intonation [voice ...]; SingerDesign.md 17): each voice named (none:
  // PJ_SINGER_PRACTICE_VOICE, else the mezzo and the baritone; "all": every voice) sings a held note on every key
  // of its range, on each of the vowels "auoie@" and at eleven breath pressures, with its ear off, and in rounds
  // moves the folds' tension until the note is in tune by itself. The tension found (cents) is written to
  // src/singerintone_data.h, the other voices' rows there kept; in a song it is the tension known beforehand for
  // the key, the vowel and the breath of each moment (PJ_SINGER_INTONE), the ear left on for what remains.
  // Begins from nothing each time. PJ_SINGER_INTONE_PROBE=1: sings with the table as built in and prints what is
  // left, writing nothing. Returns 0 if it went well.
  static int practiseIntonation(const char* outPath, const std::vector<std::string>& voices);

  // One note's syllable. cons: up to two consonants before the beat ('d', 'b', 't', 'p', 'k', 'g',
  // 'l', 'w', 'j', 'n', 'm', 's'; 0: none); nucleus: what is sung on the note ('a' ah, 'u' oo,
  // 'o' oh, 'i' ee, 'e' eh, '@' the neutral vowel, 'E' the diphthong ei, 'l' and 'n': a sung
  // consonant, "dl", "dn"); coda: a consonant closing it ('m' of "um"; 0: none).
  struct Syllable { char cons[3] = {0, 0, 0}; char nucleus = 'a'; char coda = 0; };

 private:
  struct Phrase {
    int first = 0, count = 0;  // its notes
    double start = 0;          // where its sound begins in the rendering (s), once rendered
    double lead = 0;           // ... and how long before its first beat that is (the breath, the consonant)
    double breath = 0;         // ... and how much of its beginning is the breath in (s)
    double airSecs = -1;       // planAir(): the breath in before it, s (< 0: the voice's own) ...
    double holdSecs = 0;       // ... held after it, silent, before the phrase's first sound (a plosive breath taken at the release)
    double airLitres = 0;      // ... the air it takes in ...
    double fill0 = 0, fill1 = 0;  // ... and the lungs after it and at the phrase's end, of the vital capacity
    std::vector<float> pcm;
    std::vector<float> chest;  // (the chest's own sound beside pcm: PJ_SINGER_CHEST)
    bool done = false;
  };
  void plan(Style style);
  void tune(std::vector<HeardNote> heard);
  void sing(Phrase& p);
  std::vector<float> take(const Phrase& p, const std::vector<double>& vowelMs, const std::vector<double>& restMs,
                          const std::vector<double>& sungAt, std::vector<double>* vowelAt, double* lead) const;
  // A note's vibrato as the singer will make it (len: its sung length, s): the depth (cents; 0: none), when in
  // the note it begins (s), its rate (Hz), and whether it begins slower and quickens.
  // origin: who placed the vibrato (SingerDesign.md 3.3): the reading, the notes, the singer's convention (a straight
  // start) or its licence (a man's scat placement).
  void vibOf(int index, double len, double* depth, double* delay, double* hz, bool* quicken, bool* straightOut = nullptr, Origin* origin = nullptr) const;
  // Whether the style lets a gesture of this origin on this layer in (6.4): a convention needs the layer's level
  // 1, the licence 2, the improvised 3; the others always.
  bool licensed(Origin o, int layer) const;
  // A meeting (meet()): on note `note`, from `from` to `to` (s of the rendering), the vibrato drawn with `pull`
  // to a wheel of `hz` whose odometer is 0 at `from`.
  struct Meet { int note; double from, to, hz, pull; };
  std::vector<Meet> meets_;
  std::vector<float> togetherVib_;  // (blend(): by note, the share of its vibrato's extent it eases to; empty: not one of a quartet)
  bool partnered_ = false;  // (another lead singer in the piece: meet() was called with it)
  // The trained throat's share (0: the plain throat): the classical schools', not jazz's, folk's or a tradition's own
  // manner's (src/jazzsinger.cc throatKnob; PJ_SINGER_THROAT).
  double throat() const;
  FinnicManner finnic_;  // (Finnish and Estonian words: the manner, src/sing_finnic.h)
  ZhManner zh_;  // (Mandarin words: the Chinese manner, its tones and ornaments, src/sing_zh.h)
  const JazzSinger* lead_ = nullptr;  // (follow(): the lead this one sings harmony with)
  const JazzSinger* clockLead_ = nullptr;  // (shareClock(): the singer of another part whose clock this one keeps)
  std::vector<std::pair<double, float>> bend_;  // (setBend())
  float bendAt(double t) const;
  // (follow(): for each note, the lead's note begun with it, -1: none)
  std::vector<int> withLead() const;
  std::vector<SungNote> note_;
  std::vector<Syllable> syl_;
  // The words (a part with lyrics): the syllables in order, and for each note the syllable it sings (-1: none),
  // whether it begins it (else a melisma goes on with it) and whether it is the syllable's last note (its closing
  // consonants sung there).
  void setLyrics();
  std::vector<LyricSyl> lyr_;
  std::vector<int> syllOf_;
  std::vector<char> newSyl_, lastOfSyl_;
  LyricLang lang_ = LyricLang::kGerman;
  void weigh(Style style);
  // The line (src/singline.h; SingerDesign.md 3, 4.1): what the singer means over the whole part, solved once
  // before it is sung. Its rows in use: L (the director's levels, hairpins and swells as gestures; a level
  // changed at once between two notes as a jump), W (each syllable's push), the vibrato's urge and extent, and
  // the mouth's opening.
  void buildLine();
  void developOf(int index, double len, double* amp, int* kind) const;  // (a long note's own development: how much, which way)
  bool developOnLine() const;  // (... its level a part of the line's L: buildLine)
  void planAir(std::vector<double>* endFill = nullptr);  // the lungs through the part: each phrase's air, each breath's depth and length
  // What the reading finds before the line is built: the dissonances leaned on, each phrase's goal and how sure
  // it is, and the singer's clock (the notes' beginnings moved against the written times; clock_: by how much, s).
  void findLeans();
  void findGoals();
  void leanClock();
  struct Goal { int phrase, note; double sure; };
  std::vector<Goal> goal_;
  std::vector<char> leanOn_;
  std::vector<float> clock_;
  // The mouth's opening a note asks for by its pitch and the school (the line's open row's target).
  float mouthOf(int index) const;
  // (setScore: what the singer hears of the others at each note, as a level against its usual one in the piece,
  // dB; and the piece's own middle mark, as the part's median velocity)
  std::vector<float> heardDb_;
  float midVel_ = 80;
  std::vector<float> diss_;  // (setScore: how dissonant each note is against the other parts under it, 0 .. 1)
  std::vector<char> released_;  // (buildLine: the note is let go at its end, PJ_SINGER_RELEASE)
  std::vector<char> vibOn_;  // (buildLine: each note's vibrato goes on into the next note, no easing at its end)
  SingLine line_;
  // (the practice's trials: a way for every change of note, a trim for every note, or nothing practised used at all)
  const Way* tryWay_ = nullptr;
  int tryWayAt_ = 1;  // (which note of the phrase the way tried leads into)
  float forcePress_ = 0;  // (the dynamics practice: the breath's pressure, in place of the level's)
  void hearOthers(const std::vector<HeardNote>& heard);
  void readHarmony(const std::vector<HeardNote>& heard);
  void initScratch(int vi, Style style, int n, float weight = 0.5f);
  std::vector<char> backing_;  // (together(): by note, sung as backing under a line on its own words)
  // (setScore's own score, kept for together() to plan the part again with the section's breaths; and from the plan,
  // each note's written beginning and end and the notes a phrase begins on)
  struct ScoreIn { std::vector<SungNote> notes; std::vector<double> others; std::vector<HeardNote> heard; Style style = kAuto; };
  ScoreIn scoreIn_;
  std::vector<double> wrOn_, wrOff_;
  std::vector<int> breathAt_;
  std::vector<char> lastResort_;  // (plan(): by note, a phrase begun there only for a line past 10 s with no better place)
  bool clockHad_ = false;  // (setScore: the shared clock's first part had its clock then)
  static int breatheTogether(const std::vector<JazzSinger*>& s);
  // (together(): the section's end for a note before a silence, s on the notes' clock; -1: the note's own)
  std::vector<double> cutAt_;
  static int cutTogether(const std::vector<JazzSinger*>& s);
  // (together(): where the singer breathes inside its notes held longer than a breath, s as the score gives them;
  // empty: each such note's breaths evenly its own)
  std::vector<double> holdBreaths_;
  static int staggerHolds(const std::vector<JazzSinger*>& s);
  std::vector<float> tunedCents_;  // (setScore: each note's cents from the tuning alone)
  std::vector<float> forwardDb_;  // (setScore: dB a note comes forward among the other voices: an entry alone, the dissonance)
  std::vector<HeardNote> heardKept_;  // (setScore: the others' notes, for what the harmony does under a long note)
  mutable std::vector<float> lungTrace_;  // take(): the voice's lungs every 0.1 s of its sound (cm^3)
  int forceLang_ = -1;  // (the vowels' practice: the words' language, a LyricLang; -1: guessed from the words)
  bool dynVowelOff_ = false;  // (the dynamics practice: the vowels not evened, as they come)
  // (the intonation practice: the ear off; the folds' tension known beforehand set to forceIntone_ cents in place
  // of the table's; the colour's shelf on the flow, dB)
  bool earOff_ = false, intoneForce_ = false;
  float forceIntone_ = 0, forceTilt_ = 0;
  bool plainBreath_ = false;  // (the intonation practice: the breath at forcePress_ outright, the line's support and the pulse not on it)
  float forceWant_ = 0;  // (the dynamics practice: the level meant, dB from the mezzo forte, that the registers' squeeze goes by)
  bool practiseLoss_ = false;  // (... and the squeeze's loss left unpaid: it is what is measured)
  float forceAdduct_ = 1, forceOpen_ = 0;  // (the practice's probes: x the folds' opening, + the mouth's)
  const ::SingerTrim* tryNote_ = nullptr;
  bool tryNoteSet_ = false, plain_ = false, noLevel_ = false;
  std::vector<float> weight_;    // each syllable's weight, 0 (unweighted) .. 1
  std::vector<char> wordStart_;  // it begins a word
  std::vector<double> others_;
  std::vector<Phrase> phrase_;
  bool bassPart_ = false, soloAbove_ = false, bassSyl_ = false;
  int askedVoice_ = -1;  // (setVoice(): requested voice; -1: chosen automatically in plan())
  int voice_ = -1;  // (index into the voices; -1: not chosen yet)
  Style style_ = kJazz;  // (as planned)
  std::vector<float> play_, bright_, mischief_;  // the play at each note: level, colour, mischief (plan())
  std::vector<char> flip_;                       // ... its phrase's accents moved off the beat
  std::vector<char> again_;                      // ... how many times its phrase was sung before
  std::vector<float> playV_, brightV_;           // ... which way the level and the colour are moving there
  int shift_ = 0, outside_ = 0;
  bool asked_ = false;
  long at_ = 0;  // samples rendered
  // (the turn and the nod, turn(): the phrase it is on, the side it turns to, how long it has sung or rested, the drift's
  // phase, the pose's two followers each way and whether it has begun)
  void turn(int n);
  int turnPhrase_ = -1;
  double turnSide_ = 0, turnOn_ = 0, turnRest_ = 1e9, turnDrift_ = -1, turnDown_[2] = {}, turnSideS_[2] = {};
  bool turning_ = false;
  Rng turnRng_;
  size_t next_ = 0;  // the first phrase not yet sung
  std::vector<float> ahead_;  // the sung sound: from at_ on at ahead_[head_]
  // The chest apart (SingerDesign.md 11.5, "the chest is heard"; PJ_SINGER_CHEST): its sound laid out as ahead_ is, the
  // block's last given (chestBlock()), and a take's (take(), for sing()).
  std::vector<float> aheadChest_, chestBlk_;
  mutable std::vector<float> takeChest_;
  size_t head_ = 0;
  struct Plate;
  std::shared_ptr<Plate> plate_;
  std::FILE* eachDump_ = nullptr;  // (PJ_SINGER_DUMP_EACH)
  std::vector<float> sent_;  // the voice as rendered, waiting for halo()
  double compEnv_ = 0;
  std::shared_ptr<void> bank_, headBank_;  // the resonators after the voice (render())
  std::shared_ptr<const struct WestAfricanManner> wa_;  // (setScore: the jeli's or Yoruba song's manner and the words' tones, src/sing_westafrican.h; null: none)
  uint32_t salt_ = 0;
  double lastEnd_ = -1e9;  // when the last phrase's last note ended (s)
  mutable std::vector<double> wantOf_;  // take(): each note's level meant at its middle, dB against the voice's mezzo forte (NaN: none)
  mutable std::vector<double> lmBegin_, lmVowelEnd_;  // take(): where each note's word began (its first consonant) and its vowel ended in the sound (s; -1: not known)
  // The style's row of the cascade (src/singerstyle_data.h, from singer/styles/*.style): its licence, what it never
  // adds, its values.
  const struct SingerStyleRow& styleRow() const;
  bool speechSchool() const;
  double openShare(int key) const;  // the share of the vowels' opening towards "ah" a note of this key takes (words: by pitch)
  // How performed the file already is (SingerDesign.md 6.4): what it holds itself, the singer does not add again.
  bool perfTime_ = false, perfGrace_ = false;  // its notes off the grid; its own grace notes
  bool bentNear(double t) const;               // its own pitch bend within 150 ms of t
  double noseOpen() const;  // the port to the nose through the vowels, cm^2 (French, soul; 0: shut)
  double twang() const;     // the larynx tube narrowed to this, cm^2 (soul, gospel; 0: not)
  mutable std::vector<double> consFit_;  // sing() to take(): each note's opening consonants' length factor (the rehearsal: crowded ones made quicker; empty: 1)
  mutable std::vector<double> sungLen_;  // take(): how long each note's word sounded in the sound it returned, from its vowel's beginning (s; -1: not known)
  int ensemble_ = 1;
  std::shared_ptr<class HindPlan> hind_;  // (a raga's gestures, src/sing_hindustani.h; null: none)
  std::string about_, name_;  // (setAbout)
  std::shared_ptr<const struct RussianManner> russian_;  // (Russian or Church Slavonic words in the Orthodox choir's or the romance's manner, src/sing_russian.h; null: none)
  std::shared_ptr<class JapanManner> japan_;  // (Japanese words in the min'yÅ or enka manner, src/sing_japan.h; none: as before)
  LatamPlan latam_;    // (a Latin American manner, src/sing_latam.h; kind kNone: the default)
  mutable bool inSong_ = false;  // (sing(): a phrase of the song, with the head's resonances in the voice; a practice's take is without, as its tables were made)
  mutable bool dry_ = false;  // take(): a silent rehearsal: the voice plans the sounds' times and makes no sound (sing())
  mutable double breathEnd_ = 0;  // take(): where the breath in ends in the sound it returned (s)
  SingManner manner_;  // (setManner: an African choir's manner, src/sing_african.h; kind kNone: the singer as it is)
  std::shared_ptr<TarabPlan> tarab_;  // (plan(): the tarab manner's plan, src/sing_tarab.h; none: not such a piece)
  // The vocal fry (M0) planned on the notes (planFry; SingerDesign.md 3.5, step 6): a creaky onset (its amount and
  // seconds), a creaky release (the same, at the end), and a creaky colour all through a note under the voice's range.
  struct Fry { float on = 0, onS = 0, end = 0, endS = 0, hold = 0; };
  std::vector<Fry> fry_;
  bool paletteRows_ = false;  // (buildLine put the scat styles' press and speech on the line's rows)
  // The whistle mechanism (M3) on a coloratura's top notes (planFry; each note's amount, 0 .. 1) and its sound
  // (whistleShape: the voice over the fundamental let down, the flow nearly a sine).
  std::vector<float> whistle_;
  void whistleShape(const Phrase& p, std::vector<float>* pcm) const;
  void planFry();
  float fryAt(int note, double t) const;
  std::shared_ptr<SoulPlan> soul_;  // (setScore: the blues, gospel or soul manner's plan, src/sing_soul.h; none: not such a piece)
  std::shared_ptr<const IberiaPlan> iberia_;  // (setScore: the cante's or the fado's manner, src/sing_iberia.h; none: null)
  int delivery_ = 0;          // (chooseDelivery: the director's delivery, singer/deliveries.table's row; 0 neutral)
  std::string deliveryWhy_;
  void chooseDelivery();
  const struct SingerDelivery& delivery() const;  // (that row)
  std::shared_ptr<const struct RegisterPlan> reg_;  // (setScore: the registers' plan or a yodel's, src/sing_registers.h; null: the folds as before)
  std::shared_ptr<FormantAim> fmt_;  // (heldNote: the resonance aims' practice's hold, src/sing_formant.h; null: none)
};

// The words as they were sung, for -out_mp4's karaoke: every sung note that carries a syllable of the text, when
// its vowel began in the rendering and how long it sounded (a melisma's further notes lengthen their syllable).
struct KaraokeSyl {
  double at = 0, len = 0;   // s
  std::string text;         // the syllable as the score has it
  bool word = false;        // begins a word
  bool phrase = false;      // begins a phrase (a breath before it)
  uint32_t singer = 0;      // which singer (setSinger; 128 and over: a lead's harmony singer)
  int key = 60;             // its note
  std::string voice;        // the singer's voice ("mezzo", "tenor", ...)
};
// All of them so far, by singer and time. (Gathered as the phrases are sung; safe from any thread.)
std::vector<KaraokeSyl> karaokeSyllables();

// Whether the classical schools sing with the trained throat (JazzSinger::throat; PJ_SINGER_THROAT=0: not).
bool singerThroatOn();

}  // namespace pajupilli

#endif  // PAJUPILLI_JAZZSINGER_H_
