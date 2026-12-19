#include "maqam.h"

#include "knob.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace pajupilli {

KeyTuning& keyTuning() {
  static KeyTuning k;
  return k;
}

double& concertPitch() {
  static double a4 = [] {
    // (a number of hertz, 380 .. 480; anything else is said and 440 used: until 2026-12-18 without a word)
    const char* e = std::getenv("PJ_PITCH");
    const double v = knob("PJ_PITCH", 440.0);
    if (v >= 380.0 && v <= 480.0) return v;
    std::fprintf(stderr, "PJ_PITCH=%s is outside 380 .. 480 Hz: 440 used\n", e ? e : "");
    return 440.0;
  }();
  return a4;
}

namespace {

std::string gAsk;  // (-maqam; empty: PJ_DIRECTOR_MAQAM, else auto)

// The maqamat, cents above the tonic for the twelve keys from it. The frame is the one Arabic
// players tune by, pure fifths and fourths (702, 498; the notes between Pythagorean); the maqam's own
// degrees on it, between keys:
//   - hijaz: the augmented second is narrower than the keyboard's 300 c: the second degree raised,
//     the third lowered (Arel's theory has them at 113 and 385; Arab players lean further: 120, 380,
//     to the ear). Its second tetrachord, if it is another hijaz (hijazkar), likewise on the fifth.
//   - rast: the third and seventh neutral; bayati: the second neutral (a little under the middle);
//   - saba: bayati's second, and the low fourth, under a pure major third: a hijaz on the third degree;
//   - nikriz: a hijaz on the second degree;
//   - kurd, nahawand: no neutral degrees: the frame itself (nahawand's leading tone and sixth a hijaz
//     on the fifth).
// The keys outside a maqam (its neighbours' degrees, a passing modulation) are the frame's.
struct Maqam { const char* name; double c[12]; };
const Maqam kMaqamat[] = {
    {"hijaz", {0, 120, 204, 294, 380, 498, 612, 702, 792, 906, 996, 1110}},
    {"hijazkar", {0, 120, 204, 294, 380, 498, 612, 702, 822, 906, 996, 1082}},
    {"nikriz", {0, 90, 204, 324, 408, 498, 584, 702, 792, 906, 996, 1110}},
    {"saba", {0, 148, 148, 294, 405, 498, 612, 702, 792, 906, 996, 1110}},
    {"bayati", {0, 148, 204, 294, 408, 498, 612, 702, 792, 906, 996, 1110}},
    {"rast", {0, 90, 204, 294, 355, 498, 612, 702, 792, 906, 996, 1057}},
    {"kurd", {0, 90, 204, 294, 408, 498, 612, 702, 792, 906, 996, 1110}},
    {"nahawand", {0, 90, 204, 294, 408, 498, 612, 702, 815, 906, 996, 1085}},
};
const Maqam* byName(const std::string& n) {
  for (const Maqam& m : kMaqamat)
    if (n == m.name) return &m;
  return nullptr;
}

// Words in a title or a file's name: each a whole word or (with a *) its beginning. The first group
// names the music; the second (from "oriental") only its colour, and counts less.
const char* const kWords[] = {"arab", "arabs", "arabia*", "arabic*", "arabique", "egypt*", "maqam*", "makam", "darbuka*", "darabuka*", "doumbek*", "dumbek*", "habibi*", "habeebi*",
                              "qanun", "kanun", "riqq", "cairo", "bedouin*", "bellydanc*", "hijaz", "hicaz", "bayati", "nahawand",
                              "kulthum", "kalthoum", "fairuz", "feiruz", "diab", "raks", "raqs", "misirlou", "miserlou", "oud"};
const char* const kWeakWords[] = {"oriental", "baghdad", "turkish", "persian", "iran*", "lebanon", "lebanese", "syria*", "morocc*",
                                  "sahara", "pharaoh*", "sheikh", "desert", "bazaar", "kasbah", "casbah", "scarab*"};
std::string wordIn(const std::string& text, int* weight) {
  *weight = 0;
  std::vector<std::string> w(1);
  char last = 0;
  for (char ch : text) {
    const unsigned char u = (unsigned char)ch;
    if (std::isalpha(u)) {
      if (std::isupper(u) && std::islower((unsigned char)last) && !w.back().empty()) w.emplace_back();
      w.back() += char(std::tolower(u));
    } else if (!w.back().empty()) {
      w.emplace_back();
    }
    last = ch;
  }
  auto match = [](const std::string& x, const char* k) {
    const size_t n = std::strlen(k);
    return k[n - 1] == '*' ? x.compare(0, n - 1, k, n - 1) == 0 : x == k;
  };
  for (const std::string& x : w)
    for (const char* k : kWords)
      if (match(x, k)) { *weight = 3; return x; }
  for (const std::string& x : w)
    for (const char* k : kWeakWords)
      if (match(x, k)) { *weight = 2; return x; }
  return "";
}

// "maqam NAME" (or makam) in a piece's names: that maqam of the table.
const Maqam* namedInTitle(const std::string& text) {
  static const bool kOff = knob("PJ_MAQAM_TITLE", 1) <= 0;  // (0, "off", "no": as the other knobs)
  if (kOff) return nullptr;
  std::string low;
  for (char ch : text) low += char(std::tolower((unsigned char)ch));
  for (const char* key : {"maqam ", "makam "})
    for (size_t at = low.find(key); at != std::string::npos; at = low.find(key, at + 1)) {
      const size_t from = at + std::strlen(key);
      size_t to = from;
      while (to < low.size() && std::isalpha((unsigned char)low[to])) ++to;
      if (const Maqam* m = byName(low.substr(from, to - from))) return m;
    }
  return nullptr;
}

const char* kName[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};

void set(MaqamReading& r, const Maqam& m, int tonic) {
  r.maqam = m.name;
  r.tonic = tonic;
  r.tuning.on = true;
  r.tuning.tonic = tonic;
  r.tuning.maqam = m.name;
  for (int i = 0; i < 12; ++i) r.tuning.cents[(tonic + i) % 12] = m.c[i] - 100 * i;
}

// Pure fifths alone, for the keys' use h.
void frame(MaqamReading& r, const double* h) {
  int cut = 0;  // (the fifth from this key up is the one left out)
  double least = 1e9;
  for (int p = 0; p < 12; ++p) {
    const double w = std::min(h[p], h[(p + 7) % 12]) + 0.01 * (h[p] + h[(p + 7) % 12]);
    if (w < least) { least = w; cut = p; }
  }
  double mean = 0, all = 0;
  for (int k = 0; k < 12; ++k) {
    const int key = (cut + 7 * (k + 1)) % 12;
    r.tuning.cents[key] = 2.0 * k;
    mean += h[key] * 2.0 * k;
    all += h[key];
  }
  r.tuning.on = true;
  for (double& c : r.tuning.cents) c -= all > 0 ? mean / all : 11;
}

}  // namespace

