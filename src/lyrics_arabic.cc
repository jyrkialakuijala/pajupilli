// Arabic words for the singer: lyrics_arabic.h.
//
// One way for every writing: a word becomes its sounds in a plain inner spelling ("strict": b t d k g f s z m n l r
// w y h; c sh, x kh, G gh, v th, V dh, j the jim, q the qaf, H the deep h, 3 the ayn, 2 the hamza, S D T Z the
// emphatics, L the dark l; a i u e o short, A I U E O long; ^ after the article's l, # the ta marbuta, % a tanwin's
// n), from the script's letters and marks, from the lexicon, or from a romanisation. The strict spelling is then
// said in the dialect, divided into its spoken syllables (CV, CVV, CVC, CVVC, CVCC) and dealt to the written ones.
#include "lyrics_arabic.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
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

enum Dialect { kEg, kFus, kLev };
Dialect dialectOf(LyricLang l) { return l == LyricLang::kArabicFusha ? kFus : l == LyricLang::kArabicLevantine ? kLev : kEg; }

U decode(const std::string& s) {
  U out;
  for (size_t i = 0; i < s.size();) {
    const unsigned char c = (unsigned char)s[i];
    char32_t cp = c;
    int n = 1;
    if (c >= 0xf0) { cp = c & 7; n = 4; }
    else if (c >= 0xe0) { cp = c & 15; n = 3; }
    else if (c >= 0xc0) { cp = c & 31; n = 2; }
    for (int k = 1; k < n && i + size_t(k) < s.size(); ++k) cp = (cp << 6) | ((unsigned char)s[i + size_t(k)] & 63);
    out.push_back(cp);
    i += size_t(n);
  }
  return out;
}
std::string encode(const U& s) {
  std::string out;
  for (char32_t c : s) {
    if (c < 0x80) out += char(c);
    else if (c < 0x800) { out += char(0xc0 | (c >> 6)); out += char(0x80 | (c & 63)); }
    else if (c < 0x10000) { out += char(0xe0 | (c >> 12)); out += char(0x80 | ((c >> 6) & 63)); out += char(0x80 | (c & 63)); }
    else { out += char(0xf0 | (c >> 18)); out += char(0x80 | ((c >> 12) & 63)); out += char(0x80 | ((c >> 6) & 63)); out += char(0x80 | (c & 63)); }
  }
  return out;
}

bool arLetter(char32_t c) {
  return (c >= 0x621 && c <= 0x63a) || (c >= 0x641 && c <= 0x64a) || c == 0x671 || c == 0x67e || c == 0x686 || c == 0x6a4 || c == 0x6a9 || c == 0x6af || c == 0x6cc;
}
bool arMark(char32_t c) { return (c >= 0x64b && c <= 0x652) || c == 0x670; }
bool isV(char c) { return c && std::strchr("aiueoAIUEO", c) != nullptr; }
bool isLongV(char c) { return c && std::strchr("AIUEO", c) != nullptr; }
bool isC(char c) { return c && std::strchr("btdkgfszmnlrwyhcxGvVjqQH32SDTZLp", c) != nullptr; }
bool sunLetter(char c) { return c && std::strchr("tvdVrzscSDTZln", c) != nullptr; }
bool emphatic(char c) { return c == 'S' || c == 'D' || c == 'T' || c == 'Z' || c == 'L'; }

// --- The script.

// A letter with its marks. c: the strict consonant; '1' an alif, '!' the alif maqsura, '#' the ta marbuta.
// v: 'a' 'i' 'u', '0' the sukun, 0 none written.
struct Unit { char c = 0; bool shadda = false; char v = 0; bool tanwin = false; bool dagger = false; };

char letterOf(char32_t c) {
  switch (c) {
    case 0x621: case 0x623: case 0x624: case 0x625: case 0x626: return '2';
    case 0x627: case 0x671: return '1';
    case 0x628: return 'b'; case 0x62a: return 't'; case 0x62b: return 'v'; case 0x62c: return 'j';
    case 0x62d: return 'H'; case 0x62e: return 'x'; case 0x62f: return 'd'; case 0x630: return 'V';
    case 0x631: return 'r'; case 0x632: return 'z'; case 0x633: return 's'; case 0x634: return 'c';
    case 0x635: return 'S'; case 0x636: return 'D'; case 0x637: return 'T'; case 0x638: return 'Z';
    case 0x639: return '3'; case 0x63a: return 'G'; case 0x641: return 'f'; case 0x642: return 'q';
    case 0x643: case 0x6a9: return 'k'; case 0x644: return 'l'; case 0x645: return 'm'; case 0x646: return 'n';
    case 0x647: return 'h'; case 0x648: return 'w'; case 0x64a: case 0x6cc: return 'y'; case 0x649: return '!';
    case 0x629: return '#'; case 0x67e: return 'p'; case 0x686: return 'c'; case 0x6a4: return 'f'; case 0x6af: return 'g';
    default: return 0;
  }
}

std::vector<Unit> unitsOf(const U& w) {
  std::vector<Unit> u;
  for (char32_t c : w) {
    if (c == 0x622) {  // (alif madda: a hamza and a long a)
      Unit h; h.c = '2'; h.v = 'a';
      u.push_back(h);
      Unit a; a.c = '1';
      u.push_back(a);
    } else if (arLetter(c)) {
      Unit x; x.c = letterOf(c);
      if (c == 0x625) x.v = 'i';
      if (x.c) u.push_back(x);
    } else if (arMark(c) && !u.empty()) {
      Unit& x = u.back();
      switch (c) {
        case 0x64b: x.v = 'a'; x.tanwin = true; break;
        case 0x64c: x.v = 'u'; x.tanwin = true; break;
        case 0x64d: x.v = 'i'; x.tanwin = true; break;
        case 0x64e: x.v = 'a'; break;
        case 0x64f: x.v = 'u'; break;
        case 0x650: x.v = 'i'; break;
        case 0x651: x.shadda = true; break;
        case 0x652: x.v = '0'; break;
        case 0x670: x.dagger = true; break;
        default: break;
      }
    }
  }
  return u;
}

// The letters alone, the hamza's seats on an alif as a plain alif (the lexicon's key).
U bareOf(const U& w) {
  U b;
  for (char32_t c : w)
    if (arLetter(c)) b.push_back(c == 0x623 || c == 0x625 || c == 0x622 || c == 0x671 ? char32_t(0x627) : c == 0x6cc ? char32_t(0x64a) : c == 0x6a9 ? char32_t(0x643) : c);
  return b;
}

