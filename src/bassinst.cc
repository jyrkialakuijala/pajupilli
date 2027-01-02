#include "bassinst.h"
#include "sullevels_data.h"
#include "heard.h"

#include <algorithm>
#include <array>
#include <complex>
#include <cmath>
#include <numeric>
#include <cstring>
#include <iterator>

#include "band.h"
#include "cellobowpush_data.h"
#include "director.h"
#include "knob.h"
#include "popmode.h"
#include "rng.h"
#include "slurs.h"
#include "songclock.h"
#include "vmath.h"
#include "maqam.h"
#include "movers.h"
#include "room.h"

namespace pajupilli {

namespace {

// E1 .. G4 (MIDI 28 .. 67): every note is a string and a place on it. Above,
// to C6 (MIDI 84): harmonics.
const NoteInfo kBassNotes[64] = {
#define N {"", 1}
    N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N,
    N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N,
    N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N
#undef N
};
const Design kBassDesign = {nullptr, 0, nullptr, 0, kBassNotes, 0, 0, false, nullptr, 0, {}, {}};
const NoteInfo kPianoNotes[88] = {
#define N {"", 1}
    N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N,
    N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N,
    N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N,
    N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N
#undef N
};
const Design kPianoDesign = {nullptr, 0, nullptr, 0, kPianoNotes, 0, 0, false, nullptr, 0, {}, {}};
// (the open strings and the top of the stopped notes are the instrument's: BassSpec::open, top;
// the bass E1 A1 D2 G2 and G4)
const int kThumbVel = 45;  // up to this velocity: the thumb
const int kFlatVel = 72;   // up to this: the flat finger; above: the stacked pull

// A string player tunes a stopped note by ear, to ring with the open strings (spectral tuning):
// where one of its first six overtones can meet one of an open string's, within 15 c of equal
// temperament, the note goes there (the simplest such meeting, then the nearest); else it stays
// equal-tempered. (E on the viola rings with the open A as a fourth, +2 c; F with the C as a
// fourth's octave, -2 c; the open strings stay as tuned, in pure fifths.)
double ringCents(const BassSpec& sp, double fEt) {
  // Rung with an open string by octaves, fifths and fourths only: a just third or sixth (a ratio
  // with a 5) would put the note 14 c off the scale (F#4 over the open D 16 c flat), and a string
  // player takes thirds high if anything, never that low (PJ_RING_FIVE 1: as before).
  static const bool kFive = knob("PJ_RING_FIVE", 0.0) > 0;
  double best = 0, bestScore = 1e9;
  for (int o = 0; o < 4; ++o)
    for (int m = 1; m <= 6; ++m)
      for (int n = 1; n <= 6; ++n) {
        if (std::gcd(m, n) != 1 || (!kFive && (m == 5 || n == 5))) continue;
        const double dev = 1200 * std::log2(sp.strings[o].f0 * m / n / fEt);
        const double score = std::fabs(dev) + 2.0 * (m + n);
        if (std::fabs(dev) <= 15 && score < bestScore) bestScore = score, best = dev;
      }
  return best;
}

// (the offset to ring with the open strings as the finger is placed, cents; none in a maqam)
double ringPlaced(const BassSpec& sp, double fEt) {
  static const double kRingTune = knob("PJ_RING_TUNE", 1.0);
  return tunedToMaqam() ? 0.0 : kRingTune * ringCents(sp, fEt);
}

// The stop's lift at the top of the violin and the viola (semitones): not a pitch meant but the length's own correction.
double topLift(const BassSpec& sp, int semis) {
  // Top-register stopped-string compliance offset (PJ_TOP_STRING_TUNE=1, OrchestraReview L69):
  // extreme high stops (semis >= 19, violin C#7/D#7 and viola F6/G6) lose 5-7 c to bridge/board
  // compliance with almost no vibrato; lift smoothly up to +5.5 c from semis 19..24; 0 restores prior.
  static const bool kTopTune = knob("PJ_TOP_STRING_TUNE", 1) > 0;
  return kTopTune && semis >= 19 && (&sp == &kViolinSpec || &sp == &kViolaSpec) ? 0.055 * std::clamp((semis - 18.0) / 6.0, 0.0, 1.0) : 0.0;
}

// The sounding length that stops string s semis above its open note (0: open).
double stopLength(const Bass& b, int s, int semis) {
  if (!semis) return 0;
  const BassSpec& sp = b.spec();
  const double et = semis + sp.openFlat[s] + (keyCents(sp.open[s] + semis) - keyCents(sp.open[s])) / 100;  // (a maqam: its degrees)
  const double fEt = sp.strings[s].f0 * std::exp2(et / 12.0);
  return b.openLength(s) / std::exp2((et + topLift(sp, semis) + ringPlaced(sp, fEt) / 100) / 12.0);
}

// Natural vibrato depth (cents each way in first position): the contrabass plays straight in folk,
// jazz and Baroque continuo, and uses ~11 c (~22-30 c peak-to-peak up the neck, ~4.7 Hz) on long
// Romantic orchestral notes (OrchestraReview Cello #7; PJ_BASS_STYLE_VIB 0: straight always).
double bassVibNat(const BassSpec& sp) {
  if (sp.vibNat > 0) return sp.vibNat;
  static const double kDepth = knob("PJ_BASS_STYLE_VIB", 1.0);
  if (kDepth > 0 && &sp == &kDoubleBassSpec && pieceEra() == 3 && !jazzPiece() && !popPiece())
    return 11.0 * kDepth;
  return 0.0;
}

}  // namespace

extern const Instrument kPlucked[] = {
    {"double-bass", 0, 28, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kBassDesign, "bass"},
    {"contrabass", 0, 28, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kBassDesign, "bass"},
    // The cello under the bow (research/cello.md): the bass's construction at its size, C2 .. A5
    // stopped, harmonics to C7.
    {"cello", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kBassDesign, "cello"},
    // The viola (research/viola.md): the cello's construction with a viola's strings, body and
    // bridge, C3 .. E6 stopped, harmonics to E7.
    {"viola", 0, 48, 100, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kBassDesign, "viola"},
    // The built 410 mm classical/orchestral viola body (A0 ~225 Hz, B1 ~356/427 Hz; OrchestraReview Violin/Viola #6).
    {"classical-viola", 0, 48, 100, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kBassDesign, "viola"},
    // The violin (research/viola.md, Toward the violin): the viola's construction at its size, G3 ..
    // C7 stopped, harmonics to A7.
    {"violin", 0, 55, 105, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kBassDesign, "violin"},
    // The fiddle (Violin.md, Step 2): the violin with a fiddler's setup, steel strings and a flatter
    // bridge. (Was STK's bowed waveguide, now -inst fiddle-waveguide: src/modalinst.cc.)
    {"fiddle", 0, 55, 105, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kBassDesign, "fiddle"},
    // The Transylvanian flat-bridge kontra (OrchestraReview Violin & viola #13): crisp 3-string chords.
    {"kontra", 0, 55, 105, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kBassDesign, "fiddle"},
    // The concert grand (src/piano.cc, src/pianoinst.cc): A0 .. C8.
    {"grand-piano", 0, 21, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "piano"},
    // The bright piano (General MIDI 2): a semi-concert grand, the 229 cm grand (src/brightgrand.cc).
    {"bright-piano", 0, 21, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "piano"},
    // A 121 cm upright (src/upright.cc): its scale and board.
    {"upright-piano", 0, 21, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "piano"},
    // The honky-tonk (General MIDI 4): the upright out of tune, its hammers worn (src/pianoinst.cc).
    {"honky-tonk", 0, 21, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "piano"},
    // The electric grand (src/electricgrand.cc): A0 .. C8.
    {"electric-grand", 0, 21, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "piano"},
    // The tine electric piano (src/tinepiano.cc), General MIDI 5: the 88's harp, A0 .. C8.
    {"electric-piano-1", 0, 21, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "piano"},
    // The reed electric piano 200/200A (src/reedpiano.cc): 64 keys, A1 .. C7.
    {"electric-piano-reed", 0, 33, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "piano"},
    // The FM synth's E.PIANO 1 (src/fmsynth.cc), General MIDI 6: A0 .. C8.
    {"electric-piano-2", 0, 21, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "piano"},
    // ... and its factory bass (by -inst or -reinstrument; no program's own yet): E0 .. C5.
    {"fm-bass", 0, 16, 72, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "bass"},
    // FX 8 (sci-fi) (src/scifi.cc), General MIDI 104: a folded discharge and an FM'd filter ping, A0 .. C8.
    {"fx-sci-fi", 0, 21, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "fx"},
    // FX 1 (rain) (src/rain.cc), General MIDI 97: rain on tuned glass bowls, A0 .. C8.
    {"fx-rain", 0, 21, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "fx"},
    // FX 2 (soundtrack) (src/soundtrack.cc), General MIDI 98: a keyed aeolian harp, A0 .. C8.
    {"fx-soundtrack", 0, 21, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "fx"},
    // FX 4 (atmosphere) (src/atmosphere.cc), General MIDI 100: a keyed psaltery with magnetic
    // resonators, A0 .. C8.
    {"fx-atmosphere", 0, 21, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "fx"},
    // FX 5 (brightness) (src/brightness.cc), General MIDI 101: a keyboard of singing arcs, A0 .. C8.
    {"fx-brightness", 0, 21, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "fx"},
    // FX 6 (goblins) (src/goblins.cc), General MIDI 102: a pyrophone (singing flames in glass
    // pipes), A0 .. C8.
    {"fx-goblins", 0, 21, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "fx"},
    // FX 7 (echoes) (src/echoes.cc), General MIDI 103: a tuning-fork keyboard into a tape echo,
    // A0 .. C8.
    {"fx-echoes", 0, 21, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "fx"},
    // The clavi, E7 and C (src/clavi.cc): F1 .. E6.
    {"clavi", 0, 29, 88, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "piano"},
    {"clavi-late", 0, 29, 88, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "piano"},
    {"clavi-early", 0, 29, 88, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "piano"},
    // The snare drum under brushes (src/snare.cc): General MIDI's drum keys 37 .. 41.
    {"brush-snare", 0, 36, 48, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    // The hi-hat (src/hihat.cc): General MIDI's drum keys 42, 44, 46.
    {"hi-hat", 0, 36, 48, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    // The chromatic percussion (src/bars.cc), at sounding pitch: the celesta C3 .. F8, the
    // glockenspiel G5 .. C8, the marimba C2 .. C7, the xylophone F4 .. C8, tubular bells C4 .. F5,
    // the music box C4 .. C8.
    {"celesta", 0, 48, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "celesta"},
    {"glockenspiel", 0, 36, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "glockenspiel"},
    {"marimba", 0, 36, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "marimba"},
    {"xylophone", 0, 36, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "xylophone"},
    {"tubular-bells", 0, 36, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "bells"},
    {"music-box", 0, 36, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "music box"},
    // The classical guitar (src/guitar.cc): E2 .. B5; notes outside are moved in by octaves.
    {"nylon-guitar", 0, 28, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "guitar"},
    {"flamenco-guitar", 0, 28, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "guitar"},
    {"clean-guitar", 0, 28, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "guitar"},
    // The steel-string acoustic (GM 26; src/guitar.cc steelGuitar()): a dreadnought, flatpicked.
    {"steel-guitar", 0, 28, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "guitar"},
    {"slide-guitar", 0, 28, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "guitar"},
    // The jazz guitar (GM 27; src/guitar.cc jazzGuitar(), src/jazzguitar.cc): an laminated archtop, flatwounds, into a
    // clean jazz amp; E2 .. C6 (notes outside folded in by octaves).
    {"jazz-guitar", 0, 28, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "guitar"},
    {"muted-guitar", 0, 28, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "guitar"},
    {"overdriven-guitar", 0, 28, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "guitar"},
    // The electric bass (src/ebass.cc): a two-pickup bass, fingerstyle; E1 .. D#4, notes outside moved in by octaves.
    {"electric-bass", 0, 24, 72, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "bass"},
    // GM 35 (src/ebass.cc PickBassPlayer): a split-coil bass played with a pick, into an bass stack; E1 .. D#4.
    {"pick-bass", 0, 24, 72, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "bass"},
    // GM 36 (src/fretless.cc): the two-pickup bass defretted, its board under the finger (the mwah), slides,
    // scoops, vibrato, tuned by ear to the band; E1 .. D#4 stopped, natural harmonics above (to E4).
    {"fretless-bass", 0, 24, 76, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "bass"},
    // GM 37, 38 (src/ebass.cc SlapBassPlayer): the two-pickup bass slapped and popped, its frets
    // struck; 38 active, stainless, pop-forward; E1 .. D#4.
    {"slap-bass-1", 0, 24, 72, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "bass"},
    {"slap-bass-2", 0, 24, 72, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "bass"},
    {"distortion-guitar", 0, 28, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "guitar"},
    // GM 32: the clean three-pickup solid-body in harmonics (src/guitarinst.cc HarmonicsPlayer): E3 .. G#7 as heard.
    {"guitar-harmonics", 0, 52, 104, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "guitar"},
    // The harpsichord (src/harpsichord.cc, on the piano's strings): F1 .. F6; 8' + 8', the back 8'
    // alone, and all four choirs (16' 8' 8' 4').
    {"harpsichord", 0, 24, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "harpsichord"},
    {"harpsichord-8", 0, 24, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "harpsichord"},
    {"harpsichord-full", 0, 24, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "harpsichord"},
    // The hammered dulcimer (src/dulcimer.cc, on the piano's strings): G2 .. A6.
    {"dulcimer", 0, 43, 93, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "dulcimer"},
    // The jazz bass drum, 18" (and 20") (src/kick.cc): General MIDI's drum keys 35, 36.
    {"jazz-kick", 0, 35, 36, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"jazz-kick-20", 0, 35, 36, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    // (the other bass drums a drummer may bring: src/kick.cc kKicks; one chosen per piece, chooseKick)
    {"jazz-kick-16", 0, 35, 36, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"jazz-kick-22", 0, 35, 36, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"studio-kick", 0, 35, 36, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    // The orchestra's gran cassa (src/kick.cc kKicks), struck by hand with a soft mallet: the orchestra hit's bass drum.
    {"concert-bass-drum", 0, 35, 36, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    // Shakers and jingles (src/shaker.cc): General MIDI's drum keys 70, 69, 54; GM2's 82, 83.
    {"maracas", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"shaker", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"caxixi", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"cabasa", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"tambourine", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"jingle-bell", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    // The cymbals (src/cymbal.cc): General MIDI's drum keys 49, 51, 52, 53, 55, 57, 59 (24 up: brushed).
    {"ride-cymbal", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"ride-cymbal-2", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"crash-cymbal", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"crash-cymbal-2", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"splash-cymbal", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"china-cymbal", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    // Orchestral cymbals & gong (src/cymbal.cc; OrchestraReview Percussion #6): 36" tam-tam, 18" suspended cymbal (58/83 roll), 18" clash pair.
    {"tam-tam", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"suspended-cymbal", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"clash-cymbals", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    // The toms (src/tom.cc): General MIDI's drum keys 41 .. 50, one drum a key (24 up: brushed).
    {"tom-10", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"tom-12", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"tom-13", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"tom-14", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"tom-16", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"tom-16-low", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    // The melodic tom (General MIDI 118, src/tom.cc): a concert tom for each key, C2 .. C6.
    {"melodic-tom", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "tom"},
    // The timpani (src/timpani.cc): five kettledrums, C2 .. E4 (32 in. to 20 in.); outside, the outer drums.
    {"timpani", 0, 28, 72, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "timpani"},
    // The concert harp (src/harp.cc, src/harpinst.cc): 47 strings, C1 .. G7; outside, moved in by octaves.
    {"harp", 0, 21, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "harp"},
    // The triangle and the cowbell (src/metalperc.cc): General MIDI's drum keys 80, 81 and 56.
    {"triangle", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"small-triangle", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"large-triangle", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"cowbell", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    // The guiro, cuica, vibraslap and whistle (src/scrapers.cc): General MIDI's drum keys 73/74, 78/79, 58, 71/72 (the pea whistle).
    {"charrasca", 0, 73, 76, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"guiro", 0, 73, 74, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"cuica", 0, 78, 79, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"vibraslap", 0, 58, 58, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"pea-whistle", 0, 71, 72, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    // The hand drums (src/handdrum.cc): General MIDI's 60, 61 (bongos), 62 .. 64 (congas), 65, 66 (timbales).
    {"conga", 0, 62, 64, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"darbuka", 0, 60, 65, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"bongo", 0, 60, 61, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"timbale", 0, 65, 66, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    // The small sounds below 35 (src/percextras.cc; research/gm2_extras.md).
    {"perc-extras", 0, 20, 34, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    // (... four of them, those in the hands, each by itself, so that it moves with them: src/drummoves.h; drumFor)
    {"castanets", 0, 20, 34, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"finger-snap", 0, 20, 34, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"slapstick", 0, 20, 34, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"stick-click", 0, 20, 34, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    // The drum machines (src/drummachine.cc): GS's TR-808 (25), TR-909 (26) and Electronic (24), each one voice.
    {"analog-kit", 0, 35, 75, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"PJ909", 0, 35, 75, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"electronic-kit", 0, 36, 52, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    // The hand clap, claves and wood blocks, surdo, bell tree (src/clap.cc, woodperc.cc, surdo.cc,
    // belltree.cc; research/clap_claves_surdo.md): General MIDI's 39, 75 .. 77; GM2's 86/87, 84.
    {"hand-clap", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"claves", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"wood-blocks", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"surdo", 0, 13, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    {"bell-tree", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    // The snare with sticks (src/sticksnare.cc; research/stick_snare.md): 36 roll .. 44.
    {"stick-snare", 0, 36, 44, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    // The orchestral concert snare (14" x 6.5", deeper shell, cable/gut wires; OrchestraReview Percussion #8).
    {"concert-snare", 0, 36, 44, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "drum"},
    // The church organ's first rank (src/organ.cc; research/church_organ.md): Gedackt 8', C2..C7.
    {"gedackt-8", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "organ"},
    {"rohrgedackt-8", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "organ"},
    {"gedackt-rohrgedackt", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "organ"},
    {"principal-8", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "organ"},
    {"organ", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "organ"},
    {"organ-crescendo", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "organ"},
    {"organ-88", 0, 21, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "organ"},
    {"organ-plan", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "organ"},
    // The free reeds with a bellows (src/accordion.cc; research/free_reeds.md): the accordion's musette
    // and bass (General MIDI 22), the bandoneón (24, the tango accordion).
    {"accordion", 0, 24, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "accordion"},
    {"bandoneon", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "bandoneon"},
    // The chromatic harmonica (src/harmonica.cc; research/harmonica.md): 16 holes, C3..D7 (General MIDI 23),
    // and the 10-hole Richter diatonic blues harmonica (-inst blues-harmonica; OrchestraReview Keyboards #11).
    {"harmonica", 0, 48, 98, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "harmonica"},
    {"blues-harmonica", 0, 55, 101, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "harmonica"},
    // The reed organ (src/harmonium.cc; research/reed_organ.md): a pressure harmonium, C2..C7 (General MIDI 21).
    {"reed-organ", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "reed organ"},
    // The tonewheel organ through its rotary speaker (src/tonewheel.cc, src/rotary.cc; research/tonewheel_organ.md,
    // research/rotary.md): General MIDI 17 (drawbar-organ), 18 (percussive-organ), 19 (rock-organ).
    {"tonewheel", 0, 24, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "tonewheel"},
    {"drawbar-organ", 0, 24, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "tonewheel"},
    {"percussive-organ", 0, 24, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "tonewheel"},
    {"rock-organ", 0, 24, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "tonewheel"},
    // (routing: one Tonewheel and its Rotary, the notes on this division: -reinstrument piano=tonewheel-upper-manual)
    {"tonewheel-upper-manual", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "tonewheel"},
    {"tonewheel-lower-manual", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "tonewheel"},
    {"tonewheel-pedal", 0, 24, 48, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kPianoDesign, "tonewheel"},
};
extern const int kNumPlucked = sizeof(kPlucked) / sizeof(kPlucked[0]);

bool bowedBass(const Instrument& inst) {
  return std::strcmp(inst.name, "contrabass") == 0 || std::strcmp(inst.name, "cello") == 0 ||
         std::strcmp(inst.name, "viola") == 0 || std::strcmp(inst.name, "classical-viola") == 0 ||
         std::strcmp(inst.name, "violin") == 0 || std::strcmp(inst.name, "fiddle") == 0 ||
         std::strcmp(inst.name, "kontra") == 0;
}

static const BassSpec& specOf(const Instrument& inst) {
  return std::strcmp(inst.name, "cello") == 0    ? kCelloSpec
         : std::strcmp(inst.name, "viola") == 0 || std::strcmp(inst.name, "classical-viola") == 0 ? kViolaSpec
         : std::strcmp(inst.name, "violin") == 0 ? kViolinSpec
         : std::strcmp(inst.name, "fiddle") == 0 ? kFiddleSpec
         : std::strcmp(inst.name, "kontra") == 0 ? kKontraSpec
                                                 : kDoubleBassSpec;
}

// The stopping hand (src/stops.h): the strings as the instrument's spec has them; the hand's span
// along the fingerboard: a violinist's 0.11 m (a tenth in the first position, 108 mm on 328 mm
// strings: the stretch players train for; an octave there is 78 mm), a violist's 0.12 (a tenth from
// the third position, 115 mm; in the first 122), a cellist's 0.135 (the extended position, a major
// third from the first finger, 134 mm on 690 mm; octaves in the fifth position and up, as cellists
// play them with the thumb), a bassist's 0.13 (a whole tone from the first finger, 107 mm, and the
// pivot).
StopHand stopHand(const char* inst) {
  Instrument in{};
  in.name = inst;
  const BassSpec& sp = specOf(in);
  StopHand h;
  std::copy(sp.open, sp.open + 4, h.open);
  h.top = sp.top;
  h.length = sp.strings[0].length;
  const std::string n = inst;
  h.reach = n == "viola" || n == "classical-viola" ? 0.12 : n == "cello" ? 0.135 : n == "contrabass" || n == "double-bass" ? 0.13 : 0.11;
  if (!bowedBass(in) && n != "double-bass") h = StopHand();  // (another instrument: a violin's)
  return h;
}

BassModel::BassModel(const Instrument& inst) : Tube(inst), bass_(inst.fs, specOf(inst)), bowed_(bowedBass(inst)) {
  // Under the bow the bass is heard from further away (a hall's microphone:
  // the whole body), with a little of the f-hole and the bridge.
  if (bowed_) bass_.setMics(knob("PJ_ARCO_FAR", 0.55), knob("PJ_ARCO_HOLE", 0.3), knob("PJ_ARCO_PICKUP", 0.15));
  // How the instrument stands in the room (x to the listener's right, y towards the listener,
  // z up), for its body's three axes: across (towards the treble side), along (towards the
  // tail), out of the top.
  //   - A bass or a cello stands on its pin facing the listener: its top towards them, the neck
  //     up, its low strings to the listener's left (until 2026-12-20 drawn mirrored).
  //   - A viola lies under the chin, its neck out to the player's left (the listener's right),
  //     its top up and tilted some 30 degrees towards the listener, the treble side nearer them.
  static const float kStanding[9] = {1, 0, 0, 0, 0, -1, 0, 1, 0};
  static const float kUnderChin[9] = {0, 0.866f, -0.5f, -1, 0, 0, 0, 0.5f, 0.866f};
  const bool chin = std::strcmp(inst.name, "viola") == 0 || std::strcmp(inst.name, "classical-viola") == 0 ||
                    std::strcmp(inst.name, "violin") == 0 || std::strcmp(inst.name, "fiddle") == 0 ||
                    std::strcmp(inst.name, "kontra") == 0;
  std::copy_n(chin ? kUnderChin : kStanding, 9, axes_);
  // How the player moves it (turnStep; PJ_STRINGS_MOVE scales it, 0: held still; degrees and seconds):
  //   - the body's slow sway, about the vertical (sd, its time), and nod, the scroll up and down;
  //   - the roll towards the string the bow is on, per string from the middle (the arm and the instrument meet
  //     each other: the violin turned under the bow, the cello and bass turned on their pins);
  //   - the lift of the scroll as the playing grows loud (from mezzo forte to fortissimo), and
  //   - the bow's push: the stroke's friction drags the instrument a little along it.
  // Under the chin the instrument goes wherever the player's upper body goes; the cello and the double bass stand on
  // their pins against the knees or the body, which turns them less, the bass least.
  const bool cello = std::strcmp(inst.name, "cello") == 0;
  tr_ = chin ? TurnRange{3.5, 1.5, 1.5, 2.5, 3.0, 3.0, 0.6} : cello ? TurnRange{1.5, 2.5, 0.6, 3.0, 1.2, 1.0, 0.3} : TurnRange{1.2, 3.0, 0.5, 3.5, 1.0, 0.7, 0.25};
  turnScale_ = knob("PJ_STRINGS_MOVE", 1.0);  // (heard on the Sarabande and a quartet: "moving sounds better than still", 2026-12-06)
  // (the violin and the viola on the shoulder 5 cm to a side, a fiddle 6; the cello on its spike 2.5, the bass 2: estimates)
  if (turnScale_ > 0 && bodiesMove())
    reach_ = std::clamp(knob("PJ_AIM", 1), 0.0, 3.0) * (std::strcmp(inst.name, "fiddle") == 0 ? 0.06 : chin ? 0.05 : cello ? 0.025 : 0.02);
  // The top's highs beam forward (the owner's review, 2026-12-06: above ~1-2 kHz on the violin, ~400 Hz on the bass, the
  // top's small patches send the sound out ahead of it, within some +-15 .. 30 degrees, the back damped by the player
  // and behind the air; turning the instrument from a microphone dulls it): the bands' crossovers by the body's size
  // (the violin 1.5 and 3.75 kHz, the viola 1.2 / 3, the cello 0.7 / 1.75, the bass 0.45 / 1.1), orders 2 and 6 (half
  // the power at 47 and 27 degrees from the normal).
  // The felt bank's correction (eq): the gains at PJ_BANK_FEEL 0.7, fitted to each instrument's long-term spectrum
  // (its whole range, -scale, and its demo phrase, against the bank not felt; a third of an octave each side smoothed;
  // two rounds), at another feel in proportion (dB).
  {
    static const double kFeel = knob("PJ_BANK_FEEL", 0.1);
    static const bool kEqOn = knob("PJ_BANK_FEEL_EQ", 1) > 0;
    if (bowed_ && kFeel > 0 && kEqOn) {
      static const double kG[4][kEq] = {{+0.4, -0.3, +1.0, -4.5, +5.6, +0.4, -2.2, +0.2},  // (the violin)
                                        {-0.4, +0.0, -0.5, -3.3, +9.5, -2.8, -1.0, +0.2},  // (the viola)
                                        {-1.0, +1.2, -8.1, +2.7, -5.7, -6.3, -2.1, -5.6},  // (the cello)
                                        {-9.1, -3.2, +5.3, -4.3, -7.5, -11.5, -4.1, -13.9}};  // (the double bass; two rounds)
      const bool vn = chin && std::strcmp(inst.name, "viola") != 0 && std::strcmp(inst.name, "classical-viola") != 0;
      const double* g = vn ? kG[0] : chin ? kG[1] : cello ? kG[2] : kG[3];
      for (int k = 0; k < kEq; ++k) {
        const double f0 = 125 * std::exp2(k), A = std::pow(10, g[k] * kFeel / 0.7 / 40), w = 2 * M_PI * f0 / inst.fs;
        const double al = std::sin(w) / (2 * 1.41), a0 = 1 + al / A;
        eqB_[k][0] = float((1 + al * A) / a0);
        eqB_[k][1] = float(-2 * std::cos(w) / a0);
        eqB_[k][2] = float((1 - al * A) / a0);
        eqA_[k][0] = float(-2 * std::cos(w) / a0);
        eqA_[k][1] = float((1 - al / A) / a0);
      }
      eqOn_ = true;
    }
  }
  bShare_ = float(knob("PJ_BODY_BEAM", 1.0));  // (the beam kept straight ahead, PJ_BODY_BEAM_KEEP: heard better, 2026-12-07)
  if (bShare_ > 0) {
    const double f1 = std::strcmp(inst.name, "violin") == 0 || std::strcmp(inst.name, "fiddle") == 0 ||
                              std::strcmp(inst.name, "kontra") == 0 ? 1500
                      : chin                                                                         ? 1200
                      : cello                                                                        ? 700
                                                                                                     : 450;
    const double fc[2] = {f1, 2.5 * f1}, ord[2] = {2, 6};
    static const bool kAhead = knob("PJ_BODY_BEAM_KEEP", 1) > 0;
    for (int b = 0; b < 2; ++b) {
      bl_[b] = float(1 - std::exp(-2 * M_PI * fc[b] / inst.fs));
      beam_[b] = float(ord[b]);
      bk_[b] = kAhead ? float(1 / std::sqrt(2 * ord[b] + 1)) : 1.0f;
    }
    for (int k = 0; k < 3; ++k) beam_[2 + k] = axes_[6 + k];
  }
  if (std::strcmp(inst.name, "classical-viola") == 0) bass_.restoreBuiltViola();
  // (tests: PJ_SEAT n: this instrument built as a section's n-th, Bass::vary)
  static const int kSeat = int(knob("PJ_SEAT", 0));
  if (kSeat > 0) bass_.vary(unsigned(kSeat));
  // The plucked double bass's strings by era (PJ_BASS_STRINGS: auto, gut, steel): in pop/rock/R&B
  // (ampedPiece or popPiece) post-1970 rope-core steel strings (steelBassStrings(), longer E1 sustain
  // and brighter upper partials) with bridge-piezo pickup blend (PJ_BASS_ERA_PICKUP=1, OrchestraReview
  // Guitars #4); in classic jazz/acoustic/solo, gut strings (jazzGutStrings();
  // PJ_BASS_GUTPHYS 0: the guessed set it shares with the bowed contrabass).
  static const bool kGutPhys = knob("PJ_BASS_GUTPHYS", 1) > 0;
  static const bool kEraPickup = knob("PJ_BASS_ERA_PICKUP", 1) > 0;
  if (!bowed_ && &bass_.spec() == &kDoubleBassSpec) {
    const char* bs = std::getenv("PJ_BASS_STRINGS");
    if (!bs || !*bs) bs = "auto";
    const bool forceSteel = std::strcmp(bs, "steel") == 0, forceGut = std::strcmp(bs, "gut") == 0;
    if (!forceSteel && !forceGut && std::strcmp(bs, "auto") != 0) {
      static const bool kSaid = (std::fprintf(stderr, "PJ_BASS_STRINGS=%s: not one of auto, gut, steel; auto used\n", bs), true);
      (void)kSaid;
    }
    const bool useSteel = forceSteel || (!forceGut && (ampedPiece() || popPiece()));
    if (useSteel) {
      bass_.restring(steelBassStrings(), true);
      if (kEraPickup) bass_.setMics(knob("PJ_BASS_STEEL_FAR", 0.40), knob("PJ_BASS_STEEL_HOLE", 0.15), knob("PJ_BASS_STEEL_PICKUP", 0.45));
    } else if (kGutPhys) {
      bass_.restring(jazzGutStrings(), true);
    }
  }
  // A Baroque piece's violin, viola and cello on gut (src/bass.cc baroqueGutStrings; the director's era, pieceEra).
  // PJ_GUT_STRINGS: -1 by the era, 0 never, 1 always.
  static const int kGut = int(knob("PJ_GUT_STRINGS", -1));
  if (bowed_ && (kGut > 0 || (kGut < 0 && pieceEra() == 1)))
    if (const BassString* g = baroqueGutStrings(bass_.spec())) bass_.restring(g, true);
  // ... and every bowed string's Baroque bow (Bass::takeBaroqueBow). PJ_BAROQUE_BOW: -1 by the era, 0 never, 1 always.
  static const int kOldBow = int(knob("PJ_BAROQUE_BOW", -1));
  if (bowed_ && (kOldBow > 0 || (kOldBow < 0 && pieceEra() == 1))) bass_.takeBaroqueBow();
}

void BassModel::resetAir() {
  Tube::resetAir();
  bass_.reset();
  // (the felt bank's correction and the beam's crossovers: a NaN kept there reset the voice at every block, no sound)
  std::memset(eqS_, 0, sizeof eqS_);
  bs_[0] = bs_[1] = 0;
  last_ = 0;
  side_.clear();
  for (auto& d : dip_) d.clear();
}

void BassModel::process(float* out, int n) {
  processLoop(out, n, [this] { return BassModel::sample(); }, [] {}, [this] { Tube::settle(); });
}

float BassModel::sample() {
  last_ = bass_.sample(float(testDp_));  // (tests: a force on the bridge's bass foot)
  testDp_ = 0;
  // (A mezzo-forte pluck peaks near 0.1; the bow gives the string far more.)
  rideG_ += 0.004f * (rideTo_ - rideG_);  // (setRideGain: ~5 ms)
  const float g = (bowed_ ? 1.0f : 0.7f) * rideG_;
  if (side_.size() > 1 << 15) side_.clear();  // (nobody takes it: no room)
  side_.push_back(g * float(outScale()) * bass_.side());
  const int nb = bass_.dipoleParts(), nk = dipoleParts();
  float d[kDirParts] = {};
  for (int k = 0; k < nb; ++k) d[k] = g * float(outScale()) * bass_.dipole(k);
  float whole = last_;
  if (eqOn_ && !bodyOut()) {  // (the felt bank's correction: the same on everything the body sends out)
    whole = eq(0, whole);
    for (int k = 0; k < nb; ++k) d[k] = eq(1 + k, d[k]);
  }
  if (beam_[0] > 0 && !bodyOut()) {  // (the top's highs: two bands off the sound heard all round, into the beam parts 8 and 9)
    bs_[0] += bl_[0] * (whole - bs_[0]);
    bs_[1] += bl_[1] * (whole - bs_[1]);
    const float b1 = bShare_ * (bs_[1] - bs_[0]), b2 = bShare_ * (whole - bs_[1]);
    whole -= b1 + b2;
    d[8] = g * float(outScale()) * bk_[0] * b1;
    d[9] = g * float(outScale()) * bk_[1] * b2;
  }
  if (turnScale_ > 0) {  // (the instrument turned as it is played: its parts mixed by the rotation, turnStep)
    if (turnAt_-- <= 0) turnStep();
    float r[kDirParts];
    for (int j = 0; j < 3; ++j) r[j] = M_[3 * j] * d[0] + M_[3 * j + 1] * d[1] + M_[3 * j + 2] * d[2];
    for (int j = 0; j < 9; ++j) M_[j] += dM_[j];
    if (nb >= 8) {
      for (int l = 0; l < 5; ++l) {
        float a = 0;
        for (int m = 0; m < 5; ++m) a += D_[5 * l + m] * d[3 + m];
        r[3 + l] = a;
      }
      for (int j = 0; j < 25; ++j) D_[j] += dD_[j];
      for (int l = 0; l < 5; ++l) d[3 + l] = r[3 + l];
    }
    // (the parts turned, back in place: three, or eight, by the count; a copy of a run-time length was a
    // rep movs every sample, a string instruction's start-up of tens of cycles for 12 or 32 bytes)
    for (int j = 0; j < 3; ++j) d[j] = r[j];
  }
  for (int k = 0; k < nk; ++k) {
    if (dip_[k].size() > 4096) dip_[k].clear();  // (nobody takes them: no room)
    dip_[k].push_back(d[k]);
  }
  return finish(g * whole);
}

// The instrument's turn now (BassModel::turnHints; the ranges tr_, PJ_STRINGS_MOVE), as the mixing of its
// directional parts. Its axes a_k (the rows of axes_, in the room) turned by R become R a_k; a path leaving along n
// takes part k by R a_k . n, which is the parts mixed, d'_j = sum_k M_jk d_k, M = A R A^T, along the axes as they
// stand. R is the sway's turn about the vertical after the body's own: M = (A Rz A^T) Rb, Rb the nod and lift about
// the across axis and the roll about the along axis, in the body's frame. The second order's five parts
// (Room::lobes2) by the same turn: D_lm = 5/12 sum_i q_l(u_i) q_m(M^T u_i) over the icosahedron's twelve vertices (a
// spherical 5-design, so the sum is exact for these products of order-2 harmonics).
void BassModel::turnStep() {
  turnAt_ = kTurnStep - 1;
  const double dt = kTurnStep / double(inst_.fs);
  // (the sway and the nod: noise through two one-poles, each of its time; the second's sd 1/sqrt(2) of the first's 1)
  auto smooth = [&](double& x1, double& x, double t) {
    x1 += std::sqrt(6 * dt / t) * turnRng_.sym() - dt / t * x1;
    x += (x1 - x) * dt / t;
    return x * std::sqrt(2.0);
  };
  const double sway1 = smooth(sway1_, sway_, tr_.swayT), nod1 = smooth(nod1_, nod_, tr_.nodT);
  const double sway = tr_.sway * sway1, nod = tr_.nod * nod1;
  roll_ += (tr_.roll * (tStr_ - 1.5) - roll_) * std::min(1.0, dt / 0.25);
  lift_ += (tr_.lift * std::max(0.0, 2 * tLoud_ - 1) - lift_) * std::min(1.0, dt / 0.6);
  push_ += (tr_.push * tBow_ - push_) * std::min(1.0, dt / 0.12);
  if (reach_ > 0) {  // (the sways' sd is 1: twice that three quarters of the way, never past the reach)
    const double up = lift_ / std::max(1e-9, tr_.lift);
    went_[0] = float(reach_ * std::tanh(0.5 * sway1));
    went_[1] = float(0.6 * reach_ * std::tanh(0.5 * nod1));
    went_[2] = float(0.3 * reach_ * up);
  }
  const double deg = turnScale_ * 3.14159265358979 / 180;
  const double yaw = deg * (sway + push_), pitch = deg * (nod + lift_), roll = deg * roll_;
  // Rb = Rx(pitch) Ry(roll), body frame (x across, y along, z out of the top)
  const double cp = std::cos(pitch), sp = std::sin(pitch), cr = std::cos(roll), sr = std::sin(roll);
  const double rx[9] = {1, 0, 0, 0, cp, -sp, 0, sp, cp}, ry[9] = {cr, 0, sr, 0, 1, 0, -sr, 0, cr};
  double rb[9], rz[9] = {std::cos(yaw), -std::sin(yaw), 0, std::sin(yaw), std::cos(yaw), 0, 0, 0, 1}, az[9], t[9], m[9];
  auto mul = [](const double* a, const double* b, double* c) {
    for (int i = 0; i < 3; ++i)
      for (int j = 0; j < 3; ++j) c[3 * i + j] = a[3 * i] * b[j] + a[3 * i + 1] * b[3 + j] + a[3 * i + 2] * b[6 + j];
  };
  mul(rx, ry, rb);
  double a[9], at[9];
  for (int i = 0; i < 9; ++i) a[i] = axes_[i];
  for (int i = 0; i < 3; ++i)
    for (int j = 0; j < 3; ++j) at[3 * i + j] = a[3 * j + i];
  mul(a, rz, t);
  mul(t, at, az);
  mul(az, rb, m);
  for (int i = 0; i < 9; ++i) dM_[i] = float((m[i] - M_[i]) / kTurnStep);
  if (beam_[0] > 0) {  // (the top's normal turned: R a_2 = Rz A^T Rb e_z, in the room)
    double bz[3], tz[3];
    for (int i = 0; i < 3; ++i) bz[i] = rb[3 * i + 2];  // (Rb e_z, the body's frame)
    for (int i = 0; i < 3; ++i) tz[i] = a[i] * bz[0] + a[3 + i] * bz[1] + a[6 + i] * bz[2];  // (A^T: into the room)
    for (int i = 0; i < 3; ++i) beam_[2 + i] = float(rz[3 * i] * tz[0] + rz[3 * i + 1] * tz[1] + rz[3 * i + 2] * tz[2]);
  }
  if (bass_.dipoleParts() < 8) return;
  static const auto kIco = [] {
    const double ph = (1 + std::sqrt(5.0)) / 2, nn = std::sqrt(1 + ph * ph);
    std::array<float, 36> v{};
    int i = 0;
    for (int s1 : {-1, 1})
      for (int s2 : {-1, 1}) {
        const double p[3][3] = {{0, s1 * 1.0, s2 * ph}, {s1 * 1.0, s2 * ph, 0}, {s2 * ph, 0, s1 * 1.0}};
        for (const auto& q : p) {
          for (int k = 0; k < 3; ++k) v[size_t(3 * i + k)] = float(q[k] / nn);
          ++i;
        }
      }
    return v;
  }();
  double dd[25] = {};
  for (int i = 0; i < 12; ++i) {
    const float* u = &kIco[size_t(3 * i)];
    float v[3], ql[5], qm[5];
    for (int k = 0; k < 3; ++k) v[k] = float(m[k] * u[0] + m[3 + k] * u[1] + m[6 + k] * u[2]);  // (M^T u)
    Room::lobes2(u, ql);
    Room::lobes2(v, qm);
    for (int l = 0; l < 5; ++l)
      for (int k = 0; k < 5; ++k) dd[5 * l + k] += ql[l] * qm[k];
  }
  for (int i = 0; i < 25; ++i) dD_[i] = float((5.0 / 12 * dd[i] - D_[i]) / kTurnStep);
}

// The plucking place from the brightness knob (0.3 .. 2.5, the knob's whole
// turn): the share of the sounding length from the bridge, or -1 for the
// wrong side of the bridge.
//   knob 0     over the fingerboard, the middle of the string (sul tasto):
//              dark, woody, booming: the fundamental, few overtones
//   knob 0.2   up the fingerboard
//   knob 0.32  the usual place, 10 cm above the fingerboard's end (at rest)
//   knob 0.5   at the fingerboard's end
//   knob 0.8   by the bridge (sul ponticello): tight, bright
//   knob 0.9+  behind the bridge
double BassPlayer::pluckPlace(double brightness) {
  const double x = std::clamp((brightness - 0.3) / 2.2, 0.0, 1.0);
  if (x > 0.88) return -1;
  static const double kx[] = {0, 0.2, 0.32, 0.5, 0.8, 0.88}, kw[] = {0.5, 0.36, 0.29, 0.19, 0.07, 0.05};
  for (int i = 0; i < 5; ++i)
    if (x <= kx[i + 1]) return kw[i] + (kw[i + 1] - kw[i]) * (x - kx[i]) / (kx[i + 1] - kx[i]);
  return kw[5];
}

const char* BassPlayer::pluckPlaceName(double brightness) {
  const double w = pluckPlace(brightness);
  return w < 0 ? "behind the bridge" : w > 0.42 ? "over the fingerboard (sul tasto)" : w > 0.33 ? "up the fingerboard"
       : w > 0.24 ? "the usual place" : w > 0.14 ? "at the fingerboard's end" : "by the bridge (sul ponticello)";
}

BassPlayer::BassPlayer(BassModel& m) : Performer(m), m_(m), open_(m.bass().spec().open), top_(m.bass().spec().top) {}

// (the plucked double bass alone: the bowed and the pizzicato sections take their velocity as a gain)
bool BassPlayer::voicesKeys() const {
  static const bool kOn = knob("PJ_BASS_KEYFORCE", 1) > 0;
  return kOn && std::strcmp(inst_.name, "double-bass") == 0;
}

void BassPlayer::seed(unsigned s) { rng_.reseed((uint64_t(777) << 32) | s); }  // (kept: src/rng.h)

void BassPlayer::setHold(bool h) {
  hold_ = h;
  if (!h)
    for (int s = 0; s < 4; ++s)
      if (key_[s] < 0) m_.bass().damp(s);
}

// Which string: as a bassist chooses, by the line, not note by note. Each
// string that has the note (and is free) costs:
//   - its position: 0.5 a semitone up the neck (the low positions are home);
//   - an open string 0.8 (taken on purpose: it cannot be bent or shaken, and
//     it rings on), unless the hand has rested (then it is as good as any);
//   - leaving the string of the last note: 1.2;
//   - moving the hand: 0.6 a semitone from where it is (an open string needs
//     no hand; the cost fades as the hand rests: gone after about 2 s).
// So a phrase stays on its string while the hand can reach, and crosses to
// the next when that is nearer than a shift.
int BassPlayer::pickString(int midi) const {
  int best = -1;
  double bestCost = 1e9;
  const double fresh = std::exp(-sinceAny_ / 0.8);  // how present the last note still is
  // (PJ_STRING_ERA_FINGER=1, OrchestraReview Violin & viola #11: adapt open-string & position
  // costs by era — Baroque invites open strings and 1st position; Romantic avoids open strings
  // in cantilena and shifts comfortably up the neck; Classical/jazz/pop/single-note keep 0.5/0.8.
  // 0: fixed 0.5/0.8 as before.)
  static const bool kEraFinger = knob("PJ_STRING_ERA_FINGER", 1) > 0;
  double posCost = 0.5, openCost = 0.8;
  if (kEraFinger && !jazzPiece() && !popPiece()) {
    const int era = pieceEra();
    if (era == 1) posCost = 0.72, openCost = 0.15;
    else if (era == 3) posCost = 0.42, openCost = 1.85;
  }
  // Four-finger hand-position & shift-cost model (PJ_BOW_POS_DP=1, OrchestraReview Violin #11):
  // staying within the 4-semitone hand frame costs only light finger reach (0.20/st), while leaving the
  // frame pays a real position-shift cost (1.1 + 0.55*(dist-4)), keeping phrases in natural positions; 0 restores 0.6*dist.
  static const bool kPosModel = knob("PJ_BOW_POS_DP", 1) > 0;
  for (int k = 0; k < 4; ++k) {
    const int pos = midi - open_[k];
    if (pos < 0 || pos > 26) continue;
    if (key_[k] >= 0 && key_[k] != midi) continue;  // held by another key
    double cost = posCost * pos;
    if (pos == 0) {
      cost += openCost * fresh;
    } else if (hand_ >= 0) {
      const int dist = std::abs(pos - hand_);
      if (kPosModel) cost += (dist <= 4 ? 0.20 * dist : 0.80 + 1.1 + 0.55 * (dist - 4)) * fresh;
      else cost += 0.6 * dist * fresh;
    }
    if (lastString_ >= 0 && k != lastString_) cost += 1.2 * fresh;
    if (cost < bestCost) { bestCost = cost; best = k; }
  }
  if (best >= 0) return best;
  // All that have it are held: the lowest position's note gives way.
  for (int k = 3; k >= 0; --k)
    if (midi >= open_[k]) return k;
  return 0;
}

const BassOrn* BassPlayer::ornNow(int key) {
  const SongClock& clk = SongClock::get();
  if (orns_.empty() || !clk.playing) return nullptr;
  const double now = clk.now;
  if (ornAt_ >= orns_.size() || orns_[ornAt_].t > now + 0.05) ornAt_ = 0;
  while (ornAt_ < orns_.size() && orns_[ornAt_].t < now - 0.05) ++ornAt_;
  const BassOrn* best = nullptr;
  for (std::size_t i = ornAt_; i < orns_.size() && orns_[i].t <= now + 0.05; ++i)
    if (orns_[i].key == key && (!best || std::fabs(orns_[i].t - now) < std::fabs(best->t - now))) best = &orns_[i];
  return best;
}

// (A stopped string's length as the pluck has it; a maqam: the finger at its degree.)
double BassPlayer::pluckLength(int s, int semis) const {
  const Bass& b = m_.bass();
  if (semis <= 0) return 0;
  const double deg = (keyCents(b.spec().open[s] + semis) - keyCents(b.spec().open[s])) / 100;
  return b.openLength(s) / std::exp2((semis + b.spec().openFlat[s] + deg) / 12.0);
}

void BassPlayer::letRing(int s) {
  ring_[s] = 0;
  joins_[s] = false;
  shiftIn_[s] = scoopIn_[s] = tapIn_[s] = -1;
  key_[s] = -1;
  if (!hold_) m_.bass().damp(s, 45);
}

void BassPlayer::noteOn(int midi, int velocity) {
  BassStroke plan = takeStroke();  // (the plan's, src/bassplan.h)
  if (midi < inst_.lo || midi > inst_.hi) return;
  const bool slapped = slapNext_;  // (the bassist's choice for this note: planBassSlaps)
  slapNext_ = false;
  if (thumpNext_) {  // (its strength by the last pull, as a dead note's: PJ_BASS_THUMP, N a mm)
    thumpNext_ = false;
    static const double kThump = knob("PJ_BASS_THUMP", 0.8);
    // (drawn one at a time: the order of a call's arguments is the compiler's own; the time first, as g++ had it)
    const double secs = 0.007 * (1 + 0.15 * urand()), hard = 1 + 0.1 * urand();
    m_.bass().thump(kThump * lastDepth_ * 1000 * hard, secs);
    touched(midi, -1, 0, open_, 4, lastPlayed_, BassTouch::kThump);
    return;
  }
  const bool dead = deadNext_;  // (planBassChoices)
  deadNext_ = false;
  static const double glideVel = knob("PJ_GLIDEVEL", 45), dvGlide = knob("PJ_DVGLIDE", 30);
  Bass& b = m_.bass();
  // The plan's join: the left hand alone, on the string still sounding the note before.
  if (!dead && (plan.how == BassStroke::kSlur || plan.how == BassStroke::kSlide)) {
    const int s = plan.string;
    if (s >= 0 && s == lastString_ && key_[s] == note_ && key_[s] >= 0 && (joins_[s] || ring_[s] > 0) && !harm_[s] && midi >= open_[s] && midi <= top_) {
      const int from = key_[s], semis = midi - open_[s];
      const double len = pluckLength(s, semis), was = b.length(s);
      b.setLength(s, len, plan.secs);
      tapIn_[s] = -1;
      if (plan.how == BassStroke::kSlide) {
        static const double kStop = knob("PJ_BASS_SLIDE_TAP", 1);
        tapIn_[s] = std::max(0.0, plan.secs - 0.012);
        tapDepth_[s] = kStop * (midi > from ? 1.0 : 1.8) * (0.3e-3 + 0.8e-3 * velocity / 127.0);
      }
      if (plan.how == BassStroke::kSlur) {
        // (The finger coming down on the board, or drawing the string aside as it leaves.)
        static const double kTap = knob("PJ_BASS_SLUR_TAP", 1);
        const double v = velocity / 127.0, to = len > 0 ? len : b.openLength(s);
        b.tap(s, kTap * (midi > from ? 0.6e-3 + 0.9e-3 * v : 0.8e-3 + 1.8e-3 * v) * (1 + 0.08 * urand()), std::clamp(std::fabs(to - was), 0.02, 0.06), midi > from ? 0.9 : 0.1);
      }
      ring_[s] = 0;
      joins_[s] = plan.joins;
      shiftIn_[s] = -1;
      key_[s] = midi;
      since_[s] = 0.1;
      scoop_[s] = 0;
      vibSoon_[s] = false;
      lastVel_ = velocity;
      lastMidi_ = -1;  // (no pair of it)
      if (semis > 0) hand_ = semis;
      if (plan.shift != 0) { shiftIn_[s] = plan.shiftIn; shiftSecs_[s] = plan.shiftSecs; shiftTo_[s] = semis + int(plan.shift); }
      note_ = midi;
      blowing_ = true;
      touched(midi, s, semis, open_, 4, lastPlayed_, plan.how == BassStroke::kSlide ? BassTouch::kSlide : BassTouch::kSlur);
      return;
    }
  }
  for (int k = 0; k < 4; ++k)  // (one that rang on for a stroke of its own string: the pluck stops it)
    if (ring_[k] > 0 || joins_[k]) {
      if (plan.string == k && ring_[k] > 0) { ring_[k] = 0; key_[k] = -1; }
      else if (ring_[k] > 0) letRing(k);
      joins_[k] = false;
      shiftIn_[k] = scoopIn_[k] = tapIn_[k] = -1;
    }
  // The left hand alone: a soft key under a held one, on that key's string.
  if (!dead && lastString_ >= 0 && key_[lastString_] >= 0 && velocity <= glideVel && velocity - lastVel_ <= -dvGlide &&
      midi >= open_[lastString_] && midi - open_[lastString_] <= 24 && midi <= top_ && !harm_[lastString_]) {
    const int s = lastString_;
    const int from = key_[s], semis = midi - open_[s];
    const double len = pluckLength(s, semis);  // (as a pluck stops it there)
    b.setLength(s, len, std::abs(midi - from) <= 2 ? 0.012 : 0.04 + 0.012 * std::abs(midi - from));
    key_[s] = midi;
    since_[s] = 0.1;  // (the vibrato goes on)
    note_ = midi;
    touched(midi, s, semis, open_, 4, lastPlayed_, BassTouch::kSlide);
    return;
  }
  const BassOrn* orn = dead ? nullptr : ornNow(midi);
  // A planned slur: the finger goes a step on the string that sounds, no pluck.
  if (orn && orn->kind == BassOrn::kSlur && lastString_ >= 0 && lastMidi_ == orn->from && !harm_[lastString_] && sinceAny_ < 0.6 && midi >= open_[lastString_] &&
      midi - open_[lastString_] <= 14 && midi <= top_ && (key_[lastString_] < 0 || key_[lastString_] == orn->from)) {
    const int ls = lastString_;
    moves_.clear();
    b.setLength(ls, pluckLength(ls, midi - open_[ls]), orn->secs);
    for (int k = 0; k < 4; ++k)  // (the hand lies on the strings that ring along at the old note)
      if (k != ls && key_[k] < 0) b.damp(k, 30);
    key_[ls] = midi;
    since_[ls] = 0;
    scoop_[ls] = 0;
    vibSoon_[ls] = false;
    lastMidi_ = midi;
    if (midi > open_[ls]) hand_ = midi - open_[ls];
    note_ = midi;
    blowing_ = true;
    touched(midi, ls, midi - open_[ls], open_, 4, lastPlayed_, BassTouch::kSlur);
    return;
  }
  // Above G4: harmonics. A natural one where an open string has it (its
  // 2nd to 6th: 12, 19, 24, 28, 31 semitones over the open string, pure, so
  // the 5th is 14 c flat, as on the instrument), on the lowest such harmonic;
  // otherwise an artificial one: the note an octave (a twelfth, two octaves)
  // lower stopped, and touched at its half (third, quarter).
  int harmonic = 0, stopNote = midi;
  int s = -1;
  // The same note again (within ~1.2 s): a bassist does not pluck it twice alike. The two make
  // one gesture: the second changes the spectrum, the envelope or the resonance, one or two of
  //   - the finger: the other one, or a fingertip after the stacked pull, the flat finger or
  //     the thumb (clearer, punchier);
  //   - the place: nearer the bridge (brighter, focused), or (an echo) further up the board;
  //   - the pull: turned a little up, off the fingerboard (a snap against the ebony);
  //   - the string: the same pitch on the next one (open to stopped, or back), its own colour
  //     and decay;
  //   - a slide into it from a quarter- to a semitone below, on the attack;
  //   - a quick, narrow vibrato blooming on it (the first one straight);
  // and the two are never as loud: soft to strong (an upbeat) or strong to soft (an echo), when
  // the keys themselves are alike. The finger lands on the still swinging string a moment
  // before it pulls (Bass::pluck's holdDamp): a clean second attack. In a run of the same note
  // the pairs follow one another. (PJ_BASS_PAIRS=0: off.)
  static const bool kPairs = knob("PJ_BASS_PAIRS", 1) > 0;
  const bool again = !dead && kPairs && midi == lastMidi_ && midi <= top_ && sinceAny_ < 1.2 && pluckPlace(brightness_) >= 0;
  pairPos_ = again ? pairPos_ ^ 1 : 0;
  const bool second = again && pairPos_ == 1;
  enum { kWFinger = 1, kWPlace = 2, kWAngle = 4, kWString = 8, kWSlide = 16, kWVib = 32 };
  int ways = 0;
  bool echo = false;
  if (second) {
    static const int kAll[6] = {kWFinger, kWPlace, kWAngle, kWString, kWSlide, kWVib};
    static const double kP[6] = {0.25, 0.25, 0.12, 0.14, 0.1, 0.14};  // (how often each is the one)
    for (int pick = 0; pick < 2; ++pick) {
      double r = 0.5 * (urand() + 1);
      for (int w = 0; w < 6; ++w)
        if ((r -= kP[w]) <= 0 || w == 5) { ways |= kAll[w]; break; }
      if (urand() < 0) break;  // (one way, half the time)
    }
    echo = urand() < -0.2;  // (an upbeat more often than an echo)
  }
  if (midi > top_) {
    static const int kSemis[5] = {12, 19, 24, 28, 31};
    for (int n = 2; n <= 6 && s < 0; ++n)
      for (int k = 3; k >= 0 && s < 0; --k)
        if (midi == open_[k] + kSemis[n - 2] && key_[k] < 0) { s = k; harmonic = n; stopNote = open_[k]; }
    if (s < 0) {
      harmonic = midi - 12 <= top_ ? 2 : midi - 19 <= top_ ? 3 : 4;
      stopNote = midi - (harmonic == 2 ? 12 : harmonic == 3 ? 19 : 24);
      s = pickString(stopNote);
    }
  } else {
    s = pickString(midi);
    if (plan.string >= 0 && midi >= open_[plan.string] && (key_[plan.string] < 0 || key_[plan.string] == note_)) { s = plan.string; ways &= ~kWString; }
    if (ways & kWString) {  // the same pitch on a neighbouring string, if the hand reaches it
      int alt = -1;
      for (int k : {s - 1, s + 1})
        if (k >= 0 && k < 4 && midi - open_[k] >= 0 && midi - open_[k] <= 9 && (key_[k] < 0 || key_[k] == midi)) {
          alt = k;
          break;
        }
      if (alt >= 0) {
        if (key_[s] == midi) key_[s] = -1;
        b.damp(s, 45);  // (the first string let go under the hand)
        s = alt;
      } else {
        ways = (ways & ~kWString) | kWPlace;
      }
    }
  }
  const int semis = stopNote - open_[s];
  moves_.clear();
  int graceFrom = 0;  // (a half step to start from)
  if (orn && orn->kind == BassOrn::kGrace && harmonic == 0 && semis + orn->from >= 1) graceFrom = orn->from;
  // The pull: 2 mm (pp) to 9 mm (ff), with the dynamics knob; no two alike.
  const double v = velocity / 127.0;
  double depth = std::min(0.012, (0.002 + 0.007 * v * v) * (0.6 + 0.8 * dyn_) * (1 + 0.06 * urand()));
  if (second && std::abs(velocity - lastVel_) < 12)  // (keys alike: the hand shapes the two)
    depth = std::min(0.012, depth * (echo ? 0.78 : 1.2));
  // (a dead note: the same hand, a share of the pull it just made; its loudness is that of the
  // quarters round it, not the key's: PJ_BASS_DEAD_DEPTH)
  static const double kDeadDepth = knob("PJ_BASS_DEAD_DEPTH", 0.8);
  // (PJ_BASS_KEYFORCE: the key's level (gmKeyDb, voiceKey) as the pull's strength on that key: the
  // player evening the scale with the same stroke, the stroke itself the velocity's (until 2026-12-05
  // the key's dB moved the velocity: E1's keys arrived 20-35 harder, the stacked pull and its lean from a
  // file's 72; F3's 30-45 softer, the thumb up to a file's 80 and the flat finger to 112). Measured
  // 2026-12-05 (-play, dry, E1 F2 F3 at velocities 20-127): the level follows the pull as 20 log10 of it, within
  // 1.5 dB from 0.8 to 18 mm. What the most a hand pulls (PJ_BASS_KEYFORCE_MM, 12 mm, the old cap) cannot reach
  // is given up evenly over the dynamics in dB (as velocityRemap does): E1's top keeps its steps.)
  static const bool kKeyForce = knob("PJ_BASS_KEYFORCE", 1) > 0;
  const bool keyed = kKeyForce && keyFor_ == midi && !dead;
  keyFor_ = -1;
  if (keyed && keyDb_ != 0) {
    static const double kMost = knob("PJ_BASS_KEYFORCE_MM", 12) / 1000;
    const double lo = 0.002 * (0.6 + 0.8 * dyn_), hi = 0.0095 * (0.6 + 0.8 * dyn_);  // (the pull's span at this dynamics knob)
    double db = keyDb_;
    const double over = 20 * std::log10(std::max(1e-9, hi * std::pow(10.0, db / 20) / kMost));
    if (over > 0) db -= over * std::clamp(std::log10(std::max(depth, lo) / lo) / std::log10(hi / lo), 0.0, 1.0);
    depth = std::min(std::max(0.012, kMost), depth * std::pow(10.0, db / 20));
  }
  if (dead) depth = kDeadDepth * lastDepth_ * (1 + 0.06 * urand());
  else lastDepth_ = depth;
  // Where: the brightness knob (pluckPlace); loud notes a little nearer the
  // bridge.
  const double place = pluckPlace(brightness_);
  if (place < 0) {  // the wrong side of the bridge: the short length there pings
    const int sb = pickString(std::min(midi, top_));
    b.pluckBehind(sb, 0.6 * depth);
    lastMidi_ = -1;
    key_[sb] = midi;
    since_[sb] = 0;
    harm_[sb] = true;
    lastVel_ = velocity;
    lastString_ = -1;
    note_ = midi;
    blowing_ = true;
    sinceAny_ = 0;
    return;
  }
  // (PJ_BASS_PLUCK_BRIGHT: a hard double-bass pluck shifts closer to the bridge, compresses the
  // fingertip pad narrower, and snaps off its calloused edge faster so brightness climbs cleanly
  // from pp to ff; 0: the flatter velocity law as before.)
  static const bool kPluckBright = knob("PJ_BASS_PLUCK_BRIGHT", 1) > 0;
  double where = std::clamp(place - (kPluckBright ? 0.10 : 0.03) * (v - 0.5) + 0.01 * urand(), 0.06, 0.5);
  // Fast notes (the last pluck under 250 ms ago, fully by 120 ms): the hand
  // moves to the gap by the bridge (sul ponticello: tight and clear), and
  // the two fingertips take turns.
  const double fast = std::clamp((0.25 - sinceAny_) / 0.13, 0.0, 1.0);
  where += fast * (std::min(where, 0.09) - where);
  if (ways & kWPlace) where = std::clamp(where * (echo ? 1.35 : 0.7), 0.06, 0.5);
  // The pull's direction, the air knob: along the top (round, sustaining) at
  // its rest and below; turned up, more and more outward, so that the string
  // swings back onto the fingerboard (the growl, then the slap).
  // A hard key leans the pull a little outward (from velocity 100, to 0.3 rad at 127: the
  // string growls). The slap itself (1.25 rad, the string snapping back onto the ebony) is not
  // the key's: the bassist chooses it, now and then, for a strong note (planBassSlaps, from
  // the score; slapNext). PJ_BASS_SLAP=2: the key's velocity again, as before 2026-11-28.
  static const double kSlapMode = knob("PJ_BASS_SLAP", 1);
  const double snap = std::clamp((velocity - 100) / 27.0, 0.0, 1.0);
  const double lean = (kSlapMode > 1.5 ? 1.25 : 0.3) * snap * snap * (3 - 2 * snap);
  const double angle = std::max(std::clamp(0.05 + 1.25 * (air_ - 0.35) / 0.65, 0.0, 1.3), slapped ? 1.25 : lean) +
                       0.06 * urand() + (ways & kWAngle ? 0.3 : 0.0);
  // The hand, by the key's velocity: soft (up to 45) the thumb; then (to
  // 72) the flat finger, the index's side along the string; then the stacked
  // pull (index and middle as one); hard (from 100) the same pull turned
  // outward: snap, then slap. Fingertips taking turns when the
  // notes come fast (under ~210 ms apart); the thumb always with the
  // hardness knob turned down.
  int finger = hardness_ <= 0.75 || (velocity <= kThumbVel && fast <= 0.3) ? 3
               : fast > 0.3 ? -1 : velocity <= kFlatVel ? 4 : 2;
  if ((ways & kWFinger) && hardness_ > 0.75)  // (the other finger: a tip after a pad, the other tip after a tip)
    finger = lastFinger_ == 0 ? 1 : lastFinger_ == 1 ? 0 : (urand() < 0 ? 0 : 1);
  if (dead) finger = lastPlayed_;
  else lastPlayed_ = finger;
  lastFinger_ = finger;
  static const bool kLog = knob("PJ_BASS_LOG", 0) > 0;  // (tests, tools: the stroke chosen)
  if (kLog)
    say(stderr, "bass pluck key %d vel %d %s depth %.2f mm angle %.2f where %.3f keydb %+.1f\n", midi, velocity,
        finger == 3 ? "thumb" : finger == 4 ? "flat" : finger == 2 ? "stacked" : finger == -1 ? "tips" : finger == 0 ? "index" : "middle",
        depth * 1000, angle, where, keyed ? keyDb_ : 0.0);
  touched(midi, s, semis, open_, 4, finger, harmonic ? BassTouch::kHarmonic : dead ? BassTouch::kDead : slapped ? BassTouch::kSlap : BassTouch::kPluck);
  if (harmonic) {  // a fingertip near the bridge; the other hand's finger touches
    b.pluck(s, semis ? b.openLength(s) / std::exp2((semis + b.spec().openFlat[s]) / 12.0) : 0, 1.3 * depth, 0.085 + 0.01 * urand(), 0.05, 0);
    b.touch(s, harmonic);
  } else {
    // (the length by pluckLength: in a maqam the finger at its degree, src/maqam.h)
    const bool under = !graceFrom && plan.how == BassStroke::kScoop && semis + int(plan.from) >= 1 && s == plan.string;
    const double padScale = kPluckBright ? std::clamp(1.25 - 0.95 * fastPow(v, 1.2), 0.25, 1.3) : 1.0;
    const double edgeScale = kPluckBright ? std::clamp(1.45 - 1.25 * fastPow(v, 1.1), 0.18, 1.5) : 1.0;
    b.pluck(s, under ? pluckLength(s, semis + int(plan.from)) : semis ? pluckLength(s, semis + graceFrom) : 0, depth, where, angle, finger, 0.0, 0.0, edgeScale, padScale);
    if (under) {
      scoopIn_[s] = 0.015;  // (from where the string leaves the finger)
      scoopSecs_[s] = plan.secs;
      scoopTo_[s] = semis;
    }
    if (graceFrom) moves_.push_back({orn->wait, s, semis, orn->secs});
    else if (orn && orn->kind == BassOrn::kHiccup && semis > 0) {
      moves_.push_back({orn->wait, s, semis + orn->from, orn->secs});
      moves_.push_back({orn->wait + 0.055, s, semis, orn->secs});
    } else if (orn && orn->kind == BassOrn::kFall && semis + orn->from >= 1 && orn->at > 0.1)
      moves_.push_back({orn->at, s, semis + orn->from, orn->secs});
  }
  harm_[s] = harmonic != 0;
  sinceAny_ = 0;
  // (PJ_BASS_IDLEDAMP: the hands lightly on the strings not played, each dying at this rate (1/s);
  // 0, the default: they ring along freely. An open A string's octave sits on the body's strong
  // resonance near 109 Hz: after a hard pluck low on the E string the two ring on for a second,
  // louder than the note's own partials.)
  static const double kIdle = knob("PJ_BASS_IDLEDAMP", 0);
  if (kIdle > 0)
    for (int k = 0; k < 4; ++k)
      if (k != s && key_[k] < 0) b.damp(k, kIdle);
  // A ghost note (the mute pad held): the left hand lies on the string, the
  // pluck is a short thud of no clear pitch.
  if (flutter_ > 0 && !harmonic) {
    b.damp(s, 150);
    for (int k = 0; k < 4; ++k)  // (the hand lies across the others too)
      if (k != s && key_[k] < 0) b.damp(k, 60);
  }
  // A dead note in a line: two or three fingers flat on this string (PJ_BASS_DEAD_DAMP, 1/s); the
  // others are left as they are.
  static const double kDead = knob("PJ_BASS_DEAD_DAMP", 220);
  if (dead && !harmonic) b.damp(s, kDead);
  // Stopped notes are slid into a little from below (5-20 c, more when loud;
  // gone in ~50 ms): the finger settles.
  scoop_[s] = semis > 0 && !harmonic && fast < 0.3 ? (5 + 15 * v) * (0.5 + 0.5 * std::fabs(urand())) : 0;
  if ((ways & kWSlide) && semis > 0) scoop_[s] = 50 + 50 * std::fabs(urand());  // (a quarter- to a semitone below)
  if (orn) scoop_[s] = 0;  // (the ornament is the way in)
  vibSoon_[s] = (ways & kWVib) && semis > 0;
  if (plan.how == BassStroke::kScoop) scoop_[s] = 0;
  joins_[s] = !harmonic && plan.joins && s == plan.string;
  if (joins_[s] && plan.shift != 0) {
    shiftIn_[s] = plan.shiftIn;
    shiftSecs_[s] = plan.shiftSecs;
    shiftTo_[s] = semis + int(plan.shift);
  }
  lastMidi_ = dead ? -1 : midi;  // (no pair made with a dead note)
  if (semis > 0) hand_ = semis;
  key_[s] = midi;
  since_[s] = 0;
  lastVel_ = velocity;
  lastString_ = s;
  note_ = midi;
  blowing_ = true;
}

void BassPlayer::noteOff(int midi) {
  bool any = false;
  for (int s = 0; s < 4; ++s) {
    if (key_[s] == midi) {
      if (joins_[s] && !hold_) { if (ring_[s] <= 0) ring_[s] = 0.35; any = true; continue; }  // (it sounds on into the next)
      key_[s] = -1;
      // The left hand stops the string. A short note is stopped firmly (a
      // clean, dry end); a note held long is let go slowly: the finger lifts
      // and the sound trails off. The release knob scales it (turned up, the
      // note rings on).
      const double held = since_[s];
      const double firm = held < 0.15 ? 1.6 : held > 0.6 ? 0.55 : 1.6 - 1.05 * (held - 0.15) / 0.45;
      if (!hold_) {
        m_.bass().damp(s, std::clamp(firm * 1.2 / std::max(0.01, release_), 4.0, 120.0));
        // A dry stop takes the strings that rang along too (the hand lies on
        // them); after a long note they are left to ring.
        if (firm > 1.2)
          for (int k = 0; k < 4; ++k)
            if (k != s && key_[k] < 0) m_.bass().damp(k, 30);
      }
    }
    any |= key_[s] >= 0;
  }
  if (!any) {
    blowing_ = false;
    released();
  } else if (midi == note_) {
    for (int s = 0; s < 4; ++s)
      if (key_[s] >= 0) note_ = key_[s];
  }
}

void BassPlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    const double bdt = m / fs_;
    tick(bdt);
    {  // (how the instrument is turned: towards the string last plucked, lifted when loud)
      bool any = false;
      for (int s = 0; s < 4; ++s) any = any || key_[s] >= 0;
      m_.turnHints(lastString_, any ? lastVel_ / 127.0 : 0.5, 0);
    }
    sinceAny_ += bdt;
    if (!moves_.empty()) {  // (the left hand's ornaments, in order)
      for (Move& mv : moves_) mv.in -= bdt;
      while (!moves_.empty() && moves_.front().in <= 0) {
        const Move mv = moves_.front();
        moves_.erase(moves_.begin());
        if (mv.s >= 0 && mv.semis >= 0 && !harm_[mv.s] && key_[mv.s] >= 0) m_.bass().setLength(mv.s, pluckLength(mv.s, mv.semis), mv.glide);
      }
    }
    // Vibrato: slow and wide, on stopped strings, coming in after 250 ms.
    vibW_.turn(bdt, 0.85 * vibRate_);  // (the left hand's wheel, vibwheel.h: the plain turn, read as a sine)
    for (int s = 0; s < 4; ++s) {
      since_[s] += bdt;
      if (ring_[s] > 0 && (ring_[s] -= bdt) <= 0) letRing(s);
      if (key_[s] < 0) continue;
      if (shiftIn_[s] >= 0 && (shiftIn_[s] -= bdt) < 0) m_.bass().setLength(s, pluckLength(s, shiftTo_[s]), shiftSecs_[s]);
      if (tapIn_[s] >= 0 && (tapIn_[s] -= bdt) < 0) m_.bass().tap(s, tapDepth_[s], 0.1, 0.4, true);
      if (scoopIn_[s] >= 0 && (scoopIn_[s] -= bdt) < 0) m_.bass().setLength(s, pluckLength(s, scoopTo_[s]), scoopSecs_[s]);
      const double in = std::clamp((since_[s] - 0.25) / 0.3, 0.0, 1.0);
      // The stopping finger: the joystick slides it (sideways: up to two
      // semitones either way; pushed forward: it rocks, a vibrato on top of
      // the knob's), and it settles into each note from a little below.
      // (the second of a pair blooming: its own narrow vibrato, from 80 ms, ~12 c)
      const double soon = vibSoon_[s] ? 12 / 230.0 * std::clamp((since_[s] - 0.08) / 0.15, 0.0, 1.0) : 0.0;
      const double vib = 230 * vibOut() * (vibOrWheel() * in + soon + 0.3 * std::max(0.0, breathCtl_)) * vibW_.im();
      m_.bass().bend(s, key_[s] > open_[s] && !harm_[s] ? vib + 200 * roll_ - scoop_[s] * std::exp(-since_[s] / 0.05) : 0.0);
    }
    // The strings' height over the fingerboard, the air knob: at its rest and
    // below, high and clean; turned up, lower and lower: the strings graze
    // the board through the note (the growl).
    m_.bass().setAction(std::clamp(1.15 - 1.2 * (air_ - 0.35), 0.35, 1.5));
    // The mute pad struck: a rake, the fingers drawn across three muted
    // strings (G, D, A), 28 ms apart, as hard as the pad was hit.
    if (flutter_ > 0 && !rakeDown_) {
      rakeDown_ = true;
      rakeNext_ = 3;
      rakeClock_ = 0;
      rakeDepth_ = 0.002 + 0.006 * flutter_;
    }
    if (flutter_ <= 0) rakeDown_ = false;
    if (rakeNext_ > 0 && (rakeClock_ -= bdt) <= 0) {
      const int rs = rakeNext_;  // strings 3, 2, 1
      if (key_[rs] < 0) {
        m_.bass().pluck(rs, 0, rakeDepth_ * (1 + 0.1 * urand()), 0.2, 0.05, 0);
        m_.bass().damp(rs, 170);
      }
      --rakeNext_;
      rakeClock_ = 0.028;
      blowing_ = true;
    }
    m_.process(out + i, m);
  }
}

// ---------------------------------------------------------------- the bow

// The bow's place from the brightness knob (0.3 .. 2.5), as a share of the
// sounding length from the bridge:
//   knob 0     over the fingerboard's end (sul tasto): 0.20
//   knob 0.32  the usual place (at rest): 0.11
//   knob 1     at the bridge (sul ponticello): 0.03
// An unmeasured tremolo's strokes a second, by the instrument: the longer, heavier bow on the longer string
// turns more slowly: violin ~14, viola 13, cello 11.5, double bass 9.5 (estimates; the bows ~60, 70, 80 and
// 130 g, the arm's swing per stroke longer down the family). PJ_TREM_BYINST=0: every one 13, as before 2026-12-05.
static double tremStrokes(const char* name) {
  static const bool kBy = knob("PJ_TREM_BYINST", 1) > 0;
  if (!kBy) return 13.0;
  if (std::strcmp(name, "violin") == 0 || std::strcmp(name, "fiddle") == 0 || std::strcmp(name, "kontra") == 0) return 14.0;
  if (std::strcmp(name, "cello") == 0) return 11.5;
  if (std::strcmp(name, "contrabass") == 0) return 9.5;
  return 13.0;
}

// The bow's speed by the level (0 as written): the swell of a joystick, up only; with the volume
// lines (PJ_LINES) up and down alike, ~9 dB a unit (the rest is its loudness: src/midifile.cc lineMeans).
static double bowSwell(double b) {
  static const bool kLines = knob("PJ_LINES", 1) > 0;
  static const double kDb = knob("PJ_LINE_BOWDB", 9);
  return kLines ? fastPow(10.0, kDb * std::clamp(b, -0.5, 0.5) / 20) : 1 + 1.3 * std::max(0.0, b);
}
double BowPlayer::bowPlace(double brightness) {
  const double x = std::clamp((brightness - 0.3) / 2.2, 0.0, 1.0);
  return x < 0.32 ? 0.20 * fastPow(0.11 / 0.20, x / 0.32) : 0.11 * fastPow(0.03 / 0.11, (x - 0.32) / 0.68);
}

const char* BowPlayer::bowPlaceName(double brightness) {
  const double w = bowPlace(brightness);
  return w > 0.16 ? "over the fingerboard (sul tasto)" : w > 0.125 ? "towards the fingerboard" : w > 0.09 ? "the usual place"
       : w > 0.055 ? "towards the bridge" : "at the bridge (sul ponticello)";
}

BowPlayer::BowPlayer(BassModel& m) : BassPlayer(m), wait_(m.bass().spec().pizzWait), waitOwn_(wait_), stop_(stopHand(inst_.name)) {
  setDoubleStops(2);
  if (const char* t = std::getenv("PJ_BOW_RIDE_TEST")) setLevelRide(std::atof(t));
  {
    const std::string n = inst_.name;
    sulInst_ = n == "violin" || n == "fiddle" || n == "kontra" ? 0 : n == "viola" || n == "classical-viola" ? 1 : n == "cello" ? 2 : -1;
    m_.bass().setHighVeil(sulInst_ >= 0);
  }  // (tests: -seq, -note played at a ride, dB)
}

// The bow's own fall of level (dB, > 0) when its keys are played at the ride's velocity, the ride given as the velocity's
// ratio in dB on 35 dB a decade (setLevelRide). Measured 2026-12-10 (PJ_BOW_RIDE_TEST 0, -10, -20, -30, PJ_BOW_RIDE_COMP=0,
// -seq at velocity 110, 0.8 .. 2.3 s of a held note, five keys a string's octave apart over each instrument, averaged):
// not one slope: it flattens towards pianissimo, the bow's least speed (5 cm/s) and the landing taking over; the keys
// themselves scatter +-4 dB about it, as their velocities' own rows do. Past -30 the last step's slope.
double BowPlayer::rideDrop(double db) const {
  if (plucking()) return -db * 33.3 / 35;  // (the pull's depth: General MIDI's curve, pizzKey)
  static const double kViolin[4] = {0, 8.8, 13.9, 17.4}, kViola[4] = {0, 8.6, 16.5, 20.3}, kCello[4] = {0, 10.4, 17.4, 21.0},
                      kBass[4] = {0, 9.6, 14.6, 16.9};
  const std::string n = inst_.name;
  const double* t = n == "violin" || n == "fiddle" || n == "kontra" ? kViolin : n == "viola" || n == "classical-viola" ? kViola : n == "cello" ? kCello : kBass;
  const double x = std::max(0.0, -db / 10);  // (0 .. 3 the table's steps; a ride up: its first step's slope)
  if (db > 0) return -t[1] * db / 10;
  const int i = std::min(2, int(x));
  return t[i] + (t[i + 1] - t[i]) * (x - i);
}

double BowPlayer::baroqueHold() const {
  static const double kHold = knob("PJ_BAROQUE_HOLD", 1);
  return baroqueBow_ ? std::clamp(kHold, 0.0, 2.0) : 0.0;
}

void BowPlayer::setLevelRide(double db) {
  static const double kShare = knob("PJ_BOW_RIDE", 0.6);
  static const bool kComp = knob("PJ_BOW_RIDE_COMP", 1) > 0;
  if (kShare <= 0) return;
  rideDb_ = db;
  rideR_ = std::clamp(fastPow(10.0, kShare * db / 35), 0.1, 1.3);
  m_.setRideGain(kComp ? float(fastPow(10.0, rideDrop(35 * std::log10(ridePlayed())) / 20)) : 1.0f);
}

// The ride's ratio as far as the bow can play it: a key at velocity 110 under a ride of x1.3 is bowed at 127, x1.15. What
// the bow does not give is not given back by the model's gain either (it was: about half of a crescendo's top was lost).
// PJ_BOW_RIDE_TOP 0: the whole ratio, as before.
double BowPlayer::ridePlayed() const {
  static const bool kTop = knob("PJ_BOW_RIDE_TOP", 1) > 0;
  return kTop && rideR_ > 1 && rawVel_ > 0 ? std::clamp(127.0 / rawVel_, 1.0, rideR_) : rideR_;
}

void BowPlayer::setDoubleStops(int mode) {
  static const bool kOn = knob("PJ_DOUBLE_STOPS", 1) > 0;
  dsMode_ = kOn ? mode : 0;
}

void BowPlayer::seed(unsigned s) {
  BassPlayer::seed(s);
  noteVoice_ = s;
  graceRng_.reseed(streamSeed(Stream::kBowGrace, s));
  dsRng_.reseed(streamSeed(Stream::kBowDoubleStops, s));  // (each voice its own: every bowed player drew its double stops on one seed, the seed audit 2026-12-12)
  vib_.seed(s);
  vib_.rateMul = 1 + 0.08 * urand();
  vib_.depthMul = 1 + 0.15 * urand();
  vib_.setPhase(M_PI * (1 + urand()));
}

// One of a section: no two players stop a note at quite the same place (up to 6 cents either
// way, fixed for the player: open strings are what they are), shake alike (the vibrato's rate
// 12 % either way: 5.3 to 6.7 Hz on a violin; its depth 30 %; beginning up to 0.15 s later), or
// draw the bow alike (speed and pressure 10 %). Each is somewhere else in its bow, so the
// section's bow changes never fall together.
// A seat's place among its section's (0, 1, 2 ... as they sit, two to a stand): its share of the bow where its strokes
// begin (each stand's second player half a bow from the first; the stands by the golden ratio's turns, so any number of
// them spread evenly: 0, 0.62, 0.24, 0.85 ...).
void BowPlayer::stand(int index, std::shared_ptr<TurnBoard> board) {
  const double desk = std::fmod((index / 2) * 0.6180339887498949, 1.0);
  standPhase_ = std::fmod(desk + (index % 2 ? 0.5 : 0.0), 1.0);
  standIdx_ = index;
  board_ = std::move(board);
  if (board_ && int(board_->last.size()) <= index) board_->last.resize(size_t(index) + 1, -1e9);
}

void BowPlayer::blockStart() {
  if (board_ && standIdx_ >= 0 && standIdx_ < int(board_->last.size())) board_->last[size_t(standIdx_)] = lastTurnS_;
}

void BowPlayer::vary(unsigned seat) {
  seatId_ = seat;
  Rng r(streamSeed(Stream::kBowSeat, seat));
  auto u = [&]() { return r.sym(); };  // -1 .. 1
  static const bool kNoteEar = knob("PJ_SEAT_NOTE_EAR", 1) > 0;
  seatCents_ = (kNoteEar ? 2.5 : 6.0) * u();
  vib_.rateMul = 1 + 0.12 * u();
  vib_.depthMul = 1 + 0.3 * u();
  seatVibDelay_ = 0.075 * (1 + u());
  seatSpeed_ = 1 + 0.1 * u();
  seatPress_ = 0.1 * u();
  seatBow_ = 0.85 + 0.15 * u();  // (70 to 100 % of the hair)
  travel_ = 0.5 * (1 + u()) * seatBow_ * m_.bass().strokeLength();
  dir_ = u() > 0 ? 1 : -1;
  seated_ = true;
  seatRng_ = r;  // (its strokes go on drawing from the seat's stream)
  // Its section's habits, shared by the players of one kind of instrument and different from
  // the other sections': the vibrato's rate (7 % either way) and depth (15 %), when it begins,
  // the bow's speed (8 %: so its turning points) and pressure.
  r.reseed(streamSeed(Stream::kBowSection, uint32_t(m_.bass().spec().strings[0].f0 * 16)));
  vib_.rateMul *= 1 + 0.07 * u();
  vib_.depthMul *= 1 + 0.15 * u();
  seatVibDelay_ += 0.03 * (1 + u());
  seatSpeed_ *= 1 + 0.08 * u();
  seatPress_ += 0.05 * u();
  seatBow_ = std::min(1.0, seatBow_ * (1 + 0.08 * u()));
}

void BowPlayer::setHold(bool h) {
  hold_ = h;
  if (!h)
    for (int s = 0; s < 4; ++s)
      if (on_[s] && key_[s] < 0) lift(s);
}

// Which string, stopped where (as the plucked bass chooses), or which
// harmonic.
void BowPlayer::place(int& s, int midi, int& stopNote, int& harmonic) const {
  harmonic = 0;
  stopNote = midi;
  s = -1;
  if (flagS_ >= 0) { s = flagS_, harmonic = flagN_, stopNote = open_[s]; return; }  // (setFlageolet)
  if (midi > top_) {
    // Harmonics: an open string's 2nd to 4th where there is one (the bow
    // holds those well); otherwise the note an octave (a twelfth, two
    // octaves) lower, stopped, and touched at its half (third, quarter).
    static const int kSemis[3] = {12, 19, 24};
    for (int n = 2; n <= 4 && s < 0; ++n)
      for (int k = 3; k >= 0 && s < 0; --k)
        if (midi == open_[k] + kSemis[n - 2] && key_[k] < 0) { s = k; harmonic = n; stopNote = open_[k]; }
    if (s < 0) {
      // (Not stopped in the last fifth of the neck if a lower stop will do:
      // the short string there is hard to hold in two.)
      harmonic = midi - 12 <= top_ - 7 ? 2 : midi - 19 <= top_ - 7 ? 3 : midi - 24 <= top_ - 7 ? 4 : midi - 12 <= top_ ? 2 : 3;
      stopNote = midi - (harmonic == 2 ? 12 : harmonic == 3 ? 19 : 24);
      s = pickString(stopNote);
    }
  } else {
    s = pickString(midi);
    // An open string cannot be bent or shaken: a note the file bends, or that the player is to
    // shake on a long note, is stopped on the next string down instead (a violinist's and a
    // violist's 4th finger in the first position, a cellist's in the fourth), where the hand
    // reaches it and that string is free. The lowest string's open note has no other place.
    if (avoidOpen_ && s >= 0 && midi == open_[s]) {
      int best = -1;
      for (int k = 0; k < 4; ++k)
        if (open_[k] < midi && midi - open_[k] <= 12 && (key_[k] < 0 || key_[k] == midi) && (best < 0 || open_[k] > open_[best])) best = k;
      if (best >= 0) {
        s = best;
        ++stoppedOpen_;
        static const bool kLog = knob("PJ_BOW_LOG", 0) > 0;  // (tests)
        if (kLog) say(stderr, "open string's note %d stopped on string %d (%d so far)\n", midi, s, stoppedOpen_);
      }
    }
  }
}

// The bow comes to string s for this key (newStroke: from the air; else it
// is already moving: a slur across the strings).
void BowPlayer::start(int s, int midi, int stopNote, int harmonic, int velocity, bool newStroke) {
  Bass& b = m_.bass();
  const bool wasOn = on_[s];  // (the bow on this string as the key came: the finger fall's)
  if (ds_[s]) dropStop(s);  // (a string anew: a double stop's again only if its caller says so)
  const int semis = stopNote - open_[s];
  sulKey_[s] = midi == sulPendKey_ && s == sulPend_ && !harmonic ? midi : -1;
  {
    static const bool kLog = knob("PJ_BOW_LOG", 0) > 0;  // (tests: each stroke's string)
    if (kLog) say(stderr, "stroke key %d string %d semis %d%s\n", midi, s, semis, newStroke ? " new" : "");
  }
  // (A stiff string's harmonics run sharp: the hand stops an artificial one
  // ~7 c lower, by ear.)
  b.finger(s, harmonic ? (semis ? b.openLength(s) / std::exp2((semis + b.spec().openFlat[s] - 0.07) / 12.0) : 0) : stopLength(b, s, semis));
  harmN_[s] = harmonic ? harmonic : 1;
  if (harmonic) b.touch(s, harmonic, 1e9, knob("PJ_ARCO_TOUCH", 6000));
  key_[s] = midi;
  kept_[s] = -1;
  const int fingerWas = fingerKey_[s];
  fingerKey_[s] = harmonic ? -1 : midi;
  since_[s] = 0;
  slurT_[s] = 1e9;
  harm_[s] = harmonic != 0;
  vel_[s] = velocity;
  rideV0_[s] = ridePlayed();
  body_[s] = curBody_ > 0 ? curBody_ : velocity, bodyT_[s] = 0;
  on_[s] = true;
  strokeT_[s] = newStroke ? 0 : 0.5;
  if (newStroke) handSince_ = 0;  // (the hand's vibrato timed from the stroke: PJ_STRING_VIB_CARRY)
  // (the Baroque bow, by the director's era (kCueEra 1; PJ_BAROQUE_BOW_STROKE 0: as the modern bow): the stroke's
  // length for its fall, the planned bow (kCueBowLeft) or the note's own)
  static const bool kBaroqueStroke = knob("PJ_BAROQUE_BOW_STROKE", 1) > 0;
  baroqueBow_ = kBaroqueStroke && cued_ && std::lround(cue_.v[kCueEra]) == 1;
  {  // (the bell, PJ_BELL_CLASSICAL (0.3; the owner, 2026-12-09: "there are other classical pieces with different kinds of bowing, this is more for baroque"): the Classical player's stroke shaped as the Baroque one, a little less)
    static const double kBellClassical = knob("PJ_BELL_CLASSICAL", 0.3);
    const long era = cued_ ? std::lround(cue_.v[kCueEra]) : 0;
    // (PJ_BELL_UNCUED: the bell of a stroke whose era no director tells (a file played literally, PJ_DIRECTOR=0:
    // nuotintaja's renders, whose held notes fell 1 dB/s against the recording's 25); 0: none, as before)
    static const double kBellUncued = knob("PJ_BELL_UNCUED", 0.0);
    bell_ = !kBaroqueStroke ? 0.0 : era == 1 ? 1.0 : era == 2 ? kBellClassical : kBellUncued;
  }
  if (newStroke) stroke_ = askedStroke_, depth_ = askedDepth_;  // (the notes slurred to it: under the same stroke, each with its energy)
  if (newStroke) fallT_ = 0, fallLen_ = bowLeft_ > 0 ? bowLeft_ : cued_ && cue_.v[kCueOwnLen] > 0 ? double(cue_.v[kCueOwnLen]) : 0.5;
  // (a slurred stroke, more notes under this bow (kCueBowLeft over this note's own, or bound to the next: kCueLegato),
  // much less of a bell (PJ_BELL_SLUR, 0.2 of it; the owner, 2026-12-09: "the bell should only be if it is not a
  // slur ... otherwise the next note will be not very loud"): the slur's notes said at one level, the bow lifting only
  // after its last)
  if (newStroke) {
    static const double kBellSlur = knob("PJ_BELL_SLUR", 0.2);
    const bool slurred = cued_ && (cue_.v[kCueBowLeft] > 1.05f || cue_.v[kCueLegato] > 0.5f);
    strokeBell_ = bell_ * (slurred ? kBellSlur : 1.0);
  }
  b.unbounce(s);  // (a bounce is asked note by note: strike)
  // (a separate stroke shaped, PJ_BOW_LANCE: a melody's long one (0.4 s on) porte, the weight leaned in early; a detached
  // one of 0.12-0.4 s lance, the speed's swell and its ease at the end; by the director's cue; an accent bites instead)
  shape_[s] = 0;
  static const bool kLance = knob("PJ_BOW_LANCE", 1) > 0;
  if (kLance && newStroke && !stroke_ && cued_ && velocity < 100 && !harmonic && legno_ == 0) {
    const double own = cue_.v[kCueOwnLen];
    // (the ease at the end is the stroke's, not its first note's: with more notes slurred under the bow it comes at the
    // last one's end, kCueBowLeft; not known: none)
    auto strokeEnd = [&](double len) {
      return cue_.v[kCueBowLeft] > 1.05f ? double(cue_.v[kCueBowLeft]) * len : cue_.v[kCueLegato] > 0.5f ? 1e9 : len;
    };
    if (own >= 0.4 && cue_.v[kCueMelody] > 0.5 && asks(1)) shape_[s] = 2, shapeLen_[s] = own, shapeEnd_[s] = strokeEnd(own);
    else if (own >= 0.12 && own < 0.4 && cue_.v[kCueLegato] < 0.5 && asks(0)) shape_[s] = 1, shapeLen_[s] = own, shapeEnd_[s] = strokeEnd(own);
  }
  // (a new stroke not accented lands, Bass::landNext: the weight settles over 0.6 x the stroke's ease-in (15 .. 80 ms),
  // the bow at half its speed as it touches; an accent, 100 and over, bites as before: the weight first. PJ_BOW_LAND,
  // the share of the ease-in; 0: the old start)
  static const double kLand = knob("PJ_BOW_LAND", 0.6);  // (mode 2, the weight landing at the stroke's speed: "land2 is good", 2026-12-06)
  // (only from the air: a bow change or a crossing on the heels of the last note, the bow still on the strings, keeps
  // its weight and starts as before; PJ_BOW_LAND_GAP s of silence first, the time the bow needs to leave)
  static const double kLandGap = knob("PJ_BOW_LAND_GAP", 0.1);
  if (kLand > 0 && newStroke && !b.bowing(s) && velocity < 100 && sinceOff_ >= kLandGap) {
    const double v = velocity / 127.0, attack = std::clamp((0.14 - 0.13 * v) * b.spec().attackScale / hardness_, 0.006, 0.25);
    static const double kArrive = knob("PJ_BOW_LAND_ARRIVE", 0);
    static const double kLandMs = knob("PJ_BOW_LAND_MS", 0);  // (a fixed landing, ms; 0: by the stroke's ease-in)
    // (the Baroque hold, the hand a few centimetres up the stick and little weight behind it: the stroke begins with "a small softness", Leopold Mozart
    // 1756; PJ_BAROQUE_HOLD, 1: its landing twice as long, and below the first finger's lever shorter: less weight to press with)
    landed_[s] = kLandMs > 0 ? 1e-3 * kLandMs : std::clamp(kLand * attack * (1 + baroqueHold()), 0.015, 0.1);
    b.landNext(s, landed_[s], kArrive);
    if (std::getenv("PJ_JOIN_LOG"))
      std::fprintf(stderr, "land key %d %.0f ms own %.3f s since-off %.3f s\n", midi, 1e3 * landed_[s], cued_ ? double(cue_.v[kCueOwnLen]) : -1.0, sinceOff_);
  } else if (newStroke) {
    landed_[s] = 0;
  }
  // The elegant start (PJ_BOW_GRACE, 1; heard "grace is nice", 2026-12-10; 0: as before; the owner, 2026-12-10: "add elegance and make the start of a bowed
  // sound more interesting"): an unaccented new stroke of 0.15 s or more begins as a player draws a beautiful tone out
  // of the string rather than switching it on.
  //   - The hair rolls in: the stick leant towards the fingerboard, its far edge touching (PJ_BOW_GRACE_ROLL, 0.5 of
  //     the tilt's way, on the banded bows), rolled flat to the stroke's own tilt.
  //   - The place settles: PJ_BOW_GRACE_DIST (15 %) further from the bridge, drawn in to the stroke's place: the tone
  //     blooming from its darker side.
  //   - Both more on a soft note (x 0.5 .. 1 from ff to pp) and a long one (full from 0.6 s), over PJ_BOW_GRACE_T
  //     (0.12 s on the violin, x (196 Hz / the lowest string)^0.5: the double bass 2.2 x; x 0.7 .. 1.3 soft; at most
  //     0.4 of the note), eased (a raised cosine).
  //   - Half of it where the hair is still on the string (a bow change).
  //   - No two the same: each amount 25 % either way, the time 20 % (the voice's own draws, Stream::kBowGrace).
  //   - Some plain (the owner on hearing it, 2026-12-10: "grace is nice ... the plainness of 'off' is also somewhat
  //     nice"): PJ_BOW_GRACE_PLAIN (0.25) of the starts as before, drawn note by note.
  // The catch (PJ_BOW_CATCH): the string set going. Helmholtz motion once running holds under less weight than it takes
  // to start it (Guettler's attack: the force wanted grows with the bow's acceleration), so a player sets the hair in
  // with a little more weight and eases it once the string speaks. Without it the double bass's strings slipped twice a
  // period for 0.2 .. 0.6 s after a start (its ear leaning in 0.2 a step every four of its long periods): a whistling,
  // fundamental-less stretch after the attack (the owner, 2026-12-10: "try to avoid a dead zone after attack with bass").
  // PJ_BOW_CATCH of the pressure's units, held through the landing (the weight lands on it: no thump, the landing's
  // first touch as light) and eased out over PJ_BOW_CATCH_T (x (196 Hz / the lowest string)^0.5, as the grace) by a
  // raised cosine. The light landing's airy start on the violin kept in part: the catch x 0.5 there, growing to all of it
  // on the cello and the double bass with the lowest string's log (PJ_BOW_CATCH_TOP, the violin's share).
  // Measured (PJ_SLIP_PROBE, 48 notes each, 5 periods in a row slipping once): the double bass's median start 237 -> 82 ms
  // (over 300 ms: 17 -> 1), seeds 2-4 alike; 0.65 and 1.0-1.2 worse, chaotic in between; the cello 189 -> 117, the viola
  // 150 -> 65, the violin 97 -> 35 (at 0.8 on all). No thump anywhere (first 3 ms under 0.04 of the steady peak).
  static const double kCatch = knob("PJ_BOW_CATCH", 0.8), kCatchT = knob("PJ_BOW_CATCH_T", 0.08), kCatchTop = knob("PJ_BOW_CATCH_TOP", 0.5);
  catchT_[s] = 0;
  if (kCatch > 0 && newStroke && !harmonic && legno_ == 0) {
    const double low = std::max(20.0, b.spec().strings[0].f0);
    const double deep = std::clamp(std::log(196.0 / low) / std::log(196.0 / 65.4), 0.0, 1.0);
    catchT_[s] = kCatchT * std::sqrt(196.0 / low);
    // (a pianissimo start stays light, its airy start its own: none at v25 (PJ_BOW_CATCH_V0 0.2 of the velocity's range),
    // all of it from v38 (+ PJ_BOW_CATCH_V 0.1; 0.2 left the double bass's v40 starts slow, 7 of 48 over 300 ms against 4); at v25 a catch of 0.2 already set the cello's C2 and D2 under the elastic
    // bow slipping twice a period for good, the soft weight after it too light to bring them back)
    static const double kCatchV0 = knob("PJ_BOW_CATCH_V0", 0.2), kCatchV = knob("PJ_BOW_CATCH_V", 0.1);
    catchP_[s] = kCatch * (kCatchTop + (1 - kCatchTop) * deep) * std::clamp((velocity / 127.0 - kCatchV0) / kCatchV, 0.0, 1.0);
    // (a high note wants none: its string, short, runs many periods within the stroke's ease-in and speaks as the motion
    // running does; the weight added there pressed it past its window into a lock between once and twice a period. The
    // cello's D5 at v100 in a rising line of 1.2 s notes slipped 1.23 times a period (723 Hz, 1 % of its energy on its
    // harmonics, the panel's) for its first 0.45 s; C5-E5 alike. The catch whole up to PJ_BOW_CATCH_HIGH / 2 (3) x the
    // lowest open string, none from PJ_BOW_CATCH_HIGH (6) x, by the log between: the cello full to G3, none from G4.
    // Measured on the cello's rising lines (A3 .. E6 at v100, 56 notes, two draws): the 80 c harmonic share's severity
    // 12.8 / 15.6 -> 0 / 0; round 2's 1029 long notes 11.4 / 9.7 -> 13.1 / 11.9, chaotic. 0: as before)
    static const double kCatchHigh = knob("PJ_BOW_CATCH_HIGH", 6);
    if (kCatchHigh > 0) catchP_[s] *= std::clamp(std::log2(kCatchHigh * low / (440.0 * std::exp2((midi - 69) / 12.0))), 0.0, 1.0);
  }
  static const double kGrace = knob("PJ_BOW_GRACE", 1);
  graceT_[s] = 0;
  graceHeard_[s] = false;
  if (newStroke) earStep_[s] = 0, earOff_[s] = earWay_[s] = 0;  // (the ear's trial begins anew with the stroke)
  reCatch_[s] = -1e9, earN_[s] = 0;  // (and each key's string is heard anew: PJ_SLIP_EAR_RECATCH)
  {  // (the ear's setting going anew weighs as the catch would: its share by the instrument and the key's velocity; none
     // at pianissimo, where an added weight left the cello's open C and G and the double bass's A1 at v16 .. v40 locked
     // 1.2 .. 1.6 times a period, the soft weight after it too light to bring them back, as the catch's own note says)
    static const double kCatchV0 = knob("PJ_BOW_CATCH_V0", 0.2), kCatchV = knob("PJ_BOW_CATCH_V", 0.1), kCatchTop = knob("PJ_BOW_CATCH_TOP", 0.5);
    const double deep = std::clamp(std::log(196.0 / std::max(20.0, b.spec().strings[0].f0)) / std::log(196.0 / 65.4), 0.0, 1.0);
    reShare_[s] = (kCatchTop + (1 - kCatchTop) * deep) * std::clamp((velocity / 127.0 - kCatchV0) / kCatchV, 0.0, 1.0);
  }
  if (kGrace > 0 && newStroke && !harmonic && legno_ == 0 && velocity < 100 && !(cued_ && cue_.v[kCueAccent] >= 0.5)) {
    const double own = cued_ && cue_.v[kCueOwnLen] > 0 ? double(cue_.v[kCueOwnLen]) : 0.5;
    static const double kPlain = knob("PJ_BOW_GRACE_PLAIN", 0.25);
    if (own >= 0.15 && graceRng_.unit() >= kPlain) {
      static const double kGDist = knob("PJ_BOW_GRACE_DIST", 0.15), kGRoll = knob("PJ_BOW_GRACE_ROLL", 0.5), kGT = knob("PJ_BOW_GRACE_T", 0.085);
      const double v = velocity / 127.0, soft = 1 - v, longK = std::clamp(own / 0.6, 0.0, 1.0);
      const double onString = b.bowing(s) ? 0.5 : 1.0;
      const double j1 = 1 + 0.25 * graceRng_.sym(), j2 = 1 + 0.25 * graceRng_.sym(), j3 = 1 + 0.2 * graceRng_.sym();
      const double size = std::sqrt(196.0 / std::max(20.0, b.spec().strings[0].f0));
      graceDist_[s] = kGrace * onString * kGDist * (0.5 + 0.5 * soft) * longK * j1;
      graceRoll_[s] = b.bowBands() > 1 ? kGrace * onString * kGRoll * (0.4 + 0.6 * soft) * longK * j2 : 0.0;
      graceT_[s] = std::min(0.4 * own, kGT * size * (0.7 + 0.6 * soft) * j3);
    }
  }
  // The finger lands first (PJ_BOW_FINGERFALL, 1: heard "finger is nice", 2026-12-10; x PJ_BOW_GRACE): a stopped note's finger coming down on a
  // string the bow was not playing as the key came, where no finger was at that stop: its fingertip's small knock on the string (Bass::tap,
  // soft: flesh), heard just before the bow speaks (the bow lands over 15-80 ms). Deeper on a heavier string (x the
  // string's length over the violin's 0.33 m), a little with the key's force.
  // Half of them 2 dB softer (PJ_BOW_FINGERFALL_SOFT, 0.5; the owner: "finger is nice ... perhaps sometimes the finger
  // could make slightly less sound, like 2 db less"), drawn note by note.
  static const double kFall = knob("PJ_BOW_FINGERFALL", 1);
  if (kFall > 0 && kGrace > 0 && newStroke && semis > 0 && !harmonic && legno_ == 0 && fingerWas != midi && !wasOn) {
    const double v = velocity / 127.0;
    static const double kFallSoft = knob("PJ_BOW_FINGERFALL_SOFT", 0.5);
    const double softer = graceRng_.unit() < kFallSoft ? 0.794 : 1.0;  // (-2 dB)
    fall_[s] = kFall * softer * 0.00012 * (0.6 + 0.4 * v) * (b.openLength(s) / 0.33);  // (tapped once the bow is set on: process())
  }
  // (an accented new stroke bites, Bass::biteNext, by the note's length (the director's cue; a key alone: martele):
  // under 0.15 s colle (a small, sharp pinch and flick, the bow off at the end), under 0.6 s, or nothing else sounding,
  // martele (a firm pinch, a fast pull let go at the break), a long note's accent fouette (thrown, the weight at the
  // touch, the bow fast). PJ_BOW_BITE 0: the old start; 1 until heard: 0)
  static const bool kBite = knob("PJ_BOW_BITE", 1) > 0;  // (heard better, 2026-12-07)
  // (a sforzando under the file's ride bites whatever the ridden velocity: sforzandoBite, Sforzando.md step 3)
  const double sfz = std::exchange(sfzBite_, -1.0);
  // (a sforzando is not a choice of the phrase's palette: asks. A new stroke on the string just played bites too: the bow
  // let go counts as on the string for some 0.13 s, and an accent among repeated notes was an ordinary bow change.
  // PJ_BITE_ONSTRING 0: from the air alone, as before)
  static const bool kOnString = knob("PJ_BITE_ONSTRING", 1) > 0;
  if (kBite && (asks(9) || sfz >= 0) && newStroke && (kOnString || !b.bowing(s)) && (velocity >= 100 || sfz >= 0 || (cued_ && cue_.v[kCueAccent] >= 0.5)) && !harmonic) {
    static const int kKind = int(knob("PJ_BOW_BITE_KIND", 0));  // (tests: 1 colle, 2 martele, 3 fouette)
    const double len = kKind ? (kKind == 1 ? 0.1 : kKind == 2 ? 0.3 : 1.0) : cued_ && cue_.v[kCueOwnLen] > 0 ? double(cue_.v[kCueOwnLen]) : 0.3;
    const double hard = std::max(sfz, std::clamp((velocity - 100) / 27.0, 0.0, 1.0));
    static const bool kSfzLog = knob("PJ_SFZ_LOG", 0) > 0;
    if (kSfzLog && sfz >= 0) std::fprintf(stderr, "  sfz bite key %d vel %d len %.2f\n", midi, velocity, len);
    if (len < 0.15) b.biteNext(s, 1.5 + 0.4 * hard, 0.006, 1.9 + 0.3 * hard, 0.0015, 0.003, 0.03);       // (colle)
    else if (len < 0.6) b.biteNext(s, 1.7 + 0.5 * hard, 0.010, 1.5 + 0.3 * hard, 0.002, 0.004, 0.07);   // (martele)
    else b.biteNext(s, 1.8 + 0.6 * hard, 0.0, 1.5 + 0.2 * hard, 0.0, 0.008, 0.08);                       // (fouette)
  }
  // (col legno battuto: the stick struck on the string where the bow plays, the hair kept off it: a hard blow aside,
  // let go at once, the wood's own click in it; tratto is shaped in the stroke's speed and weight)
  static const int kLegnoForce = int(knob("PJ_COL_LEGNO", 0));  // (tests: every note col legno, 1 tratto, 2 battuto)
  if (kLegnoForce) legno_ = kLegnoForce;
  if (legno_ == 2 && newStroke) {  // (the hair kept off: the stroke's bow not drawn, sample(); the blow a finger's mechanics)
    const double v = velocity / 127.0, len = b.length(s);
    static const double kBatt = knob("PJ_LEGNO_BATTUTO", 0.5);  // (x a mm-deep pull: the wood's blow: peaks ~1/3 of an arco note's)
    b.tap(s, kBatt * (0.0003 + 0.0012 * v) * std::sqrt(len / b.openLength(s)), std::max(0.01, len - std::max(0.02, dist_[s])), 0.0);
  }
  if (semis > 0) hand_ = semis;
  // (PJ_SEAT_NOTE_EAR, 1: a section seat draws a fresh per-note stop error (SD ~5.2 c; combined
  // with seatCents_ ~5.5-7 c) and pulls it toward the section mean over ~0.5 s while held.)
  static const bool kSeatNoteEar = knob("PJ_SEAT_NOTE_EAR", 1) > 0;
  seatNoteCents_[s] = kSeatNoteEar && seatId_ > 0 && semis > 0 && !harmonic
                          ? 9.0 * Rng(streamSeed(Stream::kBowSeatNote, seatId_ & 0xffff, uint32_t(midi & 127), (++seatNoteSeq_) & 0xffff)).sym()
                          : 0.0;
  lastVel_ = velocity;
  lastString_ = s;
  note_ = midi;
  blowing_ = true;
  sinceAny_ = 0;
}

// The release (the owner, 2026-12-13: "cello: perhaps roll the finger a little higher pitch when releasing string: that
// way the pitch doesn't end in the end of the note when the bow removes its pressure giving tension to the string?").
// Bowed, a stopped string sounds at the bow's pitch: the stick-slip holds its overtones in one series, above the
// string's own the more the hair grips and the bigger the swing (its stretch, PJ_BASS_TMOD). As the hair's weight goes
// (~20 ms after the bow is lifted) it rings at its own: each overtone at its mode's pitch as the bridge and the body
// pull it, its stiffness's stretch heard, the swing's going as it dies. Measured (tools/releasedrift.py: dry, vibrato
// off, the open strings' sympathy off, the heard pitch over 30 .. 250 ms after the bow against its last 0.35 s): the
// cello's low stopped notes fall flat, more the louder (E2 5 c at v40, 9 at v80, 15 at v120; B2 1, 5, 10; C#2-B2 6.7 c
// on average, C3-B3 4.9); from E4 up hardly at all, a few cents either way (A4 rings 6 c sharp: a body mode near it
// rings on at its own pitch). The high register does not sag here; the low one does. What a player does about it,
// with the left hand:
//   - PJ_RELEASE_HAND (1; 0: as before): the hand after the bow has left as PJ_STRING_VIB_AFTER meant it, its vibrato
//     fading on around where the note was and the ear's finger (intone) kept, till the finger leaves the string; the
//     key is let go before the bow leaves, so the hand stood still where the vibrato happened to be (on average where
//     the note was, but up to 30 c off on one note: the cello's D5 30 c flat).
//   - PJ_RELEASE_ROLL (0 .. 1): the finger rolls towards the bridge as the ring falls, or back where it goes sharp,
//     by ear: the player hears the note against where the finger stands, under the bow (its period against the
//     string's tuned fundamental) and once the hair is off (its first six partials, each against that many times the
//     fundamental, weighted by its energy, over ~60 ms), and rolls by the difference; ahead of the ear, as the bow
//     leaves, by what it knows: the bowed note's height over the finger, less its overtones' own stretch (the string's
//     stiffness) and how the bridge and the body pulled the key the last time it was let go; a cent or two not
//     chased. The vibrato and the roll move the finger and what it is heard against alike; a ringing tone (an open
//     string's harmonic ringing along) and a body mode ringing on are not the finger's, and not heard as it. The
//     violin's and the viola's low notes fall as the cello's (their lowest octave 8.6 and 12.7 c on average at v40 and
//     v120, now 1.8 and 5.6); the double bass's ring does not, and it rolls only with its player's ear
//     (PJ_STRING_EAR_BASS).
//   - PJ_RELEASE_VIBBIAS (0 .. 1): the vibrato ringing on after the bow is widened on the side the ring falls from
//     (its upper half for a flat-falling ring), its mean moved by what that can (the half at most doubled: the width
//     / pi); with the roll on, the roll takes the rest.
//   - PJ_RELEASE_LHEASE (0 .. 1): the finger's press eases as the bow lightens (against the note's most force) and as
//     it leaves: the flesh's share of the stopped string's losses less by up to PJ_RELEASE_LHEASE_MAX (0.5) of it,
//     the string not pinned dull under it (Bass::setFingerEase): the ring's high partials die slower, its pitch as it
//     was.
// Open strings and harmonics have no finger: none of it acts on them.
// What the owner heard in it ("sometimes there were intonation inaccuracies and wobbling", 2026-12-13), and after:
//   - PJ_RELEASE_BIASREST (1): with the roll on, the widened half of the vibrato takes only what the roll does not;
//     before, the roll took the rest of the widening, so the widening moved nothing and only made the vibrato
//     lopsided (the upper half to twice the lower, +25 against -10 c on the low notes).
//   - PJ_RELEASE_GUESS (1: as before): a key the player has not let go yet in the piece guessed only that share ahead
//     of the ear. Measured (tools/releasedrift.py, every key a first time): 0.5 took the cello's D5 v120 from +4.9 to
//     +3.4 c but left its low octave 0.7 c flatter (mean |fall| 3.5 -> 4.2 c): left at 1. The roll's first guesses
//     on the high notes are small (the bowed note +2 c over the finger, its ring +0.5): D5's and C5's single draws
//     moved by the bowed string's chaos and by the ear's misreadings (PJ_BOW_PITCH_EAR_MATCH: C5 v120 -4.4 -> 0.0).
//   - PJ_RELEASE_VIBNARROW (0: off): the vibrato after the bow narrowing with the ring's amplitude (to that power),
//     besides PJ_STRING_VIB_AFTER's time; measured no better (the string's energy stays up until its finger damps it).
//   - the ear's own misreadings under the bow (intone: PJ_BOW_PITCH_EAR_REACH, PJ_BOW_PITCH_EAR_MATCH).
static bool relHand() {
  static const bool k = knob("PJ_RELEASE_HAND", 1) > 0;
  return k;
}
static double relRoll() {
  static const double k = std::clamp(knob("PJ_RELEASE_ROLL", 1), 0.0, 1.0);
  return k;
}
static double relBias() {
  static const double k = std::clamp(knob("PJ_RELEASE_VIBBIAS", 1), 0.0, 1.0);
  return k;
}
static double relEase() {
  static const double k = std::clamp(knob("PJ_RELEASE_LHEASE", 1), 0.0, 1.0) * std::clamp(knob("PJ_RELEASE_LHEASE_MAX", 0.5), 0.0, 0.9);
  return k;
}
static bool releaseOn() {
  static const bool k = relHand() || relRoll() > 0 || relBias() > 0 || relEase() > 0;
  return k;
}

// (each block of a bowed string: a new note's press firm again; where it may roll, the ear on it: from 0.15 s in, the
// bowed note's pitch against the finger, its releases from the hair (one a period) counted against the turns of the
// string's tuned fundamental over the same time, >= 0.12 s at a time (the vibrato's and the ear's own moves in both
// alike); the last two such spans' mean kept)
void BowPlayer::releaseTrack(int s) {
  Bass& b = m_.bass();
  Release& r = rel_[s];
  if (r.key != key_[s]) {
    r.key = key_[s];
    r.forcePk = 0;
    r.looked = r.have = r.anchor = false;
    b.setFingerEase(s, r.ease = 0);  // (and the last ring's ease let go)
  }
  // (the double bass's player tunes by ear only with PJ_STRING_EAR_BASS, and so rolls only then: its ring measured
  // 1 .. 5 c sharper with the roll, tools/releasedrift.py)
  static const bool kBassEar = knob("PJ_STRING_EAR_BASS", 0) > 0;
  r.listen = (relRoll() > 0 || relBias() > 0) && key_[s] > open_[s] && !harm_[s] &&
             (kBassEar || std::strcmp(inst_.name, "contrabass") != 0);
  if (!r.listen) return;
  const double t = b.stepClock(), f = b.tunedHz(s);  // (f: as it was over the block just played)
  const unsigned n = b.releases(s);
  if (!r.looked) {
    r.looked = true;
    r.clk = t, r.phi = 0, r.lastR = n;
    return;
  }
  if (n != r.lastR) {
    const double tr = b.releaseAt(s), phr = r.phi + f * (tr - r.clk);
    if (since_[s] > 0.15) {
      if (r.anchor && tr - r.anchorT >= 0.12 && phr > r.anchorPhi) {
        const double x = 1200 * std::log2(double(n - r.anchorR) / (phr - r.anchorPhi));
        if (std::fabs(x) < 40) r.bow = r.have ? 0.5 * (r.bow + x) : x, r.have = true;  // (not a double slip's count)
      }
      if (!r.anchor || tr - r.anchorT >= 0.12) r.anchor = true, r.anchorR = n, r.anchorT = tr, r.anchorPhi = phr;
    }
    r.lastR = n;
  }
  r.phi += f * (t - r.clk);
  r.clk = t;
}

// (the ring heard once the hair is off: each of the string's first six modes, both ways, by how fast its swing turns
// against where it is tuned; its cents against that many times the tuned fundamental (its stiffness's stretch heard, as
// the bridge's and the body's pull and the swing's own stretch are), weighted by its energy; a running mean from the
// hair's leaving, ~60 ms on (a mode by itself: the beat of its two ways or of string and body is no pitch to follow))
void BowPlayer::releaseHear(int s, double bdt) {
  constexpr int K = Release::kModes;
  Release& r = rel_[s];
  float zr[2 * K], zi[2 * K], w[2 * K];
  m_.bass().modes(s, K, zr, zi, w);
  if (r.span > 0) {
    const double e = std::max(1 - std::exp(-bdt / 0.06), bdt / (r.span + bdt));
    double num = 0, den = 0;
    for (int d = 0; d < 2; ++d)
      for (int k = 0; k < K; ++k) {
        const int i = d * K + k;
        // (z now against z then, turned back by the tuned rate: what is left, its excess)
        const double pr = double(zr[i]) * r.zr[i] + double(zi[i]) * r.zi[i], pi = double(zi[i]) * r.zr[i] - double(zr[i]) * r.zi[i];
        const double rot = w[i] * bdt, qr = pr * std::cos(rot) - pi * std::sin(rot), qi = pr * std::sin(rot) + pi * std::cos(rot);
        const double p = double(zr[i]) * zr[i] + double(zi[i]) * zi[i];
        if (p <= 0 || w[d * K] <= 0) continue;
        const double weff = w[i] - std::atan2(qi, qr) / bdt;
        const double c = 1200 * std::log2(std::max(1e-3, weff / ((k + 1) * double(w[d * K]))));
        r.c[i] += e * (p * c - r.c[i]);
        r.p[i] += e * (p - r.p[i]);
        num += r.c[i], den += r.p[i];
      }
    if (den > 0) r.heardC = num / den, r.heard = true;
  }
  r.span += bdt;
  std::copy(zr, zr + 2 * K, r.zr);
  std::copy(zi, zi + 2 * K, r.zi);
}

// (the finger's press under the bow: eased as the force falls from the note's most, ~50 ms behind it)
void BowPlayer::releaseEase(int s, double force, double bdt) {
  Release& r = rel_[s];
  if (key_[s] <= open_[s] || harm_[s] || r.key != key_[s]) return;
  r.forcePk = std::max(r.forcePk, force);
  const double to = since_[s] < 0.15 || r.forcePk <= 0 ? 0.0 : relEase() * std::clamp(1 - force / r.forcePk, 0.0, 1.0);
  r.ease += (1 - std::exp(-bdt / 0.05)) * (to - r.ease);
  m_.bass().setFingerEase(s, r.ease);
}

// The hand's own vibrato up the neck: the same rock of the finger is wider in cents on the shorter string, open / stopped
// length, to 3.5 x. The cello's (PJ_CELLO_VIB_POS, 1; 0: as before) by that ratio ^ PJ_CELLO_VIB_POS_EXP (0.6): a
// cellist's finger rocks less far as the hand goes up (the thumb position's shorter lever, the hand upright). Measured on
// cellists (Hu, Kim, Kim, Mackay, Heller 2025, "Influence of string register locations on vibratos among violoncellists",
// arXiv 2512.18162: 94 excerpts, half-depth 63.8 (x - 0.054)^2 + 3.31 c, x the stopped-off share of the string: the finger's
// travel falling towards the bridge, rho -0.64; MacLeod 2008: wider in the higher registers, not in proportion): their
// fit +-10 c at x 0.38, +-17.5 at 0.53, ~+-24 at D5 and ~+-27 at E5 on the A string, where the whole ratio gave +-37
// and +-42 c (wobble.md); ^0.6 gives +-25 and +-27 from the same +-14 c in the first positions.
static double vibLenK(const Bass& b, int s) {
  const double r = std::min(3.5, b.openLength(s) / std::max(0.05, b.length(s)));
  static const bool kPos = knob("PJ_CELLO_VIB_POS", 1) > 0;
  static const double kExp = knob("PJ_CELLO_VIB_POS_EXP", 0.6);
  // (the violin's and the viola's, PJ_VIOLIN_VIB_POS (0, the whole ratio: by ear the ^0.8 narrowing was "too narrow for
  // my taste", 2026-12-14; 1: narrowed) ^ PJ_VIOLIN_VIB_POS_EXP (0.8):
  // the finger's own travel, a share of the string, falling a little up the neck (Hu et al. 2025: 0.0058 -> 0.0048 of
  // the string from the first positions to x ~0.5, ratio ^ ~0.75), the width in cents still growing as measured on
  // violinists and violists (MacLeod 2008: the high register's ~26 c wider, peak to peak, than the low's, ~34 -> 58 c))
  static const bool kPosV = knob("PJ_VIOLIN_VIB_POS", 0) > 0;
  static const double kExpV = knob("PJ_VIOLIN_VIB_POS_EXP", 0.8);
  if (kPosV && (&b.spec() == &kViolinSpec || &b.spec() == &kViolaSpec)) return std::pow(r, kExpV);
  return kPos && &b.spec() == &kCelloSpec ? std::pow(r, kExp) : r;
}

// The ring's centre (PJ_RELEASE_CENTRE, 0 .. 1, 1; 0: as before). Once the hair is off, a stopped string rings ~0.15 ..
// 0.3 s under its finger before the finger damps it (PJ_BOW_KEEPSLOW: held 0.15 s for the next key's judgement), less
// than one or two turns of the vibrato (~0.18 s), so where the hand's swing stood at the lift moved the short ring's
// heard centre: a lift on the swing's top rang sharp, on its foot flat (wobble.md: the cello's D5, C5, E5 by up to
// +-15 c by ear; tools/ringcentre.py -model, the hand's own pitch under the ring over 16 lifts a register: spread
// 0.75 .. 3.3 c, the violin's high notes to 9.5 c; with this 0.06 .. 0.73, worst 2.5; the measured mean against the
// swing's angle at the lift matches the model below within 5 degrees). The pitch of a short vibrato tone is heard as its loudness-weighted mean over time, not the swing's
// middle (d'Alessandro & Castellengo 1994, "The pitch of short-duration vibrato tones": the shorter the tone, the more
// its ending pulls the pitch heard). A player hears where the ring lands and does not leave it to where the hand
// happened to be: the hand swings on at its width (PJ_STRING_VIB_AFTER's fade, nothing narrowed) while its middle eases
// to where the whole ring, as loud as it is heard, sits on the note: what has rung since the lift (its weight its
// level ^ 0.3, a loudness, from its first modes' energy against the lift's, to 30 dB under) and what is still to ring
// (the swing turned on at its rate, fading as it does, under the ring's level: held while the finger stays, damped as
// the finger damps it, Bass::damping, or after the slow line's 0.15 s). The middle follows that aim ~40 ms behind
// (PJ_RELEASE_CENTRE_LAG, two lags of half that: no step), at most 0.6 of the swing's width at the lift, and stops
// chasing when less than a quarter of the ring is left to hear. Leaves the roll (the ring's own fall, heard by the
// string's modes against the finger) as it was: the vibrato and its middle move the finger and what that ear hears
// alike. The double bass's player as its roll: only with its ear (PJ_STRING_EAR_BASS).
double BowPlayer::ringCentre(int s, double own, double amp, double bdt) {
  static const double kOn = std::clamp(knob("PJ_RELEASE_CENTRE", 1), 0.0, 1.0);
  static const double kLag = std::max(0.004, knob("PJ_RELEASE_CENTRE_LAG", 0.04));
  static const double kAfter = knob("PJ_STRING_VIB_AFTER", 0.35);
  // (the double bass's player only with its ear, PJ_STRING_EAR_BASS, as its roll)
  static const bool kBassEar = knob("PJ_STRING_EAR_BASS", 0) > 0;
  Release& r = rel_[s];
  if (kOn <= 0 || r.e0 <= 0 || (!kBassEar && std::strcmp(inst_.name, "contrabass") == 0)) return 0.0;
  const Bass& b = m_.bass();
  constexpr int K = Release::kModes;
  float zr[2 * K], zi[2 * K], wm[2 * K];
  b.modes(s, K, zr, zi, wm);
  double e = 0;
  for (int i = 0; i < 2 * K; ++i)
    if (wm[i] > 0) e += double(zr[i]) * zr[i] + double(zi[i]) * zi[i];
  const double lv = e / r.e0, wNow = lv > 1e-3 ? std::pow(lv, 0.3) : 0.0;
  r.cenP += wNow * (own + r.cen) * bdt;  // (what has rung, against the note)
  r.cenW += wNow * bdt;
  {  // (PJ_RELEASE_CENTRE_LOG, tools/ringcentre.py -model: each ring's hand under it, its vibrato alone and as played
     // with the centre moved, weighted as above, once it is 30 dB under; one player's strings at a time)
    static const bool kLog = knob("PJ_RELEASE_CENTRE_LOG", 0) > 0;
    static double plain[4], played[4], wsum[4];
    static bool told[4];
    if (kLog) {
      if (r.cenW <= wNow * bdt * 1.0001) {
        plain[s] = played[s] = wsum[s] = 0, told[s] = false;
        std::fprintf(stderr, "centre lift: key %d swing %.2f c turn %.3f rate %.3f Hz steered x%.3f late %.3f s\n", r.key,
                     amp * vibOut() * vib_.depth() * vib_.env(), std::atan2(vib_.im(), vib_.re()) / (2 * M_PI), vib_.speed(), vibSteer_, -endIn_);
      }
      plain[s] += wNow * own * bdt, played[s] += wNow * (own + kOn * r.cen) * bdt, wsum[s] += wNow * bdt;
      if (!told[s] && (lv <= 1e-3 || offT_[s] > 0.6)) {
        told[s] = true;
        std::fprintf(stderr, "centre ring: key %d plain %+.2f with %+.2f c, %.3f s\n", r.key, plain[s] / wsum[s], played[s] / wsum[s], offT_[s]);
      }
    }
  }
  // (what is to ring: the level held till th, then down at the damping's rate (amplitude rd / s: its loudness ^ 0.3
  // at 0.6 rd), to 30 dB under the lift's; the swing A cos(angle + w t) fading over kAfter)
  const double A = amp * vibOut() * vib_.depth() * vib_.env();
  r.cenMax = std::max(r.cenMax, 0.6 * A);
  double th = 0, rd = b.damping(s);
  if (rd <= 0) {
    if (kept_[s] >= 0 && keptSlow_[s] && !keptOk_[s]) th = std::max(0.0, 0.15 - keptT_[s]), rd = std::clamp(0.3 / std::max(0.01, release_), 1.5, 14.0);
    else th = 0.6;  // (a finger left down on a chord: no damping in sight)
  }
  const double end = lv <= 1e-3 ? 0.0 : rd > 0 ? th + std::log(lv / 1e-3) / (2 * rd) : th, t1 = std::min(th, end);
  const double c1 = wNow, a = kAfter > 0 ? 1 / kAfter : 0.0, om = 2 * M_PI * vib_.speed();
  // (the integral of exp((-a + i om) t) from u0 to u1)
  const auto I = [om](double a, double u0, double u1) {
    const std::complex<double> z(-a, om);
    return (std::exp(z * u1) - std::exp(z * u0)) / z;
  };
  const double q = 0.6 * rd;
  double f0 = c1 * t1;
  std::complex<double> f1 = c1 * I(a, 0, t1);
  if (end > th && q > 0) {
    f0 += c1 * (1 - std::exp(-q * (end - th))) / q;
    f1 += c1 * std::exp(q * th) * I(a + q, th, end);
  }
  const double fv = A * (std::complex<double>(vib_.re(), vib_.im()) * f1).real();
  if (f0 > 0.25 * (r.cenW + f0)) r.cenAim = std::clamp(-(r.cenP + fv) / f0, -r.cenMax, r.cenMax);
  const double k = 1 - std::exp(-bdt / (0.5 * kLag));
  r.cen1 += k * (r.cenAim - r.cen1);
  r.cen += k * (r.cen1 - r.cen);
  return kOn * r.cen;
}

// The vibrato's turn timed to the note's end (PJ_RELEASE_VIBTIME, 1; 0: as before). String players fit their vibrato
// to the note's time: its rate rises ~15 % into a note's end (Prame 1994; Desain, Honing, Aarts & Timmers 1999,
// "Rhythmic aspects of vibrato": the cellist, the violinist and the tenor alike, not the theremin), its cycles locked to
// the notes' changes. Here: a note whose length the player knows (-play: the director's kCueNoteLen) and which it
// plays alone, its vibrato in, is let go where the ring that follows (its expected level: held while the slow line's
// finger waits, PJ_BOW_KEEPSLOW, then damped; the swing fading over PJ_STRING_VIB_AFTER) sits about the note: the
// swing's turn at the lift chosen, of the two in each turn where that holds (rising or falling through the middle,
// half its ring each side), the one reached by speeding up by no more than 0.35 of a turn, else by slowing (at most
// 0.15 of a turn), over the note's last ~4 turns (~0.7 s). The speed is reckoned again each block (the hand's own
// wander moves it), eased ~50 ms, kept within -8 .. +15 % and let go again over ~0.15 s after the lift. A note held on past
// its length, or let go early, is caught by the ring's centre (PJ_RELEASE_CENTRE) from where the turn stands. The
// player's lifts come later than the file's lengths by its own habit (~26 ms in -play lines): learned at each lift
// (endLate_), the first note's turn aimed by the length alone. The double bass's player only with its ear
// (PJ_STRING_EAR_BASS).
static bool keepSlow();

// (how long the finger of a stopped note is expected to hold the ring once the bow is off, before any key comes, s: as
// keep and render have it. A slow line's: until the next key's judgement; a quick one's: until the passage rests)
double BowPlayer::ringHold() const {
  if (!keepDown()) return 0.0;
  return lastIoi_ >= 0.35 ? 0.15 : keepSlow() ? 0.3 : 0.4;
}

// A cellist or a double bassist by themselves, heard alone (the owner, 2026-12-24: "solo cellist or kontrabass will use much
// more vibrato in exposure than they would use naturally", "and they would use also more variance ... amount and frequency
// of vibrato is an important part of the emotional projection"): the hand's width x (1 + PJ_VIB_EXPOSED (0.6; 0: as before)
// x the exposure), and with the line's intensity x 2^(+-PJ_VIB_EXPOSED_WIDTH, 0.5) and its rate x 2^(+-PJ_VIB_EXPOSED_RATE,
// 0.2), at most x2.2 the width. The double bass, straight outside Romantic music, then has its Romantic width (11 c) by the
// exposure. Not a section's seat.
static double vibExposedK() {
  static const double k = std::max(0.0, knob("PJ_VIB_EXPOSED", 0.6));
  return k;
}

double BowPlayer::vibNatural() const {
  const BassSpec& sp = m_.bass().spec();
  double nat = bassVibNat(sp);
  if (seated_ || vibExposedK() <= 0 || exposedNow_ <= 0) return nat;
  static const double kWidth = knob("PJ_VIB_EXPOSED_WIDTH", 0.5);
  if (&sp == &kDoubleBassSpec) nat = std::max(nat, 11.0 * exposedNow_);
  return nat * std::min(2.2, (1 + vibExposedK() * exposedNow_) * std::exp2(kWidth * exposedNow_ * feelingNow_));
}

double BowPlayer::vibRateFelt() const {
  static const double kRate = knob("PJ_VIB_EXPOSED_RATE", 0.2);
  return seated_ || vibExposedK() <= 0 ? 1.0 : std::exp2(kRate * exposedNow_ * feelingNow_);
}

double BowPlayer::vibEndSteer(double bdt) {
  static const double kOn = std::clamp(knob("PJ_RELEASE_VIBTIME", 1), 0.0, 1.0);
  static const double kAfter = knob("PJ_STRING_VIB_AFTER", 0.35);
  static const bool kBassEar = knob("PJ_STRING_EAR_BASS", 0) > 0;
  if (kOn <= 0 || (!kBassEar && std::strcmp(inst_.name, "contrabass") == 0)) return 1.0;
  double want = 1.0, ease = 0.15;
  int n = 0, st = -1;
  for (int s = 0; s < 4; ++s)
    if (on_[s]) ++n, st = s;
  const double f = vib_.speed() / std::max(0.5, vibSteer_);  // (the hand's own rate, the steering's share out)
  if (endIn_ + endLate_ > 0 && n == 1 && key_[st] > open_[st] && !harm_[st] && handVib_[st] > 0 && vib_.env() > 0.5 && f > 0.5 &&
      endIn_ + endLate_ < 4 / f) {
    // (the ring as the hand expects it: level held th, then damped at rd (amplitude / s); weighted by its loudness (^ 0.3)
    // to 30 dB under; the swing fading over kAfter: its mean about the note is |F| cos(angle at the lift + arg F))
    const double rd = std::clamp(0.3 / std::max(0.01, release_), 1.5, 14.0), th = ringHold();
    const double a = kAfter > 0 ? 1 / kAfter : 0.0, q = 0.6 * rd, om = 2 * M_PI * f, end = th + std::log(1e3) / (2 * rd);
    const auto I = [om](double a, double u0, double u1) {
      const std::complex<double> z(-a, om);
      return (std::exp(z * u1) - std::exp(z * u0)) / z;
    };
    const std::complex<double> F = I(a, 0, th) + std::exp(q * th) * I(a + q, th, end);
    const double to = std::max(0.0, endIn_ + endLate_);  // (the lift as the player's own lifts come: endLate_)
    const double atLift = vib_.turns() + f * to;  // (where the turn would stand at the lift at the hand's own rate)
    if (!endAimed_) {
      // (the middle crossed half way through the ring: angle + arg F = +-pi/2, a turn's two places half a turn apart)
      const double zero = (M_PI / 2 - std::arg(F)) / (2 * M_PI);
      double d = zero - atLift;
      d -= 0.5 * std::floor(d / 0.5);  // (0 .. 0.5 turn on to the next one)
      endAim_ = atLift + (d <= 0.35 ? d : d - 0.5);
      endAimed_ = true;
    }
    want = std::clamp(1 + (endAim_ - atLift) / (f * std::max(to, 0.02)), 0.92, 1.15);
    ease = 0.05;
  }
  if (endIn_ > -1e8) endIn_ -= bdt;
  vibSteer_ += (1 - std::exp(-bdt / ease)) * (1 + kOn * (want - 1) - vibSteer_);
  return vibSteer_;
}

// (the string ringing on under the finger after the bow: the bend, the vibrato `own` and its width `amp`, cents)
double BowPlayer::releaseRing(int s, double own, double amp, double bdt) {
  Bass& b = m_.bass();
  Release& r = rel_[s];
  const double centre = ringCentre(s, own, amp, bdt);
  // (the bow's leaving, an S over its time: what the ease follows)
  const double u = std::clamp(offT_[s] / (r.ringRise + 0.005), 0.0, 1.0), w = u * u * (3 - 2 * u);
  if (offT_[s] <= r.ringRise) std::fill(std::begin(r.c), std::end(r.c), 0.0), std::fill(std::begin(r.p), std::end(r.p), 0.0), r.span = 0, r.heard = false;  // (the hair still leaving: the string's slips stumble)
  else if (r.listen && r.have) releaseHear(s, bdt);
  if (r.have && r.heard && r.listen && b.stopped(s)) {
    // (the hand knows the ring goes to where the finger stands, its overtones each at its own (the string's stiffness,
    // Release::stiff), give or take how the bridge and the body pulled this key the last time: it rolls by the bowed
    // note's height over that as the swing settles (~40 ms); the ear has the ring once the hair is off (while it
    // leaves the string's slips stumble), and takes over ~30 .. 100 ms later; ~0.15 .. 0.3 s in, the pull heard is
    // kept for the next time; the hand ~30 ms behind, 20 c at most)
    const int k = std::clamp(r.key, 0, 127);
    // (a key not let go before this render: the hand's guess is only that share of it, PJ_RELEASE_GUESS; 1: all of it)
    static const double kGuess = std::clamp(knob("PJ_RELEASE_GUESS", 1), 0.0, 1.0);
    const double ahead = (ringSeen_[k] ? 1.0 : kGuess) * (r.bow - r.stiff - ringOwn_[k]) * (1 - std::exp(-offT_[s] / 0.04));
    const double ear = std::clamp((offT_[s] - r.ringRise - 0.03) / 0.07, 0.0, 1.0);
    // (a cent or two is not chased: x^3 / (x^2 + 2^2), the most of a larger fall)
    const double x = ahead + ear * (r.bow - r.heardC - ahead), to = x * x * x / (x * x + 4);
    r.drift += (1 - std::exp(-bdt / 0.03)) * (std::clamp(to, -20.0, 20.0) - r.drift);
    r.rest += (1 - std::exp(-bdt / 0.03)) * (to - std::clamp(to, -20.0, 20.0) - r.rest);  // (what the roll cannot take)
    // (the mean over 0.15 .. 0.3 s, or over that long a time after a slow lift's own end, by the time it was heard)
    const double from = std::max(0.15, r.ringRise + 0.03), to2 = from + 0.15;
    if (offT_[s] > from && offT_[s] < to2) r.own += r.heardC * bdt, r.ownT += bdt;
    else if (offT_[s] >= to2 && offT_[s] - bdt < to2 && r.ownT > 0.05) {
      r.own /= r.ownT;
      ringOwn_[k] = std::clamp(r.own - r.stiff, -30.0, 30.0);
      ringSeen_[k] = true;
      static const bool kLog = knob("PJ_RELEASE_LOG", 0) > 0;  // (tests)
      if (kLog) std::fprintf(stderr, "release ring: key %d string %d bowed %+.2f c ring %+.2f c (stiffness %+.2f)\n", r.key, s, r.bow, r.own, r.stiff);
    }
  }
  // (PJ_RELEASE_BIASREST, 1: with the roll on, the vibrato is widened only for what the roll does not take (its share
  // left by PJ_RELEASE_ROLL under 1, and past its 20 c); the roll moves the centre and the vibrato stays even. Before
  // (0), the roll took what the widening did not, so the widening only made the vibrato lopsided round the same centre:
  // the cello's F2 and A2 rings' upper half twice their lower (+25 c against -10), heard as a wobble)
  static const bool kRest = knob("PJ_RELEASE_BIASREST", 1) > 0;
  const bool rest = kRest && relRoll() > 0;
  const double want = rest ? (1 - relRoll()) * r.drift + r.rest : r.drift;
  double bias = 0;
  if (relBias() > 0 && amp > 0.5) {
    bias = relBias() * std::copysign(std::min(std::fabs(want), amp / M_PI), want);
    if (own * want > 0) own *= 1 + M_PI * std::fabs(bias) / amp;
  }
  if (relEase() > 0) b.setFingerEase(s, r.ease + w * (relEase() - r.ease));
  const double base = relHand() ? aimBase_[s] + r.ringTone + own : r.ringBend;
  return base + relRoll() * (rest ? r.drift : r.drift - bias) + centre;
}

// (the hand's vibrato narrowing as the ring dies, PJ_RELEASE_VIBNARROW: the ring's amplitude against the bow's leaving,
// its first modes' energy, to that power; 1 with the knob 0)
double BowPlayer::ringNarrow(int s) const {
  static const double k = std::clamp(knob("PJ_RELEASE_VIBNARROW", 0), 0.0, 2.0);
  const Release& r = rel_[s];
  if (k <= 0 || r.e0 <= 0) return 1.0;
  constexpr int K = Release::kModes;
  float zr[2 * K], zi[2 * K], w[2 * K];
  m_.bass().modes(s, K, zr, zi, w);
  double e = 0;
  for (int i = 0; i < 2 * K; ++i)
    if (w[i] > 0) e += double(zr[i]) * zr[i] + double(zi[i]) * zi[i];
  return std::min(1.0, std::pow(e / r.e0, 0.5 * k));
}

void BowPlayer::beginRelease(int s, double rise) {
  Bass& b = m_.bass();
  if (on_[s] && releaseOn()) {  // (what the bow leaves: the ear's finger, the bend as it was, the bow's time to leave)
    Release& r = rel_[s];
    r.drift = r.own = r.ownT = r.rest = 0;
    r.cen = r.cen1 = r.cenP = r.cenW = r.cenAim = r.cenMax = 0;
    // (the lift against the length the player knew, PJ_RELEASE_VIBTIME: how late its lifts come is learned, the file's
    // note-off against its own; measured ~26 ms on a -play line, so the turn timed to the length alone landed ~0.15
    // of a turn past its aim)
    if (endAimed_ && endIn_ > -0.15 && endIn_ < 0.15) endLate_ += 0.5 * (-endIn_ - endLate_);
    {  // (the ring's overtones each at its own: as tuned, against that many times the fundamental, by their energy now)
      constexpr int K = Release::kModes;
      float zr[2 * K], zi[2 * K], w[2 * K];
      b.modes(s, K, zr, zi, w);
      double num = 0, den = 0;
      for (int d = 0; d < 2; ++d)
        for (int i = 0; i < K; ++i) {
          const double e = double(zr[d * K + i]) * zr[d * K + i] + double(zi[d * K + i]) * zi[d * K + i];
          if (w[d * K] > 0 && w[d * K + i] > 0) num += e * 1200 * std::log2(w[d * K + i] / ((i + 1) * double(w[d * K]))), den += e;
        }
      r.stiff = den > 0 ? num / den : 0.0;
      r.e0 = den;
    }
    r.ringTone = tone_[s] + feel_[s];
    r.ringRise = rise;
    static const bool kLog = knob("PJ_RELEASE_LOG", 0) > 0;  // (tests)
    if (kLog) std::fprintf(stderr, "release: key %d string %d heard %+.2f c%s\n", r.key, s, r.bow, r.have ? "" : " (not heard)");
  }
}

void BowPlayer::lift(int s) {
  Bass& b = m_.bass();
  beginRelease(s, std::clamp(0.7 * release_, 0.015, 0.4));
  on_[s] = false;
  sinceOff_ = 0;
  if (ds_[s]) dropStop(s);
  // The bow leaves (the release knob: slower); the string rings on under
  // the finger, which then lets it go.
  b.bow(s, dir_ * speed_[s], 0, dist_[s], std::clamp(0.7 * release_, 0.015, 0.4));
  if (!keep(s)) b.damp(s, std::clamp(0.3 / std::max(0.01, release_), 1.5, 14.0));
}

// (whose line a log's is: the instrument, its seat in a section, its voice and its own time)
std::string BowPlayer::who() const {
  char w[96];
  std::snprintf(w, sizeof w, "%s seat %u voice %u at %.2f s", inst_.name, seatId_, noteVoice_, clockS_);
  return w;
}

// The finger kept down (PJ_BOW_KEEPDOWN; the owner's paste of 2026-12-10 on the Prelude: "let the bass note ring by
// keeping the left-hand finger down while crossing to the upper strings"; and of 2026-12-06, "letting the bass note
// resonate underneath"): in a quick passage (the keys within 0.35 s of each other) a string the bow leaves is not
// damped but rings on under its finger (an open string under none), the broken chord sounding as a chord. The finger
// lifts (the string damped as a lift damps it): when a key a tone or a semitone from its note comes (the harmony moved
// on: its note would clash), the hand shifts (2 semitones or more from where it stopped it), the passage rests (no key
// for 0.4 s), or after 1.6 s (an open string 3 s); a key on the string itself takes it over.
// An open string (PJ_BOW_OPENRING, 0: as the stopped ones): no finger is on it, so it rings on at any pace, through a
// rest too, until a key clashes with it (a tone or a semitone from it), a key takes it over, or 3 s.
// In a slow line too (PJ_BOW_KEEPSLOW, 0: the quick passages only; the owner chose the narrow rule and heard it "much better", 2026-12-10): a
// stopped note's finger left down only where the line outlines a chord, as in a Sarabande's broken chords, not where
// it sings. When the bow leaves the string it is held undamped for the next key's judgement (0.15 s at most, then it
// lifts as before). It stays down if the next key is on another string, a minor third or more from it, and has no
// vibrato (the vibrato moves the whole hand: the players lift the fingers they do not use). After that the quick
// passages' rules apply: a step's clash, a shift, 1.6 s, a rest (0.3 s with no string bowed).
static bool keepSlow() {
  static const bool kSlow = knob("PJ_BOW_KEEPSLOW", 1) > 0;
  return kSlow;
}

bool BowPlayer::keepDown() const {
  static const bool kKeep = knob("PJ_BOW_KEEPDOWN", 1) > 0;
  return kKeep && (lastIoi_ < 0.35 || keepSlow());
}

static bool openRing() {
  static const bool kOpen = knob("PJ_BOW_OPENRING", 1) > 0 && knob("PJ_BOW_KEEPDOWN", 1) > 0;
  return kOpen;
}

// (a kept note a tone or a semitone from the key that comes, in any octave: its finger lifts)
void BowPlayer::keptClash(int s, int midi) {
  if (kept_[s] < 0) return;
  const int d = ((midi - kept_[s]) % 12 + 12) % 12;
  if (d == 1 || d == 2 || d == 10 || d == 11) unkeep(s);
}

// (a slow line's kept finger judged by the next key: a chord's leap and no vibrato, it stays)
void BowPlayer::keptJudge(int s, int midi, bool shaken) {
  if (kept_[s] < 0 || !keptSlow_[s] || keptOk_[s]) return;
  if (std::abs(midi - kept_[s]) < 3 || shaken) unkeep(s);
  else keptOk_[s] = true;
}

bool BowPlayer::keep(int s) {
  const bool open = fingerKey_[s] >= 0 && fingerKey_[s] == open_[s];
  if (!(keepDown() || (open && openRing())) || harm_[s] || fingerKey_[s] < 0) return false;
  kept_[s] = fingerKey_[s];
  keptT_[s] = 0;
  keptSlow_[s] = !open && lastIoi_ >= 0.35;
  keptOk_[s] = false;
  keptHand_[s] = hand_;
  return true;
}

void BowPlayer::unkeep(int s) {
  if (kept_[s] < 0) return;
  kept_[s] = -1;
  if (!on_[s]) m_.bass().damp(s, std::clamp(0.3 / std::max(0.01, release_), 1.5, 14.0));
}

// A key is a stroke at once, a short key a short one (a staccato, a spiccato), live as from a file
// (bowsShortKeys); a pizzicato is asked for (the pizzicato section, the switch: setPizzicato).
// PJ_PIZZ_LIVE=1 (live only, as before 2026-12-05; PJ_PIZZ_FILE=1 from a file too): a key let go within
// the instrument's wait (the cello: 100 ms, PJ_PIZZ_MS) is a pluck, not a stroke. Nobody can know that
// when the key goes down, so every key and release of this instrument is acted on that much later; a
// key released while it still waits is plucked at its time.
void BowPlayer::noteOn(int midi, int velocity) {
  // (the plan's word for this key, planNext and bentNext, is this key's alone: a pluck or a key out of reach has no use
  // for it, and leaves it to no later one)
  const bool gone = midi < inst_.lo || midi > inst_.hi;
  if (gone || plucking()) nextString_ = -1, nextJoin_ = bentNext_ = false;
  if (gone) return;
  rawVel_ = velocity;
  if (rideR_ > 1) setLevelRide(rideDb_);  // (the gain given back by this key's own room above it: ridePlayed)
  if (rideR_ != 1) {  // (the ride played: the key at its level, its body too: setLevelRide)
    velocity = std::clamp(int(std::lround(velocity * rideR_)), 1, 127);
    if (nextBody_ > 0) nextBody_ = std::clamp(int(std::lround(nextBody_ * rideR_)), 1, 127);
  }
  if (pizzOnly_) { pizzKey(midi, velocity); return; }
  if (pizzSwitch_) {
    pizzDown_[midi] = true;
    pizzAt_[midi] = pizzClock_;
    pizzUp_.erase(std::remove_if(pizzUp_.begin(), pizzUp_.end(), [midi](const auto& u) { return u.first == midi; }), pizzUp_.end());
    nextBody_ = 0;
    pizzKey(midi, velocity);
    return;
  }
  const int body = std::exchange(nextBody_, 0);
  if (wait_ <= 0 || bowsShortKeys()) { curBody_ = body; strike(midi, velocity); curBody_ = 0; return; }
  pend_.push_back({midi, velocity, 0.0, true, false, body});
}

void BowPlayer::noteOff(int midi) {
  if (midi < 0 || midi > 127) return;
  const bool plucked = std::exchange(pizzDown_[midi], false);
  if (plucked && !pizzOnly_) {
    // (a switched pluck let go while it is still under way: the finger's pull, Bass::pluck's 12 ms rise, 3 ms
    // hold and ~2 ms off the pad, as PJ_PIZZ_LEAD; the double bass's jazz pull 35 ms, as strokeHold's: the
    // stopping finger lifts once the string has left the plucking one)
    const double hold = &m_.bass().spec() == &kDoubleBassSpec ? 0.035 : 0.017;
    if (pizzClock_ - pizzAt_[midi] < hold) { pizzUp_.push_back({midi, pizzAt_[midi] + hold}); return; }
  }
  if (pizzOnly_ || plucked) { pizzLetGo(midi); return; }
  if (wait_ <= 0 || bowsShortKeys()) { letGo(midi); return; }
  for (Pending& p : pend_)
    if (p.on && !p.pizz && p.midi == midi && midi <= top_) { p.pizz = true; return; }
  pend_.push_back({midi, 0, 0.0, false, false});
}

void BowPlayer::due(double dt) {
  for (Pending& p : pend_) p.age += dt;
  size_t n = 0;
  for (; n < pend_.size() && pend_[n].age >= wait_; ++n) {
    const Pending p = pend_[n];
    if (!p.on) { letGo(p.midi); continue; }
    if (!p.pizz) { curBody_ = p.body; strike(p.midi, p.vel); curBody_ = 0; continue; }
    for (int s = 0; s < 4; ++s)
      if (on_[s] && key_[s] < 0) bowOff(s, 0.01);
    // The nail plucks (finger 5: it catches the string and lets it go at once, every overtone);
    // the key's velocity is only how far it pulls the string aside (a share of the sounding length,
    // below: the cello's open C 0.7 mm at pp to 9 mm at ff), at 0.2 of it from the bridge. Below PJ_PIZZ_FLESH (velocity; default 0: never) the
    // fingertip's flesh plucks instead, rounder. The stopping finger holds on while the string
    // rings, then lets it go.
    static const double kFlesh = knob("PJ_PIZZ_FLESH", 0);
    Bass& b = m_.bass();
    const int st = pickString(p.midi), semis = p.midi - open_[st];
    if (on_[st]) bowOff(st, 0.005);
    const double v = p.vel / 127.0;
    b.setSkin(0.35);  // (a cellist's fingertip: softer than a jazz bassist's)
    // How far the finger pulls the string aside: by its length, not by a fixed distance (the
    // same pull bends a short string more sharply), from PJ_PIZZ_PP of the sounding length at
    // the softest key to that + PJ_PIZZ_FF at the hardest, rising with the velocity squared as
    // the bow's speed does; and less again on a string stopped high up (the sounding length
    // against the open string's, to the power PJ_PIZZ_UP): the short string is stiff under the
    // finger and there is little room over the fingerboard. Set so that a pizzicato is softer
    // than the same key bowed (about 6 dB; measured over three notes and four velocities each on
    // the viola and the cello): plucked by a fixed 0.8 .. 6 mm it was up to 20 dB louder. The
    // lowest string open: 0.4 mm (pp) to 5 mm (ff) on the viola, 0.7 to 9 mm on the cello.
    static const double kPizzPp = knob("PJ_PIZZ_PP", 0.00105), kPizzFf = knob("PJ_PIZZ_FF", 0.0126),
                        kPizzUp = knob("PJ_PIZZ_UP", 2.0);
    const double plen = b.length(st) > 0 ? stopLength(b, st, semis) : 0;
    const double sounding = semis ? plen : b.openLength(st);
    // (... and by the string: the heavy low strings are pulled furthest, each higher string
    // less, as its open frequency against the lowest string's: pulled alike, the thin A string
    // came out 10 dB louder against its bowed sound than the C string against its own.)
    const double pull = sounding * (kPizzPp + kPizzFf * v * v) * fastPow(sounding / b.openLength(st), kPizzUp) *
                        b.spec().strings[0].f0 / b.spec().strings[st].f0;
    const double where = 0.20 + 0.01 * urand(), far = pull * (1 + 0.05 * urand());  // (in g++'s order of old)
    b.pluck(st, stopLength(b, st, semis), far, where, 0.2, p.vel < kFlesh ? 0 : 5);
    b.bend(st, semis ? seatCents_ : 0.0);  // (not the last bowed note's)
    static const double kRing = knob("PJ_PIZZ_RING", 7.0);
    b.damp(st, kRing);
    pluckTook(st, p.midi, semis, p.vel);
    key_[st] = -1;  // (let go already)
  }
  if (n) pend_.erase(pend_.begin(), pend_.begin() + n);
}

// The bow off string s before a pluck, over `secs`: what rings is let go as any release (lift): its state begun anew, an
// open string ringing on under keep's rules, a stopped one damped as its finger lifts.
void BowPlayer::bowOff(int s, double secs) {
  Bass& b = m_.bass();
  beginRelease(s, secs);
  on_[s] = false;
  key_[s] = -1;
  sinceOff_ = 0;
  if (ds_[s]) dropStop(s);
  b.bow(s, 0, 0, dist_[s], secs);
  if (fingerKey_[s] != open_[s] || !keep(s)) b.damp(s, std::clamp(0.3 / std::max(0.01, release_), 1.5, 14.0));
}

// String st taken by a pluck of key midi: nothing of an earlier bowed note goes on in it.
void BowPlayer::pluckTook(int st, int midi, int semis, int velocity) {
  key_[st] = midi;
  kept_[st] = fingerKey_[st] = -1;  // (the string the pluck's: no bowed ring of an earlier note goes on in it)
  rel_[st].listen = rel_[st].have = false;
  if (rel_[st].ease != 0) m_.bass().setFingerEase(st, rel_[st].ease = 0);  // (the stopping finger firm again)
  sfzBite_ = -1;
  since_[st] = 0;
  slurT_[st] = 1e9;
  harm_[st] = false;
  vel_[st] = velocity;
  rideV0_[st] = ridePlayed();
  if (semis > 0) hand_ = semis;
  lastString_ = st;
  lastVel_ = velocity;
  note_ = midi;
  blowing_ = true;
  sinceAny_ = 0;
  lastOn_ = 0;
}

void BowPlayer::setPizzicato(double x) {
  const bool on = x >= 0.5;
  if (on == pizzSwitch_) return;
  pizzSwitch_ = on;
  setLevelRide(rideDb_);  // (a pluck gives the ride's level back by its own law: rideDrop)
}

void BowPlayer::setPizzicatoOnly(bool on) {
  static const bool kOld = knob("PJ_PIZZ_OLD", 0) > 0;
  wait_ = on ? 0 : waitOwn_;
  const bool p = on && !kOld;
  if (p != pizzOnly_)
    for (int s = 0; s < 4; ++s)
      if (!on_[s]) key_[s] = -1;  // (the other way's keys are not this one's to let go)
  pizzOnly_ = p;
}

// The orchestra's pizzicato (pizzicato-strings, and a seat of the shared orchestra on a pizzicato
// part's key): the key plucked at once, never bowed.
//   - Where: over the end of the fingerboard, where orchestral players pluck: a fixed distance from the bridge,
//     1.2 x the fingerboard's end's (violin 60 mm, viola 66, cello 132, double bass 240), each
//     player its own place within 8 %; on a high stop no further than 0.45 of what sounds (the
//     finger then plucks between the stop and the bridge).
//   - With what: the fleshy pad of the index's tip (violin 7 mm along the string, viola 7.3,
//     cello 9.1: 7 mm x the scale's 0.35th power), the string sliding off it in ~2 ms (a
//     soft fingertip, Bass::pluck's skin 0.35). The double bass: the jazz pull, the index's side
//     backed by the middle (~23 mm, calloused skin 0.75): its pizzicato is the big round one.
//   - How far: the key's velocity is the pull, from 4 % of the most (velocity 1) to the most at 127,
//     as velocity^1.65 (General MIDI's 33 log10(v/127) dB, as amplitude): violin 3 mm at the most,
//     viola 3.3, cello 5.4, double bass 7.8 (3 mm x the scale's 0.8th power: 0.44 mm, 0.48, 0.79,
//     1.1 at velocity 40). No further than the finger's strength: up to 3 N on a violin, x the
//     scale^1.6 (viola 3.6, cello 9.9, double bass 19.5 N), against what the string's tension
//     asks there, T d L / (a (L - a)): a high stop is short and stiff, pulled less (a violin's E
//     string open at most 1.9 mm, its G two octaves up 1.4 mm).
//   - Its angle: sideways, a little away from the fingerboard, more when harder (0.12 .. 0.32
//     rad; the double bass's 0.2 .. 0.35).
//   - Its pitch: the player's own stop (seatCents_) and the ear's tuning, as under the bow.
// The stopped string rings under the stopping finger (Bass's stopped losses, the fingertip taking the
// high overtones) until the key is let go (pizzLetGo); an open string rings on.
void BowPlayer::pizzKey(int midi, int velocity) {
  Bass& b = m_.bass();
  for (int s = 0; s < 4; ++s)
    if (on_[s]) bowOff(s, 0.01);  // (a bow still on a string: lifted)
  const BassSpec& sp = b.spec();
  const bool bass = &sp == &kDoubleBassSpec;
  const int st = pickString(midi), semis = std::max(0, midi - open_[st]);
  const double open = b.openLength(st), stop = stopLength(b, st, semis), sounding = semis ? stop : open;
  const double scale = sp.strings[0].length / 0.328;  // (against the violin's)
  static const double kPlace = knob("PJ_PIZZ_PLACE", 1.2), kPullMax = knob("PJ_PIZZ_PULL", 0.003),
                      kForce = knob("PJ_PIZZ_FORCE", 3.0), kPad = knob("PJ_PIZZ_PAD", 0.007);
  const double a = std::min(0.45 * sounding, kPlace * sp.boardEnd * (1 + 0.08 * urand()));
  const double v = std::clamp(velocity / 127.0, 0.0, 1.0);
  const double fmax = kForce * fastPow(scale, 1.6);
  const double most = fmax * a * (sounding - a) / (sp.strings[st].tension * sounding);
  // The fingertip's flesh lets the string go (PJ_PIZZ_FLESH_K, N/m: the pad's stiffness against the string, 1 N/mm;
  // 0: as before 2026-12-05, a calloused edge, Bass::pluck's skin): pressed in by the pull, the flesh springs back as
  // the string leaves it, and the string's wave resistance on its two sides, Z = T / c, sets the pace: the force falls
  // over tau = 2 Z / k, a smooth (critically damped) fall whose overtones fall away 12 dB an octave above 1 / (2 pi
  // tau). The heavy low strings are let go slowest. A cellist plucks with the pad's soft middle, a violinist nearer
  // the tip, firmer: the flesh's stiffness x (0.69 m / the scale)^PJ_PIZZ_FLESH_SCALE (1.5: the viola 2.5 N/mm, the
  // violin 3.1; at the cello's 1 N/mm the violin's high notes lost up to 13 dB the finger's strength could not make up).
  // tau: the cello's C 2.9 ms, its A 1.1, the viola's C 0.45, the violin's E 0.12. (The cello's pizzicato came out
  // with its 2nd .. 6th overtones ~9 dB too strong against its fundamental, by the fonts' recorded pizzicati, where its
  // bowed notes matched them: the body's 300 .. 1500 Hz in front, its low resonances behind, "guitar sized".
  // weaknesses.md 9.)
  //   The flesh is firmer the harder it is pressed (a fingertip's pulp stiffens with its load): x (the pull's force
  // against 0.4 of the finger's strength)^PJ_PIZZ_FLESH_FIRM (0.5): a soft pluck rounder, a hard one with more snap
  // (G3 in the pizzicato section: v40 17.3 dB under v100, the edge's 13.0).
  //   A slow release gives the string less of the pull (the flesh takes some back), a quick one more: the player
  // pulls for the note they want, the pull as fitted on the edge's release (a pizzicato ~6 dB under the same key
  // bowed) x the fundamental's loss under the edge against under the flesh, within x / over PJ_PIZZ_FLESH_PULL (2)
  // and the finger's strength (most). (Without it the cello came out 5 dB quieter, the viola 3 dB louder: the
  // edge's 2.3 ms ease took 5.5 dB of a viola's C4.)
  static const double kFleshK = knob("PJ_PIZZ_FLESH_K", 1000), kFleshPull = knob("PJ_PIZZ_FLESH_PULL", 2),
                      kFleshScale = knob("PJ_PIZZ_FLESH_SCALE", 1.5), kFleshFirm = knob("PJ_PIZZ_FLESH_FIRM", 0.5);
  const BassString& sd = sp.strings[st];
  const double want = kPullMax * fastPow(scale, 0.8) * std::max(0.04, fastPow(v, 1.65));
  const double fWant = sd.tension * std::min(want, most) * sounding / (a * (sounding - a));
  const double fleshK = kFleshK * fastPow(0.69 / sp.strings[0].length, kFleshScale);
  const double z2 = 2 * sd.tension / (2 * sd.f0 * sd.length);  // (the string's wave resistance, both sides)
  const double tau = !bass && kFleshK > 0 ? z2 / (fleshK * fastPow(fWant / (0.4 * fmax), kFleshFirm)) : 0;
  double comp = 1;
  if (tau > 0) {
    // (the fundamental through each release: the edge's, a 35 % ease over `slip` and the rest over `cut`, a raised
    // cosine (Bass::pluck at skin 0.35), and the flesh's, 1 / (1 + (w tau)^2))
    const double w = 2 * M_PI * sd.f0 * open / sounding, slip = 0.003 - 0.002 * 0.35, cut = 0.00015 + 0.0006 * 0.65;
    const double h = w * slip / 2, q = w * cut / M_PI;
    const std::complex<double> edge = 0.35 * (std::sin(h) / h) * std::polar(1.0, -h) +
                                      0.65 * std::cos(w * cut / 2) / (1 - q * q) * std::polar(1.0, -w * (slip + cut / 2));
    comp = std::clamp(std::abs(edge) * (1 + w * w * tau * tau), 1 / std::max(1.0, kFleshPull), std::max(1.0, kFleshPull));
  }
  const double pull = std::min(most, want * comp) * (1 + 0.06 * urand());
  b.setSkin(bass ? 0.75 : 0.35);
  const double angle = bass ? 0.2 + 0.15 * v + 0.03 * urand() : 0.12 + 0.2 * v + 0.03 * urand();
  // (Bass::pluck's depth is the jazz pull's x 1.25 of what is asked: asked less, so that the string goes `pull` aside)
  b.pluck(st, stop, bass ? pull / 1.25 : pull, a / sounding, angle, bass ? 2 : 0, bass ? 0.0 : kPad * fastPow(scale, 0.35),
          tau);
  static const bool kEar = knob("PJ_STRING_EAR", 1) > 0;
  static const bool kBassToo = knob("PJ_STRING_EAR_BASS", 0) > 0;
  const bool hears = kEar && ear_ && (kBassToo || !bass);
  static const bool kSeatNoteEar = knob("PJ_SEAT_NOTE_EAR", 1) > 0;
  const double noteErr = kSeatNoteEar && seatId_ > 0 && semis > 0
                             ? 9.0 * Rng(streamSeed(Stream::kBowSeatNote, seatId_ & 0xffff, uint32_t(midi & 127), (++seatNoteSeq_) & 0xffff)).sym()
                             : 0.0;
  b.bend(st, semis ? seatCents_ + noteErr + (hears ? earCents_ : 0.0) : 0.0);
  // The stopping fingertip is a soft end: it takes a little of the wave at every reflection, so a
  // stopped string loses more the higher it sounds (PJ_PIZZ_STOPLOSS, 1/s a kHz of its fundamental:
  // a violin's C6 dies ~26 dB a second faster, a cello's C3 ~3 dB; an open string, on the nut, not).
  // From when the string has left the plucking finger (while it pulls, the finger's own hold stops
  // what rang there). (Bass's own losses for a stopped string grow with the overtone's number, not
  // its frequency: the high stops rang as long as the low ones.)
  static const double kStopLoss = knob("PJ_PIZZ_STOPLOSS", 3.0);
  pizzLossIn_[st] = -1;
  if (semis && kStopLoss > 0) {
    pizzLoss_[st] = kStopLoss * sp.strings[st].f0 * open / stop / 1000;
    pizzLossIn_[st] = 0.025;
  }
  pluckTook(st, midi, semis, velocity);
}

// The key let go: a stopped string's finger lifts off it, lying on it a moment as it goes, and
// stops it (PJ_PIZZ_LIFT, 1/s: 18, the note gone ~60 dB in 0.4 s); an open string rings on.
void BowPlayer::pizzLetGo(int midi) {
  static const double kLift = knob("PJ_PIZZ_LIFT", 18);
  Bass& b = m_.bass();
  bool any = false;
  for (int s = 0; s < 4; ++s) {
    if (key_[s] == midi && !on_[s]) {
      key_[s] = -1;
      pizzLossIn_[s] = -1;
      if (midi > open_[s] && kLift > 0) b.damp(s, kLift);
    }
    any |= key_[s] >= 0;
  }
  if (!any) {
    blowing_ = false;
    released();
  }
}

// A key, at once or after the pizzicato wait: the bow.
// The slur from key `from` to `to` as practised (tools/slurs.py, kind 'bow'), read for the bow:
//   fingers       the left hand's speed, x (a finger's fall, a shift)
//   air, airT     the bow's speed x (1 + air) at the change, dying away (a push that sets the
//                 new note's Helmholtz motion going, or an easing)
//   lip, lipT     the bow's pressure + lip (of its 0 .. 1), dying away
//   dip, dipT     the bow's place x e^dip (> 0: towards the fingerboard), dying away
//   setT, firm    a crossing: the bow leaves the old string over setT, and takes the new one
//                 e^firm x faster than a change of direction
// The dynamics it is looked up at: the knob's and the key's (a key of 64: the knob's alone).
bool BowPlayer::slurWay(int from, int to, int velocity, double sounded) {
  const double dyn = std::clamp(dyn_ + breathCtl_ + 0.35 * (velocity - 64) / 63.0, 0.0, 1.0);
  sinceSlur_ = 1e9;
  if (!slurGesture(calibName(inst_.name), from, to, dyn, &gesture_, sounded) || gesture_.fails) return false;
  sinceSlur_ = 0;
  return true;
}

// The strokes a score or the players can ask for (strokeNext), each a technique by its usual name and its expression, a movement of the bow through the stroke, from its beginning to its end: the
// speed (x the player's own), the place (octaves towards the bridge), the weight (the pressure's window). `rate`: how soon it gets there,
// 1 - e^(-rate u) over the stroke's share u (0: evenly, as a swell does). `bite`: weight more in the first 50 ms, the string caught before it is drawn.
struct BowMove { double speed0, speed1, place0, place1, weight0, weight1, rate, bite; };
static const BowMove kBowStrokes[] = {
    {1, 1, 0, 0, 0, 0, 0, 0},                          // 0 the player's own
    {0.90, 1.20, -0.10, 0, 0, 0.02, 0, 0},             // 1 grand detache, growing into the next
    {1.25, 0.45, 0.20, -0.25, 0.08, -0.12, 2.5, 0},    // 2 detache lance, ringing away
    {1.40, 0.30, 0.30, 0, 0.12, -0.15, 6, 0.15},       // 3 martele, thrown: caught, and let go
    {1.10, 0.30, 0, -0.20, -0.05, -0.20, 5, 0},        // 4 brushed, lifted: the bow leaves the string to ring
    {1.20, 1.05, -0.70, -0.70, -0.20, -0.22, 0, 0},    // 5 flautando, whispered: over the fingerboard, fast and light
    {1.00, 0.18, 0, -0.60, 0, -0.25, 2, 0},            // 6 detache, fading: a phrase's end, away from the bridge
    {1.35, 1.05, 0.18, 0.08, 0.05, 0.02, 2.5, 0.08},   // 7 marcato, pressing: all the arm, near the bridge
    {1, 1, 0, 0, 0, 0, 0, 0},                          // 8 tenuto, still: level from end to end, as an organ's pipe; what the others stand out from
    {1.12, 0.80, 0.05, -0.10, 0.02, -0.05, 2, 0},      // 9 portato, leading: the first of several under one bow
    {1.12, 0.80, 0.05, -0.10, 0.02, -0.05, 2, 0},      // 10 portato, pulsed: the same bow goes on, eased and leaned on again (kPortato)
    {1.10, 1.05, 0.05, 0.05, 0, 0, 0, 0.05},           // 11 bariolage, leading: the first of several under one bow
    {1.10, 1.05, 0.05, 0.05, 0, 0, 0, 0},              // 12 bariolage, rocking: the same bow goes on over two strings, each ringing into the other
    {1.18, 0.62, 0.08, -0.08, 0.03, -0.06, 2, 0},      // 13 hooked, leading: a dotted rhythm's long note, swelled and eased before the bow stops on the string
    {0.95, 0.75, 0.05, 0, 0, -0.03, 0, 0},             // 14 hooked, answering: its short one, pinched anew in the same bow (kHooked)
    {2.00, 0.60, 0.05, -0.05, 0.05, -0.06, 3, 0.15},   // 15 slurred staccato, pricked: one of a run in one bow, each caught and let go
    {2.0, 1.2, 0.16, 0.08, 0.10, 0.02, 2, 0.15},     // 16 measured tremolo, leaning: a note said again and again, its beat's first stroke
    {0.80, 0.85, 0.05, 0.05, 0, 0, 0, 0.03},     // 17 measured tremolo, driven: the others, short and close on the string, never off it (kTremolo)
};

static constexpr int kPortato = 10, kHooked = 14, kSlurredStaccato = 15, kTremolo = 16;

// The plan's one string for this key (sulNext), taken: false if none waits for it.
bool BowPlayer::takeSul(int midi, int& s, float& slide) {
  for (Sul& q : sul_)
    if (q.key == midi && q.age < 0.6) {
      s = q.s, slide = q.slide;
      q = Sul{};
      return true;
    }
  return false;
}

// A string the plan names for a key: it has the key under its highest stop, and no other key sounds on it.
bool BowPlayer::planOk(int s, int midi) const {
  return s >= 0 && s < 4 && midi >= open_[s] && midi <= top_ && !(on_[s] && key_[s] >= 0 && key_[s] != midi);
}

// A double stop begins on string s, or s joins one (the bow on it, its weight shared): the strings
// under the bow are ranked by their notes, and the arm, leaning a little to one side, gives the
// lower ones a little more weight or a little less (PJ_DS_BALANCE: 12 % either way at most, drawn
// anew each time; between three strings the middle one even). Two strings begun together (within
// 2 ms: the plan's chords, a keyboard's) are not caught together: the hair, tilted a little against
// the plane of the two strings, lands on one first (a degree over the 11 mm between a violin's
// strings is 0.2 mm; the bow placed at ~5 cm/s: 4 ms): the other 4 ms x |a normal draw| later, at
// most 12 ms (PJ_DS_LAND, ms), either string first.
void BowPlayer::joinStop(int s) {
  if (ds_[s]) return;
  ds_[s] = true;
  dsSince_ = 0;
  m_.bass().shareBow(s, true);
  static const double kBal = knob("PJ_DS_BALANCE", 0.12), kLand = knob("PJ_DS_LAND", 4.0) / 1000;
  int keys[4], str[4], n = 0;
  for (int t = 0; t < 4; ++t)
    if (ds_[t] && on_[t]) { keys[n] = key_[t]; str[n++] = t; }
  if (n < 2) return;
  for (int i = 1; i < n; ++i)  // (by note, low to high)
    for (int j = i; j > 0 && keys[j] < keys[j - 1]; --j) { std::swap(keys[j], keys[j - 1]); std::swap(str[j], str[j - 1]); }
  const double a = kBal * dsRng_.sym();
  for (int i = 0; i < n; ++i) dsBal_[str[i]] = 1 + a * (1 - 2.0 * i / (n - 1));
  // (begun together: one lands first)
  int other = -1;
  for (int i = 0; i < n; ++i)
    if (str[i] != s && since_[str[i]] < 0.002) other = str[i];
  if (other >= 0 && since_[s] < 0.002 && kLand > 0) {
    const double g = (dsRng_.unit() + dsRng_.unit() + dsRng_.unit() + dsRng_.unit() - 2) * 1.73;  // (about a unit normal)
    land_[dsRng_.unit() < 0.5 ? s : other] = std::min(3 * kLand, kLand * std::fabs(g));
  }
}

void BowPlayer::dropStop(int s) {
  ds_[s] = false;
  land_[s] = 0;
  m_.bass().shareBow(s, false);
}

// A double stop tuned by ear (PJ_DS_PURE, 1; 0: each note where a single note would be). The two
// notes under one bow drive one bridge: where a partial of the lower and one of the upper fall close
// together (the lower's m-th on the upper's n-th: a fifth 3:2, a sixth 5:3, a third 5:4), the two beat
// at their difference through the bridge and the body, and the player moves the finger until they
// stop. The strings do not pull each other into tune by themselves: measured on this model (the
// violin's D4 + A4, E4 + B4, F4 + D5, G4 + B4; weaknesses.md 9), their common bridge and hair hold two
// bowed notes together over less than ~0.2 Hz at the meeting partial, nothing above the notes' own
// pitch jitter (the bridge's coupling, Z0 |Y| ~0.01 at 1 kHz, works on one partial of the many that
// time the string's slip); a slightly mistuned double stop beats, as players hear it do (they tune
// their open strings by those beats). So the ear does it:
//   - which meeting: m, n from 1, 2, 3, 4, 5, 6, 8 (no 7 or 9: seconds, sevenths and the tritone stay
//     where the scale puts them), the upper within PJ_DS_PURE_WIN (25 c: a Pythagorean third, 22 c wide, the ring tuning may give) of pure; each weighed by how
//     loud its beat is: the two partials' levels (a bowed string's k-th ~1 / k: 1 / (m n)) and the
//     bridge's passing them to the body there (its sideways resonance, bridgeFz at Q 1 / bridgeQz:
//     the bridge hill, 2.8 kHz on the violin, 1 kHz on the cello; above it the partials held back).
//     The loudest meeting is tuned;
//   - how far: as far as it is heard, w / (w + PJ_DS_PURE_HALF, 0.01) of the way (a fifth, a sixth or
//     a third under the hill ~0.9; a high third above it, A5 + C#6 on the violin, ~0.75);
//   - which finger: the note that came last (the other was there to be tuned to); begun together, the
//     upper; an open string is where it is;
//   - when: the hand places the new note PJ_DS_PURE_PRE (half) of the way at once, knowing the
//     interval's shape; the rest once the beat has been heard (one beat, 30 .. 200 ms), over
//     PJ_DS_PURE_TAU (50 ms); then once more by what it hears the strings sound (below). The finger
//     stays there for the note.
// A single note is not touched (its correction 0).
// Whose double stops are tuned by their beating, to a whole-number ratio at any interval, under one bow speed and with the vibrato
// the interval bears: the cello's; the violin's and the viola's too with PJ_DS_FIDDLES=1 (0: not heard by the owner yet).
static bool tunesByBeats(const BassSpec& sp) {
  static const bool kFiddles = knob("PJ_DS_FIDDLES", 0) > 0;
  return &sp == &kCelloSpec || (kFiddles && (&sp == &kViolinSpec || &sp == &kViolaSpec));
}

// What has sounded lately, for pickRatio: each key's level, falling with a time constant of PJ_DS_CONTEXT_MEM (2 s), and its tuning
// (cents): this player's own notes and, where it hears them, the band's. Looked at 20 times a second.
void BowPlayer::hearAround(double bdt) {
  static const double kMem = std::max(0.05, knob("PJ_DS_CONTEXT_MEM", 2.0));
  if (!tunesByBeats(m_.bass().spec()) || (aroundT_ += bdt) < 0.05) return;
  const float keep = float(std::exp(-aroundT_ / kMem));
  aroundT_ = 0;
  for (Around& a : around_) a.level *= keep;
  const auto note = [&](int key, double level, double cents) {
    if (key >= 0 && key < 128 && level > around_[key].level) around_[key] = {float(level), float(cents)};
  };
  for (int s = 0; s < 4; ++s)
    if (on_[s] && key_[s] >= 0) note(key_[s], 1, tuning(key_[s]));
  if (band_ && hearsBand())
    for (const BandNote& o : band_->notes())
      if (o.ch != bandSelf_ && std::isfinite(o.level) && std::isfinite(o.cents)) note(o.pitch, std::min(1.0, 4 * o.level), o.cents);
}

// The whole-number ratio (upper : lower = m : n) this double stop is tuned to. Several are right for one interval, and the music
// round it says which (the owner, 2026-12-30: "they might both be musically valid things"; alone, no measure of the sound told 7 : 4
// from 9 : 5; 8 : 7 did fuse worse than 9 : 8, and is not among them): each is weighed by how the two notes' partials meet those of the notes sounding, of the ones just heard
// (hearAround) and of the instrument's open strings (PJ_DS_CONTEXT_OPEN, 0.05 of a note): a meeting k : j within PJ_DS_CONTEXT_WIN
// (12 c) counts 1 / (k j), the simpler the more; the pair's own m : n counts as PJ_DS_CONTEXT_OWN (3) such notes, its two strings
// slipping on the same hairs, whose combination tones fuse only in a simple ratio ("double stops are special"). So E + D is 7 : 4 alone
// and after E G# B, 16 : 9 or 9 : 5 among E G B. PJ_DS_CONTEXT 0: always the first of each row. PJ_DS_RATIO_<semitones> 11.07: 11 : 7, for tries.
void BowPlayer::pickRatio(int lo, int hi, int* m, int* n) const {
  static constexpr int kWays[12][3][2] = {{{1, 1}}, {{13, 12}, {16, 15}}, {{9, 8}, {10, 9}}, {{6, 5}, {7, 6}}, {{5, 4}, {9, 7}}, {{4, 3}},
                                          {{7, 5}, {10, 7}}, {{3, 2}}, {{8, 5}, {11, 7}}, {{5, 3}, {12, 7}}, {{7, 4}, {9, 5}, {16, 9}}, {{13, 7}, {15, 8}}};
  static const bool kContext = knob("PJ_DS_CONTEXT", 1) > 0, kLog = knob("PJ_DS_PURE_LOG", 0) > 0;
  static const double kOpen = knob("PJ_DS_CONTEXT_OPEN", 0.05), kWin = std::max(1.0, knob("PJ_DS_CONTEXT_WIN", 12)), kOwn = knob("PJ_DS_CONTEXT_OWN", 3);
  static const auto kTry = [] {
    std::array<double, 12> v{};
    for (int i = 0; i < 12; ++i) v[i] = knob(("PJ_DS_RATIO_" + std::to_string(i)).c_str(), 0);
    return v;
  }();
  const int semis = key_[hi] - key_[lo], c = semis % 12;
  const auto set = [&](int a, int b) {
    a <<= semis / 12;
    const int g = std::gcd(a, b);
    *m = a / g, *n = b / g;
  };
  if (kTry[c] > 0) return set(int(kTry[c]), std::max(1, int(std::lround((kTry[c] - int(kTry[c])) * 100))));
  set(kWays[c][0][0], kWays[c][0][1]);
  if (!kContext || kWays[c][1][0] == 0) return;
  const BassSpec& sp = m_.bass().spec();
  // (how well a note at `at`, in cents of the keyboard, meets one at `other`)
  const auto meets = [&](double at, double other) {
    double sum = 0;
    for (int k = 1; k <= 13; ++k)
      for (int j = 1; j <= 13 && k * j <= 60; ++j) {
        if (std::gcd(k, j) != 1) continue;
        const double d = (at - other + 1200 * std::log2(double(k) / j)) / kWin;
        if (std::fabs(d) < 3) sum += std::exp(-d * d) / (k * j);
      }
    return sum;
  };
  std::array<Around, 128> ctx = around_;
  for (int k = 0; k < 128; ++k)  // (the pair's own notes are what is being placed: their memory is no witness)
    if ((k - key_[lo]) % 12 == 0 || (k - key_[hi]) % 12 == 0) ctx[k].level = 0;
  bool live = false;
  if (band_ && hearsBand())
    for (const BandNote& o : band_->notes())
      if (o.ch != bandSelf_ && o.pitch >= 0 && o.pitch < 128 && std::isfinite(o.level) && std::isfinite(o.cents))
        ctx[o.pitch] = {float(std::min(1.0, 4 * o.level)), float(o.cents)}, live = true;
  const auto fits = [&](double at) {
    double sum = 0;
    for (int k = 0; k < 128; ++k)
      if (ctx[k].level > 0.01f) sum += ctx[k].level * meets(at, 100.0 * k + ctx[k].cents);
    for (int s = 0; s < 4; ++s) sum += kOpen * meets(at, 100.0 * open_[s] - 100 * sp.openFlat[s]);
    return sum;
  };
  // (an open string or a note sounding already stays; two new ones among others may stand up to 15 c off to meet them)
  const bool heldLo = key_[lo] == open_[lo] || keyAge(lo) - keyAge(hi) >= 0.03, heldHi = !heldLo && (key_[hi] == open_[hi] || keyAge(hi) - keyAge(lo) >= 0.03);
  const int reach = live && !heldLo && !heldHi ? 5 : 0;
  double best = -1;
  int bestI = 0;
  for (int i = 0; i < 3 && kWays[c][i][0] > 0; ++i) {
    const double step = 1200 * std::log2(double(kWays[c][i][0]) / kWays[c][i][1]) + 1200 * (semis / 12);
    double top = 0;
    const double own = kOwn / (kWays[c][i][0] * kWays[c][i][1]);
    for (int x = -reach; x <= reach; ++x) {
      const double low = heldHi ? 100.0 * key_[hi] + tuning(key_[hi]) - step : 100.0 * key_[lo] + (heldLo ? tuning(key_[lo]) : 3.0 * x);
      top = std::max(top, own + fits(low) + fits(low + step));
    }
    if (kLog) std::fprintf(stderr, "ds ratio: keys %d %d %d:%d fits %.4f\n", key_[lo], key_[hi], kWays[c][i][0], kWays[c][i][1], top);
    if (top > best) best = top, bestI = i;
  }
  set(kWays[c][bestI][0], kWays[c][bestI][1]);
}

void BowPlayer::tunePure(double bdt) {
  static const double kPure = knob("PJ_DS_PURE", 1), kWin = knob("PJ_DS_PURE_WIN", 25), kPre = knob("PJ_DS_PURE_PRE", 0.5),
                      kTau = knob("PJ_DS_PURE_TAU", 0.05), kHalf = knob("PJ_DS_PURE_HALF", 0.01);
  static const bool kLog = knob("PJ_DS_PURE_LOG", 0) > 0;
  // (what the ensemble's ear gives this player's one line, kept from the strings of a pair tuned by justPair: they have
  // the orchestra in their own aims)
  const double ear = hearsBand() ? earCents_ : 0.0, earMoved = ear - dsEar_;
  dsEar_ = ear;
  for (int s = 0; s < 4; ++s)
    if (dsHeld_[s]) dsPure_[s] -= earMoved, dsPureTo_[s] -= earMoved;
  for (int s = 0; s < 4; ++s)
    if (!on_[s] || harm_[s] || key_[s] != dsPureKey_[s]) {  // (a new note: the finger placed anew)
      dsHeld_[s] = false, dsRing_[s] = 0;
      dsPure_[s] = dsPureTo_[s] = 0;
      dsPureKey_[s] = on_[s] && !harm_[s] ? key_[s] : -1;
    }
  if (kPure <= 0 || dsMode_ <= 0 || tunedToMaqam()) return;
  int str[2], n = 0;
  for (int s = 0; s < 4; ++s)
    if (ds_[s] && on_[s] && key_[s] >= 0 && !harm_[s]) {
      if (n < 2) str[n] = s;
      ++n;
    }
  if (n != 2) {  // (no pair: a note left sounding keeps its finger where it is)
    dsPairLo_ = dsPairHi_ = -1;
    for (int s = 0; s < 4; ++s) dsPureTo_[s] = dsPure_[s];
    return;
  }
  const int lo = key_[str[0]] <= key_[str[1]] ? str[0] : str[1], hi = lo == str[0] ? str[1] : str[0];
  const Bass& b = m_.bass();
  if (tunesJust() && key_[lo] > open_[lo] && key_[hi] > open_[hi]) {
    justPair(lo, hi, ear, earMoved, bdt);
    return;
  }
  if (key_[lo] != dsPairLo_ || key_[hi] != dsPairHi_) {  // (a new pair: heard, the finger to move chosen)
    dsPairLo_ = key_[lo];
    dsPairHi_ = key_[hi];
    dsPairT_ = 0;
    const auto freq = [&](int s) {
      // (a finger just moved is still on its way: where it goes, not the stop it leaves)
      const double len = slurT_[s] < 0.1 && key_[s] > open_[s] && !harm_[s] ? stopLength(b, s, key_[s] - open_[s]) : b.length(s);
      // (the note meant: without the top register's lift, which only makes up what the short string loses)
      const double lift = key_[s] > open_[s] && !harm_[s] ? topLift(b.spec(), key_[s] - open_[s]) : 0.0;
      return b.spec().strings[s].f0 * b.openLength(s) / len * std::exp2((dsPure_[s] + (tunesJust() && key_[s] > open_[s] ? ear : 0.0)) / 1200 - lift / 12);
    };
    const double fl = freq(lo), fh = freq(hi);
    const double fz = b.spec().bridgeFz, qz = b.spec().bridgeQz;
    static constexpr int kP[] = {1, 2, 3, 4, 5, 6, 8};
    double best = 0, dev = 0;
    int bm = 0, bn = 0;
    for (int m : kP)
      for (int nn : kP) {
        if (m < nn || std::gcd(m, nn) != 1) continue;
        const double d = 1200 * std::log2(nn * fh / (m * fl));  // (the upper's n-th sharp of the lower's m-th, cents)
        if (std::fabs(d) > kWin) continue;
        const double r = m * fl / fz;
        const double w = 1 / std::sqrt((1 - r * r) * (1 - r * r) + r * r * qz * qz) / (m * nn);
        if (w > best) best = w, dev = d, bm = m, bn = nn;
      }
    if (tunesJust() && tunesByBeats(b.spec())) {
      pickRatio(lo, hi, &bm, &bn);
      dev = 1200 * std::log2(bn * fh / (bm * fl)), best = 1;
    }
    const bool stopLo = key_[lo] > open_[lo], stopHi = key_[hi] > open_[hi];
    int mover = -1;
    if (stopLo && stopHi) mover = std::fabs(keyAge(lo) - keyAge(hi)) < 0.03 ? hi : keyAge(lo) < keyAge(hi) ? lo : hi;
    else if (stopLo) mover = lo;
    else if (stopHi) mover = hi;
    for (int s = 0; s < 4; ++s) dsPureTo_[s] = dsPure_[s];
    dsMover_ = bm > 0 ? mover : -1;
    dsM_ = bm, dsN_ = bn;
    dsListened_ = false;
    for (double& v : dsReg_[0]) v = 0;
    for (double& v : dsReg_[1]) v = 0;
    dsLastRel_[0] = dsLastRel_[1] = -1, dsIdx_[0] = dsIdx_[1] = 0;
    dsRelLo_ = b.releases(lo), dsRelHi_ = b.releases(hi);
    if (bm > 0 && mover >= 0) {
      const double g = tunesJust() ? kPure : kPure * best / (best + kHalf);  // (PJ_DS_INTONE: the whole ratio)
      dsG_ = g;
      dsPureTo_[mover] = dsPure_[mover] + (mover == hi ? -1 : 1) * g * dev;
      if (tunesJust()) {  // (the open string's now, not the orchestra's, which hears the open string: tuning)
        if (keyAge(mover) < 0.3 && !dsHeld_[mover]) dsRing_[mover] = ringPlaced(b.spec(), b.spec().strings[mover].f0 * std::exp2((key_[mover] - open_[mover] + b.spec().openFlat[mover]) / 12));
        dsHeld_[mover] = true;
      }
      const double beat = bm * fl * std::fabs(std::exp2(dev / 1200) - 1);
      dsHearAt_ = std::clamp(1 / std::max(1e-3, beat), 0.03, 0.2);
      if (keyAge(mover) < 0.03) dsPure_[mover] += kPre * (dsPureTo_[mover] - dsPure_[mover]);
      if (kLog)
        std::fprintf(stderr, "ds pure: %s keys %d %d meeting %d:%d at %.0f Hz, upper %+.1f c off, w %.3f, string %d %+.1f c, beat %.1f Hz\n",
                     who().c_str(), key_[lo], key_[hi], bm, bn, bm * fl, dev, best, mover, dsPureTo_[mover], beat);
    }
  }
  dsPairT_ += bdt;
  if (dsPairT_ >= dsHearAt_) {
    const double k = 1 - std::exp(-bdt / kTau);
    for (int s = 0; s < 4; ++s) dsPure_[s] += k * (dsPureTo_[s] - dsPure_[s]);
  }
  // The ear listens again once the stroke and the finger have settled (from PJ_DS_PURE_FROM, 0.4 s,
  // and 3 x PJ_DS_PURE_TAU after the beat was heard): what is left beating is what the strings
  // actually sound (a bowed note is not quite where its length puts it: the bow's pressure, the
  // stretch, the bridge; the upper note of a third or a sixth measured 1 .. 5 c flatter against the
  // lower than their lengths say), heard over PJ_DS_PURE_LISTEN (0.3 s) as the strings' own periods
  // (their releases from the hair, one a period: a line fitted through them), and the finger moved by
  // that too, once, as far as the first time. (Heard earlier, from 0.2 s over 0.2 s, the stroke's own
  // settling misled it: 1.8 c left on average over twelve pairs, against 1.1 c so.)
  // Its periods counted as periods (PJ_DS_PURE_STEADY, 1; 0: every release counted, as before): a string under a shared
  // bow does not always leave the hair once a period. The violin's open D under the F#4 (62 + 66, v72 .. v88) left it
  // 89 .. 95 times in 0.3 s where its 88 periods were, read 298 .. 317 Hz for its 293.7, so its second listen was
  // never trusted (24 .. 129 c off); a draw where the extra slips were fewer was trusted and misread by 10 c, and the
  // finger moved 9 c the wrong way (sharp.md). Now each release is a period on from the last one counted by the
  // string's tuned rate, rounded: an extra slip within half a period of it is not one, a release missed counts the two.
  static const bool kSteady = knob("PJ_DS_PURE_STEADY", 1) > 0;
  static const double kListen = knob("PJ_DS_PURE_LISTEN", 0.3);
  if (dsMover_ < 0 || dsListened_ || kListen <= 0) return;
  static const double kFrom = knob("PJ_DS_PURE_FROM", 0.4);
  const double a0 = std::max(kFrom, dsHearAt_ + 3 * kTau), a1 = a0 + kListen;
  for (int i = 0; i < 2; ++i) {
    unsigned& last = i ? dsRelHi_ : dsRelLo_;
    const unsigned r = b.releases(i ? hi : lo);
    double* g = dsReg_[i];
    const double hz = b.tunedHz(i ? hi : lo);
    for (unsigned k = last; k != r; ++k)
      if (dsPairT_ >= a0) {
        if (kSteady) {
          const double m = dsLastRel_[i] < 0 ? 0.0 : std::round((dsPairT_ - dsLastRel_[i]) * hz);
          if (dsLastRel_[i] >= 0 && m < 1) continue;  // (a second slip within the period)
          dsIdx_[i] += m, dsLastRel_[i] = dsPairT_;
          g[0] += 1, g[1] += dsPairT_, g[2] += dsIdx_[i], g[3] += dsPairT_ * dsPairT_, g[4] += dsPairT_ * dsIdx_[i];
        } else {
          g[0] += 1, g[1] += dsPairT_, g[2] += g[0] - 1, g[3] += dsPairT_ * dsPairT_, g[4] += dsPairT_ * (g[0] - 1);
        }
      }
    last = r;
  }
  if (dsPairT_ < a1) return;
  dsListened_ = true;
  double f[2];
  for (int i = 0; i < 2; ++i) {
    const double* g = dsReg_[i];
    const double den = g[0] * g[3] - g[1] * g[1];
    if (g[0] < 8 || den <= 0) {
      if (kLog) std::fprintf(stderr, "ds pure: %s keys %d %d string %d: %.0f releases heard, not trusted\n", who().c_str(), key_[lo], key_[hi], i ? hi : lo, g[0]);
      return;
    }
    f[i] = (g[0] * g[4] - g[1] * g[2]) / den;  // (periods a second)
  }
  const double dev = 1200 * std::log2(dsN_ * f[1] / (dsM_ * f[0]));
  if (kLog)
    std::fprintf(stderr, "ds pure: %s keys %d %d heard %.2f (%.0f) %.2f (%.0f) Hz over %.2f s, tuned %.2f %.2f, upper %+.1f c off%s\n", who().c_str(), key_[lo], key_[hi],
                 f[0], dsReg_[0][0], f[1], dsReg_[1][0], a1 - a0, b.tunedHz(lo), b.tunedHz(hi), dev, std::fabs(dev) < 15 ? "" : ": not trusted");
  if (!(std::fabs(dev) < 15)) return;  // (not caught once a period, or not this meeting: not trusted)
  dsPureTo_[dsMover_] += (dsMover_ == hi ? -1 : 1) * dsG_ * dev;
  if (kLog) std::fprintf(stderr, "ds pure: %s key %d string %d to %+.1f c\n", who().c_str(), key_[dsMover_], dsMover_, dsPureTo_[dsMover_]);
}

// Whether the bowed player tunes its double stops by whole-number ratios (PJ_DS_INTONE, 1; 0: as before 2026-12-25), and
// whether it hears the rest of the band (Performer::setTuning's own conditions; not the contrabass, the band's ground).
bool BowPlayer::tunesJust() const {
  static const bool kOn = knob("PJ_DS_INTONE", 1) > 0;
  return kOn && m_.bass().bowNew() && std::strcmp(inst_.name, "contrabass") != 0;
}
bool BowPlayer::hearsBand() const {
  static const bool kEar = knob("PJ_STRING_EAR", 1) > 0, kBassToo = knob("PJ_STRING_EAR_BASS", 0) > 0;
  return kEar && ear_ && (kBassToo || std::strcmp(inst_.name, "contrabass") != 0);
}

// Whether string s, one of two under the bow, is held at its meant pitch by the single notes' ear (intone): both strings
// stopped. (The bow's pull on the pitch, the cello's low strings 10 .. 31 c up at f and ff, was brought back on a single
// note only; in a double stop it stayed in both.) With an open string, which no finger can move, the stopped one follows
// what the open one sounds (tunePure).
bool BowPlayer::stopIntoned(int s) const {
  if (!tunesJust() || !ds_[s] || !on_[s]) return false;
  int n = 0, other = -1;
  for (int t = 0; t < 4; ++t)
    if (ds_[t] && on_[t]) {
      ++n;
      if (t != s) other = t;
    }
  if (n != 2 || harm_[other]) return false;
  return key_[other] > open_[other] || dsPairLo_ < 0 || dsMover_ != s;
}

// Two stopped strings in tune (PJ_DS_INTONE; the owner, 2026-12-25: with strings in tune "means an integer to integer
// ratio of frequency that sounds good together with the orchestra, not tet-12 in tune, particularly so with double
// stops"). The equal-tempered scale is only the names of the notes here, the zero the cents are counted from:
//   - between the two strings, the whole-number ratio (tunePure's meetings: 5:4, 6:5, 4:3, 3:2, 8:5, 5:3, 2:1), all of it;
//   - with the orchestra: each of the two notes heard against all that sounds (bandPull: the partials that meet), and the
//     pair moved as one to where both ring best with it, the ratio kept;
//   - as far as there is nothing to hear: a note already sounding stays, the new one is tuned to it; two begun together
//     stand where the lower (or else the upper) rings with the instrument's open strings in fifths, fourths and octaves;
//   - a second, a seventh, a tritone, no simple ratio of its own: each note by the orchestra, or by the open strings.
// The aims go to the fingers through dsPure_; intone brings what the strings sound to them.
void BowPlayer::justPair(int lo, int hi, double ear, double earMoved, double bdt) {
  static const double kPre = knob("PJ_DS_PURE_PRE", 0.5), kTau = knob("PJ_DS_PURE_TAU", 0.05), kWin = knob("PJ_DS_PURE_WIN", 25);
  static const bool kLog = knob("PJ_DS_PURE_LOG", 0) > 0;
  constexpr double kHeardHalf = 0.0005, kFloor = 3e-4, kLim = 15, kLetBe = 3, kEvery = 0.05;  // (as src/windear.cc)
  const BassSpec& sp = m_.bass().spec();
  const int str[2] = {lo, hi};
  const auto nominal = [&](int s) {
    const int semis = key_[s] - open_[s];
    return sp.strings[s].f0 * std::exp2((semis + sp.openFlat[s] + (keyCents(sp.open[s] + semis) - keyCents(sp.open[s])) / 100) / 12);
  };
  const bool newPair = key_[lo] != dsPairLo_ || key_[hi] != dsPairHi_, byBeats = tunesByBeats(sp);
  int pm = dsM_, pn = dsN_;  // (its ratio: chosen as it begins, and again if others come in with it; then it stays)
  if (byBeats && (newPair || (std::min(keyAge(lo), keyAge(hi)) < 0.06 && band_ && band_->version() != dsBandVersion_))) pickRatio(lo, hi, &pm, &pn);
  const bool fresh = newPair || pm != dsM_ || pn != dsN_;
  if (fresh) {
    dsPairLo_ = key_[lo], dsPairHi_ = key_[hi];
    dsPairT_ = 0;
    dsMover_ = -1;
    // (the interval: the meeting heard the loudest, as tunePure weighs it)
    const double fl = nominal(lo), fh = nominal(hi), fz = sp.bridgeFz, qz = sp.bridgeQz;
    static constexpr int kP[] = {1, 2, 3, 4, 5, 6, 8};
    double best = 0;
    dsM_ = dsN_ = 0, dsStep_ = 0;
    for (int m : kP)
      for (int n : kP) {
        if (m < n || std::gcd(m, n) != 1) continue;
        const double d = 1200 * std::log2(n * fh / (m * fl)), x = m * fl / fz;
        const double w = 1 / std::sqrt((1 - x * x) * (1 - x * x) + x * x * qz * qz) / (m * n);
        if (std::fabs(d) <= kWin && w > best) best = w, dsM_ = m, dsN_ = n, dsStep_ = -d;
      }
    if (byBeats) {
      dsM_ = pm, dsN_ = pn;
      dsStep_ = 1200 * std::log2(dsM_ * fl / (dsN_ * fh));
    }
    // (where the pair stands with nothing else sounding)
    const bool oldLo = keyAge(lo) - keyAge(hi) >= 0.03, oldHi = keyAge(hi) - keyAge(lo) >= 0.03;
    double home[2];
    for (int i = 0; i < 2; ++i) {
      const int s = str[i];
      const double ring = ringPlaced(sp, nominal(s));
      if (i ? oldHi : oldLo) {
        if (!dsHeld_[s]) dsPure_[s] -= earMoved;  // (the ensemble's ear has just gone over to the new note)
        home[i] = ear + dsPure_[s] + dsRing_[s];  // (sounding already: where it is)
      } else {
        home[i] = ring;
      }
      // (the finger stands where it rings with the open strings, stopLength; intone has taken that out of a note it has heard)
      if (keyAge(s) < 0.3 && !dsHeld_[s]) dsRing_[s] = ring;
      dsHeld_[s] = true;
    }
    if (dsM_ > 0) {
      const double x = oldLo ? home[0] : oldHi ? home[1] - dsStep_ : home[0] != 0 ? home[0] : home[1] != 0 ? home[1] - dsStep_ : 0.0;
      home[0] = x, home[1] = x + dsStep_;
    }
    for (int i = 0; i < 2; ++i) dsHome_[i] = home[i];
    dsBandAt_ = 1e9;
  }
  dsBandAt_ += bdt;
  if (dsBandAt_ >= kEvery || (band_ && band_->version() != dsBandVersion_)) {
    dsBandAt_ = 0;
    double pull[2] = {}, w[2] = {};
    if (band_ && hearsBand()) {
      dsBandVersion_ = band_->version();
      for (int i = 0; i < 2; ++i) {
        const int key = key_[str[i]];
        const double f0 = 440 * std::exp2((key - 69) / 12.0);
        double pl[16], pw[16], pk[16];
        BandListener me;
        for (int k = 1; k <= 16 && k * f0 < 5000; ++k)
          pl[me.np] = std::log2(double(k)), pw[me.np] = bandPartial(kBandStrings, f0, k), pk[me.np] = k, ++me.np;
        me.self = bandSelf_, me.f0 = f0, me.pl = pl, me.pw = pw, me.pk = pk, me.pitch = key;
        const BandNote* own = band_->find(bandSelf_, key);
        me.at = own ? own->at : band_->now();
        if (own) me.pitch = own->pitch;
        pull[i] = bandPull(*band_, me, &w[i]);
        if (w[i] < kFloor) w[i] = 0;
      }
    }
    double to[2];
    if (dsM_ > 0) {
      const double sum = w[0] + w[1], share = sum / (sum + kHeardHalf);
      const double x = sum > 0 ? (w[0] * pull[0] + w[1] * (pull[1] - dsStep_)) / sum : 0.0;
      to[0] = share * std::clamp(x, -kLim, kLim) + (1 - share) * dsHome_[0];
      to[1] = to[0] + dsStep_;
    } else {
      for (int i = 0; i < 2; ++i) {
        const double share = w[i] / (w[i] + kHeardHalf);
        to[i] = share * std::clamp(pull[i], -kLim, kLim) + (1 - share) * dsHome_[i];
      }
    }
    // (a held pair lets a change under 3 c be; both move or neither, the ratio kept)
    if (fresh || std::fabs(to[0] - dsAim_[0]) >= kLetBe || std::fabs(to[1] - dsAim_[1]) >= kLetBe) {
      if (kLog)
        std::fprintf(stderr, "ds just: %s keys %d %d ratio %d:%d, orchestra %+.1f c (w %.5f) %+.1f c (w %.5f), to %+.1f %+.1f c\n", who().c_str(),
                     key_[lo], key_[hi], dsM_, dsN_, pull[0], w[0], pull[1], w[1], to[0], to[1]);
      dsAim_[0] = to[0], dsAim_[1] = to[1];
    }
  }
  const double k = 1 - std::exp(-bdt / kTau);
  for (int i = 0; i < 2; ++i) {
    const int s = str[i];
    dsPureTo_[s] = dsAim_[i] - ear - dsRing_[s];
    if (fresh && keyAge(s) < 0.03) dsPure_[s] += kPre * (dsPureTo_[s] - dsPure_[s]);
    dsPure_[s] += k * (dsPureTo_[s] - dsPure_[s]);
  }
}

// How a key of a double stop is tuned (cents from equal temperament), for those who tune to it (Ensemble::keyCents); 0:
// as the ensemble's ear has it.
double BowPlayer::tuning(int key) const {
  for (int s = 0; s < 4; ++s)
    if (tunesJust() && ds_[s] && on_[s] && !harm_[s] && key_[s] == key && key == open_[s]) return -100 * m_.bass().spec().openFlat[s];
  for (int s = 0; s < 4; ++s)
    if (dsHeld_[s] && on_[s] && key_[s] == key) return dsEar_ + dsPureTo_[s] + dsRing_[s];
  return 0;
}

// The time a string set going anew by the ear is pressed (PJ_SLIP_EAR_RECATCH_T, x (196 Hz / the lowest string)^0.5: the
// catch's, PJ_BOW_CATCH_T).
static double reCatchT(const Bass& b) {
  static const double kReT = knob("PJ_SLIP_EAR_RECATCH_T", 0.08);
  return kReT * std::sqrt(196.0 / std::max(20.0, b.spec().strings[0].f0));
}

// A single stopped note held in tune by ear (PJ_BOW_PITCH_EAR, 1; 0 off): a bowed note does not sound quite where its
// finger puts it (the bow: its force and place, the hair's width across the string; the stretch, the bridge), and a
// player hears that and rolls the finger, as tunePure does for a double stop's interval. With the hair in bands
// (PJ_BOW_BANDS, research/bow_width.md) the notes sounded 2 .. 6 c sharper than with one contact (the release starting
// at one edge of the ribbon, the sticking's stretch less), the violin's A3 +11 c; the one contact's own +-7 c. Heard
// as the string's own periods (its releases from the hair, one a period: a line through them, as tunePure's second
// listen) over PJ_BOW_PITCH_EAR_WIN (0.25 s), from PJ_BOW_PITCH_EAR_FROM (0.3 s) after the key and 0.15 s after a
// turn of the bow, again and again while the note lasts; against what the hand meant (the note, the band's tuning by
// ear, the vibrato's and the tremor's mean over the same time); the finger moved PJ_BOW_PITCH_EAR_GAIN (0.8) of the
// way, over 60 ms. Trusted only caught once a period (the rate within 50 c of the aim) and within PJ_BOW_PITCH_EAR_REACH
// (50 c; 30 before 2026-12-13); the finger at most 5 c less (45 c). Loud low notes go that far: the cello's D2 at v115
// sounded 33 .. 36 c sharp, E2 at v100 .. 115 14 .. 19 c (the finger rolled back 14 .. 19 c), and with a 30 c trust
// the D2 was never heard and stayed sharp through its note.
// The next note on the string starts half the last correction there (the hand knows the instrument). Not on an open
// string or a harmonic, nor on a finger tuned to an open string under the same bow (tunePure's; stopIntoned:
// PJ_DS_INTONE), nor on the contrabass (the ensemble's ear is not its either, PJ_STRING_EAR_BASS).
//
// A cellist knows how far a loud bow pushes a low string sharp (the C string's D up to 40 c, src/cellobowpush_data.h) and
// puts the finger that much under before the stroke (PJ_DS_PRACTISED, 1; 0: as before). So far in double stops on the C and
// the G string: the ear alone began D2 with Bb2 at v110 .. 126 28 .. 36 c sharp and then went after its misreadings, one in
// five by 8 .. 29 c, wandering 7 c where the string under a finger held still goes 4 (2026-12-29). Once placed, the ear
// moves the finger PJ_DS_PRACTISED_GAIN (0.18) of what it hears, at most 10 c a time.
static double practisedPush(int string, int semis, double velocity) {
  const auto& row = kCelloBowPush[string][std::clamp(semis, 1, kCelloBowPushSemis) - 1];
  int i = 0;
  while (i < kCelloBowPushVels - 2 && velocity > kCelloBowPushVel[i + 1]) ++i;
  const double u = std::clamp((velocity - kCelloBowPushVel[i]) / (kCelloBowPushVel[i + 1] - kCelloBowPushVel[i]), 0.0, 1.0);
  return row[i] + u * (row[i + 1] - row[i]);
}

void BowPlayer::intone(double bdt) {
  static const double kEar = knob("PJ_BOW_PITCH_EAR", -1), kFrom = knob("PJ_BOW_PITCH_EAR_FROM", 0.3),
                      kWin = knob("PJ_BOW_PITCH_EAR_WIN", 0.25), kGain = knob("PJ_BOW_PITCH_EAR_GAIN", 0.8);
  static const bool kBassToo = knob("PJ_STRING_EAR_BASS", 0) > 0;
  // (how far off the ear trusts what it hears, and the finger goes 5 c less far: PJ_BOW_PITCH_EAR_REACH, 50 c; 0 or
  // 30: as before, when the cello's D2 at v115 sounded 33 .. 36 c sharp all through and was not heard, 2026-12-13)
  static const double kReach = knob("PJ_BOW_PITCH_EAR_REACH", 50), reach = kReach > 0 ? std::clamp(kReach, 10.0, 90.0) : 30.0;
  const Bass& b = m_.bass();
  const double kOn = kEar >= 0 ? kEar : b.bowNew() ? 1 : 0;  // (by default with the bands' set: BassSpec::bowNew)
  const bool bass = std::strcmp(inst_.name, "contrabass") == 0 && !kBassToo;
  // (PJ_BOW_PITCH_EAR_LOUD, 0 .. 1, 1: the violin's and the viola's player, the instrument under the chin; 0: the
  // string's middle, as before; PJ_BOW_PITCH_EAR_LOUD_ALL 1: the cello's and the fiddle's too. Loudness as the sound's
  // power ^ PJ_BOW_PITCH_EAR_LOUD_EXP (0.3): an amplitude ^ 0.6, Iwamiya, Nishikawa & Kitamura 1984)
  static const double kLoud = std::clamp(knob("PJ_BOW_PITCH_EAR_LOUD", 1), 0.0, 1.0), kLoudExp = knob("PJ_BOW_PITCH_EAR_LOUD_EXP", 0.3);
  static const bool kLoudAll = knob("PJ_BOW_PITCH_EAR_LOUD_ALL", 0) > 0;
  const bool loudOn = kLoud > 0 && (kLoudAll || &b.spec() == &kViolinSpec || &b.spec() == &kViolaSpec);
  static const bool kPractised = knob("PJ_DS_PRACTISED", 1) > 0;
  static const double kPractisedGain = std::clamp(knob("PJ_DS_PRACTISED_GAIN", 0.18), 0.0, 1.0);
  int nds = 0;
  for (int s = 0; s < 4; ++s) nds += ds_[s] && on_[s];
  for (int s = 0; s < 4; ++s) {
    if (kOn <= 0 || bass || !on_[s] || harm_[s] || key_[s] <= open_[s] || flutter_ > 0) {
      if (toneKey_[s] >= 0 && tone_[s] != 0) toneMem_[s] = toneTo_[s];
      tone_[s] = toneTo_[s] = 0, toneKey_[s] = -1;
      continue;
    }
    if (key_[s] != toneKey_[s]) {  // (a new note: the finger placed with the hand's habit)
      if (toneKey_[s] >= 0) toneMem_[s] = toneTo_[s];
      toneKey_[s] = key_[s];
      tonePractised_[s] = false;
      tone_[s] = toneTo_[s] = 0.5 * toneMem_[s];
      toneT_[s] = -kFrom;
      toneAim_[s] = toneAimN_[s] = 0;
      for (double& v : toneAimW_[s]) v = 0;
      for (double& v : toneLoudW_[s]) v = 0;
      for (double& v : toneReg_[s]) v = 0;
      toneRel_[s] = b.releases(s);
      toneLast_[s] = -1, toneOff_[s] = 0;
    }
    const bool inStop = ds_[s] && nds >= 2;
    if (kPractised && inStop && s < 2 && !tonePractised_[s] && toneT_[s] < 0 && stopIntoned(s) && &b.spec() == &kCelloSpec) {
      tonePractised_[s] = true;
      toneTo_[s] = -practisedPush(s, key_[s] - open_[s], vel_[s]);
      if (keyAge(s) < 0.03) tone_[s] = toneTo_[s];  // (before the string speaks; later the finger rolls there)
    }
    tone_[s] += (1 - std::exp(-bdt / 0.06)) * (toneTo_[s] - tone_[s]);
    const unsigned r = b.releases(s);
    if ((inStop && !stopIntoned(s)) || sinceTurn_ < 0.15) {  // (not listening: start again)
      toneT_[s] = std::min(toneT_[s], 0.0);
      toneAim_[s] = toneAimN_[s] = 0;
      for (double& v : toneAimW_[s]) v = 0;
      for (double& v : toneLoudW_[s]) v = 0;
      for (double& v : toneReg_[s]) v = 0;
      toneRel_[s] = r;
      toneLast_[s] = -1, toneOff_[s] = 0;
      continue;
    }
    toneT_[s] += bdt;
    if (toneT_[s] < 0) {
      toneRel_[s] = r;
      continue;
    }
    double* g = toneReg_[s];
    if (inStop) {  // (its periods counted as periods, as tunePure's: a second slip within one is not another)
      const double hz = b.tunedHz(s);
      for (unsigned k = toneRel_[s]; k != r; ++k) {
        const double t = toneT_[s], m = toneLast_[s] < 0 ? 0.0 : std::round((t - toneLast_[s]) * hz);
        if (toneLast_[s] >= 0 && m < 1) continue;
        if (toneLast_[s] >= 0) toneOff_[s] = std::max(toneOff_[s], m > 1 ? 1.0 : std::fabs((t - toneLast_[s]) * hz - 1));
        toneIdx_[s] = toneLast_[s] < 0 ? 0.0 : toneIdx_[s] + m, toneLast_[s] = t;
        g[0] += 1, g[1] += t, g[2] += toneIdx_[s], g[3] += t * t, g[4] += t * toneIdx_[s];
      }
    } else {
      for (unsigned k = toneRel_[s]; k != r; ++k) g[0] += 1, g[1] += toneT_[s], g[2] += g[0] - 1, g[3] += toneT_[s] * toneT_[s], g[4] += toneT_[s] * (g[0] - 1);
    }
    toneRel_[s] = r;
    toneAim_[s] += aimCents_[s], toneAimN_[s] += 1;
    {
      double* a = toneAimW_[s];
      const double t = toneT_[s];
      a[0] += aimCents_[s] * t, a[1] += aimCents_[s] * t * t, a[2] += t, a[3] += t * t;
      if (loudOn) {  // (the loudness heard with the aim that made it, both eased alike: render)
        const double L = std::pow(std::max(0.0, loudPow_), kLoudExp), u = aimEased_[s];
        double* q = toneLoudW_[s];
        q[0] += L * u * t, q[1] += L * u * t * t, q[2] += L * t, q[3] += L * t * t, q[4] += u * t, q[5] += u * t * t;
      }
    }
    if (toneT_[s] < kWin) continue;
    const double den = g[0] * g[3] - g[1] * g[1];
    // (a double stop's string that lost its one slip a period within the window is not heard: pressed at ff, the cello's
    // A#2 under D2 read 122.7 Hz for its 117, the violin's F4 over A3 341 Hz for its 351, and the finger went after them.
    // PJ_DS_INTONE_REG: the farthest a release may come from its period, in periods)
    static const double kReg = knob("PJ_DS_INTONE_REG", 0.2);
    const bool steady = !inStop || toneOff_[s] <= kReg;
    const double f = steady && g[0] >= 8 && den > 0 ? (g[0] * g[4] - g[1] * g[2]) / den : 0;
    const BassSpec& sp = b.spec();
    const int semis = key_[s] - open_[s];
    // (without the offset stopLength places it by to ring with the open strings: a held note is rolled back to the scale,
    // as heard and approved; with it the viola's D3 sat 4 c flatter: lens review T137509cb, 2026-12-20)
    const double et = semis + sp.openFlat[s] + (keyCents(sp.open[s] + semis) - keyCents(sp.open[s])) / 100;
    // (what the hand meant, as the ear hears it: the line through the releases weighs the time t of the window T as
    // t (T - t), most in its middle; a plain mean of the hand's aim against that read a wide vibrato's part-periods as
    // a mistuning, up to 14 c on the cello's E5 (+-40 c of vibrato, the aim's window mean 655 .. 663 Hz): the finger
    // rolled 12 c flat by it at the note's end and the ring kept it. PJ_BOW_PITCH_EAR_MATCH (1; 0: the plain mean)
    static const bool kMatch = knob("PJ_BOW_PITCH_EAR_MATCH", 1) > 0;
    const double* aw = toneAimW_[s];
    const double T = toneT_[s], wsum = T * aw[2] - aw[3];
    const double aimC = kMatch && wsum > 1e-9 ? (T * aw[0] - aw[1]) / wsum : toneAim_[s] / std::max(1.0, toneAimN_[s]);
    const double aim = sp.strings[s].f0 * std::exp2(et / 12 + (aimC + dsRing_[s]) / 1200);
    const double dev = f > 0 ? 1200 * std::log2(f / aim) - tone_[s] - feel_[s] : 1e9;  // (what the finger's own placing gives)
    // (past the old trust, 30 c, a step at most as large as it allowed: a loud note's first window can read its
    // attack, the cello's D2 at v110 +41.5 c where it then sat +24 c over the finger; with a full step it was rolled
    // 10 c past)
    // (PJ_BOW_PITCH_EAR_LOUD: the pitch as the player hears the instrument, the vibrato's swing weighed by the sound's
    // loudness, not the string's middle: where a body resonance makes one side of the swing louder, the tone is heard
    // pulled to that side, and the finger centres what is heard (lead: the loudness-weighted mean of the eased aim
    // against its plain mean over the same window, the same t (T - t); at most 10 c))
    double lead = 0;
    if (loudOn) {
      const double* q = toneLoudW_[s];
      const double lw = T * q[2] - q[3];
      if (lw > 1e-12 && wsum > 1e-9) lead = std::clamp(kLoud * ((T * q[0] - q[1]) / lw - (T * q[4] - q[5]) / wsum), -10.0, 10.0);
    }
    if (std::fabs(dev + tone_[s]) < reach) {
      const double err = dev + lead + toneTo_[s], most = tonePractised_[s] ? 10.0 : 30.0, step = reach > 30 ? std::clamp(err, -most, most) : err;
      toneTo_[s] = std::clamp(toneTo_[s] - (tonePractised_[s] ? kPractisedGain : kGain) * step, 5.0 - reach, reach - 5.0);
    }
    static const bool kLog = knob("PJ_BOW_PITCH_EAR_LOG", 0) > 0;
    if (kLog) {
      const std::string w = who();
      if (f <= 0) std::fprintf(stderr, "intone: %s string %d key %d: %.0f releases heard, too few or unsteady (%.2f), finger stays at %+.1f c\n", w.c_str(), s, key_[s], g[0], toneOff_[s], toneTo_[s]);
      else
        std::fprintf(stderr, "intone: %s string %d key %d heard %.2f Hz (%.0f releases) aim %.2f Hz (%+.1f c, loudness %+.2f c), %s %+.1f c\n", w.c_str(), s, key_[s], f, g[0],
                     aim, dev + tone_[s], lead, std::fabs(dev + tone_[s]) < reach ? "finger to" : "not trusted, finger stays at", toneTo_[s]);
    }
    toneT_[s] = 0;
    toneLast_[s] = -1, toneOff_[s] = 0;
    toneAim_[s] = toneAimN_[s] = 0;
    for (double& v : toneAimW_[s]) v = 0;
    for (double& v : toneLoudW_[s]) v = 0;
    for (double& v : toneReg_[s]) v = 0;
  }
}

// A double stop tuned as a player feels it: by its beating (PJ_DS_FEEL, 1; 0: as before). Where the two notes meet in a
// whole-number ratio m : n their overtones beat when a little off, in the bridge, under the fingers and in the sound, and the
// player rolls the fingers till the beating stops (the owner, 2026-12-29: "a cellist would do it based on how the double stop
// feels, based on its resulting 'beating'"; "there could be less beating on the cello double stops even if it means that it is
// further away from 12-tet"). The beat's rate is how fast the lower's m-th overtone turns against the upper's n-th. A bowed
// string's overtones turn together (its motion repeats), so each string's turning is heard from all its first PJ_DS_FEEL_PARTIALS
// (10), weighed by their strength and number, not from the meeting one alone: that can be next to silent (the 8th of a minor sixth,
// 8 : 5, by the bow's own place on the string: D2 + Bb2 stayed 5 .. 8 c narrow, its beating not felt). Each overtone alone
// through two poles, its turning over PJ_DS_FEEL_TAU (0.12 s, a leaky sum); what the upper is off, in cents, moves the fingers
// against it at a rate of 1 / PJ_DS_FEEL_ROLL (0.2 s), half each (all of it the one that is stopped if the other is open), within
// PJ_DS_FEEL_MOST (30 c). Continuous: no steps. Each string's own ear (intone) leaves this part of the finger's place alone.
void BowPlayer::feelBeats(double bdt) {
  static const bool kOn = knob("PJ_DS_FEEL", 1) > 0;
  static const double kTau = std::max(0.02, knob("PJ_DS_FEEL_TAU", 0.12)), kRoll = std::max(0.05, knob("PJ_DS_FEEL_ROLL", 0.2)),
                      kMost = knob("PJ_DS_FEEL_MOST", 30), kFrom = knob("PJ_DS_FEEL_FROM", 0.12), kPole = 0.012;
  static const int kPartials = std::clamp(int(knob("PJ_DS_FEEL_PARTIALS", 10)), 1, kFeelN);
  static const bool kLog = knob("PJ_DS_FEEL_LOG", 0) > 0;
  const Bass& b = m_.bass();
  int str[2] = {-1, -1}, n = 0;
  if (kOn && dsMode_ > 0 && tunesJust() && !tunedToMaqam() && tunesByBeats(b.spec()) && dsM_ > 0)
    for (int s = 0; s < 4; ++s)
      if (ds_[s] && on_[s] && key_[s] >= 0 && !harm_[s]) {
        if (n < 2) str[n] = s;
        ++n;
      }
  for (int s = 0; s < 4; ++s)  // (let go: the next note's finger is placed anew)
    if (!on_[s]) feel_[s] = 0;
  if (n != 2) {
    feelLo_ = feelHi_ = -1, feelOff_ = -1;
    return;
  }
  const int lo = key_[str[0]] <= key_[str[1]] ? str[0] : str[1], hi = lo == str[0] ? str[1] : str[0];
  if (key_[lo] != dsPairLo_ || key_[hi] != dsPairHi_) return;
  const bool fresh = feelLo_ != key_[lo] || feelHi_ != key_[hi];
  if (fresh) {
    feelLo_ = key_[lo], feelHi_ = key_[hi], feelT_ = 0, feelOff_ = -1;
    for (auto& u : feelEar_)
      for (auto& e : u) e = FeltPartial{};
    feelAt_[0] = feelAt_[1] = 0;
  }
  feelT_ += bdt;
  const double keep = std::exp(-bdt / kTau), k = 1 - std::exp(-bdt / kPole), perHz = 1200 / std::log(2.0);
  double cents[2];  // (each string against its key's tempered pitch: only the zero they are counted from)
  for (int u = 0; u < 2; ++u) {
    float re[2 * kFeelN], im[2 * kFeelN], w[2 * kFeelN];
    b.modes(u ? hi : lo, kFeelN, re, im, w);
    const double f0 = 440 * std::exp2((key_[u ? hi : lo] - 69) / 12.0);
    feelAt_[u] += f0 * bdt;
    feelAt_[u] -= std::floor(feelAt_[u]);
    double num = 0, den = 0;
    for (int h = 1; h <= kPartials; ++h) {
      FeltPartial& e = feelEar_[u][h - 1];
      const double cr = std::cos(2 * M_PI * h * feelAt_[u]), ci = std::sin(2 * M_PI * h * feelAt_[u]);
      for (int d = 0; d < 2; ++d) {  // (both ways the string swings; its phasor turned back by the key's own rate, two poles, 13 Hz)
        const double x = re[d * kFeelN + h - 1], y = im[d * kFeelN + h - 1], wasR = e.z[d][2], wasI = e.z[d][3];
        e.z[d][0] += k * (x * cr - y * ci - e.z[d][0]), e.z[d][1] += k * (x * ci + y * cr - e.z[d][1]);
        e.z[d][2] += k * (e.z[d][0] - e.z[d][2]), e.z[d][3] += k * (e.z[d][1] - e.z[d][3]);
        e.re += e.z[d][2] * wasR + e.z[d][3] * wasI, e.im += e.z[d][3] * wasR - e.z[d][2] * wasI;
      }
      e.re *= keep, e.im *= keep;
      const double wt = std::hypot(e.re, e.im) * h * h;  // (an overtone's turning tells the pitch h times as finely)
      if (wt > 0) num -= wt * std::atan2(e.im, e.re) / (2 * M_PI * bdt * h * f0), den += wt;  // (the phasors turn backwards)
    }
    if (den <= 0) return;
    cents[u] = perHz * num / den;
  }
  if (feelT_ < kFrom) return;
  const double off = std::clamp(cents[1] - cents[0] + 100.0 * (key_[hi] - key_[lo]) - 1200 * std::log2(double(dsM_) / dsN_), -30.0, 30.0);  // (the upper sharp of the ratio)
  feelOff_ = std::fabs(off);
  const bool stopLo = key_[lo] > open_[lo], stopHi = key_[hi] > open_[hi];
  const double step = off * bdt / kRoll, share = stopLo && stopHi ? 0.5 : 1.0;
  if (stopLo) feel_[lo] = std::clamp(feel_[lo] + share * step, -kMost, kMost);
  if (stopHi) feel_[hi] = std::clamp(feel_[hi] - share * step, -kMost, kMost);
  if (kLog && int(feelT_ * 10) != int((feelT_ - bdt) * 10))
    std::fprintf(stderr, "feel: %.1f s keys %d %d ratio %d:%d upper %+.1f c off, fingers %+.1f %+.1f c\n", feelT_, key_[lo], key_[hi], dsM_, dsN_, off, feel_[lo], feel_[hi]);
}

// A double stop's vibrato (PJ_DS_VIB, 1; 0: as on single notes): less than a single note's, by the interval, and only once the
// chord has locked (the owner's text, 2026-12-29: "tune the double stop completely senza vibrato first until the two notes lock
// together ... then add just enough narrow, relaxed vibrato ... stopping the moment the ring disappears"). Of a single note's width:
//   - fourths, fifths, octaves, unisons PJ_DS_VIB_PERFECT (0.12): next to none, their beating is the easiest heard;
//   - thirds and sixths PJ_DS_VIB_THIRD (0.45): they carry the song;
//   - seconds, sevenths, tritones PJ_DS_VIB_DISSONANT (0.25), and slower (x 0.85);
//   - past an octave (tenths) x 0.7: the hand is stretched;
//   - beside an open string x 0.5: it stands still, so the finger's rocking is heard against it;
//   - the lower note held on under a moving upper one, x 0.5: the anchor steadier than the song.
// The two fingers rock with one hand and as wide in cents, so the ratio between them stays pure while they move (each string's
// own width by its length, vibLenK, had them rock past each other). The chord's calm, from what feelBeats hears (PJ_DS_VIB_CALM,
// 8 c off: half), lets the vibrato in and takes it out again; a dissonance, with no beating to go by, by its time alone. All
// through a leaky integrator (0.15 s): no steps. The mod wheel's own vibrato is left as it is asked for. The cello.
void BowPlayer::dsVibrato(double bdt) {
  static const bool kOn = knob("PJ_DS_VIB", 1) > 0;
  static const double kPerfect = knob("PJ_DS_VIB_PERFECT", 0.12), kThird = knob("PJ_DS_VIB_THIRD", 0.45), kDiss = knob("PJ_DS_VIB_DISSONANT", 0.25),
                      kCalm = std::max(0.5, knob("PJ_DS_VIB_CALM", 8)), kFrom = knob("PJ_DS_VIB_FROM", 0.3);
  const Bass& b = m_.bass();
  if (!kOn || !tunesByBeats(b.spec())) return;
  int str[2] = {-1, -1}, n = 0;
  if (dsMode_ > 0)
    for (int s = 0; s < 4; ++s)
      if (ds_[s] && on_[s] && key_[s] >= 0) {
        if (n < 2) str[n] = s;
        ++n;
      }
  const double k = 1 - std::exp(-bdt / 0.15);
  double want[4] = {1, 1, 1, 1}, rate = 1;
  if (n == 2) {
    const int lo = key_[str[0]] <= key_[str[1]] ? str[0] : str[1], hi = lo == str[0] ? str[1] : str[0];
    if (dsVibLo_ != key_[lo] || dsVibHi_ != key_[hi]) dsVibLo_ = key_[lo], dsVibHi_ = key_[hi], dsVibT_ = 0, dsCalm_ = 0;
    dsVibT_ += bdt;
    const int iv = key_[hi] - key_[lo], c = iv % 12;
    const bool perfect = c == 0 || c == 5 || c == 7, third = c == 3 || c == 4 || c == 8 || c == 9;
    double w = perfect ? kPerfect : third ? kThird : kDiss;
    rate = perfect || third ? 1.0 : 0.85;
    if (iv > 12) w *= 0.7;
    if (key_[lo] == open_[lo] || key_[hi] == open_[hi]) w *= 0.5;
    const double q = std::max(0.0, feelOff_) / kCalm;
    const double calm = dsVibT_ < kFrom ? 0.0 : 1 / (1 + q * q * q * q);
    dsCalm_ += (1 - std::exp(-bdt / 0.25)) * (calm - dsCalm_);
    const double kl = vibLenK(b, lo), kh = vibLenK(b, hi), mean = std::sqrt(kl * kh);
    want[lo] = w * dsCalm_ * mean / kl * (keyAge(lo) - keyAge(hi) > 0.1 ? 0.5 : 1.0);
    want[hi] = w * dsCalm_ * mean / kh;
  } else {
    dsVibLo_ = dsVibHi_ = -1;
  }
  dsVibRate_ += k * (rate - dsVibRate_);
  for (int s = 0; s < 4; ++s) {
    if (!on_[s] && offT_[s] < 1) continue;  // (ringing on after the bow: as it was)
    dsVib_[s] += k * (want[s] - dsVib_[s]);
  }
}

// The bow holds two strings, not more: three or four strings sound together a moment (a chord's
// notes struck at once, pressed through), then it rolls onto the top two and the lower ones ring on
// under the hand (PJ_DS_HOLD s, 0.09). (The director's broken chords leave the lower notes before
// that: planBowedChords.)
void BowPlayer::breakChord() {
  static const double kHold = knob("PJ_DS_HOLD", 0.09);
  if (dsSince_ < kHold) return;
  // (a bridge as flat as the kontra's (its crown 0.035 rad a string, a violin's 0.26): one bow holds three strings for the
  // whole stroke, the village band's full offbeat triad; four are broken as elsewhere. PJ_KONTRA_HOLD3 0: two, as before)
  static const bool kHold3 = knob("PJ_KONTRA_HOLD3", 1) > 0;
  const bool flat = kHold3 && m_.bass().spec().crown < 0.08;
  for (;;) {
    int n = 0, low = -1;
    for (int s = 0; s < 4; ++s)
      if (ds_[s] && on_[s]) {
        ++n;
        if (low < 0 || key_[s] < key_[low]) low = s;
      }
    if (n <= (flat && n == 3 ? 3 : 2)) return;
    lift(low);
  }
}

// The director's join (planNext): the key sounds with the strings sounding, in the same stroke: on
// its planned string, or where place() puts it, or else on a free string next to the sounding ones
// that the hand reaches with them. False: no such string (the key is then played as before: a slur).
bool BowPlayer::joinKey(int midi, int velocity, int planS) {
  int s, stopNote, harmonic;
  place(s, midi, stopNote, harmonic);
  if (planOk(planS, midi)) { s = planS; stopNote = midi; harmonic = 0; }
  if (on_[s] && key_[s] >= 0 && key_[s] != midi) {
    s = -1;
    double best = 1e9;
    for (int k = 0; k < 4; ++k) {
      if ((on_[k] && key_[k] >= 0) || midi < open_[k] || midi > top_) continue;
      int keys[4], str[4], n = 0;
      bool next = false;
      for (int t = 0; t < 4; ++t)
        if (on_[t] && key_[t] >= 0 && !harm_[t]) {
          keys[n] = key_[t];
          str[n++] = t;
          next |= std::abs(t - k) == 1;
        }
      if (!next || n >= 4) continue;
      keys[n] = midi;
      str[n++] = k;
      const double span = chordSpan(stop_, keys, str, n);
      if (span <= stop_.reach && span < best) { best = span; s = k; }
    }
    if (s < 0) return false;
    stopNote = midi;
    harmonic = 0;
  }
  if (on_[s]) m_.bass().damp(s, 60);
  start(s, midi, stopNote, harmonic, velocity, false);
  for (int t = 0; t < 4; ++t)
    if (on_[t] && key_[t] >= 0) joinStop(t);
  return true;
}

// (PJ_BOW_PLAN read once: each stroke's way, 1 down, -1 up, and its place on the hair, a share from the frog, -1 going on;
// a word it cannot read is said and left out)
static std::vector<std::pair<int, double>> askedBowPlan() {
  std::vector<std::pair<int, double>> plan;
  const char* asked = std::getenv("PJ_BOW_PLAN");
  const std::string p(asked ? asked : "");
  for (size_t i = 0; (i = p.find_first_not_of(" ,", i)) != std::string::npos;) {
    const size_t e = std::min(p.find_first_of(" ,", i), p.size());
    const std::string tok = p.substr(i, e - i);
    i = e;
    bool good = tok[0] == 'd' || tok[0] == 'u';
    double at = -1;
    if (good && tok.size() > 1 && tok != "d-" && tok != "u-") {
      char* end = nullptr;
      at = std::strtod(tok.c_str() + 1, &end);
      good = *end == 0 && at >= 0 && at <= 1;  // (nan: neither)
    }
    if (good) plan.push_back({tok[0] == 'd' ? 1 : -1, at});
    else std::fprintf(stderr, "PJ_BOW_PLAN: \"%s\" is no stroke (d or u, then - or a share 0 .. 1 of the hair): left out\n", tok.c_str());
  }
  return plan;
}

void BowPlayer::strike(int midi, int velocity) {
  static const double glideVel = knob("PJ_GLIDEVEL", 45), dvGlide = knob("PJ_DVGLIDE", 30);
  Bass& b = m_.bass();
  // (PJ_NOTE_SEEDS: each stroke's noise and draws by its own time, so one note's change leaves the next notes as they
  // were: a velocity 1 off on one violin note re-rolled the section to the piece's end, 3 dB rms in semitone bands,
  // through any rest (nuotintaja, 2026-12-11). 0: the streams run on, as before)
  static const bool kNoteSeeds = knob("PJ_NOTE_SEEDS", 0) > 0;
  if (kNoteSeeds) {
    const unsigned t = unsigned(std::lround(clockS_ * 100)) & 0xffff, v = noteVoice_ & 0xffff;
    b.noteSeed(t);
    graceRng_.reseed(streamSeed(Stream::kBowNoteDraws, v, t, 0));
    dsRng_.reseed(streamSeed(Stream::kBowNoteDraws, v, t, 1));
    if (seated_) seatRng_.reseed(streamSeed(Stream::kBowNoteDraws, v, t, 2));
    m_.noteSeed(v, t);
    rng_.reseed(streamSeed(Stream::kBowNoteDraws, v, t, 4));
  }
  down_[midi] = true;
  order_[midi] = ++clock_;
  endIn_ = cued_ && cue_.v[kCueNoteLen] > 0 ? double(cue_.v[kCueNoteLen]) : -1e9, endAimed_ = false;  // (PJ_RELEASE_VIBTIME)
  // (the director's plan for this key, -play: its string, its joining the strings sounding)
  const int planS = dsMode_ > 0 ? nextString_ : -1;
  bool join = dsMode_ > 0 && nextJoin_;
  int sulS = -1;  // (one string for the phrase, sulNext: the string, the slide into the key)
  float sulSlide = 0;
  const bool sul = takeSul(midi, sulS, sulSlide);
  askedStroke_ = 0, askedEnergy_ = 0;
  for (Asked& q : asked_)
    if (q.key == midi && q.age < 0.6) {
      static const double kAsk = std::clamp(knob("PJ_BOW_ASKED", 1), 0.0, 1.5);  // (how much of it is done; 0: none)
      askedStroke_ = kAsk > 0 ? std::clamp(q.stroke, 0, int(std::size(kBowStrokes)) - 1) : 0, askedEnergy_ = kAsk * q.energy, askedDepth_ = q.depth;
      q = Asked{};
      break;
    }
  sulPendKey_ = sul ? midi : -1, sulPend_ = sul ? sulS : -1;
  {
    static const bool kLog = knob("PJ_BOW_LOG", 0) > 0;  // (tests)
    if (kLog && sul)
      say(stderr, "sul key %d on string %d, slide %.3f s%s\n", midi, sulS, double(sulSlide), planOk(sulS, midi) ? "" : " (not to be had: out of its reach or busy with another key)");
  }
  nextString_ = -1;
  nextJoin_ = false;
  int sounding = 0;
  for (int s = 0; s < 4; ++s) sounding += on_[s] && key_[s] >= 0;
  const double ioi = lastOn_;  // (s since the last key: spiccato)
  const double restBefore = sinceAny_;
  // (the keys before: a fast alternation of two, the fingered tremolo's and the bariolage's)
  const int h0 = hist_[0], h1 = hist_[1];
  hist_[1] = h0, hist_[0] = midi;
  lastIoi_ = ioi;
  for (int k = 0; k < 4; ++k) keptClash(k, midi);  // (the finger kept down lifts as the harmony moves a step from its note)
  const bool alt = h0 >= 0 && h1 == midi && h0 != midi;
  // Fingered tremolo (PJ_BOW_FTREM): two notes a third or less apart alternating fast (within 0.1 s) on one string
  // are played in one bow, the fingers alone changing them (each coming down a hammer, lifting a small pluck), also
  // where the keys do not overlap: the bow not taken off between them.
  static const bool kFTrem = knob("PJ_BOW_FTREM", 1) > 0;
  const bool ftrem = kFTrem && asks(7) && alt && ioi < 0.1 && std::abs(midi - h0) <= 4;
  if (ftrem && sounding == 0 && sinceOff_ < 0.05 && lastString_ >= 0 && b.bowing(lastString_) && !harm_[lastString_]) {
    on_[lastString_] = true, key_[lastString_] = h0;
    sounding = 1;
    lastOn_ = 1;  // (not a chord)
  }
  const bool chord = sounding > 0 && lastOn_ < 0.06;
  lastOn_ = 0;
  // (PJ_BOW_SLURS=0, for listening: no slur at all, each key a new stroke, the note before let go as the bow turns;
  // chords and double stops as before)
  static const bool kSlurs = knob("PJ_BOW_SLURS", 1) > 0;
  if (!kSlurs && sounding > 0 && !chord) {
    for (int k = 0; k < 4; ++k)
      if (on_[k] && key_[k] >= 0) lift(k);
    sounding = 0;
    join = false;
  }
  // Bariolage (PJ_BOW_BARIOLAGE): a fast alternation (within 0.15 s) of two notes three semitones or more apart, one of
  // them an open string's: that one on its open string (ringing on, undamped, while the bow rocks back to the other
  // string), the other stopped on the string beside it. (bario: the string the alternation's other note is on)
  static const bool kBario = knob("PJ_BOW_BARIOLAGE", 1) > 0;
  const bool bario = kBario && asks(8) && alt && ioi < 0.15 && std::abs(midi - h0) >= 3 &&
                     (std::find(open_, open_ + 4, midi) != open_ + 4 || std::find(open_, open_ + 4, h0) != open_ + 4);
  // An open string's pedal (PJ_BOW_PEDAL; the owner's paste of 2026-12-10 on the Prelude's bariolage, its bars 31-38:
  // "a rising chromatic melody alternates with an open A3 string"): an open string's key on every other note, the
  // notes between moving, three times running (within 0.3 s each: the slower 16ths the 0.15 s bariolage misses). The
  // pedal on its open string, ringing on; the notes between stopped on the string below (up to an octave: the hand in
  // the fourth position, the Prelude's B3 C4 D4 on the D string), else above (a fifth), the pedal's own key too (the
  // unison: stopped A3 to open A3, the same pitch in two colours).
  static const bool kPedal = knob("PJ_BOW_PEDAL", 1) > 0;
  bool pedalHere = false;
  // (a note between, where it goes: above the pedal on the string above (from its open note up an octave), else on
  // the string below (up to 13 semitones: the hand in the sixth position; the Prelude's bar 37, F3 to Ab3 on the G string
  // across the open D), below it on the string below; else on the pedal's own string a finger lifting, up to a fifth.
  // None of these (the Prelude's bar 40, G4 over A3: the A3 stopped, the G4 on the A string) ends the pedal.)
  auto beside = [&](int key, int pk) {
    int k = 0;
    while (k < 4 && open_[k] != pk) ++k;
    if (k == 4) return -1;
    if (key > pk && k < 3 && key - open_[k + 1] >= 0 && key - open_[k + 1] <= 12) return k + 1;
    if (k > 0 && key - open_[k - 1] >= 0 && key - open_[k - 1] <= 13) return k - 1;
    if (key > pk && key - pk <= 7) return k;
    return -1;
  };
  if (kPedal && !chord) {
    bool openKey = false;
    for (int k = 0; k < 4; ++k) openKey |= open_[k] == midi;
    if (pedalKey_ >= 0 && ioi < 0.3 && lastPedal_ && beside(midi, pedalKey_) < 0) pedalN_ = -1000;  // (no pedal here)
    if (pedalKey_ >= 0 && ioi < 0.3 && !lastPedal_ && midi == pedalKey_ && beside(h0, pedalKey_) < 0) pedalN_ = -1000;
    if (pedalKey_ >= 0 && ioi < 0.3 && !lastPedal_ && midi == pedalKey_) pedalHere = true, ++pedalN_;
    else if (pedalKey_ >= 0 && ioi < 0.3 && lastPedal_) pedalHere = false;
    else if (openKey && midi == h1 && midi != h0 && ioi < 0.3) pedalKey_ = midi, pedalN_ = 2, pedalHere = true;
    else pedalKey_ = -1, pedalN_ = 0;
    lastPedal_ = pedalHere;
  }
  const bool pedal = kPedal && asks(8) && pedalKey_ >= 0 && pedalN_ >= 3;
  auto barioPlace = [&](int& s0, int& stop0, int& harm0) {
    if (pedal && !harm0) {
      int k = 0;
      while (k < 4 && open_[k] != pedalKey_) ++k;
      if (k == 4) return false;
      static const bool kPLog = knob("PJ_PEDAL_LOG", 0) > 0;
      if (kPLog) std::fprintf(stderr, "pedal %d key %d %s\n", pedalKey_, midi, pedalHere ? "open" : "beside");
      if (pedalHere) { s0 = k, stop0 = midi; return true; }
      const int n = beside(midi, pedalKey_);
      if (n < 0 || n == k || (key_[n] >= 0 && key_[n] != midi)) return false;
      s0 = n, stop0 = midi;
      return true;
    }
    if (!bario || harm0) return false;
    for (int k = 0; k < 4; ++k)
      if (open_[k] == midi) { s0 = k, stop0 = midi; return true; }
    for (int k = 0; k < 4; ++k)
      if (open_[k] == h0) {  // (the other is the open one: this one beside it)
        const int n = midi > h0 ? k + 1 : k - 1;
        if (n >= 0 && n < 4 && midi - open_[n] > 0 && midi - open_[n] <= 7) { s0 = n, stop0 = midi; return true; }
      }
    return false;
  };
  // A Viotti's accent (PJ_BOW_VIOTTI): a note in a slur much harder than the one before (15 velocity or more, or the
  // director's accent): an impulse inside the stroke, the bow kicked faster and pressed, let go at once.
  static const bool kStrokeLog = knob("PJ_STROKE_LOG", 0) > 0;  // (tests: the stroke each key got)
  auto slog = [&](const char* what) { if (kStrokeLog) say(stderr, "stroke %d v%d level %.2f accent %+.2f: %s\n", midi, velocity, cued_ ? cue_.v[kCueLevel] : -1.0f, cued_ ? cue_.v[kCueAccent] : 0.0f, what); };
  // (a ricochet's rebound inside a slur: the director's fast-run group, its second or third note: PJ_BOW_RICOCHET)
  static const bool kRicoS = knob("PJ_BOW_RICOCHET", 1) > 0;
  auto rebound = [&](int st) {
    if (!kRicoS || !cued_ || ioi >= 0.11 || !asks(4)) return;
    const int g = int(std::lround(cue_.v[kCueTongue]));
    if (g != 2 && g != 4 && g != 5) return;
    static const double kRPeak = knob("PJ_SPICCATO_PEAK", 1.5);
    const double fb = b.bounceHz(st);
    b.bounce(st, kRPeak * std::pow(0.8, g == 5 ? 2 : 1), std::min(0.5 / fb, 0.6 * ioi), 0.0);
    shape_[st] = 0;
    if (kStrokeLog) say(stderr, "stroke %d v%d: ricochet rebound\n", midi, velocity);
  };
  static const bool kViotti = knob("PJ_BOW_VIOTTI", 1) > 0;
  const bool viotti = kViotti && asks(3) && !ftrem && (velocity >= lastVel_ + 15 || (cued_ && cue_.v[kCueAccent] >= 0.6));
  // (the stroke's length planned, x the note's sounding length, its holds and stretches in it: below)
  bowLeft_ = cued_ && cue_.v[kCueBowLeft] > 0 && cue_.v[kCueOwnLen] > 0 ? double(cue_.v[kCueBowLeft]) * cue_.v[kCueOwnLen] : -1;
  bool shaken = false;
  // (an open string's note bent or shaken: stopped instead, place. Shaken: the director's vibrato,
  // a vibrato note's depth, on a note long enough for it to bloom, where its length is known; or
  // the file's mod wheel. Bent: the wheel off its middle at the key, or the file's bend read ahead.)
  {
    // (PJ_BOW_STOPOPEN: 0 as before 2026-12-04, open strings as the hand finds them; 1 the bent notes
    // only; 2 the shaken ones too)
    static const int kStopOpen = int(knob("PJ_BOW_STOPOPEN", 2));
    const double len = cued_ && cue_.v[kCueOwnLen] > 0 ? double(cue_.v[kCueOwnLen]) : 1e9;
    shaken = (cued_ && vibNatural() > 0 && vibScale_ >= 0.4 && len >= vibDelay_ + 0.3) || wheelVib() > 0.005;
    avoidOpen_ = (kStopOpen >= 1 && (bentNext_ || std::fabs(roll_) > 0.005)) || (kStopOpen >= 2 && shaken);
    for (int k = 0; k < 4; ++k) keptJudge(k, midi, shaken);
    bentNext_ = false;
  }
  int s, stopNote, harmonic;
  static const bool kJoinLog = knob("PJ_JOIN_LOG", 0) > 0;  // (tests: how each key was joined)
  auto jlog = [&](const char* what, bool practised = false) {  // (practised: the slur's gesture played, its numbers shown)
    if (!kJoinLog) return;
    char g[64] = " no gesture";
    if (practised) std::snprintf(g, sizeof g, " fingers %.2f setT %.3f", double(gesture_.fingers), double(gesture_.setT));
    say(stderr, "join %s key %d string %d ioi %.3f plan %+d legato %d%s\n", what, midi, lastString_, ioi, cued_ ? int(std::lround(cue_.v[kCueBow])) : 9,
        cued_ ? int(cue_.v[kCueLegato]) : -1, g);
  };
  sinceSlur_ = 1e9;  // (the last slur's gesture was that change's: only slurWay sets a new one going)
  if (sounding > 0 && join && joinKey(midi, velocity, planS)) { jlog("planned"); return; }
  if (askedStroke_ == kPortato && !chord && lastString_ >= 0 && on_[lastString_] && key_[lastString_] == midi) {  // (the key said again in the bow that is going: eased, leaned on anew)
    sincePulse_ = 0, pulseDepth_ = askedDepth_;
    vel_[lastString_] = velocity, rideV0_[lastString_] = ridePlayed(), body_[lastString_] = curBody_ > 0 ? curBody_ : velocity, bodyT_[lastString_] = 0;
    jlog("portato");
    return;
  }
  if (sounding > 0 && !chord) {
    if (cued_ && std::lround(cue_.v[kCueJoin]) == 2) sincePulse_ = 0, pulseDepth_ = 0;  // (portato: src/joins.h)
    // Legato: the same stroke goes on; the note last begun moves.
    int from = lastString_ >= 0 && on_[lastString_] && key_[lastString_] >= 0 ? lastString_ : -1;
    for (int k = 0; k < 4 && from < 0; ++k)
      if (on_[k] && key_[k] >= 0) from = k;
    const int old = key_[from];
    const bool wasHarm = harm_[from];
    key_[from] = -1;
    place(s, midi, stopNote, harmonic);
    if (sul && planOk(sulS, midi)) s = sulS, stopNote = midi, harmonic = 0;
    const bool rings = barioPlace(s, stopNote, harmonic) && s != from;
    if (s == from && !harmonic && !wasHarm) {
      // The left hand alone: a finger down or up, a shift for a wider step;
      // the glide gesture (a soft key under a held one): a slow slide.
      const int semis = stopNote - open_[s], step = std::abs(midi - old);
      // (the key's own velocities, before the file's ride: a slur's diminuendo in CC 11 is no gesture of the hand's)
      const double struck = velocity / ridePlayed(), before = lastVel_ / std::max(0.05, rideV0_[from]);
      const bool slide = struck <= glideVel && struck - before <= -dvGlide;
      const bool way = !slide && slurWay(old, midi, velocity, sinceAny_);
      crossed_ = false;
      const bool sulSlid = sul && sulSlide > 0 && !slide;  // (the plan's expressive slide: its own time)
      b.setLength(s, stopLength(b, s, semis),
                  sulSlid ? double(sulSlide)
                  : slide ? 0.07 + 0.022 * step : (step <= 4 ? 0.018 : 0.03 + 0.004 * step) / (way ? std::max(0.2f, gesture_.fingers) : 1));
      if (sulSlid) {
        slideS_ = s, slideT_ = 0, slideDur_ = sulSlide;
        // (a slide in the old bow: the bow turns as the finger arrives, unless the plan slurs the two)
        turnAfterSlide_ = !(cued_ && std::lround(cue_.v[kCueJoin]) == 1);
      }
      key_[s] = fingerKey_[s] = midi;
      lastString_ = s;  // (the gesture's string, and the next slur's)
      slurT_[s] = 0;
      sfzBite_ = -1;  // (a sforzando on a slurred key: no stroke to bite, nor the next one's)
      sulKey_[s] = sul && s == sulS ? midi : -1;
      since_[s] = std::min(since_[s], 0.25);  // (the vibrato eases back in)
      if (!slide) vel_[s] = velocity, rideV0_[s] = ridePlayed(), body_[s] = curBody_ > 0 ? curBody_ : velocity, bodyT_[s] = 0;
      if (ftrem && !slide) {  // (the finger's own sound: down, a hammer at the new stop; up, the old stop plucked lifting)
        const double was = stopLength(b, s, old - open_[s]), now = stopLength(b, s, semis);
        if (midi > old) b.tap(s, 0.00015, 0.004, 0.0, true);
        else b.tap(s, 0.00025, std::max(0.002, now - was), 0.3);
      }
      if (viotti) b.biteNext(s, 1.5, 0, 1.35, 0, 0.006, 0.05), slog("viotti");
      if (ftrem) slog("fingered tremolo");
      rebound(s);
      if (semis > 0) hand_ = semis;
      lastVel_ = velocity;
      note_ = midi;
      sinceAny_ = 0;
      jlog(slide ? "slur-same-glide" : "slur-same", way);
      return;
    }
    if (rings || bario) {  // (bariolage: the bow rocks over, the string left rings on as it is)
      crossed_ = true;
      beginRelease(from, 0.012);
      on_[from] = false;
      b.bow(from, dir_ * speed_[from], 0, dist_[from], 0.012);
      // (kept as any string left: it rings to the next key that clashes with it, a shift, a rest or its time, this key
      // aside: the figure's own two notes are to ring together)
      // (PJ_BOW_BARIO_KEEP 0: on without any limit, as before 2026-12-20)
      static const bool kBarioKeep = knob("PJ_BOW_BARIO_KEEP", 1) > 0;
      if (kBarioKeep && !keep(from)) b.damp(from, std::clamp(0.3 / std::max(0.01, release_), 1.5, 14.0));
      start(s, midi, stopNote, harmonic, velocity, false);
      if (viotti) b.biteNext(s, 1.5, 0, 1.35, 0, 0.006, 0.05), slog("viotti");
      slog("bariolage crossing");
      jlog("bariolage");
      return;
    }
    const bool way = !harmonic && !wasHarm && slurWay(old, midi, velocity, sinceAny_);
    if (way) {
      // (practised: the bow leaves the old string over the gesture's time, both sounding meanwhile)
      crossed_ = true;
      beginRelease(from, std::clamp(double(gesture_.setT), 0.01, 0.3));
      on_[from] = false;
      b.bow(from, dir_ * speed_[from], 0, dist_[from], std::clamp(double(gesture_.setT), 0.01, 0.3));
      if (!keep(from)) b.damp(from, std::clamp(0.3 / std::max(0.01, release_), 1.5, 14.0));
    } else {
      lift(from);  // the bow crosses to another string, moving on
    }
    // (the key that brings the crossing is the string's next one: a step from it, it does not ring on against it)
    // (a slow line's by its own rule; where that lets it stay it waits out its 0.15 s as before: a slurred line sings, the
    // leap's chord ringing on was heard and chosen on detached ones)
    // (PJ_BOW_CROSS_CLASH 0: judged by the key after this one only, as before 2026-12-20)
    static const bool kCrossClash = knob("PJ_BOW_CROSS_CLASH", 1) > 0;
    if (kCrossClash) keptClash(from, midi);
    if (kCrossClash && kept_[from] >= 0 && keptSlow_[from] && (std::abs(midi - kept_[from]) < 3 || shaken)) unkeep(from);
    // (the string left at a slurred crossing, not kept: stopped at 25/s, -54 dB in 0.25 s; PJ_BOW_CROSS_CHOP 0: let go
    // as a lift lets it go, the finger rising (1.5-14/s by the release))
    static const bool kChop = knob("PJ_BOW_CROSS_CHOP", 1) > 0;
    if (kept_[from] < 0 && kChop) m_.bass().damp(from, 25);
    start(s, midi, stopNote, harmonic, velocity, false);
    if (viotti) b.biteNext(s, 1.5, 0, 1.35, 0, 0.006, 0.05), slog("viotti");
    rebound(s);
    jlog("slur-cross", way);
    return;
  }
  if (sounding == 0 || chord) jlog(chord ? "chord" : "new");
  // Kept in the bow's way (not turned, not retaken): a staccato in one bow (PJ_BOW_STACCATO: the planned bowing the same
  // way again within 0.12 s of the last key let go, a short note: the bow stops on the string and pinches anew; and a
  // hooked stroke, a short note after one 1.8 x or more its length, as a dotted rhythm's), and a ricochet's rebound
  // (PJ_BOW_RICOCHET: the director's fast-run group, its second or third note, short and within 0.25 s).
  static const bool kStacc = knob("PJ_BOW_STACCATO", 1) > 0, kRico = knob("PJ_BOW_RICOCHET", 1) > 0;
  const double ownLen = cued_ && cue_.v[kCueOwnLen] > 0 ? double(cue_.v[kCueOwnLen]) : -1;
  const int grp = cued_ ? int(std::lround(cue_.v[kCueTongue])) : 0;
  keepBow_ = rico_ = false;
  if (!chord && sounding == 0 && restBefore < 1.0 && ownLen > 0) {
    const int planned0 = int(std::lround(cue_.v[kCueBow]));
    // (not the planned bowing's same way: where the plan slurs keys that do not overlap, they are a slur, not a staccato
    // (the Prelude's 16ths: 64 hooked); a dotted rhythm's short note after a gap of 20 ms or more)
    (void)planned0;
    if (kRico && asks(4) && (grp == 2 || grp == 4 || grp == 5) && ownLen < 0.16 && ioi < 0.11) rico_ = keepBow_ = true;
    else if (kStacc && asks(2) && ownLen < 0.3 && sinceOff_ >= 0.02 && sinceOff_ < 0.12 && lastOwn_ >= 1.8 * ownLen) keepBow_ = true;
  }
  const bool hookedWas = hooked_;
  hooked_ = (askedStroke_ == kHooked || askedStroke_ == kSlurredStaccato) && !chord && sounding == 0 && sinceOff_ < 0.25;  // (asked for: strokeNext)
  if (hooked_) keepBow_ = true, rico_ = false;
  lastOwn_ = ownLen;
  if (!chord) saveLen_ = cued_ && cue_.v[kCueNoteLen] > 0 ? double(cue_.v[kCueNoteLen]) : ownLen;  // (bow economy: the first key's length)
  if (!chord && !keepBow_) {  // a new stroke: the other way (after a rest: a down-bow)
    const bool rested = sinceAny_ > 1.0;
    // (the bowing planned, src/bowing.h: the way the director's cue says, a section's players all alike; the same way
    // again, not after a rest: a retake, the bow lifted and set at the frog or the tip anew)
    // (after a hooked pair the bow turns, whatever the plan, which counted a stroke for each of the two)
    const int planned = cued_ && !(hookedWas && !rested) ? int(std::lround(cue_.v[kCueBow])) : 0;
    const bool retake = planned != 0 && planned == dir_ && !rested;
    dir_ = planned ? planned : rested ? 1 : -dir_;
    travel_ = 0;
    if (seated_) {  // (one of a section: anywhere in the first 3/4 of its bow, and either way)
      const double x = seatRng_.unit();
      // (staggered: where in its bow each player's stroke begins is its own share of the section's (standPhase), a
      // little loose each stroke, so that on a held note the section's bow changes fall evenly apart and never two of a
      // stand together; PJ_BOW_STAGGER 0: each anywhere, drawn anew each stroke, as before 2026-12-11)
      static const bool kStagger = knob("PJ_BOW_STAGGER", 1) > 0;
      const double at = kStagger && standPhase_ >= 0 ? standPhase_ + 0.04 * seatRng_.sym() : x;
      travel_ = 0.75 * (at - std::floor(at)) * seatBow_ * m_.bass().strokeLength();
      if (rested && x >= 0.5 && !planned) dir_ = -1;
    }
    // Where on the hair (the elastic bow): the bow goes on from where the last stroke left it; after
    // a rest a down-bow sets on near the frog, an up-bow near the tip; a section's player where its
    // stroke's bow is left.
    const double lh = b.hairLength();
    const double was = bowAt_;
    if (seated_) bowAt_ = dir_ > 0 ? 0.025 + travel_ : lh - 0.025 - travel_;
    else if (rested || retake || bowAt_ < 0) bowAt_ = dir_ > 0 ? 0.1 * lh : 0.9 * lh;
    // (tests, PJ_BOW_PLAN: each new stroke's way and place in turn, e.g. "d0.03 u- u0.97 d-": d down, u up, then
    // where on the hair it sets on (its share from the frog), "-" going on from where the last left it; one
    // player (a solo): the strokes counted across the run; past the list's end the player's own)
    static const std::vector<std::pair<int, double>> kPlan = askedBowPlan();
    static size_t planAt = 0;
    if (planAt < kPlan.size()) {
      const auto [way, at] = kPlan[planAt++];
      dir_ = way;
      if (at >= 0) bowAt_ = at * lh;
      else if (was >= 0) bowAt_ = was;
    }
  }
  place(s, midi, stopNote, harmonic);
  if (sul && !chord && planOk(sulS, midi)) s = sulS, stopNote = midi, harmonic = 0;
  barioPlace(s, stopNote, harmonic);
  // (a planned slide into a new stroke on the string the last note was stopped on, the bow changing as the finger
  // slides: from that stop, over the slide's time)
  const bool sulSlid = sul && sulSlide > 0 && !chord && s == lastString_ && !harm_[s] && midi > open_[s] && b.length(s) < b.openLength(s) - 1e-4 &&
                       sinceOff_ < 0.15;
  const double sulFrom = b.length(s);
  // A double stop (setDoubleStops): on the planned string; or, a second key with one just begun,
  // the two fingered as one hand stops them (src/stops.h), the first moved to its string if the
  // chord wants it elsewhere (it has only just begun); a third or fourth key where place() puts it.
  bool stop = false;
  if (chord && dsMode_ > 0 && (planS >= 0 || dsMode_ >= 2)) {
    stop = true;
    if (planS >= 0) {
      if (planOk(planS, midi)) { s = planS; stopNote = midi; harmonic = 0; }
    } else if (sounding == 1 && !harmonic) {
      int o = 0;
      while (!(on_[o] && key_[o] >= 0)) ++o;
      int keys[2] = {key_[o], midi}, st[2];
      if (!harm_[o] && fingerChord(stop_, keys, 2, st)) {
        if (st[0] != o) {
          const int k = key_[o], v = vel_[o];
          b.bow(o, 0, 0, dist_[o], 0.004);
          b.damp(o, 60);
          on_[o] = false;
          key_[o] = -1;
          start(st[0], k, k, 0, v, true);
        }
        s = st[1];
        stopNote = midi;
      }
    }
  }
  if (on_[s]) b.damp(s, 60);
  start(s, midi, stopNote, harmonic, velocity, true);
  if (sulSlid && !stop) {
    b.slideFrom(s, sulFrom, sulSlide);
    slideS_ = s, slideT_ = 0, slideDur_ = sulSlide;
  }
  // Spiccato (PJ_SPICCATO, on the elastic bow's stage 2): a fast passage of short, detached notes
  // (the last key let go within 0.16 s and before this one, this one within 0.25 s of it: four or
  // more notes a second) is played off the string: the bow thrown at the string for each note at
  // its spiccato point, about its middle (Guettler: 35 cm from a violin bow's frog, where it bounces on
  // a string at 13 .. 14.7 Hz; here the hair's 0.45 .. 0.6), landing so that it presses at most ~1.5 x
  // the force a held stroke would, the arm's weight 0.3 x meanwhile; it bounces off by itself on the
  // hair's spring (Guettler: flat hair, the string damped as the bow lands again).
  static const bool kSpicc = knob("PJ_SPICCATO", 0) > 0;
  static const double kSpLen = knob("PJ_SPICCATO_LEN", 0.16), kSpIoi = knob("PJ_SPICCATO_IOI", 0.25);
  static const double kSpPeak = knob("PJ_SPICCATO_PEAK", 1.5), kSpArm = knob("PJ_SPICCATO_ARM", 0.3);
  spicc_ = kSpicc && b.elasticAcross() && !chord && !harmonic && sounding == 0 && prevLen_ < kSpLen && ioi < kSpIoi;
  if (spicc_) {
    b.throwBow(s, kSpPeak, kSpArm);
    bowAt_ = std::clamp(bowAt_, 0.45 * b.hairLength(), 0.6 * b.hairLength());
    b.setBowAt(bowAt_);
    static const bool kLog = knob("PJ_BOW_LOG", 0) > 0;  // (tests)
    if (kLog) say(stderr, "spiccato string %d at %.3f m from the frog: bounce %.1f Hz\n", s, bowAt_, b.bounceHz(s));
  }
  // Spiccato and sautille on the rigid bow (PJ_SPICCATO_DRAWN; Bass::bounce: the contact force drawn, not solved):
  // a short, detached note in a fast passage (its own length under PJ_SPICCATO_LEN, from the director's cue, or the
  // last key's; the keys within PJ_SPICCATO_IOI) at the bow's spiccato point (0.45-0.6 of the hair). Where the notes
  // come slower than the bow's bounce there (bounceHz: the violin's ~13.5 Hz) each is dropped and rebounds: spiccato,
  // the hair on the string half the bounce's period, off it after (the string rings). Faster, the bow is kept in its
  // bounce by the notes: sautille, in contact 0.6 of each note's time, hardly leaving the string (0.1 x the weight).
  static const bool kDrawn = knob("PJ_SPICCATO_DRAWN", 1) > 0;  // (heard better, 2026-12-07)
  // (the ricochet: thrown once at its group's first note, rebounding lower on each after, in one direction; an
  // arpeggio's across the strings the same)
  const bool groupFirst = kRico && asks(4) && (grp == 1 || grp == 3) && ownLen > 0 && ownLen < kSpLen && ioi < 0.25 && !chord && !harmonic;
  if ((rico_ || groupFirst) && !spicc_ && !harmonic) {
    bowAt_ = std::clamp(bowAt_, 0.45 * b.hairLength(), 0.65 * b.hairLength());
    b.setBowAt(bowAt_);
    const double fb = b.bounceHz(s), gap = rico_ ? ioi : std::max(0.04, ownLen);
    b.bounce(s, rico_ ? kSpPeak * std::pow(0.8, grp == 5 ? 2 : 1) : 1.8, std::min(0.5 / fb, 0.6 * gap), 0.0);
    shape_[s] = 0;
  } else if (keepBow_) {  // (the staccato in one bow, the hooked stroke: stopped, pinched again)
    const double hard = std::clamp((velocity - 60) / 67.0, 0.0, 1.0);
    b.biteNext(s, 1.3 + 0.3 * hard, 0.004, 1.3, 0.002, 0.003, 0.04);
    shape_[s] = 0;
  } else if (kDrawn && asks(10) && askedStroke_ < kTremolo && !spicc_ && !chord && !harmonic && sounding == 0 && ioi < kSpIoi) {
    const double own = cued_ && cue_.v[kCueOwnLen] > 0 ? double(cue_.v[kCueOwnLen]) : prevLen_;
    if (own < kSpLen) {
      bowAt_ = std::clamp(bowAt_, 0.45 * b.hairLength(), 0.6 * b.hairLength());
      b.setBowAt(bowAt_);
      const double fb = b.bounceHz(s);
      const bool sautille = ioi < 0.8 / fb;
      if (sautille) b.bounce(s, 1.3, 0.6 * ioi, 0.1);
      else b.bounce(s, kSpPeak, std::min(0.5 / fb, 0.6 * ioi), 0.0);
      shape_[s] = 0;
      static const bool kLog = knob("PJ_BOW_LOG", 0) > 0;  // (tests)
      if (kLog) say(stderr, "%s string %d: bounce %.1f Hz, notes every %.0f ms\n", sautille ? "sautille" : "spiccato", s, fb, 1000 * ioi);
    }
  }
  // Coup de talon and gettato (PJ_BOW_TALON): a hard key on a down-bow, alone or a chord, at the frog,
  // the arm's whole weight: a short note after a rest (0.4 s) dropped there with the bow's own rebound (gettato, the
  // bounce at the frog's slow rate, ~2.4 x the weight), a longer one or a chord pinched hard and pulled (coup de talon:
  // 2.6 x, 12 ms, the speed 1.3 x let back over 120 ms).
  static const bool kTalon = knob("PJ_BOW_TALON", 1) > 0;
  // (the director's: an accent of 0.5 at a level of 0.65 or more (a piece's ff keys come at ~100, its dynamics its own:
  // at velocity 96 with a chord, 98 of the quartet's 351 strokes and 10 of a Sarabande's were struck so); a key alone
  // 112)
  const char* talonKind = "";
  if (kTalon && !harmonic && (cued_ ? cue_.v[kCueAccent] >= 0.5 && cue_.v[kCueLevel] >= 0.65 && velocity >= 90 : velocity >= 112) && !keepBow_ && !rico_ && legno_ == 0 && (sounding == 0 || chord) && (dir_ > 0 || restBefore > 0.25) && (asks(5) || asks(6))) {
    const double lh = b.hairLength();
    dir_ = 1;  // (an up-bow due: the bow retaken at the frog in the gap)
    if (!chord && ownLen > 0 && ownLen < 0.2 && restBefore > 0.4 && asks(6)) {
      bowAt_ = 0.08 * lh;
      b.setBowAt(bowAt_);
      const double fb = b.bounceHz(s);
      b.bounce(s, 2.4, std::min(0.5 / fb, 0.7 * ownLen), 0.0);
      talonKind = " gettato";
    } else if ((chord || ownLen >= 0.2 || ownLen < 0) && asks(5)) {
      bowAt_ = 0.04 * lh;
      b.setBowAt(bowAt_);
      b.biteNext(s, 2.6, 0.012, 1.3, 0.003, 0.006, 0.12);
      talonKind = " coup de talon";
    }
    shape_[s] = 0;
  }
  if (kStrokeLog) {
    char w[160];
    std::snprintf(w, sizeof w, "string %d dir %+d%s%s%s%s%s%s", s, dir_, keepBow_ && !rico_ ? " staccato/hooked" : "", rico_ ? " ricochet" : groupFirst ? " ricochet-throw" : "",
                  shape_[s] == 1 ? " lance" : shape_[s] == 2 ? " porte" : "", bario ? " bariolage" : "", legno_ == 1 ? " tratto" : legno_ == 2 ? " battuto" : "",
                  talonKind);
    slog(w);
  }
  if (stop)
    for (int t = 0; t < 4; ++t)
      if (on_[t] && key_[t] >= 0 && since_[t] < 0.07) joinStop(t);
}

void BowPlayer::letGo(int midi) {
  down_[midi] = false;
  avoidOpen_ = false;  // (a key returned to: where place() puts it)
  prevLen_ = 1e9;  // (spiccato: the last key's length, if no key is left held)
  {
    bool any = false;
    for (int k = 0; k < 128; ++k) any |= down_[k];
    if (!any) prevLen_ = lastOn_;
  }
  for (int s = 0; s < 4; ++s) {
    if (key_[s] != midi) continue;
    if (hold_) {  // the pedal: the bow stays on
      key_[s] = -1;
      continue;
    }
    // A key still held that no string plays (the note this one was slurred
    // from): back to it, in the same stroke.
    int back = -1;
    for (int k = inst_.lo; k <= inst_.hi; ++k) {
      if (!down_[k] || (back >= 0 && order_[k] < order_[back])) continue;
      bool playing = false;
      for (int t = 0; t < 4; ++t) playing |= key_[t] == k;
      if (!playing) back = k;
    }
    key_[s] = -1;
    if (back >= 0) {
      int s2, stopNote, harmonic;
      place(s2, back, stopNote, harmonic);
      if (s2 == s && !harmonic && !harm_[s]) {
        const int semis = stopNote - open_[s], step = std::abs(back - midi);
        m_.bass().setLength(s, stopLength(m_.bass(), s, semis), step <= 4 ? 0.018 : 0.03 + 0.004 * step);
        key_[s] = fingerKey_[s] = back;
        lastString_ = s;
        sinceSlur_ = 1e9;  // (no practised gesture for the way back)
        slurT_[s] = 0;
        note_ = back;
        if (semis > 0) hand_ = semis;
      } else {
        lift(s);
        kept_[s] = -1;  // (stopped: the note is let go)
        m_.bass().damp(s, 25);
        sinceSlur_ = 1e9;
        // (the velocity as at the ride now: vel_ is as at the ride its note began at)
        const double r = rideV0_[s] > 0 ? rideR_ / rideV0_[s] : 1.0;
        start(s2, back, stopNote, harmonic, std::clamp(int(std::lround(vel_[s] * r)), 1, 127), false);
      }
      continue;
    }
    lift(s);
  }
  bool any = false;
  for (int s = 0; s < 4; ++s) any |= key_[s] >= 0;
  if (!any) {
    blowing_ = false;
    for (int s = 0; s < 4; ++s) blowing_ |= on_[s];
    if (!blowing_) released();
  } else if (midi == note_) {
    for (int s = 0; s < 4; ++s)
      if (key_[s] >= 0) note_ = key_[s];
  }
}

// A change of bow inside a held stroke (the bow's end, a slide's): the other way from here, shown on the section's board.
// (The tremolo's shake turns only dir_: its strokes are no changes of bow to stagger or to count from.)
void BowPlayer::turnBow() {
  lastTurnS_ = clockS_;
  dir_ = -dir_;
  sinceTurn_ = 0;
  travel_ = 0;
  for (int s = 0; s < 4; ++s) heardN_[s] = 0, heardT_[s] = 0, earN_[s] = 0;  // (the ear: the turn's own slips not counted)
}

void BowPlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  Bass& b = m_.bass();
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    const double bdt = m / fs_;
    tick(bdt);
    {  // (how the instrument is turned: towards the strings under the bow, lifted when loud, pushed by the stroke)
      double sum = 0, cnt = 0, loud = 0;
      for (int s = 0; s < 4; ++s)
        if (on_[s]) sum += s, ++cnt, loud = std::max(loud, double(vel_[s]) / 127);
      m_.turnHints(cnt > 0 ? sum / cnt : -1, cnt > 0 ? loud : 0.5, cnt > 0 ? (dir_ > 0 ? 1 : -1) : 0);
    }
    for (int s = 0; s < 4; ++s)
      if (kept_[s] >= 0) {
        keptT_[s] += bdt;
        const bool open = kept_[s] == open_[s];
        if (on_[s]) kept_[s] = -1;
        else {
          bool bowed = false;
          for (int k = 0; k < 4; ++k) bowed |= on_[k];
          const bool rest = keepSlow() ? (!bowed && sinceOff_ > 0.3) || (keptSlow_[s] && !keptOk_[s] && keptT_[s] > 0.15) : sinceAny_ > 0.4;
          if (keptT_[s] > (open ? 3.0 : 1.6) || (rest && !(open && openRing())) || (!open && std::abs(hand_ - keptHand_[s]) >= 2)) unkeep(s);
        }
      }
    sinceAny_ += bdt;
    lastOn_ += bdt;
    sinceSlur_ += bdt;
    clockS_ += bdt;
    if (turnAfterSlide_ && slideT_ < slideDur_ && slideT_ + bdt >= slideDur_) {  // (the slide's bow change: sulNext)
      turnBow();
      turnAfterSlide_ = false;
    }
    slideT_ += bdt;
    for (Sul& q : sul_) q.age += bdt;
    for (Asked& q : asked_) q.age += bdt;
    energy_ += (askedEnergy_ - energy_) * std::min(1.0, bdt / 0.04);  // (the arm gets there in ~40 ms, no jump)
    sincePulse_ += bdt;
    sinceOff_ += bdt;
    if (!pend_.empty()) due(bdt);
    if (pizzSwitch_ || !pizzUp_.empty()) {  // (the switched plucks' clock, and their keys let go once under way)
      pizzClock_ += bdt;
      for (size_t u = 0; u < pizzUp_.size();)
        if (pizzClock_ >= pizzUp_[u].second) {
          const int key = pizzUp_[u].first;
          pizzUp_.erase(pizzUp_.begin() + u);
          pizzLetGo(key);
        } else ++u;
    }
    for (int s = 0; s < 4; ++s)
      if (pizzLossIn_[s] >= 0 && (pizzLossIn_[s] -= bdt) < 0 && key_[s] >= 0 && !on_[s]) b.damp(s, pizzLoss_[s]);
    // The arm is not a motor: the bow's speed drifts a little (~1 Hz).
    drift1_ += std::sqrt(6 * bdt / 0.25) * urand() - bdt / 0.25 * drift1_;
    drift_ += (drift1_ - drift_) * bdt / 0.25;
    // Nor does it hold the bow at one place: the hair's distance from the bridge wanders within a
    // note and from stroke to stroke (players' bow-bridge distance moves by a few mm about its
    // ~2 .. 4 cm: PJ_BOW_WANDER, the rms share of beta, ~0.3 s). Held at one place, every harmonic
    // with a node under the hair stays silent: the source fell in steps at the 10th and 20th
    // harmonics (Violin.md, the split), where recorded violins' falls smoothly.
    place1_ += std::sqrt(6 * bdt / 0.3) * urand() - bdt / 0.3 * place1_;
    place_ += (place1_ - place_) * bdt / 0.3;
    // Nor is the stopping finger a fret: the pitch trembles by a few cents
    // (the hand's own tremor, a noise under ~4 Hz). So a note never sits
    // exactly on an open string's overtone, which would swallow it (the open
    // string, ringing along at exactly that pitch, holds the bridge still).
    static const double kTremor = knob("PJ_ARCO_TREMOR", 3.0);
    trem1_ += std::sqrt(6 * bdt / 0.04) * urand() - bdt / 0.04 * trem1_;
    tremor_ += (trem1_ - tremor_) * bdt / 0.04;
    // Tremolo (the mute pad held): the bow shakes, ~13 strokes a second.
    const bool trem = flutter_ > 0;
    bool turned = false;
    if (trem && (tremClock_ -= bdt) <= 0) {
      dir_ = -dir_;
      tremClock_ = (1 / tremStrokes(inst_.name)) * (1 + 0.15 * urand());
      turned = true;
    }
    double sinceOn = 1e9, fastest = 0;
    // (PJ_STRING_VIB_CARRY: the hand's vibrato carried through a slur, its finger changes and crossings, timed from the
    // stroke's start, not the note's: a teacher's review of 2026-12-08, the wheel drew its bloom anew at every slurred
    // note, the vibrato gone ~0.25 s and full again ~0.6 s later; a good player's hand keeps shaking through)
    static const bool kVibCarry = knob("PJ_STRING_VIB_CARRY", 1) > 0;
    handSince_ += bdt;
    fallT_ += bdt;
    for (int s = 0; s < 4; ++s)
      if (on_[s] && key_[s] > open_[s] && !harm_[s]) sinceOn = std::min(sinceOn, kVibCarry ? handSince_ : since_[s]);
    // A double stop's strings (joinStop): their bow is worked out below, after each string's own.
    int nds = 0;
    bool anyDs = false, defer[4] = {};
    double dSpd[4] = {}, dDist[4] = {}, dPres[4] = {}, dRise[4] = {}, dTilt[4] = {}, dEven[4] = {1, 1, 1, 1};
    if (dsMode_ > 0) {
      for (int s = 0; s < 4; ++s) {
        if (ds_[s] && !on_[s]) dropStop(s);  // (its bow taken off elsewhere: a crossing, a pluck)
        nds += ds_[s] && on_[s];
        anyDs |= ds_[s] || dsBlend_[s] > 0;
      }
      if (anyDs) {
        dsSince_ += bdt;
        breakChord();
        nds = 0;
        for (int s = 0; s < 4; ++s) nds += ds_[s] && on_[s];
        // The arm's tilt wanders (~0.5 s), shifting the weight between the strings a little.
        dsTilt1_ += std::sqrt(6 * bdt / 0.5) * dsRng_.sym() - bdt / 0.5 * dsTilt1_;
        dsTilt_ += (dsTilt1_ - dsTilt_) * bdt / 0.5;
        // (the shared bow comes in and goes in ~20 ms: a double stop's end leaves the other string's
        // bow where it was, moving to its own)
        // (PJ_DS_SHARE=0: each string its own bow, as before, the fingering kept: for comparing)
        static const double kShare = knob("PJ_DS_SHARE", 1);
        const double k = kShare > 0 ? 1 - std::exp(-bdt / 0.02) : 0.0;
        for (int s = 0; s < 4; ++s) {
          land_[s] = std::max(0.0, land_[s] - bdt);
          dsBlend_[s] += k * ((ds_[s] && on_[s] && nds >= 2 ? 1.0 : 0.0) - dsBlend_[s]);
          if (dsBlend_[s] < 1e-3 && !(ds_[s] && nds >= 2)) dsBlend_[s] = 0;
          defer[s] = on_[s] && (dsBlend_[s] > 0 || (ds_[s] && nds >= 2));
        }
      } else {
        dsSince_ = 1e9;
      }
    }
    colour_ += ((cued_ ? double(cue_.v[kCueColour]) : 0.0) - colour_) * std::min(1.0, bdt / 0.15);  // (kCueColour, the director's)
    const double support = std::clamp(dyn_ + breathCtl_, 0.0, 1.0);
    // (an ensemble's note held with the others, kCueTogether: the players hear each other's vibratos, their own rate's
    // lean (rateMul) and its wander halved at full (PJ_STRINGS_LISTEN 0.5; 0: each its own))
    static const double kListen = knob("PJ_STRINGS_LISTEN", 0.5);
    const double tog = cued_ ? kListen * std::clamp(double(cue_.v[kCueTogether]), 0.0, 1.0) : 0.0;
    const double rateNear = tog > 0 ? std::pow(vib_.rateMul, -tog) : 1.0;
    const double steer = vibEndSteer(bdt);  // (the turn timed to the note's end: 1 with PJ_RELEASE_VIBTIME 0)
    {  // (the exposure and the feeling reach the hand over ~0.2 s, no step in a ringing or slurred note)
      const double k = 1 - std::exp(-bdt / 0.2);
      exposedNow_ += k * ((cued_ ? exposed_ : 0.0) - exposedNow_);
      feelingNow_ += k * ((cued_ ? feeling_ : 0.0) - feelingNow_);
      if (exposedNow_ < 1e-6) exposedNow_ = 0;
    }
    const double turn = vib_.step(bdt, b.spec().vibRate * vibRate_ * vibRateFelt() * dsVibRate_ * rateNear * steer, sinceOn, support, wander_ * (1 - tog));
    const double vib = vibOut() * turn * vib_.env() * vib_.depthMul, wheel = vibOut() * turn * vib_.depthMul;  // (wheel: without its bloom)
    hearAround(bdt);
    tunePure(bdt);  // (a double stop's notes by ear: dsPure_, 0 on a single note)
    intone(bdt);    // (a single stopped note by ear: tone_)
    feelBeats(bdt);  // (a double stop's beating: feel_)
    dsVibrato(bdt);  // (its vibrato: dsVib_)
    const double cents = 230 * (vibOrWheel() + 0.04 * std::max(0.0, breathCtl_)) * vib;
    for (int s = 0; s < 4; ++s) {
      since_[s] += bdt;
      slurT_[s] += bdt;
      {  // (the ear's count of the string's releases; between notes its lean let go, ~1.5 s)
        const unsigned r = b.releases(s);
        heardN_[s] += r - heardRel_[s];
        heardRel_[s] = r;
        if (!on_[s]) {
          lean_[s] *= std::exp(-bdt / 1.5);
          heardN_[s] = 0;
          heardT_[s] = 0;
        }
      }
      static const double kVibOwn = knob("PJ_ARCO_VIB", 1.0);  // (the player's own vibrato x; 0: none)
      if (!on_[s]) {
        // The hand shakes on after the bow has left (the owner, 2026-12-07: "they vibrate even after the note has died
        // to be sure they don't stop the vibration too early"): the stopped string ringing under the finger keeps its
        // vibrato, fading over PJ_STRING_VIB_AFTER s (0: frozen where it was, as before).
        static const double kAfter = knob("PJ_STRING_VIB_AFTER", 0.35);
        offT_[s] += bdt;
        if (releaseOn()) {
          // (the finger still on the string the bow left, till it leaves it (Bass::stopped): its key as last stopped,
          // the key itself let go already; PJ_RELEASE_HAND 0: the key, as before, so the hand stood where the vibrato
          // left it)
          const bool finger = (relHand() ? fingerKey_[s] > open_[s] && b.stopped(s) : key_[s] > open_[s]) && !harm_[s];
          if (finger) {
            const bool shake = kAfter > 0 && handVib_[s] > 0 && offT_[s] < 5 * kAfter;
            const double amp = shake ? kVibOwn * vibNatural() * vibLenK(b, s) *
                                           vib_.depthMul * handVib_[s] * std::min(std::exp(-offT_[s] / kAfter), ringNarrow(s)) : 0.0;
            b.bend(s, releaseRing(s, shake ? amp / vib_.depthMul * vib : 0.0, amp, bdt));
          } else {
            rel_[s].listen = false;  // (the finger off: nothing to roll, the ear off the string)
          }
        } else if (kAfter > 0 && handVib_[s] > 0 && key_[s] > open_[s] && !harm_[s] && offT_[s] < 5 * kAfter) {
          const double own = kVibOwn * vibNatural() * vibLenK(b, s) * vib *
                             handVib_[s] * std::exp(-offT_[s] / kAfter);
          b.bend(s, aimBase_[s] + own + tone_[s] + feel_[s]);
        }
        continue;
      }
      if (releaseOn()) {
        if (offT_[s] > 0) rel_[s].key = -2;  // (the string bowed anew after ringing: a note of its own, the same key or not)
        releaseTrack(s);
      }
      offT_[s] = 0;
      strokeT_[s] += bdt;
      bodyT_[s] += bdt;
      // (the key's velocity for the attack; the note's body at its own, PJ_VELBODY_HOLD then PJ_VELBODY_TAU)
      static const double kBodyHold = knob("PJ_VELBODY_HOLD", 0.04), kBodyTau = knob("PJ_VELBODY_TAU", 0.1);
      const double bw = bodyT_[s] < kBodyHold ? 1.0 : std::exp(-(bodyT_[s] - kBodyHold) / kBodyTau);
      // (and a held note's bow following the file's ride as it moves since the note began: setLevelRide)
      const double v = std::min(1.0, (body_[s] + (vel_[s] - body_[s]) * bw) / 127.0 * rideR_ / rideV0_[s]);
      // The bow's speed: 5 cm/s (pp) to ~50 cm/s (ff), with the dynamics knob
      // and the joystick's swell.
      double speed = (0.05 + b.spec().bowSpeed * v * v) * (0.6 + 0.8 * dyn_) * bowSwell(breathCtl_) *
                     (1 + 0.05 * wander_ * drift_) * seatSpeed_;
      // Bow economy (PJ_BOW_SAVE, 0 until heard; 1: on): a note the player knows is long (its length in the file,
      // kCueNoteLen, 1.5 s or more) is drawn so that each bow lasts about PJ_BOW_SAVE_SECS (4.5 s) less 2.5 s at the
      // loudest (a mezzo-forte's ~3 s, a forte's 2): the length in as few equal bows as that allows, the bow slowed to it
      // (at most to PJ_BOW_SAVE_MIN, 0.5, of its speed), and brought nearer the bridge as it slows (beta x the slowing ^
      // PJ_BOW_SAVE_PLACE, 1), the tone's core held (Galamian's bow division; an orchestra's long notes, their few bow
      // changes staggered: stand). Measured on a section's held chords (v80, 2026-12-11): the bow changes halved (284 ->
      // 159 in 16 s), the level 2.5 .. 3 dB lower, the centroid 4 .. 12 % up (the place does not keep the level as
      // v / beta would: no weight added yet).
      double saveF = 1.0;
      {
        static const double kSave = knob("PJ_BOW_SAVE", 0), kSaveSecs = knob("PJ_BOW_SAVE_SECS", 4.5), kSaveMin = knob("PJ_BOW_SAVE_MIN", 0.5);
        if (kSave > 0 && saveLen_ >= 1.5 && speed > 1e-3 && !trem && legno_ == 0) {
          const double per = std::max(1.0, kSaveSecs - 2.5 * std::clamp(v, 0.0, 1.0));  // (a bow's seconds at this level)
          const double bows = std::max(1.0, std::ceil(saveLen_ / per - 0.15));
          const double want = saveLen_ / bows, now = seatBow_ * b.strokeLength() / speed;
          if (want > now) saveF = std::max(kSaveMin, std::pow(now / want, kSave));
        }
      }
      speed *= saveF;
      if (trem) speed *= 0.75;
      if (sincePulse_ < 1 && pulseDepth_ > 0) {  // (an asked portato: eased for a moment, then the arm leaned in and let back)
        static const double kPulse = knob("PJ_BOW_PORTATO", 0.9), kEase = std::max(0.005, knob("PJ_BOW_PORTATO_S", 0.05)), kLean = knob("PJ_BOW_PORTATO_LEAN", 0.8);
        speed *= (1 - std::min(0.95, kPulse * pulseDepth_) * std::exp(-std::pow((sincePulse_ - kEase) / kEase, 2))) * (1 + kLean * pulseDepth_ * std::exp(-std::pow((sincePulse_ - 0.05 - 2 * kEase) / 0.07, 2)));
      } else if (sincePulse_ < 0.2) speed *= 1 - 0.5 * std::exp(-std::pow((sincePulse_ - 0.02) / 0.035, 2));
      // (detache lance: the speed's swell early in the stroke, eased at its end, a breath of separation without stopping;
      // porte: a smaller swell, the weight's below)
      if (shape_[s] && shapeLen_[s] > 0) {
        const double u = strokeT_[s] / shapeLen_[s], e = std::clamp((strokeT_[s] - shapeEnd_[s] + 0.25 * shapeLen_[s]) / (0.25 * shapeLen_[s]), 0.0, 1.0), end = e * e * (3 - 2 * e);
        if (shape_[s] == 1) speed *= (1 + 0.3 * std::exp(-std::pow((u - 0.15) / 0.12, 2))) * (1 - 0.35 * end);
        else speed *= (1 + 0.1 * std::exp(-std::pow((u - 0.2) / 0.18, 2))) * (1 - 0.15 * end);
      }
      if (legno_ == 1) speed *= 1.3;  // (col legno tratto: the wood drawn light and fast)
      // The Baroque stroke speaks and falls away (PJ_BAROQUE_FALL, 0.3): the convex stick's weight is in the stroke's start,
      // and the player lets the note die rather than holding it level (Leopold Mozart's Violinschule 1756 V: every
      // stroke begins with a softness, swells a little and "dies away"; Geminiani's "swelling and softening"; Boyden). Its
      // bow speed falls by that share over the stroke (1 - e^(-2.5 u), u its share gone), -2.8 dB by its end; a stroke of
      // 0.8 s or shorter fully, none from 2 s (a long note's shape is the director's swell). Not a lance's or a porte's
      // stroke (shaped already), nor a tremolo or the wood.
      // The bell (the owner on the quartet, 2026-12-09: "many notes should be 'bell like', shortened, lightened"; the
      // period players' "bell or teardrop": a clean start, a slight bloom, the decay to the stroke's end): the Classical
      // stroke too (bell_), the fall deeper (PJ_BAROQUE_FALL 0.3 -> 0.6: -6.3 dB of speed by the end; the owner chose the strong one of
      // 0.45 / 0.6, "bell2_strong sounds rather good"), a bloom of PJ_BELL_BLOOM (0.1) at a fifth of the stroke, and the arm's weight eased with the fall (PJ_BELL_PRESS, 0.25 of
      // the fall's share off the pressure), so the softer end is a lighter bow, not a slower pressed one.
      static const double kFall = knob("PJ_BAROQUE_FALL", 0.6), kBloom = knob("PJ_BELL_BLOOM", 0.1);
      double fallBy = 0;
      if (strokeBell_ > 0 && kFall > 0 && !stroke_ && shape_[s] == 0 && legno_ == 0 && !trem) {
        // (a running note's stroke hardly falls: the bell is the slower notes' (0.5 s or longer fully), a quick separate
        // stroke speaks and goes on near level, PJ_BELL_QUICK (0.25) of it at 0.2 s and under; the owner on
        // cello_prelude_bell2, 2026-12-09: "chopped of weirdly" -- each 0.2 s note fell 6 dB and the next began whole)
        static const double kBellQuick = knob("PJ_BELL_QUICK", 0.25);
        const double slow = std::clamp(kBellQuick + (1 - kBellQuick) * (fallLen_ - 0.2) / 0.3, kBellQuick, 1.0);
        const double reach = strokeBell_ * slow * std::clamp((2.0 - fallLen_) / 1.2, 0.0, 1.0), u = fallT_ / std::max(0.05, fallLen_);
        // (the bow's own asymmetry (the owner's paste of 2026-12-09 on the Baroque bow: "every down-bow naturally decays
        // as it approaches the tip, while an up-bow naturally crescendos toward the frog"): the down-bow's fall x
        // PJ_BELL_DOWN (1.15), the up-bow's x PJ_BELL_UP (0.5), its weight growing towards the frog besides (the tip's
        // lightness let go, above)
        static const double kBellDown = knob("PJ_BELL_DOWN", 1.15), kBellUp = knob("PJ_BELL_UP", 0.5);
        fallBy = std::min(0.85, kFall * reach * (dir_ > 0 ? kBellDown : kBellUp) * (1 - std::exp(-2.5 * u)));
        speed *= (1 + kBloom * reach * std::exp(-std::pow((u - 0.2) / 0.12, 2))) * (1 - fallBy);
      }
      // The stroke asked for (strokeNext) and the phrase's energy: faster, nearer and heavier together, as an arm does it.
      double askedWeight = 0;
      if (stroke_ || std::fabs(energy_) > 1e-3) {
        const BowMove& m = kBowStrokes[stroke_];
        const double u = std::clamp(fallT_ / std::max(0.05, fallLen_), 0.0, 1.0), x = m.rate > 0 ? 1 - std::exp(-m.rate * u) : u * u * (3 - 2 * u);
        speed *= (1 + depth_ * (m.speed0 + (m.speed1 - m.speed0) * x - 1)) * std::exp2(0.45 * energy_);
        // (the two together only as far as the string bears it: nearer and heavier than this it chokes, farther and lighter it whistles)
        static const double kNearest = knob("PJ_BOW_ASKED_NEAR", 0.35), kHeaviest = knob("PJ_BOW_ASKED_WEIGHT", 0.16);
        askedWeight = std::clamp(depth_ * (m.weight0 + (m.weight1 - m.weight0) * x) + 0.10 * energy_, -0.3, kHeaviest) + depth_ * m.bite * std::max(0.0, 1 - fallT_ / 0.05);
        strokePlace_ += (std::clamp(depth_ * (m.place0 + (m.place1 - m.place0) * x) + 0.3 * energy_, -0.9, kNearest) - strokePlace_) * std::min(1.0, bdt / 0.02);
      } else {
        strokePlace_ -= strokePlace_ * std::min(1.0, bdt / 0.02);
      }
      // A practised slur's bow (slurWay), on the string the slur went to.
      const bool way = s == lastString_ && sinceSlur_ < 2;
      if (way) speed *= std::max(0.1, 1 + gesture_.air * std::exp(-sinceSlur_ / std::max(1e-3f, gesture_.airT)));
      // By ear: a note the bass answers weakly gets more bow, a booming one
      // less (tools/bowlevels.py: 70 % of the difference, at most 6 dB).
      static const double kEven = knob("PJ_ARCO_EVEN", 0.7);
      const int li = key_[s] - b.spec().bowLevelLo;
      if (li >= 0 && li < b.spec().bowLevelN) {
        // (tools/bowlevels.py measures a note as -note plays it: an open string's key on the open string; the same key
        // stopped on the string below (a bend, a vibrato: PJ_BOW_STOPOPEN) is another sound, evened as its neighbours)
        double lv = b.spec().bowLevels[li];
        if (key_[s] != open_[s] && std::find(open_, open_ + 4, key_[s]) != open_ + 4) {
          const int lo = std::max(0, li - 1), hi = std::min(b.spec().bowLevelN - 1, li + 1);
          lv = 0.5 * (double(b.spec().bowLevels[lo]) + double(b.spec().bowLevels[hi]));
        }
        // (at most PJ_ARCO_EVEN_MAX dB: 6 until 2026-12-08, when the pushed open strings broke, the fiddle's E5 to its octave,
        // the cello's open C and G at v120 caught twice a period; a player evens a note within a few dB of bow)
        static const double kEvenMax = knob("PJ_ARCO_EVEN_MAX", 4);
        double even = fastPow(10.0, std::clamp(-kEven * lv, -kEvenMax, kEvenMax) / 20);
        // (the double bass's bow travels at most PJ_BASS_BOW_TRAVEL (9.5 mm) along the string in one of the string's
        // periods: its low notes at ff, F1 and G1 evened up to 0.55 and 0.63 m/s (+1.8 and +3.1 dB of bow, past the bass's
        // own ff of 0.5), lost Helmholtz motion at most bow changes (every 0.9 s), the string set going again by the ear's
        // recatch 0.3 s later: 165-180 Hz lines, no fundamental. The ff stroke on the low strings is slower and the note
        // stays as weak as it is; a place nearer the bridge to keep the level (the same swing) lost it as before. Measured
        // on 6 s notes, E1-E2 at v40/80/120, two draws: windows under 0.8 of the harmonic share at v120 88 -> 50 of 988,
        // its severity 14.0 -> 6.6; F1 and G1 at ff 2.9 and 2.8 dB softer, the rest within 0.1 dB. 0: as before)
        static const double kTravel = knob("PJ_BASS_BOW_TRAVEL", 9.5) * 1e-3;
        if (kTravel > 0 && &b.spec() == &kDoubleBassSpec) {
          const double vmax = kTravel * b.spec().strings[s].f0 * b.openLength(s) / b.length(s);
          if (speed * even > vmax) even = vmax / speed;
        }
        speed *= even;
        dEven[s] = even;
      }
      // Cello C2..F#2 ff velocity-to-loudness headroom (PJ_CELLO_VEL_EVEN=1, OrchestraReview Low Strings #9):
      // open ff speed headroom gently on the C string above v=0.65 (zero change for v <= 0.65 and G2+),
      // paired with closer ff bridge reach below and unclamped ff bowBright in src/bass.cc; 0 restores prior.
      static const bool kCelloVel = knob("PJ_CELLO_VEL_EVEN", 1) > 0;
      if (kCelloVel && &b.spec() == &kCelloSpec && key_[s] < 43 && v > 0.65) {
        const double lowC = std::clamp((43 - key_[s]) / 7.0, 0.0, 1.0);
        const double hiV = std::clamp((v - 0.65) / 0.35, 0.0, 1.0);
        speed *= 1.0 + 0.15 * lowC * hiV;
      }
      // (the Baroque bow's narrower hair damps a short string less: against the modern bow, single notes came out 0 dB louder up to eight semitones
      // over the lowest string, then more by 0.13 dB a semitone (violin F6 3.8, viola F5 3.0, cello F4 1.4 .. 2.9). The player gives less bow there.)
      static const double kHighEven = knob("PJ_BAROQUE_BOW_EVEN", 0.13);
      if (baroqueBow_) speed *= fastPow(10.0, -kHighEven * std::clamp(key_[s] - open_[0] - 8, 0, 30) / 20);
      // A key the plan put on a lower string than its own (sulNext: sul G, sul D ...): the string's own sound there
      // against the key's own string's, measured on single notes (tools/sullevels.py), evened by ear with the bow
      // (PJ_SUL_EVEN of it, 0.7; at most PJ_SUL_EVEN_MAX dB, 12): the player keeping the line one voice as it goes up the
      // string. (0.7: in a line, slurred and softer, the G string's octave and its neighbours stand out less than alone;
      // the whole table put a Romantic sul G phrase 1.9 dB under its plain playing, 0.65 level with it, 10 % darker)
      static const double kSulEven = knob("PJ_SUL_EVEN", 0.7), kSulMax = knob("PJ_SUL_EVEN_MAX", 12);
      if (kSulEven > 0 && sulInst_ >= 0 && s < 3 && sulKey_[s] >= 0 && sulKey_[s] == key_[s]) {
        const int pos = key_[s] - open_[s];
        if (pos >= 0 && pos < kSulLevelPos) speed *= fastPow(10.0, std::clamp(-kSulEven * double(kSulLevels[sulInst_][s][pos]), -kSulMax, kSulMax) / 20);
      }
      // Contrabass B2 wolf-zone / bow-turn stabilization (PJ_CB_B2_CLARITY=1, OrchestraReview L69):
      // B2 (MIDI 47, 123.5 Hz) sits above main wood (112 Hz) with its sub-octave on A0 (66 Hz), and
      // kBowLevels' -5.5 dB entry pushed its bow speed to 0.43 m/s (turning at 1.16 s and exciting
      // period-2 / sub-octave reading); moderating bow speed to 0.72x keeps clean period-1 lock.
      // (measured 2026-12-20, tools' dry -inst, 3.2 s notes, the share of 6-period windows that repeat every period (r > 0.9),
      // off -> on: B2 v80 88 -> 93 %, v120 68 -> 73; Bb2 85 -> 89, 58 -> 60; C3 100 -> 96, 95 -> 96: a small gain for 2.7 ..
      // 3.2 dB (C3 v40 6). So B2 alone since then, Bb2 and C3 before too: Bb2's row asked +8.3 dB, of which the +6 dB cap
      // gave 6; the row's values for both lowered by what they win back, 3.1 and 3.2 dB)
      static const bool kCbB2 = knob("PJ_CB_B2_CLARITY", 1) > 0;
      const bool cbB2 = kCbB2 && &b.spec() == &kDoubleBassSpec && key_[s] == 47 && !harm_[s];
      if (cbB2) speed *= 0.72;
      // Its place: the knob's; a louder note nearer the bridge. Between the
      // bridge and the fingerboard's end.
      // (PJ_LINES: the level too, 0.45 of a velocity's whole way to a unit of it: nearer the bridge as it grows)
      static const double kLinePlace = knob("PJ_LINES", 1) > 0 ? knob("PJ_LINE_BOWPLACE", 0.14) : 0.0;
      // (The owner, 2026-12-02: "contact point should be close to bridge with flat hair for loud
      // music, and far from bridge for pianissimo or 'flute like' ballad emotions"; "the contact
      // point is tilted when flute like, with varying pressure (most pressure furthest from the
      // bridge)". How loud: the key's velocity and the line's level. beta: 1.45 x the knob's place
      // at pp (0.16: the fingerboard's end), 1 x at mf, 0.5 x at ff (0.055); the hair flat from mf
      // up, tilted below, fully at pp. PJ_BOW_REACH 0: as before, 1.12 - 0.3 v.)
      static const double kReach = knob("PJ_BOW_REACH", 1), kWander = knob("PJ_BOW_WANDER", 0.15);
      const bool reach = kReach > 0 && b.spec().bowReach > 0;  // (the violin and the fiddle; the viola and the cello by PJ_VIOLA_REACH, PJ_CELLO_REACH)
      const double loud = std::clamp(v + 2 * kLinePlace * std::clamp(breathCtl_, -0.5, 0.5), 0.0, 1.0);
      // (towards the bridge x bowReach's value: the violin's 1, ff at half its mf place; the cello's and the viola's less;
      // under PJ_CELLO_VEL_EVEN=1, cello C2..C#3 move further toward the bridge at f..ff so v80->v120 gains level cleanly)
      const double celloReach = kCelloVel && &b.spec() == &kCelloSpec && key_[s] < 50
                                    ? 0.25 * std::clamp((50 - key_[s]) / 14.0, 0.0, 1.0)
                                    : 0.0;
      const double byLoud = loud < 0.5 ? fastPow(1.45, 1 - 2 * loud)
                                       : fastPow(0.5, std::min(1.0, b.spec().bowReach + celloReach) * (2 * loud - 1));
      // (high on a lower string, above its 7th semitone (sul G, sul D ...): the bow cannot come nearer the bridge as fast
      // as the string shortens; the place, a share of the sounding length, grows as (open / sounding / 1.5)^PJ_HIGH_PLACE
      // (0.5: the distance from the bridge as the root of the length): the harmonics over 1 / beta fall, the note veiled,
      // as a low string high up is. The top string as before: its high notes there were heard and approved)
      static const double kHighPlace = knob("PJ_HIGH_PLACE", 0.5);
      const double lenRatio = b.openLength(s) / std::max(1e-4, b.length(s));
      const double highPlace = sulInst_ >= 0 && s < 3 && lenRatio > 1.5 && kHighPlace > 0 && !harm_[s] ? fastPow(lenRatio / 1.5, kHighPlace) : 1.0;
      static const double kSavePlace = knob("PJ_BOW_SAVE_PLACE", 1.0);
      const double beta = highPlace * (saveF < 1 ? fastPow(saveF, kSavePlace) : 1.0) * bowPlace(brightness_) *
                          (reach ? byLoud : 1.12 - 0.3 * v - kLinePlace * std::clamp(breathCtl_, -0.5, 0.5));
      // (BassSpec::bowTiltMax: the viola's and the cello's half: tilted all the way at pp, their soft notes slipped 1.4 .. 3
      // times a period, at the place alone once)
      double tiltOwn = reach ? b.spec().bowTiltMax * std::clamp((0.5 - loud) / 0.4, 0.0, 1.0) : 0.0;
      // (the elegant start's roll and settling, PJ_BOW_GRACE: what is left of them, 1 at the stroke's start to 0)
      const double graceLeft = graceT_[s] > 0 && strokeT_[s] < graceT_[s] ? 0.5 + 0.5 * std::cos(M_PI * strokeT_[s] / graceT_[s]) : 0.0;
      if (graceLeft > 0) tiltOwn = std::min(1.0, tiltOwn + graceRoll_[s] * graceLeft);
      if (defer[s]) dTilt[s] = tiltOwn;
      else b.setBowTilt(s, tiltOwn);
      // (no nearer the bridge than the hair's width allows, not past the fingerboard's end)
      const double place = way ? std::exp(gesture_.dip * std::exp(-sinceSlur_ / std::max(1e-3f, gesture_.dipT))) : 1.0;
      const double wander = reach ? std::clamp(1 + kWander * b.spec().bowWander * place_, 0.6, 1.4) : 1.0;
      // (the director's colour for a repetition's sake, kCueColour: -1 towards the fingerboard, +1 nearer the bridge,
      // x 1.41 either way; reached over ~0.15 s, the arm moving the bow along the string, not a jump: colour_)
      const double hue = std::exp2(-0.5 * colour_ - strokePlace_);
      // (PJ_BOW_BANDS: the hair across its width, each band at its own distance from the bridge. Where its half-width is
      // a large share of the distance (a short stopped string, the flat hair at ff near the bridge) the bands' windows
      // part: the bridge's edge wants more force than its middle, the far edge's most is less, and no force between held
      // the string once a period: the violin's B5 at v120-127, 10 mm of flat hair 12.5 mm from the bridge (+-40 %), slipped
      // 2.3-3 times a period from 0.8 to 1.5 x the one contact's force, where the one contact holds 0.75 .. 1.5 x. So the
      // player keeps the touching hair's half-width within PJ_BOW_BAND_NEAR (0.3) of the distance, as a violinist moves
      // the bow out on a high note that crunches; 0.3: the open strings' ff place (18 mm, +-27 %) is kept as it was)
      static const double kNear = knob("PJ_BOW_BAND_NEAR", 0.3);
      const double nearest = std::max(0.75 * b.hairWidth(), b.bowBands() > 1 && kNear > 0 ? 0.5 * b.hairWidth() * (1 - 0.6 * tiltOwn) / kNear : 0.0);
      double dist = std::clamp(beta * place * wander * hue * (1 + graceDist_[s] * graceLeft) * b.length(s) / harmN_[s], std::min(nearest, 0.5 * b.spec().boardEnd),
                               0.95 * b.spec().boardEnd);
      // Its pressure, the air knob; a hard key bites at the start (martele);
      // a harmonic wants a light, fast bow.
      // (the bell's clean start: a hard key's bite halved at full bell, PJ_BELL_BITE 0.5)
      static const double kBellBite = knob("PJ_BELL_BITE", 0.5);
      static const bool kKontraChop = knob("PJ_KONTRA_CHOP", 1) > 0;
      const bool isKontra = kKontraChop && &b.spec() == &kKontraSpec;
      const double bite = std::clamp((vel_[s] - (isKontra ? 75 : 100)) / (isKontra ? 40.0 : 27.0), 0.0, 1.0) *
                          std::max(0.0, 1 - strokeT_[s] / (isKontra ? 0.045 : 0.07)) * (1 - kBellBite * bell_);
      double pressure = std::clamp(0.5 + 1.1 * (air_ - 0.35) + 0.3 * bite + seatPress_, -0.3, 1.2);
      if (harm_[s]) pressure -= 0.15;
      pressure += 0.15 * colour_;  // (the colour: lighter towards the fingerboard, a little more weight nearer the bridge)
      // (the Baroque bow, lighter towards its tip (the stick thinner, no heavy frog's counterweight, the hair slacker there):
      // its weight on the string falls as the contact moves out, and the player does not press it back as a modern one
      // does. PJ_BAROQUE_BOW_TIP (0.3) at the tip, as (share of the hair)^1.5)
      static const double kTipLight = knob("PJ_BAROQUE_BOW_TIP", 0.3);
      if (baroqueBow_ && kTipLight > 0 && bowAt_ >= 0 && legno_ == 0)
        pressure -= kTipLight * std::pow(std::clamp(bowAt_ / b.hairLength(), 0.0, 1.0), 1.5);
      pressure -= 0.24 * baroqueHold() * std::clamp((vel_[s] - 40) / 60.0, 0.0, 1.0);  // (the hold: the louder, the more is missing; the owner chose this much, twice the first try, 2026-12-31)
      static const double kBellPress = knob("PJ_BELL_PRESS", 0.25);
      pressure -= kBellPress * fallBy;
      pressure += askedWeight;
      // Bow-economy arm-weight compensation (PJ_BOW_SAVE_WEIGHT=1, OrchestraReview Violin & viola #4):
      // when PJ_BOW_SAVE slows the bow (saveF < 1) and draws nearer the bridge, add compensating arm weight
      // so held forte/ff notes keep their loudness within ~1 dB instead of dropping 2.5-3 dB (0: no added weight).
      static const double kSaveWeight = knob("PJ_BOW_SAVE_WEIGHT", 1.0);
      if (kSaveWeight > 0 && saveF < 1.0) pressure = std::min(1.25, pressure + 0.45 * kSaveWeight * (1.0 - saveF));
      if (shape_[s] == 2 && shapeLen_[s] > 0) pressure += 0.25 * std::exp(-std::pow((strokeT_[s] / shapeLen_[s] - 0.2) / 0.18, 2));  // (porte)
      static const double kTratto = knob("PJ_LEGNO_TRATTO_P", -0.1);
      if (legno_ == 1) pressure = std::min(pressure, kTratto);  // (tratto: the wood grips little: a whisper of the pitch)
      if (way) pressure = std::clamp(pressure + gesture_.lip * std::exp(-sinceSlur_ / std::max(1e-3f, gesture_.lipT)), -0.3, 1.4);
      // (a planned slide on one string, sulNext: the bow lighter as the finger slides, most at its middle, so the slide
      // is a join and not a glissando's whine; PJ_SUL_LIGHT of the pressure's window)
      static const double kLight = knob("PJ_SUL_LIGHT", 0.15);
      if (s == slideS_ && slideT_ < slideDur_) pressure -= kLight * std::sin(M_PI * slideT_ / slideDur_);
      // Contrabass G1 bow-change catch floor (PJ_CB_G1_BOWCHANGE=1, OrchestraReview L70): keep a
      // brief pressure floor across zero-velocity turnarounds on heavy E1/A1 strings (MIDI <= 45).
      // (measured 2026-12-20 as B2's above, v40/80/120 on E1 G1 A1 C2 E2 A2, off -> on: within -5 .. +2 % and 0.5 dB, 1 %
      // less on average: no gain shown on single held notes; left as it was heard)
      static const bool kCbTurn = knob("PJ_CB_G1_BOWCHANGE", 1) > 0;
      if (kCbTurn && &b.spec() == &kDoubleBassSpec && key_[s] <= 45 && sinceTurn_ < 0.045)
        pressure = std::min(1.25, pressure + 0.12 * (1.0 - sinceTurn_ / 0.045));
      // Violin/Viola/Cello bow-change slip-rate tail restraint (PJ_BOW_CHANGE_TAIL=1, Violin #8):
      // ease excess pressure transient over 35 ms on multi-band open-string or heavy (> 0.72) turnarounds
      // so open-D settles <= 5 c without starving single-contact fiddle/kontra open E5 into double-slip; 0: prior.
      static const bool kTurnTail = knob("PJ_BOW_CHANGE_TAIL", 1) > 0;
      if (kTurnTail && &b.spec() != &kDoubleBassSpec && b.bowBands() > 1 && !harm_[s] && sinceTurn_ < 0.035 &&
          (key_[s] == open_[s] || pressure > 0.72))
        pressure = std::max(-0.2, pressure - 0.10 * (1.0 - sinceTurn_ / 0.035));
      // Cello Schelleng Helmholtz bow-pressure window (PJ_CELLO_SCHELLENG=1, Cello #2): hold steady
      // cello strokes inside safe Helmholtz bounds so G2 v80 3 s and D5 v100 never slip regimes.
      static const bool kCelloSch = knob("PJ_CELLO_SCHELLENG", 1) > 0;
      if (kCelloSch && &b.spec() == &kCelloSpec && !harm_[s] && strokeT_[s] > 0.08 && !trem && legno_ == 0)
        pressure = std::clamp(pressure, key_[s] >= 72 ? 0.18 : 0.12, key_[s] >= 72 ? 0.88 : 0.92);
      // Cello elastic-bow stage-1 soft-low & loud-G2 catch stability (PJ_CELLO_SOFT_CATCH=1,
      // OrchestraReview L71): firm soft low catch (<= D3 at v <= 0.25, keeping a gentle steady
      // catch floor on C2..G2 so pp C2 holds period-1 Helmholtz lock) and ease loud G2 (v > 0.85).
      static const bool kCelloSoft = knob("PJ_CELLO_SOFT_CATCH", 1) > 0;
      if (kCelloSoft && &b.spec() == &kCelloSpec && !harm_[s] && !trem && legno_ == 0) {
        if (key_[s] <= 50 && v <= 0.25) {
          if (strokeT_[s] < 0.25) pressure += 0.08 * (1.0 - strokeT_[s] / 0.25);
          if (key_[s] <= 43) pressure += 0.10;
        } else if (key_[s] == 43 && v > 0.85) {
          pressure -= 0.06 * std::clamp((v - 0.85) / 0.15, 0.0, 1.0);
        }
      }
      // How fast the stroke starts: a soft key eases in over ~130 ms, a hard
      // one in ~12 ms (the hardness knob scales it); a change of direction
      // takes ~15 ms.
      const double attack = std::clamp((0.14 - 0.13 * v) * b.spec().attackScale * (isKontra ? 0.65 : 1.0) / hardness_, 0.006, 0.25);
      // The ear (BassSpec::slipEar): a cellist hears the string whistle on its surface (slipping
      // twice a period, under the least force the bow needs) and leans in; hears it crushed (caught
      // less than once a period) and eases. Judged over 4 periods (at least 25 ms), once the
      // stroke is under way (1.5 x its ease-in, at least 0.1 s after the key; 0.25 s after the bow
      // turned where its hair ran out: a change's own brief surface sound is not leaned against); held
      // through the note, let go between notes (lean_, in the window's units).
      if (const double ear = b.slipEar(); ear > 0 && !harm_[s] && !trem) {
        heardT_[s] += bdt;
        const double f = b.spec().strings[s].f0 * b.openLength(s) / b.length(s);
        static const double kEarPeriods = knob("PJ_SLIP_EAR_PERIODS", 4), kEarStep = knob("PJ_SLIP_EAR_STEP", 0.2);
        static const double kEarAfter = knob("PJ_SLIP_EAR_AFTER", 1.5), kEarTurn = knob("PJ_SLIP_EAR_TURN", 0.25);
        if (heardT_[s] >= 0.025 && heardT_[s] * f >= kEarPeriods) {
          const double rate = heardN_[s] / (heardT_[s] * f);
          // (after a landing the string settles from its light start, slipping twice a period a while by design (the bass's
          // A3 leaned in on it, pressed to its most and sounded its octave): the ear waits PJ_SLIP_EAR_LAND past it)
          static const double kEarLand = knob("PJ_SLIP_EAR_LAND", 0.1);
          // (it may still ease a crushed string meanwhile: the cello's C2, left pressed, slipped once in two periods)
          const bool settling = landed_[s] > 0 && strokeT_[s] <= landed_[s] + kEarLand;
          // (the elegant start's settling, PJ_BOW_GRACE: what the ear leant while the place drew in is let go once it has
          // (the double bass's A1, its weight held through the note, sounded 42 c flat), and the string judged anew)
          static const double kEarReset = knob("PJ_BOW_GRACE_EARRESET", 1);  // (the share let go: all; 0.5 left the A1 41 c flat)
          if (kEarReset > 0 && graceT_[s] > 0 && !graceHeard_[s] && strokeT_[s] > graceT_[s] + kEarLand) graceHeard_[s] = true, lean_[s] *= 1 - kEarReset;
          // (nor while the catch presses (PJ_BOW_CATCH): its weight is the player's own, meant; judged on it, the ear eased
          // the cello's soft C2 under the elastic bow to below its weight and left it slipping twice a period after)
          // (and the string set going anew, PJ_SLIP_EAR_RECATCH, is judged once that weight is off and it has settled)
          const bool catching = (catchT_[s] > 0 && strokeT_[s] < landed_[s] + catchT_[s]) || strokeT_[s] < reCatch_[s] + reCatchT(b) + kEarLand;
          // (PJ_SLIP_EAR_RECATCH_TURN, 0.1 s: after the bow's change the player listens for the string's speaking sooner than
          // it leans (kEarTurn): not caught then, it is set going anew at once (below), the lean left as it is (let go there,
          // the viola's open C, its lean found against its start's whistle, dipped its fundamental 120 ms longer a change).
          // The cello's E5 at v120 whistled from a change and was set going only 0.35 s after it. 0: at the ear's own time)
          static const double kReTurn = knob("PJ_SLIP_EAR_RECATCH_TURN", 0.1), kReOn = knob("PJ_SLIP_EAR_RECATCH", 0.8);
          if (!catching && kReOn > 0 && kReTurn > 0 && earN_[s] == 0 && sinceTurn_ > kReTurn && sinceTurn_ <= kEarTurn &&
              strokeT_[s] > std::max(0.1, kEarAfter * attack) && speed > 0.02) {
            const double rate = heardN_[s] / (heardT_[s] * f);
            ++earN_[s];
            if (rate > 1.12 && reShare_[s] > 0 && strokeT_[s] > reCatch_[s] + 0.3) reCatch_[s] = strokeT_[s], earOff_[s] = earWay_[s] = 0, earN_[s] = 0;
            static const bool kEarLog = knob("PJ_EAR_LOG", 0) > 0;
            if (kEarLog) std::fprintf(stderr, "ear string %d t %.3f rate %.2f turn %.3f set %d key %d vel %d on %.3f\n", s, strokeT_[s], rate, sinceTurn_, int(earN_[s] == 0), key_[s], vel_[s], since_[s]);
          } else if (!catching && strokeT_[s] > std::max(0.1, kEarAfter * attack) && sinceTurn_ > kEarTurn && speed > 0.02) {
            // (slipping more than once a period pressed over the most the string takes is crushed, not whistling: the
            // player feels the weight in the arm and eases. Leaning in there, the cello's C string at 16 bands went to
            // 3 slips a period at 1.5 x the most force; the one contact as it was)
            static const double kCrush = knob("PJ_SLIP_EAR_CRUSH", 1);
            // (PJ_SLIP_EAR_TRY, 1: told apart as a player does, by what the last move did: crushed only where leaning in
            // made it slip more; slipping twice a period under the weight with the lean not to blame (the start's catch let
            // go into a whistle, PJ_BOW_CATCH: the cello's D3 at v40 slipped 2.7 times a period through the note, eased each
            // time; and a steady double slip, exactly 2.00 at lean 0.8 and 1.0 alike, the ear swung between them for the
            // whole note) is a whistle, leaned against. 0: by the weight alone, as before)
            static const bool kTry = knob("PJ_SLIP_EAR_TRY", 1) > 0;
            const bool blame = !kTry || (earStep_[s] > 0 && rate > earRate_[s] + 0.1);
            const double was = lean_[s];
            // (PJ_SLIP_EAR_OFF, 1: slipping more than once a period and less than the whistle's twice, judged so twice in a
            // row, is no Helmholtz motion either: the string locked a quarter or a third sharp of its note (the cello's open G2
            // at v80, leaned in to its most against a starting whistle, went on at 1.25 slips a period, 118-122 Hz for 98;
            // its D5 at v100 at 1.23, near F#5), between the ear's two bands, and it was left so to the end. The player
            // hears the wrong note and tries, a step a judgement while it lasts: eases what it leaned in, or leans in from no
            // lean, and at the end of the way, or where the way crushed the string or set it whistling, turns the other.
            // 0: as before)
            static const bool kOff = knob("PJ_SLIP_EAR_OFF", 1) > 0;
            const bool off = kOff && rate > 1.12 && rate <= 1.4 && !settling;
            earOff_[s] = off ? earOff_[s] + 1 : 0;
            // (PJ_SLIP_EAR_OVER, 0.8: pressed over the most the string takes (the note's own weight and the lean past the
            // window's top) and caught less often than this a period, the string is crushed, eased as under 0.6. The cello's
            // E5 at v120, a whistle after a bow change leaned against to its most, went on at 0.61 slips a period, a crushed
            // half-rate creak, for the rest of the note: 0.6 is a cut between counts (10 of 16.5 periods in the ear's
            // 25 ms), not a crushed string's measure. 0.6: as before)
            static const double kOver = knob("PJ_SLIP_EAR_OVER", 0.8);
            const bool crushed = rate < 0.6 || (rate < kOver && pressure + lean_[s] > kCrush);
            // (a trial that crushed the string or set it whistling went the wrong way: the next one goes the other)
            if (earWay_[s] > 0 && crushed) earWay_[s] = -1;
            else if (earWay_[s] < 0 && rate > 1.4) earWay_[s] = 1;
            if (rate > 1.4 && b.bowBands() > 1 && pressure + lean_[s] > kCrush && blame) lean_[s] = std::max(-0.5 * ear, lean_[s] - kEarStep);
            else if (rate > 1.4 && !settling) lean_[s] = std::min(ear, lean_[s] + kEarStep);
            else if (crushed) lean_[s] = std::max(-0.5 * ear, lean_[s] - kEarStep);
            else if (earOff_[s] >= 2) {
              if (earWay_[s] == 0) earWay_[s] = lean_[s] > 0 ? -1 : 1;
              const double to = lean_[s] + earWay_[s] * kEarStep;
              if (to > ear + 1e-9 || to < -0.5 * ear - 1e-9) earWay_[s] = -earWay_[s];
              lean_[s] = std::clamp(lean_[s] + earWay_[s] * kEarStep, -0.5 * ear, ear);
            }
            // (PJ_SLIP_EAR_RECATCH, 0.8: the string set going anew. A string lost to Helmholtz motion does not come back
            // by leaning: the whistle after a bow change or a start, and the lock between once and twice a period, each
            // held over a range of weights, and the steps swung between them (the cello's E5 at v120: whistle, lock, whistle,
            // lock, then crushed at the most lean to the note's end; its G2 at v80 whistled 0.5 s at the most lean, then
            // locked). The player sets it going as at the start (the catch, PJ_BOW_CATCH: Guettler's attack wants more
            // weight than the motion running): PJ_SLIP_EAR_RECATCH of the pressure's units (x the catch's
            // share by instrument and velocity: the violin's half, none at pp) added and eased
            // out by a raised cosine over PJ_SLIP_EAR_RECATCH_T (0.08 s x (196 Hz / the lowest string)^0.5, as the catch),
            // judged again after it. When: not caught at the first judgement after the start, the bow's change or the last
            // setting going; PJ_SLIP_EAR_RECATCH_AFTER (4) judgements in a row neither once nor twice a period (the trials
            // above did not find it); a whistle at the most lean; a whistle that leaning in made worse under the window's
            // top. The lean is let go (kept when set going early after a bow change, PJ_SLIP_EAR_RECATCH_TURN). At most
            // once in 0.3 s. Measured on 1029 long cello notes (C2-C6, v40-127, three orders of velocities,
            // 0.3 s windows a 0.15 s step, the harmonic share under 0.8 with an 80 c tolerance), with the turn's listening
            // below: windows 168 -> 85, notes lost for two windows or more 19 -> 7, the longest loss 11 windows -> 3. 0: as
            // before)
            static const double kRe = knob("PJ_SLIP_EAR_RECATCH", 0.8);
            static const int kReAfter = int(knob("PJ_SLIP_EAR_RECATCH_AFTER", 4));
            const bool lost = earOff_[s] >= kReAfter || (rate > 1.4 && was >= ear - 1e-9 && lean_[s] >= ear - 1e-9) ||
                              (rate > 1.4 && blame && pressure + was <= kCrush);
            const bool first = earN_[s] == 0 && rate > 1.12 && !settling;
            ++earN_[s];
            if (kRe > 0 && reShare_[s] > 0 && (lost || first) && strokeT_[s] > reCatch_[s] + 0.3) {
              reCatch_[s] = strokeT_[s];
              earOff_[s] = earWay_[s] = 0, earN_[s] = 0;
              lean_[s] = 0;
            }
            earStep_[s] = lean_[s] - was, earRate_[s] = rate;
            static const bool kEarLog = knob("PJ_EAR_LOG", 0) > 0;  // (tests: the ear's judgements)
            if (kEarLog) std::fprintf(stderr, "ear string %d t %.3f rate %.2f pressure %.2f lean %.2f -> %.2f key %d vel %d on %.3f beta %.3f speed %.3f\n", s, strokeT_[s], rate, pressure, was, lean_[s], key_[s], vel_[s], since_[s], dist / b.length(s), speed);
          }
          heardN_[s] = 0;
          heardT_[s] = 0;
        }
        pressure = std::min(1.6, pressure + lean_[s]);
      }
      if (catchT_[s] > 0) {  // (held through the landing, so the weight lands on it; eased after)
        const double ct = strokeT_[s] - landed_[s];
        if (ct < catchT_[s]) pressure = std::min(1.6, pressure + catchP_[s] * (ct <= 0 ? 1.0 : 0.5 + 0.5 * std::cos(M_PI * ct / catchT_[s])));
      }
      if (const double rt = strokeT_[s] - reCatch_[s], reT = reCatchT(b); rt >= 0 && rt < reT) {  // (set going anew: the ear's)
        static const double kRe = knob("PJ_SLIP_EAR_RECATCH", 0.8);
        pressure = std::min(1.6, pressure + kRe * reShare_[s] * (0.5 + 0.5 * std::cos(M_PI * rt / reT)));
      }
      static const double kTurn = knob("PJ_ARCO_TURN", 0.015);
      double rise = trem ? 0.006 : strokeT_[s] < 3 * attack ? attack : kTurn;
      if (way && crossed_ && sinceSlur_ < 0.3) rise = std::clamp(kTurn * std::exp(-double(gesture_.firm)), 0.004, 0.08);
      // (The hair is laid on the string first, then drawn: the force is there
      // before the speed. Drawn before it grips, the string whistles.)
      static const double kLead = knob("PJ_ARCO_LEAD", 0.25);
      if (legno_ == 2) {
        // (col legno battuto: the wood struck, start(); no hair on the string)
      } else if (defer[s]) {
        dSpd[s] = speed;
        dDist[s] = dist;
        dPres[s] = pressure;
        dRise[s] = rise;
      } else {
        static const double kTrattoF = knob("PJ_LEGNO_TRATTO_F", 0.12);  // (tratto: the wood's grip, x the hair's force)
        const double force = (legno_ == 1 ? kTrattoF : 1.0) * b.bowForce(s, speed, dist, pressure, harmN_[s]);
        b.bow(s, dir_ * speed, force, dist, rise, std::max(0.004, kLead * rise));
        if (relEase() > 0) releaseEase(s, force, bdt);
        if (fall_[s] > 0) b.tap(s, fall_[s], 0.004 * (b.openLength(s) / 0.33), 0.0, true), fall_[s] = 0;  // (the bow set on: a pluck kept)
        speed_[s] = speed;
        dist_[s] = dist;
        fastest = std::max(fastest, speed);
      }
      // (the instrument's own vibrato, with no knob: the same finger travel is wider in cents on
      // the shorter string up the neck, to 3.5 x)
      // (a short note's, shortVib_: from 40 ms, the hand already moving; the deeper of the two)
      const double hs = kVibCarry && on_[s] ? std::max(since_[s], handSince_) : since_[s];
      // (PJ_STRING_VIB_GROW, 1: the hand's coming in as the singer's (the owner on it, 2026-12-07: "beautiful, exactly what
      // I wanted"; tried on the strings 2026-12-09): from its delay, PJ_STRING_VIB_START_C (0.5 c) doubling about every
      // tenth of PJ_STRING_VIB_RISE (0.5 s), then bending into the full width (jazzsinger.cc vibGrown's logistic), in place
      // of the 0.15 s ramp under the wheel's own 0.4 s bloom; 0: as before)
      static const bool kGrow = knob("PJ_STRING_VIB_GROW", 1) > 0;
      static const double kGrowRise = knob("PJ_STRING_VIB_RISE", 0.5), kGrowStart = knob("PJ_STRING_VIB_START_C", 0.5);
      const double lenK = vibLenK(b, s);
      double grown = std::clamp((hs - vibDelay_ - seatVibDelay_) / 0.15, 0.0, 1.0);
      if (kGrow) {
        // (from the director's delay; with no director, the wheel's own 0.3 s)
        const double u = std::clamp((hs - (cued_ ? vibDelay_ + seatVibDelay_ : 0.3)) / kGrowRise, 0.0, 1.0);
        const double width = kVibOwn * vibNatural() * lenK * vibScale_;  // (the full width, cents either way)
        if (u <= 0 || width <= 0) grown = 0;
        else if (width <= kGrowStart) grown = u;
        else {
          const double q = width / kGrowStart, r = std::log(q) + 3;
          auto curve = [&](double x) { return 1 / (1 + (q - 1) * std::exp(-r * x)); };
          grown = curve(u) / curve(1);
        }
      }
      handVib_[s] = std::max(vibScale_ * grown, shortVib_ * std::clamp(since_[s] / 0.04, 0.0, 1.0)) * dsVib_[s];
      const double own = kVibOwn * vibNatural() * lenK * (kGrow ? wheel : vib) * handVib_[s];
      // (the tuning by ear, Performer::setTuning: the ensemble's just intervals and the band's pull,
      // src/ensemble.cc retune, src/windear.cc; the violin, the viola and the cello, on a stopped
      // note: an open string is where it is, and so is a harmonic. PJ_STRING_EAR=0: tempered.)
      static const bool kEar = knob("PJ_STRING_EAR", 1) > 0;
      static const bool kBassToo = knob("PJ_STRING_EAR_BASS", 0) > 0;
      const bool hears = kEar && ear_ && (kBassToo || std::strcmp(inst_.name, "contrabass") != 0);
      // (tests, PJ_DS_DETUNE: cents more on a double stop's upper note, a mistuned interval to measure; 0)
      static const double kDetune = knob("PJ_DS_DETUNE", 0);
      double detune = 0;
      if (kDetune != 0 && ds_[s]) {
        bool upper = true, other = false;
        for (int t = 0; t < 4; ++t)
          if (t != s && ds_[t] && on_[t]) other = true, upper &= key_[t] < key_[s];
        if (other && upper) detune = kDetune;
      }
      // (the melody's expressive intonation, the director's kCueIntone: on a stopped single note, not a double stop's)
      const double lean = cued_ && !(ds_[s]) ? double(cue_.v[kCueIntone]) : 0.0;
      if (seatNoteCents_[s] != 0.0) seatNoteCents_[s] *= std::exp(-bdt / 0.5);
      aimCents_[s] = cents + own + 200 * roll_ + kTremor * wander_ * tremor_ + seatCents_ + seatNoteCents_[s] + (hears ? earCents_ : 0.0) + dsPure_[s] + detune + lean;
      // (A section's shaken bows: the string loses about a tenth of a period each time the bow turns, so its strokes add up
      // to a flat tone, 7 c under the bowed section from C3 to G4; the finger stops it that much higher. PJ_TREM_LOST: periods
      // lost per stroke, 0 as before 2026-12-28. Not the double basses, which lose less, nor a solo player, in tune.)
      static const double kTremLost = knob("PJ_TREM_LOST", 0.09);
      if (trem && kTremLost > 0 && seatId_ > 0 && (kBassToo || std::strcmp(inst_.name, "contrabass") != 0))
        aimCents_[s] += 1200 / M_LN2 * kTremLost * tremStrokes(inst_.name) / b.tunedHz(s);
      aimBase_[s] = aimCents_[s] - cents - own;
      // Old-time fiddle quick upward grace slide & open-string sympathetic drone (PJ_FIDDLE_SLIDE=1,
      // PJ_FIDDLE_DRONE=1; OrchestraReview Violin #20 / World #4): accented stopped fiddle notes scoop
      // up ~60 c over 38 ms, and adjacent open strings ring undamped on consonant melody notes; 0: prior.
      static const bool kFidSlide = knob("PJ_FIDDLE_SLIDE", 1) > 0;
      static const bool kFidDrone = knob("PJ_FIDDLE_DRONE", 1) > 0;
      double fidSlide = 0.0;
      if (&b.spec() == &kFiddleSpec && !harm_[s]) {
        if (kFidSlide && vel_[s] >= 85 && key_[s] - open_[s] >= 2 && strokeT_[s] < 0.038) {
          const double su = 1.0 - strokeT_[s] / 0.038;
          fidSlide = -60.0 * su * su;
        }
        // (the string below open, or it is no drone: one just stopped keeps the finger's damping)
        if (kFidDrone && s >= 1 && !on_[s - 1] && !b.stopped(s - 1) && key_[s] > open_[s] &&
            ((key_[s] - open_[s - 1]) % 12 == 0 || (key_[s] - open_[s - 1]) % 12 == 7))
          b.damp(s - 1, 0.0);
      }
      b.bend(s, key_[s] > open_[s] && !harm_[s] ? aimCents_[s] + tone_[s] + feel_[s] + fidSlide : 0.0);
      rel_[s].ringBend = key_[s] > open_[s] && !harm_[s] ? aimCents_[s] + tone_[s] + feel_[s] : 0.0;
    }
    // A double stop's bow: one stick, drawn at one speed (the mean of what each note's dynamics,
    // swell and the arm's drift ask), at one distance from the bridge (between theirs, their geometric
    // mean: each string then has its own share of its length, beta), with one tilt of the hair; each
    // string pressed as its note needs at that speed and place (its own pressure, Bass::bowForce), x
    // its share of the arm's weight (joinStop) and the arm's wandering tilt (6 %); a string the bow
    // has not reached yet waits (land_). All of it glides in with dsBlend_. Each note's evening by
    // ear (PJ_ARCO_EVEN, the bow-levels table: up to 6 dB more or less bow on a note the instrument
    // answers weakly or boomingly) stays its own: it stands for how a player balances the two notes
    // with the bow's angle, weight and tilt. (With one speed for both the model's own unevenness came
    // through: A4 and C5 11 dB apart where alone they are 6.)
    // The cello's: one speed for both, evened by the mean of what the two notes ask (PJ_DS_EVEN, 0: the share of each note's own
    // evening beyond that mean): two speeds under one bow drove one string harder than it takes and knocked the pitches about,
    // up to 7 c between D2 and Bb2 (3.6 with one), a beating no finger is quick enough to follow (the owner, 2026-12-29: "less beating").
    if (anyDs) {
      static const double kLead = knob("PJ_ARCO_LEAD", 0.25), kWander = knob("PJ_DS_WANDER", 0.06);
      static const double kEvenOwn = knob("PJ_DS_EVEN", 0);
      const bool oneSpeed = tunesByBeats(b.spec());
      double sp = 0, lg = 0, tl = 0, lgEven = 0;
      int n = 0, keys[4], str[4];
      for (int s = 0; s < 4; ++s)
        if (defer[s] && ds_[s]) {
          sp += dSpd[s] / dEven[s];
          lgEven += std::log(dEven[s]);
          lg += std::log(dDist[s]);
          tl += dTilt[s];
          keys[n] = key_[s];
          str[n++] = s;
        }
      double side[4] = {};
      for (int i = 0; i < n; ++i) {
        int r = 0;
        for (int j = 0; j < n; ++j) r += keys[j] < keys[i];
        side[str[i]] = n > 1 ? 1 - 2.0 * r / (n - 1) : 0.0;
      }
      for (int s = 0; s < 4; ++s) {
        if (!defer[s]) continue;
        const double w = dsBlend_[s];
        const double shSp = n ? sp / n : dSpd[s], shDist = n ? std::exp(lg / n) : dDist[s], shTilt = n ? tl / n : dTilt[s];
        const double evened = oneSpeed && n ? std::exp(lgEven / n + kEvenOwn * (std::log(dEven[s]) - lgEven / n)) : dEven[s];
        const double spd = dSpd[s] + w * (shSp * evened - dSpd[s]);
        const double dist = dDist[s] * std::pow(shDist / dDist[s], w);
        const double bal = 1 + w * (dsBal_[s] * (1 + kWander * dsTilt_ * side[s]) - 1);
        b.setBowTilt(s, dTilt[s] + w * (shTilt - dTilt[s]));
        if (land_[s] <= 0) {
          b.bow(s, dir_ * spd, bal * b.bowForce(s, spd, dist, dPres[s], harmN_[s]), dist, dRise[s], std::max(0.004, kLead * dRise[s]));
          if (fall_[s] > 0) b.tap(s, fall_[s], 0.004 * (b.openLength(s) / 0.33), 0.0, true), fall_[s] = 0;
        }
        speed_[s] = spd;
        dist_[s] = dist;
        fastest = std::max(fastest, spd);
      }
    }
    // The bow has a length (~55 cm of hair): used up, it turns.
    travel_ += fastest * bdt;
    if (bowAt_ >= 0) {  // (its contact along the hair moving with it: Bass::setBowAt)
      bowAt_ = std::clamp(bowAt_ + dir_ * fastest * bdt, 0.02, b.hairLength() - 0.02);
      b.setBowAt(bowAt_);
    }
    if (turned) travel_ = 0;
    sinceTurn_ += bdt;
    // Where the bow turns on a held stroke (PJ_BOW_SHARE, 1): where the director planned the stroke's length
    // (kCueBowLeft), the bow is shared out over it, as a player plans it: the bow it will take (used so far, and the
    // rest at its speed lately) in as few equal parts as the bow allows, each turn where its part is used, not where
    // the hair runs out (that was the player's draw of how much bow it uses, 85-100 %, and the speed: one turn
    // anywhere from a third to the whole of a note). A section's players begin theirs at their own places on the bow,
    // so they still turn apart.
    static const bool kShare = knob("PJ_BOW_SHARE", 1) > 0;
    bowSpeed_ += (fastest - bowSpeed_) * std::min(1.0, bdt / 0.1);
    double turnAt = seatBow_ * b.strokeLength();
    if (kShare && bowLeft_ >= 0) {
      const double total = travel_ + bowSpeed_ * bowLeft_;
      const double parts = std::max(1.0, std::ceil(total / turnAt - 1e-9));
      if (parts > 1) turnAt = total / parts;
      bowLeft_ = std::max(0.0, bowLeft_ - bdt);
    }
    bool turnNow = travel_ > turnAt && !trem;
    // Staggered (PJ_BOW_STAGGER): a section's player does not change its bow with another's: one of its section changed
    // within PJ_BOW_STAGGER_GAP s (0.04), or its stand's other player within PJ_BOW_STAGGER_STAND s (0.15), it draws on
    // a little longer, up to PJ_BOW_STAGGER_SLACK (0.12) more of its share of the bow (and never past the hair's end),
    // the section's changes falling apart (as the players watch their stand and hear their section; the board shows
    // each change as of the block's start, so the render is the same however its players are computed)
    static const bool kStaggerOn = knob("PJ_BOW_STAGGER", 1) > 0;
    if (turnNow && kStaggerOn && board_ && standIdx_ >= 0) {
      static const double kGap = knob("PJ_BOW_STAGGER_GAP", 0.04), kStand = knob("PJ_BOW_STAGGER_STAND", 0.15),
                          kSlack = knob("PJ_BOW_STAGGER_SLACK", 0.12);
      const bool hard = travel_ > turnAt * (1 + kSlack) || travel_ > 0.98 * b.strokeLength();
      bool busy = false;
      for (size_t j = 0; j < board_->last.size() && !busy; ++j) {
        if (int(j) == standIdx_) continue;
        const double ago = clockS_ - board_->last[j];
        busy = ago < kGap || (int(j) == (standIdx_ ^ 1) && ago < kStand);
      }
      if (busy && !hard) turnNow = false;
    }
    if (turnNow) {
      turnBow();
      static const bool kLog = knob("PJ_BOW_LOG", 0) > 0;  // (the bow changes, for the tests)
      if (kLog) say(stderr, "bowturn %.0f Hz %p %.3f key %d\n", b.spec().strings[0].f0, (void*)this, sinceAny_, note_);
    }
    m_.process(out + i, m);
    {  // (PJ_BOW_PITCH_EAR_LOUD: the sound's power under the chin and the aim that made it, eased alike ~4 ms: intone)
      static const bool kLoudEar = knob("PJ_BOW_PITCH_EAR_LOUD", 1) > 0;
      if (kLoudEar) {
        double p = 0;
        for (int j = 0; j < m; ++j) p += double(out[i + j]) * out[i + j];
        const double k = 1 - std::exp(-bdt / 0.004);
        loudPow_ += k * (p / m - loudPow_);
        for (int s = 0; s < 4; ++s) aimEased_[s] += k * (aimCents_[s] - aimEased_[s]);
      }
    }
  }
}


std::vector<bool> planBassSlaps(const std::vector<BassSlapNote>& notes, int div, long barTicks, uint64_t seed) {
  std::vector<bool> slap(notes.size(), false);
  static const double kMode = knob("PJ_BASS_SLAP", 1);
  if (kMode < 0.5 || kMode > 1.5 || notes.empty()) return slap;  // (2: the velocity decides, in the player)
  // Upright ballad slap restraint (PJ_BASS_BALLAD_NOSLAP=1, OrchestraReview Guitars p.2080): suppress
  // rockabilly/swing fingerboard slaps in lyrical jazz ballads even when stored at double-time BPM; 0 restores prior.
  if (knob("PJ_BASS_BALLAD_NOSLAP", 1) > 0 && balladPiece()) return slap;
  static const int kMin = std::max(1, int(knob("PJ_BASS_SLAP_MIN", 2))), kMax = std::max(kMin, int(knob("PJ_BASS_SLAP_MAX", 16)));
  static const double kSlow = knob("PJ_BASS_SLAP_BPM", 100);
  const long bar = barTicks > 0 ? barTicks : 4L * div;
  Rng rng(seed);
  auto wait = [&] { return kMin + std::min(kMax - kMin, int(0.5 * (rng.uniform() + 1) * (kMax - kMin + 1))); };
  // Each bar's loudest note and median (the part's own accents).
  std::vector<int> barMax, barMed;
  for (size_t i = 0; i < notes.size();) {
    const long b = notes[i].tick / bar;
    size_t j = i;
    std::vector<int> v;
    for (; j < notes.size() && notes[j].tick / bar == b; ++j) v.push_back(notes[j].vel);
    std::sort(v.begin(), v.end());
    for (size_t k = i; k < j; ++k) {
      barMax.push_back(v.back());
      barMed.push_back(v[v.size() / 2]);
    }
    i = j;
  }
  // Strong: among the part's loudest quarter, and loud in itself (86: the file's 100 or so, as
  // the velocities arrive here, scaled for the room).
  std::vector<int> all;
  for (const BassSlapNote& n : notes) all.push_back(n.vel);
  std::sort(all.begin(), all.end());
  const int strong = std::max(86, all[all.size() * 3 / 4]);
  long allowed = (notes[0].tick / bar + wait()) * bar;  // (not straight away: the first after a wait too)
  long soonest = 0;  // (a crash's occasion: the shortest wait after the last slap)
  for (size_t i = 0; i < notes.size(); ++i) {
    const BassSlapNote& n = notes[i];
    if (n.key > 67) continue;
    if (n.bpm < kSlow - 0.05) continue;  // (a file's 100 is 99.9999)
    // With a crash and the band at forte, any note may be slapped once the shortest wait is over.
    const bool occasion = n.crashForte && n.tick >= soonest;
    if (!occasion && (n.tick < allowed || n.vel < strong || n.vel < barMax[i])) continue;
    // A flat bar (its loudest is its median): only its first strong note.
    if (!occasion && barMax[i] <= barMed[i]) {
      bool first = true;
      for (size_t k = i; k-- > 0 && notes[k].tick / bar == n.tick / bar;)
        if (notes[k].vel >= n.vel && notes[k].tick < n.tick) first = false;
      if (!first) continue;
    }
    long next = -1;  // (time to ring: an eighth to the next onset)
    for (size_t k = i + 1; k < notes.size() && next < 0; ++k)
      if (notes[k].tick > n.tick) next = notes[k].tick;
    if (next >= 0 && next - n.tick < div / 2) continue;
    slap[i] = true;
    for (size_t k = i + 1; k < notes.size() && notes[k].tick == n.tick; ++k) slap[k] = true;  // (a double stop: both)
    allowed = (n.tick / bar + wait()) * bar;
    soonest = (n.tick / bar + kMin) * bar;
  }
  return slap;
}

}  // namespace pajupilli
