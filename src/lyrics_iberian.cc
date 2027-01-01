// Spanish and Portuguese words for the singer: see lyrics_iberian.h.
#include "lyrics_iberian.h"
#include "lyrics_andaluz.h"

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
using U = std::u32string;
using Sound = puhuja::Synth::Sound;

// --- Letters.
constexpr char32_t kAGr = 0xe0, kAAc = 0xe1, kACi = 0xe2, kATi = 0xe3, kCed = 0xe7, kEGr = 0xe8, kEAc = 0xe9, kECi = 0xea, kIGr = 0xec,
                   kIAc = 0xed, kNTi = 0xf1, kOGr = 0xf2, kOAc = 0xf3, kOCi = 0xf4, kOTi = 0xf5, kUGr = 0xf9, kUAc = 0xfa, kUDi = 0xfc;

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
    out.push_back(v);
  }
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

bool isLetter(char32_t c) { return (c >= 'a' && c <= 'z') || (c >= 0xdf && c <= 0xff && c != 0xf7); }

// The vowel a letter is, without its accent ('a' 'e' 'i' 'o' 'u'; 0: not a vowel letter).
char baseOf(char32_t c) {
  switch (c) {
    case 'a': case kAGr: case kAAc: case kACi: case kATi: return 'a';
    case 'e': case kEGr: case kEAc: case kECi: case 0xeb: return 'e';
    case 'i': case kIGr: case kIAc: case 0xee: case 0xef: return 'i';
    case 'o': case kOGr: case kOAc: case kOCi: case kOTi: return 'o';
    case 'u': case kUGr: case kUAc: case 0xfb: case kUDi: return 'u';
    default: return 0;
  }
}
// A written accent that marks the stress (the acute, the circumflex; the grave on e i o u).
bool accentMark(char32_t c) {
  return c == kAAc || c == kACi || c == kEAc || c == kECi || c == kEGr || c == kIAc || c == kIGr || c == kOAc || c == kOCi || c == kOGr ||
         c == kUAc || c == kUGr;
}
bool in(char32_t c, const char* set) { return c && c < 0x80 && std::strchr(set, int(c)) != nullptr; }

std::set<U> wordSet(std::initializer_list<const char*> ws) {
  std::set<U> r;
  for (const char* w : ws) r.insert(decode(w));
  return r;
}

// --- One sound of a word: its IPA (one sound of puhuja's reader), the letter it came from, and for a vowel what the
// syllable's assembly needs.
struct Seg {
  std::string ipa;
  int at = 0;              // the letter (the written syllable by it)
  bool vowel = false;
  bool high = false;       // an i or u that can be a glide beside another vowel
  bool nuc = false;        // a syllable's own vowel by the language's division
  bool stressed = false;
  bool glideOnly = false;  // a glide by its nature (-ão's o, Brazil's l after a vowel, the u of qua)
  int open = 0;            // 3 a, 2 e o, 1 i u
  float nasal = -1;        // the vowel's nasal share (< 0: as its IPA says)
};

enum { kPause, kVowel, kNasal, kLateral, kOther };
struct Ctx {
  int prev = kPause;   // the sound before the word (kPause: a break, or the song's beginning)
  char32_t next = 0;   // the next word's first sounded letter (0: a break, or the end)
  U prevWord;          // the word before (Portuguese: a verb's cue)
};

Seg cons(const char* ipa, size_t at) {
  Seg s;
  s.ipa = ipa;
  s.at = int(at);
  return s;
}

// ---------------------------------------------------------------------------------------------------------------
// Spanish.

const std::set<U>& esLight() {
  static const std::set<U> s = wordSet({"el", "la", "los", "las", "lo", "le", "les", "un", "me", "te", "se", "nos", "os", "mi", "tu", "su", "mis",
                                        "tus", "sus", "de", "del", "al", "a", "en", "con", "por", "sin", "y", "e", "o", "u", "ni", "que", "si",
                                        "pues", "tan"});
  return s;
}

std::vector<Seg> spanish(const U& w, bool castilian, bool unstressedWord, const Ctx& ctx, int* lastClass) {
  static const int kLl = int(knob("PJ_LYRICS_ES_LL", -1));  // ll: 0 ʝ, 1 ʎ; -1: ʎ in Spain (the sung diction's), ʝ in Latin America
  const bool palatalL = kLl < 0 ? castilian : kLl > 0;
  const size_t n = w.size();
  std::vector<char> isV(n, 0), silent(n, 0), weak(n, 0), nuc(n, 0), onglide(n, 0);
  for (size_t i = 0; i < n; ++i) {
    if (baseOf(w[i])) isV[i] = 1;
    else if (w[i] == 'y' && !(i + 1 < n && baseOf(w[i + 1]))) isV[i] = 1;  // (y not before a vowel: "y", "muy", "hoy")
  }
  for (size_t i = 1; i + 1 < n; ++i)  // (que, qui, gue, gui: the u silent)
    if (w[i] == 'u' && (w[i - 1] == 'q' || w[i - 1] == 'g') && (baseOf(w[i + 1]) == 'e' || baseOf(w[i + 1]) == 'i')) silent[i] = 1, isV[i] = 0;
  for (size_t i = 0; i < n; ++i) weak[i] = isV[i] && (w[i] == 'i' || w[i] == 'u' || w[i] == kUDi || w[i] == 'y');
  // (the vowels that meet, an h between them no wall: a strong one a syllable's own; a weak one the glide into the
  // strong one after it, or out of the one before it; two weak ones: the second the syllable's)
  std::vector<size_t> nuclei;
  for (size_t i = 0; i < n;) {
    if (!isV[i]) { ++i; continue; }
    std::vector<size_t> run{i};
    size_t j = i + 1;
    for (; j < n; ++j) {
      if (isV[j]) run.push_back(j);
      else if (w[j] == 'h' && j + 1 < n && isV[j + 1]) continue;
      else break;
    }
    for (size_t k = 0; k < run.size(); ++k) {
      const size_t p = run[k];
      if (!weak[p]) { nuc[p] = 1; continue; }
      if (k + 1 < run.size() && !weak[run[k + 1]]) onglide[p] = 1;
      else if (k > 0 && nuc[run[k - 1]]) {}  // (the glide out of the vowel before)
      else if (k + 1 < run.size()) onglide[p] = 1;
      else nuc[p] = 1;
    }
    for (size_t p : run)
      if (nuc[p]) nuclei.push_back(p);
    i = j;
  }
  int stressAt = -1;
  for (size_t p : nuclei)
    if (accentMark(w[p])) stressAt = int(p);
  if (stressAt < 0 && !nuclei.empty()) {
    const char32_t last = w.back();
    const bool penult = (baseOf(last) && last != 'y') || last == 'n' || last == 's';
    const size_t m = nuclei.size();
    stressAt = int(nuclei[penult && m >= 2 ? m - 2 : m - 1]);
  }
  if (unstressedWord) stressAt = -1;
  static const std::set<U> kXasJ = wordSet({"m\xc3\xa9xico", "mexico", "mexicano", "mexicana", "mexicanos", "mexicanas", "oaxaca", "texas", "xalapa"});
  std::vector<Seg> out;
  int prev = ctx.prev;
  auto put = [&](const char* ipa, size_t at, int cls) { out.push_back(cons(ipa, at)); prev = cls; };
  auto nextLetter = [&](size_t i) -> char32_t {  // (the next sounded letter, the next word's after the last)
    for (size_t j = i + 1; j < n; ++j)
      if (w[j] != 'h' && !silent[j]) return w[j];
    return ctx.next;
  };
  auto soft = [&](size_t i) { return i + 1 < n && (baseOf(w[i + 1]) == 'e' || baseOf(w[i + 1]) == 'i'); };
  for (size_t i = 0; i < n; ++i) {
    const char32_t c = w[i];
    const char32_t nx = i + 1 < n ? w[i + 1] : 0;
    if (silent[i]) continue;
    if (isV[i]) {
      const char b = c == 'y' ? 'i' : baseOf(c);
      // (hie-, hia-, a word's first i before its vowel: the consonant, "hielo", "hierba")
      if (weak[i] && b == 'i' && onglide[i] && (i == 0 || (i == 1 && w[0] == 'h'))) { put("\xca\x9d", i, kOther); continue; }
      Seg s;
      s.ipa = std::string(1, b);
      s.at = int(i);
      s.vowel = true;
      s.high = weak[i];
      s.nuc = nuc[i];
      s.stressed = int(i) == stressAt;
      s.open = b == 'a' ? 3 : b == 'e' || b == 'o' ? 2 : 1;
      out.push_back(s);
      prev = kVowel;
      continue;
    }
    switch (c) {
      case 'b': case 'v': put(prev == kPause || prev == kNasal ? "b" : "\xce\xb2", i, kOther); break;
      case 'd': put(prev == kPause || prev == kNasal || prev == kLateral ? "d" : "\xc3\xb0\xcc\x9e", i, kOther); break;
      case 'g':
        if (soft(i)) put("x", i, kOther);
        else put(prev == kPause || prev == kNasal ? "g" : "\xc9\xa3\xcc\x9e", i, kOther);
        break;
      case 'c':
        if (nx == 'h') { put("\xca\xa7", i + 1, kOther); ++i; }
        else if (soft(i)) put(castilian ? "\xce\xb8" : "s", i, kOther);
        else put("k", i, kOther);
        break;
      case 'z': put(castilian ? "\xce\xb8" : "s", i, kOther); break;
      case 'q': case 'k': put("k", i, kOther); break;
      case 'j': put("x", i, kOther); break;
      case 'h': break;
      case 'l':
        if (nx == 'l') { put(palatalL ? "\xca\x8e" : "\xca\x9d", i + 1, palatalL ? kLateral : kOther); ++i; }
        else put("l", i, kLateral);
        break;
      case kNTi: put("\xc9\xb2", i, kNasal); break;
      case 'm': put("m", i, kNasal); break;
      case 'n': {
        const char32_t nl = nextLetter(i);
        const bool velar = in(nl, "kqgj") || (nl == 'c' && i + 2 < n && w[i + 1] == 'c' && !(baseOf(w[i + 2]) == 'e' || baseOf(w[i + 2]) == 'i') && w[i + 2] != 'h');
        put(in(nl, "pbvm") ? "m" : velar ? "\xc5\x8b" : "n", i, kNasal);
        break;
      }
      case 'r':
        if (nx == 'r') { put("r", i + 1, kOther); ++i; }
        else if (i == 0 || in(w[i - 1], "nls")) put("r", i, kOther);
        else put("\xc9\xbe", i, kOther);
        break;
      case 's': put(in(nextLetter(i), "bdgvmnlr") ? "z" : "s", i, kOther); break;
      case 'x':
        if (kXasJ.count(w)) put("x", i, kOther);
        else if (i == 0) put("s", i, kOther);
        else { put("k", i, kOther); put("s", i, kOther); }
        break;
      case 'y': put("\xca\x9d", i, kOther); break;
      case 'p':
        if (i == 0 && nx == 's') break;
        put("p", i, kOther);
        break;
      case 't': put("t", i, kOther); break;
      case 'f': put("f", i, kOther); break;
      case 'w': put("w", i, kOther); break;
      case kCed: put("s", i, kOther); break;
      default: break;
    }
  }
  *lastClass = prev;
  return out;
}