bool setMaqam(const std::string& s) {
  const std::string n = s.substr(0, s.find(':'));
  if (n != "auto" && n != "off" && !byName(n)) return false;
  gAsk = s;
  return true;
}

MaqamReading readMaqam(const MaqamInput& in) {
  MaqamReading r;
  const char* env = std::getenv("PJ_DIRECTOR_MAQAM");
  std::string ask = !gAsk.empty() ? gAsk : env && *env ? env : "auto";
  size_t colon = ask.find(':');
  // (PJ_DIRECTOR_MAQAM is held to what -maqam is, setMaqam: a name not of the table is said and the piece read by
  // itself, where it was passed over without a word; and a tonic that is not a number, "hijaz:" or "rast:abc", is
  // said and the tonic read from the piece, where atoi made it 0, C)
  if (gAsk.empty() && ask != "auto" && ask.substr(0, colon) != "auto" && ask.substr(0, colon) != "off" && !byName(ask.substr(0, colon))) {
    static bool said = false;
    if (!said) std::fprintf(stderr, "PJ_DIRECTOR_MAQAM=%s: no such maqam (auto, off or one of the table, src/maqam.cc): the piece is read by itself\n", ask.c_str());
    said = true;
    ask = "auto";
    colon = std::string::npos;
  }
  const std::string askName = ask.substr(0, colon);
  int askTonic = -1;
  if (colon != std::string::npos) {
    const std::string num = ask.substr(colon + 1);
    const bool digits = !num.empty() && num.size() <= 3 && num.find_first_not_of("0123456789", num[0] == '-' ? 1 : 0) == std::string::npos && num != "-";
    if (digits) askTonic = ((std::atoi(num.c_str()) % 12) + 12) % 12;
    else {
      static bool said = false;
      if (!said) std::fprintf(stderr, "the maqam asked, %s: its tonic is not a number (a pitch class, 0 = C .. 11 = B): read from the piece\n", ask.c_str());
      said = true;
    }
  }
  // (a broken file's notes: a key outside 0 .. 127 is left out, a note ending before it starts has no length, and
  // the ticks a quarter are at least 1, so nothing is indexed under 0 and no loop starts from a negative tick)
  const int div = std::max(1, in.div);

  // Each pitch class by how long it sounds (a note at most a bar), all and in the bass; the notes the
  // file itself bends by about a quarter tone.
  double h[12] = {}, b[12] = {}, total = 0, bassTotal = 0;
  int own = 0, exotic = 0, rock = 0;
  for (const MaqamInput::Note& n : in.notes) {
    if (n.key < 0 || n.key > 127) continue;
    const double len = std::clamp(double(n.tickOff - n.tick) / div, 0.0, 4.0);
    h[n.key % 12] += len;
    total += len;
    if (n.key < 52) { b[n.key % 12] += len; bassTotal += len; }
    // (40 to 65 c on the wheel's usual two semitones)
    own += std::abs(n.bend) >= 1600 && std::abs(n.bend) <= 2700;
    rock += n.program == 29 || n.program == 30;
    switch (n.program + 1) {  // sitar, banjo, shamisen, koto, bagpipe, fiddle, shanai, dulcimer, shakuhachi, pan flute
      case 105: case 106: case 107: case 108: case 110: case 111: case 112: case 16: case 76: case 78: ++exotic; break;
      default: break;
    }
  }
  const Maqam* asked = askName != "auto" && askName != "off" ? byName(askName) : nullptr;
  // (a short piece is not judged by its notes; one that names its maqam in its title is still read, lens review
  // Td252b7ba)
  if (total <= 0 || (in.notes.size() < 16 && !asked && !namedInTitle(in.text))) return r;
  // A string band (country, bluegrass) is never read as Arabic or Middle Eastern, whatever its tune is called and
  // however its banjo and fiddle count among the instruments below (the owner, 2026-12-18: "ok for middle east tuning,
  // but not for bluegrass"). -play's own rule (src/midifile.cc, stringBand): the banjo and the fiddle a tenth of the
  // notes, with the acoustic guitars a quarter, two instruments at least, hardly any orchestra, brass, synth or
  // distortion. Only a maqam asked for by name (PJ_DIRECTOR_MAQAM, -maqam) still tunes it.
  if (!asked) {
    double all = double(in.notes.size()) + double(in.drums.size()), picked = 0, guitars = 0, others = 0;
    double byProgram[128] = {};
    for (const MaqamInput::Note& n : in.notes) {
      const int p = n.program;
      if (p < 0 || p > 127) continue;
      picked += p == 105 || p == 110;
      guitars += p == 24 || p == 25;
      byProgram[p] += 1;
      others += p == 29 || p == 30 || (p >= 40 && p <= 43) || (p >= 48 && p <= 51) || (p >= 56 && p <= 63) || (p >= 68 && p <= 71) || (p >= 80 && p <= 103);
    }
    int band = 0;
    for (double c : byProgram) band += c > 0 && c >= 0.03 * all;
    if (band >= 2 && all >= 100 && picked >= 0.1 * all && picked + guitars >= 0.25 * all && others <= 0.1 * all) {
      if (namedInTitle(in.text)) r.why = "a string band: no maqam read from its name";
      return r;
    }
  }
  for (int i = 0; i < 12; ++i) { h[i] /= total; b[i] = bassTotal > 0.02 * total ? b[i] / bassTotal : h[i]; }
  const bool ownTones = own >= 12 && own >= 0.01 * double(in.notes.size());
  const bool rockBand = rock >= 0.03 * double(in.notes.size());  // (the overdriven guitars)
  const bool exoticBand = exotic >= 0.1 * double(in.notes.size());
  int hand = 0;  // (bongos, congas, tambourine, clap, GM2's shaker and bells, castanets, surdos: what a darbuka, a riqq are typed on)
  for (const auto& [t, k] : in.drums)
    hand += k == 39 || k == 54 || (k >= 60 && k <= 64) || (k >= 82 && k <= 87);
  const bool handDrums = in.drums.size() >= 32 && hand >= 0.4 * double(in.drums.size());
  int wordPoints = 0;
  const std::string word = wordIn(in.text, &wordPoints);

  // The tonic: the note the bass rests on and the tune keeps to (a drone, a pedal).
  int tonic = 0;
  double best = -1;
  for (int t = 0; t < 12; ++t) {
    const double s = b[t] + 0.7 * h[t] + 0.15 * h[(t + 7) % 12];
    if (s > best) { best = s; tonic = t; }
  }
  if (askTonic >= 0) tonic = askTonic;
  auto d = [&](int i) { return h[(tonic + i) % 12]; };
  // How much of the music is triads on other roots than the tonic (Western harmony: a maqam has a drone).
  double moving = 0;
  {
    std::vector<std::pair<long, int>> ev;  // (tick, +-(key + 1))
    long end = 0;
    for (const MaqamInput::Note& n : in.notes) {
      if (n.key < 0 || n.key > 127) continue;
      // (a note of no length, or ending before it begins: its off would sort before its on and leave the key sounding
      // to the scan's end; lens review T68d172e7)
      if (n.tickOff <= n.tick) continue;
      ev.push_back({n.tick, n.key + 1});
      ev.push_back({n.tickOff, -(n.key + 1)});
      end = std::max(end, n.tickOff);
    }
    std::sort(ev.begin(), ev.end(), [](auto& x, auto& y) { return x.first != y.first ? x.first < y.first : x.second < y.second; });
    int count[12] = {}, sounding[128] = {};
    size_t e = 0;
    long beats = 0, triads = 0;
    end = std::min(end, 20000L * div);  // (a malformed file: not for ever)
    for (long t = div / 4; t < end; t += div) {
      for (; e < ev.size() && ev[e].first <= t; ++e) {
        int& c = count[(std::abs(ev[e].second) - 1) % 12];
        c = std::max(0, c + (ev[e].second > 0 ? 1 : -1));
        int& k = sounding[(std::abs(ev[e].second) - 1) & 127];
        k = std::max(0, k + (ev[e].second > 0 ? 1 : -1));
      }
      int low = 0;
      while (low < 128 && !sounding[low]) ++low;
      ++beats;
      for (int q = 0; q < 12; ++q)
        if (q != tonic && low % 12 != tonic && count[q] && count[(q + 7) % 12] && (count[(q + 3) % 12] || count[(q + 4) % 12])) { ++triads; break; }
    }
    moving = beats ? double(triads) / double(beats) : 0;
  }
  const double drone = b[tonic];
  const double color = d(1) + d(2) + d(3) + d(4);
  // An augmented second over the tonic, 1 and 4 with hardly 2 and 3 (hijaz); over the second degree, 3
  // and 6 without 4 and 5 (nikriz); the low fourth, 3 and 4 side by side without the fourth (saba).
  const bool hijaz = color > 0.02 && d(1) >= 0.2 * color && d(4) >= 0.2 * color && d(1) + d(4) >= 0.5 * color && d(1) >= d(3);
  const bool clear = hijaz && d(1) + d(4) >= 0.75 * color;
  const bool nikriz = !hijaz && d(3) >= 0.04 && d(6) >= 0.04 && d(2) >= 0.03 && d(4) <= 0.25 * d(3) && d(5) <= 0.5 * d(6);
  const bool saba = !hijaz && !nikriz && d(3) >= 0.06 && d(4) >= 0.06 && d(1) + d(2) >= 0.05 && d(5) <= 0.3 * d(4) && d(7) <= 0.08;
  const bool augmented = hijaz || nikriz;
  // (malfuf is the tresillo too, half the world's; the others, whole, are the region's)
  const bool cycle = in.iqa.n > 0 && in.iqa.score >= 0.7 && std::strcmp(in.iqa.name, "malfuf") != 0;
  // The evidence, in points: what it is called 3 (or 2); its own quarter tones 3; the scale's augmented second
  // 2 (a clear one; 1 mixed); a drone in the bass 1; a cycle of its rhythms 1; the hand drums 1; the instruments 1; against it: chords
  // moving on other roots 2 (some: 1), a jazz band 2. Five of them; or four with the augmented second in
  // it; or, called so by name (3), no rock or jazz, a cycle of its rhythms or chords
  // that do not move under a minor third or an augmented second. The name or the quarter tones alone are not enough, nor a scale with nothing else (Spanish, klezmer,
  // metal).
  int score = wordPoints + (ownTones ? 3 : 0) + (clear ? 2 : hijaz || nikriz || saba ? 1 : 0) + (drone >= 0.45 ? 1 : 0) +
              (cycle ? 1 : 0) + (handDrums ? 1 : 0) + (exoticBand ? 1 : 0) - (moving >= 0.25 ? 2 : moving >= 0.12 ? 1 : 0) - (in.jazz || rockBand ? 2 : 0);
  r.eastern = score >= 5 || (score >= 4 && augmented) ||
              (wordPoints >= 3 && !in.jazz && !rockBand && (cycle || (moving < 0.25 && (augmented || d(3) > d(4)))));
  // (nothing in its name nor its drums: a scale over a drone alone is anybody's)
  if (word.empty() && !handDrums && !cycle && !ownTones) r.eastern = false;
  r.ownTones = r.eastern && ownTones;
  r.tonic = tonic;

  // Which maqam: the third, the second, the sixth and the seventh over the tonic. A sequence typed on a
  // keyboard has no neutral degree: it is bayati or rast only where its typist wavered between the two
  // keys about one (the second both ways under a minor third; the third both ways).
  const bool minorThird = d(3) > 2 * d(4), bothThirds = d(3) >= 0.02 && d(4) >= 0.02 && std::min(d(3), d(4)) >= 0.4 * std::max(d(3), d(4));
  const bool bothSeconds = d(1) >= 0.02 && d(2) >= 0.02 && std::min(d(1), d(2)) >= 0.4 * std::max(d(1), d(2));
  const bool bothSevenths = d(10) >= 0.02 && d(11) >= 0.02;
  const char* m = nullptr;
  if (hijaz) m = d(11) >= 0.03 && d(11) > 2 * d(10) && d(8) > 2 * d(9) ? "hijazkar" : "hijaz";
  else if (nikriz) m = "nikriz";
  else if (saba) m = "saba";
  else if (minorThird && bothSeconds) m = "bayati";
  else if (score >= 5 && bothThirds && d(4) >= d(3) && d(2) > d(1) && (bothSevenths || d(10) + d(11) >= 0.02)) m = "rast";
  else if (minorThird) m = d(1) > 2 * d(2) ? "kurd" : "nahawand";
  const Maqam* use = m ? byName(m) : nullptr;
  bool forced = false;
  if (asked) { use = asked; forced = true; }
  // (a piece that names its maqam, "maqam rast" in its title: that one, on the tonic read; a typed rast or bayati has
  // no neutral key to be read by. PJ_MAQAM_TITLE=0: not.)
  bool titled = false;
  if (!asked && askName == "auto")
    if (const Maqam* t = namedInTitle(in.text)) { use = t; titled = true; r.eastern = true; }

  char why[500];
  std::snprintf(why, sizeof why, "%s (%d points: %s%s%s%s%s%s%s%s%s; the bass on %s %.0f %%, triads on other roots %.0f %%)",
                r.eastern ? "Arabic or Middle Eastern" : "not Middle Eastern", score,
                word.empty() ? "no word" : ("\"" + word + "\" in its name").c_str(), clear ? ", an augmented second over the tonic" : hijaz ? ", an augmented second, mixed" : "",
                nikriz ? ", an augmented second over the second degree" : saba ? ", a low fourth" : "", drone >= 0.45 ? ", a drone" : "",
                cycle ? ", a cycle of its rhythms" : "", handDrums ? ", hand drums" : "", exoticBand ? ", its instruments" : "", ownTones ? ", its own quarter tones" : "", in.jazz ? ", jazz" : rockBand ? ", rock guitars" : "",
                kName[tonic], 100 * drone, 100 * moving);
  r.why = why;
  if (forced || titled || (r.eastern && use && !r.ownTones && moving < 0.3 && askName != "off")) {
    set(r, *use, tonic);
    // The degree the typist preferred is the neutral one.
    if (r.maqam == "bayati" && d(2) > d(1)) {
      r.tuning.cents[(tonic + 1) % 12] = -10;
      r.tuning.cents[(tonic + 2) % 12] = -52;
    }
    if (r.maqam == "saba") r.tuning.cents[(tonic + (d(2) > d(1) ? 1 : 2)) % 12] = d(2) > d(1) ? -10 : 4;
    r.why += "\n  the tuning: maqam " + r.maqam + " on " + kName[tonic] + (forced ? " (asked)" : titled ? " (named in its title)" : "") + ", cents against equal temperament:";
    for (int i = 0; i < 12; ++i) {
      char t[32];
      std::snprintf(t, sizeof t, " %s %+.0f", kName[(tonic + i) % 12], r.tuning.cents[(tonic + i) % 12]);
      r.why += t;
    }
  } else if (r.ownTones && askName != "off" && [&] {
    // Each key's time, and of it what one steady bend of 35 to 65 c holds: three quarters of it, that is the key's pitch.
    double all[12] = {}, bent[12] = {}, sum[12] = {};
    for (const MaqamInput::Note& n : in.notes) {
      if (n.key < 0 || n.key > 127) continue;
      const double len = std::clamp(double(n.tickOff - n.tick) / div, 0.0, 4.0), c = n.bend * 200.0 / 8192;
      all[n.key % 12] += len;
      if (!n.moved && std::fabs(c) >= 35 && std::fabs(c) <= 65) { bent[n.key % 12] += len; sum[n.key % 12] += len * c; }
    }
    bool any = false;
    double c[12] = {};
    for (int i = 0; i < 12; ++i) {
      if (bent[i] < 2 || bent[i] < 0.75 * all[i]) continue;
      c[i] = sum[i] / bent[i];
      any = r.absorbed[i] = true;
    }
    if (!any) return false;
    // The tonic: the neutral tone is bayati's second, or rast's third or seventh, over the note the bass
    // rests on and ends on.
    long endTick = 0;
    for (const MaqamInput::Note& n : in.notes) endTick = std::max(endTick, n.tick);
    int lastKey = 128, lastPc = -1;
    for (const MaqamInput::Note& n : in.notes)
      if (n.tick >= endTick - 2 * in.div && n.key < lastKey) { lastKey = n.key; lastPc = n.key % 12; }
    double top = -1;
    const char* name = "bayati";
    for (int i = 0; i < 12; ++i) {
      if (!r.absorbed[i]) continue;
      // (the neutral tone's key: over it when the bend lowers it; a sixth: husayni's place, bayati's kin, which the table has not: named bayati)
      const int up = c[i] < 0 ? 0 : 1;
      const struct { int below; const char* name; } kAs[] = {{2 - up, "bayati"}, {9 - up, "bayati"}, {4 - up, "rast"}, {11 - up, "rast"}};
      for (const auto& a : kAs) {
        const int t = (i - a.below + 12) % 12;
        // (and it should have a place for every neutral tone of the file)
        double fits = 0;
        for (int j = 0; j < 12; ++j)
          if (r.absorbed[j]) {
            const int k = (j - t + 12) % 12 + (c[j] < 0 ? 0 : 1);
            fits += std::strcmp(a.name, "bayati") == 0 ? k == 2 || k == 9 : k == 4 || k == 11;
          }
        const double s = b[t] + 0.7 * h[t] + 0.15 * h[(t + 7) % 12] + (t == lastPc ? 0.3 : 0.0) + 0.5 * (fits - 1);
        if (s > top) { top = s; tonic = t; name = a.name; }
      }
    }
    // The other keys: pure fifths from it.
    set(r, *byName("kurd"), tonic);
    r.maqam = name;
    // (the tuning's name too, for those who play in its steps, src/sing_tarab.h: it stayed "kurd", whose second is a
    // semitone, under a piece read as bayati or rast)
    if (const Maqam* named = byName(name)) r.tuning.maqam = named->name;
    for (int i = 0; i < 12; ++i) {
      if (r.absorbed[i]) r.tuning.cents[i] = float(c[i]);
    }
    return true;
  }()) {
    r.why += "\n  the tuning: the file's own, for the whole band: " + r.maqam + " on " + kName[tonic] + ", cents against equal temperament:";
    for (int i = 0; i < 12; ++i) {
      char t[32];
      const int k = (tonic + i) % 12;
      std::snprintf(t, sizeof t, " %s %+.0f%s", kName[k], r.tuning.cents[k], r.absorbed[k] ? " (its own)" : "");
      r.why += t;
    }
  } else if (r.eastern && askName != "off") {
    // Any other Arabic piece (the owner, 2026-11-29: this tuning for all of them): no neutral degree
    // made out, or chords moving, or quarter tones kept on the wheel: pure fifths alone, at most some 12 c from
    // equal temperament. The chain broken where the piece has least use of a fifth, its middle (by use) at 0.
    frame(r, h);
    r.tonic = tonic;
    r.why += std::string("\n  the tuning: pure fifths, cents against equal temperament") + (r.ownTones ? " (and the file's own quarter tones on the wheel)" : "") + ":";
    for (int i = 0; i < 12; ++i) {
      char t[32];
      std::snprintf(t, sizeof t, " %s %+.0f", kName[(tonic + i) % 12], r.tuning.cents[(tonic + i) % 12]);
      r.why += t;
    }
  } else if (r.eastern) {
    r.why += "\n  the tuning: equal temperament (asked)";
  }
  return r;
}

}  // namespace pajupilli
