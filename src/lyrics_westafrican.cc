// West African words for the singer (Bambara / Mandinka, Yoruba, Wolof): see lyrics_westafrican.h.
#include "lyrics_westafrican.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "knob.h"
#include "puhuja/langreader.h"

namespace pajupilli {
namespace {

using P = puhuja::Ph;
using Sound = puhuja::Synth::Sound;

constexpr char32_t kEps = 0x25b, kOpenO = 0x254, kNy = 0x272, kEng = 0x14b;

// --- A written letter: its base letter in lower case and the marks on it.
enum { kTNone, kTHigh, kTLow, kTFall, kTRise, kTMid };
struct Let {
  char32_t c = 0;
  bool dot = false, tilde = false, diaer = false;
  int tone = kTNone;  // the mark over it: acute high, grave low, circumflex falling, caron rising, macron mid
};

std::vector<char32_t> decode(const std::string& s) {
  std::vector<char32_t> out;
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
    out.push_back(v);
  }
  return out;
}

std::string encode(char32_t c) {
  std::string o;
  if (c < 0x80) o.push_back(char(c));
  else if (c < 0x800) o.push_back(char(0xc0 | (c >> 6))), o.push_back(char(0x80 | (c & 0x3f)));
  else o.push_back(char(0xe0 | (c >> 12))), o.push_back(char(0x80 | ((c >> 6) & 0x3f))), o.push_back(char(0x80 | (c & 0x3f)));
  return o;
}

char32_t lower(char32_t v) {
  if (v < 0x80) return char32_t(std::tolower(int(v)));
  if (v >= 0xc0 && v <= 0xde && v != 0xd7) return v + 0x20;
  switch (v) {
    case 0x143: return 0x144;   // Ń
    case 0x1f8: return 0x1f9;   // Ǹ
    case 0x14a: return kEng;    // Ŋ
    case 0x190: return kEps;    // Ɛ
    case 0x186: return kOpenO;  // Ɔ
    case 0x19d: return kNy;     // Ɲ
    case 0x1eb8: return 0x1eb9;  // Ẹ
    case 0x1ecc: return 0x1ecd;  // Ọ
    case 0x1e62: return 0x1e63;  // Ṣ
    case 0x1e3e: return 0x1e3f;  // Ḿ
    case 0x100: case 0x112: case 0x12a: case 0x14c: case 0x16a:  // (the macrons)
    case 0x1cd: case 0x1cf: case 0x1d1: case 0x1d3: case 0x11a:  // (the carons)
      return v + 1;
    default: return v;
  }
}

// A text's letters (what is no letter is left out: a dash, an apostrophe, a comma).
std::vector<Let> lettersOf(const std::vector<char32_t>& text) {
  std::vector<Let> out;
  for (char32_t raw : text) {
    const char32_t v = lower(raw);
    Let l;
    switch (v) {
      case 0x300: if (!out.empty()) out.back().tone = kTLow; continue;
      case 0x301: if (!out.empty()) out.back().tone = kTHigh; continue;
      case 0x302: if (!out.empty()) out.back().tone = kTFall; continue;
      case 0x30c: if (!out.empty()) out.back().tone = kTRise; continue;
      case 0x304: if (!out.empty()) out.back().tone = kTMid; continue;
      case 0x303: if (!out.empty()) out.back().tilde = true; continue;
      case 0x308: if (!out.empty()) out.back().diaer = true; continue;
      case 0x323: case 0x329: case 0x331: if (!out.empty()) out.back().dot = true; continue;
      case 0xe0: l.c = 'a', l.tone = kTLow; break;
      case 0xe1: l.c = 'a', l.tone = kTHigh; break;
      case 0xe2: l.c = 'a', l.tone = kTFall; break;
      case 0xe3: l.c = 'a', l.tilde = true; break;
      case 0xe8: l.c = 'e', l.tone = kTLow; break;
      case 0xe9: l.c = 'e', l.tone = kTHigh; break;
      case 0xea: l.c = 'e', l.tone = kTFall; break;
      case 0xeb: l.c = 'e', l.diaer = true; break;
      case 0xec: l.c = 'i', l.tone = kTLow; break;
      case 0xed: l.c = 'i', l.tone = kTHigh; break;
      case 0xee: l.c = 'i', l.tone = kTFall; break;
      case 0xf1: l.c = kNy; break;  // ñ
      case 0xf2: l.c = 'o', l.tone = kTLow; break;
      case 0xf3: l.c = 'o', l.tone = kTHigh; break;
      case 0xf4: l.c = 'o', l.tone = kTFall; break;
      case 0xf5: l.c = 'o', l.tilde = true; break;
      case 0xf9: l.c = 'u', l.tone = kTLow; break;
      case 0xfa: l.c = 'u', l.tone = kTHigh; break;
      case 0xfb: l.c = 'u', l.tone = kTFall; break;
      case 0x1ce: l.c = 'a', l.tone = kTRise; break;
      case 0x11b: l.c = 'e', l.tone = kTRise; break;
      case 0x1d0: l.c = 'i', l.tone = kTRise; break;
      case 0x1d2: l.c = 'o', l.tone = kTRise; break;
      case 0x1d4: l.c = 'u', l.tone = kTRise; break;
      case 0x101: l.c = 'a', l.tone = kTMid; break;
      case 0x113: l.c = 'e', l.tone = kTMid; break;
      case 0x12b: l.c = 'i', l.tone = kTMid; break;
      case 0x14d: l.c = 'o', l.tone = kTMid; break;
      case 0x16b: l.c = 'u', l.tone = kTMid; break;
      case 0x144: l.c = 'n', l.tone = kTHigh; break;
      case 0x1f9: l.c = 'n', l.tone = kTLow; break;
      case 0x1e3f: l.c = 'm', l.tone = kTHigh; break;
      case 0x1eb9: l.c = 'e', l.dot = true; break;
      case 0x1ecd: l.c = 'o', l.dot = true; break;
      case 0x1e63: l.c = 's', l.dot = true; break;
      case kEps: case kOpenO: case kNy: case kEng: l.c = v; break;
      default:
        if (v >= 'a' && v <= 'z') l.c = v;
        else continue;
    }
    out.push_back(l);
  }
  return out;
}

bool vowelLetter(char32_t c) { return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u' || c == kEps || c == kOpenO; }

// --- One sound: its IPA (one sound of puhuja's reader) and what the syllable's assembly needs.
struct Seg {
  std::string ipa;
  bool vowel = false;
  bool syllabic = false;     // a nasal that is a syllable of its own
  bool labioVelar = false;   // k͡p ɡ͡b: the lips' stop under the tongue's body raised to the velum
  float nasal = -1;          // a vowel's nasal share (< 0: oral)
  int tone = kTNone;
};

struct Ctx {
  bool first = true, last = true;  // the word's first and last written syllable
  char32_t next = 0;               // the first letter of what follows (the word's next syllable, else the next word's; 0: a break)
  bool nextInWord = false;
};

// The nasal at a consonant's place (the stop it stands before).
const char* nasalAt(char32_t next, bool nextIsLabioVelar) {
  if (nextIsLabioVelar) return "\xc5\x8b";  // ŋ (ŋ͡m: its velar half)
  switch (next) {
    case 'b': case 'p': case 'm': case 'f': return "m";
    case 'k': case 'g': case 'w': case kEng: case 'x': case 'q': return "\xc5\x8b";
    case 'j': case 'c': case 'y': case kNy: return "\xc9\xb2";
    default: return "n";
  }
}

int contour(int a, int b) {
  // (two tones in one syllable: from high down a fall, from low up a rise)
  auto level = [](int t) { return t == kTHigh ? 2 : t == kTLow ? 0 : 1; };
  if (a == kTNone) return b;
  if (b == kTNone || a == b) return a;
  if (a == kTFall || a == kTRise) return a;
  return level(a) > level(b) ? kTFall : level(a) < level(b) ? kTRise : a;
}

enum class Kind { kBambara, kYoruba, kWolof };

// A written syllable's sounds.
std::vector<Seg> read(const std::vector<Let>& w, Kind kind, const Ctx& ctx) {
  static const float kNasal = float(knob("PJ_LYRICS_WAF_NASAL", 0.8));          // a nasal vowel's velum (of a nasal consonant's port)
  static const float kNasalAfter = float(knob("PJ_LYRICS_YO_NASAL_AFTER", 0.4));  // a Yoruba vowel after m or n
  const size_t n = w.size();
  std::vector<Seg> out;
  bool anyVowel = false;
  for (const Let& l : w) anyVowel = anyVowel || vowelLetter(l.c);
  auto letter = [&](size_t i) -> char32_t { return i < n ? w[i].c : 0; };
  auto isV = [&](size_t i) { return i < n && vowelLetter(w[i].c); };
  auto cons = [&](const char* ipa) {
    Seg s;
    s.ipa = ipa;
    out.push_back(s);
  };
  // (what follows letter i: the next letter of the text, else what follows the text)
  auto after = [&](size_t i) -> char32_t { return i + 1 < n ? w[i + 1].c : ctx.next; };
  auto lvAfter = [&](size_t i) {  // (gb, kp, and Yoruba's p, next)
    const char32_t a = letter(i + 1), b = letter(i + 2);
    if (i + 1 >= n) return false;
    return (a == 'g' && b == 'b') || (a == 'k' && b == 'p') || (kind == Kind::kYoruba && a == 'p');
  };
  for (size_t i = 0; i < n;) {
    const Let& l = w[i];
    const char32_t c = l.c;
    if (vowelLetter(c)) {
      Seg s;
      s.vowel = true;
      s.tone = l.tone;
      size_t used = 1;
      char32_t q = c;  // (the vowel's quality as a letter: e or ɛ, o or ɔ)
      if (kind == Kind::kYoruba) {
        if (c == 'e' && l.dot) q = kEps;
        if (c == 'o' && l.dot) q = kOpenO;
      } else if (kind == Kind::kBambara) {
        // (the older spelling: è ò the open vowels, é ó the close ones; the mark is the vowel's, not a tone's)
        if (c == 'e' || c == 'o') {
          if (l.tone == kTLow) q = c == 'e' ? kEps : kOpenO;
          if (l.tone == kTLow || l.tone == kTHigh) s.tone = kTNone;
        }
        if (c == 'o' && l.tone == kTNone && letter(i + 1) == 'u' && w[i + 1].tone == kTNone) q = 'u', used = 2;  // (ou)
      } else {  // (Wolof: e o open, é ó close, ë the neutral vowel; à an a)
        s.tone = kTNone;
        if (c == 'e') q = l.diaer ? 0x259 : l.tone == kTHigh ? 'e' : kEps;
        if (c == 'o') q = l.tone == kTHigh ? 'o' : kOpenO;
      }
      // (a doubled vowel: one long one; its two tones a contour)
      auto same = [&](size_t j) {
        if (!isV(j)) return false;
        char32_t r = w[j].c;
        if (kind == Kind::kYoruba) r = r == 'e' && w[j].dot ? kEps : r == 'o' && w[j].dot ? kOpenO : r;
        if (kind == Kind::kBambara && (r == 'e' || r == 'o') && w[j].tone == kTLow) r = r == 'e' ? kEps : kOpenO;
        if (kind == Kind::kWolof) return w[j].c == c && w[j].diaer == l.diaer;  // (óo, ée, ëe: one long vowel, the first letter's)
        if (kind == Kind::kWolof) r = r == 'e' ? (w[j].diaer ? 0x259 : w[j].tone == kTHigh ? 'e' : kEps) : r == 'o' ? (w[j].tone == kTHigh ? 'o' : kOpenO) : r;
        return r == q;
      };
      while (same(i + used)) {
        if (kind != Kind::kWolof && !(kind == Kind::kBambara && (w[i + used].c == 'e' || w[i + used].c == 'o'))) s.tone = contour(s.tone, w[i + used].tone);
        ++used;
      }
      s.ipa = encode(q);
      const size_t j = i + used;  // (the letter after the vowel)
      const bool tilde = l.tilde;
      // (a vowel after a nasal consonant, Yoruba: lightly nasal)
      if (kind == Kind::kYoruba && !out.empty() && !out.back().vowel && !out.back().syllabic && (out.back().ipa == "m" || out.back().ipa == "n") && kNasalAfter > 0)
        s.nasal = kNasalAfter;
      if (tilde) s.nasal = kNasal;
      // (a nasal that closes the syllable: the vowel nasal)
      const bool nLetter = letter(j) == 'n' || (kind != Kind::kYoruba && letter(j) == kEng);
      const bool ng = letter(j) == 'n' && letter(j + 1) == 'g' && !isV(j + 2) && kind != Kind::kYoruba;
      const bool closes = nLetter && !isV(j + 1) && !(letter(j) == 'n' && letter(j + 1) == 'y' && isV(j + 2)) &&
                          !(j + 1 >= n && ctx.nextInWord && vowelLetter(ctx.next)) && w[j].tone == kTNone;
      if (closes && kind == Kind::kYoruba) {
        s.nasal = kNasal;
        out.push_back(s);
        i = j + 1;
        continue;
      }
      if (closes && kind == Kind::kBambara) {
        const bool velarEnd = letter(j) == kEng || ng;  // (Mandinka's final ŋ, written ŋ or ng)
        s.nasal = velarEnd ? 0.5f * kNasal : kNasal;
        out.push_back(s);
        const size_t k = j + (ng ? 2 : 1);  // (the letter after the nasal)
        if (velarEnd) cons("\xc5\x8b");
        else if (k < n) cons(nasalAt(letter(k), lvAfter(k - 1)));  // (a consonant in the same text: the nasal at its place)
        else if (ctx.nextInWord && ctx.next) cons(nasalAt(ctx.next, false));  // (the word goes on: at the next consonant's place)
        i = k;
        continue;
      }
      out.push_back(s);
      i = j;
      continue;
    }
    // --- Consonants.
    const char32_t d = letter(i + 1), e = letter(i + 2);
    // (a nasal before another consonant, or alone: at that consonant's place; with no vowel in the text a syllable)
    const bool nasalLetter = c == 'n' || c == 'm';
    const bool beforeCons = i + 1 < n && !isV(i + 1) && !(c == 'n' && d == 'y' && isV(i + 2)) && !(c == 'n' && d == 'g' && kind != Kind::kYoruba && isV(i + 2) && i == 0 && ctx.first) && d != c;
    if (nasalLetter && (beforeCons || (!anyVowel && i + 1 >= n))) {
      Seg s;
      s.ipa = c == 'm' && !beforeCons ? "m" : nasalAt(after(i), lvAfter(i));
      if (c == 'm' && beforeCons && (d == 'b' || d == 'p' || d == 'm' || d == 'f')) s.ipa = "m";
      s.syllabic = !anyVowel || kind == Kind::kYoruba;
      s.tone = l.tone;
      out.push_back(s);
      ++i;
      continue;
    }
    if (kind != Kind::kYoruba) {
      if (c == 't' && d == 'c' && e == 'h') { cons("\xca\xa7"); i += 3; continue; }                  // tch: ʧ
      if (c == 'd' && (d == 'j' || (d == 'y' && isV(i + 2)))) { cons("\xca\xa4"); i += 2; continue; }  // dj, dy: ʤ
      if (c == 't' && d == 'y' && isV(i + 2)) { cons("\xca\xa7"); i += 2; continue; }                // ty: ʧ
      if (c == 'c' && d == 'h') { cons("\xca\x83"); i += 2; continue; }                              // ch: ʃ
      if (c == 'k' && d == 'h') { cons("x"); i += 2; continue; }
      if ((c == 'g' && d == 'n' && isV(i + 2)) || (c == 'n' && d == 'y' && isV(i + 2))) { cons("\xc9\xb2"); i += 2; continue; }  // gn, ny: ɲ
      if (c == 'n' && d == 'g' && isV(i + 2)) { cons("\xc5\x8b"); i += 2; continue; }               // ng at a word's beginning: ŋ
      if (c == 'n' && d == 'g' && i + 2 >= n) { cons("\xc5\x8b"); i += 2; continue; }
    }
    if (c == 's' && d == 'h') { cons("\xca\x83"); i += 2; continue; }
    if ((c == 'g' && d == 'b') || (c == 'k' && d == 'p')) {
      Seg s;
      s.ipa = c == 'g' ? "b" : "p";
      s.labioVelar = true;
      out.push_back(s);
      i += 2;
      continue;
    }
    if (kind == Kind::kYoruba && c == 'p') {
      Seg s;
      s.ipa = "p";
      s.labioVelar = true;
      out.push_back(s);
      ++i;
      continue;
    }
    switch (c) {
      case 's': cons(l.dot ? "\xca\x83" : "s"); break;
      case 'c': cons(kind == Kind::kYoruba ? "k" : "\xca\xa7"); break;  // c: ʧ
      case 'j': cons("\xca\xa4"); break;                                   // j: ʤ (Yoruba's ɟ nearest)
      case 'y': cons("j"); break;
      case 'r': cons("\xc9\xbe"); break;                                   // ɾ
      case 'g': cons("\xc9\xa1"); break;
      case 'q': cons("k"); break;
      case 'x': cons(kind == Kind::kWolof ? "x" : "s"); break;
      case kNy: cons("\xc9\xb2"); break;
      case kEng: cons("\xc5\x8b"); break;
      case 'b': case 'd': case 'f': case 'h': case 'k': case 'l': case 'm': case 'n': case 'p': case 't': case 'v': case 'w': case 'z':
        cons(std::string(1, char(c)).c_str());
        break;
      default: break;
    }
    ++i;
    if (letter(i) == c && !vowelLetter(c)) ++i;  // (a doubled consonant: one)
  }
  return out;
}

// --- A note's syllable: what comes before its vowel, the vowel (two: the score's two vowels on one note), what
// closes it, and its tone.
struct Syl {
  std::vector<Seg> onset, nuc, coda;
  int tone = kTNone;
  bool wordStart = true, wordEnd = true, stressed = false, light = false, toneKnown = false;
};

void assemble(const std::vector<Seg>& segs, Syl* y) {
  int last = -1;
  for (size_t k = 0; k < segs.size(); ++k)
    if (segs[k].vowel) last = int(k);
  if (last < 0)  // (no vowel: the syllabic nasal is the syllable)
    for (size_t k = 0; k < segs.size(); ++k)
      if (segs[k].syllabic) last = int(k);
  if (last < 0) {
    y->onset.insert(y->onset.end(), segs.begin(), segs.end());
    return;
  }
  int first = last;
  if (last > 0 && segs[size_t(last)].vowel && segs[size_t(last) - 1].vowel) first = last - 1;
  y->onset.insert(y->onset.end(), segs.begin(), segs.begin() + first);
  y->nuc.insert(y->nuc.end(), segs.begin() + first, segs.begin() + last + 1);
  y->coda.insert(y->coda.end(), segs.begin() + last + 1, segs.end());
  int t = kTNone;
  for (const Seg& s : y->nuc) t = contour(t, s.tone);
  y->tone = t;
}

// --- The sounds of the IPA, by puhuja's reader (the French reader's settings: p t k without a breath puff, a clear
// l; setIpaIberian: ɾ one tap).
bool soundOf(const std::string& ipa, Sound* out) {
  struct Reading {
    std::unique_ptr<puhuja::Synth> synth;
    std::map<std::string, std::vector<Sound>> known;
  };
  thread_local Reading r;
  auto it = r.known.find(ipa);
  if (it == r.known.end()) {
    if (!r.synth) {
      r.synth = std::make_unique<puhuja::Synth>(48000.0f);
      if (const puhuja::Language* L = puhuja::findLanguage("fr")) puhuja::languageSetup(*L, *r.synth);
      r.synth->setIpaReadings({});  // (not the close e, o, ø of French)
      r.synth->setIpaIberian(true);
    }
    it = r.known.emplace(ipa, r.synth->ipaSounds(ipa)).first;
  }
  if (it->second.empty()) return false;
  *out = it->second.front();
  return true;
}

void sounds(const std::vector<Seg>& from, bool nucleus, std::vector<P>* ph, std::vector<puhuja::Synth::Shape>* art) {
  // k͡p ɡ͡b: the lips' stop with the tongue's body this share of the way to u's shape (high and back, at the velum).
  static const float kLabioVelar = float(knob("PJ_LYRICS_LABIOVELAR_MIX", 0.7));
  for (size_t k = 0; k < from.size(); ++k) {
    Sound s;
    if (!soundOf(from[k].ipa, &s)) continue;
    if (from[k].nasal >= 0) s.shape.nasal = from[k].nasal;
    if (from[k].labioVelar && kLabioVelar > 0) s.shape.shapeAs = static_cast<unsigned char>(1 + static_cast<int>(P::U)), s.shape.shapeMix = kLabioVelar;
    if (nucleus && k > 0) s.shape.nonSyllabic = true;
    ph->push_back(s.ph);
    art->push_back(s.shape);
  }
}

LyricSyl lyricOf(const Syl& y) {
  LyricSyl l;
  sounds(y.onset, false, &l.onset, &l.onsetArt);
  sounds(y.nuc, true, &l.nucleus, &l.nucleusArt);
  sounds(y.coda, false, &l.coda, &l.codaArt);
  if (l.nucleus.empty()) {
    l.nucleus = {P::Schwa};
    l.nucleusArt = {puhuja::Synth::Shape()};
  }
  l.wordStart = y.wordStart;
  l.wordEnd = y.wordEnd;
  l.stressed = y.stressed && !y.light;
  l.light = y.light;
  return l;
}

const char* toneMark(int t, bool known) {
  switch (t) {
    case kTHigh: return "\xcb\xa5";
    case kTLow: return "\xcb\xa9";
    case kTFall: return "\xcb\xa5\xcb\xa9";
    case kTRise: return "\xcb\xa9\xcb\xa5";
    case kTMid: return "\xcb\xa7";
    default: return known ? "\xcb\xa7" : "";
  }
}

std::string ipaOf(const Syl& y) {
  std::string t;
  auto add = [&](const Seg& s) {
    if (s.labioVelar) t += s.ipa == "b" ? "\xc9\xa1\xcd\xa1" "b" : "k\xcd\xa1p";
    else t += s.ipa;
    if (s.nasal > 0) t += "\xcc\x83";
    if (s.syllabic) t += "\xcc\xa9";
  };
  for (const Seg& s : y.onset) add(s);
  for (const Seg& s : y.nuc) add(s);
  for (const Seg& s : y.coda) add(s);
  t += toneMark(y.tone, y.toneKnown);
  return t;
}

// --- Yoruba's common words as a text without marks has them, with their dots and tones.
const std::map<std::string, std::vector<Let>>& yorubaWords() {
  static const std::map<std::string, std::vector<Let>> m = [] {
    std::map<std::string, std::vector<Let>> r;
    for (const char* w : {"iṣẹ́", "olúwa", "kò", "lè", "bàjẹ́", "ọlọ́run", "ọba", "ọmọ", "ilé", "ẹ̀gbọ́n", "gbogbo", "àpàlà", "bàbá", "ìyá", "yorùbá",
                          "èkó", "owó", "dúpẹ́", "ọpẹ́", "ni", "ti", "sí", "fún", "jésù", "ayọ̀", "ìfẹ́", "ọ̀rọ̀", "ọ̀run", "ayé", "orúkọ", "ọ̀rẹ́",
                          "ènìyàn", "ọmọdé", "àgbà", "ìgbà", "ojúmọ́", "kú", "ṣe", "jẹ́", "àwa", "àwọn", "èmi", "ìwọ", "òun", "lọ", "dé", "rí", "dára",
                          "púpọ̀", "ńlá", "kékeré", "títí", "láéláé", "òkè", "odò", "omi", "iná", "orí", "ojú", "ẹsẹ̀", "ọkàn", "ògo", "mímọ́", "wá",
                          "àṣẹ", "ẹ̀yin", "ọjọ́", "ìlú", "orin", "ìbùkún", "olùgbàlà", "mi", "wa", "rẹ", "yin", "a", "kí", "tí", "pẹ̀lú", "àti",
                          "ẹ", "jẹ", "gbà", "gbé", "fẹ́", "mọ̀", "ọ̀nà", "àánú", "ore", "halelúyà", "àmín"}) {
      const std::vector<Let> ls = lettersOf(decode(w));
      std::string bare;
      for (const Let& l : ls) bare += encode(l.c);
      r.emplace(bare, ls);
    }
    return r;
  }();
  return m;
}

const std::set<std::string>& lightWords(Kind kind) {
  static const std::set<std::string> bm = {"ye", "ka", "ni", "la", "na", "ma", "b\xc9\x9b", "t\xc9\x9b", "ko", "o", "i", "a", "n", "u", "an", "aw", "f\xc9\x9b", "de", "wa", "k"};
  static const std::set<std::string> yo = {"ni", "ti", "o", "a", "si", "ki", "fi", "l", "n", "t", "k"};
  static const std::set<std::string> wo = {"ak", "ci", "bi", "yi", "gi", "la", "na", "ma", "di", "te", "mu"};
  return kind == Kind::kBambara ? bm : kind == Kind::kYoruba ? yo : wo;
}

Kind kindOf(LyricLang l) { return l == LyricLang::kYoruba ? Kind::kYoruba : l == LyricLang::kWolof ? Kind::kWolof : Kind::kBambara; }

// The whole reading: each text's syllable.
std::vector<Syl> readAll(const std::vector<std::string>& texts, LyricLang lang) {
  const Kind kind = kindOf(lang);
  struct Word {
    std::vector<std::vector<Let>> syl;
    std::vector<size_t> note;
    bool breakAfter = false, known = false;
  };
  std::vector<Word> words;
  bool songMarked = false;  // (a tone mark anywhere: the song writes its tones, and no mark is the mid tone)
  {
    Word cur;
    auto flush = [&]() {
      if (!cur.syl.empty()) words.push_back(cur);
      cur = Word();
    };
    for (size_t i = 0; i < texts.size(); ++i) {
      std::vector<std::vector<char32_t>> pieces(1);
      for (char32_t c : decode(texts[i])) {
        if (c == '_' || c == 0x203f || c == ' ' || c == 0xa0) pieces.emplace_back();
        else pieces.back().push_back(c);
      }
      for (size_t pc = 0; pc < pieces.size(); ++pc) {
        const std::vector<char32_t>& p = pieces[pc];
        const bool goesOn = pc + 1 == pieces.size() && !p.empty() && p.back() == '-';
        bool stop = false;
        for (char32_t c : p) stop = stop || c == ',' || c == ';' || c == ':' || c == '.' || c == '!' || c == '?';
        const std::vector<Let> l = lettersOf(p);
        if (l.empty()) continue;
        for (const Let& x : l) songMarked = songMarked || x.tone == kTHigh || x.tone == kTLow;
        cur.syl.push_back(l);
        cur.note.push_back(i);
        if (stop) cur.breakAfter = true;
        if (!goesOn) flush();
      }
    }
    flush();
  }
  // (Yoruba written with no tone marks at all: the common words' dots and tones)
  if (kind == Kind::kYoruba && !songMarked)
    for (Word& wd : words) {
      std::string bare;
      bool plain = true;
      for (const auto& s : wd.syl)
        for (const Let& l : s) bare += encode(l.c), plain = plain && !l.dot && l.tone == kTNone;
      auto it = yorubaWords().find(bare);
      if (!plain || it == yorubaWords().end()) continue;
      size_t k = 0;
      for (auto& s : wd.syl)
        for (Let& l : s) l = it->second[k++];
      wd.known = true;
    }
  std::vector<std::vector<Syl>> onNote(texts.size());
  for (size_t wi = 0; wi < words.size(); ++wi) {
    const Word& wd = words[wi];
    std::string bare;
    for (const auto& s : wd.syl)
      for (const Let& l : s) bare += encode(l.c);
    const bool light = wd.syl.size() == 1 && lightWords(kind).count(bare) > 0;
    for (size_t k = 0; k < wd.syl.size(); ++k) {
      Ctx ctx;
      ctx.first = k == 0;
      ctx.last = k + 1 == wd.syl.size();
      if (!ctx.last) ctx.next = wd.syl[k + 1][0].c, ctx.nextInWord = true;
      else if (!wd.breakAfter && wi + 1 < words.size()) ctx.next = words[wi + 1].syl[0][0].c;
      Syl y;
      assemble(read(wd.syl[k], kind, ctx), &y);
      y.wordStart = ctx.first;
      y.wordEnd = ctx.last;
      y.light = light;
      // (Mande and Wolof words lean on their first syllable; Yoruba has no stress: its tones carry the word)
      y.stressed = kind != Kind::kYoruba && ctx.first && !light;
      y.toneKnown = y.tone != kTNone || (kind == Kind::kYoruba && (songMarked || wd.known));
      if (kind == Kind::kWolof) y.toneKnown = false, y.tone = kTNone;
      onNote[wd.note[k]].push_back(y);
    }
  }
  std::vector<Syl> done(texts.size());
  for (size_t i = 0; i < texts.size(); ++i) {
    if (onNote[i].empty()) continue;
    Syl y = onNote[i].back();
    // (several syllables on one note: the last one's vowel is the note's, the others are said before it)
    std::vector<Seg> before;
    for (size_t k = 0; k + 1 < onNote[i].size(); ++k) {
      const Syl& a = onNote[i][k];
      before.insert(before.end(), a.onset.begin(), a.onset.end());
      before.insert(before.end(), a.nuc.begin(), a.nuc.end());
      before.insert(before.end(), a.coda.begin(), a.coda.end());
    }
    y.onset.insert(y.onset.begin(), before.begin(), before.end());
    y.wordStart = onNote[i].front().wordStart;
    done[i] = y;
  }
  return done;
}

struct Hint { std::string lang; };
Hint& hint() {
  static Hint h;
  return h;
}

std::string lowAscii(const std::string& s) {
  std::string o;
  for (char c : s) o.push_back(c == '_' ? '-' : char(std::tolower(uint8_t(c))));
  return o;
}

// The marks of Bambara and of Yoruba in a song's words.
struct Marks {
  int bmLetters = 0, yoLetters = 0, bmStrong = 0, yoStrong = 0, bmWeak = 0, yoWeak = 0, words = 0, open = 0, foreign = 0;
};

Marks marksOf(const std::vector<std::string>& texts) {
  static const std::set<std::string> bmStrong = {"jeli", "jali", "djeli", "djali", "jeliya", "jaliya", "sunjata", "sundiata", "sunjara", "mansa", "kelen", "jamana", "fasa", "kaira", "jarabi", "lamban",
                                                 "keita", "manden", "mande", "mandeng", "simbon", "sogolon", "faama", "muso", "bamana", "bamako", "kuma", "fila", "duniya", "kono", "saya", "kele", "tunya",
                                                 "jeliw", "ngoni", "balafon", "donkili", "tariku", "kelefa", "allah", "kanu", "diarabi", "fakoli", "tiramakan", "sumaoro", "konate", "kuyate", "jabate", "sisoko"};
  static const std::set<std::string> bmWeak = {"ye", "ka", "ni", "la", "ma", "na", "ko", "don", "ala", "i", "ce", "an", "kan", "den", "be", "te", "fo", "o", "a", "n", "bi", "ba", "ke", "so", "wa", "mali", "ne", "di", "min", "to", "ta"};
  static const std::set<std::string> yoStrong = {"oluwa", "olorun", "oba", "omo", "ise", "baje", "gbogbo", "awon", "yoruba", "eko", "dupe", "iya", "egbon", "apala", "oruko", "eniyan", "alafia", "oluwa", "orisa",
                                                 "ogun", "sango", "oya", "osun", "ile", "ife", "ayo", "olodumare", "jowo", "kabiyesi", "oriki", "omode", "agba", "oyinbo", "naijiria", "ibadan", "awa", "emi", "iwo", "okan", "ogo"};
  static const std::set<std::string> yoWeak = {"ni", "ti", "o", "a", "wa", "ko", "le", "mo", "fun", "si", "ki", "se", "baba", "lo", "de", "ri", "mi", "re", "e", "je", "ku", "yin", "pe", "ba", "fi", "to", "bi", "wo", "ju", "ma"};
  Marks m;
  std::string word;
  bool vowelEnd = false;
  auto flush = [&]() {
    if (word.empty()) return;
    ++m.words;
    if (vowelEnd) ++m.open;
    if (bmStrong.count(word)) ++m.bmStrong;
    if (bmWeak.count(word)) ++m.bmWeak;
    if (yoStrong.count(word)) ++m.yoStrong;
    if (yoWeak.count(word)) ++m.yoWeak;
    word.clear();
  };
  for (const std::string& t : texts) {
    std::vector<std::vector<char32_t>> pieces(1);
    for (char32_t c : decode(t)) {
      if (c == '_' || c == 0x203f || c == ' ' || c == 0xa0) pieces.emplace_back();
      else pieces.back().push_back(c);
    }
    for (size_t pc = 0; pc < pieces.size(); ++pc) {
      const std::vector<char32_t>& p = pieces[pc];
      const bool goesOn = pc + 1 == pieces.size() && !p.empty() && p.back() == '-';
      for (char32_t raw : p) {
        const char32_t c = lower(raw);
        // (letters of other languages: Vietnamese's, German's, the Iberian ones, the Indian transliteration's)
        if (c == 0x111 || c == 0x1b0 || c == 0x1a1 || c == 0x103 || c == 0xdf || c == 0xe7 || c == 0xfc || c == 0xe4 || c == 0xf6 || c == 0xf1 || c == 0xe3 || c == 0xf5 || c == 0xbf || c == 0xa1 ||
            (c >= 0x1ea0 && c <= 0x1ef9 && c != 0x1eb9 && c != 0x1ecd) || c == 0x1e6d || c == 0x1e0d || c == 0x1e47 || c == 0x1e43 || c == 0x1e25 || c == 0x15b || c == 0x1e5b ||
            c == 0x101 || c == 0x12b || c == 0x16b)
          ++m.foreign;
        if (c == kEps || c == kOpenO || c == kNy || c == kEng) ++m.bmLetters;  // (the letters themselves: a ñ is no sign of Bambara)
      }
      const std::vector<Let> ls = lettersOf(p);
      for (const Let& l : ls) {
        if (l.dot && (l.c == 'e' || l.c == 'o')) ++m.yoLetters;  // (ẹ ọ; a dotted ṣ is other languages' too)
        // (the base letters: è ò as Bambara's open vowels fold to e o, as a text without them has them)
        word += l.c == kEps ? "e" : l.c == kOpenO ? "o" : l.c == kNy ? "ny" : l.c == kEng ? "ng" : encode(l.c);
        vowelEnd = vowelLetter(l.c) || l.c == 'n' || l.c == kEng;
      }
      if (!goesOn) flush();
    }
  }
  flush();
  return m;
}

bool guess(const std::vector<std::string>& texts, LyricLang* lang, std::string* why) {
  const std::string xl = lowAscii(hint().lang);
  LyricLang byCode;
  if (!xl.empty() && westAfricanByCode(xl.substr(0, xl.find('-')), &byCode)) {
    *lang = byCode;
    if (why) *why = "the score's xml:lang " + hint().lang;
    return true;
  }
  if (!xl.empty()) return false;  // (the score names another language: its word stands)
  const Marks m = marksOf(texts);
  if (m.words == 0 || m.foreign > 0) return false;
  char b[200];
  std::snprintf(b, sizeof b, "Bambara's letters %d and words %d (+%d shared), Yoruba's letters %d and words %d (+%d shared), of %d words", m.bmLetters, m.bmStrong, m.bmWeak,
                m.yoLetters, m.yoStrong, m.yoWeak, m.words);
  if (why) *why = b;
  // The languages' own letters decide; without them two of a language's own words at least, its words (the shared
  // short ones too) two fifths of all, and nearly every word ending in a vowel or a nasal.
  const int bm = 3 * m.bmLetters + 2 * m.bmStrong + m.bmWeak, yo = 3 * m.yoLetters + 2 * m.yoStrong + m.yoWeak;
  const bool shape = 10 * m.open >= 9 * m.words;
  // (one such letter alone is not enough: two, or one with a word of the language)
  const bool bmBy = m.bmLetters >= 2 || (m.bmLetters == 1 && m.bmStrong + m.bmWeak >= 1), yoBy = m.yoLetters >= 2 || (m.yoLetters == 1 && m.yoStrong + m.yoWeak >= 1);
  const bool isBm = bmBy || (m.bmStrong >= 2 && 5 * (m.bmStrong + m.bmWeak) >= 2 * m.words && shape);
  const bool isYo = yoBy || (m.yoStrong >= 2 && 5 * (m.yoStrong + m.yoWeak) >= 2 * m.words && shape);
  if (!isBm && !isYo) return false;
  *lang = isBm && (!isYo || bm >= yo) ? LyricLang::kBambara : LyricLang::kYoruba;
  return true;
}

}  // namespace

bool westAfricanHasLetters(const std::string& text) {
  for (char32_t c : decode(text)) {
    const char32_t v = lower(c);
    if (v == kEps || v == kOpenO || v == kNy || v == kEng || v == 0x1eb9 || v == 0x1ecd || v == 0x1e63 || v == 0x144 || v == 0x1f9 || v == 0x1e3f) return true;
  }
  return false;
}

bool lyricWestAfrican(LyricLang l) { return l == LyricLang::kBambara || l == LyricLang::kYoruba || l == LyricLang::kWolof; }

void setWestAfricanScoreHint(const std::string& xmlLang) { hint().lang = xmlLang; }

bool westAfricanByCode(const std::string& code, LyricLang* lang) {
  const std::string c = lowAscii(code);
  if (c == "bm" || c == "bam" || c == "man" || c == "mnk" || c == "dyu" || c == "emk") { *lang = LyricLang::kBambara; return true; }
  if (c == "yo" || c == "yor") { *lang = LyricLang::kYoruba; return true; }
  if (c == "wo" || c == "wol") { *lang = LyricLang::kWolof; return true; }
  return false;
}

bool westAfricanGuess(const std::vector<std::string>& texts, LyricLang* lang) { return guess(texts, lang, nullptr); }

std::string westAfricanWhy(const std::vector<std::string>& texts, LyricLang lang) {
  LyricLang g;
  std::string why;
  if (guess(texts, &g, &why) && g == lang) return why;
  return "chosen by PJ_SINGER_LANG" + (why.empty() ? std::string() : " (" + why + ")");
}

std::vector<LyricSyl> westAfricanSyllables(const std::vector<std::string>& texts, LyricLang lang) {
  const std::vector<Syl> syl = readAll(texts, lang);
  std::vector<LyricSyl> done(texts.size());
  std::string trace;
  for (size_t i = 0; i < texts.size(); ++i) {
    done[i] = lyricOf(syl[i]);
    done[i].text = texts[i];
    trace += (syl[i].wordStart ? " " : ".") + ipaOf(syl[i]);
  }
  static const bool kTrace = knob("PJ_LYRICS_TRACE", 0) > 0;
  if (kTrace) std::fprintf(stderr, "lyrics %s:%s\n", lang == LyricLang::kYoruba ? "yo" : lang == LyricLang::kWolof ? "wo" : "bm", trace.c_str());
  return done;
}

std::vector<WaTone> westAfricanTones(const std::vector<std::string>& texts, LyricLang lang) {
  const std::vector<Syl> syl = readAll(texts, lang);
  std::vector<WaTone> out(texts.size(), WaTone::kNone);
  for (size_t i = 0; i < texts.size(); ++i) {
    const Syl& y = syl[i];
    if (!y.toneKnown) continue;
    out[i] = y.tone == kTHigh ? WaTone::kHigh : y.tone == kTLow ? WaTone::kLow : y.tone == kTFall ? WaTone::kFall : y.tone == kTRise ? WaTone::kRise : WaTone::kMid;
  }
  return out;
}

void westAfricanSetup(LyricLang, puhuja::Synth& synth) {
  if (const puhuja::Language* L = puhuja::findLanguage("fr")) puhuja::languageSetup(*L, synth);  // (p t k without a breath puff, a clear l)
  synth.setIpaReadings({});  // (not the close e, o, ø of French)
  synth.setIpaIberian(true);
}

}  // namespace pajupilli