// ---------------------------------------------------------------------------------------------------------------
// Portuguese.

// The words said without stress (a final e, o of theirs reduced as an unstressed word's last vowel).
const std::set<U>& ptClitic() {
  static const std::set<U> s = wordSet({"o", "a", "os", "as", "um", "uns", "de", "do", "da", "dos", "das", "em", "no", "na", "nos", "nas", "num",
                                        "por", "ao", "aos", "\xc3\xa0", "\xc3\xa0s", "me", "te", "se", "lhe", "lhes", "vos", "que", "e", "mas",
                                        "ou", "nem", "com", "pra", "pro"});
  return s;
}

bool endsWith(const U& w, const char* t) {
  const U u = decode(t);
  return w.size() >= u.size() && w.compare(w.size() - u.size(), u.size(), u) == 0;
}
bool hasAt(const U& w, size_t at, const char* t) {
  const U u = decode(t);
  return at + u.size() <= w.size() && w.compare(at, u.size(), u) == 0;
}

// A stressed e or o without an accent, not nasal and not in a diphthong: open (ɛ ɔ) or closed (e o)? By a list of
// common words, the word before (a verb's cue: "eu gosto" ɔ, "o gosto" o), the ending, and the masculine -o's
// closing (novo o, nova ɔ).
bool ptOpen(const U& w, size_t p, const U& prevWord) {
  const bool isE = baseOf(w[p]) == 'e';
  static const std::set<U> kOpenE = wordSet(
      {"belo", "belos", "velho", "velha", "velhos", "velhas", "credo", "levo", "eco", "martelo", "castelo", "castelos", "amarelo", "amarelos",
       "chinelo", "singelo", "anelo", "elo", "duelo", "flagelo", "paralelo", "violoncelo", "pe\xc3\xa7o", "me\xc3\xa7o", "impe\xc3\xa7o", "dez",
       "mulher", "mulheres", "colher", "qualquer", "quer", "talher", "sequer", "requer", "sete", "fizer", "quiser", "puder", "tiver", "estiver",
       "disser", "vier", "der", "souber", "trouxer", "couber", "puser", "fizeram", "disseram", "puderam", "tiveram", "estiveram", "quiseram",
       "vieram", "deram", "souberam", "trouxeram", "eram", "reza", "rezo", "preza", "despreza", "pesa", "inveja", "invejo", "come\xc3\xa7" "a",
       "come\xc3\xa7" "am", "pe\xc3\xa7" "a", "me\xc3\xa7" "a", "impe\xc3\xa7" "a", "trope\xc3\xa7" "a", "pede", "pedem", "mede", "impede", "despede",
       "sucede", "cede", "excede", "concede", "procede", "erva", "ingresso", "sexo", "nexo", "complexo", "reflexo", "anexo",
       "ferro", "terra", "guerra", "serra", "ela", "elas", "dela", "delas", "nela", "nelas", "aquela", "aquelas", "esta", "estas", "essa",
       "essas", "desta", "dessa", "nesta", "nessa", "certo", "certa", "perto", "aberto", "aberta", "deserto", "eterno", "eterna", "inverno",
       "moderno", "inferno", "universo", "verso", "versos", "resto", "gesto", "secreto", "completo", "completa", "discreto", "concreto", "direto",
       "direta", "objeto", "projeto", "afeto", "teto", "neto", "neta", "inseto", "quieto", "quieta", "sincero", "zero", "quero", "espero",
       "c\xc3\xa9u", "mel", "papel", "cruel", "fiel", "pele", "leve", "neve", "breve", "deve", "devem", "bebe", "recebe", "percebe", "festa",
       "sucesso", "progresso", "regresso", "confesso", "pressa", "promessa", "conversa", "pedra", "pedras", "febre"});
  static const std::set<U> kClosedE = wordSet(
      {"ele", "eles", "este", "estes", "esse", "esses", "aquele", "aqueles", "dele", "deles", "nele", "neles", "deste", "desse", "neste", "nesse",
       "daquele", "naquele", "sede", "rede", "redes", "parede", "paredes", "verde", "verdes", "esquerda", "esquerdo", "cerca", "cerco",
       "ber\xc3\xa7o", "ter\xc3\xa7o", "nervo", "acervo", "termo", "enfermo", "ermo", "perda", "perdas", "estrela", "estrelas", "seda", "vereda",
       "alameda", "labareda", "preto", "preta", "pretos", "pretas", "violeta", "borboleta", "borboletas", "planeta", "caneta", "gaveta", "careta",
       "chupeta", "cometa", "trombeta", "soneto", "coreto", "esqueleto", "amuleto", "folheto", "libreto", "chega", "chegam", "seco", "seca",
       "beco", "cesto", "cesta", "teve", "esteve", "obteve", "manteve", "deteve", "cera", "pera", "medo", "letra", "letras", "negro", "negra",
       "mesmo", "mesma", "sexta", "texto", "ser", "ter", "ver", "ler", "crer", "fez", "vez", "talvez", "tr\xc3\xaas", "cabelo", "cabelos", "gelo",
       "pelo", "zelo", "apelo", "modelo", "camelo", "cotovelo", "pesadelo", "novelo", "cedo", "dedo", "segredo", "brinquedo", "enredo", "desejo",
       "beijo", "vejo", "seja", "esteja", "deseja", "igreja", "cereja", "cerveja", "veja", "mesa", "beleza", "tristeza", "certeza", "natureza",
       "pureza", "cabe\xc3\xa7" "a", "pare\xc3\xa7" "a", "esque\xc3\xa7" "a", "mere\xc3\xa7" "a", "conhe\xc3\xa7" "a", "fresco", "fresca",
       "desde", "besta", "crespo", "gesso", "comeram", "viveram", "beberam"});
  static const std::set<U> kOpenO = wordSet(
      {"nosso", "nossos", "vosso", "vossos", "posso", "modo", "modos", "logo", "copo", "copos", "foco", "adoro", "imploro", "moro", "demoro",
       "volto", "colo", "solo", "polo", "novos", "olhos", "fogos", "corpos", "portos", "ovos", "povos", "jogos", "mortos", "tortos", "ossos",
       "po\xc3\xa7os", "postos", "esfor\xc3\xa7os", "socorros", "fornos", "grossos", "miolos", "caro\xc3\xa7os", "destro\xc3\xa7os", "refor\xc3\xa7os",
       "corvos", "porcos", "tro\xc3\xa7os", "melhor", "pior", "maior", "menor", "redor", "suor", "arredor", "melhores", "maiores", "piores",
       "menores", "olha", "olham", "molha", "pode", "podem", "sol", "voz", "hora", "horas", "agora", "fora", "embora",
       "bossa", "nossa", "nossas", "vossa", "rosa", "rosas", "prosa", "nova", "novas", "porta", "portas", "morte", "sorte", "forte", "fortes",
       "norte", "gosta", "gostam", "chora", "choram", "mora", "volta", "voltam", "roda", "moda", "nota", "notas"});
  static const std::set<U> kClosedO = wordSet(
      {"boca", "bocas", "mo\xc3\xa7" "a", "mo\xc3\xa7" "as", "for\xc3\xa7" "a", "for\xc3\xa7" "as", "toda", "todas", "todo", "todos", "doce", "doces",
       "hoje", "sobre", "torre", "torres", "bolsa", "folha", "folhas", "escolha", "sopa", "gota", "gotas", "garota", "garotas", "cebola",
       "po\xc3\xa7" "a", "rolha", "mosca", "gorda", "ostra", "loba", "boba", "esposa", "esposas", "raposa", "mariposa", "arroz", "algoz", "foram",
       "outra", "outro", "roxa", "coxa", "moscas", "lobos", "bobos", "rostos", "gostos", "bolos", "esposos", "mo\xc3\xa7os", "flores", "amores",
       "dores", "cores", "senhores", "cantores", "pela", "pelas"});
  // (a word that is a noun with the closed vowel and a verb's first person with the open one: the verb after eu,
  // não, me, te, se, já, só, que, quando, sempre, nunca)
  static const std::set<U> kNounOrVerb = wordSet({"choro", "gosto", "olho", "jogo", "toco", "acordo", "troco", "sopro", "namoro", "come\xc3\xa7o",
                                                  "peso", "erro", "governo", "apelo", "sossego", "emprego", "desespero", "apego", "aperto",
                                                  "conserto", "esfor\xc3\xa7o", "almo\xc3\xa7o", "consolo", "gozo", "rogo"});
  static const std::set<U> kVerbCue = wordSet({"eu", "n\xc3\xa3o", "me", "te", "se", "j\xc3\xa1", "s\xc3\xb3", "que", "quando", "sempre", "nunca", "nem",
                                               "tamb\xc3\xa9m", "lhe", "ainda", "tanto", "como"});
  if (kNounOrVerb.count(w)) return kVerbCue.count(prevWord) > 0;
  if ((isE ? kOpenE : kOpenO).count(w)) return true;
  if ((isE ? kClosedE : kClosedO).count(w)) return false;
  const size_t n = w.size();
  const char32_t nx = p + 1 < n ? w[p + 1] : 0, nx2 = p + 2 < n ? w[p + 2] : 0;
  if (nx == 'm' || nx == 'n') return false;  // (before a nasal: closed; "tenho", "sonho", "nome", "pena")
  U t = w.substr(p);  // (from the vowel to the word's end)
  auto tail = [&](std::initializer_list<const char*> ts) {
    for (const char* x : ts)
      if (t == decode(x)) return true;
    return false;
  };
  if (isE) {
    if (tail({"er", "ez", "\xc3\xaas", "es"})) return false;
    if (tail({"el", "\xc3\xa9is"})) return true;
    if (!t.empty() && t.back() == 's' && t.size() > 2) t.pop_back();  // (a plural's s)
    if (tail({"eza", "esa", "eja", "ejo", "elho", "elha", "e\xc3\xa7" "a", "e\xc3\xa7o", "ede", "edo", "esmo", "esma", "ete", "eram", "elo"})) return false;
    if (tail({"ela", "era", "ero", "erra", "erro", "eve", "eva", "ebre", "esta", "este", "esto", "ece", "eca", "eco", "ega", "eta", "eto", "ebe",
              "essa", "esso", "esse", "edra", "eda", "ele"}))
      return true;
    if (nx == 'r' && nx2 && !baseOf(nx2) && nx2 != 'r') return true;  // (certo, perto, eterno, verso)
    if (nx == 'l' && nx2 && !baseOf(nx2) && nx2 != 'h') return true;  // (selva)
    if (nx == 'x') return nx2 && baseOf(nx2);                        // (mexe ɛ; sexta, texto e)
    return !(w.back() == 'o' || endsWith(w, "os"));                  // (medo e; festa, leve ɛ)
  }
  if (tail({"osos", "osas", "osa"})) return true;
  if (tail({"or", "ores", "oso"})) return false;
  if (tail({"ol", "oz", "\xc3\xb3is"})) return true;
  if (nx == 'a') return false;  // (boa, pessoa, voa, Lisboa)
  if (w.back() == 'o') return false;  // (novo, fogo, corpo, porto, morto)
  if (endsWith(w, "os")) return false;  // (todos, lobos; the plurals that open are listed)
  return true;  // (nova, porta, sorte, hora, pode)
}

