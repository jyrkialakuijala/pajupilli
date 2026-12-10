// -out_mp4's falling notes: src/keysvideo.h.
#include "keysvideo.h"

#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "knob.h"
#include "organ.h"
#include "rng.h"

namespace pajupilli {

namespace {

struct KNote {
  double on = 0, off = -1;  // s (off < 0: still down)
  int ch = 0, raw = 0, key = 60, vel = 64, track = 0, role = -1, staff = 0;
  bool rings = false;
  int hand = 0;        // the colour: 0 right hand / main manual, 1 left hand / Pedal, 2 Swell, 3 Positiv
  double tailEnd = 0;  // its ring under the pedal ends (s; <= off: none)
  int organDiv = -1;   // a church organ's division (0 Hauptwerk, 1 Swell, 2 Positiv, 3 Pedal; -1: not the organ's)
};
struct KPedal { double t; int ch; float depth; };

std::mutex gMutex;
std::atomic<bool> gOn{false};
std::vector<KNote> gNotes;
std::vector<KPedal> gPedal;
std::map<int, size_t> gOpen;  // ch * 128 + raw -> its note
std::vector<std::pair<double, std::string>> gReg;  // the organ's registrations, as drawn
std::vector<std::pair<double, float>> gSwell;      // ... its swell box's opening
struct SungPoint { double t; float midi, db; };
std::map<uint32_t, std::vector<SungPoint>> gSung;  // the singers' pitch as sung, by singer
std::string gTitle, gComposer;
bool gScore = false;

}  // namespace

void keysVideoEnable(bool on) { gOn = on; }
bool keysVideoEnabled() { return gOn; }

void keysVideoBegin(const std::string& title, const std::string& composer, bool score) {
  if (!gOn) return;
  std::lock_guard<std::mutex> lock(gMutex);
  gNotes.clear(), gPedal.clear(), gOpen.clear(), gReg.clear(), gSwell.clear(), gSung.clear();
  gTitle = title, gComposer = composer, gScore = score;
}

void keysVideoNoteOff(double t, int ch, int raw) {
  if (!gOn) return;
  std::lock_guard<std::mutex> lock(gMutex);
  auto it = gOpen.find(ch * 128 + raw);
  if (it == gOpen.end()) return;
  gNotes[it->second].off = std::max(t, gNotes[it->second].on + 0.01);
  gOpen.erase(it);
}

void keysVideoNoteOn(double t, int ch, int raw, int key, int vel, int track, int role, bool rings, int staff) {
  if (!gOn) return;
  keysVideoNoteOff(t, ch, raw);  // (the same key again: the one before lets go)
  std::lock_guard<std::mutex> lock(gMutex);
  KNote n;
  n.on = std::max(0.0, t), n.ch = ch, n.raw = raw, n.key = std::clamp(key, 0, 127), n.vel = std::clamp(vel, 1, 127);
  n.track = track, n.role = role, n.rings = rings, n.staff = staff;
  gOpen[ch * 128 + raw] = gNotes.size();
  gNotes.push_back(n);
}

void keysVideoOrganNote(double t, int ch, int raw, int key, int vel, int track, int div) {
  if (!gOn) return;
  keysVideoNoteOn(t, ch, raw, key, vel, track, div == 0 ? 0 : div == 3 ? 1 : div == 1 ? 2 : 3, false);
  std::lock_guard<std::mutex> lock(gMutex);
  gNotes.back().organDiv = std::clamp(div, 0, 3);
}

void keysVideoRegistration(double t, const std::string& stops) {
  if (!gOn) return;
  std::lock_guard<std::mutex> lock(gMutex);
  gReg.push_back({std::max(0.0, t), stops});
}

void keysVideoSwell(double t, double opening) {
  if (!gOn) return;
  std::lock_guard<std::mutex> lock(gMutex);
  gSwell.push_back({std::max(0.0, t), float(std::clamp(opening, 0.0, 1.0))});
}

void keysVideoAllOff(double t, int ch) {
  if (!gOn) return;
  std::vector<int> raws;
  {
    std::lock_guard<std::mutex> lock(gMutex);
    for (const auto& [k, i] : gOpen)
      if (k / 128 == ch) raws.push_back(k % 128);
  }
  for (int r : raws) keysVideoNoteOff(t, ch, r);
}

void keysVideoPedal(double t, int ch, int value) {
  if (!gOn) return;
  std::lock_guard<std::mutex> lock(gMutex);
  gPedal.push_back({std::max(0.0, t), ch, float(std::clamp(value, 0, 127)) / 127.0f});
}

void keysVideoSungPhrase(uint32_t singer, const float* pcm, size_t n, double t0, double fs, const std::vector<KeysSungSpan>& notes) {
  if (!gOn || !pcm || n == 0) return;
  std::vector<SungPoint> pts;
  double last = -1e9;
  for (const KeysSungSpan& sn : notes) {
    const double hz = 440 * std::pow(2.0, (sn.midi - 69) / 12);
    // (the lags of 3.5 semitones either side; a window of 30 ms or 2.5 of the lowest periods)
    const double lagLo = fs / (hz * std::pow(2.0, 3.5 / 12)), lagHi = fs / (hz * std::pow(2.0, -3.5 / 12));
    const long a = long(std::floor(lagLo)), b = long(std::ceil(lagHi)) + 1;
    const long W = std::max(long(0.030 * fs), long(2.5 * lagHi));
    for (double t = std::max(sn.at - 0.02, last + 0.006); t < sn.at + sn.len; t += 0.006) {
      const long c = std::lround((t - t0) * fs), i0 = c - W / 2;
      if (i0 < 0 || i0 + W + b >= long(n)) continue;
      double energy = 0;
      for (long i = i0; i < i0 + W; ++i) energy += double(pcm[i]) * pcm[i];
      if (energy <= 1e-12) continue;
      std::vector<double> r(size_t(b - a + 1));
      for (long lag = a; lag <= b; ++lag) {
        double xy = 0, xx = 0;
        for (long i = i0; i < i0 + W; ++i) xy += double(pcm[i]) * pcm[i + lag], xx += double(pcm[i]) * pcm[i] + double(pcm[i + lag]) * pcm[i + lag];
        r[size_t(lag - a)] = xx > 0 ? 2 * xy / xx : 0;
      }
      size_t k = 1;
      for (size_t q = 1; q + 1 < r.size(); ++q)
        if (r[q] > r[k]) k = q;
      if (k == 0 || k + 1 >= r.size() || r[k] < 0.55) continue;  // (unvoiced, or no clear period: a gap in the line)
      const double den = r[k - 1] - 2 * r[k] + r[k + 1];
      const double lag = double(a + long(k)) + (den < 0 ? 0.5 * (r[k - 1] - r[k + 1]) / den : 0);
      const double m = 69 + 12 * std::log2(fs / lag / 440);
      if (!std::isfinite(m) || std::fabs(m - sn.midi) > 3.6) continue;  // (only what lies in the window searched)
      pts.push_back({t, float(m), float(10 * std::log10(energy / W + 1e-20))});
      last = t;
    }
  }
  std::lock_guard<std::mutex> lock(gMutex);
  std::vector<SungPoint>& all = gSung[singer];
  all.insert(all.end(), pts.begin(), pts.end());
}

bool keysVideoHasNotes() {
  std::lock_guard<std::mutex> lock(gMutex);
  return !gNotes.empty();
}

namespace {

struct Rgb { float r, g, b; };
Rgb mix(Rgb a, Rgb b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t}; }
Rgb scale(Rgb a, float s) { return {a.r * s, a.g * s, a.b * s}; }
Rgb c8(int r, int g, int b) { return {float(r), float(g), float(b)}; }

struct Theme {
  const char* name;
  Rgb bgTop, bgBottom;
  bool light;            // a light paper: the guides dark, the title ink
  Rgb hand[4];           // right hand / main manual, left hand / Pedal, Swell, Positiv
  Rgb white, black, felt, panel;
  Rgb title;             // the title card's text
};

// (each pair's luminance well apart: the right hand and the left are told apart without their hues)
const Theme kThemes[] = {
    {"slate", c8(36, 42, 49), c8(22, 26, 31), false,
     {c8(216, 178, 106), c8(92, 146, 166), c8(188, 120, 108), c8(146, 176, 124)},
     c8(238, 234, 223), c8(27, 27, 30), c8(112, 38, 42), c8(19, 22, 26), c8(232, 226, 212)},
    {"ivory", c8(247, 244, 237), c8(234, 230, 220), true,
     {c8(52, 55, 62), c8(128, 150, 174), c8(150, 96, 86), c8(112, 136, 96)},
     c8(253, 251, 246), c8(30, 30, 33), c8(118, 40, 44), c8(38, 40, 45), c8(40, 42, 48)},
    {"parchment", c8(241, 229, 205), c8(226, 210, 180), true,
     {c8(40, 50, 80), c8(160, 112, 66), c8(124, 58, 70), c8(86, 118, 88)},
     c8(251, 245, 231), c8(34, 30, 28), c8(104, 40, 40), c8(46, 38, 32), c8(42, 46, 70)},
    {"sage", c8(233, 232, 222), c8(218, 221, 206), true,
     {c8(58, 94, 70), c8(190, 128, 98), c8(118, 98, 142), c8(184, 156, 84)},
     c8(251, 249, 241), c8(35, 40, 36), c8(92, 50, 44), c8(42, 50, 44), c8(46, 66, 52)},
    {"night", c8(18, 22, 37), c8(9, 11, 21), false,
     {c8(228, 224, 214), c8(104, 126, 190), c8(204, 150, 172), c8(146, 190, 170)},
     c8(236, 234, 228), c8(20, 20, 24), c8(92, 30, 52), c8(9, 11, 19), c8(230, 226, 216)},
    {"walnut", c8(60, 44, 33), c8(39, 28, 21), false,
     {c8(238, 216, 172), c8(184, 112, 70), c8(152, 164, 120), c8(132, 152, 184)},
     c8(241, 233, 215), c8(25, 20, 18), c8(122, 40, 36), c8(29, 21, 17), c8(240, 228, 204)},
};

bool isBlack(int k) {
  const int p = k % 12;
  return p == 1 || p == 3 || p == 6 || p == 8 || p == 10;
}

// The hands of a piano part (or of an organ played on one manual): by its tracks when it has two of fair size,
// else chord by chord, each hand within its reach, not crossing the other, near where it was.
const char* splitHands(std::vector<KNote>& notes, const std::vector<size_t>& idx) {
  if (idx.empty()) return "";
  {  // (a score's: by its staves, the treble the right hand)
    size_t known = 0;
    for (size_t i : idx) known += notes[i].staff > 0;
    if (known * 10 >= idx.size() * 9) {
      for (size_t i : idx) notes[i].hand = notes[i].staff == 1 ? 0 : notes[i].staff > 1 ? 1 : notes[i].key >= 60 ? 0 : 1;
      return "the staves";
    }
  }
  std::map<int, std::pair<int, double>> tracks;  // track -> count, key sum
  for (size_t i : idx) ++tracks[notes[i].track].first, tracks[notes[i].track].second += notes[i].key;
  int big = 0;
  for (const auto& [t, c] : tracks) big += c.first >= int(idx.size()) / 10;
  if (tracks.size() >= 2 && big >= 2) {
    double mean = 0;
    for (size_t i : idx) mean += notes[i].key;
    mean /= double(idx.size());
    for (size_t i : idx) notes[i].hand = tracks[notes[i].track].second / tracks[notes[i].track].first >= mean ? 0 : 1;
    return "the tracks";
  }
  std::vector<int> keys;
  for (size_t i : idx) keys.push_back(notes[i].key);
  std::sort(keys.begin(), keys.end());
  double lc = keys[keys.size() / 4], rc = keys[keys.size() * 3 / 4];
  if (rc - lc < 12) { const double m = 0.5 * (lc + rc); lc = m - 6, rc = m + 6; }
  std::vector<size_t> order = idx;
  std::sort(order.begin(), order.end(), [&](size_t a, size_t b) { return notes[a].on != notes[b].on ? notes[a].on < notes[b].on : notes[a].key < notes[b].key; });
  std::vector<std::pair<double, int>> held[2];  // (off, key) still down
  for (size_t a = 0; a < order.size();) {
    size_t b = a;
    while (b < order.size() && notes[order[b]].on - notes[order[a]].on < 0.035) ++b;
    const double now = notes[order[a]].on;
    for (auto& h : held) h.erase(std::remove_if(h.begin(), h.end(), [&](const std::pair<double, int>& x) { return x.first <= now + 0.01; }), h.end());
    std::vector<size_t> ch(order.begin() + long(a), order.begin() + long(b));
    std::sort(ch.begin(), ch.end(), [&](size_t x, size_t y) { return notes[x].key < notes[y].key; });
    const size_t n = ch.size();
    size_t best = 0;
    double bestCost = 1e18;
    for (size_t s = 0; s <= n; ++s) {
      int lo[2] = {999, 999}, hi[2] = {-1, -1}, cnt[2] = {0, 0};
      double cost = 0;
      for (int h = 0; h < 2; ++h)
        for (const auto& x : held[h]) lo[h] = std::min(lo[h], x.second), hi[h] = std::max(hi[h], x.second), ++cnt[h];
      for (size_t q = 0; q < n; ++q) {
        const int h = q < s ? 1 : 0, k = notes[ch[q]].key;
        lo[h] = std::min(lo[h], k), hi[h] = std::max(hi[h], k), ++cnt[h];
        cost += 0.4 * std::fabs(k - (h ? lc : rc));
      }
      for (int h = 0; h < 2; ++h) {
        if (cnt[h] && hi[h] - lo[h] > 14) cost += 40.0 * (hi[h] - lo[h] - 14);
        if (cnt[h] > 5) cost += 50.0 * (cnt[h] - 5);
      }
      if (cnt[0] && cnt[1] && hi[1] > lo[0]) cost += 20 + 30.0 * (hi[1] - lo[0]);
      if (cost < bestCost) bestCost = cost, best = s;
    }
    double sum[2] = {0, 0};
    int num[2] = {0, 0};
    for (size_t q = 0; q < n; ++q) {
      const int h = q < best ? 1 : 0;
      KNote& nt = notes[ch[q]];
      nt.hand = h;
      held[h].push_back({nt.off, nt.key});
      sum[h] += nt.key, ++num[h];
    }
    if (num[1]) lc = 0.75 * lc + 0.25 * sum[1] / num[1];
    if (num[0]) rc = 0.75 * rc + 0.25 * sum[0] / num[0];
    if (rc - lc < 7) { const double m = 0.5 * (lc + rc); lc = m - 3.5, rc = m + 3.5; }
    a = b;
  }
  return "the reach";
}

// The sound's length (s) from its header; 0: not read.
double wavSeconds(const std::string& path) {
  std::FILE* f = std::fopen(path.c_str(), "rb");
  if (!f) return 0;
  uint8_t h[12];
  double secs = 0;
  if (std::fread(h, 1, 12, f) == 12 && !std::memcmp(h, "RIFF", 4) && !std::memcmp(h + 8, "WAVE", 4)) {
    uint32_t rate = 0, block = 0;
    uint8_t c[8];
    while (std::fread(c, 1, 8, f) == 8) {
      const uint32_t n = uint32_t(c[4]) | uint32_t(c[5]) << 8 | uint32_t(c[6]) << 16 | uint32_t(c[7]) << 24;
      if (!std::memcmp(c, "fmt ", 4)) {
        uint8_t fm[16];
        if (n < 16 || std::fread(fm, 1, 16, f) != 16) break;
        rate = uint32_t(fm[4]) | uint32_t(fm[5]) << 8 | uint32_t(fm[6]) << 16 | uint32_t(fm[7]) << 24;
        block = uint32_t(fm[12]) | uint32_t(fm[13]) << 8;
        std::fseek(f, long(n - 16 + (n & 1)), SEEK_CUR);
      } else if (!std::memcmp(c, "data", 4)) {
        if (rate && block) secs = double(n) / block / rate;
        break;
      } else {
        std::fseek(f, long(n + (n & 1)), SEEK_CUR);
      }
    }
  }
  std::fclose(f);
  return secs;
}

std::string assText(std::string s) {
  std::string out;
  for (char c : s)
    if (c != '{' && c != '}' && c != '\\' && c != '\n' && c != '\r') out += c;
  while (!out.empty() && out.back() == ' ') out.pop_back();
  while (!out.empty() && out.front() == ' ') out.erase(out.begin());
  return out;
}

std::string assColour(Rgb c) {
  char b[16];
  std::snprintf(b, sizeof b, "&H%02X%02X%02X&", int(c.b), int(c.g), int(c.r));
  return b;
}

// A title worth showing: a score's always; a MIDI file's track name only when it reads as a title, not as a
// sequencer's default or an instrument.
bool titleWorthShowing(const std::string& t, bool score) {
  if (t.empty()) return false;
  if (score) return true;
  std::string l;
  for (char c : t) l += char(std::tolower(static_cast<unsigned char>(c)));
  bool letters = false;
  for (char c : l) letters = letters || std::isalpha(static_cast<unsigned char>(c));
  if (!letters) return false;
  for (const char* g : {"track", "untitled", "piano", "organ", "seq", "midi", "copyright", "harpsichord", "staff", "instrument"})
    if (l.rfind(g, 0) == 0) return false;
  return true;
}

// A stop's name as engraved on its button, and its pitch (16', 2 2/3') or its ranks (IV) under it; a coupler's
// manuals (III / II), a tremulant's division.
std::string stopLabel(const std::string& token, std::string* foot) {
  foot->clear();
  static const std::map<std::string, std::pair<const char*, const char*>> kCoupler = {
      {"sw-hw", {"SW / HW", ""}}, {"pos-hw", {"POS / HW", ""}}, {"sw-pos", {"SW / POS", ""}}, {"hw-ped", {"HW / PED", ""}},
      {"sw-ped", {"SW / PED", ""}}, {"pos-ped", {"POS / PED", ""}}, {"tremsw", {"Tremulant", "SW"}}, {"trempos", {"Tremulant", "POS"}},
      {"tremall", {"Tremulant", ""}}, {"tremdoux", {"Trem. doux", ""}}};
  if (auto c = kCoupler.find(token); c != kCoupler.end()) { *foot = c->second.second; return c->second.first; }
  std::string t = token;
  if (t.rfind("j_", 0) == 0) t = t.substr(t.find('_', 2) + 1);
  // (a division's own copy of a name: the Swell's Principal, the Pedal's Mixtur)
  static const std::pair<const char*, const char*> kPrefixed[] = {{"swprincipal", "principal"}, {"swoctave", "octave"}, {"posoctave", "octave"},
                                                                  {"posprincipal", "principal"}, {"pedmixtur", "mixtur"}, {"pedtrompete", "trompete"}};
  for (const auto& [pre, plain] : kPrefixed)
    if (t.rfind(pre, 0) == 0) t = plain + t.substr(std::strlen(pre));
  size_t d = t.size();
  while (d > 0 && std::isdigit(static_cast<unsigned char>(t[d - 1]))) --d;
  const std::string base = t.substr(0, d), digits = t.substr(d);
  // (name; 1: its number its ranks, 2: two ranks)
  static const std::map<std::string, std::pair<const char*, int>> kNames = {
      {"principal", {"Principal", 0}}, {"fluteharm", {"Fl\xc3\xbbte harm.", 0}}, {"octave", {"Octave", 0}}, {"octav", {"Octav", 0}},
      {"quinte", {"Quinte", 0}}, {"superoctave", {"Superoctave", 0}}, {"rohrflote", {"Rohrfl\xc3\xb6te", 0}}, {"mixtur", {"Mixtur", 1}},
      {"cymbel", {"Cymbel", 1}}, {"cimbel", {"Cimbel", 1}}, {"trompete", {"Trompete", 0}}, {"salicional", {"Salicional", 0}},
      {"blockflote", {"Blockfl\xc3\xb6te", 0}}, {"gedackt", {"Gedackt", 0}}, {"bourdon", {"Bourdon", 0}}, {"flute", {"Fl\xc3\xbbte", 0}},
      {"nasard", {"Nasard", 0}}, {"waldflote", {"Waldfl\xc3\xb6te", 0}}, {"terz", {"Terz", 0}}, {"gamba", {"Gamba", 0}},
      {"celeste", {"Voix c\xc3\xa9leste", 0}}, {"fagott", {"Fagott", 0}}, {"trompette", {"Trompette", 0}}, {"oboe", {"Hautbois", 0}},
      {"clairon", {"Clairon", 0}}, {"pleinjeu", {"Plein jeu", 1}}, {"rohrgedackt", {"Rohrgedackt", 0}}, {"gedacktflote", {"Gedacktfl\xc3\xb6te", 0}},
      {"sesquialtera", {"Sesquialtera", 2}}, {"cromorne", {"Cromorne", 0}}, {"gemshorn", {"Gemshorn", 0}}, {"sifflote", {"Siffl\xc3\xb6te", 0}},
      {"scharf", {"Scharf", 1}}, {"dulcian", {"Dulcian", 0}}, {"chamade", {"Chamade", 0}}, {"subbass", {"Subbass", 0}},
      {"octavbass", {"Octavbass", 0}}, {"choralbass", {"Choralbass", 0}}, {"posaune", {"Posaune", 0}}, {"untersatz", {"Untersatz", 0}},
      {"principalbass", {"Principalbass", 0}}, {"violonbass", {"Violonbass", 0}}, {"gedacktbass", {"Gedacktbass", 0}},
      {"contraposaune", {"Contraposaune", 0}}, {"klarine", {"Klarine", 0}}, {"quintadena", {"Quintadena", 0}}, {"rohrflot", {"Rohrfl\xc3\xb6t", 0}},
      {"waltflot", {"Waltfl\xc3\xb6t", 0}}, {"sieflot", {"Siefl\xc3\xb6t", 0}}, {"sesquialter", {"Sesquialter", 2}}, {"scharff", {"Scharff", 1}},
      {"trechterregal", {"Trechterregal", 0}}, {"trommet", {"Trommet", 0}}, {"flot", {"Fl\xc3\xb6t", 0}}, {"nassat", {"Nassat", 0}},
      {"querflot", {"Querfl\xc3\xb6t", 0}}, {"gedacktflot", {"Gedacktfl\xc3\xb6t", 0}}, {"sedetz", {"Sedetz", 0}}, {"tertia", {"Tertia", 2}},
      {"krumphorn", {"Krumphorn", 0}}, {"schalmey", {"Schalmey", 0}}, {"nachthorn", {"Nachthorn", 0}}, {"posaun", {"Posaun", 0}}};
  static const char* kRoman[] = {"", "I", "II", "III", "IV", "V", "VI", "VII"};
  std::string name = base;
  int kind = 0;
  if (auto n = kNames.find(base); n != kNames.end()) name = n->second.first, kind = n->second.second;
  else if (!name.empty()) name[0] = char(std::toupper(static_cast<unsigned char>(name[0])));
  if (kind == 2) *foot = "II";
  else if (kind == 1 && !digits.empty()) *foot = kRoman[std::clamp(std::atoi(digits.c_str()), 0, 7)];
  else if (digits == "223") *foot = "2\xe2\x85\x94'";
  else if (digits == "135") *foot = "1\xe2\x85\x97'";
  else if (digits == "113") *foot = "1\xe2\x85\x93'";
  else if (!digits.empty()) *foot = digits + "'";
  return name;
}

struct Layout {
  int W = 1080, H = 1080;
  int lo = 21, hi = 108;
  int kbTop = 0, kbBottom = 0, line = 0;  // line: the hit line (the felt's top)
  int blackH = 0;
  float x0[128] = {}, x1[128] = {};       // each key's span
  float left = 0, right = 0;
  double pps = 200;                       // px a second
};

class Canvas {
 public:
  Canvas(int w, int h) : w_(w), h_(h), p_(size_t(w) * h * 3) {}
  float* px(int x, int y) { return &p_[(size_t(y) * w_ + x) * 3]; }
  // A rectangle (sub-pixel edges), its colour at alpha a (a vertical ramp from aTop to aBottom).
  void rect(float x0, float y0, float x1, float y1, Rgb c, float aTop, float aBottom = -1) {
    if (aBottom < 0) aBottom = aTop;
    const int ix0 = std::max(0, int(std::floor(x0))), ix1 = std::min(w_, int(std::ceil(x1)));
    const int iy0 = std::max(0, int(std::floor(y0))), iy1 = std::min(h_, int(std::ceil(y1)));
    for (int y = iy0; y < iy1; ++y) {
      const float cy = std::clamp(std::min(float(y + 1), y1) - std::max(float(y), y0), 0.0f, 1.0f);
      const float a = aTop + (aBottom - aTop) * ((y + 0.5f - y0) / std::max(1e-3f, y1 - y0));
      for (int x = ix0; x < ix1; ++x) {
        const float cx = std::clamp(std::min(float(x + 1), x1) - std::max(float(x), x0), 0.0f, 1.0f);
        blend(px(x, y), c, a * cx * cy);
      }
    }
  }
  // A rounded bar with a soft bevel: lighter on its left and top, a thin darker edge; clipped under clipY.
  void bar(float x0, float y0, float x1, float y1, float r, Rgb c, float alpha, float clipY, float clipTop = -1e9f) {
    const float hx = 0.5f * (x1 - x0), hy = 0.5f * (y1 - y0), cx = 0.5f * (x0 + x1), cy = 0.5f * (y0 + y1);
    r = std::min({r, hx, hy});
    const Rgb edge = scale(c, 0.68f), light = mix(c, c8(255, 255, 255), 0.16f);
    const int ix0 = std::max(0, int(std::floor(x0))), ix1 = std::min(w_, int(std::ceil(x1)));
    const int iy0 = std::max({0, int(std::floor(y0)), int(std::floor(clipTop))}), iy1 = std::min({h_, int(std::ceil(y1)), int(std::ceil(clipY))});
    for (int y = iy0; y < iy1; ++y) {
      const float clip = std::clamp(clipY - y, 0.0f, 1.0f) * std::clamp(y + 1 - clipTop, 0.0f, 1.0f);
      for (int x = ix0; x < ix1; ++x) {
        const float qx = std::fabs(x + 0.5f - cx) - hx + r, qy = std::fabs(y + 0.5f - cy) - hy + r;
        const float d = std::hypot(std::max(qx, 0.0f), std::max(qy, 0.0f)) + std::min(std::max(qx, qy), 0.0f) - r;
        const float cov = std::clamp(0.5f - d, 0.0f, 1.0f) * clip;
        if (cov <= 0) continue;
        // (the bevel: light from the upper left, over the first 2 px; the edge the last 1.2 px)
        const float fromL = x + 0.5f - x0, fromT = y + 0.5f - y0;
        Rgb col = c;
        const float lit = std::max(std::clamp(1 - fromL / 2.5f, 0.0f, 1.0f), std::clamp(1 - fromT / 2.5f, 0.0f, 1.0f));
        col = mix(col, light, 0.7f * lit);
        col = mix(col, edge, std::clamp(1.0f + d / 1.2f, 0.0f, 1.0f) * 0.8f);
        blend(px(x, y), col, alpha * cov);
      }
    }
  }
  // Light added as a screen, an ellipse's soft fall-off (a Gaussian), above y = base only.
  void glow(float cx, float base, float rx, float ry, Rgb c, float amount) {
    const int ix0 = std::max(0, int(cx - 2.5f * rx)), ix1 = std::min(w_, int(cx + 2.5f * rx) + 1);
    const int iy0 = std::max(0, int(base - 2.5f * ry)), iy1 = std::min(h_, int(base));
    for (int y = iy0; y < iy1; ++y)
      for (int x = ix0; x < ix1; ++x) {
        const float dx = (x + 0.5f - cx) / rx, dy = (y + 0.5f - base) / ry;
        const float a = amount * std::exp(-0.5f * (dx * dx + dy * dy));
        float* p = px(x, y);
        p[0] = 255 - (255 - p[0]) * (1 - a * c.r / 255);
        p[1] = 255 - (255 - p[1]) * (1 - a * c.g / 255);
        p[2] = 255 - (255 - p[2]) * (1 - a * c.b / 255);
      }
  }
  // A disc, its colour from cTop at its top to cBottom at its bottom; feather: its edge's softness (px).
  void disc(float cx, float cy, float r, Rgb cTop, Rgb cBottom, float alpha, float feather = 1.0f) {
    const int ix0 = std::max(0, int(cx - r - feather - 1)), ix1 = std::min(w_, int(cx + r + feather + 2));
    const int iy0 = std::max(0, int(cy - r - feather - 1)), iy1 = std::min(h_, int(cy + r + feather + 2));
    for (int y = iy0; y < iy1; ++y) {
      const Rgb c = mix(cTop, cBottom, std::clamp((y + 0.5f - (cy - r)) / (2 * r), 0.0f, 1.0f));
      for (int x = ix0; x < ix1; ++x) {
        const float d = std::hypot(x + 0.5f - cx, y + 0.5f - cy) - r;
        const float cov = std::clamp(0.5f - d / feather, 0.0f, 1.0f);
        if (cov > 0) blend(px(x, y), c, alpha * cov);
      }
    }
  }
  // ... the same all round a centre (a lamp's halo).
  void halo(float cx, float cy, float rx, float ry, Rgb c, float amount) {
    const int ix0 = std::max(0, int(cx - 2.5f * rx)), ix1 = std::min(w_, int(cx + 2.5f * rx) + 1);
    const int iy0 = std::max(0, int(cy - 2.5f * ry)), iy1 = std::min(h_, int(cy + 2.5f * ry) + 1);
    for (int y = iy0; y < iy1; ++y)
      for (int x = ix0; x < ix1; ++x) {
        const float dx = (x + 0.5f - cx) / rx, dy = (y + 0.5f - cy) / ry;
        const float a = amount * std::exp(-0.5f * (dx * dx + dy * dy));
        float* p = px(x, y);
        p[0] = 255 - (255 - p[0]) * (1 - a * c.r / 255);
        p[1] = 255 - (255 - p[1]) * (1 - a * c.g / 255);
        p[2] = 255 - (255 - p[2]) * (1 - a * c.b / 255);
      }
  }
  // A stroke: segments laid into a coverage mask (the most of any at a pixel, so the joints do not darken), then
  // blended at once. Segment: from (x0, y0) radius r0 to (x1, y1) radius r1; nothing at y >= clipY.
  void strokeSegment(float x0, float y0, float x1, float y1, float r0, float r1, float clipY) {
    if (m_.empty()) m_.assign(size_t(w_) * h_, 0.0f);
    const float R = std::max(r0, r1) + 1.5f;
    const int ix0 = std::max(0, int(std::min(x0, x1) - R)), ix1 = std::min(w_, int(std::max(x0, x1) + R) + 1);
    const int iy0 = std::max(0, int(std::min(y0, y1) - R)), iy1 = std::min({h_, int(std::max(y0, y1) + R) + 1, int(std::ceil(clipY))});
    const float dx = x1 - x0, dy = y1 - y0, ll = dx * dx + dy * dy;
    for (int y = iy0; y < iy1; ++y)
      for (int x = ix0; x < ix1; ++x) {
        const float px_ = x + 0.5f - x0, py_ = y + 0.5f - y0;
        const float u = ll > 0 ? std::clamp((px_ * dx + py_ * dy) / ll, 0.0f, 1.0f) : 0.0f;
        const float d = std::hypot(px_ - u * dx, py_ - u * dy), r = r0 + (r1 - r0) * u;
        const float cov = std::clamp(r + 0.5f - d, 0.0f, 1.0f) * std::clamp(clipY - y, 0.0f, 1.0f);
        if (cov <= 0) continue;
        float& m = m_[size_t(y) * w_ + x];
        m = std::max(m, cov);
        mx0_ = std::min(mx0_, x), mx1_ = std::max(mx1_, x + 1), my0_ = std::min(my0_, y), my1_ = std::max(my1_, y + 1);
      }
  }
  void strokeApply(Rgb c, float alpha) {
    for (int y = my0_; y < my1_; ++y)
      for (int x = mx0_; x < mx1_; ++x) {
        float& m = m_[size_t(y) * w_ + x];
        if (m > 0) blend(px(x, y), c, alpha * m), m = 0;
      }
    mx0_ = my0_ = 1 << 30, mx1_ = my1_ = 0;
  }
  void copyFrom(const std::vector<float>& src) { std::copy(src.begin(), src.end(), p_.begin()); }
  std::vector<float>& data() { return p_; }
  void toBytes(uint8_t* out) const {
    for (size_t i = 0; i < p_.size(); ++i) out[i] = uint8_t(std::clamp(int(std::lround(p_[i])), 0, 255));
  }

