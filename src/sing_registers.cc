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
#include "singerdelivery_data.h"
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
  if (!std::strcmp(e, "yodel") || !std::strcmp(e, "krimanchuli")) return RegisterPlan::kYodel;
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

// The mix school's crossfade between the mechanisms, by the voice (keys; the pedagogy's zones, from the first
// passaggio through the second: a bass A3-D4, a baritone B3-F4, a tenor D4-G#4, a contralto F4-C5, a mezzo G4-D5, a
// soprano A4-E5, a coloratura B4-F#5; a basso profondo two keys under the bass). The fold model's own knees
// (VoiceType::kneeHz, knee2Hz) are set for its mass law and smoothness, lower for the tenor and the women; this is
// where the singer hands the weight over. false: not known (the knees are used).
bool crossZone(const char* name, double* lo, double* hi) {
  static const struct { const char* n; int lo, hi; } kZone[] = {
      {"profondo", 55, 60}, {"bass", 57, 62}, {"baritone", 59, 65}, {"tenor", 62, 68},
      {"contralto", 65, 72}, {"mezzo", 67, 74}, {"soprano", 69, 76}, {"coloratura", 71, 78}};
  for (const auto& z : kZone)
    if (!std::strcmp(name, z.n)) { *lo = z.lo, *hi = z.hi; return true; }
  return false;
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
  for (const char* k : {"jodel", "jodler", "jodl", "yodel", "krimanchuli", "juchz", "juuz", "jutz", "z\xC3\xA4uerli", "zauerli"})
    if (low.find(k) != std::string::npos) { *w = std::string("the piece's name (\"") + k + "\")"; return true; }
  return yodelSyllables(text, w);
}
}  // namespace

int deliveryByName(const std::string& name) {
  std::string n;
  for (char c : name) n += c == '-' || c == ' ' ? '_' : char(std::tolower(static_cast<unsigned char>(c)));
  for (size_t i = 0; i < sizeof kSingerDeliveries / sizeof kSingerDeliveries[0]; ++i)
    if (n == kSingerDeliveries[i].name) return int(i);
  return -1;
}

const SingerDelivery& deliveryRow(int delivery) {
  return kSingerDeliveries[std::clamp(delivery, 0, int(sizeof kSingerDeliveries / sizeof kSingerDeliveries[0]) - 1)];
}

const char* deliveryName(int delivery) {
  return delivery >= 0 && size_t(delivery) < sizeof kSingerDeliveries / sizeof kSingerDeliveries[0] ? kSingerDeliveries[delivery].name : "neutral";
}

bool yodelPiece(const std::string& about, const std::vector<std::string>& text) {
  std::string w;
  return yodelWhy(about, text, &w);
}