// x between vowels or before a vowel: ʃ, s, z or ks.
const char* ptX(const U& w, size_t i) {
  static const std::set<U> kKs = wordSet({"t\xc3\xa1xi", "taxi", "sexo", "fixo", "fixa", "fixar", "nexo", "complexo", "complexa", "reflexo", "anexo",
                                          "oxig\xc3\xaanio", "t\xc3\xb3xico", "boxe", "flex\xc3\xa3o", "crucifixo", "ortodoxo", "paradoxo",
                                          "l\xc3\xa9xico", "axila", "conex\xc3\xa3o", "fluxo", "sufixo", "prefixo", "sexual", "maxilar", "saxofone"});
  static const std::set<U> kS = wordSet({"pr\xc3\xb3ximo", "pr\xc3\xb3xima", "pr\xc3\xb3ximos", "m\xc3\xa1ximo", "m\xc3\xa1xima", "aux\xc3\xadlio", "auxiliar",
                                         "trouxe", "trouxeram", "trouxer", "sintaxe", "aproximar", "aproxima"});
  if (kKs.count(w)) return "ks";
  if (kS.count(w)) return "s";
  if (i == 0) return "\xca\x83";
  if (i == 1 && w[0] == 'e' && w.size() > 2 && baseOf(w[2])) return "z";  // (exame, exemplo, existe, êxito)
  if (i == 1 && w[0] == kECi) return "z";
  if (i == 3 && hasAt(w, 0, "inex")) return "z";
  return "\xca\x83";
}