// The common song words and particles as written without marks (the hamza's seats as a plain alif).
const std::map<std::string, const char*>& scriptLexicon() {
  static const std::map<std::string, const char*> m = {
      {"يا", "yA"}, {"ليل", "layl"}, {"ليلي", "laylI"}, {"عين", "3ayn"}, {"عيني", "3aynI"}, {"حبيبي", "HabIbI"}, {"حبيب", "HabIb"},
      {"حبيبتي", "HabIbatI"}, {"قلبي", "qalbI"}, {"قلب", "qalb"}, {"انا", "2ana"}, {"انت", "2anta"}, {"انتي", "2anti"}, {"و", "wa"},
      {"في", "fI"}, {"من", "min"}, {"علي", "3alA"}, {"على", "3alA"}, {"الي", "2ilA"}, {"الى", "2ilA"}, {"لا", "lA"}, {"ما", "mA"},
      {"لما", "lammA"}, {"بدا", "badA"}, {"يتثني", "yatavannA"}, {"يتثنى", "yatavannA"}, {"حبي", "HubbI"}, {"حب", "Hubb"}, {"جماله", "jamAluh"},
      {"فتنا", "fatannA"}, {"امر", "2amrun"}, {"بلحظه", "bilaHZatin"}, {"بلحظة", "bilaHZatin"}, {"اسرنا", "2asarnA"}, {"غصن", "GuSnun"},
      {"ثني", "vanA"}, {"ثنى", "vanA"}, {"حين", "HIna"}, {"مال", "mAl"}, {"وعدي", "wa3dI"}, {"حيرتي", "HIratI"}, {"لي", "lI"},
      {"رحيم", "raHIm"}, {"شكوتي", "cakwatI"}, {"لوعتي", "law3atI"}, {"الا", "2illA"}, {"مليك", "malIk"}, {"جمال", "jamAl"},
      {"امان", "2amAn"}, {"اه", "2Ah"}, {"الله", "2aLLAh"}, {"روحي", "rUHI"}, {"روح", "rUH"}, {"عمري", "3umrI"}, {"عمر", "3umr"},
      {"حياتي", "HayAtI"}, {"حياه", "HayA"}, {"حياة", "HayA#"}, {"هوي", "hawA"}, {"هوى", "hawA"}, {"نور", "nUr"}, {"قمر", "qamar"},
      {"جميل", "jamIl"}, {"حلو", "Hulw"}, {"حلوه", "Hulwa"}, {"حلوة", "Hulwa#"}, {"سهر", "sahar"}, {"شوق", "cawq"}, {"نار", "nAr"},
      {"دمع", "dam3"}, {"دموع", "dumU3"}, {"سلام", "salAm"}, {"كل", "kull"}, {"يوم", "yawm"}, {"هذا", "hAVA"}, {"هذه", "hAVihi"},
      {"هو", "huwa"}, {"هي", "hiya"}, {"كان", "kAn"}, {"لو", "law"}, {"بين", "bayn"}, {"مع", "ma3a"}, {"عن", "3an"}, {"قال", "qAl"},
      {"لك", "lak"}, {"له", "lahu"}, {"بي", "bI"}, {"بك", "bik"}, {"ان", "2an"}, {"ايه", "2Eh"}, {"ليه", "lEh"}, {"مش", "muc"},
      {"ده", "da"}, {"دي", "dI"}, {"اللي", "2illI"}, {"يلا", "yaLLa"}, {"يللا", "yaLLa"}, {"طرب", "Tarab"}, {"غصون", "GuSUn"},
      {"مايله", "mAyila"}, {"مايلة", "mAyila#"}, {"زين", "zayn"}, {"ليالي", "layAlI"}, {"غرام", "GarAm"}, {"وصال", "wiSAl"}, {"هجر", "hajr"},
      {"صبر", "Sabr"}, {"فوادي", "fu2AdI"}, {"فؤادي", "fu2AdI"}, {"وحدي", "waHdI"}, {"بعد", "ba3d"}, {"قبل", "qabl"}, {"عند", "3ind"},
      {"كيف", "kayf"}, {"متي", "matA"}, {"متى", "matA"}, {"اين", "2ayna"}, {"طال", "TAl"}, {"زمان", "zamAn"}, {"شمس", "cams"},
      {"بدر", "badr"}, {"ورد", "ward"}, {"ورده", "warda"}, {"وردة", "warda#"}, {"دنيا", "dunyA"}, {"ناس", "nAs"}, {"سنه", "sana"},
      {"الف", "2alf"}, {"ليله", "layla"}, {"ليلة", "layla#"}, {"صباح", "SabAH"}, {"مساء", "masA2"}, {"خير", "xayr"}, {"اهل", "2ahl"},
      {"هل", "hal"}, {"قد", "qad"}, {"لم", "lam"}, {"لن", "lan"}, {"ثم", "vumma"}, {"او", "2aw"}, {"ام", "2am"}, {"بل", "bal"},
      {"نحن", "naHnu"}, {"هم", "hum"}, {"يا ليل", "yA layl"}, {"عود", "3Ud"}, {"سمر", "samar"}, {"اسمر", "2asmar"}, {"حلم", "Hulm"},
      {"ذكري", "VikrA"}, {"ذكرى", "VikrA"}, {"اغنيه", "2uGniya"}, {"غني", "GannI"}, {"قولي", "qUlI"}, {"قل", "qul"}, {"تعال", "ta3Al"},
  };
  return m;
}

// The words read by the pattern rules alone, to name once.
void sayRuleRead(const U& w) {
  static std::set<std::string> said;
  const std::string s = encode(w);
  if (said.size() < 200 && said.insert(s).second)
    std::fprintf(stderr, "  (Arabic: read without vowel marks, by the pattern rules: %s)\n", s.c_str());
}

// The units from `from` on as strict sounds; the marks written are kept, a consonant with none gets '?'.
std::string unitsToStrict(const std::vector<Unit>& u, size_t from, bool* open) {
  std::string s;
  const size_t n = u.size();
  for (size_t i = from; i < n; ++i) {
    const Unit& x = u[i];
    const char last = s.empty() ? 0 : s.back();
    if (x.c == '1' || x.c == '!') {
      if (i == from && x.c == '1') {  // (a word's first alif: the seat of its vowel)
        s += '2';
        s += x.v == 'a' || x.v == 'i' || x.v == 'u' ? x.v : 'a';
        continue;
      }
      if (last == 'a') s.back() = 'A';
      else if (last == '?') s.back() = 'A';
      else if (last == '%' || isLongV(last)) {}
      else s += 'A';
      continue;
    }
    if ((x.c == 'w' || x.c == 'y') && !x.shadda && (x.v == 0 || x.v == '0') && !x.tanwin && i > from) {
      const char want = x.c == 'w' ? 'u' : 'i';
      const bool nextAlif = i + 1 < n && (u[i + 1].c == '1' || u[i + 1].c == '!');
      if (last == want) { s.back() = x.c == 'w' ? 'U' : 'I'; continue; }
      if (last == '?' && !nextAlif && x.v == 0) { s.back() = x.c == 'w' ? 'U' : 'I'; continue; }  // (unmarked text: a long vowel)
      if (last == 'a') { s += x.c; continue; }                                                  // (a diphthong)
    }
    if (x.c == '#') {
      if (last == '?') s.back() = 'a';
      else if (!isV(last)) s += 'a';
      s += '#';
      if (x.v == 'a' || x.v == 'i' || x.v == 'u') { s += x.v; if (x.tanwin) s += '%'; }
      continue;
    }
    s += x.c;
    if (x.shadda) s += x.c;
    if (x.dagger) { s += 'A'; continue; }
    if (x.v == 'a' || x.v == 'i' || x.v == 'u') {
      s += x.v;
      if (x.tanwin) s += '%';
    } else if (x.v == 0) {
      s += '?';
      if (i + 1 < n) *open = true;
    }
  }
  return s;
}

// The '?' places by the pattern rules: an a after every other consonant, none after the last ("qalb", "maktab").
std::string fillPattern(std::string s) {
  std::string out;
  int sinceV = 0;  // consonants since the last vowel
  bool anyV = false;
  for (size_t i = 0; i < s.size(); ++i) {
    const char c = s[i];
    if (c != '?') {
      out += c;
      if (isV(c)) { sinceV = 0; anyV = true; }
      else if (isC(c)) ++sinceV;
      continue;
    }
    bool lastCons = true;
    for (size_t k = i + 1; k < s.size(); ++k)
      if (isC(s[k]) || isV(s[k])) lastCons = false;
    if (lastCons) continue;
    if (sinceV == 1 && anyV && i + 1 < s.size() && isC(s[i + 1])) {
      // (closes the syllable before, if the next consonant has or will get a vowel, or ends the word)
      continue;
    }
    out += 'a';
    sinceV = 0;
    anyV = true;
  }
  return out;
}

