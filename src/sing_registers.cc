// The registers as mechanisms and the Alpine yodel: src/sing_registers.h.
#include "sing_registers.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>

#include "jazzsinger.h"
#include "knob.h"
#include "rng.h"
#include "streams.h"

namespace pajupilli {
namespace {

double keyOf(double hz) { return 69 + 12 * std::log2(hz / 440.0); }
double smooth(double u) { u = std::clamp(u, 0.0, 1.0); return u * u * (3 - 2 * u); }

// A syllable as written, in lower case, its letters only (ü, ö, ä kept as the two bytes they are).
std::string plain(const std::string& t) {
  std::string s;
  for (size_t i = 0; i < t.size(); ++i) {
    const unsigned char c = static_cast<unsigned char>(t[i]);
    if (c >= 0x80) {
      // (the capitals Ä Ö Ü to ä ö ü: C3 84 / 96 / 9C to C3 A4 / B6 / BC)
      if (c == 0xC3 && i + 1 < t.size()) {
        unsigned char d = static_cast<unsigned char>(t[i + 1]);
        if (d == 0x84 || d == 0x96 || d == 0x9C) d += 0x20;
        s += char(c), s += char(d), ++i;
      }
      continue;
    }
    if (std::isalpha(c)) s += char(std::tolower(c));
  }
  return s;
}

// The syllable's vowel as the yodel's convention reads it: +1 a closed one (i, ü, u, y: the falsetto's), -1 an
// open one (a, o: the chest's), 0 neither (e, ö, none). A diphthong goes by its first vowel ("jou": o; "hui": u).
int vowelSide(const std::string& syl) {
  for (size_t i = 0; i < syl.size(); ++i) {
    const unsigned char c = static_cast<unsigned char>(syl[i]);
    if (c == 0xC3 && i + 1 < syl.size()) {
      const unsigned char d = static_cast<unsigned char>(syl[i + 1]);
      if (d == 0xBC) return 1;   // ü
      if (d == 0xA4) return -1;  // ä (sung open in the dialects' yodel syllables)
      return 0;                  // ö
    }
    if (c == 'i' || c == 'u' || c == 'y') return 1;
    if (c == 'a' || c == 'o') return -1;
    if (c == 'e') return 0;
  }
  return 0;
}

RegisterPlan::School schoolByName(const char* e, bool* named) {
  *named = true;
  if (!std::strcmp(e, "mix")) return RegisterPlan::kMix;
  if (!std::strcmp(e, "break")) return RegisterPlan::kBreak;
  if (!std::strcmp(e, "yodel")) return RegisterPlan::kYodel;
  if (!std::strcmp(e, "chest")) return RegisterPlan::kChest;
  if (!std::strcmp(e, "falsetto")) return RegisterPlan::kFalsetto;
  if (!std::strcmp(e, "head")) return RegisterPlan::kHead;
  *named = false;
  return RegisterPlan::kMix;
}

const char* schoolName(RegisterPlan::School s) {
  switch (s) {
    case RegisterPlan::kMix: return "the mix, no break";
    case RegisterPlan::kBreak: return "the break kept";
    case RegisterPlan::kYodel: return "a yodel";
    case RegisterPlan::kChest: return "all in the thick fold";
    case RegisterPlan::kFalsetto: return "all in falsetto";
    case RegisterPlan::kHead: return "all in the head voice";
  }
  return "";
}

}  // namespace

namespace {
// The yodel's own syllables (Swiss, Austrian and Bavarian: "hol-di-ri-a", "jo-lo-di-ou", "dje-ho-lü-ü",
// "hul-jo-i-di-ri", "tra-la-hi-ti"; the blue yodel's "yo-de-lay-ee-hoo", "o-lay-ee"): 2 one of its own, 1 one it
// shares with words (a, o, li, la ...), 0 a word's.
int yodelSyl(const std::string& s) {
  static const std::set<std::string> kCore = {"hol", "jo", "di", "ri", "djo", "dje", "r\xC3\xBC", "l\xC3\xBC", "ho", "hul", "jol", "dl", "ridl", "dul", "j\xC3\xBC", "ju",
                                              "yo", "lay", "hoo", "hui", "jodl", "dj\xC3\xBC", "hodl", "holla", "holl", "dri", "djol", "ljo", "jou", "ou", "tjo"};
  static const std::set<std::string> kOther = {"a", "o", "i", "u", "e", "\xC3\xBC", "li", "lo", "la", "ra", "ha", "du", "d\xC3\xBC", "ja", "je", "ui", "ei", "ti", "tu", "hi", "he", "ee", "de",
                                               "ro", "ru", "le", "lu", "re", "ia", "io", "da", "do", "oh", "ah", "hei", "ih", "uh", "hia", "ria", "rai", "dai", "hai", "tra", "lei", "dei", "rei"};
  return kCore.count(s) ? 2 : kOther.count(s) ? 1 : 0;
}
}  // namespace

bool yodelSyllables(const std::vector<std::string>& text, std::string* why) {
  int all = 0, core = 0, known = 0, open = 0, closed = 0;
  std::set<std::string> coreKinds;
  std::string shown;
  for (const std::string& t : text) {
    const std::string s = plain(t);
    if (s.empty()) continue;
    ++all;
    const int y = yodelSyl(s);
    if (y == 2) ++core, ++known, coreKinds.insert(s);
    else if (y == 1) ++known;
    const int v = vowelSide(s);
    open += v < 0, closed += v > 0;
    if (all <= 6) shown += (shown.empty() ? "" : " ") + s;
  }
  if (all < 6 || known < 0.75 * all || coreKinds.size() < 2 || core < 0.2 * all || open < 2 || closed < 2) return false;
  char buf[200];
  std::snprintf(buf, sizeof buf, "its syllables, %d of %d a yodel's: %s ...", known, all, shown.c_str());
  *why = buf;
  return true;
}

namespace {
bool yodelWhy(const std::string& about, const std::vector<std::string>& text, std::string* w) {
  const double y = knob("PJ_SINGER_YODEL", -1);
  if (y > 0) { *w = "PJ_SINGER_YODEL"; return true; }
  if (y == 0) return false;
  std::string low;
  for (char c : about) low += char(std::tolower(static_cast<unsigned char>(c)));
  for (const char* k : {"jodel", "jodler", "jodl", "yodel", "juchz", "juuz", "jutz", "z\xC3\xA4uerli", "zauerli"})
    if (low.find(k) != std::string::npos) { *w = std::string("the piece's name (\"") + k + "\")"; return true; }
  return yodelSyllables(text, w);
}
}  // namespace

bool yodelPiece(const std::string& about, const std::vector<std::string>& text) {
  std::string w;
  return yodelWhy(about, text, &w);
}

std::shared_ptr<const RegisterPlan> registerPlan(std::vector<SungNote>* notes, const std::vector<std::pair<int, int>>& phrases,
                                                 const std::vector<std::string>& text, const std::string& about, bool classical,
                                                 const RegisterVoice& voice, uint32_t singer) {
  const char* e = std::getenv("PJ_SINGER_REGISTERS");
  bool named = false;
  RegisterPlan::School school = classical ? RegisterPlan::kMix : RegisterPlan::kBreak;
  bool on = false;
  std::string why = classical ? "a classical style" : "a folk, jazz or popular style";
  if (e && *e) {
    const RegisterPlan::School s = schoolByName(e, &named);
    if (named) school = s, on = true, why = "PJ_SINGER_REGISTERS";
    else on = std::atof(e) > 0;
  }
  // A yodel: by the knob, the piece's name, or the syllables.
  if (!named) {
    std::string w;
    if (yodelWhy(about, text, &w)) school = RegisterPlan::kYodel, on = true, why = w;
  }
  if (!on || notes->empty()) return nullptr;

  auto plan = std::make_shared<RegisterPlan>();
  plan->school = school;
  plan->woman = std::clamp(voice.woman, 0.0f, 1.0f);
  plan->sqPerDb = float(knob("PJ_REG_SQ", 1) * knob("PJ_REG_SQ_PER_DB", 0.12));
  const double flipMs = knob("PJ_REG_FLIP_MS", 20), kickC = knob("PJ_REG_KICK_C", 0);
  const bool woman = voice.woman >= 0.5f, counter = !std::strcmp(voice.name, "countertenor");
  // The crossover zone in keys: its two pivots, its middle.
  const double lo = keyOf(voice.kneeHz), hi = keyOf(voice.knee2Hz > voice.kneeHz ? voice.knee2Hz : voice.kneeHz * 1.335), mid = 0.5 * (lo + hi);
  // (the break school's flip up for a man: PJ_REG_BREAK_UP_MAN, 3, keys over the zone's top. The zone is the fold
  // model's, its knees set low for smoothness (a tenor's 235 to 314 Hz); a popular tenor carries his chest voice to
  // G4 or A4, and a blue yodel's verse went to falsetto on its E4s)
  const double upAt = hi + (woman ? 0.0 : knob("PJ_REG_BREAK_UP_MAN", 3));
  // The thin mechanism's closure and air by the school.
  const double headSq = knob("PJ_REG_HEAD_SQ", 1), breathy = knob("PJ_REG_BREATHY", 1.3);
  switch (school) {
    case RegisterPlan::kMix: plan->headSq = float(counter ? 0.7 * headSq : headSq); break;
    case RegisterPlan::kHead: plan->headSq = float(headSq); break;
    // (a woman's thin folds are lighter and swing less far: with the lips as far apart as a man's falsetto has them
    // her D5 and G5 sang two and three semitones flat and 12 to 20 dB weak; half closed they hold the pitch)
    case RegisterPlan::kBreak: plan->headSq = float(woman ? 0.5 * headSq : 0.0), plan->breathy = float(breathy); break;
    case RegisterPlan::kFalsetto: plan->headSq = float(woman ? 0.5 * headSq : 0.0), plan->breathy = float(breathy); break;
    // (a yodeller's falsetto is clear and carries: a little closure, little air)
    case RegisterPlan::kYodel: plan->headSq = float((woman ? 0.6 : 0.35) * headSq), plan->breathy = float(1 + 0.3 * (breathy - 1)); break;
    case RegisterPlan::kChest: break;
  }
  plan->m2Press = float(knob("PJ_REG_M2_PRESS", 1));

  const size_t n = notes->size();
  plan->note.resize(n);
  std::vector<char> first(n, 0);
  for (const auto& p : phrases)
    if (p.first >= 0 && size_t(p.first) < n) first[size_t(p.first)] = 1;
  first[0] = 1;
  int thin = 0, flips = 0;
  float prev = 0;
  int state = 0;  // (the break's and the yodel's well: 0 thick, 1 thin)
  bool wordy = false;  // (the yodel school: the note's syllable is a word's)
  for (size_t i = 0; i < n; ++i) {
    const SungNote& sn = (*notes)[i];
    const double key = sn.key + sn.cents / 100.0;
    // (loud keeps the thick fold longer, a soft high note is the lighter mechanism: a key and a half for a
    // dynamic's step, by the note's velocity against a mezzo forte's 80)
    const double loud = 1.5 * (sn.vel - 80) / 16.0;
    RegisterPlan::Note& r = plan->note[i];
    bool flip = false;
    switch (school) {
      case RegisterPlan::kChest: r.m = 0; break;
      case RegisterPlan::kFalsetto: case RegisterPlan::kHead: r.m = 1; break;
      case RegisterPlan::kMix: {
        const double k = key - std::clamp(loud, -2.0, 2.0);
        if (counter) r.m = float(smooth((k - (lo - 2)) / 4.0));
        else if (woman) r.m = float(smooth((k - lo) / (hi - lo + 2)));
        else r.m = float(0.4 * smooth((k - lo) / (hi - lo + 3)));  // (a man's covered top: a share of thinning, never the flip)
        break;
      }
      case RegisterPlan::kBreak: {
        const double k = key - std::clamp(loud, -2.0, 2.0);
        if (first[i]) state = k > (woman ? mid + 1 : upAt - 1) ? 1 : 0;  // (after a breath the voice takes the note's own mechanism)
        else if (state == 0 && k > upAt) state = 1;       // (up past the zone's top ...
        else if (state == 1 && k < mid - 1) state = 0;  // ... down only under its middle: the hysteresis, about a fourth)
        r.m = float(state);
        flip = !first[i] && r.m != prev;
        break;
      }
      case RegisterPlan::kYodel: {
        // (a word among the yodel's syllables, a blue yodel's verse: sung as the break school sings, the yodel's
        // flips kept for its own syllables. A melisma's further note goes as its syllable.)
        // (a syllable the yodel shares with words, "i", "a", "o", is the yodel's only beside another of its own)
        if (i < text.size() && !text[i].empty()) {
          const int y = yodelSyl(plain(text[i]));
          auto side = [&](int d) {
            for (long q = long(i) + d; q >= 0 && size_t(q) < text.size(); q += d)
              if (!text[size_t(q)].empty()) return yodelSyl(plain(text[size_t(q)]));
            return 0;
          };
          wordy = y == 0 || (y == 1 && side(-1) == 0 && side(1) == 0);
        }
        if (wordy) {
          const double k = key - std::clamp(loud, -2.0, 2.0);
          if (first[i]) state = k > (woman ? mid + 1 : upAt - 1) ? 1 : 0;
          else if (state == 0 && k > upAt) state = 1;
          else if (state == 1 && k < mid - 1) state = 0;
          r.m = float(state);
          flip = !first[i] && r.m != prev;
          break;
        }
        // (the flip's place: a man's a key under his zone's middle, a woman's three under: her chest voice is
        // carried up less far in a yodel than her pivots allow)
        const double pivot = mid - (woman ? 3 : 1);
        const int v = i < text.size() ? vowelSide(plain(text[i])) : 0;
        const int leap = i > 0 && !first[i] ? sn.key - (*notes)[i - 1].key : 0;
        double score = (key - pivot) + 2.5 * v + (leap >= 5 ? 2 : leap <= -5 ? -2 : 0);
        if (!first[i] && std::abs(leap) < 5) score += state ? 1.5 : -1.5;  // (a step keeps the mechanism it is in)
        state = score > 0 ? 1 : 0;
        r.m = float(state);
        flip = !first[i] && r.m != prev;
        break;
      }
    }
    r.from = first[i] ? r.m : prev;
    // (the thin fold under the zone's middle: its lips closer, by 0.6 of a unit of squeeze over the six keys under
    // it; left as far apart as at the top, a tenor's falsetto B3 and A3 sang one to two semitones flat, 20 dB weak)
    // (from PJ_REG_CLOSE_FROM, 4, keys over the middle, 2026-12-10: a baritone's falsetto D4, half a key over his
    // middle, sang at 239 Hz, 357 cents flat and 15 dB weak, with none; from 2 still 219 flat; from 4, 9 cents.
    // PJ_REG_CLOSE, 0.6: the most)
    static const double kCloseFrom = knob("PJ_REG_CLOSE_FROM", 4), kCloseMost = knob("PJ_REG_CLOSE", 0.6);
    r.close = float(kCloseMost * std::clamp((mid + kCloseFrom - key) / 6.0, 0.0, 1.0));
    if (flip) r.flipMs = float(flipMs), r.flip = true, r.kick = float(r.m > prev ? kickC : -0.7 * kickC), ++flips;
    else if (r.from != r.m) r.flipMs = 80;  // (the mix: the join is not heard)
    thin += r.m > 0.5f;
    prev = r.m;
  }
  // A yodel's notes on the alphorn's natural scale (the harmonics 8 to 16 of the tonic: the fourth is the eleventh
  // harmonic, the alphorn-fa, between F and F sharp; the seventh harmonic's flat seventh).
  bool natural = false;
  if (school == RegisterPlan::kYodel && knob("PJ_YODEL_NATURAL", 0) > 0) {
    const double t = knob("PJ_YODEL_TONIC", -1);
    const int tonic = t >= 0 ? int(t) % 12 : (((*notes)[n - 1].key % 12) + 12) % 12;
    static const float kCents[12] = {0, 0, 3.9f, 0, -13.7f, 51.3f, 51.3f - 100, 2.0f, 0, 0, -31.2f, -11.7f};
    for (SungNote& sn : *notes) sn.cents += kCents[(((sn.key - tonic) % 12) + 12) % 12];
    natural = true;
  }
  // A crack (the break school, SingerDesign.md 3.5: "noise near the ridge"): a note sung near where the voice would
  // flip, in the thick mechanism within two keys under the way up's flip, or in the thin within a key and a half
  // over the way down's, may break into the other mechanism for 40 to 90 ms and come back, 15 to 50 % into the note
  // (a note of 0.25 s or longer, not a phrase's first): by lot, PJ_REG_CRACK, 0.15, x the nearness. The untrained
  // or tired voice's break; the trained school (mix) and the yodel's chosen flips do not crack.
  int cracks = 0;
  if (static const double kCrack = knob("PJ_REG_CRACK", 0.15); kCrack > 0 && school == RegisterPlan::kBreak) {
    Rng rng(streamSeed(Stream::kSingerCrack, singer));
    for (size_t i = 1; i < n; ++i) {
      const SungNote& sn = (*notes)[i];
      const double k = sn.key + sn.cents / 100.0 - std::clamp(1.5 * (sn.vel - 80) / 16.0, -2.0, 2.0);
      RegisterPlan::Note& r = plan->note[i];
      const double near = r.m < 0.5f ? 1 - std::clamp((upAt - k) / 2.0, 0.0, 1.0) * (k <= upAt ? 1 : 0) + (k > upAt ? -1 : 0)
                                      : 1 - std::clamp((k - (mid - 1)) / 1.5, 0.0, 1.0) * (k >= mid - 1 ? 1 : 0) + (k < mid - 1 ? -1 : 0);
      const double u = rng.unit(), at = rng.unit(), len = rng.unit();
      if (first[i] || r.flip || sn.off - sn.on < 0.25 || near <= 0 || u >= kCrack * near) continue;
      r.crackAt = float((0.15 + 0.35 * at) * (sn.off - sn.on)), r.crackS = float(0.04 + 0.05 * len), ++cracks;
    }
  }
  plan->cracks = cracks;
  plan->flips = flips;
  std::fprintf(stderr, "  (registers: %s, %s, by %s: %d of %d notes in the thin mechanism, %d flips%s, %d cracks; the zone %.0f-%.0f Hz; the closed phase by the level%s)\n",
               voice.name, schoolName(school), why.c_str(), thin, int(n), flips, school == RegisterPlan::kYodel ? ", none glided" : "", cracks, voice.kneeHz,
               440 * std::exp2((hi - 69) / 12), natural ? "; the alphorn's natural scale" : "");
  if (knob("PJ_REG_LOG", 0) > 0)
    for (size_t i = 0; i < n; ++i)
      std::fprintf(stderr, "  (register: note %d at %.2f s key %d \"%s\": m %.2f from %.2f%s%s)\n", int(i), (*notes)[i].on, (*notes)[i].key, i < text.size() ? text[i].c_str() : "",
                   plan->note[i].m, plan->note[i].from, plan->note[i].flip ? ", a flip" : "",
                   plan->note[i].crackAt >= 0 ? (", a crack at " + std::to_string((*notes)[i].on + plan->note[i].crackAt) + " s, " + std::to_string(int(1000 * plan->note[i].crackS)) + " ms").c_str() : "");
  return plan;
}

bool registerFlip(const RegisterPlan& plan, int note) { return note >= 0 && size_t(note) < plan.note.size() && plan.note[size_t(note)].flip; }
double registerFlipMs() {
  static const double kMs = knob("PJ_REG_FLIP_WAY_MS", 3);
  return kMs;
}

float registerPitchSpeed() {
  static const float kSpeed = float(knob("PJ_REG_PITCH_SPEED", 40));
  return kSpeed;
}

void registerShape(const RegisterPlan& plan, int note, double tin, double len, double wantDb, puhuja::Synth::Expr* e) {
  (void)len;
  if (note < 0 || size_t(note) >= plan.note.size()) return;
  const RegisterPlan::Note& r = plan.note[size_t(note)];
  // (research: the two controls outright)
  static const double kForceThin = knob("PJ_REG_FORCE_THIN", -1), kForceSq = knob("PJ_REG_FORCE_SQ", -99);
  double m = r.m;
  if (r.flipMs > 0 && r.from != r.m) {
    const double u = std::clamp(tin / (r.flipMs * 1e-3), 0.0, 1.0);
    m = r.from + (r.m - r.from) * (r.flip ? u : smooth(u));
    // (the flip's pitch: the tension was the other mechanism's; it overshoots the way of the flip and settles)
    if (r.kick != 0 && tin >= 0) e->cents += float(r.kick * std::exp(-std::max(0.0, tin - r.flipMs * 1e-3) / 0.025) * std::min(1.0, tin / (r.flipMs * 1e-3)));
  }
  // (a crack: the other mechanism for crackS s, in and out over 8 ms each, its pitch as it falls; the singer does
  // not mean it, so nothing of it is planned on the pitch line)
  const double meant = m;  // (the mechanism the singer means: its tension is the one known, below)
  if (r.crackAt >= 0 && tin > r.crackAt - 0.008 && tin < r.crackAt + r.crackS + 0.008) {
    const double u = std::clamp(std::min(tin - (r.crackAt - 0.008), r.crackAt + r.crackS + 0.008 - tin) / 0.016, 0.0, 1.0);
    m += (1 - 2 * m) * u * u * (3 - 2 * u);
  }
  if (!std::isfinite(wantDb)) wantDb = 0;
  // The thick fold's squeeze by the level (a woman's less: her chest voice closes for a shorter share), and the
  // thin fold's own closure.
  // (PJ_REG_SQ_MF at a mezzo forte, PJ_REG_SQ_PER_DB a dB from there, between PJ_REG_SQ_MIN and PJ_REG_SQ_MAX:
  // measured on the baritone's D3, the closed quotient 0.28 at the least, 0.39 at mezzo forte, 0.47 at the most)
  static const double kMf = knob("PJ_REG_SQ_MF", 0.35), kMin = knob("PJ_REG_SQ_MIN", -0.12), kMax = knob("PJ_REG_SQ_MAX", 1.0);
  const double up = std::clamp(kMf + plan.sqPerDb / 0.12 * 0.085 * wantDb, kMin, kMax);
  const double chest = plan.sqPerDb > 0 ? (up > 0 ? up * (1 - 0.4 * plan.woman) : up) : 0.0;
  e->thin = float(kForceThin >= 0 ? kForceThin : m);
  e->squeeze = float(kForceSq > -90 ? kForceSq : (1 - m) * chest + m * (plan.headSq + r.close + 0.3 * (chest - kMf * (plan.sqPerDb > 0 ? 1 : 0))));
  // (the thin fold sings sharp of the thick at one tension, about two to three semitones here: left to the ear, the
  // voice came a semitone or two over a note flipped up to for 50 ms, and 270 cents under one flipped down to for
  // 80 ms, the ear's correction being the other mechanism's. The singer knows it: the tension PJ_REG_M2_PRIOR_C,
  // 220, cents lower in the thin mechanism, which leaves a part of the leap's overshoot, in the flip's direction.)
  static const double kPrior = knob("PJ_REG_M2_PRIOR_C", 220);
  e->prior -= float(kPrior * meant);
  e->adduct *= float(1 + (plan.breathy - 1) * m);
  e->press *= float(1 + (plan.m2Press - 1) * m);
  // (the squeezed fold makes more sound of the same breath, 5 dB on the baritone's D3 and 0 to 1 on his A3;
  // PJ_REG_SQ_LEVEL_DB, 3.5: the breath eased by that much, the level going as the pressure's power 1.5, so that a dynamic keeps the
  // level it was practised at and changes its colour)
  // (measured: the gain is there at a third of a unit already and grows little after: 1 - exp(-squeeze / 0.2) of it)
  static const double kLevelDb = knob("PJ_REG_SQ_LEVEL_DB", 3.5);
  if (kForceSq < -90 && chest != 0) e->press *= float(std::exp(-2.302585 * kLevelDb * (1 - m) * (1 - std::exp(-chest / 0.2)) / 20 / 1.5));
}

}  // namespace pajupilli
