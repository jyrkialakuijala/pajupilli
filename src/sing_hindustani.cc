// North Indian classical singing: the raga's reading and tuning, the singer's gestures. sing_hindustani.h.
#include "sing_hindustani.h"
#include "jhala.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "jazzsinger.h"
#include "knob.h"
#include "lyrics_hindi.h"
#include "rng.h"
#include "singernumbers_data.h"

namespace pajupilli {
namespace {

// Just intonation over Sa, cents (the ratios beside them).
constexpr double kSa = 0, kRe1 = 111.73 /*16/15*/, kRe1Low = 90.22 /*256/243*/, kRe = 203.91 /*9/8*/, kGa1 = 315.64 /*6/5*/,
                 kGa1Low = 294.13 /*32/27*/, kGa = 386.31 /*5/4*/, kMa = 498.04 /*4/3*/, kMa2 = 590.22 /*45/32*/, kPa = 701.96 /*3/2*/,
                 kDha1 = 813.69 /*8/5*/, kDha1Low = 792.18 /*128/81*/, kDha = 884.36 /*5/3*/, kDhaHigh = 905.87 /*27/16*/,
                 kNi1 = 1017.60 /*9/5*/, kNi1Low = 996.09 /*16/9*/, kNi = 1088.27 /*15/8*/;

struct Raga {
  const char* name;
  const char* aliases;   // as a title may write it, lower case, spaces between
  unsigned mask;         // its notes: bit d, d semitones over Sa
  bool guessable;        // from the scale alone
  double cents[12];      // each semitone's place over Sa (the notes it has not: the plain five-limit ones)
  // The andolan: on degree `deg`, `extent` cents (< 0: under the note), `hz` swings a second, begun from the note
  // above (from 1) or below (-1).
  struct Andolan { int deg; double extent, hz; int from; } andolan[2];
  struct Kan { int deg, from; } kan[3];             // the touch before `deg`: from degree `from`
  struct Meend { int from, to, via; } meend[3];     // the raga's own glides (via -1: straight)
};

#define PJ_BITS7(a, b, c, d, e, f, g) ((1u << a) | (1u << b) | (1u << c) | (1u << d) | (1u << e) | (1u << f) | (1u << g))
constexpr int kNone = -1;
const Raga kRagas[] = {
    // Yaman (Kalyan): S R G M# P D N. Dha the fifth over Re (27/16). Ni leads to Sa, tivra Ma to Pa; Pa-Re through Ga.
    {"Yaman", "yaman iman aiman kalyan", PJ_BITS7(0, 2, 4, 6, 7, 9, 11), true,
     {kSa, kRe1, kRe, kGa1, kGa, kMa, kMa2, kPa, kDha1, kDhaHigh, kNi1, kNi},
     {{kNone, 0, 0, 0}, {kNone, 0, 0, 0}}, {{0, 11}, {7, 6}, {kNone, 0}}, {{7, 2, 4}, {11, 9, kNone}, {4, 2, kNone}}},
    // Bhairav: S r G M P d N. Komal re and dha swing (andolit), each with a touch of the note above.
    {"Bhairav", "bhairav bhairo", PJ_BITS7(0, 1, 4, 5, 7, 8, 11), true,
     {kSa, kRe1, kRe, kGa1, kGa, kMa, kMa2, kPa, kDha1, kDha, kNi1, kNi},
     {{1, -35, 1.8, 1}, {8, -35, 1.8, 1}}, {{1, 4}, {8, 11}, {kNone, 0}}, {{5, 1, 4}, {11, 8, kNone}, {kNone, 0, 0}}},
    // Bhairavi: S r g M P d n.
    {"Bhairavi", "bhairavi bhairvi", PJ_BITS7(0, 1, 3, 5, 7, 8, 10), true,
     {kSa, kRe1, kRe, kGa1, kGa, kMa, kMa2, kPa, kDha1, kDha, kNi1, kNi},
     {{kNone, 0, 0, 0}, {kNone, 0, 0, 0}}, {{kNone, 0}, {kNone, 0}, {kNone, 0}}, {{5, 3, kNone}, {3, 1, kNone}, {10, 8, kNone}}},
    // Kafi: S R g M P D n.
    {"Kafi", "kafi kaafi", PJ_BITS7(0, 2, 3, 5, 7, 9, 10), true,
     {kSa, kRe1, kRe, kGa1, kGa, kMa, kMa2, kPa, kDha1, kDha, kNi1, kNi},
     {{kNone, 0, 0, 0}, {kNone, 0, 0, 0}}, {{kNone, 0}, {kNone, 0}, {kNone, 0}}, {{5, 3, kNone}, {10, 9, kNone}, {kNone, 0, 0}}},
    // Bhimpalasi: Kafi's notes, Ma strong: komal ni the fourth over Ma (16/9). Ma-ga and Pa-ga glides.
    {"Bhimpalasi", "bhimpalasi bhimpalas bheempalasi bhimpalashri", PJ_BITS7(0, 2, 3, 5, 7, 9, 10), false,
     {kSa, kRe1, kRe, kGa1, kGa, kMa, kMa2, kPa, kDha1, kDha, kNi1Low, kNi},
     {{kNone, 0, 0, 0}, {kNone, 0, 0, 0}}, {{kNone, 0}, {kNone, 0}, {kNone, 0}}, {{5, 3, kNone}, {7, 3, 5}, {10, 7, 9}}},
    // Darbari Kanada: S R g M P d n. Ga very low (32/27 at its top) and swung slowly under itself from a touch of
    // Ma, dha (128/81) likewise from ni; ni-Pa and Ma-Re glides.
    {"Darbari", "darbari darbaari kanada kanhra", PJ_BITS7(0, 2, 3, 5, 7, 8, 10), false,
     {kSa, kRe1, kRe, kGa1Low, kGa, kMa, kMa2, kPa, kDha1Low, kDha, kNi1Low, kNi},
     {{3, -40, 1.4, 1}, {8, -35, 1.4, 1}}, {{3, 5}, {8, 10}, {kNone, 0}}, {{10, 7, kNone}, {5, 2, kNone}, {3, 2, kNone}}},
    // Todi (Miyan ki Todi): S r g M# P d N. Re, ga and dha very low.
    {"Todi", "todi", PJ_BITS7(0, 1, 3, 6, 7, 8, 11), true,
     {kSa, kRe1Low, kRe, kGa1Low, kGa, kMa, kMa2, kPa, kDha1Low, kDha, kNi1, kNi},
     {{kNone, 0, 0, 0}, {kNone, 0, 0, 0}}, {{7, 6}, {kNone, 0}, {kNone, 0}}, {{3, 1, kNone}, {8, 7, kNone}, {kNone, 0, 0}}},
    // Malkauns: S g M d n (five notes). Ma its centre: komal ni the fourth over Ma. Glides everywhere.
    {"Malkauns", "malkauns malkosh malkaus malkouns", (1u << 0) | (1u << 3) | (1u << 5) | (1u << 8) | (1u << 10), true,
     {kSa, kRe1, kRe, kGa1, kGa, kMa, kMa2, kPa, kDha1, kDha, kNi1Low, kNi},
     {{kNone, 0, 0, 0}, {kNone, 0, 0, 0}}, {{kNone, 0}, {kNone, 0}, {kNone, 0}}, {{5, 3, kNone}, {10, 8, kNone}, {3, 0, kNone}}},
    // Bilawal: S R G M P D N (the plain scale).
    {"Bilawal", "bilawal bilaval", PJ_BITS7(0, 2, 4, 5, 7, 9, 11), true,
     {kSa, kRe1, kRe, kGa1, kGa, kMa, kMa2, kPa, kDha1, kDha, kNi1, kNi},
     {{kNone, 0, 0, 0}, {kNone, 0, 0, 0}}, {{kNone, 0}, {kNone, 0}, {kNone, 0}}, {{kNone, 0, 0}, {kNone, 0, 0}, {kNone, 0, 0}}},
    // Khamaj: S R G M P D n, Ni in ascent.
    {"Khamaj", "khamaj khamaaj khammaj gara", PJ_BITS7(0, 2, 4, 5, 7, 9, 10) | (1u << 11), true,
     {kSa, kRe1, kRe, kGa1, kGa, kMa, kMa2, kPa, kDha1, kDha, kNi1Low, kNi},
     {{kNone, 0, 0, 0}, {kNone, 0, 0, 0}}, {{kNone, 0}, {kNone, 0}, {kNone, 0}}, {{10, 9, kNone}, {kNone, 0, 0}, {kNone, 0, 0}}},
    // Asavari (and Jaunpuri): S R g M P d n, plain.
    {"Asavari", "asavari asawari jaunpuri", PJ_BITS7(0, 2, 3, 5, 7, 8, 10), true,
     {kSa, kRe1, kRe, kGa1, kGa, kMa, kMa2, kPa, kDha1, kDha, kNi1, kNi},
     {{kNone, 0, 0, 0}, {kNone, 0, 0, 0}}, {{kNone, 0}, {kNone, 0}, {kNone, 0}}, {{kNone, 0, 0}, {kNone, 0, 0}, {kNone, 0, 0}}},
    // Bhupali: S R G P D (five notes).
    {"Bhupali", "bhupali bhoopali bhoop bhup", (1u << 0) | (1u << 2) | (1u << 4) | (1u << 7) | (1u << 9), true,
     {kSa, kRe1, kRe, kGa1, kGa, kMa, kMa2, kPa, kDha1, kDha, kNi1, kNi},
     {{kNone, 0, 0, 0}, {kNone, 0, 0, 0}}, {{kNone, 0}, {kNone, 0}, {kNone, 0}}, {{4, 2, kNone}, {kNone, 0, 0}, {kNone, 0, 0}}},
};
constexpr int kRagaCount = int(sizeof kRagas / sizeof kRagas[0]);

std::string lowerWords(const std::string& s) {  // letters and digits in lower case, everything else a space
  std::string o = " ";
  for (char c : s) o.push_back(std::isalnum(uint8_t(c)) ? char(std::tolower(uint8_t(c))) : ' ');
  o.push_back(' ');
  return o;
}
bool hasWord(const std::string& low, const std::string& w) { return low.find(" " + w + " ") != std::string::npos; }

int ragaByName(const std::string& low) {
  for (int r = 0; r < kRagaCount; ++r) {
    std::string a = kRagas[r].aliases;
    for (size_t at = 0; at < a.size();) {
      size_t e = a.find(' ', at);
      if (e == std::string::npos) e = a.size();
      if (hasWord(low, a.substr(at, e - at))) return r;
      at = e + 1;
    }
  }
  return -1;
}

const char* kNoteNames[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};

int pitchClassOf(const std::string& s) {  // "2", "D", "eb", "f#"
  if (s.empty()) return -1;
  if (std::isdigit(uint8_t(s[0]))) return std::atoi(s.c_str()) % 12;
  static const int base[7] = {9, 11, 0, 2, 4, 5, 7};
  const char c = char(std::tolower(uint8_t(s[0])));
  if (c < 'a' || c > 'g') return -1;
  int pc = base[c - 'a'];
  if (s.size() > 1) pc += s[1] == '#' ? 1 : s[1] == 'b' ? -1 : 0;
  return (pc + 12) % 12;
}

}  // namespace

HindustaniPiece& hindustaniPiece() {
  static HindustaniPiece p;
  return p;
}

int ragaCount() { return kRagaCount; }
const char* ragaName(int raga) { return raga >= 0 && raga < kRagaCount ? kRagas[raga].name : ""; }
unsigned ragaMask(int raga) { return raga >= 0 && raga < kRagaCount ? kRagas[raga].mask : 0u; }
double ragaCents(int raga, int degree) { return raga >= 0 && raga < kRagaCount ? kRagas[raga].cents[((degree % 12) + 12) % 12] : 100.0 * (((degree % 12) + 12) % 12); }

std::string readRaga(const MaqamInput& in, const std::vector<std::string>& lyrics, KeyTuning* tuning) {
  HindustaniPiece& piece = hindustaniPiece();
  piece = HindustaniPiece();
  const char* knobRaga = std::getenv("PJ_SINGER_RAGA");
  std::string asked = knobRaga ? knobRaga : "";
  for (char& c : asked) c = char(std::tolower(uint8_t(c)));
  if (asked == "off" || asked == "0") return "";
  const char* manner = std::getenv("PJ_SINGER_HINDUSTANI");
  int askedSa = -1;
  if (const size_t colon = asked.find(':'); colon != std::string::npos) {
    askedSa = pitchClassOf(asked.substr(colon + 1));
    asked = asked.substr(0, colon);
  }
  const std::string low = lowerWords(in.text);
  // Whether the piece is of the tradition: its names, or its words.
  bool indian = false;
  std::string why;
  for (const char* w : {"raga", "raag", "rag", "khayal", "khyal", "bandish", "bhajan", "tarana", "alap", "aalap", "alaap", "hindustani", "teental", "tintal",
                        "ektal", "tanpura", "tambura", "drut", "vilambit", "sargam", "dhrupad", "thumri", "kirtan", "keertan", "aarti", "dhun", "shabad", "abhang", "qawwali", "qawali", "ghazal"})
    if (hasWord(low, w)) { indian = true; why = std::string("\"") + w + "\" in its names"; break; }
  int raga = asked.empty() || asked == "plain" || asked == "auto" ? -1 : ragaByName(" " + asked + " ");
  std::string ragaWhy;
  if (raga >= 0) ragaWhy = "asked for", indian = true;
  else if (!asked.empty() && asked != "auto" && asked != "plain") return "the singer's raga: \"" + asked + "\" is not in the table: nothing changed";
  if (asked == "plain") indian = true, why = "asked for";
  if (raga < 0 && asked != "plain") {
    raga = ragaByName(low);
    if (raga >= 0) { ragaWhy = "named"; indian = true; }
  }
  const bool hindiWords = !lyrics.empty() && hindiGuess(lyrics, 0);
  if (!indian && hindiWords) { indian = true; why = "its words are Hindi's, sargam or a tarana's"; }
  if (!indian && manner && (!std::strcmp(manner, "1") || !std::strcmp(manner, "khayal") || !std::strcmp(manner, "bhajan"))) indian = true, why = "asked for";
  // (the instruments: a sitar's or a shehnai's part (GM 104, 111) carrying most of the melody may be a raga's, its
  // Sa the drone's, or with none the phrase's last note; taken only if the scale over that Sa is one raga's
  // that may be guessed and no other's: a sitar in a pop song keeps its tuning. The panel, 2026-12-11: a Yaman
  // phrase on the sitar read no raga, its tarafs tuned to F# for the G it never plays. PJ_RAGA_BY_INST=0: not.)
  bool byInstrument = false;
  if (!indian && knob("PJ_RAGA_BY_INST", 1) > 0) {
    // (PJ_RAGA_DRONE_ACCOMP=1, OrchestraReview World #1: recognize sitar/shehnai raga pieces even
    // when accompanied by a tanpura drone + tabla (>= 1/3 of notes, >= 6 notes); 0 restores >= 50%.)
    static const bool kDroneAccomp = knob("PJ_RAGA_DRONE_ACCOMP", 1) > 0;
    int ind = 0, other = 0;
    for (const MaqamInput::Note& n : in.notes) (n.program == 104 || n.program == 111 ? ind : other) += 1;
    if ((kDroneAccomp && ind >= 6 && ind * 3 >= ind + other) || (!kDroneAccomp && ind >= 8 && ind >= other))
      byInstrument = true, why = "a sitar's or a shehnai's part";
  }
  if (!indian && !byInstrument) return "";
  // The drone: a channel on one or two pitch classes (four notes or more); Sa the one struck most.
  int sa = askedSa, droneCh = -1;
  std::string saWhy = askedSa >= 0 ? "as asked" : "";
  double weight[12] = {};   // the melody's seconds... ticks, by pitch class (the drone left out)
  {
    int count[16][12] = {};
    int total[16] = {};
    for (const MaqamInput::Note& n : in.notes) ++count[n.ch & 15][((n.key % 12) + 12) % 12], ++total[n.ch & 15];
    int best = 0;
    for (int ch = 0; ch < 16; ++ch) {
      if (ch == 9 || total[ch] < 4) continue;
      int classes = 0, top = 0;
      for (int pc = 0; pc < 12; ++pc) {
        classes += count[ch][pc] > 0;
        if (count[ch][pc] > count[ch][top]) top = pc;
      }
      if (classes > 2 || total[ch] <= best) continue;
      best = total[ch], droneCh = ch;
      if (askedSa < 0) sa = top;
    }
    if (droneCh >= 0 && askedSa < 0) saWhy = "the drone's (channel " + std::to_string(droneCh + 1) + ")";
    if (byInstrument && droneCh < 0 && askedSa < 0) {  // (no drone: the phrase's last note, where an alap comes home)
      const MaqamInput::Note* last = nullptr;
      for (const MaqamInput::Note& n : in.notes)
        if ((n.ch & 15) != 9 && (!last || n.tick > last->tick)) last = &n;
      // (held as a phrase comes home: twice the median note or longer; a scale run's last step is not a Sa)
      std::vector<long> lens;
      for (const MaqamInput::Note& n : in.notes)
        if ((n.ch & 15) != 9) lens.push_back(n.tickOff - n.tick);
      std::nth_element(lens.begin(), lens.begin() + long(lens.size() / 2), lens.end());
      if (last && last->tickOff - last->tick >= 2 * lens[lens.size() / 2]) sa = ((last->key % 12) + 12) % 12, saWhy = "the phrase's last note, held";
    }
    for (const MaqamInput::Note& n : in.notes)
      if ((n.ch & 15) != droneCh && (n.ch & 15) != 9) weight[((n.key % 12) + 12) % 12] += double(std::max(1L, n.tickOff - n.tick));
  }
  double all = 0;
  for (double w : weight) all += w;
  auto used = [&](int tonic) {  // the melody's notes over a Sa (those with 2 % of its time or more)
    unsigned m = 0;
    for (int pc = 0; pc < 12; ++pc)
      if (all > 0 && weight[pc] >= 0.02 * all) m |= 1u << (((pc - tonic) % 12 + 12) % 12);
    return m;
  };
  if (raga >= 0 && sa < 0 && all > 0) {
    // (a named raga, no drone: the Sa its scale fits the melody on, with the most of the melody's time on Sa and Pa)
    double bestScore = -1;
    for (int t = 0; t < 12; ++t) {
      if (used(t) & ~kRagas[raga].mask) continue;
      const double score = weight[t] + 0.5 * weight[(t + 7) % 12];
      if (score > bestScore) bestScore = score, sa = t;
    }
    if (sa >= 0) saWhy = "where the raga's scale fits the melody";
  }
  if (raga < 0 && asked != "plain" && sa >= 0 && (droneCh >= 0 || byInstrument) && all > 0) {
    // (no name: the scale over the drone's Sa, if it is one raga's that may be guessed and no other's)
    const unsigned m = used(sa);
    int found = -1, n = 0;
    for (int r = 0; r < kRagaCount; ++r) {
      if (!kRagas[r].guessable) continue;
      const bool both = r == 9;  // (Khamaj: both nis; the scale must have komal ni)
      if (both ? ((m & ~kRagas[r].mask) == 0 && (m & (1u << 10)) && (m | (1u << 11)) == kRagas[r].mask) : m == kRagas[r].mask) found = r, ++n;
    }
    if (n == 1) raga = found, ragaWhy = droneCh >= 0 ? "guessed from the scale over the drone" : "guessed from the scale over its Sa";
  }
  if (byInstrument && (raga < 0 || sa < 0)) return "";  // (no raga named by the scale: not taken for one)
  indian = true;
  piece.on = true;
  piece.raga = raga;
  piece.sa = sa;
  piece.bhajan = hasWord(low, "bhajan") || hasWord(low, "kirtan") || hasWord(low, "dhun") || hasWord(low, "aarti");
  if (manner && !std::strcmp(manner, "bhajan")) piece.bhajan = true;
  if (manner && !std::strcmp(manner, "khayal")) piece.bhajan = false;
  piece.name = raga >= 0 ? kRagas[raga].name : "";
  std::string line = "the singer's raga: ";
  if (raga < 0) {
    line += "none known (" + why + "): the tuning as it was; the gestures by the part's own notes";
    return line;
  }
  line += std::string(kRagas[raga].name) + " (" + ragaWhy + ")";
  if (sa < 0) return line + ", Sa not found: the tuning as it was";
  line += std::string(", Sa on ") + kNoteNames[sa] + " (" + saWhy + ")";
  if (knob("PJ_SINGER_RAGA_TUNING", 1) <= 0) return line + "; equal temperament (PJ_SINGER_RAGA_TUNING=0)";
  if (tuning->on) return line + "; the tuning is the maqam's already";
  tuning->on = true;
  line += "; its notes against equal temperament:";
  static const char* kDegree[12] = {"Sa", "re", "Re", "ga", "Ga", "Ma", "Ma#", "Pa", "dha", "Dha", "ni", "Ni"};
  for (int d = 0; d < 12; ++d) {
    tuning->cents[(sa + d) % 12] = kRagas[raga].cents[d] - 100.0 * d;
    if (kRagas[raga].mask & (1u << d)) {
      char b[48];
      std::snprintf(b, sizeof b, " %s %+.0f", kDegree[d], kRagas[raga].cents[d] - 100.0 * d);
      line += b;
    }
  }
  piece.tuned = true;
  return line + " cents";
}

// --- The gestures.
struct HindPlan::Gesture {
  enum In { kPlain, kMeend, kKan, kGamak } in = kPlain;
  enum Hold { kStraight, kAndolan, kShake, kKhatka, kMurki } hold = kStraight;
  double base = 0;        // the note's pitch, cents (100 x key + its tuning)
  double on = 0, off = 0; // the note's time in the song, s
  double held = 0;        // the pitch the voice is asked to hold through the note's run of joined notes (the run's first note's)
  bool joined = false;    // to the note before: no rest, one phrase
  bool sam = false;
  // the meend into the note: begun mBefore s before its beginning, complete mAfter s after it; shape > 1: it lingers
  // and runs in, < 1: it lets go early; via: a pitch touched on the way (cents), at viaAt of the glide for viaDwell of it
  double mBefore = 0, mAfter = 0, mShape = 1, via = 0, viaAt = 0.5, viaDwell = 0;
  bool hasVia = false;
  double kanCents = 0, kanS = 0;        // the touch: this far from the note, for this long
  double gamCents = 0, gamShare = 0.5;  // thrown up from this far under, over this share of the note
  double oscCents = 0, oscHz = 0, oscFrom = 0, oscDelay = 0;  // andolan, shake: extent (signed), rate, the opening touch (cents), when it begins
  int oscCycles = 0;
  std::vector<float> steps;             // khatka (at the beginning), murki (at the end): the pitches, cents from the note
  double stepS = 0.065;
};

namespace {

double smooth(double x) { x = std::clamp(x, 0.0, 1.0); return x * x * (3 - 2 * x); }

// The meend's path: 0 at its beginning, 1 at its end.
double meendPath(const HindPlan::Gesture& g, double from, double to, double x) {
  x = std::clamp(x, 0.0, 1.0);
  auto leg = [&](double y) { return 0.5 - 0.5 * std::cos(M_PI * std::pow(std::clamp(y, 0.0, 1.0), g.mShape)); };
  if (!g.hasVia || std::fabs(to - from) < 1) return leg(x);
  const double fv = std::clamp((g.via - from) / (to - from), 0.05, 0.95);
  const double a = g.viaAt - 0.5 * g.viaDwell, b = g.viaAt + 0.5 * g.viaDwell;
  if (x < a) return fv * (0.5 - 0.5 * std::cos(M_PI * x / a));
  if (x < b) return fv;
  return fv + (1 - fv) * leg((x - b) / (1 - b));
}

// A cents offset as Synth::Expr::cents takes it: the voice multiplies its pitch by 1 + ln2/1200 x cents, a straight
// line where the pitch wants a power of two (60 cents short over a fourth): asked for the more it takes.
float asked(double cents) { return float((std::exp2(cents / 1200.0) - 1) / 5.7762265e-4); }

}  // namespace

bool HindPlan::sam(int note) const { return note >= 0 && size_t(note) < g_.size() && g_[size_t(note)].sam; }

namespace {

// What a note's own gesture adds to its pitch, u s into its sung vowel of len s (cents).
double ornament(const HindPlan::Gesture& g, double u, double len) {
  using G = HindPlan::Gesture;
  double want = 0;
  if (g.in == G::kKan && u < g.kanS) {
    const double hold = 0.5 * g.kanS;
    want += g.kanCents * (1 - smooth((u - hold) / std::max(1e-3, g.kanS - hold)));
  }
  if (g.in == G::kGamak) {
    const double rise = std::max(0.03, g.gamShare * len);
    if (u < rise) want += -g.gamCents * (0.5 + 0.5 * std::cos(M_PI * std::max(0.0, u) / rise));
  }
  if (g.hold == G::kAndolan || g.hold == G::kShake) {
    const double t = u - g.oscDelay, total = g.oscCycles / std::max(0.1, g.oscHz);
    // (the opening touch from the note above or below, let down into the note as the swing begins)
    if (g.oscFrom != 0 && u < g.oscDelay) want += g.oscFrom * (1 - smooth((u - 0.3 * g.oscDelay) / std::max(1e-3, 0.7 * g.oscDelay)));
    if (t > 0 && t < total) {
      const int k = int(t * g.oscHz);
      // (the first swing and the last smaller than those between)
      const double amp = g.hold == G::kShake ? 1.0 : k == 0 ? 0.75 : k == g.oscCycles - 1 && g.oscCycles > 2 ? 0.85 : 1.0;
      want += g.oscCents * amp * (0.5 - 0.5 * std::cos(2 * M_PI * g.oscHz * t));
    }
  }
  if (!g.steps.empty()) {
    const double total = g.steps.size() * g.stepS;
    const double t = g.hold == G::kMurki ? u - (len - total) : u;
    if (t >= 0 && t < total) {
      const size_t k = std::min(g.steps.size() - 1, size_t(t / g.stepS));
      const double before = k > 0 ? g.steps[k - 1] : g.hold == G::kMurki ? 0.0 : g.steps[0];
      const double fr = t / g.stepS - double(k);
      want += before + (g.steps[k] - before) * smooth(fr / 0.35);
    } else if (g.hold == G::kKhatka && t >= total && t < total + 0.03) {
      want += g.steps.back() * (1 - smooth((t - total) / 0.03));
    }
  }
  return want;
}

}  // namespace

// The voice is asked to hold one pitch through a run of joined notes (carry), and every change of pitch in the
// run is the plan's own: the voice's own way from note to note is a slow slide (measured on the mezzo, joined
// notes of a second on "aa": 0.55 s for a major third, 0.95 s for a fourth, half before the border and half
// after), which under a glide of the plan's would be sung twice.
float HindPlan::carry(int i) const {
  if (i < 0 || size_t(i) >= g_.size()) return 0;
  return float((g_[size_t(i)].held - g_[size_t(i)].base) / 100);
}

namespace {

// The line's pitch at tau (s) in note i (cents), without the note's own ornament: the note, the way into it, the way
// on into the next.
double linePitch(const std::vector<HindPlan::Gesture>& g_, int i, double tau) {
  using Gesture = HindPlan::Gesture;
  const Gesture& g = g_[size_t(i)];
  double pitch = g.base;
  if (g.joined && i > 0 && tau < g.on + g.mAfter) {  // the way in from the note before: a meend, else a quick step
    const Gesture& p = g_[size_t(i) - 1];
    pitch += (p.base - g.base) * (1 - meendPath(g, p.base, g.base, (tau - (g.on - g.mBefore)) / std::max(1e-3, g.mBefore + g.mAfter)));
  }
  if (size_t(i) + 1 < g_.size() && g_[size_t(i) + 1].joined) {
    const Gesture& n = g_[size_t(i) + 1];
    if (tau > n.on - n.mBefore) pitch += (n.base - g.base) * meendPath(n, g.base, n.base, (tau - (n.on - n.mBefore)) / std::max(1e-3, n.mBefore + n.mAfter));
    // (the next note's gesture as it begins, come into over this note's last 40 ms: a touch's pitch, a gamak's dip)
    const double lead = n.in == Gesture::kGamak ? 0.3 * (g.off - g.on) : std::min(0.04, 0.3 * (g.off - g.on));
    if (tau > n.on - lead)
      if (const double first = ornament(n, 0, n.off - n.on); first != 0) pitch += first * smooth((tau - (n.on - lead)) / std::max(1e-3, lead));
  }
  return pitch;
}

}  // namespace

float HindPlan::cents(int i, double u, double len) const {
  if (i < 0 || size_t(i) >= g_.size()) return 0;
  const Gesture& g = g_[size_t(i)];
  // (the voice is behind what is asked by about 80 ms, measured on the glides' ends: the ways between
  // the notes are asked PJ_SINGER_HIND_LAG_MS, 40, early: a glide into a note is then nine tenths done 60 ms before the
  // note begins and complete just after)
  static const double kLag = 1e-3 * knob("PJ_SINGER_HIND_LAG_MS", mannerv::PJ_SINGER_HIND_LAG_MS);
  const double x = len > 0 ? std::clamp(u / len, 0.0, 1.0) : 0.0, tau = g.on + x * (g.off - g.on) + kLag;
  double pitch = linePitch(g_, i, tau);
  pitch += ornament(g, u, len);
  const double d = pitch - g.held;
  return d == 0 ? 0.0f : asked(d);
}

std::shared_ptr<HindPlan> hindustaniPlan(const std::vector<SungNote>& notes, const std::vector<char>& newSyl, const std::vector<int>& phraseFirst,
                                         uint32_t singer, Stream stream) {
  const HindustaniPiece& piece = hindustaniPiece();
  if (!piece.on || notes.empty()) return nullptr;
  std::vector<std::string> texts;
  for (const SungNote& s : notes)
    if (!s.lyric.empty()) texts.push_back(s.lyric);
  const bool devotional = !texts.empty() && hindiDevotional(texts);
  const char* manner = std::getenv("PJ_SINGER_HINDUSTANI");
  if (manner && !std::strcmp(manner, "0")) return nullptr;
  const bool bhajan = manner && !std::strcmp(manner, "khayal") ? false : piece.bhajan || devotional;
  const int n = int(notes.size());
  auto plan = std::make_shared<HindPlan>();
  plan->g_.resize(size_t(n));
  std::vector<HindPlan::Gesture>& g = plan->g_;
  std::vector<char> first(size_t(n), 0);
  for (int f : phraseFirst)
    if (f >= 0 && f < n) first[size_t(f)] = 1;
  // The scale: the raga's over Sa; none known: the notes the part sings.
  unsigned scale = 0;
  int sa = piece.sa;
  const Raga* raga = piece.raga >= 0 ? &kRagas[piece.raga] : nullptr;
  if (raga && sa >= 0) scale = raga->mask;
  else {
    sa = 0;
    raga = nullptr;
    for (const SungNote& s : notes) scale |= 1u << (((s.key % 12) + 12) % 12);
  }
  auto deg = [&](int key) { return ((key - sa) % 12 + 12) % 12; };
  auto pitch = [&](int key) { return 100.0 * key + keyCents(key); };
  auto neighbour = [&](int key, int dir) {  // the scale's next note above (1) or below (-1)
    for (int k = key + dir; std::abs(k - key) <= 4; k += dir)
      if (scale & (1u << deg(k))) return k;
    return key + 2 * dir;
  };
  auto keyAt = [&](int near, int degree, int dir) {  // the key of a degree, the nearest to `near` on side dir (0: either)
    int best = near;
    double bestD = 1e9;
    for (int k = near - 11; k <= near + 11; ++k) {
      if (deg(k) != degree || (dir > 0 && k <= near) || (dir < 0 && k >= near)) continue;
      if (std::abs(k - near) < bestD) bestD = std::abs(k - near), best = k;
    }
    return best;
  };
  // The tempo: a beat's length where the score gives it, else by the notes.
  std::vector<double> lens, beats;
  for (const SungNote& s : notes) {
    lens.push_back(s.off - s.on);
    if (s.beatLen > 0) beats.push_back(s.beatLen);
  }
  std::sort(lens.begin(), lens.end());
  std::sort(beats.begin(), beats.end());
  const double midLen = lens[lens.size() / 2], beat = beats.empty() ? 0.0 : beats[beats.size() / 2];
  const int laya = (beat > 0 ? beat >= 0.85 : midLen >= 0.8) ? 0 : (beat > 0 ? beat <= 0.42 && midLen < 0.3 : midLen <= 0.2) ? 2 : 1;  // vilambit, madhya, drut
  static const double kMeendX = knob("PJ_SINGER_MEEND", 1), kKanX = knob("PJ_SINGER_KAN", 1), kAndolanX = knob("PJ_SINGER_ANDOLAN", 1),
                      kGamakX = knob("PJ_SINGER_GAMAK", 1), kMurkiX = knob("PJ_SINGER_MURKI", 1);
  static const double kKanMs = knob("PJ_SINGER_KAN_MS", mannerv::PJ_SINGER_KAN_MS), kGamakC = knob("PJ_SINGER_GAMAK_C", mannerv::PJ_SINGER_GAMAK_C), kJoinMs = knob("PJ_SINGER_HIND_JOIN_MS", mannerv::PJ_SINGER_HIND_JOIN_MS);
  // (sam: the bar's first beat, where the score's bars are a tala's cycles: six beats or more, as teental's 16,
  // ektal's 12, jhaptal's 10, keherwa's 8, rupak's 7, dadra's 6; an aalap written in bars of four has none)
  bool tala = false;
  for (const SungNote& s : notes) tala |= s.inBar >= 5.0f;
  Rng rng(streamSeed(stream, singer));
  int meends = 0, kans = 0, andolans = 0, gamaks = 0, turns = 0, sams = 0, shakes = 0;
  bool runGamak = false, prevQuick = false;
  int aakaarRuns = 0;
  for (int i = 0; i < n; ++i) {
    HindPlan::Gesture& x = g[size_t(i)];
    const SungNote& s = notes[size_t(i)];
    const double len = s.off - s.on;
    x.base = pitch(s.key);
    x.on = s.on, x.off = s.off;
    x.joined = i > 0 && !first[size_t(i)] && s.on - notes[size_t(i) - 1].off < 0.05;
    x.held = x.joined ? g[size_t(i) - 1].held : x.base;
    if (x.joined) {  // (no glide chosen below: a quick step into the note, most of it before the note's beginning)
      const double step = std::min({1e-3 * kJoinMs, 0.5 * len, 0.5 * (notes[size_t(i) - 1].off - notes[size_t(i) - 1].on)});
      x.mBefore = 0.6 * step, x.mAfter = 0.4 * step, x.mShape = 1;
    }
    const bool nextJoined = i + 1 < n && !first[size_t(i) + 1] && notes[size_t(i) + 1].on - s.off < 0.05;
    x.sam = tala && s.beat >= 0.99f;
    sams += x.sam;
    if (x.sam && x.joined) x.mBefore += x.mAfter, x.mAfter = 0;  // (on the cycle's first beat the pitch is there at the beat)
    // (four draws a note, whatever is chosen: a changed rule leaves the other notes' draws where they were)
    const double r0 = rng.unit(), r1 = rng.unit(), r2 = rng.unit(), r3 = rng.unit();
    const SungNote* p = x.joined ? &notes[size_t(i) - 1] : nullptr;
    const double plen = p ? p->off - p->on : 0;
    const int d = deg(s.key);
    // The taan: a run of quick notes, each thrown up from below (a run alike throughout: drawn at its first note).
    const bool quick = len <= 0.24 && ((p && plen <= 0.3) || (nextJoined && notes[size_t(i) + 1].off - notes[size_t(i) + 1].on <= 0.3));
    // (a sargam or bol taan, every note its own syllable: the consonants strike the notes, a gamak seldom; an
    // aakaar taan, the notes on one vowel: most often)
    const bool spoken = size_t(i) + 1 < newSyl.size() && newSyl[size_t(i)] && newSyl[size_t(i) + 1];
    // (in drut the aakaar taans take turns: a gamak taan, then a plain one, the first a gamak taan)
    if (quick && !(x.joined && prevQuick))
      runGamak = !bhajan && kGamakX > 0 && (spoken ? r2 < kGamakX * 0.15 : laya == 2 ? aakaarRuns++ % 2 == 0 : r0 < kGamakX * 0.6);
    prevQuick = quick;
    if (quick && runGamak && !bhajan && !x.sam) {
      x.in = HindPlan::Gesture::kGamak;
      // (from below: under the note, and under the note before it when that one is the lower: an upward run dips
      // before each rise, a downward one falls through the note and comes back up to it)
      const double below = x.joined ? std::max(0.0, x.base - g[size_t(i) - 1].base) : 0.0;
      x.gamCents = std::min(below, 400.0) + kGamakC * (0.9 + 0.2 * r1);
      x.gamShare = 0.42;
      ++gamaks;
      continue;
    }
    if (quick) continue;  // (a plain run: the notes as they are)
    // The meend into the note.
    if (p && s.key != p->key && (len >= 0.45 || plen >= 0.45) && plen >= 0.3) {
      const int semis = std::abs(s.key - p->key);
      const bool down = s.key < p->key;
      const Raga::Meend* own = nullptr;
      if (raga)
        for (const Raga::Meend& m : raga->meend)
          if (m.from == deg(p->key) && m.to == d) own = &m;
      double chance = bhajan ? 0.25 : laya == 0 ? 0.7 : laya == 1 ? 0.45 : 0.2;
      chance += down ? 0.15 : -0.15;
      if (semis > 7) chance *= 0.5;
      if (bhajan && semis > 4) chance = 0;
      if (own) chance = 1;
      if (r0 < kMeendX * chance) {
        x.in = HindPlan::Gesture::kMeend;
        // (down: it lets go early and sinks; up: it lingers by the lower note and runs in)
        double span = (0.22 + 0.05 * semis) * (laya == 0 ? 1.5 : laya == 1 ? 1.0 : 0.7) * (bhajan ? 0.6 : 1.0) * (0.85 + 0.3 * r1);
        span = std::min(span, 0.45 * plen);
        x.mAfter = x.sam ? 0.0 : std::min(0.06, 0.2 * len);
        x.mBefore = std::max(0.08, span - x.mAfter);
        x.mShape = down ? 0.85 : 1.6;
        const int via = own ? own->via : kNone;
        if (via != kNone || (semis >= 5 && !bhajan && r2 < 0.6)) {
          // (the note touched on the way: the raga's own, else the scale's note nearest the middle)
          int vk;
          if (via != kNone) vk = keyAt(s.key, via, down ? 1 : -1);
          else {
            vk = (s.key + p->key) / 2;
            if (!(scale & (1u << deg(vk)))) vk = neighbour(vk, down ? -1 : 1);
          }
          if ((vk - s.key) * (vk - p->key) < 0) {
            x.hasVia = true;
            x.via = pitch(vk);
            x.viaAt = 0.5;
            x.viaDwell = 0.22;
          }
        }
        ++meends;
      }
    }
    // The kan: a touch before the note (not into the cycle's first beat, not after a glide).
    if (x.in == HindPlan::Gesture::kPlain && !x.sam && len >= 0.3) {
      int from = kNone;
      if (raga)
        for (const Raga::Kan& k : raga->kan)
          if (k.deg == d) from = k.from;
      double chance = bhajan ? 0.15 : !p ? 0.35 : s.key == p->key ? 0.6 : 0.3;
      if (from != kNone) chance = bhajan ? 0.3 : 0.7;
      // (the raga's swung notes take their touch as the swing's opening: below)
      bool swung = false;
      if (raga)
        for (const Raga::Andolan& a : raga->andolan) swung |= a.deg == d && len >= 0.9;
      if (!swung && r0 < kKanX * chance) {
        int fk;
        if (from != kNone) fk = keyAt(s.key, from, from == (d + 11) % 12 || from == (d + 10) % 12 ? -1 : 0);
        // (no rule of the raga's: from the other side than the melody came from; a note begun anew from below)
        else fk = neighbour(s.key, !p ? -1 : s.key > p->key ? 1 : s.key < p->key ? -1 : (r1 < 0.6 ? 1 : -1));
        if (std::abs(fk - s.key) <= 4 && fk != s.key) {
          x.in = HindPlan::Gesture::kKan;
          x.kanCents = pitch(fk) - x.base;
          x.kanS = 1e-3 * kKanMs * (0.85 + 0.3 * r2);
          ++kans;
        }
      }
    }
    // On the note: the raga's andolan; else now and then a shake, a khatka at its beginning, a murki at its end.
    const Raga::Andolan* swing = nullptr;
    if (raga)
      for (const Raga::Andolan& a : raga->andolan)
        if (a.deg == d) swing = &a;
    if (swing && len >= 0.9 && kAndolanX > 0 && r3 < 0.95) {
      x.hold = HindPlan::Gesture::kAndolan;
      x.oscHz = swing->hz * (0.93 + 0.14 * r1);
      x.oscCents = kAndolanX * swing->extent * (0.9 + 0.2 * r2);
      // (begun from the note above, when no glide brings the voice in: a slow touch, a fifth of a second)
      if (x.in != HindPlan::Gesture::kMeend && swing->from != 0 && !x.sam) {
        const int fk = neighbour(s.key, swing->from);
        x.oscFrom = pitch(fk) - x.base;
        x.in = HindPlan::Gesture::kPlain;
      }
      x.oscDelay = x.oscFrom != 0 ? 0.22 : std::max(0.15, x.mAfter + 0.1);
      x.oscCycles = std::max(1, int(std::lround((len - x.oscDelay - 0.2) * x.oscHz)));
      // (the swings fill the note: the rate eased so that the last ends a fifth of a second before the note does)
      x.oscHz = std::clamp(x.oscCycles / std::max(0.3, len - x.oscDelay - 0.2), 0.75 * swing->hz, 1.3 * swing->hz);
      if (x.oscCycles / x.oscHz > len - x.oscDelay - 0.05) x.oscCycles = std::max(1, x.oscCycles - 1);
      ++andolans;
    } else if (!bhajan && !x.sam && x.in != HindPlan::Gesture::kMeend && len >= 0.5 && len <= 1.1 && laya != 0 && x.joined && r3 < kGamakX * 0.1) {
      x.hold = HindPlan::Gesture::kShake;
      x.oscHz = 5.5 + r1;
      x.oscCents = -std::clamp(x.base - pitch(neighbour(s.key, -1)), 90.0, 210.0);
      x.oscDelay = 0.06;
      x.oscCycles = std::max(2, int((len - 0.16) * x.oscHz));
      ++shakes;
    } else if (!x.sam && x.in == HindPlan::Gesture::kPlain && len >= 0.32 && len <= 0.9 && laya != 0 && r3 < kMurkiX * (bhajan ? 0.06 : 0.16)) {
      const double up = pitch(neighbour(s.key, 1)) - x.base, dn = pitch(neighbour(s.key, -1)) - x.base;
      if (r1 < 0.5 || !nextJoined) {  // khatka: the note above, the note, the note below, the note: at the beginning
        x.hold = HindPlan::Gesture::kKhatka;
        x.steps = {float(up), 0.0f, float(dn)};
      } else {  // murki: at the end, turning toward the next note
        x.hold = HindPlan::Gesture::kMurki;
        const bool nextDown = notes[size_t(i) + 1].key < s.key;
        x.steps = nextDown ? std::vector<float>{float(up), 0.0f, float(dn), 0.0f} : std::vector<float>{float(dn), 0.0f, float(up), 0.0f};
      }
      x.stepS = 0.055 + 0.02 * r2;
      if (x.steps.size() * x.stepS > 0.6 * len) x.steps.clear(), x.hold = HindPlan::Gesture::kStraight;
      else ++turns;
    }
  }
  if (std::getenv("PJ_SINGER_HIND_LOG"))
    for (int i = 0; i < n; ++i) {
      const HindPlan::Gesture& x = g[size_t(i)];
      std::fprintf(stderr, "singer note: %d at %.3f s key %d to %.3f s\n", i, notes[size_t(i)].on, notes[size_t(i)].key, notes[size_t(i)].off);
      static const char* kIn[] = {"", "meend", "kan", "gamak"};
      static const char* kHold[] = {"", "andolan", "shake", "khatka", "murki"};
      if (x.in == HindPlan::Gesture::kPlain && x.hold == HindPlan::Gesture::kStraight && !x.sam) continue;
      std::fprintf(stderr, "singer gesture: note %d at %.3f s key %d (%.0f c)%s %s", i, notes[size_t(i)].on, notes[size_t(i)].key, x.base - 100.0 * notes[size_t(i)].key,
                   x.sam ? " sam" : "", kIn[x.in]);
      if (x.in == HindPlan::Gesture::kMeend) std::fprintf(stderr, " from %.0f c, %.0f ms before to %.0f ms after%s", g[size_t(i) - 1].base - x.base, 1e3 * x.mBefore, 1e3 * x.mAfter, x.hasVia ? ", touching a note on the way" : "");
      if (x.in == HindPlan::Gesture::kKan) std::fprintf(stderr, " from %+.0f c, %.0f ms", x.kanCents, 1e3 * x.kanS);
      if (x.in == HindPlan::Gesture::kGamak) std::fprintf(stderr, " from %.0f c under", x.gamCents);
      if (x.hold != HindPlan::Gesture::kStraight) std::fprintf(stderr, " %s", kHold[x.hold]);
      if (x.hold == HindPlan::Gesture::kAndolan || x.hold == HindPlan::Gesture::kShake)
        std::fprintf(stderr, " %+.0f c at %.2f Hz, %d swings from %.2f s%s", x.oscCents, x.oscHz, x.oscCycles, x.oscDelay, x.oscFrom != 0 ? ", begun from the note beside" : "");
      std::fprintf(stderr, "\n");
    }
  char b[320];
  std::snprintf(b, sizeof b, "%s, %s: %d meend, %d kan, %d andolan, %d gamak notes, %d shaken, %d khatka or murki; %d notes on sam; no vibrato", bhajan ? "a bhajan's plain manner" : "khayal",
                laya == 0 ? "vilambit" : laya == 1 ? "madhya" : "drut", meends, kans, andolans, gamaks, shakes, turns, sams);
  plan->summary_ = b;
  return plan;
}

std::vector<SitarStroke> sitarStrokes(const std::vector<SungNote>& line, int lowest, double reach, uint32_t player) {
  using G = HindPlan::Gesture;
  std::vector<SitarStroke> out;
  const std::shared_ptr<HindPlan> plan = hindustaniPlan(line, {}, {}, player, Stream::kSitarRaga);
  if (!plan) return out;
  static const double kCarry = knob("PJ_SITAR_CARRY", 0.8);
  std::vector<G>& g = plan->g_;
  const int n = int(g.size());
  const HindustaniPiece& piece = hindustaniPiece();
  const unsigned mask = piece.sa >= 0 ? ragaMask(piece.raga) : 0u;
  auto pitch = [](int key) { return 100.0 * key + keyCents(key); };
  // (the frets stand on the raga's notes; none known: on every semitone)
  auto fretUnder = [&](double cents) {
    for (int k = int(cents / 100) + 1; k >= lowest; --k)
      if ((!mask || (mask >> (((k - piece.sa) % 12 + 12) % 12) & 1)) && pitch(k) <= cents + 0.5) return k;
    return -1;
  };
  auto plain = [&](int i) {
    G& x = g[size_t(i)];
    x.in = G::kPlain, x.hold = G::kStraight, x.joined = false;
    x.steps.clear();
  };
  auto stroke = [&](auto&& self, int f, int l) -> void {
    SitarStroke s;
    s.first = f, s.last = l, s.fret = line[size_t(f)].key;
    const G a = g[size_t(f)];
    const bool anew = f > 0 && a.in == G::kMeend;  // (struck on the old pitch, pulled into the note)
    const double alen = a.off - a.on, span = std::min(a.mBefore + a.mAfter, 0.45 * alen);
    double lo = 1e9, hi = -1e9;
    int i = f;
    for (double t = a.on; t < g[size_t(l)].off; t += 0.008) {
      while (i < l && t >= g[size_t(i) + 1].on) ++i;
      const G& x = g[size_t(i)];
      double c = linePitch(g, i, t) + ornament(x, t - x.on, x.off - x.on);
      if (anew && i == f) {
        const double from = g[size_t(f) - 1].base;
        c += (from - a.base) * (1 - meendPath(a, from, a.base, (t - a.on - 0.04) / span));
      }
      lo = std::min(lo, c), hi = std::max(hi, c);
      s.pull.push_back({t, c});
    }
    if (s.pull.empty() || hi - lo < 0.5) {  // a straight note
      s.pull.clear();
      out.push_back(s);
      return;
    }
    const int fret = fretUnder(lo);
    if (fret < 0 || hi - pitch(fret) > reach) {  // (below the strings, or too far to pull: plain strokes)
      for (int k = f; k <= l; ++k) plain(k);
      for (int k = f; k <= l; ++k) self(self, k, k);
      return;
    }
    s.fret = fret;
    std::vector<std::pair<double, double>> p;
    for (const auto& [t, c] : s.pull) {
      const double over = std::max(0.0, c - pitch(fret));
      if (p.empty() || std::fabs(over - p.back().second) > 0.2) p.push_back({t, over});
    }
    s.pull = std::move(p);
    out.push_back(s);
  };
  // (which notes are struck: all but a meend's that the string still sounds for, within a pull's reach, no accent)
  // (in a jhala every note is struck, and straight: the right hand's passage)
  std::vector<char> jhala(size_t(n), 0);
  JhalaEar ear;
  if (n > 0) ear.level = line[0].vel;
  for (int i = 1; i < n; ++i)
    if (ear.stroke(line[size_t(i)].on - line[size_t(i) - 1].on, line[size_t(i)].vel))
      for (int k = i - ear.run; k <= i; ++k) jhala[size_t(k)] = 1;
  double struck = -1e9, lo = 0, hi = 0;
  for (int i = 0; i < n; ++i) {
    G& x = g[size_t(i)];
    if (jhala[size_t(i)]) plain(i);
    if (x.in == G::kGamak) x.in = G::kPlain;
    const bool goesOn = i > 0 && x.joined && x.in == G::kMeend && x.on - x.mBefore - struck <= kCarry && x.off - struck <= kCarry + 1.4 &&
                        line[size_t(i)].vel <= line[size_t(i) - 1].vel + 12 && std::max(hi, x.base) - std::min(lo, x.base) <= reach;
    if (goesOn) {
      lo = std::min(lo, x.base), hi = std::max(hi, x.base);
      continue;
    }
    x.joined = false;
    struck = x.on, lo = hi = x.base;
  }
  for (int f = 0; f < n;) {
    int l = f;
    while (l + 1 < n && g[size_t(l) + 1].joined) ++l;
    stroke(stroke, f, l);
    f = l + 1;
  }
  return out;
}

}  // namespace pajupilli