// A written word in the script as strict sounds. *article: it begins with the article (its vowel a hamzat al-wasl).
std::string scriptToStrict(const U& w, const U& joined, Dialect dia, bool* article) {
  const std::vector<Unit> u = unitsOf(w);
  const U bare = bareOf(w);
  *article = false;
  if (u.empty()) return "";
  const char* artV = dia == kFus ? "2al^" : "2el^";
  bool open = false;
  // (where the article is: at the start, or after one of wa- fa- bi- ka-; li- takes its alif away)
  auto articleAt = [&](size_t k) {
    return k + 2 < u.size() && u[k].c == '1' && u[k].v == 0 && u[k + 1].c == 'l' && !u[k + 1].shadda && (u[k + 1].v == 0 || u[k + 1].v == '0');
  };
  std::string marked;
  {
    size_t from = 0;
    std::string head;
    if (articleAt(0)) { head = artV; from = 2; *article = true; }
    else if (u.size() >= 5 && std::strchr("wfbk", u[0].c) && !u[0].shadda && articleAt(1)) {
      head = std::string(1, u[0].c) + (u[0].v == 'i' || u[0].c == 'b' ? "il^" : "al^");
      from = 3;
    } else if (u.size() >= 4 && u[0].c == 'l' && (u[0].v == 'i' || u[0].v == 0) && u[1].c == 'l' && !u[1].shadda && (u[1].v == 0 || u[1].v == '0') &&
               bare != U(U"\x644\x644\x647")) {
      head = "lil^";
      from = 2;
    }
    marked = head + unitsToStrict(u, from, &open);
  }
  const std::string key = encode(bare);
  if (key == "\xd8\xa7\xd9\x84\xd9\x84\xd9\x87") return "2aLLAh";                            // الله
  if (key == "\xd9\x84\xd9\x84\xd9\x87") return "lillAh";                                   // لله
  if (!open) return marked;  // (its marks say it all)
  // (not fully marked: the lexicon, the word whole or under its prefixes and the article)
  const auto& lex = scriptLexicon();
  auto look = [&](const U& b) -> const char* {
    auto it = lex.find(encode(b));
    return it == lex.end() ? nullptr : it->second;
  };
  if (const char* hit = look(bare)) return hit;
  // (a doubled consonant written on both sides of a syllable's dash, "lam-ma": the word's one letter)
  if (const char* hit = look(bareOf(joined))) return hit;
  auto starts = [&](const U& b, const char32_t* p) { return b.compare(0, std::char_traits<char32_t>::length(p), p) == 0; };
  struct Pre { const char32_t* letters; const char* strict; bool art; };
  const Pre pres[] = {{U"\x648\x627\x644", "wal^", true}, {U"\x628\x627\x644", "bil^", true}, {U"\x641\x627\x644", "fal^", true},
                      {U"\x643\x627\x644", "kal^", true}, {U"\x639\x627\x644", "3al^", true}, {U"\x627\x644", artV, true},
                      {U"\x644\x644", "lil^", true}, {U"\x648", "wa", false}, {U"\x641", "fa", false}, {U"\x628", "bi", false},
                      {U"\x644", "li", false}, {U"\x643", "ka", false}};
  for (const Pre& p : pres) {
    const size_t k = std::char_traits<char32_t>::length(p.letters);
    if (bare.size() < k + 2 || !starts(bare, p.letters)) continue;
    if (const char* hit = look(bare.substr(k))) {
      std::string h = hit;
      if (p.art && h.compare(0, 2, "2a") == 0 && h.size() > 3 && h[2] != 'L') {}  // (a stem on a hamza: kept)
      if (p.letters[0] == 0x627 && k == 2) *article = true;
      return std::string(p.strict) + h;
    }
  }
  sayRuleRead(w);
  return fillPattern(marked);
}

// --- The romanisations.

bool romanVowel(char32_t c) {
  return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u' || c == 0x101 || c == 0x12b || c == 0x16b || c == 0x113 || c == 0x14d || c == 0xe2 ||
         c == 0xee || c == 0xfb || c == 0xea || c == 0xf4 || c == 0xe9 || c == 0xe8;
}
bool romanApostrophe(char32_t c) { return c == '\'' || c == 0x2019 || c == 0x2018 || c == '`' || c == 0x2bf || c == 0x2be || c == 0x2bb || c == 0x2bc || c == 0xb4; }
bool romanChar(char32_t c) {
  if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) return true;
  if (c == '2' || c == '3' || c == '5' || c == '6' || c == '7' || c == '8' || c == '9') return true;
  if (romanApostrophe(c)) return true;
  return (c >= 0xc0 && c <= 0x17f) || (c >= 0x1e00 && c <= 0x1eff);
}

// The song words whose usual spelling hides a sound (a plain apostrophe for any of the apostrophes).
const std::map<std::string, const char*>& romanLexicon() {
  static const std::map<std::string, const char*> m = {
      {"habibi", "HabIbI"}, {"habeebi", "HabIbI"}, {"habiby", "HabIbI"}, {"7abibi", "HabIbI"}, {"habibti", "HabIbtI"}, {"habib", "HabIb"},
      {"ya", "yA"}, {"yaa", "yA"}, {"leil", "lEl"}, {"lel", "lEl"}, {"leyl", "lEl"}, {"layl", "layl"}, {"leili", "lElI"}, {"leily", "lElI"}, {"layli", "laylI"},
      {"'ein", "3En"}, {"ein", "3En"}, {"'en", "3En"}, {"'ain", "3ayn"}, {"'ayn", "3ayn"}, {"ain", "3ayn"}, {"ayn", "3ayn"},
      {"eini", "3EnI"}, {"einy", "3EnI"}, {"'eini", "3EnI"}, {"'einy", "3EnI"}, {"'aini", "3aynI"}, {"'ayni", "3aynI"}, {"ayni", "3aynI"},
      {"albi", "2albI"}, {"alby", "2albI"}, {"qalbi", "qalbI"}, {"qalb", "qalb"}, {"alb", "2alb"},
      {"ana", "2ana"}, {"enta", "2inta"}, {"inta", "2inta"}, {"enti", "2inti"}, {"inti", "2inti"}, {"anta", "2anta"}, {"anti", "2anti"},
      {"wa", "wa"}, {"we", "wi"}, {"w", "wi"}, {"fi", "fI"}, {"min", "min"}, {"ala", "3ala"}, {"'ala", "3ala"}, {"ila", "2ila"},
      {"hobb", "Hubb"}, {"hubb", "Hubb"}, {"hob", "Hubb"}, {"hub", "Hubb"}, {"hubbi", "HubbI"}, {"hobbi", "HubbI"},
      {"hayati", "HayAtI"}, {"rouhi", "rUHI"}, {"ruhi", "rUHI"}, {"rohi", "rOHI"}, {"rouh", "rUH"}, {"ruh", "rUH"},
      {"omri", "3umrI"}, {"'omri", "3umrI"}, {"omry", "3umrI"}, {"'umri", "3umrI"}, {"ah", "2Ah"}, {"aah", "2Ah"}, {"aman", "2amAn"},
      {"lamma", "lammA"}, {"bada", "badA"}, {"yatathanna", "yatavannA"}, {"jamaluh", "jamAluh"}, {"jamalu", "jamAlu"},
      {"fatanna", "fatannA"}, {"amrun", "2amrun"}, {"amron", "2amrun"}, {"ma", "mA"}, {"allah", "2aLLAh"}, {"yalla", "yaLLa"}, {"yallah", "yaLLa"},
      {"helwa", "Hilwa"}, {"helw", "Hilw"}, {"hilwa", "Hilwa"}, {"hilw", "Hilw"}, {"layali", "layAlI"}, {"tarab", "Tarab"},
      {"sabah", "SabAH"}, {"salam", "salAm"}, {"nour", "nUr"}, {"nur", "nUr"}, {"noor", "nUr"}, {"wahdi", "waHdI"}, {"wa'di", "wa3dI"},
      {"hirati", "HIratI"}, {"heerati", "HIratI"}, {"ghusoon", "GuSUn"}, {"ghusun", "GuSUn"}, {"ghosoun", "GuSUn"}, {"maila", "mAyila"},
      {"mayla", "mAyila"}, {"mayela", "mAyila"}, {"zein", "zEn"}, {"zayn", "zayn"}, {"zain", "zayn"}, {"la", "lA"}, {"hawa", "hawA"},
      {"gharam", "GarAm"}, {"gamil", "gamIl"}, {"jamil", "jamIl"}, {"asmar", "2asmar"}, {"bahebbak", "baHibbak"}, {"bahibbak", "baHibbak"},
      {"bahebak", "baHibbak"}, {"ahebbak", "2aHibbak"}, {"uhibbuka", "2uHibbuka"}, {"sahar", "sahar"}, {"hina", "HIna"}, {"mal", "mAl"},
      {"thana", "vanA"}, {"ghusnun", "GuSnun"}, {"ghosnon", "GuSnun"}, {"bilahza", "bilaHZa"}, {"bilahzi", "bilaHZi"}, {"asarna", "2asarnA"},
      {"rahimu", "raHImu"}, {"rahim", "raHIm"}, {"shakwati", "cakwatI"}, {"law'ati", "law3atI"}, {"illa", "2illA"}, {"maliku", "malIku"},
      {"aljamal", "2al^jamAl"}, {"jamal", "jamAl"}, {"gamal", "gamAl"}, {"man", "man"}, {"li", "lI"}, {"alhubbi", "2al^Hubbi"}, {"hubbi", "HubbI"},
      {"hayat", "HayAt"}, {"ahlan", "2ahlan"}, {"marhaba", "marHaba"}, {"hal", "hal"}, {"sahra", "sahra"}, {"sabr", "Sabr"}, {"sabri", "SabrI"},
      {"tal", "TAl"}, {"dam'i", "dam3I"}, {"ba'd", "ba3d"}, {"ba'di", "ba3dI"}, {"ma'ak", "ma3Ak"}, {"ma'a", "ma3a"}, {"sa'a", "sA3a"},
      {"mawwal", "mawwAl"}, {"ahwak", "2ahwAk"}, {"alf", "2alf"}, {"leila", "lEla"}, {"layla", "layla"}, {"lah", "lAh"},
  };
  return m;
}

