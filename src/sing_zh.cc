// The Chinese manner of singing Mandarin words: see sing_zh.h.
#include "sing_zh.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "jazzsinger.h"
#include "knob.h"
#include "lyrics_zh.h"
#include "rng.h"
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
    if (c >= 'A' && c <= 'Z') c = char(c + 0x20);
  return s;
}

// The manner, and why.
int chooseKind(bool classical, std::string* why) {
  if (const char* e = std::getenv("PJ_SINGER_ZH_MANNER")) {
    const std::string m = e;
    *why = "PJ_SINGER_ZH_MANNER=" + m;
    if (m == "0" || m == "none") return ZhManner::kNone;
    if (m == "art") return ZhManner::kArt;
    if (m == "minzu") return ZhManner::kMinzu;
    if (m == "folk") return ZhManner::kFolk;
    if (m == "north") return ZhManner::kNorth;
  }
  const std::string about = lowerAscii(mandarinScoreAbout());
  std::string w;
  // (the northern forms and lands: Shaanbei's xintianyou, Shanxi, the north-east, Hebei, Shandong, Inner Mongolia)
  if (has(about, {"陕北", "陝北", "信天游", "山西", "东北", "東北", "河北", "山东", "山東", "内蒙", "shaanbei", "xintianyou", "shanxi", "dongbei", "northern"}, &w)) {
    *why = "a northern folk song by the score's \"" + w + "\"";
    return ZhManner::kNorth;
  }
  if (has(about, {"艺术歌曲", "藝術歌曲", "art song", "黄自", "黃自", "赵元任", "趙元任", "青主", "萧友梅", "蕭友梅", "刘雪庵", "劉雪庵", "huang zi", "chao yuen", "zhao yuanren",
                  "qing zhu", "xiao youmei", "liu xue"}, &w)) {
    *why = "an art song by the score's \"" + w + "\"";
    return ZhManner::kArt;
  }
  if (has(about, {"民歌", "民谣", "民謠", "小调", "小調", "山歌", "folk", "traditional", "trad.", "min'ge", "minge"}, &w)) {
    *why = "a folk song by the score's \"" + w + "\"";
    return ZhManner::kFolk;
  }
  if (classical) {
    *why = "the classical style asked for";
    return ZhManner::kArt;
  }
  *why = "Mandarin words, nothing more known: the national style";
  return ZhManner::kMinzu;
}

double ease(double u) {  // 0 .. 1, a cosine's half
  u = std::clamp(u, 0.0, 1.0);
  return 0.5 - 0.5 * std::cos(M_PI * u);
}

}  // namespace

