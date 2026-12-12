// West African singing manners (the Mande jeli's, Yoruba song's) and their lexical tones: see sing_westafrican.h.
#include "sing_westafrican.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "jazzsinger.h"
#include "knob.h"
#include "lyrics.h"
#include "lyrics_westafrican.h"
#include "rng.h"
#include "singernumbers_data.h"

namespace pajupilli {
namespace {

constexpr double kLn10 = 2.302585092994046;

// A tone's height where it begins and where it ends (0 low, 1 mid, 2 high).
int toneBegin(WaTone t) { return t == WaTone::kHigh || t == WaTone::kFall ? 2 : t == WaTone::kLow || t == WaTone::kRise ? 0 : 1; }
int toneEnd(WaTone t) { return t == WaTone::kHigh || t == WaTone::kRise ? 2 : t == WaTone::kLow || t == WaTone::kFall ? 0 : 1; }

}  // namespace

std::shared_ptr<const WestAfricanManner> westAfricanManner(std::vector<SungNote>* notesIo, const std::vector<std::pair<int, int>>& phrases,
                                                           const std::vector<char>& newSyl, int lang, uint32_t singer, const char* voice) {
  std::vector<SungNote>& notes = *notesIo;
  const int n = int(notes.size());
  if (n == 0) return nullptr;
  const char* asked = std::getenv("PJ_SINGER_WAF");
  const std::string want = asked ? asked : "";
  if (want == "0" || want == "off" || want == "none") return nullptr;
  const bool bm = lang == int(LyricLang::kBambara), yo = lang == int(LyricLang::kYoruba);
  WestAfricanManner::Kind kind;
  const char* why;
  if (want == "jeli") kind = WestAfricanManner::kJeli, why = "by PJ_SINGER_WAF";
  else if (want == "yoruba") kind = WestAfricanManner::kYoruba, why = "by PJ_SINGER_WAF";
  else if (bm) kind = WestAfricanManner::kJeli, why = "by the Bambara words";
  else if (yo) kind = WestAfricanManner::kYoruba, why = "by the Yoruba words";
  else return nullptr;

  auto m = std::make_shared<WestAfricanManner>();
  m->kind = kind;
  m->chorus = singer != 0;
  if (const char* r = std::getenv("PJ_WAF_ROLE")) m->chorus = std::strcmp(r, "chorus") == 0;
  m->note.assign(size_t(n), WestAfricanManner::Note());
  const bool jeli = kind == WestAfricanManner::kJeli, lead = !m->chorus;

  static const double kDescent = knob("PJ_JELI_DESCENT", 1), kStartDb = knob("PJ_JELI_START_DB", mannerv::PJ_JELI_START_DB), kEndDb = knob("PJ_JELI_END_DB", mannerv::PJ_JELI_END_DB);
  static const double kTense = knob("PJ_JELI_TENSE", 1), kMordent = knob("PJ_JELI_MORDENT", mannerv::PJ_JELI_MORDENT), kFall = knob("PJ_JELI_FALL_CENTS", mannerv::PJ_JELI_FALL_CENTS);
  static const double kLagMs = knob("PJ_YORUBA_LAG_MS", mannerv::PJ_YORUBA_LAG_MS);
  static const double kTone = knob("PJ_WAF_TONE", 1), kToneBm = knob("PJ_WAF_TONE_BM", mannerv::PJ_WAF_TONE_BM), kToneCents = knob("PJ_WAF_TONE_CENTS", mannerv::PJ_WAF_TONE_CENTS);
  static const double kRiseMs = knob("PJ_WAF_TONE_RISE_MS", mannerv::PJ_WAF_TONE_RISE_MS), kFallMs = knob("PJ_WAF_TONE_FALL_MS", mannerv::PJ_WAF_TONE_FALL_MS);
  m->straight = knob("PJ_JELI_STRAIGHT", 1) > 0;
  m->shakeCents = float(knob("PJ_JELI_SHAKE_CENTS", mannerv::PJ_JELI_SHAKE_CENTS));
  m->shakeHz = float(knob("PJ_JELI_SHAKE_HZ", mannerv::PJ_JELI_SHAKE_HZ));

  // --- The Yoruba lead behind the beat: each phrase late by its own share of the lag.
  double lagMean = 0;
  if (!jeli && lead && kLagMs > 0 && !phrases.empty()) {
    Rng rng(streamSeed(Stream::kYorubaLeadLag, singer));
    for (const auto& ph : phrases) {
      const double lag = 1e-3 * kLagMs * (0.6 + 0.8 * rng.unit());
      lagMean += lag / double(phrases.size());
      for (int i = ph.first; i < ph.first + ph.second && i < n; ++i) notes[size_t(i)].on += lag, notes[size_t(i)].off += lag;
    }
    for (int i = 0; i + 1 < n; ++i) notes[size_t(i)].off = std::max(notes[size_t(i)].on + 0.02, std::min(notes[size_t(i)].off, notes[size_t(i) + 1].on));
  }

  // --- The jeli: which phrases are declaimed, and the breath's shape along them.
  int sataroLines = 0, mordents = 0, falls = 0, shakes = 0;
  double rate = 0;
  if (jeli) {
    // (the scale: the part's own notes; a mordent goes to the next of them above)
    bool has[12] = {};
    for (const SungNote& s : notes) has[((s.key % 12) + 12) % 12] = true;
    int classes = 0;
    for (bool h : has) classes += h;
    auto above = [&](int key) {
      for (int d = 1; d <= 3; ++d)
        if (has[(((key + d) % 12) + 12) % 12]) return classes >= 4 ? d : 2;
      return 2;
    };
    Rng rng(streamSeed(Stream::kJeliOrnament, singer));
    const float tense = float(kTense * (lead ? 1.0 : 0.5));
    for (const auto& ph : phrases) {
      const int a = ph.first, b = std::min(n, ph.first + ph.second);
      if (b <= a) continue;
      std::vector<double> ioi;
      int syllabic = 0, repeats = 0, quick = 0;
      for (int i = a; i < b; ++i) {
        if (notes[size_t(i)].off - notes[size_t(i)].on <= 0.3) ++quick;
        if (size_t(i) < newSyl.size() && newSyl[size_t(i)]) ++syllabic;
        if (i + 1 < b) {
          ioi.push_back(notes[size_t(i) + 1].on - notes[size_t(i)].on);
          if (notes[size_t(i) + 1].key == notes[size_t(i)].key) ++repeats;
        }
      }
      std::sort(ioi.begin(), ioi.end());
      const double usual = ioi.empty() ? 1.0 : ioi[ioi.size() / 2];
      const int count = b - a;
      const bool sataro = lead && count >= 5 && usual <= 0.26 && 10 * quick >= 7 * count && 10 * syllabic >= 8 * count && 3 * repeats >= count - 1;
      const double t0 = notes[size_t(a)].on, t1 = std::max(notes[size_t(b) - 1].off, t0 + 0.1);
      if (sataro) {
        ++sataroLines;
        rate += count / (t1 - t0);
      }
      for (int i = a; i < b; ++i) {
        const SungNote& s = notes[size_t(i)];
        WestAfricanManner::Note& w = m->note[size_t(i)];
        const double len = s.off - s.on;
        w.press0 = w.press1 = 1 - 0.18f * tense;
        w.open0 = w.open1 = 0.18f * tense;
        w.db0 = w.db1 = 2.0f * tense;  // (the pressed folds pass less air: the breath makes up the level, measured 1.9 dB)
        if (sataro && kDescent > 0) {
          w.sataro = true;
          auto at = [&](double t, float* db, float* press, float* open) {
            const double u = std::clamp((t - t0) / (t1 - t0), 0.0, 1.0);
            *db += float(kDescent * (kStartDb - (kStartDb + kEndDb) * std::pow(u, 1.2)));
            *press *= float(1 + kDescent * (-0.15 + 0.35 * u));
            *open += float(kDescent * 0.2 * (1 - u));
          };
          at(s.on, &w.db0, &w.press0, &w.open0);
          at(s.off, &w.db1, &w.press1, &w.open1);
          if (i == b - 1 && len >= 0.35 && kFall > 0) {  // (the fall off the line's last note)
            w.endCents = -float(kFall);
            w.endMs = float(1e3 * std::min(0.12, 0.4 * len));
            ++falls;
          }
        } else if (lead) {
          // (a phrase's held opening note, its highest: a little louder)
          if (i == a && len >= 0.6) {
            int top = 0;
            for (int k = a; k < b; ++k) top = std::max(top, notes[size_t(k)].key);
            if (s.key == top) w.db0 += 1.5f, w.db1 += 0.5f;
          }
          const bool begins = size_t(i) < newSyl.size() && newSyl[size_t(i)];
          if (i > a && begins && len >= 0.45 && s.beat >= 0.5f && kMordent > 0 && rng.unit() < kMordent) {
            w.mordentCents = 100.0f * float(above(s.key));
            ++mordents;
          }
        }
        if (m->straight && len >= 0.7) ++shakes;
      }
    }
    if (sataroLines) rate /= sataroLines;
  }

  // --- The words' tones on the notes.
  int known = 0, sylCount = 0, with = 0, against = 0, level = 0;
  const double depth = kTone * (bm ? kToneBm : 1.0);
  if (lang >= 0 && lyricWestAfrican(LyricLang(lang))) {
    std::vector<std::string> texts;
    std::vector<int> at;
    for (int i = 0; i < n; ++i)
      if (lyricHasLetters(notes[size_t(i)].lyric)) texts.push_back(notes[size_t(i)].lyric), at.push_back(i);
    const std::vector<WaTone> tones = westAfricanTones(texts, LyricLang(lang));
    std::vector<int> phraseOf(size_t(n), -1);
    for (size_t k = 0; k < phrases.size(); ++k)
      for (int i = phrases[k].first; i < phrases[k].first + phrases[k].second && i < n; ++i) phraseOf[size_t(i)] = int(k);
    sylCount = int(tones.size());
    for (size_t k = 0; k < tones.size(); ++k) {
      const WaTone t = tones[k];
      if (t == WaTone::kNone) continue;
      ++known;
      const int i = at[k];
      const SungNote& s = notes[size_t(i)];
      WestAfricanManner::Note& w = m->note[size_t(i)];
      const double len = s.off - s.on;
      const bool samePhrase = k > 0 && phraseOf[size_t(at[k - 1])] == phraseOf[size_t(i)] && tones[k - 1] != WaTone::kNone;
      double cents = 0, ms = 0;
      if (samePhrase) {
        const int d = toneBegin(t) - toneEnd(tones[k - 1]);
        const int mel = s.key - notes[size_t(i) - 1].key;  // (from the note before: the syllable before's last)
        if (d != 0) {
          if (mel == 0) ++level;
          else if ((mel > 0) == (d > 0)) ++with;
          else ++against;
          const double way = mel != 0 && (mel > 0) == (d > 0) ? 0.6 : 1.0;
          if (d > 0) cents = -kToneCents * d * way, ms = kRiseMs;
          else cents = 0.7 * kToneCents * -d * way, ms = kFallMs;
        }
      }
      // (a tone that moves on its own syllable: a fall from above into the note, a rise from below, slower)
      if (t == WaTone::kFall) cents = std::max(cents, 1.4 * kToneCents), ms = 2 * kFallMs;
      if (t == WaTone::kRise) cents = std::min(cents, -1.4 * kToneCents), ms = 1.5 * kRiseMs;
      if (depth > 0 && cents != 0) {
        w.toneCents = float(depth * cents);
        w.toneMs = float(std::min(ms, 500.0 * len));
      }
      // (a phrase's last syllable on a low tone sinks a little at its end)
      const bool lastOfPhrase = k + 1 == tones.size() || phraseOf[size_t(at[k + 1])] != phraseOf[size_t(i)];
      if (lastOfPhrase && toneEnd(t) == 0 && depth > 0 && w.endMs == 0) {
        int j = i;  // (its last note, under a melisma)
        while (j + 1 < n && phraseOf[size_t(j) + 1] == phraseOf[size_t(i)] && !(size_t(j) + 1 < newSyl.size() && newSyl[size_t(j) + 1])) ++j;
        const double l2 = notes[size_t(j)].off - notes[size_t(j)].on;
        if (l2 >= 0.3) {
          m->note[size_t(j)].endCents = -float(depth * 0.6 * kToneCents);
          m->note[size_t(j)].endMs = float(std::min(150.0, 400.0 * l2));
        }
      }
    }
  }

  // --- What was chosen.
  std::string say = "  (singer " + std::to_string(singer) + (voice && *voice ? std::string(", ") + voice : std::string()) + ": ";
  char b[400];
  if (jeli) {
    say += std::string("the jeli's manner, ") + why + ": ";
    if (m->chorus) say += "the chorus, the donkili straight-toned";
    else {
      std::snprintf(b, sizeof b, "%d of %d phrases declaimed (sataro, %.1f syllables a second: the level %+.1f to %+.1f dB along the breath), %d mordents, %d falls",
                    sataroLines, int(phrases.size()), rate, kDescent * kStartDb, -kDescent * kEndDb, mordents, falls);
      say += b;
    }
    std::snprintf(b, sizeof b, "; straight tone, a shake at the end of %d long notes", shakes);
    if (m->straight) say += b;
  } else {
    say += std::string("Yoruba song's manner, ") + why + ": ";
    if (m->chorus) say += "the chorus, on the beat and straight-toned";
    else {
      std::snprintf(b, sizeof b, "the lead, %.0f ms behind the beat", 1e3 * lagMean);
      say += b;
    }
  }
  if (sylCount > 0) {
    std::snprintf(b, sizeof b, "; tones known on %d of %d syllables", known, sylCount);
    say += b;
    if (with + against + level > 0) {
      std::snprintf(b, sizeof b, ": the melody goes their way on %d steps, against on %d, stays on %d (gestures x %.2f)", with, against, level, depth);
      say += b;
    }
  }
  say += "; PJ_SINGER_WAF=0: without)\n";
  std::fputs(say.c_str(), stderr);
  return m;
}

void westAfricanVib(const WestAfricanManner& m, int index, double len, double* depth, double* delay, double* hz, bool* quicken) {
  const bool jeli = m.kind == WestAfricanManner::kJeli;
  if (jeli) {
    if (!m.straight) return;
    // (straight; a long note's last third shaken, quick and narrow)
    if (len >= 0.7 && m.shakeCents > 0) {
      *depth = m.shakeCents;
      *delay = 0.66 * len;
      *hz = m.shakeHz;
    } else {
      *depth = 0;
    }
    *quicken = false;
    return;
  }
  if (m.chorus || index < 0) {  // (the Yoruba chorus: straight)
    *depth = 0;
    *quicken = false;
    return;
  }
  *depth *= 0.5;  // (the lead: a little, late)
  *delay = std::max(*delay, 0.5 * len);
}

float westAfricanMidDb(const WestAfricanManner& m, int index) {
  if (index < 0 || size_t(index) >= m.note.size()) return 0;
  return 0.5f * (m.note[size_t(index)].db0 + m.note[size_t(index)].db1);
}

void westAfricanFrame(const WestAfricanManner& m, int index, double t, double len, float* aim, float* breath, float* adduct, float* open) {
  if (index < 0 || size_t(index) >= m.note.size()) return;
  const WestAfricanManner::Note& w = m.note[size_t(index)];
  const double x = len > 0 ? std::clamp(t / len, 0.0, 1.0) : 0.0;
  double db = w.db0 + (w.db1 - w.db0) * x;
  if (w.toneMs > 0 && t < 1e-3 * w.toneMs) *aim += float(w.toneCents * 0.5 * (1 + std::cos(M_PI * t / (1e-3 * w.toneMs))));
  if (w.mordentCents != 0 && t > 0.02 && t < 0.11) *aim += float(w.mordentCents * 0.5 * (1 - std::cos(2 * M_PI * (t - 0.02) / 0.09)));
  if (w.endMs > 0) {
    const double left = len - t, span = 1e-3 * w.endMs;
    if (left < span) {
      const double u = 0.5 * (1 - std::cos(M_PI * (1 - left / span)));
      *aim += float(w.endCents * u);
      if (w.sataro) db -= 6 * u;  // (the fall let go)
    }
  }
  if (db != 0) *breath *= float(std::exp(kLn10 * (db / 20 / 1.5)));
  *adduct *= float(w.press0 + (w.press1 - w.press0) * x);
  *open = std::clamp(*open + float(w.open0 + (w.open1 - w.open0) * x), 0.0f, 1.0f);
}

}  // namespace pajupilli
