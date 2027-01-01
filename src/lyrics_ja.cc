// Japanese words for the singer: lyrics_ja.h.
#include "lyrics_ja.h"

#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <set>

#include "knob.h"
#include "puhuja/langreader.h"

namespace pajupilli {
namespace {

using P = puhuja::Ph;
using Sound = puhuja::Synth::Sound;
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
    if (v >= 'A' && v <= 'Z') v += 0x20;
    else if (v >= 0xc0 && v <= 0xde && v != 0xd7) v += 0x20;      // (Latin-1 capitals)
    else if (v >= 0x100 && v <= 0x17f && !(v & 1)) v += 1;        // (Ā Ē Ī Ō Ū: the small ones are the odd ones)
    else if (v >= 0xff21 && v <= 0xff3a) v = v - 0xff21 + 'a';    // (full-width Latin)
    else if (v >= 0xff41 && v <= 0xff5a) v = v - 0xff41 + 'a';
    out.push_back(v);
  }
  return out;
}

std::string encode(char32_t c) {
  std::string o;
  if (c < 0x80) o.push_back(char(c));
  else if (c < 0x800) { o.push_back(char(0xc0 | (c >> 6))); o.push_back(char(0x80 | (c & 0x3f))); }
  else if (c < 0x10000) { o.push_back(char(0xe0 | (c >> 12))); o.push_back(char(0x80 | ((c >> 6) & 0x3f))); o.push_back(char(0x80 | (c & 0x3f))); }
  else { o.push_back(char(0xf0 | (c >> 18))); o.push_back(char(0x80 | ((c >> 12) & 0x3f))); o.push_back(char(0x80 | ((c >> 6) & 0x3f))); o.push_back(char(0x80 | (c & 0x3f))); }
  return o;
}

constexpr char32_t kLongMark = 0x30fc;
bool isKana(char32_t c) { return (c >= 0x3041 && c <= 0x3096) || (c >= 0x30a1 && c <= 0x30fa); }
bool isKanji(char32_t c) { return (c >= 0x4e00 && c <= 0x9fff) || (c >= 0x3400 && c <= 0x4dbf) || c == 0x3005; }
bool isBreak(char32_t c) { return c == ',' || c == '.' || c == '!' || c == '?' || c == ';' || c == ':' || c == 0x3001 || c == 0x3002 || c == 0xff01 || c == 0xff1f; }
// (a vowel with a macron or a circumflex: the long vowel of rōmaji; 0: not one)
char longVowel(char32_t c) {
  switch (c) {
    case 0x101: case 0xe2: return 'a';
    case 0x12b: case 0xee: return 'i';
    case 0x16b: case 0xfb: return 'u';
    case 0x113: case 0xea: return 'e';
    case 0x14d: case 0xf4: return 'o';
    default: return 0;
  }
}
bool vowel(char c) { return c == 'a' || c == 'i' || c == 'u' || c == 'e' || c == 'o'; }

// One mora. c: its consonant ("", k, g, s, sh, z, j, t, ch, ts, d, n, h, hy, f, b, p, m, y, r, w, ky, gy, ny, my,
// ry, by, py); v: its vowel, or 'N' the moraic nasal, 'Q' the doubled consonant's closure, '-' a long vowel's
// second mora.
struct Mora {
  std::string c;
  char v = 'a';
};

// The consonant as it is before this vowel (Hepburn's and the kunrei way alike).
Mora settle(std::string c, char v) {
  if (c == "sy" || c == "shy") c = "sh";
  else if (c == "ty" || c == "chy" || c == "cy") c = "ch";
  else if (c == "jy" || c == "zy" || c == "dy") c = "j";
  else if (c == "v") c = "b";
  if (c == "s" && v == 'i') c = "sh";
  else if (c == "t" && v == 'i') c = "ch";
  else if (c == "t" && v == 'u') c = "ts";
  else if (c == "h" && v == 'u') c = "f";
  else if (c == "h" && v == 'i') c = "hy";
  else if ((c == "z" || c == "d") && v == 'i') c = "j";
  else if (c == "d" && v == 'u') c = "z";
  else if (c == "w" && v == 'o') c = "";
  else if (c == "y" && (v == 'e' || v == 'i')) c = "";
  else if (c == "w" && v == 'u') c = "";
  return {c, v};
}

