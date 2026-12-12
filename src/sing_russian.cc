// The Russian manners of the lead singer: see sing_russian.h.
#include "sing_russian.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "jazzsinger.h"
#include "knob.h"
#include "lyrics_russian.h"
#include "singernumbers_data.h"

namespace pajupilli {

std::shared_ptr<const RussianManner> russianMannerFor(LyricLang lang, bool words, int ensemble, const char* voice, unsigned singer) {
  const char* e = std::getenv("PJ_SINGER_RUSSIAN");
  const std::string force = e ? e : "";
  if (force == "off" || force == "0" || force == "none") {
    if (words && lyricRussian(lang) && singer == 0) std::fprintf(stderr, "  (%s words in the default manner: PJ_SINGER_RUSSIAN=off)\n", lyricLanguageName(lang));
    return nullptr;
  }
  const bool russian = words && lyricRussian(lang);
  if (!russian && force != "choral" && force != "romance") return nullptr;
  const bool choral = force == "choral" || (force != "romance" && (lang == LyricLang::kChurchSlavonic || ensemble >= 3));
  auto m = std::make_shared<RussianManner>();
  const std::string v = voice ? voice : "";
  if (choral) {
    static const float kVib = float(knob("PJ_RU_CHOIR_VIB", mannerv::PJ_RU_CHOIR_VIB)), kBassVib = float(knob("PJ_RU_BASS_VIB", mannerv::PJ_RU_BASS_VIB)), kOktVib = float(knob("PJ_RU_OKTAVIST_VIB", mannerv::PJ_RU_OKTAVIST_VIB));
    static const float kLarynx = float(knob("PJ_RU_CHOIR_LARYNX", mannerv::PJ_RU_CHOIR_LARYNX)), kOktLarynx = float(knob("PJ_RU_OKTAVIST_LARYNX", mannerv::PJ_RU_OKTAVIST_LARYNX));
    static const float kSwell = float(knob("PJ_RU_SWELL", mannerv::PJ_RU_SWELL));
    const bool oktavist = v == "profondo", low = v == "bass" || v == "baritone";
    m->kind = RussianManner::kChoral;
    m->vib = oktavist ? kOktVib : low ? kBassVib : kVib;
    m->larynxCm = oktavist ? kOktLarynx : kLarynx;
    m->swell = kSwell;
    const char* why = force == "choral" ? "PJ_SINGER_RUSSIAN=choral" : lang == LyricLang::kChurchSlavonic ? "Church Slavonic words" : "Russian words sung by a choir";
    std::fprintf(stderr, "  (singer %u, %s: the Russian Orthodox choir's manner (%s): %s, the vibrato x %.2f, the larynx %.1f cm lower, slow swells on the long notes; PJ_SINGER_RUSSIAN=off: the default manner)\n",
                 singer, v.c_str(), why, oktavist ? "the oktavist, dark and steady" : "a nearly straight tone", m->vib, m->larynxCm);
  } else {
    static const float kLarynx = float(knob("PJ_RU_ROMANCE_LARYNX", mannerv::PJ_RU_ROMANCE_LARYNX));
    m->kind = RussianManner::kRomance;
    m->larynxCm = kLarynx;
    std::fprintf(stderr, "  (singer %u, %s: the Russian romance's manner (%s): the default manner with Russian diction, the vowels placed darker, the larynx %.1f cm lower; PJ_SINGER_RUSSIAN=off: the default manner)\n",
                 singer, v.c_str(), force == "romance" ? "PJ_SINGER_RUSSIAN=romance" : "Russian words, a soloist", m->larynxCm);
  }
  return m;
}

int russianSwells(const RussianManner& m, std::vector<SungNote>* notes) {
  if (m.kind != RussianManner::kChoral || m.swell <= 0) return 0;
  static const double kLong = knob("PJ_RU_SWELL_S", mannerv::PJ_RU_SWELL_S);
  int count = 0;
  for (SungNote& n : *notes) {
    if (n.off - n.on < kLong) continue;
    ++count;
    n.swell = std::max(n.swell, m.swell);
    n.swellPeak = std::max(n.swellPeak, 0.55f);
  }
  if (std::getenv("PJ_RU_LOG")) std::fprintf(stderr, "  (the Russian choir's swells: %d long notes)\n", count);
  return count;
}


namespace {
bool mannerOff() {
  const char* e = std::getenv("PJ_SINGER_RUSSIAN");
  return e && (!std::strcmp(e, "off") || !std::strcmp(e, "0") || !std::strcmp(e, "none"));
}
}  // namespace

bool russianOrnamentsOut(const std::vector<std::string>& texts) {
  if (texts.empty() || mannerOff()) return false;
  LyricLang lang;
  return russianGuess(texts, 0, &lang) && lang == LyricLang::kChurchSlavonic;
}

bool russianOktavist(const char* voice, const std::vector<SungNote>& notes) {
  static const bool kOn = knob("PJ_RU_OKTAVIST", 1) > 0;
  if (!kOn || mannerOff() || !voice || std::strcmp(voice, "bass") != 0) return false;
  std::vector<std::string> texts;
  int low = 127;
  double under = 0;
  for (const SungNote& n : notes) {
    if (lyricHasLetters(n.lyric)) texts.push_back(n.lyric);
    low = std::min(low, n.key);
    if (n.key < 40) under += n.off - n.on;
  }
  LyricLang lang;
  if (texts.empty() || under <= 0 || low < 33 || !russianGuess(texts, 0, &lang)) return false;
  static const char* kN[] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
  std::fprintf(stderr, "  (a bass part with %s words lies under E2, down to %s%d, for %.1f s: the oktavist's line, sung by the basso profondo where it is written; PJ_RU_OKTAVIST=0: by a bass, an octave higher)\n",
               lyricLanguageName(lang), kN[low % 12], low / 12 - 1, under);
  return true;
}
}  // namespace pajupilli