 private:
  static void blend(float* p, Rgb c, float a) {
    p[0] += (c.r - p[0]) * a, p[1] += (c.g - p[1]) * a, p[2] += (c.b - p[2]) * a;
  }
  int w_, h_;
  std::vector<float> p_;
  std::vector<float> m_;  // (strokeSegment's coverage)
  int mx0_ = 1 << 30, mx1_ = 0, my0_ = 1 << 30, my1_ = 0;
};

struct Scene {
  Layout L;
  const Theme* th = nullptr;
  std::vector<KNote> notes;  // by onset
  double maxSpan = 0;        // the longest a note is seen after its onset (s)
  std::map<int, std::vector<KPedal>> pedal;  // the keyboard channels'
  double fall = 3.2;
  bool glowOn = true, hasPedal = false;
  std::vector<float> background;  // the paper, the guides
  // The church organ's console (src/keysvideo.h): three manuals (0 III, 1 II, 2 I) and the pedalboard, the stop
  // buttons above the notes, lit while drawn.
  bool console = false;
  int manTop[3] = {}, manBottom[3] = {}, manBlackH = 0, pedTop = 0, pedBottom = 0, bandBottom = 0;
  // (a drawknob after the Gloria Concerto 355cc's: its collar and its face a diffuse lamp, pulled out and lit while drawn)
  struct Button { std::string token; int group = 0; float cx, cy, r; std::vector<std::pair<double, double>> on; };
  // (the jambs' shelves, one a division's half, its nameplate at the outer end)
  struct Shelf { float x0, y0, x1, y1, px0, px1; std::string plate; };
  std::vector<Shelf> shelves;
  std::vector<Button> buttons;
  std::vector<std::pair<double, float>> swell;
  float swellX0 = 0, swellX1 = 0, swellY = 0;
  // The singers' lines (src/keysvideo.h keysVideoSungPhrase): each its pitch as sung, by time, and its loud level.
  struct SungLine { std::vector<SungPoint> pts; float loudDb = 0; };
  std::vector<SungLine> sung;
};

// Where a pitch lies on the keyboard (MIDI, cents in: between two keys' middles).
float pitchX(const Layout& L, float midi) {
  midi = std::clamp(midi, float(L.lo), float(L.hi));
  const int k = std::min(int(std::floor(midi)), L.hi - 1);
  const float c0 = 0.5f * (L.x0[k] + L.x1[k]), c1 = 0.5f * (L.x0[k + 1] + L.x1[k + 1]);
  return c0 + (midi - k) * (c1 - c0);
}

// The manual (0 III, 1 II, 2 I) or the pedalboard (3) an organ note is played on.
int consoleRow(const KNote& n) { return n.organDiv == 1 ? 0 : n.organDiv == 2 ? 2 : n.organDiv == 3 ? 3 : 1; }

// A lamp's light at t: on in 60 ms, out in 120 ms (a small bulb's warmth).
float lampAt(const std::vector<std::pair<double, double>>& on, double t) {
  float l = 0;
  for (const auto& [a, b] : on) {
    if (a > t) break;
    if (t < b) l = std::max(l, float(std::min(1.0, (t - a) / 0.06)));
    else if (t < b + 0.12) l = std::max(l, float(1 - (t - b) / 0.12) * float(std::min(1.0, (b - a) / 0.06)));
  }
  return l;
}

// A keyboard's keys from top to bottom, their depth and tint (src/keysvideo.h's "keys going down").
void drawKeyboard(Canvas& cv, const Scene& s, int top, int bottom, int blackH, const float* depth, const Rgb* tint) {
  const Layout& L = s.L;
  const Rgb gap = scale(s.th->black, 0.9f);
  cv.rect(L.left - 3, float(top), L.right + 3, float(bottom) + 2, gap, 1.0f);
  const float lip = std::min(5.0f, 0.06f * (bottom - top));
  for (int k = L.lo; k <= L.hi; ++k) {
    if (isBlack(k)) continue;
    const float d = depth[k];
    const float x0 = L.x0[k] + 0.5f, x1 = L.x1[k] - 0.5f;
    // (the key down: its front a little higher, the gap under it shows; tinted by its hand, more near the back)
    const float front = float(bottom) - 3.5f * d;
    Rgb c = s.th->white;
    if (d > 0) c = mix(c, tint[k], 0.55f * d);
    cv.rect(x0, float(top), x1, front - lip, c, 1.0f);
    if (d > 0) cv.rect(x0, float(top), x1, front - lip, tint[k], 0.38f * d, 0.05f * d);
    cv.rect(x0, front - lip, x1, front, scale(c, 0.90f), 1.0f);  // (its front edge, rounded off)
    cv.rect(x0, front - 1.5f, x1, front, scale(c, 0.78f), 1.0f);
  }
  // (the black keys' shadows on the white, then the black keys)
  for (int k = L.lo; k <= L.hi; ++k)
    if (isBlack(k)) cv.rect(L.x0[k] + 1, float(top), L.x1[k] + 3.5f, float(top + blackH) + 4, c8(0, 0, 0), 0.10f + 0.08f * (1 - depth[k]), 0.16f);
  for (int k = L.lo; k <= L.hi; ++k) {
    if (!isBlack(k)) continue;
    const float d = depth[k];
    const float x0 = L.x0[k], x1 = L.x1[k];
    Rgb c = s.th->black;
    if (d > 0) c = mix(c, tint[k], 0.70f * d);
    const float end = float(top + blackH) - 2.0f * d;
    const float bevel = (0.13f - 0.08f * d) * blackH;  // (its front face: shorter as it goes down)
    cv.rect(x0, float(top), x1, end - bevel, c, 1.0f);
    cv.rect(x0 + 1.5f, float(top), x1 - 1.5f, end - bevel, mix(c, c8(255, 255, 255), 0.10f), 0.0f, 0.9f);  // (its top's sheen)
    cv.rect(x0, end - bevel, x1, end, mix(c, c8(255, 255, 255), 0.16f), 1.0f);
  }
  // (the shadow on the keys' backs: the fallboard's, or the manual above's overhang)
  cv.rect(L.left - 3, float(top), L.right + 3, float(top) + std::min(12.0f, 0.2f * (bottom - top)), c8(0, 0, 0), 0.38f, 0.0f);
}

// The pedalboard, C to g' under the manuals' same keys: the naturals oak, the sharps ebony, raised at the back.
void drawPedalboard(Canvas& cv, const Scene& s, const float* depth, const Rgb* tint) {
  const Layout& L = s.L;
  const float top = float(s.pedTop), bottom = float(s.pedBottom), h = bottom - top;
  cv.rect(L.left - 3, top, L.x1[67] + 12, bottom, scale(s.th->panel, 0.7f), 1.0f);
  cv.rect(L.left - 3, top, L.x1[67] + 12, top + 6, c8(0, 0, 0), 0.45f, 0.0f);
  const Rgb oak = c8(198, 160, 110), ebony = c8(40, 34, 30);
  for (int k = 36; k <= 67; ++k) {
    if (isBlack(k)) continue;
    const float d = depth[k], cx = 0.5f * (L.x0[k] + L.x1[k]), w = 0.56f * (L.x1[k] - L.x0[k]);
    Rgb c = oak;
    if (d > 0) c = mix(c, tint[k], 0.5f * d);
    cv.bar(cx - 0.5f * w, top + 3 + 3 * d, cx + 0.5f * w, bottom - 3, 3.0f, c, 1.0f, 1e9f);
    cv.rect(cx - 0.5f * w + 2, top + 3 + 3 * d, cx + 0.5f * w - 2, bottom - 3, c8(255, 240, 210), 0.10f, 0.0f);  // (the grain's sheen)
  }
  for (int k = 36; k <= 67; ++k) {
    if (!isBlack(k)) continue;
    const float d = depth[k], cx = 0.5f * (L.x0[k] + L.x1[k]), w = 0.9f * (L.x1[k] - L.x0[k]);
    Rgb c = ebony;
    if (d > 0) c = mix(c, tint[k], 0.65f * d);
    cv.rect(cx - 0.5f * w + 2, top + 4, cx + 0.5f * w + 3, top + 0.48f * h + 4, c8(0, 0, 0), 0.25f);  // (its shadow)
    cv.bar(cx - 0.5f * w, top + 2 + 2 * d, cx + 0.5f * w, top + 0.48f * h, 3.0f, c, 1.0f, 1e9f);
    cv.rect(cx - 0.5f * w + 1.5f, top + 0.48f * h - 5, cx + 0.5f * w - 1.5f, top + 0.48f * h - 1, mix(c, c8(255, 255, 255), 0.18f), 1.0f);
  }
}


float pedalAt(const std::vector<KPedal>& p, double t) {
  float d = 0;
  for (const KPedal& e : p) {
    if (e.t > t) break;
    d = e.depth;
  }
  return d;
}

// A frame at time t.
void drawFrame(const Scene& s, double t, Canvas& cv) {
  const Layout& L = s.L;
  cv.copyFrom(s.background);
  const float line = float(L.line);
  // (the notes seen: begun before t + fall, not over before t)
  const auto first = std::lower_bound(s.notes.begin(), s.notes.end(), t - s.maxSpan, [](const KNote& n, double v) { return n.on < v; });
  float depth[4][128] = {};
  Rgb tint[4][128];
  const float clipTop = s.console ? float(s.bandBottom) : -1e9f;
  struct Strike { float x, w; Rgb c; float a; };
  std::vector<Strike> strikes;
  // The traces of the strings ringing on under the pedal first, then the bars over them.
  for (int pass = 0; pass < 2; ++pass)
    for (auto it = first; it != s.notes.end() && it->on < t + s.fall; ++it) {
      const KNote& n = *it;
      if (n.key < L.lo || n.key > L.hi) continue;
      const int row = s.console ? consoleRow(n) : 0;
      const Rgb hand = s.th->hand[n.hand];
      const float v = float(n.vel) / 127.0f;
      // (the tonal depth: a soft note's colour leans to the paper)
      const Rgb paper = mix(s.th->bgTop, s.th->bgBottom, 0.5f);
      const Rgb col = mix(paper, hand, 0.5f + 0.5f * std::pow(v, 0.85f));
      const float kx0 = L.x0[n.key], kx1 = L.x1[n.key];
      const bool black = isBlack(n.key);
      const float bx0 = black ? kx0 + 0.5f : kx0 + 1.5f, bx1 = black ? kx1 - 0.5f : kx1 - 1.5f;
      if (pass == 0) {
        if (n.tailEnd <= n.off || n.tailEnd <= t) continue;
        const float yb = line - float((n.off - t) * L.pps), yt = line - float((n.tailEnd - t) * L.pps);
        const float w = std::max(2.0f, 0.26f * (bx1 - bx0)), cx = 0.5f * (bx0 + bx1);
        // (fading out towards the end of its ring: its top)
        cv.rect(cx - 0.5f * w, yt, cx + 0.5f * w, std::min(yb, line), col, 0.0f, 0.30f);
        continue;
      }
      if (n.off > t) {  // (the bar, from its onset to its release)
        const float yb = line - float((n.on - t) * L.pps);
        float yt = line - float((n.off - t) * L.pps);
        if (yb - yt < 5) yt = yb - 5;
        if (yb > clipTop - 2 && yt < line) cv.bar(bx0, yt, bx1, yb, black ? 3.0f : 4.0f, col, 0.94f, line, clipTop);
      }
      if (n.on <= t && t < n.off + 0.04) {  // (the key down: 25 ms to go down, 40 ms to come up)
        const double down = std::clamp((t - n.on) / 0.025, 0.0, 1.0) * (t < n.off ? 1.0 : 1.0 - (t - n.off) / 0.04);
        if (down > depth[row][n.key]) depth[row][n.key] = float(down), tint[row][n.key] = hand;
      }
      if (s.glowOn && n.on <= t && t < n.on + 0.6) {  // (a small warm light where it struck)
        const double age = t - n.on;
        const float a = 0.42f * std::pow(v, 1.2f) * float(std::exp(-age / 0.14) * (1 - std::exp(-age / 0.012)));
        if (a > 0.004f) strikes.push_back({0.5f * (kx0 + kx1), kx1 - kx0, mix(hand, c8(255, 240, 214), 0.45f), a});
      }
    }
  // The singers' lines, falling with the notes: the pitch they sang drawn where it lies on the keys, the vibrato a
  // wave, as wide as the voice is loud; a gap where no tone was (a consonant, a breath). At the strike line a small
  // point: the pitch sung now.
  for (const Scene::SungLine& sl : s.sung) {
    const std::vector<SungPoint>& P = sl.pts;
    auto from = std::lower_bound(P.begin(), P.end(), t - 0.05, [](const SungPoint& p, double v) { return p.t < v; });
    if (from != P.begin()) --from;
    auto width = [&](const SungPoint& p) { return 0.75f + 1.45f * std::clamp((p.db - (sl.loudDb - 30)) / 30, 0.0f, 1.0f); };
    bool any = false;
    for (auto it = from; it + 1 != P.end() && it->t < t + s.fall; ++it) {
      const SungPoint &a = *it, &b = *(it + 1);
      if (b.t - a.t > 0.02 || b.t < t) continue;
      const float ya = line - float((a.t - t) * L.pps), yb = line - float((b.t - t) * L.pps);
      cv.strokeSegment(pitchX(L, a.midi), ya, pitchX(L, b.midi), yb, width(a), width(b), line);
      any = true;
    }
    if (any) cv.strokeApply(s.th->title, 0.92f);
    if (from != P.end()) {  // (the point now)
      auto now = std::lower_bound(P.begin(), P.end(), t, [](const SungPoint& p, double v) { return p.t < v; });
      if (now != P.end() && now->t - t < 0.012) {
        const float x = pitchX(L, now->midi), r = 1.2f + width(*now);
        if (!s.th->light) cv.halo(x, line - 1, 3 * r, 3 * r, s.th->title, 0.22f);
        cv.disc(x, line - 1, r, s.th->title, s.th->title, 0.95f);
      }
    }
  }
  // The keyboard; the console's manuals, top to bottom (each under the one above's overhang), the pedalboard.
  const int top = L.kbTop, bottom = L.kbBottom;
  if (!s.console) {
    drawKeyboard(cv, s, top, bottom, L.blackH, depth[0], tint[0]);
  } else {
    for (int m = 0; m < 3; ++m) drawKeyboard(cv, s, s.manTop[m], s.manBottom[m], s.manBlackH, depth[m], tint[m]);
    drawPedalboard(cv, s, depth[3], tint[3]);
    // (the stops: each drawknob's collar, its shank and its face, pulled out towards the player while drawn, a
    // shadow under it on the shelf)
    const Rgb off = c8(58, 52, 46), lit = c8(250, 194, 112);
    for (const Scene::Button& b : s.buttons) {
      const float l = lampAt(b.on, t), R = b.r;
      const float fx = b.cx + 0.20f * R * l, fy = b.cy - 0.13f * R * l, fr = 0.86f * R * (1 + 0.08f * l);
      if (l > 0.01f) cv.disc(b.cx - 0.34f * R * l, b.cy + 0.38f * R * l, R * 1.05f, c8(0, 0, 0), c8(0, 0, 0), 0.50f * l, 0.5f * R);
      cv.disc(b.cx - 0.10f * R, b.cy + 0.07f * R, R, c8(44, 40, 37), c8(10, 9, 9), 1.0f);
      for (int i = 1; i <= 4; ++i) {  // (the shank, seen from the side as the knob comes out)
        const float u = i / 4.0f * l;
        cv.disc(b.cx - 0.10f * R + (0.30f * R) * u, b.cy + 0.07f * R - 0.20f * R * u, 0.93f * R, c8(36, 33, 31), c8(8, 7, 7), 1.0f);
      }
      // (the face is the lamp, a diffuse one: grey when off, glowing warm yellow to orange when the stop is drawn,
      // its light spilling onto the shelf around it)
      if (l > 0.01f) cv.halo(fx, fy, 1.15f * fr, 1.15f * fr, c8(255, 176, 70), 0.45f * l);
      cv.disc(fx, fy, fr, mix(c8(206, 204, 198), c8(255, 226, 130), l), mix(c8(170, 168, 162), c8(246, 150, 52), l), 1.0f);
      cv.disc(fx + 0.06f * fr, fy - 0.12f * fr, 0.70f * fr, c8(255, 255, 255), c8(255, 255, 255), 0.10f + 0.12f * l, 0.45f * fr);  // (its sheen; the lamp's hot middle)
    }
    // (the swell box's opening: ten lamps, the last in part)
    if (!s.swell.empty()) {
      float open = s.swell[0].second;
      for (const auto& [at, v] : s.swell) {
        if (at > t) break;
        open = v;
      }
      const float w = (s.swellX1 - s.swellX0) / 10;
      for (int i = 0; i < 10; ++i) {
        const float on = std::clamp(open * 10 - i, 0.0f, 1.0f);
        const float x0 = s.swellX0 + i * w + 2, x1 = s.swellX0 + (i + 1) * w - 2;
        if (on > 0.01f) cv.halo(0.5f * (x0 + x1), s.swellY + 4, 0.7f * w, 7, lit, 0.16f * on);
        cv.bar(x0, s.swellY, x1, s.swellY + 8, 2.0f, mix(off, lit, on), 1.0f, 1e9f);
      }
    }
  }
  // The felt strip at the hit line, and the light of the strikes over it.
  cv.rect(L.left - 3, line, L.right + 3, float(top), s.th->felt, 1.0f);
  cv.rect(L.left - 3, line, L.right + 3, line + 1, mix(s.th->felt, c8(255, 255, 255), 0.18f), 1.0f);
  for (const Strike& st : strikes) cv.glow(st.x, line, std::max(14.0f, 1.3f * st.w), 22.0f, st.c, std::min(0.5f, st.a));
  // The sustain pedal's depth: a line under the keys.
  if (s.hasPedal) {
    float d = 0;
    for (const auto& [ch, p] : s.pedal) d = std::max(d, pedalAt(p, t));
    const float y = float(bottom) + 7;
    cv.rect(L.left, y, L.right, y + 3, s.th->hand[s.th->light ? 1 : 0], 0.10f + 0.70f * d);  // (seen on the dark panel)
  }
}

}  // namespace

