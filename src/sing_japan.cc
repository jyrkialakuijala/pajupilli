// The Japanese manners of the lead singer: sing_japan.h.
#include "sing_japan.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "jazzsinger.h"
#include "knob.h"
#include "lyrics_ja.h"
#include "rng.h"
#include "singernumbers_data.h"
#include "streams.h"

namespace pajupilli {
namespace {

bool has(const std::string& hay, std::initializer_list<const char*> words, std::string* which) {
  for (const char* w : words)
    if (hay.find(w) != std::string::npos) {
      if (which) *which = w;
      return true;
    }
  return false;
}

std::string lowerAscii(std::string s) {
  for (char& c : s)
    if (c >= 'A' && c <= 'Z') c = char(c + 32);
  return s;
}

// The part's pitch classes by how long they sound, the strongest first.
std::vector<std::pair<double, int>> classWeights(const std::vector<SungNote>& notes) {
  std::vector<std::pair<double, int>> w(12);
  for (int k = 0; k < 12; ++k) w[size_t(k)] = {0.0, k};
  // (the notes that begin a syllable, when there are enough: an ornament's notes written in are not the scale's)
  int worded = 0;
  for (const SungNote& n : notes) worded += n.lyric.empty() ? 0 : 1;
  for (const SungNote& n : notes)
    if (worded < 8 || !n.lyric.empty()) w[size_t(((n.key % 12) + 12) % 12)].first += std::min(2.0, n.off - n.on);
  std::sort(w.begin(), w.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
  return w;
}

const char* nameOfScale(std::vector<int> pcs, int tonic) {
  if (pcs.size() != 5) return "";
  std::vector<int> iv;
  for (int p : pcs) iv.push_back(((p - tonic) % 12 + 12) % 12);
  std::sort(iv.begin(), iv.end());
  auto is = [&](std::initializer_list<int> s) { return std::equal(iv.begin(), iv.end(), s.begin()); };
  if (is({0, 1, 5, 7, 8})) return "the in scale (miyako-bushi)";
  if (is({0, 1, 5, 7, 10})) return "the in scale (its upper turn)";
  if (is({0, 2, 5, 7, 9})) return "the y\xc5\x8d scale (ritsu)";
  if (is({0, 2, 5, 7, 10})) return "the y\xc5\x8d scale";
  if (is({0, 3, 5, 7, 10})) return "the min'y\xc5\x8d scale";
  if (is({0, 2, 3, 7, 8})) return "the yonanuki minor";
  if (is({0, 2, 4, 7, 9})) return "the yonanuki major";
  if (is({0, 4, 5, 9, 11}) || is({0, 4, 5, 7, 11})) return "the Ry\xc5\xabky\xc5\xab scale";
  return "the piece's five notes";
}

double smooth(double u) {
  u = std::clamp(u, 0.0, 1.0);
  return 0.5 - 0.5 * std::cos(M_PI * u);
}

}  // namespace

bool japanOrnamentsOut(const std::vector<std::string>& texts) {
  static const bool kKeep = knob("PJ_JA_ORNAMENTS", 0) > 0;
  if (kKeep || texts.empty() || !japaneseWords(texts)) return false;
  std::fprintf(stderr, "  (the director's ornaments not written in: the piece is sung in Japanese, its ornaments are the singer's kobushi)\n");
  return true;
}

std::shared_ptr<JapanManner> japanMannerFor(bool japanese, const std::vector<SungNote>& notes, const std::vector<double>& others, const std::string& aboutIn, std::string* whyOut) {
  setJapaneseNasalG(false);
  const char* forced = std::getenv("PJ_JA_MANNER");
  const std::string f = forced ? forced : "";
  if (f == "off" || f == "0" || f == "none") {
    if (japanese) std::fprintf(stderr, "  (Japanese words sung plainly: PJ_JA_MANNER=off)\n");
    return nullptr;
  }
  if (!japanese && f.empty()) return nullptr;
  if (notes.empty()) return nullptr;
  // The piece's scale: its strongest pitch classes; five that hold nearly all of it: one of the pentatonic ones.
  const auto w = classWeights(notes);
  double all = 0, five = 0;
  for (size_t k = 0; k < 12; ++k) { all += w[k].first; if (k < 5) five += w[k].first; }
  const bool penta = all > 0 && five >= 0.93 * all && w[4].first > 0;
  std::vector<int> scale;
  for (size_t k = 0; k < 12; ++k)
    if (penta ? k < 5 : w[k].first >= 0.03 * all) scale.push_back(w[k].second);
  std::sort(scale.begin(), scale.end());
  const int tonic = ((notes.back().key % 12) + 12) % 12;
  // How slowly the part moves, and whether a band plays with it.
  std::vector<double> ioi;
  for (size_t i = 0; i + 1 < notes.size(); ++i)
    if (notes[i + 1].on - notes[i].on < 2) ioi.push_back(notes[i + 1].on - notes[i].on);
  std::sort(ioi.begin(), ioi.end());
  const double usual = ioi.empty() ? 0.5 : ioi[ioi.size() / 2];
  const bool band = others.size() * 2 >= notes.size();
  int kind = -1;
  std::string why, word;
  const std::string about = lowerAscii(aboutIn);
  if (f == "minyo" || f == "min'yo" || f == "folk") { kind = JapanManner::kMinyo; why = "PJ_JA_MANNER"; }
  else if (f == "enka") { kind = JapanManner::kEnka; why = "PJ_JA_MANNER"; }
  else if (has(about, {"\xe6\xbc\x94\xe6\xad\x8c", "enka"}, &word)) { kind = JapanManner::kEnka; why = "the score names it: \"" + word + "\""; }
  else if (has(about, {"\xe7\xaf\x80", "bushi", "\xe6\xb0\x91\xe8\xac\xa1", "min'y", "minyo", "\xe9\x9f\xb3\xe9\xa0\xad", "ondo", "\xe8\xbf\xbd\xe5\x88\x86", "oiwake", "\xe7\x94\x9a\xe5\x8f\xa5", "jinku"}, &word)) {
    kind = JapanManner::kMinyo;
    why = "the score names it: \"" + word + "\"";
  } else if (penta && !band) { kind = JapanManner::kMinyo; why = "five notes and no band"; }
  else if (penta && band && usual >= 0.4) { kind = JapanManner::kEnka; why = "five notes, a band, a slow song"; }
  else if (penta && band) { kind = JapanManner::kMinyo; why = "five notes, a quick song"; }
  if (kind < 0) {
    std::fprintf(stderr, "  (Japanese words sung plainly: no title of a min'y\xc5\x8d or an enka, and the part is not on five notes)\n");
    return nullptr;
  }
  auto m = std::make_shared<JapanManner>();
  m->kind_ = JapanManner::Kind(kind);
  m->scale_ = scale;
  m->scaleName_ = penta ? nameOfScale(scale, tonic) : "the piece's own notes";
  setJapaneseNasalG(true);
  static const char* const kNames[] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
  std::string sc;
  for (int p : scale) sc += std::string(sc.empty() ? "" : " ") + kNames[p];
  std::fprintf(stderr, "  (the singer's manner: %s (%s); its kobushi on %s: %s, ending on %s; g inside a word as ng)\n", kind == JapanManner::kMinyo ? "min'y\xc5\x8d" : "enka", why.c_str(),
               m->scaleName_.c_str(), sc.c_str(), kNames[tonic]);
  if (whyOut) *whyOut = why;
  return m;
}

void JapanManner::plan(const std::vector<SungNote>& notes, const std::vector<int>& phraseFirst, const std::vector<char>& lastOfSyl, uint32_t singer) {
  const int n = int(notes.size());
  plan_.assign(size_t(n), Note());
  if (n == 0) return;
  static const double kKob = knob("PJ_JA_KOBUSHI", 1), kKobMs = knob("PJ_JA_KOBUSHI_MS", 1), kKobDepth = knob("PJ_JA_KOBUSHI_DEPTH", 1);
  static const double kYuri = knob("PJ_JA_YURI", 1), kYuriC = knob("PJ_JA_YURI_C", mannerv::PJ_JA_YURI_C), kYuriHz = knob("PJ_JA_YURI_HZ", mannerv::PJ_JA_YURI_HZ);
  static const double kShakuri = knob("PJ_JA_SHAKURI", 1), kSob = knob("PJ_JA_SOB", 1), kSobC = knob("PJ_JA_SOB_C", mannerv::PJ_JA_SOB_C), kFall = knob("PJ_JA_FALL", 1);
  static const double kMinyoVib = knob("PJ_JA_MINYO_VIB", mannerv::PJ_JA_MINYO_VIB), kEnkaRest = knob("PJ_JA_ENKA_VIB_REST", mannerv::PJ_JA_ENKA_VIB_REST);
  static const double kEnkaVibC = knob("PJ_JA_ENKA_VIB_C", mannerv::PJ_JA_ENKA_VIB_C), kEnkaVibHz = knob("PJ_JA_ENKA_VIB_HZ", mannerv::PJ_JA_ENKA_VIB_HZ), kEnkaVibDelay = knob("PJ_JA_ENKA_VIB_DELAY", mannerv::PJ_JA_ENKA_VIB_DELAY);
  static const uint64_t kSeed = uint64_t(std::max(0.0, knob("PJ_JA_SEED", 0))) & 0xff;
  static const bool kLog = knob("PJ_JA_LOG", 0) > 0;
  std::vector<char> first(size_t(n), 0), last(size_t(n), 0);
  std::vector<int> phraseOf(size_t(n), 0);
  for (int f : phraseFirst)
    if (f >= 0 && f < n) { first[size_t(f)] = 1; if (f > 0) last[size_t(f - 1)] = 1; }
  first[0] = 1, last[size_t(n - 1)] = 1;
  for (int i = 1; i < n; ++i) phraseOf[size_t(i)] = phraseOf[size_t(i - 1)] + (first[size_t(i)] ? 1 : 0);
  auto inScale = [&](int key) { return std::find(scale_.begin(), scale_.end(), ((key % 12) + 12) % 12) != scale_.end(); };
  // The scale's note above or below a key (at most a fourth away; none in the scale: a whole tone).
  auto neighbour = [&](int key, int dir) {
    for (int d = 1; d <= 5; ++d)
      if (inScale(key + dir * d)) return key + dir * d;
    return key + 2 * dir;
  };
  auto len = [&](int i) { return notes[size_t(i)].off - notes[size_t(i)].on; };
  auto lastSyl = [&](int i) { return size_t(i) >= lastOfSyl.size() || lastOfSyl[size_t(i)]; };
  int topKey = 0;
  for (const SungNote& s : notes) topKey = std::max(topKey, s.key);
  const bool minyo = kind_ == kMinyo;
  // (the part's usual note: a held note is one clearly longer)
  std::vector<double> lens;
  for (int i = 0; i < n; ++i) lens.push_back(len(i));
  std::sort(lens.begin(), lens.end());
  const double usual = lens[lens.size() / 2];
  // A kobushi on note i: its notes by the scale, its lengths by the draw.
  auto kobushi = [&](int i, Rng& rng) {
    Note& p = plan_[size_t(i)];
    const int key = notes[size_t(i)].key, up = neighbour(key, 1), down = neighbour(key, -1);
    const bool descends = !last[size_t(i)] && i + 1 < n && notes[size_t(i + 1)].key < key;
    const bool passing = descends && notes[size_t(i + 1)].key < down;  // (the scale's note between this one and the next)
    const double L = len(i);
    // (how many notes: 2 to 5 in min'yō, 2 to 4 in enka; fewer on a shorter note)
    const double u = rng.unit();
    int steps = minyo ? (u < 0.2 ? 2 : u < 0.55 ? 4 : u < 0.8 ? 3 : 5) : (u < 0.45 ? 2 : u < 0.75 ? 3 : 4);
    const double each = (minyo ? 0.06 + 0.04 * rng.unit() : 0.08 + 0.04 * rng.unit()) * kKobMs;
    while (steps > 2 && steps * each > 0.5 * L) --steps;
    float U = float(100.0 * (up - key) * kKobDepth), D = float(100.0 * (down - key) * kKobDepth);
    // (the scale's gap above a major third or more and a step below: the turn made on the near side)
    if (up - key >= 4 && key - down <= 2 && !passing) std::swap(U, D);
    // (and no note of the turn further than a minor third when the other side is nearer: the far one gives way)
    if (std::fabs(D) > 300 * kKobDepth && std::fabs(U) <= 300 * kKobDepth && !passing) D = U;
    std::vector<float> fig;
    switch (steps) {
      case 2: fig = {U, 0}; break;
      case 3: fig = passing ? std::vector<float>{U, 0, D} : std::vector<float>{0, U, 0}; break;
      case 4: fig = rng.unit() < 0.6 ? std::vector<float>{U, 0, U, 0} : std::vector<float>{U, 0, D, 0}; break;
      default: fig = passing ? std::vector<float>{U, 0, U, 0, D} : std::vector<float>{U, 0, D, 0, U}; break;
    }
    if (steps == 3 && !passing) fig = {U, 0, U};  // (two flicks up, the second let go into the note's end)
    if (steps == 5 && !passing) fig = {U, 0, U, 0, D};
    if (!passing && fig.back() != 0) fig.push_back(0);
    p.kob = fig;
    for (size_t k = 0; k < fig.size(); ++k) {
      // (the flick's own notes shorter than the returns to the note; none of them alike)
      const double x = (fig[k] == 0 ? 1.15 : 0.85) * (0.9 + 0.2 * rng.unit());
      p.kobLen.push_back(float(each * x));
    }
    // (before a descent the turn runs into the next note; elsewhere the note is held a little after it)
    p.kobTail = float(descends ? (passing ? 0.0 : 0.04) : std::clamp(0.22 * L, 0.1, 0.35));
    p.vibScale = 0;
    if (kLog) {
      std::string s;
      for (size_t k = 0; k < fig.size(); ++k) { char b[40]; std::snprintf(b, sizeof b, " %+.0f c %.0f ms", fig[k], 1000 * p.kobLen[k]); s += b; }
      std::fprintf(stderr, "japan: kobushi on note %d at %.2f s (key %d, %.2f s%s):%s, then %.0f ms of the note\n", i, notes[size_t(i)].on, key, L, descends ? ", before a descent" : "", s.c_str(), 1000 * p.kobTail);
    }
  };
  double lastKob = -10;
  int lastKobNote = -5;
  for (int a = 0; a < n;) {
    int b = a;
    while (b + 1 < n && !last[size_t(b)]) ++b;
    // (the phrase a .. b)
    if (!minyo && kKob > 0) {
      // Enka: the phrase's long notes before a descent, the longest first; one, in a long phrase perhaps two.
      std::vector<std::pair<double, int>> cand;
      for (int i = a; i < b; ++i)
        if (lastSyl(i) && len(i) >= 0.45 && notes[size_t(i + 1)].key < notes[size_t(i)].key) cand.push_back({-(len(i) + 0.02 * (notes[size_t(i)].key - 60)), i});
      std::sort(cand.begin(), cand.end());
      Rng rng(streamSeed(Stream::kSingerKobushi, uint64_t(a) & 0xffff, singer & 0xffff, kSeed));
      const int most = b - a + 1 >= 8 && rng.unit() < 0.5 * kKob ? 2 : 1;
      int made = 0;
      for (const auto& c : cand) {
        if (made >= most) break;
        if (made == 0 && rng.unit() >= 0.9 * kKob) break;
        if (made == 1 && std::abs(c.second - lastKobNote) < 2) continue;
        kobushi(c.second, rng);
        lastKobNote = c.second;
        ++made;
      }
    }
    for (int i = a; i <= b; ++i) {
      Note& p = plan_[size_t(i)];
      const SungNote& s = notes[size_t(i)];
      const double L = len(i);
      // (each note its own draws; 0x100 on the draw's number: the phrase's draws above are another stream)
      Rng rng(streamSeed(Stream::kSingerKobushi, uint64_t(i) & 0xffff, singer & 0xffff, 0x100 | kSeed));
      const double uKob = rng.unit(), uYuri = rng.unit(), uEnd = rng.unit(), uIn = rng.unit(), uAmt = rng.unit(), uSob = rng.unit();
      const bool descends = i < b && notes[size_t(i + 1)].key < s.key;
      if (minyo) {
        p.vibScale = float(kMinyoVib);
        // Kobushi: at a syllable's end, on a held note; most of those before a descent.
        if (kKob > 0 && lastSyl(i) && L >= 0.42 && i - lastKobNote >= 2 && s.on - lastKob >= 1.5) {
          // (a held note: clearly longer than the part's usual one; a note of the usual length only now and then)
          const bool held = L >= 1.4 * usual;
          const double chance = (held ? (descends ? 0.75 : i == b ? 0.5 : 0.35) : descends && L >= 0.6 ? 0.15 : 0.0) * kKob;
          if (uKob < chance) {
            kobushi(i, rng);
            lastKob = s.on, lastKobNote = i;
          }
        }
        // Yuri: a long note's wavering, before its kobushi if it has one.
        const double room = L - (p.kob.empty() ? 0.0 : 0.6);
        if (kYuri > 0 && room >= 1.0 && uYuri < 0.7 * kYuri) {
          p.yuriHz = float(kYuriHz * (0.9 + 0.2 * uAmt));
          p.yuriWaves = std::clamp(int((room - 0.45) * p.yuriHz), 2, 4);
          p.yuriC = float(kYuriC);
          p.yuriFrom = float(std::max(0.3, (p.kob.empty() ? 0.55 : 0.3) * room - 0.5 * p.yuriWaves / p.yuriHz));
          p.vibScale = 0;
          if (kLog) std::fprintf(stderr, "japan: yuri on note %d at %.2f s (%.2f s): %d waves at %.1f Hz, %.0f c either way, from %.2f s\n", i, s.on, L, p.yuriWaves, p.yuriHz, p.yuriC, p.yuriFrom);
        }
        // The release: a phrase's last note flicked upward as it is cut off, or let fall.
        if (i == b && kFall > 0 && L >= 0.3 && p.kob.empty()) {
          if (uEnd < 0.6 * kFall) { p.endC = float(120 + 80 * uAmt); p.endS = 0.08f; }
          else if (uEnd < 0.75 * kFall) { p.endC = float(-(100 + 80 * uAmt)); p.endS = 0.12f; }
          if (kLog && p.endC != 0) std::fprintf(stderr, "japan: release on note %d at %.2f s: %+.0f c over the last %.0f ms\n", i, s.on, p.endC, 1000 * p.endS);
        }
      } else {
        if (p.kob.empty()) p.vibScale = float(kEnkaRest);
        // The phrase's last note: straight, then the wide vibrato.
        if (i == b && L >= 0.8 && kEnkaVibC > 0) {
          p.vibC = float(kEnkaVibC * (L >= 1.4 ? 1.0 : 0.75));
          p.vibHz = float(kEnkaVibHz * (0.97 + 0.06 * uAmt));
          p.vibDelay = float(std::clamp(kEnkaVibDelay * L, 0.3, 1.2));
          if (kLog) std::fprintf(stderr, "japan: phrase-end vibrato on note %d at %.2f s (%.2f s): %.0f c either way at %.2f Hz from %.2f s\n", i, s.on, L, p.vibC, p.vibHz, p.vibDelay);
        }
        // The fall: the phrase's last note let go downward.
        if (i == b && kFall > 0 && L >= 0.4 && uEnd < 0.5 * kFall) {
          p.endC = float(-(90 + 70 * uAmt));
          p.endS = 0.13f;
          if (kLog) std::fprintf(stderr, "japan: fall on note %d at %.2f s: %+.0f c over the last %.0f ms\n", i, s.on, p.endC, 1000 * p.endS);
        }
        // The sob: the beginning of a phrase that holds the song's high notes.
        bool sob = false;
        if (i == a && kSob > 0 && L >= 0.25) {
          int peak = 0;
          for (int q = a; q <= b; ++q) peak = std::max(peak, notes[size_t(q)].key);
          if (peak >= topKey - 2 && uSob < 0.8 * kSob) {
            sob = true;
            p.sobC = float(kSobC);
            p.sobS = 0.11f;
            if (kLog) std::fprintf(stderr, "japan: sob at note %d at %.2f s: %.0f c down and back in %.0f ms\n", i, s.on, p.sobC, 1000 * p.sobS);
          }
        }
        // Shakuri: a note reached by a leap up, bent into from the scale's note below.
        if (!sob && kShakuri > 0 && i > a && s.key - notes[size_t(i - 1)].key >= 3 && L >= 0.3 && uIn < 0.65 * kShakuri) {
          p.shakuriC = float(std::min(200.0, 100.0 * (s.key - neighbour(s.key, -1))));
          p.shakuriS = float(0.12 + 0.06 * uAmt);
          if (kLog) std::fprintf(stderr, "japan: shakuri into note %d at %.2f s: from %.0f c under, %.0f ms\n", i, s.on, p.shakuriC, 1000 * p.shakuriS);
        }
      }
    }
    a = b + 1;
  }
}

// The pitch a note's gestures want at tin, cents from the note.
double JapanManner::asked(const Note& p, double tin, double len) const {
  double c = 0;
  if (p.shakuriC > 0 && tin < p.shakuriS) c -= p.shakuriC * (1 - smooth(tin / p.shakuriS));
  if (p.sobC > 0 && tin >= 0 && tin < p.sobS) {
    const double u = tin / p.sobS;
    c -= p.sobC * (u < 0.35 ? std::sin(0.5 * M_PI * u / 0.35) : std::cos(0.5 * M_PI * (u - 0.35) / 0.65));
  }
  if (!p.kob.empty()) {
    double total = 0;
    for (float l : p.kobLen) total += l;
    // (a note sung shorter than written: the turn keeps its place at the end, and is pressed together if it must)
    const double room = std::max(0.05, len - p.kobTail - 0.12);
    const double x = total > room ? room / total : 1.0;
    double t = len - p.kobTail - total * x;
    double before = 0;
    static const double kGlide = knob("PJ_JA_KOBUSHI_GLIDE_MS", mannerv::PJ_JA_KOBUSHI_GLIDE_MS) * 1e-3;
    if (tin >= t) {
      double now = 0;
      bool in = false;
      for (size_t k = 0; k < p.kob.size(); ++k) {
        const double l = p.kobLen[k] * x;
        if (tin < t + l) {
          // (a wider step takes longer: a third of the glide more for each semitone over the first)
          const double g = kGlide * (1 + std::max(0.0, std::fabs(p.kob[k] - before) / 100 - 1) / 3);
          now = before + (p.kob[k] - before) * smooth((tin - t) / std::min(g, 0.5 * l));
          in = true;
          break;
        }
        before = p.kob[k];
        t += l;
      }
      if (!in) now = before * (1 - smooth((tin - t) / kGlide));
      c += now;
    }
  }
  if (p.yuriWaves > 0 && tin >= p.yuriFrom) {
    // (counted waves, each a little faster than the last, growing from a third of the depth to all of it)
    const double T = p.yuriWaves / p.yuriHz, u = (tin - p.yuriFrom) / T;
    if (u < 1) {
      const double phase = p.yuriWaves * (u + 0.08 * u * u) / 1.08;
      const double env = (0.35 + 0.65 * smooth(u / 0.6)) * smooth((1 - u) / 0.12);
      c += p.yuriC * env * std::sin(2 * M_PI * phase);
    }
  }
  if (p.endC != 0 && tin > len - p.endS) {
    const double u = std::clamp((tin - (len - p.endS)) / p.endS, 0.0, 1.0);
    c += p.endC * u * u;
  }
  return c;
}

float JapanManner::cents(int i, double tin, double len) const {
  if (i < 0 || size_t(i) >= plan_.size()) return 0;
  const Note& p = plan_[size_t(i)];
  // (the voice comes to an asked pitch with a lag: what is asked runs ahead of what is wanted by the lag's
  // length times how fast the wanted pitch moves)
  static const double kLead = knob("PJ_JA_LEAD_MS", mannerv::PJ_JA_LEAD_MS) * 1e-3;
  const double now = asked(p, tin, len);
  if (kLead <= 0 || (p.kob.empty() && p.yuriWaves == 0)) return float(now);
  const double d = 0.004;
  return float(now + kLead * (asked(p, tin + d, len) - asked(p, tin - d, len)) / (2 * d));
}

float JapanManner::breath(int i, double tin, double len) const {
  if (i < 0 || size_t(i) >= plan_.size()) return 1;
  const Note& p = plan_[size_t(i)];
  static const double kKnotDb = knob("PJ_JA_KNOT_DB", mannerv::PJ_JA_KNOT_DB), kKnotMs = knob("PJ_JA_KNOT_MS", mannerv::PJ_JA_KNOT_MS);
  static const double kSobDb = knob("PJ_JA_SOB_DB", mannerv::PJ_JA_SOB_DB);
  auto db = [](double d) { return std::exp(std::log(10.0) * d / 20 / 1.5); };  // (the voice's amplitude goes about as pressure^1.5)
  double b = 1;
  if (p.sobC > 0 && tin < p.sobS + 0.08) {
    // (the breath caught as the pitch dips, pressed as it comes back)
    const double u = tin / p.sobS;
    b *= u < 0.4 ? db(-kSobDb * std::sin(M_PI * u / 0.4)) : db(0.6 * kSobDb * std::sin(M_PI * std::clamp((u - 0.4) / (0.6 + 0.08 / p.sobS), 0.0, 1.0)));
  }
  if (!p.kob.empty() && kKnotDb != 0) {
    double total = 0;
    for (float l : p.kobLen) total += l;
    const double room = std::max(0.05, len - p.kobTail - 0.12);
    const double x = total > room ? room / total : 1.0;
    double t = len - p.kobTail - total * x;
    for (size_t k = 0; k < p.kob.size(); ++k) {
      const double into = (tin - t) * 1000;
      if (into >= 0 && into < kKnotMs) b *= db(kKnotDb * std::sin(M_PI * into / kKnotMs));
      t += p.kobLen[k] * x;
    }
  }
  if (p.endC != 0 && tin > len - p.endS) {
    const double u = std::clamp((tin - (len - p.endS)) / p.endS, 0.0, 1.0);
    b *= 1 - (p.endC > 0 ? 0.5 : 0.6) * u;
  }
  return float(b);
}

void JapanManner::vibrato(int i, double tin, double len, float* scale, float* depth, double* hz) const {
  if (i < 0 || size_t(i) >= plan_.size()) return;
  const Note& p = plan_[size_t(i)];
  *scale *= p.vibScale;
  if (p.vibC >= 0) {
    // (straight, then blooming over 0.35 s; eased out over the last 80 ms, or under the fall)
    const double out = std::clamp((len - (p.endC != 0 ? p.endS : 0.0) - tin) / 0.08, 0.0, 1.0);
    *depth = float(p.vibC * smooth((tin - p.vibDelay) / 0.35) * out);
    *hz = p.vibHz;
  } else if (p.vibScale == 0) {
    *depth = 0;
  }
}

}  // namespace pajupilli