// A word as romanised (letters, digits and apostrophes as written) to strict sounds. *article: it begins with the
// article written with its own vowel.
std::string romanToStrict(const U& word, bool* article) {
  *article = false;
  // (lower case; a capital S D T Z H inside a word is the chat alphabet's emphatic)
  U w;
  std::vector<char> inner;
  for (size_t i = 0; i < word.size(); ++i) {
    char32_t c = word[i];
    bool cap = false;
    if (c >= 'A' && c <= 'Z') { cap = i > 0 && word[i - 1] >= 'a' && word[i - 1] <= 'z'; c += 32; }
    if (romanApostrophe(c)) c = (c == 0x2bf || c == 0x2018 || c == '`' || c == 0x2bb) ? U'\x2bf' : (c == 0x2be) ? U'\x2be' : U'\'';
    w.push_back(c);
    inner.push_back(cap);
  }
  std::string key;
  for (char32_t c : w) key += c == 0x2bf || c == 0x2be ? '\'' : c < 0x80 ? char(c) : '?';
  const auto& lex = romanLexicon();
  if (auto it = lex.find(key); it != lex.end()) return it->second;
  // (the article written on the word: al-, el-, il-, and the same taken into a sun letter, ash-shams)
  size_t from = 0;
  std::string head;
  if (w.size() >= 5 && (w[0] == 'a' || w[0] == 'e' || w[0] == 'i') && w[1] == 'l' && !romanVowel(w[2]) && w[2] != 'l' && !romanApostrophe(w[2])) {
    const std::string rest = key.substr(2);
    head = std::string("2") + char(w[0] == 'i' ? 'i' : w[0]) + "l^";
    from = 2;
    *article = true;
    if (auto it = lex.find(rest); it != lex.end()) return head + it->second;
  }
  std::string s = head;
  const size_t n = w.size();
  auto at = [&](size_t i) { return i < n ? w[i] : char32_t(0); };
  for (size_t i = from; i < n;) {
    const char32_t c = w[i], d = at(i + 1);
    const bool nextV = romanVowel(d);
    const bool endOrCons = i + 2 >= n || !romanVowel(at(i + 2));
    auto two = [&](const char* out) { s += out; i += 2; };
    auto one = [&](const char* out) { s += out; i += 1; };
    // (the digraphs)
    if (c == 's' && d == 'h') { two("c"); continue; }
    if (c == 'c' && d == 'h') { two("c"); continue; }
    if (c == 'k' && d == 'h') { two("x"); continue; }
    if (c == 'g' && d == 'h') { two("G"); continue; }
    if (c == 't' && d == 'h') { two("v"); continue; }
    if (c == 'd' && d == 'h') { two("V"); continue; }
    if (c == 'd' && d == 'j') { two("j"); continue; }
    if (c == '3' && d == '\'') { two("G"); continue; }
    if (c == '7' && d == '\'') { two("x"); continue; }
    if (c == '9' && d == '\'') { two("D"); continue; }
    if (c == '6' && d == '\'') { two("Z"); continue; }
    // (the vowels)
    if (c == 'a' && d == 'a') { two("A"); continue; }
    if (c == 'e' && d == 'e') { two("I"); continue; }
    if (c == 'i' && d == 'i') { two("I"); continue; }
    if (c == 'o' && (d == 'o' || d == 'u')) { two("U"); continue; }
    if (c == 'u' && d == 'u') { two("U"); continue; }
    if (c == 'e' && (d == 'i' || d == 'y') && endOrCons) { two("E"); continue; }
    if (c == 'a' && (d == 'i' || d == 'y') && endOrCons && at(i + 2) != 'y') { two("ay"); continue; }
    if (c == 'a' && (d == 'u' || d == 'w') && endOrCons && at(i + 2) != 'w') { two("aw"); continue; }
    switch (c) {
      case 'a': one("a"); continue;
      case 'i': one("i"); continue;
      case 'u': one("u"); continue;
      case 'e': case 0xe9: case 0xe8: one("e"); continue;
      case 'o': one("o"); continue;
      case 0x101: case 0xe2: one("A"); continue;
      case 0x12b: case 0xee: one("I"); continue;
      case 0x16b: case 0xfb: one("U"); continue;
      case 0x113: case 0xea: one("E"); continue;
      case 0x14d: case 0xf4: one("O"); continue;
      case 'y':
        if (i + 1 == n && i > 0 && !romanVowel(w[i - 1])) { one("I"); continue; }  // ("alby")
        one("y"); continue;
      case '2': one("2"); continue;
      case '3': one("3"); continue;
      case '5': one("x"); continue;
      case '6': one("T"); continue;
      case '7': one("H"); continue;
      case '8': one("q"); continue;
      case '9': one("S"); continue;
      case 0x2bf: one("3"); continue;
      case 0x2be: one("2"); continue;
      case '\'':
        // (a plain apostrophe: the ayn where a word begins, the hamza inside it)
        one(i == 0 ? "3" : nextV || i + 1 == n ? "2" : "");
        continue;
      case 0x1e63: one("S"); continue;  // ṣ
      case 0x1e0d: one("D"); continue;  // ḍ
      case 0x1e6d: one("T"); continue;  // ṭ
      case 0x1e93: one("Z"); continue;  // ẓ
      case 0x1e25: one("H"); continue;  // ḥ
      case 0x161: one("c"); continue;   // š
      case 0x1e7: case 0x11f: one("j"); continue;  // ǧ ğ
      case 0x121: one("G"); continue;   // ġ
      case 0x1e2b: case 0x1e96: one("x"); continue;  // ḫ ẖ
      case 0x1e6f: one("v"); continue;  // ṯ
      case 0x1e0f: one("V"); continue;  // ḏ
      case 'c': one("k"); continue;
      case 'x': one("x"); continue;
      case 'v': one("f"); continue;
      default: break;
    }
    if (c < 0x80 && std::strchr("btdkgfszmnlrwhjqp", int(c))) {
      const char em = c == 's' ? 'S' : c == 'd' ? 'D' : c == 't' ? 'T' : c == 'z' ? 'Z' : c == 'h' ? 'H' : 0;
      s += inner[i] && em ? em : char(c);
    }
    ++i;
  }
  return s;
}

// How many spoken syllables a written piece seems to hold (0: cannot tell).
int romanCount(const U& piece) {
  int n = 0;
  bool in = false;
  for (size_t i = 0; i < piece.size(); ++i) {
    char32_t c = piece[i];
    if (c >= 'A' && c <= 'Z') c += 32;
    const bool v = romanVowel(c) || (c == 'y' && i + 1 == piece.size() && i > 0 && !romanVowel(piece[i - 1]));
    if (v && !in) ++n;
    in = v;
  }
  return n;
}
int scriptCount(const U& piece) {
  int n = 0;
  for (char32_t c : piece) n += (c >= 0x64b && c <= 0x650) || c == 0x622;
  return n;
}

