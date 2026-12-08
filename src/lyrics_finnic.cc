// Finnish and Estonian words for the singer: see lyrics_finnic.h.
#include "lyrics_finnic.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <vector>

#include "knob.h"

namespace pajupilli {
namespace {

using P = puhuja::Ph;
using U = std::u32string;
using Shape = puhuja::Synth::Shape;

constexpr char32_t kAe = 0xe4, kOe = 0xf6, kUe = 0xfc, kOt = 0xf5, kAa = 0xe5, kSh = 0x161, kZh = 0x17e;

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
    else if (v == 0x160 || v == 0x17d) v += 1;                // (Š Ž)
    out.push_back(v);
  }
  return out;
}

bool isLetter(char32_t c) { return (c >= 'a' && c <= 'z') || (c >= 0xdf && c <= 0xff && c != 0xf7) || c == kSh || c == kZh; }

// A vowel letter's sound (P::Count: not a vowel letter). õ: read() puts its own sound in its place.
P vowelOf(char32_t c) {
  switch (c) {
    case 'a': case 0xe0: case 0xe1: case 0xe2: return P::A;
    case 'e': case 0xe8: case 0xe9: case 0xea: return P::E;
    case 'i': case 0xec: case 0xed: return P::I;
    case 'o': case kAa: case 0xf2: case 0xf3: return P::O;
    case 'u': case 0xf9: case 0xfa: return P::U;
    case 'y': case kUe: return P::Y;
    case kAe: return P::AE;
    case kOe: case 0xf8: return P::OE;
    case kOt: return P::Schwa;
    default: return P::Count;
  }
}
bool isVowelLetter(char32_t c) { return vowelOf(c) != P::Count; }

std::set<U> wordSet(std::initializer_list<const char*> ws) {
  std::set<U> r;
  for (const char* w : ws) r.insert(decode(w));
  return r;
}

// One sound of a word: the phoneme, its articulation, the letter it came from.
struct Seg {
  P ph = P::Stop;
  Shape art;
  int at = 0;
  bool vowel = false;
  bool ot = false;  // (õ: for the trace)
  bool lng = false;  // (a doubled vowel: for the trace; its length is its note's)
};

bool endsWith(const U& w, const char* t) {
  const U e = decode(t);
  return w.size() >= e.size() && w.compare(w.size() - e.size(), e.size(), e) == 0;
}

int vowelRuns(const U& w) {
  int n = 0;
  for (size_t i = 0; i < w.size(); ++i)
    if (isVowelLetter(w[i]) && (i == 0 || !isVowelLetter(w[i - 1]))) ++n;
  return n;
}

// --- Finnish.

// Small words sung lightly.
const std::set<U>& fiLight() {
  static const std::set<U> s = wordSet({"ja", "on", "se", "ne", "kun", "jos", "tai", "vai", "kuin", "jo", "et", "ett\xc3\xa4", "niin", "vaan", "ei"});
  return s;
}

// Words after which the next word's first consonant is doubled (final gemination), where the form is certain.
bool fiGeminates(const U& w) {
  // (imperatives and connegatives that are no other form; nouns and adjectives in -e; the adverbs of direction)
  static const std::set<U> s = wordSet({
      "tule", "mene", "ole", "ota", "kuule", "katso", "nuku", "anna", "laula", "soita", "sano", "kerro", "pane", "tied\xc3\xa4", "l\xc3\xa4hde",
      "itke", "sure", "kanna", "nouse", "lenn\xc3\xa4", "j\xc3\xa4t\xc3\xa4", "n\xc3\xa4yt\xc3\xa4", "kuuntele", "rakasta", "odota", "auta",
      "kiit\xc3\xa4", "varjele",
      "vene", "sade", "perhe", "kirje", "herne", "kone", "huone", "liike", "tunne", "terve", "virhe", "lause", "kaste", "aste", "puhe", "tarve",
      "toive", "hame", "ranne", "vaate", "murhe",
      "t\xc3\xa4nne", "sinne", "minne", "jonne", "tuonne"});
  if (s.count(w)) return true;
  static const std::set<U> names = wordSet({"kalle", "nalle", "ville", "pelle"});
  if (w.size() >= 5 && endsWith(w, "lle") && !names.count(w)) return true;                    // (the allative: minulle, maalle)
  if (endsWith(w, "sti") && vowelRuns(w) >= 3) return true;                // (the adverbs: kauniisti, nopeasti)
  return false;
}