// Rōmaji (lower case; ':' a long vowel's mark) into morae. false: not of the Japanese shapes. goesOn: the word
// goes on after this text: a consonant that ends it is the doubled consonant's first half ("kit-te", "gak-ko").
bool romaji(const std::string& w, std::vector<Mora>* out, bool goesOn = false) {
  static const char* const kCons[] = {"shy", "chy", "ky", "gy", "sh", "sy", "ch", "ty", "ts", "jy", "zy", "dy", "ny", "hy", "my", "ry", "by", "py", "cy",
                                      "k", "g", "s", "z", "j", "t", "d", "n", "h", "f", "b", "p", "m", "y", "r", "w", "v"};
  for (size_t i = 0; i < w.size();) {
    const char c = w[i];
    if (vowel(c)) { out->push_back({"", c}); ++i; continue; }
    if (c == ':') { out->push_back({"", '-'}); ++i; continue; }
    if (c == '\'') { ++i; continue; }
    const char nx = i + 1 < w.size() ? w[i + 1] : 0, nx2 = i + 2 < w.size() ? w[i + 2] : 0;
    if (c == 'n' && !vowel(nx) && !(nx == 'y' && vowel(nx2))) { out->push_back({"", 'N'}); ++i; continue; }
    if (c == 'm' && (nx == 'b' || nx == 'p' || nx == 'm' || (nx == 0 && goesOn))) { out->push_back({"", 'N'}); ++i; continue; }
    if (goesOn && nx == 0 && std::strchr("kstpgdbzjhfc", c)) { out->push_back({"", 'Q'}); ++i; continue; }
    if (goesOn && nx2 == 0 && ((c == 's' && nx == 's') || (c == 't' && nx == 't'))) { out->push_back({"", 'Q'}); i += 2; continue; }
    if ((c == nx && c != 'n') || (c == 't' && nx == 'c' && nx2 == 'h')) { out->push_back({"", 'Q'}); ++i; continue; }
    bool found = false;
    for (const char* k : kCons) {
      const size_t n = std::strlen(k);
      if (w.compare(i, n, k) == 0 && i + n < w.size() && vowel(w[i + n])) {
        if (!std::strcmp(k, "ts") && w[i + n] != 'u' && w[i + n] != 'a' && w[i + n] != 'o' && w[i + n] != 'e' && w[i + n] != 'i') return false;
        out->push_back(settle(k, w[i + n]));
        i += n + 1;
        found = true;
        break;
      }
    }
    if (!found) return false;
  }
  return true;
}

// A kana's reading in Hepburn's rōmaji (hiragana; katakana are 0x60 further on). "": not a plain kana.
const char* kanaReading(char32_t c) {
  static const std::map<char32_t, const char*> k = {
      {0x3042, "a"}, {0x3044, "i"}, {0x3046, "u"}, {0x3048, "e"}, {0x304a, "o"},
      {0x304b, "ka"}, {0x304d, "ki"}, {0x304f, "ku"}, {0x3051, "ke"}, {0x3053, "ko"},
      {0x304c, "ga"}, {0x304e, "gi"}, {0x3050, "gu"}, {0x3052, "ge"}, {0x3054, "go"},
      {0x3055, "sa"}, {0x3057, "shi"}, {0x3059, "su"}, {0x305b, "se"}, {0x305d, "so"},
      {0x3056, "za"}, {0x3058, "ji"}, {0x305a, "zu"}, {0x305c, "ze"}, {0x305e, "zo"},
      {0x305f, "ta"}, {0x3061, "chi"}, {0x3064, "tsu"}, {0x3066, "te"}, {0x3068, "to"},
      {0x3060, "da"}, {0x3062, "ji"}, {0x3065, "zu"}, {0x3067, "de"}, {0x3069, "do"},
      {0x306a, "na"}, {0x306b, "ni"}, {0x306c, "nu"}, {0x306d, "ne"}, {0x306e, "no"},
      {0x306f, "ha"}, {0x3072, "hi"}, {0x3075, "fu"}, {0x3078, "he"}, {0x307b, "ho"},
      {0x3070, "ba"}, {0x3073, "bi"}, {0x3076, "bu"}, {0x3079, "be"}, {0x307c, "bo"},
      {0x3071, "pa"}, {0x3074, "pi"}, {0x3077, "pu"}, {0x307a, "pe"}, {0x307d, "po"},
      {0x307e, "ma"}, {0x307f, "mi"}, {0x3080, "mu"}, {0x3081, "me"}, {0x3082, "mo"},
      {0x3084, "ya"}, {0x3086, "yu"}, {0x3088, "yo"},
      {0x3089, "ra"}, {0x308a, "ri"}, {0x308b, "ru"}, {0x308c, "re"}, {0x308d, "ro"},
      {0x308f, "wa"}, {0x3090, "i"}, {0x3091, "e"}, {0x3092, "o"}, {0x3094, "bu"}, {0x308e, "wa"}};
  const auto it = k.find(c);
  return it == k.end() ? "" : it->second;
}

