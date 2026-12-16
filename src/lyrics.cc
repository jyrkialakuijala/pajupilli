// A song's words for the singer: see lyrics.h.
#include "lyrics.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "puhuja/english.h"
#include "puhuja/langreader.h"
#include "knob.h"
#include "lyrics_arabic.h"
#include "lyrics_iberian.h"
#include "lyrics_hindi.h"
#include "lyrics_russian.h"
#include "lyrics_westafrican.h"
#include "lyrics_finnic.h"
#include "lyrics_bantu.h"
#include "lyrics_zh.h"
#include "lyrics_ja.h"

namespace pajupilli {
namespace {

using P = puhuja::Ph;
using U = std::u32string;

U decode(const std::string& s) {
  U out;
  for (size_t i = 0; i < s.size();) {
    const uint8_t c = uint8_t(s[i]);
    char32_t v;
    int n;
    if (c < 0x80) { v = c; n = 1; }
    else if ((c & 0xe0) == 0xc0) { v = c & 0x1f; n = 2; }
    else if ((c & 0xf0) == 0xe0) { v = c & 0x0f; n = 3; }
    else { v = c & 0x07; n = 4; }
    for (int k = 1; k < n && i + size_t(k) < s.size(); ++k) v = v << 6 | (uint8_t(s[i + size_t(k)]) & 0x3f);
    i += size_t(n);
    if (v < 0x80) v = char32_t(std::tolower(int(v)));
    else if (v >= 0xc0 && v <= 0xde && v != 0xd7) v += 0x20;  // (Latin-1 capitals)
    else if (v == 0x152) v = 0x153;                           // Œ
    out.push_back(v);
  }
  return out;
}

bool isLetter(char32_t c) { return (c >= 'a' && c <= 'z') || (c >= 0xdf && c <= 0xff && c != 0xf7) || c == 0x153; }

// A syllable's letters (punctuation, apostrophes and digits left out).
U letters(const U& s) {
  U o;
  for (char32_t c : s)
    if (isLetter(c)) o.push_back(c);
  return o;
}

bool starts(const U& s, size_t at, const char* t) {
  for (size_t k = 0; t[k]; ++k)
    if (at + k >= s.size() || s[at + k] != char32_t(uint8_t(t[k]))) return false;
  return true;
}

constexpr char32_t kAe = 0xe4, kOe = 0xf6, kUe = 0xfc, kSz = 0xdf;

// --- German.
bool deVowel(char32_t c) { return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u' || c == 'y' || c == kAe || c == kOe || c == kUe; }

void deConsonants(const U& s, bool onset, bool initial, std::vector<P>* out) {
  for (size_t i = 0; i < s.size();) {
    const char32_t c = s[i];
    auto take = [&](size_t n, std::initializer_list<P> ph) { out->insert(out->end(), ph); i += n; };
    if (starts(s, i, "tsch")) take(4, {P::CH});
    else if (starts(s, i, "sch")) take(3, {P::SH});
    else if (starts(s, i, "chs")) take(3, {P::K, P::S});
    else if (starts(s, i, "ch")) take(2, {onset && initial && i == 0 ? P::K : P::H});  // (Chor; elsewhere the ich- or ach-sound)
    else if (starts(s, i, "ck")) take(2, {P::K});
    else if (starts(s, i, "ph")) take(2, {P::F});
    else if (starts(s, i, "pf")) take(2, {P::P, P::F});
    else if (starts(s, i, "qu")) take(2, {P::K, P::VV});
    else if (starts(s, i, "th")) take(2, {P::T});
    else if (starts(s, i, "dt")) take(2, {P::T});
    else if (starts(s, i, "tz")) take(2, {P::T, P::S});
    else if (starts(s, i, "ng")) take(2, {P::NG});
    else if (starts(s, i, "nk")) take(2, {P::NG, P::K});
    else if (starts(s, i, "ss")) take(2, {P::S});
    else if (i + 1 < s.size() && s[i + 1] == c && c > 0 && c < 0x80 && std::strchr("lmnrtfpkbdg", int(c))) ++i;  // (a doubled letter: one sound)
    else if (onset && i == 0 && initial && (starts(s, i, "sp") || starts(s, i, "st"))) take(2, {P::SH, s[i + 1] == 'p' ? P::P : P::T});
    else {
      const bool last = i + 1 == s.size();
      switch (c) {
        case 'b': out->push_back(onset ? P::B : P::P); break;
        case 'd': out->push_back(onset ? P::D : P::T); break;
        case 'g': out->push_back(onset ? P::G : P::K); break;
        case 'p': out->push_back(P::P); break;
        case 't': out->push_back(P::T); break;
        case 'k': out->push_back(P::K); break;
        case 'c': out->push_back(P::K); break;
        case 'f': out->push_back(P::F); break;
        case 'v': out->push_back(P::F); break;
        case 'w': out->push_back(P::VV); break;
        case 'j': out->push_back(P::J); break;
        case 'l': out->push_back(P::L); break;
        case 'm': out->push_back(P::M); break;
        case 'n': out->push_back(P::N); break;
        case 'r': out->push_back(P::R); break;
        case 'x': out->push_back(P::K); out->push_back(P::S); break;
        case 'z': out->push_back(P::T); out->push_back(P::S); break;
        case 'h': if (onset) out->push_back(P::H); break;  // (after the vowel: its length)
        case 's': out->push_back(onset && last ? P::Z : P::S); break;
        case kSz: out->push_back(P::S); break;
        default: break;
      }
      ++i;
    }
  }
}

const std::set<U>& deLight() {
  static const std::set<U> s = [] {
    std::set<U> r;
    for (const char* w : {"der", "die", "das", "des", "dem", "den", "ein", "eine", "einem", "einen", "einer", "eines", "ich", "du", "er", "sie", "es",
                          "wir", "ihr", "mich", "dich", "sich", "mir", "dir", "ihm", "ihn", "uns", "euch", "und", "oder", "aber", "in", "im", "an", "am",
                          "auf", "aus", "bei", "mit", "nach", "von", "vom", "vor", "zu", "zum", "zur", "um", "durch", "ist", "bin", "bist", "sind", "war",
                          "hat", "so", "wie", "als", "da", "dass", "daß", "wenn", "noch", "nur", "mein", "dein", "sein", "zu", "man", "doch", "ja"})
      r.insert(decode(w));
    return r;
  }();
  return s;
}

void german(const std::vector<U>& syl, std::vector<LyricSyl>* out) {
  const size_t n = syl.size();
  U word;
  for (const U& s : syl) word += s;
  static const char* kPrefix[] = {"be", "ge", "er", "ver", "zer", "ent", "emp"};
  size_t stress = 0;
  if (n >= 2)
    for (const char* p : kPrefix)
      if (syl[0] == decode(p)) { stress = 1; break; }
  const bool light = n == 1 && deLight().count(word);
  bool prevPrefix = false;
  for (size_t k = 0; k < n; ++k) {
    LyricSyl y;
    y.wordStart = k == 0;
    y.wordEnd = k + 1 == n;
    y.stressed = k == stress && !light;
    y.light = light;
    const U& s = syl[k];
    size_t v0 = 0;
    while (v0 < s.size() && !deVowel(s[v0])) ++v0;
    if (v0 == s.size()) {  // (no vowel: a consonant sung, or the neutral vowel)
      deConsonants(s, true, k == 0, &y.onset);
      y.nucleus = {P::Schwa};
      out->push_back(y);
      continue;
    }
    // (q, u: "qu" is a consonant; "y" between vowels a glide is rare: not looked for)
    size_t v1 = v0 + 1;
    const U on = s.substr(0, v0);
    // The vowel: a digraph, or one letter.
    const char32_t a = s[v0], b = v1 < s.size() ? s[v1] : 0;
    std::vector<P> nuc;
    bool longV = false, fixedQ = false;
    if ((a == 'e' || a == 'a') && (b == 'i' || b == 'y')) { nuc = {P::A, P::IH}; v1 = v0 + 2; fixedQ = true; }
    else if (a == 'a' && b == 'u') { nuc = {P::A, P::UH}; v1 = v0 + 2; fixedQ = true; }
    else if ((a == 'e' || a == kAe) && b == 'u') { nuc = {P::AO, P::Y}; v1 = v0 + 2; fixedQ = true; }
    else if (a == 'i' && b == 'e') { nuc = {P::I}; v1 = v0 + 2; fixedQ = true; }
    else if (a == b && (a == 'a' || a == 'e' || a == 'o')) { longV = true; v1 = v0 + 2; }
    U coda = s.substr(v1);
    if (!coda.empty() && coda[0] == 'h' && (coda.size() == 1 || !deVowel(coda[1]))) { longV = true; coda = coda.substr(1); }
    // (a second vowel group in one syllable: sung short at its end, as consonants are)
    U rest;
    for (size_t i = 0; i < coda.size(); ++i)
      if (deVowel(coda[i])) { rest = coda.substr(i); coda = coda.substr(0, i); break; }
    // Keep [n] before ge- in German compounds (eingezogen, angefangen, hingehen, ...).
    if (coda.size() >= 2 && coda.substr(coda.size() - 2) == decode("ng") && !rest.empty() && rest[0] == 'e') {
      const U pfx = s.substr(0, v1) + coda.substr(0, coda.size() - 1);
      if (pfx == decode("ein") || pfx == decode("an") || pfx == decode("hin") ||
          pfx == decode("un") || pfx == decode("in") || pfx == decode("von")) {
        coda.pop_back();
        rest = U(1, 'g') + rest;
      }
    }
    if (!fixedQ) {
      const bool open = coda.empty();
      const bool single = coda.size() == 1;
      if (open) longV = true;
      else if (n == 1 && single && (coda[0] == 'r' || coda[0] == 'b' || coda[0] == 'd' || coda[0] == 'g' || coda[0] == 'l' || coda[0] == 'n' || coda[0] == 'm'))
        longV = longV || (coda[0] == 'r' || coda[0] == 'b' || coda[0] == 'd' || coda[0] == 'g' || ((coda[0] == 'n' || coda[0] == 'm') && (word == decode("nun") || word == decode("schon") || word == decode("ihm") || word == decode("ihn") || word == decode("den") || word == decode("dem") || word == decode("wen") || word == decode("wem"))));
      // (the unstressed e of an ending or a prefix: the neutral vowel)
      const bool schwa = a == 'e' && n > 1 && k != stress && (k + 1 == n || (k < stress)) && !longV;
      const bool schwaOpen = a == 'e' && n > 1 && k != stress && open && (k + 1 == n || k < stress || s == decode("ge") || s == decode("be"));
      if (schwa || schwaOpen) nuc = {P::Schwa};
      else
        switch (a) {
          case 'a': nuc = {P::A}; break;
          case 'e': nuc = {longV ? P::E : P::EH}; break;
          case 'i': nuc = {longV ? P::I : P::IH}; break;
          case 'o': nuc = {longV ? P::O : P::AO}; break;
          case 'u': nuc = {longV ? P::U : P::UH}; break;
          case 'y': case kUe: nuc = {P::Y}; break;
          case kOe: nuc = {P::OE}; break;
          case kAe: nuc = {P::EH}; break;
          default: nuc = {P::Schwa}; break;
        }
    }
    y.nucleus = nuc;
    deConsonants(on, true, k == 0 || prevPrefix, &y.onset);
    // (-ig at a word's end: the ich-sound)
    if (y.wordEnd && coda.size() == 1 && coda[0] == 'g' && a == 'i' && nuc.size() == 1) y.coda = {P::H};
    else deConsonants(coda, false, false, &y.coda);
    if (!rest.empty()) {
      std::vector<LyricSyl> tmp;
      german({rest}, &tmp);
      if (!tmp.empty()) {
        y.coda.insert(y.coda.end(), tmp[0].onset.begin(), tmp[0].onset.end());
        y.coda.insert(y.coda.end(), tmp[0].nucleus.begin(), tmp[0].nucleus.end());
        y.coda.insert(y.coda.end(), tmp[0].coda.begin(), tmp[0].coda.end());
      }
    }
    prevPrefix = false;
    for (const char* p : kPrefix)
      if (s == decode(p)) prevPrefix = true;
    out->push_back(y);
  }
}

// --- English: puhuja's pronunciation of the word, its syllables dealt to the written ones.
bool arpaVowel(const std::string& t) { return !t.empty() && std::isdigit(uint8_t(t.back())); }

std::vector<P> arpa(const std::string& t) {
  const std::string b = arpaVowel(t) ? t.substr(0, t.size() - 1) : t;
  const bool unstressed = arpaVowel(t) && t.back() == '0';
  static const std::map<std::string, std::vector<P>> kMap = {
      {"AA", {P::AA}}, {"AE", {P::AE}}, {"AO", {P::AO}}, {"AW", {P::AA, P::UH}}, {"AY", {P::AA, P::IH}},
      {"EH", {P::EH}}, {"ER", {P::ER}}, {"EY", {P::E, P::IH}}, {"IH", {P::IH}}, {"IY", {P::I}},
      {"OW", {P::O, P::UH}}, {"OY", {P::AO, P::IH}}, {"UH", {P::UH}}, {"UW", {P::U}},
      {"B", {P::B}}, {"CH", {P::CH}}, {"D", {P::D}}, {"DH", {P::DH}}, {"F", {P::F}}, {"G", {P::G}}, {"HH", {P::H}},
      {"JH", {P::JH}}, {"K", {P::K}}, {"L", {P::L}}, {"M", {P::M}}, {"N", {P::N}}, {"NG", {P::NG}}, {"P", {P::P}},
      {"R", {P::RR}}, {"S", {P::S}}, {"SH", {P::SH}}, {"T", {P::T}}, {"TH", {P::TH}}, {"V", {P::VV}}, {"W", {P::W}},
      {"Y", {P::J}}, {"Z", {P::Z}}, {"ZH", {P::ZH}}};
  if (b == "AH") return {unstressed ? P::Schwa : P::AH};
  auto it = kMap.find(b);
  return it == kMap.end() ? std::vector<P>{} : it->second;
}

const std::set<std::string>& enLight() {
  static const std::set<std::string> s = {"the", "a", "an", "of", "to", "in", "on", "at", "and", "or", "but", "my", "your", "his", "her", "its",
                                          "our", "their", "i", "you", "he", "she", "it", "we", "they", "me", "him", "us", "them", "is", "am",
                                          "are", "was", "were", "be", "for", "with", "from", "by", "as", "that", "so", "than", "thy", "thee", "o"};
  return s;
}

void english(const std::vector<U>& syl, std::vector<LyricSyl>* out) {
  std::string word;
  for (const U& s : syl)
    for (char32_t c : s)
      if (c < 0x80) word.push_back(char(c));
  std::vector<std::string> tok = word.empty() ? std::vector<std::string>{} : puhuja::englishPronounce(word);
  struct G { std::vector<P> on, nuc, coda; bool stress = false; };
  std::vector<G> g;
  std::vector<P> pend;
  for (const std::string& t : tok) {
    if (arpaVowel(t)) {
      G x;
      // (the consonants waiting: the last one, or a cluster a syllable can begin with, to this one; the rest to the one before)
      size_t keep = pend.empty() ? 0 : 1;
      if (pend.size() >= 2) {
        const P a = pend[pend.size() - 2], b = pend.back();
        const bool cl = (a == P::S && (b == P::T || b == P::P || b == P::K || b == P::L || b == P::M || b == P::N || b == P::W)) ||
                        ((a == P::P || a == P::B || a == P::K || a == P::G || a == P::F) && (b == P::L || b == P::RR)) ||
                        ((a == P::T || a == P::D || a == P::TH || a == P::SH) && b == P::RR);
        if (cl) keep = 2;
      }
      if (g.empty()) keep = pend.size();
      if (!g.empty()) g.back().coda.insert(g.back().coda.end(), pend.begin(), pend.end() - long(keep));
      x.on.assign(pend.end() - long(keep), pend.end());
      x.nuc = arpa(t);
      x.stress = t.back() == '1';
      g.push_back(x);
      pend.clear();
    } else {
      for (P p : arpa(t)) pend.push_back(p);
    }
  }
  if (!g.empty()) g.back().coda.insert(g.back().coda.end(), pend.begin(), pend.end());
  const size_t n = syl.size();
  const bool light = n == 1 && enLight().count(word);
  for (size_t k = 0; k < n; ++k) {
    LyricSyl y;
    y.wordStart = k == 0;
    y.wordEnd = k + 1 == n;
    y.light = light;
    if (g.empty()) { y.nucleus = {P::Schwa}; out->push_back(y); continue; }
    if (k < g.size()) {
      y.onset = g[k].on; y.nucleus = g[k].nuc; y.coda = g[k].coda; y.stressed = g[k].stress && !light;
      if (k + 1 == n)  // (more spoken syllables than written: the rest sung on this note)
        for (size_t e = k + 1; e < g.size(); ++e) {
          y.coda.insert(y.coda.end(), g[e].on.begin(), g[e].on.end());
          y.coda.insert(y.coda.end(), g[e].nuc.begin(), g[e].nuc.end());
          y.coda.insert(y.coda.end(), g[e].coda.begin(), g[e].coda.end());
        }
    } else {
      y.nucleus = g.back().nuc;  // (fewer: the last vowel again)
    }
    if (y.nucleus.empty()) y.nucleus = {P::Schwa};
    out->push_back(y);
  }
  if (n == 1 && g.size() == 1 && !light) out->back().stressed = true;
}

// --- Italian and Latin: by their spelling; French: a few of its rules on the same.
bool roVowel(char32_t c) {
  if (c < 0x80) return c && std::strchr("aeiouy", int(c));
  return (c >= 0xe0 && c <= 0xfc && c != 0xe7 && c != 0xf1 && c != 0xf7) || c == 0x153;
}

P roVowelPh(char32_t c, bool french) {
  switch (c) {
    case 'a': case 0xe0: case 0xe1: case 0xe2: return P::A;
    case 'e': return french ? P::Schwa : P::E;
    case 0xe9: return P::E;
    case 0xe8: case 0xea: case 0xeb: return P::EH;
    case 'i': case 0xec: case 0xed: case 0xee: case 0xef: case 'y': return P::I;
    case 'o': case 0xf2: case 0xf3: case 0xf4: return P::O;
    case 'u': case 0xf9: case 0xfa: case 0xfb: return french ? P::Y : P::U;
    case 0xfc: return P::Y;
    case 0x153: return P::OE;
    default: return P::A;
  }
}

void romance(const std::vector<U>& syl, LyricLang lang, std::vector<LyricSyl>* out) {
  const bool french = lang == LyricLang::kFrench, latin = lang == LyricLang::kLatin;
  const size_t n = syl.size();
  // (stress: the last syllable but one; French the last full one)
  size_t stress = n >= 2 ? n - 2 : 0;
  if (french) stress = n >= 2 && !syl.back().empty() && (syl.back().back() == 'e' || starts(syl.back(), syl.back().size() >= 2 ? syl.back().size() - 2 : 0, "es")) ? n - 2 : n - 1;
  for (size_t k = 0; k < n; ++k) {
    U s = syl[k];
    if (french && k + 1 == n)  // (a word's silent final letters: s, t, d, x, z, p, g, as a cluster)
      while (s.size() > 1 && s.back() > 0 && s.back() < 0x80 && std::strchr("stdxzpg", int(s.back())) && !roVowel(s[s.size() - 2])) s.pop_back();
    LyricSyl y;
    y.wordStart = k == 0;
    y.wordEnd = k + 1 == n;
    y.stressed = k == stress && n > 1;
    size_t i = 0;
    auto cons = [&](size_t from, size_t to, std::vector<P>* o, bool onset) {
      for (size_t j = from; j < to;) {
        const char32_t c = s[j];
        const char32_t nx = j + 1 < s.size() ? s[j + 1] : 0;
        const bool soft = nx == 'e' || nx == 'i' || nx == 'y' || nx == 0xe9 || nx == 0xe8 || nx == 0xea;
        auto put = [&](size_t len, std::initializer_list<P> ph) { o->insert(o->end(), ph); j += len; };
        if (french && !onset && y.wordEnd && j + 1 == to && std::strchr("cfrlq", int(c < 0x80 ? c : 0)) == nullptr) { ++j; continue; }  // (silent finals)
        if (c == 'g' && nx == 'u') { o->push_back(P::G); j += 2; continue; }
        if (starts(s, j, "ch")) put(2, {french ? P::SH : P::K});
        else if (starts(s, j, "gn")) put(2, {P::N, P::J});
        else if (starts(s, j, "gl") && j + 2 < s.size() && s[j + 2] == 'i' && !latin && !french) put(2, {P::L, P::J});
        else if (starts(s, j, "gh")) put(2, {P::G});
        else if (starts(s, j, "qu")) { o->push_back(P::K); if (!french) o->push_back(P::W); j += 2; }
        else if (starts(s, j, "ph")) put(2, {P::F});
        else if (starts(s, j, "th")) put(2, {P::T});
        else if (starts(s, j, "sc") && soft && !french) put(2, {P::SH});
        else if (c == 'c') put(1, {soft ? (french ? P::S : P::CH) : P::K});
        else if (c == 0xe7) put(1, {P::S});
        else if (c == 'g') put(1, {soft ? (french ? P::ZH : P::JH) : P::G});
        else if (c == 'j') put(1, {french ? P::ZH : P::J});
        else if (c == 'h') ++j;
        else if (c == 'z') put(1, {P::T, P::S});
        else if (c == 's') put(1, {onset && j + 1 == to && k > 0 && to < s.size() ? P::Z : P::S});
        else if (c == 'v') put(1, {P::VV});
        else if (c == 'w') put(1, {P::VV});
        else if (c == 'x') put(1, {P::K, P::S});
        else if (c == 'b') put(1, {P::B});
        else if (c == 'd') put(1, {P::D});
        else if (c == 'f') put(1, {P::F});
        else if (c == 'k') put(1, {P::K});
        else if (c == 'l') put(1, {P::L});
        else if (c == 'm') put(1, {P::M});
        else if (c == 'n') put(1, {P::N});
        else if (c == 0xf1) put(1, {P::N, P::J});
        else if (c == 'p') put(1, {P::P});
        else if (c == 'r') put(1, {P::R});
        else if (c == 't') put(1, {P::T});
        else ++j;
      }
    };
    while (i < s.size() && !roVowel(s[i])) {
      if ((s[i] == 'q' || s[i] == 'g') && i + 1 < s.size() && s[i + 1] == 'u' && i + 2 < s.size() && roVowel(s[i + 2])) ++i;  // ("que", "gue": the u silent)
      ++i;
    }
    cons(0, i, &y.onset, true);
    if (i == s.size()) { y.nucleus = {P::Schwa}; out->push_back(y); continue; }
    size_t e = i;
    while (e < s.size() && roVowel(s[e])) ++e;
    const U v = s.substr(i, e - i);
    if (french) {
      if (starts(v, 0, "eau") || starts(v, 0, "au")) y.nucleus = {P::O};
      else if (starts(v, 0, "ou")) y.nucleus = {P::U};
      else if (starts(v, 0, "oi")) { y.onset.push_back(P::W); y.nucleus = {P::A}; }
      else if (starts(v, 0, "ai") || starts(v, 0, "ei")) y.nucleus = {P::EH};
      else if (starts(v, 0, "eu") || v[0] == 0x153) y.nucleus = {P::OE};
      else if (v[0] == 'e' && e < s.size() && !(e + 1 == s.size() && (s[e] == 's' || s[e] == 't') && n > 1)) y.nucleus = {n == 1 && (s[e] == 's') ? P::E : P::EH};
      else y.nucleus = {roVowelPh(v[0], true)};
      // (a nasal vowel: n or m after the vowel, before a consonant or at the end; sung as the vowel it is nearest)
      if (e < s.size() && (s[e] == 'n' || s[e] == 'm') && (e + 1 == s.size() || !roVowel(s[e + 1])) && !(e + 1 < s.size() && (s[e + 1] == 'n' || s[e + 1] == 'm'))) {
        const char32_t a0 = v[0];
        const P nas = a0 == 'a' || a0 == 'e' ? P::AO : a0 == 'o' ? P::O : a0 == 'u' && v.size() == 1 ? P::OE : P::EH;
        y.nucleus = {nas};
        s.erase(e, 1);  // (the n or m taken out; the consonants after it as written, the final ones silent)
        cons(e, s.size(), &y.coda, false);
        out->push_back(y);
        continue;
      }
    } else if (latin && (starts(v, 0, "ae") || starts(v, 0, "oe"))) {
      y.nucleus = {P::E};
    } else {
      for (char32_t c : v) y.nucleus.push_back(roVowelPh(c, false));
      if (y.nucleus.size() > 2) y.nucleus.resize(2);
    }
    cons(e, s.size(), &y.coda, false);
    out->push_back(y);
  }
}

// --- German and Italian: puhuja's readers. The word's sounds as the reader says it alone (its lexicon's
// pronunciation, or its letter rules' for a word not in it), each with its articulation; dealt to the written
// syllables as English's are.
std::string encode(const U& s) {
  std::string o;
  for (char32_t c : s) {
    if (c < 0x80) o.push_back(char(c));
    else if (c < 0x800) o.push_back(char(0xc0 | (c >> 6))), o.push_back(char(0x80 | (c & 0x3f)));
    else if (c < 0x10000) o.push_back(char(0xe0 | (c >> 12))), o.push_back(char(0x80 | ((c >> 6) & 0x3f))), o.push_back(char(0x80 | (c & 0x3f)));
    else o.push_back(char(0xf0 | (c >> 18))), o.push_back(char(0x80 | ((c >> 12) & 0x3f))), o.push_back(char(0x80 | ((c >> 6) & 0x3f))), o.push_back(char(0x80 | (c & 0x3f)));
  }
  return o;
}

const std::set<U>& itLight() {
  static const std::set<U> s = [] {
    std::set<U> r;
    for (const char* w : {"il", "lo", "la", "i", "gli", "le", "l", "un", "uno", "una", "di", "a", "da", "in", "con", "su", "per", "tra", "fra",
                          "e", "ed", "o", "ma", "che", "se", "mi", "ti", "si", "ci", "vi", "ne", "del", "dello", "della", "dei", "degli", "delle",
                          "al", "allo", "alla", "ai", "agli", "alle", "nel", "nello", "nella", "nei", "negli", "nelle", "dal", "dalla", "sul",
                          "sulla", "col", "non", "mio", "mia", "tuo", "tua", "suo", "sua", "è", "son", "sono"})
      r.insert(decode(w));
    return r;
  }();
  return s;
}

const std::set<U>& frLight() {
  static const std::set<U> s = [] {
    std::set<U> r;
    for (const char* w : {"le", "la", "les", "l", "un", "une", "de", "du", "des", "d", "et", "à", "au", "aux", "en", "dans", "pour", "par",
                          "sur", "je", "j", "tu", "il", "elle", "on", "nous", "vous", "ils", "elles", "me", "m", "te", "t", "se", "s",
                          "ne", "n", "que", "qu", "qui", "mon", "ma", "mes", "ton", "ta", "tes", "son", "sa", "ses", "ce", "c", "est"})
      r.insert(decode(w));
    return r;
  }();
  return s;
}

bool lexVowel(const puhuja::Synth::Sound& s) {
  const P p = s.ph;
  const bool v = p == P::A || p == P::E || p == P::I || p == P::O || p == P::U || p == P::Y || p == P::AE || p == P::OE || p == P::Schwa ||
                 p == P::IH || p == P::EH || p == P::UH || p == P::AO || p == P::AH || p == P::AA || p == P::OH || p == P::ER;
  return v;
}

// A consonant pair a syllable can begin with (the second sound of a cluster before a vowel): an obstruent before
// l or r (the uvular ʁ too), s or ʃ before a voiceless stop (Italian s impura: "pa-sta"; German "Fen-ster").
bool lexOnsetPair(const puhuja::Synth::Sound& a, const puhuja::Synth::Sound& b) {
  const bool liquid = b.ph == P::L || b.ph == P::R || b.ph == P::RR || (b.ph == P::ZH && b.shape.place >= 0);
  const bool obstruent = a.ph == P::P || a.ph == P::B || a.ph == P::T || a.ph == P::D || a.ph == P::K || a.ph == P::G || a.ph == P::F ||
                         a.ph == P::VV || (a.ph == P::SH && a.shape.place < 0);
  if (liquid && obstruent && !(a.ph == P::T && b.ph == P::L) && !(a.ph == P::D && b.ph == P::L)) return true;
  return (a.ph == P::S || (a.ph == P::SH && a.shape.place < 0)) && (b.ph == P::P || b.ph == P::T || b.ph == P::K) && !b.shape.affricate;
}

// PJ_LYRICS_TRACE=1: each word as dealt, its sounds with their articulation (@place, ~shape, +affricate, *trill,
// %nasal, ^non-syllabic); ' before the stressed syllable. The word's n syllables are out's last.
void traceWord(const U& whole, const std::vector<LyricSyl>& out, size_t n) {
  static const bool kTrace = knob("PJ_LYRICS_TRACE", 0) > 0;
  if (!kTrace) return;
  static const char* const kName[] = {"a", "e", "i", "o", "u", "y", "ae", "oe", "@", "I", "E", "U", "O", "V", "A", "Q", "3",
                                      "p", "t", "k", "b", "d", "g", "tS", "dZ", "m", "n", "N", "l", "r", "j", "v", "R", "w",
                                      "s", "S", "Z", "f", "z", "T", "D", "vv", "h", "_"};
  auto one = [&](P p, const puhuja::Synth::Shape& a) {
    std::string s = size_t(p) < sizeof(kName) / sizeof(*kName) ? kName[size_t(p)] : "?";
    if (a.place >= 0) s += "@" + std::to_string(int(std::lround(100 * a.place)));
    if (a.shapeAs) s += std::string("~") + kName[a.shapeAs - 1];
    if (a.affricate) s += std::string("+") + kName[a.affricate - 1];
    if (a.trill > 0) s += "*";
    if (a.nasal > 0) s += "%";
    if (a.nonSyllabic) s += "^";
    return s;
  };
  std::fprintf(stderr, "lyrics %s:", encode(whole).c_str());
  for (size_t k = out.size() - n; k < out.size(); ++k) {
    const LyricSyl& y = out[k];
    std::string t = y.stressed ? " '" : " ";
    for (size_t i = 0; i < y.onset.size(); ++i) t += one(y.onset[i], y.onsetArt[i]) + ".";
    t += "[";
    for (size_t i = 0; i < y.nucleus.size(); ++i) t += (i ? " " : "") + one(y.nucleus[i], y.nucleusArt[i]);
    t += "]";
    for (size_t i = 0; i < y.coda.size(); ++i) t += "." + one(y.coda[i], y.codaArt[i]);
    std::fprintf(stderr, "%s", t.c_str());
  }
  std::fprintf(stderr, "\n");
}

bool lexicon(const std::vector<U>& syl, LyricLang lang, std::vector<LyricSyl>* out) {
  static const bool kOn = knob("PJ_LYRICS_LEXICON", 1) > 0;
  if (!kOn) return false;
  const puhuja::Language* L = puhuja::findLanguage(lang == LyricLang::kGerman ? "de" : lang == LyricLang::kFrench ? "fr" : "it");
  if (!L) return false;
  U whole;
  for (const U& s : syl) whole += s;
  if (whole.empty()) return false;
  const std::vector<puhuja::Synth::Sound> snd = puhuja::langSounds(*L, encode(whole));
  using Sound = puhuja::Synth::Sound;
  struct G { std::vector<Sound> on, nuc, coda; bool stress = false; };
  std::vector<G> g;
  std::vector<Sound> pend;
  bool pendStress = false;
  for (const Sound& s : snd) {
    const bool vowel = lexVowel(s);
    if (vowel && s.shape.nonSyllabic && !g.empty() && pend.empty()) { g.back().nuc.push_back(s); continue; }  // (ɪ̯ ʊ̯ ɐ̯: the glide of the syllable before)
    if (!vowel) {
      pend.push_back(s);
      pendStress = pendStress || s.stress == 2;
      continue;
    }
    G x;
    // (the consonants waiting: the stress mark's place if the reader put one there; else the last one, or a pair a
    // syllable can begin with; a long one split, prepared at the end of the syllable before)
    size_t keep = pend.empty() ? 0 : 1;
    if (pend.size() >= 2 && lexOnsetPair(pend[pend.size() - 2], pend.back())) keep = 2;
    if (pend.size() >= 3 && keep == 2 && (pend[pend.size() - 3].ph == P::S || pend[pend.size() - 3].ph == P::SH) &&
        (pend[pend.size() - 2].ph == P::P || pend[pend.size() - 2].ph == P::T || pend[pend.size() - 2].ph == P::K))
      keep = 3;  // ("Strom", "strada")
    for (size_t k = 0; k < pend.size(); ++k)
      if (pend[k].stress == 2) { keep = pend.size() - k; break; }  // (the reader's onset of the stressed syllable)
    if (g.empty()) keep = pend.size();
    std::vector<Sound> on(pend.end() - long(keep), pend.end());
    if (!g.empty()) {
      g.back().coda.insert(g.back().coda.end(), pend.begin(), pend.end() - long(keep));
      if (!on.empty() && on.front().isLong && g.back().coda.empty()) {  // (a double consonant: "not-te", "Mut-ter")
        Sound c = on.front();
        c.isLong = false;
        g.back().coda.push_back(c);
        on.front().isLong = false;
      }
    }
    x.on = on;
    x.nuc = {s};
    x.stress = s.stress == 2 || pendStress;
    g.push_back(x);
    pend.clear();
    pendStress = false;
  }
  if (g.empty()) return false;
  g.back().coda.insert(g.back().coda.end(), pend.begin(), pend.end());
  if (lang == LyricLang::kItalian) {
    // 1. Single 'r' is one tap (trill = 0), only doubled 'rr' is trilled.
    const bool hasDoubleR = whole.find(decode("rr")) != U::npos;
    if (!hasDoubleR) {
      for (G& x : g) {
        for (Sound& s : x.on) if (s.ph == P::R) s.shape.trill = 0;
        for (Sound& s : x.coda) if (s.ph == P::R) s.shape.trill = 0;
      }
    }
    // 2. Honour written acute/grave accents (é, ó, à, è, ì, ò, ù) as primary stress.
    auto isAcc = [](char32_t c) {
      return c == 0xe0 || c == 0xe1 || c == 0xe8 || c == 0xe9 || c == 0xec || c == 0xed || c == 0xf2 || c == 0xf3 || c == 0xf9 || c == 0xfa;
    };
    int accIdx = -1, vIdx = 0;
    if (!whole.empty() && isAcc(whole.back())) {
      accIdx = int(g.size()) - 1;
    } else {
      for (size_t i = 0; i < whole.size(); ++i) {
        if (!roVowel(whole[i])) continue;
        if ((whole[i] == 'i' || whole[i] == 'u') && i + 1 < whole.size() && roVowel(whole[i + 1])) continue;
        if (isAcc(whole[i])) accIdx = vIdx;
        ++vIdx;
      }
    }
    if (accIdx >= 0 && accIdx < int(g.size())) {
      for (G& x : g) x.stress = false;
      g[size_t(accIdx)].stress = true;
    } else if (g.size() >= 2) {
      // 3. Truncated forms ending in -en, -or, -ar, -ir, -er (almen, amor, signor, dolor...): final stress.
      auto endsWith = [&](const char* sfx) {
        const U u = decode(sfx);
        return whole.size() >= u.size() && whole.compare(whole.size() - u.size(), u.size(), u) == 0;
      };
      const bool hasStress = std::any_of(g.begin(), g.end(), [](const G& x) { return x.stress; });
      const bool clitic = g.size() >= 3 && (endsWith("mi") || endsWith("ti") || endsWith("si") || endsWith("ci") ||
                                            endsWith("vi") || endsWith("lo") || endsWith("la") || endsWith("li") ||
                                            endsWith("le") || endsWith("ne"));
      if ((endsWith("men") || endsWith("or") || endsWith("ar") || endsWith("ir")) && whole.size() >= 4) {
        for (G& x : g) x.stress = false;
        g.back().stress = true;
      } else if (clitic) {
        for (G& x : g) x.stress = false;
        g[g.size() - 3].stress = true;
      } else if (!hasStress) {
        g[g.size() - 2].stress = true;
      }
    }
  }
  const size_t n = syl.size();
  const bool light = n == 1 && (lang == LyricLang::kGerman ? deLight() : lang == LyricLang::kFrench ? frLight() : itLight()).count(whole);
  // French: the mute e the reader drops in speech ("belle" bɛl, "chantent" ʃɑ̃t) is sung where the music gives it a
  // note ("bel-le" bɛ-lə): a written syllable more than the spoken ones takes the word's last consonants as its
  // onset and a mute e, the neutral vowel rounded half way toward ø (PJ_LYRICS_FR_E_ROUND), as French singers sing it.
  if (lang == LyricLang::kFrench && n > g.size()) {
    static const float kRound = float(knob("PJ_LYRICS_FR_E_ROUND", 0.5));
    G e;
    std::swap(e.on, g.back().coda);
    Sound v{P::Schwa, puhuja::Synth::Shape(), false, 0, false};
    if (kRound > 0) v.shape.shapeAs = static_cast<unsigned char>(1 + static_cast<int>(P::OE)), v.shape.shapeMix = kRound;
    e.nuc = {v};
    g.push_back(e);
  }
  auto put = [](const std::vector<Sound>& from, std::vector<P>* ph, std::vector<puhuja::Synth::Shape>* art) {
    for (const Sound& s : from) ph->push_back(s.ph), art->push_back(s.shape);
  };
  for (size_t k = 0; k < n; ++k) {
    LyricSyl y;
    y.wordStart = k == 0;
    y.wordEnd = k + 1 == n;
    y.light = light;
    if (k < g.size()) {
      put(g[k].on, &y.onset, &y.onsetArt);
      put(g[k].nuc, &y.nucleus, &y.nucleusArt);
      put(g[k].coda, &y.coda, &y.codaArt);
      y.stressed = g[k].stress && !light;
      if (k + 1 == n)  // (more spoken syllables than written: the rest sung on this note)
        for (size_t e = k + 1; e < g.size(); ++e) {
          put(g[e].on, &y.coda, &y.codaArt);
          put(g[e].nuc, &y.coda, &y.codaArt);
          put(g[e].coda, &y.coda, &y.codaArt);
        }
    } else {
      put({g.back().nuc.front()}, &y.nucleus, &y.nucleusArt);  // (fewer: the last vowel again)
    }
    out->push_back(y);
  }
  if (n == 1 && g.size() == 1 && !light) out->back().stressed = true;
  traceWord(whole, *out, n);
  return true;
}

// --- Latin, sung the Italian (Roman) way or the German way (lyrics.h). The word is read letter by letter with its
// neighbours across the written syllables (c before a front vowel, ti before a vowel, s between vowels, x before c),
// each sound put in the written syllable its letter stands in: before the syllable's vowel its onset, after it its
// coda. The sounds are written in IPA and read by a synth with the Italian or the German reader's settings, which
// gives each its articulation (ɲ, the affricates, ç, x, ø, ʏ, the trilled r).
//
// The Italian way: the Liber Usualis' "Rules for the proper pronunciation of liturgical Latin": e as in "red" and o
// as in "for" (PJ_LATIN_ROMAN_OPEN=0: the closer e and o); ae, oe = e; y = i; au, eu: both vowels heard in one
// syllable; c before e ae oe i y = tʃ, cc there t-tʃ, sc there ʃ, xc there k-ʃ; ch = k; g before them dʒ; gn = ɲ;
// h silent, k in mihi and nihil; j = the glide; s hard, "slightly softened" between two vowels: sung z
// (PJ_LATIN_ROMAN_S=0: s); ti before a vowel after any letter but s, t, x = tsi; th = t; x = ks, softened in ex-
// before a vowel (gz); z = dz; qu, ngu before a vowel with the glide w; double consonants both sounded.
//
// The German way (deutsche Aussprache des Lateinischen, the church choirs' of the German-speaking lands): c before
// e i y ae oe = ts ("coeli" tsøːli, "caeli" tsɛːli), cc there k-ts, sc there s-ts, xc there ks-ts; g always hard,
// gn = g-n, ng = ŋg; ch = ç, x after a o u, k at a word's start before a o u l r ("Christe", "chorus"); h sounded;
// qu = kv; s voiced before a vowel at a word's start, after a vowel and after l m n r ("Sanctus" z-, "Jesu" -z-,
// "excelsis" -lz-; not sp, st, ss; kAustrian: never voiced); ti before a vowel = tsi (as above); x = ks; z = ts;
// v = v; y = ü; ae = ɛː, oe = øː; au = aʊ, eu in one syllable ɔʏ ("eu-ge", "seu"; "De-us" is two syllables and two
// vowels), ei in one syllable aɪ ("e-lei-son"); a final b d g, and one closing a syllable before another
// consonant, unvoiced ("sub" zʊp, "ad" at); the vowels closed in an open syllable (Do-mi-nus oː i) and open in one
// a consonant closes or two consonants follow (sanctus a ʊ, terra ɛ), a mute with l or r not closing (Patrem aː),
// "non", "nos", "vos", "res", "spes" and the endings -es, -os closed and long; an unstressed final e open (ɛ), not
// the neutral vowel of speech.
//
// The stress: a written acute; else the last syllable but one when it is heavy (a diphthong, two consonants after
// its vowel), the one before it when a vowel follows its vowel (glo-ri-a, fi-li-us; not Ma-ri-a, to-ti-us) or the
// word is one of the liturgy's with a short one there (Do-mi-nus, spi-ri-tus, sae-cu-la, ho-mi-ni-bus, e-le-i-son).
struct LatinChoice {
  LatinDiction d = LatinDiction::kItalianate;
  std::string why = "no composer is known";
  bool said = false;
  bool set = false;  // (a piece's composer, or none, has been given)
};
LatinChoice& latinChoice() {
  static LatinChoice c;
  return c;
}

const std::vector<puhuja::Synth::Sound>& latinSound(const std::string& ipa, bool german) {
  struct Reading {
    std::unique_ptr<puhuja::Synth> synth;
    std::map<std::string, std::vector<puhuja::Synth::Sound>> known;
  };
  thread_local Reading r[2];
  Reading& x = r[german ? 1 : 0];
  auto it = x.known.find(ipa);
  if (it != x.known.end()) return it->second;
  if (!x.synth) {
    x.synth = std::make_unique<puhuja::Synth>(48000.0f);
    if (const puhuja::Language* L = puhuja::findLanguage(german ? "de" : "it")) puhuja::languageSetup(*L, *x.synth);
  }
  return x.known[ipa] = x.synth->ipaSounds(ipa);
}

bool laVowel(char32_t c) { return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u' || c == 'y'; }

struct LatinWord {
  U w;                    // its letters, the ligatures written out, the accents taken off
  std::vector<int> syl;   // each letter's written syllable
  std::vector<char> sep;  // a vowel with a diaeresis: not one sound with the vowel before it
  int accent = -1;        // the syllable with a written acute
  int n = 0;
  char32_t at(size_t i) const { return i < w.size() ? w[i] : 0; }
  bool same(size_t i, size_t j) const { return i < w.size() && j < w.size() && syl[i] == syl[j]; }
  // ae, oe as one sound: both in one written syllable, no diaeresis
  bool digraph(size_t i) const {
    return (at(i) == 'a' || at(i) == 'o') && at(i + 1) == 'e' && !sep[i + 1] && same(i, i + 1);
  }
  bool front(size_t i) const { return at(i) == 'e' || at(i) == 'i' || at(i) == 'y' || digraph(i); }
  // a u that is a glide: after q, after ng, after s (sua-vis), before a vowel of its syllable
  bool glideU(size_t i) const {
    if (at(i) != 'u' || i == 0 || !laVowel(at(i + 1)) || sep[i + 1] || !same(i, i + 1)) return false;
    if (w[i - 1] == 'q') return true;
    if (w[i - 1] == 'g' && i >= 2 && w[i - 2] == 'n') return true;
    return w[i - 1] == 's' && same(i - 1, i) && (w[i + 1] == 'a' || w[i + 1] == 'e');
  }
  // an i that is the glide j: before another vowel of its syllable (Ie-su, e-ius, al-le-lu-ia, gra-tias)
  bool glideI(size_t i) const {
    return at(i) == 'i' && laVowel(at(i + 1)) && at(i + 1) != 'i' && !sep[i + 1] && same(i, i + 1) && !(i > 0 && glideU(i - 1));
  }
};

LatinWord latinWord(const std::vector<U>& syl) {
  LatinWord x;
  x.n = int(syl.size());
  for (int k = 0; k < x.n; ++k)
    for (char32_t c : syl[size_t(k)]) {
      auto put = [&](char32_t l, bool sep = false) { x.w.push_back(l); x.syl.push_back(k); x.sep.push_back(sep); };
      switch (c) {
        case 0xe6: put('a'); put('e'); break;
        case 0x1fd: put('a'); put('e'); x.accent = k; break;
        case 0x153: put('o'); put('e'); break;
        case 0xe1: put('a'); x.accent = k; break;
        case 0xe9: put('e'); x.accent = k; break;
        case 0xed: put('i'); x.accent = k; break;
        case 0xf3: put('o'); x.accent = k; break;
        case 0xfa: put('u'); x.accent = k; break;
        case 0xfd: put('y'); x.accent = k; break;
        case 0xe0: case 0xe2: case 0xe3: put('a'); break;
        case 0xe8: case 0xea: put('e'); break;
        case 0xec: case 0xee: put('i'); break;
        case 0xf2: case 0xf4: case 0xf5: put('o'); break;
        case 0xf9: case 0xfb: put('u'); break;
        case 0xe4: put('a', true); break;
        case 0xeb: put('e', true); break;
        case 0xef: put('i', true); break;
        case 0xf6: put('o', true); break;
        case 0xfc: put('u', true); break;
        case 0xff: put('y', true); break;
        case 'w': put('v'); break;
        default: if (c < 0x80) put(c); break;
      }
    }
  // (Is-ra-el, Mi-cha-el, Ra-pha-el, written with the a and the e in one syllable: still two vowels)
  const size_t m = x.w.size();
  if (m >= 4 && x.w[m - 3] == 'a' && x.w[m - 2] == 'e' && x.w[m - 1] == 'l') x.sep[m - 2] = 1;
  return x;
}

bool laHas(const U& w, size_t at, const char* t) { return starts(w, at, t); }
bool laIs(const U& w, std::initializer_list<const char*> ws) {
  for (const char* t : ws)
    if (w.size() == std::strlen(t) && starts(w, 0, t)) return true;
  return false;
}

// The stressed syllable of a word of three or more (see above). nuc: where each syllable's vowel begins and ends.
int latinStress(const LatinWord& x, const std::vector<size_t>& nucAt, const std::vector<size_t>& nucEnd) {
  const int n = x.n;
  if (x.accent >= 0) return x.accent;
  if (n <= 2) return 0;
  const U& w = x.w;
  const int pen = n - 2;
  const size_t pv = nucAt[size_t(pen)], pe = nucEnd[size_t(pen)];
  if (pv >= w.size()) return pen;
  // (short there, by the word: when the score divides it into its usual count of syllables)
  for (const auto& [t, count] : {std::pair<const char*, int>{"eleison", 4}, {"benedicite", 5}, {"benedic", 3}, {"crederis", 3}, {"subveni", 3},
                                 {"jerusalem", 4}, {"ierusalem", 4}, {"hierusalem", 4}, {"quemadmodum", 4}})
    if (n == count && laIs(w, {t})) return n - 3;
  // (a vowel before a vowel long all the same)
  for (const char* t : {"maria", "sophi", "messia", "elia", "isaia", "jeremia", "ieremia", "zacharia", "tobia", "totius", "illius", "ipsius",
                        "unius", "solius", "diei", "kyrieleison"})
    if (laHas(w, 0, t)) return pen;
  if (pe - pv >= 2) return pen;  // (ae, oe, au, eu)
  // the consonants between the vowel and the next
  int cons = 0;
  size_t j = pe;
  for (; j < w.size(); ++j) {
    const char32_t c = w[j];
    if (laVowel(c) && !x.glideU(j) && !x.glideI(j)) break;
    if (x.glideU(j)) continue;                                                       // (qu: one consonant)
    if (x.glideI(j)) { cons += 2; continue; }                                         // (e-ius: the j long)
    if (c == 'h') continue;  // (ch, ph, th one consonant; an h alone none: mi-hi)
    if (c == 'x' || c == 'z') { cons += 2; continue; }
    if ((c == 'l' || c == 'r') && j > pe && std::strchr("bpdtgcf", int(w[j - 1])) && cons == 1) continue;  // (a mute with l or r)
    ++cons;
  }
  if (j >= w.size()) return pen;  // (cannot be: a syllable follows)
  if (cons >= 2) return pen;
  if (cons == 0) return n - 3;
  const U tail = w.substr(pv);
  bool shortPen = false;
  for (const char* t : {"ibus", "imus", "umus", "ulus", "ulum", "ula", "uli", "ulo", "ulis", "ulos", "ulae", "ulam", "ulas", "icus", "ica",
                        "icum", "icam", "ici", "ico", "icae", "icis", "icos", "icas", "idus", "ida", "idum", "idi", "ido", "idam", "idae",
                        "ilis", "ile", "ili", "ilem", "iter", "itur"})
    shortPen = shortPen || (tail.size() == std::strlen(t) && starts(tail, 0, t));
  if (shortPen)  // (a long i there all the same)
    for (const char* t : {"amic", "inimic", "pudic", "mendic", "benedic", "maledic", "praedic", "dic", "audi", "senti", "dormi", "custodi", "gentil",
                          "civil", "viril", "subtil", "hostil", "ovil", "sedil", "cubil", "largit"})
      if (laHas(w, 0, t) && std::strlen(t) + 3 >= w.size()) shortPen = false;
  if (!shortPen)
    for (const char* t : {"domin", "homin", "virgin", "nomin", "lumin", "sanguin", "carmin", "termin", "crimin", "semin", "flumin", "numin",
                          "ordin", "imagin", "origin", "femin", "germin", "culmin", "spirit", "exercit", "paraclit", "unigenit", "genit",
                          "primogenit", "merit", "debit", "dexter", "uter", "viscer", "oper", "muner", "vulner", "sider", "sceler", "funer",
                          "gener", "oner", "pauper", "miser", "prosper", "liber", "tener", "asper", "numer", "vesper", "lucifer", "iter",
                          "angel", "archangel", "apostol", "diabol", "cherub", "seraph", "martyr", "arbor", "tempor", "corpor", "pector",
                          "memor", "anim", "lacrim", "lacrym", "maxim", "optim", "ultim", "proxim", "minim", "altissim", "sanctissim",
                          "omnipot", "suscip", "accip", "recip", "excip", "respic", "aspic", "despic", "erip", "effic", "perfic", "credid",
                          "tradid", "perdid", "reddid", "sabbat", "simil", "humil", "facil", "nobil", "psallit", "plaudit", "tollit",
                          "surgit", "quaerit", "credit", "dicit", "accipit", "comedit", "bibit", "currit", "sumit", "catholic", "apostolic",
                          "unic", "cantic", "public", "dominic", "angelic", "mirabil", "laudabil", "terribil", "admirabil", "incessabil",
                          "visibil", "amabil", "venerabil", "stabil", "trinit", "unit", "verit", "carit", "charit", "bonit",
                          "sanctit", "posit"}) {
      const size_t len = std::strlen(t);
      // (the stem's last vowel is this one)
      if (laHas(w, 0, t) && pv < len) {
        bool last = true;
        for (size_t q = pe; q < len; ++q) last = last && !laVowel(w[q]);
        if (last) shortPen = true;
      }
    }
  return shortPen ? n - 3 : pen;
}

void latin(const std::vector<U>& sylIn, LatinDiction diction, std::vector<LyricSyl>* out) {
  static const bool kRomanOpen = knob("PJ_LATIN_ROMAN_OPEN", 1) > 0, kRomanSoftS = knob("PJ_LATIN_ROMAN_S", 1) > 0;
  const bool de = diction != LatinDiction::kItalianate, voicedS = diction == LatinDiction::kGerman;
  const LatinWord x = latinWord(sylIn);
  const U& w = x.w;
  const int n = x.n;
  struct Part { std::vector<std::string> on, nuc, coda; };
  std::vector<Part> part(size_t(n), Part{});
  std::vector<size_t> nucAt(size_t(n), w.size()), nucEnd(size_t(n), w.size());
  auto in = [](char32_t c, const char* set) { return c && c < 0x80 && std::strchr(set, int(c)) != nullptr; };
  const bool mihi = laHas(w, 0, "mihi") || laHas(w, 0, "nihil");
  // A consonant at i: its sounds put to o, the letters it takes returned.
  auto cons = [&](size_t i, bool onset, std::vector<std::string>* o) -> size_t {
    const char32_t c = w[i], prev = i > 0 ? w[i - 1] : 0, nx = x.at(i + 1);
    auto put = [&](std::initializer_list<const char*> ph) { for (const char* p : ph) o->push_back(p); };
    const char* glide = de ? "v" : "w";
    const bool unvoice = de && !onset && !laVowel(nx);  // (German: a closing b d g)
    switch (c) {
      case 'c':
        if (nx == 'h') {
          const char32_t after = x.at(i + 2);
          if (!de) put({"k"});
          else if (i == 0 && !(after == 'e' || after == 'i' || after == 'y')) put({"k"});
          else if (in(prev, "aou")) put({"x"});
          else put({"\xc3\xa7"});
          return 2;
        }
        if (x.front(i + 1)) {
          if (de) put({"t", "s"});
          else if (prev == 's' || prev == 'x') put({"\xca\x83"});
          else put({"t\xcd\xa1\xca\x83"});
          return 1;
        }
        if (nx == 'c' && x.front(i + 2)) { put({de ? "k" : "t"}); return 1; }
        put({"k"});
        return nx == 'c' && x.same(i, i + 1) ? 2 : 1;
      case 'q':
        put({"k"});
        if (x.glideU(i + 1)) { put({glide}); return 2; }
        return 1;
      case 'g':
        if (nx == 'n' && !de) { put({"\xc9\xb2"}); return x.same(i, i + 1) ? 2 : 1; }
        if (x.glideU(i + 1)) { put({"g", glide}); return 2; }
        if (!de && x.front(i + 1)) { put({"d\xcd\xa1\xca\x92"}); return 1; }
        if (!de && nx == 'g' && x.front(i + 2)) { put({"d"}); return 1; }
        put({unvoice && !in(nx, "lrn") ? "k" : "g"});
        return nx == 'g' && x.same(i, i + 1) ? 2 : 1;
      case 'h':
        if (in(prev, "cptr") && i > 0) return 1;  // (ch, ph, th, rh across a division)
        if (!de) { if (mihi && i == 2) put({"k"}); }
        else if (onset) put({"h"});
        return 1;
      case 's': {
        if (!de && nx == 'c' && x.front(i + 2)) {  // (sc before a front vowel: ʃ, long when the division splits it)
          if (!x.same(i, i + 1)) put({"\xca\x83"});
          return 1;
        }
        if (x.glideU(i + 1)) { put({"s", glide}); return 2; }
        const bool beforeVowel = laVowel(nx);
        bool z = false;
        if (de) z = voicedS && beforeVowel && (i == 0 || laVowel(prev) || in(prev, "lmnr"));
        else z = kRomanSoftS && beforeVowel && i > 0 && laVowel(prev);
        put({z ? "z" : "s"});
        return nx == 's' && x.same(i, i + 1) ? 2 : 1;
      }
      case 't':
        if (nx == 'h') { put({"t"}); return 2; }
        if (nx == 'i' && laVowel(x.at(i + 2)) && !x.sep[i + 2] && i > 0 && !in(prev, "stx") && !laHas(w, 0, "totius")) {
          if (de) put({"t", "s"});
          else put({"t\xcd\xa1s"});
          return 1;
        }
        put({"t"});
        return nx == 't' && x.same(i, i + 1) ? 2 : 1;
      case 'x':
        if (!de && nx == 'c' && x.front(i + 2)) { put({"k"}); return 1; }
        if (!de && i == 1 && w[0] == 'e' && (laVowel(nx) || nx == 'h')) { put({"g", "z"}); return 1; }
        put({"k", "s"});
        return 1;
      case 'z':
        if (de) put({"t", "s"});
        else put({"d\xcd\xa1z"});
        return nx == 'z' && x.same(i, i + 1) ? 2 : 1;
      case 'n': {
        if (!de && prev == 'g' && i > 0 && !x.same(i - 1, i)) { put({"\xc9\xb2"}); return 1; }
        const bool hardC = nx == 'c' && !x.front(i + 2) && (!de || x.at(i + 2) != 'h');
        const bool hardG = nx == 'g' && (de || !x.front(i + 2));
        put({nx == 'q' || nx == 'x' || hardC || hardG ? "\xc5\x8b" : "n"});
        return nx == 'n' && x.same(i, i + 1) ? 2 : 1;
      }
      case 'p':
        if (nx == 'h') { put({"f"}); return 2; }
        put({"p"});
        return nx == 'p' && x.same(i, i + 1) ? 2 : 1;
      case 'r':
        put({"r"});
        return (nx == 'h' || nx == 'r') && x.same(i, i + 1) ? 2 : 1;
      case 'b': put({unvoice && !in(nx, "lr") ? "p" : "b"}); return nx == 'b' && x.same(i, i + 1) ? 2 : 1;
      case 'd': put({unvoice && nx != 'r' ? "t" : "d"}); return nx == 'd' && x.same(i, i + 1) ? 2 : 1;
      case 'f': put({"f"}); return nx == 'f' && x.same(i, i + 1) ? 2 : 1;
      case 'j': put({"j"}); return 1;
      case 'k': put({"k"}); return 1;
      case 'l': put({"l"}); return nx == 'l' && x.same(i, i + 1) ? 2 : 1;
      case 'm': put({"m"}); return nx == 'm' && x.same(i, i + 1) ? 2 : 1;
      case 'v': put({"v"}); return 1;
      default: return 1;
    }
  };
  // German: whether the vowel ending before j stands in a closed syllable (see above).
  auto closed = [&](size_t j) {
    const char32_t c1 = x.at(j), c2 = x.at(j + 1), c3 = x.at(j + 2);
    if (!c1 || laVowel(c1)) return false;
    if (c1 == 'x' || c1 == 'z') return true;
    if (!c2) return true;
    if (c1 == 'h') return false;
    if (laVowel(c2)) return false;
    if (c2 == 'h' && in(c1, "cptr")) return !(c3 && laVowel(c3)) && !(c3 && in(c3, "lr"));
    if (in(c1, "bpdtgcf") && in(c2, "lr") && laVowel(c3)) return false;
    return true;
  };
  auto vowel = [&](char32_t c, bool shut) -> const char* {
    if (!de) {
      switch (c) {
        case 'a': return "a";
        case 'e': return kRomanOpen ? "\xc9\x9b" : "e";
        case 'o': return kRomanOpen ? "\xc9\x94" : "o";
        case 'u': return "u";
        default: return "i";
      }
    }
    switch (c) {
      case 'a': return "a";
      case 'e': return shut ? "\xc9\x9b" : "e";
      case 'o': return shut ? "\xc9\x94" : "o";
      case 'u': return shut ? "\xca\x8a" : "u";
      case 'y': return shut ? "\xca\x8f" : "y";
      default: return shut ? "\xc9\xaa" : "i";
    }
  };
  const bool longOne = n == 1 && laIs(w, {"non", "nos", "vos", "res", "spes"});
  size_t i = 0;
  for (int k = 0; k < n; ++k) {
    Part& p = part[size_t(k)];
    size_t e = i;
    while (e < w.size() && x.syl[e] == k) ++e;
    while (i < e && (!laVowel(w[i]) || x.glideU(i) || x.glideI(i) || (w[i] == 'i' && x.at(i + 1) == 'i' && x.same(i, i + 1)))) {
      if (x.glideI(i)) { p.on.push_back("j"); ++i; }
      else if (laVowel(w[i])) ++i;  // (ii: one i; a glide u its consonant took)
      else i += cons(i, true, &p.on);
    }
    if (i >= e) { p.nuc.push_back("\xc9\x99"); i = e; continue; }  // (no vowel written: the neutral one)
    nucAt[size_t(k)] = i;
    const char32_t a = w[i], b = i + 1 < e && laVowel(w[i + 1]) && !x.sep[i + 1] ? w[i + 1] : 0;
    size_t len = b ? 2 : 1;
    if (x.digraph(i)) {
      p.nuc.push_back(a == 'a' ? (de ? "\xc9\x9b" : vowel('e', false)) : (de ? "\xc3\xb8" : vowel('e', false)));
    } else if (a == 'a' && b == 'u') {
      p.nuc = {"a", de ? "\xca\x8a\xcc\xaf" : "u\xcc\xaf"};
    } else if (a == 'e' && b == 'u') {
      if (de) p.nuc = {"\xc9\x94", "\xca\x8f\xcc\xaf"};
      else p.nuc = {vowel('e', false), "u\xcc\xaf"};
    } else if (a == 'e' && b == 'i') {
      if (de) p.nuc = {"a", "\xc9\xaa\xcc\xaf"};
      else p.nuc = {vowel('e', false), "i\xcc\xaf"};
    } else if (a == 'u' && b == 'i') {
      p.nuc = {"u", "i\xcc\xaf"};
    } else {
      size_t end = i + len;
      while (end < e && laVowel(w[end])) ++end;
      bool shut = closed(end);
      if (de && !b) {
        if (longOne) shut = false;
        if (n > 1 && k + 1 == n && end + 1 == w.size() && w[end] == 's' && (a == 'e' || a == 'o')) shut = false;  // (-es, -os)
        if (n > 1 && k + 1 == n && end == w.size() && a == 'e') shut = true;                                     // (a final e)
      }
      p.nuc.push_back(vowel(a, shut));
      if (b) p.nuc.push_back(vowel(b, shut));
    }
    i += len;
    while (i < e && laVowel(w[i])) ++i;
    nucEnd[size_t(k)] = i;
    while (i < e) {
      if (laVowel(w[i])) ++i;
      else i += cons(i, false, &p.coda);
    }
    i = e;
  }
  const int stress = latinStress(x, nucAt, nucEnd);
  const bool light = n == 1 && laIs(w, {"et", "in", "ad", "de", "ex", "e", "a", "ab", "cum", "per", "pro", "sub", "ut", "sed", "nec", "aut", "vel", "ac", "at", "si"});
  for (int k = 0; k < n; ++k) {
    LyricSyl y;
    y.wordStart = k == 0;
    y.wordEnd = k + 1 == n;
    y.light = light;
    y.stressed = !light && k == stress;
    auto put = [&](const std::vector<std::string>& from, std::vector<P>* ph, std::vector<puhuja::Synth::Shape>* art) {
      for (const std::string& t : from)
        for (const puhuja::Synth::Sound& s : latinSound(t, de)) ph->push_back(s.ph), art->push_back(s.shape);
    };
    put(part[size_t(k)].on, &y.onset, &y.onsetArt);
    put(part[size_t(k)].nuc, &y.nucleus, &y.nucleusArt);
    put(part[size_t(k)].coda, &y.coda, &y.codaArt);
    if (y.nucleus.empty()) y.nucleus = {P::Schwa}, y.nucleusArt = {puhuja::Synth::Shape()};
    out->push_back(y);
  }
  U whole;
  for (const U& s : sylIn) whole += s;
  traceWord(whole, *out, size_t(n));
}

}  // namespace

// --- Which Latin (lyrics.h).
LatinDiction latinDictionFor(const std::string& composer, std::string* why) {
  // (the name's first line, its words in lower case)
  std::string name = composer.substr(0, composer.find('\n'));
  while (!name.empty() && (name.back() == ' ' || name.back() == '\r' || name.back() == '\t')) name.pop_back();
  std::string low;
  for (char c : name) low.push_back(char(std::tolower(uint8_t(c))));
  std::set<std::string> words;
  std::string cur;
  for (size_t i = 0; i <= low.size(); ++i) {
    const uint8_t c = i < low.size() ? uint8_t(low[i]) : 0;
    if ((c >= 'a' && c <= 'z') || c >= 0x80) cur.push_back(char(c));
    else { if (!cur.empty()) words.insert(cur); cur.clear(); }
  }
  auto any = [&](std::initializer_list<const char*> ns) {
    for (const char* n : ns)
      if (words.count(n)) return true;
    return false;
  };
  auto say = [&](const std::string& s) { if (why) *why = s; };
  if (words.empty()) { say("no composer is known"); return LatinDiction::kItalianate; }
  // (their Latin written in Italy, for Roman and Milanese choirs)
  if (any({"handel", "h\xc3\xa4ndel", "haendel", "hasse"}) || low.find("johann christian") != std::string::npos || low.find("j. c. bach") != std::string::npos ||
      low.find("j.c. bach") != std::string::npos || low.find("jc bach") != std::string::npos || any({"ferrari"})) {
    say("its composer (" + name + ") wrote his Latin for Italian choirs");
    return LatinDiction::kItalianate;
  }
  if (any({"sch\xc3\xbctz", "schutz", "schuetz", "praetorius", "schein", "scheidt", "hassler", "ha\xc3\x9fler", "lechner", "senfl", "aichinger", "eccard",
           "hammerschmidt", "rosenm\xc3\xbcller", "buxtehude", "pachelbel", "kuhnau", "telemann", "bach", "zelenka", "heinichen", "fux", "biber",
           "kerll", "froberger", "muffat", "graun", "st\xc3\xb6lzel", "stolzel", "haydn", "mozart", "beethoven", "schubert", "hummel", "weber",
           "diabelli", "eybler", "s\xc3\xbcssmayr", "sussmayr", "s\xc3\xbc\xc3\x9fmayr", "albrechtsberger", "vogler", "vanhal", "dittersdorf",
           "neukomm", "sechter", "seyfried", "mendelssohn", "schumann", "brahms", "bruckner", "rheinberger", "reger", "wagner", "wolf", "mahler",
           "strauss", "strau\xc3\x9f", "faist", "herzogenberg", "cornelius", "lachner", "silcher", "kempter", "f\xc3\xbchrer", "fuhrer", "gruber",
           "goller", "griesbacher", "mitterer", "witt", "haller", "stehle", "filke", "brosig", "schnabel", "aiblinger", "ett", "hauptmann",
           "nicolai", "spohr", "loewe", "bruch", "humperdinck", "pfitzner", "distler", "pepping", "hindemith", "orff", "schmidt", "sch\xc3\xb6nberg",
           "schoenberg", "webern", "kaminski", "heiller", "kropfreiter", "planyavsky", "doppelbauer", "herbeck", "habert", "kalliwoda", "czerny",
           "bernhard", "homilius", "naumann", "danzi", "krommer", "drobisch", "molitor", "schiedermayr", "preindl"})) {
    say("its composer (" + name + ") wrote for the choirs of the German-speaking lands");
    return LatinDiction::kGerman;
  }
  if (any({"charpentier", "lully", "rameau", "couperin", "campra", "delalande", "lalande", "mont", "berlioz", "gounod", "franck", "faur\xc3\xa9", "faure",
           "sa\xc3\xabns", "saens", "delibes", "bizet", "dubois", "gigout", "bo\xc3\xabllmann", "boellmann", "bouzignac"})) {
    say("its composer (" + name + ") is of France, whose own Latin is not built: the Italian way in its place");
    return LatinDiction::kItalianate;
  }
  say("its composer (" + name + ") is not of the German-speaking lands");
  return LatinDiction::kItalianate;
}

void setLatinComposer(const std::string& composer) {
  LatinChoice& c = latinChoice();
  c.said = false;
  c.set = true;
  c.d = latinDictionFor(composer, &c.why);
  // PJ_SINGER_LATIN: it (roman, italian), de (german), at (austrian: the German way, the s never voiced)
  if (const char* e = std::getenv("PJ_SINGER_LATIN")) {
    std::string v;
    for (const char* q = e; *q; ++q) v.push_back(char(std::tolower(uint8_t(*q))));
    const bool it = v == "it" || v == "roman" || v == "italian", ger = v == "de" || v == "german", at = v == "at" || v == "austrian";
    if (it || ger || at) {
      c.d = it ? LatinDiction::kItalianate : ger ? LatinDiction::kGerman : LatinDiction::kAustrian;
      c.why = std::string("PJ_SINGER_LATIN=") + e;
    }
  }
}

LatinDiction latinDiction() {
  if (!latinChoice().set) setLatinComposer("");  // (no piece read yet: the knob, or the Italian way)
  return latinChoice().d;
}

void sayLatinDiction() {
  const LatinDiction d = latinDiction();
  LatinChoice& c = latinChoice();
  if (c.said) return;
  c.said = true;
  const bool forced = c.why.compare(0, 16, "PJ_SINGER_LATIN=") == 0;
  std::fprintf(stderr, "  (Latin sung the %s way: %s%s)\n",
               d == LatinDiction::kItalianate ? "Italian (Roman)" : d == LatinDiction::kGerman ? "German" : "German (its s never voiced, as in Austria)",
               c.why.c_str(), forced ? "" : "; PJ_SINGER_LATIN=it or de to choose");
}

const char* lyricLanguageName(LyricLang l) {
  switch (l) {
    case LyricLang::kGerman: return "German";
    case LyricLang::kEnglish: return "English";
    case LyricLang::kItalian: return "Italian";
    case LyricLang::kLatin: return "Latin";
    case LyricLang::kFrench: return "French";
    case LyricLang::kSpanish: return "Spanish (Latin American)";
    case LyricLang::kSpanishSpain: return "Spanish (Castilian)";
    case LyricLang::kPortuguese: return "Portuguese (Brazilian)";
    case LyricLang::kPortuguesePortugal: return "Portuguese (European)";
    case LyricLang::kHindi: return "Hindi";
    case LyricLang::kRussian: return "Russian";
    case LyricLang::kChurchSlavonic: return "Church Slavonic";
    case LyricLang::kArabic: return "Arabic (Egyptian)";
    case LyricLang::kArabicFusha: return "Arabic (classical)";
    case LyricLang::kArabicLevantine: return "Arabic (Levantine)";
    case LyricLang::kFinnish: return "Finnish";
    case LyricLang::kEstonian: return "Estonian";
    case LyricLang::kZulu: return "isiZulu";
    case LyricLang::kXhosa: return "isiXhosa";
    case LyricLang::kSotho: return "Sesotho";
    case LyricLang::kSwahili: return "Kiswahili";
    case LyricLang::kMandarin: return "Mandarin";
    case LyricLang::kJapanese: return "Japanese";
    case LyricLang::kBambara: return "Bambara";
    case LyricLang::kYoruba: return "Yoruba";
    case LyricLang::kWolof: return "Wolof";
  }
  return "?";
}

LyricLang guessLyricLanguage(const std::vector<std::string>& texts) {
  if (LyricLang w; westAfricanGuess(texts, &w)) return w;  // (Bambara, Yoruba by their own letters ɛ ɔ ɲ ŋ, ẹ ọ, or their words: lyrics_westafrican.h; before the readers that take a dotted ṣ)
  if (mandarinWords(texts, nullptr, true)) return LyricLang::kMandarin;  // (Chinese characters without kana, pinyin with its tones: lyrics_zh.h; first: these are certain)
  if (hindiGuess(texts, -1)) return LyricLang::kHindi;  // (Devanagari, IAST, sargam, the words of a piece with a raga: lyrics_hindi.h)
  if (LyricLang ar; arabicGuess(texts, &ar)) return ar;  // (Arabic script, or romanised by its song words: lyrics_arabic.h)
  if (japaneseWords(texts)) return LyricLang::kJapanese;  // (kana, or rÅmaji by its syllables and function words: lyrics_ja.h)
  if (mandarinWords(texts)) return LyricLang::kMandarin;  // (plain pinyin by its spellings: lyrics_zh.h)
  std::string all = " ";
  for (const std::string& t : texts) {
    std::string s = t;
    while (!s.empty() && (s.back() == '-' || s.back() == '_')) s.pop_back();
    all += s;
    all += t.empty() || t.back() != '-' ? " " : "";
  }
  std::string low;
  for (char c : all)
    if (!std::strchr(",.;:!?", c) || !c) low.push_back(char(std::tolower(uint8_t(c))));  // ("Dei," is "dei")
  auto count = [&](std::initializer_list<const char*> ws) {
    int n = 0;
    for (const char* w : ws)
      for (size_t at = low.find(w); at != std::string::npos; at = low.find(w, at + 1)) ++n;
    return n;
  };
  const int de = count({" und ", " ich ", " der ", " die ", " das ", " nicht ", " ist ", " mein", " dich ", " mich ", " sch", "\xc3\xa4", "\xc3\xb6", "\xc3\xbc", "\xc3\x9f",
                        " in ", " im ", " zu ", " von ", " mit ", " ein ", " den ", " dem ", " wir ", " wie ", " auf "});
  const int en = count({" the ", " and ", " you ", " my ", " of ", " is ", " with ", " that ", " thy ", " thee ", " love ", " in ", " to ", " for ",
                        " his ", " we ", " i ", " a "});
  const int fr = count({" le ", " la ", " les ", " et ", " je ", " de ", " des ", " est ", " mon ", " qui ", "\xc3\xa9", "\xc3\xa8", "\xc3\xaa", "\xc3\xa7"});
  const int it = count({" il ", " che ", " di ", " non ", " per ", " mio ", " sei ", " amor", " cor ", " del ", " della ", " nel ", " con ", " una ",
                        " gli ", " io ", "zione ", "\xc3\xa0 ", "\xc3\xb2 ", "\xc3\xb9 ", " \xc3\xa8 ", " pi\xc3\xb9 ", " perch", " mi ", " ti ", " ma ",
                        " lo ", " un ", " al ", " da ", " e ", " ed ", " mia ", " senza ", " ogni ", " ben ", " voi ", " noi ", " quest", " quell",
                        " cuor", " core ", " in ", " a ", " o "});
  // (Latin: the liturgy's words, Kyrie eleison among them, and the endings -ae, -um, -us, -ibus, -orum; "in", "non", "per"
  // are other languages' too and count for both)
  const int la = count({" et ", " in ", " est ", " domin", " dei ", " deus", " deo ", " deum ", " sanct", " gloria in ", " gloria patri", " gloriam",
                        " nobis", " qui ", "ae ", "um ", " non ", " per ", " kyrie", " eleison", " christe", " christum", " christi ", " agnus",
                        " pacem", " gratia", " tecum", " benedict", " mundi", " peccata ", " miserere", " patrem", " patris", " fili",
                        " spiritu", " coel", " cael", " excelsis", " sabaoth", " laudamus", " requiem", " aetern", " tibi ", " pro ", " cum ",
                        " sunt ", "ibus ", "orum ", " mater ", " lux ", " eis ", " magnificat", " quoniam ", " sicut ", " saecul", " omn",
                        " ave maria", " ave verum", " salutaris", " hostia", " panis ", " stabat", " tantum", " ergo ", " veni ", " corpus ",
                        " natum ", " lacrimosa", " jubilate", " iubilate", " laudate", " cantate", " exsultate", " dixit", " meus", " meum",
                        " tuum", " tuam", " ejus", " eius", " quia ", " quod ", " sed ", " autem", " enim ", " ut ", " ex ", " sine ", " nunc ",
                        " semper ", " hodie", " ecce ", " ego ", " nos ", " vos ", " hic ", " haec ", " hoc ", " erat ", " esse ", "us "}) -
                 count({"ous ", "aus ", " us ", " jesus ", " thus ", " plus "});
  int best = de;
  LyricLang l = LyricLang::kGerman;
  if (en > best) { best = en; l = LyricLang::kEnglish; }
  if (fr > best) { best = fr; l = LyricLang::kFrench; }
  if (it > best) { best = it; l = LyricLang::kItalian; }
  if (la > best && la > fr) { best = la; l = LyricLang::kLatin; }
  if (best == 0) l = LyricLang::kEnglish;
  if (const LyricLang b = bantuGuess(low, l, best); lyricBantu(b)) return b;  // (Zulu, Xhosa, Sotho, Swahili by two words of theirs alone: lyrics_bantu.h)
  if (LyricLang ru; russianGuess(texts, best, &ru)) return ru;  // (Russian, Church Slavonic; Cyrillic or transliterated: lyrics_russian.h)
  // (Spanish or Portuguese, if the words are: lyrics_iberian.h; Zulu, Xhosa, Sotho or Swahili: lyrics_bantu.h)
  if (const LyricLang f = lyricFinnicGuess(low, l, best); lyricFinnic(f)) return f;  // (Finnish, Estonian: lyrics_finnic.h)
  if (hindiGuess(texts, best)) return LyricLang::kHindi;  // (romanised Hindi by the songs' words: lyrics_hindi.h)
  return bantuGuess(low, iberianGuess(low, l, best), best);
}

std::vector<LyricSyl> lyricSyllables(const std::vector<std::string>& texts, LyricLang lang) {
  if (lyricWestAfrican(lang)) return westAfricanSyllables(texts, lang);  // (Bambara, Yoruba, Wolof: lyrics_westafrican.h)
  if (lyricArabic(lang)) return arabicSyllables(texts, lang);  // (Arabic: lyrics_arabic.h)
  if (lyricRussian(lang)) return russianSyllables(texts, lang);  // (Russian, Church Slavonic: lyrics_russian.h)
  if (lyricIberian(lang)) return iberianSyllables(texts, lang);  // (Spanish, Portuguese: lyrics_iberian.h)
  if (lang == LyricLang::kHindi) return hindiSyllables(texts);  // (Hindi, Braj, sargam, tarana: lyrics_hindi.h)
  if (lyricFinnic(lang)) return finnicSyllables(texts, lang);  // (Finnish, Estonian: lyrics_finnic.h)
  if (lyricBantu(lang)) return bantuSyllables(texts, lang);  // (Zulu, Xhosa, Sotho, Swahili: lyrics_bantu.h)
  if (lang == LyricLang::kJapanese) return japaneseSyllables(texts);  // (lyrics_ja.h)
  if (lang == LyricLang::kMandarin) return mandarinSyllables(texts);  // (lyrics_zh.h)
  std::vector<LyricSyl> out;
  out.reserve(texts.size());
  // A word: the syllables up to one that does not go on ("-"). An elision ("_") is two syllables on one note:
  // the second's sounds follow the first's vowel.
  std::vector<U> word;
  std::vector<size_t> wordNotes;  // (the texts they came from)
  std::vector<std::vector<U>> pieces(texts.size());
  for (size_t i = 0; i < texts.size(); ++i) {
    std::string t = texts[i];
    U u = decode(t);
    U cur;
    for (char32_t c : u) {
      if (c == '_' || c == 0x203f) { pieces[i].push_back(cur); cur.clear(); }
      else cur.push_back(c);
    }
    pieces[i].push_back(cur);
  }
  std::vector<LyricSyl> done(texts.size());
  auto flush = [&]() {
    if (word.empty()) return;
    std::vector<U> syl;
    for (const U& w : word) syl.push_back(letters(w));
    std::vector<LyricSyl> got;
    if ((lang == LyricLang::kGerman || lang == LyricLang::kItalian || lang == LyricLang::kFrench) && lexicon(syl, lang, &got)) {}
    else if (lang == LyricLang::kGerman) german(syl, &got);
    else if (lang == LyricLang::kEnglish) english(syl, &got);
    else if (lang == LyricLang::kLatin && knob("PJ_LYRICS_LATIN", 1) > 0) latin(syl, latinDiction(), &got);
    else romance(syl, lang, &got);
    for (size_t k = 0; k < got.size() && k < wordNotes.size(); ++k) {
      LyricSyl& d = done[wordNotes[k]];
      if (d.nucleus.empty()) { d = got[k]; d.text = texts[wordNotes[k]]; }
      else {  // (an elision: this word's first syllable after the note's first)
        // (the articulations kept beside, each list as long as its phonemes: a part without them the phonemes' own)
        auto arts = [](const std::vector<P>& ph, const std::vector<puhuja::Synth::Shape>& a) {
          return a.size() == ph.size() ? a : std::vector<puhuja::Synth::Shape>(ph.size());
        };
        const bool any = !d.codaArt.empty() || !got[k].onsetArt.empty() || !got[k].nucleusArt.empty() || !got[k].codaArt.empty();
        std::vector<puhuja::Synth::Shape> art;
        if (any) {
          art = arts(d.coda, d.codaArt);
          for (auto [ph, a] : {std::pair{&got[k].onset, &got[k].onsetArt}, {&got[k].nucleus, &got[k].nucleusArt}, {&got[k].coda, &got[k].codaArt}}) {
            const auto x = arts(*ph, *a);
            art.insert(art.end(), x.begin(), x.end());
          }
        }
        d.coda.insert(d.coda.end(), got[k].onset.begin(), got[k].onset.end());
        d.coda.insert(d.coda.end(), got[k].nucleus.begin(), got[k].nucleus.end());
        d.coda.insert(d.coda.end(), got[k].coda.begin(), got[k].coda.end());
        d.codaArt = art;
      }
    }
    word.clear();
    wordNotes.clear();
  };
  for (size_t i = 0; i < texts.size(); ++i) {
    for (size_t pc = 0; pc < pieces[i].size(); ++pc) {
      U p = pieces[i][pc];
      const bool goesOn = pc + 1 == pieces[i].size() && !p.empty() && p.back() == '-';
      while (!p.empty() && p.back() == '-') p.pop_back();
      while (!p.empty() && p.front() == '-') p.erase(p.begin());
      if (letters(p).empty()) continue;  // (a dash, an extender's mark: no syllable, the word goes on)
      word.push_back(p);
      wordNotes.push_back(i);
      if (!goesOn) flush();
    }
  }
  flush();
  // Italian's doubled consonants, and Latin's the Italian way ("not-te", "ter-ra", "bel-la"; "double consonants both
  // sounded"): the syllable before closes early on the consonant and holds it into the next note, as Finnish's long
  // consonants are sung (lyrics_finnic.h). They had a single consonant's 70 ms, and "note" and "notte" were sung
  // alike. A stop's closure is held PJ_LYRICS_IT_GEM_STOP_MS, 150, another consonant PJ_LYRICS_IT_GEM_MS, 110 (the
  // singer lets it take 0.45 of the vowel's time at most); 0: the 70 ms.
  if (lang == LyricLang::kItalian || (lang == LyricLang::kLatin && latinDiction() == LatinDiction::kItalianate)) {
    static const float kStop = float(knob("PJ_LYRICS_IT_GEM_STOP_MS", 150)), kOther = float(knob("PJ_LYRICS_IT_GEM_MS", 110));
    for (size_t i = 0; i + 1 < done.size(); ++i) {
      LyricSyl& y = done[i];
      if (y.nucleus.empty() || y.coda.empty() || y.wordEnd || y.codaMs > 0) continue;
      size_t k = i + 1;
      while (k < done.size() && done[k].nucleus.empty()) ++k;
      if (k >= done.size() || done[k].onset.empty() || done[k].onset.front() != y.coda.back()) continue;
      const P c = y.coda.back();
      const bool stop = c == P::P || c == P::T || c == P::K || c == P::B || c == P::D || c == P::G;
      const float ms = stop ? kStop : kOther;
      if (ms > 0) y.codaMs = 70.0f * float(y.coda.size() - 1) + ms;
    }
  }
  for (size_t i = 0; i < done.size(); ++i)
    if (done[i].nucleus.empty()) { done[i].nucleus = {P::Schwa}; done[i].text = texts[i]; }
  return done;
}

bool lyricHasLetters(const std::string& text) { return !letters(decode(text)).empty() || westAfricanHasLetters(text) /* (ɛ ɔ ɲ ŋ ẹ ọ ń alone on a note: lyrics_westafrican.h) */ || hindiHasLetters(text) /* (Devanagari, IAST: lyrics_hindi.h) */ || japaneseHasLetters(text) /* (kana, kanji: lyrics_ja.h) */ || russianHasLetters(text) /* (Cyrillic: lyrics_russian.h) */ || arabicHasLetters(text) /* (Arabic script: lyrics_arabic.h) */; }

char lyricVowelCode(puhuja::Ph v) {
  switch (v) {
    case P::A: case P::AA: case P::AH: case P::AE: return 'a';
    case P::E: case P::EH: return 'e';
    case P::I: case P::IH: case P::Y: return 'i';
    case P::O: case P::AO: case P::OH: case P::OE: return 'o';
    case P::U: case P::UH: return 'u';
    default: return '@';
  }
}

}  // namespace pajupilli