// --- Estonian.

const std::set<U>& etLight() {
  static const std::set<U> s = wordSet({"ja", "on", "ei", "see", "ma", "sa", "ta", "mu", "su", "kui", "et", "ning", "ka", "ju", "aga"});
  return s;
}

// Words whose consonants after the first vowel are palatalised with no i written after them.
const std::set<U>& etPalatal() {
  static const std::set<U> s = wordSet({"\xc3\xb5nn", "kass", "pall", "kott", "hunt", "vann", "tall", "kull", "palk", "null", "pann", "loss", "tund",
                                        "sant", "polt", "kast", "kunst", "kant", "hall", "sall", "tass", "pats"});
  return s;
}

// A word's sounds, letter by letter.
std::vector<Seg> read(const U& w, bool et) {
  static const float kTrill = float(knob("PJ_LYRICS_FI_TRILL", 1));
  static const bool kHFric = knob("PJ_LYRICS_FI_H_FRIC", 0) > 0;
  static const float kHLevel = float(knob("PJ_LYRICS_FI_H_LEVEL", 0.6));
  static const float kLenisMs = float(knob("PJ_LYRICS_ET_LENIS_MS", 35)), kFortisMs = float(knob("PJ_LYRICS_ET_FORTIS_MS", 105));
  static const float kPalatal = float(knob("PJ_LYRICS_ET_PALATAL", 0.4));
  // (õ: from which vowel, toward which, how far)
  static const int kOtFrom = int(knob("PJ_LYRICS_ET_OT_FROM", int(P::O))), kOtAs = int(knob("PJ_LYRICS_ET_OT_AS", int(P::Schwa)));
  static const float kOtMix = float(knob("PJ_LYRICS_ET_OT_MIX", 0.5));
  std::vector<Seg> out;
  const size_t n = w.size();
  const bool palWord = et && etPalatal().count(w) > 0;
  size_t firstVowel = n;
  for (size_t i = 0; i < n && firstVowel == n; ++i)
    if (isVowelLetter(w[i])) firstVowel = i;
  auto voiced = [&](size_t i) { return i < n && (isVowelLetter(w[i]) || w[i] == 'l' || w[i] == 'm' || w[i] == 'n' || w[i] == 'r'); };
  auto add = [&](P ph, size_t at, bool vowel = false) -> Seg& {
    Seg s;
    s.ph = ph;
    s.at = int(at);
    s.vowel = vowel;
    out.push_back(s);
    return out.back();
  };
  for (size_t i = 0; i < n; ++i) {
    const char32_t c = w[i], nx = i + 1 < n ? w[i + 1] : 0, pv = i > 0 ? w[i - 1] : 0;
    const P v = vowelOf(c);
    if (v != P::Count) {
      Seg& s = add(v, i, true);
      if (c == kOt) {
        s.ph = P(kOtFrom);
        s.art.shapeAs = static_cast<unsigned char>(1 + kOtAs);
        s.art.shapeMix = kOtMix;
        s.ot = true;
      }
      continue;
    }
    const size_t before = out.size();
    switch (c) {
      case 'p': case 't': case 'k': {
        Seg& s = add(c == 'p' ? P::P : c == 't' ? P::T : P::K, i);
        // (Estonian's second length: one p t k between voiced sounds, a half-long closure)
        if (et && i > 0 && pv != c && nx != c && voiced(i - 1) && isVowelLetter(nx)) s.art.ms = kFortisMs;
        break;
      }
      case 'b': case 'd': case 'g':
        if (et) {  // (short, without voice)
          Seg& s = add(c == 'b' ? P::P : c == 'd' ? P::T : P::K, i);
          s.art.ms = kLenisMs;
          s.art.level = 0.85f;
        } else if (c == 'g' && pv == 'n') {
          add(P::NG, i);  // (ng: the long ŋ's second half)
        } else {
          add(c == 'b' ? P::B : c == 'd' ? P::D : P::G, i);
        }
        break;
      case 'n':
        if (nx == 'k' || nx == 'g') add(P::NG, i);
        else if (!et && (nx == 'p' || nx == 'm')) add(P::M, i);  // (olenpa: m)
        else add(P::N, i);
        break;
      case 'm': add(P::M, i); break;
      case 'l': add(P::L, i); break;
      case 'r': add(P::R, i).art.trill = kTrill; break;
      case 's': add(P::S, i); break;
      case kSh: case kZh: add(P::SH, i); break;
      case 'h': {
        Seg& s = add(P::H, i);
        const bool coda = !isVowelLetter(nx);  // (before a consonant, or the word's last)
        if (et && i == 0) s.art.level = 0.5f;  // (weak at a word's beginning)
        if (!et && kHFric && coda && nx && i > 0 && isVowelLetter(pv)) {
          const P pvv = vowelOf(pv);
          const bool front = pvv == P::I || pvv == P::E || pvv == P::AE || pvv == P::Y || pvv == P::OE;
          // (puhuja's ç and x, weaker)
          s.ph = P::SH;
          s.art.place = front ? 0.70f : 0.62f;
          s.art.shapeAs = static_cast<unsigned char>(1 + int(front ? P::I : P::O));
          s.art.level = (front ? 0.7f : 0.55f) * kHLevel;
        }
        break;
      }
      case 'j': add(P::J, i); break;
      case 'v': case 'w': add(P::V, i); break;
      case 'f': add(P::F, i); break;
      case 'c': add(nx == 'e' || nx == 'i' || nx == 'y' ? P::S : P::K, i); break;
      case 'q': add(P::K, i); break;
      case 'x': add(P::K, i); add(P::S, i); break;
      case 'z':
        if (et) add(P::S, i);
        else { add(P::T, i); add(P::S, i); }
        break;
      default: break;  // (an apostrophe, a mark)
    }
    // (Estonian: l n s t d before i or j, also through a doubled letter and the cluster before it; the listed words)
    if (et && kPalatal > 0 && out.size() > before && (c == 'l' || c == 'n' || c == 's' || c == 't' || c == 'd')) {
      size_t j = i + 1;
      while (j < n && (w[j] == 'l' || w[j] == 'n' || w[j] == 's' || w[j] == 't' || w[j] == 'd')) ++j;
      const bool beforeI = j < n && (w[j] == 'i' || w[j] == 'j') && i > firstVowel;
      if (beforeI || (palWord && i > firstVowel))
        for (size_t k = before; k < out.size(); ++k) {
          out[k].art.shapeAs = static_cast<unsigned char>(1 + int(P::I));
          out[k].art.shapeMix = kPalatal;
        }
    }
  }
  return out;
}

