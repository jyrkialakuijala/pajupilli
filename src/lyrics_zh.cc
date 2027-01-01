// Mandarin words for the singer: see lyrics_zh.h.
#include "lyrics_zh.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "knob.h"
#include "lyrics_zh_table.h"
#include "puhuja/langreader.h"

namespace pajupilli {
namespace {

using P = puhuja::Ph;
using Shape = puhuja::Synth::Shape;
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
    out.push_back(v);
  }
  return out;
}

bool han(char32_t c) { return (c >= 0x4e00 && c <= 0x9fff) || (c >= 0x3400 && c <= 0x4dbf) || (c >= 0xf900 && c <= 0xfaff) || (c >= 0x20000 && c <= 0x323af); }

// A pinyin letter: its plain letter ('v' for ü; 0: not one) and the tone its mark gives (0: none).
struct Letter { char base; int tone; };
Letter letterOf(char32_t c) {
  if (c >= 'A' && c <= 'Z') c += 0x20;
  if (c >= 'a' && c <= 'z') return {char(c), 0};
  struct Row { char32_t c; char base; int tone; };
  static const Row kRows[] = {
      {0x101, 'a', 1}, {0xe1, 'a', 2}, {0x1ce, 'a', 3}, {0xe0, 'a', 4}, {0x100, 'a', 1}, {0xc1, 'a', 2}, {0x1cd, 'a', 3}, {0xc0, 'a', 4},
      {0x113, 'e', 1}, {0xe9, 'e', 2}, {0x11b, 'e', 3}, {0xe8, 'e', 4}, {0x112, 'e', 1}, {0xc9, 'e', 2}, {0x11a, 'e', 3}, {0xc8, 'e', 4},
      {0x12b, 'i', 1}, {0xed, 'i', 2}, {0x1d0, 'i', 3}, {0xec, 'i', 4}, {0x12a, 'i', 1}, {0xcd, 'i', 2}, {0x1cf, 'i', 3}, {0xcc, 'i', 4},
      {0x14d, 'o', 1}, {0xf3, 'o', 2}, {0x1d2, 'o', 3}, {0xf2, 'o', 4}, {0x14c, 'o', 1}, {0xd3, 'o', 2}, {0x1d1, 'o', 3}, {0xd2, 'o', 4},
      {0x16b, 'u', 1}, {0xfa, 'u', 2}, {0x1d4, 'u', 3}, {0xf9, 'u', 4}, {0x16a, 'u', 1}, {0xda, 'u', 2}, {0x1d3, 'u', 3}, {0xd9, 'u', 4},
      {0xfc, 'v', 0}, {0xdc, 'v', 0}, {0x1d6, 'v', 1}, {0x1d8, 'v', 2}, {0x1da, 'v', 3}, {0x1dc, 'v', 4},
      {0x1d5, 'v', 1}, {0x1d7, 'v', 2}, {0x1d9, 'v', 3}, {0x1db, 'v', 4},
      {0xea, 'e', 0}, {0x144, 'n', 2}, {0x148, 'n', 3}, {0x1f9, 'n', 4}, {0x1e3f, 'm', 2}};
  for (const Row& r : kRows)
    if (r.c == c) return {r.base, r.tone};
  return {0, 0};
}
// A combining tone mark after its letter (decomposed text): the tone (0: not one); the two dots of ü: -1.
int combiningTone(char32_t c) { return c == 0x304 ? 1 : c == 0x301 ? 2 : c == 0x30c ? 3 : c == 0x300 ? 4 : c == 0x308 ? -1 : 0; }

// --- One syllable of pinyin, taken apart.
struct Parts {
  std::string initial;  // "" b p m f d t n l g k h j q x zh ch sh r z c s
  std::string final;    // the full form, ü as v: a o e ai ei ao ou an en ang eng ong er i ia ie iao iou ian in iang ing
                        // iong io u ua uo uai uei uan uen uang ueng v ve van vn; "I" the apical vowel after z c s,
                        // "R" the one after zh ch sh r
  bool erhua = false;
};