// --- From strict sounds to the dialect's, and the syllables.

struct Seg {
  char s = 0;        // strict, after the dialect: consonants as above ('J' dʒ, 'j' ʒ, 'g', 'Q' q, '2'); vowels a i u e o
  bool vowel = false, lng = false;
  int dark = 0;      // a vowel: 2 beside an emphatic, 1 beside a back consonant, -1 beside the ayn or the deep h
};
struct Syl {
  std::vector<Seg> onset, nuc, coda;
  bool stressed = false, wordStart = false, wordEnd = false, light = false, squeezed = false;
};

struct WordIn {
  std::string strict;
  bool article = false;   // begins with the article's own vowel
  bool script = false;
};

// The strict word said in the dialect: its sounds in order.
std::vector<Seg> say(std::string s, Dialect dia, bool pausal, bool nextArticle) {
  // (the ta marbuta and the tanwin)
  std::string t;
  for (size_t i = 0; i < s.size(); ++i) {
    const char c = s[i], d = i + 1 < s.size() ? s[i + 1] : 0;
    if (c == '#') {
      if (isV(d) && !(pausal && i + 2 >= s.size()) && !(pausal && i + 3 >= s.size() && s[i + 2] == '%')) t += 't';
      else if (isV(d)) break;         // (the line stops: -a)
      else if (nextArticle) t += 't'; // (bound to the next word)
      continue;
    }
    if (c == '%') {
      if (!(pausal && i + 1 == s.size())) { t += 'n'; continue; }
      if (!t.empty() && t.back() == 'a') t.back() = 'A';
      else if (!t.empty() && isV(t.back())) t.pop_back();
      continue;
    }
    t += c;
  }
  // (the article's l into a sun letter)
  s.clear();
  for (size_t i = 0; i < t.size(); ++i) {
    if (t[i] != '^') { s += t[i]; continue; }
    const char next = i + 1 < t.size() ? t[i + 1] : 0;
    if (!s.empty() && s.back() == 'l' && sunLetter(next) && next != 'l') {
      s.back() = next;
      if (i + 2 < t.size() && t[i + 2] == next) ++i;  // (already doubled by its shadda)
    } else if (!s.empty() && s.back() == 'l' && next == 'l' && i + 2 < t.size() && t[i + 2] == 'l') {
      ++i;
    }
  }
  std::vector<Seg> out;
  const bool colloquial = dia != kFus;
  for (size_t i = 0; i < s.size(); ++i) {
    const char c = s[i], d = i + 1 < s.size() ? s[i + 1] : 0, e = i + 2 < s.size() ? s[i + 2] : 0;
    Seg g;
    if (isV(c)) {
      g.vowel = true;
      g.lng = isLongV(c);
      g.s = char(std::tolower(c));
      // (ay and aw before a consonant or the end: in Egypt and the Levant a long e, a long o)
      if (colloquial && c == 'a' && (d == 'y' || d == 'w') && !isV(e) && e != d) {
        g.s = d == 'y' ? 'e' : 'o';
        g.lng = true;
        ++i;
      }
      out.push_back(g);
      continue;
    }
    if (!isC(c)) continue;
    switch (c) {
      case 'q': g.s = colloquial ? '2' : 'Q'; break;
      case 'j': g.s = dia == kEg ? 'g' : dia == kLev ? 'j' : 'J'; break;
      case 'v': g.s = colloquial ? 's' : 'v'; break;
      case 'V': g.s = colloquial ? 'z' : 'V'; break;
      default: g.s = c; break;
    }
    out.push_back(g);
  }
  // (the vowels' colour by their neighbours)
  const int n = int(out.size());
  for (int i = 0; i < n; ++i) {
    if (!out[size_t(i)].vowel) continue;
    int dark = 0;
    const int reach = colloquial ? 3 : 1;
    for (int k = std::max(0, i - reach); k <= std::min(n - 1, i + reach); ++k)
      if (emphatic(out[size_t(k)].s)) dark = 2;
    if (!dark)
      for (int k = std::max(0, i - 1); k <= std::min(n - 1, i + 1); ++k) {
        const char x = out[size_t(k)].s;
        if (x == 'Q' || x == 'x' || x == 'G' || (x == 'r' && out[size_t(i)].s != 'i')) dark = 1;
      }
    if (!dark)
      for (int k = std::max(0, i - 1); k <= std::min(n - 1, i + 1); ++k)
        if (out[size_t(k)].s == '3' || out[size_t(k)].s == 'H') dark = -1;
    out[size_t(i)].dark = dark;
  }
  return out;
}

std::vector<Syl> syllabify(const std::vector<Seg>& g) {
  std::vector<Syl> out;
  std::vector<size_t> vow;
  for (size_t i = 0; i < g.size(); ++i)
    if (g[i].vowel) vow.push_back(i);
  if (vow.empty()) {
    if (!g.empty()) { Syl y; y.onset = g; out.push_back(y); }
    return out;
  }
  for (size_t k = 0; k < vow.size(); ++k) {
    Syl y;
    // (its onset: at the word's start everything before the vowel, else the one consonant before it)
    const size_t begin = k == 0 ? 0 : (vow[k] - vow[k - 1] > 1 ? vow[k] - 1 : vow[k]);
    for (size_t i = begin; i < vow[k]; ++i) y.onset.push_back(g[i]);
    y.nuc.push_back(g[vow[k]]);
    const size_t end = k + 1 == vow.size() ? g.size() : (vow[k + 1] - vow[k] > 1 ? vow[k + 1] - 1 : vow[k + 1]);
    for (size_t i = vow[k] + 1; i < end; ++i) y.coda.push_back(g[i]);
    out.push_back(y);
  }
  // (the stress: a last syllable with a long vowel and a consonant, or two consonants; else a heavy one before the
  // last; else the third from the end; Cairo's: the one before the last when a heavy syllable stands before it)
  return out;
}
void stress(std::vector<Syl>* ys, Dialect dia) {
  const int n = int(ys->size());
  if (n == 0) return;
  auto heavy = [&](int i) { const Syl& y = (*ys)[size_t(i)]; return !y.nuc.empty() && (y.nuc[0].lng || !y.coda.empty()); };
  auto super = [&](int i) { const Syl& y = (*ys)[size_t(i)]; return !y.nuc.empty() && ((y.nuc[0].lng && !y.coda.empty()) || y.coda.size() >= 2); };
  int at = 0;
  if (n == 1) at = 0;
  else if (super(n - 1)) at = n - 1;
  else if (heavy(n - 2) || n == 2) at = n - 2;
  else if (dia != kFus && n >= 3 && heavy(n - 3)) at = n - 2;
  else at = n - 3;
  (*ys)[size_t(at)].stressed = true;
}

// Several spoken syllables on one note: the stressed one's vowel (else the last's), the consonants round it.
Syl squeeze(const std::vector<Syl>& ys) {
  if (ys.size() == 1) return ys[0];
  size_t main = ys.size() - 1;
  for (size_t k = 0; k < ys.size(); ++k)
    if (ys[k].stressed) main = k;
  Syl y = ys[main];
  y.onset.clear();
  y.coda.clear();
  for (size_t k = 0; k < ys.size(); ++k) {
    std::vector<Seg>& to = k <= main ? y.onset : y.coda;
    if (k == main) {
      y.onset.insert(y.onset.end(), ys[k].onset.begin(), ys[k].onset.end());
      y.coda.insert(y.coda.end(), ys[k].coda.begin(), ys[k].coda.end());
      continue;
    }
    to.insert(to.end(), ys[k].onset.begin(), ys[k].onset.end());
    to.insert(to.end(), ys[k].coda.begin(), ys[k].coda.end());
  }
  if (y.onset.size() > 3) y.onset.erase(y.onset.begin(), y.onset.end() - 3);
  if (y.coda.size() > 2) y.coda.resize(2);
  y.wordStart = ys.front().wordStart;
  y.wordEnd = ys.back().wordEnd;
  y.stressed = true;
  y.light = false;
  y.squeezed = true;
  return y;
}