struct Syl {
  std::vector<Seg> onset, lead, nuc, coda;
  bool stressed = false, wordStart = true, wordEnd = true, light = false;
  bool raja = false;  // (its last sound is the next word's, doubled)
  bool gem = false;   // (its last sound is a long consonant's first half: the next syllable begins with the same)
};

// A written syllable's sounds into its parts. first: the word's first syllable (Finnish ie uo yö open there).
Syl assemble(const std::vector<Seg>& segs, bool et, bool first) {
  static const bool kRising = knob("PJ_LYRICS_FI_RISING", 1) > 0;
  Syl y;
  size_t a = 0;
  while (a < segs.size() && !segs[a].vowel) ++a;
  size_t b = a;
  while (b < segs.size() && segs[b].vowel) ++b;
  y.onset.assign(segs.begin(), segs.begin() + long(a));
  std::vector<Seg> run;
  for (size_t k = a; k < b; ++k)
    if (run.empty() || run.back().ph != segs[k].ph || run.back().ot != segs[k].ot) run.push_back(segs[k]);
    else run.back().lng = true;  // (a doubled vowel: one, long by its note)
  if (run.size() >= 2 && !et && first && kRising &&
      ((run[0].ph == P::I && run[1].ph == P::E) || (run[0].ph == P::U && run[1].ph == P::O) || (run[0].ph == P::Y && run[1].ph == P::OE))) {
    y.lead.push_back(run[0]);
    run.erase(run.begin());
  }
  for (size_t k = 0; k < run.size(); ++k) (k < 2 ? y.nuc : y.coda).push_back(run[k]);
  y.coda.insert(y.coda.end(), segs.begin() + long(b), segs.end());
  return y;
}

void put(const std::vector<Seg>& from, std::vector<P>* ph, std::vector<Shape>* art) {
  for (const Seg& s : from) {
    ph->push_back(s.ph);
    art->push_back(s.art);
  }
}