const std::set<std::string>& finals() {
  static const std::set<std::string> k = {"a", "o", "e", "ai", "ei", "ao", "ou", "an", "en", "ang", "eng", "ong", "er", "i", "ia", "ie", "iao", "iou",
                                          "ian", "in", "iang", "ing", "iong", "io", "u", "ua", "uo", "uai", "uei", "uan", "uen", "uang", "ueng", "v",
                                          "ve", "van", "vn"};
  return k;
}

bool in(const std::string& s, std::initializer_list<const char*> set) {
  for (const char* t : set)
    if (s == t) return true;
  return false;
}

// The syllable's parts, by pinyin's spelling rules; false: not a syllable of Mandarin.
bool parse(std::string s, Parts* out) {
  Parts p;
  if (s.empty()) return false;
  if (s == "r") return false;
  if (s.size() > 2 && s.back() == 'r' && s != "er") {  // erhua: "huar", "dianr"
    Parts inner;
    if (!parse(s.substr(0, s.size() - 1), &inner)) return false;
    inner.erhua = true;
    *out = inner;
    return true;
  }
  std::string rest;
  if (s[0] == 'y') {
    if (s.rfind("yu", 0) == 0) rest = "v" + s.substr(2);
    else if (s.rfind("yi", 0) == 0) rest = s.substr(1);
    else rest = "i" + s.substr(1);
  } else if (s[0] == 'w') {
    rest = s.rfind("wu", 0) == 0 ? s.substr(1) : "u" + s.substr(1);
  } else {
    if (s.size() >= 2 && s[1] == 'h' && (s[0] == 'z' || s[0] == 'c' || s[0] == 's')) p.initial = s.substr(0, 2);
    else if (std::strchr("bpmfdtnlgkhjqxrzcs", s[0])) p.initial = s.substr(0, 1);
    rest = s.substr(p.initial.size());
    if (p.initial.empty() && (s == "m" || s == "n" || s == "ng")) return false;
  }
  if (rest.empty()) return false;
  const bool palatal = in(p.initial, {"j", "q", "x"});
  if ((palatal || s[0] == 'y') && rest[0] == 'u') rest[0] = 'v';  // (ü after j q x: ju, que, xuan, qun)
  if (rest == "ue") rest = "ve";                                  // (nue, lue: nüe, lüe)
  if (s[0] != 'y' && s[0] != 'w') {  // (the short spellings after an initial)
    if (rest == "iu") rest = "iou";
    else if (rest == "ui") rest = "uei";
    else if (rest == "un") rest = "uen";
  } else if (rest == "iu") {
    return false;
  }
  if (!finals().count(rest)) return false;
  // What goes with what.
  const std::string& i = p.initial;
  const bool iMedial = rest[0] == 'i', uMedial = rest[0] == 'u' && rest.size() > 1, yFinal = rest[0] == 'v';
  if (palatal && !(iMedial || yFinal)) return false;
  if (in(i, {"zh", "ch", "sh", "r", "z", "c", "s"})) {
    if (yFinal || (iMedial && rest != "i")) return false;
    if (rest == "i") rest = i.size() == 2 || i == "r" ? "R" : "I";
    if (i == "r" && in(rest, {"a", "ai", "ei", "o", "ua", "uai", "uang", "er"})) return false;
  }
  if (in(i, {"g", "k", "h"}) && (iMedial || yFinal)) return false;
  if (in(i, {"b", "p", "m", "f"}) && (yFinal || (uMedial) || rest == "e" || rest == "ong" || rest == "er" || rest == "ia" || rest == "iang" || rest == "iong")) {
    if (!(i == "m" && rest == "e")) return false;
  }
  if (i == "f" && iMedial) return false;
  if (in(i, {"d", "t"}) && (yFinal || rest == "in" || rest == "iang" || rest == "io" || rest == "ua" || rest == "uai" || rest == "uang")) return false;
  if (yFinal && !(palatal || i.empty() || i == "n" || i == "l")) return false;
  if (in(i, {"n", "l"}) && (rest == "van" || rest == "vn" || rest == "ueng" || rest == "uai" || rest == "ua" || rest == "uang" || rest == "io"))
    if (!(i == "l" && rest == "io")) return false;
  if (rest == "ong" && i.empty()) return false;
  if (rest == "ueng" && !i.empty()) return false;
  if (rest == "er" && !i.empty()) return false;
  if (rest == "io" && !(i.empty() || i == "l")) return false;
  if (rest == "o" && !(i.empty() || in(i, {"b", "p", "m", "f", "l"}))) return false;
  p.final = rest;
  *out = p;
  return true;
}