std::vector<Seg> portuguese(const U& w, bool eu, bool clitic, const Ctx& ctx, int* lastClass) {
  // The strong r (rr, a word's first r, r after n l s): Brazil 0 h, 1 x; Portugal's is ʁ.
  static const int kStrongR = int(knob("PJ_LYRICS_PT_RR", 0));
  // Brazil's r closing a syllable: 0 the tap (the sung norm, São Paulo, the South), 1 as the strong r (Rio).
  static const int kCodaR = int(knob("PJ_LYRICS_PT_CODA_R", 0));
  // Brazil's s closing a syllable: 0 s (most of Brazil), 1 ʃ (Rio's chiado).
  static const int kChiado = int(knob("PJ_LYRICS_PT_CODA_S", 0));
  const size_t n = w.size();
  const char* const strongR = eu ? "\xca\x81" : kStrongR ? "x" : "h";
  std::vector<char> isV(n, 0), silent(n, 0), glideU(n, 0), nasalCoda(n, 0), nuc(n, 0);
  for (size_t i = 0; i < n; ++i) isV[i] = baseOf(w[i]) != 0 || w[i] == 'y';
  static const char* const kKw[] = {"tranquil", "cinquent", "frequen", "sequ\xc3\xaan", "sequen", "eloquen", "aguent", "lingui\xc3\xa7", "pinguim",
                                    "sagui", "arguir", "delinqu", "equestre", "ubiqu"};
  for (size_t i = 1; i + 1 < n; ++i) {
    if (!(w[i] == 'u' || w[i] == kUDi) || !(w[i - 1] == 'q' || w[i - 1] == 'g')) continue;
    const char b = baseOf(w[i + 1]);
    if (!b) continue;
    bool kw = w[i] == kUDi || b == 'a' || b == 'o';
    for (const char* stem : kKw) {
      const U s = decode(stem);
      const size_t at = w.find(s);
      if (at != U::npos && i >= at && i < at + s.size()) kw = true;
    }
    if (kw) glideU[i] = 1;      // (qua, quo, gua; tranquilo: the glide)
    else silent[i] = 1;         // (que, qui, gue, gui)
  }
  for (size_t i = 1; i < n; ++i)  // (m, n closing a syllable: the vowel before nasal, no consonant sung)
    if ((w[i] == 'm' || w[i] == 'n') && isV[i - 1] && (i + 1 == n || (!isV[i + 1] && w[i + 1] != 'h'))) nasalCoda[i] = 1;
  auto vowelAt = [&](size_t j) { return j < n && isV[j] && !silent[j]; };
  auto codaAt = [&](size_t j) { return j < n && !isV[j] && (j + 1 == n || (!isV[j + 1] && w[j + 1] != 'h')); };  // (a consonant that closes a syllable)
  // (the syllables' own vowels: every vowel letter, but an i or u after a vowel its glide (not before nh, a nasal that
  // closes the syllable, or an l r z that does: ra-i-nha, a-in-da, ca-ir, ju-iz), the e o after ã õ, the u of qua)
  std::vector<size_t> nuclei;
  for (size_t i = 0; i < n; ++i) {
    if (!vowelAt(i)) continue;
    nuc[i] = 1;
    if (glideU[i]) { nuc[i] = 0; continue; }
    if (i == 0 || !vowelAt(i - 1) || !nuc[i - 1]) continue;
    const char32_t c = w[i], pv = w[i - 1];
    const char b = c == 'y' ? 'i' : baseOf(c);
    if ((pv == kATi || pv == kOTi) && (c == 'e' || c == 'o' || c == 'i')) { nuc[i] = 0; continue; }
    if (!(c == 'i' || c == 'u' || c == 'y')) continue;
    if (b == baseOf(pv)) continue;
    if (i + 2 < n && w[i + 1] == 'n' && w[i + 2] == 'h') continue;
    if (i + 1 < n && nasalCoda[i + 1]) continue;
    if (i + 1 < n && in(w[i + 1], "lrz") && codaAt(i + 1)) continue;
    if (c == 'i' && i + 2 == n && w[i + 1] == 'u') continue;  // (caiu, saiu)
    nuc[i] = 0;
  }
  for (size_t i = 0; i < n; ++i)
    if (nuc[i]) nuclei.push_back(i);
  int stressAt = -1;
  for (size_t p : nuclei)
    if (accentMark(w[p])) { stressAt = int(p); break; }
  if (stressAt < 0)
    for (size_t p : nuclei)
      if (w[p] == kATi || w[p] == kOTi) stressAt = int(p);
  if (stressAt < 0 && !nuclei.empty()) {
    U t = w;
    if (t.size() > 1 && t.back() == 's') t.pop_back();
    const char32_t last = t.back();
    const bool penult = last == 'a' || last == 'e' || last == 'o' || endsWith(t, "am") || endsWith(t, "em") || endsWith(t, "en");
    const size_t m = nuclei.size();
    stressAt = int(nuclei[penult && m >= 2 ? m - 2 : m - 1]);
  }
  const bool mono = nuclei.size() <= 1;
  if (clitic && mono) stressAt = -1;
  const size_t lastNuc = nuclei.empty() ? 0 : nuclei.back();
  const bool muito = hasAt(w, 0, "muit") && n <= 6;
  // --- The vowels.
  std::vector<std::vector<Seg>> at(n);
  auto vowel = [](const char* ipa, size_t i, int open) {
    Seg s;
    s.ipa = ipa;
    s.at = int(i);
    s.vowel = true;
    s.open = open;
    return s;
  };
  auto offglideAfter = [&](size_t i, char which) {  // (the vowel at i has the glide i or u after it)
    return i + 1 < n && vowelAt(i + 1) && !nuc[i + 1] && !glideU[i + 1] && baseOf(w[i + 1]) == which;
  };
  auto lastOrBeforeS = [&](size_t i) { return i + 1 == n || (i + 2 == n && w[i + 1] == 's'); };
  for (size_t i = 0; i < n; ++i) {
    if (!vowelAt(i)) continue;
    const char32_t c = w[i];
    const char b = c == 'y' ? 'i' : baseOf(c);
    const bool stressed = int(i) == stressAt;
    const bool nasal = c == kATi || c == kOTi || (i + 1 < n && nasalCoda[i + 1]) || (muito && (i == 1 || i == 2));
    const bool finalNuc = nuc[i] && i == lastNuc && !stressed;
    const bool nasalOnset = i + 1 < n && (w[i + 1] == 'm' || w[i + 1] == 'n') && !nasalCoda[i + 1];
    Seg s;
    if (!nuc[i]) {  // (a glide: the u of qua, the i or u after a vowel, the e or o after ã õ)
      const bool afterTilde = i > 0 && (w[i - 1] == kATi || w[i - 1] == kOTi);
      const char g = glideU[i] ? 'u' : afterTilde ? (c == 'o' ? 'u' : 'i') : b;
      if (eu && g == 'u' && !glideU[i] && i > 0 && baseOf(w[i - 1]) == 'o' && !afterTilde) continue;  // (Portugal: ou is o)
      s = vowel(g == 'u' ? (afterTilde ? "u\xcc\x83" : "u") : (afterTilde || muito ? "i\xcc\x83" : "i"), i, 1);
      s.high = true;
      s.glideOnly = true;
      at[i].push_back(s);
      continue;
    }
    switch (b) {
      case 'a':
        if (nasal) {
          s = vowel("\xca\x8c\xcc\x83", i, 3);
          s.nuc = true, s.stressed = stressed;
          at[i].push_back(s);
          if (c == 'a' && i + 2 == n && w[i + 1] == 'm' && !stressed) {  // (-am: ɐ̃w̃, "falam")
            Seg g = vowel("u\xcc\x83", i + 1, 1);
            g.high = g.glideOnly = true;
            at[i].push_back(g);
          }
          continue;
        }
        if (c == kAAc || c == kAGr) s = vowel("a", i, 3);
        else if (c == kACi || (stressed && nasalOnset)) {  // (â; a stressed a before m n nh: cama, ano, banho)
          s = vowel("\xca\x8c", i, 3);
          if (!eu && nasalOnset) s.nasal = 0.5f;
        } else if (stressed) s = vowel("a", i, 3);
        else if (eu) s = (i + 1 < n && w[i + 1] == 'l' && codaAt(i + 1)) || offglideAfter(i, 'i') || offglideAfter(i, 'u') ? vowel("a", i, 3) : vowel("\xc9\x90", i, 2);
        else s = finalNuc && !(mono && clitic) && lastOrBeforeS(i) ? vowel("\xc9\x90", i, 2) : vowel("a", i, 3);
        break;
      case 'e': {
        const bool finalEm = i + 1 < n && nasalCoda[i + 1] && (i + 2 == n || (i + 3 == n && w[i + 2] == 's'));
        if (nasal) {
          s = vowel(finalEm && eu ? "\xca\x8c\xcc\x83" : "e\xcc\x83", i, 2);
          s.nuc = true, s.stressed = stressed;
          at[i].push_back(s);
          if (finalEm) {  // (-em, -ens: ẽj̃; Portugal ɐ̃j̃)
            Seg g = vowel("i\xcc\x83", i + 1, 1);
            g.high = g.glideOnly = true;
            at[i].push_back(g);
          }
          continue;
        }
        if (c == kEAc || c == kEGr) s = vowel("\xc9\x9b", i, 2);
        else if (c == kECi) s = vowel("e", i, 2);
        else if (offglideAfter(i, 'i')) s = eu ? vowel("\xca\x8c", i, 2) : vowel("e", i, 2);  // (ei; Lisbon's ɐj)
        else if (offglideAfter(i, 'u')) s = vowel("e", i, 2);
        else if (stressed) {
          const bool open = ptOpen(w, i, ctx.prevWord);
          if (eu && !open && i + 2 < n && (w[i + 1] == 'n' || w[i + 1] == 'l') && w[i + 2] == 'h') s = vowel("\xca\x8c", i, 2);  // (tenho, espelho: Lisbon; velho ɛ)
          else s = vowel(open ? "\xc9\x9b" : "e", i, 2);
        } else if (!eu) {
          const bool raised = ((finalNuc || (mono && clitic)) && lastOrBeforeS(i)) || (i == 0 && n > 2 && (w[1] == 's' || w[1] == 'x') && !isV[2]);
          s = vowel(raised ? "i" : "e", i, raised ? 1 : 2);
          s.high = raised;
        } else {
          const bool initialS = i == 0 && n > 2 && (w[1] == 's' || w[1] == 'x') && !isV[2];
          const bool toI = (i == 0 && !initialS) || (i + 1 < n && vowelAt(i + 1));
          s = vowel(toI ? "i" : "\xc9\xa8", i, 1);
          s.high = true;  // (before another word's vowel on its note the glide j: "de_amor")
        }
        break;
      }
      case 'i':
        s = vowel(nasal ? "i\xcc\x83" : "i", i, 1);
        s.high = c == 'i' || c == 'y';
        break;
      case 'o':
        if (nasal) s = vowel("o\xcc\x83", i, 2);
        else if (c == kOAc || c == kOGr) s = vowel("\xc9\x94", i, 2);
        else if (c == kOCi) s = vowel("o", i, 2);
        else if (offglideAfter(i, 'u') || offglideAfter(i, 'i')) s = vowel("o", i, 2);
        else if (stressed) s = vowel(ptOpen(w, i, ctx.prevWord) ? "\xc9\x94" : "o", i, 2);
        else {
          const bool final = (finalNuc || (mono && clitic)) && lastOrBeforeS(i);
          const bool toU = final || (eu && i != 0 && !(i + 1 < n && w[i + 1] == 'l' && codaAt(i + 1)));
          s = vowel(toU ? "u" : "o", i, toU ? 1 : 2);
          s.high = toU;
        }
        break;
      default:
        s = vowel(nasal ? "u\xcc\x83" : "u", i, 1);
        s.high = c == 'u';
        break;
    }
    s.nuc = true;
    s.stressed = stressed;
    at[i].push_back(s);
  }
  // --- The consonants, and all in order.
  auto startsI = [&](size_t j) { return j < n && !at[j].empty() && at[j].front().vowel && at[j].front().ipa[0] == 'i'; };
  auto voicedNext = [&](size_t i, bool* isVowel) {  // (the sound after the s z x that closes a syllable)
    char32_t nl = 0;
    for (size_t j = i + 1; j < n && !nl; ++j)
      if (w[j] != 'h') nl = w[j];
    if (!nl) nl = ctx.next;
    *isVowel = nl && (baseOf(nl) || nl == 'y');
    return in(nl, "bdgvmnlrzj");
  };
  auto codaSib = [&](size_t i) -> const char* {
    bool v = false;
    const bool voiced = voicedNext(i, &v);
    if (v) return "z";  // (before the next word's vowel: os olhos, mais um)
    if (eu || kChiado) return voiced ? "\xca\x92" : "\xca\x83";
    return voiced ? "z" : "s";
  };
  std::vector<Seg> out;
  int prev = ctx.prev;
  auto put = [&](const char* ipa, size_t i, int cls) { out.push_back(cons(ipa, i)); prev = cls; };
  for (size_t i = 0; i < n; ++i) {
    const char32_t c = w[i];
    const char32_t nx = i + 1 < n ? w[i + 1] : 0;
    if (isV[i]) {
      for (const Seg& s : at[i]) out.push_back(s);
      if (!at[i].empty()) prev = kVowel;
      continue;
    }
    const bool coda = codaAt(i);
    switch (c) {
      case 'b': put("b", i, kOther); break;
      case 'p': put("p", i, kOther); break;
      case 'f': put("f", i, kOther); break;
      case 'v': case 'w': put("v", i, kOther); break;
      case 'k': case 'q': put("k", i, kOther); break;
      case 't': put(!eu && startsI(i + 1) ? "\xca\xa7" : "t", i, kOther); break;
      case 'd': put(!eu && startsI(i + 1) ? "\xca\xa4" : "d", i, kOther); break;
      case 'c':
        if (nx == 'h') { put("\xca\x83", i + 1, kOther); ++i; }
        else if (baseOf(nx) == 'e' || baseOf(nx) == 'i') put("s", i, kOther);
        else put("k", i, kOther);
        break;
      case kCed: put("s", i, kOther); break;
      case 'g': put(baseOf(nx) == 'e' || baseOf(nx) == 'i' ? "\xca\x92" : "g", i, kOther); break;
      case 'j': put("\xca\x92", i, kOther); break;
      case 'h': break;
      case 'l':
        if (nx == 'h') { put("\xca\x8e", i + 1, kLateral); ++i; }
        else if (coda && !eu) {  // (Brazil: the l that closes a syllable is the glide w; after u it is lost in it)
          if (i > 0 && baseOf(w[i - 1]) != 'u' && !out.empty() && out.back().vowel && !out.back().glideOnly) {
            Seg g;
            g.ipa = "u";
            g.at = int(i);
            g.vowel = g.high = g.glideOnly = true;
            g.open = 1;
            out.push_back(g);
            prev = kVowel;
          }
        } else put("l", i, kLateral);
        break;
      case 'm':
        if (!nasalCoda[i]) put("m", i, kNasal);
        break;
      case 'n':
        if (nx == 'h') { put("\xc9\xb2", i + 1, kNasal); ++i; }
        else if (!nasalCoda[i]) put("n", i, kNasal);
        break;
      case 'r':
        if (nx == 'r') { put(strongR, i + 1, kOther); ++i; }
        else if (i == 0 || in(w[i - 1], "nls")) put(strongR, i, kOther);
        else if (coda) {
          const bool beforeVowel = i + 1 == n && ctx.next && (baseOf(ctx.next) || ctx.next == 'y');
          put(!eu && kCodaR && !beforeVowel ? strongR : "\xc9\xbe", i, kOther);
        } else put("\xc9\xbe", i, kOther);
        break;
      case 's':
        if (nx == 's') { put("s", i + 1, kOther); ++i; }
        else if ((nx == 'c' && i + 2 < n && (baseOf(w[i + 2]) == 'e' || baseOf(w[i + 2]) == 'i')) || nx == kCed) {
          if (eu) put("\xca\x83", i, kOther);  // (Portugal: nascer ʃs; Brazil: s)
        } else if (coda) put(codaSib(i), i, kOther);
        else if (i == 0) put("s", i, kOther);
        else put(isV[i - 1] && !silent[i - 1] ? "z" : "s", i, kOther);  // (between vowels z: casa, rosa)
        break;
      case 'z': put(coda ? codaSib(i) : "z", i, kOther); break;
      case 'x':
        if (i + 1 == n) { put("k", i, kOther); put("s", i, kOther); }
        else if (coda) {
          if (nx == 'c' && i + 2 < n && (baseOf(w[i + 2]) == 'e' || baseOf(w[i + 2]) == 'i')) { if (eu) put("\xca\x83", i, kOther); }  // (exceto)
          else put(codaSib(i), i, kOther);
        } else {
          const std::string x = ptX(w, i);
          if (x == "ks") { put("k", i, kOther); put("s", i, kOther); }
          else put(x == "s" ? "s" : x == "z" ? "z" : "\xca\x83", i, kOther);
        }
        break;
      default: break;
    }
  }
  *lastClass = prev;
  return out;
}