LyricSyl lyricOf(const Syl& y) {
  LyricSyl l;
  put(y.onset, &l.onset, &l.onsetArt);
  put(y.lead, &l.lead, &l.leadArt);
  put(y.nuc, &l.nucleus, &l.nucleusArt);
  put(y.coda, &l.coda, &l.codaArt);
  if (l.nucleus.empty()) {  // (no vowel: the neutral one)
    l.nucleus = {P::Schwa};
    l.nucleusArt = {Shape()};
  }
  l.wordStart = y.wordStart;
  l.wordEnd = y.wordEnd;
  l.stressed = y.stressed && !y.light;
  l.light = y.light;
  if (y.gem && !y.coda.empty()) {
    // (a long consonant: closed early and held into the next note. A single stop's closure before a note measures
    // 100 to 115 ms in the singer; the long one's first half is given PJ_LYRICS_FI_GEM_STOP_MS, 170, another
    // consonant's PJ_LYRICS_FI_GEM_MS, 110; the singer lets it take 0.45 of the vowel's time at most)
    static const float kStop = float(knob("PJ_LYRICS_FI_GEM_STOP_MS", 170)), kOther = float(knob("PJ_LYRICS_FI_GEM_MS", 110));
    const P c = y.coda.back().ph;
    const bool stop = c == P::P || c == P::T || c == P::K || c == P::B || c == P::D || c == P::G;
    l.codaMs = 70.0f * float(y.coda.size() - 1) + (stop ? kStop : kOther);
  }
  return l;
}

const char* ipaName(const Seg& s) {
  if (s.ot) return "\xc9\xa4";
  switch (s.ph) {
    case P::A: return "\xc9\x91"; case P::E: return "e"; case P::I: return "i"; case P::O: return "o"; case P::U: return "u";
    case P::Y: return "y"; case P::AE: return "\xc3\xa6"; case P::OE: return "\xc3\xb8"; case P::Schwa: return "\xc9\x99";
    case P::P: return "p"; case P::T: return "t"; case P::K: return "k"; case P::B: return "b"; case P::D: return "d"; case P::G: return "g";
    case P::M: return "m"; case P::N: return "n"; case P::NG: return "\xc5\x8b"; case P::L: return "l"; case P::R: return "r";
    case P::J: return "j"; case P::V: return "\xca\x8b"; case P::S: return "s"; case P::F: return "f"; case P::H: return "h";
    case P::SH: return s.art.place >= 0 ? (s.art.place > 0.66f ? "\xc3\xa7" : "x") : "\xca\x83";
    default: return "?";
  }
}

std::string ipaOf(const Syl& y) {
  std::string t = y.stressed && !y.light ? "\xcb\x88" : "";
  auto cons = [&](const std::vector<Seg>& v, bool coda) {
    for (size_t k = 0; k < v.size(); ++k) {
      t += ipaName(v[k]);
      if (!v[k].vowel && v[k].art.shapeAs == 1 + int(P::I) && v[k].ph != P::SH) t += "\xca\xb2";  // (palatalised)
      if (!v[k].vowel && v[k].art.ms > 60) t += "\xcb\x91";                                       // (half-long)
      if (!v[k].vowel && v[k].art.ms > 0 && v[k].art.ms <= 60) t += "\xcc\x86";                   // (short)
      if (coda && y.raja && k + 1 == v.size()) t += "\xcb\xa3";                                   // (the next word's, doubled)
    }
  };
  cons(y.onset, false);
  for (const Seg& s : y.lead) t += std::string(ipaName(s)) + "\xcc\xaf";
  for (size_t k = 0; k < y.nuc.size(); ++k) t += std::string(ipaName(y.nuc[k])) + (y.nuc[k].lng ? "\xcb\x90" : "") + (k ? "\xcc\xaf" : "");
  cons(y.coda, true);
  return t;
}

struct Hint { std::string lang, about; };
Hint& hint() {
  static Hint h;
  return h;
}