// The small table of kanji: the test songs' words and a few of the songs' commonest (lyrics_ja.h).
const std::vector<std::pair<U, U>>& kanjiTable() {
  static const std::vector<std::pair<U, U>> t = [] {
    const std::pair<const char*, const char*> raw[] = {
        {"弥生", "やよい"}, {"野山", "のやま"}, {"朝日", "あさひ"}, {"民謡", "みんよう"}, {"演歌", "えんか"},
        {"桜", "さくら"}, {"櫻", "さくら"}, {"空", "そら"}, {"見", "み"}, {"渡", "わた"}, {"限", "かぎ"}, {"霞", "かすみ"}, {"雲", "くも"},
        {"匂", "にお"}, {"出", "い"}, {"行", "ゆ"}, {"野", "の"}, {"山", "やま"}, {"里", "さと"}, {"花", "はな"}, {"盛", "ざか"},
        {"節", "ぶし"}, {"鰊", "にしん"}, {"来", "き"}, {"鴎", "かもめ"}, {"問", "と"}, {"私", "わたし"}, {"立", "た"}, {"鳥", "とり"},
        {"波", "なみ"}, {"聞", "き"}, {"沖", "おき"}, {"涙", "なみだ"}, {"雪", "ゆき"}, {"北", "きた"}, {"港", "みなと"}, {"夜", "よる"},
        {"酒", "さけ"}, {"海", "うみ"}, {"風", "かぜ"}, {"恋", "こい"}, {"心", "こころ"}, {"人", "ひと"}, {"夢", "ゆめ"}, {"雨", "あめ"},
        {"月", "つき"}, {"川", "かわ"}, {"春", "はる"}, {"秋", "あき"}, {"冬", "ふゆ"}, {"夏", "なつ"}};
    std::vector<std::pair<U, U>> o;
    for (const auto& r : raw) o.push_back({decode(r.first), decode(r.second)});
    return o;
  }();
  return t;
}

// A text's morae. script: it has kana or kanji; ok: all of it was read (rōmaji of the Japanese shapes; kana);
// unknown: the kanji not in the table.
struct Read {
  std::vector<Mora> mora;
  bool script = false, kana = false, ok = true, stop = false, goesOn = false, hiraOnly = true;
  U unknown;
};

