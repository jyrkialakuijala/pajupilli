// MusicXML scores read for -play: see musicxml.h.
#include "musicxml.h"

#include <zlib.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <tuple>
#include <set>
#include <string>
#include <vector>

#include "knob.h"
#include "lyrics.h"
#include "lyrics_arabic.h"
#include "lyrics_iberian.h"
#include "sing_soul.h"
#include "lyrics_westafrican.h"
#include "lyrics_zh.h"
#include "lyrics_finnic.h"

namespace pajupilli {
namespace {

// --- A small XML reader: elements, attributes, text (entities resolved); comments, the declaration, the
// doctype and processing instructions skipped; CDATA kept as text.
struct XNode {
  std::string tag, text;
  std::vector<std::pair<std::string, std::string>> attr;
  std::vector<XNode> kids;
  const char* get(const char* name) const {
    for (const auto& a : attr)
      if (a.first == name) return a.second.c_str();
    return nullptr;
  }
  const XNode* kid(const char* name) const {
    for (const XNode& k : kids)
      if (k.tag == name) return &k;
    return nullptr;
  }
  std::string kidText(const char* name) const {
    const XNode* k = kid(name);
    return k ? k->text : std::string();
  }
  double kidNum(const char* name, double def) const {
    const XNode* k = kid(name);
    if (!k || k->text.empty()) return def;
    return std::atof(k->text.c_str());
  }
};

void appendUtf8(std::string* s, unsigned c) {
  if (c < 0x80) s->push_back(char(c));
  else if (c < 0x800) { s->push_back(char(0xc0 | c >> 6)); s->push_back(char(0x80 | (c & 63))); }
  else if (c < 0x10000) { s->push_back(char(0xe0 | c >> 12)); s->push_back(char(0x80 | ((c >> 6) & 63))); s->push_back(char(0x80 | (c & 63))); }
  else { s->push_back(char(0xf0 | c >> 18)); s->push_back(char(0x80 | ((c >> 12) & 63))); s->push_back(char(0x80 | ((c >> 6) & 63))); s->push_back(char(0x80 | (c & 63))); }
}

std::string unescape(const char* a, const char* b) {
  std::string s;
  s.reserve(size_t(b - a));
  while (a < b) {
    if (*a != '&') { s.push_back(*a++); continue; }
    const char* e = static_cast<const char*>(std::memchr(a, ';', size_t(b - a)));
    if (!e || e - a > 10) { s.push_back(*a++); continue; }
    const std::string ent(a + 1, e);
    if (ent == "amp") s += '&';
    else if (ent == "lt") s += '<';
    else if (ent == "gt") s += '>';
    else if (ent == "quot") s += '"';
    else if (ent == "apos") s += '\'';
    else if (!ent.empty() && ent[0] == '#') appendUtf8(&s, unsigned(ent.size() > 1 && (ent[1] == 'x' || ent[1] == 'X') ? std::strtoul(ent.c_str() + 2, nullptr, 16) : std::strtoul(ent.c_str() + 1, nullptr, 10)));
    else s.append(a, e + 1);
    a = e + 1;
  }
  return s;
}

class XmlReader {
 public:
  XmlReader(const char* a, const char* b) : p_(a), end_(b) {}
  bool read(XNode* root, std::string* err) {
    std::vector<XNode*> stack{root};
    while (p_ < end_) {
      if (*p_ != '<') {
        const char* t = p_;
        while (p_ < end_ && *p_ != '<') ++p_;
        if (stack.size() > 1) stack.back()->text += unescape(t, p_);
        continue;
      }
      if (startsWith("<!--")) { skipPast("-->"); continue; }
      if (startsWith("<![CDATA[")) {
        const char* t = p_ + 9;
        skipPast("]]>");
        if (stack.size() > 1) stack.back()->text.append(t, std::max(t, p_ - 3));
        continue;
      }
      if (startsWith("<?")) { skipPast("?>"); continue; }
      if (startsWith("<!")) { skipDoctype(); continue; }
      if (startsWith("</")) {
        skipPast(">");
        if (stack.size() > 1) stack.pop_back();
        continue;
      }
      ++p_;
      XNode n;
      while (p_ < end_ && !std::isspace(uint8_t(*p_)) && *p_ != '>' && *p_ != '/') n.tag.push_back(*p_++);
      bool selfClose = false;
      while (p_ < end_) {
        while (p_ < end_ && std::isspace(uint8_t(*p_))) ++p_;
        if (p_ >= end_) break;
        if (*p_ == '/') { selfClose = true; ++p_; continue; }
        if (*p_ == '>') { ++p_; break; }
        std::string name;
        while (p_ < end_ && *p_ != '=' && !std::isspace(uint8_t(*p_)) && *p_ != '>' && *p_ != '/') name.push_back(*p_++);
        while (p_ < end_ && std::isspace(uint8_t(*p_))) ++p_;
        std::string value;
        if (p_ < end_ && *p_ == '=') {
          ++p_;
          while (p_ < end_ && std::isspace(uint8_t(*p_))) ++p_;
          if (p_ < end_ && (*p_ == '"' || *p_ == '\'')) {
            const char q = *p_++;
            const char* v = p_;
            while (p_ < end_ && *p_ != q) ++p_;
            value = unescape(v, p_);
            if (p_ < end_) ++p_;
          }
        }
        if (!name.empty()) n.attr.push_back({name, value});
      }
      stack.back()->kids.push_back(std::move(n));
      if (!selfClose) stack.push_back(&stack.back()->kids.back());
    }
    if (root->kids.empty()) { *err = "no XML elements"; return false; }
    return true;
  }