ZhManner mandarinManner(bool mandarin, const std::vector<SungNote>& notes, const std::vector<LyricSyl>& lyr, const std::vector<int>& syllOf,
                        const std::vector<char>& newSyl, unsigned singer, bool classical) {
  ZhManner m;
  if (!mandarin || notes.empty() || lyr.empty()) return m;
  std::string why;
  m.kind = chooseKind(classical, &why);
  static const char* const kNames[] = {"none", "the art song's", "the national style's (minzu)", "the folk song's", "the northern folk song's"};
  const int n = int(notes.size());
  m.gesture.assign(size_t(n), ZhGesture());
  if (m.kind == ZhManner::kNone) {
    if (singer == 0) std::fprintf(stderr, "  (Mandarin: no Chinese manner: %s)\n", why.c_str());
    return m;
  }
  const bool art = m.kind == ZhManner::kArt, minzu = m.kind == ZhManner::kMinzu, north = m.kind == ZhManner::kNorth;
  // How much of each, by the manner: the tones' depth, how often a slide, a grace note, a falling release.
  static const double kTone = knob("PJ_SINGER_ZH_TONE", 1), kOrn = knob("PJ_SINGER_ZH_ORNAMENTS", 1);
  static const double kFall = knob("PJ_SINGER_ZH_FALL", -1);  // (how often a phrase's last note falls; < 0: the manner's)
  const double toneX = kTone * (art ? 0.2 : minzu ? 0.7 : 1.0);
  const double slideP = kOrn * (art ? 0.12 : minzu ? 0.5 : 0.7), slideDownP = kOrn * (art ? 0.0 : minzu ? 0.2 : 0.3);
  const double graceP = kOrn * (art ? 0.0 : minzu ? 0.1 : 0.15);
  const double fallP = kFall >= 0 ? kFall : kOrn * (north ? 0.7 : art ? 0.0 : minzu ? 0.1 : 0.2);
  static const double kLarynx = knob("PJ_SINGER_ZH_LARYNX", 99);
  m.larynx = float(kLarynx < 90 ? kLarynx : art ? 0.0 : minzu ? -0.3 : -0.5);
  // The scale the part sings: the pitch classes it uses often (a twentieth of its notes at least).
  int pc[12] = {0};
  for (const SungNote& s : notes) ++pc[((s.key % 12) + 12) % 12];
  auto inScale = [&](int key) { return pc[((key % 12) + 12) % 12] * 20 >= n; };
  Rng rng(streamSeed(Stream::kSingerZhOrnament, singer));
  int tones = 0, slides = 0, graces = 0, falls = 0;
  for (int i = 0; i < n; ++i) {
    const SungNote& s = notes[size_t(i)];
    ZhGesture& g = m.gesture[size_t(i)];
    const double len = s.off - s.on;
    const bool after = i > 0 && s.on - notes[size_t(i - 1)].off < 0.08;  // (sung on from the note before)
    const bool last = i + 1 == n || s.phraseEnd || notes[size_t(i + 1)].on - s.off > 0.25;
    const bool begins = i == 0 || notes[size_t(i - 1)].phraseEnd || s.on - notes[size_t(i - 1)].off > 0.25;
    const int step = after ? s.key - notes[size_t(i - 1)].key : 0;
    const bool fresh = syllOf[size_t(i)] >= 0 && newSyl[size_t(i)];
    const int tone = syllOf[size_t(i)] >= 0 ? lyr[size_t(syllOf[size_t(i)])].tone : 0;
    const bool light = syllOf[size_t(i)] >= 0 && lyr[size_t(syllOf[size_t(i)])].light;  // (a neutral-tone syllable: no ornament of its own)
    // (every note draws the same four numbers, so one note's ornament does not move the others')
    const double u1 = rng.unit(), u2 = rng.unit(), u3 = rng.unit(), u4 = rng.unit();
    // The slide (滑音): into a note a third or a fourth above the one before, from that note; downward more rarely.
    if (len >= 0.22 && after && !begins && step >= 3 && step <= 5 && u1 < slideP) {
      g.fromCents = float(-100.0 * step * (0.75 + 0.2 * u4));
      g.fromMs = float(std::min(0.4 * len * 1000, 90.0 + 40.0 * u4 + 12.0 * step));
      g.what = 's';
      ++slides;
    } else if (len >= 0.22 && after && !begins && step <= -3 && step >= -5 && u1 < slideDownP) {
      g.fromCents = float(-100.0 * step * (0.6 + 0.2 * u4));
      g.fromMs = float(std::min(0.35 * len * 1000, 80.0 + 30.0 * u4));
      g.what = 's';
      ++slides;
    } else if (fresh && !light && len >= 0.35 && (begins || s.beat >= 0.5f) && u2 < graceP * (begins ? 1.5 : 1.0)) {
      // The grace note (倚音): the scale's next note above (a second or a minor third in the pentatonic), short.
      int up = 0;
      for (int d = 2; d <= 4 && !up; ++d)
        if (inScale(s.key + d)) up = d;
      if (up) {
        g.graceCents = float(100 * up);
        g.graceMs = float(55 + 25 * u4);
        g.what = 'g';
        ++graces;
      }
    }
    // The tone's inflection, where the syllable begins and no ornament already leads into the note.
    if (!g.what && fresh && toneX > 0 && len >= 0.14) {
      double c = 0, ms = 0;
      if (tone == 2) c = -60, ms = 90;        // rising: up into the note
      else if (tone == 3) c = -95, ms = 130;  // low: from further below, more slowly
      else if (tone == 4) c = 70, ms = 80;    // falling: onto the note from above
      // (the melody's own move already says it: coming from below into a rising tone, from above into a falling
      // one, the voice glides that way anyway: half the gesture)
      if (after && ((c < 0 && step > 0) || (c > 0 && step < 0))) c *= 0.5;
      // (against the melody's move the gesture is kept small, or the note is heard late: a tone that falls onto a
      // note the melody rises to)
      if (after && ((c < 0 && step < 0) || (c > 0 && step > 0))) c *= 0.7;
      if (c != 0) {
        g.fromCents = float(c * toneX);
        g.fromMs = float(std::min(0.35 * len * 1000, ms));
        g.what = 't';
        ++tones;
      }
    }
    // The thrown, falling release (甩腔) of a phrase's last note.
    if (last && len >= 0.45 && u3 < fallP) {
      g.fallCents = float((north ? 260 : 160) * (0.8 + 0.4 * u4));
      g.fallMs = float(std::min(0.3 * len * 1000, north ? 170.0 : 130.0));
      ++falls;
    }
  }
  if (singer == 0)
    std::fprintf(stderr,
                 "  (Mandarin: %s manner (%s): %d tone inflections at x%.2f, %d slides, %d grace notes, %d falling releases; the larynx %+.1f cm; "
                 "PJ_SINGER_ZH_MANNER=folk|north|minzu|art|0, PJ_SINGER_ZH_TONE, PJ_SINGER_ZH_ORNAMENTS)\n",
                 kNames[m.kind], why.c_str(), tones, toneX, slides, graces, falls, double(m.larynx));
  if (knob("PJ_SINGER_ZH_LOG", 0) > 0)
    for (int i = 0; i < n; ++i) {
      const ZhGesture& g = m.gesture[size_t(i)];
      if (!g.what && g.fallCents == 0) continue;
      std::fprintf(stderr, "zh gesture: note %d at %.2f s \"%s\" tone %d: %s%+.0f c over %.0f ms%s\n", i, notes[size_t(i)].on, notes[size_t(i)].lyric.c_str(),
                   syllOf[size_t(i)] >= 0 ? lyr[size_t(syllOf[size_t(i)])].tone : 0,
                   g.what == 's' ? "slide from " : g.what == 'g' ? "grace note at " : g.what == 't' ? "tone from " : "no onset ",
                   double(g.what == 'g' ? g.graceCents : g.fromCents), double(g.what == 'g' ? g.graceMs : g.fromMs), g.fallCents > 0 ? ", a falling release" : "");
    }
  return m;
}

