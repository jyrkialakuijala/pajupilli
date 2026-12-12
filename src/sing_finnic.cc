// The Finnish and Estonian manners of singing: see sing_finnic.h.
#include "sing_finnic.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "jazzsinger.h"
#include "knob.h"
#include "lyrics.h"
#include "lyrics_finnic.h"
#include "singernumbers_data.h"

namespace pajupilli {
namespace {

bool has(const std::string& hay, std::initializer_list<const char*> words, std::string* which) {
  for (const char* w : words)
    if (hay.find(w) != std::string::npos) {
      if (which) *which = w;
      return true;
    }
  return false;
}

bool endsLine(const std::string& lyric) {
  for (char c : lyric)
    if (c == ',' || c == '.' || c == ';' || c == ':' || c == '!' || c == '?') return true;
  return false;
}

const char* runoCue(const std::string& aboutIn, std::string* cue) {
  std::string about;
  for (char c : aboutIn) about.push_back(char(std::tolower(uint8_t(c))));
  if (has(about, {"runo", "kalevala", "kanteletar", "regilaul", "regiv\xc3\xa4rs"}, cue)) return "runo";
  if (has(about, {"tango", "iskelm"}, cue)) return "tango";
  return "";
}

LyricLang langOf(const std::vector<std::string>& texts) {
  LyricLang lang = guessLyricLanguage(texts);
  if (const char* l = std::getenv("PJ_SINGER_LANG")) {
    LyricLang f;
    if (lyricFinnicByCode(l, &f)) lang = f;
    else if (*l) lang = LyricLang::kEnglish;  // (another language asked for: not these)
  }
  return lang;
}

}  // namespace

bool finnicOrnamentsOut(const std::vector<std::string>& all) {
  const char* e = std::getenv("PJ_SINGER_FINNIC");
  const std::string forced = e ? e : "";
  if (forced == "runo") return true;
  if (!forced.empty()) return false;
  std::vector<std::string> texts;
  for (const std::string& t : all)
    if (lyricHasLetters(t)) texts.push_back(t);
  if (texts.empty() || !lyricFinnic(langOf(texts))) return false;
  std::string cue;
  const std::string by = runoCue(finnicScoreAbout(), &cue);
  if (by == "runo") return true;
  if (by == "tango") return false;
  int eights = 0, whole = 0, count = 0;
  for (size_t k = 0; k < texts.size(); ++k) {
    ++count;
    if (endsLine(texts[k]) || k + 1 == texts.size()) {
      if (count > 3) { ++whole; eights += count == 8; }
      count = 0;
    }
  }
  return whole >= 2 && 4 * eights >= 3 * whole;
}

FinnicManner finnicManner(std::vector<SungNote>* notesIn, unsigned singer, bool* speechSchool) {
  std::vector<SungNote>& notes = *notesIn;
  FinnicManner m;
  *speechSchool = false;
  const char* e = std::getenv("PJ_SINGER_FINNIC");
  const std::string forced = e ? e : "";
  if (forced == "0" || forced == "off" || forced == "none") return m;
  std::vector<std::string> texts;
  std::vector<int> at;
  for (size_t i = 0; i < notes.size(); ++i)
    if (lyricHasLetters(notes[i].lyric)) { texts.push_back(notes[i].lyric); at.push_back(int(i)); }
  if (texts.empty()) return m;
  const LyricLang lang = langOf(texts);
  const bool finnic = lyricFinnic(lang);
  if (!finnic && forced.empty()) return m;
  // The lines: each ends at a written stop or before a rest; a syllable a note.
  struct Line { int first, count; };
  std::vector<Line> lines;
  int lo = 127, hi = 0, plain = 0;
  {
    bool fresh = true;
    for (size_t k = 0; k < at.size(); ++k) {
      const SungNote& n = notes[size_t(at[k])];
      lo = std::min(lo, n.key);
      hi = std::max(hi, n.key);
      if (fresh) lines.push_back({int(k), 0});
      ++lines.back().count;
      const bool rest = k + 1 < at.size() && notes[size_t(at[k + 1])].on - notes[size_t(at[k + 1]) - 1].off > 0.25;
      fresh = endsLine(n.lyric) || rest;
    }
    for (size_t i = size_t(at.front()); i < notes.size(); ++i) plain += !lyricHasLetters(notes[i].lyric);
  }
  // (a line of three syllables or fewer is a second singer's joining of the line's end: not counted)
  int eights = 0, onBeat = 0, known = 0, whole = 0;
  for (const Line& l : lines) {
    if (l.count <= 3) continue;
    ++whole;
    eights += l.count == 8;
    const float beat = notes[size_t(at[size_t(l.first)])].beat;
    if (beat >= 0) { ++known; onBeat += beat >= 0.5f; }
  }
  std::string cue;
  const std::string by = runoCue(finnicScoreAbout(), &cue);
  char why[240] = "";
  if (forced == "runo" || forced == "tango" || forced == "lied") {
    m.kind = forced == "runo" ? FinnicManner::kRuno : forced == "tango" ? FinnicManner::kTango : FinnicManner::kLied;
    std::snprintf(why, sizeof why, "PJ_SINGER_FINNIC=%s", forced.c_str());
  } else if (by == "runo") {
    m.kind = FinnicManner::kRuno;
    std::snprintf(why, sizeof why, "the score names it: \"%s\"", cue.c_str());
  } else if (by == "tango") {
    m.kind = FinnicManner::kTango;
    std::snprintf(why, sizeof why, "the score names it: \"%s\"", cue.c_str());
  } else if (whole >= 2 && 4 * eights >= 3 * whole && hi - lo <= 9 && 8 * plain <= int(notes.size()) && (known == 0 || 4 * onBeat >= 3 * known)) {
    m.kind = FinnicManner::kRuno;
    std::snprintf(why, sizeof why, "%d of its %d lines have eight syllables, a note each, within %d semitones, begun on the beat", eights, whole, hi - lo);
  } else {
    m.kind = FinnicManner::kLied;
    std::snprintf(why, sizeof why, "%d of its %d lines have eight syllables, its range %d semitones: not a runo's", eights, whole, hi - lo);
  }
  const char* langName = finnic ? lyricLanguageName(lang) : "its";
  if (m.kind == FinnicManner::kRuno) {
    static const double kEven = knob("PJ_SINGER_RUNO_EVEN", mannerv::PJ_SINGER_RUNO_EVEN);
    static const bool kSchool = knob("PJ_SINGER_RUNO_SCHOOL", 1) > 0;
    m.foot.assign(notes.size(), -1);
    for (const Line& l : lines)
      for (int s = 0; s < l.count; ++s) {
        const size_t i = size_t(at[size_t(l.first + s)]);
        // (a line of eight: the trochees; a joined line's end: its place in the eight; another: the rises where
        // the beats are)
        const int place = l.count <= 3 ? 8 - l.count + s : s;
        const bool rise = l.count == 8 || l.count <= 3 || notes[i].beat < 0 ? place % 2 == 0 : notes[i].beat >= 0.5f;
        m.foot[i] = place == 0 ? 2 : rise ? 1 : 0;
      }
    std::vector<int> vels;
    for (const SungNote& n : notes) vels.push_back(n.vel);
    std::sort(vels.begin(), vels.end());
    const int mid = vels[vels.size() / 2];
    for (SungNote& n : notes) {
      n.vel = int(std::lround(mid + kEven * (n.vel - mid)));
      n.accent = 0;
      n.level = float(0.5 + kEven * (n.level - 0.5));
      n.levelEnd = float(0.5 + kEven * (n.levelEnd - 0.5));
      n.swell = float(kEven * n.swell);
    }
    *speechSchool = kSchool;
    std::fprintf(stderr, "  (singer %u: %s words sung as runolaulu, %s: a straight tone, the accents by the line's feet and not the words', an even level%s; PJ_SINGER_FINNIC=0: the default manner)\n",
                 singer, langName, why, kSchool ? ", the speech school" : "");
  } else if (m.kind == FinnicManner::kTango) {
    std::fprintf(stderr, "  (singer %u: %s words sung as tango or iskelm\xc3\xa4, %s: the vibrato restrained and late on the long notes; PJ_SINGER_FINNIC=0: the default manner)\n", singer, langName, why);
  } else {
    std::fprintf(stderr, "  (singer %u: %s words in the classical manner with the language's diction, %s; PJ_SINGER_FINNIC=runo or tango to choose)\n", singer, langName, why);
  }
  return m;
}

void finnicVibrato(const FinnicManner& m, double len, double* depth, double* delay) {
  if (m.kind == FinnicManner::kRuno) {
    *depth = 0;
  } else if (m.kind == FinnicManner::kTango) {
    static const double kMin = knob("PJ_SINGER_TANGO_VIB_MIN", mannerv::PJ_SINGER_TANGO_VIB_MIN), kAt = knob("PJ_SINGER_TANGO_VIB_AT", mannerv::PJ_SINGER_TANGO_VIB_AT), kDepth = knob("PJ_SINGER_TANGO_VIB", mannerv::PJ_SINGER_TANGO_VIB);
    if (len < kMin) { *depth = 0; return; }
    *depth *= kDepth;
    *delay = std::max(*delay, kAt * len);
  }
}

void finnicWeights(const FinnicManner& m, std::vector<float>* weight) {
  if (m.kind != FinnicManner::kRuno) return;
  static const float kRise = float(knob("PJ_SINGER_RUNO_RISE", mannerv::PJ_SINGER_RUNO_RISE)), kFall = float(knob("PJ_SINGER_RUNO_FALL", mannerv::PJ_SINGER_RUNO_FALL)), kFirst = float(knob("PJ_SINGER_RUNO_FIRST", mannerv::PJ_SINGER_RUNO_FIRST));
  for (size_t i = 0; i < weight->size() && i < m.foot.size(); ++i)
    if (m.foot[i] >= 0) (*weight)[i] = m.foot[i] == 2 ? kFirst : m.foot[i] == 1 ? kRise : kFall;
}

}  // namespace pajupilli