 private:
  bool startsWith(const char* s) const { const size_t n = std::strlen(s); return size_t(end_ - p_) >= n && std::memcmp(p_, s, n) == 0; }
  void skipPast(const char* s) {
    const size_t n = std::strlen(s);
    while (p_ < end_ && !(size_t(end_ - p_) >= n && std::memcmp(p_, s, n) == 0)) ++p_;
    p_ = std::min(end_, p_ + n);
  }
  void skipDoctype() {  // (an internal subset in brackets)
    int depth = 0;
    while (p_ < end_) {
      const char c = *p_++;
      if (c == '[') ++depth;
      else if (c == ']') --depth;
      else if (c == '>' && depth <= 0) return;
    }
  }
  const char* p_;
  const char* end_;
};

// --- The zip container (.mxl): its central directory, each member stored or deflated.
uint32_t le(const uint8_t* p, int n) {
  uint32_t v = 0;
  for (int i = n - 1; i >= 0; --i) v = v << 8 | p[i];
  return v;
}

bool unzipMember(const std::vector<uint8_t>& z, const std::string& want, std::string* out, std::vector<std::string>* names) {
  if (z.size() < 22) return false;
  size_t eocd = std::string::npos;
  for (size_t i = z.size() - 22 + 1; i-- > 0 && i + 22 + 65536 >= z.size();)
    if (le(&z[i], 4) == 0x06054b50) { eocd = i; break; }
  if (eocd == std::string::npos) return false;
  const uint32_t count = le(&z[eocd + 10], 2), cdOff = le(&z[eocd + 16], 4);
  size_t p = cdOff;
  for (uint32_t k = 0; k < count && p + 46 <= z.size(); ++k) {
    if (le(&z[p], 4) != 0x02014b50) return false;
    const uint32_t method = le(&z[p + 10], 2), csize = le(&z[p + 20], 4), usize = le(&z[p + 24], 4);
    const uint32_t nlen = le(&z[p + 28], 2), xlen = le(&z[p + 30], 2), clen = le(&z[p + 32], 2), loc = le(&z[p + 42], 4);
    if (p + 46 + nlen > z.size()) return false;
    const std::string name(z.begin() + long(p + 46), z.begin() + long(p + 46 + nlen));
    p += 46 + nlen + xlen + clen;
    if (names) names->push_back(name);
    if (name != want) continue;
    const size_t locOff = loc;
    if (locOff > z.size() || z.size() - locOff < 30 || le(&z[locOff], 4) != 0x04034b50) return false;
    const size_t hdrExtra = size_t(le(&z[locOff + 26], 2)) + size_t(le(&z[locOff + 28], 2));
    if (z.size() - locOff - 30 < hdrExtra) return false;
    const size_t data = locOff + 30 + hdrExtra;
    if (csize > z.size() - data) return false;
    if (method == 0) { out->assign(z.begin() + long(data), z.begin() + long(data + csize)); return true; }
    if (method != 8) return false;
    z_stream s{};
    if (inflateInit2(&s, -15) != Z_OK) return false;
    s.next_in = const_cast<Bytef*>(&z[data]);
    s.avail_in = csize;
    out->clear();
    if (usize > 0 && usize <= (1u << 28)) out->reserve(usize);
    constexpr size_t kMaxXml = 256u << 20;  // 256 MiB cap against corrupt/zip-bomb streams
    char chunk[65536];
    int r = Z_OK;
    do {
      s.next_out = reinterpret_cast<Bytef*>(chunk);
      s.avail_out = sizeof chunk;
      r = inflate(&s, Z_NO_FLUSH);
      if (r != Z_OK && r != Z_STREAM_END) { inflateEnd(&s); return false; }
      const size_t have = sizeof chunk - s.avail_out;
      if (out->size() + have > kMaxXml) { inflateEnd(&s); return false; }
      out->append(chunk, have);
    } while (r != Z_STREAM_END);
    inflateEnd(&s);
    return true;
  }
  return false;
}

bool readScoreText(const std::string& path, std::string* xml, std::string* err) {
  std::ifstream f(path, std::ios::binary);
  if (!f) { *err = "cannot open " + path; return false; }
  std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
  if (d.size() >= 4 && d[0] == 'P' && d[1] == 'K') {
    std::vector<std::string> names;
    std::string container, root;
    unzipMember(d, "\x01", &container, &names);  // (the names only)
    if (unzipMember(d, "META-INF/container.xml", &container, nullptr)) {
      XNode c;
      std::string e;
      if (XmlReader(container.data(), container.data() + container.size()).read(&c, &e)) {
        std::function<void(const XNode&)> find = [&](const XNode& n) {
          if (n.tag == "rootfile" && root.empty() && n.get("full-path")) root = n.get("full-path");
          for (const XNode& k : n.kids) find(k);
        };
        find(c);
      }
    }
    if (root.empty())
      for (const std::string& n : names)
        if (n.rfind("META-INF", 0) != 0 && (n.size() > 4 && (n.substr(n.size() - 4) == ".xml" || n.find(".musicxml") != std::string::npos))) { root = n; break; }
    if (root.empty() || !unzipMember(d, root, xml, nullptr)) { *err = "no score in the archive " + path; return false; }
    return true;
  }
  xml->assign(d.begin(), d.end());
  return true;
}

// --- The score as performed.
struct PNote {
  int part = 0;
  double q = 0, len = 0;  // quarter notes from the start of the performance
  int key = 60;
  bool rest = false, chord = false, grace = false, slash = false;
  double graceLen = 0.25;  // (a grace note's own written value, quarters)
  int voice = 1, staff = 1;
  bool tieStart = false, tieStop = false;
  bool stacc = false, staccatissimo = false, portato = false, tenuto = false, slurred = false;
  int accent = 0;
  char orn = 0;           // 't' trill, 'M' upper mordent (MusicXML inverted-mordent), 'm' lower, 'u' turn, 'U' inverted turn
  int upper = 0, lower = 0;  // the ornament's neighbours (keys)
  int trem = 0, tremType = 0;  // strokes; 1 single, 2 start of a two-note tremolo, 3 its end
  bool arp = false, arpDown = false;
  bool fermata = false;
  bool caesura = false, breath = false;  // (a caesura after the note: time stops; a breath mark: a lift taken from it)
  int bow = 0;            // +1 down-bow, -1 up-bow (<technical>)
  bool pizzNote = false, harmonic = false;
  std::string lyric;
  int vel = 80;
  bool merged = false;  // (a tie's continuation, joined to the note before)
  int line = 0;  // (a sung part's line: 0 the top voice, then the voices and divisi under it, each its own singer)
};

struct DynMark { double q; int vel; int kind; int second; };  // kind 0 a level, 1 sf (that note), 2 fp (vel, then second)
struct Wedge { double a, b; int sign; };
struct TempoMark { double q; double qpm; };
struct Ctrl { double q; int part; uint8_t cc, val; };

int stepOf(char c) {
  switch (c) {
    case 'C': return 0; case 'D': return 2; case 'E': return 4; case 'F': return 5;
    case 'G': return 7; case 'A': return 9; case 'B': return 11; default: return 0;
  }
}

// The alteration a key signature gives a step (sharps: F C G D A E B; flats the other way).
int keyAlter(int fifths, char step) {
  static const char kOrder[] = "FCGDAEB";
  const char* p = std::strchr(kOrder, std::toupper(uint8_t(step)));
  if (!p) return 0;
  const int at = int(p - kOrder);
  if (fifths > 0) return at < fifths ? 1 : 0;
  if (fifths < 0) return 6 - at < -fifths ? -1 : 0;
  return 0;
}

// The diatonic neighbour of a written note (dir +1 above, -1 below) in the key, its accidental given or not.
int neighbour(char step, int octave, int fifths, int dir, int accidental /* 99: none */) {
  static const char kSteps[] = "CDEFGAB";
  const char* p = std::strchr(kSteps, std::toupper(uint8_t(step)));
  int i = (p ? int(p - kSteps) : 0) + dir;
  if (i > 6) { i = 0; ++octave; }
  if (i < 0) { i = 6; --octave; }
  const char s = kSteps[i];
  const int alter = accidental != 99 ? accidental : keyAlter(fifths, s);
  return (octave + 1) * 12 + stepOf(s) + alter;
}

int dynVel(const std::string& d) {
  static const std::map<std::string, int> kV = {
      {"pppppp", 10}, {"ppppp", 14}, {"pppp", 18}, {"ppp", 25}, {"pp", 36}, {"p", 49}, {"mp", 64}, {"mf", 80},
      {"f", 96}, {"ff", 112}, {"fff", 122}, {"ffff", 126}, {"fffff", 127}, {"ffffff", 127}, {"pf", 80}, {"n", 10}};
  auto it = kV.find(d);
  return it == kV.end() ? -1 : it->second;
}

std::string lower(std::string s) {
  for (char& c : s) c = char(std::tolower(uint8_t(c)));
  return s;
}

int verseOf(const XNode& lyric, int order) {
  const char* n = lyric.get("number");
  if (!n) return order + 1;
  std::string s(n);
  size_t e = s.size();
  while (e > 0 && !std::isdigit(uint8_t(s[e - 1]))) --e;
  size_t b = e;
  while (b > 0 && std::isdigit(uint8_t(s[b - 1]))) --b;
  return b < e ? std::atoi(s.substr(b, e - b).c_str()) : order + 1;
}

// A lyric's text: its syllables (an elision joins two on one note: "_"), "-" when the word goes on.
std::string lyricText(const XNode& l) {
  std::string t;
  for (const XNode& k : l.kids) {
    if (k.tag == "text") t += k.text;
    else if (k.tag == "elision") t += '_';
  }
  // (a dash or a space drawn before or after the syllable: not part of it)
  static const char* kMarks[] = {" ", "-", "\xc2\xa0", "\xe2\x80\x93", "\xe2\x80\x94"};  // (space, hyphen, no-break space, en and em dash)
  for (bool again = true; again && !t.empty();) {
    again = false;
    for (const char* m : kMarks) {
      const size_t n = std::strlen(m);
      if (t.size() >= n && t.compare(0, n, m) == 0) { t.erase(0, n); again = true; }
      if (t.size() >= n && t.compare(t.size() - n, n, m) == 0) { t.erase(t.size() - n); again = true; }
    }
  }
  const std::string syl = l.kidText("syllabic");
  if (!t.empty() && (syl == "begin" || syl == "middle")) t += '-';
  return t;
}

// A string part's words naming the string to play on (src/fingering.h, CC 82): "sul G", "sul D", "sul A", "sul C",
// "sul E", "sulla corda di sol" (re, la, do, mi), "G-Saite", "sur la corde de sol", "IV", "sul IV", "III corda", "4e
// corde", "sul una corda" (99: one string, the director's), and "ord.", "modo ordinario", "nat.", "naturale",
// "normale" ending it (0). -1: not such words.
static int stringWords(std::string w) {
  while (!w.empty() && (w.back() == ' ' || w.back() == '.' || w.back() == '-' || w.back() == '_')) w.pop_back();
  while (!w.empty() && (w.front() == ' ' || w.front() == '(')) w.erase(w.begin());
  if (!w.empty() && w.back() == ')') w.pop_back();
  for (const char* e : {"ord", "ordinario", "modo ordinario", "nat", "naturale", "normale", "norm", "modo naturale"})
    if (w == e) return 0;
  if (w.find("una corda") != std::string::npos && w.find("sul") != std::string::npos) return 99;
  auto letter = [](const std::string& x) -> int {
    if (x == "g" || x == "sol") return 107;
    if (x == "d" || x == "re" || x == "r\xc3\xa9") return 102;
    if (x == "a" || x == "la") return 109;
    if (x == "c" || x == "do" || x == "ut") return 100;
    if (x == "e" || x == "mi") return 104;
    return -1;
  };
  auto roman = [](const std::string& x) -> int {
    if (x == "i" || x == "1" || x == "1e" || x == "1st") return 1;
    if (x == "ii" || x == "2" || x == "2e" || x == "2nd") return 2;
    if (x == "iii" || x == "3" || x == "3e" || x == "3rd") return 3;
    if (x == "iv" || x == "4" || x == "4e" || x == "4th") return 4;
    return -1;
  };
  std::vector<std::string> tok;
  {
    std::string cur;
    for (char c : w) {
      if (c == ' ' || c == '-' || c == '.' || c == ',') { if (!cur.empty()) tok.push_back(cur), cur.clear(); }
      else cur += c;
    }
    if (!cur.empty()) tok.push_back(cur);
  }
  if (tok.empty() || tok.size() > 6) return -1;
  // "sul X [string|corda|saite]", "sulla corda di X", "sur la corde de X", "X saite", "X string", "IV [corda]", "sul IV"
  size_t i = 0;
  const bool sul = tok[0] == "sul" || tok[0] == "sulla" || tok[0] == "sur" || tok[0] == "auf" || tok[0] == "on";
  if (sul) ++i;
  while (i < tok.size() && (tok[i] == "la" || tok[i] == "der" || tok[i] == "the" || tok[i] == "corda" || tok[i] == "corde" || tok[i] == "di" ||
                            tok[i] == "de" || tok[i] == "du") && i + 1 < tok.size())
    ++i;
  if (i >= tok.size()) return -1;
  int v = roman(tok[i]);
  if (v < 0 && (sul || i + 1 < tok.size())) v = letter(tok[i]);
  if (v < 0) return -1;
  // what may follow: the string's word, nothing else
  for (size_t k = i + 1; k < tok.size(); ++k)
    if (tok[k] != "string" && tok[k] != "corda" && tok[k] != "corde" && tok[k] != "saite" && tok[k] != "c" && tok[k] != "str") return -1;
  // a bare letter ("G") is not enough: a word or "sul" with it; a bare roman numeral (a string part's "IV") is
  if (v >= 100 && !sul && i + 1 >= tok.size()) return -1;
  // a bare number ("1.", "2.": the desks of a divided part) is not a string either
  if (v < 100 && !sul && i + 1 >= tok.size() && tok[i][0] >= '0' && tok[i][0] <= '9') return -1;
  return v;
}

// A direction's words as whole words: lower case, the accents of Latin letters taken off (à a, é e, ö o, ß ss, ...),
// anything else not a letter or a digit a break; dot: the word was written with a dot after it, an abbreviation
// ("string." is stringendo, "strings" and "string" are not); cap: written with a capital. Before, the words were
// searched for pieces: "rit" in "con spirito", "spiritoso" and "ritmico" slowed the music, "cresc" in "decresc."
// made it louder, "string" in "strings" hastened it.
struct Word { std::string w; bool dot = false, cap = false; };
static std::vector<Word> plainWords(const std::string& s) {
  std::vector<Word> out;
  std::string cur;
  bool cap = false;
  auto end = [&](bool dot) {
    if (!cur.empty()) out.push_back({cur, dot, cap});
    cur.clear();
  };
  for (size_t i = 0; i < s.size(); ++i) {
    const uint8_t c = uint8_t(s[i]);
    if (std::isalnum(c)) {
      if (cur.empty()) cap = std::isupper(c);
      cur += char(std::tolower(c));
      continue;
    }
    if (c == 0xc3 && i + 1 < s.size()) {  // (Latin-1's letters in UTF-8: their plain letter)
      const uint8_t raw = uint8_t(s[++i]), d = raw | 0x20;  // (upper case to lower: À 0x80 .. Þ 0x9e, à 0xa0 .. þ 0xbe)
      const char* m = raw == 0x9f ? "ss" : d <= 0xa5 ? "a" : d == 0xa7 ? "c" : d >= 0xa8 && d <= 0xab ? "e" : d >= 0xac && d <= 0xaf ? "i" : d == 0xb1 ? "n" :
                      (d >= 0xb2 && d <= 0xb6) || d == 0xb8 ? "o" : d >= 0xb9 && d <= 0xbc ? "u" : d == 0xbd || d == 0xbf ? "y" : "";
      if (*m) {
        if (cur.empty()) cap = raw < 0xa0 && raw != 0x9f;
        cur += m;
        continue;
      }
      end(false);
      continue;
    }
    if (c >= 0x80) {  // (other letters: kept as they are)
      if (cur.empty()) cap = false;
      cur += char(c);
      continue;
    }
    end(c == '.');
  }
  end(false);
  return out;
}

static bool oneOf(const std::string& w, std::initializer_list<const char*> l) {
  for (const char* x : l)
    if (w == x) return true;
  return false;
}

// What a direction's words say of the tempo as it goes: a gradual slowing (x < 1, "rit.", "rall.", "allargando",
// "en retenant", "zurückhaltend"), slowing and dying away ("smorzando", "morendo", "calando", "perdendosi": also
// softer), a gradual hastening (x > 1, "accel.", "stringendo", "string.", "en pressant"), back to the tempo ("a
// tempo", "im Tempo", "au mouvement"; to the first: "Tempo I", "Tempo primo", "come prima", "Erstes Tempo", "1er
// mouvement"); and louder or softer ("cresc.", "dim.", "decresc.").
struct WordsSay { double gradual = 0; bool aTempo = false, primo = false, mezza = false, dolce = false, marcato = false; int dyn = 0, pizz = 0, sord = 0; };
static WordsSay wordsSay(const std::vector<Word>& t) {
  WordsSay r;
  for (size_t i = 0; i < t.size(); ++i) {
    const std::string& w = t[i].w;
    const std::string next = i + 1 < t.size() ? t[i + 1].w : "";
    // ("senza sord.", "ohne Dämpfer", "sans sourdine", "via sordino": mute off, before the negation skip)
    if (oneOf(w, {"senza", "sans", "ohne", "via"}) && oneOf(next, {"sord", "sordino", "sordini", "sourdine", "dampfer", "mute"})) {
      r.sord = -1;
      ++i;
      continue;
    }
    if (w == "non" && oneOf(next, {"pizz", "pizzicato"})) { r.pizz = -1; ++i; continue; }
    // ("non ritenuto", "nicht zurückhalten", "senza rall.", "sans ralentir": not)
    if (i > 0 && oneOf(t[i - 1].w, {"non", "nicht", "senza", "sans", "ohne", "no", "not", "without"})) continue;
    if (oneOf(w, {"pizz", "pizzicato"})) r.pizz = 1;
    else if (w == "arco") r.pizz = -1;
    if ((oneOf(w, {"con", "avec", "mit"}) && oneOf(next, {"sord", "sordino", "sordini", "sourdine", "dampfer"})) ||
        oneOf(w, {"sordino", "sordini", "sourdine", "muted", "stopped", "gestopft", "bouche", "bouché"}))
      r.sord = 1;
    else if (w == "open" && t.size() == 1) r.sord = -1;
    if (oneOf(w, {"mezza", "sotto"}) && next == "voce") r.mezza = true;
    if (oneOf(w, {"dolce", "dolcissimo", "cantabile", "espressivo"})) r.dolce = true;
    if (oneOf(w, {"marcato", "pesante", "marcatissimo"})) r.marcato = true;
    if (oneOf(w, {"cresc", "crescendo", "cres", "crescend"})) r.dyn = 1;
    else if (oneOf(w, {"dim", "dimin", "diminuendo", "decresc", "decrescendo", "decr", "descresc"})) r.dyn = -1;
    if ((w == "tempo" && oneOf(next, {"i", "1", "primo", "1o", "io"})) || (oneOf(w, {"1o", "1mo", "primo"}) && next == "tempo") || (w == "come" && next == "prima") ||
        (w == "1er" && next == "mouvement") || (w == "mouvement" && next == "initial") || (oneOf(w, {"erstes", "erste"}) && oneOf(next, {"tempo", "zeitmass"})))
      r.aTempo = r.primo = true;
    else if ((w == "a" && next == "tempo") || (w == "au" && next == "mouvement") || (w == "im" && next == "tempo") ||
             (w == "im" && (next == "zeitmass" || next == "zeitmaass")) || (w == "tempo" && t.size() == 1))
      r.aTempo = true;
    if (oneOf(w, {"rit", "ritard", "ritardando", "ritar", "riten", "ritenuto", "ritenente", "rall", "rallent", "rallentando", "allarg", "allargando", "slent",
                  "slentando", "lentando", "retenant", "retenu", "cedez", "ralentir", "ralentissez", "ralentissant", "zuruckhaltend", "zuruckhalten",
                  "zogernd", "slower", "slowing", "rallentare", "ritardare"}) ||
        (w == "langsamer" && i > 0 && oneOf(t[i - 1].w, {"und", "allmahlich", "nach"})) || (w == "slow" && next == "down"))
      r.gradual = 0.8;
    else if (oneOf(w, {"smorz", "smorzando", "morendo", "calando", "perdendosi", "mancando", "estinto", "spegnendo"})) r.gradual = 0.85, r.dyn = -1;
    else if (oneOf(w, {"accel", "accelerando", "acceler", "stringendo", "stringen", "incalzando", "affrettando", "affrett", "pressez", "pressant", "animez",
                       "animant", "faster", "drangend", "eilend"}) ||
             (w == "string" && t[i].dot))
      r.gradual = 1.15;
  }
  return r;
}

// A tempo the words name (Grave, Largo, Adagio, Andante, Allegro, Presto ...; Langsam, Mässig, Lebhaft, Schnell;
// Lent, Modéré, Vif; Slow, Moderately, Fast; Tempo di Minuetto), qualified ("Allegro ma non troppo", "Allegro con
// brio", "Adagio molto", "Andante con moto", "Allegro moderato", "Sehr langsam", "Etwas bewegt", "Assez vif"), in
// beats a minute of a simple metre's quarter beat; 0: none. cap: its first word written with a capital, as a tempo's
// heading is ("Lento"; "grave, ému" is a character). rel: a change from the tempo before (più mosso, plus lent,
// schneller, poco mosso: 1.15, 1 / 1.15 (1.07 a little); 0: none).
static double tempoWords(const std::vector<Word>& t, double* rel, bool* cap) {
  static const std::map<std::string, double> kTerm = {
      {"larghissimo", 36}, {"grave", 40}, {"adagissimo", 40}, {"largo", 48}, {"lento", 54}, {"lentamente", 54}, {"larghetto", 63}, {"adagio", 66},
      {"adagietto", 72}, {"andante", 84}, {"andantino", 90}, {"moderato", 108}, {"allegretto", 112},
      {"allegro", 138}, {"allegramente", 138}, {"vivace", 160}, {"vivo", 160}, {"vivacissimo", 172}, {"presto", 180}, {"prestissimo", 200},
      {"minuetto", 132}, {"menuetto", 132}, {"minuet", 132}, {"menuet", 132}, {"menuett", 132}, {"marcia", 112},
      {"langsam", 56}, {"getragen", 56}, {"breit", 58}, {"feierlich", 60}, {"ruhig", 69}, {"gemachlich", 80}, {"gehend", 88}, {"massig", 92},
      {"bewegt", 112}, {"lebhaft", 132}, {"munter", 132}, {"frisch", 132}, {"rasch", 150}, {"schnell", 160}, {"geschwind", 160},
      {"lent", 54}, {"lentement", 54}, {"modere", 100}, {"moderement", 100}, {"allant", 100}, {"anime", 132}, {"gai", 132}, {"vif", 152},
      {"vite", 160}, {"vivement", 160}, {"rapide", 168},
      {"slow", 56}, {"slowly", 56}, {"moderate", 100}, {"moderately", 100}, {"lively", 132}, {"brisk", 140}, {"briskly", 140}, {"bright", 140},
      {"brightly", 140}, {"quick", 150}, {"quickly", 150}, {"fast", 152}};
  *rel = 0;
  *cap = !t.empty() && t[0].cap;
  double q = 0;
  int terms = 0;
  for (size_t i = 0; i < t.size(); ++i) {
    const std::string& w = t[i].w;
    const std::string next = i + 1 < t.size() ? t[i + 1].w : "";
    const bool little = i > 0 && (t[i - 1].w == "poco" || t[i - 1].w == "peu" || t[i - 1].w == "etwas" || t[i - 1].w == "little");
    // (a change from the tempo before: più / meno, plus / moins and a word; a German comparative; poco mosso)
    if (oneOf(w, {"piu", "meno", "plus", "moins"}) && i + 1 < t.size()) {
      const bool faster = oneOf(next, {"mosso", "moto", "allegro", "vivo", "presto", "animato", "stretto", "vivace", "agitato", "anime", "vite", "vif", "allant", "mouvemente"});
      const bool slower = oneOf(next, {"lento", "largo", "adagio", "tranquillo", "sostenuto", "calmo", "andante", "pesante", "lent", "lentement", "calme", "large"});
      if (faster || slower) {
        const double up = little ? 1.07 : 1.15;
        *rel = (faster == (w == "piu" || w == "plus")) ? up : 1 / up;
        return 0;
      }
    }
    if (oneOf(w, {"schneller", "belebter", "bewegter", "lebhafter", "rascher", "faster", "quicker"})) { *rel = little ? 1.07 : 1.15; return 0; }
    if (oneOf(w, {"langsamer", "ruhiger", "breiter", "slower"})) { *rel = little ? 1 / 1.07 : 1 / 1.15; return 0; }
    if (w == "poco" && next == "mosso") { *rel = 1.07; return 0; }
    if (w == "listesso" || (w == "istesso" && i > 0)) return 0;
    auto it = kTerm.find(w);
    if (it == kTerm.end()) continue;
    if ((i > 0 && oneOf(t[i - 1].w, {"piu", "meno", "poco", "plus", "moins", "sans", "senza", "ohne"})) || (w == "slow" && next == "down")) continue;
    // (the first names the tempo; one further qualifies it: Allegro moderato, Allegro vivace, Mässig bewegt)
    q = terms == 0 ? it->second : std::exp(0.6 * std::log(q) + 0.4 * std::log(it->second));
    ++terms;
  }
  if (terms == 0) {
    for (size_t i = 0; i + 1 < t.size(); ++i)  // ("Con moto" alone)
      if (t[i].w == "con" && t[i + 1].w == "moto") return 112;
    return 0;
  }
  // (the qualifiers: towards the ends of the scale, or towards its middle, about 100; a character a little slower or
  // quicker: tranquillo, maestoso, sostenuto, con brio, con moto, agitato)
  const bool fast = q > 100;
  auto extreme = [&](double x) { q = fast ? q * x : q / x; };
  for (size_t i = 0; i < t.size(); ++i) {
    const std::string& w = t[i].w;
    const std::string next = i + 1 < t.size() ? t[i + 1].w : "";
    if (oneOf(w, {"assai", "molto", "sehr", "tres", "very", "molt"})) extreme(1.1);
    else if (oneOf(w, {"ziemlich", "etwas", "assez", "rather", "fairly", "somewhat"})) extreme(0.85);
    else if ((w == "non" && oneOf(next, {"troppo", "tanto"})) || (w == "nicht" && next == "zu") || (w == "pas" && next == "trop") || (w == "not" && next == "too")) extreme(0.9);
    else if (w == "con" && next == "brio") q *= 1.05;
    else if (w == "con" && (next == "moto" || next == "motto")) q *= 1.1;
    else if (oneOf(w, {"mosso", "agitato", "animato"})) q *= 1.06;
    else if (oneOf(w, {"sostenuto", "comodo", "pesante"})) q *= 0.93;
    else if (oneOf(w, {"tranquillo", "maestoso", "calmo"})) q *= 0.9;
  }
  return q;
}

// A beat's rate (tempoWords) in quarters a minute, in a metre of beats/beatType: a simple metre's beat its note
// (2/2 and 3/2 a half note, at 0.62 of a quarter beat's rate; 2/8 an eighth, 1.25), a compound metre's (6/8, 9/8,
// 12/8) a dotted note at 0.72 of the rate from 76 up, its eighths at 1.1 at 58 and under (Langsam, Lento: a slow 9/8
// is counted in nine; Schubert's Mignon, "Langsam" in 6/8), between them between the two (Adagio 66: an eighth 97,
// Beethoven's own mark for op. 18/1 ii 72); a 12/8 always in four (Schubert's Im Dorfe, "Etwas langsam"); and a 3/8
// at Allegro and faster one beat a bar.
static double beatQpm(double rate, int beats, int beatType) {
  const double unit = 4.0 / std::max(1, beatType);
  if (beatType >= 8 && beats % 3 == 0 && beats > 3) {
    const double x = beats >= 12 ? 1.0 : std::clamp((rate - 58) / 18, 0.0, 1.0);
    return std::exp((1 - x) * std::log(rate * 1.1 * unit) + x * std::log(rate * 0.72 * 3 * unit));
  }
  if (beatType >= 8 && beats == 3 && rate >= 120) return rate * 0.72 * 3 * unit;
  const double f = unit >= 4 ? 0.4 : unit >= 2 ? 0.62 : unit >= 1 ? 1.0 : unit >= 0.5 ? 1.25 : 1.5;
  return rate * f * unit;
}

struct Part {
  std::string id, name, sound;
  int program = 0, channel = 0;
  bool vocal = false, drums = false, skip = false, choirPart = false;
  int verse = 0;  // a staff of one verse's own notes ("Voice (verse 2)", "Voice (v.2)"): sung on that pass, by the part's singer
  std::string voiceType;  // the voice the score names ("tenor", "baritone", ...; "": none)
  std::vector<std::string> voiceTypes;  // a part naming several ("TENOR BASS"): them all, high to low (lineVoice)
  bool octaveDown = false;  // sung an octave under the written notes (a man's part in the treble clef)
  const XNode* node = nullptr;
  std::vector<const XNode*> measures;
};

// (each note-on's staff, by its channel, tick and key: scoreStaff)
std::map<std::tuple<int, uint64_t, int>, int> gStaffOf;

}  // namespace

int scoreStaff(int ch, uint64_t tick, int key) {
  const auto it = gStaffOf.find({ch, tick, key});
  return it == gStaffOf.end() ? 0 : it->second;
}

bool isMusicXml(const std::string& path) {
  const std::string l = lower(path);
  auto ends = [&](const char* s) { const size_t n = std::strlen(s); return l.size() >= n && l.compare(l.size() - n, n, s) == 0; };
  if (ends(".mxl") || ends(".musicxml")) return true;
  if (!ends(".xml")) return false;
  std::ifstream f(path, std::ios::binary);
  char head[512] = {};
  f.read(head, sizeof head - 1);
  return std::strstr(head, "score-partwise") || std::strstr(head, "score-timewise");
}

std::string composerEra(const std::string& composer) {
  const std::string c = lower(composer);
  auto has = [&](std::initializer_list<const char*> ns) {
    for (const char* n : ns)
      if (c.find(n) != std::string::npos) return true;
    return false;
  };
  if (c.empty()) return "";
  if (has({"philipp emanuel", "c. p. e.", "cpe bach", "haydn", "mozart", "gluck", "beethoven", "clementi", "boccherini", "salieri", "zelter",
           "reichardt", "paisiello", "cimarosa", "giordani", "martini", "piccinni", "jommelli", "zumsteeg", "dussek", "hummel", "pleyel",
           "stamitz", "paradis", "arne", "storace", "kozeluch", "ko\xc5\xbe" "eluch", "vanhal", "dittersdorf", "sterkel", "schulz", "neefe", "weigl"}))
    return "classical";
  if (has({"bach", "handel", "h\xc3\xa4ndel", "haendel", "vivaldi", "telemann", "purcell", "monteverdi", "scarlatti", "couperin", "rameau",
           "lully", "corelli", "buxtehude", "pergolesi", "caccini", "dowland", "sch\xc3\xbctz", "schutz", "strozzi", "caldara", "frescobaldi",
           "charpentier", "albinoni", "marcello", "campion", "lawes", "blow", "biber", "pachelbel", "zelenka", "graupner", "hasse", "porpora",
           "durante", "lotti", "carissimi", "bononcini", "stradella", "cavalli", "cesti", "gasparini"}))
    return "baroque";
  return "romantic";  // (the songs and most scores here are of the nineteenth century and after)
}

bool musicXmlToMidi(const std::string& path, std::vector<uint8_t>* smf, std::string* err, std::string* log, std::string* era) {
  gStaffOf.clear();
  std::string xml;
  if (!readScoreText(path, &xml, err)) return false;
  XNode doc;
  if (!XmlReader(xml.data(), xml.data() + xml.size()).read(&doc, err)) return false;
  const XNode* score = doc.kid("score-partwise");
  if (!score) {
    *err = doc.kid("score-timewise") ? "a timewise MusicXML score (only partwise is read)" : "not a MusicXML score";
    return false;
  }
  // The parts: who sings, who plays what.
  std::vector<Part> parts;
  if (const XNode* pl = score->kid("part-list"))
    for (const XNode& sp : pl->kids) {
      if (sp.tag != "score-part" || !sp.get("id")) continue;
      Part p;
      p.id = sp.get("id");
      p.name = sp.kidText("part-name");
      int prog = -1, ch = -1;
      for (const XNode& k : sp.kids) {
        if (k.tag == "score-instrument" && p.sound.empty()) p.sound = k.kidText("instrument-sound");
        if (k.tag == "midi-instrument" && prog < 0) {
          prog = int(k.kidNum("midi-program", 0)) - 1;
          ch = int(k.kidNum("midi-channel", 0)) - 1;
        }
      }
      p.program = std::clamp(prog, 0, 127);
      // (a keyboard part the score names a harpsichord, a cembalo, a clavecin, while its sound is a piano's, as
      // MuseScore writes it when the part was made from a piano: the harpsichord the composer wrote for)
      {
        const std::string n = lower(p.name + " " + sp.kidText("part-abbreviation"));
        if (p.program <= 2 && (n.find("cembalo") != std::string::npos || n.find("harpsichord") != std::string::npos ||
                               n.find("clavecin") != std::string::npos))
          p.program = 6;
        // (... and one it names an organ, Orgel, orgue, organo: the church organ)
        if (p.program <= 2 && (n.find("orgel") != std::string::npos || n.find("organ") != std::string::npos || n.find("orgue") != std::string::npos)) p.program = 19;
      }
      p.drums = ch == 9 || p.sound.rfind("drum.", 0) == 0;
      p.vocal = p.sound.rfind("voice.", 0) == 0;
      p.skip = lower(p.name).find("practice only") != std::string::npos;
      parts.push_back(p);
    }
  for (const XNode& k : score->kids)
    if (k.tag == "part" && k.get("id"))
      for (Part& p : parts)
        if (p.id == k.get("id")) {
          p.node = &k;
          for (const XNode& m : k.kids)
            if (m.tag == "measure") p.measures.push_back(&m);
        }
  parts.erase(std::remove_if(parts.begin(), parts.end(), [](const Part& p) { return !p.node || p.measures.empty(); }), parts.end());
  if (parts.empty()) { *err = "no parts in the score"; return false; }
  for (Part& p : parts) {  // (a part with lyrics is sung)
    std::function<bool(const XNode&)> has = [&](const XNode& n) {
      if (n.tag == "lyric") return true;
      for (const XNode& k : n.kids)
        if (has(k)) return true;
      return false;
    };
    if (!p.vocal && !p.drums)
      for (const XNode* m : p.measures)
        if (has(*m)) { p.vocal = true; break; }
  }
  // A part named for a voice (an alto's, a tenor's or a bass's staff of a choir score whose words stand once, under
  // the soprano) is sung, where another part of the score is: before, a separate "Alto" without words was played on
  // the piano under the singers. Its words are lent below. A bass named so beside a guitar or a viol is not one: an
  // instrument's word in the name keeps it an instrument. PJ_MXL_VOICE_NAMES=0: not.
  {
    static const bool kOn = !std::getenv("PJ_MXL_VOICE_NAMES") || std::atoi(std::getenv("PJ_MXL_VOICE_NAMES")) != 0;
    bool anySung = false;
    for (const Part& p : parts) anySung = anySung || p.vocal;
    for (Part& p : parts) {
      if (!kOn || !anySung || p.vocal || p.drums) continue;
      std::string l = " " + lower(p.name) + " ";
      for (char& c : l)
        if (!std::isalpha(uint8_t(c))) c = ' ';
      auto word = [&](const char* w) { return l.find(std::string(" ") + w + " ") != std::string::npos; };
      static const char* kVoice[] = {"soprano", "sopran", "mezzo", "alto", "alt", "contralto", "tenor", "baritone", "bariton", "bass", "basso", "choir", "chorus", "voice", "voices", "satb", "s", "a", "t", "b"};
      static const char* kInstr[] = {"guitar", "viol", "violone", "contrabass", "double", "electric", "e", "synth", "sax", "saxophone", "clarinet", "flute", "recorder", "trombone", "tuba", "horn", "trumpet", "oboe", "bassoon", "piano", "organ", "drum", "drums", "kit", "pizz", "cello", "string", "strings", "fiddle", "ukulele", "banjo", "continuo", "harpsichord", "harp", "lute", "gamba", "keyboard", "keys"};
      bool voiced = false, instr = false;
      for (const char* w : kVoice) voiced = voiced || word(w);
      for (const char* w : kInstr) instr = instr || word(w);
      if (voiced && !instr && p.program == 0) p.vocal = true;
    }
  }
  for (Part& p : parts) {  // (a verse's own staff: its number from the name)
    if (!p.vocal) continue;
    std::string l = lower(p.name);
    for (char& c : l)
      if (c == '\n' || c == '(' || c == ')' || c == '.') c = ' ';
    size_t at = l.find("verse");
    if (at == std::string::npos) at = l.find(" v ");
    if (at == std::string::npos) continue;
    for (size_t k = at; k < l.size(); ++k)
      if (std::isdigit(uint8_t(l[k]))) { p.verse = std::atoi(l.c_str() + k); break; }
    if (p.verse == 0)  // ("1st verse")
      for (size_t k = 0; k < at; ++k)
        if (std::isdigit(uint8_t(l[k]))) { p.verse = std::atoi(l.c_str() + k); break; }
  }
  {
    int ch = 0;
    int mainVoice = -1;
    for (size_t pi = 0; pi < parts.size(); ++pi) {
      Part& p = parts[pi];
      if (p.skip) continue;
      if (p.drums) { p.channel = 9; continue; }
      if (p.verse > 0 && mainVoice >= 0) { p.channel = parts[size_t(mainVoice)].channel; p.program = 85; continue; }
      if (ch == 9) ++ch;
      p.channel = std::min(ch++, 15);
      if (p.vocal) {
        std::string nm = " " + lower(p.name) + " ";
        for (char& c : nm)
          if (!std::isalpha(uint8_t(c))) c = ' ';
        auto hasW = [&](const char* w) { return nm.find(std::string(" ") + w + " ") != std::string::npos; };
        p.choirPart = p.program == 52 || p.program == 53 || hasW("choir") || hasW("chorus") || hasW("satb") || hasW("chor") || hasW("coro");
        p.program = 85;
        if (mainVoice < 0 || p.verse > 0) mainVoice = mainVoice < 0 ? int(pi) : mainVoice;
      }
    }
  }
  // Who sings: the voice the part names (its name, its instrument, its sound); a treble clef written an octave
  // high (without a transposition that already says so); a song cycle written for a man's voice, whose part in the
  // treble clef a man sings an octave lower (the singer then chooses among the men's voices by the range).
  {
    std::string title;
    if (const XNode* w = score->kid("work")) title += lower(w->kidText("work-title")) + " ";
    title += lower(score->kidText("movement-title"));
    static const char* kManCycles[] = {"winterreise", "sch\xc3\xb6ne m\xc3\xbcllerin", "schone mullerin", "schwanengesang", "dichterliebe",
                                       "ferne geliebte", "fahrenden gesellen", "ernste ges\xc3\xa4nge", "ernste gesange"};
    bool manCycle = false;
    for (const char* c : kManCycles) manCycle = manCycle || title.find(c) != std::string::npos;
    for (Part& p : parts) {
      if (!p.vocal) continue;
      std::string n = " " + lower(p.name + " " + p.sound) + " ";
      for (char& c : n)
        if (!std::isalnum(uint8_t(c)) && uint8_t(c) < 0x80) c = ' ';
      auto word = [&](const char* w) { return n.find(std::string(" ") + w) != std::string::npos; };
      if (word("mezzo")) p.voiceType = "mezzo";
      else if (word("sopran")) p.voiceType = "soprano";
      else if (word("contralto") || word("alto ") || word("alt ")) p.voiceType = "contralto";
      else if (word("countertenor")) p.voiceType = "countertenor";
      else if (word("tenor") || word("t\xc3\xa9nor")) p.voiceType = "tenor";
      else if (word("bariton")) p.voiceType = "baritone";
      else if (word("profondo") || word("oktavist") || word("octavist")) p.voiceType = "profondo";  // (the Russian choir's lowest basses: src/sing_russian.h)
      else if (word("bass") || word("basso") || word("basse")) p.voiceType = "bass";
      // (a part that names two or more voices, the men's staff "TENOR BASS", the women's "SOPRANO ALTO": its lines
      // sing them, high to low (lineVoice); before, all its lines were the first named: Abide with me's bass line
      // a tenor an octave up, its alto line a soprano. PJ_MXL_PART_VOICES=0: not.)
      {
        static const bool kOn = !std::getenv("PJ_MXL_PART_VOICES") || std::atoi(std::getenv("PJ_MXL_PART_VOICES")) != 0;
        const std::pair<const char*, bool> kOrder[] = {{"soprano", word("sopran")}, {"mezzo", word("mezzo")}, {"contralto", word("contralto") || word("alto ") || word("alt ")},
                                                      {"countertenor", word("countertenor")}, {"tenor", word("tenor") || word("t\xc3\xa9nor")}, {"baritone", word("bariton")},
                                                      {"bass", word("bass") || word("basso") || word("basse")}, {"profondo", word("profondo") || word("oktavist") || word("octavist")}};
        p.voiceTypes.clear();
        for (const auto& [v, named] : kOrder)
          if (named) p.voiceTypes.push_back(v);
        if (!kOn || p.voiceTypes.size() < 2) p.voiceTypes.clear();
      }
      bool treble = false, octaveClef = false, transposed = false;
      if (const XNode* a = p.measures[0]->kid("attributes")) {
        for (const XNode& c : a->kids)
          if (c.tag == "clef" && (!c.get("number") || std::strcmp(c.get("number"), "1") == 0)) {
            treble = c.kidText("sign") == "G";
            octaveClef = c.kidNum("clef-octave-change", 0) == -1;
          }
        if (const XNode* tr = a->kid("transpose")) transposed = tr->kidNum("octave-change", 0) != 0 || tr->kidNum("chromatic", 0) != 0;
      }
      const bool man = p.voiceType == "tenor" || p.voiceType == "baritone" || p.voiceType == "bass" || p.voiceType == "profondo" || p.voiceType == "countertenor";
      p.octaveDown = treble && !transposed && (octaveClef || (man && p.voiceType != "countertenor") || (p.voiceType.empty() && manCycle));
    }
  }
  for (Part& p : parts)  // (names on one line)
    for (char& c : p.name)
      if (c == '\n' || c == '\r') c = ' ';
  const Part& first = [&]() -> const Part& {
    for (const Part& p : parts)
      if (!p.skip) return p;
    return parts[0];
  }();
  const int M = int(first.measures.size());

  // Each part's state at each measure's start in the score's order (divisions, key, transposition), and each
  // measure's length (quarters): the furthest any part's voices reach in it.
  struct State { double div = 1; int fifths = 0, transpose = 0; };
  std::vector<std::vector<State>> stateAt(parts.size(), std::vector<State>(size_t(M)));
  std::vector<double> mlen(size_t(M), 0);
  std::vector<int> beats(size_t(M), 4), beatType(size_t(M), 4), fifthsAt(size_t(M), 0);
  std::vector<bool> minorAt(size_t(M), false), keyGiven(size_t(M), false);
  for (size_t pi = 0; pi < parts.size(); ++pi) {
    State st;
    int bt = 4, b = 4;
    for (int i = 0; i < M && i < int(parts[pi].measures.size()); ++i) {
      stateAt[pi][size_t(i)] = st;
      double pos = 0, far = 0, lastDur = 0;
      for (const XNode& e : parts[pi].measures[size_t(i)]->kids) {
        if (e.tag == "attributes") {
          if (e.kid("divisions")) st.div = std::max(1.0, e.kidNum("divisions", 1));
          if (const XNode* k = e.kid("key")) {
            st.fifths = int(k->kidNum("fifths", 0));
            if (&parts[pi] == &first) { fifthsAt[size_t(i)] = st.fifths; minorAt[size_t(i)] = k->kidText("mode") == "minor"; keyGiven[size_t(i)] = true; }
          }
          if (const XNode* t = e.kid("transpose")) st.transpose = int(t->kidNum("chromatic", 0)) + 12 * int(t->kidNum("octave-change", 0));
          if (const XNode* t = e.kid("time"))
            if (t->kid("beats")) { b = std::max(1, std::atoi(t->kidText("beats").c_str())); bt = std::max(1, int(t->kidNum("beat-type", 4))); }
          if (i == 0) stateAt[pi][0] = st;
        } else if (e.tag == "note") {
          if (e.kid("grace")) continue;
          const double d = e.kidNum("duration", 0) / st.div;
          if (e.kid("chord")) { pos -= lastDur; }
          pos += d;
          lastDur = d;
          far = std::max(far, pos);
        } else if (e.tag == "backup") {
          pos -= e.kidNum("duration", 0) / st.div;
        } else if (e.tag == "forward") {
          pos += e.kidNum("duration", 0) / st.div;
          far = std::max(far, pos);
        }
      }
      if (&parts[pi] == &first) { beats[size_t(i)] = b; beatType[size_t(i)] = bt; }
      mlen[size_t(i)] = std::max(mlen[size_t(i)], far);
    }
  }
  for (int i = 0; i < M; ++i) {
    if (i > 0 && !keyGiven[size_t(i)]) { fifthsAt[size_t(i)] = fifthsAt[size_t(i - 1)]; minorAt[size_t(i)] = minorAt[size_t(i - 1)]; }
    if (mlen[size_t(i)] <= 0) mlen[size_t(i)] = 4.0 * beats[size_t(i)] / beatType[size_t(i)];
  }

  // The form: the measures in the order they are played, and which pass through a repeat each is (the verse).
  auto barlines = [&](int i, const char* loc) {
    std::vector<const XNode*> v;
    for (const Part& p : parts)
      if (i < int(p.measures.size()))
        for (const XNode& e : p.measures[size_t(i)]->kids)
          if (e.tag == "barline" && std::strcmp(e.get("location") ? e.get("location") : "right", loc) == 0) v.push_back(&e);
    return v;
  };
  auto sounds = [&](int i, const char* attr) {
    for (const Part& p : parts)
      if (i < int(p.measures.size()))
        for (const XNode& e : p.measures[size_t(i)]->kids) {
          if (e.tag == "sound" && e.get(attr)) return true;
          if (e.tag == "direction")
            if (const XNode* s = e.kid("sound"); s && s->get(attr)) return true;
        }
    return false;
  };
  // (A lyric printed smaller than the score's lyric font, where the sung lines are not, is a note on the page,
  // not words to sing: Abide with me's "Edited, yet respectfully left the domain." under the tenor, verse 1 at
  // 10 points against the score's 11, was sung in bars 10-12. Only while such lyrics are under a quarter of
  // all: a score whose verses are all small sings them. PJ_MXL_SMALL_LYRICS=0: sung as before.)
  double lyricPt = 0;
  if (const XNode* d = score->kid("defaults"))
    if (const XNode* lf = d->kid("lyric-font"); lf && lf->get("font-size")) lyricPt = std::atof(lf->get("font-size"));
  auto smallLyric = [&](const XNode& l) {
    for (const XNode& k : l.kids)
      if (k.tag == "text" && k.get("font-size")) return std::atof(k.get("font-size")) < lyricPt - 0.25;
    return false;
  };
  bool dropSmall = false;
  if (lyricPt > 0 && knob("PJ_MXL_SMALL_LYRICS", 1) > 0) {
    size_t all = 0, small = 0;
    for (const Part& p : parts)
      for (const XNode* m : p.measures) {
        std::function<void(const XNode&)> f = [&](const XNode& n) {
          if (n.tag == "lyric") { ++all; small += smallLyric(n); return; }
          for (const XNode& c : n.kids) f(c);
        };
        f(*m);
      }
    dropSmall = small > 0 && small * 4 < all;
    if (dropSmall) std::fprintf(stderr, "  (%zu of the %zu lyrics printed small, under the score's %.0f points: a note on the page, not sung)\n", small, all, lyricPt);
  }
  // (the lowest verse number any note of the piece carries)
  int lowestVerse = 99;
  for (const Part& p : parts)
    for (const XNode* m : p.measures) {
      std::function<void(const XNode&)> f = [&](const XNode& n) {
        if (n.tag == "note") {
          int k = 0;
          for (const XNode& l : n.kids)
            if (l.tag == "lyric") lowestVerse = std::min(lowestVerse, verseOf(l, k++));
          return;
        }
        for (const XNode& c : n.kids) f(c);
      };
      f(*m);
    }
  auto maxVerse = [&](int a, int b) {
    int v = 1;
    for (const Part& p : parts)
      for (int i = a; i <= b && i < int(p.measures.size()); ++i) {
        std::function<void(const XNode&)> f = [&](const XNode& n) {
          if (n.tag == "note") {
            int k = 0;
            for (const XNode& l : n.kids)
              if (l.tag == "lyric") v = std::max(v, verseOf(l, k++));
            return;
          }
          for (const XNode& c : n.kids) f(c);
        };
        f(*p.measures[size_t(i)]);
      }
    return std::min(v, 8);
  };
  auto endingNumbers = [&](int i, std::set<int>* nums) {
    for (const XNode* b : barlines(i, "left"))
      if (const XNode* e = b->kid("ending"); e && e->get("number") && std::strcmp(e->get("type") ? e->get("type") : "", "start") == 0) {
        const std::string s = e->get("number");
        for (size_t k = 0; k < s.size();) {
          if (std::isdigit(uint8_t(s[k]))) {
            size_t j = k;
            while (j < s.size() && std::isdigit(uint8_t(s[j]))) ++j;
            nums->insert(std::atoi(s.substr(k, j - k).c_str()));
            k = j;
          } else ++k;
        }
        return true;
      }
    return false;
  };
  auto endingEnd = [&](int i) {  // the last measure of the ending begun at i
    for (int j = i; j < M; ++j)
      for (const XNode* b : barlines(j, "right"))
        if (const XNode* e = b->kid("ending"); e && e->get("type") && (std::strcmp(e->get("type"), "stop") == 0 || std::strcmp(e->get("type"), "discontinue") == 0)) return j;
    return i;
  };
  int segno = -1, coda = -1;
  for (int i = 0; i < M; ++i) {
    if (segno < 0 && sounds(i, "segno")) segno = i;
    if (coda < 0 && sounds(i, "coda")) coda = i;
  }
  struct Played { int m, pass; };
  // (a verse staff's measures with notes: there, on that verse's pass, it sings and the other voice staves of its
  // singer rest; on the other passes it rests)
  std::map<int, std::set<int>> verseBars;  // verse -> measures
  for (const Part& p : parts)
    if (p.verse > 0)
      for (size_t i = 0; i < p.measures.size(); ++i)
        for (const XNode& e : p.measures[i]->kids)
          if (e.tag == "note" && e.kid("pitch")) { verseBars[p.verse].insert(int(i)); break; }
  std::vector<Played> order;
  {
    int i = 0, pass = 1, repeatStart = 0, guard = 0;
    bool jumped = false;
    std::map<int, int> taken;  // a backward repeat: how often it has sent us back
    while (i < M && ++guard < 20000) {
      for (const XNode* b : barlines(i, "left"))
        if (const XNode* r = b->kid("repeat"); r && r->get("direction") && std::strcmp(r->get("direction"), "forward") == 0 && repeatStart != i) { repeatStart = i; pass = 1; }
      std::set<int> nums;
      if (!jumped && endingNumbers(i, &nums) && !nums.count(pass)) { i = endingEnd(i) + 1; continue; }
      order.push_back({i, jumped ? 1 : pass});
      bool back = false;
      for (const XNode* b : barlines(i, "right"))
        if (const XNode* r = b->kid("repeat"); r && r->get("direction") && std::strcmp(r->get("direction"), "backward") == 0) back = true;
      if (back && !jumped) {
        const XNode* r = nullptr;
        for (const XNode* b : barlines(i, "right"))
          if (b->kid("repeat")) r = b->kid("repeat");
        const int times = r && r->get("times") ? std::max(2, std::atoi(r->get("times"))) : std::max(2, maxVerse(repeatStart, i));
        if (++taken[i] < times) { ++pass; i = repeatStart; continue; }
        taken[i] = 0;
        pass = 1;
        repeatStart = i + 1;
      }
      if (jumped && sounds(i, "fine")) break;
      if (jumped && coda >= 0 && sounds(i, "tocoda") && i < coda) { i = coda; continue; }
      if (!jumped && (sounds(i, "dalsegno") || sounds(i, "dacapo"))) {
        jumped = true;
        i = sounds(i, "dalsegno") && segno >= 0 ? segno : 0;
        continue;
      }
      ++i;
    }
  }
  std::vector<double> mStart(order.size() + 1, 0);
  for (size_t k = 0; k < order.size(); ++k) mStart[k + 1] = mStart[k] + mlen[size_t(order[k].m)];

  // The performance: every part through the played measures.
  std::vector<PNote> notes;
  std::vector<std::vector<DynMark>> dyn(parts.size());
  std::vector<std::vector<Wedge>> wedges(parts.size());
  std::vector<std::pair<double, double>> crescWords;  // (cresc. / dim. words: a wedge to the next mark; q, sign)
  std::vector<TempoMark> tempos;
  struct Gradual { double q; double x; };  // rit. (x < 1) / accel. (x > 1) words
  std::vector<Gradual> graduals;
  std::vector<double> aTempo, tempoPrimo;  // (a tempo; Tempo I)
  struct WordTempo { double q, rate, rel; };  // a tempo the words name (beats a minute) or change (rel)
  std::vector<WordTempo> wordTempos;
  static const bool kWholeWords = knob("PJ_MXL_WORDS_WHOLE", 1) > 0;
  // (PJ_MXL_DETAILS, 1: read <technical> (up-bow, down-bow, pizzicato, harmonic) and words
  // pizz./arco/con sord./senza sord./mezza voce; OrchestraReview Together #11. 0: as before.)
  static const bool kDetails = knob("PJ_MXL_DETAILS", 1) > 0;
  std::vector<std::vector<std::pair<double, bool>>> sordSpans(parts.size()), pizzSpans(parts.size());
  int pizzMarks = 0, sordMarks = 0, techMarks = 0, mezzaMarks = 0;
  std::vector<Ctrl> ctrls;
  std::vector<std::pair<double, double>> fermatas;
  std::vector<double> caesuras;  // (where a caesura's pause stands: the end of its note)
  static const double kCaesura = knob("PJ_MXL_CAESURA", 1);
  struct RestSpan { int part, voice; double a, b; };
  std::vector<RestSpan> restSpans;  // (the written rests: a sung part's lines, below)
  for (size_t pi = 0; pi < parts.size(); ++pi) {
    Part& part = parts[pi];
    if (part.skip) continue;
    std::map<int, size_t> tieOpen;  // key -> its note
    std::set<int> slursOpen;
    std::map<int, double> wedgeOpen;  // number -> start q
    std::map<int, int> wedgeSign;
    for (size_t k = 0; k < order.size(); ++k) {
      const int mi = order[k].m;
      if (mi >= int(part.measures.size())) continue;
      if (part.verse > 0 && (order[k].pass != part.verse || !verseBars[part.verse].count(mi))) continue;
      if (part.vocal && part.verse == 0 && verseBars.count(order[k].pass) && verseBars[order[k].pass].count(mi)) continue;
      State st = stateAt[pi][size_t(mi)];
      const double q0 = mStart[k];
      double pos = 0, lastStart = 0, lastDur = 0;
      for (const XNode& e : part.measures[size_t(mi)]->kids) {
        if (e.tag == "attributes") {
          if (e.kid("divisions")) st.div = std::max(1.0, e.kidNum("divisions", 1));
          if (const XNode* kk = e.kid("key")) st.fifths = int(kk->kidNum("fifths", 0));
          if (const XNode* t = e.kid("transpose")) st.transpose = int(t->kidNum("chromatic", 0)) + 12 * int(t->kidNum("octave-change", 0));
        } else if (e.tag == "backup") {
          pos -= e.kidNum("duration", 0) / st.div;
        } else if (e.tag == "forward") {
          pos += e.kidNum("duration", 0) / st.div;
        } else if (e.tag == "direction" || e.tag == "sound") {
          const double q = q0 + pos + (e.kid("offset") ? e.kidNum("offset", 0) / st.div : 0);
          const XNode* snd = e.tag == "sound" ? &e : e.kid("sound");
          if (snd && snd->get("tempo") && std::atof(snd->get("tempo")) > 0) tempos.push_back({q, std::atof(snd->get("tempo"))});
          bool dynGiven = false, pizzWord = false;
          for (const XNode& dt : e.kids) {
            if (dt.tag != "direction-type") continue;
            for (const XNode& x : dt.kids) {
              if (x.tag == "dynamics") {
                for (const XNode& d : x.kids) {
                  const std::string s = d.tag;
                  if (s == "fp") dyn[pi].push_back({q, 96, 2, 49});
                  else if (s == "sfp" || s == "sfzp") dyn[pi].push_back({q, 110, 2, 49});
                  else if (s == "sf" || s == "sfz" || s == "fz" || s == "rfz" || s == "rf" || s == "sffz" || s == "sfpp") dyn[pi].push_back({q, s == "sffz" ? 34 : 24, 1, 0});
                  else if (dynVel(s) > 0) dyn[pi].push_back({q, snd && snd->get("dynamics") ? std::clamp(int(std::lround(0.9 * std::atof(snd->get("dynamics")))), 1, 127) : dynVel(s), 0, 0});
                  else continue;
                  dynGiven = true;
                }
              } else if (x.tag == "wedge") {
                const int num = x.get("number") ? std::atoi(x.get("number")) : 1;
                const std::string t = x.get("type") ? x.get("type") : "";
                if (t == "crescendo" || t == "diminuendo") { wedgeOpen[num] = q; wedgeSign[num] = t == "crescendo" ? 1 : -1; }
                else if (t == "stop" && wedgeOpen.count(num)) {
                  wedges[pi].push_back({wedgeOpen[num], std::max(q, wedgeOpen[num] + 0.01), wedgeSign[num]});
                  wedgeOpen.erase(num);
                }
              } else if (x.tag == "words") {
                const std::string w = lower(x.text);
                // (a string part's string to play on, src/fingering.h: CC 82)
                if (const int sw = stringWords(w); sw >= 0 && ((part.program >= 40 && part.program <= 43) || part.program == 110)) {
                  ctrls.push_back({q, int(pi), 82, uint8_t(sw)});
                  continue;
                }
                // (whole words: plainWords, wordsSay, tempoWords; PJ_MXL_WORDS_WHOLE=0: pieces of words, as before)
                if (kWholeWords) {
                  const std::vector<Word> t = plainWords(x.text);
                  const WordsSay say = wordsSay(t);
                  if (kDetails) {
                    if (say.pizz && !part.vocal) {
                      ctrls.push_back({q, int(pi), 80, uint8_t(say.pizz > 0 ? 127 : 0)});
                      pizzSpans[pi].push_back({q, say.pizz > 0});
                      pizzWord = true;
                      ++pizzMarks;
                    }
                    if (say.sord && !part.vocal) {
                      sordSpans[pi].push_back({q, say.sord > 0});
                      ++sordMarks;
                    }
                    if (say.mezza && !dynGiven) {
                      dyn[pi].push_back({q, 52, 0, 0});
                      dynGiven = true;
                      ++mezzaMarks;
                    } else if (say.dolce && !dynGiven) {
                      dyn[pi].push_back({q, 58, 0, 0});
                      dynGiven = true;
                      ++mezzaMarks;
                    } else if (say.marcato && !dynGiven) {
                      dyn[pi].push_back({q, 96, 0, 0});
                      dynGiven = true;
                      ++mezzaMarks;
                    }
                  }
                  if (say.dyn) wedges[pi].push_back({q, -1, say.dyn});
                  if (say.aTempo) (say.primo ? tempoPrimo : aTempo).push_back(q);
                  else if (say.gradual > 0) graduals.push_back({q, say.gradual});
                  double rel = 0;
                  bool cap = false;
                  if (say.gradual > 0) continue;  // ("nach und nach langsamer": not a step)
                  // (a tempo named after the beginning: written as a heading, with a capital)
                  if (const double r = tempoWords(t, &rel, &cap); r > 0 && (cap || q < 0.01)) wordTempos.push_back({q, r, 0});
                  else if (rel > 0) wordTempos.push_back({q, 0, rel});
                  continue;
                }
                auto hasTerm = [&](const char* p) {
                  const size_t n = std::strlen(p);
                  for (size_t pos = 0; (pos = w.find(p, pos)) != std::string::npos; pos += n)
                    if (pos == 0 || w[pos - 1] < 'a' || w[pos - 1] > 'z') return true;
                  return false;
                };
                auto hasExactWord = [&](const char* p) {
                  const size_t n = std::strlen(p);
                  for (size_t pos = 0; (pos = w.find(p, pos)) != std::string::npos; pos += n) {
                    const bool pre = pos == 0 || w[pos - 1] < 'a' || w[pos - 1] > 'z';
                    const bool post = pos + n >= w.size() || w[pos + n] < 'a' || w[pos + n] > 'z';
                    if (pre && post) return true;
                  }
                  return false;
                };
                if (hasTerm("cresc")) wedges[pi].push_back({q, -1, 1});
                else if (hasTerm("dim") || hasTerm("decresc")) wedges[pi].push_back({q, -1, -1});
                if (hasTerm("a tempo") || hasTerm("tempo i") || hasTerm("tempo primo")) aTempo.push_back(q);
                else if (hasExactWord("rit") || hasTerm("ritard") || hasTerm("riten") || hasTerm("rall") || hasTerm("allarg") || hasTerm("smorz"))
                  graduals.push_back({q, 0.8});
                else if (hasTerm("accel") || hasExactWord("string") || hasTerm("stringend")) graduals.push_back({q, 1.15});
              } else if (x.tag == "metronome" && !(snd && snd->get("tempo"))) {
                const std::string unit = x.kidText("beat-unit");
                const double per = x.kidNum("per-minute", 0);
                double u = unit == "half" ? 2 : unit == "eighth" ? 0.5 : unit == "whole" ? 4 : unit == "16th" ? 0.25 : 1;
                if (x.kid("beat-unit-dot")) u *= 1.5;
                if (per > 0) tempos.push_back({q, per * u});
              } else if (x.tag == "pedal" && !part.vocal) {
                const std::string t = x.get("type") ? x.get("type") : "";
                if (t == "start") ctrls.push_back({q, int(pi), 64, 127});
                else if (t == "stop") ctrls.push_back({q, int(pi), 64, 0});
                else if (t == "change") { ctrls.push_back({q, int(pi), 64, 0}); ctrls.push_back({q + 0.06, int(pi), 64, 127}); }
              }
            }
          }
          if (kDetails && !pizzWord && !part.vocal && snd && snd->get("pizzicato")) {
            const bool on = std::strcmp(snd->get("pizzicato"), "yes") == 0;
            ctrls.push_back({q, int(pi), 80, uint8_t(on ? 127 : 0)});
            pizzSpans[pi].push_back({q, on});
            ++pizzMarks;
          }
          if (!dynGiven && snd && snd->get("dynamics") && e.tag == "direction") {
            // (a dynamic written only as a sound: its level)
            bool words = false;
            for (const XNode& dt : e.kids)
              if (dt.tag == "direction-type" && dt.kid("dynamics")) words = true;
            if (!words) dyn[pi].push_back({q, std::clamp(int(std::lround(0.9 * std::atof(snd->get("dynamics")))), 1, 127), 0, 0});
          }
        } else if (e.tag == "note") {
          PNote n;
          n.part = int(pi);
          if (e.kid("cue")) {  // (a cue: not played; its time still passes)
            if (!e.kid("chord")) { lastStart = pos; lastDur = e.kidNum("duration", 0) / st.div; pos += lastDur; }
            continue;
          }
          const bool chord = e.kid("chord") != nullptr;
          const double dur = e.kidNum("duration", 0) / st.div;
          n.grace = e.kid("grace") != nullptr;
          if (n.grace) {
            const char* sl = e.kid("grace")->get("slash");
            n.slash = sl && std::strcmp(sl, "yes") == 0;
            const std::string ty = e.kidText("type");
            n.graceLen = ty == "eighth" ? 0.5 : ty == "16th" ? 0.25 : ty == "32nd" ? 0.125 : ty == "quarter" ? 1.0 : ty == "64th" ? 0.0625 : 0.25;
          }
          const double start = chord ? lastStart : pos;
          n.q = q0 + start;
          n.len = n.grace ? 0 : dur;
          n.chord = chord;
          n.voice = std::max(1, std::atoi(e.kidText("voice").c_str()));
          n.staff = std::max(1, std::atoi(e.kidText("staff").c_str()));
          char step = 'C';
          int octave = 4, alter = 0;
          if (const XNode* p = e.kid("pitch")) {
            step = p->kidText("step").empty() ? 'C' : p->kidText("step")[0];
            octave = int(p->kidNum("octave", 4));
            alter = int(std::lround(p->kidNum("alter", 0)));
            n.key = (octave + 1) * 12 + stepOf(step) + alter + st.transpose;
          } else if (const XNode* u = e.kid("unpitched")) {
            step = u->kidText("display-step").empty() ? 'C' : u->kidText("display-step")[0];
            octave = int(u->kidNum("display-octave", 4));
            n.key = (octave + 1) * 12 + stepOf(step);
          } else {
            n.rest = true;
          }
          if (!chord && !n.grace) { lastStart = pos; lastDur = dur; pos += dur; }
          if (n.rest) {
            if (!n.grace) restSpans.push_back({n.part, n.voice + 100 * n.staff, n.q, n.q + dur});
            for (const XNode& no : e.kids) {
              if (no.tag == "notations" && no.kid("fermata")) fermatas.push_back({n.q, n.q + dur});
              if (no.tag == "notations" && kCaesura > 0)
                if (const XNode* a = no.kid("articulations"); a && a->kid("caesura")) caesuras.push_back(n.q + dur);
            }
            continue;
          }
          for (const XNode& t : e.kids)
            if (t.tag == "tie") (std::strcmp(t.get("type") ? t.get("type") : "", "start") == 0 ? n.tieStart : n.tieStop) = true;
          bool slurStarts = false, slurStops = false;
          for (const XNode& no : e.kids) {
            if (no.tag != "notations") continue;
            for (const XNode& x : no.kids) {
              if (x.tag == "tied") (std::strcmp(x.get("type") ? x.get("type") : "", "start") == 0 ? n.tieStart : n.tieStop) = true;
              else if (x.tag == "slur") {
                const int num = x.get("number") ? std::atoi(x.get("number")) : 1;
                const std::string t = x.get("type") ? x.get("type") : "";
                if (t == "start") { slursOpen.insert(num); slurStarts = true; }
                else if (t == "stop") { slursOpen.erase(num); slurStops = true; }
              } else if (x.tag == "fermata") {
                n.fermata = true;
              } else if (x.tag == "arpeggiate") {
                n.arp = true;
                n.arpDown = x.get("direction") && std::strcmp(x.get("direction"), "down") == 0;
              } else if (x.tag == "articulations") {
                for (const XNode& a : x.kids) {
                  if (a.tag == "staccato" || a.tag == "spiccato") n.stacc = true;
                  else if (a.tag == "staccatissimo") n.staccatissimo = true;
                  else if (a.tag == "detached-legato") n.portato = true;
                  else if (a.tag == "tenuto") n.tenuto = true;
                  else if (a.tag == "accent") n.accent = std::max(n.accent, 14);
                  else if (a.tag == "strong-accent") n.accent = std::max(n.accent, 20);
                  // (a caesura: a short pause after the note, the time stopped; a breath mark: a small lift, the note
                  // shortened and the time kept. Before, both were portato. PJ_MXL_CAESURA=0: as before.)
                  else if (a.tag == "breath-mark" || a.tag == "caesura") {
                    if (kCaesura > 0) (a.tag == "caesura" ? n.caesura : n.breath) = true;
                    else n.portato = true;
                  }
                }
              } else if (x.tag == "ornaments") {
                int acc = 99;
                for (const XNode& o : x.kids)
                  if (o.tag == "accidental-mark") {
                    const std::string a = o.text;
                    acc = a == "sharp" ? 1 : a == "flat" ? -1 : a == "natural" ? 0 : a == "double-sharp" ? 2 : a == "flat-flat" ? -2 : 99;
                  }
                for (const XNode& o : x.kids) {
                  if (o.tag == "trill-mark") n.orn = 't';
                  else if (o.tag == "inverted-mordent") n.orn = 'M';
                  else if (o.tag == "mordent") n.orn = 'm';
                  else if (o.tag == "turn" || o.tag == "delayed-turn") n.orn = 'u';
                  else if (o.tag == "inverted-turn") n.orn = 'U';
                  else if (o.tag == "tremolo") {
                    n.trem = std::max(1, std::atoi(o.text.c_str()));
                    const std::string t = o.get("type") ? o.get("type") : "single";
                    n.tremType = t == "start" ? 2 : t == "stop" ? 3 : t == "unmeasured" ? 1 : 1;
                    if (t == "unmeasured") n.trem = 4;
                  }
                }
                if (n.orn) {
                  n.upper = neighbour(step, octave, st.fifths, 1, n.orn == 't' || n.orn == 'M' ? acc : 99) + st.transpose;
                  n.lower = neighbour(step, octave, st.fifths, -1, n.orn == 'm' ? acc : 99) + st.transpose;
                }
              } else if (x.tag == "technical" && kDetails) {
                for (const XNode& tc : x.kids) {
                  if (tc.tag == "down-bow") { n.bow = 1; ++techMarks; }
                  else if (tc.tag == "up-bow") { n.bow = -1; ++techMarks; }
                  else if (tc.tag == "harmonic") { n.harmonic = true; ++techMarks; }
                  else if (tc.tag == "pluck" || tc.tag == "snap-pizzicato" || tc.tag == "pizzicato") { n.pizzNote = true; ++techMarks; }
                }
              }
            }
          }
          n.slurred = !slursOpen.empty() || slurStarts || slurStops;
          {  // (the lyric of this pass: its verse if it has one, else the first)
            std::map<int, std::string> ly;
            int kk = 0;
            for (const XNode& l : e.kids)
              if (l.tag == "lyric") {
                const int v = verseOf(l, kk++);
                if (!(dropSmall && smallLyric(l))) ly[v] = lyricText(l);
              }
            if (!ly.empty()) {  // (none for this pass: the highest verse under it)
              auto it = ly.upper_bound(order[k].pass);
              // (no verse at or under the pass: a line under the first one that the first leaves empty here, a
              // translation printed below the original. Not sung: before, its syllable was, and Fauré's Après un
              // rêve, French over Italian, sang "réveil mor des songes" (a-mor) and "nuit, vo rends-moi". Only
              // where the piece has no first verse on any note is its lowest line the one sung.)
              if (it != ly.begin()) n.lyric = std::prev(it)->second;
              else if (it->first == lowestVerse) n.lyric = it->second;
            }
          }
          if (n.fermata) fermatas.push_back({n.q, n.q + n.len});
          // (a tied note with a syllable of its own is sung anew: the tie is another line's, as "– las, | tris-te" in
          // Après un rêve, tied for the Italian under it; before, "tris" was lost in the tie)
          bool ownSyllable = false;
          for (char c : n.lyric) ownSyllable = ownSyllable || std::isalpha(uint8_t(c)) || uint8_t(c) >= 0x80;
          if (n.tieStop && ownSyllable) tieOpen.erase(n.key);
          if (n.tieStop && !ownSyllable) {
            auto o = tieOpen.find(n.key);
            if (o != tieOpen.end() && std::abs(notes[o->second].q + notes[o->second].len - n.q) < 0.02) {
              PNote& was = notes[o->second];
              was.len = n.q + n.len - was.q;
              was.fermata = was.fermata || n.fermata;
              was.caesura = was.caesura || n.caesura, was.breath = was.breath || n.breath;
              was.stacc = n.stacc; was.staccatissimo = n.staccatissimo;
              if (!n.tieStart) tieOpen.erase(o);
              continue;
            }
          }
          notes.push_back(n);
          if (n.tieStart) tieOpen[n.key] = notes.size() - 1;
        }
      }
    }
    for (Wedge& w : wedges[pi])  // (words: to the next level mark, else two bars)
      if (w.b < 0) {
        double to = w.a + 8;
        for (const DynMark& d : dyn[pi])
          if (d.kind != 1 && d.q > w.a + 0.01 && d.q < w.a + 32) { to = d.q; break; }
        w.b = to;
      }
  }

  // The tempo: written marks, then rit. / accel. where nothing is written for them, then the fermatas.
  std::sort(tempos.begin(), tempos.end(), [](const TempoMark& a, const TempoMark& b) { return a.q < b.q; });
  // (a tempo the words name, Allegro, Adagio, Langsam, più mosso, where no number is written by them (within half
  // a quarter), at the metre's beat (beatQpm); with no number and no such words anywhere, the movement's title and
  // the score's printed words ("1. Grave"); and with none of them, a guess from the notes. Before, all these played
  // at 100 quarters a minute: 10 of the 12 quartet movements in ~/midi/strings, Mozart's K. 458 Adagio at more than
  // three times its tempo. PJ_MXL_TEMPO_WORDS=0: as before.)
  std::string tempoFrom;
  std::map<double, int> wordKind;  // (the tempos from the words: 1 named, 2 a change from the one before)
  if (knob("PJ_MXL_TEMPO_WORDS", 1) > 0) {
    auto metreAt = [&](double q) {
      size_t k = size_t(std::upper_bound(mStart.begin(), mStart.end() - 1, q + 1e-6) - mStart.begin());
      k = std::min(order.size() - 1, k > 0 ? k - 1 : 0);
      return std::pair<int, int>(beats[size_t(order[k].m)], beatType[size_t(order[k].m)]);
    };
    std::stable_sort(wordTempos.begin(), wordTempos.end(), [](const WordTempo& a, const WordTempo& b) { return a.q < b.q; });
    const bool numbered = !tempos.empty();
    bool wordAtStart = false;
    for (const WordTempo& w : wordTempos) wordAtStart = wordAtStart || (w.rate > 0 && w.q < 0.5);
    if (!numbered && !wordAtStart) {  // (the titles and the printed words)
      std::string titles = score->kidText("movement-title");
      if (const XNode* w = score->kid("work")) titles += " , " + w->kidText("work-title");
      for (const XNode& c : score->kids)
        if (c.tag == "credit")
          for (const XNode& cw : c.kids)
            if (cw.tag == "credit-words") titles += " , " + cw.text;
      double rel = 0;
      bool cap = false;
      if (const double r = tempoWords(plainWords(titles), &rel, &cap); r > 0 && !order.empty()) {
        const auto [b, bt] = metreAt(0);
        tempos.push_back({0, beatQpm(r, b, bt)});
        char buf[120];
        std::snprintf(buf, sizeof buf, "; the tempo from the title, %.0f a minute", tempos[0].qpm);
        tempoFrom = buf;
      }
    }
    // (nothing written: a guess, for an instrumental piece of the Classical or a later era (the guess is fitted on
    // the quartets in ~/midi/strings): with short notes (32nds, sextuplets: a quarter's sixth or less) for 3 % of its
    // notes or more, a slow movement, its notes begun at about 2.5 a second (150 / the onsets a quarter, all parts
    // together: K. 458 iii 34 against some 30 played, op. 18/1 ii 53 against 40-50, K. 80 i 49, Haydn op. 74/1 ii 48
    // against 48), 30 to 80 a minute; without them a quick one, Allegro at the metre's beat (op. 18/1 i 138 against
    // some 140, op. 74/1 i 138 against 132, iv 138 against 160, K. 458 ii 128 against 138, iv 138 against 168). The
    // songs keep 100: their accompaniments' figures say little of their tempo (the Lieder corpus's 1352 written
    // tempos: a median of 94 whatever the notes). PJ_MXL_TEMPO_GUESS=0: 100.)
    bool sung = false;
    for (const Part& p : parts) sung = sung || (p.vocal && !p.skip);
    std::string composer;
    if (const XNode* id = score->kid("identification"))
      for (const XNode& c : id->kids)
        if (c.tag == "creator" && c.get("type") && std::strcmp(c.get("type"), "composer") == 0) composer = c.text;
    if (!numbered && !wordAtStart && tempos.empty() && !sung && composerEra(composer) != "baroque" && knob("PJ_MXL_TEMPO_GUESS", 1) > 0 && !order.empty() && mStart.back() > 8) {
      std::set<long> onsets;
      size_t all = 0, shorts = 0;
      for (const PNote& n : notes) {
        if (n.grace || n.chord || parts[size_t(n.part)].drums) continue;
        onsets.insert(std::lround(n.q * 96));
        ++all;
        shorts += n.len <= 1.0 / 6 + 1e-3;
      }
      if (all >= 32) {
        const double perQ = double(onsets.size()) / mStart.back(), share = double(shorts) / double(all);
        const auto [b, bt] = metreAt(0);
        const bool slow = share >= 0.03;
        // (a quick one with few notes moving, a minuet in quarters (op. 74/1 iii, 1.14 onsets a quarter: 100 against
        // some 150) or a chorale, nearer 100: Allegro from 2 onsets a quarter, 100 at 1.2 and under)
        const double x = std::clamp(std::log(perQ / 1.2) / std::log(2 / 1.2), 0.0, 1.0);
        // (but a minuet is not a chorale: in 3/4, with no short notes and hardly a fermata (a chorale halts at
        // each line's end: one in 8 bars or more), the dance's quarter, 144: op. 74/1 iii's Menuetto Allegretto
        // some 150 (was 100), K. 458 ii's Menuetto Moderato some 138 (was 128); a quick 3/4 is at least that, op. 18/1 i's
        // Allegro con brio 144 (was 138). PJ_MXL_MINUET: that tempo, 0: by the notes as above.)
        std::set<long> halts;
        for (const auto& f : fermatas) halts.insert(std::lround(f.first * 96));
        const double minuet = knob("PJ_MXL_MINUET", 144.0);
        const bool dance = !slow && minuet > 0 && b == 3 && bt == 4 && double(halts.size()) * 8 < double(mStart.size());
        tempos.push_back({0, slow ? std::clamp(150 / perQ, 30.0, 80.0) : dance ? std::max(minuet, beatQpm(100 * std::pow(1.38, x), b, bt)) : beatQpm(100 * std::pow(1.38, x), b, bt)});
        char buf[200];
        std::snprintf(buf, sizeof buf, "; no tempo written: guessed %.0f a minute (%s: %.0f %% of the notes a sixth of a quarter or shorter, %.2f onsets a quarter)",
                      tempos[0].qpm, slow ? "a slow movement" : dance ? "3/4, no short notes, no fermatas: a dance's quarter at least" : "no short notes", 100 * share, perQ);
        tempoFrom = buf;
      }
    }
    // (then the words' tempos and changes through the piece; a change has the tempo before it to change)
    int named = 0;
    double firstWord = 0;
    for (const WordTempo& w : wordTempos) {
      bool near = false;
      double base = -1;
      for (const TempoMark& t : tempos) {
        if (std::abs(t.q - w.q) < 0.5) near = true;
        if (t.q <= w.q + 1e-6) base = t.qpm;
      }
      for (const auto& [q, kind] : wordKind)  // (a change written in two parts a little apart: once)
        if (w.rel > 0 && kind == 2 && std::abs(q - w.q) < 4) near = true;
      if (near) continue;
      if (base < 0) base = tempos.empty() || wordKind.count(tempos[0].q) ? 100 : tempos[0].qpm;  // (as the beginning will have it)
      const auto [b, bt] = metreAt(w.q);
      const double qpm = w.rate > 0 ? beatQpm(w.rate, b, bt) : base > 0 ? base * w.rel : -1;
      if (qpm <= 0) continue;
      tempos.push_back({w.q, qpm});
      std::stable_sort(tempos.begin(), tempos.end(), [](const TempoMark& a, const TempoMark& c) { return a.q < c.q; });
      wordKind[w.q] = w.rate > 0 ? 1 : 2;
      if (named == 0) firstWord = qpm;
      ++named;
    }
    if (named > 0) {
      char b[160];
      std::snprintf(b, sizeof b, "; %d tempo%s from the words%s, the first %.0f a minute", named, named == 1 ? "" : "s", numbered ? " beside the numbers" : "", firstWord);
      tempoFrom += b;
    }
  }
  // (the first tempo written later: from the beginning; one the words name later, from there only, 100 before it)
  if (tempos.empty() || tempos[0].q > 0.01) tempos.insert(tempos.begin(), {0, tempos.empty() || wordKind.count(tempos[0].q) ? 100.0 : tempos[0].qpm});
  {
    std::vector<TempoMark> add;
    std::sort(graduals.begin(), graduals.end(), [](const Gradual& a, const Gradual& b) { return a.q < b.q; });
    // (a tempo: back to the tempo before the change; Tempo I: to the first. The change undone: a rit., a più mosso
    // or such, a tempo named by the words for 8 quarters or less ("Lento" for a bar in Haydn's Sympathy); before, an
    // a tempo went back to the last tempo written, which a word now may be)
    std::vector<std::pair<double, bool>> backs;  // (q, to the first)
    for (double a : aTempo) backs.push_back({a, false});
    for (double a : tempoPrimo) backs.push_back({a, true});
    std::sort(backs.begin(), backs.end());
    auto backTo = [&](double a, bool primo) {
      if (primo) return tempos[0].qpm;
      int at = 0;
      for (size_t i = 0; i < tempos.size(); ++i)
        if (tempos[i].q <= a + 1e-6) at = int(i);
      while (at > 0) {
        const auto k = wordKind.find(tempos[size_t(at)].q);
        if (k == wordKind.end() || (k->second == 1 && a - tempos[size_t(at)].q > 8)) break;
        --at;
      }
      return tempos[size_t(at)].qpm;
    };
    for (const Gradual& g : graduals) {
      double end = g.q + 8;
      bool written = false;
      for (const TempoMark& t : tempos) {
        if (t.q > g.q + 0.01 && t.q < g.q + 8 && !wordKind.count(t.q)) { written = true; break; }  // (a number written in it: the rit.'s own)
      }
      if (written) continue;
      // (resumeQpm: the tempo it goes back to at an a tempo, -2 at a tempo written there, which stands)
      static const bool kResume = knob("PJ_MXL_RIT_RESUME", 1) > 0;
      double resume = 1e30, resumeQpm = -1;
      for (const auto& [a, primo] : backs)
        if (a > g.q) { resume = a, resumeQpm = backTo(a, primo); break; }
      for (const TempoMark& t : tempos)
        if (t.q > g.q) {
          if (t.q < resume) resume = t.q, resumeQpm = -2;
          break;
        }
      end = std::min(end, resume);
      double base = tempos[0].qpm;
      for (const TempoMark& t : tempos)
        if (t.q <= g.q) base = t.qpm;
      for (double q = g.q; q < end - 1e-6; q += 0.25) add.push_back({q, base * (1 + (g.x - 1) * std::min(1.0, (q - g.q + 0.25) / std::max(0.25, end - g.q)))});
      // (nothing written after it, or written only later than its 8 quarters: back in tempo after them, where they
      // are not in the piece's last 8 quarters (its end, and a final rit. kept). Before, the rest of the piece stayed
      // slowed: the calando in bar 86 of K. 458 i made the 197 bars after it, the exposition's repeat and all, 15 %
      // slower; and a tempo written further on was overwritten by the one before the rit. PJ_MXL_RIT_RESUME=0: as
      // before.)
      if (!kResume) {
        if (resume < 1e29) add.push_back({resume, base});
      } else if (resumeQpm == -2) {
        if (end < resume - 1e-6 && end < mStart.back() - 8) add.push_back({end, base});
      } else if (resume < 1e29) {
        add.push_back({resume, resumeQpm > 0 ? resumeQpm : base});
      } else if (end < mStart.back() - 8) {
        add.push_back({end, base});
      }
    }
    for (const auto& [a, primo] : backs) {  // (a tempo: the tempo before the change)
      bool has = false;
      for (const TempoMark& t : tempos)
        if (std::abs(t.q - a) < 0.01) has = true;
      for (const TempoMark& t : add)
        if (std::abs(t.q - a) < 0.01) has = true;
      if (has) continue;
      add.push_back({a, backTo(a, primo)});
    }
    tempos.insert(tempos.end(), add.begin(), add.end());
    std::stable_sort(tempos.begin(), tempos.end(), [](const TempoMark& a, const TempoMark& b) { return a.q < b.q; });
  }
  std::sort(fermatas.begin(), fermatas.end());
  {
    std::vector<std::pair<double, double>> u;
    for (const auto& f : fermatas) {
      if (f.second <= f.first) continue;
      if (!u.empty() && f.first <= u.back().second + 1e-6) u.back().second = std::max(u.back().second, f.second);
      else u.push_back(f);
    }
    fermatas = u;
  }
  auto baseQpm = [&](double q) {
    double v = tempos[0].qpm;
    for (const TempoMark& t : tempos) {
      if (t.q > q + 1e-9) break;
      v = t.qpm;
    }
    return v;
  };
  static const double kFermata = std::getenv("PJ_MXL_FERMATA") ? std::atof(std::getenv("PJ_MXL_FERMATA")) : 1.75;
  auto held = [&](double q) {
    for (const auto& f : fermatas)
      if (q >= f.first - 1e-9 && q < f.second - 1e-9) return kFermata;
    return 1.0;
  };
  // (a caesura: the time stops for a beat at the tempo (a quarter), 0.3 to 0.8 s, times PJ_MXL_CAESURA; the pause
  // put into the last 16th of a quarter before it, which hardly a note begins in; a MIDI tempo is 3.6 a minute at
  // the slowest, the pause at most a second)
  for (const PNote& n : notes)
    if (n.caesura) caesuras.push_back(n.q + n.len);
  std::sort(caesuras.begin(), caesuras.end());
  caesuras.erase(std::unique(caesuras.begin(), caesuras.end(), [](double a, double b) { return std::abs(a - b) < 0.01; }), caesuras.end());
  const double kCaesuraW = 1.0 / 16;
  auto caesuraAt = [&](double q) {
    for (double c : caesuras)
      if (q >= c - kCaesuraW - 1e-9 && q < c - 1e-9) return true;
    return false;
  };
  std::vector<TempoMark> tmap;  // the tempo actually played, from each point on
  {
    std::set<double> at;
    for (const TempoMark& t : tempos) at.insert(t.q);
    for (const auto& f : fermatas) { at.insert(f.first); at.insert(f.second); }
    for (double c : caesuras) { at.insert(c - kCaesuraW); at.insert(c); }
    for (double q : at) {
      double v = baseQpm(q) / held(q);
      if (caesuraAt(q)) {
        const double pause = kCaesura * std::clamp(60 / v, 0.3, 0.8);
        v = std::max(3.6, kCaesuraW * 60 / (kCaesuraW * 60 / v + pause));
      }
      if (tmap.empty() || std::abs(tmap.back().qpm - v) > 1e-9) tmap.push_back({q, v});
    }
  }
  auto secAt = [&](double q) {
    double s = 0;
    for (size_t i = 0; i < tmap.size(); ++i) {
      const double a = tmap[i].q, b = i + 1 < tmap.size() ? tmap[i + 1].q : 1e30;
      if (q <= a) break;
      s += (std::min(q, b) - a) * 60 / tmap[i].qpm;
    }
    return s;
  };
  auto qAfter = [&](double q, double sec) {  // the quarter `sec` seconds after q
    double t = secAt(q) + sec, s = 0;
    for (size_t i = 0; i < tmap.size(); ++i) {
      const double a = tmap[i].q, b = i + 1 < tmap.size() ? tmap[i + 1].q : 1e30;
      const double segS = (b - a) * 60 / tmap[i].qpm;
      if (s + segS >= t) return a + (t - s) * tmap[i].qpm / 60;
      s += segS;
    }
    return q;
  };

  // The dynamics: a part with no marks follows the first that has them.
  int lead = -1;
  for (size_t pi = 0; pi < parts.size(); ++pi)
    if (!parts[pi].skip && (!dyn[pi].empty() || !wedges[pi].empty()) && !parts[pi].vocal) { lead = int(pi); break; }
  for (size_t pi = 0; pi < parts.size(); ++pi) {
    if (dyn[pi].empty() && wedges[pi].empty() && lead >= 0) { dyn[pi] = dyn[size_t(lead)]; wedges[pi] = wedges[size_t(lead)]; }
    std::stable_sort(dyn[pi].begin(), dyn[pi].end(), [](const DynMark& a, const DynMark& b) { return a.q < b.q; });
  }
  // (the marks on one note relative to the level around it (the owner, 2026-12-09, of Gute Nacht's piano: "the same
  // for pianist", after "the singer should maintain more of a 'line' in volume instead of singing single notes
  // louder"; and 2026-12-07: "there is nothing absolute about pppp and ffff, they relate to their musical
  // context"). An fp stood at velocity 96 wherever it was written: in that pianissimo song five chords at 103 to
  // 107 among 45 to 50. Now an fp, an sfp, an sf and an accent each add their push to the level they stand in, the
  // push as it was at mezzo forte (80) and in proportion to the level elsewhere, PJ_MXL_FP_PUSH, 20 (sfp 28), for the
  // fp; after it the level is piano (49), or the one before if that was softer. PJ_MXL_MARKS_RELATIVE=0: as before.)
  static const bool kRelMarks = [] { const char* e = std::getenv("PJ_MXL_MARKS_RELATIVE"); return !e || std::atof(e) > 0; }();
  static const double kFpPush = [] { const char* e = std::getenv("PJ_MXL_FP_PUSH"); return e ? std::atof(e) : 20.0; }();
  auto levelAt = [&](int pi, double q) {  // the steady level and the note's own push at q
    int v = 80;
    for (const DynMark& d : dyn[size_t(pi)]) {
      if (d.q > q + 1e-6) break;
      if (d.kind == 0) v = d.vel;
      else if (d.kind == 2) {
        if (!kRelMarks) v = std::abs(d.q - q) < 1e-6 ? d.vel : d.second;
        else if (std::abs(d.q - q) >= 1e-6) v = std::min(v, d.second);  // (after it: piano, or softer as it was)
      }
    }
    return v;
  };
  auto pushOf = [&](double push, double level) { return kRelMarks ? push * std::clamp(level, 1.0, 127.0) / 80.0 : push; };
  // (the level line at q: the marks and the wedges, no accent or push)
  // The wedges in their order, and the pairs: a short wedge with no mark at its end and a contrary one beginning
  // within a quarter of that end are one swell, up and back (< >, or > <). (Before, each of the two returned by
  // itself over a quarter after its end as well: a swell rose 12 steps, fell 24 in the diminuendo's first quarter
  // and came back up 12 after it.)
  std::vector<std::vector<char>> wedgePaired(parts.size());
  auto wedgeTarget = [&](size_t part, const Wedge& w, double* at) {  // (the level mark a wedge leads to: within a quarter of its end)
    for (const DynMark& d : dyn[part])
      if (d.kind != 1 && d.q >= w.b - 1.0 && d.q <= w.b + 1.0 && d.q > w.a + 1e-6) { *at = d.q; return d.vel; }
    return -1;
  };
  for (size_t pi = 0; pi < parts.size(); ++pi) {
    std::vector<Wedge>& ws = wedges[pi];
    std::stable_sort(ws.begin(), ws.end(), [](const Wedge& x, const Wedge& y) { return x.a < y.a; });
    wedgePaired[pi].assign(ws.size(), 0);
    for (size_t k = 0; k + 1 < ws.size(); ++k) {
      double at = 0;
      if (wedgePaired[pi][k] || ws[k].sign != -ws[k + 1].sign || ws[k].b - ws[k].a >= 6 || wedgeTarget(pi, ws[k], &at) >= 0) continue;
      if (ws[k + 1].a >= ws[k].b - 1e-6 && ws[k + 1].a <= ws[k].b + 1.0) wedgePaired[pi][k] = wedgePaired[pi][k + 1] = 1;
    }
  }
  // (the line with the part's first `count` wedges: a wedge to a mark starts from the line as the wedges before it
  // left it, and is the line up to its mark; the mark itself is the level from its place on. Before, the wedge's
  // whole step was added to the mark's own level on the note at the mark, when the mark stood at the wedge's end:
  // a crescendo from p to f gave that note the step twice, 127, and a diminuendo through it back to f; and where
  // the mark came after the wedge's end the notes between fell back to the level before the wedge.)
  auto lineUpTo = [&](auto&& self, int part, double nq, size_t count) -> double {
    const std::vector<Wedge>& ws = wedges[size_t(part)];
    double v = levelAt(part, nq);
    for (size_t k = 0; k < std::min(count, ws.size()); ++k) {
      const Wedge& w = ws[k];
      if (nq < w.a - 1e-6) continue;
      double targetQ = 0;
      const int target = wedgeTarget(size_t(part), w, &targetQ);
      const double x = std::clamp((nq - w.a) / std::max(0.01, w.b - w.a), 0.0, 1.0);
      if (target >= 0) {
        if (nq < targetQ - 1e-6) {
          const double from = self(self, part, w.a, k);
          v = from + (target - from) * x;
        }
        continue;
      }
      const double delta = w.sign * 12.0;
      if (nq <= w.b) v += delta * x;
      else if (w.b - w.a < 6 && !wedgePaired[size_t(part)][k]) v += delta * std::max(0.0, 1 - (nq - w.b));
      else {
        bool marked = false;
        for (const DynMark& d : dyn[size_t(part)])
          if (d.kind == 0 && d.q > w.b - 1e-6 && d.q <= nq + 1e-6) marked = true;
        if (!marked) v += delta;
      }
    }
    return v;
  };
  auto lineVel = [&](int part, double nq) { return lineUpTo(lineUpTo, part, nq, wedges[size_t(part)].size()); };
  for (size_t pi = 0; pi < parts.size(); ++pi) {
    auto byQ = [](const std::pair<double, bool>& a, const std::pair<double, bool>& b) { return a.first < b.first; };
    std::stable_sort(sordSpans[pi].begin(), sordSpans[pi].end(), byQ);
    std::stable_sort(pizzSpans[pi].begin(), pizzSpans[pi].end(), byQ);
  }
  auto spanOn = [](const std::vector<std::pair<double, bool>>& sp, double nq) {
    bool on = false;
    for (const auto& [sq, val] : sp)
      if (sq <= nq + 1e-6) on = val;
    return on;
  };
  auto velocity = [&](const PNote& n) {
    double v = lineVel(n.part, n.q);
    const double around = v;
    for (const DynMark& d : dyn[size_t(n.part)])
      if (d.kind == 1 && std::abs(d.q - n.q) < 1e-6) v += pushOf(d.vel, around);
      else if (kRelMarks && d.kind == 2 && std::abs(d.q - n.q) < 1e-6) v += pushOf(d.vel > 100 ? kFpPush * 1.4 : kFpPush, around);
    v += pushOf(n.accent, around);
    if (kDetails) {
      if (spanOn(sordSpans[size_t(n.part)], n.q)) v -= 10;
      if (n.bow != 0) v += n.bow > 0 ? 3 : -2;
      if (n.harmonic) v -= 8;
    }
    return std::clamp(int(std::lround(v)), 1, 127);
  };
  if (kDetails) {
    for (const PNote& n : notes)
      if (n.pizzNote && !parts[size_t(n.part)].vocal && !spanOn(pizzSpans[size_t(n.part)], n.q)) {
        ctrls.push_back({n.q, n.part, 80, 127});
        ctrls.push_back({n.q + std::max(0.05, n.len), n.part, 80, 0});
      }
    // (Brass con sord. / gestopft / stopped spans -> CC 67 for Horn::setMute; OrchestraReview Brass #5.)
    for (size_t pi = 0; pi < parts.size(); ++pi) {
      const int pr = parts[pi].program;
      if (pr >= 56 && pr <= 60)
        for (const auto& [sq, on] : sordSpans[pi]) ctrls.push_back({sq, int(pi), 67, uint8_t(on ? 127 : 0)});
    }
  }

  // The notes as sounded: grace notes, ornaments, tremolos, arpeggios, lengths.
  struct Out { int part; double on, off; int key, vel; std::string lyric; int line = 0; int staff = 1; };
  std::vector<Out> out;
  std::vector<size_t> outFrom(notes.size() + 1, 0);  // (the sounded notes each written one made: out[outFrom[i] .. outFrom[i + 1]))
  std::map<std::pair<int, double>, std::pair<bool, std::vector<size_t>>> arps;  // (part, q) -> downwards, the rolled notes
  std::vector<std::vector<size_t>> graceRun(notes.size());
  {
    std::map<std::pair<int, int>, std::vector<size_t>> pending;  // (part, voice) -> grace notes waiting
    for (size_t i = 0; i < notes.size(); ++i) {
      const PNote& n = notes[i];
      const std::pair<int, int> pv{n.part, n.voice + 100 * n.staff};
      if (n.grace) { pending[pv].push_back(i); continue; }
      if (!n.chord && pending.count(pv)) { graceRun[i] = pending[pv]; pending.erase(pv); }
    }
  }
  // A sung part's lines (the owner, 2026-12-08: a choir's score, "SATB music (even with further SATB divisi)"): a
  // part with two voices on its staff (the women's soprano and alto, the men's tenor and bass) or with chords in a
  // voice (a divisi) is as many singers, each with its own line, words and breath. A line: a voice of the part, and
  // under it each further note of the voice's chords; one with fewer than 8 notes and under 15 % of the part's
  // notes stays with the line above it (a chord here and there: the lead's harmony singers, as before); so does a
  // second voice with under 40 % of the fullest one's notes. The lines
  // are numbered from the highest (by their notes' middle). PJ_MXL_LINES=0: a part is one singer.
  std::vector<int> partLines(parts.size(), 1);
  std::vector<std::vector<char>> lineHalf(parts.size());  // (a line that is half of a section divided: below)
  if (!std::getenv("PJ_MXL_LINES") || std::atoi(std::getenv("PJ_MXL_LINES")) != 0) {
    for (size_t pi = 0; pi < parts.size(); ++pi) {
      if (!parts[pi].vocal || parts[pi].skip || parts[pi].verse > 0) continue;
      std::map<std::tuple<int, long>, std::vector<size_t>> at;  // (voice, time) -> the notes begun there
      size_t all = 0;
      for (size_t i = 0; i < notes.size(); ++i) {
        const PNote& n = notes[i];
        if (n.part != int(pi) || n.grace || n.rest) continue;
        at[{n.voice + 100 * n.staff, std::lround(n.q * 960)}].push_back(i);
        ++all;
      }
      std::map<std::pair<int, int>, std::vector<size_t>> group;  // (voice, rank in the chord) -> its notes
      for (auto& [where, idx] : at) {
        std::sort(idx.begin(), idx.end(), [&](size_t a, size_t b) { return notes[a].key > notes[b].key; });
        int rank = 0;
        for (size_t k = 0; k < idx.size(); ++k) {
          if (k > 0 && notes[idx[k]].key != notes[idx[k - 1]].key) ++rank;
          group[{std::get<0>(where), rank}].push_back(idx[k]);
        }
      }
      // (a small group goes to the one above it in its voice, a voice's only small group to the part's first)
      struct G { std::pair<int, int> id; std::vector<size_t> idx; double mean; };
      std::vector<G> gs;
      size_t top = 0;  // (the part's fullest voice)
      for (auto& [id, idx] : group)
        if (id.second == 0) top = std::max(top, idx.size());
      for (auto& [id, idx] : group) {
        // (... and a second voice on the staff is a singer only with 40 % of the fullest voice's notes: a few bars
        // of another rhythm for a translation's words, as in Fauré's Après un rêve, are not a second singer)
        const bool small = (idx.size() < 8 && idx.size() < 0.15 * all) || (id.second == 0 && idx.size() < 0.4 * top);
        if (small && !gs.empty()) { gs.back().idx.insert(gs.back().idx.end(), idx.begin(), idx.end()); continue; }
        gs.push_back({id, idx, 0});
      }
      for (G& g : gs) {
        for (size_t i : g.idx) g.mean += notes[i].key;
        g.mean /= std::max<size_t>(1, g.idx.size());
      }
      std::stable_sort(gs.begin(), gs.end(), [](const G& a, const G& b) { return a.mean > b.mean; });
      for (size_t k = 0; k < gs.size(); ++k)
        for (size_t i : gs[k].idx) notes[i].line = int(std::min<size_t>(k, 7));
      partLines[pi] = int(std::min<size_t>(std::max<size_t>(1, gs.size()), 8));
      // (a chord's word stands at one of its notes, the lowest in some writers' files: it is the word of every
      // line that has a note in the chord. Without this the upper line of a divisi lost its words to the lower.)
      if (gs.size() > 1)
        for (auto& [where, idx] : at) {
          const std::string* word = nullptr;
          for (size_t i : idx)
            if (!notes[i].lyric.empty()) { word = &notes[i].lyric; break; }
          if (!word) continue;
          const std::string w = *word;
          std::map<int, size_t> first;  // (line -> its first note here)
          std::map<int, bool> has;
          for (size_t i : idx) {
            if (!first.count(notes[i].line)) first[notes[i].line] = i;
            has[notes[i].line] = has[notes[i].line] || !notes[i].lyric.empty();
          }
          for (auto& [line, i] : first)
            if (!has[line]) notes[i].lyric = w;
        }
      // (a voice with neither a note nor a rest where the voice over it on the staff has a note: the two on one
      // note, written once, as a hymn's alto on the soprano's note; it sings that note, and its word)
      for (size_t k = 1; k < gs.size() && k < 8; ++k) {
        if (gs[k].id.second != 0 || gs[k - 1].id.second != 0) continue;  // (a voice's own line under another voice's)
        std::vector<std::pair<double, double>> has;
        for (size_t i : gs[k].idx) has.push_back({notes[i].q, notes[i].q + notes[i].len});
        for (const RestSpan& r : restSpans)
          if (r.part == int(pi) && r.voice == gs[k].id.first) has.push_back({r.a, r.b});
        std::vector<PNote> more;
        for (size_t i : gs[k - 1].idx) {
          const PNote& n = notes[i];
          if (n.grace || n.len <= 0) continue;
          double covered = 0;
          for (const auto& h : has) covered += std::max(0.0, std::min(h.second, n.q + n.len) - std::max(h.first, n.q));
          if (covered > 0.1 * n.len) continue;
          PNote d = n;
          d.voice = gs[k].id.first % 100, d.staff = gs[k].id.first / 100, d.line = int(k);
          d.arp = false;
          more.push_back(d);
        }
        for (const PNote& d : more) { gs[k].idx.push_back(notes.size()); notes.push_back(d); }
      }
      // (a divisi, the lower notes of a voice's chords: the section's second half. Where the section is not
      // divided it sings with the first, the same notes and words, as a choir's second tenors do; without this it
      // sang only the divided bars, entering and leaving inside words. Both halves at 3 dB under a whole section's
      // singer, the two together a section. PJ_MXL_DIVISI_UNISON=0: the divided bars alone.)
      lineHalf[pi].assign(size_t(partLines[pi]), 0);
      if (!std::getenv("PJ_MXL_DIVISI_UNISON") || std::atoi(std::getenv("PJ_MXL_DIVISI_UNISON")) != 0)
        for (size_t k = 0; k < gs.size() && k < 8; ++k) {
          if (gs[k].id.second == 0) continue;
          size_t up = gs.size();
          for (size_t q = 0; q < gs.size() && q < 8; ++q)
            if (gs[q].id.first == gs[k].id.first && gs[q].id.second == 0) up = q;
          if (up == gs.size()) continue;
          std::vector<std::pair<double, double>> has;
          for (size_t i : gs[k].idx) has.push_back({notes[i].q, notes[i].q + notes[i].len});
          std::vector<PNote> more;
          for (size_t i : gs[up].idx) {
            const PNote& n = notes[i];
            if (n.grace || n.len <= 0) continue;
            double covered = 0;
            for (const auto& h : has) covered += std::max(0.0, std::min(h.second, n.q + n.len) - std::max(h.first, n.q));
            if (covered > 0.1 * n.len) continue;
            PNote d = n;
            d.line = int(k);
            d.arp = false;
            more.push_back(d);
          }
          for (const PNote& d : more) { gs[k].idx.push_back(notes.size()); notes.push_back(d); }
          lineHalf[pi][k] = lineHalf[pi][up] = 1;
        }
    }
    graceRun.resize(notes.size());
    outFrom.assign(notes.size() + 1, 0);
    // (grace notes with their note)
    for (size_t i = 0; i < notes.size(); ++i)
      for (size_t g : graceRun[i]) notes[g].line = notes[i].line;
  }
  for (size_t i = 0; i < notes.size(); ++i) {
    PNote& n = notes[i];
    outFrom[i] = out.size();
    if (n.grace) continue;
    const Part& part = parts[size_t(n.part)];
    n.vel = velocity(n);
    double on = n.q, len = n.len;
    // (grace notes on the beat: a single appoggiatura takes half the note, or its own written value if less;
    // a slashed one or a group about 70 ms a note)
    if (!graceRun[i].empty()) {
      std::vector<size_t> run = graceRun[i];
      const bool single = run.size() == 1 || std::all_of(run.begin() + 1, run.end(), [&](size_t g) { return notes[g].chord; });
      double each = qAfter(on, 0.07) - on;
      double total = 0;
      if (single && !notes[run[0]].slash) total = std::min(len / 2, notes[run[0]].graceLen);
      int steps = 0;
      for (size_t g : run) steps += !notes[g].chord;
      if (total <= 0) total = std::min(len * 0.5, each * steps);
      const double one = total / std::max(1, steps);
      double at = on;
      for (size_t g : run) {
        if (!notes[g].chord && g != run[0]) at += one;
        out.push_back({n.part, at, at + one, notes[g].key, std::max(1, n.vel - 4), std::string()});
      }
      on += total;
      len -= total;
    }
    if (n.trem && (n.tremType == 1 || n.tremType == 2)) {
      const double step = std::max(0.0625, 0.5 * std::pow(0.5, n.trem - 1));
      if (n.tremType == 1) {
        for (double q = on; q < on + len - 1e-6; q += step)
          out.push_back({n.part, q, std::min(on + len, q + step * 0.9), n.key, n.vel, q == on ? n.lyric : std::string()});
        continue;
      }
      size_t j = i + 1;  // (the other note of a two-note tremolo)
      while (j < notes.size() && !(notes[j].part == n.part && notes[j].tremType == 3)) ++j;
      if (j < notes.size()) {
        const double end = notes[j].q + notes[j].len;
        int k = 0;
        for (double q = on; q < end - 1e-6; q += step, ++k)
          out.push_back({n.part, q, std::min(end, q + step * 0.9), k % 2 ? notes[j].key : n.key, n.vel, std::string()});
        notes[j].merged = true;
        continue;
      }
    }
    if (n.merged) continue;
    double sounding = len;
    if (!part.vocal) {
      const double f = n.staccatissimo ? 0.25 : n.stacc ? 0.5 : n.portato ? 0.75 : n.tenuto || n.slurred ? 1.0 : 0.92;
      sounding = len * f;
      sounding = std::max(sounding, std::min(len, qAfter(on, 0.06) - on));
    } else if (n.stacc || n.staccatissimo) {
      sounding = len * 0.6;
    }
    if (n.breath) sounding = std::min(sounding, len - std::min(0.25 * len, qAfter(on, 0.15) - on));  // (a breath mark's lift: 150 ms, a quarter of the note at most)
    if (n.orn) {  // (ornaments in about 70 ms notes, at most a third of the note before the principal is held)
      const double s = std::min(qAfter(on, 0.07) - on, len / 3);
      std::vector<int> seq;
      if (n.orn == 'M') seq = {n.key, n.upper};
      else if (n.orn == 'm') seq = {n.key, n.lower};
      else if (n.orn == 'u') seq = {n.upper, n.key, n.lower};
      else if (n.orn == 'U') seq = {n.lower, n.key, n.upper};
      if (n.orn == 't') {
        const double tr = std::min(qAfter(on, 0.075) - on, len / 4);
        int k = 0;
        double q = on;
        for (; q + 2 * tr < on + sounding - 1e-6; q += tr, ++k)
          out.push_back({n.part, q, q + tr, k % 2 ? n.upper : n.key, n.vel - (k % 2 ? 3 : 0), k == 0 ? n.lyric : std::string()});
        out.push_back({n.part, q, on + sounding, n.key, n.vel, std::string()});
        continue;
      }
      double q = on;
      for (size_t k = 0; k < seq.size(); ++k, q += s)
        out.push_back({n.part, q, q + s, seq[k], n.vel - (k ? 3 : 0), k == 0 ? n.lyric : std::string()});
      out.push_back({n.part, q, on + sounding, n.key, n.vel, std::string()});
      continue;
    }
    if (n.arp) {
      auto& a = arps[{n.part, on}];
      a.first = a.first || n.arpDown;
      a.second.push_back(out.size());
    }
    out.push_back({n.part, on, on + sounding, n.key, n.vel, n.lyric});
  }
  outFrom[notes.size()] = out.size();
  for (double c : caesuras)  // (what ends at a caesura ends before its pause)
    for (Out& o : out)
      if (o.off > c - kCaesuraW + 1e-9 && o.off <= c + 1e-6 && o.on < c - kCaesuraW - 1e-9) o.off = c - kCaesuraW;
  for (size_t i = 0; i < notes.size(); ++i)
    for (size_t k = outFrom[i]; k < outFrom[i + 1] && k < out.size(); ++k) out[k].line = notes[i].line, out[k].staff = notes[i].staff;
  // The words of a line that has none (a hymn's words stand once, under the soprano; the men's staff has none): each
  // of its notes sings the syllable of the note begun with it in the nearest line that has words (its own part's
  // first), a note between two of them sings on (a melisma), and a syllable the line has no note for is left out
  // (its word then ends at the syllable before). PJ_MXL_LEND_WORDS=0: not.
  int lent = 0;
  if (!std::getenv("PJ_MXL_LEND_WORDS") || std::atoi(std::getenv("PJ_MXL_LEND_WORDS")) != 0) {
    std::map<std::pair<int, int>, std::vector<size_t>> lineOut;
    for (size_t k = 0; k < out.size(); ++k)
      if (parts[size_t(out[k].part)].vocal && !parts[size_t(out[k].part)].skip) lineOut[{out[k].part, out[k].line}].push_back(k);
    auto worded = [&](const std::vector<size_t>& idx) {
      size_t w = 0;
      for (size_t k : idx) w += !out[k].lyric.empty();
      return w;
    };
    // (who gives: a line with words on half the share of the notes the most worded line has, or more; who takes: a
    // line with less, its own words kept where it has them. Before, a line with words on a fifth of its notes gave
    // and took none: in Abide with me the tenor, with the editor's note and a later verse under the men's staff on
    // a fifth of its notes, sang no hymn words, and the two bass lines took its few as theirs, all three "~ ~ ~"
    // and turned down as wordless backing. And of the givers the one sharing the most of the line's onsets (the
    // homophony of a hymn: its words are every voice's), then the nearest. PJ_MXL_LEND_SHARE=0: as before.)
    static const bool kShare = knob("PJ_MXL_LEND_SHARE", 1) > 0;
    double most = 0;
    for (auto& [id, idx] : lineOut) most = std::max(most, double(worded(idx)) / double(std::max<size_t>(1, idx.size())));
    auto gives = [&](const std::vector<size_t>& idx) {
      const double share = double(worded(idx)) / double(std::max<size_t>(1, idx.size()));
      return worded(idx) >= 4 && (kShare ? share >= 0.5 * most && share >= 0.2 : share >= 0.2);
    };
    std::vector<std::pair<int, int>> givers;
    for (auto& [id, idx] : lineOut)
      if (gives(idx)) givers.push_back(id);
    auto together = [&](const std::vector<size_t>& mine, const std::vector<size_t>& theirs) {  // (the share of mine begun with one of theirs)
      std::set<long> at;
      for (size_t k : theirs) at.insert(std::lround(out[k].on * 48));
      size_t n = 0;
      for (size_t k : mine) n += at.count(std::lround(out[k].on * 48)) > 0;
      return double(n) / double(std::max<size_t>(1, mine.size()));
    };
    for (auto& [id, idx] : lineOut) {
      if (givers.empty() || (kShare ? gives(idx) : worded(idx) >= 0.2 * idx.size())) continue;  // (a few of its own: a note shared with the voice above)
      std::pair<int, int> from = givers[0];
      auto far = [&](const std::pair<int, int>& g) { return 10 * std::abs(g.first - id.first) + std::abs(g.second - id.second); };
      double best = kShare ? together(idx, lineOut[from]) : 0;
      for (const auto& g : givers) {
        const double t = kShare ? together(idx, lineOut[g]) : 0;
        if (t > best + 0.05 || (std::abs(t - best) <= 0.05 && far(g) < far(from))) from = g, best = std::max(best, t);
      }
      std::vector<size_t> give;
      for (size_t k : lineOut[from])
        if (!out[k].lyric.empty()) give.push_back(k);
      std::sort(give.begin(), give.end(), [&](size_t a, size_t b) { return out[a].on < out[b].on; });
      std::vector<size_t> mine = idx;
      std::sort(mine.begin(), mine.end(), [&](size_t a, size_t b) { return out[a].on < out[b].on; });
      // (a syllable the line had no note for waits, two quarters at most, for the line's next note that has none
      // of its own: a voice that comes to the word a little after the others)
      size_t g = 0;
      long lastTaken = -1;
      size_t lastMine = 0;
      std::vector<size_t> waiting;
      for (size_t k : mine) {
        while (g < give.size() && out[give[g]].on < out[k].on - 0.02) waiting.push_back(g++);
        while (!waiting.empty() && out[k].on - out[give[waiting.front()]].on > 2.0) waiting.erase(waiting.begin());
        size_t take;
        if (!out[k].lyric.empty()) {  // (its own word: the giver's place kept)
          if (g < give.size() && out[give[g]].on <= out[k].on + 0.02) lastTaken = long(g++), lastMine = k;
          waiting.clear();
          continue;
        }
        if (g < give.size() && out[give[g]].on <= out[k].on + 0.02) { take = g++; waiting.clear(); }
        else if (!waiting.empty()) { take = waiting.front(); waiting.erase(waiting.begin()); }
        else continue;
        // (syllables left out since the last one taken: that one's word goes on only if they all do)
        if (lastTaken >= 0 && long(take) > lastTaken + 1) {
          bool goesOn = true;
          for (size_t q = size_t(lastTaken) + 1; q < take; ++q) goesOn = goesOn && !out[give[q]].lyric.empty() && out[give[q]].lyric.back() == '-';
          std::string& t = out[lastMine].lyric;
          if (!goesOn && !t.empty() && t.back() == '-') t.pop_back();
        }
        // (marked lent, a byte 1 before it in the file: src/midifile.cc's reader takes it off and tells the singer, who
        // sings a line on another's words as backing: JazzSinger::together)
        out[k].lyric = out[give[take]].lyric;
        if (!out[k].lyric.empty() && out[k].lyric[0] != '\x01') out[k].lyric.insert(0, 1, '\x01');
        lastTaken = long(take), lastMine = k;
        ++lent;
      }
    }
  }
  for (auto& [where, roll] : arps) {  // (a rolled chord: 35 ms a note, from the bottom unless written down)
    const bool down = roll.first;
    std::vector<size_t>& idx = roll.second;
    if (idx.size() < 2) continue;
    std::sort(idx.begin(), idx.end(), [&](size_t a, size_t b) { return down ? out[a].key > out[b].key : out[a].key < out[b].key; });
    for (size_t k = 0; k < idx.size(); ++k) {
      Out& o = out[idx[k]];
      const double at = qAfter(o.on, 0.035 * double(k));
      o.on = std::min(at, o.off - 0.01);
    }
  }

  // The file: a conductor track (tempo, metre, key, names) and a track a part.
  const int div = 1920;
  auto tick = [&](double q) { return uint32_t(std::max(0L, std::lround(q * div))); };
  struct Ev { uint32_t t; int pri; std::vector<uint8_t> b; };
  // (a sung part's further lines: each its own track after the parts', and its own channel while there are any)
  std::vector<std::vector<int>> lineTrack(parts.size()), lineChannel(parts.size());
  int extraTracks = 0;
  {
    std::vector<char> used(16, 0);
    used[9] = 1;
    for (const Part& p : parts)
      if (!p.skip) used[size_t(std::clamp(p.channel, 0, 15))] = 1;
    for (size_t pi = 0; pi < parts.size(); ++pi) {
      lineTrack[pi].assign(size_t(partLines[pi]), int(pi) + 1);
      lineChannel[pi].assign(size_t(partLines[pi]), parts[pi].channel);
      for (int l = 1; l < partLines[pi]; ++l) {
        int ch = -1;
        for (int c = 0; c < 16 && ch < 0; ++c)
          if (!used[size_t(c)]) ch = c;
        if (ch < 0) { lineTrack[pi][size_t(l)] = lineTrack[pi][size_t(l - 1)]; lineChannel[pi][size_t(l)] = lineChannel[pi][size_t(l - 1)]; continue; }  // (no channel left: with the line above)
        used[size_t(ch)] = 1;
        lineTrack[pi][size_t(l)] = int(parts.size()) + 1 + extraTracks++;
        lineChannel[pi][size_t(l)] = ch;
      }
    }
  }
  // (who sings a line: the part's own word; else by the part (women, men: its name, its sound, its notes) and the
  // line's place in it, the higher women a soprano when her notes' middle is C5 or over and else a mezzo, the lower
  // a contralto; the men a tenor over a baritone or, with its middle under A2, a bass)
  auto lineVoice = [&](size_t pi, int l) -> std::string {
    if (partLines[pi] >= 2 && !parts[pi].voiceTypes.empty()) {  // (its named voices, high to low: the first line the first, the last the last)
      const std::vector<std::string>& v = parts[pi].voiceTypes;
      return l == 0 ? v.front() : l + 1 >= partLines[pi] ? v.back() : v[std::min(v.size() - 1, size_t(l))];
    }
    if (partLines[pi] < 2 || !parts[pi].voiceType.empty()) return parts[pi].voiceType;  // (a named part's divisi: all its voice)
    double sum = 0, all = 0, mine = 0, mineN = 0;
    for (const Out& o : out)
      if (o.part == int(pi)) { sum += o.key, ++all; if (o.line == l) mine += o.key, ++mineN; }
    if (mineN == 0) return parts[pi].voiceType;
    const std::string n = " " + lower(parts[pi].name + " " + parts[pi].sound) + " ";
    const bool women = n.find("women") != std::string::npos || n.find("female") != std::string::npos || n.find("sopran") != std::string::npos || n.find(" alt") != std::string::npos ||
                       n.find("frauen") != std::string::npos || n.find("femmes") != std::string::npos;
    const bool men = !women && (n.find(" men") != std::string::npos || n.find(".male") != std::string::npos || n.find("tenor") != std::string::npos || n.find("bass") != std::string::npos ||
                                n.find("m\xc3\xa4nner") != std::string::npos || n.find("hommes") != std::string::npos);
    const bool high = women || (!men && sum / all >= 60);
    const double m = mine / mineN - (parts[pi].octaveDown ? 12 : 0);
    if (high && !parts[pi].octaveDown) return l == 0 ? (m >= 72 ? "soprano" : "mezzo") : l + 1 == partLines[pi] ? "contralto" : "mezzo";
    return l == 0 ? "tenor" : l + 1 < partLines[pi] ? "baritone" : m < 45 ? "bass" : "baritone";
  };
  std::vector<std::vector<Ev>> trk(parts.size() + 1 + size_t(extraTracks));
  auto meta = [](int type, const std::string& s) {
    std::vector<uint8_t> b{0xff, uint8_t(type)};
    uint32_t n = uint32_t(s.size());
    std::vector<uint8_t> v;
    do { v.insert(v.begin(), uint8_t(n & 0x7f)); n >>= 7; } while (n);
    for (size_t i = 0; i + 1 < v.size(); ++i) v[i] |= 0x80;
    b.insert(b.end(), v.begin(), v.end());
    b.insert(b.end(), s.begin(), s.end());
    return b;
  };
  {
    std::string title = score->kid("movement-title") ? score->kidText("movement-title") : "";
    std::string work, composer;
    if (const XNode* w = score->kid("work")) work = w->kidText("work-title");
    if (const XNode* id = score->kid("identification"))
      for (const XNode& c : id->kids)
        if (c.tag == "creator" && c.get("type") && std::strcmp(c.get("type"), "composer") == 0) composer = c.text;
    std::string name = title.empty() ? work : work.empty() || work == title ? title : work + ": " + title;
    if (name.empty()) name = path.substr(path.find_last_of('/') + 1);
    trk[0].push_back({0, 0, meta(3, name)});
    if (!composer.empty()) trk[0].push_back({0, 0, meta(1, composer)});
    if (era) *era = composerEra(composer);
    setLatinComposer(composer);  // (the Italian or the German way of singing Latin, by the composer: src/lyrics.h)
    {  // (Spanish and Portuguese, src/lyrics_iberian.h: the language the score gives its words, xml:lang on a lyric's
       // text or in the defaults' lyric-language, and the title and names, for the variety: Spain, Portugal)
      std::string lyricLang, about = title + " " + work;
      if (const XNode* id = score->kid("identification"))
        for (const XNode& c : id->kids)
          if (c.tag == "creator" || c.tag == "rights") about += " " + c.text;
      const std::function<void(const XNode&)> find = [&](const XNode& x) {
        if (!lyricLang.empty()) return;
        if ((x.tag == "text" || x.tag == "lyric" || x.tag == "lyric-language") && x.get("xml:lang")) { lyricLang = x.get("xml:lang"); return; }
        if (x.tag == "note" && !x.kid("lyric")) return;
        for (const XNode& k : x.kids) find(k);
      };
      find(*score);
      setLyricScoreHint(lyricLang, about);
      setArabicScoreHint(about);  // (the dialect of Arabic words: a muwashshah, a qasida in the classical language; src/lyrics_arabic.h)
      setSoulScoreHint(about);  // (blues, gospel, soul by the title: src/sing_soul.h)
      setWestAfricanScoreHint(lyricLang);  // (Bambara, Yoruba, Wolof by xml:lang: src/lyrics_westafrican.h)
      setMandarinScoreHint(lyricLang, about);  // (Mandarin and the Chinese manner by the title and names: src/lyrics_zh.h)
      setFinnicScoreHint(lyricLang, about);  // (Finnish, Estonian and their manners: src/lyrics_finnic.h, src/sing_finnic.h)
    }
    int lastB = -1, lastT = -1, lastF = 99;
    bool lastMinor = false;
    for (size_t k = 0; k < order.size(); ++k) {
      const int mi = order[k].m;
      if (beats[size_t(mi)] != lastB || beatType[size_t(mi)] != lastT) {
        int dd = 0;
        for (int v = beatType[size_t(mi)]; v > 1; v >>= 1) ++dd;
        trk[0].push_back({tick(mStart[k]), 1, {0xff, 0x58, 4, uint8_t(beats[size_t(mi)]), uint8_t(dd), 24, 8}});
        lastB = beats[size_t(mi)]; lastT = beatType[size_t(mi)];
      }
      if (fifthsAt[size_t(mi)] != lastF || minorAt[size_t(mi)] != lastMinor) {
        trk[0].push_back({tick(mStart[k]), 1, {0xff, 0x59, 2, uint8_t(int8_t(std::clamp(fifthsAt[size_t(mi)], -7, 7))), uint8_t(minorAt[size_t(mi)] ? 1 : 0)}});
        lastF = fifthsAt[size_t(mi)]; lastMinor = minorAt[size_t(mi)];
      }
    }
    for (const TempoMark& t : tmap) {
      const uint32_t us = uint32_t(std::lround(60e6 / std::max(1.0, t.qpm)));
      trk[0].push_back({tick(t.q), 2, {0xff, 0x51, 3, uint8_t(us >> 16), uint8_t(us >> 8), uint8_t(us)}});
    }
  }
  for (size_t pi = 0; pi < parts.size(); ++pi) {
    if (parts[pi].skip) continue;
    const uint8_t ch = uint8_t(parts[pi].channel);
    trk[pi + 1].push_back({0, 0, meta(3, parts[pi].name.empty() ? parts[pi].id : parts[pi].name)});
    const std::string voice0 = parts[pi].vocal ? lineVoice(pi, 0) : std::string();
    if (parts[pi].vocal && (!voice0.empty() || parts[pi].octaveDown))  // (who sings it: src/midifile.cc reads it)
      trk[pi + 1].push_back({0, 0, meta(1, "pajupilli voice: " + (voice0.empty() ? std::string("any") : voice0) + (parts[pi].octaveDown ? "; octave down" : ""))});
    if (parts[pi].vocal && parts[pi].choirPart)
      trk[pi + 1].push_back({0, 0, meta(1, "pajupilli choir section")});
    if (!parts[pi].drums) trk[pi + 1].push_back({0, 1, {uint8_t(0xc0 | ch), uint8_t(parts[pi].program)}});
    trk[pi + 1].push_back({0, 1, {uint8_t(0xb0 | ch), 7, uint8_t(!lineHalf[pi].empty() && lineHalf[pi][0] ? 84 : 100)}});  // (84: 3 dB under)
    for (int l = 1; l < partLines[pi]; ++l) {  // (its further lines' tracks)
      const size_t t = size_t(lineTrack[pi][size_t(l)]);
      if (t == size_t(lineTrack[pi][size_t(l - 1)]) || !trk[t].empty()) continue;
      const uint8_t lc = uint8_t(lineChannel[pi][size_t(l)]);
      const std::string v = lineVoice(pi, l);
      trk[t].push_back({0, 0, meta(3, (parts[pi].name.empty() ? parts[pi].id : parts[pi].name) + " " + std::to_string(l + 1))});
      trk[t].push_back({0, 0, meta(1, "pajupilli voice: " + (v.empty() ? std::string("any") : v) + (parts[pi].octaveDown ? "; octave down" : ""))});
      trk[t].push_back({0, 1, {uint8_t(0xc0 | lc), uint8_t(parts[pi].program)}});
      trk[t].push_back({0, 1, {uint8_t(0xb0 | lc), 7, uint8_t(size_t(l) < lineHalf[pi].size() && lineHalf[pi][size_t(l)] ? 84 : 100)}});
    }
  }
  for (const Ctrl& c : ctrls)  // (a part's controllers on each of its lines' channels)
    for (int l = 0; l < partLines[size_t(c.part)]; ++l) {
      if (l > 0 && lineChannel[size_t(c.part)][size_t(l)] == lineChannel[size_t(c.part)][size_t(l - 1)]) continue;
      trk[size_t(lineTrack[size_t(c.part)][size_t(l)])].push_back({tick(c.q), 2, {uint8_t(0xb0 | lineChannel[size_t(c.part)][size_t(l)]), c.cc, c.val}});
    }
  int lyrics = 0, hairpinsIn = 0;
  for (const Out& o : out) {
    if (o.key < 0 || o.key > 127) continue;
    const size_t ol = size_t(std::clamp(o.line, 0, partLines[size_t(o.part)] - 1));
    const uint8_t ch = uint8_t(lineChannel[size_t(o.part)][ol]);
    const size_t ot = size_t(lineTrack[size_t(o.part)][ol]);
    const uint32_t a = tick(o.on), b = std::max(a + 1, tick(o.off));
    if (!o.lyric.empty()) { trk[ot].push_back({a, 3, meta(5, o.lyric)}); ++lyrics; }
    // (a hairpin through a sung note: the level its line reaches at the note's end, "pajupilli hairpin: VEL", for the
    // singer (src/midifile.cc); a velocity is the note's beginning only, and a crescendo over one held note came out
    // as the director's swell, up and down again. Where the line moves 3 steps or more. PJ_MXL_HAIRPIN_IN=0: not.)
    static const bool kHairpinIn = !std::getenv("PJ_MXL_HAIRPIN_IN") || std::atoi(std::getenv("PJ_MXL_HAIRPIN_IN")) != 0;
    if (kHairpinIn && parts[size_t(o.part)].vocal && o.off - o.on >= 0.5) {
      const double v0 = lineVel(o.part, o.on), v1 = lineVel(o.part, o.off - 0.01);
      if (std::fabs(v1 - v0) >= 3) {
        trk[ot].push_back({a, 3, meta(1, "pajupilli hairpin: " + std::to_string(std::clamp(int(std::lround(double(o.vel) + v1 - v0)), 1, 127)))});
        ++hairpinsIn;
      }
    }
    trk[ot].push_back({a, 4, {uint8_t(0x90 | ch), uint8_t(o.key), uint8_t(std::clamp(o.vel, 1, 127))}});
    gStaffOf[{int(ch), uint64_t(a), o.key}] = o.staff;
    trk[ot].push_back({b, 0, {uint8_t(0x80 | ch), uint8_t(o.key), 0}});
  }
  // (a note played again before its sounding one is over: the earlier one let go there)
  smf->clear();
  auto put = [&](uint32_t v, int n) { for (int i = n - 1; i >= 0; --i) smf->push_back(uint8_t(v >> (8 * i))); };
  int ntrk = 0;
  for (const auto& t : trk) ntrk += !t.empty();
  smf->insert(smf->end(), {'M', 'T', 'h', 'd'});
  put(6, 4); put(1, 2); put(uint32_t(ntrk), 2); put(uint32_t(div), 2);
  for (auto& t : trk) {
    if (t.empty()) continue;
    std::stable_sort(t.begin(), t.end(), [](const Ev& a, const Ev& b) { return a.t != b.t ? a.t < b.t : a.pri < b.pri; });
    std::vector<uint8_t> body;
    uint32_t last = 0;
    for (const Ev& e : t) {
      uint32_t d = e.t - last;
      last = e.t;
      std::vector<uint8_t> v;
      do { v.insert(v.begin(), uint8_t(d & 0x7f)); d >>= 7; } while (d);
      for (size_t i = 0; i + 1 < v.size(); ++i) v[i] |= 0x80;
      body.insert(body.end(), v.begin(), v.end());
      body.insert(body.end(), e.b.begin(), e.b.end());
    }
    body.insert(body.end(), {0, 0xff, 0x2f, 0});
    smf->insert(smf->end(), {'M', 'T', 'r', 'k'});
    put(uint32_t(body.size()), 4);
    smf->insert(smf->end(), body.begin(), body.end());
  }
  if (log) {
    char b[400];
    int passes = 0;
    for (const Played& p : order) passes = std::max(passes, p.pass);
    std::snprintf(b, sizeof b, "MusicXML: %d measures, %zu played (%d pass%s at most), %.0f s; ", M, order.size(), passes, passes == 1 ? "" : "es", secAt(mStart.back()));
    *log = b;
    for (const Part& p : parts) {
      if (p.skip) { *log += "[" + p.name + ": left out] "; continue; }
      std::snprintf(b, sizeof b, "%s (%s%s%s%s, ch %d) ", p.name.empty() ? p.id.c_str() : p.name.c_str(), p.vocal ? "sung" : p.drums ? "drums" : ("program " + std::to_string(p.program)).c_str(),
                    p.verse ? (", verse " + std::to_string(p.verse)).c_str() : "", p.voiceType.empty() ? "" : (" by a " + p.voiceType).c_str(),
                    p.octaveDown ? ", an octave under the written notes" : "", p.channel + 1);
      *log += b;
    }
    std::snprintf(b, sizeof b, "; %d syllables, %zu fermatas, %zu tempo changes", lyrics, fermatas.size(), tmap.size());
    *log += b + tempoFrom;
    for (size_t pi = 0; pi < parts.size(); ++pi)
      if (partLines[pi] > 1) {
        std::string who;
        for (int l = 0; l < partLines[pi]; ++l) who += std::string(l ? ", " : "") + lineVoice(pi, l) + " ch " + std::to_string(lineChannel[pi][size_t(l)] + 1);
        std::snprintf(b, sizeof b, "; %s in %d lines, a singer each (%s)", parts[pi].name.c_str(), partLines[pi], who.c_str());
        *log += b;
      }
    if (lent > 0) {
      std::snprintf(b, sizeof b, "; %d syllables lent to the lines without words", lent);
      *log += b;
    }
    if (hairpinsIn > 0) {
      std::snprintf(b, sizeof b, "; %d sung notes with a hairpin through them", hairpinsIn);
      *log += b;
    }
    if (pizzMarks + sordMarks + techMarks + mezzaMarks > 0) {
      std::snprintf(b, sizeof b, "; score marks: %d pizz/arco, %d sord., %d mezza voce, %d technical", pizzMarks, sordMarks, mezzaMarks, techMarks);
      *log += b;
    }
  }
  return true;
}

}  // namespace pajupilli