// A word shaped as the language's words are.
bool shaped(const U& w, bool et) {
  if (w.empty()) return false;
  bool front = false, back = false;
  for (char32_t c : w) {
    const bool ok = et ? ((c >= 'a' && c <= 'z' && c != 'c' && c != 'q' && c != 'w' && c != 'x' && c != 'y') || c == kOt || c == kAe || c == kOe || c == kUe || c == kSh || c == kZh)
                       : ((c >= 'a' && c <= 'z' && c != 'b' && c != 'c' && c != 'f' && c != 'q' && c != 'w' && c != 'x' && c != 'z') || c == kAe || c == kOe);
    if (!ok) return false;
    front = front || c == kAe || c == kOe || c == 'y';
    back = back || c == 'a' || c == 'o' || c == 'u';
  }
  // (no cluster at the beginning)
  if (w.size() >= 2 && !isVowelLetter(w[0]) && !isVowelLetter(w[1])) return false;
  if (et) return true;
  const char32_t last = w.back();
  if (!isVowelLetter(last) && last != 'n' && last != 't' && last != 's' && last != 'l' && last != 'r') return false;
  return !(front && back) || w.size() >= 8;  // (a compound may mix them)
}

struct Marks { int words = 0, fiShaped = 0, etShaped = 0, fi = 0, et = 0, fiStrong = 0, etStrong = 0; };

Marks marksOf(const std::string& low) {
  static const std::set<U> fiWords = wordSet({"min\xc3\xa4", "sin\xc3\xa4", "h\xc3\xa4n", "minun", "sinun", "kun", "niin", "ett\xc3\xa4", "mutta", "olen",
                                              "olet", "oli", "ovat", "jos", "vain", "kuin", "mit\xc3\xa4", "joka", "kaikki", "nyt", "vaan", "sek\xc3\xa4", "kanssa",
                                              "miss\xc3\xa4", "siell\xc3\xa4", "t\xc3\xa4\xc3\xa4ll\xc3\xa4", "sinua", "minua", "meid\xc3\xa4n", "taivas", "maa",
                                              "suomi", "herra", "jumala", "kiitos", "mieleni", "syd\xc3\xa4n", "y\xc3\xb6", "p\xc3\xa4iv\xc3\xa4"});
  static const std::set<U> etWords = wordSet({"see", "ma", "sa", "ta", "mu", "su", "kui", "mis", "ning", "oma", "siis", "nii", "veel", "kes", "oled", "meie", "teie",
                                              "mul", "sul", "minu", "sinu", "isamaa", "eesti", "laul", "kodu", "kallis", "ilus", "aga", "ka"});
  static const std::set<U> both = wordSet({"ja", "on", "ei", "se", "ole", "me", "te"});
  Marks m;
  const U all = decode(low);
  for (size_t i = 0; i < all.size();) {
    U w;
    while (i < all.size() && (isLetter(all[i]) || all[i] == '\'')) {
      if (all[i] != '\'') w.push_back(all[i]);
      ++i;
    }
    while (i < all.size() && !isLetter(all[i])) ++i;
    if (w.empty()) continue;
    ++m.words;
    m.fiShaped += shaped(w, false);
    m.etShaped += shaped(w, true);
    if (both.count(w)) { ++m.fi; ++m.et; }
    // (a word of the language's shape with ä or ö: one each, as German counts them for itself)
    for (char32_t c : w)
      if (c == kAe || c == kOe) { m.fi += shaped(w, false); m.et += shaped(w, true); }
    if (fiWords.count(w)) { m.fi += 2; ++m.fiStrong; }
    if (etWords.count(w)) { m.et += 2; ++m.etStrong; }
    bool fiMark = false, etMark = false;
    for (size_t k = 0; k < w.size(); ++k) {
      const char32_t c = w[k], nx = k + 1 < w.size() ? w[k + 1] : 0;
      if ((c == kAe && nx == kAe) || (c == 'y' && nx == 'y') || (c == 'y' && nx == kOe) || (c == kAe && nx == 'y') || (c == kOe && nx == 'y')) fiMark = true;
      if (c == 'y' && k > 0 && !isVowelLetter(w[k - 1]) && (nx == 0 || !isVowelLetter(nx))) fiMark = true;
      if ((c == kAe || c == kOe) && nx == 'i') fiMark = true;
      if (c == kOt || c == kUe) etMark = true;
    }
    // (a word ending in a long u or a: puu, kuu, maa, both languages'; Finnish's illative and its participle)
    if (w.size() >= 3 && (endsWith(w, "uu") || endsWith(w, "aa"))) fiMark = etMark = true;
    if (w.size() >= 4)
      for (const char* e : {"aan", "een", "iin", "oon", "uun", "yyn", "\xc3\xb6\xc3\xb6n", "nut", "nyt"})
        if (endsWith(w, e)) fiMark = true;
    if (w.size() >= 5) {
      for (const char* e : {"ss\xc3\xa4", "ll\xc3\xa4", "st\xc3\xa4", "lt\xc3\xa4", "nen", "ksi", "v\xc3\xa4t", "\xc3\xa4\xc3\xa4n", "mme", "tte"})
        if (endsWith(w, e)) fiMark = true;
      for (const char* e : {"ssa", "lla", "sta", "lta", "lle", "vat"})
        if (endsWith(w, e)) ++m.fi;
      for (const char* e : {"vad", "sse", "mine", "dele", "tud", "des"})
        if (endsWith(w, e)) etMark = true;
      for (const char* e : {"ga", "le", "lt", "ks", "st"})
        if (endsWith(w, e)) ++m.et;
    }
    if (fiMark) { m.fi += 2; ++m.fiStrong; }
    if (etMark) { m.et += 2; ++m.etStrong; }
  }
  return m;
}

}  // namespace