// ---------------------------------------------------------------------------------------------------------------
// The syllables: each written one's sounds, and two words' vowels on one note.

struct Syl {
  std::vector<Seg> onset, lead, nuc, coda;
  bool stressed = false;
  bool wordStart = true, wordEnd = true, light = false;
};

bool sameVowel(const Seg& a, const Seg& b) {
  auto bare = [](const std::string& s) {
    const size_t t = s.find("\xcc\x83");
    return t == std::string::npos ? s : s.substr(0, t);
  };
  return bare(a.ipa) == bare(b.ipa);
}

Seg glideOf(const Seg& v) {  // (an i or u before the syllable's vowel: j, w)
  Seg g = cons(v.ipa.compare(0, 1, "u") == 0 ? "w" : "j", size_t(v.at));
  return g;
}

// A run of vowels on one note into the syllable's parts: the stressed one its vowel, else the language's own, else
// the most open (the later of two equal); an i or u before it the glide j w, another vowel before it short; the
// first after it the diphthong's second part, the rest after that.
void placeVowels(std::vector<Seg> run, bool portuguese, Syl* y) {
  // (equal vowels side by side are one; Portuguese: an unstressed ɐ before another vowel is not sung, "minha alma")
  for (size_t k = 0; k + 1 < run.size();) {
    const bool drop = portuguese && run[k].ipa == "\xc9\x90" && !run[k].stressed && !run[k + 1].glideOnly;
    if (drop) { run.erase(run.begin() + long(k)); continue; }
    if (sameVowel(run[k], run[k + 1])) {
      const bool keepSecond = run[k + 1].stressed || (!run[k].stressed && !run[k + 1].glideOnly);
      run[keepSecond ? k + 1 : k].nuc = run[k].nuc || run[k + 1].nuc;
      run[keepSecond ? k + 1 : k].stressed = run[k].stressed || run[k + 1].stressed;
      run.erase(run.begin() + long(keepSecond ? k : k + 1));
      continue;
    }
    ++k;
  }
  if (run.empty()) return;
  int main = -1;
  for (size_t k = 0; k < run.size(); ++k)
    if (run[k].stressed && (main < 0 || run[k].open >= run[size_t(main)].open)) main = int(k);
  for (int pass = 0; pass < 2 && main < 0; ++pass)
    for (size_t k = 0; k < run.size(); ++k) {
      if (run[k].glideOnly || (pass == 0 && !run[k].nuc)) continue;
      if (main < 0 || run[k].open >= run[size_t(main)].open) main = int(k);
    }
  if (main < 0) main = 0;
  for (int k = 0; k < main; ++k) {
    if (run[size_t(k)].high) y->onset.push_back(glideOf(run[size_t(k)]));
    else y->lead.push_back(run[size_t(k)]);
  }
  y->nuc.push_back(run[size_t(main)]);
  for (size_t k = size_t(main) + 1; k < run.size(); ++k) (k == size_t(main) + 1 ? y->nuc : y->coda).push_back(run[k]);
  y->stressed = y->stressed || run[size_t(main)].stressed;
}

Syl assemble(const std::vector<Seg>& segs, bool portuguese) {
  Syl y;
  // (the run that holds the stressed vowel, else the first one with a vowel of the word's own division, else the first)
  std::vector<std::pair<size_t, size_t>> runs;
  for (size_t i = 0; i < segs.size();) {
    if (!segs[i].vowel) { ++i; continue; }
    size_t j = i;
    while (j < segs.size() && segs[j].vowel) ++j;
    runs.push_back({i, j});
    i = j;
  }
  if (runs.empty()) {
    y.onset = segs;
    return y;
  }
  size_t pick = 0;
  bool found = false;
  for (int pass = 0; pass < 2 && !found; ++pass)
    for (size_t r = 0; r < runs.size() && !found; ++r)
      for (size_t k = runs[r].first; k < runs[r].second; ++k)
        if (pass == 0 ? segs[k].stressed : segs[k].nuc) { pick = r; found = true; break; }
  y.onset.assign(segs.begin(), segs.begin() + long(runs[pick].first));
  placeVowels(std::vector<Seg>(segs.begin() + long(runs[pick].first), segs.begin() + long(runs[pick].second)), portuguese, &y);
  y.coda.insert(y.coda.end(), segs.begin() + long(runs[pick].second), segs.end());
  return y;
}

