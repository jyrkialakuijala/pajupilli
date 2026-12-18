// The Southern and East African choir's manner: see sing_african.h.
#include "sing_african.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "heard.h"
#include "jazzsinger.h"
#include "knob.h"
#include "lyrics.h"
#include "lyrics_bantu.h"
#include "rng.h"
#include "singernumbers_data.h"
#include "streams.h"

namespace pajupilli {
namespace {

struct Plan {
  int kind = SingManner::kNone;
  std::map<int, SingManner> of;  // by the line's id
  float level = 0;               // + on every directed note's level (0 .. 1 over 14 dB)
  float swell = 0;               // a long chord's swell (the same scale; 0: none)
};

Plan& plan() {
  static Plan p;
  return p;
}

const SingManner::At* nearest(const std::vector<SingManner::At>& v, double t) {
  auto it = std::lower_bound(v.begin(), v.end(), t, [](const SingManner::At& a, double x) { return a.t < x; });
  const SingManner::At* best = nullptr;
  if (it != v.end()) best = &*it;
  if (it != v.begin() && (!best || std::fabs((it - 1)->t - t) < std::fabs(best->t - t))) best = &*(it - 1);
  return best && std::fabs(best->t - t) <= 0.06 ? best : nullptr;
}

double meanKey(const ChoirLine& l) {
  double s = 0;
  for (const ChoirNote& n : l.notes) s += n.key;
  return l.notes.empty() ? 60.0 : s / double(l.notes.size()) - (l.octaveDown ? 12 : 0);
}

// Whether a line sounds at t.
bool sounds(const ChoirLine& l, double t) {
  auto it = std::upper_bound(l.notes.begin(), l.notes.end(), t, [](double x, const ChoirNote& n) { return x < n.on; });
  return it != l.notes.begin() && (it - 1)->off > t;
}

}  // namespace

double SingManner::aheadAt(double t) const {
  const At* a = nearest(ahead, t);
  return a ? 1e-3 * a->ms : 0.0;
}

float SingManner::cents(double t, double into, double len) const {
  double c = 0;
  if (const At* a = nearest(slide, t); a && 1e3 * len > 1.5 * a->ms && 1e3 * into < a->ms) {
    const double u = 1e3 * into / a->ms;
    c -= 100.0 * a->st * 0.5 * (1 + std::cos(3.141592653589793 * u));
  }
  if (const At* a = nearest(fall, t); a && 1e3 * len > 2 * a->ms && 1e3 * (len - into) < a->ms) {
    const double u = 1 - 1e3 * (len - into) / a->ms;
    c -= 100.0 * a->st * u * u;
  }
  return float(c);
}

void africanChoirPlan(std::vector<ChoirLine> lines) {
  Plan& pl = plan();
  pl = Plan();
  const char* env = std::getenv("PJ_CHOIR_MANNER");
  const std::string asked = env ? env : "";
  if (asked == "0" || asked == "off" || asked == "none") return;
  // (the sung lines: those with words)
  std::vector<ChoirLine> sung;
  for (ChoirLine& l : lines) {
    std::sort(l.notes.begin(), l.notes.end(), [](const ChoirNote& a, const ChoirNote& b) { return a.on < b.on; });
    if (std::any_of(l.notes.begin(), l.notes.end(), [](const ChoirNote& n) { return lyricHasLetters(n.lyric); })) sung.push_back(l);
  }
  if (!asked.empty() && asked != "auto" && asked != "isicathamiya" && asked != "mbube" && asked != "makwaya")
    std::fprintf(stderr, "PJ_CHOIR_MANNER=%s not understood (0, off, none, auto, isicathamiya, mbube, makwaya): chosen by the rules\n", asked.c_str());
  const int forced = asked == "isicathamiya" ? SingManner::kIsicathamiya : asked == "mbube" ? SingManner::kMbube : asked == "makwaya" ? SingManner::kMakwaya : SingManner::kNone;
  if (sung.size() < (forced ? 2u : 3u)) return;
  // The words' language: what most lines' words are guessed to be, as each singer guesses its own (PJ_SINGER_LANG
  // as the singers take it).
  LyricLang lang = LyricLang::kEnglish;
  {
    std::map<int, int> votes;
    int most = 0;
    for (const ChoirLine& l : sung) {
      std::vector<std::string> texts;
      for (const ChoirNote& n : l.notes)
        if (lyricHasLetters(n.lyric)) texts.push_back(n.lyric);
      const LyricLang g = guessLyricLanguage(texts);
      if (++votes[int(g)] > most) most = votes[int(g)], lang = g;
    }
  }
  if (const char* e = std::getenv("PJ_SINGER_LANG")) {
    if (!lyricBantuByCode(e, &lang) && lyricBantu(lang)) lang = LyricLang::kEnglish;  // (another language asked for)
  }
  if (!forced && !lyricBantu(lang)) return;
  // The lines from the top; men's lines only: the second one's middle at D4 or under and the lowest at D3 or under (the
  // top one may be a high lead; a mixed choir's alto lies higher).
  std::sort(sung.begin(), sung.end(), [](const ChoirLine& a, const ChoirLine& b) { return meanKey(a) > meanKey(b); });
  const bool men = meanKey(sung[1]) <= 62 && meanKey(sung.back()) <= 50;
  double vel = 0, nNotes = 0;
  for (const ChoirLine& l : sung)
    for (const ChoirNote& n : l.notes) vel += n.vel, ++nNotes;
  vel /= std::max(1.0, nNotes);
  // (loud: the middle velocity PJ_CHOIR_MANNER_LOUD, 90, or over: a written forte comes to 95, a mezzo forte to 80)
  const double kLoud = knob("PJ_CHOIR_MANNER_LOUD", mannerv::PJ_CHOIR_MANNER_LOUD);
  const int kind = forced ? forced : !men ? SingManner::kMakwaya : vel >= kLoud ? SingManner::kMbube : SingManner::kIsicathamiya;
  pl.kind = kind;
  const bool isi = kind == SingManner::kIsicathamiya, mbube = kind == SingManner::kMbube;
  // The leader: the line that sings alone the most, a fifth of its notes at least and three of them, twice as much
  // as any other line.
  std::vector<int> alone(sung.size(), 0);
  for (size_t a = 0; a < sung.size(); ++a)
    for (const ChoirNote& n : sung[a].notes) {
      bool other = false;
      for (size_t b = 0; b < sung.size() && !other; ++b)
        other = b != a && (sounds(sung[b], n.on + 0.03) || sounds(sung[b], n.on + 0.5 * (n.off - n.on)));
      alone[a] += !other;
    }
  int lead = -1;
  for (size_t a = 0; a < sung.size(); ++a) {
    const double share = double(alone[a]) / double(sung[a].notes.size());
    if (alone[a] < 3 || share < 0.2) continue;
    bool most = true;
    for (size_t b = 0; b < sung.size(); ++b)
      if (b != a && 2.0 * alone[b] / double(sung[b].notes.size()) > share) most = false;
    if (most && (lead < 0 || alone[a] > alone[size_t(lead)])) lead = int(a);
  }
  // The amounts.
  const float kVib = float(knob("PJ_CHOIR_MANNER_VIB", isi ? mannerv::PJ_CHOIR_MANNER_VIB_ISICATHAMIYA : mbube ? mannerv::PJ_CHOIR_MANNER_VIB_MBUBE : mannerv::PJ_CHOIR_MANNER_VIB_MAKWAYA));
  const float kBassDb = float(knob("PJ_CHOIR_MANNER_BASS_DB", isi || mbube ? mannerv::PJ_CHOIR_MANNER_BASS_DB_MEN : mannerv::PJ_CHOIR_MANNER_BASS_DB_MAKWAYA));
  const float kLeadDb = float(knob("PJ_CHOIR_MANNER_LEAD_DB", mannerv::PJ_CHOIR_MANNER_LEAD_DB)), kAheadMs = float(knob("PJ_CHOIR_MANNER_AHEAD_MS", mannerv::PJ_CHOIR_MANNER_AHEAD_MS));
  const double kSlide = knob("PJ_CHOIR_MANNER_SLIDE", 1), kFall = knob("PJ_CHOIR_MANNER_FALL", 1);
  pl.level = float(knob("PJ_CHOIR_MANNER_LEVEL", isi ? mannerv::PJ_CHOIR_MANNER_LEVEL_ISICATHAMIYA : mbube ? mannerv::PJ_CHOIR_MANNER_LEVEL_MBUBE : mannerv::PJ_CHOIR_MANNER_LEVEL_MAKWAYA));
  pl.swell = isi ? float(knob("PJ_CHOIR_MANNER_SWELL", mannerv::PJ_CHOIR_MANNER_SWELL)) : 0.0f;
  // What the answering group does together: its entries after a rest all its sounding lines share (two lines or
  // more beginning within 30 ms), its phrase ends (two lines or more ending together before a rest of all).
  std::vector<size_t> group;
  for (size_t a = 0; a < sung.size(); ++a)
    if (int(a) != lead) group.push_back(a);
  auto groupSounds = [&](double t) {
    for (size_t a : group)
      if (sounds(sung[a], t)) return true;
    return false;
  };
  double lastOff = 0;
  for (size_t a : group) lastOff = std::max(lastOff, sung[a].notes.back().off);
  std::vector<SingManner::At> slides, falls;
  {
    std::vector<double> entries;
    for (size_t a : group)
      for (const ChoirNote& n : sung[a].notes)
        if (!groupSounds(n.on - 0.12) && !groupSounds(n.on - 0.25)) entries.push_back(n.on);
    std::sort(entries.begin(), entries.end());
    // (the share of entries slid into and how: isicathamiya most and deepest)
    const double slideShare = kSlide * (isi ? 0.7 : mbube ? 0.4 : 0.5), slideSt = (isi ? 2.5 : mbube ? 1.5 : 0.8) * std::min(1.5, kSlide), slideMs = isi ? 220 : mbube ? 150 : 100;
    const double fallShare = kFall * (isi ? 0.6 : mbube ? 0.35 : 0.0);
    int k = 0;
    for (size_t i = 0; i < entries.size();) {
      size_t j = i;
      while (j < entries.size() && entries[j] - entries[i] < 0.03) ++j;
      if (j - i >= 2 || group.size() == 1) {
        Rng rng(streamSeed(Stream::kChoirManner, 0, uint32_t(k)));
        const double u = rng.unit(), d = rng.unit();
        if (u < slideShare) slides.push_back({entries[i], float(slideSt * (0.8 + 0.4 * d)), float(slideMs * (0.85 + 0.3 * d))});
        ++k;
      }
      i = j;
    }
    // (the notes of one phrase end: they end together; one draw for the end, each line's note its own beginning)
    std::vector<std::pair<double, size_t>> byOff;
    k = 0;
    for (size_t a : group)
      for (const ChoirNote& n : sung[a].notes)
        if (!groupSounds(n.off + 0.1) && !groupSounds(n.off + 0.3) && n.off < lastOff - 0.05 && n.off - n.on >= 0.45) byOff.push_back({n.off, falls.size()}), falls.push_back({n.on, 0, float(n.off - n.on)});
    std::sort(byOff.begin(), byOff.end());
    for (size_t i = 0; i < byOff.size();) {
      size_t j = i;
      while (j < byOff.size() && byOff[j].first - byOff[i].first < 0.06) ++j;
      Rng rng(streamSeed(Stream::kChoirManner, 1, uint32_t(k++)));
      const double u = rng.unit(), d = rng.unit();
      const bool on = u < fallShare && j - i >= std::min<size_t>(2, group.size());
      for (size_t q = i; q < j; ++q) {
        SingManner::At& f = falls[byOff[q].second];
        const double len = f.ms;  // (the note's length, s)
        f.st = on ? float((isi ? 4.5 : 3.0) * (0.8 + 0.5 * d) * std::min(1.5, kFall)) : 0.0f;
        f.ms = float(1e3 * std::min(0.4 * len, 0.5));
      }
      i = j;
    }
    falls.erase(std::remove_if(falls.begin(), falls.end(), [](const SingManner::At& f) { return f.st <= 0; }), falls.end());
    std::sort(falls.begin(), falls.end(), [](const SingManner::At& a, const SingManner::At& b) { return a.t < b.t; });
    falls.erase(std::unique(falls.begin(), falls.end(), [](const SingManner::At& a, const SingManner::At& b) { return std::fabs(a.t - b.t) < 1e-4; }), falls.end());
  }
  int nAhead = 0, nOwn = 0;
  for (size_t a = 0; a < sung.size(); ++a) {
    SingManner m;
    m.kind = kind;
    if (lyricBantu(lang)) m.lang = int(lang);
    if (int(a) == lead) {
      m.leader = true;
      m.vib = std::min(1.0f, kVib + 0.4f);
      m.gainDb = kLeadDb;
      // (its entries after a rest of its own a little ahead; its own slides up into some of its longer notes)
      const ChoirLine& l = sung[a];
      for (size_t i = 0; i < l.notes.size(); ++i) {
        const ChoirNote& n = l.notes[i];
        const bool entry = i == 0 || n.on - l.notes[i - 1].off > 0.2;
        if (entry && kAheadMs > 0) m.ahead.push_back({n.on, 0, kAheadMs}), ++nAhead;
        Rng rng(streamSeed(Stream::kChoirManner, 2, uint32_t(l.id), uint32_t(i)));
        const double u = rng.unit(), d = rng.unit();
        const bool up = i > 0 && n.key - l.notes[i - 1].key >= 2;
        if (n.off - n.on >= 0.3 && u < kSlide * (entry ? 0.6 : up ? 0.45 : 0.15)) m.slide.push_back({n.on, float((1.5 + 1.0 * d) * std::min(1.5, kSlide)), float(130 + 70 * d)}), ++nOwn;
      }
    } else {
      m.vib = kVib;
      m.slide = slides;
      m.fall = falls;
      if (a + 1 == sung.size()) m.gainDb = kBassDb;
    }
    pl.of[sung[a].id] = m;
  }
  if (knob("PJ_CHOIR_MANNER_LOG", 0) > 0) {  // (the shared events, by the score's time)
    for (const SingManner::At& a : slides) std::fprintf(stderr, "choir manner: at %.2f s the group slides up %.2f semitones over %.0f ms\n", a.t, a.st, a.ms);
    for (const SingManner::At& a : falls) std::fprintf(stderr, "choir manner: the note begun at %.2f s falls %.2f semitones over its last %.0f ms\n", a.t, a.st, a.ms);
    if (lead >= 0)
      for (const SingManner::At& a : pl.of[sung[size_t(lead)].id].slide) std::fprintf(stderr, "choir manner: at %.2f s the leader slides up %.2f semitones over %.0f ms\n", a.t, a.st, a.ms);
  }
  const char* names[] = {"", "isicathamiya", "mbube", "makwaya"};
  char who[160] = "no leader: the lines together";
  if (lead >= 0)
    std::snprintf(who, sizeof who, "the leader channel %d (alone on %d of its %d notes; %d entries %.0f ms ahead, %d notes slid into), answered by %d lines",
                  sung[size_t(lead)].id / 128 + 1, alone[size_t(lead)], int(sung[size_t(lead)].notes.size()), nAhead, kAheadMs, nOwn, int(group.size()));
  say(stderr, "  (the choir's manner: %s, %s: %s words, %d sung lines, %s, middle velocity %.0f; %s; the bass channel %d %+.1f dB, vibrato x%.2f, the level %+.2f, "
              "%d entries slid into together, %d phrase ends fallen from together, the written times kept; PJ_CHOIR_MANNER=0: none)\n",
      names[kind], forced ? "as asked" : "by the rules", lyricLanguageName(lang), int(sung.size()), men ? "men's" : "mixed", vel, who,
      sung.back().id / 128 + 1, kBassDb, kVib, pl.level, int(slides.size()), int(falls.size()));
}

SingManner africanChoirManner(int id, std::vector<SungNote>* notes) {
  const Plan& pl = plan();
  const auto it = pl.of.find(id);
  // (for measuring, PJ_CHOIR_MANNER_ONLY=N: the singer of channel N alone is heard, the others sing silently, with
  // or without a manner; -only leaves the other lines out of the piece, and with them the manner)
  const int only = int(knob("PJ_CHOIR_MANNER_ONLY", 0));
  const float mute = only > 0 && only != id / 128 + 1 ? -200.0f : 0.0f;
  if (it == pl.of.end()) {
    SingManner none;
    none.gainDb = mute;
    return none;
  }
  if (mute != 0) {
    SingManner m = it->second;
    m.gainDb = mute;
    for (SungNote& n : *notes)
      if (n.cued) n.level = std::clamp(n.level + pl.level, 0.05f, 1.0f), n.levelEnd = std::clamp(n.levelEnd + pl.level, 0.05f, 1.0f);
    return m;
  }
  for (SungNote& n : *notes) {
    if (!n.cued) continue;
    n.level = std::clamp(n.level + pl.level, 0.05f, 1.0f);
    n.levelEnd = std::clamp(n.levelEnd + pl.level, 0.05f, 1.0f);
    // (isicathamiya's soft swells: a long note the director left plain)
    if (pl.swell > 0 && !it->second.leader && n.off - n.on >= 1.2 && std::fabs(n.swell) < 0.03f) n.swell = pl.swell, n.swellPeak = 0.5f;
  }
  return it->second;
}

}  // namespace pajupilli
