// Hindi and Braj words, sargam and tarana syllables for the singer: lyrics_hindi.h.
#include "lyrics_hindi.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <set>

#include "knob.h"
#include "puhuja/langreader.h"
#include "sing_hindustani.h"

namespace pajupilli {
namespace {

using P = puhuja::Ph;
using U = std::u32string;
using Sound = puhuja::Synth::Sound;

U decode(const std::string& s) {
  U out;
  for (size_t i = 0; i < s.size();) {
    const uint8_t c = uint8_t(s[i]);
    int n = c < 0x80 ? 1 : (c & 0xe0) == 0xc0 ? 2 : (c & 0xf0) == 0xe0 ? 3 : (c & 0xf8) == 0xf0 ? 4 : 1;
    char32_t cp = n == 1 ? c : n == 2 ? (c & 0x1f) : n == 3 ? (c & 0x0f) : (c & 0x07);
    for (int k = 1; k < n && i + size_t(k) < s.size(); ++k) cp = (cp << 6) | (uint8_t(s[i + size_t(k)]) & 0x3f);
    out.push_back(cp);
    i += size_t(n);
  }
  return out;
}

bool devanagari(char32_t c) { return c >= 0x900 && c <= 0x97f; }

// IAST's letters beyond Latin-1, in lower case (the capitals are one below each).
constexpr char32_t kAa = 0x101, kIi = 0x12b, kUu = 0x16b, kRi = 0x1e5b, kNg = 0x1e45, kTt = 0x1e6d, kDd = 0x1e0d, kNn = 0x1e47,
                   kSh = 0x15b, kSs = 0x1e63, kMm = 0x1e43, kMdot = 0x1e41, kHh = 0x1e25, kNy = 0xf1, kEe = 0x113, kOo = 0x14d;

char32_t lower(char32_t c) {
  if (c >= 'A' && c <= 'Z') return c + 32;
  if (c == 0x100 || c == 0x12a || c == 0x16a || c == 0x1e5a || c == 0x1e44 || c == 0x1e6c || c == 0x1e0c || c == 0x1e46 || c == 0x15a ||
      c == 0x1e62 || c == 0x1e42 || c == 0x1e40 || c == 0x1e24 || c == 0x112 || c == 0x14c)
    return c + 1;
  if (c == 0xd1) return kNy;
  return c;
}

bool iastOnly(char32_t c) {  // (letters no other language of the singer's writes)
  return c == kRi || c == kNg || c == kTt || c == kDd || c == kNn || c == kSs || c == kMm || c == kMdot || c == kHh;  // (not ś: Polish has it)
}
bool iastLetter(char32_t c) { return iastOnly(c) || c == kSh || c == kAa || c == kIi || c == kUu || c == kEe || c == kOo; }

// A sound as read: a consonant ("k", "kh", "T" ...) or a vowel ("a" the inherent one, "aa", "i", "ii", "u", "uu", "e",
// "ai", "o", "au").
struct Tok {
  std::string c;
  bool vowel = false;
  bool inherent = false;  // (Devanagari's unwritten a)
  bool nasal = false;     // (a vowel under anusvara or chandrabindu)
};

bool isVowelCode(const std::string& c) {
  static const std::set<std::string> v = {"a", "aa", "i", "ii", "u", "uu", "e", "ai", "o", "au"};
  return v.count(c) > 0;
}
Tok cons(const char* c) { return Tok{c, false, false, false}; }
Tok vow(const char* c, bool inherent = false) { return Tok{c, true, inherent, false}; }

// --- Devanagari.
std::vector<Tok> readDeva(const U& s) {
  static const char* kCons[] = {"k", "kh", "g", "gh", "ng", "c", "ch", "j", "jh", "ny", "T", "Th", "D", "Dh", "N", "t", "th", "d", "dh", "n", "n",
                                "p", "ph", "b", "bh", "m", "y", "r", "r", "l", "l", "l", "v", "sh", "Sh", "s", "h"};  // (0x915 .. 0x939)
  static const char* kNukta[] = {"q", "x", "G", "z", "R", "Rh", "f", "y"};  // (0x958 .. 0x95f)
  std::vector<Tok> out;
  bool pending = false;  // (a consonant's inherent a not yet written or cancelled)
  auto settle = [&]() {
    if (pending) out.push_back(vow("a", true));
    pending = false;
  };
  for (char32_t c : s) {
    if (c >= 0x915 && c <= 0x939) { settle(); out.push_back(cons(kCons[c - 0x915])); pending = true; continue; }
    if (c >= 0x958 && c <= 0x95f) { settle(); out.push_back(cons(kNukta[c - 0x958])); pending = true; continue; }
    if (c == 0x93c) {  // (the nukta under the consonant before)
      if (!out.empty() && !out.back().vowel) {
        std::string& k = out.back().c;
        k = k == "k" ? "q" : k == "kh" ? "x" : k == "g" ? "G" : k == "j" ? "z" : k == "D" ? "R" : k == "Dh" ? "Rh" : k == "ph" ? "f" : k;
      }
      continue;
    }
    if (c == 0x94d) { pending = false; continue; }  // (the virama)
    const char* v = nullptr;
    bool matra = false;
    switch (c) {
      case 0x905: v = "a"; break;
      case 0x906: v = "aa"; break;
      case 0x907: v = "i"; break;
      case 0x908: v = "ii"; break;
      case 0x909: v = "u"; break;
      case 0x90a: v = "uu"; break;
      case 0x90d: case 0x90e: case 0x90f: v = "e"; break;
      case 0x910: v = "ai"; break;
      case 0x911: case 0x912: case 0x913: v = "o"; break;
      case 0x914: v = "au"; break;
      case 0x93e: v = "aa", matra = true; break;
      case 0x93f: v = "i", matra = true; break;
      case 0x940: v = "ii", matra = true; break;
      case 0x941: v = "u", matra = true; break;
      case 0x942: v = "uu", matra = true; break;
      case 0x945: case 0x946: case 0x947: v = "e", matra = true; break;
      case 0x948: v = "ai", matra = true; break;
      case 0x949: case 0x94a: case 0x94b: v = "o", matra = true; break;
      case 0x94c: v = "au", matra = true; break;
      default: break;
    }
    if (v) {
      if (matra) pending = false;
      else settle();
      out.push_back(vow(v));
      continue;
    }
    if (c == 0x90b) { settle(); out.push_back(cons("r")); out.push_back(vow("i")); continue; }  // (ऋ: ri)
    if (c == 0x943) { pending = false; out.push_back(cons("r")); out.push_back(vow("i")); continue; }
    if (c == 0x901 || c == 0x902 || c == 0x900) {  // (chandrabindu, anusvara: on the vowel before)
      settle();
      if (!out.empty() && out.back().vowel) out.back().nasal = true;
      continue;
    }
    // (the visarga, the danda, digits, the avagraha: not sung)
  }
  settle();
  return out;
}

// --- The Roman letters. iast: IAST as written ("c" च, "ch" छ, "a" always the short one); else the songbooks' loose
// kind ("ch" च, "chh" छ, "sh", doubled vowels long).
std::vector<Tok> readRoman(const U& s, bool iast) {
  std::vector<Tok> out;
  auto at = [&](size_t i) -> char32_t { return i < s.size() ? s[i] : 0; };
  auto isV = [](char32_t c) { return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u' || c == kAa || c == kIi || c == kUu || c == kEe || c == kOo; };
  for (size_t i = 0; i < s.size();) {
    const char32_t c = s[i], d = at(i + 1), e = at(i + 2);
    auto take = [&](Tok t, size_t n) { out.push_back(std::move(t)); i += n; };
    // (a combining tilde or chandrabindu's m̐ after a vowel, a "~": the vowel nasal)
    if (c == 0x303 || c == 0x310 || c == '~') { if (!out.empty() && out.back().vowel) out.back().nasal = true; ++i; continue; }
    if (c == kMm || c == kMdot) { if (!out.empty() && out.back().vowel) out.back().nasal = true; ++i; continue; }
    if (c == 'm' && d == 0x310) { if (!out.empty() && out.back().vowel) out.back().nasal = true; i += 2; continue; }
    if (c == kHh) { ++i; continue; }  // (the visarga)
    // vowels
    if (c == kAa || (c == 'a' && d == 'a')) { take(vow("aa"), c == kAa ? 1 : 2); continue; }
    if (c == 'a' && d == 'i') { take(vow("ai"), 2); continue; }
    if (c == 'a' && d == 'u') { take(vow("au"), 2); continue; }
    if (!iast && c == 'o' && d == 'u') { take(vow("au"), 2); continue; }
    if (c == kIi || (c == 'e' && d == 'e') || (c == 'i' && d == 'i')) { take(vow("ii"), c == kIi ? 1 : 2); continue; }
    if (c == kUu || (c == 'o' && d == 'o') || (c == 'u' && d == 'u')) { take(vow("uu"), c == kUu ? 1 : 2); continue; }
    if (c == 'a') { take(vow("a"), 1); continue; }
    if (c == 'i') { take(vow("i"), 1); continue; }
    if (c == 'u') { take(vow("u"), 1); continue; }
    if (c == 'e' || c == kEe) { take(vow("e"), 1); continue; }
    if (c == 'o' || c == kOo) { take(vow("o"), 1); continue; }
    if (c == kRi) {  // (IAST's vowel ṛ; before a vowel the flap of ड़, as Hunterian writes it)
      if (isV(d)) { take(cons(d == 'h' ? "Rh" : "R"), 1); continue; }
      if (d == 'h' && isV(e)) { take(cons("Rh"), 2); continue; }
      out.push_back(cons("r")); out.push_back(vow("i")); ++i; continue;
    }
    // consonants, the aspirates first
    if (c == 'c' && d == 'h' && e == 'h') { take(cons("ch"), 3); continue; }
    if (c == 'c' && d == 'h') { take(cons(iast ? "ch" : "c"), 2); continue; }
    if (c == 'c') { take(cons(iast ? "c" : "k"), 1); continue; }
    if (c == 'k' && d == 'h') { take(cons("kh"), 2); continue; }
    if (c == 'g' && d == 'h') { take(cons("gh"), 2); continue; }
    if (c == 'j' && d == 'h') { take(cons("jh"), 2); continue; }
    if (c == 'j' && d == kNy) { out.push_back(cons("g")); out.push_back(cons("y")); i += 2; continue; }  // (jñ: gy)
    if (c == kTt && d == 'h') { take(cons("Th"), 2); continue; }
    if (c == kDd && d == 'h') { take(cons("Dh"), 2); continue; }
    if (c == kTt) { take(cons("T"), 1); continue; }
    if (c == kDd) { take(cons("D"), 1); continue; }
    if (c == kNn) { take(cons("N"), 1); continue; }
    if (c == kNg) { take(cons("ng"), 1); continue; }
    if (c == kNy) { take(cons("ny"), 1); continue; }
    if (c == kSh) { take(cons("sh"), 1); continue; }
    if (c == kSs) { take(cons("Sh"), 1); continue; }
    if (c == 's' && d == 'h') { take(cons("sh"), 2); continue; }
    if (c == 't' && d == 'h') { take(cons("th"), 2); continue; }
    if (c == 'd' && d == 'h') { take(cons("dh"), 2); continue; }
    if (c == 'p' && d == 'h') { take(cons("ph"), 2); continue; }
    if (c == 'b' && d == 'h') { take(cons("bh"), 2); continue; }
    if (c == 'n' && d == 'g' && !isV(e) && e != 'h') { take(cons("ng"), 2); continue; }  // ("rang": ŋ; "ganga": n + g below)
    const char* one = nullptr;
    switch (c) {
      case 'k': one = "k"; break;   case 'g': one = "g"; break;   case 'j': one = "j"; break;
      case 't': one = "t"; break;   case 'd': one = "d"; break;   case 'n': one = "n"; break;
      case 'p': one = "p"; break;   case 'b': one = "b"; break;   case 'm': one = "m"; break;
      case 'y': one = "y"; break;   case 'r': one = "r"; break;   case 'l': one = "l"; break;
      case 'v': case 'w': one = "v"; break;
      case 's': one = "s"; break;   case 'h': one = "h"; break;   case 'q': one = "q"; break;
      case 'x': one = "x"; break;   case 'z': one = "z"; break;   case 'f': one = "f"; break;
      default: break;
    }
    if (one) {
      // (a doubled consonant in one syllable: one, long by its place in the note; not said twice)
      if (!out.empty() && !out.back().vowel && out.back().c == one) { ++i; continue; }
      take(cons(one), 1);
      continue;
    }
    ++i;  // (punctuation, a digit, an apostrophe)
  }
  return out;
}

// The common words of bandish, bhajan and tarana whose loose spelling hides a vowel's length, a nasal vowel or a
// retroflex, and the sargam: the word as sung, its sounds in this file's code ("~": the vowel nasal).
const std::map<std::string, const char*>& lexicon() {
  static const std::map<std::string, const char*> m = {
      // sargam
      {"sa", "s aa"}, {"re", "r e"}, {"ri", "r i"}, {"ga", "g aa"}, {"ma", "m aa"}, {"pa", "p aa"}, {"dha", "dh aa"}, {"ni", "n ii"},
      // tarana
      {"ta", "t aa"}, {"tom", "t o m"}, {"nom", "n o m"}, {"dere", "d e r e"}, {"dir", "d i r"}, {"nadir", "n aa d i r"},
      {"tana", "t a n a"}, {"tanana", "t a n a n a"}, {"dim", "d ii m"}, {"deem", "d ii m"}, {"yalali", "y a l a l ii"}, {"tadare", "t a d aa r e"},
      {"dani", "d aa n ii"}, {"odani", "o d aa n ii"}, {"tadani", "t a d aa n ii"}, {"tanom", "t a n o m"}, {"dhim", "dh i m"}, {"tadim", "t a d ii m"},
      // the songs' words
      {"ram", "r aa m"}, {"rama", "r aa m a"}, {"raja", "r aa j aa"}, {"raghupati", "r a gh u p a t i"}, {"raghav", "r aa gh a v"},
      {"raghava", "r aa gh a v a"}, {"sita", "s ii t aa"}, {"sitaram", "s ii t aa r aa m"}, {"patit", "p a t i t"}, {"pavan", "p aa v a n"},
      {"bhaj", "bh a j"}, {"pyare", "p y aa r e"}, {"tu", "t uu"}, {"ishwar", "ii sh v a r"}, {"allah", "a l aa h"}, {"tero", "t e r o"},
      {"nam", "n aa m"}, {"sab", "s a b"}, {"sanmati", "s a n m a t i"}, {"bhagwan", "bh a g v aa n"}, {"bhagavan", "bh a g a v aa n"},
      {"eri", "e r ii"}, {"aali", "aa l ii"}, {"ali", "a l ii"}, {"piya", "p i y aa"}, {"bin", "b i n"}, {"bina", "b i n aa"},
      {"sakhi", "s a kh ii"}, {"kal", "k a l"}, {"na", "n a"}, {"parat", "p a R a t"}, {"mohe", "m o h e"}, {"ghari", "gh a R ii"},
      {"pal", "p a l"}, {"chhin", "ch i n"}, {"din", "d i n"}, {"jab", "j a b"}, {"tab", "t a b"}, {"hari", "h a r i"},
      {"krishna", "k r i Sh N a"}, {"shyam", "sh y aa m"}, {"radha", "r aa dh aa"}, {"mora", "m o r aa"}, {"mori", "m o r ii"},
      {"tum", "t u m"}, {"main", "m ai~"}, {"mein", "m e~"}, {"men", "m e~"}, {"nahin", "n a h ii~"}, {"nahi", "n a h ii~"},
      {"haan", "h aa~"}, {"hain", "h ai~"}, {"hoon", "h uu~"}, {"hun", "h uu~"}, {"kyun", "k y uu~"}, {"kyon", "k y o~"},
      {"saiyan", "s ai y aa~"}, {"balma", "b a l m aa"}, {"kanha", "k aa n h aa"}, {"murali", "m u r a l ii"}, {"baje", "b aa j e"},
      {"man", "m a n"}, {"mana", "m a n a"}, {"prabhu", "p r a bh u"}, {"guru", "g u r u"}, {"darshan", "d a r sh a n"},
      {"ka", "k aa"}, {"ki", "k ii"}, {"gaye", "g a y e"}, {"aaye", "aa y e"}, {"aayo", "aa y o"}, {"langar", "l a ng a r"},
      {"dekho", "d e kh o"}, {"suno", "s u n o"}, {"ghar", "gh a r"}, {"nainan", "n ai n a n"}, {"nain", "n ai n"}, {"jiya", "j i y aa"},
      {"pani", "p aa n ii"}, {"rang", "r a ng"}, {"kahe", "k aa h e"}, {"jaoon", "j aa uu~"}, {"saware", "s aa~ v a r e"},
  };
  return m;
}

std::vector<Tok> coded(const char* code) {
  std::vector<Tok> out;
  std::string cur;
  auto flush = [&]() {
    if (cur.empty()) return;
    Tok t;
    if (cur.back() == '~') { t.nasal = true; cur.pop_back(); }
    t.c = cur;
    t.vowel = isVowelCode(cur);
    out.push_back(t);
    cur.clear();
  };
  for (const char* p = code; *p; ++p) {
    if (*p == ' ') flush();
    else cur.push_back(*p);
  }
  flush();
  return out;
}

// --- The words: each text's letters, the word it belongs to.
struct Text {
  U letters;         // lower case, the marks kept
  bool goesOn = false;
  bool deva = false;
  std::vector<Tok> tok;
};

std::vector<Text> textsOf(const std::vector<std::string>& texts, bool* iast) {
  std::vector<Text> out(texts.size());
  *iast = false;
  for (size_t i = 0; i < texts.size(); ++i) {
    std::string t = texts[i];
    while (!t.empty() && (t.back() == '_' || t.back() == ' ')) t.pop_back();
    out[i].goesOn = !t.empty() && t.back() == '-';
    for (char32_t c : decode(t)) {
      c = lower(c);
      if (devanagari(c)) out[i].deva = true;
      if (iastLetter(c)) *iast = true;
      if (c == '-' || c == '_' || c == ',' || c == '.' || c == ';' || c == ':' || c == '!' || c == '?' || c == '"' || c == '\'' || c == ' ' || c == 0x964 || c == 0x965) continue;
      out[i].letters.push_back(c);
    }
  }
  return out;
}

std::string ascii(const U& u) {
  std::string s;
  for (char32_t c : u) s.push_back(c < 0x80 ? char(c) : '?');
  return s;
}

void readAll(std::vector<Text>* tx, bool iast) {
  std::vector<Text>& t = *tx;
  for (size_t a = 0; a < t.size();) {
    size_t b = a;
    while (b + 1 < t.size() && t[b].goesOn) ++b;  // (the word: texts a .. b)
    bool deva = false;
    for (size_t k = a; k <= b; ++k) deva |= t[k].deva;
    for (size_t k = a; k <= b; ++k) t[k].tok = t[k].deva ? readDeva(t[k].letters) : readRoman(t[k].letters, iast);
    if (!deva && !iast) {
      // (the loose spelling: the word as the list has it, its sounds dealt to the written syllables where they
      // fall alike, vowel for vowel; else a word's last "a" long if it is the word's only vowel, its last "i" long)
      std::string word;
      for (size_t k = a; k <= b; ++k) word += ascii(t[k].letters);
      std::vector<Tok> loose;
      for (size_t k = a; k <= b; ++k) loose.insert(loose.end(), t[k].tok.begin(), t[k].tok.end());
      const auto it = lexicon().find(word);
      bool dealt = false;
      if (it != lexicon().end()) {
        const std::vector<Tok> exact = coded(it->second);
        bool alike = exact.size() == loose.size();
        for (size_t q = 0; alike && q < exact.size(); ++q) alike = exact[q].vowel == loose[q].vowel;
        if (alike) {
          size_t q = 0;
          for (size_t k = a; k <= b; ++k)
            for (Tok& x : t[k].tok) x = exact[q++];
          dealt = true;
        } else if (a == b) {  // (a word on one note: as the list has it)
          t[a].tok = exact;
          dealt = true;
        }
      }
      if (!dealt && !t[b].tok.empty() && t[b].tok.back().vowel) {
        int vowels = 0;
        for (const Tok& x : loose) vowels += x.vowel;
        Tok& last = t[b].tok.back();
        if (last.c == "a" && vowels == 1) last.c = "aa";
        else if (last.c == "i") last.c = "ii";
      }
    }
    // The inherent a (Devanagari): a text's last one is dropped when the text has a vowel before it (the note has
    // its vowel already: "राम" on one note); the only vowel of its text, it is sung (verse and song: "रा-म"). And
    // between two syllables of one text, V C a C V loses it ("सुनता": sunta).
    for (size_t k = a; k <= b; ++k) {
      std::vector<Tok>& x = t[k].tok;
      if (!t[k].deva) continue;
      int vowels = 0;
      for (const Tok& y : x) vowels += y.vowel;
      if (vowels >= 2 && x.back().vowel && x.back().inherent && x.size() >= 2 && !x[x.size() - 2].vowel) { x.pop_back(); --vowels; }
      for (size_t q = x.size(); q-- > 2 && vowels >= 3;) {
        if (!(x[q].vowel && x[q].inherent)) continue;
        if (q + 2 < x.size() && !x[q + 1].vowel && x[q + 2].vowel && !x[q - 1].vowel && x[q - 2].vowel) { x.erase(x.begin() + long(q)); --vowels; }
      }
    }
    // An anusvara before a stop is the stop's own nasal (within the word); else the vowel is nasal.
    for (size_t k = a; k <= b; ++k) {
      std::vector<Tok>& x = t[k].tok;
      for (size_t q = 0; q < x.size(); ++q) {
        if (!x[q].vowel || !x[q].nasal) continue;
        const Tok* next = q + 1 < x.size() ? &x[q + 1] : k < b && !t[k + 1].tok.empty() ? &t[k + 1].tok.front() : nullptr;
        if (!next || next->vowel) continue;
        const std::string& n = next->c;
        const char* nasal = n == "k" || n == "kh" || n == "g" || n == "gh" ? "ng" : n == "c" || n == "ch" || n == "j" || n == "jh" ? "ny"
                          : n == "T" || n == "Th" || n == "D" || n == "Dh" ? "N" : n == "t" || n == "th" || n == "d" || n == "dh" ? "n"
                          : n == "p" || n == "ph" || n == "b" || n == "bh" ? "m" : nullptr;
        if (!nasal) continue;
        x[q].nasal = false;
        x.insert(x.begin() + long(q) + 1, cons(nasal));
      }
    }
    a = b + 1;
  }
}

// --- The sounds, by puhuja's IPA reader (the French reader's settings: p t k without a breath puff, a clear l; the
// tapped r of setIpaIberian).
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

struct ConsOf { const char* code; const char* ipa; char place; bool asp; };  // place: 0 its own, 'd' dental, 'r' retroflex
const ConsOf kConsOf[] = {
    {"k", "k", 0, false}, {"kh", "k", 0, true}, {"g", "g", 0, false}, {"gh", "g", 0, true}, {"ng", "\xc5\x8b", 0, false},
    {"c", "\xca\xa7", 0, false}, {"ch", "\xca\xa7", 0, true}, {"j", "\xca\xa4", 0, false}, {"jh", "\xca\xa4", 0, true}, {"ny", "\xc9\xb2", 0, false},
    {"T", "t", 'r', false}, {"Th", "t", 'r', true}, {"D", "d", 'r', false}, {"Dh", "d", 'r', true}, {"N", "n", 'r', false},
    {"t", "t", 'd', false}, {"th", "t", 'd', true}, {"d", "d", 'd', false}, {"dh", "d", 'd', true}, {"n", "n", 0, false},
    {"p", "p", 0, false}, {"ph", "p", 0, true}, {"b", "b", 0, false}, {"bh", "b", 0, true}, {"m", "m", 0, false},
    {"y", "j", 0, false}, {"r", "\xc9\xbe", 0, false}, {"l", "l", 0, false}, {"v", "\xca\x8b", 0, false},
    {"sh", "\xca\x83", 0, false}, {"Sh", "\xca\x83", 0, false}, {"s", "s", 0, false}, {"h", "h", 0, false},
    {"R", "\xc9\xbe", 'r', false}, {"Rh", "\xc9\xbe", 'r', true}, {"q", "k", 0, false}, {"x", "x", 0, false}, {"G", "g", 0, false},
    {"z", "z", 0, false}, {"f", "f", 0, false},
};

const char* vowelIpa(const std::string& c) {
  return c == "a" ? "\xc9\x99" : c == "aa" ? "a" : c == "i" ? "\xc9\xaa" : c == "ii" ? "i" : c == "u" ? "\xca\x8a" : c == "uu" ? "u"
       : c == "e" ? "e" : c == "ai" ? "\xc9\x9b" : c == "o" ? "o" : c == "au" ? "\xc9\x94" : "\xc9\x99";
}

void addCons(const Tok& t, std::vector<P>* ph, std::vector<puhuja::Synth::Shape>* art) {
  static const float kDental = float(knob("PJ_LYRICS_HI_DENTAL_X", 0.92)), kRetro = float(knob("PJ_LYRICS_HI_RETRO_X", 0.80));
  static const float kRetroMix = float(knob("PJ_LYRICS_HI_RETRO_MIX", 0.35)), kAspMs = float(knob("PJ_LYRICS_HI_ASP_MS", 55));
  for (const ConsOf& c : kConsOf) {
    if (t.c != c.code) continue;
    Sound s;
    if (!soundOf(c.ipa, &s)) return;
    if (c.place == 'd') s.shape.place = kDental;
    if (c.place == 'r') {
      s.shape.place = kRetro;
      if (kRetroMix > 0) { s.shape.shapeAs = uint8_t(1 + int(P::RR)); s.shape.shapeMix = kRetroMix; }
    }
    ph->push_back(s.ph);
    art->push_back(s.shape);
    if (c.asp && kAspMs > 0) {  // (the breath after the stop: an h, short; after a voiced stop the voice's murmured one)
      Sound h;
      if (soundOf("h", &h)) {
        h.shape.ms = kAspMs;
        ph->push_back(h.ph);
        art->push_back(h.shape);
      }
    }
    return;
  }
}

void addVowel(const Tok& t, bool second, std::vector<P>* ph, std::vector<puhuja::Synth::Shape>* art) {
  static const float kNasal = float(knob("PJ_LYRICS_HI_NASAL", 0.7));
  Sound s;
  if (!soundOf(vowelIpa(t.c), &s)) return;
  if (t.nasal) s.shape.nasal = kNasal;
  if (second) s.shape.nonSyllabic = true;
  ph->push_back(s.ph);
  art->push_back(s.shape);
}

bool longVowel(const std::string& c) { return c == "aa" || c == "ii" || c == "uu" || c == "e" || c == "ai" || c == "o" || c == "au"; }

// The words of the songs, lower case with a space either side: for the guess. deva: Devanagari. iast: IAST for
// sure: a long vowel's macron together with two different marks of its own (ṭ ḍ ṇ ṛ ṃ ṅ ḥ ś ṣ), or one of them that is
// not ṣ or ś or ṅ alone (Yoruba writes ṣ and ṅ, Polish ś). foreign: letters of another language's writing (Yoruba's
// and Vietnamese's dotted and hooked vowels, đ ơ ư, tone accents, Yoruba's gb with an accent or a dotted letter): the
// words are never Hindi then.
std::string wordsOf(const std::vector<std::string>& texts, bool* deva, bool* iast, bool* vowelsOnly, bool* foreign = nullptr) {
  std::string all = " ";
  *deva = *iast = false;
  *vowelsOnly = true;
  bool macron = false, other = false;
  int accents = 0;
  std::set<char32_t> marks;
  for (const std::string& t : texts) {
    std::string s = t;
    while (!s.empty() && (s.back() == '_' || s.back() == ' ')) s.pop_back();
    const bool on = !s.empty() && s.back() == '-';
    for (char32_t c : decode(s)) {
      c = lower(c);
      if (devanagari(c)) *deva = true;
      if (iastOnly(c) || c == kSh) marks.insert(c);
      if (c == kAa || c == kIi || c == kUu) macron = true;
      if ((c >= 0x1ea0 && c <= 0x1ef9) || c == 0x111 || c == 0x1a1 || c == 0x1b0 || c == 0x1dd || c == 0x254 || c == 0x25b || c == 0x14b) other = true;
      if (c == 0x300 || c == 0x301 || c == 0x302 || c == 0x30c || c == 0x309 || (c >= 0xe0 && c <= 0xfa && c != 0xf1 && c != 0xf7)) ++accents;
      if (c >= 'a' && c <= 'z') {
        all.push_back(char(c));
        if (c != 'a' && c != 'h') *vowelsOnly = false;
      } else if (c == kAa) {
        all += "aa";
      } else if (c > 0x7f && !devanagari(c)) {
        *vowelsOnly = false;
      }
    }
    if (!on) all.push_back(' ');
  }
  const bool strangers = other || accents >= 2;
  int own = 0;  // (marks that are IAST's more than anyone's: not ṣ, ś, ṅ)
  for (char32_t m : marks) own += m != kSs && m != kSh && m != kNg;
  *iast = !strangers && macron && (marks.size() >= 2 || own >= 1);
  if (foreign) *foreign = strangers && !*deva;
  return all;
}

int countOf(const std::string& low, std::initializer_list<const char*> ws) {
  int n = 0;
  for (const char* w : ws) {
    const std::string k = std::string(" ") + w + " ";
    for (size_t at = low.find(k); at != std::string::npos; at = low.find(k, at + 1)) ++n;
  }
  return n;
}

}  // namespace

bool hindiLetter(char32_t c) { return devanagari(c) || iastLetter(lower(c)); }
bool hindiHasLetters(const std::string& text) {
  for (char32_t c : decode(text))
    if (hindiLetter(c)) return true;
  return false;
}

bool hindiGuess(const std::vector<std::string>& texts, int otherScore) {
  bool deva, iast, vowelsOnly, foreign;
  const std::string low = wordsOf(texts, &deva, &iast, &vowelsOnly, &foreign);
  if (deva || iast) return true;
  if (foreign) return false;  // (another language's letters: lyrics_hindi.h)
  const bool raga = hindustaniPiece().on;
  if (vowelsOnly) return raga;  // (an aakaar: "aa" in a piece with a raga)
  // (words that are no other language's: the songs', the tarana's, sargam's dha)
  const int strong = countOf(low, {"ram", "hari", "piya", "sakhi", "mohe", "raghupati", "raghav", "sitaram", "krishna", "shyam", "radha", "bhaj",
                                   "prabhu", "balma", "saiyan", "kanha", "nahin", "kyun", "aali", "bhagwan", "ishwar", "tero", "patit",
                                   "sanmati", "murali", "dere", "nadir", "tanana", "yalali", "tadare", "dha", "nahi", "jiya", "nainan",
                                   "langar", "aaj", "aayo", "parat", "ghar"});
  // (words the songs share with other languages: they count beside the others, not alone)
  const int weak = countOf(low, {"sa", "re", "ga", "ma", "pa", "ni", "ke", "ki", "ka", "ko", "se", "na", "ri", "bin", "kal", "man", "main", "mein", "more",
                                 "jab", "tab", "tom", "dir", "dim", "tana", "ta", "raja", "pavan", "nam", "sab", "de", "tu", "jai", "hi", "bhi",
                                 "hai", "tum", "mora", "mori", "eri", "bina", "sita"});
  int words = 0;
  for (size_t i = 1; i < low.size(); ++i) words += low[i] == ' ' && low[i - 1] != ' ';
  // (sure: a sargam passage, its words all sargam's; a piece with a raga and a word of the songs; the songs' words
  // three times and half of all the words theirs)
  const int sargam = countOf(low, {"sa", "re", "ri", "ga", "ma", "pa", "dha", "ni"});
  const bool sure = (words >= 4 && sargam == words && countOf(low, {"sa", "ga", "pa", "dha", "ni"}) >= 2) || (raga && strong + weak >= 1) ||
                    (strong >= 3 && 2 * (strong + weak) >= words);
  if (otherScore < 0) return sure;
  return sure || (strong >= 2 && 2 * strong + weak > otherScore);
}

bool hindiDevotional(const std::vector<std::string>& texts) {
  bool deva, iast, vowelsOnly;
  const std::string low = wordsOf(texts, &deva, &iast, &vowelsOnly);
  if (countOf(low, {"ram", "rama", "raghupati", "sitaram", "hari", "krishna", "bhaj", "prabhu", "bhagwan", "ishwar", "govind", "gopal", "shiv", "hare"}) >= 2) return true;
  // (राम, हरि, भज, प्रभु, कृष्ण)
  int n = 0;
  for (const char* w : {"\xe0\xa4\xb0\xe0\xa4\xbe\xe0\xa4\xae", "\xe0\xa4\xb9\xe0\xa4\xb0\xe0\xa4\xbf", "\xe0\xa4\xad\xe0\xa4\x9c", "\xe0\xa4\xaa\xe0\xa5\x8d\xe0\xa4\xb0\xe0\xa4\xad\xe0\xa5\x81",
                        "\xe0\xa4\x95\xe0\xa5\x83\xe0\xa4\xb7\xe0\xa5\x8d\xe0\xa4\xa3"}) {
    std::string all;
    for (const std::string& t : texts) {
      std::string s = t;
      while (!s.empty() && (s.back() == '-' || s.back() == '_')) s.pop_back();
      all += s;
    }
    for (size_t at = all.find(w); at != std::string::npos; at = all.find(w, at + 1)) ++n;
  }
  return n >= 2;
}

std::vector<LyricSyl> hindiSyllables(const std::vector<std::string>& texts) {
  bool iast = false;
  std::vector<Text> tx = textsOf(texts, &iast);
  readAll(&tx, iast);
  std::vector<LyricSyl> out(texts.size());
  static const std::set<std::string> kLight = {"ke", "ki", "ka", "ko", "se", "na", "re", "ri", "hai", "men", "mein", "par", "hi", "bhi", "to"};
  bool wordStart = true;
  size_t wordFirst = 0;
  bool wordStressed = false;
  std::string word;
  for (size_t i = 0; i < tx.size(); ++i) {
    LyricSyl& l = out[i];
    l.text = texts[i];
    l.wordStart = wordStart;
    l.wordEnd = !tx[i].goesOn;
    if (wordStart) { wordFirst = i; wordStressed = false; word.clear(); }
    word += ascii(tx[i].letters);
    const std::vector<Tok>& t = tx[i].tok;
    size_t v = 0;
    while (v < t.size() && !t[v].vowel) ++v;
    for (size_t q = 0; q < v && q < t.size(); ++q) addCons(t[q], &l.onset, &l.onsetArt);
    if (v < t.size()) {
      addVowel(t[v], false, &l.nucleus, &l.nucleusArt);
      size_t q = v + 1;
      // (a second vowel beside the first, or after a glide: the two one syllable, the second its glide's end)
      if (q < t.size() && t[q].vowel) { addVowel(t[q], true, &l.nucleus, &l.nucleusArt); ++q; }
      else if (q + 1 < t.size() && (t[q].c == "y" || t[q].c == "v") && t[q + 1].vowel) { addVowel(t[q + 1], true, &l.nucleus, &l.nucleusArt); q += 2; }
      for (; q < t.size(); ++q)
        if (!t[q].vowel) addCons(t[q], &l.coda, &l.codaArt);  // (a further vowel in one note's text: not sung)
      // (the word's weight: its first long vowel, else its first syllable)
      if (!wordStressed && longVowel(t[v].c)) { l.stressed = true; wordStressed = true; }
    }
    if (l.nucleus.empty()) {  // (no vowel: the neutral one)
      l.nucleus = {P::Schwa};
      l.nucleusArt = {puhuja::Synth::Shape()};
    }
    wordStart = !tx[i].goesOn;
    if (wordStart) {
      if (!wordStressed) out[wordFirst].stressed = true;
      if (kLight.count(word)) for (size_t k = wordFirst; k <= i; ++k) out[k].light = true, out[k].stressed = false;
    }
  }
  if (knob("PJ_LYRICS_TRACE", 0) > 0) std::fprintf(stderr, "lyrics trace (Hindi%s): %s\n", iast ? ", IAST" : "", hindiReading(texts).c_str());
  return out;
}

std::string hindiReading(const std::vector<std::string>& texts) {
  bool iast = false;
  std::vector<Text> tx = textsOf(texts, &iast);
  readAll(&tx, iast);
  std::string s;
  for (size_t i = 0; i < tx.size(); ++i) {
    for (const Tok& t : tx[i].tok) {
      s += t.c;
      if (t.nasal) s += "~";
      s += " ";
    }
    if (i + 1 < tx.size()) s += tx[i].goesOn ? "- " : "| ";
  }
  while (!s.empty() && s.back() == ' ') s.pop_back();
  return s;
}

void hindiSetup(puhuja::Synth& synth) {
  if (const puhuja::Language* L = puhuja::findLanguage("fr")) puhuja::languageSetup(*L, synth);  // (p t k without a breath puff, a clear l)
  synth.setIpaReadings({});  // (not the close e, o, ø of French)
  synth.setIpaIberian(true);
}

}  // namespace pajupilli
