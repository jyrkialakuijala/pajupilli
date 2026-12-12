// Flamenco cante and Portuguese fado for the lead singer: src/sing_iberia.h.
#include "sing_iberia.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>

#include "band.h"
#include "jazzsinger.h"
#include "knob.h"
#include "lyrics.h"
#include "lyrics_iberian.h"
#include "rng.h"
#include "singernumbers_data.h"

namespace pajupilli {
namespace {

// --- The knobs.
// Cante.
double kOrnMs() { static const double v = knob("PJ_CANTE_ORN_MS", mannerv::PJ_CANTE_ORN_MS); return v; }          // a melisma's note, ms
double kSpin() { static const double v = knob("PJ_CANTE_SPIN", mannerv::PJ_CANTE_SPIN); return v; }             // how many of the long stressed syllables are spun
double kRun() { static const double v = knob("PJ_CANTE_RUN", 1); return v; }                 // the terraced runs (0: none)
double kQuejio() { static const double v = knob("PJ_CANTE_QUEJIO", 1); return v; }           // the quejío (0: the "ay" as written)
double kSecondC() { static const double v = knob("PJ_CANTE_SECOND_C", mannerv::PJ_CANTE_SECOND_C); return v; }       // the second degree on the way down, cents high
double kUnstableC() { static const double v = knob("PJ_CANTE_UNSTABLE_C", mannerv::PJ_CANTE_UNSTABLE_C); return v; }   // ... and how far it sinks through the note
double kThirdC() { static const double v = knob("PJ_CANTE_THIRD_C", mannerv::PJ_CANTE_THIRD_C); return v; }         // the minor third on the way down, cents high
double kThirdMajC() { static const double v = knob("PJ_CANTE_THIRD_MAJ_C", mannerv::PJ_CANTE_THIRD_MAJ_C); return v; } // the major third on the way down, cents
double kWobbleC() { static const double v = knob("PJ_CANTE_WOBBLE_C", mannerv::PJ_CANTE_WOBBLE_C); return v; }       // the wobble at a held note's end, cents either way
double kWobbleHz() { static const double v = knob("PJ_CANTE_WOBBLE_HZ", mannerv::PJ_CANTE_WOBBLE_HZ); return v; }
double kCanteAdduct() { static const double v = knob("PJ_CANTE_ADDUCT", mannerv::PJ_CANTE_ADDUCT); return v; }   // x the folds' opening (under 1: pressed)
double kCantePressDb() { static const double v = knob("PJ_CANTE_PRESS_DB", mannerv::PJ_CANTE_PRESS_DB); return v; }   // the breath over the school's
double kPulseDb() { static const double v = knob("PJ_CANTE_PULSE_DB", mannerv::PJ_CANTE_PULSE_DB); return v; }        // the breath's dip between a melisma's notes
double kFloatMs() { static const double v = knob("PJ_CANTE_FLOAT_MS", mannerv::PJ_CANTE_FLOAT_MS); return v; }       // the voice's floating over the compás, at most
double kLibre() { static const double v = knob("PJ_CANTE_LIBRE", mannerv::PJ_CANTE_LIBRE); return v; }           // free rhythm: long notes longer, short shorter (0: as written)
double kCanteLarynx() { static const double v = knob("PJ_CANTE_LARYNX", mannerv::PJ_CANTE_LARYNX); return v; }   // cm (shorter tract: speech height)
// Fado.
double kEstilar() { static const double v = knob("PJ_FADO_ESTILAR", mannerv::PJ_FADO_ESTILAR); return v; }        // the stressed syllable's stretch, of its length
double kEstilarMs() { static const double v = knob("PJ_FADO_ESTILAR_MS", mannerv::PJ_FADO_ESTILAR_MS); return v; }   // ... at most
double kVolta() { static const double v = knob("PJ_FADO_VOLTA", mannerv::PJ_FADO_VOLTA); return v; }            // how many of the stressed syllables take a voltinha
double kVoltaMs() { static const double v = knob("PJ_FADO_VOLTA_MS", mannerv::PJ_FADO_VOLTA_MS); return v; }        // a voltinha's note, ms
double kFadoLongS() { static const double v = knob("PJ_FADO_LONG_S", mannerv::PJ_FADO_LONG_S); return v; }       // a long note from here
double kFadoVib() { static const double v = knob("PJ_FADO_VIB", mannerv::PJ_FADO_VIB); return v; }            // its vibrato, x the singer's own depth
double kFadoVibHz() { static const double v = knob("PJ_FADO_VIB_HZ", mannerv::PJ_FADO_VIB_HZ); return v; }
double kFadoVibAt() { static const double v = knob("PJ_FADO_VIB_AT", mannerv::PJ_FADO_VIB_AT); return v; }       // ... beginning this far into the note
double kFadoSwell() { static const double v = knob("PJ_FADO_SWELL", mannerv::PJ_FADO_SWELL); return v; }       // the long note's swell (of the drama's range)
double kScoopC() { static const double v = knob("PJ_FADO_SCOOP_C", mannerv::PJ_FADO_SCOOP_C); return v; }         // the slide from below, cents
double kScoopMs() { static const double v = knob("PJ_FADO_SCOOP_MS", mannerv::PJ_FADO_SCOOP_MS); return v; }
double kScoopShare() { static const double v = knob("PJ_FADO_SCOOP", mannerv::PJ_FADO_SCOOP); return v; }       // how many of the stressed syllables
double kWhisper() { static const double v = knob("PJ_FADO_WHISPER", mannerv::PJ_FADO_WHISPER); return v; }       // a phrase's first level (0 pp .. 1 ff)
double kWhisperDb() { static const double v = knob("PJ_FADO_WHISPER_DB", mannerv::PJ_FADO_WHISPER_DB); return v; }   // ... its breath under the level's own, dB, and the folds apart
double kPeak() { static const double v = knob("PJ_FADO_PEAK", mannerv::PJ_FADO_PEAK); return v; }             // ... and its peak's
double kRitMs() { static const double v = knob("PJ_FADO_RIT_MS", mannerv::PJ_FADO_RIT_MS); return v; }           // the last phrase's last note, late by
double kFermata() { static const double v = knob("PJ_FADO_FERMATA", mannerv::PJ_FADO_FERMATA); return v; }       // ... and longer by, of its length
bool kLog() { static const bool v = knob("PJ_SINGER_IBERIA_LOG", 0) > 0; return v; }

// Lower case, the Latin-1 capitals with their accents too.
std::string lower(const std::string& s) {
  std::string o = s;
  for (size_t i = 0; i < o.size(); ++i) {
    const unsigned char c = static_cast<unsigned char>(o[i]);
    if (c < 0x80) o[i] = char(std::tolower(c));
    else if (c == 0xc3 && i + 1 < o.size()) {
      const unsigned char d = static_cast<unsigned char>(o[i + 1]);
      if (d >= 0x80 && d <= 0x9e && d != 0x97) o[i + 1] = char(d + 0x20);
      ++i;
    }
  }
  return o;
}

// `word` in `hay` as a word of its own (or a word's beginning when `prefix`).
bool hasWord(const std::string& hay, const std::string& word, bool prefix) {
  auto letter = [](unsigned char c) { return std::isalpha(c) || c >= 0x80; };
  for (size_t at = hay.find(word); at != std::string::npos; at = hay.find(word, at + 1)) {
    const bool before = at == 0 || !letter(static_cast<unsigned char>(hay[at - 1]));
    const size_t end = at + word.size();
    const bool after = prefix || end >= hay.size() || !letter(static_cast<unsigned char>(hay[end]));
    if (before && after) return true;
  }
  return false;
}

struct Palo { const char* name; bool libre; const char* forms[4]; };
const Palo kPalos[] = {
    {"soleá", false, {"soleá", "solea", "soleares", nullptr}},
    {"seguiriya", false, {"seguiriya", "siguiriya", "seguiriyas", "siguiriyas"}},
    {"bulerías", false, {"bulería", "buleria", nullptr, nullptr}},
    {"alegrías", false, {"alegrías", "alegrias", nullptr, nullptr}},
    {"tientos", false, {"tientos", nullptr, nullptr, nullptr}},
    {"tangos", false, {"tangos", "tanguillo", nullptr, nullptr}},
    {"fandango", true, {"fandango", nullptr, nullptr, nullptr}},
    {"malagueña", true, {"malagueña", "malaguena", nullptr, nullptr}},
    {"saeta", true, {"saeta", nullptr, nullptr, nullptr}},
    {"granaína", true, {"granaína", "granaina", nullptr, nullptr}},
    {"taranta", true, {"taranta", "taranto", nullptr, nullptr}},
    {"toná", true, {"toná", "martinete", "debla", nullptr}},
    {"cante", false, {"cante", "flamenco", "flamenca", "jondo"}},
};

double pressOf(double db) { return std::exp(2.302585092994046 * db / 20 / 1.5); }  // (the voice's amplitude goes about as pressure^1.5)

bool letters(const std::string& s) { return lyricHasLetters(s); }

// The lyric's letters in lower case, nothing else ("¡Ay!" -> "ay").
std::string bare(const std::string& s) {
  std::string o;
  for (char ch : lower(s)) {
    const unsigned char c = static_cast<unsigned char>(ch);
    if (std::isalpha(c) || c >= 0x80) o += ch;
  }
  // (the punctuation's own bytes: ¡ ¿ are c2 a1, c2 bf)
  std::string p;
  for (size_t i = 0; i < o.size(); ++i) {
    if (static_cast<unsigned char>(o[i]) == 0xc2 && i + 1 < o.size()) { ++i; continue; }
    p += o[i];
  }
  return p;
}

bool isAy(const std::string& lyric) {
  const std::string b = bare(lyric);
  if (b.size() < 2 || b.size() > 5 || b[0] != 'a') return false;
  for (size_t i = 1; i < b.size(); ++i)
    if (b[i] != 'y' && b[i] != 'a' && b[i] != 'i') return false;
  return b.back() == 'y' || b.back() == 'i';
}

// The steps of a scale (pitch classes) from a key.
struct Scale {
  bool in[12] = {};
  int up(int key, int steps = 1) const {
    for (; steps > 0; --steps) {
      int k = key + 1;
      if (!in[((k % 12) + 12) % 12]) ++k;  // (a half step or a whole step; no wider: a harmonic minor's gap is filled)
      key = k;
    }
    return key;
  }
  int down(int key, int steps = 1) const {
    for (; steps > 0; --steps) {
      int k = key - 1;
      if (!in[((k % 12) + 12) % 12]) --k;
      key = k;
    }
    return key;
  }
  int move(int key, int steps) const { return steps >= 0 ? up(key, steps) : down(key, -steps); }
};

struct Reading {
  std::vector<SungNote> out;
  std::vector<IberiaPlan::Note> info;
  void put(const SungNote& n, const IberiaPlan::Note& i) {
    out.push_back(n);
    info.push_back(i);
  }
};

// A written note's piece from a to b (s), on `key`; the first piece keeps the lyric.
SungNote piece(const SungNote& n, double a, double b, int key, bool first, bool last) {
  SungNote p = n;
  p.on = a, p.off = b, p.key = key;
  if (!first) p.lyric.clear(), p.accent = 0, p.beat = 0.2f;
  if (!last) p.phraseEnd = false;
  return p;
}

}  // namespace

bool iberiaCanteAbout(const std::string& about, std::string* palo) {
  std::string low = lower(about);
  if (const char* e = std::getenv("PJ_CANTE_PALO")) low = lower(e);
  for (const Palo& p : kPalos)
    for (const char* f : p.forms)
      if (f && hasWord(low, f, std::strcmp(p.name, "cante") != 0)) {
        if (palo) *palo = p.name;
        return true;
      }
  return false;
}

std::shared_ptr<const IberiaPlan> iberiaRead(std::vector<SungNote>* notes, const std::vector<HeardNote>& heard, uint32_t singer) {
  std::vector<SungNote>& nt = *notes;
  const int n = int(nt.size());
  std::vector<std::string> texts;
  std::vector<int> at;
  for (int i = 0; i < n; ++i)
    if (letters(nt[i].lyric)) { texts.push_back(nt[i].lyric); at.push_back(i); }
  if (texts.empty()) return nullptr;
  const char* ask = std::getenv("PJ_SINGER_IBERIA");
  const std::string asked = ask ? lower(ask) : "";
  if (asked == "0" || asked == "none" || asked == "off") return nullptr;
  LyricLang lang = guessLyricLanguage(texts);
  if (const char* e = std::getenv("PJ_SINGER_LANG")) {
    const std::string l = e;
    if (!lyricIberianByCode(l, texts, &lang) && (l == "en" || l == "it" || l == "la" || l == "fr" || l == "de")) lang = LyricLang::kGerman;
  }
  const bool es = lang == LyricLang::kSpanish || lang == LyricLang::kSpanishSpain;
  const bool pt = lang == LyricLang::kPortuguese || lang == LyricLang::kPortuguesePortugal;
  const std::string about = lyricScoreAbout();
  // The mode: the tonic the bass of the others' last chord (else the part's last note); the Andalusian mode when
  // the half step over it sounds more than the whole step; minor when its minor third sounds more than its major.
  double pcw[12] = {};
  for (const SungNote& s : nt) pcw[((s.key % 12) + 12) % 12] += s.off - s.on;
  double sungW[12];
  std::copy(pcw, pcw + 12, sungW);
  for (const HeardNote& h : heard) pcw[((h.pitch % 12) + 12) % 12] += 0.5 * std::min(2.0, h.off - h.on);
  int tonic = ((nt.back().key % 12) + 12) % 12;
  {
    double lastOn = -1;
    for (const HeardNote& h : heard) lastOn = std::max(lastOn, h.on);
    int low = 999;
    for (const HeardNote& h : heard)
      if (h.on > lastOn - 0.08) low = std::min(low, h.pitch);
    if (low < 999) tonic = ((low % 12) + 12) % 12;
  }
  auto w = [&](int d) { return pcw[(tonic + d) % 12]; };
  const bool phrygian = w(1) > w(2) && sungW[(tonic + 1) % 12] > 0;
  const bool minor = w(3) > w(4);
  auto plan = std::make_shared<IberiaPlan>();
  plan->singer = singer;
  plan->tonic = tonic;
  plan->phrygian = phrygian;
  std::string why;
  if (asked == "cante" || asked == "flamenco") plan->manner = IberiaPlan::kCante, why = "PJ_SINGER_IBERIA";
  else if (asked == "fado") plan->manner = IberiaPlan::kFado, why = "PJ_SINGER_IBERIA";
  else if (es && iberiaCanteAbout(about, &plan->palo)) plan->manner = IberiaPlan::kCante, why = "Spanish words, and the score's title or names say \"" + plan->palo + "\"";
  else if (pt && hasWord(lower(about), "fado", true)) plan->manner = IberiaPlan::kFado, why = "Portuguese words, and the score's title or names say \"fado\"";
  else if (lang == LyricLang::kPortuguesePortugal && minor && heard.size() >= 8 &&
           std::all_of(heard.begin(), heard.end(), [](const HeardNote& h) { return h.fam == kBandPluck || h.fam == kBandBass; }))
    plan->manner = IberiaPlan::kFado, why = "Portugal's Portuguese over plucked strings alone, in a minor key";
  if (!plan->manner) return nullptr;
  const bool cante = plan->manner == IberiaPlan::kCante;
  if (cante) {
    if (plan->palo.empty()) iberiaCanteAbout(about, &plan->palo);
    for (const Palo& p : kPalos)
      if (plan->palo == p.name) plan->libre = p.libre;
    if (const char* e = std::getenv("PJ_CANTE_LIBRE_ON")) plan->libre = std::atoi(e) > 0;
  }
  static const char* kPc[] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
  // The scale of the ornaments: the Andalusian mode's descending form (no major third: that is the guitar's), else
  // the pitch classes in use.
  Scale sc;
  if (cante && phrygian) {
    for (int d : {0, 1, 3, 5, 7, 8, 10}) sc.in[(tonic + d) % 12] = true;
  } else {
    double total = 0;
    for (double x : pcw) total += x;
    int count = 0;
    for (int k = 0; k < 12; ++k)
      if (pcw[k] > 0.03 * total) sc.in[k] = true, ++count;
    if (count < 5)
      for (int d : {0, 2, minor ? 3 : 4, 5, 7, minor ? 8 : 9, 11}) sc.in[(tonic + d) % 12] = true;
  }
  // The syllables' stresses (the words' reader's).
  std::vector<char> stressed(size_t(n), 0), sylStart(size_t(n), 0);
  if (es || pt) {
    const std::vector<LyricSyl> ls = lyricSyllables(texts, lang);
    for (size_t k = 0; k < at.size() && k < ls.size(); ++k) stressed[size_t(at[k])] = ls[k].stressed;
  }
  for (int i : at) sylStart[size_t(i)] = 1;
  // The phrases: a gap, the director's end, or the words' stop.
  std::vector<int> phraseOf(size_t(n), 0);
  std::vector<std::pair<int, int>> phrases;  // first, last
  {
    int first = 0;
    for (int i = 0; i < n; ++i) {
      bool stop = i + 1 == n || nt[i + 1].on - nt[i].off > 0.2 || nt[i].phraseEnd;
      if (!stop && cante && sylStart[size_t(i + 1)]) {
        // (the syllable sounding on this note ends a clause)
        int k = i;
        while (k > 0 && !sylStart[size_t(k)]) --k;
        const std::string& t = nt[k].lyric;
        if (!t.empty() && (t.back() == ',' || t.back() == '.' || t.back() == ';' || t.back() == '!' || t.back() == '?') && nt[i].off - nt[i].on > 0.4 && i - first >= 3) stop = true;
      }
      phraseOf[size_t(i)] = int(phrases.size());
      if (stop) phrases.push_back({first, i}), first = i + 1;
    }
  }
  int nQuejio = 0, nSpin = 0, nRun = 0, nVolta = 0, nEstilar = 0, nScoop = 0, nLong = 0, nOrn = 0, nLand = 0;
  double maxMove = 0;
  Reading rd;
  if (cante) {
    // --- The clock.
    Rng clock(streamSeed(Stream::kCanteClock, singer));
    for (const auto& [a, b] : phrases) {
      if (b - a < 2) continue;
      if (plan->libre) {
        // (free rhythm: within a run of joined notes the long ones longer and the short ones shorter, the run's
        // ends where they are written)
        for (int i = a; i < b;) {
          int j = i;
          while (j < b && nt[j + 1].on - nt[j].off < 0.03) ++j;
          if (j - i >= 2 && kLibre() > 0) {
            const double t0 = nt[i].on, t1 = nt[j].off;
            std::vector<double> len;
            double mean = 0, sum = 0;
            for (int k = i; k <= j; ++k) mean += (nt[k].off - nt[k].on) / (j - i + 1);
            for (int k = i; k <= j; ++k) {
              const double l = nt[k].off - nt[k].on;
              len.push_back(l * std::clamp(std::pow(l / mean, kLibre()), 0.75, 1.25) * (1 + 0.08 * clock.sym()));
              sum += len.back();
            }
            double t = t0;
            for (int k = i; k <= j; ++k) {
              maxMove = std::max(maxMove, std::fabs(t - nt[k].on));
              nt[k].on = t;
              t += len[size_t(k - i)] * (t1 - t0) / sum;
              nt[k].off = k == j ? t1 : t;
            }
          }
          i = j + 1;
        }
      } else if (kFloatMs() > 0) {
        // (bound: the phrase floats, late more often than early, less and less towards its last note, which lands)
        const double o = kFloatMs() * 1e-3 * (0.35 + 0.65 * clock.unit()) * (clock.unit() < 0.75 ? 1 : -0.6);
        const double span = std::max(0.1, nt[b].on - nt[a].on);
        for (int k = a; k < b; ++k) {
          const double room = 0.4 * (nt[k].off - nt[k].on);
          double sh = std::clamp(o * (1 - (nt[k].on - nt[a].on) / span), -room, room);
          if (k == a && a > 0) sh = std::max(sh, std::min(0.0, nt[a - 1].off - nt[a].on + 0.02));
          if (k > a && nt[k - 1].off > nt[k].on - 0.03) nt[k - 1].off = nt[k].on + sh;
          nt[k].on += sh;
          maxMove = std::max(maxMove, std::fabs(sh));
        }
        ++nLand;
      }
    }
    // --- The melismas.
    Rng orn(streamSeed(Stream::kCanteMelisma, singer));
    for (int i = 0; i < n; ++i) {
      const SungNote& s = nt[i];
      const double len = s.off - s.on;
      const bool lastOfPhrase = phrases[size_t(phraseOf[size_t(i)])].second == i;
      const bool joinedNext = i + 1 < n && nt[i + 1].on - s.off < 0.05 && !lastOfPhrase;
      const double d = kOrnMs() * 1e-3 * (0.9 + 0.2 * orn.unit());
      IberiaPlan::Note plain;
      plain.orn = !sylStart[size_t(i)] && len < 0.3 && i > 0 && s.on - nt[i - 1].off < 0.05;  // (a written melisma's quick note)
      // (a turn round the note, in the mode's steps, ending on the note; then held)
      static const std::vector<std::vector<int>> kTurns = {{1, 0, -1, 0}, {1, 0, 1, 0, -1, 0}, {1, 2, 1, 0, -1, 0}, {1, 0}, {-1, 0, 1, 0}};
      auto spin = [&](double hold, int most, bool straight) {
        // (the held part, then turns while there is room, a last hold of 0.22 s or more)
        std::vector<int> seq;
        const double room = len - hold - 0.22;
        const int fit = std::min(most, int(room / d));
        while (int(seq.size()) < fit) {
          const std::vector<int>& t = kTurns[size_t(orn.next() % (fit - int(seq.size()) >= 6 ? 3 : fit - int(seq.size()) >= 4 ? 5 : 4))];
          const std::vector<int>& use = int(t.size()) <= fit - int(seq.size()) ? t : kTurns[3];
          if (int(use.size()) > fit - int(seq.size())) break;
          seq.insert(seq.end(), use.begin(), use.end());
        }
        if (seq.empty()) return false;
        IberiaPlan::Note head = plain;
        head.straight = straight;
        head.ornFirst = true;
        SungNote h = piece(s, s.on, s.on + hold, s.key, true, false);
        if (straight) h.cued = true, h.level = std::max(h.level, 0.85f), h.levelEnd = h.level, h.swell = 0, h.vel = std::min(127, h.vel + 10);
        rd.put(h, head);
        double t = s.on + hold;
        for (size_t k = 0; k < seq.size(); ++k) {
          // (a turn's first note a little longer: the terrace)
          const double dk = d * (seq[k] != 0 && (k == 0 || seq[k - 1] == 0) ? 1.15 : 0.92) * (0.94 + 0.12 * orn.unit());
          const bool lastPiece = k + 1 == seq.size();
          const double end = lastPiece ? s.off : t + dk;
          IberiaPlan::Note o;
          o.orn = true;
          if (lastPiece && end - t >= 0.7) o.wobble = float(kWobbleC());
          SungNote p = piece(s, t, end, sc.move(s.key, seq[k]), false, lastPiece);
          if (straight) p.cued = true, p.level = h.level - 0.1f, p.levelEnd = lastPiece ? h.level - 0.3f : p.level, p.swell = 0, p.vel = h.vel;
          rd.put(p, o);
          t = end;
          ++nOrn;
        }
        return true;
      };
      // (the terraced run into a phrase's last note or a long one a third or more below: the mode's steps between,
      // each touched again from the one above while there is time)
      bool done = false;
      if (kRun() > 0 && joinedNext && nt[i + 1].key <= s.key - 3 && len >= 0.45 && (phrases[size_t(phraseOf[size_t(i)])].second == i + 1 || nt[i + 1].off - nt[i + 1].on >= 0.6)) {
        std::vector<int> deg;
        for (int k = sc.down(s.key); k > nt[i + 1].key; k = sc.down(k)) deg.push_back(k);
        if (!deg.empty() && deg.size() <= 6) {
          const double room = std::min(0.62 * len, len - 0.2);
          const bool touch = 3 * d * deg.size() <= room;
          const bool touchLast = !touch && d * (deg.size() + 2) <= room;
          const size_t count = touch ? 3 * deg.size() : deg.size() + (touchLast ? 2 : 0);
          if (d * 0.8 * (count + 0.7) <= room) {
            const double dd = std::min(d, room / (count + 0.7));  // (the last one 1.7 of a note: the next syllable's consonants take their time from it)
            std::vector<int> keys;
            for (size_t k = 0; k < deg.size(); ++k) {
              keys.push_back(deg[k]);
              if (touch || (touchLast && k + 1 == deg.size())) keys.push_back(k ? deg[k - 1] : s.key), keys.push_back(deg[k]);
            }
            const double hold = len - dd * (keys.size() + 0.7);
            IberiaPlan::Note head = plain;
            head.ornFirst = true;
            rd.put(piece(s, s.on, s.on + hold, s.key, true, false), head);
            double t = s.on + hold;
            for (size_t k = 0; k < keys.size(); ++k) {
              IberiaPlan::Note o;
              o.orn = true;
              const double end = k + 1 == keys.size() ? s.off : t + dd;
              rd.put(piece(s, t, end, keys[k], false, k + 1 == keys.size()), o);
              t = end;
              ++nOrn;
            }
            ++nRun;
            done = true;
          }
        }
      }
      if (!done && kQuejio() > 0 && sylStart[size_t(i)] && isAy(s.lyric) && len >= 1.0) {
        done = spin(std::clamp(0.42 * len, 0.5, 1.6), 12, true);
        if (done) ++nQuejio;
      }
      if (!done && sylStart[size_t(i)] && len >= 0.8 && (stressed[size_t(i)] || len >= 1.3) && orn.unit() < kSpin()) {
        done = spin(0.5 * len, len >= 1.6 ? 6 : 4, false);
        if (done) ++nSpin;
      }
      if (!done) {
        if (len >= 0.9) plain.wobble = float(kWobbleC());
        rd.put(s, plain);
      }
    }
    // --- The Andalusian cadence's degrees, on the way down.
    if (phrygian)
      for (size_t i = 0; i < rd.out.size(); ++i) {
        const int deg = (((rd.out[i].key - tonic) % 12) + 12) % 12;
        // (the next note that differs, within 0.3 s)
        size_t k = i + 1;
        while (k < rd.out.size() && rd.out[k].key == rd.out[i].key) ++k;
        const bool down = k < rd.out.size() && rd.out[k].key < rd.out[i].key && rd.out[k].on - rd.out[i].off < 0.3;
        if (!down || rd.info[i].orn) continue;  // (a melisma's quick notes as they come: they do not reach their pitch anyway, and came out 50 to 80 cents high with the inflection)
        if (deg == 1) rd.info[i].cents = float(kSecondC()), rd.info[i].unstable = float(kUnstableC());
        if (deg == 3) rd.info[i].cents = float(kThirdC());
        if (deg == 4) rd.info[i].cents = float(kThirdMajC());
      }
  } else {
    // --- Fado. The rubato inside the bar: the stressed syllable stretched, the notes after it caught up by the
    // bar's end.
    Rng clock(streamSeed(Stream::kFadoClock, singer));
    {
      std::map<long, std::vector<int>> bars;
      for (int i = 0; i < n; ++i)
        if (nt[i].inBar >= 0 && nt[i].beatLen > 0) bars[std::lround((nt[i].on - nt[i].inBar * nt[i].beatLen) / 0.02)].push_back(i);
      // (bars whose starts differ by a rounding step are one)
      std::vector<std::vector<int>> bl;
      long before = -1000;
      for (const auto& [key, v] : bars) {
        if (key - before <= 2 && !bl.empty()) bl.back().insert(bl.back().end(), v.begin(), v.end());
        else bl.push_back(v);
        before = key;
      }
      for (const std::vector<int>& b : bl) {
        if (b.size() < 3 || kEstilar() <= 0) continue;
        int s = -1;
        for (size_t k = 0; k + 1 < b.size(); ++k)
          if (stressed[size_t(b[k])] && nt[b[k]].off - nt[b[k]].on >= 0.25 && nt[b[k] + 1].on - nt[b[k]].off < 0.03 && (s < 0 || nt[b[k]].off - nt[b[k]].on > nt[s].off - nt[s].on)) s = b[k];
        if (s < 0 || clock.unit() > 0.8) continue;
        // (the notes after it in the bar, joined)
        int e = s;
        while (e + 1 <= b.back() && nt[e + 1].on - nt[e].off < 0.03) ++e;
        if (e == s) continue;
        const double rest = nt[e].off - nt[s].off;
        const double dly = std::min({kEstilar() * (nt[s].off - nt[s].on) * (0.7 + 0.3 * clock.unit()), kEstilarMs() * 1e-3, 0.4 * rest});
        const double t0 = nt[s].off, t1 = nt[e].off;
        for (int k = s + 1; k <= e; ++k) {
          const double sh = dly * (t1 - nt[k].on) / (t1 - t0);
          nt[k].on += sh;
          nt[k - 1].off = nt[k].on;
          maxMove = std::max(maxMove, sh);
          if (kLog()) std::fprintf(stderr, "iberia: fado rubato: the note at %.3f s begins %.0f ms late (after the stressed \"%s\")\n", nt[k].on - sh, 1e3 * sh, nt[s].lyric.c_str());
        }
        ++nEstilar;
      }
    }
    // (the last phrase slowed: its last notes later and later, the last one held on)
    if (!phrases.empty() && kRitMs() > 0) {
      const auto [a, b] = phrases.back();
      const int from = std::max(a + 1, b - 3);
      for (int k = from; k <= b; ++k) {
        const double sh = std::min(kRitMs() * 1e-3 * double(k - from + 1) / (b - from + 1), 0.35 * (nt[k].off - nt[k].on));
        if (nt[k - 1].off > nt[k].on - 0.03) nt[k - 1].off = nt[k].on + sh;
        nt[k].on += sh;
      }
      nt[b].off += std::min(1.0, kFermata() * (nt[b].off - nt[b].on));
    }
    // --- The phrase's levels: from a half-whispered beginning to its peak (its highest note, the longer of two),
    // and down to the middle.
    std::vector<float> air(size_t(n), 0);
    for (const auto& [a, b] : phrases) {
      int pk = a;
      for (int k = a; k <= b; ++k)
        if (nt[k].key > nt[pk].key || (nt[k].key == nt[pk].key && nt[k].off - nt[k].on > nt[pk].off - nt[pk].on)) pk = k;
      if (b - a < 2) continue;
      const double t0 = nt[a].on, tp = nt[pk].on + 0.5 * (nt[pk].off - nt[pk].on), t1 = nt[b].off;
      auto lv = [&](double t) {
        if (t <= tp) return kWhisper() + (kPeak() - kWhisper()) * std::pow(std::clamp((t - t0) / std::max(0.2, tp - t0), 0.0, 1.0), 0.8);
        return kPeak() + (0.5 - kPeak()) * std::clamp((t - tp) / std::max(0.2, t1 - tp), 0.0, 1.0);
      };
      for (int k = a; k <= b; ++k) {
        nt[k].cued = true;
        nt[k].level = float(lv(nt[k].on)), nt[k].levelEnd = float(lv(nt[k].off));
        nt[k].swell = 0;
        air[size_t(k)] = float(std::clamp(1 - (nt[k].on - t0) / std::max(0.3, 0.5 * (tp - t0)), 0.0, 1.0));
      }
    }
    // --- The voltinhas, the long notes, the slides.
    Rng orn(streamSeed(Stream::kFadoVoltinha, singer));
    double lastVolta = -1e9;  // (voltinhas PJ_FADO_VOLTA_APART s apart at least: an ornament, not a habit)
    static const double kApart = knob("PJ_FADO_VOLTA_APART", mannerv::PJ_FADO_VOLTA_APART);
    for (int i = 0; i < n; ++i) {
      const SungNote& s = nt[i];
      const double len = s.off - s.on;
      const auto [pa, pb] = phrases[size_t(phraseOf[size_t(i)])];
      const bool beforeCadence = i + 1 == pb && pb - pa >= 2 && nt[pb].on - s.off < 0.05;
      const double q = kVoltaMs() * 1e-3 * (0.92 + 0.16 * orn.unit());
      IberiaPlan::Note plain;
      plain.air = air[size_t(i)];
      plain.cut = i + 1 == n;
      auto longNote = [&](SungNote* p, IberiaPlan::Note* info) {
        const double l = p->off - p->on;
        if (l < kFadoLongS()) return;
        info->vib = float(kFadoVib());
        p->cued = true;
        p->swell = float(kFadoSwell());
        p->swellPeak = 0.7f;
        ++nLong;
      };
      const double u = orn.unit(), v = orn.unit();
      const uint64_t form = orn.next();
      std::vector<std::pair<int, double>> seq;  // key, length (0: the rest)
      const bool room = s.on - lastVolta >= kApart;
      if (beforeCadence && len >= 0.3 && u < std::min(1.0, 2 * kVolta()) && s.on - lastVolta >= 0.5 * kApart) {
        // (a turn at the note's end leading into the cadence: the note, the step above, the note; and the step
        // below when the last note lies above or on it)
        const int up1 = sc.up(s.key);
        // (the last quick note half as long again: the cadence note's consonants take their time from it)
        if (nt[pb].key >= s.key && len >= 0.3 + 3.5 * q) seq = {{s.key, 0}, {up1, q}, {s.key, q}, {sc.down(s.key), 1.5 * q}};
        else seq = {{s.key, 0}, {up1, q}, {s.key, 1.5 * q}};
      } else if (room && i > pa && sylStart[size_t(i)] && stressed[size_t(i)] && len >= 0.45 && u < kVolta()) {
        const int up1 = sc.up(s.key), dn1 = sc.down(s.key);
        if (len >= 0.8 && form % 3 == 0) seq = {{s.key, q}, {up1, q}, {s.key, q}, {dn1, q}, {s.key, 0}};  // four quick notes, and home
        else if (form % 3 == 1) seq = {{s.key, q}, {dn1, q}, {s.key, 0}};                                // the lower mordent
        else seq = {{s.key, q}, {up1, q}, {s.key, 0}};                                                   // the upper mordent
      }
      if (!seq.empty()) {
        double quick = 0;
        for (const auto& [k, l] : seq) quick += l;
        double t = s.on;
        for (size_t k = 0; k < seq.size(); ++k) {
          const double l = seq[k].second > 0 ? seq[k].second : len - quick;
          const bool lastPiece = k + 1 == seq.size();
          IberiaPlan::Note o = plain;
          o.cut = plain.cut && lastPiece;
          o.orn = seq[k].second > 0;
          o.ornFirst = k == 0;
          SungNote p = piece(s, t, lastPiece ? s.off : t + l, seq[k].first, k == 0, lastPiece);
          // (the levels along the written note)
          p.level = float(s.level + (s.levelEnd - s.level) * (t - s.on) / len);
          p.levelEnd = float(s.level + (s.levelEnd - s.level) * (p.off - s.on) / len);
          if (seq[k].second == 0) longNote(&p, &o);
          rd.put(p, o);
          t = p.off;
          if (o.orn) ++nOrn;
        }
        ++nVolta;
        lastVolta = s.on;
        continue;
      }
      if (sylStart[size_t(i)] && stressed[size_t(i)] && len >= 0.3 && v < kScoopShare()) plain.scoop = float(kScoopC()), ++nScoop;
      SungNote p = s;
      longNote(&p, &plain);
      rd.put(p, plain);
    }
  }
  nt = std::move(rd.out);
  plan->note = std::move(rd.info);
  if (cante)
    std::fprintf(stderr, "  (the singer's manner: flamenco cante%s%s, %s (%s): the mode %s on %s; %d quejío, %d syllables spun, %d terraced runs, %d melisma notes; %s, the notes moved by %.0f ms at most; a straight pressed tone, a wobble at held notes' ends)\n",
                 plan->palo.empty() ? "" : ", ", plan->palo.c_str(), plan->libre ? "free rhythm" : "over the compás", why.c_str(), phrygian ? "Andalusian (Phrygian)" : "not Andalusian: no inflections", kPc[tonic], nQuejio,
                 nSpin, nRun, nOrn, plan->libre ? "long notes stretched" : (std::to_string(nLand) + " phrases floating and landing on their last note").c_str(), 1e3 * maxMove);
  else
    std::fprintf(stderr, "  (the singer's manner: fado (%s): %s on %s; %d bars with rubato (the notes late by %.0f ms at most), %d voltinhas (%d quick notes), %d slides from below, %d long notes with the late quick vibrato and a swell; each phrase from a half whisper to its peak; the last phrase slowed, its last note cut off)\n",
                 why.c_str(), minor ? "minor" : "major", kPc[tonic], nEstilar, 1e3 * maxMove, nVolta, nOrn, nScoop, nLong);
  if (kLog())
    for (size_t i = 0; i < nt.size(); ++i)
      std::fprintf(stderr, "iberia: note %zu at %.3f-%.3f s key %d \"%s\"%s%s%s cents %+.0f unstable %.0f wobble %.0f vib %.1f scoop %.0f level %.2f-%.2f\n", i, nt[i].on, nt[i].off, nt[i].key, nt[i].lyric.c_str(),
                   plan->note[i].orn ? " orn" : "", plan->note[i].straight ? " straight" : "", plan->note[i].cut ? " cut" : "", plan->note[i].cents, plan->note[i].unstable, plan->note[i].wobble, plan->note[i].vib,
                   plan->note[i].scoop, nt[i].level, nt[i].levelEnd);
  return plan;
}

void iberiaTune(const IberiaPlan& plan, std::vector<SungNote>* notes) {
  for (size_t i = 0; i < notes->size() && i < plan.note.size(); ++i) (*notes)[i].cents += plan.note[i].cents;
}

void iberiaVibrato(const IberiaPlan& plan, int index, double len, double ownDepth, double* depth, double* delay, double* hz, bool* quicken) {
  if (index < 0 || size_t(index) >= plan.note.size()) return;
  const IberiaPlan::Note& nn = plan.note[size_t(index)];
  *quicken = false;
  if (plan.manner == IberiaPlan::kCante) {
    // (no vibrato: a straight tone, and a slow wide wobble at a held note's end)
    if (nn.wobble > 0 && len >= 0.6) {
      *depth = nn.wobble;
      *delay = std::max(0.4 * len, len - 1.6);
      *hz = kWobbleHz();
    } else {
      *depth = 0;
    }
    return;
  }
  if (nn.vib >= 0) {
    // (the long note: straight, then quick and wide)
    *depth = ownDepth * nn.vib;
    *delay = std::clamp(kFadoVibAt() * len, 0.35, 1.2);
    *hz = kFadoVibHz();
  } else if (len >= 0.55 && !nn.orn) {
    *depth = 0.5 * ownDepth;
    *delay = 0.55 * len;
    *hz = 0.95 * kFadoVibHz();
  } else {
    *depth = 0;
  }
}

void iberiaVoice(const IberiaPlan& plan, int index, double tin, double len, float* aim, float* breath, float* adduct) {
  if (index < 0 || size_t(index) >= plan.note.size()) return;
  const IberiaPlan::Note& nn = plan.note[size_t(index)];
  if (plan.manner == IberiaPlan::kCante) {
    *adduct *= float(kCanteAdduct());
    *breath *= float(pressOf(kCantePressDb()));
    // (a melisma's note begun from the glottis: the breath dips over the 25 ms before and after its beginning and
    // the folds press together, then a small push)
    const bool nextOrn = size_t(index + 1) < plan.note.size() && plan.note[size_t(index + 1)].orn;
    double dip = 0;
    if (nn.orn && !nn.ornFirst) dip = std::max(dip, 1 - tin / 0.025);
    if (nextOrn) dip = std::max(dip, 1 - (len - tin) / 0.025);
    if (nn.orn && plan.note[size_t(index)].ornFirst) dip = nextOrn ? std::max(0.0, 1 - (len - tin) / 0.025) : 0;
    dip = std::clamp(dip, 0.0, 1.0);
    if (dip > 0) {
      *breath *= float(pressOf(-kPulseDb() * dip));
      *adduct *= float(1 - 0.2 * dip);
    } else if (nn.orn && tin < 0.07) {
      *breath *= float(pressOf(1.2 * (1 - (tin - 0.025) / 0.045)));
    }
    if (nn.unstable != 0) *aim += float(nn.unstable * (0.5 - tin / std::max(0.05, len)));
    return;
  }
  if (nn.scoop > 0) {
    const double u = std::max(0.0, 1 - tin / (kScoopMs() * 1e-3));
    *aim -= float(nn.scoop * u * u);
  }
  if (nn.air > 0) {
    *adduct *= float(1 + 0.3 * nn.air);
    *breath *= float(pressOf(-kWhisperDb() * nn.air));
  }
  if (nn.cut && len - tin < 0.04) {
    const double u = std::clamp((len - tin) / 0.04, 0.0, 1.0);
    *breath *= float(0.25 + 0.75 * u);
    *adduct *= float(0.75 + 0.25 * u);
  }
}

float iberiaLarynx(const IberiaPlan& plan) { return plan.manner == IberiaPlan::kCante ? float(kCanteLarynx()) : 0.0f; }

}  // namespace pajupilli
