#include "organplan.h"

#include "knob.h"
#include "organ.h"
#include "vmath.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>

namespace pajupilli {

namespace {

const char* const kLevelName[8] = {"ppp", "pp", "p", "mp", "mf", "f", "ff", "fff"};

// Each division's ladder: its stops at each level (0 ppp .. 7 fff), from its
// own stops only (the user's disposition, research/church_organ.md §6) and no
// couplers between the manuals: each line its own colour and character.
const char* const kMainHW[8] = {
    "rohrflote8", "rohrflote8", "fluteharm8", "principal8,rohrflote8", "principal8,fluteharm8,octave4",
    "principal8,octave4,superoctave2,mixtur5",
    "principal16,principal8,octave4,quinte223,superoctave2,mixtur5,cymbel3,trompete8",
    "principal16,principal8,fluteharm8,rohrflote8,octave4,quinte223,superoctave2,mixtur5,cymbel3,trompete16,trompete8"};
const char* const kMainSW[8] = {
    "gedackt8", "gamba8,celeste8", "gedackt8,flute4", "gedackt8,flute4,nasard223", "gedackt8,gamba8,flute4,waldflote2",
    "gedackt8,flute4,nasard223,waldflote2,terz135",
    "bourdon16,gedackt8,flute4,waldflote2,trompette8,oboe8",
    "bourdon16,gedackt8,flute4,waldflote2,fagott16,trompette8,oboe8,clairon4"};
const double kSwellOf[8] = {0.25, 0.5, 0.8, 1, 1, 1, 1, 1};  // (the swell box's opening at each level)
const char* const kMainPos[8] = {
    "rohrgedackt8", "rohrgedackt8", "rohrgedackt8,gedacktflote4", "rohrgedackt8,posoctave4",
    "rohrgedackt8,posoctave4,gedacktflote4", "rohrgedackt8,gedacktflote4,sesquialtera",
    "rohrgedackt8,posoctave4,cromorne8", "rohrgedackt8,posoctave4,gedacktflote4,sesquialtera,cromorne8"};
const char* const kMainPed[8] = {
    "subbass16", "subbass16,gedacktbass8", "subbass16,gedacktbass8", "subbass16,octavbass8", "subbass16,violonbass16,octavbass8,choralbass4",
    "principalbass16,octavbass8,choralbass4,posaune16",  // (f: the organo pleno's pedal)
    "principalbass16,subbass16,violonbass16,octavbass8,choralbass4,pedmixtur4,posaune16",
    "principalbass16,subbass16,violonbass16,octavbass8,choralbass4,pedmixtur4,posaune16,pedtrompete8,untersatz32"};
// After Janakkala (Organ.md): the same eight levels from its own stops; the Pedal's reeds from f.
const char* const kJanHW[8] = {
    "j_hw_rohrflot8", "j_hw_rohrflot8", "j_hw_rohrflot8,j_hw_flot4", "j_hw_principal8,j_hw_rohrflot8",
    "j_hw_principal8,j_hw_octav4,j_hw_flot4", "j_hw_principal8,j_hw_octav4,j_hw_octav2,j_hw_mixtur5",
    "j_hw_quintadena16,j_hw_principal8,j_hw_octav4,j_hw_nassat3,j_hw_octav2,j_hw_mixtur5,j_hw_cimbel3,j_hw_trommet8",
    "j_hw_quintadena16,j_hw_principal8,j_hw_rohrflot8,j_hw_octav4,j_hw_nassat3,j_hw_octav2,j_hw_mixtur5,j_hw_cimbel3,j_hw_trommet16,j_hw_trommet8"};
const char* const kJanSW[8] = {
    "j_bw_gedackt8", "j_bw_querflot8", "j_bw_gedackt8,j_bw_gedacktflot4", "j_bw_querflot8,j_bw_gedacktflot4",
    "j_bw_gedackt8,j_bw_gedacktflot4,j_bw_octav2", "j_bw_gedackt8,j_bw_gedacktflot4,j_bw_octav2,j_bw_tertia",
    "j_bw_gedackt8,j_bw_gedacktflot4,j_bw_octav2,j_bw_sedetz1,j_bw_scharff3,j_bw_krumphorn8",
    "j_bw_gedackt8,j_bw_gedacktflot4,j_bw_octav2,j_bw_sedetz1,j_bw_scharff3,j_bw_krumphorn8,j_bw_schalmey4"};
const char* const kJanPos[8] = {
    "j_rp_gedackt8", "j_rp_quintadena8", "j_rp_gedackt8,j_rp_rohrflot4", "j_rp_principal8,j_rp_gedackt8",
    "j_rp_principal8,j_rp_octav4,j_rp_rohrflot4", "j_rp_gedackt8,j_rp_rohrflot4,j_rp_sesquialter",
    "j_rp_principal8,j_rp_octav4,j_rp_waltflot2,j_rp_scharff4,j_rp_trechterregal8",
    "j_rp_principal8,j_rp_gedackt8,j_rp_octav4,j_rp_rohrflot4,j_rp_waltflot2,j_rp_sieflot113,j_rp_sesquialter,j_rp_scharff4,j_rp_dulcian16,j_rp_trechterregal8"};
const char* const kJanPed[8] = {
    "j_p_subbass16", "j_p_subbass16", "j_p_subbass16,j_p_octav8", "j_p_subbass16,j_p_octav8", "j_p_subbass16,j_p_octav8,j_p_octav4",
    "j_p_principal16,j_p_octav8,j_p_octav4,j_p_posaun16", "j_p_principal16,j_p_subbass16,j_p_octav8,j_p_octav4,j_p_mixtur4,j_p_posaun16",
    "j_p_principal16,j_p_subbass16,j_p_octav8,j_p_octav4,j_p_nachthorn2,j_p_mixtur4,j_p_posaun16,j_p_dulcian16,j_p_trommet8"};
// What a manual brings when coupled to another at ff and fff: its principal chorus (its Principal, Octaves and
// Mixtur or Scharf, a flue 8' under it), for weight and brilliance; not its solo colours (the Cromorne, the
// Oboe, the Regal, the Krummhorn, the Sesquialtera, the Nasard and Terz) nor a manual 16', which stacked on
// the Hauptwerk's plenum sounded nasal and thick (the owner, 2026-12-18, of the first Koppel demos: "aesthetically
// it isn't a great experience"); no second 8' of another family beside its principal (a unison doubling muddies a
// polyphonic plenum: the owner's registration guide, 2026-12-18), the Brustwerk's Gedackt its only 8'; the reed
// capping the chorus at fff. [division: HW, SW, Pos][0 ff, 1 fff]
const char* const kMainCouple[3][2] = {
    {"principal8,octave4,superoctave2,mixtur5", "principal8,octave4,superoctave2,mixtur5,trompete8"},
    {"swprincipal8,swoctave4,pleinjeu4", "swprincipal8,swoctave4,pleinjeu4,trompette8"},
    {"posprincipal8,posoctave4,posoctave2,scharf4", "posprincipal8,posoctave4,posoctave2,scharf4"}};
const char* const kJanCouple[3][2] = {
    {"j_hw_principal8,j_hw_octav4,j_hw_octav2,j_hw_mixtur5", "j_hw_principal8,j_hw_octav4,j_hw_octav2,j_hw_mixtur5,j_hw_trommet8"},
    {"j_bw_gedackt8,j_bw_gedacktflot4,j_bw_octav2,j_bw_scharff3", "j_bw_gedackt8,j_bw_gedacktflot4,j_bw_octav2,j_bw_sedetz1,j_bw_scharff3"},
    {"j_rp_principal8,j_rp_octav4,j_rp_waltflot2,j_rp_scharff4", "j_rp_principal8,j_rp_octav4,j_rp_waltflot2,j_rp_scharff4"}};
const char* coupledChorus(int div, int level) { return (organDisposition() == 1 ? kJanCouple : kMainCouple)[div][level >= 7 ? 1 : 0]; }
// (the Hauptwerk's mp and mf built as a principal chorus, 8' + 4', then 8' + 4' + 2', no second 8' of a flute beside
// the principal (the owner's guides, 2026-12-18: "avoid doubling two stops of the same pitch ... in Baroque
// polyphony, as it muddies articulation"; BWV 582's first variations "Principals 8' + 4'", then "a crisp 8' + 4' +
// 2' chorus"). PJ_ORGAN_CHORUS_LADDER 0: the flutes doubling as before.)
const char* const kMainHWChorus[8] = {kMainHW[0], kMainHW[1], kMainHW[2], "principal8,octave4", "principal8,octave4,superoctave2",
                                      kMainHW[5], kMainHW[6], kMainHW[7]};
const char* const kJanHWChorus[8] = {kJanHW[0], kJanHW[1], kJanHW[2], "j_hw_principal8,j_hw_octav4", "j_hw_principal8,j_hw_octav4,j_hw_octav2",
                                     kJanHW[5], kJanHW[6], kJanHW[7]};
const char* const* ladderHW() {
  static const bool kChorus = knob("PJ_ORGAN_CHORUS_LADDER", 1) != 0;
  return organDisposition() == 1 ? (kChorus ? kJanHWChorus : kJanHW) : (kChorus ? kMainHWChorus : kMainHW);
}
const char* const* ladderSW() { return organDisposition() == 1 ? kJanSW : kMainSW; }
const char* const* ladderPos() { return organDisposition() == 1 ? kJanPos : kMainPos; }
const char* const* ladderPed() { return organDisposition() == 1 ? kJanPed : kMainPed; }
// (a busy pedal line: its slow speakers left out (the owner, 2026-12-17: "when bass is very active, then it is not
// a good idea to take registration where there is a long start of the sound (like in bassoon16)"). Measured at C2,
// to -3 dB of the steady tone: the open 16' ~215 ms (the Principal, the Violon), the Untersatz 32' ~150, the Subbass
// 16' ~135; the 16' and 32' reeds' tone forming slowly. Busy: a section (the plan's part) whose pedal plays
// PJ_ORGAN_PEDAL_BUSY (2.5) notes a second or more in a third or more of its phrases with the pedal, drawn so for
// the whole section, as an organist registers it once; their 16' then the Subbass's. PJ_ORGAN_PEDAL_BUSY 0: as before.)
double pedalBusyRate() { static const double k = knob("PJ_ORGAN_PEDAL_BUSY", 2.5); return k; }
std::string pedalFor(int level, bool busy) {
  const std::string all = ladderPed()[level];
  if (!busy) return all;
  static const char* const kSlow[] = {"principalbass16", "violonbass16", "untersatz32", "posaune16", "contraposaune32",
                                      "j_p_principal16", "j_p_posaun16", "j_p_dulcian16"};
  std::string out;
  bool sixteen = false;
  for (size_t at = 0; at <= all.size();) {
    const size_t e = std::min(all.find(',', at), all.size());
    const std::string t = all.substr(at, e - at);
    at = e + 1;
    bool slow = false;
    for (const char* k : kSlow) slow |= t == k;
    if (slow || t.empty()) continue;
    sixteen |= t == "subbass16" || t == "j_p_subbass16";
    out += (out.empty() ? "" : ",") + t;
  }
  if (!sixteen) out = std::string(organDisposition() == 1 ? "j_p_subbass16" : "subbass16") + (out.empty() ? "" : ",") + out;
  return out;
}
const char* divName(int d) {
  static const char* const kMain[4] = {"Hauptwerk", "Schwellwerk", "Positiv", "Pedal"}, *const kJan[4] = {"Hauptwerk", "Brustwerk", "Rückpositiv", "Pedal"};
  return (organDisposition() == 1 ? kJan : kMain)[d];
}

struct TrackStats {
  int track = 0, n = 0, lo = 127, hi = 0, poly = 0;
  double mean = 0, overPedal = 0;  // (the share of its notes above the pedal's compass)
  double twoShare = 0;             // (the share of its time with two notes or more held)
};

}  // namespace

std::string organRegistration(int level, int handsOn, bool pedal) {
  level = std::clamp(level, 0, 7);
  std::string r = handsOn == 2 ? ladderPos()[level] : handsOn == 1 ? ladderSW()[level] : ladderHW()[level];
  if (pedal) r += std::string(",") + ladderPed()[level];
  return r;
}

ZoneRegistration organZoneRegistration(int level) {
  level = std::clamp(level, 0, 7);
  ZoneRegistration z;
  z.rightHand = level <= 2 ? 2 : 0;
  z.stops = std::string(z.rightHand == 2 ? ladderPos()[level] : ladderHW()[level]) + "," + ladderSW()[level] + "," + ladderPed()[level];
  z.swell = kSwellOf[level];
  return z;
}

namespace {

// The ticks covered by a set of notes: merged spans.
std::vector<std::pair<long, long>> spansOf(std::vector<std::pair<long, long>> iv) {
  std::sort(iv.begin(), iv.end());
  std::vector<std::pair<long, long>> out;
  for (auto& s : iv) {
    if (s.second <= s.first) continue;
    if (!out.empty() && s.first <= out.back().second) out.back().second = std::max(out.back().second, s.second);
    else out.push_back(s);
  }
  return out;
}

long lengthOf(const std::vector<std::pair<long, long>>& spans, long a = 0, long b = -1) {
  long sum = 0;
  for (auto& s : spans) {
    const long x = std::max(a, s.first), y = b < 0 ? s.second : std::min(b, s.second);
    if (y > x) sum += y - x;
  }
  return sum;
}

// The continuo's plan (src/organplan.h).
OrganPlan planContinuo(const std::vector<OrganNote>& notes, int tpq, long barTicks, const OrganCompany& company) {
  OrganPlan plan;
  plan.pedalDetached = true;
  const bool jan = organDisposition() == 1;
  // Baroque continuo positive registration (PJ_ORGAN_CONTINUO_POS=1, OrchestraReview Together p.1606):
  // Bach's cantata/oratorio continuo plays a chamber positive (Gedackt 8', gentle Flute 4' at most
  // in tuttis) rather than a festive 8'+4'+2'+Principal church tutti; 0 restores stage-only check.
  static const bool kContPos = knob("PJ_ORGAN_CONTINUO_POS", 1) > 0;
  const bool positive = kContPos || (company.stage != "church" && company.stage != "concert");
  // The organ's pedal line, if it has its own track: the lowest, one voice, within the compass.
  std::map<int, TrackStats> st;
  for (const OrganNote& n : notes) {
    TrackStats& s = st[n.track];
    s.track = n.track;
    ++s.n;
    s.mean += n.pitch;
    s.overPedal += n.pitch > 67;
    s.lo = std::min(s.lo, n.pitch);
  }
  int pedal = -1;
  if (st.size() >= 2) {
    const TrackStats* low = nullptr;
    for (auto& [t, s] : st) {
      s.mean /= s.n;
      s.overPedal /= s.n;
      if (!low || s.mean < low->mean) low = &s;
    }
    std::vector<std::pair<long, long>> iv;
    long sum = 0;
    for (const OrganNote& n : notes)
      if (n.track == low->track) iv.push_back({n.on, n.off}), sum += n.off - n.on;
    const bool oneVoice = sum < 1.15 * lengthOf(spansOf(iv));
    if (low->overPedal < 0.05 && low->lo >= 24 && oneVoice) pedal = low->track;
  }
  // The lines around it, and the general pauses (everyone silent a beat: a movement's end).
  std::map<int, std::vector<std::pair<long, long>>> lines;  // line -> its spans
  std::map<int, int> kindOf;
  std::vector<std::pair<long, long>> all;
  long end = 0;
  for (const OrganCompanyNote& n : company.notes) {
    lines[n.line].push_back({n.on, n.off});
    kindOf[n.line] = n.kind;
    all.push_back({n.on, n.off});
    end = std::max(end, n.off);
  }
  for (const OrganNote& n : notes) all.push_back({n.on, n.off}), end = std::max(end, n.off);
  for (auto& [l, iv] : lines) iv = spansOf(iv);
  all = spansOf(all);
  std::set<long> pauseEnds;
  for (size_t i = 1; i < all.size(); ++i)
    if (all[i].first - all[i - 1].second >= tpq) pauseEnds.insert(all[i].first);
  // Windows of two bars (a movement's first beginning where its pause ends): who plays in each.
  struct Win {
    long at, to;
    bool fresh;  // (after a general pause)
    double sounding = 0;  // the others' lines sounding, on average
    int choir = 0;        // the choir's lines singing
    bool festive = false, organ = false;
    int level = 0;
    bool ped = false;
  };
  std::vector<Win> win;
  {
    std::vector<long> cuts = {0};
    for (long p : pauseEnds) cuts.push_back(p);
    cuts.push_back(end);
    for (size_t c = 0; c + 1 < cuts.size(); ++c)
      for (long t = cuts[c]; t < cuts[c + 1]; t += 2 * barTicks) {
        const long to = std::min(t + 2 * barTicks, cuts[c + 1]);
        if (to - t < barTicks && t > cuts[c]) {  // (a short tail joins the window before)
          win.back().to = to;
          break;
        }
        win.push_back({t, to, t == cuts[c] && c > 0});
      }
  }
  std::vector<std::pair<long, long>> organSpans;
  for (const OrganNote& n : notes) organSpans.push_back({n.on, n.off});
  organSpans = spansOf(organSpans);
  for (Win& w : win) {
    const double len = double(std::max(1L, w.to - w.at));
    double brass = 0;
    bool timp = false;
    for (auto& [l, iv] : lines) {
      const double share = lengthOf(iv, w.at, w.to) / len;
      w.sounding += share;
      if (kindOf[l] == 1) brass += share;
      if (kindOf[l] == 2 && share > 0.02) timp = true;
      if (kindOf[l] == 3 && share > 0.3) ++w.choir;
    }
    w.organ = lengthOf(organSpans, w.at, w.to) > 0;
    const bool full = w.sounding >= 8 || w.choir >= 3;
    w.festive = (timp || brass >= 1.5) && w.sounding >= 6;  // (two trumpets: one "brass" line may be a soloist on a trombone's program)
    w.level = w.festive ? 2 : w.sounding >= 4.5 || full ? 1 : 0;
    w.ped = w.festive || full;
  }
  // A change inside a movement must last 8 bars (four windows): first the middle of each five
  // windows (a bar's rest in the trumpets is not a new registration), then the shortest run left
  // joins its longer neighbour until none is shorter.
  if (std::getenv("PJ_ORGAN_CONTINUO_TRACE")) {
    for (const Win& w : win) std::fprintf(stderr, "%s%d%s", w.fresh ? " | " : "", w.level, w.ped ? "p" : "");
    std::fprintf(stderr, "\n");
  }
  for (size_t a = 0; a < win.size();) {
    size_t b = a + 1;
    while (b < win.size() && !win[b].fresh) ++b;
    for (int pass = 0; pass < 2; ++pass) {
      std::vector<int> v;
      for (size_t k = a; k < b; ++k) v.push_back(pass == 0 ? win[k].level : int(win[k].ped));
      const int n = int(v.size());
      std::vector<int> m = v;
      for (int k = 0; k < n; ++k) {
        int five[5];
        for (int d = -2; d <= 2; ++d) five[d + 2] = v[std::clamp(k + d, 0, n - 1)];
        std::sort(five, five + 5);
        m[k] = five[2];
      }
      for (;;) {
        int best = -1, bestLen = 4, bestEnd = 0;
        for (int k = 0; k < n;) {
          int e = k + 1;
          while (e < n && m[e] == m[k]) ++e;
          if (e - k < bestLen && e - k < n) best = k, bestLen = e - k, bestEnd = e;
          k = e;
        }
        if (best < 0) break;
        auto runLen = [&](int at, int dir) {
          int len = 0;
          for (int k = at; k >= 0 && k < n && m[k] == m[at]; k += dir) ++len;
          return len;
        };
        const int left = best > 0 ? runLen(best - 1, -1) : 0, right = bestEnd < n ? runLen(bestEnd, 1) : 0;
        const int to = left >= right ? m[best - 1] : m[bestEnd];
        for (int k = best; k < bestEnd; ++k) m[k] = to;
      }
      // The movement's own registration: what its fuller passages ask (a chorale's lines come and go
      // with the choir, the trumpets rest: the organist does not follow them); another only where it
      // lasts 16 bars.
      std::vector<int> sorted = v;
      std::sort(sorted.begin(), sorted.end());
      int base = sorted[int(0.7 * (n - 1))];
      if (pass == 0 && base == 1) {  // (a movement with trumpets and timpani in a tenth of it or more: festive)
        int fest = 0;
        for (size_t k = a; k < b; ++k) fest += win[k].festive;
        if (fest >= 0.1 * n) {
          base = 2;
          for (int& x : m) x = x == 1 ? 2 : x;
        }
      }
      for (int k = 0; k < n;) {
        int e = k + 1;
        while (e < n && m[e] == m[k]) ++e;
        if (m[k] != base && e - k < 8)
          for (int q = k; q < e; ++q) m[q] = base;
        k = e;
      }
      for (size_t k = a; k < b; ++k) (pass == 0 ? win[k].level = m[k - a] : win[k].ped = m[k - a] != 0);
    }
    a = b;
  }
  for (Win& w : win) w.ped = w.ped && w.level >= 1;
  // The climax: a festive ending's last bars, a little more.
  if (!positive && !win.empty() && win.back().level == 2) {
    size_t i = win.size();
    while (i > 0 && win[i - 1].level == 2 && (i == win.size() || !win[i].fresh)) --i;
    const size_t run = win.size() - i, take = std::min<size_t>(4, run / 3);
    for (size_t k = win.size() - take; k < win.size(); ++k) win[k].level = 3;
  }
  static const char* const kMainHands[4] = {"rohrgedackt8", "rohrgedackt8,gedacktflote4", "rohrgedackt8,gedacktflote4,waldflote2,sw-pos",
                                            "rohrgedackt8,gedacktflote4,waldflote2,sw-pos,principal8,hw-pos"};
  static const char* const kJanHands[4] = {"j_rp_gedackt8", "j_rp_gedackt8,j_rp_rohrflot4", "j_rp_gedackt8,j_rp_rohrflot4,j_rp_waltflot2",
                                           "j_rp_principal8,j_rp_gedackt8,j_rp_rohrflot4,j_rp_waltflot2"};
  static const char* const kMainPed[4] = {"", "subbass16", "subbass16,gedacktbass8", "subbass16,gedacktbass8"};
  static const char* const kJanPed[4] = {"", "j_p_subbass16", "j_p_subbass16,j_p_octav8", "j_p_subbass16,j_p_octav8"};
  static const char* const kWhat[4] = {"a quiet aria or a recitative: the Gedackt 8' alone", "the 8' and the Flute 4'",
                                       "a festive tutti: the 8', the 4' and a flute 2'", "the climax: a light Principal 8' more"};
  char buf[512];
  std::snprintf(buf, sizeof buf, "organ plan: a continuo under %zu other lines, on %s (the stage: %s)%s\n", lines.size(),
                positive ? "a positive organ: Gedackt 8', Flute 4', no pedal" : "the church organ's Positiv, registered lightly",
                company.stage.c_str(), pedal >= 0 ? "; its bass line on the pedal where the Subbass is drawn" : "");
  plan.summary = buf;
  int lastLevel = -1, lastPed = -1;
  for (size_t wi = 0; wi < win.size(); ++wi) {
    const Win& w = win[wi];
    const int level = positive ? std::min(1, w.level) : w.level;
    const bool ped = !positive && w.ped;
    if (!w.organ && lastLevel >= 0) continue;  // (the organ resting: nothing to change)
    if (level == lastLevel && int(ped) == lastPed) continue;
    lastLevel = level;
    lastPed = ped;
    std::string reg = (jan ? kJanHands : kMainHands)[level];
    if (ped) reg += std::string(",") + (jan ? kJanPed : kMainPed)[level];
    OrganPlanChange c{w.at, reg, level >= 2 ? 0.6 : 1.0, {}, ""};
    for (auto& [t, s] : st) c.manuals[t] = t == pedal && ped ? 3 : 2;
    double around = 0;  // (over the bars this registration stays)
    int nw = 0, choir = 0;
    bool festive = false;
    for (size_t k = wi; k < win.size() && (k == wi || (win[k].level == w.level && win[k].ped == w.ped && !win[k].fresh)); ++k)
      around += win[k].sounding, ++nw, choir = std::max(choir, win[k].choir), festive |= win[k].festive;
    around /= nw;
    std::snprintf(buf, sizeof buf, "bar %ld: %s%s (%.1f lines around it%s%s) | %s", w.at / barTicks + 1, kWhat[level],
                  ped ? (pedal >= 0 ? "; the bass on the pedal's Subbass 16'" : "; the Subbass 16' under the bass") : "",
                  around, choir >= 3 ? ", the choir" : "", festive ? ", trumpets or timpani" : "", reg.c_str());
    c.what = buf;
    plan.summary += c.what + "\n";
    plan.changes.push_back(c);
  }
  if (!plan.changes.empty()) plan.changes[0].tick = 0;
  return plan;
}

}  // namespace

bool organIsContinuo(const std::vector<OrganNote>& organ, const OrganCompany& company) {
  static const double kForce = knob("PJ_ORGAN_CONTINUO", -1);
  if (kForce >= 0) return kForce > 0 && !organ.empty();
  if (organ.empty() || company.notes.empty()) return false;
  std::vector<std::pair<long, long>> o, c;
  for (const OrganNote& n : organ) o.push_back({n.on, n.off});
  // (the others' articulation is not silence: each note reaches a typical note's length past its end)
  std::vector<long> dur;
  for (const OrganCompanyNote& n : company.notes) dur.push_back(n.off - n.on);
  std::nth_element(dur.begin(), dur.begin() + dur.size() / 2, dur.end());
  const long reach = dur[dur.size() / 2];
  for (const OrganCompanyNote& n : company.notes) c.push_back({n.on, n.off + reach});
  o = spansOf(o);
  c = spansOf(c);
  long with = 0;  // (the organ's ticks with another line sounding)
  size_t j = 0;
  for (auto& s : o) {
    while (j < c.size() && c[j].second <= s.first) ++j;
    for (size_t k = j; k < c.size() && c[k].first < s.second; ++k) with += std::min(s.second, c[k].second) - std::max(s.first, c[k].first);
  }
  return with >= 0.85 * lengthOf(o);
}

bool organCompanyIsChamber(const OrganCompany& company) {
  std::set<int> lines;
  for (const OrganCompanyNote& n : company.notes) {
    if (n.kind != 0) return false;
    lines.insert(n.line);
  }
  return !lines.empty() && lines.size() <= 6;
}

OrganPlan planOrgan(const std::vector<OrganNote>& notes, int tpq, long barTicks, const std::vector<long>& partStartsIn,
                    const std::vector<std::pair<long, double>>& tempo, const OrganCompany* company, long upbeat) {
  OrganPlan plan;
  auto barNo = [&](long at) { return at < upbeat ? 0L : (at - upbeat) / barTicks + 1; };  // (as the score numbers them)
  if (notes.empty()) return plan;
  if (company && organIsContinuo(notes, *company)) return planContinuo(notes, tpq, barTicks, *company);
  // The sections: the tempo's changes, and the general pauses (every line
  // silent a beat or more, inside the piece).
  std::vector<long> partStarts = partStartsIn;
  {
    std::vector<std::pair<long, long>> iv;
    for (const OrganNote& n : notes) iv.push_back({n.on, n.off});
    std::sort(iv.begin(), iv.end());
    long reach = iv[0].second;
    for (size_t i = 1; i < iv.size(); ++i) {
      if (iv[i].first - reach >= tpq) partStarts.push_back(iv[i].first);  // (a general pause ends here)
      reach = std::max(reach, iv[i].second);
    }
    std::sort(partStarts.begin(), partStarts.end());
  }
  plan.partStarts = partStarts;
  auto bpmAt = [&](long tick) {
    double b = tempo.empty() ? 100 : tempo[0].second;
    for (auto& [t, v] : tempo)
      if (t <= tick) b = v;
    return b;
  };
  // The tracks: their range, their centre, how many voices at once.
  std::map<int, TrackStats> st;
  for (const OrganNote& n : notes) {
    TrackStats& s = st[n.track];
    s.track = n.track;
    ++s.n;
    s.lo = std::min(s.lo, n.pitch);
    s.hi = std::max(s.hi, n.pitch);
    s.mean += n.pitch;
    s.overPedal += n.pitch > 67;
  }
  for (auto& [t, s] : st) {
    s.mean /= s.n;
    s.overPedal /= s.n;
    std::vector<std::pair<long, int>> ev;
    for (const OrganNote& n : notes)
      if (n.track == t) {
        ev.push_back({n.on, 1});
        ev.push_back({n.off, -1});
      }
    std::sort(ev.begin(), ev.end(), [](auto& a, auto& b) { return a.first != b.first ? a.first < b.first : a.second < b.second; });
    int cur = 0;
    long multi = 0, last = ev.empty() ? 0 : ev.front().first;
    for (auto& e : ev) {
      if (cur >= 2) multi += e.first - last;
      last = e.first;
      s.poly = std::max(s.poly, cur += e.second);
    }
    const long span = ev.empty() ? 1 : std::max(1L, ev.back().first - ev.front().first);
    s.twoShare = double(multi) / span;
  }
  // The pedal: the lowest track, within the compass, one voice (or two),
  // clearly under the rest.
  std::vector<TrackStats> byMean;
  for (auto& [t, s] : st) byMean.push_back(s);
  std::sort(byMean.begin(), byMean.end(), [](auto& a, auto& b) { return a.mean < b.mean; });
  int pedal = -1;
  if (byMean.size() >= 2) {
    const TrackStats& low = byMean[0];
    double others = 0;
    int on = 0;
    for (size_t i = 1; i < byMean.size(); ++i) {
      others += byMean[i].mean * byMean[i].n;
      on += byMean[i].n;
    }
    others /= std::max(1, on);
    // (PJ_ORGAN_BASS_CONT=1, OrchestraReview Electric #5 / Keyboards #9: allow a clearly low bass
    // track with up to 12% brief excursions above G4 to stay continuously on Pedal; 0 restores 5%.)
    static const double kPedOverMax = knob("PJ_ORGAN_BASS_CONT", 1) > 0 ? 0.12 : 0.05;
    if (low.overPedal < kPedOverMax && low.poly <= 2 && low.lo >= 24 && others - low.mean >= 7) pedal = low.track;
  }
  std::vector<int> upper;
  for (auto it = byMean.rbegin(); it != byMean.rend(); ++it)
    if (it->track != pedal) upper.push_back(it->track);  // (highest first)
  // A trio: two one-voice upper tracks sharing a range. (One voice: a rare double note, a held
  // note under the next, under 2 % of its time, does not make it two: BWV 530's left hand holds two
  // for one note in 910, and the trio sonata went to the organo pleno, its fast pedal line on the
  // Principal 16' and the Posaune.)
  bool trio = false;
  if (pedal >= 0 && upper.size() == 2) {
    const TrackStats &a = st[upper[0]], &b = st[upper[1]];
    const int overlap = std::min(a.hi, b.hi) - std::max(a.lo, b.lo);
    auto oneVoice = [](const TrackStats& t) { return t.poly == 1 || (t.poly == 2 && t.twoShare < 0.02); };
    trio = oneVoice(a) && oneVoice(b) && overlap >= 0.5 * std::min(a.hi - a.lo, b.hi - b.lo);
  }
  char buf[1024];
  std::snprintf(buf, sizeof buf, "organ plan: %zu tracks; pedal: %s%s\n", st.size(),
                pedal >= 0 ? ("track " + std::to_string(pedal)).c_str() : "none (the lowest key below G3)",
                trio ? "; a trio: the right hand on the Hauptwerk, the left on the Positiv, one registration" : "");
  plan.summary = buf;
  // The kind of piece, from its notes: a cantus firmus (an upper line of long,
  // sparse notes over busier ones), a meditative piece (slow, long notes,
  // sparse: the céleste), a chordal one (the romantic grand choeur), a
  // contrapuntal one (the organo pleno; a long one built up as variations).
  long endAll = 0;
  for (const OrganNote& n : notes) endAll = std::max(endAll, n.off);
  auto medianDur = [&](int t) {
    std::vector<long> d;
    for (const OrganNote& n : notes)
      if (n.track == t) d.push_back(n.off - n.on);
    if (d.empty()) return 0L;
    std::nth_element(d.begin(), d.begin() + d.size() / 2, d.end());
    return d[d.size() / 2];
  };
  int cantus = -1;
  if (!trio && upper.size() >= 2) {
    for (int t : upper) {
      long others = 0;
      int k = 0;
      for (int u : upper)
        if (u != t) others += medianDur(u), ++k;
      if (st[t].poly == 1 && k && medianDur(t) >= 2 * others / k && st[t].n * 3 < int(notes.size())) {
        cantus = t;
        break;
      }
    }
  }
  double chordal = 0;  // (the share of note onsets with three more at the same moment)
  {
    std::map<long, int> at;
    for (const OrganNote& n : notes) ++at[n.on];
    int in = 0;
    for (auto& [t, c] : at) in += c >= 4 ? c : 0;
    chordal = double(in) / notes.size();
  }
  std::vector<long> allDur;
  for (const OrganNote& n : notes) allDur.push_back(n.off - n.on);
  std::nth_element(allDur.begin(), allDur.begin() + allDur.size() / 2, allDur.end());
  const double beatsAll = double(endAll) / tpq, perBeat = notes.size() / std::max(1.0, beatsAll);
  const double bpm0 = bpmAt(0);
  const bool meditative = !trio && cantus < 0 && bpm0 <= 66 && allDur[allDur.size() / 2] >= tpq && perBeat < 3;
  // (the grand choeur is the French romantic organ's: the North German Janakkala has no swell, no fonds to couple; its
  // chordal pieces take the pleno. Its registrations named the large organ's stops, which it has not: silence)
  const bool grandChoeur = !trio && cantus < 0 && !meditative && chordal >= 0.5 && organDisposition() != 1;
  const double minutes = [&] {
    double sec = 0, b = bpmAt(0);
    for (long t = 0; t < endAll; t += tpq) b = bpmAt(t), sec += 60 / b;
    return sec / 60;
  }();
  const bool pleno = !trio && cantus < 0 && !meditative && !grandChoeur && minutes < 6;
  auto fixedPlan = [&](const char* style, const std::string& reg, double swell, std::map<int, int> man) {
    plan.summary += std::string("  ") + style + "\n";
    OrganPlanChange c{0, reg, swell, man, style};
    plan.changes.push_back(c);
  };
  plan.pedalDetached = !meditative && !grandChoeur;
  // The tremulant (PJ_ORGAN_PLANTREM; 0: never drawn, as before 2026-12-04): for a cantabile solo
  // line or a meditative moment, never for polyphony, a plenum or thick chords (the owner's guide,
  // research/church_organ.md "When the tremulant"). Drawn here:
  //   - a slow cantus firmus (the first beat's tempo up to PJ_ORGAN_TREMBPM, 90: a chorale prelude's
  //     ornate or long melody, BWV 622's Sesquialtera, a Tierce en taille): the gentle one (the
  //     tremblant doux) on the melody's manual, the accompaniment steady on the other; Janakkala's one
  //     tremolo shakes the whole organ, as a North German organ's single tremulant does;
  //   - Janakkala's meditative flute (a thin texture: four notes at once at most).
  //   Not with the Voix céleste (the large organ's meditative strings): its two ranks beat already, a
  //   tremulant over them sounds seasick.
  static const bool kPlanTrem = knob("PJ_ORGAN_PLANTREM", 1) != 0;
  static const double kTremBpm = knob("PJ_ORGAN_TREMBPM", 90);
  int thickest = 0;
  {
    std::vector<std::pair<long, int>> ev;
    for (const OrganNote& n : notes) ev.push_back({n.on, 1}), ev.push_back({n.off, -1});
    std::sort(ev.begin(), ev.end(), [](auto& a, auto& b) { return a.first != b.first ? a.first < b.first : a.second < b.second; });
    int cur = 0;
    for (auto& e : ev) thickest = std::max(thickest, cur += e.second);
  }
  if (cantus >= 0) {
    std::map<int, int> man;
    for (int t : upper) man[t] = t == cantus ? 1 : 2;
    if (pedal >= 0) man[pedal] = 3;
    // (After Janakkala: the melody on the Brustwerk's Gedackt, flute and Octav 2' with the Tertia, a cornet of
    // its own; the accompaniment on the Rückpositiv's Gedackt 8' and Rohrflöte 4'.)
    const bool jan = organDisposition() == 1;
    std::snprintf(buf, sizeof buf, jan ? "a cantus firmus (line %d): the melody on the Brustwerk's Gedackt, Octav 2' and Tertia, the "
                                         "accompaniment on the Rückpositiv's flutes; Pedal Subbass 16', Octav 8'"
                                       : "a cantus firmus (line %d): the melody on the swell's cornet, the accompaniment on the "
                                         "Positiv's flutes; Pedal Subbass 16', Gedacktbass 8'", cantus);
    std::string reg = jan ? "j_bw_gedackt8,j_bw_gedacktflot4,j_bw_octav2,j_bw_tertia,j_rp_gedackt8,j_rp_rohrflot4,j_p_subbass16,j_p_octav8"
                          : "gedackt8,flute4,nasard223,waldflote2,terz135,rohrgedackt8,gedacktflote4,subbass16,gedacktbass8";
    std::string what = buf;
    if (kPlanTrem && bpm0 <= kTremBpm) {
      reg += jan ? ",tremall,tremdoux" : ",tremsw,tremdoux";
      what += jan ? "; the tremolo (gentle), the whole organ's" : "; the gentle tremulant on the melody's swell";
    }
    fixedPlan(what.c_str(), reg, 1, man);
    return plan;
  }
  if (meditative) {
    std::map<int, int> man;
    for (int t : upper) man[t] = 1;
    if (pedal >= 0) man[pedal] = 3;
    // (After Janakkala, no strings and no box: the Brustwerk's Querflöte 8', its softest voice.)
    if (organDisposition() == 1 && kPlanTrem && thickest <= 4)
      fixedPlan("meditative (slow, long notes): the Brustwerk's Querflöte 8', the tremolo (gentle); Pedal Subbass 16'",
                "j_bw_querflot8,j_p_subbass16,tremall,tremdoux", 1, man);
    else if (organDisposition() == 1)
      fixedPlan("meditative (slow, long notes): the Brustwerk's Querflöte 8'; Pedal Subbass 16'", "j_bw_querflot8,j_p_subbass16", 1, man);
    else
      fixedPlan("meditative (slow, long notes): the swell's strings, the Gamba and the Voix celeste, the box half open; "
                "Pedal Subbass 16'", "gamba8,celeste8,subbass16", 0.55, man);
    return plan;
  }
  if (trio) {
    // One registration per trio movement (PJ_ORGAN_TRIO_ONE=1, OrchestraReview Keyboards #9): Bach's
    // trio sonatas are played with equal-weight flutes/mutations throughout a movement, no registrant
    // switching manuals mid-movement and no heavy Principal shouting over the Positiv flute.
    // (PJ_ORGAN_TRIO_ONE=0: change manuals/stops at internal sections, as before.)
    static const bool kOne = knob("PJ_ORGAN_TRIO_ONE", 1) > 0;
    const bool jan = organDisposition() == 1;  // (after Janakkala: its Rückpositiv, Brustwerk, Hauptwerk and Pedal alike)
    if (kOne) {
      const char* right = jan ? "j_hw_rohrflot8,j_hw_flot4" : "rohrflote8,octave4";
      const char* left = jan ? "j_rp_gedackt8,j_rp_rohrflot4" : "rohrgedackt8,gedacktflote4";
      const char* bass = jan ? "j_p_subbass16,j_p_octav8" : "subbass16,octavbass8";
      OrganPlanChange c{0, std::string(right) + "," + left + "," + bass, 1, {}, ""};
      c.manuals[upper[0]] = 0;
      c.manuals[upper[1]] = 2;
      c.manuals[pedal] = 3;
      std::snprintf(buf, sizeof buf, "bar 1: the right hand Hauptwerk %s, the left %s %s; Pedal %s",
                    right, jan ? "Rückpositiv" : "Positiv", left, bass);
      c.what = buf;
      plan.summary += c.what + "\n";
      plan.changes.push_back(c);
      return plan;
    }
    const char* const kLeftM[2][3] = {{"rohrgedackt8,gedacktflote4", "rohrgedackt8,posoctave4", "rohrgedackt8,gedacktflote4,sesquialtera"},
                                      {"gedackt8,flute4", "gedackt8,flute4,nasard223", "gedackt8,flute4,waldflote2"}};
    const char* const kLeftJ[2][3] = {{"j_rp_gedackt8,j_rp_rohrflot4", "j_rp_gedackt8,j_rp_octav4", "j_rp_gedackt8,j_rp_rohrflot4,j_rp_sesquialter"},
                                      {"j_bw_gedackt8,j_bw_gedacktflot4", "j_bw_querflot8,j_bw_gedacktflot4", "j_bw_gedackt8,j_bw_gedacktflot4,j_bw_octav2"}};
    const char* const kRightM[3] = {"rohrflote8,octave4", "principal8,rohrflote8", "principal8,octave4"};
    const char* const kRightJ[3] = {"j_hw_rohrflot8,j_hw_octav4", "j_hw_principal8,j_hw_rohrflot8", "j_hw_principal8,j_hw_octav4"};
    const char* const kBassM[3] = {"subbass16,octavbass8", "subbass16,octavbass8,choralbass4", "subbass16,violonbass16,octavbass8,choralbass4"};
    const char* const kBassJ[3] = {"j_p_subbass16,j_p_octav8", "j_p_subbass16,j_p_octav8,j_p_octav4", "j_p_principal16,j_p_subbass16,j_p_octav8,j_p_octav4"};
    const char* const (&kLeft)[2][3] = jan ? kLeftJ : kLeftM;
    const char* const (&kRight)[3] = jan ? kRightJ : kRightM;
    const char* const (&kBass)[3] = jan ? kBassJ : kBassM;
    long endT = 0;
    for (const OrganNote& n : notes) endT = std::max(endT, n.off);
    std::vector<long> secs = {0};
    for (long p : partStarts)
      if (p > secs.back() + 8 * barTicks && endT - p >= 8 * barTicks) secs.push_back(p);
    int step = 0;
    for (size_t i = 0; i < secs.size(); ++i) {
      if (i > 0) step = bpmAt(secs[i] + barTicks) < 0.75 * bpmAt(secs[i - 1] + barTicks) ? std::max(0, step - 1) : std::min(2, step + 1);
      const int left = i % 2;  // (0 the Positiv, 1 the swell)
      OrganPlanChange c{secs[i], std::string(kRight[step]) + "," + kLeft[left][step] + "," + kBass[step], 1, {}, ""};
      c.manuals[upper[0]] = 0;
      c.manuals[upper[1]] = left ? 1 : 2;
      c.manuals[pedal] = 3;
      std::snprintf(buf, sizeof buf, "bar %ld: the right hand Hauptwerk %s, the left %s %s; Pedal %s", barNo(secs[i]),
                    kRight[step], left ? "Schwellwerk" : "Positiv", kLeft[left][step], kBass[step]);
      c.what = buf;
      plan.summary += c.what + "\n";
      plan.changes.push_back(c);
    }
    return plan;
  }
  plan.summary += grandChoeur ? "  the grand choeur (chordal): the fonds coupled, the swell opening, the reeds at the climaxes\n"
                 : pleno ? "  the organo pleno (contrapuntal): the principals and the Mixtur, the pedal's principals and "
                           "Posaune, a step more at each new section\n"
                         : "  building up (a long contrapuntal piece): from mp to fff, phrase by phrase\n";
  // A plenum's texture: an upper line playing chords or several voices at once.
  bool polyphonic = false;
  for (int t : upper) polyphonic |= st[t].poly >= 3;
  // The phrases (8 bars) within the large parts.
  long end = 0;
  for (const OrganNote& n : notes) end = std::max(end, n.off);
  std::vector<long> parts = {0};
  for (long p : partStarts)  // (sections of 8 bars or more on each side, not an ending's ritardando)
    if (p > 0 && end - p >= 8 * barTicks && p - parts.back() >= 8 * barTicks) parts.push_back(p);
  const long phrase = 8 * barTicks;
  struct Phrase {
    long at;
    int part;
    double density;  // upper notes a bar
    int voices;      // tracks sounding
    bool pedal;
    double pedRate = 0;  // the pedal's notes a second
  };
  std::vector<Phrase> ph;
  for (size_t p = 0; p < parts.size(); ++p) {
    const long a = parts[p], b = p + 1 < parts.size() ? parts[p + 1] : end;
    // (the first phrase takes an upbeat with it: the phrases then begin on the score's bars 1, 9, 17 ...)
    for (long t = a; t < b; t = (p == 0 && t == a && upbeat > 0) ? a + upbeat + phrase : t + phrase)
      if (b - t >= 4 * barTicks || t == a) ph.push_back({t, int(p), 0, 0, false});  // (a short tail joins the phrase before)
  }
  for (Phrase& f : ph) {
    const long b = f.at + phrase;
    std::set<int> sounding;
    int up = 0, ped = 0;
    for (const OrganNote& n : notes)
      if (n.on >= f.at && n.on < b) {
        sounding.insert(n.track);
        (n.track == pedal ? ped : up)++;
      }
    f.density = up / 8.0;
    f.voices = int(sounding.size());
    f.pedal = ped >= 2;
    f.pedRate = ped / std::max(1e-3, 8.0 * barTicks / tpq * 60 / bpmAt(f.at + barTicks));
  }
  std::map<int, bool> partBusy;  // (a section's pedal busy: its quick speakers drawn through it)
  {
    std::map<int, int> played, busy;
    for (const Phrase& f : ph)
      if (f.pedal) ++played[f.part], busy[f.part] += pedalBusyRate() > 0 && f.pedRate >= pedalBusyRate();
    for (auto& [p, n] : played) partBusy[p] = busy[p] * 3 >= n && busy[p] > 0;
    // (not the closing cadence, a short last section held at the peak: its final chords on the full pedal, the
    // Posaune and the 32')
    if (knob("PJ_ORGAN_CADENCE_PEAK", 1) != 0 && parts.size() > 1 && end - parts.back() < 16 * barTicks) partBusy[int(parts.size()) - 1] = false;
  }
  // The level: each part building from its start to its end, the texture
  // nudging it; a step at a time upwards; the manualiter phrases a contrast.
  const long total = end;
  int lastLevel = -1;
  int secStart = 3, secPeak = 5, prevPeak = 3;
  std::string lastReg;
  std::map<int, int> lastMan;
  for (size_t p = 0; p < parts.size(); ++p) {
    std::vector<size_t> idx;
    for (size_t i = 0; i < ph.size(); ++i)
      if (ph[i].part == int(p)) idx.push_back(i);
    if (idx.empty()) continue;
    const long len = (p + 1 < parts.size() ? parts[p + 1] : total) - parts[p];
    const bool longPart = len >= 40 * barTicks;
    // Each section a little more than the last; a clearly slower one (an
    // adagio after an allegro) less; the last reaching fff if it is long.
    if (p == 0) {
      secStart = longPart ? 3 : 4;
      // (a long first section ends at fff even with more to come: a passacaglia's last variations in the full
      // organ before its fugue begins again at f (the owner's BWV 582 guide, 2026-12-18: "Var. 19-20: Full organ
      // (Tutti)"); PJ_ORGAN_FIRST_TUTTI 0: ff, as before)
      static const bool kFirstTutti = knob("PJ_ORGAN_FIRST_TUTTI", 1) != 0;
      secPeak = longPart ? (parts.size() > 1 && !kFirstTutti ? 6 : 7) : 5;
    } else {
      const double ratio = bpmAt(parts[p] + barTicks) / bpmAt(parts[p - 1] + barTicks);
      // (a short last section, under 16 bars, its tempo slowing or not, is the piece's closing cadence, an Adagio
      // after the fugue's last pause: held at the peak, not taken softer as an adagio movement would be, nor
      // started a step under it as a new section (BWV 582's last bars: "let
      // the final C-minor/Picardy-third cadence bloom into the room"); PJ_ORGAN_CADENCE_PEAK 0: softer, as before)
      static const bool kCadencePeak = knob("PJ_ORGAN_CADENCE_PEAK", 1) != 0;
      if (kCadencePeak && p + 1 == parts.size() && len < 16 * barTicks) {
        secStart = secPeak = prevPeak;
      } else if (ratio < 0.75) {
        secStart = std::max(1, secStart - 2);
        secPeak = std::min(secStart + 1, 6);
      } else {
        secStart = std::min(5, std::max(secStart, prevPeak - 1) + 1);
        secPeak = std::min(7, std::max(secPeak, secStart + (longPart ? 2 : 1)));
      }
      if (p + 1 == parts.size() && longPart && ratio >= 0.75) secPeak = 7;
    }
    if (pleno) {  // (the organo pleno: f throughout a section, a step more at each new one; a slower one less)
      secStart = p == 0 ? 5 : secStart;
      secPeak = secStart;
    }
    prevPeak = secPeak;
    const int start = secStart, peak = secPeak;
    std::vector<double> dens;
    for (size_t i : idx) dens.push_back(ph[i].density);
    std::vector<double> sorted = dens;
    std::sort(sorted.begin(), sorted.end());
    const double median = sorted[sorted.size() / 2];
    int level = start;
    for (size_t k = 0; k < idx.size(); ++k) {
      const Phrase& f = ph[idx[k]];
      const double pos = idx.size() > 1 ? double(k) / (idx.size() - 1) : 1.0;
      double want = start + (peak - start) * fastPow(pos, 1.2);
      if (f.density > 1.3 * median && f.voices >= 3 && !pleno) want += 0.7;
      if (f.voices <= 1 && pedal >= 0 && !f.pedal) want -= 1;
      int target = int(std::lround(want));
      if (k + 1 == idx.size()) target = peak;
      level = std::min(7, std::clamp(target, level, level + 1));  // (building: a step at a time, never back within a part)
      if (k + 1 == idx.size()) level = std::min(7, std::max(level, peak - 1));
      // The lines on their own manuals (each its colour): the highest on the
      // Hauptwerk, the next on the swell, a third on the Positiv; where the
      // pedal rests (in a piece with one), on the Positiv and the swell, two
      // steps softer (the thinnest phrases a step more).
      // (lines of chords and several voices, a plenum's texture: all on one
      // manual; single lines, a solo's or a trio's: each on its own)
      int shown = level;
      std::vector<int> divs = polyphonic || grandChoeur || pleno ? std::vector<int>{0} : std::vector<int>{0, 1, 2};
      // (one phrase with the pedal between two without it stays in their relief, on the softer manual: BWV 582's
      // Var. 12 between 11 and 13 (the owner's guide, 2026-12-18: "Variations 11-13 ... the crucial architectural
      // break. Drop down in volume"); PJ_ORGAN_RELIEF_BLOCK 0: back up for it, as before)
      static const bool kReliefBlock = knob("PJ_ORGAN_RELIEF_BLOCK", 1) != 0;
      const bool sandwiched = kReliefBlock && pedal >= 0 && f.pedal && k > 0 && k + 1 < idx.size() &&
                              !ph[idx[k - 1]].pedal && !ph[idx[k + 1]].pedal;
      if (pedal >= 0 && (!f.pedal || sandwiched) && k > 0) {
        shown = std::max(0, level - (f.density < 0.6 * median ? 3 : 2));
        divs = polyphonic || pleno ? std::vector<int>{f.density < 0.6 * median ? 1 : 2} : std::vector<int>{2, 1, 2};
      }
      std::string reg;
      bool used[3] = {false, false, false};
      if (grandChoeur) {  // (the fonds coupled; the swell opening; the reeds at the climaxes)
        static const char* const kGC[8] = {
            "gedackt8,sw-hw", "gedackt8,gamba8,sw-hw", "rohrflote8,gedackt8,gamba8,flute4,sw-hw",
            "principal8,fluteharm8,gedackt8,gamba8,celeste8,flute4,sw-hw",
            "principal8,fluteharm8,octave4,gedackt8,gamba8,flute4,rohrgedackt8,posoctave4,sw-hw,pos-hw",
            "principal16,principal8,fluteharm8,octave4,bourdon16,gedackt8,gamba8,flute4,rohrgedackt8,posoctave4,sw-hw,pos-hw",
            "principal16,principal8,fluteharm8,octave4,bourdon16,gedackt8,gamba8,flute4,fagott16,trompette8,oboe8,clairon4,"
            "rohrgedackt8,posoctave4,sw-hw,pos-hw",
            "principal16,principal8,fluteharm8,octave4,superoctave2,mixtur5,trompete16,trompete8,bourdon16,gedackt8,gamba8,"
            "flute4,fagott16,trompette8,oboe8,clairon4,rohrgedackt8,posoctave4,cromorne8,sw-hw,pos-hw"};
        reg = kGC[shown];
        // (the French romantic tutti's octave couplers, on the swell's own chest and through the sw-hw: its
        // octaves aiguës at ff, and its octaves graves at fff, the reed battery from 32' to 2'. Off in the
        // Baroque plans, where an organ had none. PJ_ORGAN_OCTCOUPLERS 0: none, as before 2026-12-04)
        static const bool kOct = knob("PJ_ORGAN_OCTCOUPLERS", 1) != 0;
        if (kOct && shown >= 6) reg += ",sw-super";
        if (kOct && shown >= 7) reg += ",sw-sub";
        for (int t : upper) used[0] = true, (void)t;
      }
      std::map<int, int> man;
      for (size_t u = 0; u < upper.size(); ++u) {
        const int d = divs[std::min<size_t>(u, divs.size() - 1)];
        man[upper[u]] = d;
        used[d] = true;
      }
      if (!grandChoeur)
        for (int d = 0; d < 3; ++d)
          if (used[d]) reg += std::string(reg.empty() ? "" : ",") + (d == 0 ? ladderHW() : d == 1 ? ladderSW() : ladderPos())[shown];
      // (the manual couplers in the loudest: a manual the hands play takes the other two's pipes on its keys too
      // at ff and fff, each drawn at the level, so a chord sounds 3x the pipes, and at fff the Hauptwerk to the
      // Pedal as well (the owner, 2026-12-18: "using organ without the koppels is conservative in volume and
      // expression"; and
      // 2026-12-18: "the organ could use more in ff and fff situations by having a switch that allows hauptwerk to
      // also play positive or also play schwellwerk ... these are called koppel", and "playing schwellwerk can
      // play hauptwerk and positive, and positive hauptwerk and schwellwerk"). The Hauptwerk takes the Positiv
      // first, the swell and the Positiv the Hauptwerk first. Only a manual no line plays is coupled in: one with
      // its own line would lose its colour to the other's. Not the grand choeur's, coupled its own way.
      // PJ_ORGAN_KOPPEL 0: none, as before.)
      std::string koppel;
      bool coupledIn[3] = {false, false, false};  // (a manual drawn only to be coupled: its chorus)
      {
        static const bool kKoppel = knob("PJ_ORGAN_KOPPEL", 1) != 0;
        if (kKoppel && !grandChoeur && shown >= 6) {
          static const char* const kTok[3] = {"hw", "sw", "pos"};
          static const int kPrefer[3][2] = {{2, 1}, {0, 2}, {0, 1}};  // (to the Hauptwerk, the swell, the Positiv)
          bool drawn[3] = {used[0], used[1], used[2]};
          for (int d = 0; d < 3; ++d) {
            if (!used[d]) continue;
            std::string into;
            for (int j = 0, n = 0; j < 2; ++j) {
              const int from = kPrefer[d][j];
              if (used[from]) continue;
              if (!drawn[from]) reg += std::string(",") + coupledChorus(from, shown), coupledIn[from] = true;
              drawn[from] = true;
              reg += std::string(",") + kTok[from] + "-" + kTok[d];
              into += std::string(into.empty() ? "" : " and ") + divName(from);
              ++n;
            }
            if (!into.empty()) koppel += std::string(koppel.empty() ? "" : "; ") + into + " coupled to the " + divName(d);
          }
          for (int d = 0; d < 3; ++d) used[d] = used[d] || drawn[d];  // (listed with their stops; the swell box opened as at its level)
        }
        // (the Hauptwerk to the Pedal, HW/Ped, from f, where the pedal plays: its principals' 4' and 2' and Mixtur
        // bring the bass line's upper harmonics, so it stays audible and crisp under the manuals (the owner's
        // registration guide, 2026-12-18: "almost always use at least one Pedal coupler for hymns, fugues, and
        // standard repertoire"). Not under a cantus firmus or a quiet meditative piece, nor in a trio (planned apart).)
        if (kKoppel && shown >= 5 && pedal >= 0 && f.pedal && cantus < 0 && !meditative) {
          reg += ",hw-ped";
          koppel += std::string(koppel.empty() ? "" : "; ") + divName(0) + " coupled to the Pedal";
        }
      }
      const std::string pedStops = pedalFor(shown, partBusy[f.part]);
      if (pedal >= 0) {
        reg += std::string(",") + pedStops;
        man[pedal] = 3;
      }
      const int hands = man.empty() ? 0 : man.begin()->second;
      if (reg == lastReg && man.size() == 0) continue;
      bool same = reg == lastReg;
      for (auto& [t, d] : man) same &= lastMan.count(t) && lastMan[t] == d;
      if (same) continue;
      lastMan = man;
      OrganPlanChange c{f.at, reg, grandChoeur ? 0.3 + 0.1 * shown : used[1] ? kSwellOf[shown] : 1.0, man, ""};
      std::string lines;
      for (size_t u = 0; u < upper.size(); ++u)
        lines += std::string(u ? ", " : "") + "line " + std::to_string(upper[u]) + " " + divName(man[upper[u]]);
      // (every division's stops: the lines' manuals, then the pedal)
      std::string stops;
      if (grandChoeur) {
        stops = std::string("coupled: ") + reg;
      } else {
        for (int d = 0; d < 3; ++d)
          if (used[d]) stops += std::string(stops.empty() ? "" : "; ") + divName(d) + " " + (coupledIn[d] ? coupledChorus(d, shown) : (d == 0 ? ladderHW() : d == 1 ? ladderSW() : ladderPos())[shown]);
        if (pedal >= 0) stops += std::string("; Pedal ") + pedStops + (!f.pedal ? " (resting)" : pedStops != ladderPed()[shown] ? " (busy: the quick speakers)" : "");
        if (!koppel.empty()) stops += "; " + koppel;
      }
      std::snprintf(buf, sizeof buf, "bar %ld: %s: %s | %s", barNo(f.at), kLevelName[shown], lines.c_str(), stops.c_str());
      c.what = buf;
      plan.summary += c.what + "\n";
      plan.changes.push_back(c);
      lastReg = reg;
      lastLevel = level;
      (void)hands;
    }
  }
  (void)lastLevel;
  return plan;
}

}  // namespace pajupilli
