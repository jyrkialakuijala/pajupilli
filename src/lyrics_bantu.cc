// isiZulu, isiXhosa, Sesotho and Kiswahili words for the singer: see lyrics_bantu.h.
#include "lyrics_bantu.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "knob.h"
#include "puhuja/langreader.h"

namespace pajupilli {
namespace {

using P = puhuja::Ph;
using Sound = puhuja::Synth::Sound;
using Shape = puhuja::Synth::Shape;

// --- The sounds' names (IPA, UTF-8).
#define B_EH "\xc9\x9b"          // ɛ
#define B_AO "\xc9\x94"          // ɔ
#define B_E_NC "e\xcc\x9d"       // e̝ (Sesotho's near-close front vowel)
#define B_O_NC "o\xcc\x9d"       // o̝
#define B_NG "\xc5\x8b"          // ŋ
#define B_NY "\xc9\xb2"          // ɲ
#define B_SH "\xca\x83"          // ʃ
#define B_ZH "\xca\x92"          // ʒ
#define B_TSH "t\xcd\xa1\xca\x83"  // t͡ʃ
#define B_DZH "d\xcd\xa1\xca\x92"  // d͡ʒ
#define B_TS "\xca\xa6"          // ʦ
#define B_DZ "\xca\xa3"          // ʣ
#define B_TH "\xce\xb8"          // θ
#define B_DH "\xc3\xb0"          // ð
#define B_GH "\xc9\xa3"          // ɣ
#define B_TAP "\xc9\xbe"         // ɾ
#define B_LL "\xc9\xac"          // ɬ
#define B_LZ "\xc9\xae"          // ɮ
#define B_LLS "\xc9\xac\xcc\x86"  // ɬ̆ (short: a lateral click's stand-in's release)
#define B_LZS "\xc9\xae\xcc\x86"  // ɮ̆
#define B_ASP "\xca\xb0"         // ʰ
#define B_C "c"                  // the palatal stop (Xhosa ty)
#define B_J "\xc9\x9f"           // ɟ (Xhosa dy)
#define B_CD "t[\xc7\x80]"       // a dental click's stand-in
#define B_CA "t[\xc7\x83]"       // an alveolar click's
#define B_CL "t[\xc7\x81]"       // a lateral click's
#define B_GD "d[\xc7\x80]"       // the voiced ones'
#define B_GA "d[\xc7\x83]"
#define B_GL "d[\xc7\x81]"

struct Seg {
  std::string ipa;
  int at = 0;          // the letter it came from (the written syllable by it)
  bool vowel = false;
  bool nasal = false;  // m n ŋ ɲ: can be a note's own sound
  char letter = 0;     // a vowel's letter
};

struct Rule { const char* letters; const char* sounds; };

// Zulu and Xhosa (the longest first). The clicks' stand-ins: see lyrics_bantu.h.
const Rule kNguni[] = {
    {"ntsh", "n " B_TSH}, {"ngc", "n " B_GD}, {"ngq", "n " B_GA}, {"ngx", "n " B_GL " " B_LZS}, {"nkc", "n " B_CD}, {"nkq", "n " B_CA},
    {"nkx", "n " B_CL " " B_LLS}, {"ndl", "n " B_LZ}, {"nhl", "n t " B_LL}, {"nty", B_NY " " B_C}, {"ndy", B_NY " " B_J},
    {"tyh", B_C " " B_ASP}, {"tsh", B_TSH}, {"nc", "n " B_CD}, {"nq", "n " B_CA}, {"nx", "n " B_CL " " B_LLS},
    {"gc", B_GD}, {"gq", B_GA}, {"gx", B_GL " " B_LZS}, {"ch", B_CD " " B_ASP}, {"qh", B_CA " " B_ASP}, {"xh", B_CL " " B_LLS " " B_ASP},
    {"hl", B_LL}, {"dl", B_LZ}, {"tl", "t " B_LL}, {"kl", "k " B_LL}, {"ng", B_NG " g"}, {"nk", B_NG " k"}, {"ny", B_NY}, {"nj", B_NY " " B_DZH},
    {"ph", "p " B_ASP}, {"th", "t " B_ASP}, {"kh", "k " B_ASP}, {"bh", "b"}, {"hh", "h"}, {"sh", B_SH}, {"ts", B_TS}, {"dz", B_DZ},
    {"ty", B_C}, {"dy", B_J}, {"kr", "k x"}, {"rh", "x"}, {"gr", B_GH},
    {"c", B_CD}, {"q", B_CA}, {"x", B_CL " " B_LLS}, {"j", B_DZH}, {"y", "j"}, {"r", B_TAP},
    {"p", "p"}, {"t", "t"}, {"k", "k"}, {"b", "b"}, {"d", "d"}, {"g", "g"}, {"f", "f"}, {"v", "v"}, {"s", "s"}, {"z", "z"}, {"h", "h"},
    {"m", "m"}, {"n", "n"}, {"l", "l"}, {"w", "w"}};

// Sesotho (South Africa's spelling and Lesotho's: ch, li, lu, oa, ea).
const Rule kSotho[] = {
    {"tlh", "t " B_LL " " B_ASP}, {"tsh", B_TS " " B_ASP}, {"t\xc5\xa1h", B_TS " " B_ASP}, {"tjh", B_TSH " " B_ASP}, {"tl", "t " B_LL}, {"hl", B_LL}, {"ts", B_TS}, {"t\xc5\xa1", B_TS " " B_ASP}, {"tj", B_TSH},
    {"ch", B_TSH " " B_ASP}, {"kg", "k x"}, {"kh", "k " B_ASP}, {"ph", "p " B_ASP}, {"th", "t " B_ASP}, {"sh", B_SH}, {"\xc5\xa1", B_SH},
    {"ny", B_NY}, {"nq", B_NG " " B_CA}, {"ng", B_NG}, {"qh", B_CA " " B_ASP}, {"q", B_CA}, {"pj", "p " B_SH}, {"bj", "b " B_ZH},
    {"fj", "f " B_SH}, {"nj", "n " B_DZH}, {"j", B_ZH}, {"g", "x"}, {"r", "r"}, {"y", "j"},
    {"p", "p"}, {"t", "t"}, {"k", "k"}, {"b", "b"}, {"d", "d"}, {"f", "f"}, {"v", "v"}, {"s", "s"}, {"z", "z"}, {"h", "h"},
    {"m", "m"}, {"n", "n"}, {"l", "l"}, {"w", "w"}};

// Kiswahili.
const Rule kSwahili[] = {
    {"ng'", B_NG}, {"ng", B_NG " g"}, {"ny", B_NY}, {"nj", B_NY " " B_DZH}, {"ch", B_TSH}, {"sh", B_SH}, {"th", B_TH}, {"dh", B_DH},
    {"gh", B_GH}, {"kh", "x"}, {"nk", B_NG " k"}, {"j", B_DZH}, {"y", "j"}, {"r", B_TAP},
    {"p", "p"}, {"t", "t"}, {"k", "k"}, {"b", "b"}, {"d", "d"}, {"g", "g"}, {"f", "f"}, {"v", "v"}, {"s", "s"}, {"z", "z"}, {"h", "h"},
    {"m", "m"}, {"n", "n"}, {"l", "l"}, {"w", "w"}};

bool isVowelLetter(char c) { return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u'; }

bool isNasalName(const std::string& s) { return s == "m" || s == "n" || s == B_NG || s == B_NY; }

// Sesotho's e and o of common words, in order (the letters do not tell the three heights apart).
const std::map<std::string, std::vector<const char*>>& sothoWords() {
  static const std::map<std::string, std::vector<const char*>> k = {
      {"morena", {B_O_NC, B_EH}},      {"boloka", {B_O_NC, B_AO}},     {"sechaba", {B_E_NC}},          {"setjhaba", {B_E_NC}},
      {"heso", {B_EH, B_O_NC}},        {"modimo", {B_O_NC, B_O_NC}},   {"lefatshe", {B_E_NC, B_E_NC}}, {"batho", {B_O_NC}},
      {"khotso", {B_AO, B_AO}},        {"lerato", {B_E_NC, B_AO}},     {"thapelo", {B_EH, B_AO}},      {"rona", {B_AO}},
      {"moya", {B_AO}},                {"leboha", {B_E_NC, B_AO}},     {"lumela", {B_EH}},             {"dumela", {B_EH}},
      {"ntate", {B_E_NC}},             {"mme", {B_EH}},                {"tsohle", {B_AO, B_EH}},       {"bohle", {B_AO, B_EH}},
      {"jeso", {B_E_NC, B_O_NC}},      {"jesu", {B_E_NC}},             {"ho", {B_O_NC}},               {"ke", {B_E_NC}},
      {"le", {B_E_NC}},                {"re", {B_E_NC}},               {"se", {B_E_NC}},               {"o", {B_O_NC}},
      {"e", {B_E_NC}},                 {"ea", {B_E_NC}},               {"oa", {B_O_NC}},               {"hae", {B_EH}},
      {"boloke", {B_O_NC, B_AO, B_EH}}, {"u", {}},                     {"felise", {B_EH, B_E_NC}},     {"lintoa", {B_O_NC}},
      {"dintwa", {}},                  {"matshwenyeho", {B_EH, B_EH, B_AO}}, {"matsoenyeho", {B_O_NC, B_EH, B_EH, B_AO}},
      {"oho", {B_AO, B_AO}},           {"bolokoe", {B_O_NC, B_AO, B_O_NC, B_EH}}};
  return k;
}

// A word's sounds (w: lower-case letters, and the apostrophe of Swahili's ng').
std::vector<Seg> readWord(const std::string& w, LyricLang lang) {
  const bool sotho = lang == LyricLang::kSotho, swahili = lang == LyricLang::kSwahili, xhosa = lang == LyricLang::kXhosa;
  const Rule* rules = sotho ? kSotho : swahili ? kSwahili : kNguni;
  const size_t nRules = sotho ? std::size(kSotho) : swahili ? std::size(kSwahili) : std::size(kNguni);
  std::vector<Seg> out;
  for (size_t i = 0; i < w.size();) {
    const char c = w[i];
    if (isVowelLetter(c)) {
      Seg s;
      s.vowel = true, s.letter = c, s.at = int(i);
      s.ipa = c == 'e' ? B_EH : c == 'o' ? B_AO : std::string(1, c);
      out.push_back(s);
      ++i;
      continue;
    }
    // (Lesotho's spelling: li, lu are di, du)
    if (sotho && c == 'l' && i + 1 < w.size() && (w[i + 1] == 'i' || w[i + 1] == 'u')) {
      Seg s;
      s.ipa = "d", s.at = int(i);
      out.push_back(s);
      ++i;
      continue;
    }
    const Rule* hit = nullptr;
    size_t len = 0;
    for (size_t r = 0; r < nRules; ++r) {
      const size_t l = std::strlen(rules[r].letters);
      if (l > len && w.compare(i, l, rules[r].letters) == 0) hit = &rules[r], len = l;
    }
    if (!hit) { ++i; continue; }  // (an apostrophe, a letter the language does not have)
    std::istringstream in(hit->sounds);
    std::string name;
    int k = 0;
    while (in >> name) {
      Seg s;
      s.ipa = name;
      s.nasal = isNasalName(name);
      s.at = int(i + std::min<size_t>(size_t(k), len - 1));
      // (Xhosa's tsh has a breath, Zulu's has none)
      out.push_back(s);
      ++k;
    }
    if (xhosa && std::strcmp(hit->letters, "tsh") == 0) {
      Seg s;
      s.ipa = B_ASP, s.at = int(i + len - 1);
      out.push_back(s);
    }
    i += len;
  }
  // The vowels' heights.
  std::vector<size_t> v;
  for (size_t k = 0; k < out.size(); ++k)
    if (out[k].vowel) v.push_back(k);
  if (swahili) return out;
  for (size_t q = 0; q < v.size(); ++q) {
    Seg& s = out[v[q]];
    if (s.letter != 'e' && s.letter != 'o') continue;
    const char next = q + 1 < v.size() ? out[v[q + 1]].letter : 0;
    if (next == 'i' || next == 'u') s.ipa = s.letter == 'e' ? "e" : "o";  // (raised before a close vowel)
  }
  if (sotho) {
    std::string bare;
    for (char c : w)
      if (c != '\'') bare.push_back(c);
    auto it = sothoWords().find(bare);
    if (it != sothoWords().end()) {
      size_t q = 0;
      for (size_t k : v)
        if ((out[k].letter == 'e' || out[k].letter == 'o') && q < it->second.size()) out[k].ipa = it->second[q++];
    } else if (v.size() >= 2) {  // (the class prefixes: mo- bo- lo- ho-, se- le- ke- re- me-)
      Seg& s = out[v[0]];
      const bool oneCons = v[0] == 1 && !out[0].vowel;
      if (oneCons && s.letter == 'o' && std::strchr("mblh", w[0])) s.ipa = B_O_NC;
      if (oneCons && s.letter == 'e' && std::strchr("slkrm", w[0])) s.ipa = B_E_NC;
    }
  }
  return out;
}

// --- A syllable.
struct Syl {
  std::vector<Seg> onset, lead, nuc, coda;
  bool stressed = false, wordStart = true, wordEnd = true, light = false;
};

// A written syllable's sounds into its parts: the consonants before its vowel, the vowel (a nasal alone: the
// nasal), what follows.
Syl assemble(const std::vector<Seg>& segs, bool sotho) {
  Syl y;
  size_t v = 0;
  while (v < segs.size() && !segs[v].vowel) ++v;
  if (v == segs.size()) {  // (no vowel: a nasal is the note's sound, the consonants after it close it)
    size_t nz = 0;
    while (nz < segs.size() && !segs[nz].nasal) ++nz;
    if (nz == segs.size()) { y.onset = segs; return y; }
    y.onset.assign(segs.begin(), segs.begin() + long(nz));
    y.nuc.push_back(segs[nz]);
    y.coda.assign(segs.begin() + long(nz) + 1, segs.end());
    return y;
  }
  y.onset.assign(segs.begin(), segs.begin() + long(v));
  size_t e = v;
  while (e < segs.size() && segs[e].vowel) ++e;
  // (two vowels on one note: Sesotho's oa, oe, ea, eo a glide and the vowel; else the first one short before the second)
  for (size_t k = v; k + 1 < e; ++k) {
    const char c = segs[k].letter;
    if (sotho && (c == 'o' || c == 'u' || c == 'e' || c == 'i')) {
      Seg g;
      g.ipa = c == 'o' || c == 'u' ? "w" : "j", g.at = segs[k].at;
      y.onset.push_back(g);
    } else {
      y.lead.push_back(segs[k]);
    }
  }
  y.nuc.push_back(segs[e - 1]);
  y.coda.assign(segs.begin() + long(e), segs.end());
  return y;
}

// --- The sounds.
struct Reading {
  std::unique_ptr<puhuja::Synth> synth;
  std::map<std::string, std::vector<Sound>> known;
};

bool ipaSound(const std::string& ipa, Sound* out) {
  thread_local Reading r;
  auto it = r.known.find(ipa);
  if (it == r.known.end()) {
    if (!r.synth) {
      r.synth = std::make_unique<puhuja::Synth>(48000.0f);
      if (const puhuja::Language* L = puhuja::findLanguage("fr")) puhuja::languageSetup(*L, *r.synth);
      r.synth->setIpaReadings({});  // (not the close e, o, ø of French)
      r.synth->setIpaIberian(true);  // (ɾ)
    }
    it = r.known.emplace(ipa, r.synth->ipaSounds(ipa)).first;
  }
  if (it->second.empty()) return false;
  *out = it->second.front();
  return true;
}

// One sound by its name. The ones the IPA reader does not have are made here from a phoneme of the voice and its
// articulation (place: the share of the tract's length from the glottis; the ridge at 0.85-0.9, ʃ at 0.76).
bool soundOf(const std::string& name, Sound* s) {
  // (a breath after a stop: h for PJ_LYRICS_ASPIRATE_MS, 45)
  static const float kAspMs = float(knob("PJ_LYRICS_ASPIRATE_MS", 45)), kAspLevel = float(knob("PJ_LYRICS_ASPIRATE_LEVEL", 0.8));
  // (ɬ ɮ: the hiss of sh made at the ridge, PJ_LYRICS_LATERAL_X 0.86, under l's tongue, weaker than a sibilant)
  static const float kLatX = float(knob("PJ_LYRICS_LATERAL_X", 0.86)), kLatLevel = float(knob("PJ_LYRICS_LATERAL_LEVEL", 0.65));
  static const float kLatShortMs = float(knob("PJ_LYRICS_LATERAL_SHORT_MS", 35));
  // (a click's stand-in: the stop's closure PJ_LYRICS_CLICK_MS, 40, its burst PJ_LYRICS_CLICK_LEVEL, 1.35, of a plain
  // stop's; the dental one at the teeth, 0.9, the alveolar one drawn back to 0.78, the lateral one at the ridge)
  static const float kClickMs = float(knob("PJ_LYRICS_CLICK_MS", 40)), kClickLevel = float(knob("PJ_LYRICS_CLICK_LEVEL", 1.35));
  static const float kDentalX = float(knob("PJ_LYRICS_CLICK_DENTAL_X", 0.90)), kBackX = float(knob("PJ_LYRICS_CLICK_BACK_X", 0.78));
  static const float kPalatalX = float(knob("PJ_LYRICS_PALATAL_STOP_X", 0.72));
  auto shapeAs = [](P p) { return static_cast<unsigned char>(1 + static_cast<int>(p)); };
  if (name == B_ASP) {
    if (!ipaSound("h", s)) return false;
    s->shape.ms = kAspMs, s->shape.level = kAspLevel;
    return true;
  }
  if (name == B_LL || name == B_LLS || name == B_LZ || name == B_LZS) {
    const bool voiced = name == B_LZ || name == B_LZS;
    if (!ipaSound(voiced ? B_ZH : B_SH, s)) return false;
    s->shape.place = kLatX, s->shape.shapeAs = shapeAs(P::L), s->shape.shapeMix = 1, s->shape.level = kLatLevel;
    if (name == B_LLS || name == B_LZS) s->shape.ms = kLatShortMs;
    return true;
  }
  if (name == B_C || name == B_J) {
    if (!ipaSound(name == B_C ? "t" : "d", s)) return false;
    s->shape.place = kPalatalX, s->shape.shapeAs = shapeAs(P::J), s->shape.shapeMix = 1;
    return true;
  }
  const bool click = name == B_CD || name == B_CA || name == B_CL, gclick = name == B_GD || name == B_GA || name == B_GL;
  if (click || gclick) {
    if (!ipaSound(click ? "t" : "d", s)) return false;
    s->shape.ms = kClickMs, s->shape.level = kClickLevel;
    s->shape.place = name == B_CD || name == B_GD ? kDentalX : name == B_CA || name == B_GA ? kBackX : -1.0f;
    return true;
  }
  return ipaSound(name, s);
}

void sounds(const std::vector<Seg>& from, std::vector<P>* ph, std::vector<Shape>* art) {
  for (const Seg& g : from) {
    Sound s;
    if (!soundOf(g.ipa, &s)) continue;
    ph->push_back(s.ph);
    art->push_back(s.shape);
  }
}

LyricSyl lyricOf(const Syl& y) {
  LyricSyl l;
  sounds(y.onset, &l.onset, &l.onsetArt);
  sounds(y.lead, &l.lead, &l.leadArt);
  if (!y.nuc.empty() && y.nuc[0].nasal) {
    // A nasal with a note of its own: a hum on the note's pitch. The voice's vowels are the sounds that hold a pitch
    // and a level, and none of them is made with the mouth shut, so (PJ_LYRICS_SYLLABIC_NASAL 3, the default) the
    // nasal begins the note and the note is held on the closest, darkest vowel with the velum open (a nasal u in the
    // nasal's own mouth shape as far as the vowel's line takes it): the nearest to a hum the voice makes. 1: the
    // neutral vowel so, without the nasal before it; 2: the nasal consonant itself, held (it does not take the
    // note's pitch or level: measured 22 dB under the vowels and 90 cents off); 0: the nasal before a plain
    // neutral vowel. A true hummed nasal is open.
    static const int kMode = int(knob("PJ_LYRICS_SYLLABIC_NASAL", 3));
    Sound s;
    if (soundOf(y.nuc[0].ipa, &s)) {
      if (kMode == 2) {
        l.nucleus = {s.ph};
        l.nucleusArt = {s.shape};
      } else if (kMode == 1 || kMode == 3) {
        Shape v;
        v.nasal = 1;
        v.shapeAs = static_cast<unsigned char>(1 + static_cast<int>(s.ph));
        v.shapeMix = float(knob("PJ_LYRICS_SYLLABIC_NASAL_MIX", kMode == 3 ? 0.5 : 1.0));
        l.nucleus = {kMode == 3 ? P::U : P::Schwa};
        l.nucleusArt = {v};
        if (kMode == 3) {
          l.onset.push_back(s.ph);
          l.onsetArt.push_back(s.shape);
        }
      } else {
        l.onset.push_back(s.ph);
        l.onsetArt.push_back(s.shape);
      }
    }
  } else {
    sounds(y.nuc, &l.nucleus, &l.nucleusArt);
  }
  sounds(y.coda, &l.coda, &l.codaArt);
  if (l.nucleus.empty()) {
    l.nucleus = {P::Schwa};
    l.nucleusArt = {Shape()};
  }
  l.wordStart = y.wordStart, l.wordEnd = y.wordEnd;
  l.stressed = y.stressed && !y.light;
  l.light = y.light;
  return l;
}

std::string ipaOf(const Syl& y) {
  std::string t = y.stressed ? "\xcb\x88" : "";
  for (const Seg& s : y.onset) t += s.ipa;
  for (const Seg& s : y.lead) t += s.ipa + "\xcc\xaf";
  for (const Seg& s : y.nuc) t += s.ipa + (s.nasal ? "\xcc\xa9" : "");
  for (const Seg& s : y.coda) t += s.ipa;
  return t;
}

// --- Words.
const std::set<std::string>& lightWords(LyricLang lang) {
  static const std::set<std::string> nguni = {"na", "no", "ne", "ku", "nga", "ngo", "ka", "ke", "ba", "be", "si", "ni", "u", "e", "o", "ye", "ya", "wa", "la", "za", "lo"};
  static const std::set<std::string> sotho = {"ke", "le", "ho", "ka", "sa", "se", "re", "ha", "ba", "o", "e", "a", "ea", "oa", "la", "tsa", "u", "me"};
  static const std::set<std::string> swahili = {"na", "ya", "wa", "kwa", "ni", "la", "za", "cha", "vya", "si", "tu", "ku", "pa", "ka"};
  return lang == LyricLang::kSotho ? sotho : lang == LyricLang::kSwahili ? swahili : nguni;
}

// A word's syllables from its written ones (each the letters of one note).
// elided: the word's last vowel is left out (an apostrophe ends it): the weight on its last vowel.
std::vector<Syl> wordSyllables(const std::vector<std::string>& written, LyricLang lang, bool elided = false) {
  const bool sotho = lang == LyricLang::kSotho;
  std::string w;
  std::vector<int> sylOf;
  for (size_t k = 0; k < written.size(); ++k) {
    w += written[k];
    sylOf.insert(sylOf.end(), written[k].size(), int(k));
  }
  const std::vector<Seg> segs = readWord(w, lang);
  std::vector<std::vector<Seg>> mine(written.size());
  for (const Seg& s : segs) mine[size_t(sylOf[size_t(s.at)])].push_back(s);
  // (the open syllable: what a hyphenation left after a syllable's vowel begins the next one; consonants with no
  // vowel and no nasal to hum go on to the next one too)
  for (size_t k = 0; k + 1 < mine.size(); ++k) {
    std::vector<Seg>& a = mine[k];
    size_t keep = a.size();
    while (keep > 0 && !a[keep - 1].vowel) --keep;
    if (keep == 0) {  // (no vowel: a nasal stays as the note's sound, with what stands before it)
      size_t nz = 0;
      while (nz < a.size() && !a[nz].nasal) ++nz;
      keep = nz < a.size() ? nz + 1 : 0;
    }
    mine[k + 1].insert(mine[k + 1].begin(), a.begin() + long(keep), a.end());
    a.resize(keep);
  }
  std::vector<Syl> syls(written.size());
  for (size_t k = 0; k < written.size(); ++k) {
    syls[k] = assemble(mine[k], sotho);
    syls[k].wordStart = k == 0;
    syls[k].wordEnd = k + 1 == written.size();
  }
  const bool light = written.size() == 1 && lightWords(lang).count(w) > 0;
  if (elided) {
    for (size_t k = syls.size(); k-- > 0;)
      if (!syls[k].nuc.empty() && !syls[k].nuc[0].nasal) { syls[k].stressed = true; break; }
  } else if (written.size() >= 2) syls[written.size() - 2].stressed = true;  // (the last syllable but one)
  else if (!light) syls[0].stressed = true;
  for (Syl& y : syls) y.light = light;
  return syls;
}

// A word's own division (no score's): each vowel a syllable; an m before a consonant other than b p f v at a word's
// start, or after its first vowel (umntwana), a syllable of its own.
std::vector<std::string> ownDivision(const std::string& w) {
  std::vector<std::string> out;
  std::string cur;
  for (size_t i = 0; i < w.size(); ++i) {
    cur.push_back(w[i]);
    const bool mAlone = w[i] == 'm' && cur == "m" && i + 1 < w.size() && !isVowelLetter(w[i + 1]) && !std::strchr("bpfvw'", w[i + 1]) && i <= 1;
    if (isVowelLetter(w[i]) || mAlone) { out.push_back(cur); cur.clear(); }
  }
  if (!cur.empty()) {
    if (out.empty()) out.push_back(cur);
    else out.back() += cur;
  }
  return out;
}

std::string lowerLetters(const std::string& s, bool keepApostrophe) {
  std::string l;
  for (size_t i = 0; i < s.size(); ++i) {
    const unsigned char c = static_cast<unsigned char>(s[i]);
    if (c == 0xc5 && i + 1 < s.size() && (static_cast<unsigned char>(s[i + 1]) == 0xa0 || static_cast<unsigned char>(s[i + 1]) == 0xa1)) {
      l += "\xc5\xa1";  // (š)
      ++i;
    } else if (c == 0xc3 && i + 1 < s.size()) {  // (ê ô ó è ...: the bare vowel)
      const unsigned char d = static_cast<unsigned char>(s[i + 1]) | 0x20;
      l.push_back(d >= 0xa0 && d <= 0xa5 ? 'a' : d >= 0xa8 && d <= 0xab ? 'e' : d >= 0xac && d <= 0xaf ? 'i' : d >= 0xb2 && d <= 0xb6 ? 'o' : d >= 0xb9 && d <= 0xbc ? 'u' : '?');
      if (l.back() == '?') l.pop_back();
      ++i;
    } else if (c < 0x80 && std::isalpha(c)) {
      l.push_back(char(std::tolower(c)));
    } else if (keepApostrophe && (c == '\'' || (c == 0xe2 && i + 2 < s.size() && static_cast<unsigned char>(s[i + 1]) == 0x80 && static_cast<unsigned char>(s[i + 2]) == 0x99))) {
      // (Swahili's ng': the apostrophe kept after ng)
      if (l.size() >= 2 && l.compare(l.size() - 2, 2, "ng") == 0) l.push_back('\'');
      if (c == 0xe2) i += 2;
    }
  }
  return l;
}

// --- The guess.
struct Marks { int zu = 0, xh = 0, st = 0, sw = 0, strong = 0; };

Marks marksOf(const std::string& low) {
  // (words of the languages alone, 3 each; `shared`: Zulu's and Xhosa's both)
  static const std::set<std::string> nguni = {
      "nkosi", "sikelel", "sikelela", "iafrika", "thina", "lusapho", "lwayo", "uphondo", "maluphakanyisw", "maluphakanyiswe", "imithandazo", "yethu",
      "shosholoza", "kulezo", "ntaba", "stimela", "sitimela", "siphume", "uyabaleka", "siyahamba", "siyahamb", "ekukhanyeni", "kwenkos",
      "kwenkosi", "kwenkhos", "bayete", "ukuthi", "umoya", "woza", "oyingcwele", "uyingcwele", "thula", "thul", "sizwe", "abantu", "umntwana",
      "amandla", "ngawethu", "inkosi", "wethu", "somandla", "hamba", "hlala", "phezulu", "phansi", "sithi", "bonke", "konke", "zonke", "masithi",
      "mbube", "uyimbube", "ingonyama", "senzeni", "senzenina", "ngiyabonga", "sawubona", "ngonyama", "nants",       "sibabona", "singabahambayo", "sithi", "bawo", "sihamba", "mayibuye", "lakho", "malibongwe", "umzi", "wakho",
      "ubuhle", "bakho", "bongani", "thandaza", "sabela", "uyabizwa", "ipharadisi", "ikhaya", "labafile", "ukuthula", "kulomhlaba",
      "wezono", "igazi", "likajesu", "linyenyez", "uthando", "ndikhokhele", "bawo", "ezulwini", "emhlabeni", "wakrazulwa", "ngenxa"};
  static const std::set<std::string> zulu = {"yizwa", "ngi", "futhi", "ngiyakuthanda", "ngiyabonga", "sawubona", "khuluma", "ngoba", "umuntu", "nkulunkulu"};
  static const std::set<std::string> xhosa = {"thixo", "ndi", "ukuba", "kwaye", "enkosi", "lwayo", "yiva", "yihla", "ndiyakuthanda", "uqamata", "qamata",
                                              "ndikhokhele", "bawo", "lwam", "sikelel", "maluphakanyisw", "uphondo", "lusapho", "iafrika"};
  static const std::set<std::string> sotho = {"morena", "boloka", "sechaba", "setjhaba", "heso", "lefatshe", "lefat\xc5\xa1" "e", "modimo", "kea", "leboha", "lumela",
                                              "dumela", "batho", "ntate", "khotso", "lintoa", "dintwa", "matshwenyeho", "matsoenyeho", "tsohle",
                                              "bohle", "lerato", "thapelo", "rapela", "utloa", "utlwa", "tshepo", "halalela", "felise", "boloke", "bolokoe",
                                              "basotho", "lesotho", "fatshe", "bontata", "mafatshe", "tswalwang", "hlaho", "thabeng"};
  static const std::set<std::string> sothoWeak = {"ke", "le", "ho", "sa", "re", "ha", "tsa", "ka", "ea", "oa", "hae", "la", "se", "mme", "rona", "jesu", "jeso", "pula", "nala", "oho", "leo"};
  static const std::set<std::string> swahili = {
      "mungu", "ibariki", "wabariki", "viongozi", "hekima", "umoja", "amani", "ngao", "zetu", "watu", "malaika", "nakupenda",
      "ningekuoa", "wewe", "bwana", "asante", "habari", "nzuri", "hakuna", "matata",
      "rafiki", "mtoto", "watoto", "upendo", "mtakatifu", "nyimbo", "haleluya", "ndugu", "pamoja", "daima",
      "milele", "twende", "kidege", "hukuwaza", "nashindwa", "mahari", "kijana", "zasumbua", "yangu", "wangu", "langu", "wetu", "nchi",
      "dumisha", "uhuru", "tubariki", "watoto", "mwenyezi", "nguvu", "iwe", "mlinzi", "natukae", "undugu",       "tupate", "ustawi", "yetu", "uliye", "mbinguni", "litukuzwe", "ufalme", "kwetu", "mwokozi",       "tuimbe", "tumshukuru", "tunakushukuru", "mwezi", "nyota", "nakutuma", "salamu", "kwake", "msalimie", "wangu"};
  static const std::set<std::string> swahiliWeak = {"na", "ya", "wa", "kwa", "ni", "la", "za", "cha", "vya", "si", "tu", "sina", "sana", "mimi", "sisi", "yeye", "yesu", "moyo", "roho", "sifa", "siku", "afrika", "baba", "mama", "wako", "lako", "jina", "dunia", "raha", "jua", "kazi", "haki"};
  Marks m;
  std::istringstream in(low);
  std::string w;
  while (in >> w) {
    const bool ngApos = w.find("ng'") != std::string::npos;
    w = lowerLetters(w, false);
    if (w.empty()) continue;
    int nguniHit = 0;
    if (nguni.count(w)) nguniHit = 3;
    if (zulu.count(w)) m.zu += 2, nguniHit = std::max(nguniHit, 3);
    if (xhosa.count(w)) m.xh += 2, nguniHit = std::max(nguniHit, 3);
    // (the Nguni look of a word: its prefixes and the letters of its clicks, breaths and laterals)
    if (!nguniHit && w.size() >= 5) {
      for (const char* pre : {"ngi", "uku", "aba", "ama", "izi", "isi", "umu", "kwa", "nga", "siya", "baya", "uya", "ngiya", "eku", "ezi", "imi"})
        if (w.compare(0, std::strlen(pre), pre) == 0) nguniHit = 1;
      for (const char* in2 : {"hl", "dl", "tsh", "ngc", "ngq", "gq", "gc", "qh", "xh", "bh", "nhl", "ndl", "mnt", "kw", "khw", "ngw"})
        if (w.find(in2) != std::string::npos) nguniHit = std::max(nguniHit, 1);
    }
    static const std::set<std::string> nguniWeak = {"mina", "wena", "baba", "mama", "moya", "uma", "yam", "wam", "nam", "zulu", "thuma", "bonga", "yebo", "ewe", "igama", "hosana"};
    if (!nguniHit && nguniWeak.count(w)) m.zu += 1, m.xh += 1;
    if (nguniHit) m.zu += nguniHit, m.xh += nguniHit, m.strong += nguniHit >= 3;
    if (sotho.count(w)) m.st += 3, ++m.strong;
    else if (sothoWeak.count(w)) m.st += 1;
    if (swahili.count(w)) m.sw += 3, ++m.strong;
    else if (swahiliWeak.count(w)) m.sw += 1;
    else if (ngApos) m.sw += 3;
    else if (w.size() >= 6 && w.compare(w.size() - 3, 3, "eni") == 0) m.sw += 1;
  }
  return m;
}

LyricLang bestOf(const Marks& m, int* score) {
  LyricLang l = LyricLang::kZulu;
  int best = m.zu;
  if (m.xh > best) best = m.xh, l = LyricLang::kXhosa;
  if (m.st > best) best = m.st, l = LyricLang::kSotho;
  if (m.sw > best) best = m.sw, l = LyricLang::kSwahili;
  *score = best;
  return l;
}

}  // namespace

bool lyricBantu(LyricLang l) {
  return l == LyricLang::kZulu || l == LyricLang::kXhosa || l == LyricLang::kSotho || l == LyricLang::kSwahili;
}

bool lyricBantuByCode(const std::string& code, LyricLang* lang) {
  std::string c;
  for (char ch : code) c.push_back(char(std::tolower(static_cast<unsigned char>(ch))));
  if (c == "zu" || c == "zul" || c == "nr" || c == "ss") { *lang = LyricLang::kZulu; return true; }
  if (c == "xh" || c == "xho") { *lang = LyricLang::kXhosa; return true; }
  if (c == "st" || c == "sot" || c == "tn" || c == "nso") { *lang = LyricLang::kSotho; return true; }
  if (c == "sw" || c == "swa") { *lang = LyricLang::kSwahili; return true; }
  return false;
}

LyricLang bantuGuess(const std::string& low, LyricLang other, int otherScore) {
  const Marks m = marksOf(low);
  int mine = 0;
  const LyricLang l = bestOf(m, &mine);
  // The other languages' marks count one each; here a word of the language alone counts three, a shared small
  // word one. The words are one of these with two such words at least and more weight than the best other
  // language's count (twice it when Spanish or Portuguese was chosen: their count is not known here); with no mark
  // of any other language, one such word and a small word or a look of the language beside it.
  const bool iberian = other == LyricLang::kSpanish || other == LyricLang::kSpanishSpain || other == LyricLang::kPortuguese || other == LyricLang::kPortuguesePortugal;
  const bool sure = m.strong >= 2 && mine > (iberian ? 2 * otherScore + 6 : otherScore);
  const bool alone = otherScore == 0 && !iberian && m.strong >= 1 && mine >= 4;
  return sure || alone ? l : other;
}

void bantuSetup(LyricLang, puhuja::Synth& synth) {
  if (const puhuja::Language* L = puhuja::findLanguage("fr")) puhuja::languageSetup(*L, synth);  // (p t k without a breath puff, a clear l)
  synth.setIpaReadings({});  // (not the close e, o, ø of French)
  synth.setIpaIberian(true);
}

std::string bantuIpa(const std::string& word, LyricLang lang) {
  std::vector<std::string> written;
  std::string cur;
  bool hyph = false;
  for (char c : word) {
    if (c == '-') { written.push_back(lowerLetters(cur, lang == LyricLang::kSwahili)); cur.clear(); hyph = true; }
    else cur.push_back(c);
  }
  written.push_back(lowerLetters(cur, lang == LyricLang::kSwahili));
  if (!hyph) written = ownDivision(written[0]);
  std::string t;
  const bool elided = !word.empty() && word.back() == '\'' && !(lang == LyricLang::kSwahili && word.size() >= 3 && word.compare(word.size() - 3, 3, "ng'") == 0);
  const std::vector<Syl> syls = wordSyllables(written, lang, elided);
  for (size_t k = 0; k < syls.size(); ++k) t += (k ? "." : "") + ipaOf(syls[k]);
  return t;
}

std::vector<LyricSyl> bantuSyllables(const std::vector<std::string>& texts, LyricLang lang) {
  const bool swahili = lang == LyricLang::kSwahili;
  // The words: each one's written syllables and the notes they are on (a text's parts: an elision "_", an undertie
  // or a space in it parts two words on one note; an apostrophe inside a text is an elided vowel's place).
  struct Word { std::vector<std::string> syl; std::vector<size_t> note; bool elided = false; };
  std::vector<Word> words;
  {
    Word cur;
    auto flush = [&]() {
      if (!cur.syl.empty()) words.push_back(cur);
      cur = Word();
    };
    for (size_t i = 0; i < texts.size(); ++i) {
      std::vector<std::string> pieces(1);
      const std::string& t = texts[i];
      for (size_t k = 0; k < t.size(); ++k) {
        const unsigned char c = static_cast<unsigned char>(t[k]);
        if (c == '_' || c == ' ') pieces.emplace_back();
        else if (c == 0xc2 && k + 1 < t.size() && static_cast<unsigned char>(t[k + 1]) == 0xa0) { pieces.emplace_back(); ++k; }
        else if (c == 0xe2 && k + 2 < t.size() && static_cast<unsigned char>(t[k + 1]) == 0x80 && static_cast<unsigned char>(t[k + 2]) == 0xbf) { pieces.emplace_back(); k += 2; }
        else pieces.back().push_back(char(c));
        // (an apostrophe with letters after it in the text, "l'i": the first word ends there, its vowel elided)
        const bool apoAscii = c == '\'';
        const bool apoCurly = c == 0x99 && k >= 2 && static_cast<unsigned char>(t[k - 1]) == 0x80 && static_cast<unsigned char>(t[k - 2]) == 0xe2;
        const bool apo = apoAscii || apoCurly;
        const size_t apoLen = apoAscii ? 1 : 3;
        const bool ngApo = swahili && apo && pieces.back().size() >= apoLen + 2 &&
                           pieces.back().compare(pieces.back().size() - apoLen - 2, 2, "ng") == 0;
        if (apo && !ngApo && k + 1 < t.size() && std::isalpha(static_cast<unsigned char>(t[k + 1]))) pieces.emplace_back();
      }
      for (size_t pc = 0; pc < pieces.size(); ++pc) {
        const std::string& p = pieces[pc];
        const bool goesOn = pc + 1 == pieces.size() && !p.empty() && p.back() == '-';
        const std::string l = lowerLetters(p, swahili);
        if (l.empty()) continue;
        cur.syl.push_back(l);
        cur.note.push_back(i);
        // (an elided word: an apostrophe after its last letter)
        size_t e = p.size();
        while (e > 0 && std::strchr(",.;:!?-", p[e - 1])) --e;
        const bool apoEnd = e > 0 && (p[e - 1] == '\'' || (e >= 3 && p.compare(e - 3, 3, "\xe2\x80\x99") == 0)) && !(swahili && l.size() >= 3 && l.compare(l.size() - 3, 3, "ng'") == 0);
        if (apoEnd) cur.elided = true;
        if (!goesOn || (apoEnd && pc + 1 < pieces.size())) flush();
      }
    }
    flush();
  }
  std::vector<std::vector<Syl>> onNote(texts.size());
  for (const Word& wd : words) {
    const std::vector<Syl> syls = wordSyllables(wd.syl, lang, wd.elided);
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
    for (size_t k = 1; k < onNote[i].size(); ++k) {  // (two words on one note)
      const Syl& b = onNote[i][k];
      if (y.nuc.empty()) {  // (the first has no vowel, "l'_i": its consonants begin the second)
        Syl j = b;
        j.onset.insert(j.onset.begin(), y.onset.begin(), y.onset.end());
        j.wordStart = y.wordStart;
        j.stressed = b.stressed || y.stressed;
        y = j;
      } else if (y.coda.empty() && b.onset.empty() && !b.nuc.empty() && !b.nuc[0].nasal && !y.nuc[0].nasal) {
        // (two vowels meeting: the first short before the second, the note's)
        y.lead.insert(y.lead.end(), y.nuc.begin(), y.nuc.end());
        y.nuc = b.nuc;
        y.coda = b.coda;
        y.stressed = y.stressed || b.stressed;
        y.wordEnd = b.wordEnd;
        y.light = y.light && b.light;
      } else {
        for (const std::vector<Seg>* part : {&b.onset, &b.lead, &b.nuc, &b.coda}) y.coda.insert(y.coda.end(), part->begin(), part->end());
        y.stressed = y.stressed || b.stressed;
        y.wordEnd = b.wordEnd;
      }
    }
    done[i] = lyricOf(y);
    done[i].text = texts[i];
    trace += (y.wordStart ? " " : ".") + ipaOf(y);
  }
  static const bool kTrace = knob("PJ_LYRICS_TRACE", 0) > 0;
  if (kTrace)
    std::fprintf(stderr, "lyrics %s:%s\n", lang == LyricLang::kZulu ? "zu" : lang == LyricLang::kXhosa ? "xh" : lang == LyricLang::kSotho ? "st" : "sw", trace.c_str());
  return done;
}

}  // namespace pajupilli

namespace pajupilli {

int bantuIpaMain(int argc, char** argv) {
  if (argc < 2) {
    std::fprintf(stderr, "-bantu-ipa zu|xh|st|sw|guess WORD...\n");
    return 1;
  }
  LyricLang lang = LyricLang::kZulu;
  if (std::string(argv[0]) == "guess") {
    std::vector<std::string> texts;
    for (int i = 1; i < argc; ++i) texts.push_back(argv[i]);
    std::printf("%s\n", lyricLanguageName(guessLyricLanguage(texts)));
    return 0;
  }
  if (!lyricBantuByCode(argv[0], &lang)) {
    std::fprintf(stderr, "-bantu-ipa: no language %s\n", argv[0]);
    return 1;
  }
  for (int i = 1; i < argc; ++i) std::printf("%s\t%s\n", argv[i], bantuIpa(argv[i], lang).c_str());
  return 0;
}

}  // namespace pajupilli
