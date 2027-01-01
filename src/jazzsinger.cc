#include "jazzsinger.h"
#include "singerstyle_data.h"

#include "band.h"
#include "keysvideo.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cmath>
#include <chrono>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <string>

#include <sys/wait.h>
#include <thread>
#include <tuple>
#include <unistd.h>

#include "knob.h"
#include "lyrics_iberian.h"
#include "lyrics_hindi.h"
#include "sing_hindustani.h"
#include "lyrics_russian.h"
#include "sing_russian.h"
#include "lyrics_westafrican.h"
#include "sing_westafrican.h"
#include "sing_soul.h"
#include "sing_tarab.h"
#include "lyrics_arabic.h"
#include "lyrics_zh.h"
#include "lyrics_ja.h"
#include "sing_japan.h"
#include "sing_iberia.h"
#include "sing_registers.h"
#include "singerdelivery_data.h"
#include "sing_formant.h"
#include "lyrics_finnic.h"
#include "lyrics_bantu.h"
#include "rng.h"
#include "singer_data.h"
#include "singerdyn_data.h"
#include "singerintone_data.h"
#include "singervowel_data.h"
#include "vibwheel.h"
#include "puhuja/puhuja.h"
#include "puhuja/langreader.h"
#include "maqam.h"

namespace pajupilli {

namespace {

using puhuja::Ph;
using puhuja::Synth;

constexpr double kFs = 48000;
constexpr double kLn10 = 2.302585092994046;  // (10^x as exp(kLn10 x): a decibel value to a gain without std::pow)
// Where the voice holds its pitch (measured, the male voice with the tightened controller: the
// middle of every vowel within 13 c from D2 to C4; above, the folds leave the pitch asked).
// The voices (the author, 2026-11-26: the folds' mass chosen by the singer's range, and changed in a
// controlled way to get higher). From bass to soprano the folds are shorter and lighter (a bass's
// about 21 mm, a baritone's 19.5, a tenor's 18.4; a contralto's 16.6, a mezzo's 16.0, a soprano's
// 14.9, and thinner): `mass` x the model's fold mass. Above the voice's first passaggio (kneeHz)
// less and less of the fold swings, in the end its thin edge alone: the mass x (kneeHz / pitch)^
// power from there up (puhuja's setFoldMass; a countertenor is a man's folds swinging at their
// edges almost from the bottom of his range). tractCm: the tract longer (+) or shorter (-) than the
// speaker's, with the low larynx. lo .. hi: the range it is given parts in (MIDI keys).
// woman: where the voice lies between puhuja's male voice (0) and its female one (1) (the author,
// 2026-11-26: a woman's whole head is smaller, the nasal cavities too; and it is a continuum: a
// soprano a little past the usual woman, 1.1 female - 0.1 male, a mezzo the woman herself, an alto
// 0.9; the men likewise, a bass a little past the usual man). puhuja's female voice has the
// resonances 12 to 15 % higher, her glottal chink, nasal passage and output; tractCm then only
// trims the length.
// The registers (the author's table, 2026-11-26): each voice has a chest range, a crossover zone
// between two pivots and a head range above it:
//   bass       chest E2-G3,  crossover G3-C4,  head C4-F4      baritone  G2-B3,  B3-E4,  E4-A4
//   tenor      chest C3-D4,  crossover D4-G4,  head G4-C5      contralto F3-G4,  G4-C5,  C5-F5
//   mezzo      chest A3-B4,  crossover B4-E5,  head E5-A5      soprano   C4-D5,  D5-G5,  G5-C6
// kneeHz is the lower pivot (the primo passaggio: to there the whole fold swings), knee2Hz the
// upper (the secondo); through the zone the mass falls as (kneeHz / pitch)^2, the stiffness no
// longer growing, and above it as (knee2Hz / pitch)^1.5. The whole fold has to carry the pitch up
// to the lower pivot, so a voice whose chest goes higher has lighter folds: the model's folds at
// mass 1 hold to about D4, at 0.5 to G#4, at 0.25 to C5 (measured), hence the women's 0.45 to
// 0.18 here, lighter than their anatomy alone says. (An earlier search of mass, pivot and power,
// -singer-voices, found every setting tried singing every note, the misses a few cents apart.)
// Order is a file format: src/singer_data.h keys rows by index 0..8 into kVoices[].
// Do not reorder or insert into the middle without regenerating src/singer_data.h.
struct VoiceType { const char* name; int lo, hi; float mass, kneeHz, power, tractCm; float woman = 0; float knee2Hz = 0; };
const VoiceType kVoices[] = {
    // (a basso profondo: the longest and heaviest folds, the longest tract; down to A1)
    {"profondo", 33, 57, 1.4f, 165, 2.0f, 1.4f, -0.15f, 220},
    {"bass", 40, 65, 1.15f, 196, 2.0f, 0.9f, -0.1f, 262},
    {"baritone", 38, 67, 1.0f, 247, 2.0f, 0.6f, 0, 330},
    // (the tenor's folds lighter and his register change lower, 2026-11-28: he was the roughest of the voices, the
    // period's change from one cycle to the next 4 % against the soprano's 1 %, the author's ear: "tenor is a
    // little raspy". Measured on a song, lighter folds and a lower change were both smoother, heavier and higher
    // both rougher (research/tenor_rasp.md). The author: "try reduce fold mass, perhaps 0.75 is ok ... register
    // knee ... do it". The mass 0.8 x 0.75; the change at 294 and 392 Hz x 0.8.)
    {"tenor", 48, 72, 0.6f, 235, 2.0f, 0.2f, 0.1f, 314},
    {"countertenor", 52, 76, 0.9f, 165, 2.0f, 0.2f, 0.1f, 220},
    {"contralto", 53, 77, 0.45f, 392, 2.0f, 0.6f, 0.9f, 523},
    {"mezzo", 57, 81, 0.28f, 494, 2.0f, 0.4f, 1.0f, 659},
    {"soprano", 60, 84, 0.16f, 587, 2.0f, 0.3f, 1.1f, 784},
    {"coloratura", 60, 89, 0.18f, 622, 2.0f, 0.2f, 1.15f, 831},
};
constexpr int kNVoices = int(sizeof(kVoices) / sizeof(kVoices[0]));
static_assert(kNVoices == 9, "kVoices count matches src/singer_data.h indices 0..8");
constexpr int kMapPad = 4;  // (the tension is learnt this many semitones past the range, both ways)

double knobD(const char* name, double def) { return knob(name, def); }

int voiceIndex(const std::string& name) {
  for (int vi = 0; vi < kNVoices; ++vi)
    if (name == kVoices[vi].name || (name == "alto" && std::strcmp(kVoices[vi].name, "contralto") == 0) ||
        (name == "basso-profondo" && std::strcmp(kVoices[vi].name, "profondo") == 0)) return vi;
  return -1;
}

bool headOwn() {
  static const bool on = knobD("PJ_SINGER_HEAD_OWN", 0) > 0 || knobD("PJ_SINGER_HEAD_Q", 5) != 5;
  return on;
}

bool plateOn() {
  static const bool on = knobD("PJ_SINGER_PLATE_DB", -99) > -90;
  return on;
}

// Fill unread keys in a per-key table by linear interpolation between measured neighbours
// (clamping at the ends); leaves placeholders untouched only if no key was measured.
void fillMissing(std::vector<float>& v, const std::vector<char>& ok) {
  const int n = int(v.size());
  int prev = -1;
  for (int k = 0; k < n; ++k) {
    if (!ok[size_t(k)]) continue;
    if (prev < 0) {
      for (int j = 0; j < k; ++j) v[size_t(j)] = v[size_t(k)];
    } else if (k - prev > 1) {
      for (int j = prev + 1; j < k; ++j) {
        const float u = float(j - prev) / float(k - prev);
        v[size_t(j)] = v[size_t(prev)] + u * (v[size_t(k)] - v[size_t(prev)]);
      }
    }
    prev = k;
  }
  if (prev >= 0)
    for (int j = prev + 1; j < n; ++j) v[size_t(j)] = v[size_t(prev)];
}

int holdBreathCount(double len, double holdMost, int parts = 1) {
  if (holdMost <= 0 || len <= holdMost) return 0;
  const double factor = parts > 1 ? 1.0 + 0.5 * (parts - 1) / double(parts) : 1.0;
  return std::max(1, int(std::ceil(len * factor / holdMost)) - 1);
}

Ph phOf(char c) {
  switch (c) {
    case 'd': return Ph::D;
    case 'b': return Ph::B;
    case 't': return Ph::T;
    case 'p': return Ph::P;
    case 'k': return Ph::K;
    case 'g': return Ph::G;
    case 'l': return Ph::L;
    case 'w': return Ph::W;
    case 'j': return Ph::J;
    case 'n': return Ph::N;
    case 'm': return Ph::M;
    case 's': return Ph::S;
    case 'z': return Ph::Z;
    case 'S': return Ph::SH;
    case 'r': return Ph::R;
    case 'I': return Ph::IH;
    case 'v': return Ph::VV;
    case 'h': return Ph::H;
    case 'f': return Ph::F;
    case 'R': return Ph::ER;
    case 'a': return Ph::AA;
    case 'u': return Ph::U;
    case 'o': return Ph::O;
    case 'i': return Ph::I;
    case 'e': return Ph::E;
    case '@': return Ph::Schwa;
    default: return Ph::Stop;
  }
}

const char* spell(char nucleus) {
  switch (nucleus) {
    case 'a': return "ah";
    case 'u': return "oo";
    case 'o': return "oh";
    case 'i': return "ee";
    case 'e': return "eh";
    case '@': return "a";
    case 'E': return "ey";
    case 'l': return "l";
    case 'n': return "n";
    case 'm': return "m";
    case 'I': return "ih";
    case 'Y': return "oy";
    case 'W': return "ow";
    case 'R': return "er";
    default: return "?";
  }
}

// The voice as the singer uses it: puhuja's default speaker (string folds, line tract), with the
// singer's pitch control and larynx.
const VoiceType* gVoiceTry = nullptr;  // (the practice: a voice's folds being tried out)
// The alternation of the folds' cycles that gives a voice its subharmonic (voice(), below). 0.24 puts the
// partial at half the pitch 21 dB under the soprano's fundamental (0.12: 26 dB, 0.06: 32 dB; measured on a
// song's long notes), and one at 1.5 times the pitch as strong. It also flattens the pitch, by the square of
// the alternation (7 cents at 0.12, 30 at 0.24), which the singer aims above (subCents).
double subOf(const VoiceType& vt) {
  static const double kSub = knobD("PJ_SINGER_SUB", -1);
  return kSub >= 0 ? kSub : !std::strcmp(vt.name, "soprano") ? 0.0014 : 0.0;  // (about -45 dB, the middle of C4 to C6 at forte; the author: "remove the subharmonic or put it at -45 db", after hearing -20. 0.0135 until 2026-12-25: by now -28, and -18 to -22 on F#4 to C#5)
}
double subCents(const VoiceType& vt, double grit = 0) { const double x = subOf(vt) + grit; return 520 * x * x; }  // (grit: a delivery's growl, src/sing_registers.h)

// The trained throat by the school (research/singer_head_resonance.md, its candidate A). The owner, 2026-12-08, of
// the songs before and with it: "A is better for me for mezzo", then "all are good, A, B and without head resonances
// (for some folk singing etc. where classical 'bel canto' is not needed)". So the classical schools sing with it
// (JazzSinger::throat) and jazz, folk and the traditions' own manners with the plain throat. PJ_SINGER_THROAT: 1 every
// school, 0 none; not set: by the school. (B: research/singer_head_resonance.md's knobs on top.)
// With the throat the three openings towards "ah" are half what they were (the vowels kept apart: the ring now
// carries the closed ones): PJ_SINGER_AH 0.1 for 0.2, PJ_SINGER_CLASSICAL_OPEN 0.15 for 0.3, PJ_SINGER_HEAD_OPEN
// 0.05 for 0.1; a knob set says its value for every school.
double throatKnob() {
  static const double k = knobD("PJ_SINGER_THROAT", -1);
  return k;
}
double ahOf(bool throat) {
  static const double k = knobD("PJ_SINGER_AH", -1);
  return k >= 0 ? k : throat ? 0.1 : 0.2;
}
double classicalOpenOf(bool throat) {
  static const double k = knobD("PJ_SINGER_CLASSICAL_OPEN", -1);
  return k >= 0 ? k : throat ? 0.15 : 0.3;
}
double headOpenOf(bool throat) {
  static const double k = knobD("PJ_SINGER_HEAD_OPEN", -1);
  return k >= 0 ? k : throat ? 0.05 : 0.1;
}

void voice(Synth& s, const VoiceType& vt, const std::vector<float>* map, float larynxCm = 0, double throat = 0, double nose = 0, double twang = 0) {
  static const bool kWoman = knobD("PJ_SINGER_WOMAN", 1) > 0;
  static const float kBlendAdd = float(knobD("PJ_SINGER_BLEND_ADD", 0));  // (a trial knob: the voice moved along the male-female line)
  if (vt.woman != 0 && kWoman) s.setVoiceBlend(vt.woman + kBlendAdd);
  s.setCarrier(puhuja::Carrier::String);
  s.setFormantMotion(puhuja::FormantMotion::Planned);
  s.setTract(puhuja::Tract::Line);
  s.setSpellingRules(false);
  s.setFricationGain(4.5f);
  s.setDarkL(true);
  s.setAspiration(true);
  s.setEnglish(true);  // (the English vowels and consonants, also for a bare vowel; another language's words: off, where its settings are put)
  s.setSungPhrase(true);
  // (the ear: 0.2 of the error a cycle, learning wherever the folds swing at all; the speaker's
  // 98 cm^3/s never engaged at sung pitches. It was 0.6: in running notes that overshot after
  // every change of note; measured on a soprano line 2026-11-26, the median miss 20 c at 0.6,
  // 12 c at 0.3, 9 c at 0.15, 16 c at 0.05)
  static const float kShare = float(knobD("PJ_SINGER_EAR", 0.2)), kVib = float(knobD("PJ_SINGER_EAR_VIB", 0.5));
  // (PJ_SINGER_EAR_VIB 0.5, from 3, with PJ_SINGER_EAR_FLOW below, 2026-12-07: a soft note on a fifth of the breath
  // swings the flow by 1.4 to 2.3 cm^3/s only and its mean is under 5, so the ear neither timed nor corrected it:
  // the baritone's A3 71 to 85 cents flat from pp down, the mezzo's A4 26 to 72. With both: within 2 cents on
  // every mark of the ladder pppp .. ffff.)
  // A low voice's ear by the clock (the author, 2026-11-28: "debug baritone tuning"). The share is per cycle of
  // the folds, so a correction that takes the soprano 8 ms at 600 Hz takes the baritone 40 ms at 110 Hz: his short
  // notes (0.15 to 0.2 s), begun 50 to 150 cents off after a consonant, were still 10 to 30 cents off through
  // their middle; the worst tenth of them missed by 17.6 c against her 9.7 c (the song's sustained notes: 2 to 3 c
  // for both). PJ_SINGER_EAR_HZ: a man's share is raised so that it corrects as much in a second as PJ_SINGER_EAR
  // does at this pitch, taken at the middle of his range and at most 0.5 (328 Hz: baritone 0.35, tenor 0.24,
  // bass 0.37, profondo 0.49). 0, the default: every voice's share the same. The women's voices are left as they are.
  // (Measured on a song, by autocorrelation, at 328: the baritone's miss 2.7 c median and 11.9 c worst tenth without,
  // 2.1 and 8.2 with; his short notes' worst tenth 17.6 and 10.4; the vowels 0.3 to 0.5 dB less clean; the tenor
  // the same either way. Small and not heard by anyone yet, so it is off.)
  static const float kEarHz = float(knobD("PJ_SINGER_EAR_HZ", 0));
  float share = kShare;
  // (the tenor's ear at half, the author 2026-11-28: "use pitch controller at half"; PJ_SINGER_EAR_TENOR, a share of PJ_SINGER_EAR)
  static const float kEarTenor = float(knobD("PJ_SINGER_EAR_TENOR", 0.5));
  if (!std::strcmp(vt.name, "tenor")) share *= kEarTenor;
  if (kEarHz > 0 && vt.woman < 0.5f && kShare > 0 && kShare < 0.5f) {
    const float mid = float(440 * std::exp2((0.5 * (vt.lo + vt.hi) - 69) / 12.0));
    if (mid < kEarHz) share = std::min(0.5f, 1 - std::pow(1 - kShare, kEarHz / mid));
  }
  s.setPitchControl(share, kVib);
  // (the controller times the voice's cycles from a mean flow of PJ_SINGER_EAR_FLOW, 0.5, on: the speaker's 5 left a
  // pianissimo's small flow without it)
  static const float kEarFlow = float(knobD("PJ_SINGER_EAR_FLOW", 0.5));
  s.setPitchFlowMin(kEarFlow);
  static const float kColourHz = float(knobD("PJ_SINGER_COLOUR_HZ", 1200));
  s.setTiltHz(kColourHz);
  // (the larynx low and still: 0.6 cm longer a tract, no rise in s k g r; to be set by ear)
  static const float kLarynxLow = float(knobD("PJ_SINGER_LARYNX_LOW", 0.6)), kLarynxRaise = float(knobD("PJ_SINGER_LARYNX_RAISE", 0));
  // (PJ_SINGER_THROAT_LOW: with the trained throat, PJ_SINGER_THROAT, the larynx this much lower still, cm; a woman's less)
  static const float kThroatLowCm = float(knobD("PJ_SINGER_THROAT_LOW", 1.0));
  const float kThroatLow = throat > 0 ? kThroatLowCm : 0.0f;
  s.setLarynx(vt.tractCm + (kLarynxLow - 0.6f) + larynxCm + kThroatLow * (1 - 0.13f * std::clamp(vt.woman, -0.2f, 1.2f)), kLarynxRaise);
  static const float kMassX = float(knobD("PJ_SINGER_FOLD_MASS", 1)), kPower = float(knobD("PJ_SINGER_FOLD_POWER", 0));
  static const float kKneeX = float(knobD("PJ_SINGER_KNEE_X", 1)), kPower2 = float(knobD("PJ_SINGER_FOLD_POWER2", 1.5));
  s.setFoldMass(vt.mass * kMassX, vt.kneeHz * kKneeX, kPower > 0 ? kPower : vt.power, vt.knee2Hz * kKneeX, kPower2);
  // The tenor's folds thicken where they meet (2026-11-29, the author's idea: "when the voice cords hit together,
  // perhaps they could move the energy to thickening and then this thickening could release energy for getting
  // out of the closed situation"; of the render with 1 / 600 Hz / 0.2: "I like"). His vowels 2.6 dB cleaner, the
  // worst tenth of his pitch misses 40 -> 34 c, 2.5-5 kHz 3.3 dB less. Only he: the baritone does not change with
  // it, and the soprano is spoilt by a thickening that rings in her sung range (src/puhuja/CHANGES.md).
  // Since 2026-12-13 the others thicken too, by puhuja's knobs (1 at 1200 Hz, the women 2400: above their sung
  // pitch; owner, of Gute Nacht and Abide with me off / on: "bulge is ok").
  // PJ_SINGER_BULGE (the tenor's share; 0: none), PJ_SINGER_BULGE_HZ, PJ_SINGER_BULGE_ZETA.
  static const float kBulge = float(knobD("PJ_SINGER_BULGE", 1)), kBulgeHz = float(knobD("PJ_SINGER_BULGE_HZ", 600)), kBulgeZeta = float(knobD("PJ_SINGER_BULGE_ZETA", 0.2));
  s.setFoldBulge(!std::strcmp(vt.name, "tenor") ? kBulge : -1.0f, kBulgeHz, kBulgeZeta);  // (the others: puhuja's knobs, 1 at 1200 Hz / the women 2400, on since 2026-12-13)
  // The singers' folds stiffer in their layers' coupling than speech's (2026-12-14): puhuja's merge of 2026-12-13
  // took STRING_SHEAR 6.508 -> 2, fitted to speech; in song the folds' oscillation then died in the middle of a
  // phrase (Apres un reve's soprano silent 8.5 -> 12.7 s, 17 notes of the first minute, the mezzo 2) or never set in
  // on a soft phrase start. The owner: "feel free to separate singers from speakers". PJ_SINGER_FOLD_SHEAR_X: the
  // singers' coupling x this over puhuja's (STRING_SHEAR); 1: as puhuja has it. Swept 2, 2.5, 3, 4, 5, 6.508: from 2.5
  // up no silent note in the soprano's 24 s or the mezzo's minute (2: 7 and 2), Gute Nacht's bursts 13 -> 6 from 3;
  // the held notes' evenness worse with every step up (nine voices 3.3, 4.9, 5.8, 6.9, 7.9), so the least that
  // sings: 2.5, x 1.25. The countertenor kept puhuja's 2: stiffer, he sang his top
  // D5 flat, 48-83 c at 2.5, 182 c at 3.
  // 2026-12-24: an absolute coupling (Synth::setFoldShearTo), no longer a multiple of speech's. Puhuja's went 2 -> 5.2 (the
  // woman 3.5) for speech, and x 1.25 the men sang at 6.5: a baritone's opening F4 at p 26 dB under the rest and 224 c
  // flat, his F3 with every second cycle stronger (the half pitch 9 dB under), the countertenor's C#5 and E5 cracked.
  // Three note sequences at p, mf and f, the notes silent, over 15 c off or with the half pitch over -25 dB: the four men
  // 15 of 366 at 6.5, 6 at 3.5; the countertenor 20 of 78 at 5.2, 10 at 2.5. (Chosen by a sweep, the men 4.2, 3.5, 3, 2.5,
  // he 3, 2.5, 2, 1.5, least at these, 1.5 far worse; its pitch was read at the vibrato's edge, so only the ends are
  // counted again.) The women as they were (4.375: 2.5 and 3 gave the soprano period doubling).
  static const float kFoldShear = float(knobD("PJ_SINGER_FOLD_SHEAR", 3.5)), kFoldShearW = float(knobD("PJ_SINGER_FOLD_SHEAR_W", 4.375)),
                     kFoldShearCt = float(knobD("PJ_SINGER_FOLD_SHEAR_CT", 2.5));
  s.setFoldShearTo(!std::strcmp(vt.name, "countertenor") ? kFoldShearCt : vt.woman >= 0.5f ? kFoldShearW : kFoldShear);
  // The cycles' own variation (2026-12-18): puhuja's per-cycle shimmer, a 2.8 % step of the lung pressure at every
  // closure (LARYNX_CYCLE_SHIMMER, fitted to speech; a woman's voice has none), is taken up by a man's folds under D3
  // into 3 to 7 % jitter from one cycle to the next, a rough, cracking low voice (the low singers' notes over 3 %: 51
  // of 144 in a sweep of all voices at pp and f; with it off 9, at a quarter 20). A trained singer's cycles vary far
  // less than speech's. PJ_SINGER_SHIMMER_X: the singers' shimmer x this; PJ_SINGER_JITTER_X the same for the
  // tension's per-cycle jitter (1: as puhuja has them; 0.25 since 2026-12-25: at 1 a held baritone's D3 wandered 9 cents
  // rms at 9 to 58 Hz, a tenor's A3 5, heard as steps in the pitch; at 0.25 3 and 2. The owner: "the stepping is gone").
  static const float kShimmerX = float(knobD("PJ_SINGER_SHIMMER_X", 0.25)), kJitterX = float(knobD("PJ_SINGER_JITTER_X", 0.25));
  s.setCycleVariation(kJitterX, kShimmerX);
  // The slit's viscous drag (2026-12-19; the owner on the new fold physics, STRING_PHYS_FSI: "the old physics sounds
  // better right now, but let's go with the new physics and tune them to work better for us, for singing ... more
  // like a musical instrument than a crow"). The new folds' Poiseuille drag grows with 1 / a^3 on each strip of the
  // cord by itself, so near the closure neighbouring strips' flows part and the cycles turn irregular. Measured on
  // the singer alone (tools/singertone.py, Gute Nacht's baritone and L'Heure exquise's contralto, 55 vowels): with it
  // jitter 3.5 %, 14 vowels under 10 dB of harmonics to noise; without it 0.8 % and 3 (the old physics: 0.9 % and
  // 6); a half and a quarter of it are no better than all of it (3.7 %, 3.6 %). PJ_SINGER_GLOTTAL_VISCOUS: x the drag
  // (1: as speech has it).
  static const float kViscousX = float(knobD("PJ_SINGER_GLOTTAL_VISCOUS", 0));
  s.setGlottalViscosity(kViscousX);
  // The closure plain (2026-11-29, the author: the thickening "would allow to adjust heuristics related to the
  // waveform shape that have been built into the vocal cord dynamics ... or remove or simplify some of those"):
  // four of the speech model's helpers at the closure are left out for every singer (Synth::setPlainClosure).
  // Measured on a song: the cycles steadier in all nine voices, 3 dB or more of brightness above 2.5 kHz; the
  // women and the tenor as clean or cleaner; the baritone, bass and profondo 0.6-1.2 dB less clean with larger
  // pitch misses, and the author of their renders: "I like bass-relax and profondo-relax, and baritone also ok".
  // PJ_SINGER_PLAIN=0: the helpers back.
  static const bool kPlain = knobD("PJ_SINGER_PLAIN", 1) > 0;
  s.setPlainClosure(kPlain);
  // The folds shielded from half of the mouth's sound pressure (2026-11-26): where the sung pitch met the vowel's
  // first resonance ("ah" at G#5 and A5, "ee" at E4, "oo" at F4) the folds broke into a rough swing a semitone
  // flat, which no mass, closure or breath cured. PJ_SINGER_SHIELD=-1: the folds as the speaker has them.
  // (0.5 at 3000 Hz at first; the author: "sounds much better, but still a little screechy ... perhaps go down to
  // 25 %": with a quarter of the pressure left on the folds and the corner at 8000 Hz no held "ah" or "ee" from
  // C4 to D6 is rough any more; what is left, "oo" at E5 to F#5, the practice sings with the mouth opened.)
  // (2026-11-27, the author: "reduce pressure further to 3 % -- let's see how it sounds": 0.97 tried; then "let's put the shield to 75 % and let's smooth the pressure below 5 kHz": 0.75 at 5000 Hz.)
  // (2026-11-28: the shield is the high voices' need. Measured on a song, the period's change from one cycle to the
  // next falls without it for every other voice (bass 4.2 -> 3.6 %, baritone 4.3 -> 3.4, tenor 3.1 -> 2.0,
  // contralto 2.7 -> 1.9, mezzo 2.8 -> 1.9), while the soprano's and the coloratura's worst notes break without it
  // (research/tenor_rasp.md). The author, after listening: "Bass, Baritone, Tenor, Alto, Mezzo better without
  // shield, turn shield to 0 %". PJ_SINGER_SHIELD: every voice's.)
  static const float kShieldAll = float(knobD("PJ_SINGER_SHIELD", -9)), kShieldHz = float(knobD("PJ_SINGER_SHIELD_HZ", 5000));
  // (then: "why is profondo still with shield -- I thought soprano needed to stay with shield": the profondo and
  // the countertenor too. Only the soprano and the coloratura keep it.)
  const bool high = !std::strcmp(vt.name, "soprano") || !std::strcmp(vt.name, "coloratura");
  // (2026-12-25, the soprano's less, PJ_SINGER_SHIELD_SOP, 0.55; 0.75: as before: at 0.75 her G5 and G#5 at forte swung in a
  // cycle twice as long, the half pitch -13 to -20 dB, and F#5 sang 20 to 40 cents sharp. "Ah" and "oh" from G5 up: more, below.)
  static const float kShieldSop = float(knobD("PJ_SINGER_SHIELD_SOP", 0.55));
  s.setTractShield(kShieldAll > -8 ? kShieldAll : !std::strcmp(vt.name, "soprano") ? kShieldSop : high ? 0.75f : 0.0f, kShieldHz);
  // (a held note holds still: the pitch line planned with little smoothing, or it wandered 20 to 30 cents)
  static const float kPitchEps = float(knobD("PJ_SINGER_PITCH_EPS", 0.0002));
  s.setPitchSmoothing(kPitchEps);
  // (the speaker's slow random pitch drift, about 20 cents: half of it left (0.3 at first; the author, 2026-11-27: "add more random drift, perhaps up it to 0.5 of the speakers"); with the lighter folds of the
  // soprano, 0.16 for 0.2, the middle of her long notes wanders 4 cents for 8 and her vowels are 3 dB cleaner)
  // (the owner, 2026-12-07: "if there is an intentional 'detuning' approach in pajupilli's voice, we may want to make it
  // 10x less intensive (related possibly to the control system about pitch)": 0.05, from 0.5)
  static const float kDrift = float(knobD("PJ_SINGER_DRIFT", 0.05));
  // A subharmonic (the author, 2026-11-27: "perhaps a -20 db subharmonic on soprano voice would make it more
  // realistic"): alternate cycles of the folds a little stronger and weaker, which puts a partial at half the
  // pitch. PJ_SINGER_SUB: the alternation (the soprano's by default, 0 for the others; 0: none).
  s.setDiplo(float(subOf(vt)));
  s.setPitchDrift(kDrift);
  // The trained singer's throat (2026-12-08, the owner: "perhaps there are more possibilities for 'head resonances'
  // than the nasal resonances, since the singing sounds still like it is throaty and not full classical singing";
  // research/singer_head_resonance.md). PJ_SINGER_THROAT (JazzSinger::throat: the classical schools' by default; 1: every school, 0: none): the classical school's
  // throat, puhuja's setSingTract: the larynx tube narrow and the same on every vowel (PJ_SINGER_EPI_A cm^2 over
  // PJ_SINGER_EPI_L cm), the space above it wide (PJ_SINGER_HYPO_A cm^2 over PJ_SINGER_HYPO_L cm), the tongue's root
  // off the throat's back wall (PJ_SINGER_ROOT_A cm^2), the larynx PJ_SINGER_THROAT_LOW cm lower still, the piriform
  // recesses (PJ_SINGER_PIRI_HZ; 0: none) and the port to the nose a little open (PJ_SINGER_VELUM cm^2; 0: shut).
  // The areas and lengths are a man's; a woman's are smaller by her share of the way to puhuja's female voice
  // (areas x 0.75, lengths x 0.87 for the mezzo).
  // (PJ_SINGER_DRIVE: the share of the air's pressure that moves the folds, puhuja's setFoldDrive; < 0, the default:
  // the speaker's, 0.6 since 2026-12-29. The singers' tables are practised at these values: practise again after a change.)
  // (PJ_SINGER_DRIVE_WOMAN: a woman's, by her share of the way to puhuja's female voice; < 0: PJ_SINGER_DRIVE)
  static const float kDrive = float(knobD("PJ_SINGER_DRIVE", -1)), kDriveW = float(knobD("PJ_SINGER_DRIVE_WOMAN", -1));
  if (kDrive >= 0) s.setFoldDrive(kDriveW >= 0 ? kDrive + (kDriveW - kDrive) * std::clamp(vt.woman, 0.0f, 1.0f) : kDrive);
  // (PJ_SINGER_DRIVE_HIGHMAN: the tenor's and the countertenor's, where PJ_SINGER_DRIVE is not given; < 0: the speaker's.
  // 2026-12-30: at the speaker's 0.6 the countertenor's E5 cracked (clean from 0.4 to 0.55) and the tenor's mixed A4
  // closed for 0.373 of the cycle, as long as the thick fold's 0.399 (0.337 at 0.48, 0.344 at 0.5).)
  static const float kDriveHighMan = float(knobD("PJ_SINGER_DRIVE_HIGHMAN", 0.48));
  if (kDrive < 0 && kDriveHighMan >= 0 && (!std::strcmp(vt.name, "tenor") || !std::strcmp(vt.name, "countertenor"))) s.setFoldDrive(kDriveHighMan);
  const double kThroat = throat;
  // (a manner's own colour on a throat left as the speaker's or trained: nose, the port to the nose left this far
  // open through the vowels (cm^2; French, soul: JazzSinger::noseOpen); twang, the larynx tube narrowed to this
  // (cm^2; soul, gospel: JazzSinger::twang), only where the throat is not the trained one, which has its own tube)
  if (kThroat <= 0 && (nose > 0 || twang > 0)) {
    const double w = std::clamp(double(vt.woman), -0.2, 1.2), ax = 1 - 0.25 * w;
    Synth::SingTract t;
    t.velum = float(nose * ax);
    if (twang > 0) t.epiArea = float(twang * ax);
    s.setSingTract(t);
  }
  if (kThroat > 0) {
    static const double kEpiA = knobD("PJ_SINGER_EPI_A", 0.45), kEpiL = knobD("PJ_SINGER_EPI_L", 3.2);
    static const double kHypoA = knobD("PJ_SINGER_HYPO_A", 6.0), kHypoL = knobD("PJ_SINGER_HYPO_L", 3.0);
    static const double kRootA = knobD("PJ_SINGER_ROOT_A", 1.2), kVelum = knobD("PJ_SINGER_VELUM", 0);
    static const double kPiriHz = knobD("PJ_SINGER_PIRI_HZ", 0), kPiriCm3 = knobD("PJ_SINGER_PIRI_CM3", 2.5), kPiriQ = knobD("PJ_SINGER_PIRI_Q", 4);
    static const double kPiriAt = knobD("PJ_SINGER_PIRI_AT", 2.8), kPiriNeck = knobD("PJ_SINGER_PIRI_NECK", 1.0);
    const double w = std::clamp(double(vt.woman), -0.2, 1.2), ax = 1 - 0.25 * w, lx = 1 - 0.13 * w;
    Synth::SingTract t;
    t.epiArea = float(kEpiA * ax), t.epiLen = float(kEpiL * lx);
    // (a woman's space above the tube is not as wide: with the man's six-fold space her first resonance fell under her
    // upper notes, "ah" 695 Hz at the mezzo's E5; PJ_SINGER_HYPO_A_WOMAN, 3: hers 845 Hz, and her ring the weaker one
    // the women's voices have)
    static const double kHypoAW = knobD("PJ_SINGER_HYPO_A_WOMAN", 3.0);
    t.hypoArea = float((kHypoA + (kHypoAW - kHypoA) * std::clamp(w, 0.0, 1.0)) * ax), t.hypoLen = float(kHypoL * lx);
    t.rootArea = float(kRootA * ax), t.velum = float((kVelum + nose) * ax);
    t.piriHz = float(kPiriHz / lx), t.piriCm3 = float(kPiriCm3 * ax * lx), t.piriNeck = float(kPiriNeck * ax), t.piriQ = float(kPiriQ), t.piriAt = float(kPiriAt * lx);
    s.setSingTract(t);
  }
  if (map && !map->empty()) s.setTensionMap(float(440 * std::exp2((vt.lo - kMapPad - 69) / 12.0)), *map);
}

// The sound as the ear weighs it (the A curve: 100 Hz 19 dB under 1 kHz, 200 Hz 11 dB, 400 Hz 5 dB):
// a low voice's strong fundamental counts for little of its loudness, so levels are matched on
// this and not on the plain signal (the author, 2026-11-26: the baritone sang the same line less
// loud than the tenor). Four high-passes (20.6 Hz twice, 107.7 Hz, 737.9 Hz) and two low-passes
// (12.2 kHz), each first-order, 0 dB at 1 kHz.
std::vector<float> weighed(const std::vector<float>& x) {
  std::vector<double> y(x.begin(), x.end());
  double gain = 1;
  auto section = [&](double hz, bool high) {
    const double k = std::tan(M_PI * hz / kFs), a = (1 - k) / (1 + k), b = high ? 1 / (1 + k) : k / (1 + k);
    double x1 = 0, y1 = 0;
    for (double& v : y) {
      const double in = v;
      v = high ? b * (in - x1) + a * y1 : b * (in + x1) + a * y1;
      x1 = in;
      y1 = v;
    }
    const double r = 1000 / hz;  // (the analog section's gain at 1 kHz)
    gain *= high ? r / std::sqrt(1 + r * r) : 1 / std::sqrt(1 + r * r);
  };
  section(20.6, true); section(20.6, true); section(107.7, true); section(737.9, true);
  section(12194, false); section(12194, false);
  std::vector<float> out(y.size());
  for (size_t i = 0; i < y.size(); ++i) out[i] = float(y[i] / gain);
  return out;
}

std::mutex gKaraokeMutex;
std::vector<KaraokeSyl> gKaraoke;

std::vector<float> pullAll(Synth& s) {
  std::vector<float> all, buf(4800);
  for (;;) {
    const size_t n = s.pull(buf.data(), buf.size());
    all.insert(all.end(), buf.begin(), buf.begin() + n);
    if (n < buf.size()) break;
  }
  return all;
}

// What the singer knows: the folds' tension by pitch. Learnt once a run by singing a scale on "dah"
// and on "doo" with the ear alone and keeping, for each pitch, the correction the ear settled on
// (read at 85 % of the vowel). The scale is sung twice: once to learn when each vowel sounds (the
// phonemes' times are known only afterwards), once to read the correction then; puhuja renders
// the same input the same way. (PJ_SINGER_KNOWN=0: the ear alone.)
int gLearnRounds = 1;  // (the practice: 3)
bool practised();
struct Known { std::vector<float> tension, levelDb; };  // by key, from the voice's lo - kMapPad
const Known& knownOf(int vi) {
  static Known known[kNVoices];
  static std::once_flag once[kNVoices];
  std::call_once(once[vi], [vi] {
    const VoiceType& vt = kVoices[vi];
    std::vector<float>& map = known[vi].tension;
    const int kMapLow = vt.lo - kMapPad, kMapHigh = vt.hi + kMapPad;
    const int n = kMapHigh - kMapLow + 1;
    std::vector<double> lsum(n, 0.0);
    std::vector<int> lcnt(n, 0);
    std::vector<double> sum(n, 0.0);
    std::vector<double> cnt(n, 0.0);
    // (practised, -singer-practice: read from the table, nothing to learn now)
    if (gLearnRounds == 1 && practised()) {
      bool any = false;
      known[vi].levelDb.assign(n, -34.0f);
      map.assign(n, 1.0f);
      std::vector<char> seen(size_t(n), 0);
      for (const SingerKnown* r = kSingerKnown; r->voice >= 0; ++r)
        if (r->voice == vi && r->key >= kMapLow && r->key <= kMapHigh) {
          map[r->key - kMapLow] = r->tension;
          known[vi].levelDb[r->key - kMapLow] = r->levelDb;
          seen[size_t(r->key - kMapLow)] = 1;
          any = true;
        }
      if (any) {
        fillMissing(map, seen);
        fillMissing(known[vi].levelDb, seen);
        if (knobD("PJ_SINGER_KNOWN", 1) <= 0) map.clear();
        return;
      }
    }
    // (learnt in rounds: the first by ear alone; each next one sung with what the last taught, the
    // ear's leftover correction then added to it. One round leaves the notes starting flat or
    // sharp and crawling to pitch; the practice takes three.)
    std::vector<float> prior;
    for (int round = 0; round < gLearnRounds; ++round) {
    std::fill(sum.begin(), sum.end(), 0.0); std::fill(cnt.begin(), cnt.end(), 0.0);
    std::fill(lsum.begin(), lsum.end(), 0.0); std::fill(lcnt.begin(), lcnt.end(), 0);
    // (practised as it will be sung, by the spectra: every third note 15 c high, every third as
    // much low, the other vowel's the other way round; each reading shared between the two
    // semitones about its pitch)
    auto offGrid = [](int k, Ph v) { return 0.15f * float((k + (v == Ph::U ? 1 : 0)) % 3 - 1); };
    for (const Ph v : {Ph::AA, Ph::U}) {
      auto scale = [&](Synth& s) {
        voice(s, vt, prior.empty() ? nullptr : &prior);
        const int base = (kMapLow + kMapHigh) / 2;
        s.setBaseF0(float(440 * std::exp2((base - 69) / 12.0)));
        for (int k = 0; k < n; ++k) {
          s.setWord(k + 1);
          s.push(Ph::D, true);
          Synth::Shape sh;
          sh.ms = 300;
          s.shapeNext(sh);
          s.setPitch(float(kMapLow + k - base) + offGrid(k, v));
          s.setPitchEnd(float(kMapLow + k - base) + offGrid(k, v));
          s.push(v);
        }
        s.finish();
      };
      Synth a{float(kFs)};
      scale(a);
      const std::vector<float> heard = weighed(pullAll(a));
      std::vector<double> at(n, -1);
      for (const Synth::Label& l : a.labels())
        if (l.word >= 1 && l.word <= n && !l.wordStart) {
          at[l.word - 1] = l.start + 0.85 * (l.end - l.start);
          // (how loud the voice is on this pitch: its level over the vowel's second half)
          const size_t i0 = size_t((l.start + 0.5 * (l.end - l.start)) * kFs), i1 = std::min(heard.size(), size_t((l.start + 0.9 * (l.end - l.start)) * kFs));
          double e = 0;
          for (size_t i = i0; i < i1; ++i) e += double(heard[i]) * heard[i];
          if (i1 > i0) { lsum[l.word - 1] += 10 * std::log10(e / (i1 - i0) + 1e-12); ++lcnt[l.word - 1]; }
        }
      Synth b{float(kFs)};
      scale(b);
      std::vector<float> buf(4800);
      size_t done = 0;
      for (int k = 0; k < n; ++k) {
        if (at[k] < 0) continue;
        const size_t to = size_t(at[k] * kFs);
        while (done < to) {
          const size_t got = b.pull(buf.data(), std::min(buf.size(), to - done));
          done += got;
          if (got == 0) break;
        }
        const float c = b.pitchCorrection();
        if (c > 0.6f && c < 1.7f) {
          const float o = offGrid(k, v);
          const int k2 = std::clamp(k + (o > 0 ? 1 : -1), 0, n - 1);
          sum[k] += (1 - std::fabs(o)) * c; cnt[k] += 1 - std::fabs(o);
          sum[k2] += std::fabs(o) * c; cnt[k2] += std::fabs(o);
        }
      }
    }
    known[vi].levelDb.assign(n, -34.0f);
    std::vector<char> lok(size_t(n), 0), tok(size_t(n), 0);
    for (int k = 0; k < n; ++k)
      if (lcnt[k]) known[vi].levelDb[k] = float(lsum[k] / lcnt[k]), lok[size_t(k)] = 1;
    fillMissing(known[vi].levelDb, lok);
    map.assign(n, 1.0f);
    for (int k = 0; k < n; ++k)
      if (cnt[k] > 0) map[k] = float(sum[k] / cnt[k]), tok[size_t(k)] = 1;
    // (a pitch never read: its neighbours'; then smoothed over three semitones, the ear's own
    // unrest taken out)
    fillMissing(map, tok);
    std::vector<float> sm(map);
    for (int k = 0; k < n; ++k) {
      const float l = map[std::max(k - 1, 0)], r = map[std::min(k + 1, n - 1)];
      sm[k] = 0.25f * l + 0.5f * map[k] + 0.25f * r;
    }
    map = sm;
    if (!prior.empty())
      for (int k = 0; k < n; ++k) map[k] *= prior[k];
    prior = map;
    }  // (round)
    if (knobD("PJ_SINGER_KNOWN", 1) <= 0) map.clear();  // (the ear alone)
    if (std::getenv("PJ_SINGER_TRACE")) {
      std::fprintf(stderr, "singer %s: weighed level by key from %d:", vt.name, kMapLow);
      for (int k = 0; k < n; k += 3) std::fprintf(stderr, " %.0f", known[vi].levelDb[k]);
      std::fprintf(stderr, " dB\n");
    }
  });
  return known[vi];
}
const std::vector<float>& tensionMap(int vi) { return knownOf(vi).tension; }
// How loud the voice comes out on a key by itself (dB, puhuja's scale), as learnt with the tension.
float levelOf(int vi, int key) {
  const std::vector<float>& l = knownOf(vi).levelDb;
  return l[size_t(std::clamp(key - (kVoices[vi].lo - kMapPad), 0, int(l.size()) - 1))];
}

// A choice drawn by lot, fixed by the singer, what it is for (`site`), how many times the phrase was sung
// before and the note: the same each time the song is planned. (A stream seeded by the four, its first
// number's high 32 bits.)
uint32_t draw(uint32_t singer, int site, int again, uint32_t note) {
  return uint32_t(Rng(streamSeed(Stream::kSingerDraw, (uint64_t(again & 0xff) << 24) | (note & 0xffffff), (singer & 0xff) << 8 | (site & 0xff))).next() >> 32);
}


// What was practised (src/singer_data.h): a note's trim by its vowel (the key's own, else the nearest
// key's), and the way into a note by the interval (the nearest practised: its size first, then
// where it starts). kind 0: slurred, 1: direct.
bool practised() {
  static const bool on = knobD("PJ_SINGER_PRACTISED", 1) > 0;
  return on;
}
std::vector<SingerTrim> gTrimsNow;  // (the practice: the notes just learnt, used while the intervals are practised)
// What was practised of a note on a vowel (the key's own row, else the nearest key's within a minor third), or null.
const SingerTrim* noteOf(int vi, int key, char vowel) {
  const SingerTrim* best = nullptr;
  int bestD = 4;
  if (!gTrimsNow.empty()) {
    for (const SingerTrim& t : gTrimsNow)
      if (t.voice == vi && t.vowel == vowel && std::abs(t.key - key) < bestD) { bestD = std::abs(t.key - key); best = &t; }
    return best;
  }
  for (const SingerTrim* t = kSingerTrim; t->vowel; ++t)
    if (t->voice == vi && t->vowel == vowel && std::abs(t->key - key) < bestD) { bestD = std::abs(t->key - key); best = t; }
  return best;
}
// kind 2: a note begun anew, after a rest or a breath (from: its key, interval 0); kind 1 with interval 0: a note
// sung again. ms: how long the note arrived at is. The ways are practised at a few lengths (the author,
// 2026-11-27: "the singers for voice-lead could practice intervals and slurs"; a song's notes are mostly short,
// and a short note wants another way than a long one): the nearest practised way at the next length below and
// at the next above are found, and the aim past the note and its time lie between the two by the length's
// logarithm.
bool wayOf(int vi, int kind, int from, int interval, double ms, JazzSinger::Way* w) {
  const SingerWay* best[2] = {nullptr, nullptr};  // (practised on a shorter or equal note; on a longer one)
  double bestD[2] = {1e30, 1e30};
  ms = std::max(ms, 1.0);
  for (const SingerWay* r = kSingerWay; r->kind >= 0; ++r) {
    if (r->voice != vi || r->kind != kind || (r->interval > 0) != (interval > 0) || (r->interval < 0) != (interval < 0)) continue;
    const int side = r->ms <= ms ? 0 : 1;
    const double d = 4 * std::abs(r->interval - interval) + std::abs(r->from - from) + 40 * std::fabs(std::log2(ms / r->ms));
    if (d < bestD[side]) { bestD[side] = d; best[side] = r; }
  }
  const SingerWay* a = best[0] ? best[0] : best[1];
  const SingerWay* b = best[1] ? best[1] : best[0];
  if (!a) return false;
  const double x = b->ms > a->ms ? std::log2(ms / a->ms) / std::log2(double(b->ms) / a->ms) : 0.0;
  const SingerWay* near = x < 0.5 ? a : b;
  *w = JazzSinger::Way{near->leaveMs, near->arriveMs, float(a->over + x * (b->over - a->over)), float(a->overMs + x * (b->overMs - a->overMs)), near->dipDb};
  return true;
}

}  // namespace

bool singerThroatOn() { return throatKnob() != 0; }

// The port to the nose through the vowels, by the tradition (the owner, 2026-12-08: "could it be that female french
// singing is slightly more nasal than italian or germanic", and on gospel, soul and R&B: "slight nasal coupling as
// an expressive color"). French has nasal vowels that carry meaning, and its singers' velum is not held as high
// between them as an Italian's or a German's: sung in the classical school a little, PJ_SINGER_FR_NOSE 0.02 cm^2
// (the nasal consonants' port is 0.25), in chanson, pop and jazz more, PJ_SINGER_FR_NOSE_POP 0.08 (the owner,
// 2026-12-09, of shut, 0.04 and 0.08 with the plain throat: "0.08 seems ok"; it was 0.04); blues, gospel
// and soul PJ_SINGER_SOUL_NOSE 0.03. Every voice of the tradition, not the women alone: a woman's port is smaller
// with her head (voice()). Italian, German and the others: shut, as before. 0: shut.
// The speech-level (scat) school: jazz, the ballad, bebop, folk, by their files' school (a style not yet planned: not).
JazzSinger::Style JazzSinger::styleNamed(const char* name) {
  const std::string s = name ? name : "";
  return s == "jazz" ? kJazz : s == "ballad" ? kBallad : s == "bebop" ? kBebop : s == "baroque" ? kBaroque : s == "classical" ? kClassical
         : s == "romantic" ? kRomantic : s == "folk" ? kFolk : (s == "opera" || s == "operatic") ? kOpera : kAuto;
}

int JazzSinger::licenceOf(Style s, int layer, double* density) {
  const SingerStyleRow& r = kSingerStyles[s >= 0 && s < kAuto ? s : kJazz];
  if (density) *density = r.density[layer];
  return r.licence[layer];
}

bool JazzSinger::speechSchool() const { return style_ != kAuto && !styleRow().classicalSchool; }

const SingerStyleRow& JazzSinger::styleRow() const { return kSingerStyles[style_ >= 0 && style_ < kAuto ? style_ : kJazz]; }

// (PJ_SINGER_ADDS=1: what the singer adds to the written notes, a line each: the singer, the song's time, the
// licence's layer, what, its size, and where it comes from (convention, licence, improvised))
static double chestGain();

static void added(uint32_t singer, double t, const char* layer, const char* what, double size, const char* unit, const char* origin) {
  static const bool kOn = std::getenv("PJ_SINGER_ADDS") != nullptr;
  if (kOn) std::fprintf(stderr, "adds %u %.3f %s %s %.1f %s %s\n", singer, t, layer, what, size, unit, origin);
}

double JazzSinger::noseOpen() const {
  static const double kFr = knobD("PJ_SINGER_FR_NOSE", 0.02), kFrPop = knobD("PJ_SINGER_FR_NOSE_POP", 0.08), kSoul = knobD("PJ_SINGER_SOUL_NOSE", 0.03);
  if (soul_) return kSoul;
  if (!lyr_.empty() && lang_ == LyricLang::kFrench) return throat() > 0 ? kFr : kFrPop;
  return 0;
}

// Twang (blues, gospel, soul: the owner's note, 2026-12-08, "an oral/pharyngeal adjustment above the vocal folds
// that boosts frequencies around 2-4 kHz, giving the voice brightness, cut, and projection without air escaping
// through the nose"): the larynx tube narrowed, PJ_SINGER_TWANG cm^2 (0.3; 0: each vowel's own, the speaker's),
// with the larynx where speech has it. The classical throat has its own narrow tube under a wide space.
double JazzSinger::twang() const {
  static const double kTwang = knobD("PJ_SINGER_TWANG", 0.3);
  return soul_ ? kTwang : 0.0;
}

double JazzSinger::throat() const {
  if (throatKnob() >= 0) return throatKnob();
  const bool jazzSchool = speechSchool();
  const bool own = iberia_ || latam_.on() || japan_ || wa_ || hind_ || manner_.on() || tarab_ || soul_ ||
                   zh_.kind == ZhManner::kMinzu || zh_.kind == ZhManner::kFolk || zh_.kind == ZhManner::kNorth ||
                   finnic_.kind == FinnicManner::kRuno || finnic_.kind == FinnicManner::kTango;
  return jazzSchool || own || gVoiceTry ? 0.0 : 1.0;
}

std::string JazzSinger::words() const {
  std::string out;
  if (!lyr_.empty()) {  // (words sung: as written, a phrase a line)
    for (const Phrase& p : phrase_) {
      for (int i = p.first; i < p.first + p.count; ++i)
        if (newSyl_[size_t(i)] && syllOf_[size_t(i)] >= 0) {
          const std::string& t = lyr_[size_t(syllOf_[size_t(i)])].text;
          out += t;
          if (t.empty() || t.back() != '-') out += ' ';
        }
      out += '\n';
    }
    return out;
  }
  for (const Phrase& p : phrase_) {
    for (int i = p.first; i < p.first + p.count; ++i) {
      const Syllable& y = syl_[i];
      if (i > p.first) out += ' ';
      for (char c : y.cons)
        if (c) out += c == 'j' ? std::string("y") : c == 'S' ? std::string("sh") : std::string(1, c);
      out += spell(y.nucleus);
      if (y.coda) out += y.coda;
    }
    out += '\n';
  }
  return out;
}

// What the singer hears of the other parts' harmony (harm and diss_): setScore's, and together()'s
// again once the other singers' notes are known. Uses a sweep-line over heard sorted by onset.
void JazzSinger::readHarmony(const std::vector<HeardNote>& heard) {
  diss_.assign(note_.size(), 0.0f);
  if (note_.empty()) return;
  std::vector<const HeardNote*> sorted;
  sorted.reserve(heard.size());
  for (const HeardNote& h : heard)
    if (h.off > h.on) sorted.push_back(&h);
  std::sort(sorted.begin(), sorted.end(), [](const HeardNote* a, const HeardNote* b) { return a->on < b->on; });
  std::vector<const HeardNote*> active;
  size_t hNext = 0;
  for (size_t i = 0; i < note_.size(); ++i) {
    SungNote& sn = note_[i];
    const double hi = std::max(sn.off - 0.02, sn.on + 0.05);
    while (hNext < sorted.size() && sorted[hNext]->on < hi) active.push_back(sorted[hNext++]);
    active.erase(std::remove_if(active.begin(), active.end(), [&](const HeardNote* h) { return h->off <= sn.on + 0.02; }), active.end());
    unsigned classes = 0;
    float diss = 0;
    for (const HeardNote* h : active) {
      if (h->on < sn.off - 0.02 && h->off > sn.on + 0.02) classes |= 1u << (((h->pitch % 12) + 12) % 12);
      if (h->on < sn.on + 0.05 && h->off > sn.on + 0.1) {
        int ic = (((h->pitch - sn.key) % 12) + 12) % 12;
        if (ic > 6) ic = 12 - ic;
        diss = std::max(diss, ic == 1 ? 1.0f : ic == 6 ? 0.7f : ic == 2 ? 0.45f : 0.0f);
      }
    }
    int count = 0;
    for (unsigned c = classes; c; c &= c - 1) ++count;
    sn.harm = float(std::clamp((count - 1) / 4.0, 0.0, 1.0));
    diss_[i] = diss;
  }
}

// What the singer hears of the other parts' levels and what its part is among the other voices: setScore's, and
// together()'s again once the other singers' notes are known.
void JazzSinger::hearOthers(const std::vector<HeardNote>& heard) {
  if (note_.empty()) return;
  std::vector<const HeardNote*> sorted;
  sorted.reserve(heard.size());
  for (const HeardNote& h : heard)
    if (h.off > h.on) sorted.push_back(&h);
  std::sort(sorted.begin(), sorted.end(), [](const HeardNote* a, const HeardNote* b) { return a->on < b->on; });
  {
    static const bool kSustain = knobD("PJ_SINGER_HEAR_SUSTAIN", 1) > 0;
    auto sustained = [](const HeardNote& h) {
      return h.voice || h.fam == kBandOrgan || h.fam == kBandChoir || h.fam == kBandFlute ||
             h.fam == kBandStrings || h.fam == kBandBrass || h.fam == kBandReed || h.fam == kBandClarinet;
    };
    heardDb_.assign(note_.size(), -99.0f);  // (-99: nothing to hear, the singer alone)
    std::vector<double> lv(note_.size(), -99.0);
    std::vector<char> has(note_.size(), 0);
    std::vector<const HeardNote*> active;
    size_t hNext = 0;
    for (size_t i = 0; i < note_.size(); ++i) {
      const SungNote& sn = note_[i];
      const double tEnd = std::min(sn.off, sn.on + 0.6) + 1e-9;
      while (hNext < sorted.size() && sorted[hNext]->on <= tEnd + 0.03) active.push_back(sorted[hNext++]);
      active.erase(std::remove_if(active.begin(), active.end(), [&](const HeardNote* h) { return h->off <= sn.on; }), active.end());
      double power = 0;
      for (double t = sn.on; t < tEnd; t += 0.1)
        for (const HeardNote* hp : active) {
          const HeardNote& h = *hp;
          if (h.on <= t + 0.03 && h.off > t) {
            const double decay = kSustain && sustained(h) ? 1.0 : std::max(kSustain ? 0.01 : 0.0, std::exp(-std::max(0.0, t - h.on) / 0.8));
            power += std::pow(std::clamp(h.vel, 1, 127) / 127.0, 4) * decay;
          }
        }
      if (power > 0) {
        const double d = 10 * std::log10(power);
        if (kSustain) lv[i] = std::clamp(d, -60.0, 20.0), has[i] = 1;
        else if (d > -90) lv[i] = d, has[i] = 1;
      }
    }
    std::vector<double> sortedLv;
    for (size_t i = 0; i < note_.size(); ++i)
      if (has[i]) sortedLv.push_back(lv[i]);
    if (!sortedLv.empty()) {
      std::sort(sortedLv.begin(), sortedLv.end());
      const double mid = sortedLv[sortedLv.size() / 2];
      // (heard as a line, not note by note: each note's is the mean of those within PJ_SINGER_BALANCE_S, 2, s round
      // it (a bell-shaped weight); the others' single loud chord lifted one sung note out of its phrase)
      static const double kHearS = knobD("PJ_SINGER_BALANCE_S", 2);
      for (size_t i = 0; i < note_.size(); ++i) {
        if (!has[i]) continue;
        double sum = 0, wsum = 0;
        for (size_t k = 0; k < note_.size(); ++k) {
          if (!has[k]) continue;
          const double d = (note_[k].on - note_[i].on) / std::max(0.05, kHearS);
          if (std::fabs(d) > 3) continue;
          const double w = std::exp(-0.5 * d * d);
          sum += w * lv[k], wsum += w;
        }
        heardDb_[i] = float(std::clamp(sum / wsum - mid, -15.0, 15.0));
      }
    }
    std::vector<int> vels;
    for (const SungNote& sn : note_) vels.push_back(sn.vel);
    std::sort(vels.begin(), vels.end());
    midVel_ = float(vels[vels.size() / 2]);
  }
  // Forward by the part's role among the other voices (SingerDesign.md 10.1, "Balance. The voice with the dissonance
  // or an imitative entry comes forward (2-3 dB for its first notes), then yields"). Among sung parts alone (the
  // others' notes of the choir's family):
  // - an entry alone: a phrase begun after a rest of a beat or more (0.5 s at least) while another voice is in the
  //   middle of a note and none begins with it (within 0.12 s): PJ_SINGER_FORWARD_ENTRY_DB, 2.5, on its first note,
  //   two thirds of it on the second, a third on the third;
  // - the dissonance: a note that sounds a second, a seventh or a tritone against another voice's for 0.15 s and
  //   40 % of its length or more, was sounding 0.1 s or more before that voice's note began (the suspension: held
  //   into it), and leaves by a step down (two parts moving into a dissonance together are not it: the hymn had
  //   33 such in 32 s, both voices forward at once): PJ_SINGER_FORWARD_DISS_DB, 2, on it; the note of its
  //   resolution half that under its own level ("then yields").
  // PJ_SINGER_FORWARD=0: not. PJ_SINGER_ADDS names each.
  {
    static const double kForward = knobD("PJ_SINGER_FORWARD", 1), kEntryDb = knobD("PJ_SINGER_FORWARD_ENTRY_DB", 2.5), kDissDb = knobD("PJ_SINGER_FORWARD_DISS_DB", 2);
    forwardDb_.assign(note_.size(), 0.0f);
    std::vector<const HeardNote*> voices;
    for (const HeardNote* h : sorted)
      if (h->voice) voices.push_back(h);
    if (kForward > 0 && !voices.empty() && !noLevel_) {
      std::vector<const HeardNote*> vActive;
      size_t vNext = 0;
      for (size_t i = 0; i < note_.size(); ++i) {
        const SungNote& sn = note_[i];
        while (vNext < voices.size() && voices[vNext]->on <= std::max(sn.off, sn.on + 0.12)) vActive.push_back(voices[vNext++]);
        vActive.erase(std::remove_if(vActive.begin(), vActive.end(), [&](const HeardNote* h) { return h->off <= sn.on && h->on < sn.on - 0.12; }), vActive.end());
        const double len = sn.off - sn.on;
        // (an entry alone)
        const double rest = i > 0 ? sn.on - note_[i - 1].off : 0.0;
        if (i > 0 && rest >= std::max(0.5, double(sn.beatLen))) {
          bool under = false, with = false;
          for (const HeardNote* h : vActive) {
            if (h->on < sn.on - 0.15 && h->off > sn.on + 0.1) under = true;
            if (std::fabs(h->on - sn.on) <= 0.12) with = true;
          }
          if (under && !with)
            for (size_t k = 0; k < 3 && i + k < note_.size(); ++k) {
              if (k > 0 && note_[i + k].on - note_[i + k - 1].off > 0.25) break;  // (its phrase over)
              forwardDb_[i + k] = std::max(forwardDb_[i + k], float(kForward * kEntryDb * (3 - k) / 3.0));
              added(salt_, note_[i + k].on, "balance", "entry", kForward * kEntryDb * (3 - k) / 3.0, "dB", "ensemble");
            }
        }
        // (the dissonance)
        if (len < 0.2 || i + 1 >= note_.size()) continue;
        const SungNote& nx = note_[i + 1];
        const int step = std::abs(nx.key - sn.key);
        if (nx.on - sn.off > 0.08 || nx.key >= sn.key || step > 2) continue;  // (it resolves a step down)
        for (const HeardNote* h : vActive) {
          const int ic = ((std::abs(h->pitch - sn.key) % 12) + 12) % 12;
          if (ic != 1 && ic != 2 && ic != 10 && ic != 11 && ic != 6) continue;
          const double both = std::min(sn.off, h->off) - std::max(sn.on, h->on);
          if (both < 0.15 || both < 0.4 * len) continue;
          if (sn.on > h->on - 0.1) continue;  // (not held into it: a passing note, or two parts moving at once)
          const float db = float(kForward * kDissDb);
          if (db > forwardDb_[i]) {
            forwardDb_[i] = db;
            added(salt_, sn.on, "balance", "dissonance", db, "dB", "ensemble");
            if (forwardDb_[i + 1] == 0) forwardDb_[i + 1] = -0.5f * db;
          }
          break;
        }
      }
    }
  }
}

// Singers hear each other (SingerDesign.md 10.1; step 8). Each singer was given the instruments' notes when its
// score was set, and no other singer's: an a cappella quartet sang in equal temperament, each part balanced
// against nothing. Here, once all are set, each hears the others' notes too:
// - its levels against theirs and its role among them (hearOthers: the balance, an entry alone, the dissonance);
// - the harmony under its long notes (heardKept_);
// - its tuning: the lowest voice first, each next one to the instruments and to the voices under it as they are
//   tuned by then (the choir's practice: tuned from the bass up; two voices each tuning to the other's written
//   pitch would both move, a third made 28 cents narrower for the 14 it needs). What a note had on top of its
//   tuning (the buoy, a manner's own cents) it keeps.
// Returns the notes whose pitch moved a cent or more. PJ_SINGER_TOGETHER=0: not.
// The section's breaths (SingerDesign.md 10.2: "a section's breath, cut-off, final consonant ... is decided once, by
// the section"). Each singer's plan breathes where its own line asks: a rest, the director's phrase end, a long line's
// short gap, the air check's breath inside a phrase. Abide with me's women breathed at 18.7 s where the men sang on,
// the men at 39.0 s where the women sang on, the alto alone at 41.2 s. A breath a singer chose (not a written rest of
// its line, over 0.35 s) is now the section's: each other singer who sings on through it in the same rhythm (a note
// of its own begun within 60 ms, its note before ending within 0.35 s of it, a word of its own beginning there when
// it has words, and around it, 4 s each way, half or more of the two lines' beginnings together) breathes there too,
// and the part is planned again (its own breaths, the air check's among them, as the lungs then ask: fewer, where
// the section's came first). A singer who then needs no air is silent in the breath (planAir).
// PJ_SINGER_BREATHE_TOGETHER=0: each its own. Returns the breaths given.
int JazzSinger::breatheTogether(const std::vector<JazzSinger*>& s) {
  static const bool kOn = knobD("PJ_SINGER_BREATHE_TOGETHER", 1) > 0;
  if (!kOn || s.size() < 2) return 0;
  auto near = [](const std::vector<double>& on, double t, double tol) {  // (the note begun within tol of t, else -1)
    const auto it = std::lower_bound(on.begin(), on.end(), t - tol);
    return it != on.end() && *it <= t + tol ? int(it - on.begin()) : -1;
  };
  auto together = [&](const JazzSinger* a, const JazzSinger* b, double t) {  // (the two lines' beginnings around t)
    int na = 0, nb = 0, both = 0;
    for (size_t i = 0; i < a->wrOn_.size(); ++i)
      if (std::fabs(a->wrOn_[i] - t) <= 4) { ++na; both += near(b->wrOn_, a->wrOn_[i], 0.04) >= 0; }
    for (double on : b->wrOn_) nb += std::fabs(on - t) <= 4;
    return std::max(na, nb) > 0 && both >= 0.5 * std::max(na, nb);
  };
  int given = 0;
  // (in rounds, PJ_SINGER_BREATHE_ROUNDS 3 at most: a breath given changes the lungs, and the breaths the parts then
  // choose for themselves; a line's last resort, past 10 s with no better place, is never given)
  static const int kRounds = int(knobD("PJ_SINGER_BREATHE_ROUNDS", 3));
  for (int round = 0; round < kRounds; ++round) {
    std::vector<std::vector<double>> give(s.size());
    int now = 0;
    for (size_t a = 0; a < s.size(); ++a)
      for (int i : s[a]->breathAt_) {
        if (i <= 0 || size_t(i) >= s[a]->wrOn_.size()) continue;
        if (size_t(i) < s[a]->lastResort_.size() && s[a]->lastResort_[size_t(i)]) continue;
        const double t = s[a]->wrOn_[size_t(i)];
        if (t - s[a]->wrOff_[size_t(i) - 1] > 0.35) continue;  // (a written rest: its line's own)
        for (size_t b = 0; b < s.size(); ++b) {
          if (b == a) continue;
          const JazzSinger* k = s[b];
          const int m = near(k->wrOn_, t, 0.06);
          if (m <= 0 || k->wrOn_[size_t(m)] - k->wrOff_[size_t(m) - 1] > 0.35) continue;
          // (it breathes there already, or within PJ_SINGER_BREATHE_NEAR_S, 1.5 s: that breath is its share of the section's)
          static const double kNear = knobD("PJ_SINGER_BREATHE_NEAR_S", 1.5);
          if (std::any_of(k->breathAt_.begin(), k->breathAt_.end(), [&](int q) { return q > 0 && size_t(q) < k->wrOn_.size() && std::fabs(k->wrOn_[size_t(q)] - t) < kNear; })) continue;
          if (!k->lyr_.empty() && (size_t(m) >= k->wordStart_.size() || !k->wordStart_[size_t(m)])) continue;
          if (!together(s[a], k, t)) continue;
          const double at = k->wrOn_[size_t(m)];
          // (given before, and its text leant it onto its next word: not again)
          if (std::any_of(k->scoreIn_.notes.begin(), k->scoreIn_.notes.end(), [at](const SungNote& n) { return n.sectionBreath && std::fabs(n.on - at) < 0.02; })) continue;
          if (std::find(give[b].begin(), give[b].end(), at) == give[b].end()) give[b].push_back(at), ++now;
        }
      }
    // (only parts that received breaths, and any parts following their clock or harmony, are planned again, in order)
    if (!now) break;
    given += now;
    std::vector<char> need(s.size(), 0);
    for (size_t b = 0; b < s.size(); ++b) need[b] = !give[b].empty();
    for (bool more = true; more;) {
      more = false;
      for (size_t b = 0; b < s.size(); ++b) {
        if (need[b]) continue;
        for (size_t a = 0; a < s.size(); ++a)
          if (need[a] && (s[b]->clockLead_ == s[a] || s[b]->lead_ == s[a])) { need[b] = 1, more = true; break; }
      }
    }
    for (size_t b = 0; b < s.size(); ++b) {
      if (!need[b]) continue;
      JazzSinger* k = s[b];
      ScoreIn in = k->scoreIn_;
      for (double at : give[b]) {
        int marked = 0;
        for (SungNote& n : in.notes)
          if (std::fabs(n.on - at) < 0.02) n.sectionBreath = true, ++marked;
        if (std::getenv("PJ_SINGER_ADDS"))
          std::fprintf(stderr, "adds %u %.3f breath section (sung on through it; another singer of the section breathes there; %d notes)\n", k->salt_, at, marked);
      }
      const JazzSinger* lead = k->clockLead_;
      if (!k->clockHad_) k->clockLead_ = nullptr;
      k->setScore(std::move(in.notes), std::move(in.others), std::move(in.heard), in.style);
      k->clockLead_ = lead;
    }
  }
  return given;
}

// The section's cut-off (SingerDesign.md 10.2: "a section's breath, cut-off, final consonant ... is decided once, by
// the section, and each seat takes it with its small spread: one consonant's worth of sound for the section (within
// 20 ms)"). Each singer ended a note before a silence where its own clock put it: the melody a little ahead of the
// backing, each part's lean its own. On Abide with me, where two to five voices stopped together before a rest or a
// breath their written ends lay 13 ms apart (median; 53 at the 75th, one chord 5.681 to 5.713 s), and their last
// sounds 37 ms (88 at most), each voice meeting its own end; on one chord the five ends lay 72.311 to 72.499 s, the
// breaths after them each part's own length. Now notes that end before a silence (its phrase's last, or one with
// PJ_SINGER_CUT_GAP_S, 0.15 s, or more before its next) in two or more parts whose next notes begin together (each
// within PJ_SINGER_CUT_NEAR_S, 0.06 s, of the one before; the parts' last notes by their ends), their ends within
// PJ_SINGER_CUT_SPAN_S, 0.25 s, end at one time, the middle of their ends: each part's rehearsal
// brings its word's last sound there as it did to its own end. The beginnings stay each part's. Returns the notes
// given an end. PJ_SINGER_CUT_TOGETHER=0: each its own; PJ_SINGER_ADDS names each ("cut section").
int JazzSinger::cutTogether(const std::vector<JazzSinger*>& s) {
  static const bool kOn = knobD("PJ_SINGER_CUT_TOGETHER", 1) > 0;
  static const double kNear = knobD("PJ_SINGER_CUT_NEAR_S", 0.06), kSpan = knobD("PJ_SINGER_CUT_SPAN_S", 0.25), kGap = knobD("PJ_SINGER_CUT_GAP_S", 0.15);
  for (JazzSinger* j : s) j->cutAt_.assign(j->note_.size(), -1.0);
  if (!kOn || s.size() < 2) return 0;
  struct End { size_t a, i; double off, key; };  // (key: its next note's beginning; the part's last: its end, apart)
  std::vector<End> ends;
  for (size_t a = 0; a < s.size(); ++a) {
    const JazzSinger* k = s[a];
    std::vector<char> last(k->note_.size(), 0);
    for (const Phrase& q : k->phrase_)
      if (q.count > 0 && size_t(q.first + q.count - 1) < last.size()) last[size_t(q.first + q.count - 1)] = 1;
    for (size_t i = 0; i < k->note_.size(); ++i) {
      const SungNote& n = k->note_[i];
      if (n.off - n.on < 0.1) continue;
      if (i + 1 == k->note_.size()) ends.push_back({a, i, n.off, 1e6 + n.off});
      else if (last[i] || k->note_[i + 1].on - n.off >= kGap) ends.push_back({a, i, n.off, k->note_[i + 1].on});
    }
  }
  std::sort(ends.begin(), ends.end(), [](const End& x, const End& y) { return x.key < y.key; });
  int given = 0;
  for (size_t b = 0; b < ends.size();) {
    size_t e = b + 1;
    while (e < ends.size() && ends[e].key - ends[e - 1].key <= kNear) ++e;
    // (one end a part: its first; two parts or more)
    std::vector<End> g;
    for (size_t x = b; x < e; ++x)
      if (std::none_of(g.begin(), g.end(), [&](const End& y) { return y.a == ends[x].a; })) g.push_back(ends[x]);
    // (the most ends within PJ_SINGER_CUT_SPAN_S, the latest such; a part that rested long before the same beginning
    // is not of this cut-off)
    std::sort(g.begin(), g.end(), [](const End& x, const End& y) { return x.off < y.off; });
    size_t from = 0, to = 0;
    for (size_t x = 0, y = 0; y < g.size(); ++y) {
      while (g[y].off - g[x].off > kSpan) ++x;
      if (y + 1 - x >= to - from) from = x, to = y + 1;
    }
    g = std::vector<End>(g.begin() + long(from), g.begin() + long(to));
    std::vector<double> offs;
    for (const End& y : g) offs.push_back(y.off);
    if (g.size() >= 2) {
      const double t = offs.size() % 2 ? offs[offs.size() / 2] : 0.5 * (offs[offs.size() / 2 - 1] + offs[offs.size() / 2]);
      for (const End& y : g) {
        s[y.a]->cutAt_[y.i] = t, ++given;
        if (std::getenv("PJ_SINGER_ADDS"))
          std::fprintf(stderr, "adds %u %.3f cut section (its end %+.0f ms to the section's, with %zu parts)\n", s[y.a]->salt_, s[y.a]->note_[y.i].on, 1e3 * (t - y.off), g.size());
      }
    }
    b = e;
  }
  return given;
}

// The section's staggered breath in notes held longer than a breath (SingerDesign.md 10.2; setScore breathes them):
// the parts holding long notes at once (each such note, as the score gives it, over PJ_SINGER_HOLD_MOST_S, 10 s,
// sharing 0.7 of the shorter's time with another) breathe in turn, never two together: each as often as it needs,
// its breaths evenly through its note and moved by its place among them, 1/k of a breath's spacing apart, so that
// one is out at a time; each part then planned again. Returns the breaths placed.
int JazzSinger::staggerHolds(const std::vector<JazzSinger*>& s) {
  static const double kHoldMost = knobD("PJ_SINGER_HOLD_MOST_S", 10);
  if (kHoldMost <= 0) return 0;
  struct Held { size_t a; double on, off; };
  std::vector<Held> held;
  for (size_t a = 0; a < s.size(); ++a)
    for (const SungNote& n : s[a]->scoreIn_.notes)
      if (n.off - n.on > kHoldMost) held.push_back({a, n.on, n.off});
  std::vector<std::vector<double>> give(s.size());
  std::vector<char> done(held.size(), 0);
  int placed = 0;
  for (size_t x = 0; x < held.size(); ++x) {
    if (done[x]) continue;
    std::vector<size_t> g{x};
    for (size_t y = x + 1; y < held.size(); ++y) {
      if (done[y] || std::any_of(g.begin(), g.end(), [&](size_t z) { return held[z].a == held[y].a; })) continue;
      const double both = std::min(held[x].off, held[y].off) - std::max(held[x].on, held[y].on);
      if (both >= 0.7 * std::min(held[x].off - held[x].on, held[y].off - held[y].on)) g.push_back(y);
    }
    for (size_t z : g) done[z] = 1;
    if (g.size() < 2) continue;
    const double k = double(g.size());
    for (size_t r = 0; r < g.size(); ++r) {
      const Held& h = held[g[r]];
      const double len = h.off - h.on;
      const int nb = holdBreathCount(len, kHoldMost, int(g.size()));
      const double step = len / (nb + 1);
      for (int m = 1; m <= nb; ++m) {
        const double t = h.on + step * m + (double(r) - 0.5 * (k - 1)) * step / k;
        if (t > h.on + 2 && t < h.off - 2) give[h.a].push_back(t), ++placed;
      }
    }
  }
  std::vector<char> need(s.size(), 0);
  for (size_t a = 0; a < s.size(); ++a) {
    if (give[a].empty() && s[a]->holdBreaths_.empty()) continue;
    s[a]->holdBreaths_ = give[a];
    need[a] = 1;
  }
  for (bool more = true; more;) {
    more = false;
    for (size_t b = 0; b < s.size(); ++b) {
      if (need[b]) continue;
      for (size_t a = 0; a < s.size(); ++a)
        if (need[a] && (s[b]->clockLead_ == s[a] || s[b]->lead_ == s[a])) { need[b] = 1, more = true; break; }
    }
  }
  for (size_t a = 0; a < s.size(); ++a) {
    if (!need[a]) continue;
    JazzSinger* k = s[a];
    ScoreIn in = k->scoreIn_;
    const JazzSinger* lead = k->clockLead_;
    if (!k->clockHad_) k->clockLead_ = nullptr;
    k->setScore(std::move(in.notes), std::move(in.others), std::move(in.heard), in.style);
    k->clockLead_ = lead;
  }
  return placed;
}

int JazzSinger::together(const std::vector<JazzSinger*>& singers) {
  static const bool kOn = knobD("PJ_SINGER_TOGETHER", 1) > 0;
  std::vector<JazzSinger*> s;
  for (JazzSinger* j : singers)
    if (j && !j->note_.empty() && !j->noLevel_) s.push_back(j);
  if (!kOn || s.size() < 2) return 0;
  breatheTogether(s);
  staggerHolds(s);
  // Refresh harmony-derived state (harm, diss_, leans, goals, clock, line) with the other singers' notes
  // before cutTogether() so a cappella suspensions lean and linger just like accompanied ones.
  // PJ_SINGER_TOGETHER_HARM=0: leave setScore()'s instrument-only harmony as before.
  if (static const bool kTogetherHarm = knobD("PJ_SINGER_TOGETHER_HARM", 1) > 0; kTogetherHarm) {
    std::vector<std::vector<HeardNote>> allHeard(s.size());
    for (size_t a = 0; a < s.size(); ++a) {
      for (const HeardNote& h : s[a]->heardKept_)
        if (!h.voice) allHeard[a].push_back(h);
      for (size_t b = 0; b < s.size(); ++b) {
        if (b == a) continue;
        const bool hasWr = s[b]->wrOn_.size() == s[b]->note_.size() && s[b]->wrOff_.size() == s[b]->note_.size();
        for (size_t i = 0; i < s[b]->note_.size(); ++i) {
          const SungNote& n = s[b]->note_[i];
          HeardNote h;
          h.on = hasWr ? s[b]->wrOn_[i] : n.on, h.off = hasWr ? s[b]->wrOff_[i] : n.off;
          h.ch = 32 + int(b), h.pitch = n.key, h.vel = n.vel, h.fam = kBandChoir, h.voice = true;
          allHeard[a].push_back(h);
        }
      }
    }
    for (size_t a = 0; a < s.size(); ++a) {
      JazzSinger* k = s[a];
      const bool hasWr = k->wrOn_.size() == k->note_.size() && k->wrOff_.size() == k->note_.size();
      if (hasWr && !k->latam_.on())
        for (size_t i = 0; i < k->note_.size(); ++i) k->note_[i].on = k->wrOn_[i], k->note_[i].off = k->wrOff_[i];
      k->readHarmony(allHeard[a]);
      if (!k->latam_.on()) {
        k->findLeans();
        k->findGoals();
        const JazzSinger* lead = k->clockLead_;
        if (!k->clockHad_) k->clockLead_ = nullptr;
        k->leanClock();
        k->clockLead_ = lead;
        k->buildLine();
      }
    }
  }
  cutTogether(s);
  auto mid = [](const JazzSinger* j) {
    std::vector<int> k;
    for (const SungNote& n : j->note_) k.push_back(n.key);
    std::sort(k.begin(), k.end());
    return k[k.size() / 2];
  };
  std::stable_sort(s.begin(), s.end(), [&](const JazzSinger* a, const JazzSinger* b) { return mid(a) < mid(b); });
  // Roles (backing vs solo) computed once by own-word share so Backing and Follow agree on who the lead is.
  std::vector<double> ownShare(s.size(), 0.0);
  std::vector<size_t> ownCount(s.size(), 0);
  double mostOwn = 0;
  for (size_t i = 0; i < s.size(); ++i) {
    size_t w = 0;
    for (const SungNote& n : s[i]->note_) w += !n.lent && !n.lyric.empty();
    ownCount[i] = w;
    ownShare[i] = double(w) / double(std::max<size_t>(1, s[i]->note_.size()));
    mostOwn = std::max(mostOwn, ownShare[i]);
  }
  std::vector<char> isSolo(s.size(), 0);
  for (size_t i = 0; i < s.size(); ++i) isSolo[i] = mostOwn > 0.2 && ownShare[i] >= 0.5 * mostOwn;
  int moved = 0;
  for (size_t a = 0; a < s.size(); ++a) {
    std::vector<HeardNote> heard, under;
    for (const HeardNote& h : s[a]->heardKept_)
      if (!h.voice) heard.push_back(h);
    under = heard;
    for (size_t b = 0; b < s.size(); ++b) {
      if (b == a) continue;
      for (const SungNote& n : s[b]->note_) {
        HeardNote h;
        h.on = n.on, h.off = n.off, h.ch = 32 + int(b), h.pitch = n.key, h.vel = n.vel, h.fam = kBandChoir, h.voice = true;
        h.cents = b < a ? n.cents - (tunedToMaqam() ? 0.0f : float(concertPitchCents())) : 0.0f;  // (against the piece's own pitch, as the keys are)
        heard.push_back(h);
        if (b < a) under.push_back(h);
      }
    }
    s[a]->hearOthers(heard);
    s[a]->heardKept_ = heard;
    // (the owner, 2026-12-09, of "Abide with me": "the background voices should likely sing less loud than solist
    // voices with words -- now it is the opposite". The line with the words is the one with the most of its own:
    // a hymn's words stand under the soprano; the lower lines sing them lent (src/musicxml.cc), or hum, or carry a
    // few stray words of their own (Abide's tenor lines: the editor's note and the later verses printed under the
    // bass, a third of their notes). A line whose own words cover under half the share the most worded line's do is
    // backing: its notes sung with a note of such a line PJ_SINGER_BACKING_DB, 6, under their level where they have
    // no word (a hum, a vowel: the background), PJ_SINGER_BACKING_WORDS_DB, 3, where they sing words (a hymn's lower
    // voices on the soprano's words: the chorus, the melody a little ahead of it); the balance's lift does not undo
    // it. And more where there are several of them: PJ_SINGER_BACKING_MANY, 0.5, of 10 log10 of their number (four
    // backing lines: 3 dB more; measured on Abide, each of four 3 to 8 dB under the soprano still summed to her level,
    // and with the extra the group sits some 3 dB under her). Lines with their own words alike (a part song): none.
    // 0: as before.)
    {
      static const double kBacking = knobD("PJ_SINGER_BACKING_DB", 6), kBackingWords = knobD("PJ_SINGER_BACKING_WORDS_DB", 3);
      static const double kMany = knobD("PJ_SINGER_BACKING_MANY", 0.5);
      int lines = 0;
      for (size_t j = 0; j < s.size(); ++j) lines += mostOwn > 0.2 && !isSolo[j] && s[j]->note_.size() > 12;
      const double extra = kMany * 10 * std::log10(std::max(1, lines));
      std::vector<float>& f = s[a]->forwardDb_;
      if (f.size() != s[a]->note_.size()) f.assign(s[a]->note_.size(), 0.0f);
      s[a]->backing_.assign(s[a]->note_.size(), 0);
      int backed = 0;
      const bool back = kBacking > 0 && mostOwn > 0.2 && !isSolo[a];
      for (size_t i = 0; back && i < s[a]->note_.size(); ++i) {
        const SungNote& n = s[a]->note_[i];
        bool solo = false, above = false;
        for (size_t b = 0; b < s.size() && !solo; ++b)
          if (b != a && isSolo[b])
            for (const SungNote& m : s[b]->note_)
              if (m.on < n.off - 0.05 && m.off > n.on + 0.05) { solo = true, above = n.key > m.key; break; }
        // (10.1, "high harmony backs off": a backing note above the line with the words, where the ear takes the top
        // voice for the tune, PJ_SINGER_BACKING_HIGH_DB, 2, more under)
        static const double kHigh = knobD("PJ_SINGER_BACKING_HIGH_DB", 2);
        if (solo) f[i] -= float((n.lyric.empty() ? kBacking : kBackingWords) + extra + (above ? kHigh : 0.0)), ++backed, s[a]->backing_[i] = 1;
      }
      if (std::getenv("PJ_SINGER_ADDS")) {
        std::fprintf(stderr, "adds %u 0 balance backing %d notes -%.1f/-%.1f dB ensemble (a %s, %zu notes, its own words on %.0f %%, the most worded line's %.0f %%)\n", s[a]->salt_, backed,
                     kBacking, kBackingWords, s[a]->voiceName(), s[a]->note_.size(), 100 * ownShare[a], 100 * mostOwn);
      }
    }
    // (10.1, "Follow. A harmony or backing singer's ... urge and extent are pulled toward the lead's by a follow
    // weight": a backing line's tension T, its way to the phrase's goal and what follows it (the level, the vibrato's
    // extent), is the line with the words' by PJ_SINGER_FOLLOW, 0.7, and its own by the rest: the section shapes the
    // tune's phrase, not each line its own melodic peak. 0: its own.)
    {
      static const double kFollow = knobD("PJ_SINGER_FOLLOW", 0.7);
      JazzSinger* k = s[a];
      const JazzSinger* lead = nullptr;
      size_t lw = 0;
      for (size_t j = 0; j < s.size(); ++j)
        if (j != a && isSolo[j] && ownCount[j] > lw) lw = ownCount[j], lead = s[j];
      if (!lead)
        for (size_t j = 0; j < s.size(); ++j)
          if (j != a && ownCount[j] > lw) lw = ownCount[j], lead = s[j];
      const size_t nb = size_t(std::count(k->backing_.begin(), k->backing_.end(), char(1)));
      if (kFollow > 0 && lead && lead->line_.solved() && k->line_.solved() && nb > 0 && lead->line_.active(LineRow::kTension)) {
        const double from = k->note_.front().on - 1, to = k->note_.back().off + 1;
        LineGesture g;
        g.row = LineRow::kTension, g.from = from, g.to = to, g.alpha = float(kFollow), g.prep = 0, g.tau = 0.05f, g.edge = 0.05f, g.origin = Origin::kEnsemble;
        std::vector<double> own0, theirs;
        for (double t = from; t <= to; t += 0.1) {
          g.path.push_back({t, lead->line_.at(LineRow::kTension, t)});
          own0.push_back(k->line_.at(LineRow::kTension, t)), theirs.push_back(lead->line_.at(LineRow::kTension, t));
        }
        k->line_.scaleRow(LineRow::kTension, float(1 - kFollow));
        k->line_.add(g);
        if (!k->line_.active(LineRow::kTension) || k->goal_.empty()) {
          static const double kTenL = knobD("PJ_SINGER_TENSION_L", 0.08), kTenVib = knobD("PJ_SINGER_TENSION_VIB", 5);
          k->line_.couple(LineRow::kTension, LineRow::kLevel, float(kTenL));
          k->line_.couple(LineRow::kTension, LineRow::kExtent, float(kTenVib));
        }
        static const double kWander = knobD("PJ_SINGER_LINE_WANDER", 1);
        k->line_.solve(from, to, k->salt_, kWander);
        added(k->salt_, 0, "follow", "tension", kFollow, "", "ensemble");
        if (std::getenv("PJ_SINGER_ADDS")) {  // (how alike its T and the lead's, before and after)
          auto corr = [](const std::vector<double>& x, const std::vector<double>& y) {
            double mx = 0, my = 0, sxy = 0, sxx = 0, syy = 0;
            for (size_t i = 0; i < x.size(); ++i) mx += x[i], my += y[i];
            mx /= double(x.size()), my /= double(x.size());
            for (size_t i = 0; i < x.size(); ++i) sxy += (x[i] - mx) * (y[i] - my), sxx += (x[i] - mx) * (x[i] - mx), syy += (y[i] - my) * (y[i] - my);
            return sxx > 0 && syy > 0 ? sxy / std::sqrt(sxx * syy) : 0.0;
          };
          std::vector<double> own1;
          for (double t = from; t <= to; t += 0.1) own1.push_back(k->line_.at(LineRow::kTension, t));
          std::fprintf(stderr, "adds %u 0 follow tension: its T against the lead's (singer %u), correlation %.2f before, %.2f after\n", k->salt_, lead->salt_, corr(own0, theirs), corr(own1, theirs));
        }
        if (const char* path = std::getenv("PJ_SINGER_LINE_TRACE"))  // (the followed line, in PATH.follow)
          if (std::FILE* f = std::fopen((std::string(path) + ".follow").c_str(), "a")) {
            std::fprintf(f, "# singer %u\n", k->salt_);
            k->line_.trace(f);
            std::fclose(f);
          }
      }
    }
    if (tunedToMaqam() || under.empty() || s[a]->tunedCents_.size() != s[a]->note_.size()) continue;
    std::vector<float> had;
    for (SungNote& n : s[a]->note_) had.push_back(n.cents);
    for (size_t i = 0; i < s[a]->note_.size(); ++i) s[a]->note_[i].cents = s[a]->tunedCents_[i];
    s[a]->tune(std::move(under));  // (not the spectral tuning: the cents stay as they were)
    for (size_t i = 0; i < s[a]->note_.size(); ++i) {
      const float now = s[a]->note_[i].cents, d = now - s[a]->tunedCents_[i];
      if (std::fabs(d) >= 1) ++moved;
      s[a]->tunedCents_[i] = now;
      s[a]->note_[i].cents = had[i] + d;
    }
  }
  return moved;
}

void JazzSinger::setScore(std::vector<SungNote> notes, std::vector<double> others, std::vector<HeardNote> heard, Style style) {
  scoreIn_ = ScoreIn{notes, others, heard, style};  // (together(): the part planned again with the section's breaths)
  clockHad_ = clockLead_ && clockLead_->clock_.size() == clockLead_->note_.size() && !clockLead_->note_.empty();
  outside_ = 0;
  // One voice: of the notes beginning together the highest; a note ends where the next begins.
  std::stable_sort(notes.begin(), notes.end(), [](const SungNote& a, const SungNote& b) { return a.on < b.on; });
  note_.clear();
  for (const SungNote& n : notes) {
    if (n.off <= n.on) continue;
    if (!note_.empty() && n.on - note_.back().on < 0.02) {
      if (n.key > note_.back().key) note_.back() = n;
      continue;
    }
    if (!note_.empty()) note_.back().off = std::min(note_.back().off, n.on);
    note_.push_back(n);
  }
  // A note held longer than a breath lasts (SingerDesign.md 10.2: "a staggered breath is the section's plan too: each
  // seat out in turn, re-entering softly, the summed level never dipping more than 3 dB ... extended to backing
  // singers and drones"). A drone tied over eight bars at 60 bpm was one note of 33 s, sung on one breath to its end.
  // Now a note longer than PJ_SINGER_HOLD_MOST_S, 10 s, is breathed in: at the times together() gave the singer
  // (staggerHolds: the parts holding with it breathe in turn), else evenly, as few times as keep each piece under
  // that; out PJ_SINGER_HOLD_GAP_S, 0.5 s, before each, the piece before let go as any note before a silence, the
  // one after its syllable's vowel on (reentry), begun softly (sing()). 0: held whole, as before.
  {
    static const double kHoldMost = knobD("PJ_SINGER_HOLD_MOST_S", 10), kHoldGap = knobD("PJ_SINGER_HOLD_GAP_S", 0.5);
    if (kHoldMost > 0) {
      std::vector<SungNote> split;
      for (const SungNote& n : note_) {
        const double len = n.off - n.on;
        std::vector<double> at;
        for (double t : holdBreaths_)
          if (t > n.on + 2 && t < n.off - 2) at.push_back(t);
        if (at.empty() && len > kHoldMost) {
          const int nb = holdBreathCount(len, kHoldMost);
          for (int m = 1; m <= nb; ++m) at.push_back(n.on + len * m / (nb + 1));
        }
        std::sort(at.begin(), at.end());
        double from = n.on;
        for (size_t m = 0; m <= at.size(); ++m) {
          SungNote q = n;
          q.on = from;
          q.off = m < at.size() ? at[m] - kHoldGap : n.off;
          if (m > 0) q.lyric.clear(), q.reentry = true, q.accent = 0;
          if (m < at.size()) q.phraseEnd = true;
          if (!at.empty()) {
            const auto lv = [&](double t) { return n.level + (n.levelEnd - n.level) * float((t - n.on) / len); };
            q.level = lv(q.on), q.levelEnd = lv(q.off), q.swell = 0;
          }
          split.push_back(q);
          if (m < at.size()) {
            added(salt_, at[m], "breath", "in a held note", kHoldGap, "s", "ensemble");
            from = at[m];
          }
        }
      }
      note_ = std::move(split);
    }
  }
  for (const SungNote& n : note_)  // (a written hairpin through a note: PJ_SINGER_ADDS names it)
    if (n.velEnd > 0) added(salt_, n.on, "dynamic", "hairpin through the note", n.velEnd - n.vel, "velocity", "mark");
  others_ = std::move(others);
  std::sort(others_.begin(), others_.end());
  phrase_.clear();
  syl_.clear();
  at_ = 0;
  next_ = 0;
  head_ = 0;
  lastEnd_ = -1e9;
  ahead_.clear();
  aheadChest_.clear();
  meets_.clear();
  togetherVib_.clear();
  partnered_ = false;
  sent_.clear();
  bank_.reset();
  if (note_.empty()) return;
  // How performed the file is (SingerDesign.md 6.4, "Performed-ness"): a file from a record has its lay-back (its
  // notes off the grid) and its graces (notes under 80 ms) already; the singer does not add its own on top. Off the
  // grid: the median distance of the beginnings from the nearest sixteenth or triplet eighth of their beat is over
  // PJ_SINGER_PERF_GRID_MS, 12; graces: PJ_SINGER_PERF_GRACE, 0.03, of the notes or more are under 80 ms.
  // PJ_SINGER_PERFORMED=0: not looked at.
  perfTime_ = perfGrace_ = false;
  if (knobD("PJ_SINGER_PERFORMED", 1) > 0 && note_.size() >= 8) {
    static const double kGridMs = knobD("PJ_SINGER_PERF_GRID_MS", 12), kGrace = knobD("PJ_SINGER_PERF_GRACE", 0.03);
    std::vector<double> offMs;
    size_t graces = 0;
    for (const SungNote& n : note_) {
      if (n.off - n.on < 0.08) ++graces;
      if (n.inBar < 0 || n.beatLen <= 0) continue;
      const double q = double(n.inBar), d4 = std::fabs(q * 4 - std::round(q * 4)) / 4, d3 = std::fabs(q * 3 - std::round(q * 3)) / 3;
      offMs.push_back(1e3 * std::min(d4, d3) * double(n.beatLen));
    }
    if (offMs.size() >= 8) {
      std::nth_element(offMs.begin(), offMs.begin() + long(offMs.size() / 2), offMs.end());
      perfTime_ = offMs[offMs.size() / 2] > kGridMs;
    }
    perfGrace_ = double(graces) >= kGrace * double(note_.size());
    if (std::getenv("PJ_SINGER_ADDS"))
      std::fprintf(stderr, "performed %u: the notes' beginnings %.0f ms off the grid (median%s), %zu of %zu notes under 80 ms%s, %zu pitch bend points\n", salt_,
                   offMs.empty() ? -1.0 : offMs[offMs.size() / 2], perfTime_ ? ": performed, no lay-back added" : "", graces, note_.size(), perfGrace_ ? " (its own graces: no turn added)" : "", bend_.size());
  }
  iberia_ = noLevel_ || forceLang_ >= 0 || forcePress_ > 0 ? nullptr : iberiaRead(&note_, heard, salt_);  // (flamenco cante, fado: the part read in the manner, src/sing_iberia.h)
  // (blues, gospel, soul: src/sing_soul.h; then the jazz school's voice, by the part's pace, not the score's Romantic one)
  soul_ = noLevel_ ? nullptr : soulBefore(&note_, heard, salt_);
  if (soul_ && !std::getenv("PJ_SINGER_STYLE")) style = kAuto;
  plan(style);
  wrOn_.clear(), wrOff_.clear(), breathAt_.clear();  // (together(): the written times and the breaths as planned)
  for (const SungNote& sn : note_) wrOn_.push_back(sn.on), wrOff_.push_back(sn.off);
  cutAt_.assign(note_.size(), -1.0);
  for (size_t k = 1; k < phrase_.size(); ++k) breathAt_.push_back(phrase_[k].first);
  {  // (the Mande jeli, Yoruba song and their tones on Bambara or Yoruba words: src/sing_westafrican.h)
    std::vector<std::pair<int, int>> ph;
    for (const Phrase& q : phrase_) ph.push_back({q.first, q.count});
    wa_ = noLevel_ ? nullptr : westAfricanManner(&note_, ph, newSyl_, lyr_.empty() ? -1 : int(lang_), salt_, voiceName());
  }
  // (a Latin American manner on Spanish or Portuguese words, src/sing_latam.h: chosen here, planned in leanClock)
  latam_ = LatamPlan{};
  if (!lyr_.empty() && !noLevel_ && !iberia_) latam_.m = chooseLatam(lang_, about_, note_, heard, &latam_.why);
  // (the harmony under each note: the other parts' pitch classes sounding with it; and how busy they are)
  readHarmony(heard);
  for (SungNote& sn : note_)
    sn.busy = float((std::upper_bound(others_.begin(), others_.end(), sn.on + 1) - std::lower_bound(others_.begin(), others_.end(), sn.on - 1)) / 2.0);
  // What the singer hears of the others (the owner, 2026-12-07: "all the musicians need to collaborate for the
  // pppp and ffff feelings ... musicians need themselves constantly listen and balanced themselves, a solist
  // should not be below the accompaniment in a usual case"). At each sung note the others' loudness: every note
  // of theirs sounding in its first 0.6 s, by its key's velocity (the power as its fourth power: 12 dB a
  // doubling) and dying away since its beginning (0.8 s); against the median of it over the part, dB. And the
  // piece's middle mark: the part's median velocity.
  hearOthers(heard);
  heardKept_ = heard;
  tune(std::move(heard));
  tunedCents_.clear();
  for (const SungNote& sn : note_) tunedCents_.push_back(sn.cents);  // (together(): what the tuning alone gave)
  if (iberia_) iberiaTune(*iberia_, &note_);  // (the Andalusian cadence's degrees: src/sing_iberia.h)
  // Buoyed (the author, 2026-11-26): a singer leans to the top side of the pitch, which the ear takes
  // as bright and alive where the same amount flat is tired and out of tune: PJ_SINGER_BUOY_C (5)
  // cents up on every note, except one the spectra have pulled 6 cents or more down (a major third
  // locking under its chord, which pushed sharp would beat).
  {
    // (the owner, 2026-12-07: "if there is an intentional 'detuning' approach in pajupilli's voice, we may want to make
    // it 10x less intensive": 0.5 cents, from 5)
    static const float kBuoy = float(knobD("PJ_SINGER_BUOY_C", 0.5));
    for (SungNote& sn : note_)
      if (sn.cents > -6 || tunedToMaqam()) sn.cents += tunedToMaqam() ? 0.0f : kBuoy;
    // The concert pitch (-pitch 415: 101 cents down), after the tuning by ear, which is against keys; a maqam's cents have it already.
    if (!tunedToMaqam() && concertPitch() != 440)
      for (SungNote& sn : note_) sn.cents += float(concertPitchCents());
  }
  if (soul_) soulAfter(*soul_, &note_, heardKept_, voiceName());  // (the blue notes, the runs, the delivery)
  reg_ = nullptr;
  if (!noLevel_ && forcePress_ <= 0 && voice_ >= 0) {  // (the registers as mechanisms, a yodel: src/sing_registers.h)
    std::vector<std::pair<int, int>> ph;
    for (const Phrase& q : phrase_) ph.push_back({q.first, q.count});
    std::vector<std::string> text(note_.size());
    for (size_t i = 0; i < note_.size() && i < syllOf_.size() && i < newSyl_.size(); ++i)
      if (newSyl_[i] && syllOf_[i] >= 0 && size_t(syllOf_[i]) < lyr_.size()) text[i] = lyr_[size_t(syllOf_[i])].text;
    reg_ = registerPlan(&note_, ph, text, name_, style_ != kAuto && styleRow().classicalSchool,
                        RegisterVoice{kVoices[voice_].name, kVoices[voice_].kneeHz, kVoices[voice_].knee2Hz, kVoices[voice_].woman, ensemble_ >= 3,
                                      style_ != kAuto ? styleRow().registers : -1, style_ != kAuto ? styleRow().regManTop : 0.4f,
                                      style_ != kAuto ? styleRow().regZoneKeys : 0.0f, style_ != kAuto ? styleRow().regHeadSq : 1.0f,
                                      delivery_, deliveryWhy_}, salt_);
  }
  planFry();
  planAir();
  findLeans();
  findGoals();
  leanClock();
  buildLine();
  {  // (a raga's gestures: src/sing_hindustani.h)
    std::vector<int> firsts;
    for (const Phrase& ph : phrase_) firsts.push_back(ph.first);
    hind_ = forceLang_ >= 0 || noLevel_ || (!lyr_.empty() && lang_ != LyricLang::kHindi) /* (words of another language: not this manner) */ ? nullptr : hindustaniPlan(note_, newSyl_, firsts, salt_);
    if (hind_) std::fprintf(stderr, "  (the singer: %s)\n", hind_->summary().c_str());
  }
  if (japan_) {  // (the Japanese manner's gestures, now that the phrases are known: src/sing_japan.h)
    std::vector<int> firsts;
    for (const Phrase& ph : phrase_) firsts.push_back(ph.first);
    japan_->plan(note_, firsts, lastOfSyl_, salt_);
  }
  if (std::getenv("PJ_SINGER_TRACE"))
    for (const SungNote& n : note_)
      std::fprintf(stderr, "singer cue: t=%.3f key %d %s level %.2f -> %.2f swell %.2f at %.2f, vibrato x%.2f from %.2f s, rate x%.2f\n", n.on, n.key,
                   n.cued ? "directed" : "own", n.level, n.levelEnd, n.swell, n.swellPeak, n.vibDepth, n.vibDelay, n.vibRate);
}

// The line (SingerDesign.md 3; the design's first step of building: the line on today's controls). The whole
// part's L and W as rows of one equation, in the song's time, in place of each note's own straight lines:
// - L: each note's level as the director gave it (its beginning, its end, its swell) is a gesture whose path is
//   that shape; the row follows it by its own inertia, so a hairpin has no corner at a note's border and a level
//   reaches the next note's without a step. Where the level between two notes changes at once by
//   PJ_SINGER_LINE_JUMP (0.15: 2 dB of the drama) or more, that is written abrupt (a new dynamic with no hairpin
//   to it) and is a jump, at the consonant before the note: nothing falls or rises before it.
// - W: each syllable's push from its consonant on (60 ms before the note), easing over its first 0.3 s as before;
//   up at once and down by the row's slower speed, so an unweighted syllable begins on what the one before left.
// - the singer's own small wander on L (PJ_SINGER_LINE_WANDER x the row's; 0: none).
// PJ_SINGER_LINE=0: the notes' own lines as before (for the listening pair; then it goes).
// PJ_SINGER_LINE_TRACE=file: the rows as solved, a line every 20 ms.
// The dissonances leaned on (SingerDesign.md 6.3): one that resolves by step into a joined note less dissonant,
// which falls no heavier in the bar than it.
void JazzSinger::findLeans() {
  leanOn_.assign(note_.size(), 0);
  if (diss_.size() != note_.size()) return;
  for (size_t k = 0; k + 1 < note_.size(); ++k)
    leanOn_[k] = diss_[k] >= 0.4f && diss_[k + 1] < diss_[k] - 0.3f && note_[k + 1].on - note_[k].off < 0.05 && std::abs(note_[k + 1].key - note_[k].key) >= 1 &&
                 std::abs(note_[k + 1].key - note_[k].key) <= 2 && note_[k].beat >= note_[k + 1].beat;
}

// A phrase's goal is found, not assumed (SingerDesign.md 6.3). The evidence for a note being the goal: its
// length (0.3), the melodic peak (0.25), its place in the bar (0.15), its syllable's weight (0.15), the
// director's level on it (0.15), each against the phrase's own notes, and a dissonance against the other parts
// on a strong place in the bar (0.15: the harmony's own goal). The goal is the note with the most; how sure, by
// how far it stands over the phrase's mean (0.15 over: not at all; 0.45: sure). The last note's length counts
// less: a cadence is long without being the goal. A phrase whose notes are alike has no goal and stays level.
// PJ_SINGER_TENSION (1) x how sure; 0: no goals.
void JazzSinger::findGoals() {
  static const double kTension = knobD("PJ_SINGER_TENSION", 1);
  goal_.clear();
  if (kTension <= 0) return;
  for (size_t ph = 0; ph < phrase_.size(); ++ph) {
    const Phrase& p = phrase_[ph];
    if (p.count < 3) continue;
    double maxLen = 0, lvLo = 1e9, lvHi = -1e9;
    int keyLo = 127, keyHi = 0;
    for (int i = p.first; i < p.first + p.count; ++i) {
      const SungNote& n = note_[i];
      maxLen = std::max(maxLen, n.off - n.on);
      keyLo = std::min(keyLo, n.key), keyHi = std::max(keyHi, n.key);
      const double lv = std::max(n.level, n.levelEnd) + std::max(0.0f, n.swell);
      lvLo = std::min(lvLo, lv), lvHi = std::max(lvHi, lv);
    }
    double best = -1, mean = 0;
    int goal = p.first;
    for (int i = p.first; i < p.first + p.count; ++i) {
      const SungNote& n = note_[i];
      const double lv = std::max(n.level, n.levelEnd) + std::max(0.0f, n.swell);
      // (the phrase's last note is long as a cadence is: its length counts for 0.4 of itself)
      const double score = 0.3 * (i + 1 == p.first + p.count ? 0.4 : 1.0) * (n.off - n.on) / maxLen + 0.25 * (keyHi > keyLo ? double(n.key - keyLo) / (keyHi - keyLo) : 0.0) +
                           0.15 * (n.beat >= 0 ? n.beat : 0.5) + 0.15 * weight_[i] + 0.15 * (lvHi - lvLo > 0.02 ? (lv - lvLo) / (lvHi - lvLo) : 0.0) +
                           0.15 * (diss_.size() == note_.size() ? diss_[i] * std::max(0.3f, n.beat) : 0.0);
      mean += score / p.count;
      if (score > best) best = score, goal = i;
    }
    const double sure = std::clamp((best - mean - 0.15) / 0.3, 0.0, 1.0) * kTension;
    if (std::getenv("PJ_SINGER_TRACE"))
      std::fprintf(stderr, "singer goal: phrase at %.2f s (%d notes): note %d at %.2f s, key %d \"%s\", sure %.2f\n", note_[p.first].on, p.count, goal - p.first + 1,
                   note_[goal].on, note_[goal].key, note_[goal].lyric.c_str(), sure);
    if (sure > 0.02) goal_.push_back({int(ph), goal, sure});
  }
}

// The singer's clock (SingerDesign.md 3.9), for the Lied: the voice's time bends against the piano's, which
// keeps its pulse. (The owner, 2026-12-06, gave a text on microtiming in German Lieder: the agogic delay before
// the peak, 30 to 100 ms; consonants early and the vowel on the beat or just after it; pushing forward through
// a rise and holding back at the climax; weak syllables compressed toward the stressed word, which gets the
// width; lingering on a dissonance and moving quicker through its resolution; "steal and repay".)
// The lean D (ms, late positive) is a row: every note begins D later than written; D goes back to nothing by
// itself (tau 0.25 s), so what is stolen is repaid within the bar or two. Its gestures, by the phrase's goal
// (findGoals) and how sure it is:
// - ahead through the way to the goal: up to PJ_SINGER_CLOCK_AHEAD (20 ms) early, most at two thirds of the way;
// - held back at the goal: its vowel PJ_SINGER_CLOCK_DELAY (60 ms) late, the note before it a third of that;
//   let go through the goal.
// And note by note, on top (the same steal and repay: only a border between two notes moves):
// - a weak syllable (weight under 0.2) after a weighted one (0.5 or more) begins later, by PJ_SINGER_CLOCK_WEAK
//   (0.08) of the weighted note's length, 30 ms at most: the stressed word wider, the light one quicker;
// - a dissonance leaned on (buildLine's leans) is held longer: its resolution begins later by
//   PJ_SINGER_CLOCK_LINGER (0.1) of its length x how dissonant, 40 ms at most.
// The written rhythm is kept: no note begins more than a quarter of the shorter note beside it away from its
// place, and none before the note ahead of it. The schools without a beat to lean on in this way (the scat
// styles: their own laying back; the Baroque: a steady dance pulse) are left. A harmony singer takes its lead's
// clock on the notes they begin together. PJ_SINGER_CLOCK (1) x all of it; 0: the written times.
void JazzSinger::leanClock() {
  static const double kClock = knobD("PJ_SINGER_CLOCK", 1), kAhead = knobD("PJ_SINGER_CLOCK_AHEAD", 20), kDelay = knobD("PJ_SINGER_CLOCK_DELAY", 60);
  static const double kWeak = knobD("PJ_SINGER_CLOCK_WEAK", 0.08), kLinger = knobD("PJ_SINGER_CLOCK_LINGER", 0.1);
  const size_t n = note_.size();
  clock_.assign(n, 0.0f);
  if (latam_.on() && !lead_ && n > 0) {  // (the manner's own clock, vibrato, levels and pitch gestures: src/sing_latam.h)
    std::vector<int> firsts;
    for (const Phrase& p : phrase_) firsts.push_back(p.first);
    planLatam(&latam_, &note_, firsts, weight_, salt_, voice_ >= 0 && kVoices[voice_].woman >= 0.5f);
    clock_ = latam_.clock;
    return;
  }
  if (kClock <= 0 || n == 0 || noLevel_ || hindustaniPiece().on) return;  // (a raga's piece: the written times, sam exact: src/sing_hindustani.h)
  std::vector<double> shift(n, 0.0);
  if (manner_.on() && !lead_) {  // (an African choir's manner, src/sing_african.h: the written times, the group's; a leader's entries a little ahead)
    for (size_t i = 0; i < n; ++i) shift[i] = -manner_.aheadAt(note_[i].on);
  } else
  if (lead_) {  // (the lead's clock on the notes begun together)
    if (lead_->clock_.size() != lead_->note_.size()) return;
    size_t k = 0;
    for (size_t i = 0; i < n; ++i) {
      while (k < lead_->note_.size() && lead_->note_[k].on - lead_->clock_[k] < note_[i].on - 0.02) ++k;
      if (k < lead_->note_.size() && std::fabs(lead_->note_[k].on - lead_->clock_[k] - note_[i].on) <= 0.02) shift[i] = lead_->clock_[k];
    }
  } else if (clockLead_ && clockLead_->clock_.size() == clockLead_->note_.size() && !clockLead_->note_.empty()) {
    // (singers of several parts, shareClock: the first one's lean, read at each note's written time. Each of four
    // parts leaning by its own goals put a chord's entries up to PJ_SINGER_CLOCK_DELAY apart.)
    const std::vector<SungNote>& ln = clockLead_->note_;
    const std::vector<float>& lc = clockLead_->clock_;
    size_t k = 0;
    for (size_t i = 0; i < n; ++i) {
      const double t = note_[i].on;
      while (k + 1 < ln.size() && ln[k + 1].on - lc[k + 1] <= t + 1e-4) ++k;
      const double t0 = ln[k].on - lc[k];
      if (t < t0 - 1e-4) { shift[i] = t0 - t <= 2 ? lc[k] * (1 - (t0 - t) / 2) : 0.0; continue; }  // (before the first's first note)
      if (k + 1 >= ln.size()) { shift[i] = t - t0 <= 2 ? lc[k] * (1 - (t - t0) / 2) : 0.0; continue; }
      const double t1 = ln[k + 1].on - lc[k + 1], u = t1 > t0 ? (t - t0) / (t1 - t0) : 0.0;
      // (across a rest of the first's: its lean let go, as the row does by itself)
      shift[i] = t1 - t0 > 2 ? (t - t0 < t1 - t ? lc[k] * std::max(0.0, 1 - (t - t0)) : lc[k + 1] * std::max(0.0, 1 - (t1 - t))) : lc[k] + (lc[k + 1] - lc[k]) * u;
    }
  } else {
    if (style_ == kAuto || styleRow().phraseClock <= 0) return;  // (the style's phrase_clock: the Lied's and the classical aria's)
    SingLine clock;
    for (const Goal& gl : goal_) {
      const Phrase& p = phrase_[gl.phrase];
      if (gl.note == p.first) continue;  // (nothing to hold back from)
      const SungNote& first = note_[p.first];
      const SungNote& g0 = note_[gl.note];
      const SungNote& before = note_[gl.note - 1];
      LineGesture g;
      g.row = LineRow::kLean;
      g.from = first.on, g.to = g0.off;
      g.prep = 0, g.tau = 0.07f, g.edge = 0.03f, g.origin = Origin::kReading, g.ref = gl.note;
      const double late = kClock * kDelay * gl.sure, early = gl.note - p.first >= 3 ? kClock * kAhead * gl.sure : 0.0;
      g.path.push_back({first.on, 0.0f});
      if (early > 0) g.path.push_back({first.on + 0.67 * (before.on - first.on), float(-early)});
      // (the row is a delay of 2 tau behind its target: the target is at the goal's lateness that much before)
      g.path.push_back({before.on - 0.14, float(early > 0 ? -0.5 * early : 0.0)});
      g.path.push_back({g0.on - 0.14, float(late)});
      g.path.push_back({g0.on, float(late)});
      g.path.push_back({g0.off, float(0.3 * late)});
      clock.add(g);
    }
    clock.solve(note_.front().on - 1, note_.back().off + 1, salt_, 0);
    for (size_t i = 0; i < n; ++i) shift[i] = 1e-3 * clock.at(LineRow::kLean, note_[i].on);
    for (size_t i = 1; i < n; ++i) {
      if (note_[i].on - note_[i - 1].off >= 0.05) continue;  // (not joined: no border to move)
      const double len = note_[i - 1].off - note_[i - 1].on;
      double more = 0;
      if (weight_[i] < 0.2 && weight_[i - 1] >= 0.5) more += kClock * std::min(kWeak * len, 0.03);
      if (i < leanOn_.size() && leanOn_[i - 1]) more += kClock * std::min(kLinger * len * diss_[i - 1], 0.04);
      // (the two together 40 ms at most, and with the lean no note over PJ_SINGER_CLOCK_MOST, 80 ms, from its place)
      static const double kMost = knobD("PJ_SINGER_CLOCK_MOST", 80) * 1e-3;
      shift[i] = std::clamp(shift[i] + std::min(more, 0.04), -kMost, kMost);
    }
  }
  // The rehearsal's check of the written rhythm (6.7: "dotted ratios, triplets"): where two inter-onset intervals
  // in a row stand 1.8 : 1 or more apart as written (a dotted figure, a double-dotted one, a triplet's long-short),
  // the moves must keep their ratio within PJ_SINGER_CLOCK_RATIO, 1.15 (15 %), either way; else the middle note's
  // move is drawn back towards the one that keeps it exactly, a tenth at a time, until it does. The neighbours'
  // moves are left. 0: no check.
  int rhythmKept = 0;
  double worstRatio = 0;
  if (static const double kRatio = knobD("PJ_SINGER_CLOCK_RATIO", 1.15); kRatio > 1) {
    for (size_t i = 0; i + 2 < n; ++i) {
      const double A = note_[i + 1].on - note_[i].on, B = note_[i + 2].on - note_[i + 1].on;
      if (A <= 0.03 || B <= 0.03 || A > 2.0 || B > 2.0) continue;
      const double r = A / B;
      if (r < 1.8 && r > 1 / 1.8) continue;
      auto dev = [&](double x) { return std::fabs(std::log(((A + x - shift[i]) / std::max(1e-3, B + shift[i + 2] - x)) / r)); };
      worstRatio = std::max(worstRatio, dev(shift[i + 1]));
      if (dev(shift[i + 1]) <= std::log(kRatio)) continue;
      const double exact = (r * shift[i + 2] + shift[i]) / (1 + r), was = shift[i + 1];
      for (int k = 9; k >= 0 && dev(shift[i + 1]) > std::log(kRatio); --k) shift[i + 1] = exact + (was - exact) * k / 10.0;
      ++rhythmKept;
    }
  }
  // (the written rhythm kept; the notes' beginnings moved, a joined note's end with the next beginning, a free
  // end with its own beginning)
  std::vector<double> on(n), off(n);
  for (size_t i = 0; i < n; ++i) {
    const double len = note_[i].off - note_[i].on, prev = i > 0 ? note_[i - 1].off - note_[i - 1].on : len;
    const double most = 0.25 * std::min(len, prev);
    shift[i] = std::clamp(shift[i], -most, most);
    on[i] = note_[i].on + shift[i];
  }
  for (size_t i = 0; i < n; ++i) {
    const bool joined = i + 1 < n && note_[i + 1].on - note_[i].off < 0.05;
    off[i] = joined ? std::min(note_[i].off + shift[i + 1], on[i + 1]) : note_[i].off + shift[i];
  }
  double sum = 0, most = 0;
  for (size_t i = 0; i < n; ++i) {
    clock_[i] = float(shift[i]);
    sum += std::fabs(shift[i]), most = std::max(most, std::fabs(shift[i]));
    if (std::getenv("PJ_SINGER_CLOCK_DUMP")) std::fprintf(stderr, "clockdump %u %.4f %.2f\n", salt_, note_[i].on, 1e3 * shift[i]);
    if (std::getenv("PJ_SINGER_TRACE") && std::fabs(shift[i]) >= 0.02)
      std::fprintf(stderr, "singer clock: %.2f s, key %d \"%s\" %+.0f ms\n", note_[i].on, note_[i].key, note_[i].lyric.c_str(), 1e3 * shift[i]);
    note_[i].on = on[i], note_[i].off = std::max(off[i], on[i] + 0.03);
  }
  if (std::getenv("PJ_SINGER_TRACE") || std::getenv("PJ_SINGER_CLOCK_LOG"))
    std::fprintf(stderr, "singer clock: %zu notes moved by %.1f ms on average, %.0f ms at most; %d moves drawn back to keep a dotted or triplet figure's ratio (the worst %.0f %% off before)\n", n, 1e3 * sum / n, 1e3 * most, rhythmKept, 100 * (std::exp(worstRatio) - 1));
}

// The vowels' opening towards "ah" by the pitch, where words are sung (2026-12-09). The mix towards "ah"
// (PJ_SINGER_AH) and the classical school's open mouth (PJ_SINGER_CLASSICAL_OPEN) were laid on every note alike,
// and the words paid: a recogniser heard 28 % of Gute Nacht's words with them, 36 and 37 % without one or the other,
// 45 % without both (the same words spoken: 63 %); the vibrato, the head's resonances, the consonants' level and
// the throat's ring changed nothing or helped. Singers open their vowels where the pitch asks for it, towards the
// top of the voice, and keep them the words' own below. So with words the two are taken by the pitch: none up to
// the voice's register change (VoiceType::kneeHz: the baritone's 247 Hz, the mezzo's ...), all of them from its
// upper one (knee2Hz, or a fourth over the first), a smooth step between; both a fourth higher by the measure
// (PJ_SINGER_OPEN_LO_X, _HI_X, 1.335: Gute Nacht 45 % of the words heard, at 1 and 1: 40 %). Without words (scat,
// "la"): on every note, as before. PJ_SINGER_OPEN_BY_PITCH=0: on every note.
double JazzSinger::openShare(int key) const {
  static const bool kOn = knobD("PJ_SINGER_OPEN_BY_PITCH", 1) > 0;
  static const double kLoX = knobD("PJ_SINGER_OPEN_LO_X", 1.335), kHiX = knobD("PJ_SINGER_OPEN_HI_X", 1.335);
  if (!kOn || lyr_.empty() || gVoiceTry) return 1.0;
  const VoiceType& v = kVoices[voice_];
  const double lo = kLoX * double(v.kneeHz), hi = kHiX * double(v.knee2Hz > v.kneeHz ? v.knee2Hz : 1.335f * v.kneeHz);
  if (lo <= 0 || hi <= lo) return 1.0;
  const double f0 = 440 * std::exp2((key - 69) / 12.0), u = std::clamp(std::log2(f0 / lo) / std::log2(hi / lo), 0.0, 1.0);
  return u * u * (3 - 2 * u);
}

float JazzSinger::mouthOf(int index) const {
  const double kClassicalOpen = classicalOpenOf(throat() > 0) * openShare(note_[index].key);
  static const double kMigLo = knobD("PJ_SINGER_MIGRATE_LO", 523.25), kMigHi = knobD("PJ_SINGER_MIGRATE_HI", 1046.5), kMig = knobD("PJ_SINGER_MIGRATE", 0.765);
  static const double kMigSop = knobD("PJ_SINGER_MIGRATE_SOPRANO", 0.85);
  const bool scat = speechSchool();
  const double f0 = 440 * std::exp2((note_[index].key - 69) / 12.0);
  const double u = std::clamp(std::log2(f0 / kMigLo) / std::log2(kMigHi / kMigLo), 0.0, 1.0);
  const double mig = kMig * (!std::strcmp(kVoices[voice_].name, "soprano") ? kMigSop : 1.0) * std::pow(u, 1.5);
  return float(std::max(scat ? 0.0 : kClassicalOpen, mig));
}

namespace {
std::vector<const SingerDynRow*> dynRows(const char* voice);
}  // namespace

// How a long note develops (src/jazzsinger.h): how much (none under 0.6 s, all from 0.9 s; none on a piece of a
// note held over a breath) and which way (0 up, 1 down, 2 a swell, 3 a dip), from where the play is going. len:
// the note's sounding length, s.
void JazzSinger::developOf(int index, double len, double* amp, int* kind) const {
  static const double kDevelop = knobD("PJ_SINGER_DEVELOP", 1);
  const SungNote& n = note_[size_t(index)];
  const uint32_t rd = draw(salt_, 10, 0, uint32_t(index));
  const bool heldPiece = n.reentry || (size_t(index + 1) < note_.size() && note_[size_t(index + 1)].reentry);
  *amp = heldPiece ? 0.0 : kDevelop * std::clamp((len - 0.6) / 0.6 + 0.5, 0.0, 1.0) * (len >= 0.6 ? 1.0 : 0.0);
  const double trend = size_t(index) < playV_.size() ? playV_[size_t(index)] : 0.0;
  *kind = std::fabs(trend) > 0.08 && (rd >> 4) % 10 < 7 ? (trend > 0 ? 0 : 1) : (rd >> 8) % 8 == 0 ? 3 : 2;
}

// The development's level on the line (PJ_SINGER_DEVELOP_LINE, 1; 0: the note's own breath, as before). Before,
// a long note moved its own breath by +-2.2 dB round the line: up, 2.2 dB under it at its beginning and 2.2 over
// at its end; a swell, 2.2 under at both ends. Whatever the line did, the note began and ended off it and the
// next note began back on it, a step of 2.2 to 4.4 dB at the border (the owner, 2026-12-14: "loudness ramping up
// wildly and then the next note is off from the line"); and the hearing of the level, which knows the line only,
// pulled a swell's whole note down for its middle. Now the development is part of the note's gesture on L: a
// note joined to the one before begins on the line and moves from there, the row's inertia carries the level on
// into the next note without a step, and the level meant (sung(), the hearing) has it. It is the singer's play
// on the inflection layer: where the style does not open that layer (PJ_SINGER_PLAY_LICENCE: the Lied) the
// level is the line's alone, as the play's own level already was; the development's colour (the mouth, the
// folds, the vowel) stays the note's own everywhere.
bool JazzSinger::developOnLine() const {
  static const bool kDevLine = knobD("PJ_SINGER_DEVELOP_LINE", 1) > 0, kLine = knobD("PJ_SINGER_LINE", 1) > 0;
  return kDevLine && kLine && !noLevel_;
}

void JazzSinger::buildLine() {
  static const double kJump = knobD("PJ_SINGER_LINE_JUMP", 0.15), kWander = knobD("PJ_SINGER_LINE_WANDER", 1);
  line_.clear();
  paletteRows_ = false;
  if (note_.empty()) return;
  std::vector<char> firstOfPhrase(note_.size(), 0);
  for (const Phrase& p : phrase_)
    if (p.count > 0) firstOfPhrase[p.first] = 1;
  double carried = 0.4;
  for (size_t i = 0; i < note_.size(); ++i) {
    const SungNote& n = note_[i];
    const double d = n.off - n.on;
    LineGesture g;
    g.row = LineRow::kLevel;
    // (the note's span from its consonant on, to the next note's consonant; not begun early: two notes' levels
    // would blend through all of a short note. The row's own delay rounds the borders.)
    g.from = n.on - 0.06, g.to = i + 1 < note_.size() ? std::min(n.off, note_[i + 1].on - 0.06) : n.off;
    g.prep = 0;
    g.edge = 0.01f;
    g.origin = n.cued ? Origin::kReading : Origin::kNotes;
    // (the play moved the note's level, 0.02 or more of it: the singer's licence, SingerDesign.md 3.3)
    if (i < play_.size() && std::fabs(0.3f * play_[i]) >= 0.02f) g.origin = Origin::kLicence;
    g.ref = int(i);
    const double pk = std::clamp(double(n.swellPeak), 0.1, 0.9);
    const bool afterRest = i == 0 || n.on - note_[i - 1].off >= 0.25;
    // (the long note's own development, where the singer is free to play: developOnLine(), above. In the row's
    // units: the drama's dB a unit of L, as sung() and press() read it.)
    double devAmp = 0, devPerL = 1;
    int devKind = 0;
    {
      static const bool kPlayLicence = knobD("PJ_SINGER_PLAY_LICENCE", 1) > 0, kDyn = knobD("PJ_SINGER_DYN", 1) > 0;
      static const double kDramaDb = knobD("PJ_SINGER_DRAMA_DB", 14), kDynDrama = knobD("PJ_SINGER_DYN_DRAMA", 0.6);
      const bool directed = n.velEnd > 0 || (n.cued && (std::fabs(n.swell) > 0.03f || std::fabs(n.levelEnd - n.level) > 0.03f));
      if (developOnLine() && !directed && (!kPlayLicence || licensed(Origin::kLicence, kLayerInflection))) developOf(int(i), d, &devAmp, &devKind);
      const bool practised = kDyn && !speechSchool() && voice_ >= 0 && !dynRows(kVoices[voice_].name).empty();
      devPerL = practised ? kDynDrama * kDramaDb : kDramaDb;
    }
    auto develop = [&](double x) {  // (dB over the line: from the line itself where the note is joined to the one before)
      if (devAmp <= 0) return 0.0;
      const double sw = std::sin(M_PI * x);
      const double at = devKind == 0 ? 2 * x - 1 : devKind == 1 ? 1 - 2 * x : devKind == 2 ? 2 * sw - 1 : 1 - 2 * sw;
      const double at0 = afterRest ? 0.0 : devKind == 0 || devKind == 2 ? -1.0 : 1.0;
      return 2.2 * devAmp * (at - at0);
    };
    for (int q = 0; q <= 12; ++q) {
      const double x = q / 12.0;
      const double bump = x < pk ? std::sin(0.5 * M_PI * x / pk) : std::cos(0.5 * M_PI * (x - pk) / (1 - pk));
      g.path.push_back({n.on + x * d, float(std::clamp(n.level + (n.levelEnd - n.level) * x + n.swell * bump * bump + develop(x) / devPerL, 0.0, 1.0))});
    }
    line_.add(g);
    // (after a silence the level is prepared in it: the row is at the note's level when its consonant begins.
    // Between two joined notes only a change written abrupt jumps.)
    if (afterRest || std::fabs(n.level - note_[i - 1].levelEnd) >= kJump) {
      LineJump j;
      j.row = LineRow::kLevel;
      j.at = n.on - 0.06, j.value = g.path.front().second;
      j.origin = afterRest ? Origin::kReading : Origin::kMark;
      j.ref = int(i);
      line_.add(j);
    }
    // The harmony leans the line (SingerDesign.md 6.3): a dissonance that resolves by step into a note less
    // dissonant, and falls no later in the bar's weight than it, is leaned on (its push up by PJ_SINGER_LEAN,
    // 0.3, x how dissonant: 0.9 dB at a minor second), and its resolution released (down by half of that, never
    // the louder).
    static const double kLean = knobD("PJ_SINGER_LEAN", 0.3);
    auto leans = [&](size_t k) { return k < leanOn_.size() && leanOn_[k]; };
    double w = weight_[i];
    if (kLean > 0 && leans(i) && std::getenv("PJ_SINGER_TRACE"))
      std::fprintf(stderr, "singer lean: %.2f s, key %d \"%s\" (dissonant %.2f) into key %d\n", n.on, n.key, n.lyric.c_str(), diss_[i], note_[i + 1].key);
    if (kLean > 0 && leans(i)) w = std::min(1.0, w + kLean * diss_[i]);
    else if (kLean > 0 && i > 0 && leans(i - 1)) w = std::max(0.0, w - 0.5 * kLean * diss_[i - 1]);
    const bool push = w >= 0.2 || firstOfPhrase[i];
    const double w0 = push ? w : std::min(carried, 0.4), w1 = push ? w - 0.1 * std::max(0.0, w - 0.4) : std::min(w0, 0.15);
    carried = w1;
    LineGesture e;
    e.row = LineRow::kEmphasis;
    e.from = n.on - 0.06, e.to = n.off;
    e.prep = 0;
    e.edge = 0.004f;
    e.origin = Origin::kWords;
    e.ref = int(i);
    e.path = {{n.on, float(w0)}, {n.on + 0.3, float(w1)}};
    line_.add(e);
  }
  // The vibrato (SingerDesign.md 3.6): its urge mu and its extent a as rows, in place of each note's own ramp
  // from nothing. Each note's vibrato as vibOf places it (its depth, when it comes in, how); then:
  // - the urge is held under zero from the note's consonant to where the vibrato comes in, and pulled to +1
  //   there, by a stiffness that gives the bloom its length (a third of the old ramp: 0.2 s, 0.1 s quickening,
  //   PJ_SINGER_STRAIGHT_GROW after a straight start), begun so early that the urge crosses zero where the
  //   vibrato was placed. The extent sung is a x max(0, mu).
  // - a vibrato that is in at a note's end goes on into a note joined to it that has one from its beginning (the
  //   classical school's every note): the urge is not taken down between them, the vibrato sings through the
  //   change of note (before: eased to nothing over a note's last 60 ms and grown again over the next's first
  //   0.2 s). PJ_SINGER_VIB_THROUGH=0: taken down at every note.
  // - the extent moves from one note's depth to the next's by its row; after a silence it is ready.
  {
    static const bool kThrough = knobD("PJ_SINGER_VIB_THROUGH", 1) > 0;
    static const double kStraightGrow = std::max(0.05, knobD("PJ_SINGER_STRAIGHT_GROW", 0.45));
    line_.setRest(LineRow::kUrge, -1);
    vibOn_.assign(note_.size(), 0);
    bool inAtEnd = false;  // (the note before: its vibrato in at its end)
    // The vibrato taken away again, once in a song (the owner, 2026-12-07: "once in a song a vibratoed high note
    // can go back in vibrato to no vibrato, if harmony develops during that long note from dissonant to 'perfect
    // harmonic' and the next noted is not vibrated much -- you can consider such a note double decorated, as it
    // is an event to add the vibrato, but also to then remove it"; "also can be decided spectrally if available,
    // the longest under sharpest dissonance release, i.e., there can be dissonance during the vibrato and the
    // dissonance goes away (through spectral decay, decay, reverbration, or the note ending) -- I am only
    // interested in dissonance against the singers planned harmonics of the vowel being sang").
    // The dissonance, spectrally: the roughness (Plomp and Levelt's curve, in Sethares' form) between the
    // harmonics the singer will sound, each as strong as the vowel's formants leave it, and the others' partials
    // as they stand at that moment: a struck or plucked note dying away since its beginning (quicker the higher),
    // every note falling off after its end (the damper, then the room, 0.25 s); against what one note a
    // semitone under the singer's would make at full strength (1: as rough as that).
    // The note: long (1.6 s and more), in the upper third of the part's keys, with a vibrato; rough at PJ_SINGER_VIB_UNDO_ROUGH (0.1) and
    // more while the vibrato sounds, and from some moment on to its end under a third of that; the note after
    // it short or without a vibrato. Of several the one with the longest note x the sharpest roughness let go.
    // The vibrato has sounded 0.7 s by then at least and has 0.5 s left to go: it shrinks as it grew
    // (PJ_SINGER_VIB_UNDO_TAU, 0.3 s). PJ_SINGER_VIB_UNDO=0: not.
    int undo = -1;
    double undoAt = 0;
    {
      static const bool kUndo = knobD("PJ_SINGER_VIB_UNDO", 1) > 0;
      std::vector<int> keys;
      for (const SungNote& n : note_) keys.push_back(n.key);
      std::sort(keys.begin(), keys.end());
      const int high = keys.empty() ? 0 : keys[size_t(0.67 * (keys.size() - 1))];
      const bool woman = voice_ >= 0 && kVoices[voice_].woman >= 0.5f;
      struct Partial { double hz, amp; };
      // (the singer's harmonics on a vowel: the source falling 6 dB an octave as radiated, through three formants)
      auto sungPartials = [&](int key, char vowel) {
        static const struct { char v; double f[3]; } kFormants[] = {{'a', {730, 1090, 2440}}, {'i', {270, 2290, 3010}}, {'u', {300, 870, 2240}},
                                                                    {'e', {530, 1840, 2480}}, {'o', {570, 840, 2410}}, {'@', {500, 1500, 2500}}};
        const double* F = kFormants[5].f;
        for (const auto& row : kFormants)
          if (row.v == vowel) F = row.f;
        const double f0 = 440 * std::exp2((key - 69) / 12.0), up = woman ? 1.17 : 1.0;
        std::vector<Partial> out;
        double sum = 0;
        for (int k = 1; k * f0 < 4500 && k <= 24; ++k) {
          double a = 1.0 / k;
          for (int q = 0; q < 3; ++q) {
            const double x = k * f0 / (F[q] * up);
            a /= std::sqrt((1 - x * x) * (1 - x * x) + x * x / 64);  // (Q 8)
          }
          out.push_back({k * f0, a});
          sum += a * a;
        }
        for (Partial& pt : out) pt.amp /= std::sqrt(sum);
        return out;
      };
      auto pairRough = [](const Partial& a, const Partial& b) {
        const double lo = std::min(a.hz, b.hz), sc = 0.24 / (0.021 * lo + 19), d = std::fabs(a.hz - b.hz);
        return a.amp * b.amp * (std::exp(-3.5 * sc * d) - std::exp(-5.75 * sc * d));
      };
      // (the others' partials at time t)
      auto heardPartials = [&](double t) {
        std::vector<Partial> out;
        for (const HeardNote& h : heardKept_) {
          if (h.on > t || t - h.off > 1.5) continue;
          const bool dies = h.fam == kBandPiano || h.fam == kBandPluck || h.fam == kBandMallet || h.fam == kBandBell;
          double a = std::pow(std::clamp(h.vel, 1, 127) / 127.0, 2);
          const double tau = 3.0 * std::exp2(-(h.pitch - 48) / 24.0);
          if (dies) a *= std::exp(-(std::min(t, h.off) - h.on) / tau);
          if (t > h.off) a *= std::exp(-(t - h.off) / 0.25);
          if (a < 1e-3) continue;
          const double f = 440 * std::exp2((h.pitch - 69) / 12.0);
          // (a struck string's upper partials die sooner: the m-th m times as fast)
          for (int m = 1; m <= 8 && m * f < 5000; ++m) out.push_back({m * f, a / m * (dies ? std::exp(-(m - 1) * (std::min(t, h.off) - h.on) / tau) : 1.0)});
        }
        return out;
      };
      auto roughAt = [&](const std::vector<Partial>& sung, double t) {
        const std::vector<Partial> other = heardPartials(t);
        double r = 0;
        for (const Partial& a : sung)
          for (const Partial& b : other) r += pairRough(a, b);
        return r;
      };
      double best = 0;
      for (size_t i = 0; kUndo && i + 1 < note_.size(); ++i) {
        const SungNote& n = note_[i];
        const double len = n.off - n.on;
        if (len < 1.6 || n.key < high) continue;
        double depth, delay, hz;
        bool quicken, straight;
        vibOf(int(i), len, &depth, &delay, &hz, &quicken, &straight);
        if (!(depth > 0 && delay < len - 0.05)) continue;
        const double len2 = note_[i + 1].off - note_[i + 1].on;
        double depth2, delay2;
        vibOf(int(i + 1), len2, &depth2, &delay2, &hz, &quicken, &straight);
        // (the next one "not vibrated much": its vibrato sounds under PJ_SINGER_VIB_UNDO_NEXT_S, 1.2 s, or not at all)
        static const double kNextS = knobD("PJ_SINGER_VIB_UNDO_NEXT_S", 1.2), kRough = knobD("PJ_SINGER_VIB_UNDO_ROUGH", 0.1);
        const double sounds2 = depth2 > 0 ? std::max(0.0, len2 - delay2) : 0.0;
        const bool nextVib = sounds2 >= kNextS;
        // (the roughness along the note, against a semitone's)
        const std::vector<Partial> sung = sungPartials(n.key, i < syl_.size() ? syl_[i].nucleus : 'a');
        double ref = 0;
        {
          const double f = 440 * std::exp2((n.key - 1 - 69) / 12.0);
          for (const Partial& sp : sung)
            for (int m = 1; m <= 8 && m * f < 5000; ++m) ref += pairRough(sp, {m * f, 1.0 / m});
        }
        if (ref <= 0) continue;
        std::vector<double> ts, rs;
        for (double t = n.on + 0.1; t < n.off - 0.05; t += 0.05) ts.push_back(t), rs.push_back(roughAt(sung, t) / ref);
        // (the sharpest while the vibrato sounds; then from the end back, how long it has been under a third of it)
        double before = 0;
        for (size_t k = 0; k < ts.size(); ++k)
          if (ts[k] >= n.on + delay) before = std::max(before, rs[k]);
        size_t k = ts.size();
        while (k > 0 && rs[k - 1] <= before / 3) --k;
        if (std::getenv("PJ_SINGER_LINE_LOG"))
          std::fprintf(stderr, "singer vibrato: a long high note at %.2f s (key %d '%c', %.2f s, vibrato from %.2f): roughness at most %.2f, at its end %.2f, under a third from %.2f s; the next note's vibrato sounds %.2f s (%s)\n", n.on, n.key,
                       i < syl_.size() ? syl_[i].nucleus : '?', len, delay, before, rs.empty() ? 0.0 : rs.back(), k < ts.size() ? ts[k] - n.on : -1.0, sounds2, nextVib ? "much" : "not much");
        if (nextVib) continue;
        // (the owner, 2026-12-07: "let's only consider the vibrato to be taken away if it is the same note to be
        // held -- it doesn't need to be perfect in the sense of dissonance, that is just one way to choose the note
        // if more than one qualifies": any such held note may be the one; where a roughness lets go in it the
        // vibrato goes then, else PJ_SINGER_VIB_UNDO_AT (0.6) of the way through; the choice: the note's length x
        // (0.2 + the roughness let go))
        static const double kUndoWhere = knobD("PJ_SINGER_VIB_UNDO_AT", 0.6);
        const bool letGo = before >= kRough && k < ts.size();
        double at = std::max(letGo ? ts[k] : n.on + kUndoWhere * len, n.on + delay + 0.7);
        if (n.off - at < 0.5 && letGo) at = std::max(n.on + kUndoWhere * len, n.on + delay + 0.7);
        if (n.off - at < 0.5) continue;
        before = letGo ? before : 0;
        const double score = len * (0.2 + before);
        if (score > best) best = score, undo = int(i), undoAt = at;
      }
      if (undo < 0 && std::getenv("PJ_SINGER_LINE_LOG")) std::fprintf(stderr, "singer vibrato: taken away again nowhere (%zu notes, %zu heard)\n", note_.size(), heardKept_.size());
      if (undo >= 0 && std::getenv("PJ_SINGER_LINE_LOG"))
        std::fprintf(stderr, "singer vibrato: taken away again on the note at %.2f s (key %d, %.2f s long) from %.2f s, its roughness let go (score %.2f)\n", note_[undo].on, note_[undo].key,
                     note_[undo].off - note_[undo].on, undoAt, best);
    }
    std::vector<char> pushOf(note_.size(), 0);
    for (size_t i = 0; i < note_.size(); ++i) pushOf[i] = weight_[i] >= 0.2 || firstOfPhrase[i];
    for (size_t i = 0; i < note_.size(); ++i) {
      const SungNote& n = note_[i];
      const double len = n.off - n.on;
      double depth, delay, hz;
      bool quicken, straight;
      Origin vibFrom = Origin::kReading;
      vibOf(int(i), len, &depth, &delay, &hz, &quicken, &straight, &vibFrom);
      const bool joined = i > 0 && n.on - note_[i - 1].off < 0.05;
      const bool has = depth > 0 && delay < len - 0.05;
      const bool through = kThrough && has && joined && inAtEnd && delay <= 0.07;
      if (through) vibOn_[i - 1] = 1;
      // (grown by doublings, vibGrown: the urge's whole way from -1 to 1 is the growth, which so begins without
      // speed. It begins at PJ_SINGER_VIB_EXP_EARLY, 0.75, of the delay, the first cents not being heard, and its
      // time PJ_SINGER_VIB_EXP_TAU, 0.3 s: the doublings done about 0.6 s after, the full extent by 1.2 s; less
      // on a note without the room, nine tenths of the growth within 0.7 of what is left of it, and never
      // quicker than the plain growth was)
      static const bool kVibExp = knobD("PJ_SINGER_VIB_EXP", 1) > 0;
      static const double kExpTau = knobD("PJ_SINGER_VIB_EXP_TAU", 0.3), kExpEarly = knobD("PJ_SINGER_VIB_EXP_EARLY", 0.75);
      const double tau0 = (straight ? kStraightGrow : quicken ? 0.1 : 0.2) / 3;
      if (kVibExp) delay *= kExpEarly;
      const double tau = kVibExp ? std::max(tau0, std::min(kExpTau, 0.7 * (len - delay) / 3.9)) : tau0;
      // (plain: a critically damped row is half way 1.68 tau after its target moved)
      const double in = n.on + delay - (kVibExp ? 0 : 1.68 * tau);
      const double end = i + 1 < note_.size() ? std::min(n.off, note_[i + 1].on - 0.06) : n.off;
      if (!joined) {
        LineJump j;
        j.row = LineRow::kUrge, j.at = n.on - 0.06, j.value = -1, j.origin = Origin::kReading, j.ref = int(i);
        line_.add(j);
        j.row = LineRow::kExtent, j.value = float(depth * (pushOf[i] ? 1.0 : 0.5));
        line_.add(j);
      }
      LineGesture g;
      g.row = LineRow::kUrge;
      g.prep = 0, g.edge = 0.005f, g.origin = vibFrom == Origin::kNotes ? Origin::kReading : vibFrom, g.ref = int(i);
      if (!through) {  // (held back until it comes in; or all through a note without one)
        g.from = n.on - 0.06, g.to = has ? std::max(n.on - 0.06, in) : end;
        g.target = -1, g.tau = 0.02f;
        line_.add(g);
      }
      if (has) {
        g.from = through ? n.on - 0.06 : std::max(n.on - 0.06, in), g.to = int(i) == undo ? undoAt : end;
        g.target = 1, g.tau = float(tau);
        line_.add(g);
        if (int(i) == undo) {  // (taken away again)
          static const double kUndoTau = knobD("PJ_SINGER_VIB_UNDO_TAU", 0.3);
          g.from = undoAt, g.to = end;
          g.target = -1, g.tau = float(kUndoTau);
          line_.add(g);
        }
      }
      LineGesture a;
      a.row = LineRow::kExtent;
      a.from = n.on - 0.06, a.to = end;
      a.prep = 0, a.edge = 0.01f, a.origin = Origin::kReading, a.ref = int(i);
      a.target = float(depth * (pushOf[i] ? 1.0 : 0.5));
      line_.add(a);
      inAtEnd = has && len - delay > 0.25 && int(i) != undo;
    }
  }
  // The release (the owner, 2026-12-06, on Après un rêve: "ideally vibrato singing would end up without always
  // lips closing the sound, but with fading the sound to a breath (or otherwise silently, closing lips when
  // there is no longer flow or pressure difference)"). Before, a note ending on its vowel before a silence kept
  // its breath to its last sample, and the mouth's closing ended the sound. Now the singer lets the note go:
  // over its last PJ_SINGER_RELEASE_S (0.45 s; 0.4 of a shorter note) the support falls to a twentieth (the
  // sound some 20 dB down by the note's end after the voice's level hold), the folds part (the air row to PJ_SINGER_RELEASE_AIR, 0.7: the
  // tone thins into breath), and the vibrato sings on into it, not eased away. The mouth closes on no flow.
  // A note closed by a consonant that sounds on (m, n, l, r, a glide, a voiced fricative) is let go through
  // it, half as long and to a fifth; one closed by a plosive or a voiceless fricative keeps its breath for it.
  // The classical schools; PJ_SINGER_RELEASE=0: not.
  {
    // (how long: the style's release_s, 0.45 s in the classical school's files, 0 in the others; a voice without a
    // style sings by the romantic file's; PJ_SINGER_RELEASE_S: for every style)
    static const double kRelease = knobD("PJ_SINGER_RELEASE", 1), kReleaseAir = knobD("PJ_SINGER_RELEASE_AIR", 0.7);
    const double kReleaseS = std::getenv("PJ_SINGER_RELEASE_S") ? knobD("PJ_SINGER_RELEASE_S", 0.45) : (style_ == kAuto ? kSingerStyles[kRomantic] : styleRow()).releaseS;
    released_.assign(note_.size(), 0);
    for (size_t i = 0; kRelease > 0 && kReleaseS > 0 && i < note_.size(); ++i) {
      const SungNote& n = note_[i];
      // (joined to the next: under PJ_SINGER_RELEASE_GAP, 0.12 s, between them. It was 0.05: a 0.06 s gap is the
      // singer's articulation, sung through, not a silence to fade into; in Après un rêve at 2:02 a 0.34 s note
      // before such a gap was let go from its beginning and sang 25 dB under its neighbours.)
      static const double kReleaseGap = knobD("PJ_SINGER_RELEASE_GAP", 0.12);
      if (i + 1 < note_.size() && note_[i + 1].on - n.off < kReleaseGap) continue;
      bool closed = false;  // (a closing consonant sung at its end)
      if (!lyr_.empty()) closed = i < syllOf_.size() && syllOf_[i] >= 0 && lastOfSyl_[i] && !lyr_[syllOf_[i]].coda.empty();
      else closed = syl_[i].coda != 0;
      // (closed by a voiced consonant that sounds on, a nasal, a liquid, a glide, a voiced fricative: let go
      // through it, shorter and not as far, half the release; a plosive or a voiceless fricative keeps its breath)
      bool soft = false;
      if (closed && !lyr_.empty()) {
        const Ph c = lyr_[syllOf_[i]].coda.back();
        soft = c == Ph::M || c == Ph::N || c == Ph::NG || c == Ph::L || c == Ph::R || c == Ph::J || c == Ph::V || c == Ph::RR || c == Ph::W || c == Ph::Z || c == Ph::ZH ||
               c == Ph::DH || c == Ph::VV;
      } else if (closed) {
        soft = syl_[i].coda == 'm' || syl_[i].coda == 'n' || syl_[i].coda == 'l';
      }
      if (closed && !soft) continue;
      const double len = n.off - n.on, r = (soft ? 0.5 : 1.0) * std::min(latam_.on() ? double(latam_.m.releaseS) : kReleaseS, 0.4 * len);
      LineGesture g;
      g.row = LineRow::kSupport;
      g.from = n.off - r, g.to = n.off + 0.08;
      // (the support down along a line over the release's first six tenths, the row's own inertia rounding
      // it: an even fall in the hearing, not held and then dropped)
      g.path = {{n.off - r, 1.0f}, {n.off - 0.4 * r, float(1 - (soft ? 0.8 : 0.95) * kRelease)}};
      g.tau = float(r / 10);
      g.prep = 0, g.edge = 0.005f, g.origin = Origin::kReading, g.ref = int(i);
      line_.add(g);
      g.row = LineRow::kAir;
      g.path = {{n.off - r, 0.0f}, {n.off - 0.4 * r, float((soft ? 0.5 : 1.0) * kReleaseAir * kRelease)}};
      line_.add(g);
      vibOn_[i] = 1;
      released_[i] = 1;
      if (i + 1 < note_.size()) {  // (and takes it up again for the next note)
        LineJump j;
        j.row = LineRow::kSupport, j.at = note_[i + 1].on - 0.06, j.value = 1, j.origin = Origin::kReading, j.ref = int(i + 1);
        if (j.at > n.off + 0.02) line_.add(j);
        j.row = LineRow::kAir, j.value = 0;
        if (j.at > n.off + 0.02) line_.add(j);
      }
    }
  }
  // The scat styles' palette (SingerDesign.md 4.1, step 1): the folds' closure by the syllable's weight on the press
  // row (an accent pressed, 0.925 to 0.85 of the rest; an unweighted syllable let apart, 1.25; a hummed ghost note
  // 1.4: the row is the adduction - 1), and an unweighted syllable's vowel towards the neutral one on the speech row
  // (PJ_SINGER_REDUCE, 0.35, of the way). Before, both were set note by note, stepping at its border; as rows they
  // are prepared and arrive with the syllable, the folds in 20 ms, the tongue in 50. PJ_SINGER_PALETTE_ROWS=0: the
  // note-by-note rules.
  if (static const bool kPalette = knobD("PJ_SINGER_PALETTE_ROWS", 1) > 0; kPalette && speechSchool()) {
    static const double kReduceX = knobD("PJ_SINGER_REDUCE", 0.35);
    for (size_t i = 0; i < note_.size() && i < weight_.size() && i < syl_.size(); ++i) {
      const SungNote& n = note_[i];
      const double w = weight_[i];
      const bool ghost = syl_[i].nucleus == 'n' || syl_[i].nucleus == 'm';
      LineGesture g;
      g.from = n.on, g.to = i + 1 < note_.size() ? std::min(n.off, note_[i + 1].on) : n.off;
      g.origin = Origin::kConvention, g.ref = int(i), g.edge = 0.01f;  // (the school's convention)
      g.row = LineRow::kPress, g.tau = 0.02f;
      g.target = float((ghost ? 1.4 : w >= 0.7 ? (1 - 0.15 * (w - 0.7) / 0.3) * 0.925 + 0.075 : w < 0.2 ? 1.25 : 1.0) - 1);
      line_.add(g);
      g.row = LineRow::kSpeech, g.tau = 0.05f;
      g.target = float(syl_[i].nucleus != '@' && w < 0.2 ? std::min(0.6, kReduceX) : 0.0);
      line_.add(g);
    }
    paletteRows_ = true;
  }
  // The mouth (SingerDesign.md 4.1, open): each note's opening by its pitch and the school (mouthOf) as a
  // gesture, prepared: the jaw is slower than the folds, so it moves on the note before and is there when the
  // note begins (before: a step at the note's border). After a silence it is ready.
  for (size_t i = 0; i < note_.size(); ++i) {
    const SungNote& n = note_[i];
    LineGesture g;
    g.row = LineRow::kOpen;
    g.from = n.on, g.to = i + 1 < note_.size() ? std::min(n.off, note_[i + 1].on) : n.off;
    g.target = mouthOf(int(i));
    g.origin = Origin::kNotes, g.ref = int(i);
    line_.add(g);
    if (i == 0 || n.on - note_[i - 1].off >= 0.25) {
      LineJump j;
      j.row = LineRow::kOpen, j.at = n.on - 0.2, j.value = g.target, j.origin = Origin::kReading, j.ref = int(i);
      line_.add(j);
    }
  }
  // The tension T (SingerDesign.md 6.3): toward each phrase's goal (findGoals). T rises from the phrase's
  // beginning to the goal's, holds through half of it and lets go to a sixth by the phrase's end. What follows T
  // (the manner's couplings, 3.7): the level, by PJ_SINGER_TENSION_L (0.08: 1.1 dB of the drama at a sure goal),
  // and the vibrato's extent, by PJ_SINGER_TENSION_VIB (5 cents). PJ_SINGER_TENSION (1) x all of it; 0: none.
  {
    static const double kTenL = knobD("PJ_SINGER_TENSION_L", 0.08), kTenVib = knobD("PJ_SINGER_TENSION_VIB", 5);
    for (const Goal& gl : goal_) {
      const Phrase& p = phrase_[gl.phrase];
      const int goal = gl.note;
      const double sure = gl.sure;
      if (sure <= 0.02) continue;
      const SungNote& g0 = note_[goal];
      const SungNote& last = note_[p.first + p.count - 1];
      LineGesture g;
      g.row = LineRow::kTension;
      g.from = note_[p.first].on, g.to = last.off;
      g.prep = 0, g.tau = 0.2f, g.edge = 0.05f, g.origin = Origin::kReading, g.ref = goal;
      g.path = {{note_[p.first].on, goal == p.first ? float(sure) : 0.0f}, {g0.on, float(sure)}, {0.5 * (g0.on + g0.off), float(sure)}};
      if (last.off > 0.5 * (g0.on + g0.off) + 0.05) g.path.push_back({last.off, float(sure / 6)});
      line_.add(g);
    }
    if (!goal_.empty()) {
      line_.couple(LineRow::kTension, LineRow::kLevel, float(kTenL));
      line_.couple(LineRow::kTension, LineRow::kExtent, float(kTenVib));
    }
  }
  if (latam_.on()) {  // (the manner's breath in the tone: src/sing_latam.h)
    std::vector<int> firsts;
    for (const Phrase& p : phrase_) firsts.push_back(p.first);
    latamLine(latam_, note_, firsts, &line_);
  }
  line_.solve(note_.front().on - 1, note_.back().off + 1, salt_, kWander);
  // Who allowed each gesture (SingerDesign.md 3.3, 6.4): PJ_SINGER_ORIGINS=1 prints the line's gestures and jumps
  // by their origin, and those the style's licence does not open (the layer of a row's shape: the inflection).
  if (std::getenv("PJ_SINGER_ORIGINS")) {
    int count[8] = {}, unlicensed[8] = {};
    for (const LineGesture& g : line_.gestures()) ++count[int(g.origin)], unlicensed[int(g.origin)] += !licensed(g.origin, kLayerInflection);
    for (const LineJump& j : line_.jumps()) ++count[int(j.origin)], unlicensed[int(j.origin)] += !licensed(j.origin, kLayerInflection);
    std::string s;
    for (int o = 0; o < 8; ++o)
      if (count[o]) {
        char buf[96];
        std::snprintf(buf, sizeof buf, unlicensed[o] ? " %s %d (%d not in the licence)" : " %s %d", originName(Origin(o)), count[o], unlicensed[o]);
        s += buf;
      }
    std::fprintf(stderr, "singer origins %u (%s):%s\n", salt_, style_ == kAuto ? "no style: the romantic file's" : styleRow().name, s.c_str());
  }
  if (const char* path = std::getenv("PJ_SINGER_LINE_TRACE"))
    if (std::FILE* f = std::fopen(path, salt_ ? "a" : "w")) {
      line_.trace(f);
      std::fclose(f);
    }
}

namespace {
constexpr int kDynVowels = 6;
const char kDynVowelCodes[] = "auoie@";  // (SingerDynRow::vowel's order)
}  // namespace

// Initialize a minimal scratch JazzSinger for practice routines, sizing all parallel per-note vectors consistently.
void JazzSinger::initScratch(int vi, Style style, int n, float weight) {
  voice_ = askedVoice_ = vi;
  style_ = style;
  note_.resize(size_t(n));
  syl_.assign(size_t(n), Syllable());
  weight_.assign(size_t(n), weight);
  wordStart_.assign(size_t(n), 0);
  if (n > 0) wordStart_[0] = 1;
  play_.assign(size_t(n), 0.0f);
  bright_.assign(size_t(n), 0.0f);
  mischief_.assign(size_t(n), 0.0f);
  playV_.assign(size_t(n), 0.0f);
  brightV_.assign(size_t(n), 0.0f);
  flip_.assign(size_t(n), 0);
  again_.assign(size_t(n), 0);
  Phrase ph;
  ph.first = 0, ph.count = n;
  phrase_.push_back(std::move(ph));
}

int JazzSinger::practiseDynamics(const char* outPath) {
  const char* only = std::getenv("PJ_SINGER_PRACTICE_VOICE");
  std::vector<std::string> voices = only ? std::vector<std::string>{only} : std::vector<std::string>{"mezzo", "baritone"};
  // (the ladder: eleven pressures a factor 1.38 apart, 0.105 .. 2.6 x the usual; from 0.2 at first, which gave
  // the mezzo's A4 nothing under 19 dB below its mezzo forte: pppp, ppp and pp alike)
  // (after the ladder, kDynVowels - 1 notes more on each key: the other vowels, "uoie@", at the ladder's pressure
  // nearest the usual. The vowels differ by 4 to 17 dB on one breath, and not as the notes' own practice
  // (src/singer_data.h) found them: the classical schools open the mouth their own way.)
  // (2026-12-14, PJ_SINGER_DYN_MIX, 1 (0: as before): each key in the folds' mechanism as a song sings it, the classical mix, at a
  // mezzo forte's squeeze; practised in the thick fold alone and unsqueezed until then, which a song never sings.
  // And kSqueezeLossSteps notes more: the same breath at the other squeezes a level brings (kSqueezeLossUp, each at the
  // ladder's step near the level that brings it), for the breath to pay the difference: src/sing_registers.cc.)
  // (Tried on the baritone and the mezzo, 2026-12-14, and not taken up: a piano to forte step of 8.7 dB sang, the
  // rows as before with the registers' three figures -> these rows: the baritone's D3 +9.7 -> +8.1, A3 +6.1 -> +5.3,
  // E4 +6.8 -> +10.9; the mezzo's A3 +10.7 -> +7.3, G4 +8.6 -> +8.4: no nearer. A sung note's level goes with the
  // breath by another slope than this practice's plain held note's (the baritone's A3 1.5 dB a dB for 1.9). So 0.)
  // (Taken up the same day, on by default: across the keys these rows are the voice as it is. Gute Nacht's "zieh ich
  // wieder": the rows as before had the baritone's F3 12 dB over his A3 at one breath where the voice of today has
  // 5, the F3 notes sang 8 to 10 dB soft and the hearing of the level hauled them back; with these rows the four
  // notes are within 1.3 dB before it. The owner: "you got it right, now it works !!! B2 is best (newrows)".)
  static const bool kPractiseMix = knobD("PJ_SINGER_DYN_MIX", 1) > 0;
  constexpr int kVowelEnd = kSingerDynSteps + kDynVowels - 1;
  constexpr int kAll = kVowelEnd + kSqueezeLossSteps;
  constexpr int kLossStep[kSqueezeLossSteps] = {6, 7, 8, 8, 9};  // (pressures 0.72, 0.99, 1.37, 1.37, 1.89)
  float ladder[kAll];
  for (int k = 0; k < kSingerDynSteps; ++k) ladder[k] = float(0.105 * std::pow(2.6 / 0.105, k / double(kSingerDynSteps - 1)));
  int ref = 0;
  for (int k = 1; k < kSingerDynSteps; ++k)
    if (std::fabs(std::log(ladder[k])) < std::fabs(std::log(ladder[ref]))) ref = k;
  for (int k = kSingerDynSteps; k < kVowelEnd; ++k) ladder[k] = ladder[ref];
  for (int k = kVowelEnd; k < kAll; ++k) ladder[k] = ladder[kLossStep[k - kVowelEnd]];
  // (probes, for studying the colour: PJ_SINGER_DYN_PROBE=1 prints and writes no table; with it
  // PJ_SINGER_DYN_PROBE_ADDUCT x the folds' opening, _OPEN + the mouth's, _STEP every so many keys)
  const bool probing = knobD("PJ_SINGER_DYN_PROBE", 0) > 0;
  const double probeAdduct = probing ? knobD("PJ_SINGER_DYN_PROBE_ADDUCT", 1) : 1, probeOpen = probing ? knobD("PJ_SINGER_DYN_PROBE_OPEN", 0) : 0;
  const int probeStep = probing ? std::max(1, int(knobD("PJ_SINGER_DYN_PROBE_STEP", 6))) : 1;
  struct Row { std::string voice; int key; float db[kAll], bright[kAll], cents[kAll], flow[kAll]; float mix = 0; };
  std::vector<Row> rows;
  for (const std::string& name : voices) {
    JazzSinger probe;
    if (!probe.setVoice(name)) {
      std::fprintf(stderr, "-singer-dynamics: no voice %s\n", name.c_str());
      return 1;
    }
    const VoiceType& v = kVoices[probe.voice_];
    std::vector<int> keys;
    for (int key = probing ? std::max(v.lo, int(knobD("PJ_SINGER_DYN_PROBE_LO", 0))) : v.lo; key <= v.hi; key += probeStep) keys.push_back(key);  // (every key: the level at one pressure differs by several dB between neighbours)
    for (int key : keys) {
      Row row{name, key, {}, {}, {}, {}};
      for (int k = 0; k < (probing ? kSingerDynSteps : kPractiseMix ? kAll : kVowelEnd); ++k) {
        JazzSinger js;
        js.initScratch(probe.voice_, kRomantic, 1, 0.4f);
        js.note_[0].on = 0, js.note_[0].off = 1.6, js.note_[0].key = key, js.note_[0].vel = 80;
        js.syl_[0].nucleus = probing && std::getenv("PJ_SINGER_DYN_PROBE_VOWEL") ? std::getenv("PJ_SINGER_DYN_PROBE_VOWEL")[0] : k < kSingerDynSteps || k >= kVowelEnd ? 'a' : kDynVowelCodes[k - kSingerDynSteps + 1];
        js.dynVowelOff_ = !(probing && std::getenv("PJ_SINGER_DYN_PROBE_EVEN"));  // (the practice: the vowels as they come)
        js.diss_.assign(1, 0.0f);
        js.findLeans();
        js.buildLine();
        js.forcePress_ = ladder[k];
        js.forceAdduct_ = float(probeAdduct), js.forceOpen_ = float(probeOpen);
        if (kPractiseMix) {
          js.reg_ = registerPlan(&js.note_, {{0, 1}}, {std::string()}, js.name_, true,
                                 RegisterVoice{v.name, v.kneeHz, v.knee2Hz, v.woman, false, js.styleRow().registers, js.styleRow().regManTop,
                                               js.styleRow().regZoneKeys, js.styleRow().regHeadSq, 0, std::string()}, js.salt_);
          js.practiseLoss_ = true;
          // (the level that brings the squeeze: PJ_REG_SQ_MF 0.35 + 0.085 a dB, src/sing_registers.cc registerShape)
          js.forceWant_ = k >= kVowelEnd ? float((kSqueezeLossUp[k - kVowelEnd] - 0.35) / 0.085) : 0.0f;
          if (js.reg_ && !js.reg_->note.empty()) row.mix = js.reg_->note[0].m;
        }
        std::vector<double> vowelMs(1, 1600.0), restMs(1, 0.0), at, first;
        double lead = 0;
        js.take(js.phrase_[0], vowelMs, restMs, {}, &first, &lead);
        if (first.empty() || first[0] < 0) first.assign(1, lead);
        const std::vector<float> pcm = js.take(js.phrase_[0], vowelMs, restMs, first, &at, &lead);
        // (the level and the brightness over the note's steady part, 0.4 .. 1.1 s into its vowel: the sound
        // under and over 1 kHz, each through two two-pole filters)
        const double t0 = (at.empty() || at[0] < 0 ? lead : at[0]) + 0.4;
        const size_t i0 = size_t(t0 * kFs), i1 = std::min(pcm.size(), size_t((t0 + 0.7) * kFs));
        struct Pole2 {
          double b0, b1, b2, a1, a2, z1 = 0, z2 = 0;
          Pole2(double fc, bool high) {
            const double w = 2 * M_PI * fc / kFs, c = std::cos(w), al = std::sin(w) / std::sqrt(2.0), a0 = 1 + al;
            b0 = (high ? (1 + c) / 2 : (1 - c) / 2) / a0, b1 = (high ? -(1 + c) : (1 - c)) / a0, b2 = b0;
            a1 = -2 * c / a0, a2 = (1 - al) / a0;
          }
          double step(double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
        };
        Pole2 lo1(1000, false), lo2(1000, false), hi1(1000, true), hi2(1000, true);
        double all = 0, low = 0, high = 0;
        for (size_t i = 0; i < i1; ++i) {
          const double x = pcm[i], l = lo2.step(lo1.step(x)), h = hi2.step(hi1.step(x));
          if (i >= i0) all += x * x, low += l * l, high += h * h;
        }
        const double count = std::max<double>(1, double(i1) - double(i0));
        row.db[k] = float(10 * std::log10(all / count + 1e-20));
        // (the pitch: the lag near the key's period at which the steady part agrees best with itself, to a
        // fraction of a sample by a parabola through the three lags round it)
        {
          const double period = kFs / (440 * std::exp2((key - 69) / 12.0));
          const int l0 = int(period * 0.85), l1 = int(period * 1.18) + 1;
          std::vector<double> r(l1 - l0 + 1, 0.0);
          for (int lag = l0; lag <= l1; ++lag) {
            double sum = 0, e1 = 0, e2 = 0;
            for (size_t i = i0; i + lag < i1; ++i) sum += double(pcm[i]) * pcm[i + lag], e1 += double(pcm[i]) * pcm[i], e2 += double(pcm[i + lag]) * pcm[i + lag];
            r[lag - l0] = sum / std::sqrt(e1 * e2 + 1e-30);
          }
          int best = 1;
          for (int q = 1; q + 1 < int(r.size()); ++q)
            if (r[q] > r[best]) best = q;
          const double den = r[best - 1] - 2 * r[best] + r[best + 1];
          const double lag = l0 + best + (std::fabs(den) > 1e-12 ? 0.5 * (r[best - 1] - r[best + 1]) / den : 0.0);
          row.cents[k] = float(1200 * std::log2(period / lag));
        }
        row.bright[k] = float(10 * std::log10((high + 1e-20) / (low + 1e-20)));
        {  // (the air the voice takes there: the lungs' fall over the same 0.7 s, cm^3/s)
          const size_t a = std::min(js.lungTrace_.size(), size_t(t0 / 0.1)), b = std::min(js.lungTrace_.size(), a + 7);
          row.flow[k] = b > a + 1 ? float((js.lungTrace_[a] - js.lungTrace_[b - 1]) / (0.1 * (b - 1 - a))) : 0.0f;
        }
        std::fprintf(stderr, "-singer-dynamics: %s key %d %c pressure %.2f: %.1f dB, brightness %.1f dB, flow %.1f, %+.0f cents\n", name.c_str(), key, js.syl_[0].nucleus, ladder[k], row.db[k], row.bright[k], row.flow[k], row.cents[k]);
      }
      // (the pitch against the one at the usual pressure, the ladder's step nearest 1: what the pressure alone does)
      {
        const float at1 = row.cents[ref];
        for (int k = 0; k < kSingerDynSteps; ++k) row.cents[k] -= at1;
        for (int k = kVowelEnd; k < kAll; ++k) row.cents[k] -= at1;
      }
      rows.push_back(row);
    }
  }
  if (probing) return 0;
  if (const char* o = std::getenv("PJ_SINGER_PRACTICE_OUT")) outPath = o;  // (one voice practised apart: tools/singerpractice.py joins them)
  const std::string tmp = std::string(outPath) + ".tmp." + std::to_string(getpid());
  std::FILE* f = std::fopen(tmp.c_str(), "w");
  if (!f) return 1;
  std::fprintf(f, "// The lead singer's dynamics as practised (./pajupilli -singer-dynamics; src/jazzsinger.cc practiseDynamics):\n"
                  "// for a voice and a key, the level (dB) and the brightness (dB: over 1 kHz against under it) a held \"ah\" comes\n"
                  "// out at for each breath pressure of the ladder, and how far its pitch is from the one at the usual pressure (cents).\n"
                  "// Empty until practised: the singer then keeps its old mapping.\n"
                  "#ifndef PAJUPILLI_SINGERDYN_DATA_H_\n#define PAJUPILLI_SINGERDYN_DATA_H_\n\n"
                  "constexpr int kSingerDynSteps = %d;\n"
                  "struct SingerDynRow { const char* voice; int key; float press[kSingerDynSteps], db[kSingerDynSteps], bright[kSingerDynSteps], cents[kSingerDynSteps], vowel[6], flow[kSingerDynSteps];\n"
                  "                      float mixed = 0, mix = 0, squeeze[5] = {0, 0, 0, 0, 0}; };  // (mixed 1: practised in the registers' mix, of which mix was the thin fold's share; squeeze: src/sing_registers.h SqueezeLoss)\n"
                  "static const SingerDynRow kSingerDyn[] = {\n", kSingerDynSteps);
  for (const Row& r : rows) {
    std::fprintf(f, "    {\"%s\", %d, {", r.voice.c_str(), r.key);
    for (int k = 0; k < kSingerDynSteps; ++k) std::fprintf(f, "%s%.3ff", k ? ", " : "", ladder[k]);
    std::fprintf(f, "}, {");
    for (int k = 0; k < kSingerDynSteps; ++k) std::fprintf(f, "%s%.2ff", k ? ", " : "", r.db[k]);
    std::fprintf(f, "}, {");
    for (int k = 0; k < kSingerDynSteps; ++k) std::fprintf(f, "%s%.2ff", k ? ", " : "", r.bright[k]);
    std::fprintf(f, "}, {");
    for (int k = 0; k < kSingerDynSteps; ++k) std::fprintf(f, "%s%.1ff", k ? ", " : "", std::isfinite(r.cents[k]) ? r.cents[k] : -300.0f);  // (no pitch found: a note that did not sound)
    std::fprintf(f, "}, {0.0f");  // (the vowels "auoie@" against "ah", dB, at the pressure nearest the usual)
    for (int k = kSingerDynSteps; k < kVowelEnd; ++k) std::fprintf(f, ", %.1ff", r.db[k] - r.db[ref]);
    std::fprintf(f, "}, {");  // (the air the voice model takes, cm^3/s)
    for (int k = 0; k < kSingerDynSteps; ++k) std::fprintf(f, "%s%.1ff", k ? ", " : "", r.flow[k]);
    std::fprintf(f, "}");
    if (kPractiseMix) {
      std::fprintf(f, ", 1.0f, %.3ff, {", r.mix);
      // (a squeezed note that did not sound, 9 dB or more under the same breath at the mezzo forte's squeeze or over
      // 60 cents off it, is no measurement: a held note begun from silence at a strong squeeze did not set the folds
      // going on many keys, 37 of the baritone's 150 such notes, where the same squeeze inside a phrase sings. It takes the
      // value of the nearest squeeze toward the mezzo forte's that sounded, 0 if none.)
      float d[kSqueezeLossSteps];
      bool ok[kSqueezeLossSteps];
      for (int k = 0; k < kSqueezeLossSteps; ++k) {
        d[k] = r.db[kVowelEnd + k] - r.db[kLossStep[k]];
        ok[k] = d[k] > -9 && std::fabs(r.cents[kVowelEnd + k] - r.cents[kLossStep[k]]) <= 60;
      }
      if (!ok[1]) d[1] = 0;
      if (!ok[0]) d[0] = d[1];
      for (int k = 2; k < kSqueezeLossSteps; ++k)
        if (!ok[k]) d[k] = k > 2 ? d[k - 1] : 0.0f;
      for (int k = 0; k < kSqueezeLossSteps; ++k) std::fprintf(f, "%s%.2ff", k ? ", " : "", d[k]);
      std::fprintf(f, "}");
    }
    std::fprintf(f, "},\n");
  }
  // (the voices not practised now keep their rows as built in: written until 2026-12-18 only the voices practised, so
  // a practice of the mezzo and the baritone dropped the other six voices' rows, and they sang by the old mapping)
  for (const SingerDynRow& r : kSingerDyn) {
    if (!r.voice[0] || std::find(voices.begin(), voices.end(), std::string(r.voice)) != voices.end()) continue;
    auto list = [&](const float* x, int n, const char* fmt) {
      std::fprintf(f, "{");
      for (int k = 0; k < n; ++k) std::fprintf(f, k ? ", " : ""), std::fprintf(f, fmt, x[k]);
      std::fprintf(f, "}");
    };
    std::fprintf(f, "    {\"%s\", %d, ", r.voice, r.key);
    list(r.press, kSingerDynSteps, "%.3ff"), std::fprintf(f, ", ");
    list(r.db, kSingerDynSteps, "%.2ff"), std::fprintf(f, ", ");
    list(r.bright, kSingerDynSteps, "%.2ff"), std::fprintf(f, ", ");
    list(r.cents, kSingerDynSteps, "%.1ff"), std::fprintf(f, ", ");
    list(r.vowel, 6, "%.1ff"), std::fprintf(f, ", ");
    list(r.flow, kSingerDynSteps, "%.1ff");
    if (r.mixed > 0) std::fprintf(f, ", %.1ff, %.3ff, ", r.mixed, r.mix), list(r.squeeze, 5, "%.2ff");
    std::fprintf(f, "},\n");
  }
  std::fprintf(f, "    {\"\", 0, {}, {}, {}, {}, {}, {}},\n};\n\n#endif  // PAJUPILLI_SINGERDYN_DATA_H_\n");
  if (std::ferror(f) | std::fclose(f) || std::rename(tmp.c_str(), outPath) != 0) {
    std::remove(tmp.c_str());
    return 1;
  }
  return 0;
}

// A sung word's vowel as the vowels' practice knows it: the sound, and 100 more when the velum is lowered
// through it (a nasal vowel). first: the syllable's first note (a diphthong's first vowel), else its last.
static int lyricVowelSig(const LyricSyl& l, bool first) {
  if (l.nucleus.empty()) return -1;
  const size_t i = first ? 0 : l.nucleus.size() - 1;
  const bool nasal = i < l.nucleusArt.size() && l.nucleusArt[i].nasal > 0.05f;
  return int(l.nucleus[i]) + (nasal ? 100 : 0);
}

// That vowel's level against the practice's "ah" on a key (dB), as practised (src/singervowel_data.h): between two
// keys. false: the voice or the vowel not practised.
static bool lyricVowelDb(const char* voice, double key, int sig, double* db) {
  int v = -1;
  for (int k = 0; k < kSingerVowelSigs; ++k)
    if (kSingerVowelSig[k] == sig) v = k;
  if (v < 0 || sig < 0) return false;
  const SingerVowelRow* lo = nullptr;
  const SingerVowelRow* hi = nullptr;
  for (const SingerVowelRow& r : kSingerVowel) {
    if (!r.voice[0] || std::strcmp(r.voice, voice)) continue;
    if (r.key <= key && (!lo || r.key > lo->key)) lo = &r;
    if (r.key >= key && (!hi || r.key < hi->key)) hi = &r;
  }
  if (!lo && !hi) return false;
  if (!lo) lo = hi;
  if (!hi) hi = lo;
  const double x = hi->key > lo->key ? (key - lo->key) / double(hi->key - lo->key) : 0.0;
  *db = lo->db[v] + x * (hi->db[v] - lo->db[v]);
  return true;
}

// A held note for the resonance aims' practice (jazzsinger.h, src/sing_formant.cc), as the dynamics practice sings its own.
std::vector<float> JazzSinger::heldNote(const std::string& voice, int key, char nucleus, float press, double secs, FormantAim* aim, double* vowelAt, int* lo, int* hi, double* firstAt, const char* word, int lang, int* sig, char* code) {
  JazzSinger probe;
  if (!probe.setVoice(voice)) return {};
  if (lo) *lo = kVoices[probe.voice_].lo;
  if (hi) *hi = kVoices[probe.voice_].hi;
  JazzSinger js;
  js.initScratch(probe.voice_, kRomantic, 1, 0.4f);
  js.note_[0].on = 0, js.note_[0].off = secs, js.note_[0].key = key, js.note_[0].vel = 80;
  js.syl_[0].nucleus = nucleus;
  if (word) {  // (a word of a language's reader, as the vowels' practice sings its words)
    js.note_[0].lyric = word;
    js.forceLang_ = lang;
    js.setLyrics();
    if (sig) *sig = js.lyr_.empty() ? -1 : lyricVowelSig(js.lyr_[0], true);
    if (code) *code = js.syl_[0].nucleus;
  }
  js.dynVowelOff_ = true;
  js.diss_.assign(1, 0.0f);
  js.findLeans();
  js.buildLine();
  js.forcePress_ = press;
  if (aim) js.fmt_ = std::shared_ptr<FormantAim>(aim, [](FormantAim*) {});
  std::vector<double> vowelMs(1, 1000 * secs), restMs(1, 0.0), at, first;
  double lead = 0;
  if (firstAt && *firstAt >= 0) {
    first.assign(1, *firstAt);  // (known from a note sung before)
  } else {
    js.take(js.phrase_[0], vowelMs, restMs, {}, &first, &lead);  // (where the vowel comes; the expression goes by it)
    if (first.empty() || first[0] < 0) first.assign(1, lead);
    if (firstAt) *firstAt = first[0];
  }
  if (aim) aim->probe = {};
  std::vector<float> pcm = js.take(js.phrase_[0], vowelMs, restMs, first, &at, &lead);
  if (vowelAt) *vowelAt = at.empty() || at[0] < 0 ? lead : at[0];
  return pcm;
}

int JazzSinger::practiseVowels(const char* outPath) {
  // (the words: one for each vowel a reader makes, an "l" before it; a vowel two languages share is practised once,
  // in the first that has it)
  struct Word { LyricLang lang; const char* text; };
  static const Word kWords[] = {
      {LyricLang::kFrench, "la"}, {LyricLang::kFrench, "les"}, {LyricLang::kFrench, "lait"}, {LyricLang::kFrench, "lit"}, {LyricLang::kFrench, "lot"},
      {LyricLang::kFrench, "lors"}, {LyricLang::kFrench, "loup"}, {LyricLang::kFrench, "lu"}, {LyricLang::kFrench, "leu"}, {LyricLang::kFrench, "leur"},
      {LyricLang::kFrench, "le"}, {LyricLang::kFrench, "lin"}, {LyricLang::kFrench, "lon"}, {LyricLang::kFrench, "lan"}, {LyricLang::kFrench, "lun"},
      {LyricLang::kGerman, "la"}, {LyricLang::kGerman, "leh"}, {LyricLang::kGerman, "lie"}, {LyricLang::kGerman, "loh"}, {LyricLang::kGerman, "luh"},
      {LyricLang::kGerman, "lüh"}, {LyricLang::kGerman, "löh"}, {LyricLang::kGerman, "lett"}, {LyricLang::kGerman, "litt"}, {LyricLang::kGerman, "lott"},
      {LyricLang::kGerman, "lutt"}, {LyricLang::kGerman, "lütt"}, {LyricLang::kGerman, "lött"}, {LyricLang::kGerman, "latt"}, {LyricLang::kGerman, "le"},
      {LyricLang::kItalian, "la"}, {LyricLang::kItalian, "le"}, {LyricLang::kItalian, "li"}, {LyricLang::kItalian, "lo"}, {LyricLang::kItalian, "lu"},
      {LyricLang::kEnglish, "la"}, {LyricLang::kEnglish, "lee"}, {LyricLang::kEnglish, "lit"}, {LyricLang::kEnglish, "let"}, {LyricLang::kEnglish, "lad"},
      {LyricLang::kEnglish, "lot"}, {LyricLang::kEnglish, "law"}, {LyricLang::kEnglish, "look"}, {LyricLang::kEnglish, "loo"}, {LyricLang::kEnglish, "luck"},
      {LyricLang::kEnglish, "lurk"}, {LyricLang::kEnglish, "the"},
      {LyricLang::kLatin, "la"}, {LyricLang::kLatin, "le"}, {LyricLang::kLatin, "li"}, {LyricLang::kLatin, "lo"}, {LyricLang::kLatin, "lu"}};
  struct Sig { int sig; Word word; };
  std::vector<Sig> sigs;
  for (const Word& w : kWords) {
    const std::vector<LyricSyl> l = lyricSyllables({w.text}, w.lang);
    if (l.empty()) continue;
    const int sig = lyricVowelSig(l[0], true);
    bool had = sig < 0;
    for (const Sig& g : sigs) had = had || g.sig == sig;
    if (!had) sigs.push_back({sig, w});
  }
  const char* only = std::getenv("PJ_SINGER_PRACTICE_VOICE");
  const std::vector<std::string> voices = only ? std::vector<std::string>{only} : std::vector<std::string>{"mezzo", "baritone"};
  struct Row { std::string voice; int key; std::vector<float> db; };
  std::vector<Row> rows;
  for (const std::string& name : voices) {
    JazzSinger probe;
    if (!probe.setVoice(name)) {
      std::fprintf(stderr, "-singer-vowels: no voice %s\n", name.c_str());
      return 1;
    }
    const VoiceType& v = kVoices[probe.voice_];
    // (the breath: the dynamics ladder's step nearest the usual, where its six vowels were practised)
    const float press = float(0.105 * std::pow(2.6 / 0.105, 7 / double(kSingerDynSteps - 1)));
    for (int key = v.lo; key <= v.hi; ++key) {
      Row row{name, key, {}};
      double ah = 0;
      for (int k = -1; k < int(sigs.size()); ++k) {  // (-1: the practice's own "ah", the level the others are told against)
        JazzSinger js;
        js.initScratch(probe.voice_, kRomantic, 1, 0.4f);
        js.note_[0].on = 0, js.note_[0].off = 1.6, js.note_[0].key = key, js.note_[0].vel = 80;
        js.syl_[0].nucleus = 'a';
        if (k >= 0) {
          js.note_[0].lyric = sigs[size_t(k)].word.text;
          js.forceLang_ = int(sigs[size_t(k)].word.lang);
          js.setLyrics();
        }
        js.dynVowelOff_ = true;  // (the vowels as they come)
        js.diss_.assign(1, 0.0f);
        js.findLeans();
        js.buildLine();
        js.forcePress_ = press;
        // (the folds' mechanism as a song sings that key, the classical mix: the vowels were practised in the thick
        // fold alone until 2026-12-13, and a B4 sung mostly thin, its "on" with the first resonance on the
        // fundamental, came 4 dB over its neighbours in Après un rêve; PJ_SINGER_VOWELS_MIX=0: as before)
        static const bool kMix = knobD("PJ_SINGER_VOWELS_MIX", 1) > 0;
        if (kMix)
          js.reg_ = registerPlan(&js.note_, {{0, 1}}, {std::string()}, js.name_, true,
                                 RegisterVoice{v.name, v.kneeHz, v.knee2Hz, v.woman, false, js.styleRow().registers, js.styleRow().regManTop,
                                               js.styleRow().regZoneKeys, js.styleRow().regHeadSq, 0, std::string()}, js.salt_);
        std::vector<double> vowelMs(1, 1600.0), restMs(1, 0.0), at, first;
        double lead = 0;
        js.take(js.phrase_[0], vowelMs, restMs, {}, &first, &lead);
        if (first.empty() || first[0] < 0) first.assign(1, lead);
        const std::vector<float> pcm = js.take(js.phrase_[0], vowelMs, restMs, first, &at, &lead);
        // (the level over the vowel's steady part, 0.4 .. 1.1 s into it, as the dynamics practice takes it)
        const double t0 = (at.empty() || at[0] < 0 ? lead : at[0]) + 0.4;
        const size_t i0 = std::min(pcm.size(), size_t(t0 * kFs)), i1 = std::min(pcm.size(), size_t((t0 + 0.7) * kFs));
        double all = 0;
        for (size_t i = i0; i < i1; ++i) all += double(pcm[i]) * pcm[i];
        const double db = 10 * std::log10(all / std::max<double>(1, double(i1) - double(i0)) + 1e-20);
        if (k < 0) ah = db;
        else row.db.push_back(float(db - ah));
      }
      std::string line;
      for (size_t k = 0; k < sigs.size(); ++k) { char b[48]; std::snprintf(b, sizeof b, " %s %+.1f", sigs[k].word.text, row.db[k]); line += b; }
      std::fprintf(stderr, "-singer-vowels: %s key %d, against its ah (dB):%s\n", name.c_str(), key, line.c_str());
      rows.push_back(row);
    }
  }
  if (std::getenv("PJ_SINGER_VOWELS_PROBE")) return 0;
  if (const char* o = std::getenv("PJ_SINGER_PRACTICE_OUT")) outPath = o;
  const std::string tmp = std::string(outPath) + ".tmp." + std::to_string(getpid());
  std::FILE* f = std::fopen(tmp.c_str(), "w");
  if (!f) return 1;
  std::fprintf(f, "// The lead singer's vowels as practised (./pajupilli -singer-vowels; src/jazzsinger.cc practiseVowels): for a\n"
                  "// voice and a key, the level (dB) each vowel of the words comes out at against the practice's \"ah\", held at the\n"
                  "// usual breath. kSingerVowelSig: the vowel (puhuja's sound number, + 100: nasal), in the columns' order:\n//");
  static const char* const kLang[] = {"de", "en", "it", "la", "fr"};
  for (const Sig& g : sigs) std::fprintf(f, " %d %s:%s,", g.sig, kLang[int(g.word.lang)], g.word.text);
  std::fprintf(f, "\n#ifndef PAJUPILLI_SINGERVOWEL_DATA_H_\n#define PAJUPILLI_SINGERVOWEL_DATA_H_\n\n"
                  "constexpr int kSingerVowelSigs = %zu;\nstatic const int kSingerVowelSig[kSingerVowelSigs] = {", sigs.size());
  for (size_t k = 0; k < sigs.size(); ++k) std::fprintf(f, "%s%d", k ? ", " : "", sigs[k].sig);
  std::fprintf(f, "};\nstruct SingerVowelRow { const char* voice; int key; float db[kSingerVowelSigs]; };\nstatic const SingerVowelRow kSingerVowel[] = {\n");
  for (const Row& r : rows) {
    std::fprintf(f, "    {\"%s\", %d, {", r.voice.c_str(), r.key);
    for (size_t k = 0; k < r.db.size(); ++k) std::fprintf(f, "%s%.1ff", k ? ", " : "", r.db[k]);
    std::fprintf(f, "}},\n");
  }
  std::fprintf(f, "    {\"\", 0, {}},\n};\n\n#endif  // PAJUPILLI_SINGERVOWEL_DATA_H_\n");
  if (std::ferror(f) | std::fclose(f) || std::rename(tmp.c_str(), outPath) != 0) {
    std::remove(tmp.c_str());
    return 1;
  }
  return 0;
}

// The intonation practice (jazzsinger.h; the owner, 2026-12-07: "having an intonation table for all pressures, could
// help to get it approximately correct without having to go too deep and then recover etc. Practicing with the
// intonation hearing control off could build a 'muscle memory' for this"). A held note as the dynamics practice
// sings it, the ear off (earOff_), the folds' tension moved by so many cents (Expr::prior): how far off the pitch
// comes out. Round 0 sings with none; each next round takes the miss off the tension (from the second on by the
// slope the last two rounds showed) and sings again, PJ_SINGER_INTONE_ROUNDS (4) at most, until within half a cent.
// The breath is held at the pressure outright (plainBreath_), so that the table goes by the pressure blown.
// The best round's tension is kept. A cell where the voice does not sound (no clear period) takes its row's nearest
// one that does. Keys are sung side by side on PJ_SINGER_INTONE_JOBS threads (0: one a core).
int JazzSinger::practiseIntonation(const char* outPath, const std::vector<std::string>& asked) {
  std::vector<std::string> voices = asked;
  if (voices.empty()) {
    if (const char* only = std::getenv("PJ_SINGER_PRACTICE_VOICE")) voices = {only};
    else voices = {"mezzo", "baritone"};
  }
  if (voices.size() == 1 && voices[0] == "all") {
    voices.clear();
    for (const VoiceType& v : kVoices) voices.push_back(v.name);
  }
  constexpr int kP = kSingerIntoneSteps, kV = kSingerIntoneVowels, kT = kSingerIntoneTilts;
  // (the colour's shelf on the folds' flow, Expr::tilt, which a song sets by the level meant, moves the pitch too:
  // with the ear off the mezzo's A4 at +4 dB of it came out 50 cents higher, at +8 dB 135, at -8 dB 51 lower; the
  // baritone's top keys 20 to 110. So every cell is practised at each of these shelves, the plain one first and
  // each further one from its neighbour's tension. A voice with no practised dynamics has no shelf in a song
  // (take()): its plain cells stand for all.)
  static const float kTilts[kT] = {-8, -4, 0, 4, 8};
  constexpr int kPlain = 2;
  static_assert(kV == kDynVowels, "the vowels of the two practices are the same six");
  // (the dynamics practice's ladder: eleven pressures a factor 1.38 apart, 0.105 .. 2.6 x the usual)
  float ladder[kP];
  for (int k = 0; k < kP; ++k) ladder[k] = float(0.105 * std::pow(2.6 / 0.105, k / double(kP - 1)));
  // (PJ_SINGER_INTONE_PROBE=1: the table as built in is sung with (PJ_SINGER_INTONE=0: without), the ear off, and
  // what is left is printed; nothing written. With it PJ_SINGER_INTONE_PROBE_STEP: every so many keys;
  // PJ_SINGER_INTONE_PROBE_HALF=1: at the pressures half way between the ladder's, which shows what reading
  // between the table's cells leaves; PJ_SINGER_INTONE_PROBE_TILT: at this shelf on the flow only, dB;
  // PJ_SINGER_INTONE_PROBE_EAR=1: the ear on)
  const bool probing = knobD("PJ_SINGER_INTONE_PROBE", 0) > 0;
  const int probeStep = probing ? std::max(1, int(knobD("PJ_SINGER_INTONE_PROBE_STEP", 1))) : 1;
  const bool probeHalf = probing && knobD("PJ_SINGER_INTONE_PROBE_HALF", 0) > 0, probeEar = probing && knobD("PJ_SINGER_INTONE_PROBE_EAR", 0) > 0;
  const bool probeOneTilt = probing && std::getenv("PJ_SINGER_INTONE_PROBE_TILT");  // (else: each of the table's shelves)
  const float probeTilt = probeOneTilt ? float(knobD("PJ_SINGER_INTONE_PROBE_TILT", 0)) : 0.0f;
  if (probeHalf)
    for (int k = 0; k + 1 < kP; ++k) ladder[k] *= float(std::sqrt(std::pow(2.6 / 0.105, 1.0 / (kP - 1))));
  const int rounds = probing ? 0 : std::clamp(int(knobD("PJ_SINGER_INTONE_ROUNDS", 4)), 1, 8);
  const double tol = knobD("PJ_SINGER_INTONE_TOL", 3);
  constexpr int kMaxRounds = 9;
  struct Cell { float c = 0, miss[kMaxRounds] = {}; bool sounds = false; int sung = 0; };  // (miss[r]: the best so far after round r)
  struct Row { int voice; int key; bool shelved; Cell cell[kT][kV][kP]; bool done = false; };
  std::vector<Row> rows;
  for (const std::string& name : voices) {
    JazzSinger probe;
    if (!probe.setVoice(name)) {
      std::fprintf(stderr, "-singer-intonation: no voice %s\n", name.c_str());
      return 1;
    }
    const VoiceType& v = kVoices[probe.voice_];
    bool shelved = false;  // (the voice has practised dynamics: then a song puts the colour's shelf on its flow)
    for (const SingerDynRow& r : kSingerDyn) shelved |= r.key > 0 && !std::strcmp(r.voice, v.name);
    for (int key = v.lo; key <= v.hi; key += probeStep) rows.push_back(Row{probe.voice_, key, shelved, {}});
  }
  // One held note with the ear off: how far its pitch is from the key's (cents); false: no clear period.
  auto sing = [&](int vi, int key, char vowel, float press, float tilt, bool force, float cents, float* off) {
    JazzSinger js;
    js.initScratch(vi, kRomantic, 1, 0.4f);
    js.note_[0].on = 0, js.note_[0].off = 1.6, js.note_[0].key = key, js.note_[0].vel = 80;
    js.syl_[0].nucleus = vowel;
    js.dynVowelOff_ = true;
    js.diss_.assign(1, 0.0f);
    js.findLeans();
    js.buildLine();
    js.forcePress_ = press;
    js.plainBreath_ = true;
    // (the folds' mechanism as a song sings that key, the classical mix: practised in the thick fold alone until
    // 2026-12-13, the table missed the mix's own pull, and its held E5 and A5 sang 120-200 cents flat with the ear off;
    // the table now holds it, and PJ_REG_M2_PRIOR_C only what moves from it. PJ_SINGER_INTONE_MIX=0: as before)
    static const bool kMix = knobD("PJ_SINGER_INTONE_MIX", 1) > 0;
    if (kMix) {
      const VoiceType& vt = kVoices[vi];
      js.reg_ = registerPlan(&js.note_, {{0, 1}}, {std::string()}, js.name_, true,
                             RegisterVoice{vt.name, vt.kneeHz, vt.knee2Hz, vt.woman, false, js.styleRow().registers, js.styleRow().regManTop,
                                           js.styleRow().regZoneKeys, js.styleRow().regHeadSq, 0, std::string()}, js.salt_);
    }
    js.earOff_ = !probeEar, js.intoneForce_ = force, js.forceIntone_ = cents, js.forceTilt_ = tilt;
    std::vector<double> vowelMs(1, 1600.0), restMs(1, 0.0), at, first;
    double lead = 0;
    js.dry_ = true;  // (where the vowel comes: planned silently)
    js.take(js.phrase_[0], vowelMs, restMs, {}, &first, &lead);
    if (first.empty() || first[0] < 0) first.assign(1, lead);
    js.dry_ = false;
    const std::vector<float> pcm = js.take(js.phrase_[0], vowelMs, restMs, first, &at, &lead);
    // (the pitch over the note's steady part, 0.4 .. 1.1 s into its vowel, as the dynamics practice measures it:
    // the lag at which the sound agrees best with itself, to a fraction of a sample; looked for a fourth either way)
    const double t0 = (at.empty() || at[0] < 0 ? lead : at[0]) + 0.4;
    const size_t i0 = size_t(t0 * kFs), i1 = std::min(pcm.size(), size_t((t0 + 0.7) * kFs));
    const double period = kFs / (440 * std::exp2((key - 69) / 12.0));
    const int l0 = int(period * 0.74), l1 = int(period * 1.35) + 1;
    if (i1 < i0 + size_t(3 * l1)) return false;
    std::vector<double> r(l1 - l0 + 1, 0.0);
    for (int lag = l0; lag <= l1; ++lag) {
      double sum = 0, e1 = 0, e2 = 0;
      for (size_t i = i0; i + lag < i1; ++i) sum += double(pcm[i]) * pcm[i + lag], e1 += double(pcm[i]) * pcm[i], e2 += double(pcm[i + lag]) * pcm[i + lag];
      r[lag - l0] = sum / std::sqrt(e1 * e2 + 1e-30);
    }
    int best = 1;
    for (int q = 1; q + 1 < int(r.size()); ++q)
      if (r[q] > r[best]) best = q;
    if (best <= 1 || best + 2 >= int(r.size()) || r[best] < 0.5) return false;
    const double den = r[best - 1] - 2 * r[best] + r[best + 1];
    const double lag = l0 + best + (std::fabs(den) > 1e-12 ? 0.5 * (r[best - 1] - r[best + 1]) / den : 0.0);
    *off = float(1200 * std::log2(period / lag));
    return true;
  };
  static const double kJobs = knobD("PJ_SINGER_INTONE_JOBS", 0);
  const int jobs = std::max(1, kJobs > 0 ? int(kJobs) : int(std::thread::hardware_concurrency()));
  // The rows practised so far, kept beside the table (2026-12-18, the owner: "with intermediate results stored"): a
  // practice stopped part way (the machine short of memory, a reboot) is begun again with the rows it finished. Each
  // row is appended as it ends; the file opens with what the cells were practised by (the ladder, the rounds, the
  // tolerance, the mix), and one that does not match is set aside, not read. Removed once the table is written.
  // It does not know the voice model: after a change to the voice, delete it (PJ_SINGER_INTONE_RESUME=0 ignores it).
  const std::string keptPath = std::string(outPath) + ".rows";
  static const bool kResume = knobD("PJ_SINGER_INTONE_RESUME", 1) > 0;
  char keptHead[256];
  std::snprintf(keptHead, sizeof keptHead, "pajupilli -singer-intonation rows v1 %d %d %d %d %d %.3f %.6f %.6f %d %zu\n", kT, kV, kP,
                kMaxRounds, rounds, tol, ladder[0], ladder[kP - 1], int(knobD("PJ_SINGER_INTONE_MIX", 1) > 0), sizeof(Cell));
  std::FILE* kept = nullptr;
  if (!probing) {
    size_t resumed = 0;
    if (std::FILE* in = kResume ? std::fopen(keptPath.c_str(), "rb") : nullptr) {
      char head[256] = {};
      const bool same = std::fgets(head, sizeof head, in) && !std::strcmp(head, keptHead);
      if (same) {
        char name[32];
        int key = 0;
        static Cell cells[kT][kV][kP];
        while (std::fread(name, sizeof name, 1, in) == 1 && std::fread(&key, sizeof key, 1, in) == 1 && std::fread(cells, sizeof cells, 1, in) == 1)
          for (Row& row : rows)
            if (!row.done && row.key == key && !std::strncmp(kVoices[row.voice].name, name, sizeof name)) {
              std::memcpy(row.cell, cells, sizeof cells), row.done = true, ++resumed;
              break;
            }
      }
      std::fclose(in);
      if (!same) {
        std::rename(keptPath.c_str(), (keptPath + ".old").c_str());
        std::fprintf(stderr, "-singer-intonation: %s was practised otherwise: set aside as %s.old\n", keptPath.c_str(), keptPath.c_str());
      }
    }
    if (resumed) std::fprintf(stderr, "-singer-intonation: %zu of %zu rows taken from %s\n", resumed, rows.size(), keptPath.c_str());
    const bool fresh = !resumed;
    kept = std::fopen(keptPath.c_str(), fresh ? "wb" : "ab");
    if (!kept) std::fprintf(stderr, "-singer-intonation: cannot write %s: the rows are not kept\n", keptPath.c_str());
    else if (fresh) std::fputs(keptHead, kept), std::fflush(kept);
  }
  std::mutex said;
  std::atomic<size_t> nextRow{0}, rowsDone{0};
  const auto began = std::chrono::steady_clock::now();
  auto work = [&] {
    for (;;) {
      const size_t ri = nextRow.fetch_add(1);
      if (ri >= rows.size()) return;
      Row& row = rows[ri];
      if (row.done) continue;
      // (the shelves in the order plain, then outwards either way, each from its neighbour's tension)
      static const int kOrder[kT] = {kPlain, kPlain + 1, kPlain + 2, kPlain - 1, kPlain - 2};
      for (int ti = 0; ti < kT; ++ti) {
        const int t = kOrder[ti];
        if (ti > 0 && (!row.shelved || probeOneTilt)) break;
        for (int v = 0; v < kV; ++v)
          for (int k = 0; k < kP; ++k) {
            Cell& cell = row.cell[t][v][k];
            // (the plain shelf from the next softer breath's tension, a further shelf from its neighbour's)
            const Cell* from = t == kPlain ? (!probing && k > 0 ? &row.cell[t][v][k - 1] : nullptr) : &row.cell[t > kPlain ? t - 1 : t + 1][v][k];
            float c = from && from->sounds ? from->c : 0.0f, off = 0, cBefore = 0, offBefore = 0, bestOff = 0;
            for (int r = 0; r <= rounds; ++r) {
              if (!sing(row.voice, row.key, kDynVowelCodes[v], ladder[k], probeOneTilt ? probeTilt : kTilts[t], !probing, c, &off)) break;
              if (r == 0 || std::fabs(off) < std::fabs(bestOff)) bestOff = off, cell.c = c;
              cell.sounds = true, cell.miss[r] = bestOff, cell.sung = r + 1;
              if (std::fabs(off) < 0.5f) break;
              // (how the pitch followed the tension over the last two rounds; one cent a cent at first)
              double slope = 1;
              if (r > 0 && std::fabs(c - cBefore) > 1) slope = std::clamp(double(off - offBefore) / (c - cBefore), 0.4, 2.5);
              cBefore = c, offBefore = off;
              c = float(std::clamp(c - off / slope, -600.0, 600.0));
            }
            for (int r = std::max(cell.sung, 1); r < kMaxRounds; ++r) cell.miss[r] = cell.miss[r - 1];
          }
      }
      std::lock_guard<std::mutex> lock(said);
      if (kept) {
        char name[32] = {};
        std::strncpy(name, kVoices[row.voice].name, sizeof name - 1);
        std::fwrite(name, sizeof name, 1, kept), std::fwrite(&row.key, sizeof row.key, 1, kept), std::fwrite(row.cell, sizeof row.cell, 1, kept);
        std::fflush(kept);
      }
      {
        size_t todo = 0;
        for (const Row& r : rows) todo += !r.done;
        const size_t n = ++rowsDone;
        const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - began).count();
        std::fprintf(stderr, "-singer-intonation: row %zu of %zu (%s key %d), %.0f s, about %.0f s left\n", n, todo, kVoices[row.voice].name, row.key, s,
                     s / n * double(todo - n));
      }
      for (int t = 0; t < kT; ++t) {
        if (t != kPlain && (!row.shelved || probeOneTilt)) continue;
        for (int v = 0; v < kV; ++v) {
          std::fprintf(stderr, "-singer-intonation: %s key %d %c shelf %+.0f:", kVoices[row.voice].name, row.key, kDynVowelCodes[v], probeOneTilt ? probeTilt : kTilts[t]);
          for (int k = 0; k < kP; ++k) {
            const Cell& cell = row.cell[t][v][k];
            if (!cell.sounds) std::fprintf(stderr, "  (none)");
            else if (probing) std::fprintf(stderr, " %+7.1f", cell.miss[0]);
            else std::fprintf(stderr, " %+5.0f>%+.1f", cell.miss[0], cell.miss[rounds]);
          }
          std::fprintf(stderr, "\n");
        }
      }
    }
  };
  {
    std::vector<std::thread> pool;
    for (int j = 1; j < jobs; ++j) pool.emplace_back(work);
    work();
    for (std::thread& t : pool) t.join();
  }
  // What it came to, a voice at a time: the misses' sizes after each round over the cells that sound. (A further
  // shelf's round 0 is sung with its neighbour's tension: what the shelf alone moves.)
  for (const std::string& name : voices) {
    std::printf("%s: keys x vowels \"%s\" x pressures %.3f .. %.3f, the ear %s%s\n", name.c_str(), kDynVowelCodes, ladder[0], ladder[kP - 1], probeEar ? "on" : "off",
                probing ? (knobD("PJ_SINGER_INTONE", 1) > 0 ? ", the table built in on" : ", no table") : "");
    int outsideAll = 0, silentAll = 0, cellsAll = 0;
    for (int t = 0; t < kT; ++t) {
      int cells = 0, silent = 0, outside = 0;
      std::vector<std::vector<float>> miss(rounds + 1);
      for (const Row& row : rows) {
        if (name != kVoices[row.voice].name || (t != kPlain && (!row.shelved || probeOneTilt))) continue;
        for (int v = 0; v < kV; ++v)
          for (int k = 0; k < kP; ++k) {
            const Cell& cell = row.cell[t][v][k];
            ++cells;
            if (!cell.sounds) { ++silent; continue; }
            for (int r = 0; r <= rounds; ++r) miss[r].push_back(std::fabs(cell.miss[r]));
            if (std::fabs(cell.miss[rounds]) > tol) ++outside;
          }
      }
      if (!cells) continue;
      cellsAll += cells, outsideAll += outside, silentAll += silent;
      for (int r = 0; r <= rounds; ++r) {
        std::vector<float>& m = miss[r];
        std::sort(m.begin(), m.end());
        if (m.empty() || (t != kPlain && r > 0 && r < rounds)) continue;
        const char* what = probing ? "as it is" : r == 0 ? (t == kPlain ? "before" : "from its neighbour") : r == rounds ? "after the last round" : "after round";
        std::printf("  shelf %+.0f dB, %s%s: the miss, cents: median %.1f, nine in ten within %.1f, the largest %.1f\n", probeOneTilt ? probeTilt : kTilts[t], what,
                    r > 0 && r < rounds ? (" " + std::to_string(r)).c_str() : "", m[m.size() / 2], m[size_t(0.9 * (m.size() - 1))], m.back());
      }
      std::printf("  shelf %+.0f dB: %d cells, not within %.1f cents: %d, not sounding: %d\n", probeOneTilt ? probeTilt : kTilts[t], cells, tol, outside, silent);
    }
    std::printf("  %s in all: %d cells, not within %.1f cents: %d, not sounding: %d\n", name.c_str(), cellsAll, tol, outsideAll, silentAll);
  }
  if (probing) return 0;
  // (a voice with no shelf in a song: its plain cells stand for every shelf)
  for (Row& row : rows)
    if (!row.shelved)
      for (int t = 0; t < kT; ++t)
        if (t != kPlain) std::memcpy(row.cell[t], row.cell[kPlain], sizeof(row.cell[t]));
  // (a cell that does not sound: its row's nearest pressure that does; none in the row: "ah"'s there, else nothing)
  for (Row& row : rows)
    for (int t = 0; t < kT; ++t)
      for (int v = 0; v < kV; ++v)
        for (int k = 0; k < kP; ++k) {
          if (row.cell[t][v][k].sounds) continue;
          float c = row.cell[t][0][k].sounds ? row.cell[t][0][k].c : 0.0f;
          for (int d = 1; d < kP; ++d) {
            if (k + d < kP && row.cell[t][v][k + d].sounds) { c = row.cell[t][v][k + d].c; break; }
            if (k - d >= 0 && row.cell[t][v][k - d].sounds) { c = row.cell[t][v][k - d].c; break; }
          }
          row.cell[t][v][k].c = c;
        }
  // (written beside the file first: the other voices' rows are read from the table built in, the old file is
  // replaced only by a whole new one)
  const std::string tmp = std::string(outPath) + ".tmp";
  std::FILE* f = std::fopen(tmp.c_str(), "w");
  if (!f) {
    std::fprintf(stderr, "-singer-intonation: cannot write %s\n", tmp.c_str());
    return 1;
  }
  std::fprintf(f, "// GENERATED by `./pajupilli -singer-intonation [voice ...]` (src/jazzsinger.cc practiseIntonation). Do not edit.\n"
                  "// The lead singer's intonation as practised with its ear off: for a voice, a key, a shelf on the folds' flow\n"
                  "// (the colour by the level, dB: kSingerIntoneTilt), a vowel (\"%s\") and a breath pressure, the cents by which\n"
                  "// the folds' tension is set beforehand so that the note comes out in tune by itself (JazzSinger::take,\n"
                  "// PJ_SINGER_INTONE; SingerDesign.md 17). A voice with no rows sings as before.\n"
                  "// It follows from: the voice model (src/puhuja), the voices (kVoices) and their school's mouth and shields in\n"
                  "// take(), the tension by pitch in src/singer_data.h (PJ_SINGER_KNOWN), and of src/singerdyn_data.h only\n"
                  "// whether the voice has rows there (one that has none has no shelf in a song: its plain cells are repeated).\n"
                  "// Practise again after any of them changes; `PJ_SINGER_INTONE_PROBE=1 ./pajupilli -singer-intonation [voice ...]`\n"
                  "// tells what the table leaves now. It does not follow from the ear, or from this file as it was.\n"
                  "#ifndef PAJUPILLI_SINGERINTONE_DATA_H_\n#define PAJUPILLI_SINGERINTONE_DATA_H_\n\n"
                  "constexpr int kSingerIntoneSteps = %d, kSingerIntoneVowels = %d, kSingerIntoneTilts = %d;\n"
                  "constexpr float kSingerIntoneTilt[kSingerIntoneTilts] = {", kDynVowelCodes, kP, kV, kT);
  for (int t = 0; t < kT; ++t) std::fprintf(f, "%s%.0f", t ? ", " : "", kTilts[t]);
  std::fprintf(f, "};\n"
                  "struct SingerIntoneRow { const char* voice; int key; float press[kSingerIntoneSteps]; float cents[kSingerIntoneTilts][kSingerIntoneVowels][kSingerIntoneSteps]; };\n"
                  "static const SingerIntoneRow kSingerIntone[] = {\n");
  auto write = [&](const char* voice, int key, const float* press, const float (*cents)[kV][kP]) {
    std::fprintf(f, "    {\"%s\", %d, {", voice, key);
    for (int k = 0; k < kP; ++k) std::fprintf(f, "%s%.3ff", k ? ", " : "", press[k]);
    std::fprintf(f, "}, {");
    for (int t = 0; t < kT; ++t) {
      std::fprintf(f, "%s{", t ? ",\n      " : "\n      ");
      for (int v = 0; v < kV; ++v) {
        std::fprintf(f, "%s{", v ? ", " : "");
        for (int k = 0; k < kP; ++k) std::fprintf(f, "%s%.1ff", k ? ", " : "", cents[t][v][k]);
        std::fprintf(f, "}");
      }
      std::fprintf(f, "}");
    }
    std::fprintf(f, "}},\n");
  };
  // (the voices in kVoices' order: those just practised new, the others as they were)
  for (int vi = 0; vi < kNVoices; ++vi) {
    bool fresh = false;
    for (const Row& row : rows) {
      if (row.voice != vi) continue;
      fresh = true;
      float cents[kT][kV][kP];
      for (int t = 0; t < kT; ++t)
        for (int v = 0; v < kV; ++v)
          for (int k = 0; k < kP; ++k) cents[t][v][k] = row.cell[t][v][k].c;
      write(kVoices[vi].name, row.key, ladder, cents);
    }
    if (fresh) continue;
    for (const SingerIntoneRow& old : kSingerIntone)
      if (old.key > 0 && !std::strcmp(old.voice, kVoices[vi].name)) write(old.voice, old.key, old.press, old.cents);
  }
  std::fprintf(f, "    {\"\", 0, {}, {}},\n};\n\n#endif  // PAJUPILLI_SINGERINTONE_DATA_H_\n");
  if (std::ferror(f) | std::fclose(f) || std::rename(tmp.c_str(), outPath) != 0) {
    std::fprintf(stderr, "-singer-intonation: cannot write %s\n", outPath);
    return 1;
  }
  if (kept) std::fclose(kept), std::remove(keptPath.c_str());
  std::printf("written: %s (build again to use it)\n", outPath);
  return 0;
}

std::vector<float> JazzSinger::tuning() const {
  std::vector<float> c;
  for (const SungNote& n : note_) c.push_back(n.cents);
  return c;
}

// The tuning by the spectra: the other parts' notes played through a band (src/band.h: their
// levels falling as their families' do), and each sung note heard against it a little after its
// start (60 ms, or its middle: the notes struck with it are then sounding): the pull of its own
// partials (the choir's template) towards theirs, followed by its weight as the winds follow it
// (src/windear.cc). One tuning a note: the pitch is set when the note is rendered.
void JazzSinger::tune(std::vector<HeardNote> heard) {
  if (tunedToMaqam()) {  // (the piece's maqam, not the others' spectra: src/maqam.h)
    for (SungNote& n : note_) n.cents = float(keyCents(n.key));
    return;
  }
  const char* name = std::getenv("PJ_SINGER_TUNING");
  if (name && std::strcmp(name, "jyrki-spectral") != 0) return;  // (tet12, or anything else: tempered)
  if (heard.empty()) return;
  static const double kLim = knobD("PJ_SINGER_TUNE_LIM", 15);
  constexpr double kHalf = 0.0005, kFloor = 3e-4;  // (the winds': src/windear.cc)
  struct Ev { double t; bool on; int i; };
  std::vector<Ev> ev;
  for (int i = 0; i < int(heard.size()); ++i) {
    if (heard[i].off <= heard[i].on) continue;
    ev.push_back({heard[i].on, true, i});
    ev.push_back({heard[i].off, false, i});
  }
  std::stable_sort(ev.begin(), ev.end(), [](const Ev& a, const Ev& b) { return a.t < b.t; });
  SoundingSet band;
  size_t e = 0;
  double now = 0;
  auto to = [&](double t) {
    if (t > now) { band.step(t - now); now = t; }
  };
  for (SungNote& n : note_) {
    const double at = n.on + std::min(0.06, 0.5 * (n.off - n.on));
    for (; e < ev.size() && ev[e].t <= at; ++e) {
      to(ev[e].t);
      const HeardNote& h = heard[ev[e].i];
      if (ev[e].on) {
        band.on(h.ch, h.pitch, h.pitch, h.vel, h.fam);
        if (h.cents != 0) band.setCents(h.ch, h.pitch, h.cents);  // (a voice under this one, as it is tuned: together())
      }
      else band.off(h.ch, h.pitch);
    }
    to(at);
    constexpr int kN = 12;
    double pl[kN], pw[kN], pk[kN];
    const double f0 = 440 * std::exp2((n.key - 69) / 12.0);
    for (int k = 0; k < kN; ++k) {
      pl[k] = std::log2(k + 1.0);
      pw[k] = bandPartial(kBandChoir, f0, k + 1);
      pk[k] = k + 1;
    }
    BandListener me;
    me.f0 = f0;
    me.pl = pl; me.pw = pw; me.pk = pk; me.np = kN;
    me.pitch = n.key;
    double w = 0;
    const double pull = bandPull(band, me, &w);
    n.cents = w >= kFloor ? float(std::clamp(pull * w / (w + kHalf), -kLim, kLim)) : 0.0f;
    if (std::getenv("PJ_SINGER_TRACE"))
      std::fprintf(stderr, "singer tune: t=%.3f key %d pull %+.1f c (w %.5f) -> %+.1f c\n", n.on, n.key, pull, w, n.cents);
  }
}

namespace {
// The scat singers' words (singer/styles/scat.lexicon: the author's lists, 2026-11-26: the common syllables every singer uses,
// the swing and bebop connectors, the percussive ones, the quick bebop clusters; and Louis
// Armstrong's, hard stops at the front of the mouth on open vowels). cls: how rare, 1 common ..
// 4 rare (the rarer the more the play has to be up; the classes beyond, the drum-kit sounds,
// lip trills, growls and clicks, have no voice here yet). The spelling is the singer's own code,
// a syllable a note: consonants (S: sh, j: y), a nucleus (a ah, u oo, o oh, i ee, e eh, I ih,
// @ uh, E ey, Y oy, W ow, R er; or the last consonant, sung: "dl", "dn", "dm"), a closing consonant.
// who: singing is cultural, and has its code of what a man and a woman sing (the author, 2026-11-26):
// the men's voices favour Louis Armstrong's words ('L': heavy, hard stops at the front of the mouth, "sk",
// "br", open vowels, the horn's "wah", "zoot", "bwee"), the women's Ella Fitzgerald's ('E': d and b on "oo"
// and "ee", "dn", "dm", "dl", the light quick clusters); 'B': everyone's.
// (the words are in singer/styles/scat.lexicon, compiled into src/singerstyle_data.h: kScatLex)
using LexWord = ScatLexWord;
const auto& kLex = kScatLex;
constexpr int kLexN = int(sizeof(kLex) / sizeof(kLex[0]));
const std::vector<std::vector<JazzSinger::Syllable>>& lexicon() {
  static const std::vector<std::vector<JazzSinger::Syllable>> words = [] {
    std::vector<std::vector<JazzSinger::Syllable>> all;
    for (const LexWord& w : kLex) {
      std::vector<JazzSinger::Syllable> word;
      for (const char* p = w.text; *p;) {
        std::string tok;
        while (*p && *p != ' ') tok += *p++;
        while (*p == ' ') ++p;
        JazzSinger::Syllable y;
        size_t nuc = tok.find_first_of("auoie@IEYWR");
        if (nuc == std::string::npos) nuc = tok.size() - 1;  // (a sung consonant: "dl", "dn", "m")
        for (size_t q = 0; q < nuc && q < 2; ++q) y.cons[q] = tok[q];
        y.nucleus = tok[nuc];
        y.coda = nuc + 1 < tok.size() ? tok[nuc + 1] : 0;
        word.push_back(y);
      }
      all.push_back(word);
    }
    return all;
  }();
  return words;
}
}  // namespace

// The director's delivery (singer/deliveries.table), chosen as soon as the style is: the timing, the vibrato, the
// scoops and the consonants read it as well as the registers' plan.
const SingerDelivery& JazzSinger::delivery() const { return deliveryRow(delivery_); }

void JazzSinger::chooseDelivery() {
  // The director's delivery for the piece (singer/deliveries.table): PJ_SINGER_DELIVERY=NAME asks for one (and turns
  // the mix on in any style); else the director reads a jazz style's piece (PJ_SINGER_DELIVERY_AUTO, 1; 0: neutral):
  // a ballad, or a slow piece (76 a minute or slower) not written forte (its median velocity under 88), intimate;
  // the others laid-back. A classical style's solo voice (one or two singers, not a choir) in a slow piece not written
  // forte: tender (the owner, 2026-12-13, of Après un rêve: "classical_tender is the right one for this"); else neutral.
  delivery_ = 0, deliveryWhy_.clear();
  if (noLevel_ || forcePress_ > 0 || voice_ < 0) return;  // (a practice's held note, a voice with no level: neutral)
  if (const char* e = std::getenv("PJ_SINGER_DELIVERY"); e && *e) {
    delivery_ = deliveryByName(e);
    if (delivery_ < 0) std::fprintf(stderr, "  (PJ_SINGER_DELIVERY: no delivery %s: see singer/deliveries.table; neutral)\n", e), delivery_ = 0;
    else deliveryWhy_ = "PJ_SINGER_DELIVERY";
  } else if (const bool jazzMix = style_ != kAuto && !styleRow().classicalSchool && styleRow().registers == 1,
             classicalSolo = (style_ == kAuto || styleRow().classicalSchool) && ensemble_ < 3 && (style_ == kAuto || styleRow().registers == 1);
             (jazzMix || classicalSolo) && knobD("PJ_SINGER_DELIVERY_AUTO", 1) > 0 && !note_.empty()) {
    std::vector<double> beat, lev;
    for (const SungNote& n : note_) {
      if (n.beatLen > 0) beat.push_back(n.beatLen);
      lev.push_back(n.vel);  // (the written dynamic: the director's level is relative to it, 0.5 as written)
    }
    auto med = [](std::vector<double> v) { std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end()); return v[v.size() / 2]; };
    const double bpm = beat.empty() ? 0 : 60 / med(beat), level = med(lev);
    const bool slowSoft = bpm > 0 && bpm <= 76 && level < 88;
    if (jazzMix) delivery_ = deliveryByName(style_ == kBallad || slowSoft ? "intimate" : "laid_back");  // (a slow jazz piece is a ballad unless written forte: f 96)
    else delivery_ = slowSoft ? deliveryByName("tender") : 0;  // (a song's solo voice, slow and soft: Après un rêve tender, the owner's choice 2026-12-13)
    char buf[160];
    std::snprintf(buf, sizeof buf, "the director: %s, %.0f a minute, the median velocity %.0f", style_ == kBallad ? "a ballad" : jazzMix ? "a jazz style" : "a classical solo song", bpm, level);
    deliveryWhy_ = buf;
  }
}

void JazzSinger::plan(Style style) {
  const int n = int(note_.size());
  // The voice and the octave: the voice asked for (setVoice), else the one whose range holds the
  // most of the part; moved by octaves only if the part lies outside every voice (or the one
  // asked for), and then as little as can be; a note still outside, by its own octave. A
  // transposition asked for (setShift) is kept, and its notes sung where they fall.
  {
    voice_ = askedVoice_;
    if (voice_ >= 0 && !asked_ && russianOktavist(kVoices[voice_].name, note_)) voice_ = voiceIndex("profondo");  // (a Russian choir's bass line under E2: src/sing_russian.h)
    double best = 1e30;
    int bestV = voice_ >= 0 ? voice_ : 2, bestK = shift_;
    // (a yodel is a chest voice flipping into falsetto: a countertenor, all in the thin mechanism, never flips; he
    // is not chosen by the range for one (a blue yodel's A3 to A4 went to him), only asked for)
    bool yodel = false;
    if (voice_ < 0) {
      std::vector<std::string> words;
      for (const SungNote& s : note_) words.push_back(s.lyric);
      yodel = yodelPiece(name_, words);
    }
    for (int vi = 0; vi < kNVoices; ++vi) {
      if (voice_ >= 0 && vi != voice_) continue;
      if (yodel && !std::strcmp(kVoices[vi].name, "countertenor")) continue;
      for (int k = -48; k <= 24; k += 12) {
        const int sh = asked_ ? shift_ : k;
        double out = 0, far = 0;
        for (const SungNote& s : note_) {
          const int key = s.key + sh;
          out += (s.off - s.on) * std::max({0, kVoices[vi].lo - key, key - kVoices[vi].hi});
          far += (s.off - s.on) * std::abs(key - (kVoices[vi].lo + kVoices[vi].hi) / 2);
        }
        double len = 0;
        for (const SungNote& s : note_) len += s.off - s.on;
        const double cost = 1000 * out + 200 * len * std::abs(sh) / 12 + far;
        if (cost < best) { best = cost; bestV = vi; bestK = sh; }
        if (asked_) break;
      }
    }
    voice_ = bestV;
    {
      static const bool kBassSyl = knobD("PJ_SINGER_BASS_SYL", 1) > 0;
      // (... a bass with words to sing is a singer of words, a choir's bass under its sopranos: not a plucked bass,
      // whose closing "m" would be held long, PJ_SINGER_BASS_WORDS=1: as before)
      static const bool kBassWords = knobD("PJ_SINGER_BASS_WORDS", 0) > 0;
      bool words = false;
      for (const SungNote& s : note_) words = words || lyricHasLetters(s.lyric);
      bassSyl_ = kBassSyl && (kBassWords || !words) && (bassPart_ || soloAbove_) && (!std::strcmp(kVoices[voice_].name, "profondo") || !std::strcmp(kVoices[voice_].name, "bass"));
    }
    shift_ = bestK;
    const int kLow = kVoices[voice_].lo, kHigh = kVoices[voice_].hi;
    for (SungNote& s : note_) {
      s.key += shift_;
      // (a transposition asked for: sung where it falls, within what a voice can try at all)
      if (asked_) s.key = std::clamp(s.key, 28, 96);
      while (!asked_ && s.key > kHigh) s.key -= 12;
      while (!asked_ && s.key < kLow) s.key += 12;
      outside_ += s.key < kLow || s.key > kHigh;
    }
  }
  // Phrases: a breath at the director's phrase ends, at a rest over 0.35 s, and in a long line at
  // the first rest over 0.1 s past 6 s (none by 10 s: before the next note).
  lastResort_.assign(size_t(n), 0);
  for (int i = 0; i < n; ++i) {
    bool fresh = i == 0;
    if (!fresh) {
      const double gap = note_[i].on - note_[i - 1].off, len = note_[i].on - note_[phrase_.back().first].on;
      fresh = note_[i - 1].phraseEnd || note_[i].sectionBreath || gap > 0.35 || (len > 6 && gap > 0.1);
      if (!fresh && len > 10) fresh = true, lastResort_[size_t(i)] = 1;
    }
    if (fresh) phrase_.push_back(Phrase{i, 0, 0, 0, 0, 0, 0, 0, 0, 0, {}, {}, false});
    ++phrase_.back().count;
  }
  // How the part moves: its usual time from note to note, its usual loudness, its range.
  std::vector<double> iois;
  std::vector<int> vels;
  int lo = 127, hi = 0;
  for (int i = 0; i < n; ++i) {
    if (i + 1 < n && note_[i + 1].on - note_[i].on < 2) iois.push_back(note_[i + 1].on - note_[i].on);
    vels.push_back(note_[i].vel);
    lo = std::min(lo, note_[i].key);
    hi = std::max(hi, note_[i].key);
  }
  std::sort(iois.begin(), iois.end());
  std::sort(vels.begin(), vels.end());
  const double usual = iois.empty() ? 0.4 : iois[iois.size() / 2];
  const int usualVel = vels[vels.size() / 2];
  // Honour explicit PJ_SINGER_STYLE even when the score's era chose a style (PJ_SINGER_STYLE_FORCE=1,
  // OrchestraReview Voices #10; 0: only used when style == kAuto as before).
  static const bool kStyleForce = knobD("PJ_SINGER_STYLE_FORCE", 1) > 0;
  const Style envStyle = styleNamed(std::getenv("PJ_SINGER_STYLE"));
  if (kStyleForce && envStyle != kAuto) {
    if (style != kAuto && style != envStyle)
      std::fprintf(stderr, "  (singer style overridden to %s by PJ_SINGER_STYLE)\n", kSingerStyles[envStyle].name);
    style = envStyle;
  } else if (style == kAuto) {
    style = envStyle;
    if (style == kAuto) style = usual > 0.5 ? kBallad : usual < 0.2 ? kBebop : kJazz;
  }
  {  // (Finnish and Estonian words: the runo song, the tango, the Lied: src/sing_finnic.h)
    bool speech = false;
    finnic_ = finnicManner(&note_, salt_, &speech);
    if (speech && !std::getenv("PJ_SINGER_STYLE")) style = kFolk;
  }
  style_ = style;
  chooseDelivery();
  // The play (the author, 2026-11-26: "the lead-voice can try to work out its playful scatting
  // through a differential equation -- there should be some ideas of contrast, especially if
  // there is the same phrase sung many times, it should be something like mf, p, f, or with
  // different colors and accentuations"). Two things swing through the song, each a damped
  // spring pulled towards what the music has there: the level (x: + louder) and the colour
  // (c: + brighter):  x'' = -w^2 (x - u) - 2 z w x',  u from the notes' loudness and height.
  // Lightly damped (z 0.25), so each overshoots and comes back: after loud, soft. Every phrase
  // gives them a push away from where they are, the harder the more often that very phrase (the
  // same intervals in the same rhythm) has been sung already: its second time comes out the other
  // way from its first, its third back past it. The pushes' size is the mischief (m), which
  // chooses the playful syllables. A phrase's every second repeat also moves its accents off the
  // beat. PJ_SINGER_PLAY (1): how far it all goes; 0: none.
  play_.assign(n, 0.0f);
  bright_.assign(n, 0.0f);
  mischief_.assign(n, 0.0f);
  flip_.assign(n, 0);
  again_.assign(n, 0);
  playV_.assign(n, 0.0f);
  brightV_.assign(n, 0.0f);
  {
    static const double kPlay = knobD("PJ_SINGER_PLAY", 1);
    std::map<std::string, int> sung;
    double x = 0, xv = 0, c = 0, cv = 0, m = 0, t = note_.empty() ? 0 : note_[0].on;
    const double wx = 2 * M_PI / 9.0, wc = 2 * M_PI / 13.0, z = 0.25;
    for (size_t k = 0; k < phrase_.size() && kPlay > 0; ++k) {
      const int a = phrase_[k].first, b = a + phrase_[k].count;
      std::string sig;
      for (int i = a + 1; i < b; ++i) {
        sig += char('m' + std::clamp(note_[i].key - note_[i - 1].key, -12, 12));
        sig += char('m' + std::clamp(int(std::lround(2 * std::log2(std::max(0.03, note_[i].on - note_[i - 1].on) / usual))), -6, 6));
      }
      const int again = phrase_[k].count >= 3 ? sung[sig]++ : 0;
      // (the push: away from where it is; a phrase heard before, harder, and its colour the other way round each time)
      const double push = 0.35 + 0.45 * std::min(again, 3);
      xv += -(x >= 0 ? 1 : -1) * push * wx * (again > 0 || std::fabs(x) > 0.15 ? 1.0 : 0.3);
      cv += (again % 2 ? -1 : 1) * (c >= 0 ? -1 : 1) * 0.8 * push * wc;
      m = std::min(1.0, 0.5 * m + 0.35 * again + 0.25 * std::fabs(x));
      for (int i = a; i < b; ++i) {
        const double high = hi > lo ? double(note_[i].key - lo) / (hi - lo) : 0.5;
        const double u = 0.8 * (note_[i].vel / 127.0 - usualVel / 127.0) + 0.3 * (high - 0.5);
        for (double left = std::max(0.0, note_[i].on - t); left > 0;) {  // (stepped in 20 ms: semi-implicit Euler)
          const double h = std::min(left, 0.02);
          xv += h * (-wx * wx * (x - u) - 2 * z * wx * xv); x += h * xv;
          cv += h * (-wc * wc * (c - 0.6 * u) - 2 * z * wc * cv); c += h * cv;
          left -= h;
        }
        t = std::max(t, note_[i].on);
        play_[i] = float(kPlay * std::clamp(x, -1.0, 1.0));
        bright_[i] = float(kPlay * std::clamp(c, -1.0, 1.0));
        mischief_[i] = float(kPlay * m);
        flip_[i] = again % 2;
        again_[i] = char(std::min(again, 100));
        playV_[i] = float(xv);
        brightV_[i] = float(cv);
      }
    }
    // (a harmony singer: the lead's play on the notes they begin together, so the two swell and colour as one)
    if (lead_) {
      const std::vector<int> w = withLead();
      for (int i = 0; i < n; ++i) {
        const int j = w[size_t(i)];
        if (j < 0 || size_t(j) >= lead_->play_.size()) continue;
        play_[i] = lead_->play_[j]; bright_[i] = lead_->bright_[j]; mischief_[i] = lead_->mischief_[j];
        flip_[i] = lead_->flip_[j]; again_[i] = lead_->again_[j]; playV_[i] = lead_->playV_[j]; brightV_[i] = lead_->brightV_[j];
      }
    }
    // (the level it plays at: on top of the director's, about 4 dB either way at the most. It is the singer's
    // licence on the inflection layer (6.4): PJ_SINGER_PLAY_LICENCE=1 (the default since the owner heard it
    // 2026-12-12, "after is ok") plays only where the style opens that layer to expected variation (2), the
    // speech-level school's files; 0 plays in every style, the Lied's too, moving its drama row by up to 2.5 dB)
    static const bool kPlayLicence = knobD("PJ_SINGER_PLAY_LICENCE", 1) > 0;
    if (kPlayLicence && !licensed(Origin::kLicence, kLayerInflection)) {
      std::fill(play_.begin(), play_.end(), 0.0f);
      std::fill(bright_.begin(), bright_.end(), 0.0f);
    }
    for (int i = 0; i < n; ++i) {
      note_[i].level = std::clamp(note_[i].level + 0.3f * play_[i], 0.0f, 1.0f);
      note_[i].levelEnd = std::clamp(note_[i].levelEnd + 0.3f * play_[i], 0.0f, 1.0f);
    }
  }
  syl_.assign(n, Syllable());
  std::vector<bool> fixed(n, false);
  // The scat's modes (the author, 2026-11-27: "the singer can stay in simple duh-bah-duh-bah mode, then visit
  // different modes that slightly favor some consonates, or some vowels, or go into complexity mode, only to
  // surface later back into a simpler mode, each mode can have favorites, and repeating a 'phrase' from earlier
  // is acceptable"). A mode a phrase, a walk from phrase to phrase that begins simple and comes back to it:
  //   simple:   "duh-bah-duh-bah": d and b in turn, the neutral vowel and "ah" (a long note "doo" or "dah");
  //   favour:   the usual scat, with a favourite consonant or a favourite vowel on about half of its plain
  //             syllables, and the scat words that hold the favourite three times as likely;
  //   complex:  the usual scat with the play up: the rare words, the clusters.
  // A phrase about as long as one of the six before it is, one time in seven, sung on that one's syllables.
  // PJ_SINGER_MODES=0: one way throughout, as before. PJ_SINGER_TRACE shows the walk.
  static const bool kModes = knobD("PJ_SINGER_MODES", 1) > 0;
  const bool scatStyle = style == kJazz || style == kBebop || style == kBallad;
  std::vector<char> modeOf(phrase_.size(), 1), favOf(phrase_.size(), 0);
  std::vector<int> repeatOf(phrase_.size(), -1);
  if (kModes && scatStyle) {
    int mode = 0;
    char fav = 0;
    static const char kFavC[] = "bdlwmnSzgt", kFavV[] = "uiaoeE";
    for (size_t k = 0; k < phrase_.size(); ++k) {
      const uint32_t r = draw(salt_, 1, 0, uint32_t(k));
      const int u = int((r >> 4) % 100);
      if (k < 2) mode = 0;
      else if (mode == 0) mode = u < 50 ? 0 : u < 85 ? 1 : 2;
      else if (mode == 1) { const int was = mode; mode = u < 45 ? 1 : u < 75 ? 0 : u < 85 ? 1 : 2; if (was == 1 && u >= 75 && u < 85) fav = 0; }
      else mode = u < 35 ? 2 : u < 80 ? 0 : 1;
      if (mode != 1) fav = 0;
      else if (!fav) fav = (r >> 12) % 2 ? kFavC[(r >> 14) % (sizeof kFavC - 1)] : kFavV[(r >> 14) % (sizeof kFavV - 1)];
      if (style == kBallad && fav && std::strchr("zgtS", fav)) fav = 'l';  // (a ballad: no hard favourites)
      modeOf[k] = char(mode);
      favOf[k] = fav;
      if (k >= 2 && (r >> 20) % 7 == 0)
        for (size_t e = k; e-- > 0 && e + 6 >= k;)
          if (phrase_[e].count >= 3 && std::abs(phrase_[e].count - phrase_[k].count) <= 1 && repeatOf[e] < 0) { repeatOf[k] = int(e); break; }
    }
    if (knobD("PJ_SINGER_TRACE", 0) > 0) {
      std::fprintf(stderr, "singer: the scat's modes, a phrase each (s simple, c complex, a letter: its favourite, . the usual, = an earlier phrase again):");
      for (size_t k = 0; k < phrase_.size(); ++k) std::fprintf(stderr, " %c%s", modeOf[k] == 0 ? 's' : modeOf[k] == 2 ? 'c' : favOf[k] ? favOf[k] : '.', repeatOf[k] >= 0 ? "=" : "");
      std::fprintf(stderr, "\n");
    }
  }
  for (size_t pk = 0; pk < phrase_.size(); ++pk) {
    const Phrase& p = phrase_[pk];
    const int a = p.first, b = p.first + p.count;
    const int mode = modeOf[pk];
    const char fav = favOf[pk];
    if (repeatOf[pk] >= 0) {  // (an earlier phrase's syllables again; what is left over is sung in the mode)
      const Phrase& e = phrase_[repeatOf[pk]];
      for (int q = 0; q < std::min(e.count, p.count); ++q)
        if (!fixed[a + q]) { syl_[a + q] = syl_[e.first + q]; fixed[a + q] = true; }
    }
    auto ioi = [&](int i) { return i + 1 < b ? note_[i + 1].on - note_[i].on : note_[i].off - note_[i].on; };
    auto bound = [&](int i) { return i > a && note_[i].on - note_[i - 1].off < 0.03; };  // legato from the note before
    char lastV = 0;
    int sameV = 0;
    int lastWord = -1;
    int quickAt = 0, quickPat = 0;
    static const double kPlainUnder = knobD("PJ_SINGER_PLAIN_UNDER", 0.2);  // (s: notes shorter than this are sung plainly; 0: none)
    const bool womanSings = kVoices[voice_].woman >= 0.5f;
    for (int i = a; i < b; ++i) {
      if (fixed[i]) { lastV = syl_[i].nucleus; continue; }
      Syllable& y = syl_[i];
      const SungNote& s = note_[i];
      const double d = ioi(i), loud = s.vel / 127.0;
      const double high = hi > lo ? double(s.key - lo) / (hi - lo) : 0.5;
      // (the accompaniment around the note: the other parts' notes a second, over two seconds)
      const double busy = (std::upper_bound(others_.begin(), others_.end(), s.on + 1) -
                           std::lower_bound(others_.begin(), others_.end(), s.on - 1)) / 2.0;
      const uint32_t r = draw(salt_, 2, 0, uint32_t(i));
      const bool first = i == a, last = i == b - 1, leg = bound(i);
      const bool ghost = !first && s.vel < 0.6 * usualVel && d < 0.3;
      const double energy = std::clamp(0.5 * loud + 0.3 * high + 0.2 * std::clamp(double(s.accent), -1.0, 1.0) +
                                       (busy > 8 ? 0.1 : 0.0) + 0.25 * bright_[i], 0.0, 1.0);
      const double mis = std::min(1.0, mischief_[i] + (kModes && scatStyle && mode == 2 ? 0.35 : 0.0));  // (the complex mode: the play up)
      const bool urgent = loud > 0.85 && (busy > 6 || s.accent > 0.5);
      auto vowelBy = [&]() -> char {  // the colour by the note's energy
        // (the scat singers' own: "doo", "dee", "dih", "boo", "bee" on d and b; quick notes go
        // "doo-dee" in swing and "dee-dih" in bebop; "ah" for the open, loud ones)
        if (d < 0.2 && style != kBallad && !womanSings) return (i - a) % 4 == 3 ? 'a' : energy < 0.5 ? ((i - a) % 2 ? 'i' : 'u') : 'i';  // (his: "de-de-de-dah")
        if (d < 0.2 && style != kBallad) return style == kBebop ? ((i - a) % 2 ? 'I' : 'i') : energy < 0.5 ? ((i - a) % 2 ? 'i' : 'u') : ((i - a) % 2 ? 'I' : 'i');
        if (energy < 0.42) return (r >> 3) % 3 == 0 ? 'o' : 'u';
        if (energy < 0.68) return (r >> 3) % 3 == 0 ? 'u' : 'a';
        return d < 0.25 ? 'i' : urgent && d > 0.4 ? 'E' : 'a';
      };
      if (style == kBaroque) {  // la, ti, di: pure a and e
        y.cons[0] = d < 0.22 ? ((i - a) % 2 ? 't' : 'd') : 'l';
        y.nucleus = d < 0.22 ? 'i' : (r % 4 == 0 ? 'e' : 'a');
      } else if (style == kClassical) {  // one pure vowel, begun with an l, a note not bound taking it again
        y.cons[0] = leg ? 0 : 'l';
        y.nucleus = hi - lo > 0 && high > 0.8 ? 'a' : 'a';
        if (energy < 0.35) y.nucleus = 'o';
      } else if (style == kRomantic || style == kOpera) {  // open a, o on liquids and nasals
        y.cons[0] = leg ? 0 : first ? 'l' : "lmln"[r % 4];
        y.nucleus = energy < 0.5 ? 'o' : 'a';
      } else if (style == kFolk) {  // diddle-um
        if (i + 2 < b && d < 0.2 && ioi(i + 1) < 0.2 && !fixed[i + 1]) {
          y.cons[0] = 'd'; y.nucleus = 'i';
          syl_[i + 1].cons[0] = 'd'; syl_[i + 1].nucleus = 'l'; fixed[i + 1] = true;
          if (!fixed[i + 2]) { syl_[i + 2].cons[0] = 0; syl_[i + 2].nucleus = '@'; syl_[i + 2].coda = 'm'; fixed[i + 2] = true; }
        } else {
          y.cons[0] = 'd';
          y.nucleus = d < 0.25 ? 'i' : 'a';
          if (last && d > 0.3) { y.nucleus = '@'; y.coda = 'm'; }
        }
      } else {
        // The shortest notes plainly (the author's ear, 2026-11-26: with every rare word and bright
        // vowel on them they "feel a bit nervous and there is a plenty of them"): the commonest
        // scat, "doo-bah-dah" and its turns, one consonant and one open vowel a note, no stops, no
        // clusters. A run keeps one pattern; the next run, or the phrase sung again, another.
        // A low man's voice in the bass's place sings the plucked bass. The author, 2026-11-27: "when bass
        // profondo sings a reinterpreted '*bass*' instrument -- or when there is another somewhat solistic
        // instrument or singer in the higher register, then they should use dum, dzjum, djum, dsum, dzum, tzum,
        // etc. sounds that relate to up right bass". The stop is the finger leaving the string, a z or an s after
        // it the string's buzz, the "m" the note ringing on with the mouth closed. Plain "dum" most of the time;
        // the buzzing ones on the accents and the beats, when there is time for two or three consonants; a quick
        // note "duh" with no closing; a held one "doom". (PJ_SINGER_BASS_SYL=0: the usual scat.)
        if (bassSyl_) {
          const uint32_t rb = draw(salt_, 3, again_[i], uint32_t(i));
          // (calmer, the author after hearing it: "it doesn't seem as many syllabes as it is sung, and a more calm
          // singing for the bass would be artistically better, perhaps another phrasing for 1/8th notes or whatever
          // the hectic activity is dadam or da-am or a-dam could help". So the quick notes, under 0.7 of a beat, are
          // not a "dum" each: a run of them and the note it lands on are one word, the "m" only on the landing, and
          // by the run's lot "da-dam" (a stop each, 1 in 4), "da-am" (every second note on the vowel alone, 2 in 5)
          // or "a-dam" (the first on the vowel alone, the rest; a repeated pitch keeps its stop). The buzzing
          // onsets only on notes of 0.3 s and more with time before them, and fewer of them.)
          auto quickB = [&](int k) { const double dk = ioi(k); return note_[k].beatLen > 0 ? dk < 0.7 * note_[k].beatLen : dk < 0.22; };
          const bool quick = quickB(i), afterQuick = i > a && quickB(i - 1);
          if (!afterQuick) { quickAt = 0; quickPat = int((rb >> 3) % 20); }
          const bool room = !quick && !afterQuick && d >= 0.3;
          const bool strong = s.accent > 0.3 || s.beat >= 0.75f || first;
          static const char* const kOn[] = {"d", "dz", "dj", "ds", "tz", "dzj"};
          int pick = 0;
          if (room) {
            const int u = int((rb >> 8) % 100);
            // (a strong note: dum 55, dzum 15, djum 10, dsum 5, tzum 10, dzjum 5; another: dum 85, djum 8, dzum 4, dsum 3)
            pick = strong ? (u < 55 ? 0 : u < 70 ? 1 : u < 80 ? 2 : u < 85 ? 3 : u < 95 ? 4 : 5) : (u < 85 ? 0 : u < 93 ? 2 : u < 97 ? 1 : 3);
            if (pick == 5 && d < 0.4) pick = 1;
          }
          y = Syllable();
          for (int q = 0; kOn[pick][q]; ++q) y.cons[q] = kOn[pick][q];
          if (quick || afterQuick) {
            const int pat = quickPat < 5 ? 0 : quickPat < 13 ? 1 : 2;
            const bool bare = pat == 1 ? quickAt % 2 == 1 : pat == 2 ? quickAt % 2 == 0 : false;
            if (bare && !first && s.key != note_[i - 1].key && note_[i].on - note_[i - 1].off < 0.06) y.cons[0] = 0;
            ++quickAt;
          }
          y.nucleus = d > 0.6 ? 'u' : '@';
          y.coda = quick ? 0 : 'm';
          fixed[i] = true;
          lastV = y.nucleus;
          continue;
        }
        if (kModes && mode == 0) {  // (the simple mode: "duh-bah-duh-bah")
          const bool onB = (i - a) % 2 == 1;
          y.cons[0] = onB ? 'b' : 'd';
          y.nucleus = d > 0.45 ? (onB || energy > 0.6 ? 'a' : 'u') : onB ? 'a' : '@';
          lastV = y.nucleus;
          continue;
        }
        if (d < kPlainUnder) {
          static const char* const kRunC[] = {"dbd", "dbd", "ddb", "bdd"};
          static const char* const kRunV[] = {"uaa", "aau", "uaa", "aua"};
          if (!(i > a && ioi(i - 1) < kPlainUnder)) { quickAt = 0; quickPat = int(draw(salt_, 4, again_[i], uint32_t(i)) >> 5) % 4; }
          y.cons[0] = first ? 'd' : kRunC[quickPat][quickAt % 3];
          // (most of them with the mouth left open, the air let out: no closing consonant; three in
          // four after a run's first, the vowel going straight on, with an h where the pitch repeats)
          if (quickAt > 0 && !first && (draw(salt_, 5, 0, uint32_t(i)) >> 6) % 4 != 0) y.cons[0] = s.key == note_[i - 1].key ? 'h' : 0;
          y.nucleus = kRunV[quickPat][quickAt % 3];
          ++quickAt;
          lastV = y.nucleus;
          continue;
        }
        // Jazz. The scat singers' own words first (the lexicon above the function), when one fits.
        {
          double total = 0;
          int pick = -1;
          const uint32_t rr = draw(salt_, 6, again_[i], uint32_t(i));  // (a phrase sung again draws anew)
          std::vector<std::pair<int, double>> cand;
          for (int e = 0; e < kLexN; ++e) {
            const std::vector<Syllable>& w = lexicon()[e];
            const int k = int(w.size()), cls = kLex[e].cls;
            if (i + k > b) continue;
            // (how often: the common words always, the rarer the more the play is up; a ballad keeps to the common, bebop likes the quick clusters)
            double wt = cls == 1 ? 1.0 : cls == 2 ? 0.15 + 0.6 * mis : cls == 3 ? 0.35 * mis : 0.45 * mis * mis + (style == kBebop ? 0.12 : 0.0);
            if (style == kBallad && cls > 2) continue;
            if (style == kBallad) wt *= cls == 1 ? 1.0 : 0.3;
            bool ok = true;
            double col = 0;
            for (int q = 0; q < k && ok; ++q) {
              const Syllable& y2 = w[q];
              const int at = i + q;
              const double dq = ioi(at);
              if (fixed[at]) ok = false;
              const bool sungCons = y2.nucleus == 'l' || y2.nucleus == 'n' || y2.nucleus == 'm';
              const bool stop = y2.coda == 'p' || y2.coda == 't' || y2.coda == 'f';
              if (sungCons && dq > 0.2) ok = false;                      // a "dl", a "dn": a quick note
              if (stop && dq > 0.4) ok = false;                           // a "bop": short
              if (stop && at + 1 < b && bound(at + 1) && q == k - 1 && dq > 0.22) ok = false;  // ... and not bound on
              if (y2.cons[1] && at > a && ioi(at - 1) < 0.13) ok = false; // two consonants need the time
              if (y2.cons[1] == 'w' && !(at > a && note_[at].key > note_[at - 1].key)) ok = false;  // "dwee", "bwee": up into it
              if (!y2.cons[0] && y2.nucleus == 'u' && y2.coda == 'p' && !(at > a && note_[at].key > note_[at - 1].key)) ok = false;  // "oop"
              if (y2.nucleus == 'W' && !(at + 1 >= b || note_[at + 1].key < note_[at].key || dq > 0.4)) ok = false;  // "dow": falling, or held
              if (!y2.cons[0] && q == 0 && !bound(at) && at != a) ok = false;  // no consonant: bound to the note before
              if (y2.cons[0] == 'l' || y2.cons[0] == 'j' || y2.cons[0] == 'w') { if (!bound(at) && dq < 0.25) ok = false; }  // "lah", "yah", "wah": unhurried
              if (k >= 3 && q + 1 < k && dq > 0.3) ok = false;            // the long words run
              const char v = y2.nucleus;
              const double vb = v == 'i' || v == 'I' || v == 'e' ? 0.85 : v == 'a' || v == 'E' || v == 'Y' ? 0.6 : v == 'u' || v == 'o' || v == 'W' ? 0.25 : 0.4;
              const double hq = hi > lo ? double(note_[at].key - lo) / (hi - lo) : 0.5;
              col += std::fabs(std::clamp(0.5 * note_[at].vel / 127.0 + 0.3 * hq + 0.2 + 0.25 * bright_[at], 0.0, 1.0) - vb);
            }
            if (!ok) continue;
            wt *= std::max(0.1, 1 - 1.3 * col / k) * (e == lastWord ? 0.25 : 1.0) * (k > 1 ? 1.6 : 1.0);
            if (kLex[e].who != 'B') wt *= (kLex[e].who == 'E') == womanSings ? 2.0 : 0.2;
            if (fav) {  // (the mode's favourite: the words that hold it)
              bool has = false;
              for (const Syllable& y2 : w) has = has || y2.cons[0] == fav || y2.cons[1] == fav || y2.nucleus == fav;
              wt *= has ? 3.0 : 0.6;
            }
            cand.push_back({e, wt});
            total += wt;
          }
          // (a word is taken three times in four when any fits; else the figures and the rules below)
          if (total > 0 && (rr >> 3) % 4 != 0) {
            double u = total * ((rr >> 8) % 4096) / 4096.0;
            for (const auto& cnd : cand) {
              u -= cnd.second;
              if (u <= 0) { pick = cnd.first; break; }
            }
            if (pick < 0) pick = cand.back().first;
          }
          if (pick >= 0) {
            const std::vector<Syllable>& w = lexicon()[pick];
            for (size_t q = 0; q < w.size(); ++q) { syl_[i + q] = w[q]; fixed[i + q] = true; }
            if (first && !syl_[i].cons[0]) syl_[i].cons[0] = 'd';
            lastWord = pick;
            lastV = syl_[i].nucleus;
            continue;
          }
        }
        // The figures the line itself asks for.
        // "doo-dl-ah": a quick note between two longer ones is the tongue's flick.
        if (!first && !last && d < 0.16 && ioi(i - 1) > 1.6 * d && ioi(i + 1) > 1.6 * d && !fixed[i + 1] && syl_[i - 1].nucleus != 'l' &&
            syl_[i - 1].nucleus != 'n') {
          y.cons[0] = 'd'; y.nucleus = 'l';
          syl_[i + 1].cons[0] = 0; syl_[i + 1].nucleus = lastV == 'a' ? 'u' : 'a'; fixed[i + 1] = true;
          lastV = 'l';
          continue;
        }
        if (ghost) {  // a ghost note: swallowed, a nasal
          y.cons[0] = 'd'; y.nucleus = (r >> 9) % 3 == 0 ? 'm' : 'n';  // ("dn", sometimes "dm")
          lastV = 'n';
          continue;
        }
        // Playing (the mischief up): "bibby bibby doo dap", b, p and d taking turns over a run of
        // four or more quick notes; "zoyt" on a short accented note before a rest.
        if (womanSings && mis > 0.45 && d < 0.2 && i + 3 < b && ioi(i + 1) < 0.2 && ioi(i + 2) < 0.2 && !fixed[i + 1] && !fixed[i + 2] && !fixed[i + 3]) {
          static const char kC[] = "bbbbdd", kV[] = "IiIiua";
          int q = 0;
          for (; q < 6 && i + q < b && (q < 4 || ioi(i + q) < 0.25) && !fixed[i + q]; ++q) {
            syl_[i + q].cons[0] = kC[q]; syl_[i + q].nucleus = kV[q];
            fixed[i + q] = true;
          }
          if (q == 6 && i + 6 < b ? note_[i + 6].on - note_[i + 5].off > 0.1 : q == 6) syl_[i + 5].coda = 'p';
          lastV = syl_[i].nucleus;
          continue;
        }
        if (womanSings && mis > 0.6 && d < 0.3 && (s.accent > 0.2 || loud > 0.7) && i + 1 < b && note_[i + 1].on - s.off > 0.15 && (r >> 11) % 3 == 0) {
          y.cons[0] = 'z'; y.nucleus = 'Y'; y.coda = 't';
          lastV = 'o';
          continue;
        }
        // The consonant: the articulation.
        const bool fastLine = d < 0.2 || (i > a && ioi(i - 1) < 0.2);
        if (first) y.cons[0] = urgent ? 'b' : 'd';
        else if (style == kBallad && leg) y.cons[0] = (r % 3) ? 0 : "lwj"[(r >> 4) % 3];  // a ballad: mostly the vowels
        else if (leg && !fastLine) y.cons[0] = "lwj"[(r >> 4) % 3];  // bound and unhurried: liquids and glides
        else if (urgent) y.cons[0] = "bkg"[(r >> 5) % 3];
        else if (fastLine) y.cons[0] = style == kBebop ? (s.accent > 0.3 ? "tp"[r % 2] : (i - a) % 4 == 3 ? "blr"[(r >> 8) % 3] : 'd') : ((i - a) % 2 ? 'b' : 'd');
        else if (mis > 0.5 && loud > 0.7 && d > 0.4 && (r >> 12) % 4 == 0) y.cons[0] = 'S';  // ("shah": a horn's breath)
        else if (s.accent > 0.3 || loud > 0.8) y.cons[0] = 'b';
        else y.cons[0] = busy < 2 && energy < 0.45 ? "dlm"[(r >> 6) % 3] : 'd';  // (a thin accompaniment, softly: softer consonants)
        // The vowel: the colour.
        char v = vowelBy();
        if (style == kBebop && d < 0.25 && v == 'u') v = (r >> 7) % 2 ? 'i' : 'a';  // bebop: bright vowels
        if (style == kBallad && v == 'i') v = 'a';
        // "doo-wee": up a fourth or more, bound.
        if (!first && s.key - note_[i - 1].key >= 5 && (leg || y.cons[0] == 'w') && d > 0.15) { y.cons[0] = 'w'; v = 'i'; }
        // "doo-bah": a long note answered by a stronger one.
        else if (!first && lastV == 'u' && d > 0.25 && (s.vel > note_[i - 1].vel + 6 || s.key > note_[i - 1].key) && y.cons[0] == 'd') {
          y.cons[0] = 'b'; v = 'a';
        }
        // "dah-ba": a short note after a long one, thrown away.
        else if (!first && d < 0.22 && ioi(i - 1) > 1.8 * d && lastV == 'a') { y.cons[0] = 'b'; v = '@'; }
        // "bop", "dat": an accented short note before a rest, closed by a stop (jazz, bebop).
        if ((style == kJazz || style == kBebop) && d < 0.3 && (s.accent > 0.3 || s.beat >= 0.75f || loud > 0.75) && i + 1 < b &&
            note_[i + 1].on - s.off > 0.12 && (y.cons[0] == 'b' || y.cons[0] == 'd')) {
          y.coda = y.cons[0] == 'b' ? 'p' : 't';
          v = y.cons[0] == 'b' ? 'o' : 'a';
        }
        // (not one colour on and on: after three notes of it, the next)
        if (v == lastV && ++sameV >= 3) { v = v == 'a' ? 'u' : v == 'u' ? 'a' : v == 'i' ? 'a' : 'u'; }
        if (v != lastV) sameV = 0;
        y.nucleus = v;
      }
      lastV = y.nucleus;
    }
    // (the mode's favourite on about half of the phrase's plain syllables: a consonant where one stands that the
    // note has the time for, a vowel where a plain vowel stands)
    if (fav)
      for (int i = a; i < b; ++i) {
        Syllable& y = syl_[i];
        if (fixed[i] || y.coda || y.cons[1] || (draw(salt_, 7, 0, uint32_t(i)) >> 7) % 2) continue;
        const double d = ioi(i);
        if (std::strchr("uiaoeE", fav)) {
          if (std::strchr("aui@o", y.nucleus) && !(fav == 'E' && d < 0.3)) y.nucleus = fav;
        } else if (y.cons[0] && std::strchr("db", y.cons[0])) {
          const bool slow = std::strchr("lwjSz", fav) != nullptr;  // (liquids, glides and hisses: unhurried)
          if (!slow || d >= 0.25) y.cons[0] = fav;
        }
      }
  }
  // (a harmony singer: the lead's syllable on every note begun with the lead's: one word, two parts)
  if (lead_) {
    const std::vector<int> w = withLead();
    for (int i = 0; i < n; ++i)
      if (w[size_t(i)] >= 0 && size_t(w[size_t(i)]) < lead_->syl_.size()) syl_[i] = lead_->syl_[size_t(w[size_t(i)])];
  }
  setLyrics();
  // No breath inside a word (SingerDesign.md 6.6, "where it may not"): a phrase that would begin in the middle of
  // a word, with no rest before it worth the name (under 0.35 s), is sung on with the one before. Found
  // 2026-12-08 with the words on the screen: Après un rêve broke "ter-re" and "lumiè-re" after their long
  // syllable (a phrase end by the notes alone), and with the lungs the singer breathed there. PJ_SINGER_WORD_WHOLE=0: not.
  {
    static const bool kWhole = knobD("PJ_SINGER_WORD_WHOLE", 1) > 0;
    // (nor between a word that leans on the next and that next one: an article and its noun, a preposition, a
    // pronoun before its verb, "and" (SingerDesign.md 6.6; the owner, 2026-12-08: "'la terre' should be continued
    // phrasing without a break between"). The word before, whole, without its punctuation; one with a comma or
    // a stop after it does not lean.)
    auto leansOn = [&](size_t u) {  // (the note u begins a word: does the word before it lean on it?)
      std::string w;
      size_t i = u;
      while (i > 0) {
        --i;
        if (syllOf_[i] < 0 || !newSyl_[i]) continue;  // (a melisma's further note)
        w = note_[i].lyric + w;
        if (lyr_[size_t(syllOf_[i])].wordStart) break;
      }
      if (w.empty()) return false;
      const char last = w.back();
      if (last == ',' || last == ';' || last == ':' || last == '.' || last == '!' || last == '?') return false;
      std::string plain;
      for (char c : w)
        if (c != '-' && c != '_' && c != ' ') plain += char(std::tolower(static_cast<unsigned char>(c)));
      static const char* const kLean[] = {
          // French
          "le", "la", "les", "l'", "un", "une", "des", "du", "de", "d'", "à", "au", "aux", "et", "ou", "en", "dans", "pour", "par", "sur", "sous", "vers", "avec", "sans", "chez",
          "ma", "mon", "mes", "ta", "ton", "tes", "sa", "son", "ses", "ce", "cet", "cette", "ces", "je", "j'", "tu", "il", "elle", "on", "nous", "vous", "ils", "elles", "me", "m'",
          "te", "t'", "se", "s'", "ne", "n'", "que", "qu'", "qui", "ô", "notre", "votre", "leur", "leurs", "comme", "si",
          // German
          "der", "die", "das", "den", "dem", "des", "ein", "eine", "einen", "einem", "einer", "eines", "und", "oder", "in", "im", "an", "am", "auf", "für", "mit", "von", "vom",
          "zu", "zum", "zur", "bei", "aus", "nach", "durch", "um", "ich", "du", "er", "sie", "es", "wir", "ihr", "mein", "meine", "dein", "deine", "sein", "seine", "kein", "keine",
          // English
          "the", "a", "an", "and", "or", "of", "to", "at", "for", "with", "from", "by", "my", "your", "his", "her", "its", "our", "their", "i", "you", "he", "she", "we", "they",
          // Italian, Latin
          "il", "lo", "i", "gli", "uno", "una", "di", "da", "con", "su", "per", "tra", "fra", "e", "o", "mi", "ti", "si", "ci", "vi", "che", "del", "della", "nel", "nella", "al", "alla", "et", "ad", "ex", "cum",
          // Spanish
          "el", "los", "las", "unos", "unas", "y", "u", "ni", "a", "en", "sin", "por", "para", "desde", "hasta", "hacia", "sobre", "entre", "tras", "tu", "tus", "mis", "sus",
          "nos", "os", "le", "les", "yo", "tú", "él", "ella", "ellos", "ellas", "nuestro", "nuestra", "pero", "como", "cuando", "donde", "porque", "aunque", "pues", "muy", "tan",
          // Portuguese
          "os", "as", "um", "uma", "uns", "umas", "do", "dos", "das", "no", "na", "nas", "num", "numa", "ao", "aos", "às", "em", "com", "sem", "pra", "pro", "pelo", "pela",
          "pelos", "pelas", "até", "meu", "minha", "meus", "minhas", "teu", "tua", "seu", "sua", "seus", "suas", "nosso", "nossa", "eu", "ele", "ela", "eles", "elas", "nós",
          "você", "lhe", "lhes", "mas", "nem", "quando", "onde", "se", "tão"};
      for (const char* f : kLean)
        if (plain == f) return true;
      return false;
    };
    for (size_t k = 1; kWhole && k < phrase_.size();) {
      const size_t first = size_t(phrase_[k].first);
      // (by the text's own word beginnings: wordStart_ is set at every phrase's beginning)
      const bool inWord = !lyr_.empty() && first < syllOf_.size() && syllOf_[first] >= 0 && newSyl_[first] && !lyr_[size_t(syllOf_[first])].wordStart;
      const bool leant = !inWord && !lyr_.empty() && first < syllOf_.size() && syllOf_[first] >= 0 && newSyl_[first] && leansOn(first);
      if ((inWord || leant) && note_[first].on - note_[first - 1].off < 0.35) {
        phrase_[k - 1].count += phrase_[k].count;
        phrase_.erase(phrase_.begin() + long(k));
      } else {
        ++k;
      }
    }
    // (a phrase grown past PJ_SINGER_PHRASE_MOST, 11 s, by that, or sung to words at all: a breath where the text
    // and the notes allow one best, at a word's beginning: after a comma or another stop in the text (2), after
    // a long note (up to 1 for 1.5 s), after a rest however short (1), near the phrase's middle (-1.5 at its
    // ends); 2 s at least on either side. Until none is longer or no place is left.)
    static const double kMost = knobD("PJ_SINGER_PHRASE_MOST", 11);
    for (size_t k = 0; kWhole && !lyr_.empty() && k < phrase_.size();) {
      const int a = phrase_[k].first, b = a + phrase_[k].count;
      const double t0 = note_[size_t(a)].on, t1 = note_[size_t(b - 1)].off;
      int best = -1;
      double bestScore = -1e9;
      for (int i = a + 1; t1 - t0 > kMost && i < b; ++i) {
        const size_t u = size_t(i);
        const bool wordBegins = syllOf_[u] < 0 ? !lyricHasLetters(note_[u].lyric) && false : newSyl_[u] && lyr_[size_t(syllOf_[u])].wordStart;
        if (!wordBegins || note_[u].on - t0 < 2 || t1 - note_[u].on < 2 || leansOn(u)) continue;
        if (note_[u].on - note_[u - 1].off < 0.02 && note_[u - 1].off - note_[u - 1].on < 0.3) continue;  // (no time for a breath there)
        const std::string& before = note_[u - 1].lyric;
        const char last = before.empty() ? ' ' : before.back();
        const bool stop = last == ',' || last == ';' || last == ':' || last == '.' || last == '!' || last == '?';
        const double score = 2.0 * stop + std::min(1.0, (note_[u - 1].off - note_[u - 1].on) / 1.5) + (note_[u].on - note_[u - 1].off > 0.05 ? 1.0 : 0.0) -
                             1.5 * std::fabs(note_[u].on - 0.5 * (t0 + t1)) / (0.5 * (t1 - t0));
        if (score > bestScore) bestScore = score, best = i;
      }
      if (best < 0) { ++k; continue; }
      Phrase rest = phrase_[k];
      rest.first = best, rest.count = b - best;
      phrase_[k].count = best - a;
      phrase_.insert(phrase_.begin() + long(k) + 1, rest);
    }
    // The rehearsal's check of the air (SingerDesign.md 6.7: "the air never runs out ... revise the plan, never the
    // equation: a breath earlier"): the air plan run on the phrases as they stand; a phrase that would end with the
    // lungs under PJ_SINGER_AIR_LOW, 0.15 of them, takes a breath inside it at the best place the text allows (as
    // above; 1.2 s at least on either side, a note of 0.3 s or a rest before it to take the time from), and the
    // plan is checked again, up to 6 breaths added. None where the text allows none. 0: no check.
    static const double kLow = knobD("PJ_SINGER_AIR_LOW", 0.15);
    for (int round = 0; kWhole && kLow > 0 && !lyr_.empty() && round < 6; ++round) {
      std::vector<double> ends;
      planAir(&ends);
      bool added = false;
      for (size_t k = 0; k < phrase_.size() && k < ends.size() && !added; ++k) {
        if (ends[k] >= kLow) continue;
        const int a = phrase_[k].first, b = a + phrase_[k].count;
        const double t0 = note_[size_t(a)].on, t1 = note_[size_t(b - 1)].off;
        int best = -1;
        double bestScore = -1e9;
        for (int i = a + 1; i < b; ++i) {
          const size_t u = size_t(i);
          const bool wordBegins = syllOf_[u] >= 0 && newSyl_[u] && lyr_[size_t(syllOf_[u])].wordStart;
          if (!wordBegins || note_[u].on - t0 < 1.2 || t1 - note_[u].on < 1.2 || leansOn(u)) continue;
          if (note_[u].on - note_[u - 1].off < 0.02 && note_[u - 1].off - note_[u - 1].on < 0.3) continue;
          const std::string& before = note_[u - 1].lyric;
          const char last = before.empty() ? ' ' : before.back();
          const bool stop = last == ',' || last == ';' || last == ':' || last == '.' || last == '!' || last == '?';
          // (after a word's final t, k, p or d, the plosive breath's place (6.6: after the punctuation, before a catch
          // after another consonant): PJ_SINGER_AIR_PLOSIVE_PLACE, 0.8, more)
          static const double kPlosivePlace = knobD("PJ_SINGER_AIR_PLOSIVE_PLACE", 0.8);
          bool plosiveEnd = false;
          if (syllOf_[u - 1] >= 0 && lastOfSyl_[u - 1] && !lyr_[size_t(syllOf_[u - 1])].coda.empty()) {
            const Ph c = lyr_[size_t(syllOf_[u - 1])].coda.back();
            plosiveEnd = c == Ph::T || c == Ph::K || c == Ph::P || c == Ph::D;
          }
          const double score = 2.0 * stop + kPlosivePlace * plosiveEnd + std::min(1.0, (note_[u - 1].off - note_[u - 1].on) / 1.5) + (note_[u].on - note_[u - 1].off > 0.05 ? 1.0 : 0.0) -
                               1.5 * std::fabs(note_[u].on - 0.5 * (t0 + t1)) / (0.5 * (t1 - t0));
          if (score > bestScore) bestScore = score, best = i;
        }
        static const bool kLog = std::getenv("PJ_SINGER_AIR_LOG") != nullptr;
        if (best < 0) {
          if (kLog && round == 0) std::fprintf(stderr, "singer air rehearsal: phrase at %.2f s would end with the lungs at %.2f: no place for a breath in it\n", t0, ends[k]);
          continue;
        }
        if (kLog) std::fprintf(stderr, "singer air rehearsal: phrase at %.2f s would end with the lungs at %.2f: a breath before \"%s\" at %.2f s\n", t0, ends[k], note_[size_t(best)].lyric.c_str(), note_[size_t(best)].on);
        Phrase rest = phrase_[k];
        rest.first = best, rest.count = b - best;
        phrase_[k].count = best - a;
        phrase_.insert(phrase_.begin() + long(k) + 1, rest);
        added = true;
      }
      if (!added) break;
    }
  }
  weigh(style);
  // (Mandarin words: the Chinese manner, the tones' inflections and the ornaments, src/sing_zh.h)
  zh_ = mandarinManner(!lyr_.empty() && lang_ == LyricLang::kMandarin, note_, lyr_, syllOf_, newSyl_, salt_,
                       std::getenv("PJ_SINGER_STYLE") && (style == kClassical || style == kRomantic || style == kOpera));
  // (a piece in a maqam, or Arabic words: the tarab manner, its ornaments in the maqam's steps, slides and qafla, src/sing_tarab.h)
  tarab_ = noLevel_ || hindustaniPiece().on /* (a raga's piece is tuned as a maqam's is, and is not one: src/sing_hindustani.h) */ ? nullptr : tarabPlan(&note_, lyr_.empty() ? std::vector<char>() : newSyl_, !lyr_.empty() && lyricArabic(lang_), salt_);
}


// The words (src/lyrics.h): the part's lyric syllables in order, each note's own or, under a melisma, the one before
// it; the scat's syllables on those notes give way to them (the singer's code kept for what reads it: the vowel's
// nearest scat vowel, a consonant when the syllable begins with one).
void JazzSinger::setLyrics() {
  const int n = int(note_.size());
  lyr_.clear();
  syllOf_.assign(n, -1);
  newSyl_.assign(n, 0);
  lastOfSyl_.assign(n, 1);
  std::vector<std::string> texts;
  std::vector<int> at;
  for (int i = 0; i < n; ++i)
    if (lyricHasLetters(note_[i].lyric)) { texts.push_back(note_[i].lyric); at.push_back(i); }
  if (texts.empty()) return;
  setRussianScoreHint("", about_);  // (Church Slavonic by the piece's title and names too: src/lyrics_russian.h)
  lang_ = guessLyricLanguage(texts);
  if (std::string why; knob("PJ_SINGER_YODEL", -1) != 0 && yodelSyllables(texts, &why)) lang_ = LyricLang::kGerman;  // (a yodel's syllables are read the German way: src/sing_registers.h)
  if (const char* e = std::getenv("PJ_SINGER_LANG")) {
    const std::string l = e;
    lang_ = l == "en" ? LyricLang::kEnglish : l == "it" ? LyricLang::kItalian : l == "la" ? LyricLang::kLatin : l == "fr" ? LyricLang::kFrench : l == "de" ? LyricLang::kGerman : lang_;
    lyricIberianByCode(l, texts, &lang_);  // (es, es-es, es-419, pt, pt-br, pt-pt: src/lyrics_iberian.h)
    if (l == "hi") lang_ = LyricLang::kHindi;  // (Hindi, Braj, sargam: src/lyrics_hindi.h)
    lyricRussianByCode(l, &lang_);  // (ru, cu: src/lyrics_russian.h)
    lyricArabicByCode(l, texts, &lang_);  // (ar, ar-eg, ar-fus, ar-lev: src/lyrics_arabic.h)
    westAfricanByCode(l, &lang_);  // (bm, yo, wo: src/lyrics_westafrican.h)
    if (mandarinCode(l)) lang_ = LyricLang::kMandarin;  // (zh, cmn: src/lyrics_zh.h)
    if (l == "ja" || l == "jp") lang_ = LyricLang::kJapanese;  // (src/lyrics_ja.h)
    lyricFinnicByCode(l, &lang_);  // (fi, et: src/lyrics_finnic.h)
    lyricBantuByCode(l, &lang_);  // (zu, xh, st, sw: src/lyrics_bantu.h)
  }
  if (manner_.on() && manner_.lang >= 0 && !std::getenv("PJ_SINGER_LANG")) lang_ = LyricLang(manner_.lang);  // (a choir in an African manner sings one language: src/sing_african.h)
  if (forceLang_ >= 0) lang_ = LyricLang(forceLang_);
  if (lang_ == LyricLang::kLatin && forceLang_ < 0) sayLatinDiction();  // (the Italian or the German way: src/lyrics.h)
  japan_ = forceLang_ >= 0 || noLevel_ ? nullptr : japanMannerFor(lang_ == LyricLang::kJapanese, note_, others_, about_);  // (min'yÅ, enka: src/sing_japan.h)
  russian_ = nullptr;
  if (lyricRussian(lang_)) {  // (Russian, Church Slavonic, src/lyrics_russian.h: a word's stress that the list does not know, by the music)
    std::vector<float> w;
    for (size_t k = 0; k < at.size(); ++k) w.push_back(russianMusicWeight(note_[at[k]].beat, (k + 1 < at.size() ? note_[at[k + 1]].on : note_[at[k]].off) - note_[at[k]].on, note_[at[k]].beatLen));
    setRussianMusic(w);
    if (std::getenv("PJ_SINGER_LYR_LOG")) std::fprintf(stderr, "singer lyric language: %s (%s)\n", lyricLanguageName(lang_), russianWhy(texts, lang_).c_str());
  }
  if (forceLang_ < 0 && !noLevel_) russian_ = russianMannerFor(lang_, true, ensemble_, kVoices[voice_].name, salt_);  // (the Orthodox choir's manner, the romance's: src/sing_russian.h)
  if (russian_) russianSwells(*russian_, &note_);
  lyr_ = lyricSyllables(texts, lang_);
  for (size_t k = 0; k < at.size(); ++k) { syllOf_[at[k]] = int(k); newSyl_[at[k]] = 1; }
  if (std::getenv("PJ_SINGER_LYR_LOG") && lyricWestAfrican(lang_))  // (Bambara, Yoruba, Wolof: why)
    std::fprintf(stderr, "singer lyric language: %s (%s)\n", lyricLanguageName(lang_), westAfricanWhy(texts, lang_).c_str());
  if (std::getenv("PJ_SINGER_LYR_LOG") && lyricArabic(lang_))  // (Arabic: which dialect, and why)
    std::fprintf(stderr, "singer lyric language: %s (%s)\n", lyricLanguageName(lang_), arabicWhy(texts, lang_).c_str());
  if (std::getenv("PJ_SINGER_LYR_LOG") && lyricIberian(lang_))  // (Spanish, Portuguese: which variety, and why)
    std::fprintf(stderr, "singer lyric language: %s (%s)\n", lyricLanguageName(lang_), lyricLanguageWhy(texts, lang_).c_str());
  if (std::getenv("PJ_SINGER_LYR_LOG"))  // (each note's text and what is sung on it: the sounds' numbers, onset | nucleus | coda)
    for (size_t k = 0; k < at.size(); ++k) {
      const LyricSyl& l = lyr_[k];
      std::string t;
      for (Ph c : l.onset) t += std::to_string(int(c)) + " ";
      for (Ph c : l.lead) t += "(" + std::to_string(int(c)) + ") ";  // (a sinalefa's short first vowel)
      t += "| ";
      for (Ph c : l.nucleus) t += std::to_string(int(c)) + " ";
      t += "| ";
      for (Ph c : l.coda) t += std::to_string(int(c)) + " ";
      std::fprintf(stderr, "singer lyric: note %d at %.2f s key %d \"%s\": %s%s\n", at[k], note_[size_t(at[k])].on, note_[size_t(at[k])].key, note_[size_t(at[k])].lyric.c_str(), t.c_str(), l.wordStart ? " (word)" : "");
    }
  for (int i = 1; i < n; ++i)
    if (!newSyl_[i] && syllOf_[i - 1] >= 0) syllOf_[i] = syllOf_[i - 1];
  for (int i = 0; i + 1 < n; ++i) lastOfSyl_[i] = newSyl_[i + 1] || syllOf_[i + 1] != syllOf_[i];
  auto code = [](Ph c) {
    return c == Ph::L ? 'l' : c == Ph::W ? 'w' : c == Ph::J ? 'j' : c == Ph::M ? 'm' : c == Ph::N ? 'n' : 'd';
  };
  for (int i = 0; i < n; ++i) {
    Syllable y;
    if (syllOf_[i] >= 0) {
      const LyricSyl& l = lyr_[size_t(syllOf_[i])];
      if (newSyl_[i] && !l.onset.empty()) {
        y.cons[0] = code(l.onset[0]);
        if (l.onset.size() > 1) y.cons[1] = code(l.onset[1]);
      }
      y.nucleus = lyricVowelCode(newSyl_[i] ? l.nucleus.front() : l.nucleus.back());
      if (l.nucleus.front() == Ph::Schwa && newSyl_[i]) y.nucleus = '@';
    } else {
      y.nucleus = 'a';  // (a note before the first word: on an open vowel)
    }
    syl_[i] = y;
  }
}

// (no added inflection within 150 ms of the file's own bend: 20 cents or more of the wheel there; PJ_SINGER_PERFORMED=0: never)
bool JazzSinger::bentNear(double t) const {
  static const bool kOn = knobD("PJ_SINGER_PERFORMED", 1) > 0;
  static constexpr float kBentUnit = 20.0f;
  if (!kOn || bend_.empty()) return false;
  auto it = std::lower_bound(bend_.begin(), bend_.end(), t - 0.15, [](const std::pair<double, float>& e, double x) { return e.first < x; });
  if (it != bend_.begin() && std::fabs(std::prev(it)->second) >= kBentUnit) return true;  // (the wheel held off its middle from before)
  for (; it != bend_.end() && it->first <= t + 0.15; ++it)
    if (std::fabs(it->second) >= kBentUnit) return true;
  return false;
}

float JazzSinger::bendAt(double t) const {
  auto it = std::upper_bound(bend_.begin(), bend_.end(), t, [](double x, const std::pair<double, float>& e) { return x < e.first; });
  return it == bend_.begin() ? 0.0f : std::prev(it)->second;
}

std::vector<int> JazzSinger::withLead() const {
  std::vector<int> w(note_.size(), -1);
  if (!lead_) return w;
  const std::vector<SungNote>& ln = lead_->note_;
  size_t j = 0;
  for (size_t i = 0; i < note_.size(); ++i) {
    while (j < ln.size() && ln[j].on < note_[i].on - 0.02) ++j;
    if (j < ln.size() && std::fabs(ln[j].on - note_[i].on) < 0.02) w[i] = int(j);
  }
  return w;
}

// The syllables into words, and each word's weighted syllable (src/jazzsinger.h).
void JazzSinger::weigh(Style style) {
  const int n = int(note_.size());
  weight_.assign(n, 0.0f);
  wordStart_.assign(n, 0);
  const bool latin = style == kBaroque || style == kClassical || style == kRomantic || style == kOpera;
  std::vector<double> lens;
  for (const SungNote& s : note_) lens.push_back(s.off - s.on);
  std::sort(lens.begin(), lens.end());
  const double usual = lens.empty() ? 0.3 : lens[lens.size() / 2];
  auto reduced = [&](int i) { const char v = syl_[i].nucleus; return v == '@' || v == 'l' || v == 'n' || v == 'm'; };
  // (words sung: their own words and stresses. The stressed syllable of a word carries its weight, the more on a
  // strong beat; a function word's light; the rest plain, or none on the neutral vowel; a melisma's later notes
  // no new push)
  if (!lyr_.empty())
    for (int i = 0; i < n; ++i) {
      const double beat = note_[i].beat < 0 ? 0.5 : note_[i].beat;
      if (syllOf_[i] < 0) { weight_[i] = 0.25f; wordStart_[i] = 1; continue; }
      const LyricSyl& l = lyr_[size_t(syllOf_[i])];
      wordStart_[i] = newSyl_[i] && l.wordStart;
      if (!newSyl_[i]) weight_[i] = 0.15f;
      else if (l.stressed) weight_[i] = float(0.7 + 0.3 * beat);
      else if (l.light) weight_[i] = 0.15f;
      else if (l.nucleus.front() == Ph::Schwa) weight_[i] = 0;
      else weight_[i] = note_[i].beat >= 1 ? 0.5f : 0.25f;
    }
  finnicWeights(finnic_, &weight_);  // (the runo song: the accents by the line's feet, src/sing_finnic.h)
  for (const Phrase& p : phrase_) {
    if (!lyr_.empty()) break;
    const int a = p.first, b = p.first + p.count;
    // Words: a new one after a rest, at a stop consonant on a beat, and after three syllables; a
    // reduced syllable, or one bound to the note before by a liquid, a glide or no consonant,
    // belongs to the word before it.
    int inWord = 0;
    for (int i = a; i < b; ++i) {
      const char c = syl_[i].cons[0];
      const bool stop = c == 'd' || c == 'b' || c == 't' || c == 'p' || c == 'k' || c == 'g';
      const bool rest = i > a && note_[i].on - note_[i - 1].off > 0.06;
      const bool onBeat = note_[i].beat < 0 ? (i - a) % 2 == 0 : note_[i].beat >= 0.5f;
      const bool fresh = i == a || rest || inWord >= (style == kFolk ? 4 : 3) || (!reduced(i) && stop && onBeat && inWord >= 1);
      if (fresh) { wordStart_[i] = 1; inWord = 0; }
      ++inWord;
    }
    for (int w0 = a; w0 < b;) {
      int w1 = w0 + 1;
      while (w1 < b && !wordStart_[w1]) ++w1;
      const int len = w1 - w0;
      int stress = w0;
      if (len == 1) {
        stress = reduced(w0) ? -1 : w0;
      } else if (latin) {
        // (two syllables: the first; more: the one before the last if long (its note at least the
        // part's usual length, and no shorter than the one before it), else the one before that)
        if (len >= 3) {
          const int pen = w1 - 2;
          const double lp = note_[pen].off - note_[pen].on, la = note_[pen - 1].off - note_[pen - 1].on;
          stress = lp >= usual && lp >= la ? pen : pen - 1;
        }
      } else {
        // (as speech: a full-vowel syllable, the one on the strongest beat; then the melody's peak,
        // then the longer; never the last of the word if another can carry it)
        double best = -1e9;
        stress = -1;
        for (int i = w0; i < w1; ++i) {
          if (reduced(i)) continue;
          double beat = note_[i].beat < 0 ? ((i - w0) % 2 == 0 ? 0.5 : 0.2) : note_[i].beat;
          if (flip_[i]) beat = 1.2 - beat;  // (the phrase again: its accents off the beat this time)
          const bool peak = (i == w0 || note_[i].key > note_[i - 1].key) && (i + 1 >= w1 || note_[i].key >= note_[i + 1].key);
          const double sc = 4 * beat + (peak ? 1.0 : 0.0) + std::min(1.0, (note_[i].off - note_[i].on) / (2 * usual)) + 0.8 * note_[i].accent -
                            (i == w1 - 1 ? 1.5 : 0.0);
          if (sc > best) { best = sc; stress = i; }
        }
      }
      for (int i = w0; i < w1; ++i) {
        const double beat = note_[i].beat < 0 ? 0.5 : note_[i].beat;
        float w;
        if (i == stress) w = float(0.7 + 0.3 * beat);            // the word's weight, the more on a strong beat
        else if (reduced(i)) w = 0;                               // light and reduced
        else if (i == w1 - 1 && len > 1) w = 0;                   // a word's last syllable: no new push
        else w = note_[i].beat >= 1 ? 0.6f : 0.25f;               // (the bar's first beat carries some weight anyway)
        weight_[i] = w;
      }
      // (a phrase's last syllable above all, unless it is all there is of its word)
      if (w1 == b && len > 1 && b - 1 != stress) weight_[b - 1] = 0;
      w0 = w1;
    }
  }
  // (the shortest notes carry no stress of their own: no scoop, no pulse, no pressed folds on a
  // note that is over in a fifth of a second; off the bar's first beat they are plain)
  for (int i = 0; i < n; ++i)
    if (note_[i].off - note_[i].on < 0.2 && note_[i].beat < 1 && weight_[i] > 0.5f) weight_[i] = 0.5f;
  // The ends (the author, 2026-11-26): the last syllable of a phrase inside the piece is sung on a
  // little less breath than a plain one (0.3 against 0.4), whatever its word gave it; the piece's
  // very last note has a little emphasis.
  for (size_t k = 0; k < phrase_.size(); ++k) {
    const int last = phrase_[k].first + phrase_[k].count - 1;
    if (k + 1 == phrase_.size()) weight_[last] = std::max(weight_[last], 0.75f);
    else weight_[last] = 0.3f;
  }
  // Swing lays its heavy syllables a little behind the beat (the rolling feel of the New Orleans
  // singers): a weighted syllable of a jazz line PJ_SINGER_LAYBACK_MS (18) late, where its note
  // has the room.
  // (the amount is the style's, singer/styles/*.style layback_ms: jazz 18, the others none, and only where the
  // style's licence opens the time to expected variation; PJ_SINGER_LAYBACK_MS: that for the styles that have one)
  static const double kLaybackKnob = knobD("PJ_SINGER_LAYBACK_MS", -1);
  const SingerStyleRow& row = kSingerStyles[style >= 0 && style < kAuto ? style : kJazz];
  // (+ the delivery's lag, singer/deliveries.table: a laid-back singer further behind, an urgent one ahead; a
  // performed file's own time kept)
  const double kLaybackMs = perfTime_ ? 0.0 : ((row.laybackMs > 0 && row.licence[kLayerTime] >= 2 ? (kLaybackKnob >= 0 ? kLaybackKnob : double(row.laybackMs)) : 0.0) + delivery().lag) * 1e-3;
  if (kLaybackMs != 0)
    for (int i = 0; i < n; ++i)
      if (weight_[i] >= 0.7f && note_[i].off - note_[i].on > 0.2) {
        double kLayback = (kVoices[voice_].woman >= 0.5f ? 0.6 : 1.3) * kLaybackMs;  // (his heavier, further back)
        if (kLayback < 0) kLayback = std::max(kLayback, i > 0 ? note_[i - 1].on + 0.06 - note_[i].on : kLayback);  // (ahead: never onto the note before)
        if (kLayback == 0) continue;
        added(salt_, note_[i].on, "time", kLayback > 0 ? "layback" : "ahead", 1e3 * kLayback, "ms", "licence");
        note_[i].on += kLayback;
        if (i > 0 && kLayback > 0 && note_[i - 1].off > note_[i].on - 0.03) note_[i - 1].off = std::max(note_[i - 1].off, note_[i].on);
        if (i > 0 && kLayback < 0 && note_[i - 1].off > note_[i].on) note_[i - 1].off = note_[i].on;  // (the note before ends where it comes in)
      }
  // The vowel on the beat (the author, 2026-11-26: "the singer should not try to start the consonant at the note
  // begin, but earlier -- note begin is when the vowel should already ring", and: "only start early if there is a
  // consonant to sing first, and try to be that much early as needed to reach the first vowel"). The consonant
  // already lies before the written start and the vowel begins on it; but after a consonant the voice is not
  // there when its vowel begins: in a song it reached half its level 14 ms (soprano) to 28 ms (baritone) after
  // the written start. So a note that begins with a consonant is sung that much sooner (PJ_SINGER_EARLY_MS: 15
  // for a woman's voice, 28 for a man's, x PJ_SINGER_EARLY); a note with none, a slur or a bare vowel, is not moved.
  static const double kEarlyX = knobD("PJ_SINGER_EARLY", 1), kEarlyMs = knobD("PJ_SINGER_EARLY_MS", 0);
  if (kEarlyX > 0 && int(syl_.size()) == n) {
    const double e = kEarlyX * (kEarlyMs > 0 ? kEarlyMs : kVoices[voice_].woman >= 0.5f ? 15.0 : 28.0) * 1e-3;
    for (int i = 0; i < n; ++i) {
      if (!syl_[i].cons[0]) continue;
      const double on = std::max(note_[i].on - e, i > 0 ? note_[i - 1].on + 0.03 : 0.0);
      if (on >= note_[i].on) continue;
      note_[i].on = on;
      if (i > 0 && note_[i - 1].off > on) note_[i - 1].off = on;
    }
  }
}

bool JazzSinger::setVoice(const std::string& name) {
  const int vi = voiceIndex(name);
  if (vi < 0) return false;
  askedVoice_ = voice_ = vi;
  return true;
}
const char* JazzSinger::voiceName() const { return voice_ >= 0 ? kVoices[voice_].name : "?"; }
std::string JazzSinger::range() const {
  static const char* kN[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
  if (voice_ < 0) return "";
  auto nm = [](int k) { return std::string(kN[k % 12]) + std::to_string(k / 12 - 1); };
  return nm(kVoices[voice_].lo) + "-" + nm(kVoices[voice_].hi);
}

std::string JazzSinger::weighted() const {
  std::string out;
  if (!lyr_.empty()) {  // (words sung: as written, the weighted syllables in capitals, a melisma's notes as "~")
    for (const Phrase& p : phrase_) {
      for (int i = p.first; i < p.first + p.count; ++i) {
        if (syllOf_[size_t(i)] < 0) { out += "~ "; continue; }
        if (!newSyl_[size_t(i)]) { out += "~"; continue; }
        std::string y = lyr_[size_t(syllOf_[size_t(i)])].text;
        if (weight_[i] >= 0.7f)
          for (char& c : y) c = char(std::toupper(static_cast<unsigned char>(c)));
        out += y;
        if (y.empty() || y.back() != '-') out += ' ';
      }
      out += "\n";
    }
    return out;
  }
  for (const Phrase& p : phrase_) {
    for (int i = p.first; i < p.first + p.count; ++i) {
      std::string y;
      for (char c : syl_[i].cons)
        if (c) y += c == 'j' ? std::string("y") : c == 'S' ? std::string("sh") : std::string(1, c);
      y += spell(syl_[i].nucleus);
      if (syl_[i].coda) y += syl_[i].coda;
      if (weight_[i] >= 0.7f)
        for (char& c : y) c = char(std::toupper(static_cast<unsigned char>(c)));
      if (i > p.first) out += wordStart_[i] ? " " : "-";
      out += y;
    }
    out += "\n";
  }
  return out;
}

// One rendering of a phrase with the given lengths (ms): each note's sung part, and the rest after
// it. Returns the sound; vowelAt: when each note's sung part began in it (s); lead: the first's.
bool JazzSinger::licensed(Origin o, int layer) const {
  const int need = o == Origin::kConvention ? 1 : o == Origin::kLicence ? 2 : o == Origin::kImprovised ? 3 : 0;
  return need == 0 || licenceOf(style_ == kAuto ? kRomantic : style_, layer) >= need;
}

void JazzSinger::vibOf(int index, double len, double* depthOut, double* delayOut, double* hzOut, bool* quickenOut, bool* straightOut, Origin* originOut) const {
  static const double kVib = knobD("PJ_SINGER_VIB", 30), kVibHz = knobD("PJ_SINGER_VIB_HZ", 5.4);
  const SungNote& n = note_[index];
  // (the style's row; a voice without a style, a choir's seat, sings by the romantic file's)
  const SingerStyleRow& vr = style_ == kAuto ? kSingerStyles[kRomantic] : styleRow();
  // (without a director: the singer's own habit, a long note's vibrato coming in late)
  double depth = kVib * (n.cued ? n.vibDepth : len > 0.45 ? 1.0 : 0.0), delay = n.cued ? n.vibDelay : 0.25;
  Origin origin = n.cued ? Origin::kReading : Origin::kNotes;
  // (a man scatting: when the vibrato comes in a long note, and how deep, src/jazzsinger.h; the shares are the
  // style's, vib_man_halfway and vib_man_start, the speech-level school's files 0.8 and 0.15)
  if (vr.vibManHalfway + vr.vibManStart > 0 && kVoices[voice_].woman < 0.5f && len > 0.45) {
    const uint32_t r = draw(salt_, 8, 0, uint32_t(index));
    const double u = (r >> 8) % 1000 / 1000.0;
    if (!n.cued) depth = kVib;
    origin = Origin::kLicence;
    if (u < vr.vibManHalfway) delay = (0.42 + 0.16 * ((r >> 20) % 100) / 100.0) * len;  // about half-way
    else if (u < vr.vibManHalfway + vr.vibManStart) delay = 0.03;                      // from the beginning
    else { delay = 0.8 * len; depth *= 0.3; }                              // a trace at the end
    depth *= (0.75 + 0.6 * n.harm) * std::clamp(1.3 - 0.6 * n.busy / 8.0, 0.7, 1.3);
  }
  // (the classical school: a vibrato all through every note that has the time for one, from its
  // beginning, a little quicker)
  // (the three values are the style's, vib_least_s, vib_delay_most_s, vib_rate_x)
  if (vr.vibDelayMostS > 0 && len > vr.vibLeastS) {
    if (!n.cued) depth = kVib;
    delay = std::min(delay, vr.vibDelayMostS);
  }
  // Operatic school (PJ_SINGER_OPERA=1, OrchestraReview Voices Opera coach #4): wider vibrato (~+-40 c
  // for Verdi/Puccini vs +-27 c Lied) blooming early on held notes.
  static const double kOperaVib = knobD("PJ_SINGER_OPERA_VIB", 1.45);
  if (style_ == kOpera && knobD("PJ_SINGER_OPERA", 1) > 0 && depth > 0) {
    depth *= kOperaVib;
    delay = std::min(delay, 0.04);
  }
  // A straight start (the owner, 2026-12-06: "vibrato use of the singer could be a little more elegant -- like
  // sometimes singing 2 or 2.5 beats without vibrato, then switching during the note"): a long note sung plain
  // for 2 beats (or 2.5, PJ_SINGER_STRAIGHT_LONG of them, 0.45), its vibrato then coming in slowly
  // (PJ_SINGER_STRAIGHT_GROW, 0.45 s) and, more often than not, quickening into its rate, so it blooms. Only where
  // the vibrato has the time to be heard after it: a beat's three quarters, 0.7 s at least. A beat: the felt pulse,
  // the quarter halved while it is longer than 0.85 s (Gute Nacht's 1.3 s quarters: eighths), doubled while shorter
  // than 0.3 s. How often:
  // PJ_SINGER_STRAIGHT (0.3) of such notes, half as often again at a phrase's end, more on a very long note, and
  // where the planner placed the vibrato late itself (src/midifile.cc: an exposed end, a climax, a turn) at
  // least 0.7 (the beats then the singer's, not the planner's seconds). PJ_SINGER_STRAIGHT=0: not.
  bool straight = false;
  {
    static const double kStraight = knobD("PJ_SINGER_STRAIGHT", 0.3), kLong = knobD("PJ_SINGER_STRAIGHT_LONG", 0.45);
    if (kStraight > 0 && depth > 0 && n.beatLen > 0.05 && delay < 0.3 * len) {
      double beat = n.beatLen;
      while (beat > 0.85) beat /= 2;
      while (beat < 0.3) beat *= 2;
      const uint32_t r = draw(salt_, 11, 0, uint32_t(index));
      const double u = (r >> 8) % 1000 / 1000.0;
      const double hold = ((r >> 20) % 1000 < 1000 * kLong ? 2.5 : 2.0) * beat;
      double chance = kStraight * (n.phraseEnd ? 1.5 : 1.0) * (len >= hold + 2 * beat ? 1.3 : 1.0);
      if (n.cued && n.vibDelay > 0.5f) chance = std::max(chance, 0.7);
      if (len - hold >= std::max(0.7, 0.75 * beat) && u < chance) {
        delay = hold;
        straight = true;
        origin = Origin::kConvention;
      }
    }
  }
  if (straightOut) *straightOut = straight;
  if (originOut) *originOut = origin;
  if (noLevel_) depth = 0;  // (the practice hears the notes plain: no vibrato)
  if (manner_.on()) depth *= manner_.vib;  // (an African choir's straight tone: src/sing_african.h)
  // How a vibrato comes in (the author, 2026-11-27: "sometimes vibrato could start with a lower frequency and
  // ramp up to the normal frequency during the vibrato, other times the vibrato is roughly constant frequency
  // and only the amplitude of the vibrato ramps up when it is introduced"). PJ_SINGER_VIB_QUICKEN (0.4) of
  // the notes with the time for it begin at PJ_SINGER_VIB_QUICKEN_FROM (0.7) of the rate and reach it over
  // PJ_SINGER_VIB_QUICKEN_S (0.6 s); the rest keep the rate and only grow in depth.
  static const double kQuick = knobD("PJ_SINGER_VIB_QUICKEN", 0.4);
  finnicVibrato(finnic_, len, &depth, &delay);  // (the runo song's straight tone, the tango's late vibrato: src/sing_finnic.h)
  *depthOut = depth;
  *delayOut = delay;
  const WestAfricanManner* waf = wa_ ? wa_.get() : lead_ && lead_->wa_ ? lead_->wa_.get() : nullptr;  // (src/sing_westafrican.h)
  *hzOut = kVibHz * (n.cued ? std::clamp(double(n.vibRate), 0.5, 1.6) : 1.0) * vr.vibRateX;
  // (after a straight start the vibrato quickens more often: PJ_SINGER_STRAIGHT_QUICKEN, 0.65)
  static const double kQuickStraight = knobD("PJ_SINGER_STRAIGHT_QUICKEN", 0.65);
  *quickenOut = len - delay > 0.5 && (draw(salt_, 9, 0, uint32_t(index)) >> 9) % 1000 < 1000 * (straight ? kQuickStraight : kQuick);
  if (waf) westAfricanVib(*waf, wa_ ? index : -1, len, depthOut, delayOut, hzOut, quickenOut);  // (the jeli straight with a shake at the end, the Yoruba chorus straight)
  mandarinVibrato(zh_, len, depthOut, delayOut, hzOut);  // (the Chinese manner: narrow, quick and late, or straight: src/sing_zh.h)
  if (iberia_) {  // (the cante's wobble at a held note's end, the fado's late quick vibrato: src/sing_iberia.h)
    iberiaVibrato(*iberia_, index, len, kVib, depthOut, delayOut, hzOut, quickenOut);
    if (straightOut) *straightOut = false;
    if (noLevel_) *depthOut = 0;
  }
  if (latam_.on()) {  // (the manner's vibrato: which notes, from where in them, how quick; src/sing_latam.h)
    latam_.vib(size_t(index), len, depthOut, delayOut, hzOut);
    if (straightOut) *straightOut = false;
  }
  if (tarab_ && !noLevel_) tarabVib(*tarab_, index, len, depthOut, delayOut, hzOut, quickenOut, straightOut);  // (the tarab manner: narrow, quick, late: src/sing_tarab.h)
  if (soul_ && !noLevel_) soulVib(*soul_, index, len, depthOut, delayOut, hzOut, quickenOut, straightOut);  // (blues, gospel, soul: src/sing_soul.h)
  // (the delivery's vibrato, singer/deliveries.table: x its depth, x its delay into the note)
  if (!noLevel_ && delivery_ > 0) {
    *depthOut *= delivery().vib;
    if (delayOut) *delayOut *= delivery().vlate;
  }
  // No vibrato where the style forbids one (SingerDesign.md 13, "vibrato under 15 cents where forbidden"): its
  // never.vibrato_c, the cents a vibrato keeps under, after every manner has had its say (no style of the seven
  // forbids one yet: 0, no limit). PJ_SINGER_NEVER_VIB_C: another limit (the check's).
  {
    static const double kNever = knobD("PJ_SINGER_NEVER_VIB_C", -1);
    const double most = kNever >= 0 ? kNever : vr.vibratoC;
    if (most > 0 && *depthOut > most) {
      added(salt_, n.on, "inflection", "vibrato held under the style's limit", *depthOut - most, "c", "never");
      *depthOut = most;
    }
  }
}

int JazzSinger::meet(JazzSinger& a, JazzSinger& b, uint64_t seed) {
  static const double kOften = knobD("PJ_SINGER_MEET", 1), kQuickS = std::max(0.05, knobD("PJ_SINGER_VIB_QUICKEN_S", 0.6));
  if (a.note_.empty() || b.note_.empty()) return 0;
  a.partnered_ = b.partnered_ = true;
  if (kOften <= 0) return 0;
  // Every pair of notes held together with a vibrato each: when both are in (half grown, 0.1 s past their
  // beginning; one that quickens when it has its rate), and how long they then waver together.
  struct Pair { int i, j; double begin, in, end, hz; bool phraseEnd; };
  std::vector<Pair> pairs;
  auto in = [](const JazzSinger& s, int k, double* hz) {
    double depth, delay;
    bool quicken;
    const SungNote& n = s.note_[k];
    s.vibOf(k, n.off - n.on, &depth, &delay, hz, &quicken);
    return depth > 0 ? n.on + delay + (quicken ? kQuickS : 0.1) : 1e18;
  };
  size_t j0 = 0;
  for (size_t i = 0; i < a.note_.size(); ++i) {
    const SungNote& x = a.note_[i];
    while (j0 < b.note_.size() && b.note_[j0].off <= x.on) ++j0;
    for (size_t j = j0; j < b.note_.size() && b.note_[j].on < x.off; ++j) {
      const SungNote& y = b.note_[j];
      double hzA, hzB;
      const double inA = in(a, int(i), &hzA), inB = in(b, int(j), &hzB);
      const double bothIn = std::max(inA, inB), end = std::min(x.off, y.off) - 0.06;
      if (end - bothIn >= 0.5) pairs.push_back({int(i), int(j), std::max(x.on, y.on), bothIn, end, std::sqrt(hzA * hzB), x.phraseEnd || y.phraseEnd});
    }
  }
  Rng rng(seed);
  int made = 0, lastA = -1, lastB = -1;
  for (size_t k = 0; k < pairs.size(); ++k) {
    const Pair& p = pairs[k];
    const double u = rng.unit();
    if (p.i == lastA || p.j == lastB) continue;  // (a note meets one partner's note)
    if (u >= kOften * (k + 1 == pairs.size() ? 1.0 : p.phraseEnd ? 0.5 : 0.25)) continue;
    // (2 s or more of it: they find each other in the hearing, drawn so that with their wander they are within
    // a tenth of a turn of each other most of the time, never exactly; less: drawn from the two notes' joint
    // beginning, more firmly, so that the vibratos come in together)
    const bool heard = p.end - p.in >= 2.0;
    const Meet m{0, heard ? p.in : p.begin, p.end, p.hz, heard ? 0.5 : 0.75};
    a.meets_.push_back(m);
    a.meets_.back().note = p.i;
    b.meets_.push_back(m);
    b.meets_.back().note = p.j;
    lastA = p.i, lastB = p.j;
    ++made;
  }
  return made;
}

int JazzSinger::blend(const std::vector<JazzSinger*>& singers) {
  static const double kVib = knobD("PJ_SINGER_HARMONY_VIB", 0.8), kTop = knobD("PJ_SINGER_HARMONY_VIB_TOP", 0.95);
  const size_t n = singers.size();
  if (kVib <= 0 || n < 3 || n > 4) return 0;
  // (the highest voice: by where its notes lie, a second's worth of each counted alike)
  size_t top = 0;
  double topKey = -1;
  for (size_t s = 0; s < n; ++s) {
    double sum = 0, w = 0;
    for (const SungNote& x : singers[s]->note_) sum += x.key * (x.off - x.on), w += x.off - x.on;
    if (w <= 0) return 0;
    if (sum / w > topKey) topKey = sum / w, top = s;
  }
  int eased = 0;
  for (size_t s = 0; s < n; ++s) {
    JazzSinger& a = *singers[s];
    a.togetherVib_.assign(a.note_.size(), 1.0f);
    for (size_t i = 0; i < a.note_.size(); ++i) {
      const SungNote& x = a.note_[i];
      if (x.off - x.on < 0.4) continue;
      bool all = true;
      for (size_t q = 0; q < n && all; ++q) {
        if (q == s) continue;
        double with = 0;
        for (const SungNote& y : singers[q]->note_) {
          if (y.on >= x.off) break;
          with += std::max(0.0, std::min(x.off, y.off) - std::max(x.on, y.on));
        }
        all = with >= 0.7 * (x.off - x.on);
      }
      if (all) a.togetherVib_[i] = float(s == top ? kTop : kVib), ++eased;
    }
  }
  return eased;
}

namespace {

// The practised dynamics (src/singerdyn_data.h) of a voice: its rows by key. Empty: not practised.
std::vector<const SingerDynRow*> dynRows(const char* voice) {
  std::vector<const SingerDynRow*> rows;
  for (const SingerDynRow& r : kSingerDyn)
    if (r.key > 0 && !std::strcmp(r.voice, voice)) rows.push_back(&r);
  return rows;
}

// A vowel's level against "ah" on a key (dB), as practised: between two keys; 0 for a voice not practised or a
// sound that is no vowel of the table's.
double dynVowelDb(const std::vector<const SingerDynRow*>& rows, double key, char vowel) {
  static const char kCodes[] = "auoie@";
  const char* at = vowel ? std::strchr(kCodes, vowel) : nullptr;
  if (rows.empty() || !at) return 0;
  const int v = int(at - kCodes);
  size_t hi = 0;
  while (hi < rows.size() && rows[hi]->key < key) ++hi;
  if (hi == 0) return rows.front()->vowel[v];
  if (hi == rows.size()) return rows.back()->vowel[v];
  const double x = (key - rows[hi - 1]->key) / double(rows[hi]->key - rows[hi - 1]->key);
  return rows[hi - 1]->vowel[v] + x * (rows[hi]->vowel[v] - rows[hi - 1]->vowel[v]);
}

}  // namespace

// A vibrato's extent as its urge grows from 0 to 1 (the owner, 2026-12-07: "when delayed vibrato, it might be nice
// if it started slower from 0.5 to 1 cent, then from 1 to 2, then from 2 to 4, i.e., exponential slow growth of the
// vibrato"): from PJ_SINGER_VIB_START_C, 0.5 cents, doubling in equal shares of the urge, then bending into the full extent.
// PJ_SINGER_VIB_EXP=0: in proportion to the urge, as before.
float vibGrown(float extent, float urge) {
  static const bool kExp = knobD("PJ_SINGER_VIB_EXP", 1) > 0;
  static const float kStart = float(knobD("PJ_SINGER_VIB_START_C", 0.5));
  if (!kExp) return urge <= 0 || extent <= 0 ? 0 : extent * std::min(1.0f, urge);
  // (the urge's whole way, -1 .. 1, is the growth)
  const float u = std::clamp(0.5f * (urge + 1), 0.0f, 1.0f);
  if (u <= 0 || extent <= 0) return 0;
  if (extent <= kStart) return extent * u;
  // (then "until s-curving it to the target level": a logistic curve, which doubles steadily while small and
  // bends over into the full extent; its rate such that the doublings are done by 0.6 of the urge)
  const double q = extent / kStart, r = std::log(q) + 3;
  auto curve = [&](double v) { return 1 / (1 + (q - 1) * std::exp(-r * v)); };
  return float(extent * curve(u) / curve(1));
}

namespace {

// The level (dB) a voice gives on a key at a pressure, by its rows: between two keys and two pressures (the
// pressure by its logarithm), the ends held.
double dynOf(const std::vector<const SingerDynRow*>& rows, double key, double press, int what) {
  auto at = [&](const SingerDynRow& r) {
    const float* v = what == 1 ? r.cents : what == 2 ? r.bright : what == 3 ? r.flow : r.db;
    if (press <= r.press[0]) return double(v[0]);
    for (int k = 1; k < kSingerDynSteps; ++k)
      if (press <= r.press[k]) {
        const double x = std::log(press / r.press[k - 1]) / std::log(r.press[k] / r.press[k - 1]);
        return v[k - 1] + x * (v[k] - v[k - 1]);
      }
    return double(v[kSingerDynSteps - 1]);
  };
  size_t hi = 0;
  while (hi < rows.size() && rows[hi]->key < key) ++hi;
  if (hi == 0) return at(*rows.front());
  if (hi == rows.size()) return at(*rows.back());
  const double x = (key - rows[hi - 1]->key) / double(rows[hi]->key - rows[hi - 1]->key);
  return at(*rows[hi - 1]) + x * (at(*rows[hi]) - at(*rows[hi - 1]));
}
// The practised intonation (src/singerintone_data.h) of a voice: its rows by key. Empty: not practised.
std::vector<const SingerIntoneRow*> intoneRows(const char* voice) {
  std::vector<const SingerIntoneRow*> rows;
  for (const SingerIntoneRow& r : kSingerIntone)
    if (r.key > 0 && !std::strcmp(r.voice, voice)) rows.push_back(&r);
  return rows;
}
// The folds' tension known beforehand (cents) for a key, a vowel, a breath pressure and a shelf on the flow (dB):
// between two keys, two pressures (the pressure by its logarithm) and two shelves, the ends held, as dynOf reads.
// A sound that is none of the table's vowels: the six vowels' middle.
double intoneOf(const std::vector<const SingerIntoneRow*>& rows, double key, char vowel, double press, double tilt) {
  static const char kCodes[] = "auoie@";
  const char* code = vowel ? std::strchr(kCodes, vowel) : nullptr;
  int t1 = 1;
  while (t1 + 1 < kSingerIntoneTilts && tilt > kSingerIntoneTilt[t1]) ++t1;
  const double tx = std::clamp((tilt - kSingerIntoneTilt[t1 - 1]) / (kSingerIntoneTilt[t1] - kSingerIntoneTilt[t1 - 1]), 0.0, 1.0);
  auto at = [&](const SingerIntoneRow& r) {
    auto one0 = [&](const float* v) {
      if (press <= r.press[0]) return double(v[0]);
      for (int k = 1; k < kSingerIntoneSteps; ++k)
        if (press <= r.press[k]) {
          const double x = std::log(press / r.press[k - 1]) / std::log(r.press[k] / r.press[k - 1]);
          return v[k - 1] + x * (v[k] - v[k - 1]);
        }
      return double(v[kSingerIntoneSteps - 1]);
    };
    auto one = [&](int v) { return one0(r.cents[t1 - 1][v]) + tx * (one0(r.cents[t1][v]) - one0(r.cents[t1 - 1][v])); };
    if (code) return one(int(code - kCodes));
    double sum = 0;
    for (int v = 0; v < kSingerIntoneVowels; ++v) sum += one(v);
    return sum / kSingerIntoneVowels;
  };
  size_t hi = 0;
  while (hi < rows.size() && rows[hi]->key < key) ++hi;
  if (hi == 0) return at(*rows.front());
  if (hi == rows.size()) return at(*rows.back());
  const double x = (key - rows[hi - 1]->key) / double(rows[hi]->key - rows[hi - 1]->key);
  return at(*rows[hi - 1]) + x * (at(*rows[hi]) - at(*rows[hi - 1]));
}
// (tilt: with the colour's shelf of so many dB on the folds' flow (Expr::tilt). The share h of the sound over 1 kHz,
// as practised, grows by the shelf's gain: 10 log10(1 - h + h G^2). On the mezzo's A4 at ffff, h 0.6 and 6.7 dB:
// +5.1 dB by this, +5.4 measured.)
double dynDb(const std::vector<const SingerDynRow*>& rows, double key, double press, double tilt = 0) {
  const double db = dynOf(rows, key, press, 0);
  if (tilt == 0) return db;
  const double r = std::pow(10.0, dynOf(rows, key, press, 2) / 10), h = r / (1 + r);
  return db + 10 * std::log10(1 - h + h * std::pow(10.0, tilt / 10));
}


// The pressure that gives a level on a key: the level rises with the pressure over the ladder as practised (a row
// is made to: practiseDynamics), so by halving. A level outside what the voice has there: the nearest it has.
// (the rehearsal's check of the reach, SingerDesign.md 6.7: how often a level asked lay under or over what the voice
// has on its key and was sung as the nearest; printed at the end with PJ_SINGER_LANDMARKS)
struct Reach {
  std::atomic<long> asked{0}, under{0}, over{0};
  ~Reach() {
    if (std::getenv("PJ_SINGER_LANDMARKS") && asked > 0) std::fprintf(stderr, "reach %ld %ld %ld\n", asked.load(), under.load(), over.load());
  }
} gReach;

double dynPress(const std::vector<const SingerDynRow*>& rows, double key, double db, double tilt = 0) {
  double lo = rows.front()->press[0], hi = rows.front()->press[kSingerDynSteps - 1];
  // (the voice's soft limit near this key: under the lowest pressure from which the pitch stays within
  // PJ_SINGER_DYN_FLOOR_C, 15 cents, of its place on the keys beside it, the voice does not hold its pitch: it
  // sings no softer than that. The range closes at the soft end, as a singer's does.)
  static const double kFloorC = knobD("PJ_SINGER_DYN_FLOOR_C", 15);
  for (const SingerDynRow* r : rows) {
    if (std::fabs(r->key - key) > 1.01) continue;
    // (looked for from the usual breath down, the step nearest 1, not from the ladder's top: a key whose pitch
    // moves at the loudest steps (a countertenor's D#5 29 and 62 c flat at the two top ones) had its soft limit put
    // at the top of the ladder, and was sung at the most breath whatever was asked. PJ_SINGER_DYN_FLOOR_TOP=1: as before.)
    static const bool kFloorTop = knobD("PJ_SINGER_DYN_FLOOR_TOP", 0) > 0;
    int k = kSingerDynSteps - 1;
    if (!kFloorTop)
      for (int q = 0; q < kSingerDynSteps; ++q)
        if (std::fabs(std::log(r->press[q])) < std::fabs(std::log(r->press[k]))) k = q;
    while (k > 0 && std::fabs(r->cents[k - 1]) <= kFloorC) --k;
    lo = std::max(lo, 1.17 * r->press[k]);  // (half a step of the ladder over it: at the step itself a note may still waver)
  }
  // (PJ_SINGER_DYN_FLOOR_ROUND, 1.5 dB: the soft limit is come to and left along a curve; at 0 a crescendo out of it
  // stood still and then set off at once.)
  static const double kRound = knobD("PJ_SINGER_DYN_FLOOR_ROUND", 1.5);
  if (kRound > 0) {
    const double d0 = dynDb(rows, key, lo, tilt), u = (db - d0) / kRound;
    if (u < 20) db = d0 + kRound * std::log1p(std::exp(u));
  }
  ++gReach.asked;
  static const bool kReachLog = std::getenv("PJ_SINGER_REACH_LOG") != nullptr;
  if (db <= dynDb(rows, key, lo, tilt)) {
    if (db < dynDb(rows, key, lo, tilt) - 1) { ++gReach.under; if (kReachLog) std::fprintf(stderr, "reach: key %.1f asked %.1f dB, the soft end %.1f\n", key, db, dynDb(rows, key, lo, tilt)); }
    return lo;
  }
  if (db >= dynDb(rows, key, hi, tilt)) {
    if (db > dynDb(rows, key, hi, tilt) + 1) { ++gReach.over; if (kReachLog) std::fprintf(stderr, "reach: key %.1f asked %.1f dB, the loud end %.1f\n", key, db, dynDb(rows, key, hi, tilt)); }
    return hi;
  }
  for (int it = 0; it < 30; ++it) {
    const double mid = std::sqrt(lo * hi);
    (dynDb(rows, key, mid, tilt) < db ? lo : hi) = mid;
  }
  return std::sqrt(lo * hi);
}

// Mezzo forte on this key (dB, the dynamics table's scale): the level the old mapping's pressure gives over the
// voice's keys, as a straight line through them by the key, PJ_SINGER_DYN_EVEN, 1: the voice even from key to key,
// where at one pressure neighbours differ by several dB as the partials meet the mouth's resonances; 0: each key's
// own. 0 with no table.
// The breath's factor for a velocity (sing(): PJ_SINGER_VEL_DB, 20, of the voice's level from velocity 16 to 127 on
// (v / 127)^1.5, none at 90).
float velPressOf(int vel) {
  static const double kVelDb = knobD("PJ_SINGER_VEL_DB", 20);
  auto u = [](double v) { return std::pow(std::clamp(v, 1.0, 127.0) / 127.0, 1.5); };
  return float(std::exp(kLn10 * (kVelDb / (u(127) - u(16)) * (u(vel) - u(90)) / 20 / 1.5)));
}

double mfDb(const std::vector<const SingerDynRow*>& dyn, double key) {
  auto velPress = velPressOf;
  static const bool kDynEven = knobD("PJ_SINGER_DYN_EVEN", 1) > 0;
  if (dyn.empty()) return 0;
  double mf = dynDb(dyn, key, velPress(80));
  if (kDynEven) {
    double sk = 0, sd = 0, skk = 0, skd = 0;
    for (const SingerDynRow* r : dyn) {
      const double d = dynDb(dyn, r->key, velPress(80));
      sk += r->key, sd += d, skk += double(r->key) * r->key, skd += r->key * d;
    }
    const double m = double(dyn.size()), den = m * skk - sk * sk;
    if (den > 0) mf = (sd * skk - sk * skd) / den + (m * skd - sk * sd) / den * key;
  }
  return mf;
}

// A written mark's level against mezzo forte (dB), by the key's velocity as the readers give the marks (pppp 18,
// ppp 25, pp 36, p 49, mp 64, mf 80, f 96, ff 112, fff 122, ffff 126): a trained singer's steps, wider at the
// soft end (PracticingSinging.md 2.6). Used for the steps between a piece's marks, never as a level of its own.
double markDb(double vel) {
  static const double kV[] = {1, 18, 25, 36, 49, 64, 80, 96, 112, 122, 127}, kD[] = {-34, -29, -24, -18, -11, -5, 0, 5, 10, 13, 15};
  if (vel <= kV[0]) return kD[0];
  for (int k = 1; k < 11; ++k)
    if (vel <= kV[k]) return kD[k - 1] + (kD[k] - kD[k - 1]) * (vel - kV[k - 1]) / (kV[k] - kV[k - 1]);
  return kD[10];
}

}  // namespace

std::vector<KaraokeSyl> karaokeSyllables() {
  std::lock_guard<std::mutex> lock(gKaraokeMutex);
  std::vector<KaraokeSyl> out = gKaraoke;
  std::stable_sort(out.begin(), out.end(), [](const KaraokeSyl& a, const KaraokeSyl& b) { return a.singer != b.singer ? a.singer < b.singer : a.at < b.at; });
  return out;
}

// The vocal fry (M0) on the notes (SingerDesign.md 3.5, step 6; puhuja's Synth::Expr::fry, src/puhuja/CHANGES.md
// 2026-12-10). Three uses:
//   - a fry onset: a phrase begun on a vowel or a sonorant, low in the voice and not loud, begins in creak and is
//     in its note PJ_SINGER_FRY_ON_S (0.07 to 0.14) s in: the popular singer's soft entry. By lot, the chance
//     PJ_SINGER_FRY_ON (0.3) for blues and soul, x 0.6 for gospel, x 0.5 for the other popular styles in English or
//     wordless; never in a classical style or another tradition's manner;
//   - a creaky release: a phrase's last note low in the voice, 0.4 s or longer, ends in creak over its last 0.15 to
//     0.3 s, PJ_SINGER_FRY_END (0.25) the chance, scaled as above;
//   - under the voice's range (its lowest key and the two over it): a creak in the whole note, PJ_SINGER_FRY_LOW
//     (0.3) at the voice's lowest key and under, any style: the bass going down past his voice, the oktavist's
//     Strohbass.
// PJ_SINGER_FRY=0: none.
void JazzSinger::planFry() {
  fry_.clear();
  whistle_.clear();
  // The whistle mechanism (M3): a coloratura's notes from three keys under her top, all of it from one key under
  // (her E6 and F6; D6 half), PJ_SINGER_WHISTLE (1: x the amount; 0: none). Only a small part of the folds swings
  // and they do not close: the flow nearly a sine, its partials over the fundamental 15 to 30 dB down. The fold
  // model asked for that itself (the thin mechanism let a little apart) left the pitch two semitones under the note
  // at D6 and a filter on the flow into the tract pulled it as far; so the voice sings the note in the thin
  // mechanism closing fully and whistleShape lets down what it has over its fundamental.
  if (static const double kWh = knobD("PJ_SINGER_WHISTLE", 1); kWh > 0 && voice_ >= 0 && !std::strcmp(kVoices[voice_].name, "coloratura")) {
    const int top = kVoices[voice_].hi;
    int any = 0;
    whistle_.assign(note_.size(), 0.0f);
    for (size_t i = 0; i < note_.size(); ++i) {
      whistle_[i] = float(kWh * std::clamp((note_[i].key + note_[i].cents / 100.0 - (top - 3)) / 2.0, 0.0, 1.0));
      if (whistle_[i] < 0.05f) whistle_[i] = 0;  // (a D6 a few cents sharp, the buoy's: not)
      if (whistle_[i] > 0) ++any, added(salt_, note_[i].on, "voice", "whistle mechanism", whistle_[i], "share", "register");
    }
    if (!any) whistle_.clear();
    else std::fprintf(stderr, "  (the singer's whistle mechanism: %d notes)\n", any);
  }
  static const double kOn = knobD("PJ_SINGER_FRY", 1) > 0 ? 1.0 : 0.0;
  if (kOn <= 0 || voice_ < 0 || noLevel_ || forcePress_ > 0 || note_.empty()) return;
  static const double kOnChance = knobD("PJ_SINGER_FRY_ON", 0.3), kEndChance = knobD("PJ_SINGER_FRY_END", 0.25), kLow = knobD("PJ_SINGER_FRY_LOW", 0.3);
  const bool classical = style_ != kAuto && styleRow().classicalSchool;
  double share = 0;  // (the popular styles' chance against blues and soul's)
  if (soul_) share = soul_->choir ? 0 : soul_->manner == SoulManner::kGospel ? 0.6 : 1.0;
  else if (!classical && (lyr_.empty() || lang_ == LyricLang::kEnglish) && !hind_) share = 0.5;
  const int lo = kVoices[voice_].lo, hi = kVoices[voice_].hi;
  const double lowZone = lo + 0.55 * (hi - lo);
  fry_.assign(note_.size(), Fry{});
  int ons = 0, ends = 0, lows = 0;
  auto sonorant = [](char c) { return c == 0 || c == 'm' || c == 'n' || c == 'l' || c == 'w' || c == 'j' || c == 'r' || c == 'h'; };
  for (const Phrase& ph : phrase_) {
    if (ph.count <= 0) continue;
    const int f = ph.first, l = ph.first + ph.count - 1;
    const SungNote& a = note_[size_t(f)];
    if (share > 0 && a.key <= lowZone && a.vel <= 90 && (size_t(f) >= syl_.size() || sonorant(syl_[size_t(f)].cons[0]))) {
      const uint32_t r = draw(salt_, 12, again_.empty() ? 0 : again_[size_t(f)], uint32_t(f));
      if ((r & 0xffff) < 65536.0 * kOnChance * share) {
        fry_[size_t(f)].on = float(0.7 + 0.3 * ((r >> 16) & 0xff) / 255.0), fry_[size_t(f)].onS = float(0.07 + 0.07 * ((r >> 24) & 0xff) / 255.0), ++ons;
        added(salt_, a.on, "voice", "fry onset", fry_[size_t(f)].onS * 1000, "ms", "creak");
      }
    }
    const SungNote& z = note_[size_t(l)];
    if (share > 0 && z.key <= lowZone && z.off - z.on >= 0.4) {
      const uint32_t r = draw(salt_, 13, again_.empty() ? 0 : again_[size_t(l)], uint32_t(l));
      if ((r & 0xffff) < 65536.0 * kEndChance * share) {
        fry_[size_t(l)].end = float(0.45 + 0.3 * ((r >> 16) & 0xff) / 255.0), fry_[size_t(l)].endS = float(0.15 + 0.15 * ((r >> 24) & 0xff) / 255.0), ++ends;
        added(salt_, z.off - fry_[size_t(l)].endS, "voice", "creaky release", fry_[size_t(l)].endS * 1000, "ms", "creak");
      }
    }
  }
  for (size_t i = 0; i < note_.size(); ++i) {
    const double under = std::clamp((lo + 2 - note_[i].key - note_[i].cents / 100.0) / 2.0, 0.0, 1.0);
    if (under > 0 && kLow > 0) fry_[i].hold = float(kLow * under), ++lows, added(salt_, note_[i].on, "voice", "creak under the range", fry_[i].hold, "fry", "amount");
  }
  if (ons + ends + lows == 0) fry_.clear();
  else std::fprintf(stderr, "  (the singer's fry: %d onsets, %d releases, %d notes under the range; the popular share %.1f)\n", ons, ends, lows, share);
}

// The whistle's sound on a phrase's pcm (planFry): over each run of whistled notes (from 30 ms before it to its end,
// in and out over PJ_SINGER_WHISTLE_MS, 25), the voice through a four-pole low-pass at PJ_SINGER_WHISTLE_HZ_X (1.25) times
// the note's pitch, mixed in by its amount: the second partial 16 dB down against the fundamental, the third 30.
void JazzSinger::whistleShape(const Phrase& p, std::vector<float>* pcm) const {
  static const double kHzX = knobD("PJ_SINGER_WHISTLE_HZ_X", 1.25), kMs = knobD("PJ_SINGER_WHISTLE_MS", 25);
  const long N = long(pcm->size()), ramp = std::max(1L, std::lround(kMs * 1e-3 * kFs));
  // (a run of whistled notes is one span: the filter runs on through it, its corner gliding from note to note over
  // the ramp, so that no bright burst comes between them)
  for (int j = 0; j < p.count;) {
    const size_t k0 = size_t(p.first + j);
    if (k0 >= whistle_.size() || whistle_[k0] <= 0) { ++j; continue; }
    int j1 = j;
    while (j1 + 1 < p.count && size_t(p.first + j1 + 1) < whistle_.size() && whistle_[size_t(p.first + j1 + 1)] > 0) ++j1;
    const long a = std::max(0L, std::lround((note_[k0].on - 0.03 - p.start) * kFs));
    const long b = std::min(N, std::lround((note_[size_t(p.first + j1)].off - p.start) * kFs));
    if (b - a < 2 * ramp) { j = j1 + 1; continue; }
    double z[2][2] = {{0, 0}, {0, 0}}, c[2][5] = {}, hz = -1, amt = -1;
    int cur = j;
    for (long i = a; i < b; ++i) {
      const double t = p.start + double(i) / kFs;
      while (cur < j1 && t >= note_[size_t(p.first + cur + 1)].on - 0.03) ++cur;
      const SungNote& n = note_[size_t(p.first + cur)];
      const double want = std::min(0.45 * kFs, kHzX * 440 * std::exp2((n.key + n.cents / 100.0 - 69) / 12));
      const double step = 1.0 / ramp;
      hz = hz < 0 ? want : hz * std::pow(want / hz, std::min(1.0, 4 * step));  // (the corner glides over about a quarter of the ramp)
      amt = amt < 0 ? whistle_[size_t(p.first + cur)] : amt + std::clamp(double(whistle_[size_t(p.first + cur)]) - amt, -step, step);
      if (((i - a) & 15) == 0) {  // (two RBJ low-pass biquads, Q 0.5412 and 1.3066: a fourth-order Butterworth)
        const double Q[2] = {0.5411961, 1.3065630}, w0 = 2 * M_PI * hz / kFs;
        for (int s = 0; s < 2; ++s) {
          const double al = std::sin(w0) / (2 * Q[s]), cw = std::cos(w0), a0 = 1 + al;
          c[s][0] = (1 - cw) / 2 / a0, c[s][1] = (1 - cw) / a0, c[s][2] = (1 - cw) / 2 / a0, c[s][3] = -2 * cw / a0, c[s][4] = (1 - al) / a0;
        }
      }
      double y = (*pcm)[size_t(i)];
      for (int s = 0; s < 2; ++s) {  // (transposed direct form II)
        const double o = c[s][0] * y + z[s][0];
        z[s][0] = c[s][1] * y - c[s][3] * o + z[s][1];
        z[s][1] = c[s][2] * y - c[s][4] * o;
        y = o;
      }
      const double u = std::min({1.0, double(i - a) / ramp, double(b - i) / ramp});
      const double g = amt * u * u * (3 - 2 * u);
      (*pcm)[size_t(i)] += float(g * (y - (*pcm)[size_t(i)]));
    }
    j = j1 + 1;
  }
}

float JazzSinger::fryAt(int note, double t) const {
  if (note < 0 || size_t(note) >= fry_.size()) return 0;
  const Fry& f = fry_[size_t(note)];
  const SungNote& n = note_[size_t(note)];
  auto smooth = [](double u) { u = std::clamp(u, 0.0, 1.0); return u * u * (3 - 2 * u); };
  double v = f.hold;
  if (f.on > 0) v = std::max(v, f.on * (1 - smooth((t - n.on) / f.onS)));
  if (f.end > 0) v = std::max(v, f.end * smooth((t - (n.off - f.endS)) / f.endS));
  return float(v);
}

// The lungs through the part (SingerDesign.md 4.3, 6.6; a first part). Before, every breath in was the same, 0.47 s
// from rest to full, whatever followed. Now the singer breathes for what is to come:
//   - The air a note takes: its length x the flow at its key and breath pressure, the pressure the one its mark
//     asks (the dynamics practice's rows; their flow column is the voice model's, which grows with the pressure
//     about twice as steeply as a singer's and falls to a tenth up the voice, so: PJ_SINGER_AIR_BASE 50 cm^3/s +
//     PJ_SINGER_AIR_SCALE 0.6 x the model's [assumed: a trained singer's 100 .. 200 cm^3/s, more low and loud];
//     Après un rêve's ten-second phrases then take 1.1 to 1.9 l). A voice without rows: 150 cm^3/s at velocity
//     80, by the velocity.
//   - The lungs: a vital capacity by the voice [assumed: soprano 3.3 l, mezzo 3.6, contralto 3.8, tenor 4.6,
//     baritone 5.0, bass 5.4], sung between 0.9 and 0.25 of it.
//   - A breath: to what the phrase needs and 0.08 of the capacity to spare, no further than 0.9; in at
//     PJ_SINGER_AIR_IN 3500 cm^3/s [assumed: a singer's quick breath through the open mouth]. Its length: the air over the rate and 0.1 s, 0.12 .. 1.2 s.
//   - The time for it: the silence before the phrase, and where that is too short, taken from the note before
//     (SingerDesign.md 6.6: "the time it takes from the note before"): that note ends earlier by what is missing,
//     PJ_SINGER_AIR_STEAL (0.3) of its length at most and 0.7 s. Before, a phrase that followed its last note at
//     once had its breath cut away whole: Après un rêve had 17 of its 19 phrases begin so, the singer never heard
//     to breathe.
//   - Looking ahead: where the breath before a later phrase cannot be deep enough for it (a short note before
//     it), the breaths before are deeper, so the lungs arrive there with what is missing (worked out from the
//     part's end back).
// The voice is told the length and the air (puhuja's setFirstBreath): a sip is short, a deep breath long, a quick
// deep one louder. PJ_SINGER_LUNGS=0: every breath the voice's own, as before. PJ_SINGER_AIR_LOG=1 prints the plan.
// Not yet: breaths added where the air runs out (the phrases are still the old rule's), the plosive breath, the
// lungs' state heard in the tone.
void JazzSinger::planAir(std::vector<double>* endFill) {
  // (endFill: a rehearsal of the air, for the plan (plan()): how full the lungs are at each phrase's end; the notes
  // and the phrases are left as they are)
  const bool rehearsal = endFill != nullptr;
  if (rehearsal) endFill->assign(phrase_.size(), 1.0);
  const float midVelKept = midVel_;
  if (rehearsal && !note_.empty()) {  // (the middle velocity is found after the plan: here from the notes as they are)
    std::vector<int> vels;
    for (const SungNote& sn : note_) vels.push_back(sn.vel);
    std::sort(vels.begin(), vels.end());
    midVel_ = float(vels[vels.size() / 2]);
  }
  struct Back { JazzSinger* s; float v; bool on; ~Back() { if (on) s->midVel_ = v; } } back{this, midVelKept, rehearsal};
  // (each note's air: PJ_SINGER_AIR_BASE + PJ_SINGER_AIR_SCALE x the practised flow at its level, cm^3/s. The base
  // 50 until 2026-12-10, when the level was asked wrongly and every note's flow was the voice's most; with the level
  // right, 100: Gute Nacht's and Après un rêve's mean flows 105 and 114 cm^3/s, a trained singer's at mezzo forte)
  static const double kOn = knobD("PJ_SINGER_LUNGS", 1), kBase = knobD("PJ_SINGER_AIR_BASE", knobD("PJ_SINGER_AIR_FLOW_MF", 1) > 0 ? 100 : 50), kScale = knobD("PJ_SINGER_AIR_SCALE", 0.6);
  static const double kIn = knobD("PJ_SINGER_AIR_IN", 3500), kAnchor = knobD("PJ_SINGER_DYN_ANCHOR", 0.33), kRange = knobD("PJ_SINGER_DYN_RANGE", 0.7);
  if (!(kOn > 0) || phrase_.empty() || voice_ < 0) return;
  const bool scat = speechSchool();
  const std::vector<const SingerDynRow*> rows = scat ? std::vector<const SingerDynRow*>() : dynRows(kVoices[voice_].name);
  const std::string name = kVoices[voice_].name;
  const double vc = 1000 * (name == "soprano" || name == "coloratura" ? 3.3 : name == "mezzo" ? 3.6 : name == "contralto" ? 3.8 : name == "tenor" ? 4.6
                            : name == "baritone" ? 5.0 : name == "bass" ? 5.4 : kVoices[voice_].woman >= 0.5f ? 3.5 : 4.8);
  auto flowOf = [&](const SungNote& n) {
    if (rows.empty()) return 150.0 * std::clamp(n.vel / 80.0, 0.4, 1.8);
    // (the level meant is against the key's mezzo forte, as sing() asks it: PJ_SINGER_AIR_FLOW_MF=0, as it was
    // until 2026-12-10, asks it on the table's own scale, where 0 dB is over every key's loudest: every note's
    // flow was the most the voice can give)
    static const bool kFromMf = knobD("PJ_SINGER_AIR_FLOW_MF", 1) > 0;
    const double want = kAnchor * markDb(midVel_) + kRange * (markDb(n.vel) - markDb(midVel_));
    return kBase + kScale * std::max(0.0, dynOf(rows, n.key, dynPress(rows, n.key, (kFromMf ? mfDb(rows, n.key) : 0.0) + want), 3));
  };
  static const double kSteal = knobD("PJ_SINGER_AIR_STEAL", 0.3);
  const size_t K = phrase_.size();
  // The plosive breath (SingerDesign.md 6.6, step 3): a phrase that ends on a word's final t, k, p or d lets its
  // air go out through the release, and the breath after it is a quick fill with the mouth open and the belly
  // dropped, 0.15 to 0.3 s for what an ordinary breath takes longer over: in at PJ_SINGER_PLOSIVE_FILL, 1.6, x the
  // usual rate, with no 0.1 s to set out (the release did it). PJ_SINGER_PLOSIVE_FILL=1: an ordinary breath.
  static const double kPlosiveFill = knobD("PJ_SINGER_PLOSIVE_FILL", 1.6);
  std::vector<char> plosive(K, 0);
  for (size_t k = 1; k < K && kPlosiveFill > 1; ++k) {
    const size_t i = size_t(phrase_[k].first - 1);
    if (!lyr_.empty()) {
      if (i < syllOf_.size() && syllOf_[i] >= 0 && i < lastOfSyl_.size() && lastOfSyl_[i] && !lyr_[size_t(syllOf_[i])].coda.empty()) {
        const Ph c = lyr_[size_t(syllOf_[i])].coda.back();
        plosive[k] = c == Ph::T || c == Ph::K || c == Ph::P || c == Ph::D;
      }
    } else if (i < syl_.size()) {
      const char c = syl_[i].coda;
      plosive[k] = c == 't' || c == 'k' || c == 'p' || c == 'd';
    }
  }
  auto rateOf = [&](size_t k) { return plosive[k] ? kIn * kPlosiveFill : kIn; };
  auto setOut = [&](size_t k) { return plosive[k] ? 0.0 : 0.1; };
  std::vector<double> needs(K), cap(K), req(K);
  for (size_t k = 0; k < K; ++k) {
    const Phrase& p = phrase_[k];
    for (int i = p.first; i < p.first + p.count; ++i) needs[k] += flowOf(note_[size_t(i)]) * std::max(0.0, note_[size_t(i)].off - note_[size_t(i)].on);
    // (the most a breath before it can take in: the silence and the most of the note before)
    double most = 1.5;
    if (k > 0) {
      const SungNote& last = note_[size_t(p.first - 1)];
      most = note_[size_t(p.first)].on - last.off + std::min(0.7, kSteal * (last.off - last.on));
    }
    cap[k] = rateOf(k) * std::max(0.02, std::min(most, 1.2) - setOut(k));
  }
  for (size_t k = K; k-- > 0;)
    req[k] = std::min(0.9, needs[k] / vc + (k + 1 < K ? std::max(0.25, req[k + 1] - cap[k + 1] / vc) : 0.25));
  double fill = 0.45;  // (before the first breath: at rest)
  for (size_t k = 0; k < K; ++k) {
    Phrase& p = phrase_[k];
    const double need = needs[k];
    double gap = k == 0 ? 1.5 : note_[size_t(p.first)].on - note_[size_t(p.first - 1)].off;
    const double to = std::min(0.9, req[k] + 0.08);
    double stolen = 0;
    if (k > 0) {
      SungNote& last = note_[size_t(p.first - 1)];
      const double wanted = std::clamp(std::max(0.0, to - fill) * vc / rateOf(k) + setOut(k), 0.12, 1.2);
      stolen = std::clamp(wanted - gap, 0.0, std::min(0.7, kSteal * (last.off - last.on)));
      if (!rehearsal) last.off -= stolen;
      gap += stolen;
    }
    const double time = std::max(0.02, gap - setOut(k));
    double in = std::clamp((to - fill) * vc, 0.0, rateOf(k) * time);
    // (no breath worth taking, under PJ_SINGER_AIR_LEAST 0.2 l: none is taken and the note before keeps its length.
    // The owner, 2026-12-08, on Après un rêve: "in 'inconnues' the female singer has a hickup": after its last
    // syllable, a 0.27 s note, a breath of 0.07 l in 0.12 s, a gasp, and louder for being quick.)
    static const double kLeast = knobD("PJ_SINGER_AIR_LEAST", 0.2);
    const bool none = k > 0 && in < 1000 * kLeast;
    // (... but at the section's breath (together()) the note before ends with the others' all the same, and the
    // singer who needs no air is silent in it)
    const bool cutAnyway = none && note_[size_t(p.first)].sectionBreath;
    if (none) {
      if (!rehearsal && !cutAnyway) note_[size_t(p.first - 1)].off += stolen;
      if (!cutAnyway) stolen = 0;
      in = 0;
    }
    if (rehearsal) {
      (*endFill)[k] = std::max(0.0, fill + in / vc - need / vc);
      fill = (*endFill)[k];
      continue;
    }
    p.airLitres = in / 1000;
    p.airSecs = none ? 0.0 : std::clamp(in / rateOf(k) + setOut(k), 0.12, 1.2);
    // (the plosive breath is taken at the release, not at the next phrase's door: the owner on Gute Nacht's,
    // 2026-12-10, "a little better but not perfect". Its quick 0.19 s came at the end of a 0.64 s gap, 0.45 s of
    // silence after the t. Now it begins PJ_SINGER_PLOSIVE_AT_S, 0.06 s, after the note before's end and is held,
    // the throat open and the air still, until the phrase's first consonant (its own 0.07 s a consonant ahead of
    // the note). 0: at the door, as before.)
    p.holdSecs = 0;
    if (static const double kAt = knobD("PJ_SINGER_PLOSIVE_AT_S", 0.06); kAt > 0 && plosive[k] && !none && k > 0) {
      const size_t f = size_t(p.first);
      double lead = 0.07;
      if (!lyr_.empty() && f < syllOf_.size() && syllOf_[f] >= 0) lead = 0.07 * double(lyr_[size_t(syllOf_[f])].onset.size());
      p.holdSecs = std::max(0.0, gap - kAt - p.airSecs - lead);
    }
    p.fill0 = fill + in / vc;
    p.fill1 = std::max(0.0, p.fill0 - need / vc);
    if (std::getenv("PJ_SINGER_AIR_LOG"))
      std::fprintf(stderr, "singer air plan: %u phrase at %.2f s, %d notes, %.1f s long, %.2f s after the last: needs %.2f l; a breath of %.2f l in %.2f s (%.2f s of it from the note before); the lungs %.2f -> %.2f -> %.2f%s%s\n",
                   salt_, note_[size_t(p.first)].on, p.count, note_[size_t(p.first + p.count - 1)].off - note_[size_t(p.first)].on, gap, need / 1000, p.airLitres, p.airSecs, stolen, fill, p.fill0, p.fill1,
                   p.fill1 < 0.2 ? " (LOW)" : "", plosive[k] ? " (a plosive breath)" : "");
    fill = p.fill1;
  }
}

std::vector<float> JazzSinger::take(const Phrase& p, const std::vector<double>& vowelMs, const std::vector<double>& restMs,
                                    const std::vector<double>& sungAt, std::vector<double>* vowelAt, double* lead) const {
  const std::vector<double> lenBefore = sungLen_;  // (the rendering before: how long each note's word sounded)
  Synth s{float(kFs)};
  {
    // (the head's resonances, in the voice itself by puhuja's own interface, Synth::setHeadResonance: the six broad
    // resonances render() laid on after the voice. PJ_SINGER_HEAD x, PJ_SINGER_HEAD_DB. A practice's take is without
    // them, as it was. PJ_SINGER_HEAD_OWN=1, or a width of our own, PJ_SINGER_HEAD_Q: render()'s bank as before.)
    static const double kHead = knobD("PJ_SINGER_HEAD", 1), kHeadDb = knobD("PJ_SINGER_HEAD_DB", -4.5);
    if (!headOwn()) s.setHeadResonance(inSong_ && kHeadDb > -90 ? float(std::max(0.0, kHead)) : 0.0f, float(kHeadDb));
  }
  // (the chest apart, PJ_SINGER_CHEST: see chestGain())
  takeChest_.clear();
  if (inSong_ && chestOn()) s.setChestApart(float(chestGain()), float(knobD("PJ_SINGER_CHEST_LP", 500)));
  {
    // (a vowel before m, n, ng: the velum shut until PJ_SINGER_NASAL_LEAD_MS, 60, before the nasal. The voice's own
    // way is speech's, nasal through a share of the vowel's length: "lu-" of "lumière" fell 9 dB through its half
    // second, a held vowel before an m for most of a second. 0: speech's.)
    static const float kNasalLead = float(knobD("PJ_SINGER_NASAL_LEAD_MS", 60));
    s.setSungNasalLead(kNasalLead);
    // (a long vowel's edges: the voice's own way is speech's, shares of the vowel's length: its own shape asked for
    // from 0.3 of it to 0.7, and from 0.68 on a lean toward the consonant after it. On a vowel held 2.4 s the voice
    // took 0.6 s to open into it, the level 6 dB up over them, and sang its last 0.8 s most of the way to the next
    // consonant's place, 6 dB under the vowel (a mezzo's "la" on G4 before an l: the second partial 7 dB down, the
    // fundamental under 2): a bulge on every long note whatever the line asked, and the next note off it. A vowel
    // longer than PJ_SINGER_VOWEL_EDGE_MS, 200, keeps the edges of one that long: 60 ms in, 60 ms out, the lean
    // over its last 65 ms. 0: speech's shares.)
    static const float kVowelEdge = float(knobD("PJ_SINGER_VOWEL_EDGE_MS", 200));
    s.setSungVowelEdges(kVowelEdge);
  }
  if (p.airSecs >= 0) s.setFirstBreath(float(1000 * p.airSecs), float(1000 * p.airLitres), float(1000 * p.holdSecs));  // (planAir)
  // The school (the author, 2026-11-26: the same apparatus, shaped by the tradition). The classical
  // European way: the larynx low, the tract long, dark and round, a vibrato all through the note.
  // The way jazz has from the African traditions: the larynx at speech level (the tract
  // PJ_SINGER_JAZZ_LARYNX cm, -0.5, shorter: brighter, forward, the words' own vowels), the tone
  // straight and locked, the vibrato an ornament late in a note. (The twang of a narrowed
  // epilarynx and the nasal colour: JazzSinger::twang, noseOpen, for blues, gospel and soul.)
  static const float kJazzLarynx = float(knobD("PJ_SINGER_JAZZ_LARYNX", -0.5));
  const bool jazzSchool = speechSchool();
  if (salt_) s.seedNoise(salt_);  // (a second singer: its own breath noise and drift)
  s.seedNose(streamSeed(Stream::kSingerNose, salt_));  // (each singer its own nose: puhuja's LINE_NTREE cells)
  if (gVoiceTry) voice(s, *gVoiceTry, nullptr);
  else voice(s, kVoices[voice_], &tensionMap(voice_), (jazzSchool && !noLevel_ ? kJazzLarynx : iberia_ && !noLevel_ ? iberiaLarynx(*iberia_) : latam_.on() ? float(knobD("PJ_LATAM_LARYNX", 1)) * latam_.m.larynxCm : zh_.kind && !noLevel_ ? zh_.larynx /* (Mandarin: the Chinese manner's forward placement, src/sing_zh.h) */ : russian_ && !noLevel_ ? russian_->larynxCm /* (the Russian choir's and romance's darker placement: src/sing_russian.h) */ : 0.0f) + (reg_ ? reg_->dLarynx : 0.0f) /* (the delivery's larynx: src/sing_registers.h) */,
                 throat(), noseOpen() + (reg_ ? reg_->dNose : 0.0f), reg_ && reg_->dTwang > 0 ? (twang() > 0 ? std::min(twang(), double(reg_->dTwang)) : double(reg_->dTwang)) : twang());  // (twang: an area, the narrower wins)
  // (a delivery's growl: the false folds' swing at half the pitch, as alternate cycles strong and weak: src/sing_registers.h)
  if (!gVoiceTry && reg_ && reg_->dGrit > 0) s.setDiplo(float(subOf(kVoices[voice_]) + reg_->dGrit));
  // (another language: a phrase is sung from its first vowel on, as puhuja learns it)
  if (!lyr_.empty() && lang_ != LyricLang::kEnglish) s.setEnglish(false), s.setSungPhrase(false);
  if (earOff_) s.setPitchControl(0.0f, 0.5f);  // (the intonation practice: nothing corrected by ear)
  if (fmt_ && (fmt_->force || fmt_->record)) s.setShapeProbe(&fmt_->probe);  // (the resonance aims' practice: src/sing_formant.h)
  // (words read by puhuja's German or Italian reader, src/lyrics.h: the language's own settings on the voice, as
  // its reader puts them: a clear l, its p t k, German's ü)
  // (Latin: the Italian reader's settings for the Italian way, the German reader's for the German)
  if (!lyr_.empty() && (lang_ == LyricLang::kGerman || lang_ == LyricLang::kItalian || lang_ == LyricLang::kFrench || lang_ == LyricLang::kLatin))
    for (const LyricSyl& l : lyr_)
      if (!l.nucleusArt.empty()) {
        const char* code = lang_ == LyricLang::kLatin ? (latinDiction() == LatinDiction::kItalianate ? "it" : "de")
                           : lang_ == LyricLang::kGerman ? "de" : lang_ == LyricLang::kFrench ? "fr" : "it";
        if (const puhuja::Language* L = puhuja::findLanguage(code)) puhuja::languageSetup(*L, s);
        break;
      }
  if (!lyr_.empty() && lyricIberian(lang_)) iberianSetup(lang_, s);  // (Spanish, Portuguese: src/lyrics_iberian.h)
  if (!lyr_.empty() && lang_ == LyricLang::kHindi) hindiSetup(s);  // (src/lyrics_hindi.h)
  if (!lyr_.empty() && lyricRussian(lang_)) russianSetup(lang_, s);  // (Russian, Church Slavonic: src/lyrics_russian.h)
  if (!lyr_.empty() && lyricWestAfrican(lang_)) westAfricanSetup(lang_, s);  // (Bambara, Yoruba, Wolof: src/lyrics_westafrican.h)
  if (reg_ && reg_->flips > 0) s.setPitchSpeed(registerPitchSpeed());  // (a part with flips between the registers: its leaps not glided, src/sing_registers.h)
  if (!lyr_.empty() && lang_ == LyricLang::kMandarin) mandarinSetup(s);  // (src/lyrics_zh.h)
  if (!lyr_.empty() && lyricArabic(lang_)) arabicSetup(lang_, s);  // (src/lyrics_arabic.h)
  if (!lyr_.empty() && lang_ == LyricLang::kJapanese) japaneseSetup(s);  // (src/lyrics_ja.h)
  if (!lyr_.empty() && lyricBantu(lang_)) bantuSetup(lang_, s);  // (Zulu, Xhosa, Sotho, Swahili: src/lyrics_bantu.h)
  std::vector<int> keys;
  for (int i = p.first; i < p.first + p.count; ++i) keys.push_back(note_[i].key);
  std::sort(keys.begin(), keys.end());
  const int base = keys[keys.size() / 2];
  s.setBaseF0(float(440 * std::exp2((base - 69) / 12.0)));
  static const double kLevelLo = knobD("PJ_SINGER_LEVEL_LO", 0.6), kLevelHi = knobD("PJ_SINGER_LEVEL_HI", 1.4);
  std::vector<int> ncons(p.count, 0);
  // (the consonant that closed the note before with no rest after it: the voice joins it with an equal one that
  // begins this note into one long sound of the note before, "ter-ra", "Deus Sabaoth"; this note then has one sound
  // fewer before its vowel. Counted as its own, the vowel was not found: the note without its level, its line's
  // points and its karaoke syllable. PJ_SINGER_JOINED_CONS=0: counted, as before.)
  bool closedBy = false;
  Ph closer = Ph::Stop;
  // The way into each note from the one before, or from silence (practised).
  std::vector<Way> way(p.count);
  std::vector<int> wayDir(p.count, 1);  // (which way its aim past the note counts: down after a step down, else up)
  // (trial knobs: how much of a practised note's breath, as a power, and of its mouth opening is used)
  static const double kRowPress = knobD("PJ_SINGER_ROW_PRESS", 1), kRowOpen = knobD("PJ_SINGER_ROW_OPEN", 1);
  std::vector<char> hasWay(p.count, 0);
  std::vector<const SingerTrim*> noteRow(p.count, nullptr), levelRow(p.count, nullptr);
  // What of the practice is used in a song (PJ_SINGER_TABLE). 1, the default: only how loud each note comes out
  // on each vowel sung plainly, which evens the vowels after the voice. 2: also each note's pitch trim, breath
  // and mouth opening and the intervals' ways. Those are practised on half-second notes; on a song's short ones
  // every one of them put the soprano out of tune (median miss 3.5 c without, 13 c with; 2026-11-26).
  static const int kTable = int(knobD("PJ_SINGER_TABLE", 1));
  // The ways alone (PJ_SINGER_WAYS 1; the author, 2026-11-27: "the singers for voice-lead could practice intervals
  // and slurs"): practised at a song's note lengths, slurred and with a consonant, up and down, and so are a note
  // sung again and a note begun after a rest; each by the length of the note arrived at. A way is where the
  // voice aims at first, past the note or short of it, and for how long: a long note comes on half a semitone
  // under its pitch and is 100 ms in getting there, a short one does not.
  static const bool kWays = knobD("PJ_SINGER_WAYS", 0) > 0;
  for (int j = 0; j < p.count; ++j) {
    const bool anew = j == 0 || restMs[j - 1] > 1;
    const int step = anew ? 0 : note_[p.first + j].key - note_[p.first + j - 1].key;
    const char c = syl_[p.first + j].cons[0];
    const int kind = anew ? 2 : c == 0 || c == 'l' || c == 'w' || c == 'j' ? 0 : 1;
    if (kind == 0 && step == 0) continue;  // (the same note held on)
    wayDir[j] = step < 0 ? -1 : 1;
    if (tryWay_) {  // (the practice: the way tried, into the note it is tried on)
      if (j == tryWayAt_) { way[j] = *tryWay_; hasWay[j] = 1; }
    } else if (!plain_ && practised() && (kWays || (kTable >= 2 && kind < 2 && step != 0)))
      hasWay[j] = wayOf(voice_, kind, note_[p.first + j - (anew ? 0 : 1)].key, step, vowelMs[j], &way[j]);
  }
  for (int j = 0; j < p.count; ++j) {
    const SungNote& n = note_[p.first + j];
    const Syllable& y = syl_[p.first + j];
    s.setWord(j + 1);
    bool first = true;
    // Stress is more than breath (the author, 2026-11-26): a weighted syllable has a slightly
    // crisper consonant, a small scoop up into its pitch, its vowel pure and whole; an unweighted
    // one a softer consonant and a vowel relaxed towards the neutral one (PJ_SINGER_REDUCE, 0.35
    // of the way), and it gives a little of its time away at a word's end.
    const double wt = weight_[p.first + j];
    // (words sung: this note's syllable, its consonants if it begins it; a melisma's note none)
    const LyricSyl* lyr = !lyr_.empty() && syllOf_[size_t(p.first + j)] >= 0 ? &lyr_[size_t(syllOf_[size_t(p.first + j)])] : nullptr;
    const bool lyrNew = lyr && newSyl_[size_t(p.first + j)], lyrLast = lyr && lastOfSyl_[size_t(p.first + j)];
    std::vector<Ph> onset;
    // (a lyric sound's articulation, src/lyrics.h: where and how puhuja's reader makes it, under the singer's own
    // timing and level)
    auto articulate = [](Synth::Shape* sh, const std::vector<Synth::Shape>& art, size_t i, size_t n) {
      if (art.size() != n || i >= n) return;
      const Synth::Shape& a = art[i];
      static const float kNasalV = float(knobD("PJ_SINGER_NASAL_VOWEL", 1));
      sh->place = a.place, sh->shapeAs = a.shapeAs, sh->shapeMix = a.shapeMix, sh->acScale = a.acScale, sh->nasal = a.nasal > 0 ? a.nasal * kNasalV : a.nasal;
      sh->affricate = a.affricate, sh->affricateLen = a.affricateLen, sh->trill = a.trill;
      sh->level *= a.level;
      if (a.ms > 0) sh->ms = a.ms;  // (a sound with a length of its own: the one tap of ɾ, the trill's two; src/lyrics_iberian.h)
    };
    if (lyr) {
      if (lyrNew) onset = lyr->onset;
    } else {
      for (char c : y.cons)
        if (c) onset.push_back(phOf(c));
    }
    for (size_t ci = 0; ci < onset.size(); ++ci) {
      const Ph c = onset[ci];
      Synth::Shape cs;
      cs.level = float(1 + 0.25 * (wt - 0.4));
      // (the closure held a little longer before a weighted syllable: the pressure builds behind it)
      if (speechSchool()) cs.length = float(1 + 0.3 * std::clamp(wt - 0.4, -0.3, 0.6));
      if (lyr) articulate(&cs, lyr->onsetArt, ci, lyr->onset.size());
      // (the diction's lengths, the singer's and not the speaker's (SingerDesign.md 8.1, 8.3; 17 step 4): the
      // voiced consonants that carry the pitch, m n ng l, x the style's cons_sung_x, sung on (the classical files
      // 1.3), and the hisses, s sh f th, x cons_hiss_x (0.75); the speech-level school's 1 and 1. Words sung only.
      // PJ_SINGER_CONS_SUNG_X, PJ_SINGER_CONS_HISS_X: those for every style.)
      if (lyr) {
        static const double kSungK = knobD("PJ_SINGER_CONS_SUNG_X", -1), kHissK = knobD("PJ_SINGER_CONS_HISS_X", -1);
        const SingerStyleRow& dr = style_ == kAuto ? kSingerStyles[kRomantic] : styleRow();
        const double sungX = (kSungK > 0 ? kSungK : dr.consSungX) * delivery().cons, hissX = (kHissK > 0 ? kHissK : dr.consHissX) * delivery().cons;  // (x the delivery's: declamatory long, silky short)
        if (c == Ph::M || c == Ph::N || c == Ph::NG || c == Ph::L) cs.length *= float(sungX);
        else if (c == Ph::S || c == Ph::SH || c == Ph::F || c == Ph::TH) cs.length *= float(hissX);
      }
      if (consFit_.size() == size_t(p.count) && consFit_[size_t(j)] < 1) cs.length *= float(consFit_[size_t(j)]);  // (crowded: quicker, sing())
      // (a uvular r carried over to this syllable before its nasal, "pour m'enfuir": at the soft palate, as at a
      // syllable's end below, PJ_SINGER_UVULAR_NASAL_X)
      {
        static const float kUvNasal = float(knobD("PJ_SINGER_UVULAR_NASAL_X", 0) /* was 0.60, a way round a burst that came of the pause that outlasted itself (src/puhuja/CHANGES.md 2026-12-08); with that mended the r stays at its own place */);
        if (kUvNasal > 0 && c == Ph::ZH && cs.place >= 0 && cs.place < kUvNasal && ci + 1 < onset.size() &&
            (onset[ci + 1] == Ph::M || onset[ci + 1] == Ph::N || onset[ci + 1] == Ph::NG))
          cs.place = kUvNasal;
      }
      s.shapeNext(cs);
      s.push(c, first);
      first = false;
      static const bool kJoined = knobD("PJ_SINGER_JOINED_CONS", 1) > 0;
      if (!(kJoined && ci == 0 && closedBy && c == closer) && !(c == Ph::Stop && lyr && lyricArabic(lang_))) ++ncons[j];  // (Arabic's glottal stop is a silence with no label of the note's: not counted before the vowel, src/lyrics_arabic.h)
    }
    closedBy = false;
    Synth::Shape sh;
    sh.level = float((kLevelLo + (kLevelHi - kLevelLo) * std::pow(n.vel / 127.0, 1.5)) * (1 + 0.15 * std::clamp(double(n.accent), -1.0, 1.0)));
    // (the note as practised on this vowel: how far off it lands, the breath it takes, the vowel opened)
    const SingerTrim* row = (!plain_ && practised()) ? noteOf(voice_, n.key, y.nucleus) : nullptr;
    const SingerTrim* nt = tryNoteSet_ ? tryNote_ : kTable >= 2 ? row : nullptr;
    noteRow[j] = nt;
    levelRow[j] = tryNoteSet_ || kTable < 1 ? nullptr : row;
    static const float kTrimX = float(knobD("PJ_SINGER_TRIM_X", 1));
    const float trim = nt ? nt->cents * (tryNoteSet_ ? 1.0f : kTrimX) : 0.0f;
    const float st = float(n.key - base) + (n.cents + trim) / 100 + (hind_ ? hind_->carry(p.first + j) : 0.0f) + (tarab_ ? tarabCarry(*tarab_, p.first + j) / 100 : 0.0f) /* (a slide's arrival: src/sing_tarab.h) */;  // (a raga's singer: one asked pitch through joined notes, src/sing_hindustani.h)
    // (the stress scoop is the style's, stress_scoop_st, where its licence opens the inflection at all, and never
    // over what the style never adds, scoop_most_c; PJ_SINGER_STRESS_SCOOP: that for every style)
    static const double kReduce = knobD("PJ_SINGER_REDUCE", 0.35), kStressKnob = knobD("PJ_SINGER_STRESS_SCOOP", -1);
    const SingerStyleRow& srow = styleRow();
    // (+ the delivery's scoop, singer/deliveries.table: bluesy, soulful, sultry begin a weighted syllable under it)
    const double kStressDip = (srow.licence[kLayerInflection] >= 1 ? (kStressKnob >= 0 ? kStressKnob : double(srow.stressScoopSt)) : 0.0) + delivery().scoop;
    // (10.1, "the backing sings straight under a free lead": a backing note, together(), adds no scoop of its own;
    // Abide with me's hums took 38 each. PJ_SINGER_BACKING_STRAIGHT=0: as the lead's.)
    static const bool kBackStraight = knobD("PJ_SINGER_BACKING_STRAIGHT", 1) > 0;
    const bool backed = kBackStraight && size_t(p.first + j) < backing_.size() && backing_[size_t(p.first + j)];
    if (wt >= 0.7 && kStressDip > 0 && !bentNear(n.on) && !backed) {
      sh.pitchDip = float(kStressDip * wt);  // (semitones under the note at its onset)
      if (srow.scoopMostC > 0) sh.pitchDip = std::min(sh.pitchDip, srow.scoopMostC / 100);
      if (!dry_) added(salt_, n.on, "inflection", "stress-scoop", 100 * sh.pitchDip, "c", "convention");
    }
    auto colour = [&](Ph v) {  // an unweighted syllable's vowel, towards the neutral one
      if (wt >= 0.2 || kReduce <= 0 || v == phOf('@') || lyr) { sh.f1 = sh.f2 = sh.f3 = 0; return; }  // (words: their own vowels)
      const float x = float(kReduce * (1 - wt / 0.2));
      sh.f1 = Synth::tableFormant(v, 0) + x * (Synth::tableFormant(phOf('@'), 0) - Synth::tableFormant(v, 0));
      sh.f2 = Synth::tableFormant(v, 1) + x * (Synth::tableFormant(phOf('@'), 1) - Synth::tableFormant(v, 1));
      sh.f3 = Synth::tableFormant(v, 2) + x * (Synth::tableFormant(phOf('@'), 2) - Synth::tableFormant(v, 2));
    };
    // (the pitch reached 35 ms into the sung part and held to 35 ms before its end: the way to the
    // next note is in the consonant. PJ_SINGER_SCOOP ms: later, a scoop.)
    // (8 ms asked, 2026-11-26: the pitch line rounds what is asked to three or four times its length, so the
    // 35 ms asked before were 120 ms heard: a held note began 80 cents off and slid 100 to 150 cents towards the
    // next one at full voice over its last fifth of a second, a swoop that on a soprano is a screech.)
    static const double kScoop = knobD("PJ_SINGER_SCOOP", 8), kLeave = knobD("PJ_SINGER_LEAVE", 8);
    const double arriveMs = reg_ && registerFlip(*reg_, p.first + j) ? registerFlipMs() : tarab_ && tarabQuick(*tarab_, p.first + j, false) ? kScoop : hasWay[j] ? way[j].arriveMs : kScoop,  // (reg_: a flip has no way, src/sing_registers.h; tarab_: a slide does the way, src/sing_tarab.h)
                 leaveMs = reg_ && j + 1 < p.count && registerFlip(*reg_, p.first + j + 1) ? registerFlipMs() : tarab_ && tarabQuick(*tarab_, p.first + j, true) ? kLeave : j + 1 < p.count && hasWay[j + 1] ? way[j + 1].leaveMs : kLeave;
    auto hold = [&](double ms) {
      sh.sungAt = float(std::min(0.3, arriveMs / std::max(ms, 1.0)));
      sh.sungEndAt = float(std::max(0.6, 1 - leaveMs / std::max(ms, 1.0)));
      // (a flip between the registers: the vowel's pitch and shape stand to 12 ms from the flip, either side: src/sing_registers.h)
      sh.heldFrom = reg_ && registerFlip(*reg_, p.first + j) ? float(std::min(0.2, 12.0 / std::max(ms, 1.0))) : -1.0f;
      sh.heldTo = reg_ && j + 1 < p.count && registerFlip(*reg_, p.first + j + 1) ? float(std::max(0.8, 1 - 12.0 / std::max(ms, 1.0))) : -1.0f;
      // (a step inside a syllable, a melisma's note: the vowel's keyframes stood at a quarter of each note from its
      // ends, so the pitch took the last quarter of the note left and the first of the note come to for its way,
      // 300 ms between two notes of 0.6 s whatever the step, half of it before the beat: a slide where a singer
      // steps. The keyframes now stand PJ_SINGER_STEP_MS, 90, and PJ_SINGER_STEP_ST_MS, 8, more a semitone, 170 at
      // most, apart, PJ_SINGER_STEP_BEFORE, 0.4, of it before the beat. PJ_SINGER_STEP=0: as before.)
      static const bool kStep = knobD("PJ_SINGER_STEP", 1) > 0;
      static const double kStepMs = knobD("PJ_SINGER_STEP_MS", 90), kStepSt = knobD("PJ_SINGER_STEP_ST_MS", 8), kStepBefore = knobD("PJ_SINGER_STEP_BEFORE", 0.4);
      // (a new syllable begun on its vowel straight after the vowel before, no consonant between, a hiatus: "O a-bide",
      // "Thou a-": its step has nothing to hide in, and is timed as a melisma's, the pitch reached and left there
      // (Shape::sungAt, sungEndAt) and not the vowel's shape. PJ_SINGER_HIATUS_STEP=0: the consonants' 8 ms ways, as
      // before.)
      static const bool kHiatusStep = knobD("PJ_SINGER_HIATUS_STEP", 1) > 0;
      auto hiatusAt = [&](int k) {
        if (!kHiatusStep || lyr_.empty() || k <= 0 || k >= p.count) return false;
        const int s1 = syllOf_[size_t(p.first + k)], s0 = syllOf_[size_t(p.first + k - 1)];
        return s1 >= 0 && s0 >= 0 && s1 != s0 && newSyl_[size_t(p.first + k)] && lyr_[size_t(s1)].onset.empty() && lyr_[size_t(s1)].lead.empty() &&
               lyr_[size_t(s0)].coda.empty();
      };
      auto stepInto = [&](int k, bool hiatus = false) {  // the way's length into the phrase's note k, a melisma's step; 0: not one
        if (!kStep || hind_ || k <= 0 || k >= p.count || restMs[k - 1] > 1) return 0.0;
        const int semis = std::abs(note_[p.first + k].key - note_[p.first + k - 1].key);
        if (semis == 0) return 0.0;
        const bool inSyllable = hiatus || (!lyr_.empty() ? syllOf_[size_t(p.first + k)] >= 0 && !newSyl_[size_t(p.first + k)] : syl_[p.first + k].cons[0] == 0);
        if (!inSyllable || (tarab_ && tarabQuick(*tarab_, p.first + k, false))) return 0.0;
        // (what the style never adds: a step over a minor third no longer than its step_most_ms, 80 in the classical
        // school's styles, "zero glides over a minor third longer than 80 ms" (SingerDesign.md 13); it was 122 ms for
        // a major third and 170 from a minor seventh on. PJ_SINGER_STEP_CAP=0: no limit.)
        static const bool kCap = knobD("PJ_SINGER_STEP_CAP", 1) > 0;
        const double w = std::min(170.0, kStepMs + kStepSt * semis);
        // (the owner, 2026-12-09, on the minor third left slower than the larger steps: "let's make the minor third the
        // to go in 76 ms so that it is a little faster than 80 ms": step_third_ms; and each semitone under it
        // step_less_ms, 4, less again, a whole tone 72, a semitone 68. PJ_SINGER_STEP_SMALL=0: those three as before,
        // 98 to 114 ms.)
        static const bool kSmall = knobD("PJ_SINGER_STEP_SMALL", 1) > 0;
        const SingerStyleRow& sr = styleRow();
        if (kCap && semis > 3 && sr.stepMostMs > 0) return std::min(w, double(sr.stepMostMs));
        if (kCap && kSmall && semis <= 3 && sr.stepThirdMs > 0) return std::min(w, double(sr.stepThirdMs - sr.stepLessMs * float(3 - semis)));
        return w;
      };
      if (sh.heldFrom < 0)
        if (const double w = stepInto(j); w > 0) {
          sh.heldFrom = float(std::min(0.25, (1 - kStepBefore) * w / std::max(ms, 1.0)));
          if (!dry_) {
            char what[24];
            std::snprintf(what, sizeof what, "step-%d", std::abs(note_[p.first + j].key - note_[p.first + j - 1].key));
            added(salt_, note_[p.first + j].on, "inflection", what, w, "ms", "convention");
          }
        }
      if (sh.heldTo < 0)
        if (const double w = stepInto(j + 1); w > 0) sh.heldTo = float(std::max(0.75, 1 - kStepBefore * w / std::max(ms, 1.0)));
      if (sh.heldFrom < 0 && hiatusAt(j))
        if (const double w = stepInto(j, true); w > 0) {
          sh.sungAt = float(std::min(0.3, std::max(arriveMs, (1 - kStepBefore) * w) / std::max(ms, 1.0)));
          if (!dry_) {
            char what[24];
            std::snprintf(what, sizeof what, "hiatus-step-%d", std::abs(note_[p.first + j].key - note_[p.first + j - 1].key));
            added(salt_, note_[p.first + j].on, "inflection", what, w, "ms", "convention");
          }
        }
      if (sh.heldTo < 0 && hiatusAt(j + 1))
        if (const double w = stepInto(j + 1, true); w > 0) sh.sungEndAt = float(std::max(0.6, 1 - std::max(leaveMs, kStepBefore * w) / std::max(ms, 1.0)));
    };
    // (the plucked bass's "m": the note rings on with the mouth closed, longer than a word's closing consonant)
    const double codaMs = lyr ? (lyrLast && !lyr->coda.empty() ? std::min(lyr->codaMs > 0 ? double(lyr->codaMs) /* (a geminate held: src/lyrics_finnic.h) */ : 70.0 * double(lyr->coda.size()), 0.45 * vowelMs[j]) : 0.0)
                        : !y.coda ? 0 : bassSyl_ && y.coda == 'm' ? std::min(220.0, 0.45 * vowelMs[j]) : std::min(90.0, 0.3 * vowelMs[j]);
    // (a sinalefa's first vowel, src/lyrics.h LyricSyl::lead: short on the note's beat and at its pitch, before the
    // syllable's own vowel, out of whose time it comes: PJ_SINGER_LEAD_MS 70, a quarter of the vowel at most)
    double leadMs = 0;
    if (lyr && lyrNew && !lyr->lead.empty()) {
      static const double kLeadMs = knobD("PJ_SINGER_LEAD_MS", 70);
      const double each = std::min(kLeadMs, 0.25 * (vowelMs[j] - codaMs) / double(lyr->lead.size()));
      for (size_t li = 0; li < lyr->lead.size(); ++li) {
        Synth::Shape ls = sh;
        ls.ms = float(each);
        ls.sungAt = 0.1f, ls.sungEndAt = 0.9f;
        articulate(&ls, lyr->leadArt, li, lyr->lead.size());
        s.shapeNext(ls); s.setPitch(st); s.setPitchEnd(st);
        s.push(lyr->lead[li], first);
        first = false;
        leadMs += each;
      }
    }
    if (lyr) {  // (words sung: the syllable's vowel; a diphthong turns at 60 % of its last note, its earlier ones on the first vowel)
      const bool two = lyr->nucleus.size() >= 2 && lyrLast;
      const Ph v0 = lyr->nucleus.front();
      sh.ms = float((two ? (lyr->turnAt > 0 ? double(lyr->turnAt) : 0.6) : 1.0) * (vowelMs[j] - codaMs - leadMs));  // (turnAt: Mandarin's belly vowel, src/lyrics_zh.h)
      hold(sh.ms);
      colour(v0);
      const Synth::Shape bare = sh;
      articulate(&sh, lyr->nucleusArt, 0, lyr->nucleus.size());
      // (French's nasal vowels in the classical school, the owner's note, 2026-12-08: "classical singers raise the
      // soft palate as much as possible, using minimal, brief nasal coupling only at the very end of nasal vowels":
      // the port held at PJ_SINGER_FR_NASAL_HOLD, 0.3, of the vowel's own through the note, and opened to the whole
      // over the syllable's last PJ_SINGER_FR_NASAL_LATE_MS, 180 (a third of the note at most; a melisma's earlier
      // notes: held throughout). Chanson, pop and jazz keep the velum down through the vowel, as spoken.
      // PJ_SINGER_FR_NASAL_HOLD=1: so in every school.)
      if (sh.nasal > 0.05f && lang_ == LyricLang::kFrench && throat() > 0) {
        static const float kHold = float(knobD("PJ_SINGER_FR_NASAL_HOLD", 0.3)), kLate = float(knobD("PJ_SINGER_FR_NASAL_LATE_MS", 180));
        if (kHold < 1) {
          sh.nasalHold = kHold;
          sh.nasalLateMs = lyrLast ? float(std::min(double(kLate), vowelMs[j] / 3)) : 0.0f;
        }
      }
      s.shapeNext(sh); s.setPitch(st); s.setPitchEnd(st);
      s.push(v0, first);
      if (two) {
        sh = bare;
        sh.ms = float((lyr->turnAt > 0 ? 1 - double(lyr->turnAt) : 0.4) * (vowelMs[j] - codaMs - leadMs));
        hold(sh.ms);
        articulate(&sh, lyr->nucleusArt, 1, lyr->nucleus.size());
        s.shapeNext(sh); s.setPitch(st); s.setPitchEnd(st);
        s.push(lyr->nucleus[1], false);
      }
    } else if (y.nucleus == 'W') {  // "ow": ah closing to oo (a brass fall-off, a mute closing)
      sh.ms = float(0.55 * (vowelMs[j] - codaMs));
      hold(sh.ms);
      s.shapeNext(sh); s.setPitch(st); s.setPitchEnd(st);
      s.push(Ph::AA, first);
      sh.ms = float(0.45 * (vowelMs[j] - codaMs));
      hold(sh.ms);
      s.shapeNext(sh); s.setPitch(st); s.setPitchEnd(st);
      s.push(Ph::U, false);
    } else if (y.nucleus == 'Y') {  // "oy": o, then ee
      sh.ms = float(0.55 * (vowelMs[j] - codaMs));
      hold(sh.ms);
      s.shapeNext(sh); s.setPitch(st); s.setPitchEnd(st);
      s.push(Ph::AO, first);
      sh.ms = float(0.45 * (vowelMs[j] - codaMs));
      hold(sh.ms);
      s.shapeNext(sh); s.setPitch(st); s.setPitchEnd(st);
      s.push(Ph::I, false);
    } else if (y.nucleus == 'E') {  // the diphthong: its first part 60 %
      sh.ms = float(0.6 * (vowelMs[j] - codaMs));
      hold(sh.ms);
      colour(Ph::E);
      s.shapeNext(sh); s.setPitch(st); s.setPitchEnd(st);
      s.push(Ph::E, first);
      sh.ms = float(0.4 * (vowelMs[j] - codaMs));
      hold(sh.ms);
      colour(Ph::I);
      s.shapeNext(sh); s.setPitch(st); s.setPitchEnd(st);
      s.push(Ph::I, false);
    } else {
      sh.ms = float(vowelMs[j] - codaMs);
      hold(sh.ms);
      if (y.nucleus != 'l' && y.nucleus != 'n' && y.nucleus != 'm') colour(phOf(y.nucleus));
      s.shapeNext(sh); s.setPitch(st); s.setPitchEnd(st);
      s.push(phOf(y.nucleus), first);
    }
    if (lyr) {  // (words sung: the closing consonants at the syllable's last note)
      if (lyrLast)
        for (size_t ci = 0; ci < lyr->coda.size(); ++ci) {
          const Ph cph = lyr->coda[ci];
          Synth::Shape c;
          c.ms = float(codaMs / double(lyr->coda.size()));
          c.level = sh.level;
          articulate(&c, lyr->codaArt, ci, lyr->coda.size());
          closedBy = true, closer = cph;
          // (a uvular r closing the syllable straight into a nasal, "pour m'enfuir", "par nous": made at the soft
          // palate, PJ_SINGER_UVULAR_NASAL_X 0.60 of the tract, not at the uvula's 0.54. With the narrowing behind
          // the velum's port (0.55) the nasal's opening port set off a burst in the voice 4000 times its usual
          // size, some 30 ms long (the owner, 2026-12-07, on Après un rêve at 1:06: "some unfortunate event ...
          // probably an Inf or a very large value"); 0.58 still 40 times, 0.60 none. A way round, not the cure:
          // that is in src/puhuja's tract, open. Also across a short silence between the two (a 50 ms one did not
          // stop the burst). 0: the uvula's place.)
          {
            static const float kUvNasal = float(knobD("PJ_SINGER_UVULAR_NASAL_X", 0) /* was 0.60, a way round a burst that came of the pause that outlasted itself (src/puhuja/CHANGES.md 2026-12-08); with that mended the r stays at its own place */);
            const int next = p.first + j + 1;
            if (kUvNasal > 0 && ci + 1 == lyr->coda.size() && cph == Ph::ZH && c.place >= 0 && c.place < kUvNasal && j + 1 < p.count && restMs[j] <= 150 &&
                syllOf_[size_t(next)] >= 0 && newSyl_[size_t(next)]) {
              const LyricSyl& nx = lyr_[size_t(syllOf_[size_t(next)])];
              if (!nx.onset.empty() && (nx.onset[0] == Ph::M || nx.onset[0] == Ph::N || nx.onset[0] == Ph::NG)) c.place = kUvNasal;
            }
          }
          s.shapeNext(c);
          s.push(cph, false);
        }
    } else if (y.coda) {
      Synth::Shape c;
      c.ms = float(codaMs);
      c.level = sh.level;
      s.shapeNext(c);
      s.push(phOf(y.coda), false);
    }
    if (restMs[j] > 1) {  // (a rest inside the phrase: 15 ms pauses)
      s.setWord(0);
      for (int q = int(std::lround(restMs[j] / 15.0)); q > 0; --q) s.push(Ph::Stop);
      if (std::lround(restMs[j] / 15.0) > 0) closedBy = false;
    }
  }
  // The phrase's end is told to the voice: a short silence after the last note (PJ_SINGER_END_STOPS x 15 ms, 6).
  // Without it the voice's sound ended at the last sound's last shape point, three quarters through it: every
  // phrase's last note (or its closing consonant) was cut there at full voice, a quarter short (found 2026-12-06
  // after the owner heard phrases ending "in an accidental 'p'": a 2 s last note sounded 1.39 s). 0: as before.
  {
    static const int kEndStops = int(knobD("PJ_SINGER_END_STOPS", 6));
    if (kEndStops > 0) s.setWord(0);
    for (int q = 0; q < kEndStops; ++q) s.push(Ph::Stop);
  }
  s.finish();
  // The director's drama, hairpins and vibrato (the notes' cues), as the voice's expression line:
  // the breath's pressure and the vibrato over the phrase's time. sungAt: when each note's sung
  // part begins in the sound (known from the rendering before; none: no expression yet).
  wantOf_.assign(size_t(p.count), std::nan(""));
  std::vector<std::pair<double, float>> breathGain;  // (the delivery's breath taken back, at the points' times: registerShape)
  if (!sungAt.empty()) {
    static const double kDramaDb = knobD("PJ_SINGER_DRAMA_DB", 14);
    std::vector<Synth::Expr> ex;
    // (the intonation as practised, src/singerintone_data.h: the classical schools'; applied at each point below)
    const std::vector<const SingerIntoneRow*> intone = jazzSchool || gVoiceTry ? std::vector<const SingerIntoneRow*>() : intoneRows(kVoices[voice_].name);
    // (the voice's own angle at the line's last point, turns: it adds up its rate line from the sound's first
    // sample, straight lines between the points, the first held before it; kept here for a meeting's wheel)
    double angle = 0;
    auto put = [&](const Synth::Expr& e) {
      angle += ex.empty() ? e.vibHz * e.t : 0.5 * (ex.back().vibHz + e.vibHz) * (e.t - ex.back().t);
      ex.push_back(e);
      // (PJ_SINGER_EXPR_TRACE=1: every point sent to the voice, in the phrase's time)
      static const bool kExprTrace = knobD("PJ_SINGER_EXPR_TRACE", 0) > 0;
      if (kExprTrace)
        std::fprintf(stderr, "exprtrace %.3f press %.3f vib %.1f cents %.1f open %.3f adduct %.3f neutral %.3f front %.3f tall %.3f tilt %.2f thin %.2f squeeze %.2f cover %.2f ring %.2f nasal %.3f\n",
                     e.t, e.press, e.vibCents, e.cents, e.open, e.adduct, e.neutral, e.front, e.tall, e.tilt, e.thin, e.squeeze, e.cover, e.ring, e.nasal);
    };
    static const bool kMeetLog = knobD("PJ_SINGER_MEET_LOG", 0) > 0;
    // (the level's dB as pressure: the voice's amplitude goes about as pressure^1.5)
    static const double kWeightDb = knobD("PJ_SINGER_WEIGHT_DB", 3);
    static const double kPulseDb = knobD("PJ_SINGER_PULSE_DB", 1.5);
    static const double kReduceX = knobD("PJ_SINGER_REDUCE", 0.35);
    const bool scat = speechSchool();
    // (level: the director's, 0 .. 1; w: the syllable's weight, 0.4 the plain middle)
    auto press = [](double level, double w) { return float(std::exp(kLn10 * ((kDramaDb * (level - 0.5) + kWeightDb * (w - 0.4)) / 20 / 1.5))); };
    // The key's velocity as the singer's effort (2026-12-05): before, a note's velocity reached only its Shape's level,
    // which on the line tract is not the lungs' (puhuja: the cascade's amplitude), so a part at 20 sang as one at 127
    // (-play, the same line: -17.7 dB at every velocity; the choir 15 dB from 20 to 100). The breath's pressure is
    // now moved by PJ_SINGER_VEL_DB (20) of the voice's level from velocity 16 to 127 on (v / 127)^1.5, none at 90
    // (the level heard and set by ear); the director's drama on top, as before. 0: as before.
    auto velPress = velPressOf;
    // The marks' line through the phrase, as points in the song's time (PJ_SINGER_DYN_ANCHORS, 1; 0: as before,
    // sung() below). A plain note's point is its middle, at the middle one of its own and its neighbours' marks; a
    // note with a written hairpin (SungNote::velEnd) has two, its mark at its beginning and the hairpin's at its end,
    // and the neighbours' middles read its end (before it) and its beginning (after it). The line is straight
    // between the points, level before the first and after the last. Before, the hairpin's whole step was added
    // on top of a line that already moved from the note's middle towards the next note's mark: by the note's end
    // the level stood up to twice the step over its beginning (a long note before a short one), and the next note,
    // without the hairpin's share, began a whole step lower (the owner, 2026-12-14: "loudness ramping up wildly and
    // then the next note is off from the line").
    static const bool kMarkAnchors = knobD("PJ_SINGER_DYN_ANCHORS", 1) > 0 && knobD("PJ_SINGER_DYN_LINE", 1) > 0;
    static const bool kMarkHairpin = knobD("PJ_SINGER_HAIRPIN", 1) > 0;
    auto hairpinOf = [&](size_t k) { return kMarkHairpin && note_[k].velEnd > 0; };
    auto markMidOf = [&](size_t k) {  // (the middle of a note's and its two neighbours' velocities, a hairpin's nearer end)
      const double v = note_[k].vel, vPrev = k > 0 ? (hairpinOf(k - 1) ? note_[k - 1].velEnd : note_[k - 1].vel) : v, vNext = k + 1 < note_.size() ? note_[k + 1].vel : v;
      return std::max(std::min(vPrev, v), std::min(std::max(vPrev, v), vNext));
    };
    std::vector<std::pair<double, double>> markLine;  // (the song's time, the mark's dB)
    if (kMarkAnchors && p.count > 1)
      for (int j = 0; j < p.count; ++j) {
        const size_t k = size_t(p.first + j);
        const SungNote& m = note_[k];
        auto point = [&](double t, double db) { markLine.push_back({markLine.empty() ? t : std::max(t, markLine.back().first), db}); };
        if (hairpinOf(k)) point(m.on, markDb(m.vel)), point(m.off, markDb(m.velEnd));
        else point(0.5 * (m.on + m.off), markDb(markMidOf(k)));
      }
    auto markLineAt = [&](double song) {
      if (song <= markLine.front().first) return markLine.front().second;
      for (size_t q = 1; q < markLine.size(); ++q)
        if (song < markLine[q].first) {
          const double x = (song - markLine[q - 1].first) / std::max(1e-3, markLine[q].first - markLine[q - 1].first);
          return markLine[q - 1].second + std::clamp(x, 0.0, 1.0) * (markLine[q].second - markLine[q - 1].second);
        }
      return markLine.back().second;
    };
    double carried = 0.4;  // the weight the breath is at, at the end of the syllable before
    for (int j = 0; j < p.count; ++j) {
      const SungNote& n = note_[p.first + j];
      if (sungAt[j] < 0) continue;
      const double len = vowelMs[j] / 1000, t0 = sungAt[j];
      double depth, delay, hz;
      bool quicken, straight;
      vibOf(p.first + j, len, &depth, &delay, &hz, &quicken, &straight);
      static const double kStraightGrow = std::max(0.05, knobD("PJ_SINGER_STRAIGHT_GROW", 0.45));
      static const bool kStraightLog = knobD("PJ_SINGER_STRAIGHT_LOG", 0) > 0;
      if (kStraightLog && straight && depth > 0)
        std::fprintf(stderr, "singer straight: %.2f s, %.2f s long, plain for %.2f s (a quarter %.2f s)%s%s\n", n.on, len, delay, n.beatLen,
                     n.phraseEnd ? ", a phrase's end" : "", quicken ? ", quickening" : "");
      static const double kQuickFrom = knobD("PJ_SINGER_VIB_QUICKEN_FROM", 0.7), kQuickS = std::max(0.05, knobD("PJ_SINGER_VIB_QUICKEN_S", 0.6));
      // (a meeting with another singer on this note, JazzSinger::meet: the wheel that draws this vibrato's rate)
      const Meet* mt = nullptr;
      for (const Meet& m : meets_)
        if (m.note == p.first + j) mt = &m;
      // (A voice's vibrato is not a machine's: its rate wanders within a few pulses (the wheel's body,
      // src/vibwheel.h), so its phase strays. The author, 2026-12-01, of two singers meeting: "perhaps they don't
      // need to synchronize perfectly but as part of their phase-noisy vibrato"; and on hearing 8 % with a pull
      // of 1.0 against the steady vibratos of before: "half way between after and before would be the best ... for
      // duet singing". So for a singer with a partner 4 % (PJ_SINGER_VIB_WANDER) and half the pull (heard by the
      // author the same day: "good vibrato sync"; these two figures are the ear's, keep them); a singer alone
      // as before, steady (PJ_SINGER_VIB_WANDER_SOLO, 0), not heard with it. The noise is the note's own, the
      // same at every pass of the phrase.)
      static const double kWanderDuet = std::max(0.0, knobD("PJ_SINGER_VIB_WANDER", 0.04)), kWanderSolo = std::max(0.0, knobD("PJ_SINGER_VIB_WANDER_SOLO", 0));
      const double kWander = partnered_ ? kWanderDuet : kWanderSolo;
      VibWheel wheel;
      const bool turned = mt || (kWander > 0 && depth > 0);
      if (turned) {
        wheel.body.rateWander = kWander;
        wheel.body.depthWander = 0;
        wheel.seed(streamSeed(Stream::kSingerWheel, uint32_t(p.first + j), salt_));
      }
      const int steps = std::max(2, int(len / 0.02));
      // How a long note develops (src/jazzsinger.h): which way, from where the play is going.
      static const double kTurn = knobD("PJ_SINGER_TURN", 1);
      const uint32_t rd = draw(salt_, 10, 0, uint32_t(p.first + j));
      // (a piece of a note held over a breath, setScore: the held note's shape goes on through it; it does not
      // develop as a note of its own: with its own swell each 8 s piece of a drone rose 6 dB and fell)
      double devAmp = 0;
      int devKind = 0;  // up, down, swell, dip
      developOf(p.first + j, len, &devAmp, &devKind);
      const double devColour = brightV_[p.first + j] >= 0 ? 1.0 : -1.0;  // (brightening: the mouth opens with it; darkening: it closes)
      const bool directed = n.velEnd > 0 || (n.cued && (std::fabs(n.swell) > 0.03f || std::fabs(n.levelEnd - n.level) > 0.03f));  // (the director, or a written hairpin, shapes this note's level already)
      // (the turn at a very long scat note's beginning)
      // (its chance is the style's, turn_chance and turn_mischief: the scat school's 18 % and 25 %, none in the
      // classical school's styles, which add no pitch; and only where the licence opens the ornaments to improvising)
      const SingerStyleRow& srow = styleRow();
      const bool turn = srow.turnChance > 0 && !perfGrace_ && srow.addedPitch && srow.licence[kLayerOrnament] >= 3 && kTurn > 0 && len >= 1.3 &&
                        (rd >> 12) % 100 < 100 * srow.turnChance + 100 * srow.turnMischief * mischief_[p.first + j] * kTurn;
      const double turnCents = j > 0 && std::abs(n.key - note_[p.first + j - 1].key) == 1 ? 100 : 200;
      if (turn && !dry_) added(salt_, n.on, "ornament", "turn", turnCents, "c", "improvised");
      // A weighted syllable: the breath pressed for it from its consonant on, at its most at its
      // beginning and easing through it. An unweighted one: no new push; it begins on what the
      // syllable before left and eases on, however long its note.
      const double w = weight_[p.first + j];
      const bool push = w >= 0.2 || ex.empty();
      // (no punch: a weighted syllable's pressure is steady and supported, a little eased by its end)
      const double w0 = push ? w : std::min(carried, 0.4), w1 = push ? w - 0.1 * std::max(0.0, w - 0.4) : std::min(w0, 0.15);
      // (the line: L and W read from the part's rows at the song's time, the note's sung part mapped onto its
      // written span; buildLine)
      static const bool kLine = knobD("PJ_SINGER_LINE", 1) > 0;
      const bool lined = kLine && line_.solved() && !noLevel_;
      // The dynamics as practised (SingerDesign.md 5.3; PJ_SINGER_DYN, 1; 0: the old mapping): in the classical
      // schools a voice that has practised (src/singerdyn_data.h) sings a wanted level, not a pressure asked
      // blind. The level wanted: the written mark's step in its piece (markDb, by the key's velocity: nothing
      // absolute, the owner 2026-12-07: "there is nothing absolute about pppp and ffff, they relate to their
      // musical context"), the
      // line's L (PJ_SINGER_DYN_DRAMA, 0.6, x the drama's dB: the level now comes out as asked, where the old
      // mapping returned about half) and the syllable's push W. Mezzo forte itself stays where the voice had
      // it: the level the old mapping's pressure gives on the key. Outside what the voice has on a key (a
      // pianissimo on a top note, a fortissimo at the bottom) the nearest it has: its range closes at the ends.
      static const bool kDyn = knobD("PJ_SINGER_DYN", 1) > 0;
      static const double kDynDrama = knobD("PJ_SINGER_DYN_DRAMA", 0.6);
      // (PJ_SINGER_DYN_RANGE, 0.7, x the marks' steps: at 1 a pp is 18 dB under mezzo forte and a ff 10 over, a
      // trained singer's widest; 0.7 is a first value for a song with a piano, for the ear to move)
      static const double kDynRange = knobD("PJ_SINGER_DYN_RANGE", 0.7);
      // (a syllable's weight in the level: PJ_SINGER_DYN_WEIGHT_DB, 1, dB from the lightest to the heaviest, where
      // the voice held by its own hand had 3 and its compressor halved them. With 3 the level moved up to 2.4 dB
      // from syllable to syllable; the owner, 2026-12-07, on Gute Nacht: "should be more of a continuous line in
      // expression and dynamics, today it is (at least sometimes) just individual stronger notes in volume". The
      // weight stays in the consonants, the length and the vowel's colour; the level is the phrase's.)
      static const double kDynWeightDb = knobD("PJ_SINGER_DYN_WEIGHT_DB", 1), kDynAccent = knobD("PJ_SINGER_DYN_ACCENT", knobD("PJ_SINGER_DYN_LINE", 1) > 0 ? 0.15 : 0.35);
      static const double kDynAnchor = knobD("PJ_SINGER_DYN_ANCHOR", 0.33), kBalance = knobD("PJ_SINGER_BALANCE", 1), kBalanceDb = knobD("PJ_SINGER_BALANCE_DB", 6);
      const std::vector<const SingerDynRow*> dyn = kDyn && lined && !scat ? dynRows(kVoices[voice_].name) : std::vector<const SingerDynRow*>();
      // (mezzo forte on this key: the level the old mapping's pressure gives over the voice's keys, as a straight
      // line through them by the key, PJ_SINGER_DYN_EVEN, 1: the voice even from key to key, where at one
      // pressure neighbours differ by several dB as the partials meet the mouth's resonances; 0: each key's own)
      const double dynMf = mfDb(dyn, n.key);
      // (the squeeze's part of the level on this key as practised, for the registers: src/sing_registers.h SqueezeLoss.
      // The practice itself: nothing paid. A voice whose rows were practised before it: none, the registers' own figures.)
      SqueezeLoss squeezeLossHere;
      const SqueezeLoss* squeezeLoss = nullptr;
      if (practiseLoss_) squeezeLossHere.practise = true, squeezeLoss = &squeezeLossHere;
      else if (reg_) {
        const std::vector<const SingerDynRow*> all = dynRows(kVoices[voice_].name);
        if (!all.empty() && all.front()->mixed > 0) {
          const double key = n.key + n.cents / 100.0;
          size_t hi = 0;
          while (hi < all.size() && all[hi]->key < key) ++hi;
          const SingerDynRow* a = all[hi == 0 ? 0 : hi - 1];
          const SingerDynRow* b = all[std::min(hi, all.size() - 1)];
          const float x = b->key > a->key ? float(std::clamp((key - a->key) / double(b->key - a->key), 0.0, 1.0)) : 0.0f;
          for (int k = 0; k < kSqueezeLossSteps; ++k) squeezeLossHere.db[k] = a->squeeze[k] + x * (b->squeeze[k] - a->squeeze[k]);
          squeezeLossHere.mix = a->mix + x * (b->mix - a->mix);
          squeezeLoss = &squeezeLossHere;
        }
      }
      // (the colour by the level: a voice brightens faster than it grows. Practised, the sound over 1 kHz against
      // under it moved 1 to 6 dB over 40 dB of level; the folds' flow is shelved above PJ_SINGER_COLOUR_HZ, 1200,
      // by PJ_SINGER_COLOUR_DYN, 0.4, dB for each dB the level meant is from the voice's mezzo forte, at most
      // PJ_SINGER_COLOUR_MOST, 10: a soft note rounder, a loud one with more edge. 0: not.)
      static const double kColour = knobD("PJ_SINGER_COLOUR_DYN", 0.4), kColourMost = knobD("PJ_SINGER_COLOUR_MOST", 10);
      double wantNow = 0;  // (the level meant, dB against the voice's mezzo forte: the colour follows it)
      double colourNow = 0;  // (+ an accent's own colour, dB of the shelf: sung())
      auto sung = [&](double song) {  // (the breath's pressure for the level meant at this time of the song)
        const double L = line_.at(LineRow::kLevel, song), W = line_.at(LineRow::kEmphasis, song);
        wantNow = 0, colourNow = 0;
        if (forcePress_ > 0) return forcePress_;
        if (dyn.empty()) return press(L, W) * velPress(n.vel);
        // (the mark in its context: its step from the piece's middle mark, and the middle mark itself only
        // PJ_SINGER_DYN_ANCHOR, 0.33, of its way from mezzo forte, where the voice held by its own hand had
        // it: a soft song is sung at a soloist's level, its marks steps round that)
        // (one note marked apart from its neighbours is an accent, not a new dynamic: the mark is the middle one of
        // the note's and its two neighbours' velocities, and what the note has over or under it counts
        // PJ_SINGER_DYN_ACCENT, 0.35: Gute Nacht's one mp note among pp stood 10 dB over its line)
        const size_t ni = size_t(p.first + j);
        auto midOf = [&](size_t k) {  // (the middle of a note's and its two neighbours' velocities)
          const double v = note_[k].vel, vPrev = k > 0 ? note_[k - 1].vel : v, vNext = k + 1 < note_.size() ? note_[k + 1].vel : v;
          return std::max(std::min(vPrev, v), std::min(std::max(vPrev, v), vNext));
        };
        const double vMid = midOf(ni);
        // (the line of the marks (the owner, 2026-12-13: "singing could be still more about continuous lines of
        // velocity and a huge midi key velocity difference ... more of a color change than a similar velocity change
        // like with a piano"): the marks' middles joined, straight from one note's middle to the next one's within
        // the phrase, so the level moves through a note instead of stepping at its border (PJ_SINGER_DYN_LINE, 1;
        // 0: each note's own, as before); what the note's own velocity has over or under it is an accent: in the
        // level PJ_SINGER_DYN_ACCENT, 0.15 (0.35 before), and in the colour PJ_SINGER_ACCENT_COLOUR, 0.6, dB of the
        // shelf for each dB of it: an accent brighter, a sudden soft note rounder, both near the line's level)
        static const bool kDynLine = knobD("PJ_SINGER_DYN_LINE", 1) > 0;
        double lineDb = markDb(vMid);
        if (kDynLine && p.count > 1) {
          auto mid = [&](size_t k) { return 0.5 * (note_[k].on + note_[k].off); };
          const size_t a = size_t(p.first), b = size_t(p.first + p.count - 1);
          size_t k = ni;
          if (song < mid(ni) && ni > a) k = ni - 1;
          if (song >= mid(k) && k < b) {
            const double x = std::clamp((song - mid(k)) / std::max(1e-3, mid(k + 1) - mid(k)), 0.0, 1.0);
            lineDb = markDb(midOf(k)) + x * (markDb(midOf(k + 1)) - markDb(midOf(k)));
          } else lineDb = markDb(midOf(k));
        }
        // (the line through the phrase's points, a hairpin's two among them: markLine, above; a hairpin's note is on
        // the line by its own marks and has no accent over it)
        const bool anchored = !markLine.empty();
        if (anchored) lineDb = markLineAt(song);
        static const double kAccentColour = knobD("PJ_SINGER_ACCENT_COLOUR", 0.6);
        const double accentDb = !anchored ? markDb(n.vel) - markDb(vMid) : hairpinOf(ni) ? 0.0 : markDb(n.vel) - markDb(markMidOf(ni));
        colourNow = kDynLine ? kAccentColour * kDynRange * accentDb : 0.0;
        double markStep = lineDb - markDb(midVel_) + kDynAccent * accentDb;
        // (a written hairpin through the note (SungNote::velEnd, from the score): its mark moves on through it, the
        // whole way by the note's end. Before, the velocity was the note's beginning only, and a crescendo over one
        // held note came out as the director's swell, up and down again. PJ_SINGER_HAIRPIN=0: not.)
        static const bool kHairpin = knobD("PJ_SINGER_HAIRPIN", 1) > 0;
        if (kHairpin && n.velEnd > 0 && !anchored) {
          const double x = std::clamp((song - n.on) / std::max(0.05, n.off - n.on), 0.0, 1.0);
          markStep += markDb(n.vel + (n.velEnd - n.vel) * x) - markDb(n.vel);
        }
        // (a large step of the marks is more colour than level: past PJ_SINGER_DYN_KNEE, 6, dB from the piece's
        // middle the level takes PJ_SINGER_DYN_OVER, 0.5, of the rest, and the shelf PJ_SINGER_DYN_OVER_COLOUR, 0.6,
        // dB for each dB left out: a ff a voice's edge more than a piano's loudness, a pp rounder rather than gone
        // (the owner, 2026-12-13). PJ_SINGER_DYN_LINE=0: not.)
        static const double kKnee = knobD("PJ_SINGER_DYN_KNEE", 6), kOver = knobD("PJ_SINGER_DYN_OVER", 0.5), kOverColour = knobD("PJ_SINGER_DYN_OVER_COLOUR", 0.6);
        double stepDb = kDynRange * markStep;
        if (kDynLine && std::fabs(stepDb) > kKnee) {
          const double past = std::fabs(stepDb) - kKnee, sign = stepDb > 0 ? 1.0 : -1.0;
          stepDb = sign * (kKnee + kOver * past);
          colourNow += sign * kOverColour * (1 - kOver) * past;
        }
        double want = kDynAnchor * markDb(midVel_) + stepDb + kDynDrama * kDramaDb * (L - 0.5) + kDynWeightDb * (W - 0.4);
        // (and listening: the singer's level against its usual one in the piece does not fall more than
        // PJ_SINGER_BALANCE_DB, 6, under the others' against theirs: where they grow, it grows with them; the
        // soloist is not left under the accompaniment. PJ_SINGER_BALANCE=0: not.)
        if (ni < forwardDb_.size()) want += forwardDb_[ni];  // (the part's role among the voices: an entry alone, the dissonance)
        if (kBalance > 0 && size_t(p.first + j) < heardDb_.size() && heardDb_[p.first + j] > -90 && !(ni < backing_.size() && backing_[ni]))
          want = std::max(want, kDynAnchor * markDb(midVel_) + kBalance * (heardDb_[p.first + j] - kBalanceDb));
        {
          static const bool kTrace = knobD("PJ_SINGER_DYN_TRACE", 0) > 0;
          if (kTrace && (song == n.on + 0.5 * (n.off - n.on) || (n.velEnd > 0 && std::getenv("PJ_SINGER_DYN_TRACE_ALL"))))
            std::fprintf(stderr, "dyntrace %.2f key %d vel %d mark %+.1f L %+.1f W %+.1f heard %+.1f want %+.1f\n", n.on, n.key, n.vel, kDynRange * markStep,
                         kDynDrama * kDramaDb * (L - 0.5), kDynWeightDb * (W - 0.4), size_t(p.first + j) < heardDb_.size() ? heardDb_[p.first + j] - kBalanceDb : -99.0, want - kDynAnchor * markDb(midVel_));
        }
        {  // (PJ_SINGER_DYN_TRACE=2: the level meant at every step of every note, with its parts)
          static const bool kTraceAll = knobD("PJ_SINGER_DYN_TRACE", 0) >= 2;
          if (kTraceAll)
            std::fprintf(stderr, "dynline %.3f note %zu key %d vel %d mark %+.2f L %+.2f W %+.2f want %+.2f\n", song, ni, n.key, n.vel, stepDb, kDynDrama * kDramaDb * (L - 0.5),
                         kDynWeightDb * (W - 0.4), want - kDynAnchor * markDb(midVel_));
        }
        if (latam_.on()) want = latam_.wantDb(want, ni, (song - n.on) / std::max(1e-3, n.off - n.on));  // (the manner's level and range: src/sing_latam.h)
        wantNow = want;
        // (the breath for the level with the colour's shelf on: the shelf changes the level too)
        const float pr = float(dynPress(dyn, n.key, dynMf + want, std::clamp(kColour * want, -kColourMost, kColourMost)));  // (an accent's colour on top: not paid for with less breath, which made it darker)
        if (n.velEnd > 0 && std::getenv("PJ_SINGER_DYN_TRACE_ALL")) std::fprintf(stderr, "dynpress %.2f want %+.2f press %.3f\n", song - n.on, want, pr);
        {  // (PJ_SINGER_DYN_TRACE=2: the breath that level takes, with the mezzo forte it is reckoned from)
          static const bool kTracePress = knobD("PJ_SINGER_DYN_TRACE", 0) >= 2;
          if (kTracePress) std::fprintf(stderr, "dynpr %.3f note %zu key %d mf %+.2f want %+.2f press %.4f\n", song, ni, n.key, dynMf, want, pr);
        }
        return pr;
      };
      const double span = n.off - n.on;
      if (lined && !dyn.empty() && forcePress_ <= 0) {  // (the level meant at the note's middle: the hearing of the level, below)
        sung(n.on + 0.5 * span);
        if (size_t(j) < wantOf_.size()) wantOf_[size_t(j)] = wantNow;
        if (wa_ && size_t(j) < wantOf_.size()) wantOf_[size_t(j)] += westAfricanMidDb(*wa_, p.first + j);  // (the level the manner means there, so that the hearing below keeps it: src/sing_westafrican.h)
      }
      const float rowX = noteRow[j] ? float(std::pow(noteRow[j]->press, kRowPress)) : 1.0f;
      // (the point 60 ms before a new syllable knew the breath and the tension only: the mouth's opening, the colour's
      // shelf, the larynx tube and the folds' closeness stood at nothing there, 5 ms after the note before had them, and
      // the breath and the tension were the new key's at once: a step in the level, the vowel and the pitch at every
      // syllable. The owner, 2026-12-25: "I could hear the volume come in 'steps'", "in the pitch of the singers, too",
      // "the vowel color". PJ_SINGER_JOIN, 3: a syllable sung on from a note leaves from where that note ended, and one
      // after a rest begins in its own colour; 2: the tension at once, 1: the breath too, 0: as before.)
      static const int kJoin = int(knobD("PJ_SINGER_JOIN", 3));
      int bare = -1;  // (the point waiting for the note's first point's colour)
      if (push && (ex.empty() || t0 - 0.06 > ex.back().t)) {
        Synth::Expr e{std::max(0.0, t0 - 0.06), (lined ? sung(n.on - 0.06) : press(n.level, w0) * velPress(n.vel)) * rowX, 0, float(hz)};
        // (the tension known beforehand is there before the note sounds: the intonation as practised, below)
        static const bool kIntone = knobD("PJ_SINGER_INTONE", 1) > 0;
        static const float kIntoneX = float(knobD("PJ_SINGER_INTONE_X", 1));
        if (intoneForce_) e.prior = forceIntone_;
        else if (kIntone && !intone.empty() && !noteRow[j]) e.prior = kIntoneX * float(intoneOf(intone, n.key + n.cents / 100.0, syl_[p.first + j].nucleus, e.press, 0));  // (no shelf at this point)
        if (soul_) soulShape(*soul_, p.first + j, 0, len, n.on, &e);  // (a bend's beginning: src/sing_soul.h)
        if (reg_) registerShape(*reg_, p.first + j, -0.06, len, practiseLoss_ ? forceWant_ : lined ? wantNow : 0.0, &e, nullptr, squeezeLoss);  // (the mechanism it comes from: src/sing_registers.h)
        if (kJoin > 0 && !ex.empty() && e.t - ex.back().t < 0.1) {
          Synth::Expr from = ex.back();
          from.t = e.t, from.vibCents = e.vibCents, from.vibHz = e.vibHz;
          if (soul_) from.cents = e.cents;
          if (kJoin < 2) from.press = e.press;
          if (kJoin < 3) from.prior = e.prior;
          e = from;
        } else if (kJoin > 0) {
          bare = int(ex.size());
        }
        put(e);
      }
      carried = w1;
      for (int q = 0; q <= steps; ++q) {
        // (a note let go at its end: the line's time laid on the note as it really sounded in the rendering
        // before, to its word's end, so that the release ends where the sound does; the voice sings a little
        // shorter than asked)
        const double lenT = lined && size_t(p.first + j) < released_.size() && released_[p.first + j] && lenBefore.size() == size_t(p.count) && lenBefore[j] > 0.05 ? lenBefore[j] : len;
        const double x = double(q) / steps, t = t0 + x * lenT;
        const double pk = std::clamp(double(n.swellPeak), 0.1, 0.9);
        const double bump = x < pk ? std::sin(0.5 * M_PI * x / pk) : std::cos(0.5 * M_PI * (x - pk) / (1 - pk));
        const double level = n.level + (n.levelEnd - n.level) * x + n.swell * bump * bump;
        // (the vibrato grows over 0.2 s from its beginning and eases over the note's last 60 ms; one that
        // quickens is at its depth sooner, and slower at first)
        const double into = x * len - delay;
        // (after a straight start it comes in slowly, a bloom: a sine's half from nothing to its depth)
        const double grow = (straight ? 0.5 - 0.5 * std::cos(M_PI * std::clamp(into / kStraightGrow, 0.0, 1.0)) : std::clamp(into / (quicken ? 0.1 : 0.2), 0.0, 1.0)) *
                            std::clamp((len - x * len) / 0.06, 0.0, 1.0);
        double hzNow = quicken ? hz * (kQuickFrom + (1 - kQuickFrom) * std::clamp(into / kQuickS, 0.0, 1.0)) : hz;
        if (!ex.empty() && t <= ex.back().t) continue;
        if (turned && !ex.empty()) {
          // (the wheel set to the voice's angle as it will be at this point, its speed wandering, and in a meeting
          // drawn towards the shared wheel's; that speed written into the line: the angle itself is never set.
          // The song's time here: the note's own beginning is where its sung part begins.)
          const double step = t - ex.back().t, song = n.on + (t - t0);
          const bool drawn = mt && song >= mt->from && song <= mt->to;
          wheel.sync.pull = drawn ? mt->pull : 0.0;
          wheel.sync.learn = drawn ? 0.5 : 0.0;
          wheel.setAngle(angle + ex.back().vibHz * step);
          wheel.steer(step, hzNow, kWander > 0 ? 1 : 0, mt ? mt->hz * (song - mt->from) : 0.0);
          hzNow = wheel.speed();
          if (kMeetLog && drawn && q % 5 == 0)
            std::fprintf(stderr, "meet: singer %u note %d at %.3f s: %+.3f of a turn from the shared wheel, %.2f Hz\n", unsigned(salt_), p.first + j, song, wheel.err(), hzNow);
        }
        // (the weight eases over the syllable's first 0.3 s, a long note no longer pressed)
        const double ease = std::min(1.0, x * len / 0.3);
        // (the long note's development: g from -1 to 1 over it)
        double g = 0;
        if (devAmp > 0) {
          const double sw = std::sin(M_PI * x);
          g = devAmp * (devKind == 0 ? 2 * x - 1 : devKind == 1 ? 1 - 2 * x : devKind == 2 ? 2 * sw - 1 : 1 - 2 * sw);
          // (on the line, developOnLine(): the colour goes with the level the line means through this note, 2.2 dB
          // of it from the note's middle the whole of the mouth's, the folds' and the vowel's share, instead of a
          // way drawn for the note alone. Drawn alone it went down through a written crescendo as often as up: on
          // a mezzo's G4 held 2.5 s under a hairpin from p to f the breath rose 5 dB while the mouth closed, the
          // folds parted and the vowel dulled, and the level stayed where it was, within 1.5 dB.)
          if (lined && developOnLine()) {
            auto meant = [&](double song) {
              if (!dyn.empty() && forcePress_ <= 0) { sung(song); return wantNow; }
              return kDramaDb * (double(line_.at(LineRow::kLevel, song)) - 0.5);
            };
            const double mid = meant(n.on + 0.5 * span);
            g = devAmp * std::clamp((meant(n.on + x * span) - mid) / 2.2, -1.0, 1.0);
          }
        }
        // (the practised arrival: aimed past the note at first, the breath eased or pressed, both fading)
        // (the mouth a little more open with the head's resonances: render(), PJ_SINGER_HEAD)
        static const float kHeadX = float(knobD("PJ_SINGER_HEAD", 1));
        const float kHeadOpen = kHeadX * float(headOpenOf(throat() > 0));
        float aim = float(subCents(kVoices[voice_], reg_ ? reg_->dGrit : 0.0f)), breath = 1;
        if (hasWay[j]) {
          const double tin = x * len;
          const int dir = wayDir[j];
          // (PJ_SINGER_LONG_ARRIVE=1, OrchestraReview Voices #3: on sustained classical/choral held notes
          // (>0.6 s), restrain the practised legato arrival overshoot toward <=15 c and settle sooner so
          // long notes like "ben" land within +-20 c over 0.05..0.35 s instead of overshooting +113 c;
          // short notes and jazz/pop/folk keep their full practised arrival; 0 restores prior.)
          static const bool kLongArrive = knobD("PJ_SINGER_LONG_ARRIVE", 1) > 0;
          const bool classicalHold = kLongArrive && len > 0.6 && (style_ == kAuto || styleRow().classicalSchool);
          const double lw = classicalHold ? std::clamp((len - 0.6) / 0.8, 0.0, 1.0) : 0.0;
          const double overC = way[j].over * (1.0 - lw) + std::clamp(double(way[j].over), -15.0, 15.0) * lw;
          const double overMs = std::max(1e-3, way[j].overMs * (1.0 - 0.65 * lw) * 1e-3);
          aim += float(dir * overC * std::max(0.0, 1 - tin / overMs));
          breath = float(std::exp(kLn10 * (way[j].dipDb * std::max(0.0, 1 - tin / 0.08) / 20 / 1.5)));
        } else {
          // (a note with no practised way starting from silence on a vowel: the voice comes on under
          // its pitch while pressure builds; compensate at phrase-initial vowel onsets. PJ_SINGER_START_MS 700, from
          // 350, 2026-12-13: the voice stays under for about 0.8 s, and with 350 a held "Ah" sagged to -57 cents at
          // 0.3 s (the soprano's A4, E5, A5 and the baritone's alike, the ear on; OrchestraReview, "long notes should
          // land on pitch"); with 700, -10 to -17 cents and on pitch by 0.8 s)
          static const double kStartC = knobD("PJ_SINGER_START_C", 95), kStartMs = knobD("PJ_SINGER_START_MS", 700);
          const bool fromSilence = j == 0 || restMs[size_t(j - 1)] > 1;
          const bool vowelStart = (!lyr_.empty() && syllOf_[size_t(p.first + j)] >= 0)
                                      ? lyr_[size_t(syllOf_[size_t(p.first + j)])].onset.empty()
                                      : !syl_[size_t(p.first + j)].cons[0];
          if (fromSilence && vowelStart)
            aim += float(kStartC * std::max(0.0, 1 - x * len / (kStartMs * 1e-3)));
        }
        // (the mouth opened for a high note, as practised: the jaw dropped and the lips flared, the
        // vowel towards "ah", which keeps the tract's first resonance at the pitch or above it; opening
        // over the note's first 40 ms)
        float open = noteRow[j] ? float(kRowOpen) * noteRow[j]->f1x * float(std::min(1.0, x * len / 0.04)) : 0.0f;
        // (a classical singer keeps the jaw open throughout: the colours, the overtones and the tuning are easier)
        // (a high voice's vowels migrate towards an open "ah" as the pitch rises. The author, 2026-11-26: "perhaps for
        // the soprano in highest notes they need to move towards a single vowel space to have enough resonance
        // because the carrier wave becomes less dense", and: "should be gradual with the increasing pitch, the idea
        // is to keep the sound more or less without 'breaks' within pitch changes". So no step anywhere: nothing at
        // PJ_SINGER_MIGRATE_LO (C5), growing evenly with the pitch, slowly at first, to PJ_SINGER_MIGRATE (0.765; 0.85 at first, the author 2026-11-27: "10 % less")
        // at PJ_SINGER_MIGRATE_HI (C6) and held above (the soprano's 15 % less still, the author 2026-11-27:
        // PJ_SINGER_MIGRATE_SOPRANO, 0.85 of it): mouthOf. With the line it is the open row's target, moved to
        // on the note before; without, the note's own from its border.)
        open = std::max(open, lined ? line_.at(LineRow::kOpen, n.on + x * span) : mouthOf(p.first + j));
        // (the second resonance: the tongue's body brought forward as the pitch rises, puhuja's Expr::front, which
        // raises the tract's second resonance towards the note's octave partial. The author, 2026-11-26: "let's build
        // a second resonance for the octave partial". Measured on the soprano's held notes: on "ah" from F#5 up the
        // overtones 2 to 4 are 6 to 14 dB stronger with the tongue fully forward, on "oo" from G#4 up 5 to 8 dB, on
        // "ee" from G#5 up 2 to 5 dB. Gradual with the pitch like the migration: nothing at PJ_SINGER_FRONT_LO (C5),
        // PJ_SINGER_FRONT (1) from PJ_SINGER_FRONT_HI (G5) up.)
        float front = 0;
        {
          static const double kLo = knobD("PJ_SINGER_FRONT_LO", 523.25), kHi = knobD("PJ_SINGER_FRONT_HI", 784.0), kMax = knobD("PJ_SINGER_FRONT", 1);
          const double f0 = 440 * std::exp2((n.key - 69) / 12.0);
          const double u = std::clamp(std::log2(f0 / kLo) / std::log2(kHi / kLo), 0.0, 1.0);
          front = float(kMax * u * u * (3 - 2 * u));
        }
        // (the soprano's high notes with the jaw dropped and the mouth's corners kept in, puhuja's Expr::tall. The
        // author, 2026-11-27: "the soprano could open mouth more in the high notes, and keep mouth sides narrow, so
        // that the backwave goes from the teeth back to the throat, and the sound would be a bit more 'open' and
        // less stressed". Then: "soprano sounds better with an open mouth", "could we try that with every singer": so
        // every voice, each over its own high notes. Gradual with the pitch: nothing PJ_SINGER_TALL_FROM (15)
        // semitones under the voice's top note, PJ_SINGER_TALL (1) from PJ_SINGER_TALL_FULL (3) semitones under it
        // up; for the soprano that is A4 to A5.)
        float tall = 0;
        {
          static const double kFrom = knobD("PJ_SINGER_TALL_FROM", 15), kFull = knobD("PJ_SINGER_TALL_FULL", 3), kMax = knobD("PJ_SINGER_TALL", 1);
          const double u = std::clamp((n.key - (kVoices[voice_].hi - kFrom)) / std::max(1.0, kFrom - kFull), 0.0, 1.0);
          tall = float(kMax * u * u * (3 - 2 * u));
        }
        // (the vowel towards the neutral one: an unweighted syllable's, PJ_SINGER_REDUCE of the way;
        // a quick note's more, the tongue and lips busy with the consonants and not reaching the vowel)
        float neutral = 0;
        const bool palette = paletteRows_ && lined;  // (the weight's parts on the line's rows: buildLine)
        if (scat && syl_[p.first + j].nucleus != '@')
          neutral = float(std::max(w < 0.2 && !palette ? kReduceX : 0.0, len < 0.16 ? 0.5 * (0.16 - len) / 0.08 : 0.0));
        if (scat && palette) neutral = std::max(neutral, line_.at(LineRow::kSpeech, n.on + x * span));
        neutral = std::min(neutral, 0.6f);
        // (stress from the larynx and the mouth, in the jazz styles: src/jazzsinger.h)
        float adduct = 1, pulse = 1;
        if (scat) {
          const bool ghost = syl_[p.first + j].nucleus == 'n' || syl_[p.first + j].nucleus == 'm';
          adduct = palette ? 1 + line_.at(LineRow::kPress, n.on + x * span) : ghost ? 1.4f : w >= 0.7 ? float(1 - 0.15 * (w - 0.7) / 0.3) * 0.925f + 0.075f : w < 0.2 ? 1.25f : 1.0f;
          if (w >= 0.7) {
            open = std::min(1.0f, open + 0.15f * float(std::min(1.0, x * len / 0.04)));
            pulse = float(std::exp(kLn10 * (kPulseDb * std::max(0.0, 1 - x * len / 0.06) / 20 / 1.5)));
          }
        }
        if (g != 0) {
          if (!directed && !(lined && developOnLine())) breath *= float(std::exp(kLn10 * (2.2 * g / 20 / 1.5)));  // the breath, +-2.2 dB (on the line: its level is the row's, buildLine)
          open = std::clamp(open + float(0.12 * (g + devAmp) * (devColour > 0 ? 1.0 : 0.4)), 0.0f, 1.0f);  // the mouth
          adduct *= float(1 - 0.07 * g);                                                 // the folds: more together as it grows
          neutral = std::clamp(neutral + float(0.12 * (devAmp - g) * (devColour > 0 ? 0.5 : 1.0)), 0.0f, 0.6f);  // the vowel clearer as it grows
        }
        if (turn) {  // up, up, the note, up, home: 85 ms a step, gliding 25 ms
          const double u = x * len / 0.085;
          auto lvl = [](double q) { return q < 2 ? 1.0 : q < 3 ? 0.0 : q < 4 ? 1.0 : 0.0; };
          const double fr = u - std::floor(u), now = lvl(u), before = u >= 1 ? lvl(u - 1) : now;
          aim += float(turnCents * (before + (now - before) * std::min(1.0, fr / 0.3)));
        }
        // (every vowel a little towards "ah". The author, 2026-11-28: "what about also mixing a bit more 'a' into
        // vowels, perhaps 20 % more aah". PJ_SINGER_AH (0.2): that share of the way from the vowel's shape to "ah"'s;
        // puhuja's Expr::open goes 0.7 of the way at 1, so 0.2 is 0.29 of it, with the lips opening as they do for it.)
        const float kAhMix = float(ahOf(throat() > 0) / 0.7 * openShare(n.key));
        // (the file's pitch wheel at this point of the song: setBend)
        if (!bend_.empty()) aim += bendAt(n.on + (t - t0));
        if (manner_.on()) aim += manner_.cents(n.on, x * len, len);  // (an African choir's slides up into notes and falls off phrase ends: src/sing_african.h)
        if (hind_) aim += hind_->cents(p.first + j, x * len, len);  // (meend, kan, andolan, gamak: src/sing_hindustani.h)
        if (wa_) westAfricanFrame(*wa_, p.first + j, x * len, len, &aim, &breath, &adduct, &open);  // (the jeli, Yoruba song, the tones: src/sing_westafrican.h)
        if (japan_) aim += japan_->cents(p.first + j, x * len, len), breath *= japan_->breath(p.first + j, x * len, len);  // (kobushi, yuri, shakuri, the sob, the release: src/sing_japan.h)
        if (tarab_) aim += tarabAim(*tarab_, p.first + j, x * len, len);  // (the tarab manner's ornaments, slides and raised leading tones: src/sing_tarab.h)
        aim += mandarinAim(zh_, p.first + j, x * len, len);  // (Mandarin: the tone's inflection, a slide, a grace note, a falling release: src/sing_zh.h)
        if (latam_.on()) aim += latam_.pitchAt(n.on + x * (n.off - n.on));  // (the manner's pitch gestures: src/sing_latam.h)
        // (the pitch's own small wander, the line's row p: a held note not a ruler's line, a vibrato's middle moving
        // a few cents. PJ_SINGER_PITCH_WANDER, 1, x it.)
        static const float kPitchWander = float(knobD("PJ_SINGER_PITCH_WANDER", 1));
        if (lined) aim += kPitchWander * line_.at(LineRow::kPitch, n.on + x * span);
        // (a woman's voice that is not a soprano, at her top: the folds shielded from the tract's sound as the
        // sopranos' are throughout, PJ_SINGER_TOP_SHIELD, 0.75, from nothing 7 keys under her highest to all of it
        // 3 under. Without, the mezzo's A5 on "ah" sang 109 cents flat (30 on G#5), her "ee" 82 to 160 flat from
        // F#5: the tract's resonance under the note pulled the folds down. With: within 5 cents.)
        // (the countertenor as well, 2026-12-24, PJ_SINGER_TOP_SHIELD_CT, 0.75; 0: as before: from B4 up he is in an
        // alto's place, the note at the first resonance of "ah", "eh" and "oh".)
        static const float kTopShieldW = float(knobD("PJ_SINGER_TOP_SHIELD", 0.75)), kTopShieldCt = float(knobD("PJ_SINGER_TOP_SHIELD_CT", 0.75));
        const char* const vname = kVoices[voice_].name;
        const float kTopShield = !std::strcmp(vname, "countertenor") ? kTopShieldCt
                                 : kVoices[voice_].woman >= 0.5f && std::strcmp(vname, "soprano") && std::strcmp(vname, "coloratura") ? kTopShieldW : 0.0f;
        float topShield = -1;
        if (kTopShield > 0) {
          const float u = std::clamp((n.key - (kVoices[voice_].hi - 7)) / 4.0f, 0.0f, 1.0f);
          if (u > 0) topShield = kTopShield * u * u * (3 - 2 * u);
        }
        // (the soprano's "ah" and "oh" from G5 up: the G#5 broke, "ah" 74 cents flat at 0.6, "oh" 140 at 0.55, and an "ah" on A5
        // joined to it sang 42 sharp at 0.55:
        // PJ_SINGER_SHIELD_SOP_AH, 0.95, reached at A#5, by the square of the way up from her own at F#5: 0.65 on G#5,
        // which at 0.68 has a faint half pitch, 0.78 on A5.)
        static const float kShieldSopAh = float(knobD("PJ_SINGER_SHIELD_SOP_AH", 0.95)), kShieldSopLow = float(knobD("PJ_SINGER_SHIELD_SOP", 0.55));
        if (!std::strcmp(vname, "soprano") && (syl_[p.first + j].nucleus == 'a' || syl_[p.first + j].nucleus == 'o') && n.key > 78)
          topShield = kShieldSopLow + (kShieldSopAh - kShieldSopLow) * std::pow(std::clamp((n.key - 78) / 4.0f, 0.0f, 1.0f), 2.0f);
        // (the intonation practice: the pressure outright, so that the table is by the pressure blown, which the
        // line's support, the pulse and a way's dip move in a song: plainBreath_)
        // (the lungs heard in the tone (6.6, step 3): at a high lung volume the trachea pulls the larynx down and the
        // folds lie looser, at a low one they press (lung volume against the closed quotient, as measured on singers):
        // the adduction x 1 + PJ_SINGER_LUNG_TONE (0.08) x the fill's step from the half, the fill gone down along
        // the phrase from its breath's to what it leaves. 0: not.)
        if (static const double kLungTone = knobD("PJ_SINGER_LUNG_TONE", 0.08); kLungTone > 0 && p.airSecs > 0 && lined) {
          const double a = note_[size_t(p.first)].on, b = note_[size_t(p.first + p.count - 1)].off;
          const double fillNow = p.fill0 + (p.fill1 - p.fill0) * std::clamp((n.on + x * span - a) / std::max(0.1, b - a), 0.0, 1.0);
          adduct *= float(1 + kLungTone * 2 * (std::clamp(fillNow, 0.0, 1.0) - 0.5));
        }
        if (iberia_) iberiaVoice(*iberia_, p.first + j, x * len, len, &aim, &breath, &adduct);  // (the cante's glottal pulses and pressed tone, the fado's slides: src/sing_iberia.h)
        float blown = plainBreath_ && forcePress_ > 0 ? forcePress_ : (lined ? sung(n.on + x * span) : press(level, w0 + (w1 - w0) * ease) * velPress(n.vel)) * breath * pulse * (lined ? line_.at(LineRow::kSupport, n.on + x * span) : 1.0f) * (noteRow[j] ? float(std::pow(noteRow[j]->press, kRowPress)) : 1.0f);
        {
          // (the onset: a note begun from silence (a phrase's first, or one after a gap of PJ_SINGER_ONSET_GAP_MS,
          // 80) gets the breath to start the folds: for PJ_SINGER_ONSET_MS, 60, at least PJ_SINGER_ONSET_X, 0 (off),
          // of the breath the voice's mezzo forte takes on that key, eased back to the planned breath over
          // PJ_SINGER_ONSET_EASE_MS, 120, and the folds PJ_SINGER_ONSET_ADDUCT, 0, closer meanwhile. Since puhuja's
          // merge of 2026-12-13 (STRING_SHEAR 2, LINE_TRACT_F 1.19) a phrase begun a few dB under mezzo forte did
          // not set the folds going at all: Apres un reve's phrase at 16 s sang 55 dB under the level meant, while
          // the same breath inside a phrase already sounding sang. A singer starts a soft note so: the folds set
          // going, then the breath let down to the soft level. The owner, 2026-12-14: "continue with the onset fix".)
          static const double kOnX = knobD("PJ_SINGER_ONSET_X", 0), kOnMs = knobD("PJ_SINGER_ONSET_MS", 60) * 1e-3, kOnEase = knobD("PJ_SINGER_ONSET_EASE_MS", 120) * 1e-3;
          static const double kOnGap = knobD("PJ_SINGER_ONSET_GAP_MS", 80) * 1e-3, kOnAdduct = knobD("PJ_SINGER_ONSET_ADDUCT", 0);
          const size_t ni = size_t(p.first + j);
          const bool fromSilence = j == 0 || (ni > 0 && note_[ni - 1].off < n.on - kOnGap);
          if ((kOnX > 0 || kOnAdduct > 0) && fromSilence && !(plainBreath_ && forcePress_ > 0)) {
            const double u = x * len;
            const double wgt = u < kOnMs ? 1.0 : u < kOnMs + kOnEase ? 0.5 + 0.5 * std::cos(M_PI * (u - kOnMs) / kOnEase) : 0.0;
            if (wgt > 0) {
              if (kOnX > 0) {
                const double floor = !dyn.empty() ? kOnX * dynPress(dyn, n.key, dynMf) : kOnX * blown;
                if (floor > blown) blown = float(blown + wgt * (floor - blown));
              }
              adduct *= float(1 - wgt * kOnAdduct);
            }
          }
          // (a falling step under continuous voicing: the folds' tension drops with the pitch while the breath stays
          // up, and the folds were blown apart (Gute Nacht's "ich" and "wie-der", A3 -> F3 with a step back up soon:
          // the glottal flow held at ~30 cm^3/s for 25 ms with no closure, a broadband burst of +12 .. 14 dB, then an
          // irregular restart; found by the orchestra-review session [72e218], 2026-12-14). A singer firms the closure
          // through the drop and lets the breath follow the pitch down: from PJ_SINGER_DROP_LEAD_MS, 40, before the
          // boundary to PJ_SINGER_DROP_MS, 60, after it, the folds PJ_SINGER_DROP_ADDUCT, 0 (off), closer and the
          // breath PJ_SINGER_DROP_PRESS, 0 (off), less, eased in and out with a raised cosine; scaled by the step,
          // full from PJ_SINGER_DROP_FULL_ST, 3, semitones.)
          static const double kDropAdd = knobD("PJ_SINGER_DROP_ADDUCT", 0), kDropPress = knobD("PJ_SINGER_DROP_PRESS", 0);
          static const double kDropLead = knobD("PJ_SINGER_DROP_LEAD_MS", 40) * 1e-3, kDropAfter = knobD("PJ_SINGER_DROP_MS", 60) * 1e-3, kDropFull = knobD("PJ_SINGER_DROP_FULL_ST", 3);
          if (kDropAdd > 0 || kDropPress > 0) {
            const double u = x * len;
            double wgt = 0;
            auto stepOf = [&](size_t a, size_t b) { return std::clamp((note_[a].key - note_[b].key) / kDropFull, 0.0, 1.0); };
            if (ni > 0 && note_[ni - 1].key > n.key && note_[ni - 1].off >= n.on - kOnGap && u < kDropAfter)
              wgt = std::max(wgt, stepOf(ni - 1, ni) * (0.5 + 0.5 * std::cos(M_PI * u / kDropAfter)));
            if (ni + 1 < note_.size() && note_[ni + 1].key < n.key && note_[ni + 1].on <= n.off + kOnGap && len - u < kDropLead)
              wgt = std::max(wgt, stepOf(ni, ni + 1) * (0.5 + 0.5 * std::cos(M_PI * (len - u) / kDropLead)));
            if (wgt > 0) {
              adduct *= float(1 - wgt * kDropAdd);
              blown *= float(1 - wgt * kDropPress);
            }
          }
        }
        // The intonation as practised (the owner, 2026-12-07: "having an intonation table for all pressures, could help
        // to get it approximately correct without having to go too deep and then recover ... Practicing with the
        // intonation hearing control off could build a 'muscle memory' for this"): the folds' tension set beforehand
        // for this key, vowel and breath pressure (src/singerintone_data.h, -singer-intonation), so that the ear has
        // only what is left to correct; it was 100 to 270 cents either way over a voice's keys and pressures, taken
        // up by the ear anew at every note and every change of the breath (the colour's shelf, which follows the
        // level, moves the pitch as well: the table goes by it too). Beside the tension by pitch (the voice's
        // map, PJ_SINGER_KNOWN), which it was practised on top of: the map owns what it has, this the rest. Not with
        // a note's own practised trim (PJ_SINGER_TABLE 2: that owns the note then), not in the jazz schools (not
        // practised there). PJ_SINGER_INTONE=0: not; PJ_SINGER_INTONE_X: x it.
        static const bool kIntone = knobD("PJ_SINGER_INTONE", 1) > 0;
        static const float kIntoneX = float(knobD("PJ_SINGER_INTONE_X", 1));
        const float tiltNow = float(std::clamp(kColour * wantNow + colourNow, -kColourMost, kColourMost)) + forceTilt_;  // (the colour's shelf: it moves the pitch too)
        float prior = 0;
        if (intoneForce_) prior = forceIntone_;
        else if (kIntone && !intone.empty() && !noteRow[j])
          prior = kIntoneX * float(intoneOf(intone, n.key + n.cents / 100.0, syl_[p.first + j].nucleus, blown, tiltNow));
        // (the vibrato narrower when soft. The owner, 2026-12-08: "in piano or pianissimo, I'd expect less vibrato,
        // perhaps 60 % of the amplitude of vibrato in forte": PJ_SINGER_VIB_SOFT, 0.6, of its extent where the
        // dynamic is PJ_SINGER_VIB_SOFT_DB, -6, or under (piano is -7.7, mezzo piano -3.5), whole from
        // PJ_SINGER_VIB_LOUD_DB, +3, up (forte is +3.5), an S-curve between: mezzo forte 0.9. The dynamic is the
        // written mark itself, not the level sung (marks are relative: a pianissimo song is sung at a soloist's
        // level, and is still a pianissimo in its vibrato), with the line's rise and fall L on it, so that the
        // extent moves through a hairpin. 1: the same at every level, as before.)
        float vibDyn = 1;
        {
          static const double kSoft = knobD("PJ_SINGER_VIB_SOFT", 0.6), kSoftDb = knobD("PJ_SINGER_VIB_SOFT_DB", -6), kLoudDb = knobD("PJ_SINGER_VIB_LOUD_DB", 3);
          if (lined && !dyn.empty() && forcePress_ <= 0 && kSoft != 1) {
            static const double kRange = knobD("PJ_SINGER_DYN_RANGE", 0.7);
            const double mark = kRange * markDb(n.vel) + line_.at(LineRow::kLevel, n.on + x * span);
            const double u = std::clamp((mark - kSoftDb) / std::max(0.1, kLoudDb - kSoftDb), 0.0, 1.0);
            vibDyn = float(kSoft + (1 - kSoft) * u * u * (3 - 2 * u));
          }
        }
        // (one of a choir, three singers or more: a choir's vibrato, PJ_SINGER_CHOIR_VIB, 0.55, of a soloist's extent;
        // choral singers blend with a narrower one, about 20-40 cents either way against a soloist's 50-100, and
        // four soloists' vibratos on a hymn's chords do not make a chord. A duet's two: PJ_SINGER_DUET_VIB, 0.85.)
        {
          static const float kChoirVib = float(knobD("PJ_SINGER_CHOIR_VIB", 0.55)), kDuetVib = float(knobD("PJ_SINGER_DUET_VIB", 0.85));
          // (three or four singers, blend(): the owner's rule instead, the vibrato eased on the notes held together)
          static const double kHarmRamp = std::max(0.05, knobD("PJ_SINGER_HARMONY_RAMP", 0.5));
          if (size_t(p.first + j) < togetherVib_.size()) {
            const double u = std::clamp(x * len / kHarmRamp, 0.0, 1.0);
            vibDyn *= float(1 - (1 - togetherVib_[p.first + j]) * u * u * (3 - 2 * u));
          } else if (!manner_.on()) vibDyn *= ensemble_ >= 3 ? kChoirVib : ensemble_ == 2 ? kDuetVib : 1.0f;  // (not on top of a choir manner's own share: src/sing_african.h)
        }
        float mannerVib = -1;  // (a manner's own vibrato, cents either way; < 0: the singer's)
        if (japan_) japan_->vibrato(p.first + j, x * len, len, &vibDyn, &mannerVib, &hzNow);  // (min'yÅ: almost none; enka: the phrase end's wide one: src/sing_japan.h)
        if (russian_) vibDyn *= russian_->vib;  // (the Orthodox choir's nearly straight tone, the oktavist's steady one: src/sing_russian.h)
        put({t, blown, float(mannerVib >= 0 ? mannerVib : lined ? vibDyn * vibGrown(line_.at(LineRow::kExtent, n.on + x * span), line_.at(LineRow::kUrge, n.on + x * span)) * (vibOn_[p.first + j] ? 1.0 : std::clamp((len - x * len) / 0.06, 0.0, 1.0)) : depth * grow * (push ? 1.0 : 0.5)), float(hzNow), aim, std::min(1.0f, open + kHeadOpen + kAhMix + forceOpen_), adduct * forceAdduct_ * (latam_.on() ? latam_.m.adduct : 1.0f) * (lined ? 1 + 0.6f * line_.at(LineRow::kAir, n.on + x * span) : 1.0f), neutral, front, tall, tiltNow, topShield, prior});
        if (fmt_ || formantTuneOn()) {
          // (the note's vowel as its word has it, the vowels' practice's number; none: by the vowel's letter)
          auto sigOf = [&](size_t i) { return i < syllOf_.size() && syllOf_[i] >= 0 ? lyricVowelSig(lyr_[size_t(syllOf_[i])], newSyl_[i]) : -1; };
          const size_t i = size_t(p.first + j);
          formantFrame(fmt_.get(), kVoices[voice_].name, n.key + n.cents / 100.0, sigOf(i), syl_[i].nucleus, j > 0 ? note_[i - 1].key + note_[i - 1].cents / 100.0 : -1.0, j > 0 ? sigOf(i - 1) : -1, j > 0 ? syl_[i - 1].nucleus : 0, x * len, !scat, &ex.back(), wantNow);
          // (where the tract's first resonance passes or stays at the sung pitch, its sound pulls the folds off at a soft
          // breath: a woman's "me" on F#4 and "sing" on F4 began 100 to 400 cents flat and stayed there. It passes as the mouth
          // opens from a consonant, and stays on "ee" and "oo" about D4 to F#4. The folds shielded there and only there,
          // PJ_SINGER_NEAR_SHIELD, 0.6 (0: not): from PJ_SINGER_NEAR_LEAD, 0.12 s, before a new syllable's note to
          // PJ_SINGER_NEAR_HOLD, 0.12, into it, eased off over PJ_SINGER_NEAR_EASE, 0.15, to the vowel's own share: all of it
          // with the pitch within 0.15 octave over the vowel's practised resonance, none from 0.35; under it further, below. The owner, 2026-12-31, the
          // mezzo shielded throughout: "better"; that took 3 dB of the ring. The sopranos have theirs
          // throughout; the men's notes began less in tune with it.)
          static const float kNear = float(knobD("PJ_SINGER_NEAR_SHIELD", 0.6)), kLead = float(knobD("PJ_SINGER_NEAR_LEAD", 0.12));
          static const float kCoda = float(knobD("PJ_SINGER_NEAR_CODA", 0.2));  // (s: the mouth closes that much sooner for a coda)
          // (under the resonance the pull reaches further than over it: a mezzo's held "ee" with the pitch 0.33 to 0.5 octaves
          // under it, E4 to B4, let go 0.25 s in, fell 100 to 280 cents and stayed there, very soft and at a mezzo forte.
          // PJ_SINGER_NEAR_UNDER, 0.9 octaves: none from there; 0.35: as over it, as before)
          static const float kUnder = float(knobD("PJ_SINGER_NEAR_UNDER", 0.9));
          static const float kHold = float(knobD("PJ_SINGER_NEAR_HOLD", 0.12)), kOff = float(knobD("PJ_SINGER_NEAR_EASE", 0.15));
          if (kNear > 0 && kVoices[voice_].woman >= 0.5f && std::strcmp(vname, "soprano") && std::strcmp(vname, "coloratura")) {
            Synth::Expr& e = ex.back();
            auto smooth = [](float u) { u = std::clamp(u, 0.0f, 1.0f); return u * u * (3 - 2 * u); };
            auto stays = [&](size_t q) {
              const double key = note_[q].key + note_[q].cents / 100.0;
              const float f1 = firstResonance(vname, key, sigOf(q), syl_[q].nucleus, e.cover > 0 ? -e.cover : e.open);
              const float oct = f1 > 0 ? float(std::log2(440 * std::exp2((key - 69) / 12) / f1)) : -9.0f;
              return smooth((oct > 0 ? 0.35f - oct : kUnder + oct) / 0.2f);
            };
            auto fresh = [&](size_t q) { return lyr_.empty() ? syl_[q].cons[0] != 0 : newSyl_[q] && q < syllOf_.size() && syllOf_[q] >= 0 && !lyr_[size_t(syllOf_[q])].onset.empty(); };  // (a note with a consonant before it: a bare "a" on A4, shielded as it began, broke for 0.1 s)
            const float tin = float(x * len), left = float(len) - tin;
            const float from = j == 0 || fresh(i) ? 1.0f : stays(i - 1), own = stays(i);
            float sh = from + (own - from) * smooth((tin - (fresh(i) ? kHold : 0.0f)) / kOff);
            const bool coda = lyr_.empty() ? syl_[i].coda != 0 : i < syllOf_.size() && syllOf_[i] >= 0 && lastOfSyl_[i] && !lyr_[size_t(syllOf_[i])].coda.empty();
            if (coda || (j + 1 < p.count && fresh(i + 1))) sh += (1 - sh) * smooth(1 + (0.05f + (coda ? kCoda : 0.0f) - left) / kLead);
            if (sh > 0) e.shield = std::max(e.shield, kNear * sh);
          }
        }  // (the resonance aims: src/sing_formant.h)
        if (soul_) soulShape(*soul_, p.first + j, x * len, len, n.on + (t - t0), &ex.back());  // (bends, runs, falls: src/sing_soul.h)
        if (reg_) {
          float g = 1;
          registerShape(*reg_, p.first + j, x * len, len, practiseLoss_ ? forceWant_ : lined ? wantNow : 0.0, &ex.back(), &g, squeezeLoss);
          if (reg_->dPress != 1.0f) breathGain.push_back({ex.back().t, g});
        }  // (thick or thin fold, the closed phase by the level, a flip: src/sing_registers.h)
        // Baritone singer's formant up the range (PJ_BARI_FORMANT=1, OrchestraReview Voices #8):
        // narrow the epilarynx tube (Expr::ring -> ~0.32 cm^2) as pitch rises from A2 (45) through D3/F3/A3
        // so the ~2.5 kHz singer's formant cluster holds its level instead of dropping off; 0: unchanged.
        static const bool kBariFmt = knobD("PJ_BARI_FORMANT", 1) > 0;
        if (kBariFmt && throat() > 0 && std::strcmp(kVoices[voice_].name, "baritone") == 0 && n.key > 45) {
          const double u = std::clamp((n.key - 45.0) / 12.0, 0.0, 1.0);
          const double s = u * u * (3.0 - 2.0 * u);
          static const float kBariRing = float(knobD("PJ_BARI_RING", 0.72));
          ex.back().ring = std::max(ex.back().ring, float(kBariRing * s));
          ex.back().tilt += float(1.8 * s);
        }
        // Operatic school projection (PJ_SINGER_OPERA=1): sustain epilarynx ring to carry over the orchestra.
        if (style_ == kOpera && knobD("PJ_SINGER_OPERA", 1) > 0 && throat() > 0) {
          static const float kOperaRing = float(knobD("PJ_SINGER_OPERA_RING", 0.55));
          ex.back().ring = std::max(ex.back().ring, kOperaRing);
        }
        if (bare >= 0) {
          Synth::Expr& e = ex[size_t(bare)];
          const Synth::Expr& to = ex.back();
          e.open = to.open, e.adduct = to.adduct, e.neutral = to.neutral, e.front = to.front, e.tall = to.tall, e.tilt = to.tilt;
          e.cover = to.cover, e.ring = to.ring, e.shield = to.shield;
          bare = -1;
        }
      }
    }
    if (const char* e = std::getenv("PJ_SINGER_RAW_AT")) {  // (what the voice is asked, every 8th point)
      const double t = std::atof(e);
      if (!sungAt.empty() && note_[size_t(p.first)].on <= t && note_[size_t(p.first + p.count - 1)].off >= t)
        for (size_t i = 0; i < ex.size(); i += 8)
          std::fprintf(stderr, "singer raw: asked at %.2f: press %.3f cents %.0f open %.2f adduct %.2f neutral %.2f tall %.2f tilt %.1f shield %.2f prior %.0f\n", ex[i].t, ex[i].press, ex[i].cents, ex[i].open,
                       ex[i].adduct, ex[i].neutral, ex[i].tall, ex[i].tilt, ex[i].shield, ex[i].prior);
    }
    if (hind_) for (Synth::Expr& e : ex) e.vibCents = 0;  // (a raga's singer: no vibrato, src/sing_hindustani.h)
    {
      static const float kFryAll = float(knobD("PJ_SINGER_FRY_ALL", 0));  // (research: every point in fry)
      if (kFryAll > 0) for (Synth::Expr& e : ex) e.fry = kFryAll;
      else if (!fry_.empty() && sungAt.size() == size_t(p.count)) {  // (the fry planned: planFry)
        int j = 0;
        for (Synth::Expr& e : ex) {
          while (j + 1 < p.count && e.t >= sungAt[size_t(j + 1)] - 0.03) ++j;
          const int k = p.first + j;
          e.fry = fryAt(k, note_[size_t(k)].on + (e.t - sungAt[size_t(j)]));
        }
      }
    }
    // (PJ_SINGER_BREATH_TAU, 0.1 s: the breath, in dB, and the closure through a leaky integrator forwards and back, so
    // that neither is late and neither turns a corner; a rest's gap starts it anew. The closure of a yodel or a kept break
    // is left: its flip is meant to be quick. 0: the points as they are.)
    static const double kTau = knobD("PJ_SINGER_BREATH_TAU", 0.1);
    if (kTau > 0 && ex.size() > 2) {
      const bool flips = reg_ && (reg_->school == RegisterPlan::kYodel || reg_->school == RegisterPlan::kBreak);
      auto pass = [&](bool back) {
        double p = 0, q = 0;
        for (size_t i = 0; i < ex.size(); ++i) {
          const size_t k = back ? ex.size() - 1 - i : i;
          const double lp = std::log(std::max(1e-4f, ex[k].press));
          const double dt = i == 0 ? 1e9 : std::fabs(ex[k].t - ex[back ? k + 1 : k - 1].t);
          const double w = dt > 0.1 ? 1.0 : 1 - std::exp(-dt / kTau);
          p += w * (lp - p), q += w * (ex[k].squeeze - q);
          ex[k].press = float(std::exp(p)), ex[k].squeeze = flips ? ex[k].squeeze : float(q);
        }
      };
      pass(false), pass(true);
    }
    // (PJ_SINGER_COLOUR_TAU, 0.03 s: the same for the mouth, the vowel's place, the colour's shelf, the ring, the nose and
    // the folds' closeness. Where a note follows close on the one before, its first point is a few ms after the other's
    // last: a mezzo's mouth went from 0 to 0.48 in 12 ms. 0: as they are.)
    static const double kColourTau = knobD("PJ_SINGER_COLOUR_TAU", 0.03);
    if (kColourTau > 0 && ex.size() > 2) {
      for (float Synth::Expr::*c : {&Synth::Expr::open, &Synth::Expr::adduct, &Synth::Expr::neutral, &Synth::Expr::front, &Synth::Expr::tall, &Synth::Expr::tilt, &Synth::Expr::cover, &Synth::Expr::ring,
                                    &Synth::Expr::nasal}) {
        for (const bool back : {false, true}) {
          double p = 0;
          for (size_t i = 0; i < ex.size(); ++i) {
            const size_t k = back ? ex.size() - 1 - i : i;
            const double dt = i == 0 ? 1e9 : std::fabs(ex[k].t - ex[back ? k + 1 : k - 1].t);
            p += (dt > 0.1 ? 1.0 : 1 - std::exp(-dt / kColourTau)) * (ex[k].*c - p);
            ex[k].*c = float(p);
          }
        }
      }
    }
    {  // (PJ_SINGER_EXPR_TRACE=2: the line as the voice gets it, everything on it: tools/test.py singer_steps)
      static const bool kLine = knobD("PJ_SINGER_EXPR_TRACE", 0) >= 2;
      if (kLine)
        for (const Synth::Expr& e : ex)
          std::fprintf(stderr, "exprline %.4f press %.4f squeeze %.4f adduct %.3f open %.3f tilt %.2f ring %.3f prior %.1f\n", e.t, e.press, e.squeeze, e.adduct, e.open, e.tilt, e.ring, e.prior);
    }
    s.setExpression(std::move(ex));
  }
  std::vector<float> pcm;
  {
    // (PJ_SINGER_AIR_LOG: the lungs through the phrase, every 0.1 s: the fullest, the emptiest, the last)
    static const bool kAirLog = std::getenv("PJ_SINGER_AIR_LOG") != nullptr;
    std::vector<float> buf(4800);
    float most = 0, least = 1e9f;
    lungTrace_.clear();
    // (a silent rehearsal: the voice has planned every sound's time by now; one sample pulled, for the place its
    // sound begins from, and no more)
    if (dry_) s.pull(buf.data(), 1);
    const bool chest = inSong_ && chestOn();
    std::vector<float> cbuf(chest ? buf.size() : 0);
    // (PJ_SINGER_PSUB_DUMP=FILE: the folds' driving pressure every 1 ms of each take, appended as "take-start-s
    // seconds cmH2O" lines; for measuring)
    static std::FILE* psDump = std::getenv("PJ_SINGER_PSUB_DUMP") ? std::fopen(std::getenv("PJ_SINGER_PSUB_DUMP"), "a") : nullptr;
    const size_t step = psDump ? 48 : buf.size();
    for (size_t pulled = 0; !dry_;) {
      const size_t got = s.pull(buf.data(), step, chest ? cbuf.data() : nullptr);
      pulled += got;
      if (psDump) std::fprintf(psDump, "%.3f %.4f %.3f\n", sungAt.empty() ? -1.0 : sungAt[0], pulled / kFs, s.lastSubglottal() / 980.7);
      pcm.insert(pcm.end(), buf.begin(), buf.begin() + got);
      if (chest) takeChest_.insert(takeChest_.end(), cbuf.begin(), cbuf.begin() + got);
      if (pulled % buf.size() == 0 || got < step) {  // (every 0.1 s, as without the dump)
        most = std::max(most, s.lungVolume()), least = std::min(least, s.lungVolume());
        lungTrace_.push_back(s.lungVolume());
      }
      if (got < step) break;
    }
    // (the delivery's breath taken back at the microphone, point by point: where the threshold kept a soft note's breath
    // up, its gain stays near 1 and the written pianissimo stays one: src/sing_registers.h)
    if (!breathGain.empty()) {
      size_t k = 0;
      for (size_t i = 0; i < pcm.size(); ++i) {
        const double t = i / kFs;
        while (k + 1 < breathGain.size() && breathGain[k + 1].first <= t) ++k;
        float g = breathGain[k].second;
        if (k + 1 < breathGain.size() && t > breathGain[k].first) {
          const double u = (t - breathGain[k].first) / std::max(1e-6, breathGain[k + 1].first - breathGain[k].first);
          g = float(g + u * (breathGain[k + 1].second - g));
        }
        pcm[i] *= g;
        if (i < takeChest_.size() && chest) takeChest_[i] *= g;
      }
    }
    if (const char* e = std::getenv("PJ_SINGER_RAW_DUMP")) {  // (PJ_SINGER_RAW_DUMP=FILE with PJ_SINGER_RAW_AT=T: the raw voice of the phrase at T, float32)
      const char* at = std::getenv("PJ_SINGER_RAW_AT");
      const double t = at ? std::atof(at) : -1;
      if (!sungAt.empty() && note_[size_t(p.first)].on <= t && note_[size_t(p.first + p.count - 1)].off >= t)
        if (std::FILE* f = std::fopen(e, "wb")) { std::fwrite(pcm.data(), sizeof(float), pcm.size(), f); std::fclose(f); }
    }
    if (std::getenv("PJ_SINGER_BURST_LOG") && !sungAt.empty()) {  // (the voice as it comes: its largest sample against its usual size)
      size_t at = 0;
      double sum = 0;
      for (size_t i = 0; i < pcm.size(); ++i) {
        sum += std::fabs(pcm[i]);
        if (std::fabs(pcm[i]) > std::fabs(pcm[at])) at = i;
      }
      std::fprintf(stderr, "singer burst: phrase at %.2f s: the voice's largest sample %.3g at %.3f s of it, its mean size %.3g\n", note_[p.first].on, pcm.empty() ? 0.0 : pcm[at], at / kFs,
                   pcm.empty() ? 0.0 : sum / pcm.size());
    }
    if (const char* e = std::getenv("PJ_SINGER_RAW_AT")) {  // (the raw voice's level every 0.1 s, for the phrase sounding at this time)
      const double t = std::atof(e);
      if (!sungAt.empty() && note_[size_t(p.first)].on <= t && note_[size_t(p.first + p.count - 1)].off >= t) {
        std::string line;
        for (size_t i = 0; i + 4800 <= pcm.size(); i += 4800) {
          double e2 = 0;
          for (size_t q = i; q < i + 4800; ++q) e2 += double(pcm[q]) * pcm[q];
          char b[16];
          std::snprintf(b, sizeof b, " %.0f", 10 * std::log10(e2 / 4800 + 1e-12));
          line += b;
        }
        std::fprintf(stderr, "singer raw: phrase at %.2f s (%d notes), the voice as it comes, dB per 0.1 s:%s\n", note_[size_t(p.first)].on, p.count, line.c_str());
        std::string v;
        for (int j = 0; j < p.count; ++j) { char b[48]; std::snprintf(b, sizeof b, " %d:%.0f+%.0f", note_[size_t(p.first + j)].key, vowelMs[size_t(j)], restMs[size_t(j)]); v += b; }
        std::fprintf(stderr, "singer raw: its notes, key:vowel ms+rest ms:%s\n", v.c_str());
      }
    }
    if (kAirLog && !sungAt.empty())
      std::fprintf(stderr, "singer air: phrase at %.2f s, %d notes, %.2f s of sound: lungs %.0f at most, %.0f at least, %.0f at the end (cm^3)\n", note_[p.first].on, p.count,
                   pcm.size() / kFs, most, least, s.lungVolume());
  }
  vowelAt->assign(p.count, -1.0);
  std::vector<int> seen(p.count, 0);
  struct Phone { double start, end; bool nucleus; int word = 0; };
  std::vector<Phone> phone;
  std::vector<double> wordEnd(p.count, -1.0);
  lmBegin_.assign(size_t(p.count), -1.0), lmVowelEnd_.assign(size_t(p.count), -1.0);
  if (const char* e = std::getenv("PJ_SINGER_RAW_AT")) {  // (the sounds as the voice made them: symbol, word, start .. end s)
    const double t = std::atof(e);
    if (!sungAt.empty() && note_[size_t(p.first)].on <= t && note_[size_t(p.first + p.count - 1)].off >= t) {
      std::string line;
      for (const Synth::Label& l : s.labels()) { char b[64]; std::snprintf(b, sizeof b, " %s/%d@%.2f-%.2f", l.symbol.c_str(), l.word, l.start, l.end); line += b; }
      std::fprintf(stderr, "singer raw: its sounds:%s\n", line.c_str());
    }
  }
  for (const Synth::Label& l : s.labels()) {
    if (l.word < 1 || l.word > p.count) continue;
    const int j = l.word - 1;
    const bool nucleus = seen[j]++ == ncons[j];
    if (nucleus) (*vowelAt)[j] = l.start, lmVowelEnd_[size_t(j)] = l.end;
    if (l.symbol != "_" && lmBegin_[size_t(j)] < 0) lmBegin_[size_t(j)] = l.start;
    if (l.symbol != "_") phone.push_back({l.start, l.end, nucleus, j});
    if (l.symbol != "_" && (*vowelAt)[j] >= 0) wordEnd[j] = l.end;
  }
  sungLen_.assign(p.count, -1.0);
  for (int j = 0; j < p.count; ++j)
    if ((*vowelAt)[j] >= 0 && wordEnd[j] > (*vowelAt)[j]) sungLen_[j] = wordEnd[j] - (*vowelAt)[j];
  if (std::getenv("PJ_SINGER_LEN_TRACE")) {
    std::fprintf(stderr, "singer length: the phrase's sound %.3f s;", pcm.size() / kFs);
    for (const Synth::Label& l : s.labels()) std::fprintf(stderr, " %s[%d] %.3f-%.3f", l.symbol.c_str(), l.word, l.start, l.end);
    std::fprintf(stderr, "\n");
  }
  if (std::getenv("PJ_SINGER_LEN_TRACE"))
    for (int j = 0; j < p.count; ++j)
      std::fprintf(stderr, "singer length: note at %.2f s asked %.0f ms, its word sounded %.0f ms\n", note_[p.first + j].on, vowelMs[j], 1e3 * sungLen_[j]);
  *lead = (*vowelAt)[0] >= 0 ? (*vowelAt)[0] : 0.5;
  if (dry_) return {};
  // Lighter folds swing wider and sound much louder (a soprano's 10 dB over the baritone's on the
  // same breath, 20 dB more at her top): each note brought to the level a voice has there, the
  // speaker's own at the bottom of the range and PJ_SINGER_RISE_DB (4) more an octave up, by what
  // was learnt of the voice's loudness on each pitch (practised: on that vowel, with the breath it
  // was given there; else from the scale the tension was learnt on). The gain moves over 40 ms.
  if (!noLevel_) {
    static const double kRise = knobD("PJ_SINGER_RISE_DB", 4);
    // (... by the phrase's pitch, not the note's: a voice is louder higher up, and a phrase sung high is, but a leap
    // inside a line is not sung louder for being a leap (the owner, 2026-12-09: "the singer should maintain more of
    // a 'line' in volume instead of singing single notes louder"; on Gute Nacht each semitone a note stood over its
    // neighbours was 0.43 dB louder). The rise's key is PJ_SINGER_RISE_LINE, 1, of the way from the note's own to the
    // phrase's mean, by the notes' lengths. 0: each note's own, as before.)
    static const double kRiseLine = std::clamp(knobD("PJ_SINGER_RISE_LINE", 1), 0.0, 1.0);
    double meanKey = 0, meanW = 0;
    for (int j = 0; j < p.count; ++j) {
      const double d = std::max(0.05, note_[p.first + j].off - note_[p.first + j].on);
      meanKey += d * note_[p.first + j].key, meanW += d;
    }
    meanKey = meanW > 0 ? meanKey / meanW : 0;
    auto riseKey = [&](int key) { return double(key) + kRiseLine * (meanKey - key); };
    // (the vowels evened as the dynamics practice found them in this school's own singing: each vowel's level
    // against "ah" on its key, x PJ_SINGER_DYN_VOWEL, 1, taken off)
    static const double kDynVowel = knobD("PJ_SINGER_DYN_VOWEL", 1);
    std::vector<std::pair<double, float>> pt;
    for (int j = 0; j < p.count; ++j) {
      if ((*vowelAt)[j] < 0) continue;
      const int key = note_[p.first + j].key;
      double want = -34 + kRise * (riseKey(key) - kVoices[voice_].lo) / 12.0;
      {
        static const bool kDynOn = knobD("PJ_SINGER_DYN", 1) > 0;
        const bool scatStyle = speechSchool();
        if (kDynOn && !scatStyle && !dynVowelOff_ && kDynVowel > 0) {
          // (a word's vowel by its own practised row, src/singervowel_data.h: French's u and nasal vowels, the
          // German ü and ö and the rest were evened as the nearest of the six, and "lu-" of "lumière" and "un" sang
          // 10 dB under their neighbours. PJ_SINGER_VOWEL_OWN=0: the six.)
          static const bool kOwn = knobD("PJ_SINGER_VOWEL_OWN", 1) > 0;
          const size_t i = size_t(p.first + j);
          double db = 0;
          if (!(kOwn && i < syllOf_.size() && syllOf_[i] >= 0 && lyricVowelDb(kVoices[voice_].name, key, lyricVowelSig(lyr_[size_t(syllOf_[i])], newSyl_[i]), &db)))
            db = dynVowelDb(dynRows(kVoices[voice_].name), key, syl_[i].nucleus);
          want -= kDynVowel * db;
        }
      }
      pt.push_back({(*vowelAt)[j] - 0.05, float(std::exp(kLn10 * (std::clamp(want - (noteRow[j] && !sungAt.empty() ? noteRow[j]->levelDb : levelRow[j] && !sungAt.empty() ? levelRow[j]->plainDb : levelOf(voice_, key)), -40.0, 12.0) / 20)))});
    }
    if (!pt.empty()) {
      size_t q = 0;
      float g = pt[0].second;
      const float step = float(1 / (0.04 * kFs));
      for (size_t i = 0; i < pcm.size(); ++i) {
        while (q + 1 < pt.size() && i / kFs >= pt[q + 1].first) ++q;
        const float to = pt[q].second;
        g += std::clamp(to - g, -step * std::max(g, to), step * std::max(g, to));
        pcm[i] *= g;
      }
    }
    // (the resonances that follow the note are laid on before the level is heard, not after: they lift the 3rd and
    // 5th partials, and where those meet the vowel's first resonance (a baritone's "ah") the vowel 1.5 dB more
    // than an "ee", which the hearing then never heard. The phrase's middle is still judged on the voice without
    // them, as its level was set by: prePartial.)
    const std::vector<float> prePartial = pcm;
  // Resonances that follow the note (the author, 2026-11-26: "let's get the 3rd overtone as well as 5th overtone
  // covered with respective resonances", "the resonances follow the pitch lazily (like 10 ms delayed ...)", then
  // 2026-11-27: "they don't need to trail 10 ms but be guided through PI-control in a way that they have half
  // corrected at 10 ms",
  // "coloratura could have lower Q values with the overtone resonances ... possibly also soprano"). A singer
  // tunes resonances to the partials of the note being sung; the tract model has controls for the first two (the
  // mouth's opening, the tongue's place), so the next two are resonances after the voice: one at three times and
  // one at five times the note's pitch, each led to the pitch by a PI control (on the pitch's logarithm: half of
  // a step made good after PJ_SINGER_PARTIAL_HALF_MS, 10; the integral leaves no lag behind a glide; its damping
  // PJ_SINGER_PARTIAL_DAMP, 1: critical, a step overshot by 13 %; higher overshoots less), added to the
  // voice at PJ_SINGER_PARTIAL_DB (0: a partial on the resonance comes out 6 dB stronger; -99: none), their
  // width PJ_SINGER_PARTIAL_CENTS (200 cents; the soprano's 300, the coloratura's 400: a lower Q). Fixed
  // resonances on the scale's pitches cannot do this: all partials of a note in tune lie on them alike.
  if (!noLevel_ && vowelAt) {
    // (PJ_SINGER_PARTIAL_DB -99, none, by default since 2026-12-13: the owner, Après un rêve's mezzo alone, the
    // ringing on a loud C5 with and without: "B better" (without). 0: on, as from 2026-11-26)
    static const double kDb = knobD("PJ_SINGER_PARTIAL_DB", -99), kHalfMs = knobD("PJ_SINGER_PARTIAL_HALF_MS", 10), kDamp = knobD("PJ_SINGER_PARTIAL_DAMP", 1), kCentsAll = knobD("PJ_SINGER_PARTIAL_CENTS", 0);
    static const double kTop = knobD("PJ_SINGER_PARTIAL_TOP_HZ", 9000);
    if (kDb > -90) {
      const double cents = kCentsAll > 0 ? kCentsAll : !std::strcmp(kVoices[voice_].name, "coloratura") ? 400.0 : !std::strcmp(kVoices[voice_].name, "soprano") ? 300.0 : 200.0;  // (twice as wide as at first: the author, 2026-11-27, "should have lower Q")
      const double k = std::exp2(cents / 1200) - 1, gain = std::exp(kLn10 * (kDb / 20));  // (k = 1 / Q)
      // (the PI control: the resonance's pitch moves at kp * miss + ki * the miss's integral; its natural
      // rate w is found by trying w = 1 and timing the half way of a step)
      static const double kW = [] {
        const double z = std::max(kDamp, 0.3), dt = 1e-4;
        double y = 0, in = 0, t = 0;
        for (; y < 0.5 && t < 100; t += dt) { const double e = 1 - y; in += e * dt; y += (2 * z * e + in) * dt; }
        return t / (std::max(kHalfMs, 0.1) * 1e-3);
      }();
      const double dt = 1 / kFs, kp = 2 * std::max(kDamp, 0.3) * kW * dt, ki = kW * kW * dt * dt;
      std::vector<std::pair<double, double>> hz;  // (from when, the note's pitch)
      for (int j = 0; j < p.count; ++j)
        if ((*vowelAt)[j] >= 0) hz.push_back({(*vowelAt)[j], 440 * std::exp2((note_[p.first + j].key - 69 + note_[p.first + j].cents / 100) / 12.0)});
      if (!hz.empty()) {
        size_t q = 0;
        double lf = std::log(hz[0].second), integ = 0, s1[2] = {0, 0}, s2[2] = {0, 0}, moving = 0;
        // A resonance on the move (the author, 2026-11-27: "widen the Q and dampen most of the energy to heat
        // when the resonance is moving"): while its pitch moves at PJ_SINGER_PARTIAL_MOVE_CS (2000 cents a
        // second) or faster it is 1 + PJ_SINGER_PARTIAL_MOVE_WIDEN (3) times as wide, so what rings in it dies
        // that much sooner, and it gives PJ_SINGER_PARTIAL_MOVE_LOSS (0.8) less to the voice; in between, in
        // proportion. It is itself again 15 ms after it has come to rest.
        static const double kMoveCs = std::max(1.0, knobD("PJ_SINGER_PARTIAL_MOVE_CS", 2000)), kMoveWiden = knobD("PJ_SINGER_PARTIAL_MOVE_WIDEN", 3), kMoveLoss = std::clamp(knobD("PJ_SINGER_PARTIAL_MOVE_LOSS", 0.8), 0.0, 1.0);
        const double moveX = 1200 / std::log(2.0) * kFs / kMoveCs, moveBack = 1 - std::exp(-1 / (0.015 * kFs));
        const int part[2] = {3, 5};
        for (size_t i = 0; i < pcm.size(); ++i) {
          while (q + 1 < hz.size() && i / kFs >= hz[q + 1].first) ++q;
          const double miss = std::log(hz[q].second) - lf;
          integ += ki * miss;
          const double step = kp * miss + integ;
          lf += step;
          // (how fast the resonance is moving, 0 .. 1: up at once, back over 15 ms)
          const double mv = std::min(1.0, std::fabs(step) * moveX);
          moving = mv > moving ? mv : moving + moveBack * (mv - moving);
          const double kNow = k * (1 + kMoveWiden * moving), out = 1 - kMoveLoss * moving;
          const double f = std::exp(lf);
          const double x = pcm[i];
          double add = 0;
          for (int h = 0; h < 2; ++h) {
            const double fc = part[h] * f;
            if (fc > kTop) continue;
            // (a state-variable resonance, steady while its pitch moves; its peak gain 1)
            const double g = std::tan(M_PI * fc / kFs), a1 = 1 / (1 + g * (g + kNow)), a2 = g * a1, a3 = g * a2;
            const double v3 = x - s2[h], v1 = a1 * s1[h] + a2 * v3, v2 = s2[h] + a2 * s1[h] + a3 * v3;
            s1[h] = 2 * v1 - s1[h]; s2[h] = 2 * v2 - s2[h];
            add += kNow * v1;
          }
          pcm[i] = float(x + gain * out * add);
        }
      }
    }
  }
    // The level heard (the singer listens to herself in the rehearsal: the owner's "fix still open topics",
    // 2026-12-08). The practised tables give a held "ah"'s level for a breath and each vowel's against it at one
    // breath; in a phrase a vowel at another breath, short, among its consonants comes out up to 10 dB from the level
    // meant (Gute Nacht's "das" 11 dB over its neighbours, Après un rêve's "lu-" 8 under). Each note's vowel is
    // measured as it sounded (its middle, 0.2 .. 0.8 of it) against the level meant there (the key's own level and
    // the line's, wantOf_); what a note is off by, more or less than the phrase's notes are in the middle, is
    // taken back PJ_SINGER_HEAR_LEVEL, 0.85 (0.7 until 2026-12-09, the owner's "a 'line' in volume"), of the way, at most PJ_SINGER_HEAR_LEVEL_MOST, 8 dB, the gain moving
    // over 40 ms. A vowel under 0.1 s is not judged. 0: not.
    // (A phrase of one or two notes as well, PJ_SINGER_HEAR_SHORT, 1, in a song (not in the practices, which sing one
    // note to learn its level): it was left as it came until 2026-12-24, a tenor's lone G3 12 dB under the level meant, his
    // "E3 C#3" 8 dB softer than the same notes in a longer phrase. 0: as before.)
    static const bool kHearShort = knobD("PJ_SINGER_HEAR_SHORT", 1) > 0;
    const size_t hearLeast = kHearShort && inSong_ ? 1 : 3;
    static const double kHear = knobD("PJ_SINGER_HEAR_LEVEL", 0.85), kHearMost = knobD("PJ_SINGER_HEAR_LEVEL_MOST", 8);
    if (kHear > 0 && wantOf_.size() == size_t(p.count) && size_t(p.count) >= hearLeast) {
      // (the levels are judged on the voice without the head's resonances, as they were when render() laid those on
      // afterwards: with them in the voice, Synth::setHeadResonance, the judging took a note with much ring for a loud
      // one, 0.5 to 2 dB. They are taken out again for the measuring only, exactly: the resonances' sum is added to
      // the sound, y = x + g sum_k R_k(x), each R_k's output at a sample its own b_k (x[n] - x[n-2]) and its past, so
      // x[n] follows from y[n] and the past.)
      std::vector<float> plain;
      {
        static const double kHead = knobD("PJ_SINGER_HEAD", 1), kHeadDb = knobD("PJ_SINGER_HEAD_DB", -4.5);
        if (!headOwn() && inSong_ && kHead > 0 && kHeadDb > -90) {
          constexpr int kH = 6;
          static const double f[kH] = {1900, 2700, 3400, 4300, 5600, 7200};  // (puhuja's: Synth::tick, HEAD_RES)
          double a1[kH], a2[kH], b[kH], y1[kH] = {}, y2[kH] = {}, bs = 0, x1 = 0, x2 = 0;
          for (int k = 0; k < kH; ++k) {
            const double r = std::exp(-M_PI * (f[k] / 5) / kFs);
            a1[k] = 2 * r * std::cos(2 * M_PI * f[k] / kFs), a2[k] = -r * r, b[k] = 0.5 * (1 - r * r), bs += b[k];
          }
          const double g = kHead * std::exp(kLn10 * (kHeadDb / 20));
          plain.resize(pcm.size());
          for (size_t i = 0; i < pcm.size(); ++i) {
            double past = 0;
            for (int k = 0; k < kH; ++k) past += -b[k] * x2 + a1[k] * y1[k] + a2[k] * y2[k];
            const double x = (double(prePartial[i]) - g * past) / (1 + g * bs);
            for (int k = 0; k < kH; ++k) {
              const double y = b[k] * (x - x2) + a1[k] * y1[k] + a2[k] * y2[k];
              y2[k] = y1[k], y1[k] = y;
            }
            x2 = x1, x1 = x;
            plain[i] = float(x);
          }
        }
      }
      const std::vector<float>& judged = plain.empty() ? prePartial : plain;
      // (the notes against each other as the ear weighs them, PJ_SINGER_HEAR_LOUD, 1: the loudness meters'
      // K-weighting (ITU-R BS.1770: a shelf of +4 dB over about 1.7 kHz, the lows under 40 Hz taken out). By their
      // energy alone an "ah" sang 1.7 dB louder than its neighbours and an "ee" 1.5 dB softer, as the ear has them.
      // The phrase's middle stays the energy's, as the level was set by. 0: the energy, as before.)
      static const bool kHearLoud = knobD("PJ_SINGER_HEAR_LOUD", 1) > 0;
      // (... and with the head's resonances in, as the ear has them, PJ_SINGER_HEAR_LOUD_HEAD, 1: the ring an "ah" has
      // more of than an "ee" is heard)
      static const bool kLoudHead = knobD("PJ_SINGER_HEAR_LOUD_HEAD", 1) > 0;
      const std::vector<float>& heard = kLoudHead ? pcm : judged;
      std::vector<float> weighed;
      if (kHearLoud) {
        weighed.resize(heard.size());
        // (BS.1770's two stages at 48 kHz)
        double s1[2] = {0, 0}, s2[2] = {0, 0};
        for (size_t i = 0; i < heard.size(); ++i) {
          const double x = heard[i];
          const double w1 = x + 1.69065929318241 * s1[0] - 0.73248077421585 * s1[1];
          const double y1 = 1.53512485958697 * w1 - 2.69169618940638 * s1[0] + 1.19839281085285 * s1[1];
          s1[1] = s1[0], s1[0] = w1;
          const double w2 = y1 + 1.99004745483398 * s2[0] - 0.99007225036621 * s2[1];
          const double y2 = w2 - 2 * s2[0] + s2[1];
          s2[1] = s2[0], s2[0] = w2;
          weighed[i] = float(y2);
        }
      }
      std::vector<double> off(size_t(p.count), std::nan("")), offK(size_t(p.count), std::nan(""));
      std::vector<double> known, knownK;
      for (int j = 0; j < p.count; ++j) {
        if ((*vowelAt)[j] < 0 || std::isnan(wantOf_[size_t(j)])) continue;
        double end = wordEnd[j];
        for (int q = j + 1; q < p.count; ++q)
          if ((*vowelAt)[q] >= 0) { end = std::min(end, (*vowelAt)[q]); break; }
        const double d = end - (*vowelAt)[j];
        if (d < 0.1) continue;
        const size_t i0 = size_t(((*vowelAt)[j] + 0.2 * d) * kFs), i1 = std::min(pcm.size(), size_t(((*vowelAt)[j] + 0.8 * d) * kFs));
        if (i1 <= i0 + 480) continue;
        double e2 = 0;
        for (size_t i = i0; i < i1; ++i) e2 += double(judged[i]) * judged[i];
        const int key = note_[p.first + j].key;
        off[size_t(j)] = 10 * std::log10(e2 / double(i1 - i0) + 1e-20) - (-34 + kRise * (riseKey(key) - kVoices[voice_].lo) / 12.0) - wantOf_[size_t(j)];
        if (kHearLoud) {  // (the same vowel as the ear weighs it: its note against the others by that)
          double k2 = 0;
          for (size_t i = i0; i < i1; ++i) k2 += double(weighed[i]) * weighed[i];
          offK[size_t(j)] = 10 * std::log10(k2 / double(i1 - i0) + 1e-20) - 10 * std::log10(e2 / double(i1 - i0) + 1e-20) + off[size_t(j)];
          knownK.push_back(offK[size_t(j)]);
        }
        known.push_back(off[size_t(j)]);
      }
      if (known.size() >= hearLeast) {
        std::sort(known.begin(), known.end());
        const double mid = known.size() % 2 ? known[known.size() / 2] : 0.5 * (known[known.size() / 2 - 1] + known[known.size() / 2]);
        double midK = mid;
        if (knownK.size() == known.size()) {
          std::sort(knownK.begin(), knownK.end());
          midK = knownK.size() % 2 ? knownK[knownK.size() / 2] : 0.5 * (knownK[knownK.size() / 2 - 1] + knownK[knownK.size() / 2]);
        }
        const std::vector<double>& offN = knownK.size() == known.size() ? offK : off;
        const double midN = knownK.size() == known.size() ? midK : mid;
        static const bool kHearLog = knobD("PJ_SINGER_HEAR_LOG", 0) > 0;
        if (kHearLog) std::fprintf(stderr, "singer hears: %s phrase at %.2f s: its notes' middle %+.1f dB from the level meant\n", kVoices[voice_].name, note_[size_t(p.first)].on, mid);
        std::vector<std::pair<double, float>> hp;
        for (int j = 0; j < p.count; ++j) {
          if ((*vowelAt)[j] < 0) continue;
          // (... and the phrase's middle itself is brought to the level meant, PJ_SINGER_HEAR_LEVEL_WHOLE, 1, of the
          // way, at most 10 dB with the note's own: a mezzo's and a baritone's phrases sit within a dB of it, a
          // contralto's were 6 dB under and a tenor's 4 with their own practised dynamics, a choir out of balance)
          static const double kWhole = knobD("PJ_SINGER_HEAR_LEVEL_WHOLE", 1);
          const double c = std::clamp((std::isnan(offN[size_t(j)]) ? 0.0 : std::clamp(-kHear * (offN[size_t(j)] - midN), -kHearMost, kHearMost)) - kWhole * mid, -10.0, 10.0);
          if (kHearLog && !std::isnan(offN[size_t(j)]))
            std::fprintf(stderr, "singer hears: note at %.2f s key %d: %+.1f dB from the level meant, %+.1f given\n", note_[p.first + j].on, note_[p.first + j].key, offN[size_t(j)] - midN, c);
          // (where the gain moves: 50 ms before the vowel, in the consonant that leads it in. A vowel joined to the
          // vowel before it (a melisma's next note, "zieh ich") has no consonant there: the move, begun 50 ms early,
          // fell on the end of the vowel before, and where the two notes' gains differ by 8 dB (Gute Nacht's
          // "zieh" -4.3, "ich" +3.5; "wie-" -3.0, its second note +4.6) that end jumped out for 60 ms, 12 and 14 dB
          // over the note it ended (the owner, 2026-12-14: "the I and wIeder are bouncing off the scale"). Such a
          // vowel's gain now moves from PJ_SINGER_HEAR_JOIN_MS, 0, ms before its beginning; 50: as before.)
          static const double kJoinLead = knobD("PJ_SINGER_HEAR_JOIN_MS", 0) * 1e-3;
          bool joined = false;
          for (const Phone& ph : phone)
            if (ph.word != j && ph.nucleus && std::fabs(ph.end - (*vowelAt)[j]) < 0.012) joined = true;
          hp.push_back({(*vowelAt)[j] - (joined ? kJoinLead : 0.05), float(std::exp(kLn10 * (c / 20)))});
        }
        if (!hp.empty()) {
          size_t q = 0;
          float g = hp[0].second;
          const float step = float(1 / (0.04 * kFs));
          for (size_t i = 0; i < pcm.size(); ++i) {
            while (q + 1 < hp.size() && i / kFs >= hp[q + 1].first) ++q;
            const float to = hp[q].second;
            g += std::clamp(to - g, -step * std::max(g, to), step * std::max(g, to));
            pcm[i] *= g;
          }
        }
      }
    }
  }
  // The breath in (the author, 2026-11-27: "breathing in is an usual part of the singing, too"). The speaker's
  // breath before a phrase is there, but the level each note is brought to takes it down with the voice (a
  // soprano's 43 dB under her first vowel: not heard). What sounds before the phrase's first consonant or vowel
  // is raised 18 dB for a woman's voice and 12 dB for a man's (15 and 9 at first: the breath then 27 to 29 dB under
  // the first vowel; the author: "breathing in could be louder";
  // PJ_SINGER_BREATH_DB sets it for all, 0: as it was), easing back over its last 30 ms.
  breathEnd_ = phone.empty() ? 0.0 : std::max(0.0, phone[0].start);
  if (!noLevel_ && !phone.empty()) {
    static const double kBDb = knobD("PJ_SINGER_BREATH_DB", -99);
    const float kB = float(std::exp(kLn10 * ((kBDb > -90 ? kBDb : kVoices[voice_].woman >= 0.5f ? 18.0 : 12.0) / 20)));
    // (the raise ends PJ_SINGER_BREATH_CLEAR, 0.06 s, before the first sound: the voice leads its first sound in
    // with a swing of the air as the pressure comes on, 40 ms before it and 25 dB over the breath as the voice
    // gives it; raised with the breath it was a thud as loud as the vowels before a phrase that begins after a
    // deep breath in a rest (found 2026-12-08 in a Portuguese test song, before the phrases at 5.2 and 13.0 s).
    // 0: raised up to the first sound, as before.)
    static const double kClear = knobD("PJ_SINGER_BREATH_CLEAR", 0.06);
    const size_t end = std::min(pcm.size(), size_t(std::max(0.0, phone[0].start - kClear) * kFs)), ease = size_t(0.03 * kFs);
    for (size_t i = 0; i < end; ++i) {
      const float x = end - i < ease ? float(end - i) / ease : 1.0f;
      pcm[i] *= 1 + (kB - 1) * x * x;
    }
  }
  // Consonants against vowels (the author, 2026-11-27: "now the vowels are a bit too powerful in comparison to
  // the consonants with all these resonances likely, perhaps just make consonants a little stronger (+2 db) and
  // vowels a little less strong (like -3 db)", "it is possible that the inbalance only existed for soprano and
  // coloratura"). For those two voices a syllable's nucleus is brought down 3 dB and the consonants around it
  // up 2 dB, the gain moving between them over about 8 ms; PJ_SINGER_VOWEL_DB and PJ_SINGER_CONS_DB set them
  // for every voice.
  if (!noLevel_ && !phone.empty()) {
    static const double kVDb = knobD("PJ_SINGER_VOWEL_DB", 99), kCDb = knobD("PJ_SINGER_CONS_DB", 99);
    const bool high = !std::strcmp(kVoices[voice_].name, "coloratura") || !std::strcmp(kVoices[voice_].name, "soprano");
    const float kV = float(std::exp(kLn10 * ((kVDb < 90 ? kVDb : high ? -3.0 : 0.0) / 20))), kC = float(std::exp(kLn10 * ((kCDb < 90 ? kCDb : high ? 2.0 : 0.0) / 20)));
    if (kV != 1 || kC != 1) {
      const float a = float(1 - std::exp(-1 / (0.003 * kFs)));
      size_t q = 0;
      float g = phone[0].nucleus ? kV : kC;
      for (size_t i = 0; i < pcm.size(); ++i) {
        const double t = i / kFs;
        while (q + 1 < phone.size() && t >= phone[q + 1].start) ++q;
        g += a * ((phone[q].nucleus ? kV : kC) - g);
        pcm[i] *= g;
      }
    }
  }
  // No consonant louder than its vowel (SingerDesign.md 13, the words' measure; step 4's rehearsal). The hisses are
  // the speaker's, made to carry in speech: beside a sung vowel most stand well under it, but an s or z before a soft
  // vowel stood up to 13 dB over it in its loudest 10 ms ("soll", "selbst" in Gute Nacht), as did an l or r kept on
  // the breath of a loud note before a soft one. The singer hears it and eases just those: where a consonant's 10 ms
  // level is over its own syllable's vowel (the vowel's median level) by more than PJ_SINGER_CONS_CAP_DB (0; 99:
  // none), it is brought down to that, the gain moving over about 3 ms each way. The others are not touched.
  static const double kCapDb = knobD("PJ_SINGER_CONS_CAP_DB", 0);
  if (!noLevel_ && kCapDb < 90 && !phone.empty()) {
    const int hop = int(0.005 * kFs), win = 2 * hop;
    auto power = [&](size_t a) {
      double e = 0;
      const size_t b = std::min(pcm.size(), a + size_t(win));
      for (size_t i = a; i < b; ++i) e += double(pcm[i]) * pcm[i];
      return b > a ? e / double(b - a) : 0.0;
    };
    std::vector<double> vowel(size_t(p.count), -1.0);  // (each note's vowel: its median power, from 20 ms in)
    for (const Phone& ph : phone) {
      if (!ph.nucleus) continue;
      std::vector<double> e;
      for (size_t a = size_t((ph.start + 0.02) * kFs); a + size_t(win) <= std::min(pcm.size(), size_t(ph.end * kFs)); a += size_t(hop)) e.push_back(power(a));
      if (e.size() < 3) continue;
      std::nth_element(e.begin(), e.begin() + long(e.size() / 2), e.end());
      vowel[size_t(ph.word)] = e[e.size() / 2];
    }
    std::vector<float> gain;
    const double over = std::exp(kLn10 * kCapDb / 10);
    for (const Phone& ph : phone) {
      if (ph.nucleus || vowel[size_t(ph.word)] <= 0) continue;
      const double most = over * vowel[size_t(ph.word)];
      for (size_t a = size_t(std::max(0.0, ph.start) * kFs); a < std::min(pcm.size(), size_t(ph.end * kFs)); a += size_t(hop)) {
        // (the window centred on the hop)
        const double e = power(a >= size_t(hop / 2) ? a - size_t(hop / 2) : 0);
        if (e <= most) continue;
        if (gain.empty()) gain.assign(pcm.size(), 1.0f);
        const float g = float(std::sqrt(most / e));
        for (size_t i = a; i < std::min(pcm.size(), a + size_t(hop)); ++i) gain[i] = std::min(gain[i], g);
      }
    }
    if (!gain.empty()) {
      // (smoothed both ways, so that it has no lag: the easing begins before the consonant's loud part)
      const float a = float(1 - std::exp(-1 / (0.003 * kFs)));
      float g = 1;
      for (size_t i = 0; i < gain.size(); ++i) { g += a * (gain[i] - g); g = std::min(g, gain[i]); gain[i] = g; }
      g = 1;
      for (size_t i = gain.size(); i-- > 0;) { g += a * (gain[i] - g); gain[i] = g; }
      for (size_t i = 0; i < pcm.size(); ++i) pcm[i] *= gain[i];
    }
  }
  return pcm;
}

void JazzSinger::sing(Phrase& p) {
  inSong_ = true;
  // Each note's sung part runs from its beat to its end: where the key is let go, or (the next
  // note following at once) where the next syllable's consonants begin, which stand before the
  // beat. The consonants' lengths are puhuja's; they are learnt from a first rendering, and the
  // phrase is sung again with the lengths corrected until every beat is within 4 ms.
  const int n = p.count;
  std::vector<double> cons(n, 0.0), vowelMs(n), restMs(n), at;
  for (int j = 0; j < n; ++j) {
    const int i = p.first + j;
    if (!lyr_.empty() && syllOf_[size_t(i)] >= 0) {
      if (newSyl_[size_t(i)]) cons[j] = 0.07 * double(lyr_[size_t(syllOf_[size_t(i)])].onset.size());
      continue;
    }
    for (char c : syl_[i].cons)
      if (c) cons[j] += 0.07;
  }
  double lead = 0, bestLead = 0, best = 1e9, bestBreath = 0;
  // (the phrase's last sound on the written cut-off, SingerDesign.md 8.1: "the coda's release on the cut-off". The
  // last note was asked its written length and never checked: its word sounded up to 130 ms short of it, by the
  // consonants that end it and by the voice, so four singers on one chord stopped 70 ms apart on average. Now what
  // it ends early or late by is given to its length, as the beats are corrected. PJ_SINGER_CUTOFF=0: as before.)
  static const bool kCutoff = knobD("PJ_SINGER_CUTOFF", 1) > 0;
  double endAdj = 0;
  // (... and every note that ends on a silence inside the phrase, a breath's or a rest's (SingerDesign.md 10.2: "a
  // section's ... cut-off, final consonant ... is decided once, by the section, and each seat takes it with its small
  // spread"): measured on Abide with me, where two to five voices stopped together their last sounds lay 36 ms apart
  // (median; 59 at the 75th, 207 at most), a word ending on its vowel 30 to 50 ms past the written end, one ending on
  // a consonant 15 to 35 ms before it. What such a note ends early or late by is given to its length, and the silence
  // after it takes the difference: the next beat stays. PJ_SINGER_CUTOFF_MID=0: as before.)
  static const bool kCutoffMid = kCutoff && knobD("PJ_SINGER_CUTOFF_MID", 1) > 0;
  // (where a note ends: its own end, or the section's, cutTogether)
  auto endAim = [&](int i) { return size_t(i) < cutAt_.size() && cutAt_[size_t(i)] >= 0 ? cutAt_[size_t(i)] : note_[size_t(i)].off; };
  std::vector<double> endAdjAt(size_t(n), 0.0);
  static const double kRestLeastMs = knobD("PJ_SINGER_REST_LEAST_MS", 60);
  // (the rehearsal's check that the consonants fit before their beats, SingerDesign.md 6.7. They stand in the note
  // before, and a cluster after a short note left it almost no vowel: "men-(a) Strauss" in Gute Nacht, 270 ms of
  // sch-t-r in a note of 305 ms. Where they take over PJ_SINGER_CONS_ROOM, 0.5, of the time from the note before's
  // beat, they are asked quicker, to fit, down to PJ_SINGER_CONS_QUICK, 0.6 of their length, and the phrase is
  // rehearsed again. 0: never.)
  static const double kRoom = knobD("PJ_SINGER_CONS_ROOM", 0.5), kQuick = knobD("PJ_SINGER_CONS_QUICK", 0.6);
  consFit_.assign(size_t(n), 1.0);
  std::vector<double> bestAt, bestMs, bestRest;
  std::vector<float> pcm, bestPcm, bestChest;
  const double t0 = note_[p.first].on;
  // The rehearsal is silent (SingerDesign.md 6.7, the build order's step 4; PJ_SINGER_REHEARSE, 1): the voice plans
  // its sounds' times when it is told them, before any sound is made, so the consonants' lengths are learnt from
  // the plan alone, up to PJ_SINGER_REHEARSE_MOST (8) times, and the phrase is sung once, with each note's
  // expression at the place its vowel is known to come (it was sung up to four times, the expression placed by
  // the pass before's beat). 0: the four sung passes.
  static const bool kRehearse = knobD("PJ_SINGER_REHEARSE", 1) > 0;
  static const int kRehearseMost = int(knobD("PJ_SINGER_REHEARSE_MOST", 8));
  for (int pass = 0; pass < (kRehearse ? kRehearseMost + 1 : 4); ++pass) {
    // (the last of a silent rehearsal: sung, on the best plan found)
    const bool sungNow = !kRehearse || pass == kRehearseMost || (pass > 0 && best < 0.008);
    if (kRehearse && sungNow) {
      vowelMs = bestMs, restMs = bestRest;
      dry_ = false;
      pcm = take(p, vowelMs, restMs, bestAt, &at, &lead);
      static const bool kCheck = knobD("PJ_SINGER_REHEARSE_CHECK", 0) > 0;  // (the sung times against the planned ones)
      if (kCheck) {
        double off = std::fabs(lead - bestLead);
        for (int j = 0; j < n; ++j) off = std::max(off, std::fabs(at[j] - bestAt[j]));
        std::fprintf(stderr, "singer rehearsal: phrase at %.2f s sung after %d silent passes, worst beat %.1f ms off, sung against planned %.3f ms\n", t0, pass, 1000 * best, 1000 * off);
      }
      bestPcm = pcm, bestChest = takeChest_, bestLead = lead, bestBreath = breathEnd_, bestAt = at;
      break;
    }
    dry_ = kRehearse;
    for (int j = 0; j < n; ++j) {
      const SungNote& s = note_[p.first + j];
      if (j + 1 < n) {
        const double nextCons = note_[p.first + j + 1].on - cons[j + 1];
        // (cons under 0: the voice made this note's sound shorter than asked, a vowel that runs into the next
        // syllable's vowel 60 ms, one before a comma 130 ms; it is asked that much longer, past its written end.
        // Before, a note could only be made later, never earlier, and what came early stayed early and added up:
        // in Après un rêve 17 of 22 phrases ended 50 to 560 ms ahead of their beats. PJ_SINGER_EARLY_FIX=0: so.)
        static const bool kEarlyFix = knobD("PJ_SINGER_EARLY_FIX", 1) > 0;
        const double slack = kEarlyFix ? std::max(0.0, -cons[j + 1]) : 0.0;
        double end = std::max(s.on + 0.04, std::min(s.off + slack, nextCons));
        if (endAdjAt[size_t(j)] != 0 && nextCons - end > 0.001 * kRestLeastMs) end = std::clamp(end + endAdjAt[size_t(j)], s.on + 0.04, nextCons - 0.001 * kRestLeastMs);
        vowelMs[j] = 1000 * (end - s.on);
        restMs[j] = std::max(0.0, 1000 * (nextCons - end));
        // (an unweighted syllable at its word's end gives a tenth of its time away, to the word
        // that follows: the weighted ones have theirs whole)
        // (the share and its most are the style's, word_gap_share and word_gap_most_ms: a tenth everywhere, and in
        // the classical school's styles, jazz and ballad 30 ms at most: legato, the words joined. On a note of 1.5 s the tenth was a
        // hole of 150 ms between two words. PJ_SINGER_WORD_GAP_MOST_MS: that for every style; 0: no limit.)
        if (weight_[p.first + j] < 0.2 && wordStart_[p.first + j + 1] && vowelMs[j] > 150) {
          static const double kMostKnob = knobD("PJ_SINGER_WORD_GAP_MOST_MS", -1);
          const SingerStyleRow& sr = styleRow();
          const double most = kMostKnob >= 0 ? kMostKnob : double(sr.wordGapMostMs);
          const double gap = most > 0 ? std::min(double(sr.wordGapShare) * vowelMs[j], most) : double(sr.wordGapShare) * vowelMs[j];
          restMs[j] += gap;
          vowelMs[j] -= gap;
        }
        // (too short for a rest: sung through. Under PJ_SINGER_REST_LEAST_MS, 60: it was 20, and a pause of two or
        // three of the voice's 15 ms stops after a closing consonant left the syllable after it without voice: in
        // Après un rêve "in-con" of "inconnues", 1.2 s of silence in the phrase (the owner, 2026-12-08: "in
        // 'inconnues' the female singer has a hickup"), and "l'au" of "l'aurore", 0.25 s. Why the voice does not
        // start again after so short a stop is open, in src/puhuja.)
        const double kRestLeast = kRestLeastMs;
        if (restMs[j] < kRestLeast) { vowelMs[j] += restMs[j]; restMs[j] = 0; }
        // (a rest is sung as whole 15 ms stops: what the rounding leaves goes to the note, so that the two together
        // are the time asked; without it a 66 ms rest was 60 and a 68 ms one 75, and the correction circled 14 ms
        // either side of the beat)
        if (kEarlyFix && restMs[j] > 0) {
          const double whole = 15.0 * double(std::lround(restMs[j] / 15.0));
          vowelMs[j] += restMs[j] - whole;
          restMs[j] = whole;
        }
      } else {
        vowelMs[j] = 1000 * std::max(0.08, s.off - s.on + endAdj);
        restMs[j] = 0;
      }
    }
    // (the expression needs the notes' places in the sound: from the second rendering on, each
    // note where the first had its beat's lead plus its own time)
    std::vector<double> sungAt;
    if (pass > 0 && !kRehearse)
      for (int j = 0; j < n; ++j) sungAt.push_back(at[j] < 0 ? -1.0 : lead + (note_[p.first + j].on - t0));
    pcm = take(p, vowelMs, restMs, sungAt, &at, &lead);
    dry_ = false;
    // (a consonant longer than taken makes its note and every later one late: each note is
    // corrected by its lateness beyond the note before it)
    double worst = 0, before = 0;
    for (int j = 1; j < n; ++j) {
      if (at[j] < 0) continue;
      const double err = (at[j] - lead) - (note_[p.first + j].on - t0);  // + late
      worst = std::max(worst, std::fabs(err));
      static const bool kEarly = knobD("PJ_SINGER_EARLY_FIX", 1) > 0;
      cons[j] = std::clamp(cons[j] + (err - before), kEarly ? -0.4 : 0.0, 0.4);
      before = err;
    }
    if (kCutoff && n > 0 && at[size_t(n - 1)] >= 0 && sungLen_.size() == size_t(n) && sungLen_[size_t(n - 1)] > 0) {
      const double endErr = (at[size_t(n - 1)] - lead + sungLen_[size_t(n - 1)]) - (endAim(p.first + n - 1) - t0);  // + late
      worst = std::max(worst, std::fabs(endErr));
      // (at most 0.4 s, or 0.12 of the note where that is more: the voice sings a held vowel some 7 % shorter than asked,
      // and a phrase's last note of 7.8 s ended 0.19 s early with 0.4 s at most)
      const double most = std::max(0.4, 0.12 * (note_[size_t(p.first + n - 1)].off - note_[size_t(p.first + n - 1)].on));
      endAdj = std::clamp(endAdj - endErr, -most, most);
      static const bool kEndTrace = knobD("PJ_SINGER_CUTOFF_TRACE", 0) > 0;
      if (kEndTrace)
        std::fprintf(stderr, "singer cutoff %u: last note at %.3f pass %d end %+.1f ms, asked v%.0f, adj now %+.1f ms\n", salt_, note_[size_t(p.first + n - 1)].on, pass, 1e3 * endErr, vowelMs[size_t(n - 1)], 1e3 * endAdj);
    }
    if (kCutoffMid && sungLen_.size() == size_t(n))
      for (int j = 0; j + 1 < n; ++j) {
        if (at[size_t(j)] < 0 || sungLen_[size_t(j)] <= 0 || restMs[j] <= 0) continue;
        const double endErr = (at[size_t(j)] - lead + sungLen_[size_t(j)]) - (endAim(p.first + j) - t0);  // + late
        worst = std::max(worst, std::fabs(endErr));
        const double most = std::max(0.4, 0.12 * (note_[size_t(p.first + j)].off - note_[size_t(p.first + j)].on));
        endAdjAt[size_t(j)] = std::clamp(endAdjAt[size_t(j)] - endErr, -most, most);
        static const bool kEndTrace = knobD("PJ_SINGER_CUTOFF_TRACE", 0) > 0;  // (each pass: a note's end against its written one)
        if (kEndTrace)
          std::fprintf(stderr, "singer cutoff %u: note at %.3f pass %d end %+.1f ms, asked v%.0f r%.0f, adj now %+.1f ms\n", salt_, note_[p.first + j].on, pass,
                       1e3 * endErr, vowelMs[j], restMs[j], 1e3 * endAdjAt[size_t(j)]);
      }
    if (kRoom > 0 && lmBegin_.size() == size_t(n))
      for (int j = 1; j < n; ++j) {
        if (at[j] < 0 || lmBegin_[size_t(j)] < 0 || at[j - 1] < 0) continue;
        const double c = at[j] - lmBegin_[size_t(j)], room = kRoom * (note_[p.first + j].on - note_[p.first + j - 1].on);
        if (c > room + 0.005 && consFit_[size_t(j)] > kQuick + 1e-6) {
          consFit_[size_t(j)] = std::max(kQuick, consFit_[size_t(j)] * room / c);
          worst = std::max(worst, 1.0);  // (not the pass to keep: sung again with the quicker ones)
        }
      }
    if ((pass > 0 || kRehearse) && worst < best) { best = worst; bestPcm = pcm; bestChest = takeChest_; bestLead = lead; bestBreath = breathEnd_; bestAt = at; bestMs = vowelMs; bestRest = restMs; }  // (the first sung one: without the expression)
    static const bool kTrace = knobD("PJ_SINGER_TRACE", 0) > 0;
    if (kTrace) {
      std::fprintf(stderr, "singer: phrase at %.2f s, pass %d, worst %.0f ms, lead %.0f ms:", t0, pass, 1000 * worst, 1000 * lead);
      for (int j = 0; j < n; ++j)
        std::fprintf(stderr, " %s%s%+.0f(v%.0f r%.0f)", syl_[p.first + j].cons, spell(syl_[p.first + j].nucleus),
                     at[j] < 0 ? -999.0 : 1000 * ((at[j] - lead) - (note_[p.first + j].on - t0)), vowelMs[j], restMs[j]);
      std::fprintf(stderr, "\n");
    }
    if (!kRehearse && pass > 0 && worst < 0.008) break;  // (puhuja's lengths come in steps of about 10 ms)
  }
  pcm = std::move(bestPcm);
  // (PJ_SINGER_LANDMARKS=1: where the phrase's sounds fell against the written notes: for each note the singer, the
  // written beginning and end (s), then ms: its first consonant before the beat, its vowel's beginning off the beat,
  // its vowel's end and its word's last sound against the written end; the note's place in the phrase, its text)
  if (std::getenv("PJ_SINGER_LANDMARKS") && lmBegin_.size() == size_t(n) && sungLen_.size() == size_t(n))
    for (int j = 0; j < n; ++j) {
      if (bestAt[size_t(j)] < 0) continue;
      const SungNote& x = note_[p.first + j];
      const double v = t0 + bestAt[size_t(j)] - bestLead;
      std::fprintf(stderr, "landmark %u %.3f %.3f cons %.0f vowel %+.1f vend %+.0f wend %+.0f %s %s%s\n", salt_, x.on, x.off, 1e3 * (bestAt[size_t(j)] - lmBegin_[size_t(j)]), 1e3 * (v - x.on),
                   1e3 * (v + lmVowelEnd_[size_t(j)] - bestAt[size_t(j)] - x.off), 1e3 * (v + sungLen_[size_t(j)] - x.off), j + 1 == n ? "last" : j == 0 ? "first" : "mid",
                   syl_[p.first + j].cons, spell(syl_[p.first + j].nucleus));
      std::fprintf(stderr, "landkey %u %.3f %d %.2f\n", salt_, v, x.key, size_t(j) < consFit_.size() ? consFit_[size_t(j)] : 1.0);
      // (... and the words: a syllable's text where one begins on the note, "+" before it where it begins a word)
      if (!lyr_.empty() && syllOf_[size_t(p.first + j)] >= 0 && newSyl_[size_t(p.first + j)])
        std::fprintf(stderr, "landword %u %.3f %s%s\n", salt_, v, wordStart_[p.first + j] ? "+" : "", lyr_[size_t(syllOf_[size_t(p.first + j)])].text.c_str());
    }
  consFit_.clear();
  lead = bestLead;
  // (the voice at the level the level hold is set for; the singer's fader, PJ_SINGER_GAIN, comes
  // after the hold: render())
  for (float& v : pcm) v *= 6.0f;
  for (float& v : bestChest) v *= 6.0f;
  // (a held note's piece after a breath inside it, setScore: its vowel back in softly, over PJ_SINGER_HOLD_IN_S,
  // 0.4 s, a raised cosine from nothing: the seat re-entering under the others who sang on)
  if (note_[size_t(p.first)].reentry) {
    static const double kIn = knobD("PJ_SINGER_HOLD_IN_S", 0.4);
    const long a = std::max(0L, std::lround((lead - 0.01) * kFs)), len = std::max(1L, std::lround(kIn * kFs));
    for (std::vector<float>* v : {&pcm, &bestChest}) {
      for (long i = 0; i < a && i < long(v->size()); ++i) (*v)[size_t(i)] = 0;
      for (long i = 0; i < len && a + i < long(v->size()); ++i) (*v)[size_t(a + i)] *= float(0.5 - 0.5 * std::cos(M_PI * double(i) / double(len)));
    }
  }
  p.pcm = std::move(pcm);
  p.chest = std::move(bestChest);
  p.chest.resize(p.chest.empty() ? 0 : p.pcm.size(), 0.0f);
  p.start = t0 - lead;
  if (!whistle_.empty()) whistleShape(p, &p.pcm);  // (a coloratura's top in the whistle mechanism: planFry)
  // (PJ_SINGER_LABELS=FILE: where each note's sung part lies in the rendering, for measuring:
  // start s, length s, key, cents asked, the syllable's nucleus, its weight)
  static std::FILE* lab = std::getenv("PJ_SINGER_LABELS") ? std::fopen(std::getenv("PJ_SINGER_LABELS"), "w") : nullptr;
  if (lab)
    for (int j = 0; j < n && j < int(bestAt.size()); ++j)
      if (bestAt[j] >= 0) {
        // (PJ_SINGER_LABEL_CONS: two more columns, the syllable's first consonant, "-" for none, and its closing one)
        static const bool kCons = std::getenv("PJ_SINGER_LABEL_CONS") != nullptr;
        const Syllable& ys = syl_[p.first + j];
        if (kCons)
          std::fprintf(lab, "%.4f %.4f %d %.1f %c %.2f %c %c\n", p.start + bestAt[j], bestMs[j] / 1000, note_[p.first + j].key, note_[p.first + j].cents,
                       ys.nucleus, weight_[p.first + j], ys.cons[0] ? ys.cons[0] : '-', ys.coda ? ys.coda : '-');
        else
        std::fprintf(lab, "%.4f %.4f %d %.1f %c %.2f\n", p.start + bestAt[j], bestMs[j] / 1000, note_[p.first + j].key, note_[p.first + j].cents,
                     syl_[p.first + j].nucleus, weight_[p.first + j]);
        std::fflush(lab);
      }
  {  // (the words as sung, for the karaoke)
    std::lock_guard<std::mutex> lock(gKaraokeMutex);
    bool first = true;
    for (int j = 0; j < n && j < int(bestAt.size()); ++j) {
      if (bestAt[j] < 0) continue;
      const SungNote& sn = note_[size_t(p.first + j)];
      const double at = p.start + bestAt[j], len = bestMs[j] / 1000;
      if (!lyricHasLetters(sn.lyric)) {  // (a melisma's further note: its syllable sounds on)
        if (!first && !gKaraoke.empty() && gKaraoke.back().singer == salt_) gKaraoke.back().len = std::max(gKaraoke.back().len, at + len - gKaraoke.back().at);
        continue;
      }
      KaraokeSyl k;
      k.at = at, k.len = len, k.text = sn.lyric, k.singer = salt_;
      k.key = sn.key, k.voice = voice_ >= 0 ? kVoices[voice_].name : "";
      k.word = !lyr_.empty() && syllOf_[size_t(p.first + j)] >= 0 ? lyr_[size_t(syllOf_[size_t(p.first + j)])].wordStart : true;
      k.phrase = first;
      gKaraoke.push_back(k);
      first = false;
    }
  }
  if (keysVideoEnabled() && salt_ < 128) {  // (-out_mp4: the line it sang, its pitch heard from its own sound: src/keysvideo.h)
    std::vector<KeysSungSpan> spans;
    for (int j = 0; j < n && j < int(bestAt.size()); ++j)
      if (bestAt[j] >= 0) {
        const size_t i = size_t(p.first + j);
        KeysSungSpan q{p.start + bestAt[j], bestMs[j] / 1000, note_[i].key + note_[i].cents / 100.0};
        const LyricSyl* l = !lyr_.empty() && i < syllOf_.size() && syllOf_[i] >= 0 ? &lyr_[size_t(syllOf_[i])] : nullptr;
        if (l ? !l->nucleus.empty() : i < syl_.size()) {
          const Ph a = l ? l->nucleus.front() : phOf(syl_[i].nucleus), b = l ? l->nucleus.back() : a;
          for (int e = 0; e < 2; ++e) q.f1[e] = float(Synth::tableFormant(e ? b : a, 0)), q.f2[e] = float(Synth::tableFormant(e ? b : a, 1));
        }
        spans.push_back(q);
      }
    keysVideoSungPhrase(salt_, p.pcm.data(), p.pcm.size(), p.start, kFs, spans);
  }
  p.lead = lead;
  p.breath = std::min(bestBreath, lead);
  if (soul_) soulBreath(*soul_, p.first, p.pcm.data(), p.pcm.size(), p.breath);  // (the meant, heard breath before a big phrase: src/sing_soul.h)
  p.done = true;
}

void JazzSinger::render(float* out, int n) {
  // A phrase is sung once its first note is within 1.5 s (its breath and consonants come before
  // the beat), and laid over what is already there (the breath over the last note's end).
  const double until = (at_ + n) / kFs + 1.5;
  while (next_ < phrase_.size() && note_[phrase_[next_].first].on <= until) {
    Phrase& p = phrase_[next_++];
    sing(p);
    const long s0 = std::lround(p.start * kFs);
    // (the breath before a phrase is its first 0.4 s: where the last phrase still sounds or the
    // rendering has passed, it is cut, the rest faded in over 20 ms)
    long from = std::max(0L, at_ - s0);
    // (no breath while the last phrase's last note is still sung: the breath is cut to the rest
    // there is, down to the 0.15 s before the first beat, where the first consonant is)
    const long sung = std::lround((lastEnd_ - p.start) * kFs), keep = std::lround((p.lead - 0.15) * kFs);
    from = std::max(from, std::min(sung, std::max(0L, keep)));
    const long len = long(p.pcm.size());
    // The breath in, in time (the author, 2026-11-27: "breathing in could be louder and before phrase and like
    // one beat before the 1 beat of the bar where the phrase begins (if the phrase begins between beats 1-2),
    // the breathing can be a bit louder, like 3 db louder if it is quickly between singing"). A phrase that
    // begins on a bar's first beat or within its first quarter note has its breath begin one beat before that
    // bar's first beat (PJ_SINGER_BREATH_BEAT=0: just before the phrase, as every other); never while the last
    // phrase's last note is sung: then it follows that note at once, and what does not fit before the first
    // consonant is cut from its beginning. A breath with less than PJ_SINGER_BREATH_QUICK_S (1 s) between the
    // last note and the first consonant is PJ_SINGER_BREATH_QUICK_DB (3) louder.
    static const double kOnBeat = knobD("PJ_SINGER_BREATH_BEAT", 1), kQuickS = knobD("PJ_SINGER_BREATH_QUICK_S", 1), kQuickDb = knobD("PJ_SINGER_BREATH_QUICK_DB", 3);
    static const bool kBreathSplit = knobD("PJ_SINGER_BREATH_SPLIT", 1) > 0;
    static const double kBreathClear = std::max(0.0, knobD("PJ_SINGER_BREATH_CLEAR", 0.06));
    const long B = std::clamp(std::lround(p.breath * kFs), 0L, len);
    long splitB = B;
    bool movedBreath = false;
    {
      const SungNote& n0 = note_[p.first];
      long dst = s0;
      if (kOnBeat > 0 && n0.inBar >= 0 && n0.inBar <= 1.0f && n0.beatLen > 0)
        dst = std::min(dst, std::lround((n0.on - (n0.inBar + 1.0) * n0.beatLen) * kFs));
      dst = std::max({dst, at_, std::lround(lastEnd_ * kFs)});
      const long cut = std::max(0L, dst - s0), shift = std::min(0L, dst - s0);  // (cut from its beginning; or moved earlier)
      if (keysVideoEnabled() && salt_ < 128)
        keysVideoSungBreath(salt_, voiceName(), (s0 + shift + std::min(cut, B)) / kFs, (s0 + shift + B) / kFs, note_[p.first + p.count - 1].off, p.fill0, p.fill1);
      // When the breath is moved earlier (shift < 0), split before the ~40 ms pre-onset lead-in
      // (PJ_SINGER_BREATH_CLEAR) so the lead-in stays attached to the first phone and the stationary
      // phrase fades in cleanly instead of stepping at sample B.
      if (kBreathSplit && shift < 0 && B > 0) {
        splitB = std::max(0L, B - std::lround(kBreathClear * kFs));
        movedBreath = cut < splitB;
      }
      // (a breath taken inside a held note, setScore's reentry: a seat's sneaked breath under the others, not the quick
      // one's louder catch, PJ_SINGER_HOLD_BREATH_DB, -6, under a breath's usual level)
      static const double kHoldBreathDb = knobD("PJ_SINGER_HOLD_BREATH_DB", -6);
      const float gq = n0.reentry ? float(std::exp(kLn10 * (kHoldBreathDb / 20)))
                     : (s0 + B) / kFs - lastEnd_ < kQuickS ? float(std::exp(kLn10 * (kQuickDb / 20))) : 1.0f;
      if (knobD("PJ_SINGER_TRACE", 0) > 0)
        std::fprintf(stderr, "singer: breath for the phrase at %.2f s: in bar %.2f, beat %.3f s, gap %.2f s, breath %.2f s, begins %.2f s before the note, cut %.2f s%s\n", n0.on, n0.inBar, n0.beatLen,
                     s0 / kFs + p.breath - lastEnd_, p.breath, n0.on - (s0 + shift + cut) / kFs, cut / kFs, gq > 1 ? ", quick" : "");
      if (cut < splitB) {
        if (head_ + size_t(s0 + splitB - at_) > ahead_.size()) ahead_.resize(head_ + size_t(s0 + splitB - at_), 0.0f);
        if (!p.chest.empty()) aheadChest_.resize(ahead_.size(), 0.0f);
        const long in = cut > 0 ? 960 : 240, outFade = shift < 0 ? std::min(960L, splitB - cut) : 0;
        for (long i = cut; i < splitB; ++i) {
          float g = gq * std::min(1.0f, float(i - cut) / in);
          if (outFade && splitB - i < outFade) g *= float(splitB - i) / outFade;
          ahead_[head_ + size_t(s0 + shift + i - at_)] += g * p.pcm[size_t(i)];
          if (!p.chest.empty()) aheadChest_[head_ + size_t(s0 + shift + i - at_)] += g * p.chest[size_t(i)];
        }
      }
    }
    from = std::max(from, splitB);
    lastEnd_ = note_[p.first + p.count - 1].off;
    if (from >= len) { p.pcm.clear(); p.chest.clear(); continue; }
    if (head_ + size_t(s0 + len - at_) > ahead_.size()) ahead_.resize(head_ + size_t(s0 + len - at_), 0.0f);
    if (!p.chest.empty()) aheadChest_.resize(ahead_.size(), 0.0f);
    const long fade = from > splitB ? 1440 : movedBreath ? std::min(720L, std::max(0L, len - from)) : 0;
    for (long i = from; i < len; ++i) {
      const float g = fade && i - from < fade ? float(i - from) / fade : 1.0f;
      ahead_[head_ + size_t(s0 + i - at_)] += g * p.pcm[size_t(i)];
      if (!p.chest.empty()) aheadChest_[head_ + size_t(s0 + i - at_)] += g * p.chest[size_t(i)];
    }
    p.pcm.clear();
    p.pcm.shrink_to_fit();
    p.chest.clear();
    p.chest.shrink_to_fit();
  }
  const int have = int(std::min<long>(n, long(ahead_.size() - head_)));
  std::copy(ahead_.begin() + head_, ahead_.begin() + head_ + have, out);
  std::fill(out + have, out + n, 0.0f);
  if (chestOn()) {  // (the chest's block, laid out as the voice's)
    chestBlk_.assign(size_t(n), 0.0f);
    const int hc = int(std::clamp<long>(long(aheadChest_.size()) - long(head_), 0L, long(have)));
    if (hc > 0) std::copy(aheadChest_.begin() + head_, aheadChest_.begin() + head_ + hc, chestBlk_.begin());
  }
  head_ += size_t(have);
  if (head_ >= ahead_.size()) { ahead_.clear(); aheadChest_.clear(); head_ = 0; }
  else if (head_ > (1u << 18)) {
    ahead_.erase(ahead_.begin(), ahead_.begin() + head_);
    if (!aheadChest_.empty()) aheadChest_.erase(aheadChest_.begin(), aheadChest_.begin() + std::min(head_, aheadChest_.size()));
    head_ = 0;
  }
  // Resonators at the pitches of the scale (a trial; the author, 2026-11-26: "let's try extra nasal resonances
  // perhaps each at each 12-tet frequences"): a narrow resonance on every equal-tempered semitone from C4 to C8,
  // each PJ_SINGER_NASAL12_CENTS (50; the soprano's 75, the coloratura's 100) wide, scaled by per-resonator gain
  // PJ_SINGER_NASAL12_DB (-6; -99: none). Because three rows (0, +1.955, -13.686 c with JUST=1) and neighbouring
  // semitones overlap without normalising, the added signal at 440 Hz is about +4.7 / +6.7 / +8.5 dB over dry
  // (at 50 / 75 / 100 c; total +8.6 / +9.9 / +11.2 dB), which the approved singer levels and dynamics tables were
  // fitted with. Kept as heard; normalising requires re-voicing by ear.
  // Of a note in tune its fundamental and the partials an octave apart (2, 4, 8) fall on one; 3 and 6 lie
  // 2 cents off one, 5 lies 14 off, 7 lies 31 off. After the voice, not inside the tract: it colours the sound
  // and does not act back on the folds.
  {
    static const double kDb = knobD("PJ_SINGER_NASAL12_DB", -6);
    // (the author: "coloratura could have lower Q values with the overtone resonances ... possibly also soprano":
    // their resonances twice and one and a half times as wide, 50 and 38 cents for 25; PJ_SINGER_NASAL12_CENTS: all)
    static const double kCentsAll = knobD("PJ_SINGER_NASAL12_CENTS", 0);
    const double kCents = kCentsAll > 0 ? kCentsAll : !std::strcmp(kVoices[voice_].name, "coloratura") ? 100.0 : !std::strcmp(kVoices[voice_].name, "soprano") ? 75.0 : 50.0;  // (twice as wide as at first, as the note-following ones)
    bool blockSilent = true;
    for (int i = 0; i < n; ++i)
      if (out[i] != 0.0f) { blockSilent = false; break; }
    if (kDb > -90) {
      constexpr int kN = 3 * 49;
      // (each singer's own: as one `static` the resonators' memory was shared by every singer of the rendering, each
      // voice ringing in the other's, and the width was the first singer's; found 2026-11-27 on the author's
      // question "could it be that there are 'static' variable sharing state ... for voice-lead voices from
      // different channels")
      struct Bank { double a1[kN], a2[kN], b[kN], y1[kN] = {}, y2[kN] = {}, x1 = 0, x2 = 0; int active = kN; bool quiet = true; };
      if (!bank_) bank_ = [kCents] {
        auto q = std::make_shared<Bank>();
        // (the author: "let's get the 3rd overtone as well as 5th overtone covered with respective resonances". A
        // note's third partial lies 2.0 cents above a pitch of the scale and its fifth 13.7 cents below one (and so
        // do the sixth and the tenth), which the 25-cent resonance on the scale's pitch covers poorly for the fifth.
        // So two more rows: every semitone + 1.955 cents and every semitone - 13.686 cents. PJ_SINGER_NASAL12_JUST=0:
        // the scale's own pitches alone.)
        static const bool kJust = knobD("PJ_SINGER_NASAL12_JUST", 1) > 0;
        q->active = kJust ? kN : 49;
        const double off[3] = {0, 1.955, -13.686};
        for (int k = 0; k < kN; ++k) {
          const double f = 440 * std::exp2((60 + k % 49 - 69 + off[k / 49] / 100) / 12.0), bw = f * (std::exp2(kCents / 1200) - 1);
          const double r = std::exp(-M_PI * bw / kFs);
          q->a1[k] = 2 * r * std::cos(2 * M_PI * f / kFs); q->a2[k] = -r * r; q->b[k] = k >= 49 && !kJust ? 0.0 : 0.5 * (1 - r * r);
        }
        return q;
      }();
      Bank* const bank = static_cast<Bank*>(bank_.get());
      if (!(blockSilent && bank->quiet)) {
        static const double g = std::exp(kLn10 * (kDb / 20));  // (once: the knob does not change)
        const int active = bank->active;
        for (int i = 0; i < n; ++i) {
          const double x = out[i], d = x - bank->x2;
          double sum = 0;
          for (int k = 0; k < active; ++k) {
            const double y = bank->b[k] * d + bank->a1[k] * bank->y1[k] + bank->a2[k] * bank->y2[k];
            bank->y2[k] = bank->y1[k]; bank->y1[k] = y; sum += y;
          }
          bank->x2 = bank->x1; bank->x1 = x;
          out[i] = float(x + g * sum);
        }
        if (blockSilent) {
          double peak = std::max(std::fabs(bank->x1), std::fabs(bank->x2));
          for (int k = 0; k < active; ++k) peak = std::max({peak, std::fabs(bank->y1[k]), std::fabs(bank->y2[k])});
          if (peak < 1e-25) {
            for (int k = 0; k < active; ++k) bank->y1[k] = bank->y2[k] = 0.0;
            bank->x1 = bank->x2 = 0.0;
            bank->quiet = true;
          }
        } else {
          bank->quiet = false;
        }
      }
    }
    // The head (the author, 2026-11-27: "I'd like more nasal and various head resonances to be heard on higher
    // frequencies and the sound altogther to be more 'open' perhaps the mouth could be slightly more open").
    // PJ_SINGER_HEAD (1, on: the author, "PJ_SINGER_HEAD=1 is very good"; 0: off) x: six broad fixed resonances
    // after the voice, from the nose's upper ones to the top of the head's (1.9, 2.7, 3.4, 4.3, 5.6, 7.2 kHz;
    // each a fifth of its frequency wide, PJ_SINGER_HEAD_Q 5), their sum added at PJ_SINGER_HEAD_DB (-4.5: -6 at first, then "perhaps 1.5 db more head resonances for all singers"); and
    // the mouth a little more open on every vowel (take(): PJ_SINGER_HEAD_OPEN, 0.1 towards "ah").
    static const double kHead = knobD("PJ_SINGER_HEAD", 1), kHeadDb = knobD("PJ_SINGER_HEAD_DB", -4.5), kHeadQ = std::max(0.5, knobD("PJ_SINGER_HEAD_Q", 5));
    if (headOwn() && kHead > 0 && kHeadDb > -90) {
      constexpr int kH = 6;
      struct Head { double a1[kH], a2[kH], b[kH], y1[kH] = {}, y2[kH] = {}, x1 = 0, x2 = 0; bool quiet = true; };
      if (!headBank_) headBank_ = [] {
        auto q = std::make_shared<Head>();
        const double f[kH] = {1900, 2700, 3400, 4300, 5600, 7200};
        for (int k = 0; k < kH; ++k) {
          const double r = std::exp(-M_PI * (f[k] / kHeadQ) / kFs);
          q->a1[k] = 2 * r * std::cos(2 * M_PI * f[k] / kFs); q->a2[k] = -r * r; q->b[k] = 0.5 * (1 - r * r);
        }
        return q;
      }();
      Head* const head = static_cast<Head*>(headBank_.get());
      bool hSilent = true;
      for (int i = 0; i < n; ++i)
        if (out[i] != 0.0f) { hSilent = false; break; }
      if (!(hSilent && head->quiet)) {
        static const double g = kHead * std::exp(kLn10 * (kHeadDb / 20));
        for (int i = 0; i < n; ++i) {
          const double x = out[i], d = x - head->x2;
          double sum = 0;
          for (int k = 0; k < kH; ++k) {
            const double y = head->b[k] * d + head->a1[k] * head->y1[k] + head->a2[k] * head->y2[k];
            head->y2[k] = head->y1[k]; head->y1[k] = y; sum += y;
          }
          head->x2 = head->x1; head->x1 = x;
          out[i] = float(x + g * sum);
        }
        if (hSilent) {
          double peak = std::max(std::fabs(head->x1), std::fabs(head->x2));
          for (int k = 0; k < kH; ++k) peak = std::max({peak, std::fabs(head->y1[k]), std::fabs(head->y2[k])});
          if (peak < 1e-25) {
            for (int k = 0; k < kH; ++k) head->y1[k] = head->y2[k] = 0.0;
            head->x1 = head->x2 = 0.0;
            head->quiet = true;
          }
        } else {
          head->quiet = false;
        }
      }
    }
  }
  // The level held gently, as a hand on the fader: above the threshold 2 : 1 on the voice's
  // loudness over ~50 ms, coming in over 20 ms and letting go over 0.3 s, and made up by what
  // a usual note loses.
  {
    static const double kRatio = std::max(1.0, knobD("PJ_SINGER_COMP", 2)), kThr = std::exp(kLn10 * (knobD("PJ_SINGER_COMP_DB", -18) / 20));
    static const double kUp = 1 - std::exp(-1 / (0.02 * kFs)), kDown = 1 - std::exp(-1 / (0.3 * kFs));
    // (a usual sung note is about -13 dB here: what it loses is given back, so the knob changes
    // the evenness and not the level)
    static const double kMakeup = std::exp(kLn10 * (std::max(0.0, -13 - knobD("PJ_SINGER_COMP_DB", -18)) * (1 - 1 / kRatio) / 20));
    // (a classical voice with its dynamics practised sings its levels itself: no hold, the compressor belongs
    // to a channel, SingerDesign.md 11; PJ_SINGER_DYN_GAIN_DB, -7.2, puts its mezzo forte where the held voice had it: measured
    // on the voice alone, PJ_SINGER_DUMP, -4.8 dB on the mezzo's A4 and -5.6 on the baritone's A3; 2.3 and 1.7 dB more
    // since the notes were practised again, 2026-12-07)
    static const bool kDynOn = knobD("PJ_SINGER_DYN", 1) > 0;
    static const float kDynGain = float(std::exp(kLn10 * (knobD("PJ_SINGER_DYN_GAIN_DB", -7.2) / 20)));
    const bool scatStyle = speechSchool();
    const bool own = kDynOn && !scatStyle && voice_ >= 0 && !dynRows(kVoices[voice_].name).empty();
    float* ch = chestBlk_.empty() ? nullptr : chestBlk_.data();
    if (own)
      for (int i = 0; i < n; ++i) {
        out[i] *= kDynGain;
        if (ch) ch[i] *= kDynGain;
      }
    if (kRatio > 1 && !own)
      for (int i = 0; i < n; ++i) {
        const double p = double(out[i]) * out[i];
        compEnv_ += (p - compEnv_) * (p > compEnv_ ? kUp : kDown);
        const double rms = std::sqrt(compEnv_);
        const double g = rms > kThr ? std::pow(rms / kThr, 1 / kRatio - 1) : 1.0;
        out[i] = float(out[i] * g * kMakeup);
        if (ch) ch[i] = float(ch[i] * g * kMakeup);
      }
  }
  // The singer's fader (PJ_SINGER_GAIN, 9.4 by the author's ear, 2026-11-26, after 24, then 7.5: twice it is 6 dB more), after the hold, so that it is
  // a plain gain (before it, the hold took half of every change back).
  static const float kFader = float(knobD("PJ_SINGER_GAIN", 9.4) / 6.0);
  if (manner_.gainDb != 0) {  // (an African choir's balance: the line's level, src/sing_african.h)
    const float g = float(std::pow(10.0, manner_.gainDb / 20));
    for (int i = 0; i < n; ++i) out[i] *= g;
    for (float& v : chestBlk_) v *= g;
  }
  if (kFader != 1) {
    for (int i = 0; i < n; ++i) out[i] *= kFader;
    for (float& v : chestBlk_) v *= kFader;
  }
  // (the chest's sound in the voice's: the whole voice, as the others and the hall's reverberation hear it; the room's
  // early paths take it apart, from its own place: Ensemble's ring parts)
  for (size_t i = 0; i < chestBlk_.size(); ++i) out[i] += chestBlk_[i];
  if (plateOn()) sent_.insert(sent_.end(), out, out + n);
  // (PJ_SINGER_DUMP=FILE: the singer alone, before the hall, as raw 32-bit floats; for measuring)
  static std::FILE* dump = std::getenv("PJ_SINGER_DUMP") ? std::fopen(std::getenv("PJ_SINGER_DUMP"), "wb") : nullptr;
  // (one singer's: the first that sounds. Two singers in a piece wrote their blocks in turn into the one file, twice the piece's length.)
  static const JazzSinger* dumped = nullptr;
  if (dump && !dumped) dumped = this;
  if (dump && dumped == this) { std::fwrite(out, sizeof(float), size_t(n), dump); std::fflush(dump); }
  // (PJ_SINGER_DUMP_EACH=PREFIX: every singer alone, PREFIX.SALT.f32, raw 32-bit floats, as it sounds in the mix)
  if (const char* each = std::getenv("PJ_SINGER_DUMP_EACH")) {
    if (!eachDump_) eachDump_ = std::fopen((std::string(each) + "." + std::to_string(salt_) + ".f32").c_str(), "wb");
    if (eachDump_) std::fwrite(out, sizeof(float), size_t(n), eachDump_), std::fflush(eachDump_);
  }
  // (PJ_SINGER_HEAR_ONLY=N: every singer planned and heard by the others, only the one with salt N sounding; for
  // measuring one voice of several)
  static const double kHearOnly = knobD("PJ_SINGER_HEAR_ONLY", -1);
  if (kHearOnly >= 0 && uint32_t(kHearOnly) != salt_) {
    std::fill(out, out + n, 0.0f);
    std::fill(chestBlk_.begin(), chestBlk_.end(), 0.0f);
  }
  if (keysVideoEnabled() && salt_ < 128) {
    double down = 0, side = 0;
    if (pose(&down, &side)) keysVideoSungPose(salt_, at_ / kFs, down, side);
  }
  at_ += n;
  turn(n);
}

// The singer's turn and nod (SingerDesign.md 11.5, "the radiators turn with the singer: the line's turn (row 24), and a
// nod (the head lifted on a high note, bowed into a soft one), by the style's manner"), as Performer::project turns a
// lead (src/performer.cc), from the singer's own reading:
//   - each phrase faces a new way, 4 to 14 degrees to one side, three times in four the other side from the last one's
//     (a singer addressing another part of the room), from its breath on;
//   - the head lifts as the line grows loud (12 degrees over the drama's range) and on the phrase's highest note
//     (4 more), and bows into a soft one; it bows out of the phrase's last note (12 degrees down over its first 0.8 s,
//     half way back to the middle), and rests a little low between phrases;
//   - it drifts slowly within a phrase (+-2 degrees across, +-1 up and down, ~0.1 Hz): never quite still.
// The pose follows as a body moves (0.35 s twice over; the turn 0.8 s twice). A classical school's singer (a Lied, an
// aria: facing the hall, the piano beside) turns 0.6 as far (PJ_SINGER_POSE_CLASSICAL); PJ_SINGER_POSE scales all of it
// (1; 0: still, facing the microphones as before; independent of PJ_SINGER_TURN, which controls the scat turn ornament).
void JazzSinger::turn(int n) {
  static const double kScale = knobD("PJ_SINGER_POSE", 1);
  static const double kClassical = std::getenv("PJ_SINGER_POSE_CLASSICAL") ? knobD("PJ_SINGER_POSE_CLASSICAL", 0.6) : knobD("PJ_SINGER_TURN_CLASSICAL", 0.6);
  if (kScale <= 0 || phrase_.empty()) return;
  constexpr double deg = M_PI / 180;
  if (turnDrift_ < 0) {
    turnRng_.reseed(streamSeed(Stream::kSingerTurn, salt_));
    turnDrift_ = 2 * M_PI * turnRng_.unit();
  }
  const double dt = n / kFs, t = at_ / kFs;
  // (the phrase now: the last one whose breath has begun)
  int ph = turnPhrase_;
  while (ph + 1 < int(phrase_.size()) && note_[size_t(phrase_[size_t(ph + 1)].first)].on - 0.4 <= t) {
    ++ph;
    const double away = (4 + 10 * turnRng_.unit()) * deg, sideNow = turnSide_ >= 0 ? 1 : -1;
    turnSide_ = (turnRng_.unit() < 0.75 ? -sideNow : sideNow) * away;
    turnOn_ = 0;
  }
  turnPhrase_ = ph;
  if (ph < 0) return;
  const Phrase& p = phrase_[size_t(ph)];
  const int last = p.first + p.count - 1;
  const bool on = t >= note_[size_t(p.first)].on - 0.4 && t < note_[size_t(last)].off;
  if (on) { turnOn_ += dt; turnRest_ = 0; }
  else turnRest_ += dt;
  double down = 5 * deg, side = 0.4 * turnSide_;  // (between phrases: a little low, nearer the middle)
  if (on) {
    int k = p.first, top = p.first;
    for (int j = p.first; j <= last; ++j) {
      if (note_[size_t(j)].on <= t) k = j;
      if (note_[size_t(j)].key > note_[size_t(top)].key) top = j;
    }
    const SungNote& m = note_[size_t(k)];
    const double x = m.off > m.on ? std::clamp((t - m.on) / (m.off - m.on), 0.0, 1.0) : 0.0;
    const double level = m.level + x * (m.levelEnd - m.level);
    down = -12 * deg * (level - 0.5) - 3 * deg * std::max(0.0, double(m.accent)) - (k == top && t >= m.on ? 4 * deg : 0.0);
    side = turnSide_;
    if (k == last && t >= m.on) {
      const double e = std::min(1.0, (t - m.on) / 0.8);
      down += 12 * deg * e;
      side *= 1 - 0.5 * e;
    }
  }
  const bool held = !on && turnRest_ < 1.0;
  // (not wrapped at 2 pi: sin(1.3 x) below does not repeat there, and wrapping stepped a degree every 10 s)
  turnDrift_ += dt * 2 * M_PI * 0.1;
  down += 1.0 * deg * std::sin(1.3 * turnDrift_);
  side += 2.0 * deg * std::sin(turnDrift_);
  const double scale = kScale * (speechSchool() ? 1.0 : kClassical);
  down = std::clamp(scale * down, -20 * deg, 25 * deg);
  side = std::clamp(scale * side, -20 * deg, 20 * deg);
  if (held && turning_) down = turnDown_[0], side = turnSideS_[0];  // (a short rest: held where it was, scaled and drifting already)
  const double a = 1 - std::exp(-dt / 0.35), b = 1 - std::exp(-dt / 0.8);
  if (!turning_) {  // (the first pose taken at once)
    turnDown_[0] = turnDown_[1] = down, turnSideS_[0] = turnSideS_[1] = side;
    turning_ = true;
  }
  turnDown_[0] += a * (down - turnDown_[0]);
  turnDown_[1] += a * (turnDown_[0] - turnDown_[1]);
  turnSideS_[0] += b * (side - turnSideS_[0]);
  turnSideS_[1] += b * (turnSideS_[0] - turnSideS_[1]);
  static const bool kLog = (std::getenv("PJ_SINGER_POSE_LOG") ? knobD("PJ_SINGER_POSE_LOG", 0) : knobD("PJ_SINGER_TURN_LOG", 0)) > 0;
  if (kLog && (at_ / n) % 25 == 0)
    std::fprintf(stderr, "singer turn %.2f s: down %+.1f, side %+.1f degrees%s\n", t, turnDown_[1] / deg, turnSideS_[1] / deg, on ? "" : ", resting");
}

// The chest apart (SingerDesign.md 11.5, the owner 2026-12-06: "I can hear a person speaking close to me -- I can hear
// their chest sound from a different direction than their 'mouth voice'"): puhuja's trachea, its walls moved by the
// pressure under the folds, radiating through the chest's tissue (a low-pass at PJ_SINGER_CHEST_LP, 500 Hz; under 80 Hz
// cut, the lungs' slow pressure), x PJ_SINGER_CHEST (0: none, the voice as before). Its share follows the voice by
// itself: measured on held vowels (2026-12-12) at 1, the chest at the fundamental's band against the mouth's -25 dB on
// a baritone's C3-G3, -37 on his C4-G4, -28 on a mezzo's C4-G4, the higher bands falling 20 dB an octave. 4.5 (+13
// dB) puts the baritone's low notes' chest 12 dB under his mouth there: heard as a second source near him, merged
// into the voice far off (the design's first target: "at speaking distance the chest must be heard as a second,
// lower source under the mouth's voice, in a man's speaking range at least"); drafted, for the ear.
static double chestGain() { static const double v = knobD("PJ_SINGER_CHEST", 4.5); return v; }
bool JazzSinger::chestOn() { return chestGain() > 0; }

bool JazzSinger::pose(double* down, double* side) const {
  if (!turning_) return false;
  *down = turnDown_[1], *side = turnSideS_[1];
  return true;
}

}  // namespace pajupilli

namespace pajupilli {

// The singer's plate: a thin steel sheet's bending modes (its edges held: sin x sin shapes),
// driven at one point by the voice and heard at two. A plate is stiff, not stretched: its modes
// lie evenly over the frequency, thousands of them, which is its smooth, dense ring.
struct JazzSinger::Plate {
  std::vector<float> a1, a2, b, cl, cr, y1, y2;
  std::vector<float> delay;
  size_t at = 0;
  float send = 0;
  Plate() {
    static const double kT60 = knobD("PJ_SINGER_PLATE_T60", 1.6), kPre = knobD("PJ_SINGER_PLATE_PREDELAY", 50);
    const double A = 2.0, B = 1.0, h = 0.5e-3, E = 2.0e11, rho = 7850, nu = 0.3;
    const double K = 0.5 * M_PI * h * std::sqrt(E / (12 * rho * (1 - nu * nu)));  // f = K ((m / A)^2 + (n / B)^2)
    const double dx = 0.47, dy = 0.42, lx = 0.21, ly = 0.71, rx = 0.81, ry = 0.29;  // shares of the sheet
    double el = 0, er = 0;
    for (int m = 1; m < 400; ++m)
      for (int n = 1; n < 200; ++n) {
        const double f = K * (double(m) * m / (A * A) + double(n) * n / (B * B));
        if (f < 120 || f > 7500) continue;
        // (the return's colour: little under 200 Hz, less and less over 6 kHz)
        const double w8 = (f * f / (f * f + 200.0 * 200.0)) / std::sqrt(1 + std::pow(f / 6000, 6));
        const double t60 = kT60 / (1 + std::pow(f / 3500, 1.2));
        const double r = std::exp(-6.91 / (t60 * kFs)), w = 2 * M_PI * f / kFs;
        const double pd = std::sin(m * M_PI * dx) * std::sin(n * M_PI * dy);
        const double pl = std::sin(m * M_PI * lx) * std::sin(n * M_PI * ly), pr = std::sin(m * M_PI * rx) * std::sin(n * M_PI * ry);
        if (std::fabs(pd) < 0.05) continue;
        a1.push_back(float(2 * r * std::cos(w)));
        a2.push_back(float(-r * r));
        b.push_back(float(std::sin(w) * pd * w8));
        cl.push_back(float(pl));
        cr.push_back(float(pr));
        const double e = (pd * w8) * (pd * w8) / (2 * (1 - r * r));  // (the mode's impulse energy, about)
        el += e * pl * pl;
        er += e * pr * pr;
      }
    // (each channel's impulse response of unit energy: the send is then the plate's level against the voice)
    const float nl = float(1 / std::sqrt(std::max(el, 1e-20))), nr = float(1 / std::sqrt(std::max(er, 1e-20)));
    for (float& v : cl) v *= nl;
    for (float& v : cr) v *= nr;
    y1.assign(a1.size(), 0.0f);
    y2.assign(a1.size(), 0.0f);
    delay.assign(std::max<size_t>(1, size_t(kPre * 1e-3 * kFs)), 0.0f);
    send = float(std::exp(kLn10 * (knobD("PJ_SINGER_PLATE_DB", -99) / 20)));
  }
  void run(const float* in, float* l, float* r, int n, float side) {
    const int nm = int(a1.size());
    const float gl = send * (1 - 0.3f * side), gr = send * (1 + 0.3f * side);
    for (int i = 0; i < n; ++i) {
      const float x = delay[at];
      delay[at] = in[i];
      if (++at >= delay.size()) at = 0;
      float sl = 0, sr = 0;
      float *pa1 = a1.data(), *pa2 = a2.data(), *pb = b.data(), *pcl = cl.data(), *pcr = cr.data(), *p1 = y1.data(), *p2 = y2.data();
      for (int k = 0; k < nm; ++k) {
        const float y = pa1[k] * p1[k] + pa2[k] * p2[k] + pb[k] * x;
        p2[k] = p1[k];
        p1[k] = y;
        sl += pcl[k] * y;
        sr += pcr[k] * y;
      }
      l[i] += gl * sl;
      r[i] += gr * sr;
    }
  }
};

void JazzSinger::halo(float* l, float* r, int n, float side) {
  if (!plateOn()) { sent_.clear(); return; }
  const int have = std::min<int>(n, int(sent_.size()));
  if (have > 0) {
    if (!plate_) plate_ = std::make_shared<Plate>();
    plate_->run(sent_.data(), l, r, have, side);
    sent_.erase(sent_.begin(), sent_.begin() + have);
  }
}

}  // namespace pajupilli

namespace pajupilli {

namespace {
// The pitch (cents from `ft` Hz) and how clearly pitched (0 .. 1) the sound is around sample `at`,
// looked for within a fourth either side of ft: the best lag of the normalized autocorrelation
// over 40 ms. *rms: the level there.
double pitchAt(const std::vector<float>& x, long at, double ft, double* clarity, double* rms) {
  const int w = int(0.04 * kFs), lo = int(kFs / (1.33 * ft)), hi = int(kFs / (0.75 * ft));
  const long a = at - w / 2;
  *clarity = 0;
  *rms = 0;
  if (a < 0 || a + w + hi + 1 >= long(x.size())) return 0;
  double e0 = 0;
  for (int i = 0; i < w; ++i) e0 += double(x[a + i]) * x[a + i];
  *rms = std::sqrt(e0 / w);
  if (e0 < 1e-12) return 0;
  std::vector<double> r(hi - lo + 3);
  for (int L = lo - 1; L <= hi + 1; ++L) {
    double c = 0, e1 = 0;
    for (int i = 0; i < w; ++i) { c += double(x[a + i]) * x[a + i + L]; e1 += double(x[a + i + L]) * x[a + i + L]; }
    r[L - lo + 1] = c / std::sqrt(e0 * e1 + 1e-30);
  }
  int best = 1;
  for (int k = 1; k + 1 < int(r.size()); ++k)
    if (r[k] > r[best]) best = k;
  const double y0 = r[best - 1], y1 = r[best], y2 = r[best + 1], den = y0 - 2 * y1 + y2;
  if (y1 < y0 || y1 < y2) return 0;  // (edge slope, not a local peak in range: *clarity stays 0)
  const double shift = den < -1e-12 ? std::clamp(0.5 * (y0 - y2) / den, -0.5, 0.5) : 0.0;
  const double lag = lo - 1 + best + shift;
  if (lag <= 0) return 0;
  *clarity = y1;
  return 1200 * std::log2(kFs / lag / ft);
}
}  // namespace

int JazzSinger::practise(const char* outPath, int jobs) {
  // (PJ_SINGER_PRACTICE_JOBS: how many processes, on a machine that is shared)
  if (const char* e = std::getenv("PJ_SINGER_PRACTICE_JOBS")) jobs = std::atoi(e);
  if (jobs <= 0) jobs = std::max(1u, std::thread::hardware_concurrency());
  static const char kVowels[] = "auoie@";
  static const char kWaysNote[] = "// Ways: {voice, kind (0 slurred, 1 with a consonant, 2 begun anew), from key, interval, leaveMs, arriveMs, over, overMs, dipDb, the note's length (ms)}.\n";
  static const char kWayStruct[] = "struct SingerWay { int voice, kind, from, interval; float leaveMs, arriveMs, over, overMs, dipDb; int ms = 450; };\n";
  static const char kWaysBegin[] = "static const SingerWay kSingerWay[] = {\n";
  // kind 0, 1, 2: the way into a note ms long (slurred; with a consonant, interval 0: the note sung again; begun anew
  // after a rest, from: its key). kind 3: a note's trim (from: the key, interval: the vowel's index).
  struct Case { int voice, kind, from, interval, ms; };
  std::vector<Case> cases;
  const bool voicesMode = std::getenv("PJ_SINGER_PRACTICE_VOICES_MODE") != nullptr;
  const char* only = std::getenv("PJ_SINGER_PRACTICE_VOICE");  // (one voice: the others' notes, ways and tension are kept as the file has them)
  int onlyVi = -1;
  if (only && *only) {
    onlyVi = voiceIndex(only);
    if (onlyVi < 0) {
      std::fprintf(stderr, "practise: unknown PJ_SINGER_PRACTICE_VOICE=\"%s\" (accepted:", only);
      for (int vi = 0; vi < kNVoices; ++vi) std::fprintf(stderr, "%s %s", vi ? "," : "", kVoices[vi].name);
      std::fprintf(stderr, "; aliases: alto, basso-profondo)\n");
      return 1;
    }
  }
  // PJ_SINGER_PRACTICE_ONLY=ways: the intervals and starts alone, with the notes and the folds' tension as
  // they stand in the file, of which only the ways are written anew.
  const char* partOnly = std::getenv("PJ_SINGER_PRACTICE_ONLY");
  if (partOnly && *partOnly && std::strcmp(partOnly, "ways") != 0) {
    std::fprintf(stderr, "practise: unknown PJ_SINGER_PRACTICE_ONLY=\"%s\" (accepted: ways)\n", partOnly);
    return 1;
  }
  const bool waysOnly = partOnly && !std::strcmp(partOnly, "ways") && !voicesMode;
  const char* envOut = std::getenv("PJ_SINGER_PRACTICE_OUT");
  const std::string destPath = (envOut && *envOut) ? envOut : outPath;
  // Read existing table up front before singing anything, and validate waysOnly requirements immediately.
  std::vector<std::string> old;
  if (!voicesMode && (waysOnly || onlyVi >= 0)) {
    std::FILE* in = std::fopen(outPath, "r");
    if (!in) {
      if (waysOnly) {
        std::fprintf(stderr, "practise: PJ_SINGER_PRACTICE_ONLY=ways requires an existing readable %s\n", outPath);
        return 1;
      }
    } else {
      char line[512];
      while (std::fgets(line, sizeof line, in)) old.push_back(line);
      const bool readErr = std::ferror(in) != 0;
      std::fclose(in);
      if (readErr) {
        std::fprintf(stderr, "practise: error reading %s\n", outPath);
        return 1;
      }
    }
    if (waysOnly && std::find(old.begin(), old.end(), std::string(kWaysBegin)) == old.end()) {
      std::fprintf(stderr, "practise: %s does not contain the kSingerWay section required for PJ_SINGER_PRACTICE_ONLY=ways\n", outPath);
      return 1;
    }
  }
  std::vector<int> selectedVoices;
  for (int vi = 0; vi < kNVoices; ++vi)
    if (onlyVi < 0 || vi == onlyVi) selectedVoices.push_back(vi);
  gLearnRounds = voicesMode || waysOnly ? 1 : 3;
  if (!waysOnly) {
    std::fprintf(stderr, "the singers learn their folds' tension (a scale each)...\n");
    const auto t0 = std::chrono::steady_clock::now();
    std::atomic<size_t> nextV{0};
    const int nThreads = std::min<int>(jobs, int(selectedVoices.size()));
    std::vector<std::thread> pool;
    for (int t = 0; t < nThreads; ++t)
      pool.emplace_back([&] {
        for (;;) {
          const size_t idx = nextV.fetch_add(1);
          if (idx >= selectedVoices.size()) return;
          knownOf(selectedVoices[idx]);
        }
      });
    for (std::thread& th : pool) th.join();
    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::fprintf(stderr, "  (%zu voice(s) learnt in %.1f s on %d thread(s))\n", selectedVoices.size(), secs, nThreads);
  } else {
    for (int vi : selectedVoices) knownOf(vi);
  }
  // The lengths the ways are practised at (the author, 2026-11-27: "the singers for voice-lead could practice
  // intervals and slurs"): a song's notes. The ways first practised, all on half-second notes, put a song's
  // short notes out of tune.
  static const int kWayMs[] = {120, 200, 270, 350, 600};  // (about 0.3 s a note's beginning changes most: two lengths there)
  static const int kWayStep[] = {1, 2, 3, 4, 5, 7, 9, 12};
  for (int vi : selectedVoices) {
    const int kLow = kVoices[vi].lo, kHigh = kVoices[vi].hi;
    if (!waysOnly)
      for (int key = kLow; key <= kHigh; ++key)
        for (int v = 0; kVowels[v]; ++v) cases.push_back({vi, 3, key, v, 0});
    for (int ms : kWayMs) {
      for (int kind = 0; kind < 2; ++kind)
        for (int from = kLow; from <= kHigh; from += 6) {
          if (kind == 1) cases.push_back({vi, 1, from, 0, ms});
          for (int sign = -1; sign <= 1; sign += 2)
            for (int st : kWayStep)
              if (from + sign * st >= kLow && from + sign * st <= kHigh) cases.push_back({vi, kind, from, sign * st, ms});
        }
      for (int key = kLow; key <= kHigh; key += 4) cases.push_back({vi, 2, key, 0, ms});
    }
  }
  // Shuffle cases deterministically before worker sharding so the 6-vowel inner loop does not alias with jobs.
  {
    Rng shuf(0x5072616374696365ULL);
    for (size_t i = cases.size(); i > 1; --i) {
      const size_t j = size_t(shuf.next() % i);
      std::swap(cases[i - 1], cases[j]);
    }
  }
  // Sings one or two notes (0.45 s each; the second direct, "dah dah", or slurred, "dah-ah") and
  // returns the sound, with where each note's sung part begins in it (s).
  // ms2 > 0: as in a song. "dah", a quarter of a second, then the note practised (key2), ms2 long, slurred
  // ("dah-ah", kind 0) or after a consonant ("dah dah", kind 1), or that note alone from silence (kind 2), and a
  // short "duh" on the same pitch after it, since in a song something nearly always follows; a note of 0.3 s or
  // more weighted, as a song's long notes are. firstAt: where the notes lie in the sound, kept from one singing
  // of the same notes to the next (a way does not move them). cons2: the practised note's consonant (0: none);
  // weight2: its weight.
  auto sing2 = [](int vi, int key1, int key2, int kind, char vowel1, char vowel2, const Way* w, bool noteSet, const SingerTrim* note, bool plain,
                  std::vector<double>* at, double ms2 = 0, std::vector<double>* firstAt = nullptr, char cons2 = 'd', float weight2 = 0.5f) {
    const bool song = ms2 > 0;
    const int q = kind == 2 ? 0 : 1;  // (as in a song: the note practised)
    const int n = song ? q + 2 : key2 >= 0 ? 2 : 1;
    JazzSinger js;
    js.initScratch(vi, kJazz, n, 0.5f);
    std::vector<double> vowelMs(size_t(n), 450.0), restMs(size_t(n), 0.0);
    if (song) {
      double t = 0;
      for (int j = 0; j < n; ++j) {
        const char cons = j != q ? 'd' : cons2;
        vowelMs[size_t(j)] = j < q ? 250 : j == q ? ms2 : 100;
        if (j > 0 && cons) t += 0.07;
        js.note_[size_t(j)].on = t;
        t += vowelMs[size_t(j)] / 1000;
        js.note_[size_t(j)].off = t;
        js.note_[size_t(j)].key = j < q ? key1 : key2;
        js.syl_[size_t(j)].cons[0] = cons;
        js.syl_[size_t(j)].nucleus = j < q ? vowel1 : j == q ? vowel2 : '@';
      }
      js.weight_[size_t(q)] = weight2;
      js.tryWay_ = w;
      js.tryWayAt_ = q;
      js.noLevel_ = true;
      js.plain_ = true;
    } else {
      js.note_[0].on = 0; js.note_[0].off = n == 2 ? 0.45 : 0.5; js.note_[0].key = key1;
      js.syl_[0].cons[0] = 'd'; js.syl_[0].nucleus = vowel1;
      if (n == 2) {
        js.note_[1].on = 0.45; js.note_[1].off = 0.9; js.note_[1].key = key2;
        js.syl_[1].cons[0] = kind == 1 ? 'd' : 0; js.syl_[1].nucleus = vowel2;
        if (kind == 1) vowelMs[0] = 380;
      } else vowelMs[0] = 500;
      js.tryWay_ = w;
      js.tryNote_ = note;
      js.tryNoteSet_ = noteSet;
      js.noLevel_ = true;  // (heard as the voice gives it)
      js.plain_ = plain && !w;  // (an interval is practised with the notes' own ways in)
    }
    double lead = 0;
    std::vector<double> first;
    if (song && firstAt && !firstAt->empty()) first = *firstAt;
    else {
      js.dry_ = true;
      js.take(js.phrase_[0], vowelMs, restMs, {}, &first, &lead);
      js.dry_ = false;
    }
    if (song && firstAt) *firstAt = first;
    return js.take(js.phrase_[0], vowelMs, restMs, first, at, &lead);
  };
  // A held note as heard: how far off it sits (the median of its middle, cents; 1e9: no pitch),
  // how much it sways (cents), how loud (dB).
  // rough: the share of it where every second cycle differs (the folds fallen into half the pitch,
  // a rattle); early: where the pitch is 50 to 120 ms in (cents).
  // rich: the 2nd to 5th partials' mean level against the fundamental's (dB).
  // clean: the harmonics' energy over all the rest between 100 Hz and 12 kHz (dB): low where the folds swing
  // unevenly on the right pitch (a screech), as they do where the pitch meets one of the vowel's resonances.
  struct Heard { double off = 1e9, sway = 0, level = -99, rough = 0, early = 0, rich = -40, clean = 40; };
  auto hear = [&](int vi, int key, char vowel, const SingerTrim* row) {
    Heard h;
    std::vector<double> at;
    const std::vector<float> x = sing2(vi, key, -1, 1, vowel, vowel, nullptr, true, row, false, &at);
    if (at.empty() || at[0] < 0) return h;
    const double ft = 440 * std::exp2((key - 69) / 12.0);
    std::vector<double> c;
    auto like = [&](long a, double lag) {  // how alike the sound is to itself `lag` samples on (40 ms)
      const int w = int(0.04 * kFs), L = int(std::lround(lag));
      if (a < 0 || a + w + L >= long(x.size())) return 0.0;
      double cc = 0, e0 = 0, e1 = 0;
      for (int i = 0; i < w; ++i) { cc += double(x[a + i]) * x[a + i + L]; e0 += double(x[a + i]) * x[a + i]; e1 += double(x[a + i + L]) * x[a + i + L]; }
      return cc / std::sqrt(e0 * e1 + 1e-30);
    };
    int rough = 0, heardN = 0;
    std::vector<double> early;
    for (double t = at[0] + 0.05; t < at[0] + 0.45; t += 0.01) {
      double cl, rms;
      const double v = pitchAt(x, long(t * kFs), ft, &cl, &rms);
      if (cl <= 0.6) continue;
      if (t < at[0] + 0.12) { early.push_back(v); continue; }
      if (t < at[0] + 0.2) continue;
      c.push_back(v);
      const double T = kFs / (ft * std::exp2(v / 1200));
      ++heardN;
      rough += like(long(t * kFs) - int(0.02 * kFs), 2 * T) > like(long(t * kFs) - int(0.02 * kFs), T) + 0.03;
    }
    if (heardN) h.rough = double(rough) / heardN;
    {  // (its level as the ear weighs it)
      const std::vector<float> xw = weighed(x);
      double e = 0;
      const size_t i0 = size_t((at[0] + 0.2) * kFs), i1 = std::min(xw.size(), size_t((at[0] + 0.45) * kFs));
      for (size_t i = i0; i < i1; ++i) e += double(xw[i]) * xw[i];
      if (i1 > i0) h.level = 10 * std::log10(e / (i1 - i0) + 1e-12);
    }
    if (c.size() < 8) return h;
    std::sort(c.begin(), c.end());
    h.off = c[c.size() / 2];
    h.sway = 0.5 * (c[c.size() * 9 / 10] - c[c.size() / 10]);
    {  // (the overtones: each partial's strength over 0.2 .. 0.45 s, at the pitch really sung)
      const double f0 = ft * std::exp2(h.off / 1200);
      const size_t i0 = size_t((at[0] + 0.2) * kFs), i1 = std::min(x.size(), size_t((at[0] + 0.45) * kFs));
      double p[5] = {0, 0, 0, 0, 0};
      if (i1 > i0 + 1000)
        for (int q = 0; q < 5; ++q) {
          const double w = 2 * M_PI * (q + 1) * f0 / kFs;
          double re = 0, im = 0;
          for (size_t i = i0; i < i1; ++i) {
            const double win = 0.5 - 0.5 * std::cos(2 * M_PI * double(i - i0) / double(i1 - i0));
            re += win * x[i] * std::cos(w * double(i - i0));
            im += win * x[i] * std::sin(w * double(i - i0));
          }
          p[q] = 10 * std::log10(re * re + im * im + 1e-20);
        }
      h.rich = std::clamp(0.25 * (p[1] + p[2] + p[3] + p[4]) - p[0], -40.0, 10.0);
      // (the spectrum of 8192 samples from 0.2 s on: what lies within 1.2 % or 12 Hz of a harmonic, and the rest)
      const int N = 8192;
      if (i0 + N <= x.size()) {
        std::vector<std::complex<double>> a(N);
        for (int i = 0; i < N; ++i) a[i] = x[i0 + i] * (0.5 - 0.5 * std::cos(2 * M_PI * i / N));
        for (int i = 1, j = 0; i < N; ++i) {
          int bit = N >> 1;
          for (; j & bit; bit >>= 1) j ^= bit;
          j ^= bit;
          if (i < j) std::swap(a[i], a[j]);
        }
        for (int len = 2; len <= N; len <<= 1) {
          const std::complex<double> wl = std::polar(1.0, -2 * M_PI / len);
          for (int i = 0; i < N; i += len) {
            std::complex<double> w = 1;
            for (int k = 0; k < len / 2; ++k, w *= wl) {
              const std::complex<double> u = a[i + k], v = a[i + k + len / 2] * w;
              a[i + k] = u + v; a[i + k + len / 2] = u - v;
            }
          }
        }
        double har = 0, rest = 0;
        for (int k = 1; k < N / 2; ++k) {
          const double f = k * kFs / N;
          if (f < 100 || f > 12000) continue;
          const double hn = std::max(1.0, std::round(f / f0));
          const double tol = std::min(std::max(12.0, 0.012 * hn * f0), 0.25 * f0);
          (std::fabs(f - hn * f0) < tol ? har : rest) += std::norm(a[k]);
        }
        h.clean = std::clamp(10 * std::log10((har + 1e-30) / (rest + 1e-30)), -20.0, 40.0);
      }
    }
    std::sort(early.begin(), early.end());
    h.early = early.empty() ? h.off : early[early.size() / 2];
    return h;
  };
  // The note practised as heard (see sing2): how far off it is (cents, sung - asked), read every 5 ms from 20 ms
  // after its beginning to 25 ms before its end, each reading the 40 ms about its time. On four occasions, since
  // a song's notes begin differently by their consonant, their vowel and their weight, and a way has to serve
  // them all: "dah" to "dah", "doo" to "dee", "dee" to "doo", all three plainly weighted (a note of 0.3 s or
  // more weighted, as a song's long notes are), and "dah" to an unweighted "buh" (slurred: "luh").
  // miss: the occasions' mean at each reading (1e9: no pitch in any); mean: over the note, each reading's
  // miss counted to 150 c at most and as 80 c without a pitch; early: the same over the readings 20 to 80 ms in.
  // cost: half the one, half the other, and a little for aiming away from the note at all; occ: each occasion's.
  static const int kOcc = 4;
  struct Sung { double cost = 150, mean = 150, early = 150, occ[kOcc] = {150, 150, 150, 150}; std::vector<double> miss; };
  auto singWay = [&](const Case& k, const Way& w, std::vector<double>* first) {
    static const char kPair[kOcc][2] = {{'a', 'a'}, {'u', 'i'}, {'a', '@'}, {'i', 'u'}};
    Sung r;
    std::vector<double> c[kOcc], cl[kOcc];
    const int q = k.kind == 2 ? 0 : 1;
    const double ft = 440 * std::exp2((k.from + k.interval - 69) / 12.0);
    for (int v = 0; v < kOcc; ++v) {
      std::vector<double> at;
      const char cons = k.kind == 0 ? (v == 2 ? 'l' : 0) : v == 2 ? 'b' : 'd';
      const float weight = v == 2 ? (k.ms >= 300 ? 0.3f : 0.1f) : k.ms >= 300 ? 0.75f : 0.5f;
      const std::vector<float> x = sing2(k.voice, k.from, k.from + k.interval, k.kind, kPair[v][0], kPair[v][1], &w, false, nullptr, true, &at, k.ms, &first[v], cons, weight);
      if (int(at.size()) <= q || at[q] < 0) return r;
      for (double t = 0.02; t + 0.025 <= k.ms * 1e-3 + 1e-9; t += 0.005) {
        double clarity, rms;
        c[v].push_back(pitchAt(x, long((at[q] + t) * kFs), ft, &clarity, &rms));
        cl[v].push_back(clarity);
      }
    }
    const size_t n = c[0].size();
    if (n < 3) return r;
    r.miss.assign(n, 1e9);
    double sum = 0, es = 0, osum[kOcc] = {0, 0, 0, 0}, oes[kOcc] = {0, 0, 0, 0};
    int en = 0;
    for (size_t i = 0; i < n; ++i) {
      double m = 0;
      int mc = 0;
      for (int v = 0; v < kOcc; ++v) {
        const bool clear = cl[v][i] > 0.6;
        const double e = clear ? std::min(std::fabs(c[v][i]), 150.0) : 80.0;
        if (clear) { m += c[v][i]; ++mc; }
        sum += e / kOcc; osum[v] += e;
        if (i <= 12) { es += e / kOcc; oes[v] += e; }
      }
      if (mc) r.miss[i] = m / mc;
      en += i <= 12;
    }
    r.mean = sum / n;
    r.early = es / en;
    r.cost = 0.5 * (r.mean + r.early) + 0.02 * std::fabs(w.over);
    for (int v = 0; v < kOcc; ++v) r.occ[v] = 0.5 * (osum[v] / n + oes[v] / en);
    return r;
  };
  // The way a singing calls for next: the aim the note was sung with, less most of the miss heard, as one aim
  // past the note (cents, in the step's direction) that fades evenly to nothing: the amount and the time that
  // fit it best.
  auto wayAfter = [](const Case& k, const Way& cur, const Sung& h) {
    static const double kT[] = {30, 45, 60, 80, 100, 130, 160, 200, 250, 320};
    const int dir = k.interval < 0 ? -1 : 1;
    Way best = cur;
    double bestE = 1e30;
    for (double T : kT) {
      if (T > k.ms) break;
      for (int A = -150; A <= 150; A += 5) {
        double e = 1e-3 * A * A;
        for (size_t i = 0; i < h.miss.size(); ++i) {
          if (h.miss[i] > 1e8) continue;
          const double tm = 20 + 5.0 * i;
          const double want = cur.over * std::max(0.0, 1 - tm / cur.overMs) - 0.8 * dir * h.miss[i];
          const double d = want - A * std::max(0.0, 1 - tm / T);
          e += d * d;
        }
        if (e < bestE) { bestE = e; best.over = float(A); best.overMs = float(T); }
      }
    }
    if (std::fabs(best.over) < 8) best.over = 0;
    return best;
  };
  // (the plain way, as a song goes without practice: PJ_SINGER_SCOOP, PJ_SINGER_LEAVE)
  auto plainWay = [] { Way w; w.leaveMs = w.arriveMs = 8; w.over = 0; w.overMs = 60; w.dipDb = 0; return w; };
  if (const char* dbg = std::getenv("PJ_SINGER_PRACTICE_DEBUG")) {  // "voice kind from interval ms [over overMs]": one way's track
    Case k{2, 0, 48, 4, 350};
    Way w = plainWay();
    const int got = std::sscanf(dbg, "%d %d %d %d %d %f %f", &k.voice, &k.kind, &k.from, &k.interval, &k.ms, &w.over, &w.overMs);
    if (got < 6) wayOf(k.voice, k.kind, k.from, k.interval, k.ms, &w);
    std::vector<double> first[kOcc];
    const Sung h0 = singWay(k, plainWay(), first), h = singWay(k, w, first);
    std::fprintf(stderr, "plain: mean %.1f c, early %.1f c; aimed %+.0f c past for %.0f ms: mean %.1f c, early %.1f c\n", h0.mean, h0.early, w.over, w.overMs, h.mean, h.early);
    for (size_t i = 0; i < h.miss.size() && i < h0.miss.size(); ++i) std::fprintf(stderr, "  %3.0f ms: %+7.1f c -> %+7.1f c\n", 20 + 5.0 * i, h0.miss[i], h.miss[i]);
    return 0;
  }
  // The folds themselves (-singer-voices): for each voice, which mass, which passaggio and how fast
  // the swinging part thins above it sing its whole range best: every second note on three vowels
  // (opened where the pitch passes them), by ear alone; the misses, the unsteadiness, the notes
  // with no pitch and the unevenness of the level from note to note counted. Prints the best.
  if (voicesMode) {
    struct Try { int vi; float mass, knee, power; };
    std::vector<Try> tries;
    for (int vi : selectedVoices) {
      for (float m : {0.35f, 0.5f, 0.7f, 1.0f, 1.4f})
        for (float k : {0.5f, 0.7f, 1.0f, 1.3f})
          for (float pw : {1.0f, 1.5f, 2.0f, 2.5f}) tries.push_back({vi, kVoices[vi].mass * m, kVoices[vi].kneeHz * k, pw});
    }
    const std::string part = destPath + ".voices." + std::to_string(getpid()) + ".";
    std::vector<pid_t> kids;
    bool ok = true;
    for (int k = 0; k < jobs; ++k) {
      const pid_t pid = fork();
      if (pid < 0) { std::perror("fork"); ok = false; break; }
      if (pid == 0) {
        std::FILE* f = std::fopen((part + std::to_string(k)).c_str(), "w");
        if (!f) _exit(1);
        for (size_t i = k; i < tries.size(); i += jobs) {
          const Try& t = tries[i];
          VoiceType vt = kVoices[t.vi];
          vt.mass = t.mass; vt.kneeHz = t.knee; vt.power = t.power;
          gVoiceTry = &vt;
          double score = 0, miss = 0, sway = 0;
          int mute = 0, n = 0;
          for (char v : {'a', 'u', 'i'}) {
            std::vector<double> lv;
            for (int key = vt.lo; key <= vt.hi; key += 2) {
              const SingerTrim row{t.vi, key, v, 0, 1, 1.0f, 0};
              const Heard h = hear(t.vi, key, v, &row);
              ++n;
              if (h.off > 1e8) { ++mute; score += 150; lv.push_back(-60); continue; }
              score += std::min(std::fabs(h.off), 100.0) + 2 * std::min(h.sway, 50.0);
              miss += std::min(std::fabs(h.off), 100.0); sway += std::min(h.sway, 50.0);
              lv.push_back(h.level);
            }
            for (size_t q = 1; q + 1 < lv.size(); ++q) score += 2 * std::min(20.0, std::fabs(lv[q] - 0.5 * (lv[q - 1] + lv[q + 1])));
          }
          std::fprintf(f, "%d %.3f %.0f %.1f %.1f %d %.1f %.1f\n", t.vi, t.mass, t.knee, t.power, score / n, mute, miss / std::max(1, n - mute), sway / std::max(1, n - mute));
          std::fflush(f);
        }
        std::fclose(f);
        _exit(0);
      }
      kids.push_back(pid);
    }
    for (pid_t pid : kids) {
      int st = 0;
      waitpid(pid, &st, 0);
      ok = ok && WIFEXITED(st) && WEXITSTATUS(st) == 0;
      if (WIFSIGNALED(st)) std::fprintf(stderr, "a voices worker ended on signal %d\n", WTERMSIG(st));
      else if (WIFEXITED(st) && WEXITSTATUS(st)) std::fprintf(stderr, "a voices worker ended with status %d\n", WEXITSTATUS(st));
    }
    struct Row { int vi; float mass, knee, power, score; int mute; float miss, sway; };
    std::vector<Row> rows;
    for (int k = 0; k < jobs; ++k) {
      std::FILE* f = std::fopen((part + std::to_string(k)).c_str(), "r");
      if (!f) continue;
      Row r;
      while (std::fscanf(f, "%d %f %f %f %f %d %f %f", &r.vi, &r.mass, &r.knee, &r.power, &r.score, &r.mute, &r.miss, &r.sway) == 8) rows.push_back(r);
      std::fclose(f);
      std::remove((part + std::to_string(k)).c_str());
    }
    if (rows.size() < tries.size())
      std::fprintf(stderr, "voices search incomplete: %zu of %zu combinations were not heard\n", tries.size() - rows.size(), tries.size());
    std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.vi != b.vi ? a.vi < b.vi : a.score < b.score; });
    int last = -1, shown = 0;
    for (const Row& r : rows) {
      if (r.vi != last) {
        last = r.vi; shown = 0;
        for (const Row& q : rows)
          if (q.vi == r.vi && std::fabs(q.mass - kVoices[r.vi].mass) < 1e-3 && std::fabs(q.knee - kVoices[r.vi].kneeHz) < 0.5 && q.power == kVoices[r.vi].power)
            std::printf("%-12s as it is: mass %.2f knee %.0f Hz power %.1f: score %.1f, %d notes without pitch, miss %.1f c, sway %.1f c\n", kVoices[r.vi].name,
                        q.mass, q.knee, q.power, q.score, q.mute, q.miss, q.sway);
      }
      if (shown++ < 3)
        std::printf("%-12s   best %d: mass %.2f knee %.0f Hz power %.1f: score %.1f, %d notes without pitch, miss %.1f c, sway %.1f c\n", kVoices[r.vi].name, shown,
                    r.mass, r.knee, r.power, r.score, r.mute, r.miss, r.sway);
    }
    return ok && rows.size() == tries.size() ? 0 : 1;
  }
  const std::string partPrefix = destPath + ".part." + std::to_string(getpid()) + ".";
  std::vector<std::string> trims, ways;
  struct Sum { double tb = 0, ta = 0, lb = 0, la = 0, rb = 0, ra = 0, eb = 0, ea = 0, hb = 0, ha = 0, press = 0; int nt = 0, ntb = 0, opened = 0, mute = 0; };
  Sum sum[kNVoices];
  // (the ways, by voice, kind and length: how many, how many aim anywhere, the miss over the note and over its
  // first 80 ms before and after)
  struct WaySum { int n = 0, aimed = 0; double mb = 0, ma = 0, eb = 0, ea = 0; };
  std::map<std::tuple<int, int, int>, WaySum> waySum;
  // Two rounds: the notes' trims first; then the intervals, sung with the trims in.
  for (int phase = waysOnly ? 1 : 0; phase < 2; ++phase) {
  std::fprintf(stderr, phase == 0 ? "every note on every vowel...\n" : "every interval, slurred and direct, and every start, at a song's note lengths...\n");
  std::vector<pid_t> kids;
  for (int k = 0; k < jobs; ++k) {
    const pid_t pid = fork();
    if (pid < 0) { std::perror("fork"); return 1; }
    if (pid == 0) {
      std::FILE* f = std::fopen((partPrefix + std::to_string(k)).c_str(), "w");
      if (!f) _exit(1);
      size_t turn = 0;
      for (size_t i = 0; i < cases.size(); ++i) {
        const Case& c = cases[i];
        if ((c.kind == 3) != (phase == 0) || turn++ % size_t(jobs) != size_t(k)) continue;
        if (c.kind == 3) {
          // The note on this vowel, with the least effort: sung and heard, then the pitch corrected
          // by most of its miss and the breath set for the level every vowel is to have on this
          // pitch (a vowel that comes out loud is sung on less breath), four times; where the pitch
          // is near or above the vowel's first resonance also with the vowel opened to it. The best
          // kept: on pitch, steady, at the level, on little breath.
          const char v = kVowels[c.interval];
          static const double kRise = knobD("PJ_SINGER_RISE_DB", 4);
          const double want = -34 + kRise * (c.from - kVoices[c.voice].lo) / 12.0;
          const Heard before = hear(c.voice, c.from, v, nullptr);
          SingerTrim best{c.voice, c.from, v, 0, 1, 0, float(before.level)};
          double bestScore = 1e18;
          Heard bestHeard = before;
          const double f0 = 440 * std::exp2((c.from - 69) / 12.0), f1 = Synth::tableFormant(phOf(v), 0);
          for (float f1x : {0.0f, 0.35f, 0.7f, 1.0f}) {  // (the mouth opened: Expr::open)
            if (f1x > 0 && f0 < 0.6 * f1) break;
            SingerTrim row{c.voice, c.from, v, 0, 1, f1x, 0};
            for (int it = 0; it < 4; ++it) {
              const Heard h = hear(c.voice, c.from, v, &row);
              if (h.off > 1e8) break;
              row.levelDb = float(h.level);
              const double score = std::fabs(h.off) + 2 * h.sway + 3 * std::fabs(h.level - want) + 4 * std::max(0.0, 20 * std::log10(double(row.press))) + (f1x > 0 ? 2 + 3 * f1x : 0) +
                                   100 * h.rough + 0.5 * std::min(100.0, std::fabs(h.early - h.off)) +
                                   0.4 * std::max(0.0, -8 - h.rich) +  // (overtones weaker than 8 dB under the fundamental cost)
                                   2.0 * std::max(0.0, 20 - h.clean);  // (a screech: the harmonics less than 20 dB over the rest)
              if (score < bestScore) { bestScore = score; best = row; bestHeard = h; }
              row.cents = float(std::clamp(row.cents - 0.8 * h.off, -90.0, 90.0));
              row.press = float(std::clamp(row.press * std::exp(kLn10 * ((want - h.level) / 20 / 1.5)), 0.45, 1.5));
            }
          }
          std::fprintf(f, "T %d %d %c %.1f %.3f %.2f %.1f %.1f %.1f %.1f %.1f %.1f %.2f %.2f %.0f %.0f %.1f %.1f\n", c.voice, c.from, v, best.cents, best.press, best.f1x, best.levelDb,
                       before.off, before.level - want, bestHeard.off, bestHeard.level - want, bestScore > 1e17 ? 1.0 : 0.0, before.rough, bestHeard.rough,
                       std::fabs(before.early - before.off), std::fabs(bestHeard.early - bestHeard.off), before.rich, bestHeard.rich);
        } else {
          // The way: sung plainly and heard, then three times sung again with the aim the last singing called
          // for; the best kept if it is better than the plain way by more than 4 c and no occasion is
          // more than 3 c the worse for it, else the plain way. (Kept for a gain of 1 c, the short notes'
          // small aims did not hold in a song, whose notes begin in more ways than the four occasions:
          // the soprano's notes of 0.15 to 0.2 s were 0.8 c further off their pitch for them.)
          Way w = plainWay(), cur = w;
          std::vector<double> first[kOcc];
          const Sung before = singWay(c, w, first);
          Sung best = before, h = before;
          for (int it = 0; it < 3 && !h.miss.empty(); ++it) {
            const Way next = wayAfter(c, cur, h);
            if (next.over == cur.over && (next.over == 0 || next.overMs == cur.overMs)) break;
            cur = next;
            h = singWay(c, cur, first);
            bool harms = false;
            for (int v = 0; v < kOcc; ++v) harms = harms || h.occ[v] > before.occ[v] + 3;
            if (h.cost < std::min(best.cost, before.cost - 3) - 1 && !harms) { best = h; w = cur; }
          }
          std::fprintf(f, "W %d %d %d %d %d %.0f %.0f %.1f %.1f %.1f %.1f\n", c.voice, c.kind, c.from, c.interval, c.ms, w.over, w.overMs, before.mean, best.mean,
                       before.early, best.early);
        }
        std::fflush(f);
      }
      std::fclose(f);
      _exit(0);
    }
    kids.push_back(pid);
  }
  bool ok = true;
  for (pid_t pid : kids) {
    int st = 0;
    waitpid(pid, &st, 0);
    ok = ok && WIFEXITED(st) && WEXITSTATUS(st) == 0;
    if (WIFSIGNALED(st)) std::fprintf(stderr, "a worker ended on signal %d\n", WTERMSIG(st));
    else if (WIFEXITED(st) && WEXITSTATUS(st)) std::fprintf(stderr, "a worker ended with status %d\n", WEXITSTATUS(st));
  }
  if (!ok) { std::fprintf(stderr, "the singer's practice: a worker failed\n"); return 1; }
  for (int k = 0; k < jobs; ++k) {
    const std::string part = partPrefix + std::to_string(k);
    std::FILE* f = std::fopen(part.c_str(), "r");
    if (!f) continue;
    char line[256];
    while (std::fgets(line, sizeof line, f)) {
      int vi, a, b, c2, ms;
      char v;
      float x1, x2, before, after, eb2, ea2;
      float pr, f1x, lv, lb, la, mute, rb, ra, eb, ea, hb, ha;
      if (std::sscanf(line, "T %d %d %c %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f", &vi, &a, &v, &x1, &pr, &f1x, &lv, &before, &lb, &after, &la, &mute, &rb, &ra, &eb, &ea, &hb, &ha) == 18) {
        if (mute > 0.5f || before > 1e8f) {
          ++sum[vi].mute;
          if (mute > 0.5f) continue;
        }
        char row[160];
        const float plain = float(-34 + knobD("PJ_SINGER_RISE_DB", 4) * (a - kVoices[vi].lo) / 12.0) + lb;  // (sung plainly: the level wanted + how far over it)
        std::snprintf(row, sizeof row, "    {%d, %3d, '%c', %.1ff, %.3ff, %.2ff, %.1ff, %.1ff},  // %s: %+.0f c %+.1f dB -> %+.0f c %+.1f dB", vi, a, v, x1, pr, f1x, lv, plain,
                      kVoices[vi].name, before > 1e8f ? 999.0f : before, lb, after, la);
        trims.push_back(row);
        gTrimsNow.push_back(SingerTrim{vi, a, v, x1, pr, f1x, lv, plain});
        if (before < 1e8f) { sum[vi].tb += std::fabs(before); sum[vi].lb += std::fabs(lb); sum[vi].rb += rb; sum[vi].eb += eb; ++sum[vi].ntb; }
        sum[vi].ra += ra; sum[vi].ea += ea; sum[vi].ha += ha;
        if (before < 1e8f) sum[vi].hb += hb;
        sum[vi].ta += std::fabs(after); sum[vi].la += std::fabs(la); sum[vi].press += pr; sum[vi].opened += f1x > 0; ++sum[vi].nt;
      } else if (std::sscanf(line, "W %d %d %d %d %d %f %f %f %f %f %f", &vi, &a, &b, &c2, &ms, &x1, &x2, &before, &after, &eb2, &ea2) == 11) {
        char row[200];
        std::snprintf(row, sizeof row, "    {%d, %d, %3d, %3d, 8.0f, 8.0f, %.1ff, %.1ff, 0.0f, %d},  // %s: off by %.0f -> %.0f c, at first %.0f -> %.0f c", vi, a, b, c2, x1, x2,
                      ms, kVoices[vi].name, before, after, eb2, ea2);
        if (before < 149) ways.push_back(row);  // (a note that never sounded has no way)
        WaySum& q = waySum[std::make_tuple(vi, a, ms)];
        ++q.n; q.aimed += x1 != 0; q.mb += before; q.ma += after; q.eb += eb2; q.ea += ea2;
      }
    }
    std::fclose(f);
    std::remove(part.c_str());
  }
  }  // (phase)
  std::sort(trims.begin(), trims.end());
  std::sort(ways.begin(), ways.end());
  auto isWayRow = [](const std::string& l, int* voice) {  // (a row with the note's length: ten numbers)
    int kind, from, iv, ms;
    float f5[5];
    return std::sscanf(l.c_str(), " {%d, %d, %d, %d, %ff, %ff, %ff, %ff, %ff, %d}", voice, &kind, &from, &iv, &f5[0], &f5[1], &f5[2], &f5[3], &f5[4], &ms) == 10;
  };
  if (onlyVi >= 0) {
    bool in = false;
    for (const std::string& l : old) {
      int voice = -1;
      if (l == kWaysBegin) in = true;
      else if (in && l.compare(0, 2, "};") == 0) in = false;
      else if (in && isWayRow(l, &voice)) {
        if (voice < 0 || voice >= kNVoices)
          std::fprintf(stderr, "practise: ignoring kSingerWay row with out-of-range voice index %d\n", voice);
        else if (voice != onlyVi)
          ways.push_back(l.substr(0, l.size() - 1));
      }
    }
    std::sort(ways.begin(), ways.end());
  }
  // (... and the other voices' notes and folds' tension too: one voice's folds changed should not cost the others
  // their practice, 2026-11-28)
  std::vector<std::string> keptTrims, keptKnown;
  if (onlyVi >= 0 && !waysOnly) {
    int sec = 0;  // 1: the notes, 2: the tension
    for (const std::string& l : old) {
      int voice = -1, key = 0;
      if (l.compare(0, 37, "static const SingerTrim kSingerTrim[]") == 0) sec = 1;
      else if (l.compare(0, 39, "static const SingerKnown kSingerKnown[]") == 0) sec = 2;
      else if (l.compare(0, 2, "};") == 0) sec = 0;
      else if (sec && std::sscanf(l.c_str(), " {%d, %d,", &voice, &key) == 2 && voice >= 0 && voice < kNVoices && key > 0 && voice != onlyVi)
        (sec == 1 ? keptTrims : keptKnown).push_back(l.substr(0, l.size() - 1));
    }
  }
  const std::string tmp = destPath + ".tmp." + std::to_string(getpid());
  std::FILE* f = std::fopen(tmp.c_str(), "w");
  if (!f) { std::perror(tmp.c_str()); return 1; }
  if (waysOnly) {  // (the file as it was, but for the ways)
    bool in = false;
    for (const std::string& l : old) {
      if (in) {
        if (l.compare(0, 2, "};") != 0) continue;
        in = false;
        std::fprintf(f, "    {0, -1, 0, 0, 0, 0, 0, 0, 0},\n};\n");
      } else if (l == kWaysBegin) {
        in = true;
        std::fputs(kWaysBegin, f);
        for (const std::string& r : ways) std::fprintf(f, "%s\n", r.c_str());
      } else if (l.compare(0, 8, "// Ways:") == 0) std::fputs(kWaysNote, f);
      else if (l.compare(0, 16, "struct SingerWay") == 0) std::fputs(kWayStruct, f);
      else std::fputs(l.c_str(), f);
    }
  } else {
  std::fprintf(f, "// What the lead singer has practised (./pajupilli -singer-practice writes this file; src/jazzsinger.h).\n");
  std::fprintf(f, "// voice:");
  for (int vi = 0; vi < kNVoices; ++vi) std::fprintf(f, " %d %s%s", vi, kVoices[vi].name, vi + 1 < kNVoices ? "," : ".\n");
  std::fprintf(f, "// Notes: {voice, key, vowel, cents added to the pitch asked, breath x, the mouth opened (0 .. 1: towards ah, jaw dropped, lips flared), its level then (dB), its level sung plainly (dB)}.\n");
  std::fputs(kWaysNote, f);
  std::fprintf(f, "struct SingerTrim { int voice, key; char vowel; float cents, press, f1x, levelDb, plainDb = 0; };\n");
  std::fputs(kWayStruct, f);
  std::fprintf(f, "static const SingerTrim kSingerTrim[] = {\n");
  for (const std::string& r : keptTrims) std::fprintf(f, "%s\n", r.c_str());
  for (const std::string& r : trims) std::fprintf(f, "%s\n", r.c_str());
  std::fprintf(f, "    {0, 0, 0, 0, 1, 0, 0},\n};\n");
  std::fputs(kWaysBegin, f);
  for (const std::string& r : ways) std::fprintf(f, "%s\n", r.c_str());
  std::fprintf(f, "    {0, -1, 0, 0, 0, 0, 0, 0, 0},\n};\n");
  std::fprintf(f, "// What each voice knows of its folds: {voice, key, the tension the pitch takes (x), how loud it comes out (dB, as the ear weighs it)}.\n");
  std::fprintf(f, "struct SingerKnown { int voice, key; float tension, levelDb; };\nstatic const SingerKnown kSingerKnown[] = {\n");
  for (const std::string& r : keptKnown) std::fprintf(f, "%s\n", r.c_str());
  for (int vi : selectedVoices) {
    const Known& kn = knownOf(vi);
    for (size_t k = 0; k < kn.tension.size(); ++k)
      std::fprintf(f, "    {%d, %d, %.4ff, %.1ff},\n", vi, kVoices[vi].lo - kMapPad + int(k), kn.tension[k], kn.levelDb[k]);
  }
  std::fprintf(f, "    {-1, 0, 1, 0},\n};\n");
  }
  if (std::ferror(f) | std::fclose(f) || std::rename(tmp.c_str(), destPath.c_str()) != 0) {
    std::remove(tmp.c_str());
    std::fprintf(stderr, "practise: failed to write %s\n", destPath.c_str());
    return 1;
  }
  for (int vi = 0; vi < kNVoices; ++vi) {
    const Sum& q = sum[vi];
    if (!q.nt && !q.mute) continue;
    std::printf("%-12s notes x vowels: %3d sing, %2d had no pitch at first; pitch miss %.1f -> %.1f c; level off the vowels' common one %.1f -> %.1f dB; breath x%.2f; %d vowels opened\n",
                kVoices[vi].name, q.nt, q.mute, q.ntb ? q.tb / q.ntb : 0, q.nt ? q.ta / q.nt : 0, q.ntb ? q.lb / q.ntb : 0, q.nt ? q.la / q.nt : 0,
                q.nt ? q.press / q.nt : 0, q.opened);
    std::printf("%-12s   rough (half-pitch rattle) %.0f %% -> %.0f %% of the sound; the first 0.1 s off the note's own pitch by %.0f -> %.0f c\n", kVoices[vi].name,
                q.ntb ? 100 * q.rb / q.ntb : 0, q.nt ? 100 * q.ra / q.nt : 0, q.ntb ? q.eb / q.ntb : 0, q.nt ? q.ea / q.nt : 0);
    std::printf("%-12s   overtones 2 to 5 against the fundamental %.1f -> %.1f dB\n", kVoices[vi].name, q.ntb ? q.hb / q.ntb : 0, q.nt ? q.ha / q.nt : 0);
  }
  static const char* kKindName[] = {"slurred", "with a consonant", "begun anew"};
  for (const auto& it : waySum) {
    const WaySum& q = it.second;
    std::printf("%-12s %-16s notes of %3d ms: %3d ways, %3d of them aimed; off the note by %4.1f -> %4.1f c over the note, %4.1f -> %4.1f c over its first 80 ms\n",
                kVoices[std::get<0>(it.first)].name, kKindName[std::get<1>(it.first)], std::get<2>(it.first), q.n, q.aimed, q.mb / q.n, q.ma / q.n, q.eb / q.n, q.ea / q.n);
  }
  std::printf("wrote %s; build again to use it\n", destPath.c_str());
  return 0;
}

}  // namespace pajupilli