// --- The sounds.

bool baseSound(const std::string& ipa, Sound* out) {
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

unsigned char as(P p) { return static_cast<unsigned char>(1 + static_cast<int>(p)); }

// A sound of the dialect: its IPA (for the trace) and how the voice makes it. geminate: one half of a doubled r.
bool soundOf(const Seg& g, Dialect dia, bool trilled, Sound* out, std::string* ipa) {
  // The throat's narrowing for the deep h and the ayn: this share of the tract's length from the folds.
  static const float kPharX = float(knob("PJ_LYRICS_AR_PHAR_X", 0.30));
  static const float kPharHLevel = float(knob("PJ_LYRICS_AR_HH_LEVEL", 0.6)), kAynLevel = float(knob("PJ_LYRICS_AR_AYN_LEVEL", 0.4));
  static const float kAynWide = float(knob("PJ_LYRICS_AR_AYN_WIDE", 3.0));
  // An emphatic: its tongue shape this share of the way to ɑ's (the back drawn down toward the throat's wall).
  static const float kEmph = float(knob("PJ_LYRICS_AR_EMPH", 0.5));
  // The a of Egypt and the Levant beside plain consonants: this share of the way to æ. The same a beside a back
  // consonant (kh gh r, the classical q): this share of the way to ɑ.
  static const float kFront = float(knob("PJ_LYRICS_AR_A_FRONT", 0.4)), kHalfDark = float(knob("PJ_LYRICS_AR_A_BACK", 0.5));
  static const float kUvularX = float(knob("PJ_LYRICS_AR_Q_X", 0.54));
  static const float kTrillMs = float(knob("PJ_LYRICS_TRILL_MS", 80));
  Sound s;
  auto base = [&](const char* i) { *ipa = i; return baseSound(i, &s); };
  auto emph = [&](const char* i, const char* shown) {
    if (!baseSound(i, &s)) return false;
    s.shape.shapeAs = as(P::AA);
    s.shape.shapeMix = kEmph;
    *ipa = shown;
    return true;
  };
  bool ok = false;
  if (g.vowel) {
    switch (g.s) {
      case 'a':
        if (g.dark == 2) ok = base("\xc9\x91");                                   // ɑ
        else {
          ok = base("a");
          if (g.dark == 1) { s.shape.shapeAs = as(P::AA); s.shape.shapeMix = kHalfDark; *ipa = "a\xcc\xa0"; }       // a̠
          else if (g.dark == 0 && dia != kFus && kFront > 0) { s.shape.shapeAs = as(P::AE); s.shape.shapeMix = kFront; *ipa = "a\xcc\x9f"; }  // a̟
        }
        break;
      case 'i':
        ok = base(g.lng ? "i" : "\xc9\xaa");                                      // i, ɪ
        if (ok && g.dark == 2) { s.shape.shapeAs = as(P::Schwa); s.shape.shapeMix = 0.3f; *ipa += "\xcc\xa0"; }
        break;
      case 'u':
        ok = base(g.lng ? "u" : "\xca\x8a");                                      // u, ʊ
        if (ok && g.dark == 2) { s.shape.shapeAs = as(P::O); s.shape.shapeMix = 0.3f; *ipa += "\xcc\x9e"; }
        break;
      case 'e': ok = base("e"); break;
      case 'o': ok = base("o"); break;
      default: break;
    }
    if (ok && g.lng) *ipa += "\xcb\x90";
    if (ok) *out = s;
    return ok;
  }
  switch (g.s) {
    case 'b': ok = base("b"); break;
    case 'p': ok = base("p"); break;
    case 't': ok = base("t"); break;
    case 'd': ok = base("d"); break;
    case 'k': ok = base("k"); break;
    case 'g': ok = base("\xc9\xa1"); break;
    case 'f': ok = base("f"); break;
    case 's': ok = base("s"); break;
    case 'z': ok = base("z"); break;
    case 'c': ok = base("\xca\x83"); break;
    case 'j': ok = base("\xca\x92"); break;
    case 'J': ok = base("\xca\xa4"); break;
    case 'm': ok = base("m"); break;
    case 'n': ok = base("n"); break;
    case 'l': ok = base("l"); break;
    case 'L': ok = emph("l", "l\xcb\xa4"); break;
    case 'r':
      if (trilled) { ok = base("r"); if (ok && kTrillMs > 0) s.shape.ms = kTrillMs; }
      else ok = base("\xc9\xbe");
      break;
    case 'w': ok = base("w"); break;
    case 'y': ok = base("j"); break;
    case 'h': ok = base("h"); break;
    case 'x': ok = base("x"); break;
    case 'G': ok = base("\xc9\xa3"); break;
    case 'v': ok = base("\xce\xb8"); break;
    case 'V': ok = base("\xc3\xb0"); break;
    case 'S': ok = emph("s", "s\xcb\xa4"); break;
    case 'D': ok = emph("d", "d\xcb\xa4"); break;
    case 'T': ok = emph("t", "t\xcb\xa4"); break;
    case 'Z': ok = dia == kFus ? emph("\xc3\xb0", "\xc3\xb0\xcb\xa4") : emph("z", "z\xcb\xa4"); break;
    case 'Q':  // (q: k's closure at the uvula, the tongue's back low)
      ok = baseSound("k", &s);
      s.shape.place = kUvularX;
      s.shape.shapeAs = as(P::AA);
      *ipa = "q";
      break;
    case 'H':  // (the deep h: the velar fricative's hiss made low in the throat, in ɑ's shape)
      ok = baseSound("x", &s);
      s.shape.place = kPharX;
      s.shape.shapeAs = as(P::AA);
      s.shape.shapeMix = 1;
      s.shape.level = kPharHLevel;
      *ipa = "\xc4\xa7";
      break;
    case '3':  // (the ayn: the same narrowing voiced and wide, hardly a hiss)
      ok = baseSound("\xc9\xa3", &s);
      s.shape.place = kPharX;
      s.shape.shapeAs = as(P::AA);
      s.shape.shapeMix = 1;
      s.shape.acScale = kAynWide;
      s.shape.level = kAynLevel;
      *ipa = "\xca\x95";
      break;
    case '2':  // (the hamza: the folds shut for a moment)
      s = Sound{P::Stop, puhuja::Synth::Shape(), false, 0, false};
      *ipa = "\xca\x94";
      ok = true;
      break;
    default: break;
  }
  if (ok) *out = s;
  return ok;
}

void sounds(const std::vector<Seg>& from, Dialect dia, const Seg* before, const Seg* after, std::vector<P>* ph, std::vector<puhuja::Synth::Shape>* art, std::string* ipa) {
  for (size_t k = 0; k < from.size(); ++k) {
    const Seg* prev = k > 0 ? &from[k - 1] : before;
    const Seg* next = k + 1 < from.size() ? &from[k + 1] : after;
    const bool trilled = from[k].s == 'r' && ((prev && prev->s == 'r') || (next && next->s == 'r'));
    Sound s;
    std::string i;
    if (!soundOf(from[k], dia, trilled, &s, &i)) continue;
    ph->push_back(s.ph);
    art->push_back(s.shape);
    *ipa += i;
  }
}

std::string& hint() {
  static std::string h;
  return h;
}

std::string lowAscii(const std::string& s) {
  std::string o;
  for (char c : s) o += char(std::tolower((unsigned char)c));
  return o;
}

bool hasScript(const std::vector<std::string>& texts, int* marks) {
  int letters = 0, m = 0;
  for (const std::string& t : texts)
    for (char32_t c : decode(t)) { letters += arLetter(c); m += arMark(c) && c != 0x651; }
  if (marks) *marks = m;
  return letters > 0;
}

// The words of romanised texts: the pieces joined, lower case, the apostrophes plain.
std::vector<std::string> romanWords(const std::vector<std::string>& texts) {
  std::vector<std::string> out(1);
  for (const std::string& t : texts) {
    const U u = decode(t);
    bool goesOn = !u.empty() && u.back() == '-';
    for (char32_t c : u) {
      if (c == ' ' || c == '_' || c == 0xa0 || c == 0x203f) { if (!out.back().empty()) out.emplace_back(); continue; }
      if (c >= 'A' && c <= 'Z') c += 32;
      if (romanApostrophe(c)) c = '\'';
      if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '\'') out.back() += char(c);
    }
    if (!goesOn && !out.back().empty()) out.emplace_back();
  }
  if (out.back().empty()) out.pop_back();
  return out;
}

