// The lead singer's two Iberian manners: flamenco cante and Portuguese fado (2026-12-08; SingerDesign.md 17,
// research/singing_flamenco_fado.md). The manner is a reading of the part made before the singer plans it: notes
// are added (a melisma's, a voltinha's), moved (the fado's rubato inside the bar, the cante's floating over the
// compás) and given their levels and swells; then a few things are asked of the voice as it sings (the tuning of
// the Andalusian cadence's degrees, the vibrato's kind, the glottal pulse of a melisma's notes, the pressed tone,
// the slide into a stressed note from below, the clean cut of the last note).
//
// Cante (PJ_SINGER_IBERIA=cante; else Spanish words and a palo in the score's title or names: soleá, seguiriya,
// bulerías, fandango, tangos, tientos, alegrías, malagueña, saeta, cante, flamenco ...):
//   - the quejío: a long "ay" begins strong and straight and breaks into a melisma, turns by step around its note;
//   - a long stressed syllable is spun the same way; a fall of a third or more into a phrase's last note is a
//     terraced run down the mode's steps, each step touched again from the one above;
//   - each of a melisma's notes is short and begun from the glottis: the breath dips and the folds press for an
//     instant at its beginning (no smooth legato);
//   - the Andalusian cadence's degrees (the mode found from the part: its last note the tonic, a half step over it
//     in use): the second (F over E) and the third (G) sung high on the way down, the second unstable (it sinks
//     through the note); on held notes, not a melisma's quick ones; the guitar stays tempered;
//   - a pressed, tense tone on high breath (the folds together, the larynx at speech height); no vibrato: a
//     straight tone with a slow wide wobble at the end of a held note;
//   - the compás: in the bound palos (soleá, bulerías, alegrías, seguiriya, tangos, tientos) the voice floats (its
//     notes a little late or early by a slow wander) and lands on a phrase's last note as written (the closing
//     accent, the soleá's 10); in the free ones (fandango, malagueña, saeta, granaína, taranta, toná, martinete)
//     the long notes are stretched and the short ones hurried within the phrase, its ends kept.
// Fado (PJ_SINGER_IBERIA=fado; else "fado" in the score's title or names, or Portugal's Portuguese over plucked
// strings alone in a minor key):
//   - the rubato inside the bar (estilar): a bar's stressed syllable stretched and the notes after it caught up,
//     the bar's first note and the next bar in their places;
//   - voltinhas: a quick turn of two to four notes on a stressed syllable, and before a phrase's last note;
//   - a long note held straight, then a quick and wide vibrato with a swell; the stressed syllables slid into
//     from below; each phrase from a half-whispered beginning to its peak; the last phrase slowed, its last note
//     held and cut off cleanly.
// PJ_SINGER_IBERIA=0: neither (the score's school as before). The knobs are in src/sing_iberia.cc.
#ifndef PAJUPILLI_SING_IBERIA_H_
#define PAJUPILLI_SING_IBERIA_H_

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace pajupilli {

struct SungNote;
struct HeardNote;

struct IberiaPlan {
  enum Manner { kCante = 1, kFado = 2 };
  int manner = 0;
  bool libre = false;      // cante: a free palo
  std::string palo;        // cante: the palo found ("": none named)
  int tonic = -1;          // the mode's tonic, a pitch class (-1: not found)
  bool phrygian = false;   // the Andalusian mode found on it
  // By the note (the part as the singer has it after iberiaRead):
  struct Note {
    bool orn = false;        // a melisma's or a voltinha's note: begun from the glottis (cante), quick
    bool ornFirst = false;   // ... the note the ornament leaves from (no pulse at its beginning)
    float wobble = 0;        // cante: the wobble at a held note's end, cents (0: none)
    float vib = -1;          // fado: the long note's vibrato, x the singer's own depth (< 0: the manner's plain one)
    float scoop = 0;         // cents under the note at its beginning (fado's slide from below)
    float unstable = 0;      // cante: cents the note sinks by through its length (the second degree)
    float cents = 0;         // the degree's inflection, on top of the singer's tuning
    float air = 0;           // fado: how breathy (a phrase's beginning), 0 .. 1
    bool cut = false;        // the piece's last note: cut off cleanly
    bool straight = false;   // the quejío's first part: strong and straight
  };
  std::vector<Note> note;
  uint32_t singer = 0;
};

// Reads the part (one voice, in time order, a note ending where the next begins at the latest) and rewrites it in
// the manner recognised; nullptr and the notes untouched when there is none. `heard`: the other parts' notes.
// Says what it chose on stderr (once a singer).
std::shared_ptr<const IberiaPlan> iberiaRead(std::vector<SungNote>* notes, const std::vector<HeardNote>& heard, uint32_t singer);

// The degrees' inflections on the notes' tuning (after the singer's own tuning).
void iberiaTune(const IberiaPlan& plan, std::vector<SungNote>* notes);

// A note's vibrato in the manner (len: its length, s): depth cents, delay s, rate Hz.
void iberiaVibrato(const IberiaPlan& plan, int index, double len, double ownDepth, double* depth, double* delay, double* hz, bool* quicken);

// What the voice is asked at tin s into note `index` (len s long): cents added to its aim, the breath's pressure
// and the folds' opening multiplied.
void iberiaVoice(const IberiaPlan& plan, int index, double tin, double len, float* aim, float* breath, float* adduct);

// The larynx's height for the manner, cm (0: the classical school's low one).
float iberiaLarynx(const IberiaPlan& plan);

// Whether the Spanish words are sung with Andalusian diction (src/lyrics_andaluz.h asks): the cante's.
bool iberiaCanteAbout(const std::string& about, std::string* palo);

}  // namespace pajupilli

#endif  // PAJUPILLI_SING_IBERIA_H_