bool keysVideoRender(const std::string& wav, const std::string& mp4, const std::string& words, int wordsTop) {
  Scene s;
  std::string title, composer;
  bool score;
  {
    std::lock_guard<std::mutex> lock(gMutex);
    s.notes = gNotes;
    title = gTitle, composer = gComposer, score = gScore;
    for (const KPedal& p : gPedal) s.pedal[p.ch].push_back(p);
    s.swell = gSwell;
    for (auto& [who, pts] : gSung) {
      if (pts.empty()) continue;
      Scene::SungLine sl;
      sl.pts = pts;
      std::stable_sort(sl.pts.begin(), sl.pts.end(), [](const SungPoint& a, const SungPoint& b) { return a.t < b.t; });
      // (each stretch without a gap smoothed: a median of 5 takes out a single wrong reading, a Gaussian of 12 ms the
      // measuring's own jitter; a vibrato's 5-7 Hz wave stays)
      for (size_t a = 0; a < sl.pts.size();) {
        size_t b = a + 1;
        while (b < sl.pts.size() && sl.pts[b].t - sl.pts[b - 1].t <= 0.02) ++b;
        std::vector<float> m(b - a), g(b - a);
        for (size_t i = a; i < b; ++i) {
          float w[5];
          int k = 0;
          for (long j = long(i) - 2; j <= long(i) + 2; ++j)
            if (j >= long(a) && j < long(b)) w[k++] = sl.pts[size_t(j)].midi;
          std::sort(w, w + k);
          m[i - a] = w[k / 2];
        }
        for (size_t i = 0; i < m.size(); ++i) {
          double sum = 0, ws = 0;
          for (long j = long(i) - 5; j <= long(i) + 5; ++j) {
            if (j < 0 || j >= long(m.size())) continue;
            const double w = std::exp(-0.5 * double((j - long(i)) * (j - long(i))) / 4.0);
            sum += w * m[size_t(j)], ws += w;
          }
          g[i] = float(sum / ws);
        }
        for (size_t i = a; i < b; ++i) sl.pts[i].midi = g[i - a];
        a = b;
      }
      std::vector<float> db;
      for (const SungPoint& q : sl.pts) db.push_back(q.db);
      std::nth_element(db.begin(), db.begin() + long(db.size() * 95 / 100), db.end());
      sl.loudDb = db[db.size() * 95 / 100];
      s.sung.push_back(std::move(sl));
    }
  }
  std::vector<std::pair<double, std::string>> registrations;
  {
    std::lock_guard<std::mutex> lock(gMutex);
    registrations = gReg;
  }
  for (const KNote& n : s.notes) s.console = s.console || (n.organDiv >= 0 && knob("PJ_NOTES_CONSOLE", 1) > 0);
  if (s.notes.empty()) return false;
  const double secs = wavSeconds(wav);
  if (secs <= 0) { std::fprintf(stderr, "-out_mp4: cannot read %s's length\n", wav.c_str()); return false; }
  for (KNote& n : s.notes)
    if (n.off < 0) n.off = std::max(n.on + 0.05, secs);
  std::stable_sort(s.notes.begin(), s.notes.end(), [](const KNote& a, const KNote& b) { return a.on < b.on; });
  // The colours: the organ's divisions as planned (one manual and no Pedal: the hands); the pianos' hands.
  std::string how;
  {
    std::map<int, std::vector<size_t>> byCh;
    for (size_t i = 0; i < s.notes.size(); ++i) byCh[s.notes[i].ch].push_back(i);
    for (auto& [ch, idx] : byCh) {
      bool planned = false;
      for (size_t i : idx) planned = planned || s.notes[i].role > 0;
      how += (how.empty() ? "" : ", ") + std::string("channel ") + std::to_string(ch + 1) + ": ";
      if (planned) {
        how += "the divisions";
        for (size_t i : idx) {
          const int r = s.notes[i].role;
          s.notes[i].hand = r == 1 ? 1 : r == 2 ? 2 : r == 3 ? 3 : 0;
        }
      } else {
        how += splitHands(s.notes, idx);
      }
    }
  }
  // The pedal's channels (the keyboard parts' only), and the strings ringing on under it: until the dampers fall
  // (the pedal under a third), or the string has rung out (about 9 s at A0 to 1.5 s at C8).
  {
    std::map<int, bool> keyCh;
    for (const KNote& n : s.notes) keyCh[n.ch] = true;
    for (auto it = s.pedal.begin(); it != s.pedal.end();)
      it = keyCh.count(it->first) ? std::next(it) : s.pedal.erase(it);
    for (auto& [ch, p] : s.pedal) {
      std::stable_sort(p.begin(), p.end(), [](const KPedal& a, const KPedal& b) { return a.t < b.t; });
      for (const KPedal& e : p) s.hasPedal = s.hasPedal || e.depth > 0.3f;
    }
    for (KNote& n : s.notes) {
      n.tailEnd = n.off;
      if (!n.rings) continue;
      auto pit = s.pedal.find(n.ch);
      if (pit == s.pedal.end() || pedalAt(pit->second, n.off) < 0.3f) continue;
      double up = secs;
      for (const KPedal& e : pit->second)
        if (e.t > n.off && e.depth < 0.3f) { up = e.t; break; }
      const double ring = 9.0 * std::pow(1.5 / 9.0, (n.key - 21) / 87.0);
      n.tailEnd = std::min({up, n.on + ring, secs});
    }
    for (const KNote& n : s.notes) s.maxSpan = std::max(s.maxSpan, std::max(n.off + 0.05, n.tailEnd) - n.on + 0.6);
  }
  // The theme, the speeds.
  {
    const char* e = std::getenv("PJ_NOTES_THEME");
    s.th = &kThemes[0];
    for (const Theme& th : kThemes)
      if (e && !std::strcmp(e, th.name)) s.th = &th;
    if (e && std::strcmp(e, s.th->name)) std::fprintf(stderr, "-out_mp4: no theme %s; slate (ivory, parchment, sage, night, walnut)\n", e);
  }
  s.fall = std::clamp(knob("PJ_NOTES_FALL", 3.2), 1.0, 8.0);
  s.glowOn = knob("PJ_NOTES_GLOW", 1) > 0;
  const int fps = std::clamp(int(knob("PJ_NOTES_FPS", 60)), 10, 120);
  // The layout: the range to whole octaves' edges, the keys as wide as the picture lets them be; with words, the
  // keyboard over them.
  Layout& L = s.L;
  {
    int lo = 127, hi = 0;
    for (const KNote& n : s.notes) lo = std::min(lo, n.key), hi = std::max(hi, n.key);
    for (const Scene::SungLine& sl : s.sung)  // (the voices' lines on the keys too)
      for (const SungPoint& q : sl.pts) lo = std::min(lo, int(std::floor(q.midi))), hi = std::max(hi, int(std::ceil(q.midi)));
    lo -= 2, hi += 2;
    while (hi - lo < 36) --lo, ++hi;
    lo = std::max(lo, 21), hi = std::min(hi, 108);
    while (lo > 0 && lo % 12 != 0 && lo % 12 != 5) --lo;   // (down to a C or an F)
    while (hi < 127 && hi % 12 != 11 && hi % 12 != 4) ++hi;  // (up to an E or a B)
    if (s.console) lo = OrganModel::kLo, hi = OrganModel::kHi;  // (the organ's manuals: C2 to C7)
    L.lo = lo, L.hi = hi;
    int whites = 0;
    for (int k = lo; k <= hi; ++k) whites += !isBlack(k);
    const float margin = 28, ww = (L.W - 2 * margin) / whites;
    L.left = margin, L.right = L.W - margin;
    float x = margin;
    for (int k = lo; k <= hi; ++k)
      if (!isBlack(k)) L.x0[k] = x, L.x1[k] = x + ww, x += ww;
    const float bw = 0.58f * ww;
    for (int k = lo; k <= hi; ++k) {
      if (!isBlack(k)) continue;
      static const float kOff[12] = {0, -0.10f, 0, 0.10f, 0, 0, -0.13f, 0, 0.0f, 0, 0.13f, 0};
      const float edge = k + 1 <= hi ? L.x0[k + 1] : L.x1[k - 1];
      const float c = edge + kOff[k % 12] * ww;
      L.x0[k] = c - 0.5f * bw, L.x1[k] = c + 0.5f * bw;
    }
    const bool hasWords = !words.empty();
    const int whiteH = int(std::clamp(4.2f * ww, 80.0f, hasWords ? 110.0f : 132.0f));
    L.kbBottom = hasWords ? std::min(700, wordsTop - 34) : L.H - 42;
    L.kbTop = L.kbBottom - whiteH;
    L.blackH = int(0.63f * whiteH);
    L.line = L.kbTop - 5;
    L.pps = L.line / s.fall;
  }
  // The console (src/keysvideo.h): the stop buttons in a band at the top, by division (Pedal, I, II, III) and the
  // couplers, four rows each; the three manuals and the pedalboard at the bottom; the notes fall between.
  std::string consoleAss;
  if (s.console) {
    const bool hasWords = !words.empty();
    const bool jan = organDisposition() == 1;
    // (the buttons: the disposition's stops, in each division the flues from the lowest pitch up, the mixtures,
    // then the reeds; then the couplers and the tremulants)
    struct Def { std::string token; int group; double order; };
    std::vector<Def> defs;
    for (const OrganStopInfo& st : organStopList()) {
      const int group = st.div == 3 ? 0 : st.div == 2 ? 1 : st.div == 0 ? 2 : 3;
      const double order = (st.reed ? 200 : st.ratio == 0 ? 100 : 0) + (st.ratio > 0 ? st.ratio : 0);
      defs.push_back({st.token, group, order});
    }
    bool tremAll = false, tremDoux = false;
    for (const auto& [t, reg] : registrations)
      for (const std::string& tok : organRegistrationTokens(reg)) tremAll |= tok == "tremall", tremDoux |= tok == "tremdoux";
    int ci = 0;
    for (const char* c : {"pos-ped", "hw-ped", "sw-ped", "pos-hw", "sw-hw", "sw-pos", "tremsw", "trempos"}) defs.push_back({c, 4, double(ci++)});
    if (tremAll) defs.push_back({"tremall", 4, double(ci++)});
    if (tremDoux) defs.push_back({"tremdoux", 4, double(ci++)});
    std::stable_sort(defs.begin(), defs.end(), [](const Def& a, const Def& b) { return a.group != b.group ? a.group < b.group : a.order < b.order; });
    // (the two jambs, five shelves each from the top: the couplers (left) and the tremulants (right), then the
    // Swell, the Hauptwerk, the Positiv, the Pedal; a division's first half, its lower pitches, on the left jamb)
    const char* plate[5] = {"PEDAL", jan ? "R\xc3\x9c" "CKPOSITIV" : "POSITIV", "HAUPTWERK", jan ? "BRUSTWERK" : "SCHWELLWERK", ""};
    const int shelfOf[5] = {4, 3, 2, 1, 0};
    std::vector<std::vector<std::string>> half[2];
    half[0].assign(5, {}), half[1].assign(5, {});
    for (int g = 0; g < 5; ++g) {
      std::vector<std::string> mine;
      for (const Def& d : defs)
        if (d.group == g) mine.push_back(d.token);
      if (g == 4) {
        for (const std::string& t : mine) half[t.find('-') != std::string::npos ? 0 : 1][0].push_back(t);
        continue;
      }
      const size_t left = (mine.size() + 1) / 2;
      for (size_t i = 0; i < mine.size(); ++i) half[i < left ? 0 : 1][size_t(shelfOf[g])].push_back(mine[i]);
    }
    size_t most = 1;
    for (int j = 0; j < 2; ++j)
      for (const auto& row : half[j]) most = std::max(most, row.size());
    const float margin = 12, jambGap = 16, sh = hasWords ? 40 : 52, bandTop = 6, plateW = hasWords ? 74 : 88;
    const float jw = (L.W - 2 * margin - jambGap) / 2;
    s.bandBottom = int(bandTop + 5 * sh + 6);
    const float area = jw - plateW - 12, pitch = area / float(most), R = std::min(0.40f * pitch, 0.41f * sh);
    for (int j = 0; j < 2; ++j) {
      const float jx0 = margin + j * (jw + jambGap), jx1 = jx0 + jw;
      for (int r = 0; r < 5; ++r) {
        Scene::Shelf sf;
        sf.x0 = jx0, sf.x1 = jx1, sf.y0 = bandTop + r * sh, sf.y1 = sf.y0 + sh;
        sf.px0 = j == 0 ? jx0 + 6 : jx1 - 6 - plateW, sf.px1 = sf.px0 + plateW;
        sf.plate = r == 0 ? (j == 0 ? "KOPPELN" : "TREMULANTEN") : "";
        for (int g = 0; g < 4; ++g)
          if (shelfOf[g] == r) sf.plate = plate[g];
        s.shelves.push_back(sf);
        const std::vector<std::string>& row = half[j][size_t(r)];
        const float ax0 = j == 0 ? sf.px1 + 6 : jx0 + 6;
        const float start = ax0 + 0.5f * (area - pitch * float(row.size())) + 0.5f * pitch;
        for (size_t i = 0; i < row.size(); ++i) {
          Scene::Button b;
          b.token = row[i];
          b.cx = start + pitch * float(i), b.cy = sf.y0 + 0.5f * sh + 1, b.r = R;
          s.buttons.push_back(b);
        }
      }
    }
    // (each button's times drawn: from a registration that has it to the next that has not)
    for (size_t i = 0; i < registrations.size(); ++i) {
      const std::vector<std::string> toks = organRegistrationTokens(registrations[i].second);
      const double at = registrations[i].first, until = i + 1 < registrations.size() ? registrations[i + 1].first : secs + 1;
      for (Scene::Button& b : s.buttons) {
        if (std::find(toks.begin(), toks.end(), b.token) == toks.end()) continue;
        if (!b.on.empty() && std::fabs(b.on.back().second - at) < 1e-6) b.on.back().second = until;
        else b.on.push_back({at, until});
      }
    }
    // (the manuals and the pedalboard, from the bottom up)
    const int mh = hasWords ? 40 : 56, mgap = hasWords ? 5 : 7, ph = hasWords ? 56 : 84, pgap = hasWords ? 9 : 14;
    s.pedBottom = hasWords ? std::min(700, wordsTop - 30) : L.H - 12;
    s.pedTop = s.pedBottom - ph;
    for (int m = 2, b = s.pedTop - pgap; m >= 0; --m, b -= mh + mgap) s.manBottom[m] = b, s.manTop[m] = b - mh;
    s.manBlackH = int(0.62f * mh);
    L.kbTop = s.manTop[0], L.kbBottom = s.pedBottom, L.blackH = s.manBlackH;
    L.line = L.kbTop - 5;
    L.pps = (L.line - s.bandBottom) / s.fall;
    s.swellX0 = L.x1[67] + 150, s.swellX1 = L.right - 10, s.swellY = s.pedTop + 0.5f * ph - 4;
    // The labels: engraved on the buttons (dark on a lit one), the divisions' names over them, the manuals' numbers.
    const char* tmp = std::getenv("TMPDIR");
    consoleAss = std::string(tmp && *tmp ? tmp : "/tmp") + "/pajupilli_console_" + std::to_string(getpid()) + ".ass";
    bool plain = true;
    for (char c : consoleAss) plain = plain && (std::isalnum(static_cast<unsigned char>(c)) || c == '/' || c == '_' || c == '.' || c == '-');
    std::FILE* f = plain ? std::fopen(consoleAss.c_str(), "w") : nullptr;
    if (!f) {
      consoleAss.clear();
    } else {
      std::fprintf(f, "[Script Info]\nScriptType: v4.00+\nPlayResX: 1080\nPlayResY: 1080\nWrapStyle: 2\nScaledBorderAndShadow: yes\n\n"
                      "[V4+ Styles]\nFormat: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, "
                      "BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding\n"
                      "Style: Label,DejaVu Sans Condensed,10,&H00FFFFFF,&H00FFFFFF,&H00000000,&H00000000,0,0,0,0,100,100,0,0,1,0,0,5,0,0,0,1\n\n"
                      "[Events]\nFormat: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text\n");
      auto stamp = [](double t) {
        const long cs = std::lround(std::max(0.0, t) * 100);
        char b[32];
        std::snprintf(b, sizeof b, "%ld:%02ld:%02ld.%02ld", cs / 360000, cs / 6000 % 60, cs / 100 % 60, cs % 100);
        return std::string(b);
      };
      const std::string all = stamp(secs + 1);
      const Rgb cream = c8(226, 214, 190);
      const Rgb ink = c8(28, 24, 20);
      for (const Scene::Shelf& sf : s.shelves) {  // (the nameplates' engraving)
        if (sf.plate.empty()) continue;
        size_t chars = 0;
        for (unsigned char c : sf.plate) chars += (c & 0xc0) != 0x80;
        const float fs = hasWords ? 8 : 9.5f, w = sf.px1 - sf.px0 - 14;
        const int sx = std::min(100, int(100 * w / std::max(1.0f, 0.72f * fs * chars)));
        std::fprintf(f, "Dialogue: 0,0:00:00.00,%s,Label,,0,0,0,,{\\an5\\pos(%d,%d)\\fs%.1f\\b1\\fsp1\\fscx%d\\1c%s}%s\n", all.c_str(), int(0.5f * (sf.px0 + sf.px1)),
                     int(0.5f * (sf.y0 + sf.y1)), fs, sx, assColour(cream).c_str(), sf.plate.c_str());
      }
      for (const Scene::Button& b : s.buttons) {
        std::string foot;
        std::string name = stopLabel(b.token, &foot);
        if (b.token.find('-') != std::string::npos) foot = name, name = "Koppel";  // (as the Gloria's: "Koppel SW / HW")
        const float fs = hasWords ? 7.0f : 8.5f;
        auto fit = [&](const std::string& t, float size, float w) {  // (squeezed to the face's width)
          size_t chars = 0;
          for (unsigned char c : t) chars += (c & 0xc0) != 0x80;
          return std::min(100, int(100 * w / std::max(1.0f, 0.55f * size * chars)));
        };
        auto put = [&](double a, double z, bool on) {
          const float l = on ? 1.0f : 0.0f, fr = 0.86f * b.r * (1 + 0.08f * l);
          const float fx = b.cx + 0.20f * b.r * l, fy = b.cy - 0.13f * b.r * l;
          const int grow = int(100 * (1 + 0.08f * l));
          std::fprintf(f, "Dialogue: 1,%s,%s,Label,,0,0,0,,{\\an5\\pos(%.1f,%.1f)\\fs%.1f\\fscx%d\\fscy%d\\1c%s}%s\n", stamp(a).c_str(), stamp(z).c_str(), fx,
                       fy - (foot.empty() ? 0 : 0.16f * fr), fs, fit(name, fs, 1.72f * fr) * grow / 100, grow, assColour(ink).c_str(), name.c_str());
          if (!foot.empty())
            std::fprintf(f, "Dialogue: 1,%s,%s,Label,,0,0,0,,{\\an5\\pos(%.1f,%.1f)\\fs%.1f\\fscx%d\\fscy%d\\1c%s}%s\n", stamp(a).c_str(), stamp(z).c_str(), fx,
                         fy + 0.30f * fr, fs - 1, fit(foot, fs - 1, 1.5f * fr) * grow / 100, grow, assColour(ink).c_str(), foot.c_str());
        };
        double t0 = 0;
        for (const auto& [a, z] : b.on) {
          if (a > t0) put(t0, a, false);
          put(a, z, true);
          t0 = z;
        }
        if (t0 < secs + 1) put(t0, secs + 1, false);
      }
      // (the manuals' numbers in their divisions' colours, at the keys' left; the swell's name by its lamps)
      const char* num[4] = {"III", "II", "I", "P"};
      const int hand[4] = {2, 0, 3, 1};
      for (int m = 0; m < 4; ++m) {
        const int y = m < 3 ? (s.manTop[m] + s.manBottom[m]) / 2 : (s.pedTop + s.pedBottom) / 2;
        std::fprintf(f, "Dialogue: 0,0:00:00.00,%s,Label,,0,0,0,,{\\an5\\pos(14,%d)\\fs%d\\b1\\1c%s}%s\n", all.c_str(), y, hasWords ? 10 : 12,
                     assColour(s.th->hand[hand[m]]).c_str(), num[m]);
      }
      if (!s.swell.empty())
        std::fprintf(f, "Dialogue: 0,0:00:00.00,%s,Label,,0,0,0,,{\\an6\\pos(%d,%d)\\fs10\\fsp2\\1c%s\\1a&H50&}SCHWELLER III\n", all.c_str(), int(s.swellX0 - 10),
                     int(s.swellY + 4), assColour(cream).c_str());
      std::fclose(f);
    }
  }
  // The background: the paper's gradient, light falling off to the corners, a fixed matte grain, a hairline at
  // every C (middle C a little clearer); the panel under the keys.
  {
    Canvas bg(L.W, L.H);
    Rng rng(streamSeed(Stream::kVideoPaper));
    const Rgb guide = s.th->light ? c8(0, 0, 0) : c8(255, 255, 255);
    for (int y = 0; y < L.H; ++y)
      for (int x = 0; x < L.W; ++x) {
        const float fy = float(y - s.bandBottom) / std::max(1, L.line - s.bandBottom);
        Rgb c = mix(s.th->bgTop, s.th->bgBottom, std::clamp(fy, 0.0f, 1.0f));
        const float dx = (x - 0.5f * L.W) / (0.5f * L.W), dy = (y - 0.55f * L.line) / (0.7f * L.H);
        c = scale(c, 1.0f - 0.07f * (dx * dx + dy * dy));
        const float g = 1.6f * float(rng.uniform());
        float* p = bg.px(x, y);
        p[0] = c.r + g, p[1] = c.g + g, p[2] = c.b + g;
      }
    for (int k = L.lo; k <= L.hi; ++k)
      if (k % 12 == 0) bg.rect(L.x0[k] - 0.5f, float(s.bandBottom), L.x0[k] + 0.5f, float(L.line), guide, k == 60 ? 0.085f : 0.05f);
    if (s.console) {  // (the jambs: dark wood shelves stepped one over the next, a black nameplate with two screws on each)
      bg.rect(0, 0, float(L.W), float(s.bandBottom), scale(s.th->panel, 0.85f), 1.0f);
      const Rgb wood = mix(s.th->panel, c8(74, 52, 36), 0.65f);
      for (const Scene::Shelf& sf : s.shelves) {
        bg.rect(sf.x0, sf.y0, sf.x1, sf.y1 - 1, mix(wood, c8(255, 255, 255), 0.05f), 1.0f);
        bg.rect(sf.x0, sf.y0 + 0.5f * (sf.y1 - sf.y0), sf.x1, sf.y1 - 1, wood, 0.0f, 0.6f);  // (lit from above)
        bg.rect(sf.x0, sf.y0, sf.x1, sf.y0 + 1, c8(255, 236, 200), 0.10f);
        bg.rect(sf.x0, sf.y1 - 3, sf.x1, sf.y1, c8(0, 0, 0), 0.0f, 0.55f);
        bg.rect(sf.x0 - 1, sf.y0, sf.x0, sf.y1, c8(0, 0, 0), 0.5f);
        bg.rect(sf.x1, sf.y0, sf.x1 + 1, sf.y1, c8(0, 0, 0), 0.5f);
        if (sf.plate.empty()) continue;
        const float ph = std::min(16.0f, 0.34f * (sf.y1 - sf.y0)), cy = 0.5f * (sf.y0 + sf.y1);
        bg.bar(sf.px0, cy - 0.5f * ph, sf.px1, cy + 0.5f * ph, 1.5f, c8(14, 13, 12), 1.0f, 1e9f);
        for (float sx : {sf.px0 + 4.0f, sf.px1 - 4.0f}) bg.disc(sx, cy, 1.7f, c8(220, 208, 184), c8(150, 140, 120), 1.0f, 0.8f);
      }
      bg.rect(0, float(s.bandBottom) - 1, float(L.W), float(s.bandBottom), c8(176, 140, 84), 0.45f);
      bg.rect(0, float(L.line), float(L.W), float(L.H), s.th->panel, 1.0f);
    }
    bg.rect(0, float(L.kbBottom), float(L.W), float(L.H), s.th->panel, 1.0f);
    bg.rect(0, float(L.kbBottom) + 2, float(L.W), float(L.kbBottom) + 3, mix(s.th->panel, c8(255, 255, 255), 0.07f), 1.0f);
    s.background = std::move(bg.data());
  }
  // The title card and the watermark (their own .ass beside the words; a plain name in the temporary folder).
  std::string titleAss;
  const double titleSecs = knob("PJ_NOTES_TITLE", 7);
  const bool card = titleSecs > 0 && (titleWorthShowing(title, score) || !composer.empty());
  {
    const char* tmp = std::getenv("TMPDIR");
    titleAss = std::string(tmp && *tmp ? tmp : "/tmp") + "/pajupilli_title_" + std::to_string(getpid()) + ".ass";
    bool plain = true;
    for (char c : titleAss) plain = plain && (std::isalnum(static_cast<unsigned char>(c)) || c == '/' || c == '_' || c == '.' || c == '-');
    std::FILE* f = plain ? std::fopen(titleAss.c_str(), "w") : nullptr;
    if (!f) {
      titleAss.clear();
    } else {
      const std::string col = assColour(s.th->title), shade = assColour(s.th->light ? c8(255, 255, 255) : c8(0, 0, 0));
      std::fprintf(f, "[Script Info]\nScriptType: v4.00+\nPlayResX: 1080\nPlayResY: 1080\nWrapStyle: 0\nScaledBorderAndShadow: yes\n\n"
                      "[V4+ Styles]\nFormat: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, "
                      "BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding\n"
                      "Style: Card,EB Garamond,54,&H00FFFFFF,&H00FFFFFF,&H00000000,&H90000000,0,0,0,0,100,100,0,0,1,0,0,8,90,90,0,1\n"
                      "Style: Mark,Open Sans,96,&H00FFFFFF,&H00FFFFFF,&H00000000,&H00000000,0,0,0,0,100,100,0,0,1,0,0,5,0,0,0,1\n\n"
                      "[Events]\nFormat: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text\n");
      // (the watermark, the whole video through, in the middle of the notes' fall as the logo's letters: light grey on
      // a light paper, a breath lighter than a dark one; the notes fall under it)
      {
        const double all = wavSeconds(wav) + 1;
        const long cs = std::lround(all * 100);
        const int top = s.console ? s.bandBottom : 0;
        std::fprintf(f, "Dialogue: 0,0:00:00.00,%ld:%02ld:%02ld.%02ld,Mark,,0,0,0,,{\\an5\\pos(540,%d)\\fsp22\\1c%s\\1a%s}PAJUPILLI\n", cs / 360000,
                     cs / 6000 % 60, cs / 100 % 60, cs % 100, (top + L.line) / 2, s.th->light ? "&H000000&" : "&HFFFFFF&", s.th->light ? "&HED&" : "&HF2&");
      }
      const int ms = int(std::lround(titleSecs * 100));
      char end[32];
      std::snprintf(end, sizeof end, "%d:%02d:%02d.%02d", ms / 360000, ms / 6000 % 60, ms / 100 % 60, ms % 100);
      const std::string fx = "\\fad(900,1600)\\1c" + col + "\\3c" + shade + "\\bord1.2\\blur2\\3a&HB0&";
      int y = s.console ? s.bandBottom + 40 : 66;
      const std::string t = card && titleWorthShowing(title, score) ? assText(title) : "";
      if (!t.empty()) {
        const int size = t.size() > 44 ? 38 : t.size() > 30 ? 46 : 54;
        std::fprintf(f, "Dialogue: 0,0:00:00.30,%s,Card,,0,0,0,,{\\an8\\pos(540,%d)\\fs%d%s}%s\n", end, y, size, fx.c_str(), t.c_str());
        y += int(size * (t.size() > 44 ? 2.4 : 1.35));
      }
      if (card && !composer.empty()) {
        std::string up;  // (the composer in letter-spaced capitals)
        for (char c : assText(composer)) up += char(std::toupper(static_cast<unsigned char>(c)));
        std::fprintf(f, "Dialogue: 0,0:00:00.60,%s,Card,,0,0,0,,{\\an8\\pos(540,%d)\\fs26\\fsp5%s\\1a&H30&}%s\n", end, y, fx.c_str(), up.c_str());
        y += 44;
      }
      if (card) std::fprintf(f, "Dialogue: 0,0:00:00.90,%s,Card,,0,0,0,,{\\an8\\pos(540,%d)\\fs17\\fsp7%s\\1a&H70&}PAJUPILLI\n", end, y, fx.c_str());
      std::fclose(f);
    }
  }
  // ffmpeg: the frames on its input, the sound beside them, the words and the card burnt in.
  std::string vf;
  if (!words.empty()) vf += "ass=" + words + ",";
  if (!consoleAss.empty()) vf += "ass=" + consoleAss + ",";
  if (!titleAss.empty()) vf += "ass=" + titleAss + ",";
  vf += "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p";
  const std::string size = std::to_string(L.W) + "x" + std::to_string(L.H), rate = std::to_string(fps);
  const char* args[] = {"ffmpeg", "-y", "-nostdin", "-hide_banner", "-loglevel", "error",
                        "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", size.c_str(), "-framerate", rate.c_str(), "-i", "pipe:0",
                        "-i", wav.c_str(), "-vf", vf.c_str(),
                        "-c:v", "libx264", "-preset", "medium", "-crf", "18", "-tune", "animation",
                        "-colorspace", "bt709", "-color_primaries", "bt709", "-color_trc", "bt709",
                        "-c:a", "aac", "-b:a", "320k", "-ar", "48000",
                        "-shortest", "-movflags", "+faststart", mp4.c_str(), nullptr};
  int fd[2];
  if (pipe(fd) != 0) return false;
  std::fflush(nullptr);
  const pid_t pid = fork();
  if (pid == 0) {
    dup2(fd[0], 0);
    close(fd[0]), close(fd[1]);
    execvp("ffmpeg", const_cast<char* const*>(args));
    _exit(127);
  }
  close(fd[0]);
  if (pid < 0) { close(fd[1]); return false; }
  struct sigaction ign {}, old {};
  ign.sa_handler = SIG_IGN;
  sigaction(SIGPIPE, &ign, &old);
  const long frames = long(std::ceil(secs * fps));
  const int threads = std::clamp(int(std::thread::hardware_concurrency()), 1, 32);
  const size_t bytes = size_t(L.W) * L.H * 3;
  std::vector<std::vector<uint8_t>> batch(size_t(threads) * 2, std::vector<uint8_t>(bytes));
  std::fprintf(stderr, "-out_mp4: %zu keyboard notes, keys %d..%d, %ld frames at %d fps (%s; %s)\n", s.notes.size(), L.lo, L.hi, frames, fps, s.th->name, how.c_str());
  bool ok = true;
  for (long f0 = 0; f0 < frames && ok; f0 += long(batch.size())) {
    const long nb = std::min(long(batch.size()), frames - f0);
    std::atomic<long> next{0};
    std::vector<std::thread> pool;
    for (int w = 0; w < threads; ++w)
      pool.emplace_back([&] {
        Canvas cv(L.W, L.H);
        for (long i; (i = next++) < nb;) {
          drawFrame(s, double(f0 + i) / fps, cv);
          cv.toBytes(batch[size_t(i)].data());
        }
      });
    for (std::thread& th : pool) th.join();
    for (long i = 0; i < nb && ok; ++i) {
      const uint8_t* p = batch[size_t(i)].data();
      for (size_t done = 0; done < bytes;) {
        const ssize_t w = write(fd[1], p + done, bytes - done);
        if (w < 0 && errno == EINTR) continue;
        if (w <= 0) { ok = false; break; }
        done += size_t(w);
      }
    }
  }
  close(fd[1]);
  sigaction(SIGPIPE, &old, nullptr);
  int status = -1;
  while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
  if (!titleAss.empty()) unlink(titleAss.c_str());
  if (!consoleAss.empty()) unlink(consoleAss.c_str());
  if (ok && WIFEXITED(status) && WEXITSTATUS(status) == 0) {
    std::fprintf(stderr, "wrote %s\n", mp4.c_str());
    return true;
  }
  if (WIFEXITED(status) && WEXITSTATUS(status) == 127) std::fprintf(stderr, "-out_mp4: ffmpeg not found; the sound is in %s\n", wav.c_str());
  else std::fprintf(stderr, "-out_mp4: ffmpeg failed; the sound is in %s\n", wav.c_str());
  return false;
}

}  // namespace pajupilli