// --- A text's syllables: characters by the table, letters as pinyin.
struct Item {
  std::string letters;  // pinyin without its tone ("" for a character not in the table)
  int tone = 0;         // 1 to 5; 0: not given
  bool known = true;
  bool character = false;
  bool marked = false;   // a tone written as only pinyin writes one: a macron, a caron or a digit
  std::string shown;    // as written
};

bool readingOf(char32_t c, std::string* letters, int* tone) {
  if (c > 0xffff) return false;
  const size_t n = sizeof(kZhChars) / sizeof(kZhChars[0]);
  size_t lo = 0, hi = n;
  while (lo < hi) {
    const size_t mid = (lo + hi) / 2;
    if (kZhChars[mid][0] < c) lo = mid + 1;
    else hi = mid;
  }
  if (lo >= n || kZhChars[lo][0] != c) return false;
  const std::string r = kZhReadings[kZhChars[lo][1]];
  *letters = r.substr(0, r.size() - 1);
  *tone = r.back() - '0';
  return true;
}

std::string encodeOne(char32_t c) {
  std::string o;
  if (c < 0x80) o.push_back(char(c));
  else if (c < 0x800) o.push_back(char(0xc0 | (c >> 6))), o.push_back(char(0x80 | (c & 0x3f)));
  else if (c < 0x10000) o.push_back(char(0xe0 | (c >> 12))), o.push_back(char(0x80 | ((c >> 6) & 0x3f))), o.push_back(char(0x80 | (c & 0x3f)));
  else o.push_back(char(0xf0 | (c >> 18))), o.push_back(char(0x80 | ((c >> 12) & 0x3f))), o.push_back(char(0x80 | ((c >> 6) & 0x3f))), o.push_back(char(0x80 | (c & 0x3f)));
  return o;
}

// A run of pinyin letters split into syllables (the longest first syllable after which the rest still divides);
// false: no division.
bool split(const std::string& run, size_t at, std::vector<std::string>* out) {
  if (at == run.size()) return true;
  for (size_t len = std::min<size_t>(7, run.size() - at); len >= 1; --len) {
    Parts p;
    const std::string s = run.substr(at, len);
    if (!parse(s, &p)) continue;
    // (a syllable does not end before a vowel that could be its own: "xian" is one, not "xi" + "an")
    out->push_back(s);
    if (split(run, at + len, out)) return true;
    out->pop_back();
  }
  return false;
}

std::vector<Item> itemsOf(const std::string& text) {
  std::vector<Item> items;
  const U u = decode(text);
  std::string run;
  std::vector<int> tones;  // per letter of the run
  int digit = 0;
  auto flush = [&]() {
    if (run.empty()) return;
    std::vector<std::string> syl;
    if (split(run, 0, &syl)) {
      size_t at = 0;
      for (size_t k = 0; k < syl.size(); ++k) {
        Item it;
        it.letters = syl[k];
        for (size_t q = at; q < at + syl[k].size(); ++q)
          if (tones[q]) { it.tone = tones[q]; it.marked = it.marked || tones[q] == 1 || tones[q] == 3; }
        if (k + 1 == syl.size() && digit) { it.tone = digit; it.marked = true; }
        it.shown = syl[k];
        items.push_back(it);
        at += syl[k].size();
      }
    } else {
      Item it;
      it.letters = run;
      it.known = false;
      it.shown = run;
      items.push_back(it);
    }
    run.clear();
    tones.clear();
    digit = 0;
  };
  for (size_t i = 0; i < u.size(); ++i) {
    const char32_t c = u[i];
    if (han(c)) {
      flush();
      Item it;
      it.character = true;
      it.shown = encodeOne(c);
      it.known = readingOf(c, &it.letters, &it.tone);
      items.push_back(it);
      continue;
    }
    const Letter l = letterOf(c);
    if (l.base) {
      if (digit) flush();
      // ("u:" for ü)
      run.push_back(l.base);
      tones.push_back(l.tone);
      continue;
    }
    const int ct = combiningTone(c);
    if (ct && !run.empty()) {
      if (ct < 0) { if (run.back() == 'u') run.back() = 'v'; }
      else tones.back() = ct;
      continue;
    }
    if (c == ':' && !run.empty() && run.back() == 'u') { run.back() = 'v'; continue; }
    if (c >= '0' && c <= '5' && !run.empty()) { digit = c == '0' ? 5 : int(c - '0'); flush(); continue; }
    flush();
  }
  flush();
  return items;
}