bool lyricFinnic(LyricLang l) { return l == LyricLang::kFinnish || l == LyricLang::kEstonian; }

void setFinnicScoreHint(const std::string& xmlLang, const std::string& about) {
  hint().lang = xmlLang;
  hint().about = about;
}
const std::string& finnicScoreAbout() { return hint().about; }

bool lyricFinnicByCode(const std::string& code, LyricLang* lang) {
  std::string c;
  for (char ch : code) c.push_back(ch == '_' ? '-' : char(std::tolower(uint8_t(ch))));
  const std::string head = c.substr(0, c.find('-'));
  if (head == "fi" || head == "fin") { *lang = LyricLang::kFinnish; return true; }
  if (head == "et" || head == "est" || head == "ee") { *lang = LyricLang::kEstonian; return true; }
  return false;
}

LyricLang lyricFinnicGuess(const std::string& low, LyricLang other, int otherScore, std::string* why) {
  LyricLang byHint;
  if (!hint().lang.empty() && lyricFinnicByCode(hint().lang, &byHint)) {
    if (why) *why = "the score's xml:lang " + hint().lang;
    return byHint;
  }
  const Marks m = marksOf(low);
  if (m.words == 0) return other;
  // (Estonian when its own letters are there, or its marks outweigh Finnish's; Finnish has neither õ nor ü)
  const U all = decode(low);
  bool etLetters = false, fiLetters = false;
  for (char32_t c : all) {
    etLetters = etLetters || c == kOt || c == kUe;
    fiLetters = fiLetters || c == 'y';
  }
  // (or its words' shapes are not Finnish's: one that ends in d b k g m p v)
  const int notFi = m.etShaped - m.fiShaped;
  const bool et = etLetters || (!fiLetters && (m.et > m.fi || notFi >= 2 || (notFi >= 1 && m.et >= m.fi)));
  const int shapedN = et ? m.etShaped : m.fiShaped, strong = et ? m.etStrong : m.fiStrong, mine = et ? m.et : m.fi;
  const bool gate = 10 * shapedN >= 9 * m.words;
  const bool is = gate && (strong >= 2 || (strong >= 1 && mine >= 3 && (otherScore <= 1 || mine >= otherScore))) && mine >= 2;
  if (why) {
    char b[200];
    std::snprintf(b, sizeof b, "%d of %d words shaped as %s's, %d of its marks (Finnish %d, Estonian %d; the other languages' best %d)", shapedN, m.words,
                  et ? "Estonian" : "Finnish", strong, m.fi, m.et, otherScore);
    *why = b;
  }
  if (!is) return other;
  return et ? LyricLang::kEstonian : LyricLang::kFinnish;
}

