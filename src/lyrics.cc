// A song's words for the singer: see lyrics.h.
#include "lyrics.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "puhuja/english.h"
#include "puhuja/langreader.h"
#include "knob.h"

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
    else if (i + 1 < s.size() && s[i + 1] == c && std::strchr("lmnrtfpkbdg", int(c < 0x80 ? c : 0)) && c) ++i;  // (a doubled letter: one sound)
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
      while (s.size() > 1 && std::strchr("stdxzpg", int(s.back() < 0x80 ? s.back() : 0)) && s.back() && !roVowel(s[s.size() - 2])) s.pop_back();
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
  // PJ_LYRICS_TRACE=1: each word as dealt, its sounds with their articulation (@place, ~shape, +affricate, *trill)
  static const bool kTrace = knob("PJ_LYRICS_TRACE", 0) > 0;
  if (kTrace) {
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
    for (size_t k = out->size() - n; k < out->size(); ++k) {
      const LyricSyl& y = (*out)[k];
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
  return true;
}

}  // namespace

const char* lyricLanguageName(LyricLang l) {
  switch (l) {
    case LyricLang::kGerman: return "German";
    case LyricLang::kEnglish: return "English";
    case LyricLang::kItalian: return "Italian";
    case LyricLang::kLatin: return "Latin";
    case LyricLang::kFrench: return "French";
  }
  return "?";
}

LyricLang guessLyricLanguage(const std::vector<std::string>& texts) {
  std::string all = " ";
  for (const std::string& t : texts) {
    std::string s = t;
    while (!s.empty() && (s.back() == '-' || s.back() == '_')) s.pop_back();
    all += s;
    all += t.empty() || t.back() != '-' ? " " : "";
  }
  std::string low;
  for (char c : all) low.push_back(char(std::tolower(uint8_t(c))));
  auto count = [&](std::initializer_list<const char*> ws) {
    int n = 0;
    for (const char* w : ws)
      for (size_t at = low.find(w); at != std::string::npos; at = low.find(w, at + 1)) ++n;
    return n;
  };
  const int de = count({" und ", " ich ", " der ", " die ", " das ", " nicht ", " ist ", " mein ", " dich ", " mich ", " sch", "\xc3\xa4", "\xc3\xb6", "\xc3\xbc", "\xc3\x9f"});
  const int en = count({" the ", " and ", " you ", " my ", " of ", " is ", " with ", " that ", " thy ", " thee ", " love "});
  const int fr = count({" le ", " la ", " les ", " et ", " je ", " de ", " des ", " est ", " mon ", " qui ", "\xc3\xa9", "\xc3\xa8", "\xc3\xaa", "\xc3\xa7"});
  const int it = count({" il ", " che ", " di ", " non ", " per ", " mio ", " sei ", " amor", " cor "});
  const int la = count({" et ", " in ", " est ", " domine", " dei ", " deus", " sanctus", " gloria", " nobis", " qui ", "ae ", "um "});
  int best = de;
  LyricLang l = LyricLang::kGerman;
  if (en > best) { best = en; l = LyricLang::kEnglish; }
  if (fr > best) { best = fr; l = LyricLang::kFrench; }
  if (it > best) { best = it; l = LyricLang::kItalian; }
  if (la > best && la > fr) { best = la; l = LyricLang::kLatin; }
  if (best == 0) l = LyricLang::kEnglish;
  return l;
}

std::vector<LyricSyl> lyricSyllables(const std::vector<std::string>& texts, LyricLang lang) {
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
  for (size_t i = 0; i < done.size(); ++i)
    if (done[i].nucleus.empty()) { done[i].nucleus = {P::Schwa}; done[i].text = texts[i]; }
  return done;
}

bool lyricHasLetters(const std::string& text) { return !letters(decode(text)).empty(); }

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