// --- The sounds.
struct Snd {
  P ph;
  Shape shape;
};
Snd plain(P ph) { return {ph, Shape()}; }
Snd shaped(P ph, float place, P as, float mix, float level = 1.0f) {
  Snd s{ph, Shape()};
  s.shape.place = place;
  s.shape.shapeAs = static_cast<unsigned char>(1 + static_cast<int>(as));
  s.shape.shapeMix = mix;
  s.shape.level = level;
  return s;
}
Snd breath() {  // the breath after an aspirated stop: an h of its own length
  static const float kMs = float(knob("PJ_LYRICS_ZH_ASP_MS", 60));
  Snd s = plain(P::H);
  s.shape.ms = kMs;
  return s;
}

// Places on puhuja's line: shares of the tract's length from the glottis (s 0.90, ʃ 0.756, the hard palate 0.70,
// the velum 0.62).
// The alveolo-palatal row (j q x: tɕ tɕʰ ɕ): the blade against the front of the palate, the tongue's body in i's
// shape, a short front cavity: brighter than ʃ. PJ_LYRICS_ZH_PAL_X 0.80.
Snd palatal(P ph) {
  static const float kX = float(knob("PJ_LYRICS_ZH_PAL_X", 0.80)), kMix = float(knob("PJ_LYRICS_ZH_PAL_MIX", 1.0));
  return shaped(ph, kX, P::I, kMix);
}
// The retroflex row (zh ch sh: ʈʂ ʈʂʰ ʂ): the tip turned up behind the ridge, the body low and back as in ɚ, a
// longer front cavity: darker than ʃ. PJ_LYRICS_ZH_RETRO_X 0.73.
Snd retroflex(P ph) {
  static const float kX = float(knob("PJ_LYRICS_ZH_RETRO_X", 0.73)), kMix = float(knob("PJ_LYRICS_ZH_RETRO_MIX", 0.5));
  return shaped(ph, kX, P::ER, kMix);
}

// How the aspiration contrast is made (PJ_LYRICS_ZH_STOPS). 1, the default: p t k c ch q as the voice's own
// aspirated ones (its English setting: a breath's noise after the burst), b d g z zh j as its b d g dz dʒ (lenis;
// voiced where Mandarin's are voiceless and unaspirated: an approximation). 0: b d g z zh j as the voice's
// unaspirated p t k ts tʃ, p t k c ch q the same with an h after them (PJ_LYRICS_ZH_ASP_MS): measured 2026-12-08, the
// h after a voiceless stop is a silent lag of 45 ms, its noise 42 dB under the vowel, so the pairs differ in timing
// alone; with 1 the noise before the voice is 10 / 115 ms (b / p), 0 / 35 (d / t), 15 / 40 (g / k), 5 / 45
// (z / c), 50 / 70 (zh / ch), 45 / 85 (j / q), 15 to 25 dB under the vowel.
bool stopsByVoice() {
  static const bool k = knob("PJ_LYRICS_ZH_STOPS", 1) > 0;
  return k;
}