Dialect chooseDialect(const std::vector<std::string>& texts, std::string* why) {
  if (const char* e = std::getenv("PJ_LYRICS_AR_DIALECT")) {
    const std::string d = e;
    if (why) *why = "PJ_LYRICS_AR_DIALECT";
    if (d == "fus" || d == "fusha" || d == "msa") return kFus;
    if (d == "lev") return kLev;
    if (d == "eg") return kEg;
  }
  const std::string h = lowAscii(hint());
  for (const char* k : {"muwashshah", "muwashah", "mouachah", "muwassah", "qasida", "andalus", "\xd9\x85\xd9\x88\xd8\xb4\xd8\xad", "\xd9\x82\xd8\xb5\xd9\x8a\xd8\xaf"})
    if (h.find(k) != std::string::npos) { if (why) *why = std::string("\"") + k + "\" in the score's names: the classical language"; return kFus; }
  for (const char* k : {"fairuz", "fairouz", "feiruz", "leban", "syria", "levant", "dabke", "rahbani"})
    if (h.find(k) != std::string::npos) { if (why) *why = std::string("\"") + k + "\" in the score's names: the Levant's"; return kLev; }
  int marks = 0;
  if (hasScript(texts, &marks)) {
    if (marks >= 3) { if (why) *why = "a text with its vowel marks: the classical language"; return kFus; }
    const std::string all = [&] { std::string a; for (const std::string& t : texts) a += encode(bareOf(decode(t))) + " "; return a; }();
    if (all.find("\xd9\x8a\xd8\xaa\xd8\xab\xd9\x86") != std::string::npos) { if (why) *why = "a muwashshah's words: the classical language"; return kFus; }
  } else {
    for (const std::string& w : romanWords(texts)) {
      if (w == "yatathanna" || w == "amrun" || w.find("th") != std::string::npos || w.find("dh") != std::string::npos) {
        if (why) *why = "\"" + w + "\": the classical language";
        return kFus;
      }
    }
  }
  if (why) *why = "the tarab repertoire's Egyptian by default";
  return kEg;
}

LyricLang langOf(Dialect d) { return d == kFus ? LyricLang::kArabicFusha : d == kLev ? LyricLang::kArabicLevantine : LyricLang::kArabic; }

}  // namespace

bool lyricArabic(LyricLang l) { return l == LyricLang::kArabic || l == LyricLang::kArabicFusha || l == LyricLang::kArabicLevantine; }

void setArabicScoreHint(const std::string& about) { hint() = about; }

bool arabicHasLetters(const std::string& text) {
  for (char32_t c : decode(text))
    if (arLetter(c)) return true;
  return false;
}

int arabicLayaliWord(const std::string& text) {
  const U u = decode(text);
  bool script = false;
  for (char32_t c : u) script = script || arLetter(c);
  if (script) {
    const std::string b = encode(bareOf(u));
    for (const char* k : {"ليل", "ليلي", "عين", "عيني", "امان", "اه", "لي", "عي"})
      if (b == k) return 2;
    for (const char* k : {"يا", "ني", "ل", "ن"})
      if (b == k) return 1;
    return 0;
  }
  std::string w;
  for (char32_t c : u) {
    if (c >= 'A' && c <= 'Z') c += 32;
    if ((c >= 'a' && c <= 'z') || c == '3') w += char(c);
  }
  for (const char* k : {"leil", "lel", "layl", "leyl", "lei", "lay", "ley", "leili", "leily", "layli", "ein", "3ein", "ain", "ayn", "3ayn", "3en", "ei", "3ei",
                        "eini", "einy", "ayni", "3eini", "aman", "ah", "aah"})
    if (w == k) return 2;
  for (const char* k : {"ya", "yaa", "li", "ly", "ni", "ny"})
    if (w == k) return 1;
  return 0;
}

bool arabicGuess(const std::vector<std::string>& texts, LyricLang* lang) {
  bool is = hasScript(texts, nullptr);
  if (!is) {
    static const std::set<std::string> strong = {"habibi", "habibti", "habeebi", "habiby", "leil", "layl", "leili", "leily", "layli", "'ein", "'eini", "'ain", "'ayn",
                                                 "albi", "qalbi", "alby", "inta", "enta", "inti", "yalla", "allah", "yatathanna", "hobb", "hubbi", "omri", "'omri",
                                                 "rouhi", "hayati", "layali", "ghusoon", "lamma", "bahebbak", "bahibbak", "mawwal", "amrun", "'ala", "wallah", "inshallah"};
    static const std::set<std::string> weak = {"ya", "ana", "wa", "fi", "min", "ala", "bada", "aman", "ein", "eini"};
    int s = 0, w = 0;
    for (const std::string& x : romanWords(texts)) {
      bool digit = false, letter = false;
      for (char c : x) { digit = digit || c == '2' || c == '3' || c == '5' || c == '7' || c == '9'; letter = letter || (c >= 'a' && c <= 'z'); }
      if (strong.count(x) || (digit && letter && x.size() >= 3)) ++s;
      else if (weak.count(x)) ++w;
    }
    is = s >= 2 || (s >= 1 && s + w >= 3);
  }
  if (is && lang) *lang = langOf(chooseDialect(texts, nullptr));
  return is;
}

bool lyricArabicByCode(const std::string& code, const std::vector<std::string>& texts, LyricLang* lang) {
  const std::string c = lowAscii(code);
  if (c == "ar") { *lang = langOf(chooseDialect(texts, nullptr)); return true; }
  if (c == "ar-eg" || c == "arz") { *lang = LyricLang::kArabic; return true; }
  if (c == "ar-fus" || c == "ar-msa" || c == "ar-sa" || c == "arb") { *lang = LyricLang::kArabicFusha; return true; }
  if (c == "ar-lev" || c == "ar-lb" || c == "ar-sy" || c == "apc") { *lang = LyricLang::kArabicLevantine; return true; }
  return false;
}

std::string arabicWhy(const std::vector<std::string>& texts, LyricLang lang) {
  std::string why;
  const Dialect d = chooseDialect(texts, &why);
  if (langOf(d) != lang) why = "asked";
  return why;
}

void arabicSetup(LyricLang, puhuja::Synth& synth) {
  if (const puhuja::Language* L = puhuja::findLanguage("fr")) puhuja::languageSetup(*L, synth);  // (a clear l; p t k without a strong breath puff)
  synth.setIpaReadings({});  // (not the close e, o, ø of French)
  synth.setIpaIberian(true);  // (the one tap of r)
}

