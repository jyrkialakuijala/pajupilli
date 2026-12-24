#include "singwords.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "lyrics.h"

namespace pajupilli {

namespace {

constexpr double kRest = 0.35;    // s without a note between two words: a new line
constexpr double kTogether = 0.5;  // s: the same words of two parts begun within this are one line
constexpr size_t kShort = 12, kLong = 60;  // letters: no line ends at a comma before the first, none runs on past the second

using U = std::u32string;

// A file's text: UTF-8, or, where it is not that, Latin-1 (old MIDI files). Control characters are left out: a file's
// text must not steer the terminal.
U decodeText(const std::string& s) {
  U out;
  bool utf = true;
  for (size_t i = 0; i < s.size() && utf;) {
    const uint8_t c = uint8_t(s[i]);
    const int n = c < 0x80 ? 1 : c >= 0xc2 && c < 0xe0 ? 2 : c >= 0xe0 && c < 0xf0 ? 3 : c >= 0xf0 && c < 0xf5 ? 4 : 0;
    if (n == 0 || i + size_t(n) > s.size()) { utf = false; break; }
    char32_t v = n == 1 ? c : c & (0x7f >> n);
    for (int k = 1; k < n; ++k) {
      const uint8_t d = uint8_t(s[i + size_t(k)]);
      if ((d & 0xc0) != 0x80) utf = false;
      v = v << 6 | (d & 0x3f);
    }
    out.push_back(v);
    i += size_t(n);
  }
  if (!utf) {
    out.clear();
    for (char c : s) out.push_back(uint8_t(c));
  }
  auto bad = [](char32_t c) {
    return c < 0x20 || (c >= 0x7f && c < 0xa0) || (c >= 0x202a && c <= 0x202e) || (c >= 0x2066 && c <= 0x2069) || (c >= 0xd800 && c < 0xe000) || c > 0x10ffff;
  };
  out.erase(std::remove_if(out.begin(), out.end(), bad), out.end());
  return out;
}

std::string encode(const U& u) {
  std::string s;
  for (char32_t c : u) {
    if (c < 0x80) s += char(c);
    else if (c < 0x800) s += char(0xc0 | c >> 6), s += char(0x80 | (c & 63));
    else if (c < 0x10000) s += char(0xe0 | c >> 12), s += char(0x80 | (c >> 6 & 63)), s += char(0x80 | (c & 63));
    else s += char(0xf0 | c >> 18), s += char(0x80 | (c >> 12 & 63)), s += char(0x80 | (c >> 6 & 63)), s += char(0x80 | (c & 63));
  }
  return s;
}

bool space(char32_t c) { return c == ' ' || c == 0xa0 || c == 0x3000; }
// (Chinese characters and the kana, written without spaces between words)
bool unspaced(char32_t c) { return (c >= 0x2e80 && c <= 0x9fff) || (c >= 0xf900 && c <= 0xfaff) || (c >= 0xff00 && c <= 0xffef) || (c >= 0x20000 && c <= 0x3ffff); }

bool endsClause(const U& u) {
  size_t i = u.size();
  while (i > 0 && (u[i - 1] == '"' || u[i - 1] == '\'' || u[i - 1] == ')' || u[i - 1] == 0x201c || u[i - 1] == 0x201d || u[i - 1] == 0x2019 || u[i - 1] == 0xbb || u[i - 1] == 0xab)) --i;
  if (i == 0) return false;
  static const U kMarks = U",.;:!?\u2026\u3001\u3002\uff0c\uff01\uff1f\uff1b\uff1a\u060c\u061b\u061f\u0964\u0965";
  return kMarks.find(u[i - 1]) != U::npos;
}

}  // namespace

std::vector<SungLine> sungLines(const std::vector<SungNote>& notes) {
  // (karaoke files write the space between two words into the syllables, and "/" or "\" where a line begins; the others
  // write "-" after a syllable whose word goes on)
  int syllables = 0, spaced = 0;
  for (const SungNote& n : notes) {
    if (!lyricHasLetters(n.lyric)) continue;
    ++syllables;
    const char a = n.lyric.front(), b = n.lyric.back();
    spaced += a == ' ' || b == ' ' || a == '/' || a == '\\';
  }
  const bool karaoke = spaced * 10 > syllables;
  std::vector<SungLine> out;
  U line;
  SungLine cur;
  bool wordOpen = false;
  auto flush = [&] {
    while (!line.empty() && space(line.back())) line.pop_back();
    if (!line.empty()) cur.text = encode(line), out.push_back(cur);
    line.clear(), cur = SungLine();
    wordOpen = false;
  };
  for (const SungNote& n : notes) {
    if (!lyricHasLetters(n.lyric)) {  // (a melisma's further note: the line lasts on)
      if (!line.empty() && n.on - cur.off < kRest) cur.off = std::max(cur.off, n.off);
      continue;
    }
    U u = decodeText(n.lyric);
    bool begins = false, before = false, after = false;
    while (!u.empty() && (space(u.front()) || (karaoke && (u.front() == '/' || u.front() == '\\')))) {
      begins = begins || !space(u.front());
      before = true;
      u.erase(u.begin());
    }
    while (!u.empty() && space(u.back())) u.pop_back(), after = true;
    bool goesOn = karaoke && !after;
    if (u.size() > 1 && u.back() == '-') u.pop_back(), goesOn = true;
    while (u.size() > 1 && (u.front() == '-' || u.front() == '_')) u.erase(u.begin());
    while (u.size() > 1 && u.back() == '_') u.pop_back();
    for (char32_t& c : u) if (c == '_' || c == 0x203f) c = ' ';  // (an elision: two words' syllables on one note)
    if (u.empty()) continue;
    // (a karaoke syllable with nothing before it goes on with the word: a rest or the length ends the line all the same,
    // where the space comes only with the next word)
    const bool inWord = wordOpen && !before;
    if (!line.empty() && (begins || (!inWord && (n.on - cur.off >= kRest || line.size() >= kLong || (line.size() >= kShort && endsClause(line)))))) flush();
    if (line.empty()) cur.on = n.on;
    else if (!inWord && !(unspaced(line.back()) && unspaced(u.front()))) line += U' ';
    line += u;
    cur.off = std::max(cur.off, n.off);
    wordOpen = goesOn;
  }
  flush();
  return out;
}

std::vector<SungLine> joinSungLines(const std::vector<std::pair<std::string, std::vector<SungLine>>>& parts) {
  struct Joined { SungLine line; std::vector<size_t> who; };
  std::vector<Joined> all;
  for (size_t p = 0; p < parts.size(); ++p)
    for (const SungLine& l : parts[p].second) {
      auto same = std::find_if(all.begin(), all.end(), [&](const Joined& j) {
        return j.who.back() != p && j.line.text == l.text && std::fabs(j.line.on - l.on) < kTogether;
      });
      if (same == all.end()) { all.push_back({l, {p}}); continue; }
      same->line.on = std::min(same->line.on, l.on), same->line.off = std::max(same->line.off, l.off);
      same->who.push_back(p);
    }
  std::vector<SungLine> out;
  for (Joined& j : all) {
    if (j.who.size() < parts.size())
      for (size_t p : j.who) j.line.voices += (j.line.voices.empty() ? "" : ", ") + parts[p].first;
    out.push_back(std::move(j.line));
  }
  std::stable_sort(out.begin(), out.end(), [](const SungLine& a, const SungLine& b) { return a.on < b.on; });
  return out;
}

}  // namespace pajupilli