float mandarinAim(const ZhManner& m, int index, double t, double len) {
  if (m.kind == ZhManner::kNone || index < 0 || size_t(index) >= m.gesture.size()) return 0;
  const ZhGesture& g = m.gesture[size_t(index)];
  double c = 0;
  if (g.fromMs > 0 && t < g.fromMs * 1e-3) c += g.fromCents * (1 - ease(t / (g.fromMs * 1e-3)));
  if (g.graceMs > 0) {
    const double glide = 0.035;
    if (t < g.graceMs * 1e-3) c += g.graceCents;
    else if (t < g.graceMs * 1e-3 + glide) c += g.graceCents * (1 - ease((t - g.graceMs * 1e-3) / glide));
  }
  if (g.fallMs > 0 && t > len - g.fallMs * 1e-3) {
    const double u = std::clamp((t - (len - g.fallMs * 1e-3)) / (g.fallMs * 1e-3), 0.0, 1.0);
    c -= g.fallCents * u * u;
  }
  return float(c);
}

void mandarinVibrato(const ZhManner& m, double len, double* depth, double* delay, double* hz) {
  static const bool kOn = knob("PJ_SINGER_ZH_VIB", 1) > 0;
  if (!kOn || m.kind == ZhManner::kNone || m.kind == ZhManner::kArt) return;
  if (m.kind == ZhManner::kMinzu) {
    // (narrow and quick, arriving late: nothing under 0.55 s, then after 0.3 s or two fifths of the note)
    if (len < 0.55) { *depth = 0; return; }
    *depth *= 0.6;
    *delay = std::max(*delay, std::max(0.3, 0.4 * len));
    *hz *= 1.1;
  } else {
    // (the folk singer's straight tone: a narrow vibrato only in a long note's second half)
    if (len < 0.9) { *depth = 0; return; }
    *depth *= 0.45;
    *delay = std::max(*delay, 0.5 * len);
    *hz *= 1.05;
  }
}

}  // namespace pajupilli