Read readText(const std::string& text) {
  Read r;
  U s = decode(text);
  while (!s.empty() && (s.back() == '_' || s.back() == ' ')) s.pop_back();
  if (!s.empty() && s.back() == '-') { r.goesOn = true; s.pop_back(); }
  // (the kanji by the table, the longest word first as the table has them)
  for (size_t i = 0; i < s.size(); ++i) {
    if (!isKanji(s[i])) continue;
    bool done = false;
    for (const auto& kv : kanjiTable())
      if (s.compare(i, kv.first.size(), kv.first) == 0) {
        s.replace(i, kv.first.size(), kv.second);
        i += kv.second.size() - 1;
        done = true;
        r.script = true;
        break;
      }
    if (!done) { r.unknown.push_back(s[i]); r.script = true; }
  }
  std::string latin;  // (a run of rōmaji waiting to be read)
  auto flush = [&]() {
    if (latin.empty()) return;
    if (!romaji(latin, &r.mora, r.goesOn)) r.ok = false;
    latin.clear();
  };
  for (size_t i = 0; i < s.size(); ++i) {
    char32_t c = s[i];
    if (isBreak(c)) { r.stop = true; continue; }
    if (c == kLongMark || c == 0xff70) {
      flush();
      if (!r.mora.empty()) r.mora.push_back({"", '-'});
      continue;
    }
    if (isKanji(c)) {  // (not in the table: sung on "a")
      flush();
      r.mora.push_back({"", 'a'});
      continue;
    }
    if (isKana(c)) {
      flush();
      r.script = r.kana = true;
      if (c >= 0x30a1) { c -= 0x60; r.hiraOnly = false; }
      if (c == 0x3093) { r.mora.push_back({"", 'N'}); continue; }
      if (c == 0x3063) { r.mora.push_back({"", 'Q'}); continue; }
      if (c == 0x3083 || c == 0x3085 || c == 0x3087) {  // (small ya yu yo: with the kana before)
        const char v = c == 0x3083 ? 'a' : c == 0x3085 ? 'u' : 'o';
        if (!r.mora.empty() && r.mora.back().v == 'i') {
          Mora& m = r.mora.back();
          m.c = m.c == "" ? "y" : m.c == "sh" || m.c == "ch" || m.c == "j" || m.c == "hy" ? m.c : m.c.size() == 1 ? m.c + "y" : m.c;
          m.v = v;
        } else {
          r.mora.push_back({"y", v});
        }
        continue;
      }
      if (c == 0x3041 || c == 0x3043 || c == 0x3045 || c == 0x3047 || c == 0x3049) {  // (a small vowel: the kana before takes it)
        const char v = c == 0x3041 ? 'a' : c == 0x3043 ? 'i' : c == 0x3045 ? 'u' : c == 0x3047 ? 'e' : 'o';
        if (!r.mora.empty() && vowel(r.mora.back().v) && r.mora.back().v != v) {
          Mora& m = r.mora.back();
          if (m.c.empty() && m.v == 'u') m.c = "w";
          else if (m.c == "ts" && m.v == 'u') m.c = "ts";
          else if (m.c == "ch" && m.v == 'e') m.c = "t";   // (ティ)
          else if (m.c == "f") m.c = "f";
          m.v = v;
        } else if (!r.mora.empty() && r.mora.back().v == v) {
          r.mora.push_back({"", '-'});  // (はぁ: the vowel drawn out)
        } else {
          r.mora.push_back({"", v});
        }
        continue;
      }
      const char* k = kanaReading(c);
      if (!*k) continue;
      std::vector<Mora> one;
      romaji(k, &one);
      r.mora.insert(r.mora.end(), one.begin(), one.end());
      continue;
    }
    if (const char lv = longVowel(c)) { latin.push_back(lv); latin.push_back(':'); continue; }
    if (c >= 'a' && c <= 'z') { latin.push_back(char(c)); continue; }
    if (c == '\'' || c == 0x2019) { latin.push_back('\''); continue; }
    if (c == '-' || c == ' ' || c == 0xa0 || c == '_' || c == 0x203f || c == '"' || c == '(' || c == ')' || c == 0x300c || c == 0x300d || c == 0x3000) { flush(); continue; }
    if (c >= 0x80 || (c >= '0' && c <= '9')) r.ok = false;  // (another language's letter)
  }
  flush();
  return r;
}