void initialSounds(const std::string& i, std::vector<Snd>* out) {
  auto add = [&](Snd s, bool aspirated = false) {
    out->push_back(s);
    if (aspirated) out->push_back(breath());
  };
  Snd ts = plain(P::T);
  ts.shape.affricate = static_cast<unsigned char>(1 + static_cast<int>(P::S));
  if (stopsByVoice()) {  // (the breath is the voice's own, on its p t k: the unaspirated row from its b d g)
    Snd dz = plain(P::D);
    dz.shape.affricate = static_cast<unsigned char>(1 + static_cast<int>(P::Z));
    if (i == "b") { out->push_back(plain(P::B)); return; }
    if (i == "p") { out->push_back(plain(P::P)); return; }
    if (i == "d") { out->push_back(plain(P::D)); return; }
    if (i == "t") { out->push_back(plain(P::T)); return; }
    if (i == "g") { out->push_back(plain(P::G)); return; }
    if (i == "k") { out->push_back(plain(P::K)); return; }
    if (i == "z") { out->push_back(dz); return; }
    if (i == "c") { out->push_back(ts); return; }
    if (i == "zh") { out->push_back(retroflex(P::JH)); return; }
    if (i == "ch") { out->push_back(retroflex(P::CH)); return; }
    if (i == "j") { out->push_back(palatal(P::JH)); return; }
    if (i == "q") { out->push_back(palatal(P::CH)); return; }
  }
  if (i == "b") add(plain(P::P));
  else if (i == "p") add(plain(P::P), true);
  else if (i == "m") add(plain(P::M));
  else if (i == "f") add(plain(P::F));
  else if (i == "d") add(plain(P::T));
  else if (i == "t") add(plain(P::T), true);
  else if (i == "n") add(plain(P::N));
  else if (i == "l") add(plain(P::L));
  else if (i == "g") add(plain(P::K));
  else if (i == "k") add(plain(P::K), true);
  else if (i == "h") {  // x: a light velar fricative, its slit wider than German's ach-sound
    static const float kOpen = float(knob("PJ_LYRICS_ZH_H_OPEN", 1.3));
    Snd s = shaped(P::SH, 0.62f, P::O, 1.0f, 0.5f);
    s.shape.acScale = kOpen;
    add(s);
  } else if (i == "j") add(palatal(P::CH));
  else if (i == "q") add(palatal(P::CH), true);
  else if (i == "x") add(palatal(P::SH));
  else if (i == "zh") add(retroflex(P::CH));
  else if (i == "ch") add(retroflex(P::CH), true);
  else if (i == "sh") add(retroflex(P::SH));
  else if (i == "r") add(plain(P::RR));
  else if (i == "z") add(ts);
  else if (i == "c") add(ts, true);
  else if (i == "s") add(plain(P::S));
}

// A final's sounds: the medial (0: none), the belly, the tail vowel (0: none), the coda consonant (0: none).
struct Final { char medial; const char* belly; const char* tail; char coda; };
const std::map<std::string, Final>& finalTable() {
  static const std::map<std::string, Final> k = {
      {"a", {0, "a", "", 0}}, {"o", {0, "O", "", 0}}, {"e", {0, "7", "", 0}}, {"ai", {0, "a", "I", 0}}, {"ei", {0, "e", "I", 0}},
      {"ao", {0, "A", "U", 0}}, {"ou", {0, "o", "U", 0}}, {"an", {0, "a", "", 'n'}}, {"en", {0, "@", "", 'n'}}, {"ang", {0, "A", "", 'N'}},
      {"eng", {0, "7", "", 'N'}}, {"ong", {0, "U", "", 'N'}}, {"er", {0, "7a", "", 'r'}},
      {"i", {0, "i", "", 0}}, {"ia", {'i', "a", "", 0}}, {"ie", {'i', "E", "", 0}}, {"iao", {'i', "A", "U", 0}}, {"iou", {'i', "o", "U", 0}},
      {"ian", {'i', "E", "", 'n'}}, {"in", {0, "i", "", 'n'}}, {"iang", {'i', "A", "", 'N'}}, {"ing", {0, "i", "", 'N'}},
      {"iong", {'y', "U", "", 'N'}}, {"io", {'i', "O", "", 0}},
      {"u", {0, "u", "", 0}}, {"ua", {'u', "a", "", 0}}, {"uo", {'u', "O", "", 0}}, {"uai", {'u', "a", "I", 0}}, {"uei", {'u', "e", "I", 0}},
      {"uan", {'u', "a", "", 'n'}}, {"uen", {'u', "@", "", 'n'}}, {"uang", {'u', "A", "", 'N'}}, {"ueng", {'u', "7", "", 'N'}},
      {"v", {0, "y", "", 0}}, {"ve", {'y', "E", "", 0}}, {"van", {'y', "E", "", 'n'}}, {"vn", {0, "y", "", 'n'}},
      {"I", {0, "1", "", 0}}, {"R", {0, "2", "", 0}}};
  return k;
}