std::vector<LyricSyl> arabicSyllables(const std::vector<std::string>& texts, LyricLang lang) {
  const Dialect dia = dialectOf(lang);
  // The words: each one's written pieces, the notes they are on, and whether the line stops after it.
  struct Word {
    std::vector<U> piece;
    std::vector<size_t> note;
    bool breakAfter = false;
    bool script = false;
  };
  std::vector<Word> words;
  {
    Word cur;
    auto flush = [&]() {
      if (!cur.piece.empty()) words.push_back(cur);
      cur = Word();
    };
    for (size_t i = 0; i < texts.size(); ++i) {
      std::vector<U> parts(1);
      for (char32_t c : decode(texts[i])) {
        if (c == '_' || c == 0x203f || c == ' ' || c == 0xa0) parts.emplace_back();
        else parts.back().push_back(c);
      }
      for (size_t pc = 0; pc < parts.size(); ++pc) {
        const U& p = parts[pc];
        const bool goesOn = pc + 1 == parts.size() && !p.empty() && p.back() == '-';
        U l;
        bool stop = false, script = false;
        for (char32_t c : p) {
          if (arLetter(c) || arMark(c)) { l.push_back(c); script = true; }
          else if (romanChar(c)) l.push_back(c);
          else if (c == ',' || c == ';' || c == ':' || c == '.' || c == '!' || c == '?' || c == 0x60c || c == 0x61b || c == 0x61f) stop = true;
        }
        if (l.empty()) continue;
        cur.piece.push_back(l);
        cur.note.push_back(i);
        cur.script = cur.script || script;
        if (stop) cur.breakAfter = true;
        if (!goesOn) flush();
      }
    }
    flush();
  }
  if (!words.empty()) words.back().breakAfter = true;
  // Each word's strict sounds.
  std::vector<WordIn> in(words.size());
  for (size_t wi = 0; wi < words.size(); ++wi) {
    U w, joined;
    for (const U& p : words[wi].piece) {
      w += p;
      // (the same letter ending one piece and beginning the next, with no mark between: once)
      size_t from = 0;
      if (!joined.empty() && !p.empty() && arLetter(p[0]) && joined.back() == p[0]) from = 1;
      joined += p.substr(from);
    }
    in[wi].script = words[wi].script;
    in[wi].strict = words[wi].script ? scriptToStrict(w, joined, dia, &in[wi].article) : romanToStrict(w, &in[wi].article);
  }
  static const std::set<std::string> lightWords = {"yA", "wa", "wi", "fI", "min", "3ala", "3alA", "bi", "li", "lA", "mA", "2ila", "2ilA", "law", "2an", "2in", "fa", "ka", "3an", "ma3a", "lI"};
  std::vector<std::vector<Syl>> onNote(texts.size());
  std::vector<std::pair<size_t, size_t>> lastSylAt;  // (the note and the place in it of the syllable sung last)
  bool prevVowel = false, phraseStart = true;
  for (size_t wi = 0; wi < words.size(); ++wi) {
    const Word& wd = words[wi];
    const bool nextArticle = wi + 1 < words.size() && !wd.breakAfter && (in[wi + 1].article || in[wi + 1].strict.find('^') != std::string::npos);
    std::vector<Seg> segs = say(in[wi].strict, dia, wd.breakAfter, nextArticle);
    std::vector<Syl> ys = syllabify(segs);
    const size_t pieces = wd.piece.size();
    // (how many syllables each written piece holds)
    std::vector<int> count(pieces, 0);
    int sum = 0;
    for (size_t k = 0; k < pieces; ++k) { count[k] = wd.script ? scriptCount(wd.piece[k]) : romanCount(wd.piece[k]); sum += count[k]; }
    // (the article after a word in the same breath: its hamza not said; after a vowel, when it has no note of its
    // own, its vowel neither: the l closes the syllable before)
    if (in[wi].article && !phraseStart && !segs.empty() && segs[0].s == '2') {
      segs.erase(segs.begin());
      if (prevVowel && ys.size() > pieces && !segs.empty() && segs[0].vowel) segs.erase(segs.begin());
      ys = syllabify(segs);
    }
    // (more spoken syllables than written ones, the word ending in a short open syllable: its pausal form)
    if (ys.size() > pieces && ys.size() >= 2 && wd.breakAfter && ys.back().coda.empty() && !ys.back().nuc.empty() && !ys.back().nuc[0].lng && in[wi].script) {
      segs.pop_back();
      ys = syllabify(segs);
    }
    if (ys.empty()) continue;
    stress(&ys, dia);
    const bool light = ys.size() == 1 && lightWords.count(in[wi].strict) > 0;
    ys.front().wordStart = true;
    ys.back().wordEnd = true;
    for (Syl& y : ys) y.light = light;
    // (an article's l before the word's own consonant with no vowel of its own: into the syllable before)
    if (ys[0].nuc.empty() || (ys[0].onset.size() >= 2 && !lastSylAt.empty() && prevVowel && !phraseStart)) {
      if (!lastSylAt.empty() && !ys[0].onset.empty() && !ys[0].nuc.empty()) {
        Syl& before = onNote[lastSylAt.back().first][lastSylAt.back().second];
        before.coda.push_back(ys[0].onset.front());
        ys[0].onset.erase(ys[0].onset.begin());
      }
    }
    const int n = int(ys.size());
    if (sum != n || std::any_of(count.begin(), count.end(), [](int c) { return c == 0; })) {
      // (one each, the rest on the last piece; fewer than pieces: the first ones)
      for (size_t k = 0; k < pieces; ++k) count[k] = int(k) < n ? 1 : 0;
      if (n > int(pieces)) count[pieces - 1] += n - int(pieces);
    }
    int at = 0;
    for (size_t k = 0; k < pieces; ++k) {
      if (count[k] == 0) {  // (a piece with no syllable left: it goes on with the vowel before)
        // (and takes its closing consonants along, sung where the vowel ends: "le-il" is leː, eːl)
        Syl y;
        y.nuc = ys.back().nuc;
        if (!lastSylAt.empty()) {
          Syl& from = onNote[lastSylAt.back().first][lastSylAt.back().second];
          y.coda = from.coda, y.wordEnd = from.wordEnd;
          from.coda.clear(), from.wordEnd = false;
        }
        onNote[wd.note[k]].push_back(y);
        lastSylAt.push_back({wd.note[k], onNote[wd.note[k]].size() - 1});
        continue;
      }
      std::vector<Syl> mine(ys.begin() + at, ys.begin() + at + count[k]);
      at += count[k];
      onNote[wd.note[k]].push_back(squeeze(mine));
      lastSylAt.push_back({wd.note[k], onNote[wd.note[k]].size() - 1});
    }
    prevVowel = ys.back().coda.empty();
    phraseStart = wd.breakAfter;
  }
  std::vector<LyricSyl> done(texts.size());
  std::string trace;
  // (a doubled consonant begun in the syllable before: its neighbours, for the r's trill)
  for (size_t i = 0; i < texts.size(); ++i) {
    done[i].text = texts[i];
    if (onNote[i].empty()) {
      done[i].nucleus = {P::Schwa};
      continue;
    }
    const Syl y = squeeze(onNote[i]);
    // (the consonant on the other side of a syllable's edge)
    const Seg* before = nullptr;
    const Seg* after = nullptr;
    for (size_t k = i; k-- > 0;)
      if (!onNote[k].empty()) { const Syl& b = onNote[k].back(); if (!b.coda.empty()) before = &b.coda.back(); break; }
    for (size_t k = i + 1; k < texts.size(); ++k)
      if (!onNote[k].empty()) { const Syl& a = onNote[k].front(); if (!a.onset.empty()) after = &a.onset.front(); break; }
    LyricSyl l;
    std::string ipa = y.stressed && !y.light ? "\xcb\x88" : "";
    sounds(y.onset, dia, y.wordStart ? nullptr : before, nullptr, &l.onset, &l.onsetArt, &ipa);
    sounds(y.nuc, dia, nullptr, nullptr, &l.nucleus, &l.nucleusArt, &ipa);
    sounds(y.coda, dia, nullptr, y.wordEnd ? nullptr : after, &l.coda, &l.codaArt, &ipa);
    if (l.nucleus.empty()) {
      l.nucleus = {P::Schwa};
      l.nucleusArt = {puhuja::Synth::Shape()};
    }
    l.wordStart = y.wordStart;
    l.wordEnd = y.wordEnd;
    l.stressed = y.stressed && !y.light;
    l.light = y.light;
    l.text = texts[i];
    done[i] = l;
    trace += (y.wordStart ? " " : ".") + ipa + (y.squeezed ? "(squeezed)" : "");
  }
  static const bool kTrace = knob("PJ_LYRICS_TRACE", 0) > 0;
  if (kTrace) std::fprintf(stderr, "lyrics %s:%s\n", dia == kFus ? "ar-fus" : dia == kLev ? "ar-lev" : "ar-eg", trace.c_str());
  return done;
}

}  // namespace pajupilli
