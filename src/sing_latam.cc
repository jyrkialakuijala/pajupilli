// The singing manners of South and Latin America (src/sing_latam.h; research/singing_latin_america.md).
#include "sing_latam.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>

#include "sonplan.h"
#include "jazzsinger.h"
#include "knob.h"
#include "lyrics_iberian.h"
#include "rng.h"
#include "singermanner_data.h"

namespace pajupilli {
namespace {

// The manners' numbers: singer/manners/*.manner, compiled into src/singermanner_data.h (kLatamManners). The level
// and the range are against the default manner on the same notes; the breath in the tone is the line's air row (the
// folds parted by 1 + 0.6 x it); the larynx against the classical school's.
const auto& kManners = kLatamManners;

std::string lowered(const std::string& s) {
  std::string out = " ";
  for (char c : s) out += (unsigned char)c < 128 ? char(std::tolower((unsigned char)c)) : c;
  // (the accented capitals the names have: É Á Í Ó Ú Ñ Ã Õ Ç)
  static const char* const kCaps[][2] = {{"É", "é"}, {"Á", "á"}, {"Í", "í"}, {"Ó", "ó"}, {"Ú", "ú"}, {"Ñ", "ñ"}, {"Ã", "ã"}, {"Õ", "õ"}, {"Ç", "ç"}, {"Â", "â"}, {"Ê", "ê"}, {"Ô", "ô"}};
  for (const auto& c : kCaps)
    for (size_t at = out.find(c[0]); at != std::string::npos; at = out.find(c[0], at)) out.replace(at, std::strlen(c[0]), c[1]);
  for (char& c : out)
    if (c == '_' || c == '-' || c == '.' || c == ',' || c == ';' || c == '/' || c == '(' || c == ')') c = ' ';
  return out + " ";
}

const char* found(const std::string& text, std::initializer_list<const char*> words) {
  for (const char* w : words)
    if (text.find(w) != std::string::npos) return w;
  return nullptr;
}

// How syncopated the accompaniment is: of its notes' beginnings, the share that falls off the quarter's beat and
// is held over the next beat (a chord tied across it: the bossa guitar's, the samba's). Flowing eighths are not:
// each ends at the next one. One tempo assumed (the first sung note's beat and place in the bar); -1: not known.
double syncopation(const std::vector<SungNote>& notes, const std::vector<HeardNote>& heard) {
  double t0 = 0, beat = 0;
  for (const SungNote& n : notes)
    if (n.inBar >= 0 && n.beatLen > 0.05f) {
      beat = n.beatLen, t0 = n.on - n.inBar * beat;
      break;
    }
  if (beat <= 0 || heard.size() < 16) return -1;
  int all = 0, tied = 0;
  double lastOn = -1e9;
  bool lastTied = false;
  std::vector<const HeardNote*> h;
  for (const HeardNote& x : heard) h.push_back(&x);
  std::sort(h.begin(), h.end(), [](const HeardNote* a, const HeardNote* b) { return a->on < b->on; });
  for (const HeardNote* x : h) {
    const double pos = (x->on - t0) / beat, fr = pos - std::floor(pos);
    const bool off = fr > 0.2 && fr < 0.8;
    const bool held = off && (x->off - t0) / beat > std::floor(pos) + 1.2;
    if (x->on - lastOn > 0.03) {  // (a chord's notes count once)
      ++all;
      lastOn = x->on;
      lastTied = false;
    }
    if (held && !lastTied) ++tied, lastTied = true;
  }
  return all > 0 ? double(tied) / all : -1;
}

void bump(LatamPlan* p, std::vector<std::pair<double, float>> pts) {
  if (pts.size() < 2) return;
  LatamPlan::Bump b;
  b.from = pts.front().first, b.to = pts.back().first;
  b.pts = std::move(pts);
  p->pitch.push_back(std::move(b));
}

}  // namespace

LatamManner latamByName(const std::string& asked) {
  std::string a = lowered(asked);
  a = a.substr(1, a.size() - 2);
  const auto& names = kLatamNames;  // (singer/manners/*.manner: names)
  for (const auto& [nm, k] : names)
    if (a == nm)
      for (const LatamManner& m : kManners)
        if (m.kind == k) return m;
  return LatamManner{};
}

LatamManner chooseLatam(LyricLang lang, const std::string& about, const std::vector<SungNote>& notes, const std::vector<HeardNote>& heard, std::string* why) {
  auto of = [](LatamKind k) {
    for (const LatamManner& m : kManners)
      if (m.kind == k) return m;
    return LatamManner{};
  };
  if (const char* asked = std::getenv("PJ_SINGER_MANNER"); asked && *asked && std::strcmp(asked, "auto")) {
    const LatamManner m = latamByName(asked);
    if (why && m.kind != LatamKind::kNone) *why = std::string("asked for (PJ_SINGER_MANNER=") + asked + ")";
    return m;  // (0, none, or another tradition's manner: not one of these)
  }
  const bool spanish = lang == LyricLang::kSpanish, brazil = lang == LyricLang::kPortuguese;
  if (!spanish && !brazil) return LatamManner{};
  const std::string text = lowered(about);
  auto say = [&](const char* lng, const char* w) {
    if (why) *why = std::string(lng) + " words, and \"" + w + "\" in the piece's title, names or file name";
  };
  if (brazil) {
    if (const char* w = found(text, {"bossa", "jobim", "gilberto", "ipanema", "vinicius", "vinícius", "nara leão", "corcovado", "desafinado", "insensatez",
                                     "chega de saudade", "garota de", "coisa mais linda"})) {
      say("Brazilian Portuguese", w);
      return of(LatamKind::kBossa);
    }
    if (const char* w = found(text, {"samba", " mpb ", "batucada", "pagode", "carnaval", "aquarela do brasil", "cartola", "noel rosa", "partido alto", "choro "})) {
      say("Brazilian Portuguese", w);
      return of(LatamKind::kSamba);
    }
    const double sync = syncopation(notes, heard);
    if (sync >= 0.2) {
      char b[160];
      std::snprintf(b, sizeof b, "Brazilian Portuguese words over a syncopated accompaniment (%.0f %% of its chords begin off the beat and are held over the next)", 100 * sync);
      if (why) *why = b;
      return of(LatamKind::kBossa);
    }
    return LatamManner{};
  }
  if (const char* w = found(text, {"tango", "gardel", "le pera", "milonga", "piazzolla", "arrabal", "buenos aires", "volver", "el día que me quieras", "el dia que me quieras",
                                   "mi buenos aires", "discépolo", "discepolo", "cambalache", "bandoneón", "bandoneon"})) {
    say("Spanish", w);
    return of(LatamKind::kTango);
  }
  if (const char* w = found(text, {"bolero", "bésame mucho", "besame mucho", "los panchos", "agustín lara", "agustin lara", "consuelo velázquez", "consuelo velazquez",
                                   "sabor a mí", "sabor a mi ", "contigo en la distancia", "solamente una vez", "quizás", "quizas"})) {
    say("Spanish", w);
    return of(LatamKind::kBolero);
  }
  if (const char* w = found(text, {"ranchera", "mariachi", "cielito lindo", "jalisco", "josé alfredo", "jose alfredo", "huapango", "méxico lindo", "mexico lindo",
                                   "la malagueña", "la malaguena", "el rey ", "corrido", "pedro infante", "jorge negrete", "lola beltrán", "lola beltran"})) {
    say("Spanish", w);
    return of(LatamKind::kRanchera);
  }
  if (const char* w = found(text, {"yaraví", "yaravi", "harawi", "triste andino"})) {
    say("Spanish", w);
    return of(LatamKind::kYaravi);
  }
  if (const char* w = found(text, {"huayno", "huayño", "huaino", "wayno", "huayñu", "valicha", "ojos azules", "andino", "andina", "carnavalito", "cusco", "cuzco", "ayacucho",
                                   "quechua", "cholita", "adiós pueblo", "adios pueblo"})) {
    say("Spanish", w);
    return of(LatamKind::kHuayno);
  }
  return LatamManner{};
}

float LatamPlan::pitchAt(double t) const {
  if (pitch.empty()) return 0;
  // (in time order by their beginnings, a few at most overlapping)
  auto it = std::upper_bound(pitch.begin(), pitch.end(), t, [](double x, const Bump& b) { return x < b.from; });
  float sum = 0;
  for (int back = 0; back < 4 && it != pitch.begin(); ++back) {
    --it;
    if (t > it->to) continue;
    const auto& p = it->pts;
    for (size_t k = 1; k < p.size(); ++k)
      if (t <= p[k].first) {
        const double span = p[k].first - p[k - 1].first;
        const double u = span > 1e-9 ? (t - p[k - 1].first) / span : 1.0;
        sum += float(p[k - 1].second + (p[k].second - p[k - 1].second) * std::clamp(u, 0.0, 1.0));
        break;
      }
  }
  return sum;
}

double LatamPlan::wantDb(double want, size_t i, double x) const {
  static const double kLevel = knob("PJ_LATAM_LEVEL", 1);
  double w = kLevel * m.levelDb + (1 + kLevel * (m.range - 1)) * want;
  if (i < db.size()) {
    const double s = std::sin(M_PI * std::clamp(x, 0.0, 1.0));
    w += kLevel * (db[i] + swellDb[i] * s * s);
  }
  return w;
}

void LatamPlan::vib(size_t i, double len, double* depth, double* delay, double* hz) const {
  static const double kVib = knob("PJ_LATAM_VIB", 1), kOwn = knob("PJ_SINGER_VIB", 30);
  if (kVib <= 0 || i >= vibX.size()) return;
  const double base = *depth > 0 ? *depth : kOwn;
  *depth = base * vibX[i];
  if (vibX[i] > 0) *delay = vibFrom[i] * len;
  *hz *= vibHz[i];
}

void planLatam(LatamPlan* plan, std::vector<SungNote>* notesIn, const std::vector<int>& first, const std::vector<float>& weight, uint32_t singer, bool woman) {
  std::vector<SungNote>& nt = *notesIn;
  const int n = int(nt.size());
  plan->clock.assign(size_t(n), 0.0f);
  plan->vibX.assign(size_t(n), 1.0f);
  plan->vibFrom.assign(size_t(n), 0.0f);
  plan->vibHz.assign(size_t(n), 1.0f);
  plan->db.assign(size_t(n), 0.0f);
  plan->swellDb.assign(size_t(n), 0.0f);
  plan->pitch.clear();
  plan->said.clear();
  if (n == 0 || !plan->on()) return;
  static const double kClock = knob("PJ_LATAM_CLOCK", 1), kGest = knob("PJ_LATAM_GESTURES", 1);
  static const bool kTrace = knob("PJ_LATAM_TRACE", 0) > 0;
  const LatamKind kind = plan->m.kind;
  const int phrases = int(first.size());
  auto endOf = [&](int k) { return k + 1 < phrases ? first[size_t(k + 1)] : n; };
  auto beatOf = [&](int i) { return nt[size_t(i)].beatLen > 0.05f ? double(nt[size_t(i)].beatLen) : 0.5; };
  std::vector<char> lastOf(size_t(n), 0), firstOf(size_t(n), 0);
  std::vector<int> phraseOf(size_t(n), 0);
  for (int k = 0; k < phrases; ++k) {
    const int a = first[size_t(k)], b = endOf(k);
    if (b <= a) continue;
    firstOf[size_t(a)] = 1, lastOf[size_t(b - 1)] = 1;
    for (int i = a; i < b; ++i) phraseOf[size_t(i)] = k;
  }
  // The clock. Each phrase its own draw (Stream::kSingerLatamClock by the singer and the phrase).
  std::vector<double> shift(size_t(n), 0.0);
  int late = 0, ahead = 0, behind = 0, hurried = 0, waited = 0;
  for (int k = 0; k < phrases; ++k) {
    const int a = first[size_t(k)], b = endOf(k), cnt = b - a;
    if (cnt <= 0) continue;
    Rng rng(streamSeed(Stream::kSingerLatamClock, singer, uint64_t(k)));
    const double u0 = rng.unit(), u1 = rng.unit(), u2 = rng.unit();
    const double beat = beatOf(a), span = nt[size_t(b - 1)].on - nt[size_t(a)].on;
    auto strong = [&](int i) { return nt[size_t(i)].beat >= 0.75f; };
    // (the fraseo's warp between the strong beats: a note at x of the way from one to the next sung at x^gamma of
    // it; under 1: late after the strong beat and hurried onto the next; over 1: hurried, then waiting. s0: how
    // late the first of the stretch begins itself. lag: everything behind by this.)
    auto warp = [&](double gamma, double s0, double lag, double most) {
      std::vector<int> anchor;
      for (int i = a; i < b; ++i)
        if (strong(i) || i == a) anchor.push_back(i);
      if (anchor.back() != b - 1 && nt[size_t(b - 1)].beat >= 0.5f) anchor.push_back(b - 1);
      for (size_t q = 0; q < anchor.size(); ++q) {
        const int s = anchor[q], e = q + 1 < anchor.size() ? anchor[q + 1] : b;
        const double from = q == 0 ? s0 : 0.0;
        shift[size_t(s)] = from + lag;
        if (e >= b) {  // (after the last strong beat: the phrase's tail, as written)
          for (int i = s + 1; i < b; ++i) shift[size_t(i)] = lag;
          break;
        }
        const double seg = nt[size_t(e)].on - nt[size_t(s)].on;
        for (int i = s + 1; i < e; ++i) {
          const double x = (nt[size_t(i)].on - nt[size_t(s)].on) / std::max(1e-6, seg);
          shift[size_t(i)] = lag + from * (1 - x) + std::clamp((std::pow(x, gamma) - x) * seg, -most, most);
        }
      }
    };
    switch (kind) {
      case LatamKind::kBossa: {
        if (cnt < 3 || span < 1.5 * beat) {  // (a word or two: a little behind)
          for (int i = a; i < b; ++i) shift[size_t(i)] = (0.06 + 0.08 * u1) * beat;
          ++behind;
        } else if (u0 < 0.45) {  // begun late and caught up
          const double d = std::min((0.22 + 0.16 * u1) * beat, 0.3 * span), by = (0.55 + 0.25 * u2) * span;
          for (int i = a; i < b; ++i) {
            const double x = (nt[size_t(i)].on - nt[size_t(a)].on) / by;
            shift[size_t(i)] = x < 1 ? d * std::pow(1 - x, 1.5) : 0.0;
          }
          ++late;
        } else if (u0 < 0.75) {  // carried ahead of the bar
          const double d = std::min((0.14 + 0.14 * u1) * beat, 0.2 * span), from = 0.3 + 0.2 * u2;
          for (int i = a; i < b; ++i) {
            const double x = ((nt[size_t(i)].on - nt[size_t(a)].on) / span - from) / (1 - from);
            shift[size_t(i)] = x > 0 ? -d * std::pow(x, 1.2) : 0.0;
          }
          ++ahead;
        } else {  // behind throughout, the last note nearly home
          const double d = (0.10 + 0.08 * u1) * beat;
          for (int i = a; i < b; ++i) shift[size_t(i)] = i == b - 1 ? 0.3 * d : d;
          ++behind;
        }
        break;
      }
      case LatamKind::kTango: {
        if (u0 < 0.6) {
          warp(0.62 + 0.18 * u1, strong(a) ? (0.12 + 0.16 * u2) * beat : (0.05 + 0.1 * u2) * beat, 0, 0.2);
          ++late;
        } else if (u0 < 0.85) {
          warp(1.25 + 0.2 * u1, 0, 0, 0.16);
          ++hurried;
        } else {
          ++waited;  // (as written: the phrase said plainly)
        }
        break;
      }
      case LatamKind::kBolero:
        warp(0.82 + 0.1 * u1, (0.03 + 0.05 * u2) * beat, (0.04 + 0.04 * u0) * beat, 0.08);
        ++behind;
        break;
      case LatamKind::kYaravi:
        // (a slow song's beat is long: the lag by a beat of 0.7 s at most)
        warp(0.86 + 0.08 * u1, (0.03 + 0.05 * u2) * std::min(beat, 0.7), (0.04 + 0.04 * u0) * std::min(beat, 0.7), 0.07);
        ++behind;
        break;
      case LatamKind::kRanchera: {
        // (the phrase's highest long note waited for)
        int top = -1;
        for (int i = a + 1; i < b; ++i)
          if (nt[size_t(i)].off - nt[size_t(i)].on >= 1.2 * beat && (top < 0 || nt[size_t(i)].key > nt[size_t(top)].key)) top = i;
        if (top > 0) shift[size_t(top)] = (0.05 + 0.06 * u1) * beat, ++waited;
        break;
      }
      case LatamKind::kSamba: {
        // (the sixteenths as the shaker and the tamborim have them, EthnicBeats.md: the second late and the third
        // early, squeezed together, the fourth ahead into the beat; an off-beat eighth ahead)
        for (int i = a; i < b; ++i) {
          const SungNote& s = nt[size_t(i)];
          if (s.inBar < 0) continue;
          const double fr = s.inBar - std::floor(s.inBar);
          const int six = int(std::lround(fr * 4)) % 4;
          if (std::fabs(fr * 4 - std::lround(fr * 4)) > 0.2) continue;
          shift[size_t(i)] = sambaPlace(six) * beat;
          hurried += six >= 2;
        }
        break;
      }
      default:
        break;  // (the huayno: in time)
    }
  }
  // (the written order kept: no note closer to the one before than 0.55 of its written distance, none before
  // the end of the phrase before it)
  for (int i = 0; i < n; ++i) shift[size_t(i)] *= kClock;
  std::vector<double> on(shift.size(), 0.0), off(shift.size(), 0.0);
  for (int i = 0; i < n; ++i) {
    on[size_t(i)] = nt[size_t(i)].on + shift[size_t(i)];
    if (i > 0) {
      const double gap = nt[size_t(i)].on - nt[size_t(i - 1)].on;
      on[size_t(i)] = std::max(on[size_t(i)], on[size_t(i - 1)] + std::max(0.05, 0.55 * gap));
      if (firstOf[size_t(i)]) on[size_t(i)] = std::max(on[size_t(i)], nt[size_t(i - 1)].off + 0.05);
    }
    on[size_t(i)] = std::max(on[size_t(i)], 0.0);
  }
  for (int i = 0; i < n; ++i) {
    const SungNote& s = nt[size_t(i)];
    const bool joined = i + 1 < n && nt[size_t(i + 1)].on - s.off < 0.05;
    double end = joined ? on[size_t(i + 1)] - std::max(0.0, nt[size_t(i + 1)].on - s.off) : s.off + std::max(0.0, on[size_t(i)] - s.on);
    if (i + 1 < n) end = std::min(end, on[size_t(i + 1)]);
    // (bossa nova: a phrase's long last note is not held to its written end: what it has over a beat and a
    // half is halved)
    if (kind == LatamKind::kBossa && lastOf[size_t(i)] && kClock > 0) {
      const double len = end - on[size_t(i)], keep = 1.5 * beatOf(i);
      if (len > keep) end = on[size_t(i)] + keep + 0.5 * (len - keep);
    }
    off[size_t(i)] = std::max(end, on[size_t(i)] + 0.03);
  }
  double sum = 0, most = 0;
  for (int i = 0; i < n; ++i) {
    const double d = on[size_t(i)] - nt[size_t(i)].on;
    plan->clock[size_t(i)] = float(d);
    sum += std::fabs(d), most = std::max(most, std::fabs(d));
    nt[size_t(i)].on = on[size_t(i)], nt[size_t(i)].off = off[size_t(i)];
  }
  // The vibrato, the level and the pitch's gestures, on the times as sung. The melody's own steps (a huayno's
  // five notes): the pitch classes the part has.
  bool has[12] = {};
  for (const SungNote& s : nt) has[((s.key % 12) + 12) % 12] = true;
  auto stepUp = [&](int key) {
    for (int d = 1; d <= 5; ++d)
      if (has[(((key + d) % 12) + 12) % 12]) return d >= 2 ? d : 2;
    return 3;
  };
  auto stepDown = [&](int key) {
    for (int d = 1; d <= 5; ++d)
      if (has[(((key - d) % 12) + 12) % 12]) return d >= 2 ? d : 2;
    return 3;
  };
  int portamenti = 0, scoops = 0, flips = 0, falls = 0, graces = 0, withVib = 0;
  double phraseDb = 0;
  for (int i = 0; i < n; ++i) {
    const SungNote& s = nt[size_t(i)];
    const double len = s.off - s.on, beat = beatOf(i);
    const bool last = lastOf[size_t(i)], begins = firstOf[size_t(i)];
    const bool joinedNext = i + 1 < n && !last && nt[size_t(i + 1)].on - s.off < 0.08;
    const int toNext = joinedNext ? nt[size_t(i + 1)].key - s.key : 0;
    const float w = size_t(i) < weight.size() ? weight[size_t(i)] : 0.4f;
    Rng rng(streamSeed(Stream::kSingerLatamNote, singer, uint64_t(i)));
    const double v0 = rng.unit(), v1 = rng.unit(), g0 = rng.unit(), g1 = rng.unit(), g2 = rng.unit();
    float& vx = plan->vibX[size_t(i)];
    float& vf = plan->vibFrom[size_t(i)];
    float& vh = plan->vibHz[size_t(i)];
    float& db = plan->db[size_t(i)];
    float& sw = plan->swellDb[size_t(i)];
    // (the phrase's own height: the middle of its keys)
    const int k = phraseOf[size_t(i)], a = first[size_t(k)], b = endOf(k);
    double mid = 0;
    int top = a;
    for (int q = a; q < b; ++q) {
      mid += nt[size_t(q)].key;
      if (nt[size_t(q)].key > nt[size_t(top)].key) top = q;
    }
    mid /= std::max(1, b - a);
    const double place = b - a > 1 ? double(i - a) / (b - a - 1) : 0.5;  // (0 .. 1 through the phrase's notes)
    auto porta = [&](double ms, double share, double chance, int least, int mostSt) {
      if (!joinedNext || std::abs(toNext) < least || std::abs(toNext) > mostSt || len < 0.28 || g0 >= chance * kGest) return;
      const double t = std::min(1e-3 * ms, 0.4 * len), cents = 100.0 * toNext;
      const SungNote& nx = nt[size_t(i + 1)];
      static const double kOnce = knob("PJ_LATAM_PORTA_ONCE", 1), kLeadM = knob("PJ_LATAM_PORTA_LEAD", 0.03), kTailM = knob("PJ_LATAM_PORTA_TAIL", 0.03),
                          kLeadW = knob("PJ_LATAM_PORTA_LEAD_W", 0.07), kTailW = knob("PJ_LATAM_PORTA_TAIL_W", -0.02);
      const double kLead = woman ? kLeadW : kLeadM, kTail = woman ? kTailW : kTailM;
      if (kOnce > 0) {
        // (one slide: the pitch line under it makes the step itself, in the consonant or over a melisma's 100 ms, so the
        // lean towards the next note is let go as that step is made, from PJ_LATAM_PORTA_LEAD, s, before the next note
        // to PJ_LATAM_PORTA_TAIL after its beginning (_W: the women's, whose line has made its step before the note:
        // measured, each of three men and three women best at their own). Before (PJ_LATAM_PORTA_ONCE=0) the line was taken for a jump: the
        // next note was begun short on top of the glide, and the pitch went past it, back 100 to 350 cents, and up again.)
        bump(plan, {{s.off - kLead - t, 0.0f}, {s.off - kLead - 0.5 * t, float(0.25 * share * cents)}, {s.off - kLead, float(share * cents)}, {nx.on + std::min(kTail, 0.3 * (nx.off - nx.on)), 0.0f}});
      } else {
        bump(plan, {{s.off - t, 0.0f}, {s.off - 0.5 * t, float(0.25 * share * cents)}, {s.off, float(share * cents)}});
        // (the next note begun short of its pitch by the rest, and home in 70 ms)
        bump(plan, {{s.off + 1e-4, float(-(1 - share) * cents)}, {nx.on + std::min(0.07, 0.3 * (nx.off - nx.on)), 0.0f}});
      }
      ++portamenti;
    };
    auto scoop = [&](double cents, double ms, double chance) {
      if (len < 0.3 || g1 >= chance * kGest) return;
      // (not onto a note a portamento leads into)
      if (!plan->pitch.empty() && plan->pitch.back().to > s.on - 0.02) return;
      const double t = std::min(1e-3 * ms, 0.35 * len);
      bump(plan, {{s.on - 0.08, float(-cents)}, {s.on + 0.15 * t, float(-cents)}, {s.on + t, 0.0f}});
      ++scoops;
    };
    auto flip = [&](double cents, double ms, double chance, double least = 0.3) {  // the break upward at the note's end
      if (len < least || g2 >= chance * kGest) return false;
      const double t = 1e-3 * ms;
      bump(plan, {{s.off - t - 0.025, 0.0f}, {s.off - t, float(cents)}, {s.off, float(0.9 * cents)}});
      ++flips;
      return true;
    };
    auto fall = [&](double cents, double ms, double chance) {  // the fall at the note's end
      if (len < 0.33 || g2 >= chance * kGest) return;
      const double t = std::min(1e-3 * ms, 0.4 * len);
      bump(plan, {{s.off - t, 0.0f}, {s.off - 0.3 * t, float(-0.6 * cents)}, {s.off, float(-cents)}});
      ++falls;
    };
    auto grace = [&](double cents, double ms, double chance) {  // begun on the note above
      if (len < 0.2 || g1 >= chance * kGest) return;
      if (!plan->pitch.empty() && plan->pitch.back().to > s.on - 0.02) return;
      const double t = 1e-3 * ms;
      bump(plan, {{s.on - 0.08, float(cents)}, {s.on + 0.6 * t, float(cents)}, {s.on + t, 0.0f}});
      ++graces;
    };
    switch (kind) {
      case LatamKind::kBossa:
        // (no vibrato; a trace late in some phrases' long last note)
        vx = last && len >= 0.9 && v0 < 0.55 ? 0.3f : 0.0f;
        vf = 0.65f;
        vh = 0.95f;
        break;
      case LatamKind::kSamba:
        vx = len >= 0.7 ? (last ? 0.6f : 0.5f) : 0.0f;
        vf = last ? 0.4f : 0.5f;
        // (the syncopation crisp: an off-beat syllable that leads to a longer note is pushed)
        if (s.beat >= 0 && s.beat <= 0.25f && i + 1 < n && nt[size_t(i + 1)].off - nt[size_t(i + 1)].on > 1.3 * len) db = 1.5f;
        if (s.beat >= 0 && s.beat <= 0.25f && len >= 0.8 * beat) db = 1.5f;  // (or is itself held over the beat)
        break;
      case LatamKind::kBolero:
        vx = len >= 0.55 ? (last ? 1.0f : 0.9f) : 0.0f;
        vf = float(std::min(last ? 0.3 : 0.35, 0.6 / std::max(0.1, len)));
        vh = 0.95f;
        db = float((begins ? -1.5 : 0.0) + (i == top && b - a > 2 ? 1.0 : 0.0) + (last ? -1.0 : 0.0));
        porta(140, 0.6, 0.45, 2, 9);
        if (begins) scoop(80, 120, 0.6);
        break;
      case LatamKind::kRanchera:
        vx = len >= 0.45 ? 1.35f : 0.0f;
        vf = 0.15f;
        vh = 1.04f;
        db = float(std::clamp(0.3 * (s.key - mid), -1.0, 3.0));
        if (len >= 0.8) sw = float(std::min(3.5, 2.0 + 1.5 * (len - 0.8)));
        // (the cry into a weighted long note, from below; the break upward at the end of a long note that
        // falls to a lower one or ends its phrase: the quiebre)
        if (w >= 0.5f && len >= 0.5) scoop(180, 110, 0.5);
        if (len >= 0.7 && (toNext < 0 || last)) flip(100.0 * std::clamp(stepUp(s.key), 2, 4), 60, 0.45);
        porta(120, 0.55, 0.3, 3, 9);
        break;
      case LatamKind::kTango: {
        // (a quick vibrato on the phrases' last notes; a held note inside a phrase a smaller one, late)
        vx = last && len >= 0.45 ? 0.85f : len >= 0.7 ? 0.6f : 0.0f;
        vf = last ? 0.2f : 0.4f;
        vh = 1.15f;
        // (the drama: each phrase its own level against the last, by turns; within it the strong beats' weighted
        // syllables declaimed, the others under them; a long last note swells and is cut, a short one falls away)
        if (begins) {
          Rng pr(streamSeed(Stream::kSingerLatamPhrase, singer, uint64_t(k)));
          const double mag = 1.5 + 2.5 * pr.unit();
          phraseDb = phraseDb > 0 ? -mag : mag;
          if (k == 0) phraseDb = -0.5 * mag;  // (the song begins said quietly)
        }
        db = float(phraseDb + (s.beat >= 0.75f && w >= 0.5f ? 2.0 : s.beat >= 0 && s.beat < 0.5f ? -1.0 : 0.0) + 0.25 * std::clamp(s.key - mid, -4.0, 6.0));
        if (last) {
          if (len >= 0.8) sw = 2.0f;
          else db -= 2.0f;
        }
        porta(100, 0.6, toNext < 0 ? 0.55 : 0.35, 2, 12);
        if (s.beat >= 0.75f && w >= 0.5f) scoop(120, 80, 0.35);  // (the arrastre onto a strong beat)
        break;
      }
      case LatamKind::kHuayno: {
        // (straight, or a fast narrow vibrato)
        const bool straight = !last && v0 < 0.5;
        vx = len >= 0.35 && !straight ? (last ? 0.45f : 0.4f) : 0.0f;
        vf = 0.1f;
        vh = 1.22f;
        db = float((s.beat >= 0.99f ? 1.0 : 0.0) + (last ? -1.5 : 0.0));
        // (the voice's break upward to the melody's next step before a lower note; a grace from the step above
        // on a weighted note; the fall to the step below at a phrase's end)
        // (a line's end inside a phrase: a note of a beat or more before a shorter one)
        const bool lineEnd = !last && i + 1 < n && len >= 0.9 * beat && nt[size_t(i + 1)].off - nt[size_t(i + 1)].on < 0.7 * len;
        bool flipped = false;
        if (last) fall(100.0 * std::clamp(stepDown(s.key), 2, 4), 130, 0.75);
        else if (lineEnd) fall(100.0 * std::clamp(stepDown(s.key), 2, 4), 110, 0.45);
        else if (toNext < 0) flipped = flip(100.0 * std::clamp(stepUp(s.key), 2, 5), 55, 0.4, 0.24);
        if (!flipped && w >= 0.5f && !begins) grace(100.0 * std::clamp(stepUp(s.key), 2, 4), 45, 0.35);
        break;
      }
      case LatamKind::kYaravi:
        vx = len >= 0.6 ? 0.6f : 0.0f;
        vf = 0.35f;
        vh = 1.1f;
        // (the phrase rises to its middle and sinks to its end)
        db = float(1.5 * std::sin(M_PI * std::min(1.0, place / 0.8)) - 3.0 * std::pow(place, 2.0));
        porta(150, 0.6, toNext < 0 ? 0.5 : 0.25, 2, 9);
        if (last) fall(100.0 * std::clamp(stepDown(s.key), 2, 4), 220, 0.7);
        break;
      default:
        break;
    }
    (void)v1;
    withVib += vx > 0;
    if (kTrace)
      std::fprintf(stderr, "latam note %d: %.3f s (%+.0f ms) len %.2f key %d beat %.2f \"%s\"%s%s vib x%.2f from %.2f, %+.1f dB swell %.1f\n", i, s.on, 1e3 * plan->clock[size_t(i)],
                   len, s.key, s.beat, s.lyric.c_str(), begins ? " [first]" : "", last ? " [last]" : "", vx, vf, db, sw);
  }
  std::sort(plan->pitch.begin(), plan->pitch.end(), [](const LatamPlan::Bump& x, const LatamPlan::Bump& y) { return x.from < y.from; });
  if (kTrace)
    for (const LatamPlan::Bump& b : plan->pitch) {
      float peak = 0;
      double at = b.from;
      for (const auto& [t, c] : b.pts)
        if (std::fabs(c) > std::fabs(peak)) peak = c, at = t;
      std::fprintf(stderr, "latam pitch: %.3f .. %.3f s, %+.0f cents at %.3f s\n", b.from, b.to, peak, at);
    }
  char buf[400];
  std::snprintf(buf, sizeof buf, "%d phrases: %d begun late, %d ahead, %d behind, %d hurried, %d waited or plain; the notes moved %.0f ms on average, %.0f ms at most; "
                                 "a vibrato on %d of %d notes; %d portamenti, %d scoops, %d breaks upward, %d falls, %d graces",
                phrases, late, ahead, behind, hurried, waited, 1e3 * sum / n, 1e3 * most, withVib, n, portamenti, scoops, flips, falls, graces);
  plan->said = buf;
}

void latamLine(const LatamPlan& plan, const std::vector<SungNote>& notes, const std::vector<int>& first, SingLine* line) {
  static const double kAir = knob("PJ_LATAM_AIR", 1);
  if (!plan.on() || plan.m.air * kAir <= 0 || notes.empty()) return;
  const int n = int(notes.size());
  for (size_t k = 0; k < first.size(); ++k) {
    const int a = first[k], b = k + 1 < first.size() ? first[k + 1] : n;
    if (b <= a) continue;
    LineGesture g;
    g.row = LineRow::kAir;
    g.from = notes[size_t(a)].on - 0.15, g.to = notes[size_t(b - 1)].off;
    g.target = float(std::min(1.0, plan.m.air * kAir));
    g.alpha = 0.7f, g.prep = 0, g.edge = 0.03f, g.origin = Origin::kConvention, g.ref = a;
    line->add(g);
    LineJump j;
    j.row = LineRow::kAir, j.at = notes[size_t(a)].on - 0.15, j.value = g.target, j.origin = Origin::kConvention, j.ref = a;
    line->add(j);
  }
}

}  // namespace pajupilli