// Two words on one note. Their vowels meeting (the first ends in its vowel, the second begins with its own): one
// syllable of them. Else the second after the first, as written.
void join(Syl* a, const Syl& b, bool portuguese) {
  const bool contact = a->coda.empty() && b.onset.empty() && !a->nuc.empty() && !b.nuc.empty();
  if (!contact) {
    for (const std::vector<Seg>* part : {&b.onset, &b.lead, &b.nuc, &b.coda}) a->coda.insert(a->coda.end(), part->begin(), part->end());
    a->stressed = a->stressed || b.stressed;
    a->wordEnd = b.wordEnd;
    return;
  }
  std::vector<Seg> run = a->lead;
  run.insert(run.end(), a->nuc.begin(), a->nuc.end());
  run.insert(run.end(), b.lead.begin(), b.lead.end());
  run.insert(run.end(), b.nuc.begin(), b.nuc.end());
  // (across words every vowel but a glide by nature may be the note's: the choice is by stress and openness)
  for (Seg& s : run) s.nuc = !s.glideOnly;
  Syl y;
  y.onset = a->onset;
  y.wordStart = a->wordStart;
  y.wordEnd = b.wordEnd;
  y.light = a->light && b.light;
  placeVowels(run, portuguese, &y);
  y.coda.insert(y.coda.end(), b.coda.begin(), b.coda.end());
  y.stressed = y.stressed || a->stressed || b.stressed;
  *a = y;
}

// --- The sounds of the IPA, by puhuja's reader (the French reader's settings: p t k without a breath puff, a clear
// l; setIpaIberian: β ʝ ɾ ɨ).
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

void sounds(const std::vector<Seg>& from, bool glideSecond, std::vector<P>* ph, std::vector<puhuja::Synth::Shape>* art) {
  // The trilled r's length: two contacts of the tongue tip at puhuja's 26 a second (the first over at 37 ms, the
  // second at 75).
  static const float kTrillMs = float(knob("PJ_LYRICS_TRILL_MS", 80));
  for (size_t k = 0; k < from.size(); ++k) {
    Sound s;
    if (!soundOf(from[k].ipa, &s)) continue;
    if (from[k].nasal >= 0) s.shape.nasal = from[k].nasal;
    if (from[k].ipa == "r" && kTrillMs > 0) s.shape.ms = kTrillMs;
    if (glideSecond && k > 0) s.shape.nonSyllabic = true;
    ph->push_back(s.ph);
    art->push_back(s.shape);
  }
}

LyricSyl lyricOf(const Syl& y) {
  LyricSyl l;
  sounds(y.onset, false, &l.onset, &l.onsetArt);
  sounds(y.lead, false, &l.lead, &l.leadArt);
  sounds(y.nuc, true, &l.nucleus, &l.nucleusArt);
  sounds(y.coda, false, &l.coda, &l.codaArt);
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
  for (const Seg& s : y.onset) t += s.ipa;
  for (const Seg& s : y.lead) t += s.ipa + "\xcc\xaf";
  for (size_t k = 0; k < y.nuc.size(); ++k) t += y.nuc[k].ipa + (k ? "\xcc\xaf" : "") + (y.nuc[k].nasal > 0 && y.nuc[k].nasal < 1 ? "\xcc\x83" : "");
  for (const Seg& s : y.coda) t += s.ipa + (s.vowel && s.glideOnly ? "\xcc\xaf" : "");
  return t;
}

// --- The score's hint and the variety.
struct Hint { std::string lang, about; };
Hint& hint() {
  static Hint h;
  return h;
}

std::string lowerUtf8(const std::string& s) { return encode(decode(s)); }

bool hasAny(const std::string& hay, std::initializer_list<const char*> words, std::string* which) {
  for (const char* w : words)
    if (hay.find(w) != std::string::npos) {
      if (which) *which = w;
      return true;
    }
  return false;
}

// The variety of the language: forced by the knob, else by the score's xml:lang, else by the score's title and
// names and the words themselves, else the default (Latin America's Spanish, Brazil's Portuguese).
LyricLang varietyOf(bool spanishLang, const std::string& lowWords, std::string* why) {
  static const int kEs = int(knob("PJ_LYRICS_ES_VARIETY", 0));  // 0: by the rules, 1: Latin America, 2: Spain
  static const int kPt = int(knob("PJ_LYRICS_PT_VARIETY", 0));  // 0: by the rules, 1: Brazil, 2: Portugal
  const std::string xl = lowerUtf8(hint().lang), about = " " + lowerUtf8(hint().about) + " ";
  std::string which;
  auto say = [&](const std::string& s) { if (why) *why = s; };
  if (spanishLang) {
    if (kEs == 1) { say("PJ_LYRICS_ES_VARIETY=1"); return LyricLang::kSpanish; }
    if (kEs == 2) { say("PJ_LYRICS_ES_VARIETY=2"); return LyricLang::kSpanishSpain; }
    if (xl.compare(0, 2, "es") == 0 && xl.size() > 3) {
      say("the score's xml:lang " + hint().lang);
      return xl == "es-es" || xl == "es_es" ? LyricLang::kSpanishSpain : LyricLang::kSpanish;
    }
    // (vosotros and its verbs are Spain's alone)
    if (hasAny(lowWords, {" vosotros ", " vosotras ", " vuestr", " sois ", "\xc3\xa1is ", "\xc3\xa9is "}, &which)) {
      say("the words have Spain's vosotros (\"" + which + "\")");
      return LyricLang::kSpanishSpain;
    }
    if (hasAny(about, {"falla", "granados", "alb\xc3\xa9niz", "albeniz", "turina", "rodrigo", "obradors", "mompou", "montsalvatge", "toldr",
                       "guridi", "soroz", "chap\xc3\xad", "bret\xc3\xb3n", "barbieri", "chueca", "sarasate", "lorca", "t\xc3\xa1rrega", "zarzuela",
                       "flamenco", "copla", "jota", "seguidilla", "tonadilla", "espa\xc3\xb1", "andalu", "sevilla", "granada", "madrid", "castill",
                       "catalu", "aragon", "asturia", "galicia"}, &which)) {
      say("the score's title or names point to Spain (\"" + which + "\")");
      return LyricLang::kSpanishSpain;
    }
    say("the default (seseo; no sign of Spain in the score or the words)");
    return LyricLang::kSpanish;
  }
  if (kPt == 1) { say("PJ_LYRICS_PT_VARIETY=1"); return LyricLang::kPortuguese; }
  if (kPt == 2) { say("PJ_LYRICS_PT_VARIETY=2"); return LyricLang::kPortuguesePortugal; }
  if (xl.compare(0, 2, "pt") == 0 && xl.size() > 3) {
    say("the score's xml:lang " + hint().lang);
    return xl == "pt-pt" || xl == "pt_pt" ? LyricLang::kPortuguesePortugal : LyricLang::kPortuguese;
  }
  if (hasAny(about, {"fado", "lisboa", "portugal", "coimbra", "alfama", "mouraria", "am\xc3\xa1lia", "amalia rodrigues", "lopes-gra", "lopes gra",
                     "freitas branco", "vianna da motta", "oulman", "zeca afonso", "alentej", "minho ", "a\xc3\xa7ores"}, &which)) {
    say("the score's title or names point to Portugal (\"" + which + "\")");
    return LyricLang::kPortuguesePortugal;
  }
  if (hasAny(lowWords, {" fado", " lisboa", " mouraria", " alfama", " tejo ", " coimbra", " portugal"}, &which)) {
    say("the words point to Portugal (\"" + which.substr(1) + "\")");
    return LyricLang::kPortuguesePortugal;
  }
  say("the default (Brazil's; no sign of Portugal in the score or the words)");
  return LyricLang::kPortuguese;
}

// The words in lower case with a space before, between and after them, without punctuation.
std::string lowWordsOf(const std::vector<std::string>& texts) {
  std::string all = " ";
  for (const std::string& t : texts) {
    for (char32_t c : decode(t)) {
      if (c == '_' || c == 0x203f || c == 0xa0) all += ' ';
      else if (isLetter(c)) all += encode(U(1, c));
    }
    if (t.empty() || t.back() != '-') all += ' ';
  }
  return all;
}