Snd vowelOf(const std::string& code) {
  // (e, the unrounded back ɤ: ʌ's tongue half-way to the neutral vowel's; en's ə the same nearer the neutral one.
  // Not the neutral vowel itself: the singer gives that one no weight.)
  static const float kE = float(knob("PJ_LYRICS_ZH_E_MIX", 0.5)), kEn = float(knob("PJ_LYRICS_ZH_EN_MIX", 0.75));
  // (the apical vowels: zi ci si's, the tongue's tip held where the s was: i half-way to the neutral vowel; zhi chi
  // shi ri's, the tip turned up: i half-way to ɚ)
  static const float kApical = float(knob("PJ_LYRICS_ZH_APICAL_MIX", 0.55)), kApicalR = float(knob("PJ_LYRICS_ZH_APICAL_R_MIX", 0.55));
  if (code == "a") return plain(P::A);
  if (code == "A") return plain(P::AA);
  if (code == "O") return plain(P::AO);
  if (code == "E") return plain(P::EH);
  if (code == "e") return plain(P::E);
  if (code == "o") return plain(P::O);
  if (code == "i") return plain(P::I);
  if (code == "u") return plain(P::U);
  if (code == "y") return plain(P::Y);
  if (code == "U") return plain(P::UH);
  if (code == "I") return plain(P::IH);
  if (code == "7") return shaped(P::AH, -1.0f, P::Schwa, kE);
  if (code == "7a") return shaped(P::AH, -1.0f, P::A, 0.4f);  // er's vowel, opener: [ɐ] before its ɹ
  if (code == "@") return shaped(P::AH, -1.0f, P::Schwa, kEn);
  if (code == "1") return shaped(P::I, -1.0f, P::Schwa, kApical);
  if (code == "2") return shaped(P::I, -1.0f, P::ER, kApicalR);
  return plain(P::Schwa);
}

void put(const Snd& s, std::vector<P>* ph, std::vector<Shape>* art) {
  ph->push_back(s.ph);
  art->push_back(s.shape);
}