std::shared_ptr<const RegisterPlan> registerPlan(std::vector<SungNote>* notes, const std::vector<std::pair<int, int>>& phrases,
                                                 const std::vector<std::string>& text, const std::string& about, bool classical,
                                                 const RegisterVoice& voice, uint32_t singer) {
  const char* e = std::getenv("PJ_SINGER_REGISTERS");
  bool named = false;
  const bool styleMix = voice.styleSchool == 1 || (voice.styleSchool < 0 && classical);
  RegisterPlan::School school = styleMix ? RegisterPlan::kMix : RegisterPlan::kBreak;
  bool on = false;
  std::string why = voice.styleSchool == 1 ? (classical ? "a classical style" : "a jazz style's crossfade")
                    : styleMix ? "a classical style" : "a folk or popular style";
  if (e && *e) {
    const RegisterPlan::School s = schoolByName(e, &named);
    if (named) school = s, on = true, why = "PJ_SINGER_REGISTERS";
    else on = std::atof(e) > 0;
  } else {
    // (the mix on by default since 2026-12-12 where the style says so (singer/styles: registers), the owner on Après
    // un rêve: "let's go for the correct pedagogy ... the last file (new zone, dips, messa di voce)", and "many jazz
    // singers have quite a bit of cross-fading of the registers"; PJ_SINGER_REGISTERS_MIX, 1; 0: off as before. The
    // break school stays off unless asked: not heard in pieces.)
    on = (voice.styleSchool >= 0 ? voice.styleSchool == 1 : classical) && knob("PJ_SINGER_REGISTERS_MIX", 1) > 0;
  }
  // The director's delivery (singer/deliveries.table): asked by name it turns the mix on in any style; the yodeling
  // delivery is the yodel's school.
  SingerDelivery dv = kSingerDeliveries[std::clamp(voice.delivery, 0, int(sizeof kSingerDeliveries / sizeof kSingerDeliveries[0]) - 1)];
  // (research: PJ_SINGER_DELIVERY_SET="press=0.85,cq=-0.05,..." sets the delivery's columns by name)
  if (const char* e = std::getenv("PJ_SINGER_DELIVERY_SET"); e && voice.delivery > 0) {
    std::string all(e);
    for (size_t at = 0; at < all.size();) {
      const size_t comma = std::min(all.find(',', at), all.size()), eq = all.find('=', at);
      if (eq < comma) {
        const std::string k = all.substr(at, eq - at);
        const float v = float(std::atof(all.substr(eq + 1, comma - eq - 1).c_str()));
        float* f = k == "shift" ? &dv.shift : k == "width" ? &dv.width : k == "top" ? &dv.top : k == "sq" ? &dv.sq : k == "air" ? &dv.air : k == "hold" ? &dv.hold
                 : k == "deep" ? &dv.deep : k == "press" ? &dv.press : k == "cq" ? &dv.cq : k == "adduct" ? &dv.adduct : k == "larynx" ? &dv.larynx : k == "twang" ? &dv.twang
                 : k == "nose" ? &dv.nose : k == "grit" ? &dv.grit : k == "onset" ? &dv.onset : k == "bite" ? &dv.bite : k == "flash" ? &dv.flash : k == "tail" ? &dv.tail : nullptr;
        if (f) *f = v;
        else std::fprintf(stderr, "  (PJ_SINGER_DELIVERY_SET: no column %s)\n", k.c_str());
      }
      at = comma + 1;
    }
  }
  if (!named && voice.delivery > 0 && voice.deliveryWhy == "PJ_SINGER_DELIVERY")
    school = dv.yodel ? RegisterPlan::kYodel : RegisterPlan::kMix, on = true, why = std::string("the delivery asked, ") + dv.name;
  // A yodel: by the knob, the piece's name, or the syllables.
  if (!named) {
    std::string w;
    if (yodelWhy(about, text, &w)) school = RegisterPlan::kYodel, on = true, why = w;
  }
  if (!on || notes->empty()) return nullptr;

  auto plan = std::make_shared<RegisterPlan>();
  plan->school = school;
  plan->woman = std::clamp(voice.woman, 0.0f, 1.0f);
  // (PJ_REG_SQ: a baritone's closure follows the level twice as far, 2, the others' 1. The owner, 2026-12-25, of a baritone's
  // line from pp to ff: better, and with the steps gone from the breath (jazzsinger.cc), taken up.)
  plan->sqPerDb = float(knob("PJ_REG_SQ", std::strcmp(voice.name, "baritone") ? 1 : 2) * knob("PJ_REG_SQ_PER_DB", 0.12));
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
    case RegisterPlan::kMix: {
      // (the delivery lightens the head mix's closure only down to PJ_REG_SQ_FLOOR, 0.65, of it: under 0.6 the thin
      // fold lost its pitch, a pianissimo G4 breathy (0.5) 70 cents flat, whispered (0.3) 230; the breath's sound is
      // the folds' opening and the air, which stay)
      static const double kSqFloor = knob("PJ_REG_SQ_FLOOR", 0.65);
      plan->headSq = float((counter ? 0.7 * headSq : headSq) * voice.headSq * std::max(double(dv.sq), std::min(1.0, kSqFloor))), plan->breathy = dv.air;
      break;
    }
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
  plan->delivery = dv.name;
  plan->dPress = dv.press, plan->dCq = dv.cq, plan->dAdduct = dv.adduct, plan->dLarynx = dv.larynx, plan->dTwang = dv.twang, plan->dNose = dv.nose, plan->dGrit = dv.grit;
  plan->f0Mean = plan->woman > 0.5f ? 200.0f : 110.0f;  // (the speaking voice: a woman's about 200 Hz, a man's 110)
  plan->wOnset = dv.onset, plan->wBite = dv.bite, plan->wFlash = dv.flash, plan->wTail = dv.tail;
  plan->dGain = float(std::pow(double(dv.press), -1.5));  // (the level goes as the pressure's power 1.5: the microphone keeps it)

  const size_t n = notes->size();
  plan->note.resize(n);
  std::vector<char> first(n, 0);
  for (const auto& p : phrases)
    if (p.first >= 0 && size_t(p.first) < n) first[size_t(p.first)] = 1;
  first[0] = 1;
  // The words' roles in their phrases, for the delivery (singer/deliveries.table's onset, bite, flash, tail): a phrase's
  // first note, a stressed one (the director's accent 0.5 or more), its peak (the highest, of those the longest), its last.
  for (size_t i = 0; i < n; ++i) {
    plan->note[i].start = first[i];
    plan->note[i].hz = float(440 * std::exp2(((*notes)[i].key + (*notes)[i].cents / 100.0 - 69) / 12));
    plan->note[i].stressed = (*notes)[i].accent >= 0.5f;
    plan->note[i].end = i + 1 == n || first[i + 1];
  }
  for (size_t a = 0; a < n;) {
    size_t b = a + 1;
    while (b < n && !first[b]) ++b;
    size_t pk = a;
    for (size_t q = a; q < b; ++q) {
      const SungNote& x = (*notes)[q], &y = (*notes)[pk];
      if (x.key > y.key || (x.key == y.key && x.off - x.on > y.off - y.on)) pk = q;
    }
    if (b - a >= 3) plan->note[pk].peak = true;  // (a phrase of one or two notes has no peak of its own)
    a = b;
  }
  // The mix school's mechanism by the pedagogy's zone (PJ_REG_ZONE, 1; 0: by the fold model's knees, as it was),
  // then the brief low dips (PJ_REG_DIP, 1; 0: none): a line that goes down for one to three notes and comes up
  // again is sung on in the head-dominant mix it was in, not shifted twice. What lets the chest in: the depth (a
  // head voice carries PJ_REG_DIP_DEEP_FROM, 3, keys under the zone's bottom, none from PJ_REG_DIP_DEEP_TO, 5), a
  // note held long enough by the clock (a soprano 0.8 to 1.3 s, a bass 1.0 to 1.5; it eases into the chest mix over
  // 270 to 350 ms and out again), and a
  // forte arrival (a loud note on a strong beat or the phrase's end, the dip's longest). A choir's singer keeps the
  // head mix for the blend, the depth alone limiting.
  std::vector<float> mixRaw;
  int dips = 0;
  std::vector<float> easeMs(n, 0.0f);
  double zlo = lo, zhi = hi;
  if (school == RegisterPlan::kMix && !counter && knob("PJ_REG_ZONE", 1) > 0 && crossZone(voice.name, &zlo, &zhi)) {
    // (a jazz singer's speech-level crossfade is narrower, three to five keys round the same middle: reg_zone_keys)
    if (voice.zoneKeys > 0) {
      const double c = 0.5 * (zlo + zhi);
      zlo = c - 0.5 * voice.zoneKeys, zhi = c + 0.5 * voice.zoneKeys;
    }
    // (the delivery: the zone moved, its span x width round its middle)
    {
      const double c = 0.5 * (zlo + zhi) + dv.shift, h = 0.5 * (zhi - zlo) * dv.width;
      zlo = c - h, zhi = c + h;
    }
    mixRaw.resize(n);
    std::vector<double> kk(n);
    const float top = std::min(1.0f, (woman ? 1.0f : voice.manTop) * dv.top);  // (the thin share at the top: the delivery's x the voice's)
    for (size_t i = 0; i < n; ++i) {
      const SungNote& sn = (*notes)[i];
      kk[i] = sn.key + sn.cents / 100.0 - std::clamp(1.5 * (sn.vel - 80) / 16.0, -2.0, 2.0);
      const double u = smooth((kk[i] - zlo) / (zhi - zlo));
      mixRaw[i] = float(top * u);  // (a man's top: a share of thinning, never the flip; covered in the classical school, lighter in jazz)
      // (the messa di voce: within a held note the mechanism follows the level, 1.5 keys a dynamic's step, four
      // steps pp to ff)
      RegisterPlan::Note& r = plan->note[i];
      r.k0 = float(kk[i]), r.swell = sn.swell, r.swellPeak = sn.swellPeak;
      r.dLevel = sn.levelEnd - sn.level + (sn.velEnd > 0 ? (sn.velEnd - sn.vel) / 64.0f : 0.0f);
    }
    plan->zoneLo = float(zlo), plan->zoneHi = float(zhi), plan->zoneTop = top;
    static const double kDip = knob("PJ_REG_DIP", 1), kDeepFrom0 = knob("PJ_REG_DIP_DEEP_FROM", 3), kDeepTo0 = knob("PJ_REG_DIP_DEEP_TO", 5);
    const double kDeepFrom = std::max(0.0, kDeepFrom0 + dv.deep), kDeepTo = std::max(kDeepFrom + 0.5, kDeepTo0 + dv.deep);
    if (kDip > 0) {
      const std::vector<float> raw = mixRaw;
      const double heavy = std::clamp((69 - zlo) / 12, -0.2, 1.2);  // (the zone's bottom against A4, in octaves)
      for (size_t a = 0; a + 2 < n; ++a) {
        if (raw[a + 1] >= raw[a] - 0.02f || first[a + 1]) continue;
        for (size_t len = 1; len <= 3; ++len) {
          const size_t b = a + len + 1;
          if (b >= n || first[b]) break;
          const float ceil = std::min(raw[a], raw[b]);
          bool under = true;
          for (size_t q = a + 1; q < b; ++q) under = under && raw[q] < ceil - 0.02f;
          if (!under) continue;
          // (the dip's arrival: its longest note)
          size_t arr = a + 1;
          for (size_t q = a + 1; q < b; ++q)
            if ((*notes)[q].off - (*notes)[q].on > (*notes)[arr].off - (*notes)[arr].on) arr = q;
          bool eased = false;
          static const double kEase = knob("PJ_REG_DIP_EASE_MS", 270);
          const double kEaseMs = kEase + 80 * heavy;  // (the ramp: a soprano's 270 ms, a bass's 350)
          for (size_t q = a + 1; q < b; ++q) {
            const SungNote& sn = (*notes)[q];
            const double dur = sn.off - sn.on;
            const double depth = std::clamp((kDeepTo - (zlo - kk[q])) / (kDeepTo - kDeepFrom), 0.0, 1.0);
            // (held long enough to lean into the chest mix and settle there: clock time, not beats. The vocalis
            // ramps in over 250-400 ms and lets go over as long again, and the colour must stand 0.8-1.2 s to be heard
            // as meant: none under PJ_REG_DIP_HELD_S, 0.8 s, all from 0.5 s more (an adagio's quarter, a moderato's
            // half note; an allegro's half note stays in the head mix). A rest after the note leaves the letting go
            // to it: the threshold PJ_REG_DIP_REST_S, 0.35 s, sooner.)
            static const double kHeldS = knob("PJ_REG_DIP_HELD_S", 0.8), kRestS = knob("PJ_REG_DIP_REST_S", 0.35);
            // (a heavier, lower voice needs a little longer: its folds' mass, and half the cycles a second to settle
            // in at a zone an octave down. PJ_REG_DIP_HELD_S is a soprano's at A4; a bass's at A3 0.2 s more)
            const bool rest = (*notes)[q + 1].on - sn.off > 0.15;
            const double held = std::clamp((dur - ((kHeldS + 0.2 * heavy) * dv.hold - (rest ? kRestS : 0.0))) / (0.5 * dv.hold), 0.0, 1.0);
            const double forte = std::clamp((sn.vel - 88) / 16.0, 0.0, 1.0) *
                                 (q == arr && (sn.beat >= 0.75f || sn.phraseEnd || (q + 1 == b && (*notes)[b].on - sn.off > 0.15)) ? 1.0 : 0.3);
            double keep = std::min(1 - 0.7 * held, 1 - 0.6 * forte);
            if (voice.choir) keep = std::max(keep, 0.9);
            keep *= depth * kDip;
            const float m = float(raw[q] + (ceil - raw[q]) * std::min(1.0, keep));
            mixRaw[q] = std::max(mixRaw[q], m);
            if (held > 0 && keep < 1) easeMs[q] = float(kEaseMs), eased = true;
          }
          if (eased) easeMs[b] = float(kEaseMs);  // (and lets go of it as slowly into the note after)
          ++dips;
          break;
        }
      }
    }
  }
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
        if (!mixRaw.empty()) r.m = mixRaw[i];
        else if (counter) r.m = float(smooth((k - (lo - 2)) / 4.0));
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
    else if (r.from != r.m) r.flipMs = std::max(80.0f, easeMs[i]);  // (the mix: the join is not heard; into and out of a long low note, 300 ms)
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
  plan->dips = dips;
  plan->flips = flips;
  std::fprintf(stderr, "  (registers: %s, %s, by %s: %d of %d notes in the thin mechanism, %d flips%s, %d cracks, %d low dips sung on in the mix; the zone %.0f-%.0f Hz; the closed phase by the level%s%s)\n",
               voice.name, schoolName(school), why.c_str(), thin, int(n), flips, school == RegisterPlan::kYodel ? ", none glided" : "", cracks, dips,
               mixRaw.empty() ? double(voice.kneeHz) : 440 * std::exp2((zlo - 69) / 12), 440 * std::exp2(((mixRaw.empty() ? hi : zhi) - 69) / 12), natural ? "; the alphorn's natural scale" : "", voice.delivery > 0 ? ("; delivered " + std::string(dv.name) + (voice.deliveryWhy.empty() ? "" : ", by " + voice.deliveryWhy)).c_str() : "");
  if (knob("PJ_REG_LOG", 0) > 0)
    for (size_t i = 0; i < n; ++i)
      std::fprintf(stderr, "  (register: note %d at %.2f s key %d \"%s\": m %.2f from %.2f%s%s%s%s%s%s)\n", int(i), (*notes)[i].on, (*notes)[i].key, i < text.size() ? text[i].c_str() : "",
                   plan->note[i].m, plan->note[i].from, plan->note[i].flip ? ", a flip" : "",
                   plan->note[i].crackAt >= 0 ? (", a crack at " + std::to_string((*notes)[i].on + plan->note[i].crackAt) + " s, " + std::to_string(int(1000 * plan->note[i].crackS)) + " ms").c_str() : "",
                   plan->note[i].start ? ", first" : "", plan->note[i].stressed ? ", stressed" : "", plan->note[i].peak ? ", the peak" : "", plan->note[i].end ? ", last" : "");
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

namespace {
// The breath's loss (dB) at a squeeze: a monotone cubic (Fritsch and Carlson 1980, harmonic mean slopes) through the
// practised figures and nothing at the mezzo forte's squeeze.
double squeezeLossAt(const SqueezeLoss& loss, double mf, double up) {
  constexpr int n = kSqueezeLossSteps + 1;
  double x[n], y[n], s[n - 1], m[n];
  int k = 0;
  bool placed = false;
  for (int i = 0; i < kSqueezeLossSteps; ++i) {
    if (!placed && kSqueezeLossUp[i] > mf) x[k] = mf, y[k++] = 0, placed = true;
    x[k] = kSqueezeLossUp[i], y[k++] = loss.db[i];
  }
  if (!placed) x[k] = mf, y[k++] = 0;
  if (up <= x[0]) return y[0];
  if (up >= x[n - 1]) return y[n - 1];
  for (int i = 0; i + 1 < n; ++i) s[i] = (y[i + 1] - y[i]) / std::max(1e-6, x[i + 1] - x[i]);
  m[0] = m[n - 1] = 0;  // (level beyond the ends)
  for (int i = 1; i + 1 < n; ++i) m[i] = s[i - 1] * s[i] > 0 ? 2 * s[i - 1] * s[i] / (s[i - 1] + s[i]) : 0;
  int i = 0;
  while (i + 2 < n && up > x[i + 1]) ++i;
  const double h = std::max(1e-6, x[i + 1] - x[i]), u = (up - x[i]) / h, u2 = u * u, u3 = u2 * u;
  return (2 * u3 - 3 * u2 + 1) * y[i] + (u3 - 2 * u2 + u) * h * m[i] + (3 * u2 - 2 * u3) * y[i + 1] + (u3 - u2) * h * m[i + 1];
}
}  // namespace

void registerShape(const RegisterPlan& plan, int note, double tin, double len, double wantDb, puhuja::Synth::Expr* e, float* breathGain, const SqueezeLoss* loss) {
  if (breathGain) *breathGain = 1;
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
  // (the messa di voce in the mix: a swell or a hairpin through a held note in the zone lets the thick fold in as it
  // grows and gives it back as it fades: PJ_REG_MESSA, 1, x the 1.5 keys a dynamic's step; 0: the note's own)
  static const double kMessa = knob("PJ_REG_MESSA", 1);
  if (plan.zoneTop > 0 && kMessa > 0 && len > 0) {
    const double x = std::clamp(tin / len, 0.0, 1.0), pk = std::clamp(double(r.swellPeak), 0.1, 0.9);
    const double bump = x < pk ? std::sin(0.5 * M_PI * x / pk) : std::cos(0.5 * M_PI * (x - pk) / (1 - pk));
    const double shift = kMessa * 6 * (r.dLevel * x + r.swell * bump * bump);
    if (shift != 0) {
      const double w = plan.zoneHi - plan.zoneLo;
      m = std::clamp(m + plan.zoneTop * (smooth((r.k0 - shift - plan.zoneLo) / w) - smooth((r.k0 - plan.zoneLo) / w)), 0.0, double(plan.zoneTop));
    }
  }
  static const float kRingAll = float(knob("PJ_REG_RING_ALL", 0));  // (research: Expr::ring on every point)
  if (kRingAll > 0) e->ring += kRingAll;
  // The delivery's words (singer/deliveries.table): the phrase's first syllable's onset, a stressed word's ring, the
  // peak note's flash of grit, the last note's breath tail.
  if (tin >= 0 && len > 0) {
    if (r.start && plan.wOnset > 0 && tin < 0.08) e->adduct *= float(1 + 0.5 * plan.wOnset * (1 - tin / 0.08));
    if (r.start && plan.wOnset < 0 && tin < 0.03) {
      const double u = 1 - tin / 0.03;
      e->adduct *= float(1 + 0.35 * plan.wOnset * u), e->press *= float(1 - 0.25 * plan.wOnset * u);
    }
    if (r.stressed && plan.wBite > 0) e->ring += float(plan.wBite * std::clamp(std::min(tin, len - tin) / 0.1, 0.0, 1.0));
    if (r.peak && plan.wFlash > 0) {
      const double x = tin / len;
      e->grit += float(plan.wFlash * std::clamp(std::min(x - 0.3, 0.8 - x) / 0.1, 0.0, 1.0));
    }
    if (r.end && plan.wTail > 0 && len - tin < 0.2) {
      const double w = 1 - (len - tin) / 0.2;
      e->adduct *= float(1 + 0.6 * plan.wTail * w), e->press *= float(1 - 0.3 * plan.wTail * w);
    }
  }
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
  // (PJ_REG_SQ_SMOOTH, 1: the ends rounded, over about 0.1 either side, and the breath's loss below along a curve through
  // the practised figures: in a crescendo each corner of the straight lines was a step in the level. 0: as before.)
  static const bool kSmoothOn = knob("PJ_REG_SQ_SMOOTH", 1) > 0;
  const bool practise = loss && loss->practise, kSmooth = kSmoothOn && !practise;
  auto softClamp = [](double x, double lo, double hi) {
    const double w = 0.06;
    auto plus = [&](double u) { return u > 30 * w ? u : w * std::log1p(std::exp(u / w)); };
    return lo + plus(x - lo) - plus(x - hi);
  };
  const double upRaw = kMf + (practise && plan.sqPerDb > 0 ? 1.0 : plan.sqPerDb / 0.12) * 0.085 * wantDb;
  const double up = kSmooth ? softClamp(upRaw, kMin, kMax) : std::clamp(upRaw, kMin, kMax);
  const double chest = plan.sqPerDb > 0 ? (up > 0 ? up * (1 - 0.4 * plan.woman) : up) : 0.0;
  e->thin = float(kForceThin >= 0 ? kForceThin : m);
  e->squeeze = float(kForceSq > -90 ? kForceSq : (1 - m) * chest + m * (plan.headSq + r.close + 0.3 * (chest - kMf * (plan.sqPerDb > 0 ? 1 : 0))));
  // (the thin fold sings sharp of the thick at one tension, about two to three semitones here: left to the ear, the
  // voice came a semitone or two over a note flipped up to for 50 ms, and 270 cents under one flipped down to for
  // 80 ms, the ear's correction being the other mechanism's. The singer knows it: the tension PJ_REG_M2_PRIOR_C (below),
  // 220, cents lower in the thin mechanism, which leaves a part of the leap's overshoot, in the flip's direction.)
  // (2026-12-13: 40, from 220. With the ear off and the mix's closure as sung, a note wholly thin against the same note
  // with no foreknowledge: the soprano's E5 and A5 best at about 50, the mezzo's C5 and E5 at about 20; the 220 was
  // measured before the 12-10 puhuja knobs, and left the held E5 and A5 150 cents flat. The practised intonation
  // holds each key's own mix since then, so this is only what a dip, a swell or a flip moves from it.)
  static const double kPrior = knob("PJ_REG_M2_PRIOR_C", 40);
  e->prior -= float(kPrior * meant);
  e->adduct *= float(1 + (plan.breathy - 1) * m) * plan.dAdduct;
  // (the delivery's power: its gain on the voice takes the level back. A soft delivery's breath lowered only down to the
  // folds' threshold at that pitch, PJ_REG_PTP_MARGIN, 1.15, x Titze's 0.14 + 0.06 (f0 / the speaking pitch)^2 kPa
  // (Titze 1992), x the delivery's opening of the folds (the threshold
  // goes with their resting gap), the lung pressure 1 being 7.9 cm H2O (-singer-intonation's ladder), and never under the note as
  // written: under it the model's G4 at a pianissimo, hushed, sang 400 cents flat, intimate 220; a singer keeps it
  // sounding.)
  if (plan.dPress < 1 && r.hz > 0 && plan.f0Mean > 0) {
    static const double kMargin = knob("PJ_REG_PTP_MARGIN", 1.15);
    const double q = r.hz / plan.f0Mean, floor = kMargin * (0.14 + 0.06 * q * q) * 10.197 / 7.9 * std::max(1.0f, plan.dAdduct);  // (the folds held apart: the threshold rises with their resting gap)
    const float written = e->press;
    e->press = float(std::max(double(e->press) * plan.dPress, std::min(double(e->press), floor)));
    if (breathGain && written > 0) *breathGain = float(std::pow(double(e->press) / written, -1.5));
  } else {
    e->press *= plan.dPress;
    if (breathGain) *breathGain = plan.dGain;
  }
  if (kForceSq < -90) e->squeeze += float((1 - m) * plan.dCq);  // (the delivery's closure on the thick fold)
  e->press *= float(1 + (plan.m2Press - 1) * m);
  // (the squeezed fold makes more sound of the same breath, 5 dB on the baritone's D3 and 0 to 1 on his A3;
  // PJ_REG_SQ_LEVEL_DB, 3.5: the breath eased by that much, the level going as the pressure's power 1.5, so that a dynamic keeps the
  // level it was practised at and changes its colour)
  // (measured: the gain is there at a third of a unit already and grows little after: 1 - exp(-squeeze / 0.2) of it)
  static const double kLevelDb = knob("PJ_REG_SQ_LEVEL_DB", 3.5);
  // (... only where the squeeze makes that sound: the gain was measured on the baritone's D3, 5 dB, and on his A3, 0
  // to 1. Eased at every pitch, the breath took the dynamics away wherever the gain is not there: a mezzo's G4 from
  // piano to forte, 8.7 dB asked, sang 1.5 dB louder (9.0 with no mix, 6.9 with the squeeze and no easing; the
  // squeeze itself costs the step 1.6 dB there), and a crescendo through a held note stayed level while the
  // hearing of the level stepped the next note up to its forte. The easing now fades by the pitch, all of it from
  // PJ_REG_SQ_LEVEL_LO, 146.8 Hz (D3), down and none from PJ_REG_SQ_LEVEL_HI, 220 Hz (A3), up, even in log
  // frequency between. PJ_REG_SQ_LEVEL_HI=0: at every pitch, as before.)
  static const double kLevelLo = knob("PJ_REG_SQ_LEVEL_LO", 146.83), kLevelHi = knob("PJ_REG_SQ_LEVEL_HI", 220.0);
  double eased = 1;
  if (kLevelHi > kLevelLo && kLevelLo > 0 && r.hz > 0) {
    const double u = std::clamp(std::log(kLevelHi / r.hz) / std::log(kLevelHi / kLevelLo), 0.0, 1.0);
    eased = u * u * (3 - 2 * u);
  }
  // (Measured again 2026-12-14 on the voice as it is since the folds' thickening came on for everyone (2026-12-13):
  // the squeezed fold now makes less sound of the same breath, not more. A forte held with the squeeze forced
  // (PJ_REG_FORCE_SQ 0.15 / 0.3 / 0.5 against 0): the baritone's D3 -0.4 / -2.2 / -6.0 dB, his A3 0 / -2.3 / -3.8, his
  // E4 -0.7 / -1.3 / -1.2; the mezzo's A3 -0.6 / -1.4 / -3.0, her G4 -0.3 / -1.0 / -2.4. Eased for a gain on top of
  // that, a forte sang softer than a piano: the baritone's D3 3.0 dB under it, his A3 2.8 (10.1 and 8.4 over it with
  // no mix), the mezzo's G4 1.5 over (9.0). So the breath is now raised for what the squeeze takes:
  // PJ_REG_SQ_LOSS, 1, x the loss, which is nothing up to a squeeze of 0.1 and grows evenly to its most at 0.5: 6 dB
  // at D3 and under, 3.5 at A3, 1.8 from E4 up, even in log frequency between; the level going as the pressure's
  // power 1.65 (the practised tables': 4.6 to 4.7 dB a step of 2.8 dB). 0: the easing above, as before.)
  // (The loss as practised, 2026-12-14: the three figures left the baritone's A3 and E4 2 dB short of a piano to
  // forte step. The dynamics' practice now sings each key in the mix at a mezzo forte's squeeze and, beside it,
  // the same breath at five other squeezes (SqueezeLoss, src/sing_registers.h): the breath pays for the difference
  // from the mezzo forte's, both ways (a piano's open fold sings louder than practised, a forte's squeezed one
  // softer), x the thick fold's share now against the share practised in (at most 2; as it is where the key was
  // practised mostly thin). At most PJ_REG_SQ_LOSS_MOST, 9, dB. A voice not practised so: the three figures.)
  static const double kLoss = knob("PJ_REG_SQ_LOSS", 1), kLossMost = knob("PJ_REG_SQ_LOSS_MOST", 9);
  if (kLoss > 0 && loss) {
    if (kForceSq < -90 && plan.sqPerDb > 0) {
      double x0 = kMf, y0 = 0, d = 0;
      if (kSmooth) {
        d = squeezeLossAt(*loss, kMf, up);
      } else if (up <= kMf) {
        d = up <= kSqueezeLossUp[0] ? loss->db[0] : up <= kSqueezeLossUp[1] ? loss->db[0] + (loss->db[1] - loss->db[0]) * (up - kSqueezeLossUp[0]) / (kSqueezeLossUp[1] - kSqueezeLossUp[0])
                                                    : loss->db[1] * (kMf - up) / std::max(1e-6, kMf - kSqueezeLossUp[1]);
      } else {
        d = loss->db[kSqueezeLossSteps - 1];
        for (int k = 2; k < kSqueezeLossSteps; ++k) {
          if (up <= kSqueezeLossUp[k]) { d = y0 + (loss->db[k] - y0) * (up - x0) / std::max(1e-6, double(kSqueezeLossUp[k]) - x0); break; }
          x0 = kSqueezeLossUp[k], y0 = loss->db[k];
        }
      }
      const double share = 1 - loss->mix > 0.3 ? std::clamp((1 - m) / (1 - loss->mix), 0.0, 2.0) : 1.0;
      e->press *= float(std::exp(-2.302585 * std::clamp(kLoss * d * share, -kLossMost, kLossMost) / 20 / 1.65));
    }
  } else if (kLoss > 0) {
    if (kForceSq < -90 && chest > 0.1 && r.hz > 0) {
      const double oct = std::log2(r.hz / 146.83);
      const double most = oct <= 0 ? 6.0 : oct < 0.585 ? 6.0 + (3.5 - 6.0) * oct / 0.585 : oct < 1.17 ? 3.5 + (1.8 - 3.5) * (oct - 0.585) / 0.585 : 1.8;
      const double lossDb = kLoss * most * std::min(1.0, (chest - 0.1) / 0.4) * (1 - m);
      e->press *= float(std::exp(2.302585 * lossDb / 20 / 1.65));
    }
  } else if (kForceSq < -90 && chest != 0) e->press *= float(std::exp(-2.302585 * eased * kLevelDb * (1 - m) * (1 - std::exp(-chest / 0.2)) / 20 / 1.5));
}

}  // namespace pajupilli