// Marks of Spanish and of Portuguese in the words (weights: 2 a word or letter the other languages here do not
// have, 1 one they share with some).
struct Marks { int es = 0, pt = 0, esStrong = 0, ptStrong = 0; };
Marks marksOf(const std::string& low) {
  // (the words, without their punctuation, the inverted marks kept apart)
  std::vector<std::string> words;
  Marks m;
  {
    std::string cur;
    const U u = decode(low);
    for (char32_t c : u) {
      if (c == 0xbf || c == 0xa1) { m.es += 3; ++m.esStrong; continue; }  // (¿ ¡)
      if (isLetter(c)) cur += encode(U(1, c));
      else if (!cur.empty()) { words.push_back(cur); cur.clear(); }
    }
    if (!cur.empty()) words.push_back(cur);
  }
  static const std::map<std::string, int> kEs = {
      {"de", 1}, {"la", 1}, {"un", 1}, {"se", 1}, {"me", 1}, {"te", 1}, {"si", 1}, {"tu", 1}, {"adi\xc3\xb3s", 2}, {"vosotros", 2},
      {"m\xc3\xa9xico", 2}, {"espa\xc3\xb1" "a", 2}, {"jam\xc3\xa1s", 2}, {"mujer", 2}, {"lejos", 2}, {"el", 2}, {"los", 2}, {"las", 2}, {"y", 1}, {"del", 1}, {"muy", 2}, {"pero", 2}, {"yo", 2}, {"m\xc3\xa1s", 2}, {"m\xc3\xado", 2},
      {"m\xc3\xad" "a", 2}, {"t\xc3\xba", 2}, {"qu\xc3\xa9", 2}, {"quiero", 2}, {"quiere", 2}, {"coraz\xc3\xb3n", 2}, {"cuando", 2}, {"porque", 1},
      {"est\xc3\xa1", 1}, {"hay", 2}, {"soy", 2}, {"eres", 2}, {"sin", 2}, {"hasta", 2}, {"noche", 2}, {"mucho", 2}, {"aqu\xc3\xad", 2}, {"ya", 2},
      {"ni", 1}, {"es", 1}, {"en", 1}, {"con", 1}, {"mi", 1}, {"su", 1}, {"una", 1}, {"lo", 1}, {"que", 1}, {"como", 1}, {"por", 1},
      {"para", 1}, {"al", 1}, {"no", 1}, {"ay", 2}, {"dios", 2}, {"cielo", 1}, {"vida", 1}, {"tus", 2}, {"mis", 2}, {"sus", 2}, {"eso", 2},
      {"ese", 2}, {"\xc3\xa9l", 2}, {"ella", 1}, {"hoy", 2}, {"siempre", 2}, {"nunca", 1}, {"tambi\xc3\xa9n", 2}, {"donde", 1}, {"quien", 2},
      {"todo", 1}, {"nada", 1}, {"bien", 2}, {"ojos", 2}, {"beso", 1}, {"b\xc3\xa9same", 2}, {"cielito", 2}, {"lindo", 1}, {"linda", 1},
      {"se\xc3\xb1or", 2}, {"ni\xc3\xb1o", 2}, {"ni\xc3\xb1" "a", 2}, {"ma\xc3\xb1" "ana", 2}, {"tengo", 2}, {"tiene", 2}, {"voy", 2}, {"estoy", 2},
      {"vez", 1}, {"fuera", 2}, {"esta", 1}, {"este", 1}, {"\xc3\xbaltima", 1}, {"luna", 1}, {"sol", 1}, {"mar", 1}, {"alma", 1}, {"otra", 1},
      {"otro", 1}, {"nuestro", 2}, {"dime", 1}, {"canta", 1}, {"llorar", 2},
      {"lloras", 2}, {"llora", 2}, {"calle", 2}, {"ellos", 2}, {"all\xc3\xa1", 2}, {"all\xc3\xad", 2}, {"bella", 1}, {"hacia", 2}, {"desde", 1},
      {"entre", 1}, {"sobre", 1}, {"mientras", 2}, {"aunque", 2}, {"ahora", 2}, {"d\xc3\xad" "a", 2}, {"a\xc3\xb1o", 2}, {"sue\xc3\xb1o", 2},
      {"pueblo", 2}, {"puede", 2}, {"puedo", 2}, {"siento", 2}, {"tiempo", 2}, {"viento", 2}, {"fuego", 2}, {"muerte", 2}, {"nuevo", 2},
      {"bueno", 2}, {"buena", 2}, {"tierra", 2}, {"dulce", 1}, {"tuya", 2}, {"tuyo", 2}, {"suya", 2}, {"m\xc3\xado", 2}, {"ser\xc3\xa1", 1}};
  static const std::map<std::string, int> kPt = {
      {"de", 1}, {"se", 1}, {"me", 1}, {"te", 1}, {"o", 1}, {"os", 2}, {"as", 1}, {"um", 1}, {"uma", 2}, {"n\xc3\xa3o", 3}, {"com", 2}, {"meu", 2}, {"minha", 3}, {"voc\xc3\xaa", 3},
      {"\xc3\xa9", 2}, {"em", 2}, {"do", 1}, {"da", 1}, {"dos", 1}, {"das", 1}, {"na", 2}, {"nas", 2}, {"ao", 2}, {"aos", 2}, {"eu", 2},
      {"mais", 1}, {"mas", 1}, {"seu", 2}, {"teu", 2}, {"tua", 1}, {"sua", 1}, {"quem", 2}, {"tamb\xc3\xa9m", 2}, {"muito", 2}, {"muita", 2},
      {"cora\xc3\xa7\xc3\xa3o", 3}, {"saudade", 2}, {"ela", 2}, {"ele", 2}, {"isso", 2}, {"tudo", 2}, {"j\xc3\xa1", 2}, {"s\xc3\xb3", 2},
      {"nem", 2}, {"sem", 2}, {"pra", 2}, {"foi", 1}, {"vou", 2}, {"sou", 1}, {"tem", 2}, {"que", 1}, {"olha", 2}, {"coisa", 2}, {"linda", 1},
      {"lindo", 1}, {"cheia", 2}, {"gra\xc3\xa7" "a", 2}, {"vem", 2}, {"mim", 2}, {"num", 1}, {"numa", 2}, {"pelo", 1}, {"pela", 1}, {"meus", 2},
      {"minhas", 3}, {"s\xc3\xa3o", 3}, {"estou", 2}, {"quando", 1}, {"onde", 2}, {"hoje", 2}, {"noite", 2}, {"assim", 2}, {"aqui", 1},
      {"agora", 2}, {"n\xc3\xb3s", 2}, {"vida", 1}, {"e", 1}, {"como", 1}, {"por", 1}, {"para", 1}, {"todo", 1}, {"nada", 1}, {"no", 1},
      {"chega", 2}, {"vai", 1}, {"fica", 2}, {"tristeza", 1}, {"beleza", 2}, {"ent\xc3\xa3o", 3}, {"at\xc3\xa9", 2}, {"depois", 2}, {"sempre", 1},
      {"nunca", 1}, {"esta", 1}, {"este", 1}, {"essa", 2}, {"esse", 2}, {"aquele", 2}, {"dia", 1}, {"sol", 1}, {"mar", 1}, {"alma", 1},
      {"outra", 2}, {"outro", 2}, {"nosso", 2}, {"nossa", 2}, {"deus", 2}, {"c\xc3\xa9u", 2}, {"m\xc3\xa3" "e", 3}, {"p\xc3\xa3o", 3},
      {"m\xc3\xa3o", 3}, {"irm\xc3\xa3o", 3}, {"can\xc3\xa7\xc3\xa3o", 3}, {"paix\xc3\xa3o", 3}, {"ilus\xc3\xa3o", 3}, {"solid\xc3\xa3o", 3},
      {"olhos", 2}, {"olhar", 2}, {"sonho", 2}, {"tenho", 2}, {"venho", 2}, {"amanh\xc3\xa3", 3}, {"manh\xc3\xa3", 3}, {"doce", 1}, {"sobre", 1},
      {"entre", 1}, {"desde", 1}, {"porque", 1}, {"est\xc3\xa1", 1}, {"dor", 2}, {"flor", 1}, {"ser", 1}, {"quero", 1},
      {"lua", 2}, {"rua", 2}, {"bom", 2}, {"boa", 2}, {"bem", 2}, {"novo", 1}, {"fogo", 2}, {"morte", 1}, {"terra", 1}, {"vez", 1}, {"ser\xc3\xa1", 1}};
  for (const std::string& w : words) {
    if (auto it = kEs.find(w); it != kEs.end()) { m.es += it->second; m.esStrong += it->second >= 2; }
    if (auto it = kPt.find(w); it != kPt.end()) { m.pt += it->second; m.ptStrong += it->second >= 2; }
    // (letters and endings: ñ, -ción, ll; ã, õ, lh, nh, -ção, -ões)
    if (w.find("\xc3\xb1") != std::string::npos) { m.es += 3; ++m.esStrong; }
    if (w.size() > 5 && w.compare(w.size() - 5, 5, "ci\xc3\xb3n") == 0) { m.es += 2; ++m.esStrong; }
    if (w.size() > 4 && w.compare(w.size() - 4, 4, "idad") == 0) { m.es += 2; ++m.esStrong; }
    if (w.size() > 3 && (w.compare(w.size() - 3, 3, "\xc3\xb3n") == 0 || w.compare(w.size() - 3, 3, "\xc3\xad" "a") == 0)) { m.es += 2; ++m.esStrong; }
    if (w.size() > 3 && w.compare(0, 2, "ll") == 0) { m.es += 2; ++m.esStrong; }
    for (size_t at = w.find("ue"); at != std::string::npos && at > 0; at = w.find("ue", at + 1))  // (fuera, puede, sueño: ue between consonants)
      if (at + 2 < w.size() && !std::strchr("aeiouqg", w[at - 1]) && uint8_t(w[at - 1]) < 0x80 && !std::strchr("aeiou", w[at + 2]) && uint8_t(w[at + 2]) < 0x80) { m.es += 1; break; }
    if (w.find("\xc3\xa3") != std::string::npos || w.find("\xc3\xb5") != std::string::npos) { m.pt += 3; ++m.ptStrong; }
    for (const char* d : {"lh", "nh"}) {
      const size_t at = w.find(d);
      if (at != std::string::npos && at + 2 < w.size() && std::strchr("aeiou", w[at + 2])) { m.pt += 2; ++m.ptStrong; }
    }
    if (w.size() > 4 && w.compare(w.size() - 4, 4, "dade") == 0) { m.pt += 2; ++m.ptStrong; }
  }
  return m;
}

}  // namespace