LyricSyl soundsOf(const Item& it, std::string* trace) {
  static const float kBelly = float(knob("PJ_LYRICS_ZH_BELLY", 0.88));
  LyricSyl l;
  l.tone = it.tone;
  l.light = it.tone == 5;
  Parts p;
  if (!it.known || !parse(it.letters, &p)) {
    // (not Mandarin: the first vowel letter it has, else the neutral vowel)
    P v = P::Schwa;
    for (char c : it.letters) {
      if (c == 'a') { v = P::A; break; }
      if (c == 'e') { v = P::E; break; }
      if (c == 'i') { v = P::I; break; }
      if (c == 'o') { v = P::O; break; }
      if (c == 'u') { v = P::U; break; }
    }
    put(plain(v), &l.nucleus, &l.nucleusArt);
    l.tone = 0;
    if (trace) *trace = "?";
    return l;
  }
  std::vector<Snd> on;
  initialSounds(p.initial, &on);
  for (const Snd& s : on) put(s, &l.onset, &l.onsetArt);
  const Final f = finalTable().at(p.final);
  char medial = f.medial;
  if (p.final == "o" && !p.initial.empty() && p.initial != "l") medial = 'u';  // (bo po mo fo: [wɔ])
  if (medial) {
    Snd m = plain(medial == 'i' ? P::I : medial == 'u' ? P::U : P::Y);
    m.shape.nonSyllabic = true;
    put(m, &l.lead, &l.leadArt);
  }
  put(vowelOf(f.belly), &l.nucleus, &l.nucleusArt);
  bool tail = f.tail[0] != 0;
  char coda = f.coda;
  if (p.erhua) {  // (the r takes the place of the tail i and of the n; the ng's vowel stays, the r after it)
    if (!std::strcmp(f.tail, "I")) tail = false;
    if (coda == 'n' || coda == 'N') coda = 0;
    if (p.final == "I" || p.final == "R" ) { l.nucleus.clear(); l.nucleusArt.clear(); put(vowelOf("7"), &l.nucleus, &l.nucleusArt); }
  }
  if (tail) {
    Snd t = vowelOf(f.tail);
    t.shape.nonSyllabic = true;
    put(t, &l.nucleus, &l.nucleusArt);
    l.turnAt = kBelly;
  }
  if (coda == 'n') put(plain(P::N), &l.coda, &l.codaArt);
  else if (coda == 'N') put(plain(P::NG), &l.coda, &l.codaArt);
  if (coda == 'r' || p.erhua) put(plain(P::RR), &l.coda, &l.codaArt);
  if (trace) {
    *trace = p.initial + "+" + (medial ? std::string(1, medial == 'y' ? 'v' : medial) + "|" : "") + f.belly + (tail ? std::string(">") + f.tail : "") +
             (coda ? std::string("+") + (coda == 'N' ? "ng" : std::string(1, coda)) : "") + (p.erhua ? "+r" : "");
  }
  return l;
}

struct Hint { std::string lang, about; };
Hint& hint() {
  static Hint h;
  return h;
}

std::string lower(const std::string& s) {
  std::string o = s;
  for (char& c : o)
    if (c >= 'A' && c <= 'Z') c = char(c + 0x20);
  return o;
}

}  // namespace

void setMandarinScoreHint(const std::string& xmlLang, const std::string& about) {
  hint().lang = lower(xmlLang);
  hint().about = about;
}
const std::string& mandarinScoreAbout() { return hint().about; }

bool mandarinCode(const std::string& code) {
  const std::string c = lower(code);
  return c == "zh" || c == "cmn" || c == "pinyin" || c == "chi" || c == "zho" || c.rfind("zh-", 0) == 0 || c.rfind("zh_", 0) == 0 || c.rfind("cmn-", 0) == 0;
}

bool mandarinWords(const std::vector<std::string>& texts, std::string* why, bool certainOnly) {
  static const bool kOn = knob("PJ_LYRICS_ZH", 1) > 0;  // (0: Mandarin not recognised, as before 2026-12-08)
  if (!kOn) return false;
  int hanChars = 0, syllables = 0, toned = 0, marked = 0, unknown = 0, own = 0;
  for (const std::string& t : texts) {
    for (char32_t c : decode(t))
      if (c >= 0x3040 && c <= 0x30ff) return false;  // (kana: Japanese)
    const std::vector<Item> items = itemsOf(t);
    for (const Item& it : items) {
      ++syllables;
      if (it.character) { ++hanChars; continue; }
      if (!it.known) { ++unknown; continue; }
      if (it.tone) ++toned;
      if (it.marked) ++marked;
      // (spellings that are pinyin's own among the languages sung here)
      const std::string& s = it.letters;
      if (s.rfind("zh", 0) == 0 || s[0] == 'x' || (s[0] == 'q' && s.size() > 1 && s[1] != 'u') || (s.size() > 2 && s.compare(s.size() - 2, 2, "ng") == 0) ||
          s.find("uo") != std::string::npos || s.find("ao") != std::string::npos || s.find("iu") != std::string::npos || s.find("ui") != std::string::npos ||
          s.find("ua") != std::string::npos || s.find("ou") != std::string::npos)
        ++own;
    }
  }
  char buf[200];
  if (hanChars > 0 && hanChars * 2 >= syllables) {
    if (why) { std::snprintf(buf, sizeof buf, "%d Chinese characters", hanChars); *why = buf; }
    return true;
  }
  if (syllables == 0) return false;
  const bool allPinyin = unknown == 0;
  if (mandarinCode(hint().lang) && unknown * 4 <= syllables) {
    if (why) *why = "the score's language, " + hint().lang;
    return true;
  }
  if (marked >= 2 && toned >= 3 && toned * 2 >= syllables && unknown * 5 <= syllables) {
    if (why) { std::snprintf(buf, sizeof buf, "pinyin with tones on %d of %d syllables", toned, syllables); *why = buf; }
    return true;
  }
  if (!certainOnly && allPinyin && syllables >= 8 && own * 4 >= syllables) {
    if (why) { std::snprintf(buf, sizeof buf, "every one of %d syllables is pinyin, %d in pinyin's own spellings", syllables, own); *why = buf; }
    return true;
  }
  return false;
}