std::vector<LyricSyl> finnicSyllables(const std::vector<std::string>& texts, LyricLang lang) {
  const bool et = lang == LyricLang::kEstonian;
  static const bool kRaja = knob("PJ_LYRICS_FI_RAJA", 1) > 0;
  // The words: each one's written syllables (an elision "_", an undertie or a space in a text parts two words on
  // one note), the notes they are on, and whether a stop is written after.
  struct Word {
    std::vector<U> syl;
    std::vector<size_t> note;
    bool breakAfter = false;
  };
  std::vector<Word> words;
  {
    Word cur;
    auto flush = [&]() {
      if (!cur.syl.empty()) words.push_back(cur);
      cur = Word();
    };
    for (size_t i = 0; i < texts.size(); ++i) {
      std::vector<U> pieces(1);
      for (char32_t c : decode(texts[i])) {
        if (c == '_' || c == 0x203f || c == ' ' || c == 0xa0) pieces.emplace_back();
        else pieces.back().push_back(c);
      }
      for (size_t pc = 0; pc < pieces.size(); ++pc) {
        const U& p = pieces[pc];
        const bool goesOn = pc + 1 == pieces.size() && !p.empty() && p.back() == '-';
        U l;
        bool stop = false;
        for (char32_t c : p) {
          if (isLetter(c)) l.push_back(c);
          else if (c == ',' || c == ';' || c == ':' || c == '.' || c == '!' || c == '?') stop = true;
        }
        if (l.empty()) continue;  // (a dash, an extender's mark: the word goes on)
        cur.syl.push_back(l);
        cur.note.push_back(i);
        if (stop) cur.breakAfter = true;
        if (!goesOn) flush();
      }
    }
    flush();
  }
  std::vector<std::vector<Syl>> onNote(texts.size());
  std::vector<std::vector<Seg>> wordSegs(words.size());
  std::vector<U> whole(words.size());
  for (size_t wi = 0; wi < words.size(); ++wi) {
    for (const U& s : words[wi].syl) whole[wi] += s;
    wordSegs[wi] = read(whole[wi], et);
  }
  for (size_t wi = 0; wi < words.size(); ++wi) {
    const Word& wd = words[wi];
    const U& w = whole[wi];
    std::vector<int> sylOf;
    for (size_t k = 0; k < wd.syl.size(); ++k) sylOf.insert(sylOf.end(), wd.syl[k].size(), int(k));
    const bool light = wd.syl.size() == 1 && (et ? etLight() : fiLight()).count(w) > 0;
    std::vector<Syl> syls(wd.syl.size());
    for (size_t k = 0; k < wd.syl.size(); ++k) {
      std::vector<Seg> mine;
      for (const Seg& s : wordSegs[wi])
        if (sylOf[size_t(s.at)] == int(k)) mine.push_back(s);
      syls[k] = assemble(mine, et, k == 0);
      syls[k].wordStart = k == 0;
      syls[k].wordEnd = k + 1 == wd.syl.size();
      syls[k].light = light;
      syls[k].stressed = k == 0;
    }
    for (size_t k = 0; k + 1 < syls.size(); ++k)
      syls[k].gem = !syls[k].coda.empty() && !syls[k + 1].onset.empty() && !syls[k].coda.back().vowel && syls[k].coda.back().ph == syls[k + 1].onset.front().ph;
    // (final gemination: the next word's first consonant, when no stop is written between and the two are on
    // different notes)
    if (!et && kRaja && !wd.breakAfter && wi + 1 < words.size() && !wordSegs[wi + 1].empty() && !wordSegs[wi + 1][0].vowel &&
        wd.note.back() != words[wi + 1].note.front() && fiGeminates(w) && syls.back().coda.empty()) {
      syls.back().coda.push_back(wordSegs[wi + 1][0]);
      syls.back().raja = true;
      syls.back().gem = true;
    }
    for (size_t k = 0; k < syls.size(); ++k) onNote[wd.note[k]].push_back(syls[k]);
  }
  std::vector<LyricSyl> done(texts.size());
  std::string trace;
  for (size_t i = 0; i < texts.size(); ++i) {
    done[i].text = texts[i];
    if (onNote[i].empty()) {
      done[i].nucleus = {P::Schwa};
      continue;
    }
    Syl y = onNote[i][0];
    for (size_t k = 1; k < onNote[i].size(); ++k) {  // (two words on one note: the second after the first's vowel)
      const Syl& b = onNote[i][k];
      for (const std::vector<Seg>* part : {&b.onset, &b.lead, &b.nuc, &b.coda}) y.coda.insert(y.coda.end(), part->begin(), part->end());
      y.wordEnd = b.wordEnd;
      y.raja = b.raja;
      y.gem = b.gem;
      y.light = y.light && b.light;
    }
    done[i] = lyricOf(y);
    done[i].text = texts[i];
    trace += (y.wordStart ? " " : ".") + ipaOf(y);
  }
  static const bool kTrace = knob("PJ_LYRICS_TRACE", 0) > 0;
  if (kTrace) std::fprintf(stderr, "lyrics %s:%s\n", et ? "et" : "fi", trace.c_str());
  return done;
}

}  // namespace pajupilli