bool lyricIberian(LyricLang l) {
  return l == LyricLang::kSpanish || l == LyricLang::kSpanishSpain || l == LyricLang::kPortuguese || l == LyricLang::kPortuguesePortugal;
}

void setLyricScoreHint(const std::string& xmlLang, const std::string& about) {
  hint().lang = xmlLang;
  hint().about = about;
}

std::string lyricScoreAbout() { return hint().about; }

bool lyricIberianByCode(const std::string& code, const std::vector<std::string>& texts, LyricLang* lang) {
  std::string c;
  for (char ch : code) c.push_back(ch == '_' ? '-' : char(std::tolower(uint8_t(ch))));
  if (c == "es") { *lang = varietyOf(true, lowWordsOf(texts), nullptr); return true; }
  if (c == "pt") { *lang = varietyOf(false, lowWordsOf(texts), nullptr); return true; }
  if (c == "es-es") { *lang = LyricLang::kSpanishSpain; return true; }
  if (c.compare(0, 3, "es-") == 0) { *lang = LyricLang::kSpanish; return true; }  // (es-419, es-mx, es-ar, es-la ...)
  if (c == "pt-pt") { *lang = LyricLang::kPortuguesePortugal; return true; }
  if (c.compare(0, 3, "pt-") == 0) { *lang = LyricLang::kPortuguese; return true; }
  return false;
}

LyricLang iberianGuess(const std::string& low, LyricLang other, int otherScore) {
  // (the score names its words' language)
  const std::string xl = lowerUtf8(hint().lang);
  if (xl.compare(0, 2, "es") == 0 && (xl.size() == 2 || xl[2] == '-' || xl[2] == '_')) return varietyOf(true, low, nullptr);
  if (xl.compare(0, 2, "pt") == 0 && (xl.size() == 2 || xl[2] == '-' || xl[2] == '_')) return varietyOf(false, low, nullptr);
  const Marks m = marksOf(low);
  const bool spanishLang = m.es > m.pt || (m.es == m.pt && m.esStrong >= m.ptStrong);
  const int mine = spanishLang ? m.es : m.pt, strong = spanishLang ? m.esStrong : m.ptStrong;
  // The other languages' marks count one each; here a word the languages share counts one and a mark of the
  // language alone two or three. The words are Spanish or Portuguese with two such marks at least and more weight
  // than the best other language's count.
  // With no mark of any other language: one such mark and a weight of three.
  const bool sure = strong >= 2 && mine > otherScore, alone = otherScore == 0 && strong >= 1 && mine >= 3;
  if (!sure && !alone) return other;
  return varietyOf(spanishLang, low, nullptr);
}

std::string lyricLanguageWhy(const std::vector<std::string>& texts, LyricLang lang) {
  if (!lyricIberian(lang)) return "";
  const std::string low = lowWordsOf(texts);
  const bool spanishLang = lang == LyricLang::kSpanish || lang == LyricLang::kSpanishSpain;
  std::string why;
  const LyricLang byRule = varietyOf(spanishLang, low, &why);
  const Marks m = marksOf(low);
  char b[160];
  std::snprintf(b, sizeof b, "marks of Spanish %d, of Portuguese %d; ", m.es, m.pt);
  if (byRule != lang) why = "chosen by PJ_SINGER_LANG (the rules would say " + std::string(lyricLanguageName(byRule)) + ": " + why + ")";
  return std::string(b) + "the variety: " + why;
}

void iberianSetup(LyricLang lang, puhuja::Synth& synth) {
  if (const puhuja::Language* L = puhuja::findLanguage("fr")) puhuja::languageSetup(*L, synth);  // (p t k without a breath puff, a clear l)
  synth.setIpaReadings({});  // (not the close e, o, ø of French)
  synth.setIpaIberian(true);
  // (Portugal's l is dark in every place)
  static const bool kDarkL = knob("PJ_LYRICS_PT_DARK_L", 1) > 0;
  if (lang == LyricLang::kPortuguesePortugal && kDarkL) synth.setDarkL(true);
}

std::vector<LyricSyl> iberianSyllables(const std::vector<std::string>& texts, LyricLang lang) {
  const bool spanishLang = lang == LyricLang::kSpanish || lang == LyricLang::kSpanishSpain;
  const bool castilian = lang == LyricLang::kSpanishSpain, eu = lang == LyricLang::kPortuguesePortugal;
  // The words: each one's written syllables (a text's parts: an elision "_", an undertie or a space in it parts two
  // words on one note), the notes they are on, and whether a stop follows.
  struct Word {
    std::vector<U> syl;
    std::vector<size_t> note;
    bool breakAfter = false, breakBefore = false;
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
        U p = pieces[pc];
        const bool goesOn = pc + 1 == pieces.size() && !p.empty() && p.back() == '-';
        U l;
        bool stop = false, open = false;
        for (char32_t c : p) {
          if (isLetter(c)) l.push_back(c);
          else if (c == ',' || c == ';' || c == ':' || c == '.' || c == '!' || c == '?') stop = true;
          else if (c == 0xbf || c == 0xa1) open = true;
        }
        if (l.empty()) continue;  // (a dash, an extender's mark: the word goes on)
        if (open && cur.syl.empty()) cur.breakBefore = true;
        cur.syl.push_back(l);
        cur.note.push_back(i);
        if (stop) cur.breakAfter = true;
        if (!goesOn) flush();
      }
    }
    flush();
  }
  std::vector<std::vector<Syl>> onNote(texts.size());
  int prev = kPause;
  U prevWord;
  for (size_t wi = 0; wi < words.size(); ++wi) {
    const Word& wd = words[wi];
    U w;
    std::vector<int> sylOf;
    for (size_t k = 0; k < wd.syl.size(); ++k) {
      w += wd.syl[k];
      sylOf.insert(sylOf.end(), wd.syl[k].size(), int(k));
    }
    Ctx ctx;
    ctx.prev = wd.breakBefore ? kPause : prev;
    ctx.prevWord = prevWord;
    if (!wd.breakAfter && wi + 1 < words.size() && !words[wi + 1].breakBefore)
      for (const U& s : words[wi + 1].syl) {
        for (char32_t c : s)
          if (c != 'h' && !ctx.next) ctx.next = c;
        if (ctx.next) break;
      }
    const bool one = wd.syl.size() == 1;
    const bool light = one && (spanishLang ? esLight() : ptClitic()).count(w) > 0;
    int last = kPause;
    std::vector<Seg> segs = spanishLang ? spanish(w, castilian, light, ctx, &last) : portuguese(w, eu, ptClitic().count(w) > 0, ctx, &last);
    if (spanishLang && andaluzOn()) {  // (the cante's Andalusian diction: src/lyrics_andaluz.h)
      std::vector<AndaluzSound> as;
      for (size_t k = 0; k < segs.size(); ++k) as.push_back({segs[k].ipa, segs[k].at, segs[k].vowel, segs[k].stressed, int(k)});
      andaluzWord(w, ctx.next, &as);
      std::vector<Seg> kept;
      for (const AndaluzSound& a : as) kept.push_back(segs[size_t(a.src)]), kept.back().ipa = a.ipa;
      segs = std::move(kept);
    }
    prev = wd.breakAfter ? kPause : last;
    prevWord = w;
    bool anyStress = false;
    std::vector<Syl> syls(wd.syl.size());
    for (size_t k = 0; k < wd.syl.size(); ++k) {
      std::vector<Seg> mine;
      for (const Seg& s : segs)
        if (sylOf[size_t(s.at)] == int(k)) mine.push_back(s);
      syls[k] = assemble(mine, !spanishLang);
      syls[k].wordStart = k == 0;
      syls[k].wordEnd = k + 1 == wd.syl.size();
      syls[k].light = light;
      anyStress = anyStress || syls[k].stressed;
    }
    if (one && !light && !anyStress) syls[0].stressed = true;
    for (size_t k = 0; k < syls.size(); ++k) onNote[wd.note[k]].push_back(syls[k]);
  }
  std::vector<LyricSyl> done(texts.size());
  std::string trace;
  for (size_t i = 0; i < texts.size(); ++i) {
    if (onNote[i].empty()) {
      done[i].nucleus = {P::Schwa};
      done[i].text = texts[i];
      continue;
    }
    Syl y = onNote[i][0];
    for (size_t k = 1; k < onNote[i].size(); ++k) join(&y, onNote[i][k], !spanishLang);
    done[i] = lyricOf(y);
    done[i].text = texts[i];
    trace += (y.wordStart ? " " : ".") + ipaOf(y);
  }
  static const bool kTrace = knob("PJ_LYRICS_TRACE", 0) > 0;
  if (kTrace) std::fprintf(stderr, "lyrics %s:%s\n", lang == LyricLang::kSpanish ? "es-419" : castilian ? "es-ES" : eu ? "pt-PT" : "pt-BR", trace.c_str());
  return done;
}

}  // namespace pajupilli