// --- The sounds: puhuja's IPA reader's (the French reader's settings: p t k without a breath puff; the Iberian
// set's one tap ɾ), and the ones Japanese adds, made here from a phoneme and a place on the line.
bool readerSound(const char* ipa, Sound* out) {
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

Sound made(P ph, float place, P as, float mix, float level) {
  Sound s{};
  s.ph = ph;
  s.shape.place = place;
  s.shape.shapeAs = as == P::Count ? 0 : static_cast<unsigned char>(1 + static_cast<int>(as));
  s.shape.shapeMix = mix;
  s.shape.level = level;
  return s;
}

struct Seg {
  Sound s;
  std::string ipa;
};

Seg seg(const char* ipa) {
  Seg g;
  g.ipa = ipa;
  const std::string k = ipa;
  if (k == "ɕ") {
    // ɕ: the sibilant at the hard palate, the tongue's front raised as for i: between ʃ and ç.
    static const float kX = float(knob("PJ_LYRICS_JA_SH_X", 0.73)), kMix = float(knob("PJ_LYRICS_JA_SH_MIX", 0.6));
    g.s = made(P::SH, kX, P::I, kMix, 1.0f);
  } else if (k == "ɸ") {
    // ɸ: f's hiss made between the two lips, weaker (no teeth in the jet's way).
    static const float kLevel = float(knob("PJ_LYRICS_JA_FU_LEVEL", 0.7));
    g.s = made(P::F, 0.97f, P::Count, 1.0f, kLevel);
  } else if (k == "ɴ") {
    // ɴ: the nasal at the uvula (ん before a pause): ŋ, at its own place (PJ_LYRICS_JA_UVULAR_X 0.54 moves it back to
    // the uvula: the voice's air blew up there at the first trial, so the nearest sound it is).
    static const float kX = float(knob("PJ_LYRICS_JA_UVULAR_X", -1));
    g.s = made(P::NG, kX, P::Count, 1.0f, 1.0f);
  } else if (!readerSound(ipa, &g.s)) {
    g.s = made(P::Schwa, -1.0f, P::Count, 1.0f, 1.0f);
  }
  return g;
}

Seg vowelSeg(char v, float nasal = 0) {
  Seg g;
  if (v == 'u') {
    // ɯ: the u unrounded and further forward: the tongue PJ_LYRICS_JA_U of the way to the neutral vowel's.
    static const float kU = float(knob("PJ_LYRICS_JA_U", 0.35));
    g.s = made(P::U, -1.0f, kU > 0 ? P::Schwa : P::Count, kU, 1.0f);
    g.ipa = "ɯ";
  } else {
    const char t[2] = {v, 0};
    g = seg(t);
  }
  if (nasal > 0) { g.s.shape.nasal = nasal; g.ipa += "\xcc\x83"; }
  return g;
}

std::vector<Seg> consSegs(const std::string& c, bool nasalG) {
  auto two = [](const char* a, const char* b) { return std::vector<Seg>{seg(a), seg(b)}; };
  if (c.empty()) return {};
  if (c == "g") return {seg(nasalG ? "ŋ" : "ɡ")};
  if (c == "gy") return two(nasalG ? "ŋ" : "ɡ", "j");
  if (c == "sh") return {seg("ɕ")};
  if (c == "ch") return {seg("ʧ")};
  if (c == "j") return {seg("ʤ")};
  if (c == "ts") return {seg("ʦ")};
  if (c == "hy") return {seg("ç")};
  if (c == "f") return {seg("ɸ")};
  if (c == "ny") return {seg("ɲ")};
  if (c == "y") return {seg("j")};
  if (c == "r") return {seg("ɾ")};
  if (c == "ky") return two("k", "j");
  if (c == "my") return two("m", "j");
  if (c == "ry") return two("ɾ", "j");
  if (c == "by") return two("b", "j");
  if (c == "py") return two("p", "j");
  return {seg(c.c_str())};
}

thread_local bool tNasalG = false;

bool nasalGOn() {
  static const double k = knob("PJ_LYRICS_JA_NASAL_G", -1);
  return k < 0 ? tNasalG : k > 0;
}

bool particle(const std::vector<Mora>& m, bool telling = false) {
  if (m.size() != 1 || !vowel(m[0].v)) return false;
  if (telling && m[0].c.empty()) return false;  // (o and e are words of many languages)
  static const std::set<std::string> k = {"no", "wa", "ga", "o", "ni", "to", "de", "yo", "ne", "mo", "ka", "e", "ya", "ba", "sa", "zo"};
  return k.count(m[0].c + m[0].v) > 0;
}

}  // namespace

bool japaneseHasLetters(const std::string& text) {
  for (char32_t c : decode(text))
    if (isKana(c) || isKanji(c) || longVowel(c)) return true;
  return false;
}

void setJapaneseNasalG(bool on) { tNasalG = on; }

bool japaneseWords(const std::vector<std::string>& texts, std::string* why) {
  int script = 0, read = 0, marks = 0, particles = 0, syllables = 0;
  std::vector<Mora> word;
  bool wordOk = true;
  for (const std::string& t : texts) {
    const Read r = readText(t);
    if (r.kana) ++script;  // (kanji alone may be Chinese words: lyrics_zh.h)
    if (r.mora.empty() && r.ok) continue;
    ++syllables;
    if (!r.ok) { wordOk = false; } else { ++read; }
    for (const Mora& m : r.mora) {
      if (m.v == '-' || m.v == 'Q' || m.c == "ts" || m.c == "sh" || m.c == "ky" || m.c == "ry" || m.c == "gy" || m.c == "ny" || m.c == "hy" || m.c == "my") ++marks;
      word.push_back(m);
    }
    if (!r.goesOn) {
      if (wordOk && particle(word, true)) ++particles;
      word.clear();
      wordOk = true;
    }
  }
  if (script > 0) {
    if (why) *why = "kana in the words";
    return true;
  }
  // (rōmaji: every syllable of the Japanese shapes, and the function words or the spelling's marks among them)
  if (syllables >= 6 && read == syllables && (particles >= 2 || (particles >= 1 && particles + marks >= 3))) {
    if (why) *why = "r\xc5\x8dmaji: every syllable of the Japanese shapes, " + std::to_string(particles) + " function words, " + std::to_string(marks) + " marks (tsu, shi, ky, a long vowel ...)";
    return true;
  }
  return false;
}

