// Russian and Church Slavonic words for the singer: see lyrics_russian.h.
#include "lyrics_russian.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <vector>

#include "knob.h"
#include "puhuja/langreader.h"

namespace pajupilli {
namespace {

using P = puhuja::Ph;
using U = std::u32string;
using Sound = puhuja::Synth::Sound;

// --- Letters.
U decodeRaw(const std::string& s) {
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

char32_t lower(char32_t v) {
  if (v < 0x80) return char32_t(std::tolower(int(v)));
  if (v >= 0xc0 && v <= 0xde && v != 0xd7) return v + 0x20;            // (Latin-1 capitals)
  if (v >= 0x410 && v <= 0x42f) return v + 0x20;                        // (А .. Я)
  if (v >= 0x400 && v <= 0x40f) return v + 0x50;                        // (Ё, І ...)
  if (v >= 0x460 && v <= 0x481 && !(v & 1)) return v + 1;               // (Ѡ Ѣ Ѧ Ѳ Ѵ ...)
  if (v == 0x10c || v == 0x160 || v == 0x17d || v == 0x116) return v + 1;  // (Č Š Ž Ė)
  return v;
}

U decode(const std::string& s) {
  U out = decodeRaw(s);
  for (char32_t& c : out) c = lower(c);
  return out;
}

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

bool cyr(char32_t c) { return (c >= 0x430 && c <= 0x44f) || c == 0x451 || c == 0x456 || c == 0x463 || c == 0x461 || c == 0x467 || c == 0x475 || c == 0x473 || c == 0x455 || c == 0x450 || c == 0x45d; }
bool latinLetter(char32_t c) { return (c >= 'a' && c <= 'z') || c == 0x10d || c == 0x161 || c == 0x17e || c == 0xeb || c == 0xe8 || c == 0x117; }
bool softMarkOfLatin(char32_t c) { return c == '\'' || c == 0x2019 || c == 0x2b9 || c == 0x2bc; }
bool accent(char32_t c) { return c == 0x301 || c == 0x300 || c == 0x311 || c == 0x341; }
bool in(char32_t c, const char32_t* set) {
  for (; *set; ++set)
    if (*set == c) return true;
  return false;
}
bool vowelLetter(char32_t c) { return in(c, U"аеёиоуыэюя"); }
bool voicedObstruent(char32_t c) { return in(c, U"бвгджз\x263"); }
bool voicelessObstruent(char32_t c) { return in(c, U"пфктшсхцчщ"); }
char32_t unvoiced(char32_t c) {
  switch (c) {
    case U'б': return U'п'; case U'в': return U'ф'; case U'г': return U'к'; case U'д': return U'т';
    case U'ж': return U'ш'; case U'з': return U'с'; case 0x263: return U'х'; default: return c;
  }
}
char32_t voiced(char32_t c) {
  switch (c) {
    case U'п': return U'б'; case U'ф': return U'в'; case U'к': return U'г'; case U'т': return U'д';
    case U'ш': return U'ж'; case U'с': return U'з'; default: return c;
  }
}

bool endsWith(const U& w, const char32_t* t) {
  const U e = t;
  return w.size() >= e.size() && w.compare(w.size() - e.size(), e.size(), e) == 0;
}
bool startsWith(const U& w, const char32_t* t) {
  const U e = t;
  return w.compare(0, e.size(), e) == 0;
}

// --- A transliteration into Cyrillic letters: the singer's (zh kh ts ch sh shch ya yu yo ye, y for ы and й, ' for
// ь) and the scholar's (č š ž c j ʹ). from: each written letter's place (its syllable by it); the result's letters
// keep the place of the first letter they came from.
void toCyrillic(const U& w, const std::vector<int>& from, U* out, std::vector<int>* outFrom) {
  auto isV = [](char32_t c) { return in(c, U"aeiouyëèė"); };
  for (size_t i = 0; i < w.size();) {
    auto at = [&](size_t k) { return i + k < w.size() ? w[i + k] : char32_t(0); };
    auto has = [&](const char32_t* t) {
      const U e = t;
      return w.compare(i, e.size(), e) == 0;
    };
    const char32_t prev = out->empty() ? 0 : out->back();
    const bool afterVowel = prev && vowelLetter(prev), start = out->empty();
    U put;
    size_t used = 1;
    if (has(U"shch") || has(U"štš")) put = U"щ", used = has(U"shch") ? 4 : 3;
    else if (has(U"sch")) put = U"сч", used = 3;  // (read on as щ)
    else if (has(U"šč")) put = U"щ", used = 2;
    else if (has(U"zh")) put = U"ж", used = 2;
    else if (has(U"kh")) put = U"х", used = 2;
    else if (has(U"ch")) put = U"ч", used = 2;
    else if (has(U"sh")) put = U"ш", used = 2;
    else if (has(U"ts") || has(U"tz")) put = U"ц", used = 2;
    else if (has(U"ya") || has(U"ja")) put = U"я", used = 2;
    else if (has(U"yu") || has(U"ju")) put = U"ю", used = 2;
    else if (has(U"yo") || has(U"jo")) put = U"ё", used = 2;
    else if (has(U"ye") || has(U"je")) put = U"е", used = 2;
    else if (has(U"ia") && !start && !afterVowel && i + 2 == w.size()) put = U"ия", used = 2;  // (Mariia, Rossiia as -ia)
    else if (has(U"iy") || has(U"ij")) put = U"ий", used = 2;
    else if (has(U"yy") || has(U"yj")) put = U"ый", used = 2;
    else {
      switch (w[i]) {
        case 'a': put = U"а"; break;
        case 'b': put = U"б"; break;
        case 'v': case 'w': put = U"в"; break;
        case 'g': put = U"г"; break;
        case 'd': put = U"д"; break;
        // (e: е after a consonant, э at a word's beginning; after a vowel the Cyrillic е, "moe" моё's kind is rare)
        case 'e': put = start ? U"э" : U"е"; break;
        case 0xeb: put = U"ё"; break;
        case 0xe8: case 0x117: put = U"э"; break;
        case 0x17e: put = U"ж"; break;
        case 'z': put = U"з"; break;
        case 'i': put = afterVowel && !isV(at(1)) ? U"й" : U"и"; break;  // ("moi", "pomilui": й)
        case 'j': put = U"й"; break;
        case 'y': put = afterVowel || start || isV(at(1)) ? U"й" : U"ы"; break;
        case 'k': case 'q': put = U"к"; break;
        case 'l': put = U"л"; break;
        case 'm': put = U"м"; break;
        case 'n': put = U"н"; break;
        case 'o': put = U"о"; break;
        case 'p': put = U"п"; break;
        case 'r': put = U"р"; break;
        case 's': put = U"с"; break;
        case 't': put = U"т"; break;
        case 'u': put = U"у"; break;
        case 'f': put = U"ф"; break;
        case 'h': case 'x': put = U"х"; break;
        case 'c': put = U"ц"; break;
        case 0x10d: put = U"ч"; break;
        case 0x161: put = U"ш"; break;
        case '"': case 0x2ba: put = U"ъ"; break;
        default:
          if (softMarkOfLatin(w[i])) put = U"ь";
          break;
      }
    }
    for (char32_t c : put) {
      out->push_back(c);
      outFrom->push_back(from[vowelLetter(c) ? i : i + used - 1]);  // ("yesh-cho": the щ begins the second syllable)
    }
    i += used;
  }
}

// --- The stress of the repertoire's words: the mark after the stressed vowel. Church Slavonic's and Russian's
// together (where the two differ, the form's own spelling tells them apart: святаго, небеснаго).
const char* const kStress =
    // (the liturgy and the vigil)
    "коне'чно ску'чно наро'чно "
    "богоро'дице богоро'дицу де'во ра'дуйся благода'тная мари'е госпо'дь тобо'ю благослове'нна благослове'н жена'х "
    "пло'д чре'ва твоего' я'ко спа'са родила' еси' ду'ш на'ших го'споди поми'луй сла'ва отцу' сы'ну свято'му ду'ху "
    "ны'не при'сно ве'ки веко'в ами'нь аллилу'ия аллилу'иа тебе' пое'м благослови'м благодари'м мо'лим мо'лимся "
    "бо'же бо'г бо'га бо'гу на'ш о'тче и'же небесе'х святи'тся и'мя твое' прии'дет ца'рствие бу'дет во'ля твоя' "
    "небеси' земли' хле'б насу'щный да'ждь на'м дне'сь оста'ви до'лги на'ша оставля'ем должнико'м на'шим введи' "
    "на'с искуше'ние изба'ви лука'ваго херуви'мы херуви'м та'йно образу'юще животворя'щей тро'ице трисвяту'ю "
    "пе'снь припева'юще вся'кое жите'йское отложи'м попече'ние царя' все'х поды'мем а'нгельскими неви'димо "
    "дориноси'ма чи'нми све'те ти'хий святы'я сла'вы безсме'ртнаго бессме'ртнаго отца' небе'снаго свята'го "
    "блаже'ннаго иису'се христе' прише'дше за'пад со'лнца ви'девше све'т вече'рний сы'на ду'ха досто'ин времена' "
    "пе'т бы'ти гла'сы преподо'бными сы'не бо'жий живо'т дая'й те'мже ми'р тя' сла'вит отпуща'еши раба' влады'ко "
    "глаго'лу твоему' ми'ром ви'деста о'чи мои' спасе'ние е'же угото'вал лице'м люде'й открове'ние язы'ков сла'ву "
    "твои'х изра'иля хвали'те госпо'дне рабы' го'спода сио'на живы'й иерусали'ме испове'дайтеся бла'г ве'к "
    "ми'лость ми'лости ми'лостив его' небе'сному небе'сный досто'йно е'сть вои'стину блажи'ти присноблаже'нную "
    "пренепоро'чную ма'терь честне'йшую сла'внейшую сравне'ния серафи'м истле'ния сло'ва ро'ждшую су'щую велича'ем "
    "христо'с воскре'се ме'ртвых сме'ртию сме'рть попра'в су'щим гробе'х дарова'в свя'тый кре'пкий безсме'ртный "
    "бессме'ртный душе' моя' блаже'н му'ж воскресе'ние христо'во покло'нимся взбра'нной воево'де победи'тельная "
    "ве'рую еди'наго вседержи'теля творца' не'бу спаси' сохрани' ми'ра же'ртву хвале'ния царю' уте'шителю ду'ше "
    "и'стины благослови' свя'т свята'я святы'й святу'ю ве'чная па'мять упоко'й со святы'ми поко'й христо'са "
    // (the romances and the songs)
    "не'т то'лько то'т кто' зна'л свида'нья жа'жду ка'к страда'л стра'жду гляжу' вда'ль си'л ту'скнет о'ко а'х "
    "меня' люби'л вся' гру'дь гори'т зво'н мно'го ду'м наво'дит о'н ю'ных дня'х краю' родно'м где' о'тчий до'м "
    "навсегда' простя'сь та'м слу'шал после'дний ра'з кали'нка сосно'ю спа'ть положи'те вы' саду' я'года мали'нка "
    "люблю' любо'вь любви' се'рдце се'рдца душа' ду'шу но'чь но'чи де'нь со'лнце не'бо мо'ре ми'лый ми'лая мо'й "
    "тво'й тебя' мне' она' они' оно' и'х бы'л была' бы'ло все' э'то когда' тогда' всегда' никогда' о'чень "
    "хорошо' молоко' но'вого жи'знь жи'зни сча'стье ра'дость пе'сня пе'сни пе'сню ве'тер ве'чер у'тро весна' "
    "зима' ле'то о'сень цветы' ро'за солове'й луна' звезда' глаза' ру'ки по'ле ле'с река' во'лга доро'га "
    "ро'дина росси'я ма'ть оте'ц дру'г бра'т сестра' де'вушка краса'вица молодо'й молода'я си'ний бе'лый "
    "кра'сный по'мню чу'дное мгнове'нье пе'редо мно'й яви'лась виде'нье ге'ний чи'стой красоты' по'й гру'зии "
    "печа'льной сире'нь зде'сь одино'ко опя'ть сно'ва одна' оди'н хочу' могу' зна'ю ве'рю жду' приди' прости' "
    "проща'й за'втра сего'дня вчера' тепе'рь уже' то'же та'кже и'ли е'сли что'бы пото'м по'сле пе'ред ме'жду "
    "че'рез о'коло во'зле кро'ме вме'сте ско'ро до'лго ти'хо гро'мко далеко' бли'зко высоко' глубоко' сно'м "
    "слова' сло'во го'лос го'лосом ти'хо мечты' мечта' тоска' печа'ль го'ре судьба' во'ля сво'й свое' свое'й "
    "твое'й мое'й мои'х твои' тобо'й собо'й одно'й опя'ть оди'н лю'ди све'т светла' тишина' мину'ту ве'сь "
    "красо'ю весно'ю поро'ю ты' мы' я' до'ма домо'й степь круго'м пу'ть далёк ямщи'к замерза'л "
    "ещо' здра'вствуй здра'вствуйте же'нщина часы' жена' мо'жет бы'ть соловьи' люби'ла люби'ть забы'ть забы'л мечта'л "
    "спроси'ть сказа'ть сказа'л уста'ла уста'л слеза' о'блако ту'чи во'лны берега' бе'рег о'зеро ве'чно на'до "
    "мо'жно нельзя' пока' зате'м почему' заче'м отку'да куда' туда' сюда' наза'д вперёд домо'й одна'жды";

const std::map<U, int>& stressList() {
  static const std::map<U, int> m = [] {
    std::map<U, int> out;
    U word;
    int vowels = 0, at = -1;
    auto flush = [&]() {
      if (!word.empty() && at >= 0) out.emplace(word, at);
      word.clear();
      vowels = 0, at = -1;
    };
    for (char32_t c : decode(kStress)) {
      if (c == ' ') flush();
      else if (c == '\'') at = vowels - 1;
      else {
        word.push_back(c);
        if (vowelLetter(c)) ++vowels;
      }
    }
    flush();
    return out;
  }();
  return m;
}

std::set<U> wordSet(const char* ws) {
  std::set<U> out;
  U word;
  for (char32_t c : decode(std::string(ws) + " ")) {
    if (c != ' ') { word.push_back(c); continue; }
    if (!word.empty()) out.insert(word);
    word.clear();
  }
  return out;
}

// The words without a stress of their own (prepositions, conjunctions, particles): sung lightly, leaning on the
// next word.
const std::set<U>& lightWords() {
  static const std::set<U> s = wordSet("и в во на не но с со к ко у о об от по за из до же ли бы а да ни для без под над при про то");
  return s;
}
// ... those of them whose last consonant takes its voice from the next word's first sound.
const std::set<U>& prepositions() {
  static const std::set<U> s = wordSet("в с к от из об без под над перед через");
  return s;
}

// --- One sound of a word.
struct Unit {
  char32_t c = 0;        // a consonant's letter (after the voicing: the sound's), a vowel's plain letter а о у э и ы
  int at = 0;            // the written letter it came from
  bool vowel = false;
  bool soft = false;     // a consonant: palatalised
  bool iot = false;      // a vowel with j before it (я ю е ё at a word's start, after a vowel, after ь ъ)
  bool glide = false;    // й after a vowel
  bool stressed = false;
  bool afterSoft = false;
  bool dead = false;     // a letter not sounded
  std::string ipa;       // a vowel's sound
};

struct Seg {
  std::string ipa;
  int at = 0;
  bool vowel = false, glide = false, soft = false, stressed = false;
};

struct Ctx {
  char32_t next = 0;             // the next word's first letter (0: a break, or the end)
  const std::vector<float>* w;   // each written letter's weight in the music (empty: none)
};

int reduceKnob() {
  static const int k = int(knob("PJ_LYRICS_RU_REDUCE", 1));
  return k;
}
bool churchGh() {
  static const bool k = [] {
    const char* e = std::getenv("PJ_LYRICS_CU_G");
    return e && (!std::strcmp(e, "gh") || !std::strcmp(e, "h"));
  }();
  return k;
}

// The stressed vowel of a word (its number among the vowels; -1: none): by the endings, when nothing else says.
int stressByEnding(const U& w, int n) {
  if (n <= 1) return n - 1;
  auto e = [&](const char32_t* t) { return endsWith(w, t); };
  if (n >= 3 && (e(U"ание") || e(U"ение") || e(U"ания") || e(U"ения"))) return n - 3;
  if (e(U"анье") || e(U"енье") || e(U"анья") || e(U"енья")) return n - 2;
  if (n >= 3 && (e(U"ая") || e(U"яя") || e(U"ое") || e(U"ее") || e(U"ые") || e(U"ие") || e(U"ого") || e(U"его") || e(U"аго") || e(U"яго") ||
                 e(U"ому") || e(U"ему") || e(U"ую") || e(U"юю") || e(U"ыя") || e(U"ия")))
    return n - 3;
  if (e(U"ый") || e(U"ий") || e(U"ым") || e(U"им") || e(U"ых") || e(U"их")) return n - 2;
  if (e(U"ать") || e(U"ять") || e(U"ить") || e(U"еть") || e(U"ал") || e(U"ял") || e(U"ил") || e(U"ел") || e(U"ой")) return n - 1;
  if (e(U"ала") || e(U"ила") || e(U"али") || e(U"или") || e(U"ало") || e(U"ило")) return n - 2;
  return vowelLetter(w.back()) ? n - 2 : n - 1;
}

// A word's sounds. w: its letters (Cyrillic, lower case, the accents taken out: accentAt the letter one stood on,
// -1 none). how: what decided the stress, for the trace ('m' a mark, 'l' the list, 'b' the music, 'e' the endings).
std::vector<Seg> read(const U& w, int accentAt, bool church, bool light, const Ctx& ctx, char* how) {
  const int reduce = church ? 0 : reduceKnob();
  std::vector<Unit> u;
  std::vector<int> unitOf(w.size(), -1);
  bool sep = false;
  for (size_t i = 0; i < w.size(); ++i) {
    const char32_t ch = w[i];
    Unit x;
    x.at = int(i);
    const bool first = u.empty(), afterV = !u.empty() && (u.back().vowel || u.back().glide);
    auto soften = [&]() {
      if (!u.empty() && !u.back().vowel && !u.back().glide && !in(u.back().c, U"жшц")) u.back().soft = true;
    };
    if (ch == U'ь') { soften(); sep = true; continue; }
    if (ch == U'ъ') { sep = !u.empty() && i + 1 < w.size(); continue; }
    if (vowelLetter(ch)) {
      x.vowel = true;
      const bool hardBefore = !u.empty() && in(u.back().c, U"жшц") && !u.back().vowel;
      switch (ch) {
        case U'е': x.c = U'э'; break;
        case U'ё': x.c = church ? U'э' : U'о'; x.stressed = !church; break;
        case U'ю': x.c = U'у'; break;
        case U'я': x.c = U'а'; break;
        case U'и': x.c = hardBefore ? U'ы' : U'и'; break;
        default: x.c = ch; break;
      }
      if (in(ch, U"еёюя")) {
        if (first || afterV || sep) x.iot = true;
        else soften();
      } else if (ch == U'и') {
        if (sep && !first) x.iot = true;  // (чьи, соловьи)
        else soften();
      }
    } else if (ch == U'й') {
      x.c = U'й';
      x.glide = afterV;
      x.soft = true;
    } else {
      x.c = ch;
      x.soft = in(ch, U"чщ");
    }
    sep = false;
    unitOf[i] = int(u.size());
    u.push_back(x);
  }
  // --- The words and the groups of letters with a sound of their own.
  auto unitAt = [&](size_t letter) -> Unit* { return letter < w.size() && unitOf[letter] >= 0 ? &u[size_t(unitOf[letter])] : nullptr; };
  auto each = [&](const char32_t* pat, const std::function<void(size_t)>& f) {
    const U p = pat;
    for (size_t at = w.find(p); at != U::npos; at = w.find(p, at + 1)) f(at);
  };
  auto kill = [&](size_t letter) {
    if (Unit* x = unitAt(letter)) x->dead = true;
  };
  auto set = [&](size_t letter, char32_t c, bool soft) {
    if (Unit* x = unitAt(letter)) x->c = c, x->soft = soft;
  };
  if (!church) {
    static const std::set<U> kOgo = wordSet("много немного строго дорого убого долго");
    if (w.size() > 3 && (endsWith(w, U"ого") || endsWith(w, U"его")) && !kOgo.count(w)) set(w.size() - 2, U'в', false);
    if (w == U"его" || w == U"сегодня") set(w == U"его" ? 1 : 2, U'в', false);
    if (w == U"что" || w == U"чтобы" || w == U"чтоб" || w == U"ничто") set(w.find(U'ч'), U'ш', false);
    for (const char32_t* t : {U"конечно", U"скучно", U"нарочно"})
      if (startsWith(w, t)) set(U(t).find(U"чн"), U'ш', false);
    // (-тся, -ться: a long ts, the vowel after it plain)
    for (const char32_t* t : {U"тся", U"ться"})
      if (endsWith(w, t)) {
        for (size_t at = w.size() - U(t).size(); at + 2 < w.size(); ++at) kill(at);  // (т, ь)
        set(w.size() - 2, U'ц', false);  // (the ts begins the last syllable)
      }
  }
  if (w == U"бог") set(2, U'х', false);
  if (church && churchGh() && (startsWith(w, U"господ") || startsWith(w, U"бог") || startsWith(w, U"благ") || startsWith(w, U"бож")))
    if (w != U"бог") set(w.find(U'г'), 0x263, false);
  each(U"гк", [&](size_t at) { set(at, U'х', unitAt(at + 1) && unitAt(at + 1)->soft); });
  each(U"сч", [&](size_t at) { kill(at); set(at + 1, U'щ', true); });
  each(U"зч", [&](size_t at) { kill(at); set(at + 1, U'щ', true); });
  each(U"солнц", [&](size_t at) { kill(at + 2); });
  each(U"рдц", [&](size_t at) { kill(at + 1); });
  each(U"здн", [&](size_t at) { kill(at + 1); });
  each(U"стн", [&](size_t at) { kill(at + 1); });
  each(U"стл", [&](size_t at) { kill(at + 1); });
  each(U"вств", [&](size_t at) { if (at > 0 && in(w[at - 1], U"ау")) kill(at); });  // (здравствуй, чувство)
  u.erase(std::remove_if(u.begin(), u.end(), [](const Unit& x) { return x.dead; }), u.end());
  if (u.empty()) return {};
  // --- The stress.
  std::vector<size_t> vow;
  for (size_t k = 0; k < u.size(); ++k)
    if (u[k].vowel) vow.push_back(k);
  const int n = int(vow.size());
  int st = -1;
  *how = '-';
  for (int k = 0; k < n; ++k)
    if (u[vow[size_t(k)]].stressed) st = k, *how = 'm';
  if (accentAt >= 0)
    for (int k = 0; k < n; ++k)
      if (u[vow[size_t(k)]].at == accentAt) st = k, *how = 'm';
  if (st < 0 && !light) {
    const auto it = stressList().find(w);
    if (it != stressList().end() && it->second < n) st = it->second, *how = 'l';
  }
  if (st < 0 && !light && n == 1) st = 0, *how = '1';
  if (st < 0 && !light && n > 1) {
    // (the music: the syllable on the strongest beat, when it stands out)
    static const double kBy = knob("PJ_LYRICS_RU_STRESS_MUSIC", 1), kMargin = knob("PJ_LYRICS_RU_STRESS_MARGIN", 0.12);
    int best = -1;
    float top = -1, second = -1;
    if (kBy > 0 && ctx.w && !ctx.w->empty())
      for (int k = 0; k < n; ++k) {
        const float x = (*ctx.w)[size_t(u[vow[size_t(k)]].at)];
        if (x > top) second = top, top = x, best = k;
        else if (x > second) second = x;
      }
    if (best >= 0 && top - second >= kMargin) st = best, *how = 'b';
    else st = std::clamp(stressByEnding(w, n), 0, n - 1), *how = 'e';
  }
  if (st >= 0) u[vow[size_t(st)]].stressed = true;
  // --- Soft before a soft one: с з т д н before т д н, н before ч щ (before the vowels are chosen: е is closer between
  // two soft consonants).
  {
    static const bool kAssim = knob("PJ_LYRICS_RU_SOFT_ASSIM", 1) > 0;
    for (size_t k = u.size() - 1; kAssim && k-- > 0;) {
      Unit& a = u[k];
      const Unit& b = u[k + 1];
      if (a.vowel || a.glide || b.vowel || !b.soft) continue;
      if ((in(a.c, U"сзтдн") && in(b.c, U"тдн")) || (a.c == U'н' && in(b.c, U"чщ"))) a.soft = true;
    }
  }
  // --- The vowels.
  for (size_t k = 0; k < u.size(); ++k)
    if (u[k].vowel) u[k].afterSoft = u[k].iot || (k > 0 && !u[k - 1].vowel && u[k - 1].soft);
  for (int k = 0; k < n; ++k) {
    Unit& x = u[vow[size_t(k)]];
    const size_t at = vow[size_t(k)];
    const bool final = at + 1 == u.size(), initial = at == 0 && !x.iot;
    const bool softNext = at + 1 < u.size() && !u[at + 1].vowel && u[at + 1].soft;
    // (where it stands by the stress: 0 on it, -1 just before it, -2 earlier, 1 after it; a light word leans on the
    // next word's stress: before it)
    const int pos = st < 0 ? -1 : k == st ? 0 : k == st - 1 ? -1 : k < st ? -2 : 1;
    const char* weak = reduce >= 2 ? "\xc9\x99" : "\xca\x8c";  // ə, or the sung ʌ
    switch (x.c) {
      case U'а':
        x.ipa = pos == 0 || reduce == 0 ? "a" : x.afterSoft ? (pos < 0 ? "\xc9\xaa" : weak) : (pos == -1 || initial ? "a" : weak);
        break;
      case U'о':
        // (но, то: the conjunctions keep their o)
        x.ipa = pos == 0 || reduce == 0 || (light && (w == U"но" || w == U"то")) ? "o" : x.afterSoft ? "o" : (pos == -1 || initial ? "a" : weak);
        break;
      case U'э':
        if (pos == 0) x.ipa = x.afterSoft && softNext ? "e" : "\xc9\x9b";
        else if (reduce == 0 || light || (initial && !x.afterSoft)) x.ipa = "\xc9\x9b";
        else if (pos > 0 && final) x.ipa = "\xc9\x9b";
        else x.ipa = x.afterSoft ? "\xc9\xaa" : "\xc9\xa8";
        break;
      case U'и': x.ipa = "i"; break;
      case U'ы': x.ipa = "\xc9\xa8"; break;
      default: x.ipa = "u"; break;
    }
  }
  // --- The consonants' voice: the last of a word unvoiced; a run takes its last one's (not before в).
  {
    Unit& last = u.back();
    if (!last.vowel && !last.glide) {
      const bool prep = light && prepositions().count(w) > 0;
      if (!prep || !ctx.next) last.c = unvoiced(last.c);
      else if (voicelessObstruent(ctx.next)) last.c = unvoiced(last.c);
      else if (voicedObstruent(ctx.next) && ctx.next != U'в') last.c = voiced(last.c);
    }
    for (size_t k = u.size() - 1; k-- > 0;) {
      Unit& a = u[k];
      const Unit& b = u[k + 1];
      if (a.vowel || a.glide || b.vowel || b.glide) continue;
      if (voicelessObstruent(b.c)) a.c = unvoiced(a.c);
      else if (voicedObstruent(b.c) && b.c != U'в') a.c = voiced(a.c);
    }
  }
  // --- The sounds.
  std::vector<Seg> out;
  for (size_t k = 0; k < u.size(); ++k) {
    const Unit& x = u[k];
    Seg s;
    s.at = x.at;
    if (x.vowel) {
      if (x.iot) {
        Seg j = s;
        j.ipa = "j";
        out.push_back(j);
      }
      s.vowel = true;
      s.stressed = x.stressed;
      s.ipa = x.ipa;
      out.push_back(s);
      continue;
    }
    if (x.glide) {
      s.glide = true;
      s.ipa = "i";
      out.push_back(s);
      continue;
    }
    s.soft = x.soft;
    const bool betweenVowels = k > 0 && k + 1 < u.size() && u[k - 1].vowel && u[k + 1].vowel;
    switch (x.c) {
      case U'б': s.ipa = "b"; break;
      case U'п': s.ipa = "p"; break;
      case U'в': s.ipa = "v"; break;
      case U'ф': s.ipa = "f"; break;
      case U'г': s.ipa = "g"; break;
      case U'к': s.ipa = "k"; break;
      case U'д': s.ipa = "d"; break;
      case U'т': s.ipa = "t"; break;
      case U'ж': s.ipa = "\xca\x92"; s.soft = false; break;
      case U'ш': s.ipa = "\xca\x83"; s.soft = false; break;
      case U'з': s.ipa = "z"; break;
      case U'с': s.ipa = "s"; break;
      case U'х': s.ipa = "x"; break;
      case 0x263: s.ipa = "\xc9\xa3"; break;
      case U'ц': {  // (t and s, two sounds: as one affricate before a vowel the note came out 10 dB under its level)
        s.soft = false;
        s.ipa = "t";
        out.push_back(s);
        s.ipa = "s";
        break;
      }
      case U'ч': s.ipa = "\xca\xa7"; s.soft = true; break;
      case U'щ': s.ipa = "\xc9\x95"; s.soft = true; break;
      case U'м': s.ipa = "m"; break;
      case U'н': s.ipa = "n"; break;
      case U'л': s.ipa = "l"; break;
      case U'р': s.ipa = betweenVowels ? "\xc9\xbe" : "r"; break;
      case U'й': s.ipa = "j"; s.soft = false; break;
      default: continue;
    }
    out.push_back(s);
  }
  return out;
}

// --- The syllables.
struct Syl {
  std::vector<Seg> onset, nuc, coda;
  bool stressed = false;
  bool wordStart = true, wordEnd = true, light = false;
};

// The sounds of the IPA by puhuja's reader (the French reader's settings: p t k without a breath puff, x, the
// trilled r; setIpaIberian: ɨ and the one tap ɾ), then the Russian articulation on them.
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

unsigned char as(P p) { return static_cast<unsigned char>(1 + static_cast<int>(p)); }

// glide: the onset before a vowel that is not a front one (a o u ʌ): a soft consonant last in it lets go through a
// short j.
void sounds(const std::vector<Seg>& from, bool nucleus, bool glide, bool coda, std::vector<P>* ph, std::vector<puhuja::Synth::Shape>* art) {
  // A soft consonant: the tongue's body PJ_LYRICS_RU_SOFT (0.7) of the way into j's shape through it (heard in
  // l and the fricatives; in a stop or a nasal the closure hides it), and before a, o, u a j of
  // PJ_LYRICS_RU_SOFT_GLIDE_MS (45 ms: the off-glide the soft consonant's release makes; 0: none) at
  // PJ_LYRICS_RU_SOFT_GLIDE_LEVEL (0.8) of a j's level. PJ_LYRICS_RU_SOFT=0: plain consonants.
  static const float kSoft = float(knob("PJ_LYRICS_RU_SOFT", 0.7));
  static const float kGlideMs = float(knob("PJ_LYRICS_RU_SOFT_GLIDE_MS", 45)), kGlideLevel = float(knob("PJ_LYRICS_RU_SOFT_GLIDE_LEVEL", 0.8));
  // The soft t and d let go through a short s or z (tʲ is a little ts-like): PJ_LYRICS_RU_SOFT_T of an affricate's
  // hiss (0: a plain stop). After a vowel and before the short j only: an affricate straight before its vowel left
  // the note 10 dB under its level (measured: "ца" as one affricate; Latin's "ti" 3 dB).
  static const float kSoftT = float(knob("PJ_LYRICS_RU_SOFT_T", 0.2));
  // The hard l: the tongue's back drawn PJ_LYRICS_RU_DARK_L (0.5) of the way to ɑ's (0: a clear l).
  static const float kDarkL = float(knob("PJ_LYRICS_RU_DARK_L", 0.5));
  // щ: ʃ under i's tongue (the soft, palatal one), PJ_LYRICS_RU_SHCH_MS (130 ms) long; PJ_LYRICS_RU_SHCH_X: its
  // place, a share of the tract's length from the glottis (< 0, the default: ʃ's own). The place did not make it
  // brighter than ш in the measurements (the noise's centroid 2.6 kHz at 0.70, 3.9 at 0.82 and above, ш's own 3.9).
  static const float kShchX = float(knob("PJ_LYRICS_RU_SHCH_X", -1)), kShchMs = float(knob("PJ_LYRICS_RU_SHCH_MS", 130));
  static const float kTrillMs = float(knob("PJ_LYRICS_TRILL_MS", 80));
  for (size_t k = 0; k < from.size(); ++k) {
    const Seg& g = from[k];
    Sound s;
    std::string ipa = g.ipa;
    if (ipa == "\xc9\x95") ipa = "\xca\x83";                   // ɕ from ʃ
    if (ipa == "x" && g.soft && kSoft > 0) ipa = "\xc3\xa7";      // the soft x: ç
    if (!soundOf(ipa, &s)) continue;
    const bool softC = !g.vowel && !g.glide && g.soft && kSoft > 0;
    if (g.ipa == "\xc9\x95") {
      if (kShchX > 0) s.shape.place = kShchX;
      s.shape.shapeAs = as(P::I);
      s.shape.shapeMix = 1;
      if (kShchMs > 0) s.shape.ms = kShchMs;
    } else if (softC && kSoftT > 0 && (g.ipa == "t" || g.ipa == "d") && (coda || (glide && k + 1 == from.size()))) {
      // (the affricate alone: with another tongue shape on it too the vowel after it took that shape)
      s.shape.affricate = as(g.ipa == "t" ? P::S : P::Z);
      s.shape.affricateLen = kSoftT;
    } else if (softC && ipa != "\xc3\xa7" && g.ipa != "\xca\xa7") {
      s.shape.shapeAs = as(P::J);
      s.shape.shapeMix = kSoft;
    } else if (g.ipa == "l" && kDarkL > 0) {
      s.shape.shapeAs = as(P::AA);
      s.shape.shapeMix = kDarkL;
    }
    if (g.ipa == "r" && kTrillMs > 0) s.shape.ms = kTrillMs;
    if (nucleus && k > 0) s.shape.nonSyllabic = true;
    ph->push_back(s.ph);
    art->push_back(s.shape);
    if (glide && softC && k + 1 == from.size() && kGlideMs > 0 && g.ipa != "\xca\xa7" && g.ipa != "\xc9\x95") {
      Sound j;
      if (soundOf("j", &j)) {
        j.shape.ms = kGlideMs;
        j.shape.level *= kGlideLevel;
        ph->push_back(j.ph);
        art->push_back(j.shape);
      }
    }
  }
}

LyricSyl lyricOf(const Syl& y) {
  LyricSyl l;
  const std::string v = y.nuc.empty() ? "" : y.nuc[0].ipa;
  const bool back = v == "a" || v == "o" || v == "u" || v == "\xca\x8c" || v == "\xc9\x99";
  sounds(y.onset, false, back, false, &l.onset, &l.onsetArt);
  sounds(y.nuc, true, false, false, &l.nucleus, &l.nucleusArt);
  sounds(y.coda, false, false, true, &l.coda, &l.codaArt);
  if (l.nucleus.empty()) {  // (no vowel: the neutral one)
    l.nucleus = {P::Schwa};
    l.nucleusArt = {puhuja::Synth::Shape()};
  }
  l.wordStart = y.wordStart;
  l.wordEnd = y.wordEnd;
  l.stressed = y.stressed && !y.light;
  l.light = y.light;
  return l;
}

std::string ipaOf(const Syl& y) {
  std::string t = y.stressed ? "\xcb\x88" : "";
  auto one = [&](const Seg& s, bool second) {
    t += s.ipa + (s.soft && s.ipa != "\xc9\x95" && s.ipa != "\xca\xa7" ? "\xca\xb2" : "") + (second || s.glide ? "\xcc\xaf" : "");
  };
  for (const Seg& s : y.onset) one(s, false);
  for (size_t k = 0; k < y.nuc.size(); ++k) one(y.nuc[k], k > 0);
  for (const Seg& s : y.coda) one(s, false);
  return t;
}

// --- Which language.
struct Hint {
  std::string lang, about;
};
std::mutex& hintLock() {
  static std::mutex m;
  return m;
}
Hint& hintStore() {
  static Hint h;
  return h;
}
Hint hint() {  // (a copy: every singer of a piece sets it, perhaps at once)
  std::lock_guard<std::mutex> g(hintLock());
  return hintStore();
}

std::string lowWordsOf(const std::vector<std::string>& texts) {
  U all = U" ";
  for (const std::string& t : texts) {
    bool goesOn = false;
    for (char32_t c : decode(t)) {
      goesOn = c == '-';
      if (cyr(c) || latinLetter(c) || softMarkOfLatin(c)) all.push_back(c == 0x463 ? U'е' : c == 0x456 || c == 0x475 ? U'и' : c == 0x461 ? U'о' : c == 0x467 ? U'я' : c);
      else if (c == '_' || c == ' ' || c == 0x203f) all.push_back(' ');
    }
    if (!goesOn) all.push_back(' ');
  }
  return encode(all);
}

int countOf(const std::string& low, std::initializer_list<const char*> ws) {
  int n = 0;
  for (const char* w : ws)
    for (size_t at = low.find(w); at != std::string::npos; at = low.find(w, at + 1)) ++n;
  return n;
}

struct Marks {
  int cyrillic = 0, latin = 0;   // letters
  int church = 0;                // Church Slavonic's words (Cyrillic, or the transliteration read back)
  int strong = 0, weak = 0;      // a transliteration's Russian words; those other languages have too
  bool hintChurch = false, hintRussian = false;
};

Marks marksOf(const std::vector<std::string>& texts) {
  Marks m;
  for (const std::string& t : texts)
    for (char32_t c : decode(t)) {
      if (cyr(c)) ++m.cyrillic;
      else if (latinLetter(c)) ++m.latin;
    }
  const std::string low = lowWordsOf(texts);
  m.church = countOf(low, {" господи", " помилуй", "богородиц", " дево ", " аллилу", " присно", " во веки", " веков", " аминь", " еси ", "небесех",
                           " иже ", " яко ", " отче ", " благослов", " поем ", " святый", " христе", " воскресе", " днесь", " ныне ", " слава ",
                           " господь", " спаси ", " тя ", " наш", "аго ", " царю ", " достойно", " хвалите", " господа", " херувим", " радуйся",
                           " отцу ", " сыну ", " духу ", " боже ", " владыко", " свете ", " душе моя"}) +
             countOf(low, {" gospodi", " pomilu", "bogorodits", " devo ", " allilu", " prisno", " vo veki", " vekov", " amin", " yesi ", " esi ",
                           "nebesekh", " izhe ", " yako ", " otche ", " blagoslov", " svyatyy", " sviaty", " khriste", " voskrese", " dnes",
                           " nyne ", " slava ", " gospod'", " spasi ", " kheruvim", " raduysya", " raduisya", " raduisia", " ottsu ", " bozhe "});
  m.strong = countOf(low, {" gospod", " pomilu", "bogorodits", " devo ", " raduysya", " raduisya", " raduisia", " slava ", " nyne ", " prisno",
                           " vo veki", " vekov", " otche ", " nash ", " izhe ", " kheruvim", " svyat", " sviat", " khrist", " voskrese", " tol'ko",
                           " tolko ", " znal ", " zhazhdu", " lyubl", " liubl", " moy ", " moya ", " noch'", " serdts", " dusha", " kak ", " chto ",
                           " eto ", " vecherni", " zvon ", " kalinka", " malinka", " solntse", " zvezd", "shch", " zdes'", " khorosho", " menya ",
                           " tebya ", " lyubov", " ochi ", " chyorn", " tebe ", " blagodat", " bozhe ", " ya vas ", " kogda ", " vsyo ", " zhizn'",
                           " mne ", " menya", " tebya", " lyub", " krasavits", " pesn", " dushe", " serdtse", " schast'", " milyy", " milaya",
                           " vsegda", " nikogda", " yeshcho", " yeshchyo", " ochen'", " byl ", " byla ", " bylo ", " svet ", " den' ", " noch' ",
                           "zhd", "zhn", " zh", "vstv", " vs", " zv", " zn", " kh"});
  // (a soft sign's apostrophe at a word's end is German's and English's elision too: "hab' ", "don' ")
  m.weak = countOf(low, {" ne ", " moi ", " net ", " ya ", " ty ", " vy ", " i ", " v ", " na ", " s ", " da ", " on ", " tot ", " kto ", "t' ", "v' ",
                         "n' ", "l' ", "s' ", "d' ", "sh' ", "ch' ", "r' "});
  std::string about;
  for (char32_t c : decode(hint().about)) about += encode(U(1, c));
  m.hintChurch = countOf(about, {"vigil", "vespers", "liturg", "всенощн", "литурги", "тропар", "херувимск", "bogorodits", "богородиц", "otche nash",
                                 "отче наш", "chesnokov", "чесноков", "bortn", "бортнянск", "arkhangelsk", "archangelsk", "архангельск", "kastalsk",
                                 "кастальск", "op. 37", "op. 31", "op. 41", "молитв", "church slavonic", "церковно", "znamenn", "знаменн", "распев",
                                 "kheruvim", "cherubi", "orthodox", "православн", "господи"}) > 0;
  m.hintRussian = countOf(about, {"tchaikovsk", "chaikovsk", "чайковск", "rachmaninov", "rachmaninoff", "rakhmaninov", "рахманинов", "glinka", "глинка",
                                  "mussorgsk", "musorgsk", "мусоргск", "rimsk", "римск", "borodin", "бородин", "dargomyzh", "даргомыж", "russian",
                                  "romance", "романс"}) > 0;
  return m;
}

bool codeIs(const std::string& code, const char* lang) {
  std::string c;
  for (char ch : code) c.push_back(ch == '_' ? '-' : char(std::tolower(uint8_t(ch))));
  const size_t n = std::strlen(lang);
  return c.compare(0, n, lang) == 0 && (c.size() == n || c[n] == '-');
}

bool churchByMarks(const Marks& m) { return m.church >= 2 || (m.church >= 1 && m.hintChurch); }

}  // namespace

bool lyricRussian(LyricLang l) { return l == LyricLang::kRussian || l == LyricLang::kChurchSlavonic; }

namespace {
std::vector<float>& pendingMusic() {
  thread_local std::vector<float> w;
  return w;
}
}  // namespace
void setRussianMusic(const std::vector<float>& weight) { pendingMusic() = weight; }

bool russianHasLetters(const std::string& text) {
  static const bool kOn = knob("PJ_LYRICS_CYRILLIC", 1) > 0;
  if (!kOn) return false;
  for (char32_t c : decode(text))
    if (cyr(c)) return true;
  return false;
}

void setRussianScoreHint(const std::string& xmlLang, const std::string& about) {
  std::lock_guard<std::mutex> g(hintLock());
  hintStore().lang = xmlLang;
  hintStore().about = about;
}

bool lyricRussianByCode(const std::string& code, LyricLang* lang) {
  if (codeIs(code, "cu") || codeIs(code, "chu") || code == "ru-church" || code == "ru-cu") { *lang = LyricLang::kChurchSlavonic; return true; }
  if (codeIs(code, "ru") || codeIs(code, "rus")) { *lang = LyricLang::kRussian; return true; }
  return false;
}

bool russianGuess(const std::vector<std::string>& texts, int otherScore, LyricLang* lang) {
  const Marks m = marksOf(texts);
  const bool cyrillic = m.cyrillic > m.latin && m.cyrillic > 0;
  if (cyrillic && knob("PJ_LYRICS_CYRILLIC", 1) <= 0) return false;  // (as before 2026-12-08: not read)
  if (lyricRussianByCode(hint().lang, lang) && (cyrillic || m.strong + m.church > 0)) {
    if (*lang == LyricLang::kRussian && churchByMarks(m)) *lang = LyricLang::kChurchSlavonic;
    return true;
  }
  if (cyrillic) {
    *lang = churchByMarks(m) ? LyricLang::kChurchSlavonic : LyricLang::kRussian;
    return true;
  }
  // (a transliteration: two words at least that are no other language's, and more marks than the best other
  // language has; a score that names a Russian composer or a liturgy: one)
  const int need = m.hintChurch || m.hintRussian ? 1 : 2;
  if (m.strong >= need && m.strong + m.weak > otherScore) {
    *lang = churchByMarks(m) ? LyricLang::kChurchSlavonic : LyricLang::kRussian;
    return true;
  }
  return false;
}

std::string russianWhy(const std::vector<std::string>& texts, LyricLang lang) {
  if (!lyricRussian(lang)) return "";
  const Marks m = marksOf(texts);
  char b[320];
  std::snprintf(b, sizeof b, "%s; Church Slavonic's words %d%s; %s", m.cyrillic > m.latin ? "Cyrillic letters" : "a transliteration, read back into Cyrillic",
                m.church, m.hintChurch ? ", the score's title or names say a liturgy" : "",
                lang == LyricLang::kChurchSlavonic
                    ? (churchGh() ? "no vowel reduced, the old fricative g in Gospodi, Boga, blago-" : "no vowel reduced, g a stop (the choral norm), Bog with x")
                    : reduceKnob() == 0 ? "the vowels as written" : reduceKnob() >= 2 ? "the vowels reduced as spoken" : "the sung reduction (o as a before the stress, e and ya as short i)");
  return b;
}

float russianMusicWeight(float beat, double seconds, double beatSeconds) {
  const double b = beat < 0 ? 0.5 : beat;
  const double len = beatSeconds > 0.05 ? std::clamp(seconds / beatSeconds, 0.0, 3.0) : 1.0;
  return float(b + 0.2 * len);
}

void russianSetup(LyricLang, puhuja::Synth& synth) {
  if (const puhuja::Language* L = puhuja::findLanguage("fr")) puhuja::languageSetup(*L, synth);  // (p t k without a breath puff, x, the trill)
  synth.setIpaReadings({});  // (not the close e, o, ø of French)
  synth.setIpaIberian(true);  // (ɨ, the one tap)
}

std::vector<LyricSyl> russianSyllables(const std::vector<std::string>& texts, LyricLang lang, const std::vector<float>* weight) {
  const bool church = lang == LyricLang::kChurchSlavonic;
  std::vector<float> pending;
  pending.swap(pendingMusic());
  if (!weight && pending.size() == texts.size()) weight = &pending;
  // The words: each one's written syllables (a text's parts: "_", an undertie or a space parts two words on one
  // note), the notes they are on, and whether a stop follows.
  struct Word {
    std::vector<U> syl;          // the letters (and marks) as written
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
          if (cyr(c) || latinLetter(c) || accent(c) || softMarkOfLatin(c) || c == '"') l.push_back(c);
          else if (c == ',' || c == ';' || c == ':' || c == '.' || c == '!' || c == '?' || c == 0x2014) stop = true;
        }
        bool letters = false;
        for (char32_t c : l) letters = letters || cyr(c) || latinLetter(c);
        if (!letters) continue;  // (a dash, an extender's mark: the word goes on)
        cur.syl.push_back(l);
        cur.note.push_back(i);
        if (stop) cur.breakAfter = true;
        if (!goesOn) flush();
      }
    }
    flush();
  }
  // Each word's letters in Cyrillic, their syllable, an accent's place.
  struct Read {
    U w;
    std::vector<int> sylOf;
    int accentAt = -1;
    bool vowels = false;
  };
  std::vector<Read> rd(words.size());
  for (size_t wi = 0; wi < words.size(); ++wi) {
    U raw;
    std::vector<int> from;
    for (size_t k = 0; k < words[wi].syl.size(); ++k) {
      raw += words[wi].syl[k];
      from.insert(from.end(), words[wi].syl[k].size(), int(k));
    }
    int nc = 0, nl = 0;
    for (char32_t c : raw) nc += cyr(c), nl += latinLetter(c);
    U w;
    std::vector<int> sylOf;
    if (nl > nc) toCyrillic(raw, from, &w, &sylOf);
    else w = raw, sylOf = from;
    Read& r = rd[wi];
    for (size_t k = 0; k < w.size(); ++k) {
      char32_t c = w[k];
      if (accent(c)) {
        if (!r.w.empty()) r.accentAt = int(r.w.size()) - 1;
        continue;
      }
      if (c == 0x450) c = U'е', r.accentAt = int(r.w.size());
      if (c == 0x45d) c = U'и', r.accentAt = int(r.w.size());
      c = c == 0x463 ? U'е' : c == 0x456 || c == 0x475 ? U'и' : c == 0x461 ? U'о' : c == 0x467 ? U'я' : c == 0x473 ? U'ф' : c == 0x455 ? U'з' : c;
      if (!cyr(c)) continue;
      r.w.push_back(c);
      r.sylOf.push_back(sylOf[k]);
      r.vowels = r.vowels || vowelLetter(c);
    }
  }
  std::vector<std::vector<Syl>> onNote(texts.size());
  std::string trace, hows;
  for (size_t wi = 0; wi < words.size(); ++wi) {
    if (rd[wi].w.empty()) continue;
    U w = rd[wi].w;
    std::vector<int> sylOf = rd[wi].sylOf;
    std::vector<size_t> note = words[wi].note;
    int accentAt = rd[wi].accentAt;
    // (в, к, с: a word without a vowel is said with the next one, when that begins on its note)
    size_t lead = 0;
    while (!rd[wi].vowels && wi + 1 < words.size() && !words[wi].breakAfter && words[wi + 1].note.front() == words[wi].note.back() && !rd[wi + 1].w.empty()) {
      const Read& nx = rd[wi + 1];
      const int shift = int(note.size());
      lead = w.size();
      if (nx.accentAt >= 0) accentAt = nx.accentAt + int(w.size());
      w += nx.w;
      for (int s : nx.sylOf) sylOf.push_back(s + shift);
      note.insert(note.end(), words[wi + 1].note.begin(), words[wi + 1].note.end());
      ++wi;
      if (nx.vowels) break;
    }
    const U own = w.substr(lead);  // (the word itself, without a preposition said with it)
    const bool one = [&] { int n = 0; for (char32_t c : own) n += vowelLetter(c); return n <= 1; }();
    const bool light = one && lightWords().count(own) > 0;
    Ctx ctx;
    std::vector<float> lw;
    if (weight && weight->size() == texts.size())
      for (size_t k = 0; k < w.size(); ++k) lw.push_back((*weight)[note[size_t(sylOf[k])]]);
    ctx.w = &lw;
    if (!words[wi].breakAfter && wi + 1 < words.size() && !rd[wi + 1].w.empty()) ctx.next = rd[wi + 1].w[0];
    char how = '-';
    std::vector<Seg> segs;
    if (lead > 0) {
      // (the preposition's consonants take their voice from the word's first sound; the word is read as itself)
      std::vector<float> ownLw;
      Ctx ownCtx = ctx;
      if (lw.size() > lead) {
        ownLw.assign(lw.begin() + long(lead), lw.end());
        ownCtx.w = &ownLw;
      } else {
        ownCtx.w = nullptr;
      }
      segs = read(own, accentAt >= 0 ? accentAt - int(lead) : -1, church, light, ownCtx, &how);
      for (Seg& s : segs) s.at += int(lead);
      std::vector<Seg> pre;
      const char32_t first = own.empty() ? 0 : own[0];
      for (size_t k = 0; k < lead; ++k) {
        char32_t c = w[k];
        if (in(c, U"ьъ")) continue;
        if (voicelessObstruent(first)) c = unvoiced(c);
        else if (voicedObstruent(first) && first != U'в') c = voiced(c);
        Seg s;
        s.at = int(k);
        s.ipa = c == U'в' ? "v" : c == U'ф' ? "f" : c == U'к' ? "k" : c == U'г' ? "g" : c == U'с' ? "s" : c == U'з' ? "z" : c == U'б' ? "b" : c == U'п' ? "p" : "";
        if (!s.ipa.empty()) pre.push_back(s);
      }
      segs.insert(segs.begin(), pre.begin(), pre.end());
    } else {
      segs = read(w, accentAt, church, light, ctx, &how);
    }
    hows.push_back(how);
    // The sounds by their written syllables; a syllable without a vowel gives its sounds to the next one (to the
    // one before at the word's end).
    const size_t nSyl = note.size();
    std::vector<Syl> syls(nSyl);
    std::vector<char> has(nSyl, 0);
    std::vector<Seg> carry;
    int lastWith = -1;
    for (size_t k = 0; k < nSyl; ++k) {
      std::vector<Seg> mine = carry;
      carry.clear();
      bool vowel = false;
      for (const Seg& s : segs)
        if (size_t(sylOf[size_t(s.at)]) == k) mine.push_back(s), vowel = vowel || s.vowel;
      // (a vowelless written syllable on the next one's note, or the last of the word)
      if (!vowel && k + 1 < nSyl && note[k + 1] == note[k]) { carry = mine; continue; }
      if (!vowel && lastWith >= 0 && note[size_t(lastWith)] == note[k]) {
        Syl& b = syls[size_t(lastWith)];
        b.coda.insert(b.coda.end(), mine.begin(), mine.end());
        continue;
      }
      Syl& y = syls[k];
      has[k] = 1;
      lastWith = int(k);
      size_t v = 0;
      while (v < mine.size() && !mine[v].vowel) ++v;
      y.onset.assign(mine.begin(), mine.begin() + long(std::min(v, mine.size())));
      if (v < mine.size()) {
        y.nuc.push_back(mine[v]);
        y.stressed = mine[v].stressed;
        size_t c = v + 1;
        if (c < mine.size() && mine[c].glide) y.nuc.push_back(mine[c++]);
        for (; c < mine.size(); ++c) {
          Seg s = mine[c];
          if (s.glide) s.ipa = "j", s.glide = false;
          y.stressed = y.stressed || s.stressed;
          y.coda.push_back(s);
        }
      } else {
        for (Seg& s : y.onset)
          if (s.glide) s.ipa = "j", s.glide = false;
      }
      y.light = light;
    }
    bool begun = false;
    int lastSyl = -1;
    for (size_t k = 0; k < nSyl; ++k)
      if (has[k]) lastSyl = int(k);
    for (size_t k = 0; k < nSyl; ++k) {
      if (!has[k]) continue;
      syls[k].wordStart = !begun;
      syls[k].wordEnd = int(k) == lastSyl;
      begun = true;
      onNote[note[k]].push_back(syls[k]);
    }
  }
  std::vector<LyricSyl> done(texts.size());
  for (size_t i = 0; i < texts.size(); ++i) {
    if (onNote[i].empty()) {
      done[i].nucleus = {P::Schwa};
      done[i].text = texts[i];
      continue;
    }
    Syl y = onNote[i][0];
    for (size_t k = 1; k < onNote[i].size(); ++k) {  // (two words' syllables on one note: the second after the first)
      const Syl& b = onNote[i][k];
      for (const std::vector<Seg>* part : {&b.onset, &b.nuc, &b.coda}) y.coda.insert(y.coda.end(), part->begin(), part->end());
      y.stressed = y.stressed || b.stressed;
      y.wordEnd = b.wordEnd;
      y.light = y.light && b.light;
    }
    done[i] = lyricOf(y);
    done[i].text = texts[i];
    trace += (y.wordStart ? " " : ".") + ipaOf(y);
  }
  static const bool kTrace = knob("PJ_LYRICS_TRACE", 0) > 0;
  if (kTrace) std::fprintf(stderr, "lyrics %s:%s\nlyrics %s stress by (m a mark or ё, l the list, 1 one syllable, b the music, e the endings, - none): %s\n",
                           church ? "cu" : "ru", trace.c_str(), church ? "cu" : "ru", hows.c_str());
  return done;
}

}  // namespace pajupilli