std::string mandarinReading(const std::string& text, bool* known) {
  const std::vector<Item> items = itemsOf(text);
  if (known) *known = !items.empty() && items.front().known;
  if (items.empty()) return "";
  return items.front().letters + (items.front().tone ? std::string(1, char('0' + items.front().tone)) : "");
}

void mandarinSetup(puhuja::Synth& synth) {
  if (const puhuja::Language* L = puhuja::findLanguage("fr")) puhuja::languageSetup(*L, synth);  // (a clear l; p t k without a breath puff)
  synth.setIpaReadings({});  // (not the close e, o, ø of French)
  if (stopsByVoice()) synth.setAspiration(true);
}

std::vector<LyricSyl> mandarinSyllables(const std::vector<std::string>& texts) {
  static const bool kTrace = knob("PJ_LYRICS_TRACE", 0) > 0;
  std::vector<LyricSyl> out;
  out.reserve(texts.size());
  std::string line;
  int unknown = 0, extra = 0;
  std::string unknownList;
  bool goesOn = false;  // (the text before ended with a dash: this one is inside its word)
  for (const std::string& t : texts) {
    const std::vector<Item> items = itemsOf(t);
    LyricSyl l;
    std::string tr;
    if (items.empty()) {
      l.nucleus = {P::Schwa};
      l.nucleusArt = {Shape()};
    } else {
      // (one note, one syllable. More than one on a note: the first is sung, the others said in the log.)
      l = soundsOf(items.front(), &tr);
      if (!items.front().known || tr == "?") {
        ++unknown;
        if (unknownList.size() < 120) unknownList += (unknownList.empty() ? "" : " ") + items.front().shown;
      }
      extra += int(items.size()) - 1;
    }
    l.text = t;
    l.wordStart = !goesOn;
    goesOn = !t.empty() && t.back() == '-';
    l.wordEnd = !goesOn;
    l.stressed = false;
    if (kTrace) {
      line += (line.empty() ? "" : " ") + (items.empty() ? std::string("-") : items.front().shown + "=" + items.front().letters +
              (l.tone ? std::string(1, char('0' + l.tone)) : std::string()) + "[" + tr + "]");
    }
    out.push_back(l);
  }
  // (pinyin with tone marks: a syllable without one has the neutral tone, "de", "le", "zhe")
  {
    int toned = 0, bare = 0;
    for (const LyricSyl& l : out) (l.tone ? toned : bare) += 1;
    if (toned > 2 * bare)
      for (LyricSyl& l : out)
        if (!l.tone && !l.nucleus.empty() && !(l.onset.empty() && l.nucleus.front() == P::Schwa)) l.tone = 5, l.light = true;
  }
  if (unknown > 0)
    std::fprintf(stderr, "  (Mandarin: %d syllable%s not read, sung on a plain vowel: %s)\n", unknown, unknown == 1 ? "" : "s", unknownList.c_str());
  if (extra > 0) std::fprintf(stderr, "  (Mandarin: %d syllable%s beyond the first on a note left unsung)\n", extra, extra == 1 ? "" : "s");
  if (kTrace) std::fprintf(stderr, "lyrics zh: %s\n", line.c_str());
  return out;
}

}  // namespace pajupilli