void japaneseSetup(puhuja::Synth& synth) {
  if (const puhuja::Language* L = puhuja::findLanguage("fr")) puhuja::languageSetup(*L, synth);  // (p t k without a breath puff, a clear l)
  synth.setIpaReadings({});  // (not the close e, o, ø of French)
  synth.setIpaIberian(true);
}

std::vector<LyricSyl> japaneseSyllables(const std::vector<std::string>& texts) {
  const size_t n = texts.size();
  std::vector<Read> read(n);
  bool anyDivision = false;
  U unknown;
  for (size_t i = 0; i < n; ++i) {
    read[i] = readText(texts[i]);
    anyDivision = anyDivision || read[i].goesOn;
    unknown += read[i].unknown;
  }
  if (!unknown.empty()) {
    std::string u;
    std::set<char32_t> seen;
    for (char32_t c : unknown)
      if (seen.insert(c).second) u += encode(c);
    std::fprintf(stderr, "  (Japanese words: kanji not in the singer's small table, sung on \"a\": %s; write the words in kana or r\xc5\x8dmaji)\n", u.c_str());
  }
  const bool nasalG = nasalGOn();
  std::vector<LyricSyl> done(n);
  std::string trace;
  // (what follows a text: the next sung text's first mora, unless a stop is between)
  auto nextMora = [&](size_t i, size_t k) -> const Mora* {
    if (k + 1 < read[i].mora.size()) return &read[i].mora[k + 1];
    if (read[i].stop) return nullptr;
    for (size_t q = i + 1; q < n; ++q)
      if (!read[q].mora.empty()) return &read[q].mora[0];
    return nullptr;
  };
  // The consonant a っ holds: the first sound of the mora that follows.
  auto closure = [&](const Mora* nx) -> std::vector<Seg> {
    if (!nx || nx->c.empty()) return {};
    std::vector<Seg> c = consSegs(nx->c, false);
    c.resize(1);
    if (nx->c == "ch" || nx->c == "ts") c[0] = seg("t");
    else if (nx->c == "j") c[0] = seg("d");
    return c;
  };
  char prevVowel = 'a';
  bool wordStart = true;
  bool prevStop = true;
  for (size_t i = 0; i < n; ++i) {
    const Read& r = read[i];
    std::vector<Seg> onset, nuc, coda;
    const bool wholeWord = wordStart && !r.goesOn;
    // (the particles は and へ, written as words of their own after another word)
    std::vector<Mora> mora = r.mora;
    if (wholeWord && anyDivision && !prevStop && r.script && r.hiraOnly && mora.size() == 1 && mora[0].c == "h" && (mora[0].v == 'a' || mora[0].v == 'e'))
      mora[0] = mora[0].v == 'a' ? Mora{"w", 'a'} : Mora{"", 'e'};
    const bool light = wholeWord && !prevStop && particle(mora) && i > 0;
    for (size_t k = 0; k < mora.size(); ++k) {
      const Mora& m = mora[k];
      const Mora* nx = nextMora(i, k);
      if (m.v == 'N') {
        // The moraic nasal, by what follows it.
        Seg s;
        bool nasalVowel = false;
        if (!nx || nx->v == 'N' || nx->v == 'Q') s = seg("ɴ");
        else if (nx->c == "p" || nx->c == "b" || nx->c == "m" || nx->c == "py" || nx->c == "by" || nx->c == "my") s = seg("m");
        else if (nx->c == "t" || nx->c == "d" || nx->c == "n" || nx->c == "ts" || nx->c == "ch" || nx->c == "j" || nx->c == "z" || nx->c == "r" || nx->c == "ry") s = seg("n");
        else if (nx->c == "ny") s = seg("ɲ");
        else if (nx->c == "k" || nx->c == "g" || nx->c == "ky" || nx->c == "gy") s = seg("ŋ");
        else nasalVowel = true;  // (a vowel, y, w, s, sh, h, hy, f: the vowel before it with the velum low)
        if (nasalVowel) {
          static const float kNasal = float(knob("PJ_LYRICS_JA_N_VOWEL", 0.6));
          if (nuc.empty()) nuc.push_back(vowelSeg(prevVowel, kNasal));
          else coda.push_back(seg("ɴ"));
        } else if (nuc.empty()) {
          nuc.push_back(s);
        } else {
          coda.push_back(s);
        }
        continue;
      }
      if (m.v == 'Q') {
        const std::vector<Seg> c = closure(nx);
        if (nuc.empty() && k + 1 < mora.size() && i > 0 && !prevStop) {
          // ("ki-tte": the closure prepared on the note before)
          for (const Seg& g : c) {
            done[i - 1].coda.push_back(g.s.ph);
            if (done[i - 1].codaArt.size() + 1 == done[i - 1].coda.size()) done[i - 1].codaArt.push_back(g.s.shape);
          }
          continue;
        }
        if (nuc.empty()) nuc.push_back(vowelSeg(prevVowel));
        coda.insert(coda.end(), c.begin(), c.end());
        continue;
      }
      if (m.v == '-') {
        if (nuc.empty()) nuc.push_back(vowelSeg(prevVowel));
        continue;
      }
      if (nuc.empty()) {
        const bool medial = !(wordStart && k == 0);
        const bool ga = wholeWord && !prevStop && i > 0 && mora.size() == 1 && m.c == "g" && m.v == 'a';
        onset = consSegs(m.c, nasalG && (m.c == "g" || m.c == "gy") && (medial || ga));
        nuc.push_back(vowelSeg(m.v));
        prevVowel = m.v;
      } else if (m.c.empty()) {
        // (a second vowel on the note: "kai", "ko-e" written on one; an equal one is the long vowel)
        if (m.v != prevVowel && nuc.size() < 2 && coda.empty()) nuc.push_back(vowelSeg(m.v));
        if (nuc.size() == 2) prevVowel = m.v;
      } else {
        // (a second kana with its own consonant on one note: the consonant closes the syllable, its vowel is lost)
        const std::vector<Seg> c = consSegs(m.c, nasalG && (m.c == "g" || m.c == "gy"));
        coda.insert(coda.end(), c.begin(), c.end());
      }
    }
    LyricSyl& l = done[i];
    l.text = texts[i];
    for (const Seg& g : onset) { l.onset.push_back(g.s.ph); l.onsetArt.push_back(g.s.shape); }
    for (const Seg& g : nuc) { l.nucleus.push_back(g.s.ph); l.nucleusArt.push_back(g.s.shape); }
    {
      // (a closure put here by the next note's っ came first: this note's own closing sounds go before it)
      std::vector<P> ph;
      std::vector<puhuja::Synth::Shape> art;
      for (const Seg& g : coda) { ph.push_back(g.s.ph); art.push_back(g.s.shape); }
      l.coda.insert(l.coda.begin(), ph.begin(), ph.end());
      l.codaArt.insert(l.codaArt.begin(), art.begin(), art.end());
    }
    if (l.nucleus.empty()) {
      const Seg g = vowelSeg(prevVowel);
      l.nucleus = {g.s.ph};
      l.nucleusArt = {g.s.shape};
    }
    l.wordStart = wordStart;
    l.wordEnd = !r.goesOn;
    l.light = light;
    // (no stress accent in Japanese: with the score's word division a word's first syllable carries its weight, a
    // particle is light; without it the beat alone weighs)
    l.stressed = anyDivision && wordStart && !light;
    trace += wordStart ? " " : ".";
    for (const Seg& g : onset) trace += g.ipa;
    for (const Seg& g : nuc) trace += g.ipa;
    for (const Seg& g : coda) trace += g.ipa;
    prevStop = r.stop;
    wordStart = !r.goesOn;
  }
  static const bool kTrace = knob("PJ_LYRICS_TRACE", 0) > 0;
  if (kTrace) std::fprintf(stderr, "lyrics ja%s:%s\n", nasalG ? " (g inside a word as \xc5\x8b)" : "", trace.c_str());
  return done;
}

}  // namespace pajupilli
