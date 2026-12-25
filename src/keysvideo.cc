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
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "knob.h"
#include <set>
#include "bassplan.h"
#include "ensemble.h"
#include "horn.h"
#include "organ.h"
#include "rng.h"
#include "videocanvas.h"
#include "windplayer.h"
#include "windtile.h"
#include "stringtile.h"
#include "plucktile.h"
#include "strucktile.h"
#include "heldtile.h"
#include "bellmoves.h"
#include "choir.h"
#include "guitarinst.h"
#include "jazzguitar.h"
#include "ebass.h"
#include "fretless.h"
#include "modalinst.h"
#include "bassinst.h"

namespace pajupilli {

using namespace video;

namespace {

struct KNote {
  double on = 0, off = -1;  // s (off < 0: still down)
  int ch = 0, raw = 0, key = 60, vel = 64, track = 0, role = -1, staff = 0;
  bool rings = false;
  int hand = 0;        // the colour: 0 right hand / main manual, 1 left hand / Pedal, 2 Swell, 3 Positiv
  double tailEnd = 0;  // its ring under the pedal ends (s; <= off: none)
  int organDiv = -1;   // a church organ's division (0 Hauptwerk, 1 Swell, 2 Positiv, 3 Pedal; -1: not the organ's)
  int manual = 0;      // a two-manual harpsichord's: 0 the lower, 1 the upper
};
struct KPedal { double t; int ch; float depth; };

std::mutex gMutex;
std::atomic<bool> gOn{false};
std::vector<KNote> gNotes;
std::vector<KPedal> gPedal;
std::map<int, size_t> gOpen;  // ch * 128 + raw -> its note
std::set<int> gHarpsichordCh;  // (keysVideoHarpsichord)
std::vector<std::pair<double, std::string>> gReg;  // the organ's registrations, as drawn
std::vector<std::pair<double, float>> gSwell;      // ... its swell box's opening
struct SungPoint { double t; float midi, db; };
std::map<uint32_t, std::vector<SungPoint>> gSung;  // the singers' pitch as sung, by singer
// ... their vowels, their phrases' breaths and how they stand (the soloists' tiles).
struct SungBreath { double from, to, end; float fill0, fill1; };
struct SungPose { double t; float down, side; };
struct KSinger { std::string voice; std::vector<KeysSungSpan> spans; std::vector<SungBreath> breaths; std::vector<SungPose> poses; };
std::map<uint32_t, KSinger> gSingers;
// The band's bass (on its fingerboard) and drums (the kit).
struct KBass {
  double on = 0, off = -1;
  int ch = 0, raw = 0, key = 0, vel = 64;
  bool touched = false;
  int string = -1, fret = 0, strings = 4, finger = 0, kind = 0;  // (BassTouch's)
  int open[5] = {28, 33, 38, 43, 0};
  std::string inst;
};
struct KDrum { double t; int key, vel; std::string inst; };
std::vector<KBass> gBass;
std::map<int, size_t> gBassOpen;  // ch * 128 + raw -> its note
std::vector<KDrum> gDrums;
// The woodwinds, by part; the voice of each that is drawn (the one blowing).
struct KWind { WindPart part; int voice = -1; bool blown = false, fits = true; };
std::map<int, KWind> gWinds;
// The bowed strings', the same way.
struct KString { StringPart part; int voice = -1; bool played = false, fits = true; };
std::map<int, KString> gStrings;
// The guitars', the electric basses' and the banjo's.
struct KPlucked { PluckPart part; bool played = false, fits = true; };
std::map<int, KPlucked> gPlucked;
// The mallets', the bells', the timpani's and the harp's.
struct KStruck { StruckPart part; bool played = false, fits = true; };
std::map<int, KStruck> gStruck;
// What is held, hung, squeezed or sung, by part (4 x its id; + 1 its church bells), and the keys of all parts but the drums'.
struct KHeld { HeldPart part; int skip = 0; bool fits = true; };
std::map<int, KHeld> gHeld;
struct KHeldKey { HeldNote n; int raw; };
std::map<int, std::vector<KHeldKey>> gHeldKeys;
// (the drum kit's own cymbals: no tiles of theirs, but their swinging is the picture's too)
bool kitCymbal(const std::string& n) { return n == "crash-cymbal" || n == "crash-cymbal-2" || n == "ride-cymbal" || n == "ride-cymbal-2" || n == "china-cymbal" || n == "splash-cymbal"; }
std::string gTitle, gComposer;
bool gScore = false;

}  // namespace

void keysVideoEnable(bool on) { gOn = on; }

void keysVideoManual(int ch, int raw, int manual) {
  std::lock_guard<std::mutex> lock(gMutex);
  const auto it = gOpen.find(ch * 128 + raw);
  if (it != gOpen.end() && it->second < gNotes.size()) gNotes[it->second].manual = manual;
}

void keysVideoHarpsichord(int ch) {
  std::lock_guard<std::mutex> lock(gMutex);
  gHarpsichordCh.insert(ch);
}
bool keysVideoEnabled() { return gOn; }

void keysVideoBegin(const std::string& title, const std::string& composer, bool score) {
  if (!gOn) return;
  std::lock_guard<std::mutex> lock(gMutex);
  gNotes.clear(), gPedal.clear(), gOpen.clear(), gReg.clear(), gSwell.clear(), gSung.clear(), gSingers.clear();
  gBass.clear(), gBassOpen.clear(), gDrums.clear(), gWinds.clear(), gStrings.clear(), gPlucked.clear(), gStruck.clear(), gHeld.clear(), gHeldKeys.clear();
  gTitle = title, gComposer = composer, gScore = score;
}

void keysVideoNoteOff(double t, int ch, int raw) {
  if (!gOn) return;
  std::lock_guard<std::mutex> lock(gMutex);
  if (auto b = gBassOpen.find(ch * 128 + raw); b != gBassOpen.end()) {
    gBass[b->second].off = std::max(t, gBass[b->second].on + 0.01);
    gBassOpen.erase(b);
  }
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
  std::vector<KeysSungSpan>& spans = gSingers[singer].spans;
  spans.insert(spans.end(), notes.begin(), notes.end());
}

void keysVideoSungBreath(uint32_t singer, const char* voice, double from, double to, double end, double fill0, double fill1) {
  if (!gOn) return;
  std::lock_guard<std::mutex> lock(gMutex);
  KSinger& k = gSingers[singer];
  k.voice = voice;
  k.breaths.push_back({from, std::max(from, to), end, float(fill0), float(fill1)});
}

void keysVideoSungPose(uint32_t singer, double t, double down, double side) {
  if (!gOn) return;
  std::lock_guard<std::mutex> lock(gMutex);
  std::vector<SungPose>& p = gSingers[singer].poses;
  if (p.empty() || t - p.back().t >= 0.02) p.push_back({t, float(down), float(side)});
}

void keysVideoBassNote(double t, int ch, int raw, int key, int vel, const char* inst) {
  if (!gOn) return;
  keysVideoNoteOff(t, ch, raw);
  std::lock_guard<std::mutex> lock(gMutex);
  KBass n;
  n.on = std::max(0.0, t), n.ch = ch, n.raw = raw, n.key = key, n.vel = std::clamp(vel, 1, 127), n.inst = inst ? inst : "";
  gBassOpen[ch * 128 + raw] = gBass.size();
  gBass.push_back(n);
}

void keysVideoBassTouch(int ch, const BassTouch& bt) {
  if (!gOn) return;
  std::lock_guard<std::mutex> lock(gMutex);
  for (KBass& n : gBass)  // (the oldest key of the channel waiting for its hands)
    if (n.ch == ch && !n.touched && n.key == bt.key) {
      n.touched = true, n.string = bt.string, n.fret = bt.fret, n.strings = std::clamp(bt.strings, 1, 5), n.finger = bt.finger, n.kind = bt.kind;
      for (int k = 0; k < 5; ++k) n.open[k] = bt.open[k];
      return;
    }
}

void keysVideoDrum(double t, int key, int vel, const char* inst) {
  if (!gOn) return;
  std::lock_guard<std::mutex> lock(gMutex);
  gDrums.push_back({std::max(0.0, t), key, std::clamp(vel, 1, 127), inst ? inst : ""});
}

void keysVideoWind(double t, int id, Ensemble& part) {
  if (!gOn) return;
  static const bool kWinds = knob("PJ_NOTES_WINDS", 1) > 0;
  if (!kWinds) return;
  std::lock_guard<std::mutex> lock(gMutex);
  KWind& w = gWinds[id];
  if (!w.fits) return;
  // (the voice drawn: kept while it blows, else the first that does)
  int next = -1;
  for (int q = 0; q < part.size(); ++q) {
    const auto* p = dynamic_cast<const WindPlayer*>(&part.player(q));
    if (!p) continue;
    WindFrame f;
    p->windNow(&f);
    if (next < 0 && f.on) next = q;
    if (q == w.voice && f.on) { next = q; break; }
  }
  const int was = w.voice;
  if (next >= 0) w.voice = next;
  else if (w.voice < 0) w.voice = 0;
  if (w.voice >= part.size()) { w.fits = false; return; }
  const auto* p = dynamic_cast<const WindPlayer*>(&part.player(w.voice));
  const Tube& m = part.model(w.voice);
  if (!p) { w.fits = false; return; }
  if (was < 0) {
    WindShape& s = w.part.shape;
    s.name = m.instrument().name, s.family = m.instrument().family;
    m.windShape(&s);
    if (const auto* horn = dynamic_cast<const Horn*>(&m)) s.valves = horn->valves(), s.slide = float(1e-3 * horn->slideMost());
    if (!windTileFits(s)) { w.fits = false; return; }
  }
  WindFrame f;
  p->windNow(&f);
  // (a model at another rate than the room's sounds from a point, however its player aims it, unless its openings are
  // resampled: the soprano and the bass recorder; Voice::hasParts)
  if (m.aimed() && !m.partsUp() && std::abs(m.fs() - 48000) > 1) f.moves = false;
  f.t = t;
  m.holeOpenings(f.open, WindFrame::kHoles);
  if (was != w.voice) f.air = -1;  // (another voice's air counts from its own start)
  w.blown = w.blown || f.on;
  w.part.frames.push_back(f);
}

void keysVideoString(double t, int id, Ensemble& part) {
  if (!gOn) return;
  static const bool kStrings = knob("PJ_NOTES_STRINGS", 1) > 0;
  if (!kStrings) return;
  std::lock_guard<std::mutex> lock(gMutex);
  // (the part's players, a section's in their own blocks too, by their instrument: one drawn of each)
  struct Desk { const char* name; std::vector<const BowPlayer*> who; };
  std::vector<Desk> desks;
  bool other = false;
  // (the ensemble strings' parts, all played by one orchestra: it is drawn once, in the first part's call)
  Ensemble* const all = part.stringOrchestra();
  constexpr int kShared = -1;
  if (all)
    if (auto it = gStrings.find(4 * kShared); it != gStrings.end() && !it->second.part.frames.empty() && it->second.part.frames.back().t >= t) return;
  const int key = all ? kShared : id;
  (all ? *all : part).eachPlayer([&](Performer& q) {
    const auto* p = dynamic_cast<const BowPlayer*>(&q);
    if (!p) { other = true; return; }
    const char* name = p->model().instrument().name;
    auto it = std::find_if(desks.begin(), desks.end(), [&](const Desk& d) { return !std::strcmp(d.name, name); });
    if (it == desks.end()) it = desks.insert(desks.end(), Desk{name, {}});
    it->who.push_back(p);
  });
  if (desks.empty() || (other && desks.size() > 4)) return;
  auto sounding = [](const StringFrame& g) { return g.bowing() || *std::max_element(g.swing, g.swing + 4) > 1e-5f; };
  for (size_t d = 0; d < std::min(desks.size(), size_t(4)); ++d) {
    KString& k = gStrings[4 * key + int(d)];
    if (!k.fits || (k.voice >= 0 && k.part.shape.name != desks[d].name)) continue;
    // (the player drawn: kept while it sounds, else the first that does, else kept)
    int next = -1;
    StringFrame f;
    auto look = [&](int q) {
      StringFrame g;
      desks[d].who[size_t(q)]->handsNow(&g);
      if (next < 0 || sounding(g)) next = q, f = g;
      return sounding(g);
    };
    const int n = int(desks[d].who.size());
    if (k.voice < 0 || k.voice >= n || !look(k.voice))
      for (int q = 0; q < n; ++q)
        if (look(q)) break;
    if (k.voice < 0) {
      StringShape& s = k.part.shape;
      s.name = desks[d].name;
      if (!stringTileFits(s.name)) { k.fits = false; continue; }
      const Bass& b = desks[d].who[size_t(next)]->model().bass();
      for (int i = 0; i < 4; ++i) s.open[i] = float(b.openLength(i));
      s.notch = float(b.spec().notch), s.hair = float(b.spec().bowLength + 0.05);
      s.section = part.size() == 0;
    }
    k.voice = next;
    f.t = t;
    k.played = k.played || sounding(f);
    k.part.frames.push_back(f);
  }
}

void keysVideoStruck(double t, int id, Ensemble& part) {
  if (!gOn) return;
  static const bool kStruck = knob("PJ_NOTES_STRUCK", 1) > 0;
  if (!kStruck) return;
  std::lock_guard<std::mutex> lock(gMutex);
  KStruck& k = gStruck[id];
  if (!k.fits) return;
  auto* p = part.size() > 0 ? dynamic_cast<StrikingHands*>(&part.player(0)) : nullptr;
  if (!p || (k.part.frames.empty() && !(p->struckShape(&k.part.shape) && struckTileFits(k.part.shape.name)))) { k.fits = false; return; }
  k.part.frames.emplace_back();
  StruckFrame& f = k.part.frames.back();
  f.t = t;
  p->struckNow(&f);
  p->takeStrikes(&f.touches);
  // (what rings as a church bell has a tile of its own)
  if (const auto* bells = dynamic_cast<const BellRinging*>(part.mover()))
    f.touches.erase(std::remove_if(f.touches.begin(), f.touches.end(), [&](const StruckTouch& q) { return bells->has(k.part.shape.low + q.piece); }), f.touches.end());
  k.played = k.played || !f.touches.empty();
}

void keysVideoPlucked(double t, int id, Ensemble& part) {
  if (!gOn) return;
  static const bool kPlucked = knob("PJ_NOTES_PLUCKED", 1) > 0;
  if (!kPlucked) return;
  std::lock_guard<std::mutex> lock(gMutex);
  KPlucked& k = gPlucked[id];
  if (!k.fits) return;
  auto* p = part.size() > 0 ? dynamic_cast<PluckingHands*>(&part.player(0)) : nullptr;
  if (!p) { k.fits = false; return; }
  if (k.part.frames.empty()) {
    PluckShape& s = k.part.shape;
    Tube& m = part.model(0);
    s.name = m.instrument().name;
    if (!pluckTileFits(s.name)) { k.fits = false; return; }
    if (auto* g = dynamic_cast<GuitarModel*>(&m)) {
      s.capo = g->tuning().capo, s.frets = g->guitar().frets();
      s.scale = float(g->guitar().spec().scale * std::exp2(s.capo / 12.0));
      if (const auto* gp = dynamic_cast<const GuitarPlayer*>(p)) s.bar = gp->withBar();
    } else if (auto* b = dynamic_cast<ElectricBassModel*>(&m)) {
      s.strings = b->tuning().strings, s.frets = b->bass().frets(), s.scale = float(b->bass().spec().scale);
    } else if (auto* f = dynamic_cast<FretlessBassModel*>(&m)) {
      s.strings = f->bass().spec().strings, s.scale = float(f->bass().spec().scale), s.fretless = true;
    } else if (s.name == "sitar") {
      s.strings = 6, s.frets = 0, s.scale = 0.88f, s.fretless = true;  // (its frets, tied on and arched, the tile's own)
    } else if (s.name == "shamisen") {
      s.strings = 3, s.frets = 0, s.scale = 0.80f, s.fretless = true;
    } else {
      s.strings = 5, s.frets = 22, s.scale = 0.67f;
    }
  }
  k.part.frames.emplace_back();
  PluckFrame& f = k.part.frames.back();
  f.t = t;
  p->handsNow(&f);
  if (const LapPose* at = part.player(0).swaying()) f.moves = true, f.pose = *at;
  p->takePlucks(&f.touches);
  k.played = k.played || !f.touches.empty();
}

void keysVideoHeld(double t, int id, Ensemble& part) {
  if (!gOn) return;
  static const bool kHeld = knob("PJ_NOTES_HELD", 1) > 0;
  if (!kHeld) return;
  std::lock_guard<std::mutex> lock(gMutex);
  KHeld& h = gHeld[4 * id];
  if (!h.fits) return;
  if (h.part.name.empty()) {
    if (part.wholeChoir()) h.part.name = "choir";
    else if (part.size() > 0) h.part.name = part.model(0).instrument().name;
    const bool bells = dynamic_cast<const BellRinging*>(part.mover()) != nullptr;
    // (the drums' instruments on a melodic channel, a melody's on the drums': only where they belong; no handbells that stand still)
    if (!(bells || (h.part.name != "tinkle-bell" && h.part.name != "church-bells" && heldTileFits(h.part.name)) || (id / 128 == 9 && kitCymbal(h.part.name)))) { h.fits = false; return; }
    if (bells) h.part.name = "tinkle-bell";
  }
  const bool choir = h.part.name == "choir";
  if (choir && h.skip++ % 4) return;  // (many singers, slow to move: every 21 ms)
  HeldFrame f;
  f.t = t;
  if (part.mover()) f.pose = part.mover()->pose();
  else if (part.size() > 0 && part.player(0).swaying()) f.pose = *part.player(0).swaying();
  if (const auto* bells = dynamic_cast<const BellRinging*>(part.mover())) {
    HeldFrame c = f;
    for (int j = 0; j < bells->bells(); ++j) {
      BellRinging::Seen b;
      const bool is = bells->seen(j, &b);
      for (int church = 0; church < 2; ++church) {
        std::vector<float>& v = church ? c.v : f.v;
        if (is && b.church == (church == 1)) v.insert(v.end(), {float(b.key), float(church), float(b.x), float(b.y), float(b.z), float(b.mx), float(b.my), float(b.mz), float(b.since), float(b.hard)});
        else v.insert(v.end(), {0, float(church), 0, 0, 0, 0, 0, -1, -1, 0});
      }
    }
    KHeld& bell = gHeld[4 * id + 1];
    bell.part.name = "church-bells";
    bell.part.frames.push_back(std::move(c));
  } else if (choir) {
    part.eachPlayer([&](Performer& p) {
      const auto* s = dynamic_cast<const SingerPlayer*>(&p);
      if (!s) return;
      const SingerModel::Controls& q = s->singer().controls();
      double down = 0, side = 0;
      s->facing(&down, &side);
      f.v.insert(f.v.end(), {float(s->singer().part()), s->projectSounding() ? 1.0f : 0.0f, float(q.lung), float(q.vowel), float(s->jawNow()), float(down), float(side)});
    });
  } else if (part.size() > 0) {
    if (const auto* p = dynamic_cast<const HeldHands*>(&part.player(0))) p->heldNow(&f.v);
    else
      for (int q = 0; q < part.size(); ++q) {  // (what is blown: of the voices that sound the one with the most breath, a bagpipe's chanter before its drones; else the first)
        const auto* wind = dynamic_cast<const WindPlayer*>(&part.player(q));
        if (!wind) continue;
        WindFrame w;
        wind->windNow(&w);
        if (!f.v.empty() && !(w.on && (f.v[0] < 1 || w.lung > f.v[1]))) continue;
        const int holes = std::clamp(part.model(q).holeOpenings(w.open, WindFrame::kHoles), 0, WindFrame::kHoles);
        f.v = {w.on ? 1.0f : 0.0f, w.lung, w.moves ? w.down : 0, w.moves ? w.side : 0};
        f.v.insert(f.v.end(), w.open, w.open + holes);
      }
  }
  h.part.frames.push_back(std::move(f));
}

void keysVideoHeldNote(double t, int id, int raw, int key, int vel) {
  if (!gOn) return;
  std::lock_guard<std::mutex> lock(gMutex);
  gHeldKeys[id].push_back({{std::max(0.0, t), -1, key, std::pow(float(std::clamp(vel, 1, 127)) / 127, 0.8f)}, raw});
}

void keysVideoHeldNoteOff(double t, int ch, int raw) {
  if (!gOn) return;
  std::lock_guard<std::mutex> lock(gMutex);
  for (auto it = gHeldKeys.lower_bound(128 * ch); it != gHeldKeys.end() && it->first < 128 * (ch + 1); ++it) {
    std::vector<KHeldKey>& k = it->second;
    for (size_t i = k.size(), n = 0; i-- > 0 && n < 256; ++n)
      if (k[i].raw == raw && k[i].n.off < 0) { k[i].n.off = std::max(k[i].n.t + 0.02, t); return; }
  }
}

namespace {
// The held instruments' parts with their strokes: those that sound at all.
std::vector<HeldPart> heldParts() {
  std::vector<HeldPart> all;
  for (const auto& [at, h] : gHeld) {
    if (!h.fits || h.part.frames.empty() || (at / 4 / 128 == 9 && kitCymbal(h.part.name))) continue;
    HeldPart p;
    p.name = h.part.name;
    if (at / 4 / 128 == 9) {
      for (const KDrum& d : gDrums)
        if (d.inst == p.name) p.notes.push_back({d.t, d.t + 0.1, d.key, std::pow(float(d.vel) / 127, 0.8f)});
    } else if (const auto it = gHeldKeys.find(at / 4); it != gHeldKeys.end()) {
      for (const KHeldKey& k : it->second) p.notes.push_back(k.n);
    }
    bool rings = !p.notes.empty();
    if (p.name == "church-bells" || p.name == "tinkle-bell")  // (its own bells, not the others')
      rings = std::any_of(h.part.frames.begin(), h.part.frames.end(), [](const HeldFrame& f) { for (size_t k = 8; k < f.v.size(); k += 10) if (f.v[k] >= 0) return true; return false; });
    if (!rings) continue;
    std::stable_sort(p.notes.begin(), p.notes.end(), [](const HeldNote& a, const HeldNote& b) { return a.t < b.t; });
    p.frames = h.part.frames;
    all.push_back(std::move(p));
  }
  return all;
}

// The solo singers' parts, a frame each 1/60 s: what src/solotile.cc draws. More than four: a choir (src/choirtile.cc).
std::vector<HeldPart> soloParts(double secs) {
  std::vector<HeldPart> all;
  static const bool kHeld = knob("PJ_NOTES_HELD", 1) > 0;
  if (!kHeld) return all;
  static const char* const kVoice[] = {"profondo", "bass", "baritone", "tenor", "countertenor", "contralto", "mezzo", "soprano", "coloratura"};
  static const int kPartOf[] = {0, 0, 1, 2, 3, 3, 4, 5, 5};
  std::map<std::string, int> twins;
  int who = 0;
  for (const auto& [id, pts] : gSung) {
    const auto it = gSingers.find(id);
    if (pts.empty() || it == gSingers.end() || it->second.voice.empty()) continue;
    std::vector<SungPoint> P = pts;
    std::stable_sort(P.begin(), P.end(), [](const SungPoint& a, const SungPoint& b) { return a.t < b.t; });
    std::vector<KeysSungSpan> V = it->second.spans;
    std::stable_sort(V.begin(), V.end(), [](const KeysSungSpan& a, const KeysSungSpan& b) { return a.at < b.at; });
    const std::vector<SungBreath>& B = it->second.breaths;
    const std::vector<SungPose>& Q = it->second.poses;
    std::vector<float> db;
    for (const SungPoint& q : P) db.push_back(q.db);
    std::nth_element(db.begin(), db.begin() + long((db.size() - 1) * 85 / 100), db.end());  // (one loud top note does not make the rest small)
    const float loud = db[(db.size() - 1) * 85 / 100];
    const int kind = int(std::find(std::begin(kVoice), std::end(kVoice), it->second.voice) - std::begin(kVoice));
    HeldPart part;
    part.name = "soloist", part.label = it->second.voice == "bass" ? "bass voice" : it->second.voice;
    if (twins[part.label]++) part.label += " " + std::to_string(twins[part.label]);
    part.notes.push_back({P.front().t, P.back().t, int(std::lround(P.front().midi)), 1});
    size_t p = 0, v = 0, b = 0, q = 0;
    float level = 0, mouth = 0, wide = 0.5f, arms = 0;
    constexpr float dt = 1.0f / 60;
    auto toward = [&](float& x, float to, float tau) { x += (to - x) * (1 - std::exp(-dt / tau)); };
    for (long i = 0; double(i) * dt <= secs + 0.1; ++i) {
      const double t = double(i) * dt;
      while (p + 1 < P.size() && P[p + 1].t <= t) ++p;
      while (v + 1 < V.size() && V[v + 1].at <= t + 0.04) ++v;  // (the mouth a little before the note)
      while (b + 1 < B.size() && B[b + 1].from <= t) ++b;
      while (q + 1 < Q.size() && Q[q + 1].t <= t) ++q;
      const bool voiced = P[p].t <= t && t - P[p].t < 0.03;
      toward(level, voiced ? std::clamp(1 + (P[p].db - loud) / 36, 0.05f, 1.0f) : 0, 0.035f);
      float lungs = 0.35f, in = 0;
      if (!B.empty()) {
        const SungBreath& a = B[b];
        const float before = b ? B[b - 1].fill1 : a.fill1;
        if (t < a.from) lungs = before;
        else if (t < a.to) { const float u = float((t - a.from) / std::max(1e-3, a.to - a.from)); lungs = lerp(before, a.fill0, ease(u)), in = std::sin(float(M_PI) * u); }
        else lungs = lerp(a.fill0, a.fill1, float(std::clamp((t - a.to) / std::max(0.1, a.end - a.to), 0.0, 1.0)));
      }
      if (!V.empty() && t >= V[v].at - 0.04 && t < V[v].at + V[v].len && V[v].f1[0] > 0) {
        const float u = ease(float((t - V[v].at) / std::max(0.05, V[v].len) - 0.55) / 0.35f), f1 = lerp(V[v].f1[0], V[v].f1[1], u), f2 = lerp(V[v].f2[0], V[v].f2[1], u);
        toward(mouth, std::clamp((f1 - 180) / 560, 0.12f, 1.0f), 0.03f), toward(wide, std::clamp((f2 - 700) / 1500, 0.0f, 1.0f), 0.04f);
      } else {
        toward(mouth, 0, 0.05f);
      }
      toward(arms, std::clamp(1.7f * (level - 0.42f), 0.0f, 1.0f), 1.1f);  // (the gesture: slow, after the line)
      HeldFrame f;
      f.t = t;
      const float down = Q.empty() ? 0 : Q[q].down, side = Q.empty() ? 0 : Q[q].side;
      f.v = {kind >= 5 ? 1.0f : 0.0f, voiced ? P[p].midi : 0.0f, level, lungs, in, mouth, wide, down, side, arms, float(who)};
      part.frames.push_back(std::move(f));
    }
    // (a choir's singer: its part, singing, its lungs' pressure, its vowel 0 u .. 5 i, its jaw, its turns)
    part.piece = kPartOf[std::min(kind, 8)];
    all.push_back(std::move(part));
    ++who;
  }
  if (all.size() <= 4) return all;
  HeldPart choir;
  choir.name = "choir";
  for (size_t i = 0; i < all[0].frames.size(); ++i) {
    HeldFrame f;
    f.t = all[0].frames[i].t;
    for (const HeldPart& p : all) {
      const std::vector<float>& v = p.frames[i].v;
      f.v.insert(f.v.end(), {float(p.piece), v[2] > 0.03f ? 1.0f : 0.0f, 1000 * v[2], 5 * v[6], v[5], v[7], v[8]});
    }
    choir.frames.push_back(std::move(f));
  }
  choir.notes = all[0].notes;
  return {choir};
}
}  // namespace

bool keysVideoHasNotes() {
  std::lock_guard<std::mutex> lock(gMutex);
  for (const auto& [id, keys] : gHeldKeys)
    if (const auto it = gHeld.find(4 * id); it != gHeld.end() && it->second.fits && !it->second.part.frames.empty() && !keys.empty()) return true;
  for (const auto& [id, k] : gStruck)
    if (k.fits && k.played) return true;
  for (const auto& [id, k] : gPlucked)
    if (k.fits && k.played) return true;
  for (const auto& [id, k] : gStrings)
    if (k.fits && k.played) return true;
  for (const auto& [id, w] : gWinds)
    if (w.fits && w.blown) return true;
  return !gNotes.empty() || !gBass.empty() || !gDrums.empty();
}

namespace {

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

struct Scene {
  Layout L;
  const Theme* th = nullptr;
  std::vector<KNote> notes;  // by onset
  double maxSpan = 0;        // the longest a note is seen after its onset (s)
  std::map<int, std::vector<KPedal>> pedal;  // the keyboard channels'
  double fall = 3.2;
  bool glowOn = true, hasPedal = false;
  bool harpsichord = false;  // (a harpsichord's keyboard: the naturals dark, the sharps light)
  bool twoManuals = false;   // (... and its two manuals, the upper behind: every harpsichord here is a double)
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
  // The tonewheel organ's console (the owner, 2026-12-25: "the keyboard with two manuals, drawbars and pedals with the notes falling on
  // them"): the drawbars in a band at the top, as far out as they are drawn; the upper manual, the lower, the 25 pedals; the swell
  // pedal and the rotary speakers' switch beside those. tone: by time, src/leslietile.cc's HeldFrame::v up to its cabinets.
  bool tonewheel = false;
  std::vector<std::pair<double, std::vector<float>>> tone;
  float barX(int i) const { return L.left + (L.right - L.left) * (float(i) + (i < 9 ? 0.0f : i < 11 ? 1.4f : 2.8f) + 0.5f) / 22.8f; }  // (the upper's 9, the pedals' 2, the lower's 9)
  float railTop = 0, railBottom = 0;
  int pedals() const { return tonewheel ? 60 : 67; }  // (the pedalboard's last key)
  // The singers' lines (src/keysvideo.h keysVideoSungPhrase): each its pitch as sung, by time, and its loud level.
  struct SungLine { std::vector<SungPoint> pts; float loudDb = 0; };
  std::vector<SungLine> sung;
  // The band (src/keysvideo.h): the bass on its fingerboard, the drum kit; their views are defined below.
  std::shared_ptr<struct BassView> bass;
  std::shared_ptr<struct KitView> kit;
  // The woodwinds' tiles (src/windtile.h); alone they are the whole picture, else a panel at the keys' right, `panel` px.
  std::vector<std::shared_ptr<const WindTile>> winds;
  std::vector<std::shared_ptr<const StringTile>> strings;  // (among the winds' tiles)
  std::vector<std::shared_ptr<const PluckTile>> plucked;
  std::vector<std::shared_ptr<const StruckTile>> struck;
  std::vector<std::shared_ptr<const HeldTile>> held;
  struct Square { float x0, y0, x1, y1; };
  std::vector<Square> squares;  // (a family's each, where there are several)
  bool windsAlone = false;
  bool noKeys = false;  // (a kit or a bass with no keyboard's part and no voice: no keyboard over them)
  int panel = 0;
};

// Where a pitch lies on the keyboard (MIDI, cents in: between two keys' middles).
float pitchX(const Layout& L, float midi) {
  midi = std::clamp(midi, float(L.lo), float(L.hi));
  const int k = std::min(int(std::floor(midi)), L.hi - 1);
  const float c0 = 0.5f * (L.x0[k] + L.x1[k]), c1 = 0.5f * (L.x0[k + 1] + L.x1[k + 1]);
  return c0 + (midi - k) * (c1 - c0);
}

// The manual (0 III, 1 II, 2 I) or the pedalboard (3) an organ note is played on.
int consoleRow(const KNote& n) { return n.organDiv < 0 && n.role >= 0 ? (n.role == 1 ? 3 : n.role == 2 ? 1 : 0) : n.organDiv == 1 ? 0 : n.organDiv == 2 ? 2 : n.organDiv == 3 ? 3 : 1; }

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
  // (a harpsichord's dark naturals parted by a lighter gap, as the light key wood shows between them)
  const Rgb gap = s.harpsichord ? mix(s.th->black, s.th->white, 0.45f) : scale(s.th->black, 0.9f);
  cv.rect(L.left - 3, float(top), L.right + 3, float(bottom) + 2, gap, 1.0f);
  const float lip = std::min(5.0f, 0.06f * (bottom - top));
  for (int k = L.lo; k <= L.hi; ++k) {
    if (isBlack(k)) continue;
    const float d = depth[k];
    const float x0 = L.x0[k] + 0.5f, x1 = L.x1[k] - 0.5f;
    // (the key down: its front a little higher, the gap under it shows; tinted by its hand, more near the back)
    const float front = float(bottom) - 3.5f * d;
    Rgb c = s.harpsichord ? s.th->black : s.th->white;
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
    Rgb c = s.harpsichord ? s.th->white : s.th->black;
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
  cv.rect(L.left - 3, top, L.x1[s.pedals()] + 12, bottom, scale(s.th->panel, 0.7f), 1.0f);
  cv.rect(L.left - 3, top, L.x1[s.pedals()] + 12, top + 6, c8(0, 0, 0), 0.45f, 0.0f);
  const Rgb oak = c8(198, 160, 110), ebony = c8(40, 34, 30);
  for (int k = 36; k <= s.pedals(); ++k) {
    if (isBlack(k)) continue;
    const float d = depth[k], cx = 0.5f * (L.x0[k] + L.x1[k]), w = 0.56f * (L.x1[k] - L.x0[k]);
    Rgb c = oak;
    if (d > 0) c = mix(c, tint[k], 0.5f * d);
    cv.bar(cx - 0.5f * w, top + 3 + 3 * d, cx + 0.5f * w, bottom - 3, 3.0f, c, 1.0f, 1e9f);
    cv.rect(cx - 0.5f * w + 2, top + 3 + 3 * d, cx + 0.5f * w - 2, bottom - 3, c8(255, 240, 210), 0.10f, 0.0f);  // (the grain's sheen)
  }
  for (int k = 36; k <= s.pedals(); ++k) {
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

// ---- The band (src/keysvideo.h): the bass on its fingerboard, the drums as the kit seen from above ----

// The bass's fingerboard strip, the instrument lying along the picture: the nut at the left, the bridge at the right, the
// lowest string at the bottom. The stopping hand's fingers come up from under the strip, the plucking hand's down
// from over it, by the end of the fingerboard.
struct BassView {
  bool on = false, fretted = false, upright = true, fretless = false;
  int ch = -1, strings = 4, open[5] = {28, 33, 38, 43, 0};
  float y0 = 0, y1 = 0, sp = 0, sy[5] = {};  // the strip, the strings' spacing, each string's line (0 the lowest)
  float nutX = 0, scaleLen = 0, boardEnd = 0, pluckX = 0, bridgeX = 0;
  int boardFrets = 26;
  float span = 2;                              // the stopping hand's reach (semitones, finger 1 to 4)
  float slots[4] = {0, 1, 1.6f, 2};            // its fingers' places over the first's
  std::vector<KBass> notes;                    // by onset
  std::vector<int> stopped;                    // the notes stopped by a finger (index into notes), in order
  std::vector<float> handAt;                   // ... the first finger's semitone at each
  std::vector<int> plucks;                     // the notes the right hand plays (index), in order
  std::vector<int> pluckFinger;                // ... with which: 0 index, 1 middle, 2 thumb, 3 index and middle
  float x(float semis) const { return nutX + scaleLen * (1 - std::exp2(-semis / 12)); }
  // Standing (an upright, src/keysvideo.h): the strings running down from the nut at nutY to the bridge, across them
  // spN apart at the nut, spB at the bridge, seen from the front: the E string at the left, the G at the right (as a
  // violin or a cello from the front: the bass side at the left; the owner, 2026-12-13: they were the other way).
  bool standing = false;
  float cx = 0, nutY = 0, bridgeY = 0, spN = 13, spB = 21, boardEndY = 0, pluckY = 0, bodyTop = 0, bodyBottom = 0, bodyW = 110;
  float alongY(float semis) const { return nutY + scaleLen * (1 - std::exp2(-semis / 12)); }
  float spAt(float y) const { return spN + (spB - spN) * std::clamp((y - nutY) / scaleLen, 0.0f, 1.0f); }
  float acrossX(float c, float y) const { return cx + (c - 0.5f * float(strings - 1)) * spAt(y); }
  float boardHalf(float y) const { return 0.5f * float(strings - 1) * spAt(y) + 0.55f * spAt(y); }
  float boardRight(float y) const { return cx + boardHalf(y); }
  // (the body's half width at y: sloping shoulders, the upper bout, the C bouts' waist by the bridge, the lower bout)
  float bodyHalf(float y) const {
    static const float kV[] = {0.0f, 0.05f, 0.14f, 0.26f, 0.40f, 0.52f, 0.64f, 0.79f, 0.92f, 1.0f};
    static const float kW[] = {0.10f, 0.34f, 0.62f, 0.78f, 0.68f, 0.60f, 0.72f, 1.0f, 0.93f, 0.60f};
    const float v = (y - bodyTop) / (bodyBottom - bodyTop);
    if (v < 0 || v > 1) return 0;
    int k = 0;
    while (k < 8 && v > kV[k + 1]) ++k;
    // (a Catmull-Rom curve through the points: a smooth outline, no flat steps at them)
    const float u = (v - kV[k]) / (kV[k + 1] - kV[k]);
    const float p0 = kW[std::max(0, k - 1)], p1 = kW[k], p2 = kW[k + 1], p3 = kW[std::min(9, k + 2)];
    const float h0 = kV[k + 1] - kV[k];
    const float m1 = h0 * (p2 - p0) / (kV[std::min(9, k + 1)] - kV[std::max(0, k - 1)]), m2 = h0 * (p3 - p1) / (kV[std::min(9, k + 2)] - kV[k]);
    const float u2 = u * u, u3 = u2 * u;
    float w = (2 * u3 - 3 * u2 + 1) * p1 + (u3 - 2 * u2 + u) * m1 + (-2 * u3 + 3 * u2) * p2 + (u3 - u2) * m2;
    if (k == 0) w = std::max(w, boardHalf(y) / bodyW);
    if (v > 0.9f) w *= std::sqrt(std::max(0.0f, 1 - std::pow((v - 0.9f) / 0.1f, 2.0f)) * 0.6f + 0.4f);
    return w * bodyW;
  }
  float stopX(float semis) const {  // (where a finger stops it: behind its fret on a fretted neck)
    return semis <= 0 ? nutX : fretted ? x(semis) - 0.32f * (x(semis) - x(semis - 1)) : x(semis);
  }
};

// The drum kit from above, the drummer at its bottom edge.
struct KitView {
  bool on = false, brushes = false;
  enum Type { kDrum, kSnare, kKick, kCymbal, kHat };
  struct Hit { double t; float v, hx, hy; int key; bool brush; };
  struct Piece { int type; float cx, cy, r, w = 0, h = 0; float decay = 1; std::vector<Hit> hits; int lugs = 8; bool china = false; std::vector<HeldFrame> sway; };
  std::vector<Piece> pieces;  // drawn in order (the kick under the toms, the cymbals over all)
  float u = 1, dx = 540, dy = 1100;  // the scale; where the drummer sits
  struct HatState { double t; int key; };
  std::vector<HatState> hat;  // the hi-hat's pedal and strokes in order
  int hatPiece = -1, snarePiece = -1;
  double swirlBar = 2;           // (the brushes' swirl: a turn in this many s)
  std::vector<double> playing;   // every stroke's time (the swirl goes on while the drummer plays)
};

const Rgb kSkin = {214, 178, 152}, kSkinShade = {170, 128, 104};

// A finger: a capsule from its base to its tip, the tip a little rounder; its shadow on what lies under it first.
void drawFinger(Canvas& cv, float bx, float by, float tx, float ty, float r, float alpha, bool pressing, float clipY) {
  if (pressing) cv.disc(tx + 3, ty + 3, r * 1.05f, c8(0, 0, 0), c8(0, 0, 0), 0.32f * alpha, 3.0f);
  else cv.disc(tx + 5, ty + 6, r * 1.0f, c8(0, 0, 0), c8(0, 0, 0), 0.16f * alpha, 4.5f);
  cv.strokeSegment(bx, by, tx, ty, r * 1.12f, r, clipY);
  cv.strokeApply(kSkinShade, alpha);
  cv.strokeSegment(bx - 0.25f * r, by, tx - 0.2f * r, ty - 0.1f * r, r * 0.80f, r * 0.72f, clipY);
  cv.strokeApply(kSkin, alpha);
  cv.disc(tx - 0.25f * r, ty - 0.25f * r, 0.42f * r, c8(255, 236, 220), c8(255, 236, 220), 0.22f * alpha, 0.4f * r);  // (the nail's sheen)
}

// What the bass's hands and strings are doing at t, in the instrument's own terms: along a string in semitones from
// the nut, across the strings in string places (0 the lowest; between them fractions).
struct BassState {
  float amp[5] = {}, stop[5] = {};  // each string's swing (px) and where it is stopped (semitones)
  bool hand = false, press = false;
  float pos = 0, str = 0;           // the stopping hand's first finger (semitones), the string it is over
  int pressSlot = 0;
  bool rh = false;
  int who = 0;                      // the plucking finger: 0 index, 1 middle, 2 thumb, 3 both
  float play = 0, hover = 0;        // the playing finger's place across the strings, the others'
};

BassState bassState(const BassView& b, double t) {
  BassState st;
  // (the strings sounding: their swing dying away from the pluck, let go damped in a moment)
  for (int s = 0; s < b.strings; ++s) {
    const KBass* cur = nullptr;
    const KBass* prev = nullptr;
    double plucked = -1;
    for (const KBass& n : b.notes) {
      if (n.on > t) break;
      if (n.string != s) continue;
      prev = cur, cur = &n;
      if (n.kind != BassTouch::kSlur && n.kind != BassTouch::kSlide) plucked = n.on;
    }
    if (!cur || plucked < 0 || cur->kind == BassTouch::kThump) continue;
    double end = cur->off;  // (another string plucked since: a line is one voice, this one damped by then)
    for (const KBass& n : b.notes)
      if (n.on > cur->on && n.string >= 0 && n.string != s && n.kind != BassTouch::kSlur && n.kind != BassTouch::kSlide) { end = std::min(end, n.on + 0.03); break; }
    const double tau = b.upright ? 1.5 : 2.4;
    float a = (1.2f + 3.4f * cur->vel / 127.0f) * float(std::exp(-(t - plucked) / tau));
    if (cur->kind == BassTouch::kDead) a *= float(std::exp(-(t - plucked) / 0.05));
    if (t > end) a *= float(std::exp(-(t - end) / 0.06));
    a *= float(std::min(1.0, (t - plucked) / 0.008 + 0.3));
    float semis = float(cur->fret);
    if (cur->kind == BassTouch::kSlide && prev && t < cur->on + 0.07) semis = float(prev->fret) + (semis - float(prev->fret)) * ease(float((t - cur->on) / 0.07));
    st.amp[s] = a, st.stop[s] = semis;
  }
  // (the stopping hand: its first finger's place moving from note to note, just before the next or as it slides)
  if (!b.stopped.empty()) {
    st.hand = true;
    size_t i = 0;
    while (i + 1 < b.stopped.size() && b.notes[size_t(b.stopped[i + 1])].on <= t) ++i;
    const KBass& n = b.notes[size_t(b.stopped[i])];
    st.pos = b.handAt[i], st.str = float(n.string);
    bool moving = false;
    if (i + 1 < b.stopped.size()) {
      const KBass& m = b.notes[size_t(b.stopped[i + 1])];
      const bool slide = m.kind == BassTouch::kSlide;
      const double d = std::min(0.11, 0.5 * (m.on - n.on)), from = slide ? m.on : m.on - d, len = slide ? 0.07 : d;
      if (t >= from - 1e-9 && n.on <= t) {
        const float u = ease(float((t - from) / std::max(1e-3, len)));
        st.pos += (b.handAt[i + 1] - st.pos) * u, st.str += (float(m.string) - st.str) * u;
        moving = !slide && u < 1;
      }
    }
    const KBass* last = nullptr;
    for (const KBass& q : b.notes) {
      if (q.on > t) break;
      last = &q;
    }
    st.press = !moving && last == &n && n.on <= t && t < n.off + 0.02;
    const int finger = int(std::lround(float(n.fret) - b.handAt[i]));
    st.pressSlot = b.upright ? (finger <= 0 ? 0 : finger == 1 ? 1 : 3) : std::clamp(finger, 0, 3);
  }
  // (the plucking hand: the finger that plays goes to its string, pulls through it towards the next lower one (a pop:
  // up, out of the board) and comes back; the others hover over the string last played)
  if (!b.plucks.empty()) {
    st.rh = true;
    size_t i = 0;
    while (i + 1 < b.plucks.size() && b.notes[size_t(b.plucks[i + 1])].on - 0.09 <= t) ++i;
    auto hov = [&](size_t k) { return float(std::max(0, b.notes[size_t(b.plucks[k])].string)) + 0.62f; };
    st.hover = hov(i);
    if (i > 0) st.hover = hov(i - 1) + (hov(i) - hov(i - 1)) * ease(float((t - (b.notes[size_t(b.plucks[i])].on - 0.09)) / 0.09));
    const KBass& n = b.notes[size_t(b.plucks[i])];
    st.who = b.pluckFinger[i];
    const float s = float(std::max(0, n.string)), touch = s + 0.06f, through = n.kind == BassTouch::kPop ? s + 0.9f : s - 0.55f;
    const double a = t - n.on;
    if (a < 0) st.play = st.hover + (touch - st.hover) * ease(float((a + 0.09) / 0.09));
    else if (a < 0.035) st.play = touch + (through - touch) * ease(float(a / 0.035));
    else if (a < 0.08) st.play = through;
    else st.play = through + (st.hover - through) * ease(float((a - 0.08) / 0.18));
  }
  return st;
}

// A string's blur: from (x0, y0) at its stop to (x1, y1) at the bridge, swinging across by a (px) at its middle;
// brighter at the turning points, where it lingers. (nx, ny): the unit across.
void stringBlur(Canvas& cv, float x0, float y0, float x1, float y1, float a, float w, Rgb col) {
  if (a < 0.12f) return;
  const float len = std::hypot(x1 - x0, y1 - y0);
  const float nx = -(y1 - y0) / len, ny = (x1 - x0) / len;
  for (float d = 1; d < len; d += 1) {
    const float u = d / len, h = a * std::sin(float(M_PI) * u);
    const float cx = x0 + (x1 - x0) * u, cy = y0 + (y1 - y0) * u;
    const float fill = std::clamp(w / (2 * h + w), 0.10f, 1.0f);
    cv.strokeSegment(cx - nx * h, cy - ny * h, cx + nx * h, cy + ny * h, 0.5f * w, 0.5f * w, 1e9f);
    cv.strokeApply(col, 0.85f * fill);
    if (h > 0.8f) {
      cv.disc(cx - nx * h, cy - ny * h, 0.5f * w, col, col, 0.35f, 0.8f);
      cv.disc(cx + nx * h, cy + ny * h, 0.5f * w, col, col, 0.35f, 0.8f);
    }
  }
}

// The bass lying along a strip (an electric's way): the nut at the left, the lowest string at the bottom; the stopping
// hand's fingers over the neck from the G string's side, the plucking hand's by the end of the board.
void drawBassStrip(const BassView& b, const BassState& st, Canvas& cv) {
  auto yOf = [&](float c) { return b.y1 - 0.5f * (b.y1 - b.y0 - b.sp * (b.strings - 1)) - c * b.sp; };
  for (int s = 0; s < b.strings; ++s) {
    const float xs = b.stopX(st.stop[s]), xb = b.bridgeX, y = b.sy[s], w = 3.2f - 0.5f * s, a = st.amp[s];
    if (a < 0.12f) continue;
    const Rgb col = b.upright ? c8(214, 192, 150) : c8(222, 222, 214);
    for (int x = int(xs) + 1; x < int(xb); ++x) {
      const float u = (x + 0.5f - xs) / (xb - xs), h = a * std::sin(float(M_PI) * u);
      const float fill = std::clamp(w / (2 * h + w), 0.10f, 1.0f);
      cv.rect(float(x), y - h - 0.5f * w, float(x + 1), y + h + 0.5f * w, col, 0.85f * fill);
      if (h > 0.8f) cv.rect(float(x), y - h - 0.5f * w, float(x + 1), y - h + 0.5f * w, col, 0.35f), cv.rect(float(x), y + h - 0.5f * w, float(x + 1), y + h + 0.5f * w, col, 0.35f);
    }
  }
  if (st.hand) {
    const float r = std::clamp(0.30f * b.sp, 5.0f, 8.0f), yStr = yOf(st.str);
    float tx[4], ty[4];
    bool on[4];
    for (int k = 0; k < 4; ++k) {
      tx[k] = b.stopX(std::max(0.4f, st.pos + b.slots[k]));
      on[k] = st.press && k == st.pressSlot;
      ty[k] = on[k] ? yStr : std::max(b.y0 + 4, yStr - 0.45f * b.sp - 2.0f * float(k % 2));
    }
    const float by = b.y0 - 12;
    cv.bar(tx[0] - 3.2f * r, by - 1.1f * r, tx[3] + 1.2f * r, by + 1.3f * r, 1.1f * r, kSkinShade, 0.95f, 1e9f);
    cv.bar(tx[0] - 3.0f * r, by - 1.0f * r, tx[3] + 1.0f * r, by + 0.9f * r, 1.0f * r, kSkin, 0.95f, 1e9f);
    for (int k = 3; k >= 0; --k) drawFinger(cv, tx[k] - 8 - 1.5f * float(k), by, tx[k], ty[k], r, 0.97f, on[k], 1e9f);
  }
  if (st.rh) {
    const float r = std::clamp(0.32f * b.sp, 5.5f, 8.5f), py = yOf(st.play), hv = yOf(st.hover);
    const float xi = b.pluckX, xm = b.pluckX + 2.3f * r, xt = b.pluckX - 3.2f * r;
    const bool idx = st.who == 0 || st.who == 3, mid = st.who == 1 || st.who == 3, th = st.who == 2;
    const float by = b.y0 - 14;
    cv.bar(xt - 2.0f * r, by - 1.1f * r, xm + 3.4f * r, by + 1.3f * r, 1.1f * r, kSkinShade, 0.95f, 1e9f);
    cv.bar(xt - 1.8f * r, by - 1.0f * r, xm + 3.2f * r, by + 0.9f * r, 1.0f * r, kSkin, 0.95f, 1e9f);
    drawFinger(cv, xm + 8, by, xm, mid ? py : hv + 0.15f * b.sp, r, 0.95f, false, 1e9f);
    drawFinger(cv, xi + 6, by, xi, idx ? py : hv, r, 0.95f, false, 1e9f);
    drawFinger(cv, xt - 18, by + 4, xt, th ? py : hv - 0.35f * b.sp, 1.15f * r, 0.95f, false, 1e9f);
  }
}

// The upright standing, seen from the hall: the scroll at the top, the strings running down to the bridge, the E
// string at the left, the G at the right. The stopping hand (the player's left, the hall's right) round the neck from
// the G string's side, its fingers over the board; the plucking hand (the player's right) from the E string's side
// by the end of the board, each pluck pulling across toward the E.
void drawUpright(const BassView& b, const BassState& st, Canvas& cv) {
  for (int s = 0; s < b.strings; ++s) {
    const float y0 = b.alongY(st.stop[s]), y1 = b.bridgeY;
    stringBlur(cv, b.acrossX(float(s), y0), y0, b.acrossX(float(s), y1), y1, st.amp[s], 3.4f - 0.5f * s, c8(222, 200, 156));
  }
  if (st.hand) {
    const float r = 6.5f;
    float tx[4], ty[4];
    bool on[4];
    for (int k = 0; k < 4; ++k) {
      ty[k] = b.alongY(std::max(0.4f, st.pos + b.slots[k]));
      on[k] = st.press && k == st.pressSlot;
      tx[k] = on[k] ? b.acrossX(st.str, ty[k]) : std::min(b.boardRight(ty[k]) - 3, b.acrossX(st.str + 0.45f, ty[k]) + 2.0f * float(k % 2));
    }
    // (the back of the hand at the neck's G side, the fingers curling over onto the board)
    const float bx = b.boardRight(ty[1]) + 16;
    cv.bar(bx - 1.0f * r, ty[0] - 3.0f * r, bx + 1.3f * r, ty[3] + 1.2f * r, 1.1f * r, kSkinShade, 0.95f, 1e9f);
    cv.bar(bx - 0.9f * r, ty[0] - 2.8f * r, bx + 0.9f * r, ty[3] + 1.0f * r, 1.0f * r, kSkin, 0.95f, 1e9f);
    for (int k = 3; k >= 0; --k) drawFinger(cv, bx, ty[k] - 7 - 1.5f * float(k), tx[k], ty[k], r, 0.97f, on[k], 1e9f);
  }
  if (st.rh) {
    const float y = b.pluckY, r = 7.0f;
    const float px = b.acrossX(st.play, y), hv = b.acrossX(st.hover, y);
    const bool idx = st.who == 0 || st.who == 3, mid = st.who == 1 || st.who == 3, th = st.who == 2;
    // (the hand from the E side; the index by the board's end, the middle below it, the thumb resting on the board's
    // edge above, plucking only when it plays)
    const float yi = y, ym = y + 2.3f * r, yt = y - 3.4f * r;
    const float bx = b.acrossX(-1.6f, y) + 6;
    cv.bar(bx - 1.3f * r, yt - 1.6f * r, bx + 1.1f * r, ym + 3.0f * r, 1.1f * r, kSkinShade, 0.95f, 1e9f);
    cv.bar(bx - 1.1f * r, yt - 1.4f * r, bx + 0.9f * r, ym + 2.8f * r, 1.0f * r, kSkin, 0.95f, 1e9f);
    drawFinger(cv, bx, ym + 6, mid ? px : hv - 0.15f * b.spAt(y), ym, r, 0.95f, false, 1e9f);
    drawFinger(cv, bx, yi + 4, idx ? px : hv, yi, r, 0.95f, false, 1e9f);
    drawFinger(cv, bx, yt - 6, th ? px : b.acrossX(-0.9f, yt), yt, 1.15f * r, 0.95f, false, 1e9f);
  }
}

void drawBass(const BassView& b, Canvas& cv, double t) {
  const BassState st = bassState(b, t);
  if (b.standing) drawUpright(b, st, cv);
  else drawBassStrip(b, st, cv);
}

// An annulus (a ripple), its colour at alpha a.
void ringOn(Canvas& cv, float cx, float cy, float rad, float w, Rgb c, float a) {
  if (a <= 0.003f) return;
  const int x0 = std::max(0, int(cx - rad - w - 2)), x1 = int(cx + rad + w + 2), y0 = std::max(0, int(cy - rad - w - 2)), y1 = int(cy + rad + w + 2);
  for (int y = y0; y <= y1; ++y)
    for (int x = x0; x <= x1; ++x) {
      const float d = std::fabs(std::hypot(x + 0.5f - cx, y + 0.5f - cy) - rad);
      const float cov = std::clamp(0.5f * w + 0.5f - d, 0.0f, 1.0f);
      if (cov > 0) cv.rect(float(x), float(y), float(x + 1), float(y + 1), c, a * cov);
    }
}

// A cymbal tilting: lit on the side towards the light along angle phi, shaded on the other (amount 0..1).
void tiltOn(Canvas& cv, float cx, float cy, float r, float phi, float amount) {
  if (amount < 0.004f) return;
  const float c = std::cos(phi), sn = std::sin(phi);
  for (int y = int(cy - r - 1); y <= int(cy + r + 1); ++y)
    for (int x = int(cx - r - 1); x <= int(cx + r + 1); ++x) {
      const float px = x + 0.5f - cx, py = y + 0.5f - cy, d = std::hypot(px, py);
      const float cov = std::clamp(r + 0.5f - d, 0.0f, 1.0f);
      if (cov <= 0) continue;
      const float k = (px * c + py * sn) / r;
      if (k > 0) cv.rect(float(x), float(y), float(x + 1), float(y + 1), c8(255, 236, 190), cov * amount * k);
      else cv.rect(float(x), float(y), float(x + 1), float(y + 1), c8(0, 0, 0), -cov * 0.8f * amount * k);
    }
}

void drawCymbal(Canvas& cv, float cx, float cy, float r, float u, bool china) {
  const Rgb hi = china ? c8(186, 140, 84) : c8(206, 162, 88), lo = china ? c8(128, 90, 52) : c8(150, 108, 52);
  cv.disc(cx + 3 * u, cy + 5 * u, r, c8(0, 0, 0), c8(0, 0, 0), 0.35f, 5 * u);  // (its shadow on what is under it)
  cv.disc(cx, cy, r, hi, lo, 1.0f);
  for (float q = 0.32f; q < 0.98f; q += 2.4f * u / r)  // (the lathe's grooves)
    ringOn(cv, cx, cy, q * r, 0.8f * u, (int(q * r / u) % 2) ? c8(255, 232, 170) : c8(60, 40, 16), 0.07f);
  ringOn(cv, cx, cy, r - 0.6f * u, 1.2f * u, c8(70, 48, 22), 0.5f);
  cv.disc(cx, cy, 0.27f * r, mix(hi, c8(255, 240, 200), 0.18f), lo, 1.0f);  // (the bell)
  ringOn(cv, cx, cy, 0.27f * r, 1.0f * u, c8(80, 56, 26), 0.45f);
  cv.disc(cx, cy, 0.07f * r + 1.5f * u, c8(40, 36, 34), c8(16, 14, 13), 1.0f);  // (the felt and the wing nut)
}

void drawDrum(Canvas& cv, const KitView::Piece& p, float u, Rgb shell) {
  cv.disc(p.cx + 3 * u, p.cy + 5 * u, p.r + 4 * u, c8(0, 0, 0), c8(0, 0, 0), 0.40f, 6 * u);
  cv.disc(p.cx, p.cy, p.r + 4 * u, mix(shell, c8(255, 255, 255), 0.12f), scale(shell, 0.7f), 1.0f);
  for (int k = 0; k < p.lugs; ++k) {  // (the lugs)
    const float a = float(2 * M_PI) * (k + 0.5f) / p.lugs;
    cv.disc(p.cx + (p.r + 3.5f * u) * std::cos(a), p.cy + (p.r + 3.5f * u) * std::sin(a), 2.2f * u, c8(236, 236, 232), c8(120, 120, 118), 1.0f);
  }
  cv.disc(p.cx, p.cy, p.r, c8(226, 228, 228), c8(140, 142, 144), 1.0f);  // (the hoop)
  cv.disc(p.cx, p.cy, p.r - 2.5f * u, c8(240, 235, 222), c8(214, 206, 190), 1.0f);  // (the coated head)
  ringOn(cv, p.cx, p.cy, p.r - 4.5f * u, 1.6f * u, c8(150, 140, 120), 0.18f);  // (the collar)
  if (p.type == KitView::kSnare)  // (the strainer)
    cv.bar(p.cx + p.r + 2 * u, p.cy - 6 * u, p.cx + p.r + 9 * u, p.cy + 6 * u, 1.5f * u, c8(200, 200, 196), 1.0f, 1e9f);
}

void drawKick(Canvas& cv, const KitView::Piece& p, float u, Rgb shell) {
  const float x0 = p.cx - p.w, x1 = p.cx + p.w, y0 = p.cy - p.h, y1 = p.cy + p.h;
  cv.bar(x0 + 4 * u, y0 + 6 * u, x1 + 4 * u, y1 + 6 * u, 10 * u, c8(0, 0, 0), 0.35f, 1e9f);
  cv.bar(x0, y0, x1, y1, 4 * u, shell, 1.0f, 1e9f);
  for (int k = 0; k < 3; ++k)  // (the lacquer's light along the shell's curve)
    cv.rect(p.cx - p.w * (0.55f - 0.3f * k), y0 + 6 * u, p.cx - p.w * (0.45f - 0.3f * k), y1 - 6 * u, c8(255, 255, 255), 0.05f);
  for (float yy : {y0, y1 - 7 * u}) {  // (the hoops, wood, and their claws)
    cv.bar(x0 - 1 * u, yy, x1 + 1 * u, yy + 7 * u, 2 * u, c8(150, 112, 70), 1.0f, 1e9f);
    for (int k = 0; k < 6; ++k) cv.disc(x0 + (k + 0.5f) * (x1 - x0) / 6, yy + 3.5f * u, 2.0f * u, c8(230, 230, 226), c8(120, 120, 118), 1.0f);
  }
}

void drawKit(const KitView& k, Canvas& cv, bool rest, double t, const Theme& th) {
  const float u = k.u;
  const Rgb shell = mix(c8(96, 30, 34), th.hand[0], 0.12f);
  for (size_t pi = 0; pi < k.pieces.size(); ++pi) {
    const KitView::Piece& p = k.pieces[pi];
    if (rest) {
      if (p.type == KitView::kKick) drawKick(cv, p, u, shell);
      else if (p.type == KitView::kCymbal) drawCymbal(cv, p.cx, p.cy, p.r, u, p.china);
      else if (p.type == KitView::kHat) drawCymbal(cv, p.cx, p.cy, p.r, u, false);  // (the bottom one)
      else drawDrum(cv, p, u, shell);
      continue;
    }
    if (p.type == KitView::kCymbal && !p.sway.empty()) {  // (swinging on its stand as it does in the room: src/drummoves.h; the hall is up here)
      const auto f = std::lower_bound(p.sway.begin(), p.sway.end(), t, [](const HeldFrame& q, double v) { return q.t < v; });
      const LapPose& q = f == p.sway.end() ? p.sway.back().pose : f->pose;
      tiltOn(cv, p.cx, p.cy, p.r, float(std::atan2(q.bow, -q.neck)), std::min(0.5f, 3.4f * float(std::hypot(q.bow, q.neck))));
    }
    // (the strokes alive now)
    auto from = std::lower_bound(p.hits.begin(), p.hits.end(), t - std::max(0.6, 3.0 * p.decay), [](const KitView::Hit& h, double v) { return h.t < v; });
    if (p.type == KitView::kHat) {  // (the top cymbal: open or closed by the pedal, struck)
      float open = 0;
      size_t q = 0;
      for (; q < k.hat.size() && k.hat[q].t <= t; ++q) {
        const double a = t - k.hat[q].t;
        const float to = k.hat[q].key == 46 ? 1.0f : 0.0f;
        open = open + (to - open) * ease(float(a / (to > open ? 0.03 : 0.035)));
      }
      // (the foot rising before it comes down on a chick: the top cymbal lifts a little)
      if (q < k.hat.size() && k.hat[q].key == 44 && open < 0.3f) {
        const double before = k.hat[q].t - t, prev = q > 0 ? k.hat[q].t - k.hat[q - 1].t : 1;
        const double lift = std::min(0.16, 0.45 * prev);
        if (before < lift) open = std::max(open, 0.45f * ease(float((lift - before) / (0.6 * lift))));
      }
      const float ox = -3.0f * u * open, oy = -5.0f * u * open;
      cv.disc(p.cx + 2 * u * open, p.cy + 3 * u * open, p.r, c8(0, 0, 0), c8(0, 0, 0), 0.45f * open, 3 * u);
      drawCymbal(cv, p.cx + ox, p.cy + oy, p.r, u, false);
      for (auto it = from; it != p.hits.end() && it->t <= t; ++it) {
        const float a = float(t - it->t);
        if (it->key == 44) continue;
        const float tau = open > 0.5f ? 0.5f : 0.10f;
        tiltOn(cv, p.cx + ox, p.cy + oy, p.r, std::atan2(it->hy, it->hx) + 0.8f * std::sin(17.0f * a) * std::exp(-a / 0.3f), 0.28f * it->v * std::exp(-a / tau));
        if (a < 0.15f) cv.disc(p.cx + ox + it->hx, p.cy + oy + it->hy, 2.2f * u, c8(40, 30, 20), c8(40, 30, 20), 0.6f * (1 - a / 0.15f));
      }
      continue;
    }
    if (int(pi) == k.snarePiece && k.brushes && !k.playing.empty()) {  // (the left hand's brush circling on the head)
      auto nx = std::lower_bound(k.playing.begin(), k.playing.end(), t);
      const bool before = nx != k.playing.begin() && t - *(nx - 1) < 1.5, after = nx != k.playing.end() && *nx - t < 0.4;
      if (before || after) {
        const float al = 0.50f * (before ? 1.0f : 0.0f) + (after && !before ? 0.50f * float(1 - (*nx - t) / 0.4) : 0.0f);
        const float th0 = float(2 * M_PI * std::fmod(t / k.swirlBar, 1.0)) - float(M_PI / 2);
        for (int tr = 0; tr < 12; ++tr) {  // (its trail: the wires' last quarter turn, fading)
          const float th = th0 - 0.06f * tr, rr = 0.52f * p.r;
          const float wx = p.cx + rr * std::cos(th), wy = p.cy + rr * std::sin(th);
          for (int w = -3; w <= 3; ++w) {
            const float ang = th + float(M_PI / 2) + 0.09f * w;
            cv.strokeSegment(wx - 0.02f * p.r * std::cos(ang), wy - 0.02f * p.r * std::sin(ang), wx + 0.26f * p.r * std::cos(ang), wy + 0.26f * p.r * std::sin(ang), 0.40f * u, 0.40f * u, 1e9f);
          }
          cv.strokeApply(c8(96, 90, 80), al * (1 - tr / 12.0f) * 0.6f);
        }
      }
    }
    for (auto it = from; it != p.hits.end() && it->t <= t; ++it) {
      const float a = float(t - it->t), v = it->v;
      const float hx = p.cx + it->hx, hy = p.cy + it->hy;
      if (p.type == KitView::kKick) {  // (the beater into the head, the shell's breath)
        const float b = a < 0.02f ? a / 0.02f : std::exp(-(a - 0.02f) / 0.06f);
        cv.halo(p.cx, p.cy + p.h, p.w, 0.8f * p.h, c8(255, 214, 160), 0.16f * v * std::exp(-a / 0.18f));
        cv.bar(p.cx - 6 * u, p.cy + p.h - 6 * u - 10 * u * b, p.cx + 6 * u, p.cy + p.h + 3 * u - 10 * u * b, 3 * u, c8(232, 226, 212), 1.0f, 1e9f);
        continue;
      }
      if (p.type == KitView::kCymbal) {  // (it tilts and swings back, rings, the stick's mark where it struck)
        const float phi = std::atan2(it->hy, it->hx) + 0.9f * std::sin(2 * float(M_PI) * 2.6f * a) * std::exp(-a / 0.9f);
        if (p.sway.empty()) tiltOn(cv, p.cx, p.cy, p.r, phi, std::min(0.35f, 0.32f * v * std::exp(-a / (0.5f * p.decay))));
        cv.halo(p.cx + 0.45f * p.r * std::cos(phi), p.cy + 0.45f * p.r * std::sin(phi), 0.3f * p.r, 0.3f * p.r, c8(255, 236, 190), 0.30f * v * std::exp(-a / p.decay));
        if (a < 0.16f) cv.disc(hx, hy, 2.4f * u, c8(40, 30, 20), c8(40, 30, 20), 0.65f * (1 - a / 0.16f));
        continue;
      }
      // (a drum's head: pressed where struck, a ripple running out from there; a brush's wires a fan of fine marks)
      if (it->brush) {
        if (a > 0.5f) continue;
        const float base = std::atan2(k.dy - p.cy, k.dx - p.cx), al = 0.45f * v * (1 - a / 0.5f);
        for (int w = -4; w <= 4; ++w) {
          const float ang = base + 0.07f * w;
          cv.strokeSegment(hx + 0.10f * p.r * std::cos(ang), hy + 0.10f * p.r * std::sin(ang), hx + 0.5f * p.r * std::cos(ang), hy + 0.5f * p.r * std::sin(ang), 0.45f * u, 0.45f * u, 1e9f);
        }
        cv.strokeApply(c8(90, 84, 74), al);
        continue;
      }
      if (it->key == 37) {  // (a side stick: the stick across the head from the rim)
        if (a > 0.3f) continue;
        const float base = std::atan2(k.dy - p.cy, k.dx - p.cx) + 0.5f;
        cv.strokeSegment(p.cx + p.r * std::cos(base), p.cy + p.r * std::sin(base), p.cx + 0.1f * p.r * std::cos(base + 0.3f), p.cy + 0.1f * p.r * std::sin(base + 0.3f), 2.4f * u, 2.0f * u, 1e9f);
        cv.strokeApply(c8(196, 160, 110), 0.85f * (1 - a / 0.3f));
        continue;
      }
      if (a < 0.08f) cv.disc(hx, hy, 9 * u, c8(90, 80, 66), c8(90, 80, 66), 0.30f * v * (1 - a / 0.08f), 6 * u);
      if (a < 0.24f) ringOn(cv, hx, hy, 5 * u + 0.8f * p.r * std::pow(a / 0.24f, 0.7f), 1.4f * u, c8(110, 100, 84), 0.45f * v * (1 - a / 0.24f));
      if (a < 0.14f) cv.disc(hx, hy, 2.2f * u, c8(50, 40, 30), c8(50, 40, 30), 0.7f * (1 - a / 0.14f));
    }
  }
}

// The upright at rest, standing: the scroll and the pegbox, the board, the body's varnished top with its bouts, its
// purfling and its f-holes, the bridge and the tailpiece, the strings.
void drawUprightBody(const BassView& b, Canvas& cv) {
  const Rgb varnish = c8(156, 84, 38), deep = c8(70, 32, 16);
  // (the shadow it throws, the body)
  for (int y = int(b.bodyTop); y <= int(b.bodyBottom); ++y) {
    const float hw = b.bodyHalf(y + 0.5f);
    if (hw <= 0) continue;
    cv.rect(b.cx - hw + 5, float(y) + 6, b.cx + hw + 5, float(y + 1) + 6, c8(0, 0, 0), 0.30f);
  }
  for (int y = int(b.bodyTop); y <= int(b.bodyBottom); ++y) {
    const float hw = b.bodyHalf(y + 0.5f);
    if (hw <= 0.5f) continue;
    for (int x = int(b.cx - hw) - 1; x <= int(b.cx + hw) + 1; ++x) {
      const float dx = x + 0.5f - b.cx, in = hw - std::fabs(dx);
      const float cov = std::clamp(in + 0.5f, 0.0f, 1.0f);
      if (cov <= 0) continue;
      // (the arch: lighter along the middle, the grain of the spruce faint, darker to the edges, the purfling inside them)
      const float arch = 1 - std::pow(std::fabs(dx) / hw, 2.0f);
      Rgb c = mix(deep, varnish, 0.35f + 0.65f * arch);
      c = scale(c, 1 + 0.035f * std::sin(0.9f * dx + 0.4f * std::sin(0.03f * y)));
      if (in > 3.0f && in < 4.6f) c = mix(c, c8(30, 16, 10), 0.75f);
      if (in < 1.6f) c = mix(c, c8(40, 20, 10), 0.6f);
      cv.rect(float(x), float(y), float(x + 1), float(y + 1), c, cov);
    }
  }
  cv.halo(b.cx - 0.25f * b.bodyW, b.bodyTop + 0.3f * (b.bodyBottom - b.bodyTop), 0.35f * b.bodyW, 0.22f * (b.bodyBottom - b.bodyTop), c8(255, 214, 150), 0.12f);
  // (the f-holes, by the bridge, either side; their eyes at the ends, the notches level with the bridge)
  for (int side : {-1, 1}) {
    const float fx = b.cx + side * (0.5f * float(b.strings - 1) * b.spB + 18), top = b.bridgeY - 0.20f * b.scaleLen, bot = b.bridgeY + 0.10f * b.scaleLen;
    float lx = 0, ly = 0;
    for (int i = 0; i <= 40; ++i) {
      const float u = i / 40.0f, y = top + (bot - top) * u;
      const float x = fx + side * (7.0f * std::cos(float(M_PI) * u) - 1.5f);
      if (i > 0) cv.strokeSegment(lx, ly, x, y, 1.4f + 1.3f * std::sin(float(M_PI) * u), 1.4f + 1.3f * std::sin(float(M_PI) * u), 1e9f);
      lx = x, ly = y;
    }
    cv.strokeApply(c8(16, 9, 6), 1.0f);
    cv.disc(fx + side * 5.5f, top + 2, 4.2f, c8(16, 9, 6), c8(16, 9, 6), 1.0f);
    cv.disc(fx - side * 8.5f, bot - 2, 4.8f, c8(16, 9, 6), c8(16, 9, 6), 1.0f);
    const float ny = b.bridgeY + 0.01f * b.scaleLen, nx = fx + side * (7.0f * std::cos(float(M_PI) * (ny - top) / (bot - top)) - 1.5f);
    cv.rect(nx - 4, ny - 0.6f, nx + 4, ny + 0.6f, c8(16, 9, 6), 0.9f);
  }
  // (the pegbox and the scroll above the nut, the tuning machines' brass)
  const float pw = b.boardHalf(b.nutY) + 2, ptop = b.nutY - 0.135f * b.scaleLen;
  cv.bar(b.cx - pw + 4, ptop + 6, b.cx + pw + 4, b.nutY + 6, 4, c8(0, 0, 0), 0.3f, 1e9f);
  cv.bar(b.cx - pw, ptop, b.cx + pw, b.nutY + 4, 4, mix(deep, varnish, 0.6f), 1.0f, 1e9f);
  cv.bar(b.cx - pw + 4, ptop + 6, b.cx + pw - 4, b.nutY - 4, 3, c8(26, 14, 8), 1.0f, 1e9f);
  for (int q = 0; q < b.strings; ++q) {
    const float py = ptop + 14 + q * (b.nutY - ptop - 24) / std::max(1, b.strings - 1), side = (q % 2) ? 1.0f : -1.0f;
    cv.disc(b.cx + side * (pw + 6), py, 5.0f, c8(226, 196, 120), c8(150, 116, 56), 1.0f);
    cv.rect(b.cx + side * pw - (side > 0 ? 0 : 6), py - 1.2f, b.cx + side * pw + (side > 0 ? 6 : 0), py + 1.2f, c8(190, 160, 90), 1.0f);
    cv.disc(b.cx, py, 3.0f, c8(70, 50, 30), c8(30, 20, 12), 1.0f);
  }
  const float sr = 0.6f * pw + 4;
  cv.disc(b.cx + 3, ptop - sr + 6, sr, c8(0, 0, 0), c8(0, 0, 0), 0.3f, 3);
  cv.disc(b.cx, ptop - sr + 3, sr, mix(deep, varnish, 0.75f), deep, 1.0f);
  ringOn(cv, b.cx, ptop - sr + 3, 0.62f * sr, 1.6f, c8(40, 20, 10), 0.8f);
  ringOn(cv, b.cx + 1, ptop - sr + 3.5f, 0.30f * sr, 1.4f, c8(40, 20, 10), 0.8f);
  // (the board, ebony, widening to its end; the nut)
  for (int y = int(b.nutY); y < int(b.boardEndY); ++y) {
    const float hw = b.boardHalf(y + 0.5f);
    cv.rect(b.cx - hw + 4, float(y) + 5, b.cx + hw + 4, float(y + 1) + 5, c8(0, 0, 0), 0.25f);
    cv.rect(b.cx - hw, float(y), b.cx + hw, float(y + 1), c8(28, 25, 23), 1.0f);
    cv.rect(b.cx - hw, float(y), b.cx - hw + 1.2f, float(y + 1), c8(255, 255, 255), 0.12f);
  }
  {
    const float hw = b.boardHalf(b.boardEndY);
    cv.bar(b.cx - hw, b.boardEndY - 3, b.cx + hw, b.boardEndY + 2, 2, c8(22, 20, 18), 1.0f, 1e9f);
  }
  cv.bar(b.cx - b.boardHalf(b.nutY), b.nutY - 4, b.cx + b.boardHalf(b.nutY), b.nutY + 1, 1.5f, c8(232, 224, 204), 1.0f, 1e9f);
  // (the tailpiece, ebony, from below the bridge; the bridge, maple, standing on the top, its feet)
  const float tailTop = b.bridgeY + 0.10f * b.scaleLen, tailBot = std::min(b.bodyBottom - 10, b.bridgeY + 0.36f * b.scaleLen);
  for (int y = int(tailTop); y < int(tailBot); ++y) {
    const float u = (y - tailTop) / (tailBot - tailTop), hw = (0.5f * float(b.strings - 1) * 0.72f * b.spB + 7) * (1 - 0.55f * u);
    cv.rect(b.cx - hw + 3, float(y) + 4, b.cx + hw + 3, float(y + 1) + 4, c8(0, 0, 0), 0.3f);
    cv.rect(b.cx - hw, float(y), b.cx + hw, float(y + 1), c8(24, 20, 18), 1.0f);
  }
  const float bw = 0.5f * float(b.strings - 1) * b.spB + 13;
  cv.bar(b.cx - bw + 3, b.bridgeY - 3, b.cx + bw + 3, b.bridgeY + 9, 3, c8(0, 0, 0), 0.35f, 1e9f);
  for (int side : {-1, 1}) cv.bar(b.cx + side * 0.62f * bw - 6, b.bridgeY + 1, b.cx + side * 0.62f * bw + 6, b.bridgeY + 9, 2, c8(196, 166, 118), 1.0f, 1e9f);
  cv.bar(b.cx - bw, b.bridgeY - 4, b.cx + bw, b.bridgeY + 3, 2.5f, c8(228, 204, 158), 1.0f, 1e9f);
  // (the strings: from the pegbox over the nut, the board and the bridge to the tailpiece; gut-brown, wound, the low
  // ones thicker, a dark side and a light one)
  for (int q = 0; q < b.strings; ++q) {
    const float w = 3.4f - 0.5f * q;
    const float xa = b.acrossX(float(q), b.nutY), xb = b.acrossX(float(q), b.bridgeY), xt = b.cx + (float(q) - 0.5f * float(b.strings - 1)) * 0.72f * b.spB;
    const float ya = b.nutY - 0.10f * b.scaleLen;
    for (int pass = 0; pass < 2; ++pass) {
      const float o = pass ? 0.0f : 1.3f;
      cv.strokeSegment(xa + o, ya, xa + o, b.nutY, 0.5f * w, 0.5f * w, 1e9f);
      cv.strokeSegment(xa + o, b.nutY, xb + o, b.bridgeY, 0.5f * w, 0.5f * w, 1e9f);
      cv.strokeSegment(xb + o, b.bridgeY, xt + o, tailTop, 0.5f * w, 0.5f * w, 1e9f);
      cv.strokeApply(pass ? c8(184, 156, 112) : c8(0, 0, 0), pass ? 1.0f : 0.4f);
    }
    cv.strokeSegment(xa - 0.3f * w, b.nutY, xb - 0.3f * w, b.bridgeY, 0.35f, 0.35f, 1e9f);
    cv.strokeApply(c8(255, 246, 220), 0.30f);
  }
}

// The fingerboard at rest: the board, its frets or its plain ebony, the body past it, the bridge, the strings.
void drawBassBoard(const BassView& b, Canvas& cv) {
  const float top = b.y0 + 0.30f * b.sp, bot = b.y1 - 0.30f * b.sp;
  const Rgb board = b.upright ? c8(30, 26, 24) : b.fretless ? c8(34, 28, 26) : c8(62, 40, 30);
  // (the body under the strings past the board: an upright's varnished spruce, an electric's lacquer with its pickups)
  const Rgb body = b.upright ? c8(132, 70, 34) : c8(52, 56, 64);
  cv.bar(b.boardEnd - 20, b.y0 - 2, b.bridgeX + 40, b.y1 + 2, 6, body, 1.0f, 1e9f);
  cv.rect(b.boardEnd - 20, b.y0 - 2, b.bridgeX + 40, 0.5f * (b.y0 + b.y1), c8(255, 230, 190), b.upright ? 0.10f : 0.05f, 0.0f);
  if (!b.upright)
    for (float f : {28.5f, 32.0f}) {
      const float px = b.x(f);
      cv.bar(px - 9, top - 6, px + 9, bot + 6, 3, c8(18, 18, 20), 1.0f, 1e9f);
      for (int s = 0; s < b.strings; ++s) cv.disc(px, b.sy[s], 2.0f, c8(190, 190, 186), c8(110, 110, 108), 1.0f);
    }
  // (the board, a little wider towards the body, its edge catching the light)
  for (int x = int(b.nutX); x < int(b.boardEnd); ++x) {
    const float u = (x - b.nutX) / (b.boardEnd - b.nutX), grow = 4 * u;
    cv.rect(float(x), top - grow, float(x + 1), bot + grow, board, 1.0f);
    cv.rect(float(x), top - grow, float(x + 1), top - grow + 1, c8(255, 255, 255), 0.10f);
    cv.rect(float(x), bot + grow - 1, float(x + 1), bot + grow, c8(0, 0, 0), 0.4f);
  }
  cv.rect(b.boardEnd - 1, top - 4, b.boardEnd + 1, bot + 4, c8(0, 0, 0), 0.5f);
  if (b.fretted || b.fretless) {
    const int frets = b.boardFrets;
    for (int f = 1; f <= frets; ++f) {  // (the frets, nickel; a fretless's lines inlaid)
      const float fx = b.x(float(f)), g = 4.0f * (fx - b.nutX) / (b.boardEnd - b.nutX);
      if (b.fretted) {
        cv.rect(fx - 1.2f, top - g, fx + 1.2f, bot + g, c8(214, 212, 204), 1.0f);
        cv.rect(fx + 1.2f, top - g, fx + 2.4f, bot + g, c8(0, 0, 0), 0.35f);
      } else {
        cv.rect(fx - 0.5f, top - g, fx + 0.5f, bot + g, c8(200, 190, 170), 0.35f);
      }
    }
    for (int f : {3, 5, 7, 9, 12, 15, 17, 19, 21})  // (the inlays)
      if (f <= frets) {
        const float cx = 0.5f * (b.x(float(f - 1)) + b.x(float(f))), cy = 0.5f * (top + bot);
        if (f == 12) for (float dy : {-0.9f, 0.9f}) cv.disc(cx, cy + dy * b.sp, 3.2f, c8(236, 230, 216), c8(196, 188, 170), 1.0f);
        else cv.disc(cx, cy, 3.2f, c8(236, 230, 216), c8(196, 188, 170), 1.0f);
      }
  } else {  // (an upright's board has no marks: a player's faint pencil ticks at the octave and the fifth)
    for (int f : {7, 12, 19, 24}) cv.rect(b.x(float(f)) - 0.5f, bot + 3, b.x(float(f)) + 0.5f, bot + 7, c8(220, 210, 190), 0.35f);
  }
  // (the nut, bone; the bridge, maple, its shadow; the tailpiece)
  cv.bar(b.nutX - 5, top - 2, b.nutX + 1, bot + 2, 1.5f, c8(232, 224, 204), 1.0f, 1e9f);
  cv.bar(b.bridgeX - 2, b.y0 + 2, b.bridgeX + 8, b.y1 - 2, 2.5f, c8(0, 0, 0), 0.35f, 1e9f);
  cv.bar(b.bridgeX - 4, b.y0 + 4, b.bridgeX + 4, b.y1 - 4, 2.0f, b.upright ? c8(222, 196, 150) : c8(200, 200, 196), 1.0f, 1e9f);
  if (b.upright) cv.bar(b.bridgeX + 26, top + 4, b.bridgeX + 60, bot - 4, 6, c8(22, 18, 16), 1.0f, 1e9f);
  // (the strings: wound, the low ones thicker; a dark underside, a light line along the top)
  for (int s = 0; s < b.strings; ++s) {
    const float w = 3.2f - 0.5f * s, y = b.sy[s];
    const Rgb col = b.upright ? c8(176, 150, 108) : c8(190, 190, 184);
    const float xEnd = b.upright ? b.bridgeX + 30 : b.bridgeX + 4;
    cv.rect(b.nutX - 30, y - 0.5f * w + 1.2f, xEnd, y + 0.5f * w + 1.2f, c8(0, 0, 0), 0.35f);
    cv.rect(b.nutX - 30, y - 0.5f * w, xEnd, y + 0.5f * w, col, 1.0f);
    cv.rect(b.nutX - 30, y - 0.5f * w, xEnd, y - 0.5f * w + 0.8f, c8(255, 250, 236), 0.35f);
  }
}

// The tonewheel organ's drawbars, its swell pedal and its speed switch at t.
void drawTone(const Scene& s, double t, Canvas& cv) {
  if (s.tone.empty()) return;
  const auto at = std::lower_bound(s.tone.begin(), s.tone.end(), t, [](const auto& a, double v) { return a.first < v; });
  const auto &b = at == s.tone.end() ? s.tone.back() : *at, &a = at == s.tone.begin() || at == s.tone.end() ? b : *(at - 1);
  const float u = b.first > a.first ? float(std::clamp((t - a.first) / (b.first - a.first), 0.0, 1.0)) : 1.0f;
  auto value = [&](size_t k) { return lerp(a.second[k], b.second[k], u); };
  static const Rgb kBar[3] = {c8(142, 80, 52), c8(238, 232, 218), c8(66, 64, 68)};  // (the 16' and the 5 1/3' brown, the octaves white, the others black)
  static const int kOf[9] = {0, 0, 1, 1, 2, 1, 2, 2, 1};
  const float unit = (s.L.right - s.L.left) / 22.8f, w = 0.62f * unit, h = 0.30f * (s.railBottom - s.railTop);
  for (int i = 0; i < 20; ++i) {
    const int nth = i < 9 ? i : i < 11 ? i - 9 : i - 11;
    const float out = std::clamp(value(i < 9 ? 3 + size_t(nth) : i < 11 ? 21 + size_t(nth) : 12 + size_t(nth)) / 8, 0.0f, 1.0f);
    const float x = s.barX(i), y = s.railTop + 6 + (s.railBottom - s.railTop - h - 10) * out;
    cv.rect(x - 0.17f * w + 3, s.railTop, x + 0.17f * w + 3, y + 3, c8(0, 0, 0), 0.30f);
    cv.rect(x - 0.17f * w, s.railTop, x + 0.17f * w, y + 2, c8(168, 158, 142), 1.0f);
    cv.bar(x - 0.5f * w + 3, y + 4, x + 0.5f * w + 3, y + h + 4, 5, c8(0, 0, 0), 0.32f, 1e9f);
    cv.bar(x - 0.5f * w, y, x + 0.5f * w, y + h, 5, kBar[kOf[i >= 9 && i < 11 ? 2 * nth : nth]], 1.0f, 1e9f);
    cv.rect(x - 0.5f * w + 3, y + 0.62f * h, x + 0.5f * w - 3, y + 0.62f * h + 2, c8(0, 0, 0), 0.16f);  // (the finger's groove)
  }
  // (the swell pedal: its toe goes down, away from the player, as it opens)
  const float ph = float(s.pedBottom - s.pedTop), open = std::clamp(value(2), 0.0f, 1.0f), y0 = float(s.pedTop);
  cv.bar(s.swellX0, y0, s.swellX0 + 0.86f * ph, float(s.pedBottom), 5, c8(34, 29, 27), 1.0f, 1e9f);
  const float toe = y0 + 6 + 0.36f * ph * (1 - open);
  cv.bar(s.swellX0 + 7, toe, s.swellX0 + 0.86f * ph - 7, float(s.pedBottom) - 6, 5, mix(c8(92, 84, 78), c8(206, 190, 164), open), 1.0f, 1e9f);
  for (int i = 1; i < 6; ++i) {
    const float y = lerp(toe, float(s.pedBottom) - 6, float(i) / 6);
    cv.rect(s.swellX0 + 14, y - 1, s.swellX0 + 0.86f * ph - 14, y + 1, c8(0, 0, 0), 0.22f);
  }
  // (the switch: a lever on its half-moon, left slow, up stopped, right fast)
  if (value(0) < 0.5f) return;
  const float state = b.second[1], lean = state > 1.5f ? 0 : state > 0.5f ? 1.0f : -1.0f, r = 0.24f * ph, cx = s.swellX1, cy = y0 + 0.62f * ph;
  const Rgb lit = lean > 0 ? c8(250, 194, 112) : c8(236, 230, 216);
  cv.disc(cx, cy, 1.25f * r, c8(62, 52, 46), c8(34, 29, 27), 1.0f);
  if (lean > 0) cv.halo(cx + 1.2f * r, cy - 0.7f * r, 0.7f * r, 0.7f * r, lit, 0.35f);
  cv.strokeSegment(cx, cy, cx + 1.25f * r * lean, cy - (lean == 0 ? 1.45f : 0.75f) * r, 0.30f * r, 0.20f * r, 1e9f);
  cv.strokeApply(lit, 1.0f);
  cv.disc(cx, cy, 0.42f * r, c8(214, 204, 184), c8(140, 130, 116), 1.0f);
}

// A frame at time t.
void drawFrame(const Scene& s, double t, Canvas& cv) {
  const Layout& L = s.L;
  cv.copyFrom(s.background);
  for (const auto& w : s.winds) w->draw(cv, t);
  for (const auto& w : s.strings) w->draw(cv, t);
  for (const auto& w : s.plucked) w->draw(cv, t);
  for (const auto& w : s.struck) w->draw(cv, t);
  for (const auto& w : s.held) w->draw(cv, t);
  if (s.windsAlone) return;
  const float line = float(L.line);
  // (the notes seen: begun before t + fall, not over before t)
  const auto first = std::lower_bound(s.notes.begin(), s.notes.end(), t - s.maxSpan, [](const KNote& n, double v) { return n.on < v; });
  float depth[4][128] = {};
  Rgb tint[4][128];
  const float clipTop = s.console || s.tonewheel ? float(s.bandBottom) : -1e9f;
  struct Strike { float x, w; Rgb c; float a; };
  std::vector<Strike> strikes;
  // The traces of the strings ringing on under the pedal first, then the bars over them.
  for (int pass = 0; pass < 2; ++pass)
    for (auto it = first; it != s.notes.end() && it->on < t + s.fall; ++it) {
      const KNote& n = *it;
      if (n.key < L.lo || n.key > L.hi) continue;
      const int row = s.console || s.tonewheel ? consoleRow(n) : s.twoManuals ? (n.manual == 1 ? 0 : 1) : 0;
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
  if (s.noKeys) {
  } else if (!s.console && s.twoManuals) {  // (the upper manual first, behind; the lower under its overhang)
    const int mid = (top + bottom) / 2;
    const int bh = int(0.63f * float(mid - top));
    drawKeyboard(cv, s, top, mid, bh, depth[0], tint[0]);
    drawKeyboard(cv, s, mid, bottom, bh, depth[1], tint[1]);
  } else if (s.tonewheel) {
    for (int m = 0; m < 2; ++m) drawKeyboard(cv, s, s.manTop[m], s.manBottom[m], s.manBlackH, depth[m], tint[m]);
    drawPedalboard(cv, s, depth[3], tint[3]);
    drawTone(s, t, cv);
  } else if (!s.console) {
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
  if (!s.noKeys) cv.rect(L.left - 3, line, L.right + 3, float(top), s.th->felt, 1.0f);
  if (!s.noKeys) cv.rect(L.left - 3, line, L.right + 3, line + 1, mix(s.th->felt, c8(255, 255, 255), 0.18f), 1.0f);
  for (const Strike& st : strikes) cv.glow(st.x, line, std::max(14.0f, 1.3f * st.w), 22.0f, st.c, std::min(0.5f, st.a));
  // The sustain pedal's depth: a line under the keys.
  if (s.hasPedal && !s.tonewheel) {
    float d = 0;
    for (const auto& [ch, p] : s.pedal) d = std::max(d, pedalAt(p, t));
    const float y = float(bottom) + 7;
    cv.rect(L.left, y, L.right, y + 3, s.th->hand[s.th->light ? 1 : 0], 0.10f + 0.70f * d);  // (seen on the dark panel)
  }
  if (s.kit) drawKit(*s.kit, cv, false, t, *s.th);
  if (s.bass) drawBass(*s.bass, cv, t);
}

}  // namespace

bool keysVideoRender(const std::string& wav, const std::string& mp4, const std::string& words, int wordsTop) {
  Scene s;
  std::string title, composer;
  bool score;
  {
    std::lock_guard<std::mutex> lock(gMutex);
    s.notes = gNotes;
    size_t hn = 0;
    for (const KNote& n : s.notes) hn += gHarpsichordCh.count(n.ch);
    s.harpsichord = !s.notes.empty() && 2 * hn > s.notes.size() && knob("PJ_NOTES_HARPSICHORD", 1) != 0;
    s.twoManuals = s.harpsichord && knob("PJ_NOTES_TWOMANUALS", 1) != 0;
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
            if (j >= long(a) && j < long(b) && k < 5) w[k++] = sl.pts[size_t(j)].midi;
          std::sort(w, w + std::min(k, 5));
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
  std::vector<KBass> bassNotes;
  std::vector<KDrum> drums;
  {
    std::lock_guard<std::mutex> lock(gMutex);
    registrations = gReg;
    bassNotes = gBass, drums = gDrums;
  }
  std::vector<WindPart> winds;
  {
    std::lock_guard<std::mutex> lock(gMutex);
    for (const auto& [id, w] : gWinds)
      if (w.fits && w.blown) winds.push_back(w.part);
  }
  std::vector<StringPart> strings;
  {
    std::lock_guard<std::mutex> lock(gMutex);
    for (const auto& [id, k] : gStrings)
      if (k.fits && k.played) strings.push_back(k.part);
  }
  // (an electric bass: on its board under a keyboard, else its own tile)
  std::vector<PluckPart> plucked;
  {
    std::lock_guard<std::mutex> lock(gMutex);
    for (const auto& [id, k] : gPlucked)
      if (k.fits && k.played && (s.notes.empty() || k.part.shape.name.find("bass") == std::string::npos)) {
        plucked.push_back(k.part);
        const std::string& name = k.part.shape.name;
        bassNotes.erase(std::remove_if(bassNotes.begin(), bassNotes.end(), [&](const KBass& n) { return n.inst == name; }), bassNotes.end());
      }
  }
  std::vector<StruckPart> struck;
  {
    std::lock_guard<std::mutex> lock(gMutex);
    for (const auto& [id, k] : gStruck)
      if (k.fits && k.played) struck.push_back(k.part);
  }
  // (what is held, hung, squeezed or sung; its strokes are not the kit's, and a kit with none of its own is not drawn beside them)
  std::vector<HeldPart> held;
  std::map<std::string, std::vector<HeldFrame>> swaying;
  {
    std::lock_guard<std::mutex> lock(gMutex);
    held = heldParts();
    for (HeldPart& p : soloParts(wavSeconds(wav))) held.push_back(std::move(p));
    for (const auto& [at, h] : gHeld)
      if (h.fits && kitCymbal(h.part.name)) swaying[h.part.name] = h.part.frames;
  }
  drums.erase(std::remove_if(drums.begin(), drums.end(), [&](const KDrum& d) { return std::any_of(held.begin(), held.end(), [&](const HeldPart& p) { return p.name == d.inst; }); }), drums.end());
  // (an orchestra's percussion, of whose kit the bass drum alone is left, whichever drum it sounds on: the gran cassa on its stand)
  if (!drums.empty() && std::all_of(drums.begin(), drums.end(), [](const KDrum& d) { return d.key == 35 || d.key == 36; }) &&
      std::any_of(held.begin(), held.end(), [](const HeldPart& p) { return p.name == "concert-snare" || p.name == "clash-cymbals"; })) {
    HeldPart cassa;
    cassa.name = "concert-bass-drum";
    for (const KDrum& d : drums) cassa.notes.push_back({d.t, d.t + 0.1, d.key, std::pow(float(d.vel) / 127, 0.8f)});
    std::stable_sort(cassa.notes.begin(), cassa.notes.end(), [](const HeldNote& x, const HeldNote& y) { return x.t < y.t; });
    cassa.frames.emplace_back();
    held.push_back(std::move(cassa));
    drums.clear();
  }
  if (!(winds.empty() && strings.empty() && plucked.empty() && struck.empty() && held.empty() && s.notes.empty() && bassNotes.empty()) &&
      std::none_of(drums.begin(), drums.end(), [](const KDrum& d) { return d.key >= 35 && d.key <= 59 && d.key != 39 && d.key != 54 && d.key != 56 && d.key != 58; }))
    drums.clear();
  // One family's square alone (to be set beside others later): PJ_NOTES_GROUP=woodwinds, brass, percussion, plucked, strings, voices, effects.
  if (const char* only = std::getenv("PJ_NOTES_GROUP"); only && *only) {
    const std::string g = only;
    auto brass = [](const WindPart& w) { return w.shape.valves != 0 || w.shape.family == "trombone"; };
    auto keep = [&](const char* name, size_t n) { return g == name && n > 0; };
    const size_t nBrass = size_t(std::count_if(winds.begin(), winds.end(), brass)), nHarp = size_t(std::count_if(struck.begin(), struck.end(), [](const StruckPart& p) { return p.shape.name == "harp"; }));
    static const char* const kFamily[8] = {"woodwinds", "brass", "percussion", "plucked", "strings", "voices", "effects", "organ"};
    const size_t nHeld = size_t(std::count_if(held.begin(), held.end(), [&](const HeldPart& p) { return g == kFamily[heldTileFamily(p.name)]; }));
    if (nHeld > 0 || keep("woodwinds", winds.size() - nBrass) || keep("brass", nBrass) || keep("percussion", struck.size() - nHarp) || keep("plucked", plucked.size() + nHarp) || keep("strings", strings.size())) {
      winds.erase(std::remove_if(winds.begin(), winds.end(), [&](const WindPart& w) { return g != (brass(w) ? "brass" : "woodwinds"); }), winds.end());
      struck.erase(std::remove_if(struck.begin(), struck.end(), [&](const StruckPart& p) { return g != (p.shape.name == "harp" ? "plucked" : "percussion"); }), struck.end());
      held.erase(std::remove_if(held.begin(), held.end(), [&](const HeldPart& p) { return g != kFamily[heldTileFamily(p.name)]; }), held.end());
      if (g != "plucked") plucked.clear();
      if (g != "strings") strings.clear();
      s.notes.clear(), s.sung.clear(), bassNotes.clear(), drums.clear();
    } else {
      std::fprintf(stderr, "-out_mp4: PJ_NOTES_GROUP=%s: none here to draw (woodwinds, brass, percussion, plucked, strings, voices, effects); all drawn\n", only);
    }
  }
  // The tonewheel organ's console, where all the keys are its: each note on its manual or its pedal, folded into what it has (C2 to C7,
  // 25 pedals, drawn under the manuals' lowest). The rotary speakers' tile then leaves the console to it.
  if (!s.notes.empty() && knob("PJ_NOTES_CONSOLE", 1) > 0 && std::all_of(s.notes.begin(), s.notes.end(), [](const KNote& n) { return n.role >= 0 && n.organDiv < 0; })) {
    HeldPart* organ = nullptr;  // (of several the one that plays most)
    for (HeldPart& p : held)
      if ((p.name == "drawbar-organ" || p.name == "percussive-organ" || p.name == "rock-organ") && (!organ || p.notes.size() > organ->notes.size())) organ = &p;
    if (organ) {
      for (size_t i = 0; i < organ->frames.size(); i += 4)
        if (const HeldFrame& f = organ->frames[i]; f.v.size() >= 23) s.tone.emplace_back(f.t, std::vector<float>(f.v.begin(), f.v.begin() + 23));
      s.tonewheel = !s.tone.empty();
      if (s.tonewheel) organ->piece = 1, std::fprintf(stderr, "-out_mp4: the tonewheel organ's console: drawbars, two manuals, pedals\n");
    }
    for (KNote& n : s.notes) {
      if (!s.tonewheel) break;
      const int lo = n.role == 1 ? 24 : 36, hi = n.role == 1 ? 48 : 96;
      while (n.key < lo) n.key += 12;
      while (n.key > hi) n.key -= 12;
      if (n.role == 1) n.key += 12;
    }
  }
  // The church organ's front pipes beside its console, those that speak lit.
  if (std::any_of(s.notes.begin(), s.notes.end(), [](const KNote& n) { return n.organDiv >= 0; }) && knob("PJ_NOTES_CONSOLE", 1) > 0 && knob("PJ_NOTES_HELD", 1) > 0) {
    HeldPart pipes;
    pipes.name = "organ-pipes", pipes.label = "the pipes";
    for (const KNote& n : s.notes)
      if (n.organDiv >= 0) pipes.notes.push_back({n.on, n.off, (n.key & 127) + 256 * n.organDiv, 1});
    std::stable_sort(pipes.notes.begin(), pipes.notes.end(), [](const HeldNote& a, const HeldNote& b) { return a.t < b.t; });
    held.push_back(std::move(pipes));
  }
  const bool tiles = !winds.empty() || !strings.empty() || !plucked.empty() || !struck.empty() || !held.empty();
  for (const KNote& n : s.notes) s.console = s.console || (n.organDiv >= 0 && knob("PJ_NOTES_CONSOLE", 1) > 0);
  s.windsAlone = tiles && s.notes.empty() && bassNotes.empty() && drums.empty();
  if (s.notes.empty() && bassNotes.empty() && drums.empty() && !tiles) return false;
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
      bool planned = s.tonewheel;  // (on its console always: a colour is a manual or the pedals)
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
  // The band (src/keysvideo.h): under the keyboard the bass's fingerboard and the drum kit, where there are no words
  // and no organ console.
  std::string bandHow;
  const bool bandRoom = words.empty() && !s.console && knob("PJ_NOTES_BAND", 1) > 0;
  if (bandRoom && !bassNotes.empty()) {
    auto b = std::make_shared<BassView>();
    std::map<int, int> count;  // (the bass part with the most notes; a doubling of it left out)
    for (const KBass& n : bassNotes) ++count[n.ch];
    for (const auto& [ch, c] : count)
      if (b->ch < 0 || c > count[b->ch]) b->ch = ch;
    for (const KBass& n : bassNotes)
      if (n.ch == b->ch) b->notes.push_back(n);
    std::stable_sort(b->notes.begin(), b->notes.end(), [](const KBass& a, const KBass& c) { return a.on < c.on; });
    const std::string& inst = b->notes.front().inst;
    b->upright = inst.find("double") != std::string::npos || inst.find("contrabass") != std::string::npos || inst.find("acoustic") != std::string::npos;
    b->fretless = inst.find("fretless") != std::string::npos;
    b->fretted = !b->upright && !b->fretless;
    for (const KBass& n : b->notes)
      if (n.touched && n.string >= 0) {
        b->strings = n.strings;
        for (int k = 0; k < 5; ++k) b->open[k] = n.open[k];
        break;
      }
    b->boardFrets = b->upright ? 26 : 21;
    if (b->upright) { const float sl[4] = {0, 1, 1.6f, 2}; std::copy(sl, sl + 4, b->slots), b->span = 2; }
    else { const float sl[4] = {0, 1, 2, 3}; std::copy(sl, sl + 4, b->slots), b->span = 3; }
    // (a key the hands did not report: on the string nearest the last, low on the neck)
    int lastFret = 3, untouched = 0;
    for (KBass& n : b->notes) {
      if (n.off < 0) n.off = std::max(n.on + 0.05, secs);
      if (n.touched && n.string >= 0) { lastFret = n.fret > 0 ? n.fret : lastFret; continue; }
      if (n.touched && n.kind == BassTouch::kThump) continue;
      ++untouched;
      int key = n.key;
      while (key < b->open[0]) key += 12;
      int best = -1;
      double cost = 1e9;
      for (int k = 0; k < b->strings; ++k) {
        const int f = key - b->open[k];
        if (f < 0 || f > b->boardFrets) continue;
        const double c = (f == 0 ? -0.3 : std::fabs(f - lastFret)) + 0.12 * f;
        if (c < cost) cost = c, best = k;
      }
      if (best < 0) continue;
      n.string = best, n.fret = key - b->open[best], n.kind = BassTouch::kPluck, n.finger = -1;
      if (n.fret > 0) lastFret = n.fret;
    }
    // (the stopping hand's place at each stopped note: moved as little as reaches it)
    float hand = -1;
    int alt = 0;
    for (size_t i = 0; i < b->notes.size(); ++i) {
      const KBass& n = b->notes[i];
      if (n.string < 0) continue;
      if (n.fret > 0 && n.kind != BassTouch::kHarmonic) {
        if (hand < 0) hand = float(std::max(1, n.fret - 1));
        if (n.fret < hand) hand = float(n.fret);
        if (n.fret > hand + b->span) hand = float(n.fret) - b->span;
        b->stopped.push_back(int(i)), b->handAt.push_back(hand);
      }
      if (n.kind == BassTouch::kSlur || n.kind == BassTouch::kSlide) continue;
      // (the plucking finger: the thumb for a soft one or a slap, both stacked for a full pull, the tips in turn)
      int who = 0;
      if (n.kind == BassTouch::kSlap) who = 2;
      else if (n.kind == BassTouch::kPop) who = 0;
      else if (b->upright && n.finger == 3) who = 2;
      else if (b->upright && n.finger == 2) who = 3;
      else if (b->upright && (n.finger == 0 || n.finger == 1)) who = n.finger;
      else who = (alt++ % 2);
      b->plucks.push_back(int(i)), b->pluckFinger.push_back(who);
    }
    b->on = true;
    char msg[160];
    std::snprintf(msg, sizeof msg, "the bass (%s, channel %d) on its fingerboard, %zu notes%s", inst.c_str(), b->ch + 1, b->notes.size(),
                  untouched ? (", " + std::to_string(untouched) + " placed by the video").c_str() : "");
    bandHow = msg;
    s.bass = b;
  }
  if (bandRoom && !drums.empty()) {
    auto k = std::make_shared<KitView>();
    std::map<int, int> used;
    for (const KDrum& d : drums) ++used[d.key], k->brushes = k->brushes || d.inst.find("brush") != std::string::npos;
    s.kit = k;
    bandHow += std::string(bandHow.empty() ? "" : "; ") + "the drum kit" + (k->brushes ? " (brushes)" : "");
  }
  // The layout: the range to whole octaves' edges, the keys as wide as the picture lets them be; with words, the
  // keyboard over them; with the band, over the bass's fingerboard and the kit.
  Layout& L = s.L;
  // (an upright stands at the right, the whole height of the picture, the keys and the kit beside it)
  const bool standing = s.bass && s.bass->upright && knob("PJ_NOTES_UPRIGHT", 1) > 0;
  const float standW = standing ? 330 : 0;
  s.noKeys = s.notes.empty() && s.sung.empty() && (s.kit || s.bass);
  constexpr int kPageTop = 150;  // (no keyboard: the band from under the title down)
  const int boardH = s.bass && !standing ? (s.noKeys ? 150 : 112) : 0, kitH = !s.kit ? 0 : s.noKeys ? L.H - 60 - kPageTop - (boardH ? boardH + 40 : 0) : 292;
  const int bandH = kitH + boardH + (kitH && boardH ? 12 : 0) + (kitH || boardH ? 22 : 0);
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
    if (s.tonewheel) lo = 36, hi = 96;
    L.lo = lo, L.hi = hi;
    int whites = 0;
    for (int k = lo; k <= hi; ++k) whites += !isBlack(k);
    const float margin = 28, ww = (L.W - 2 * margin - (standing ? standW + 12 : 0)) / whites;
    L.left = margin, L.right = L.W - margin - (standing ? standW + 12 : 0);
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
    L.kbBottom = hasWords ? std::min(700, wordsTop - 34) : bandH ? L.H - 12 - bandH : L.H - 42;
    L.kbTop = L.kbBottom - (bandH ? std::min(whiteH, 96) : whiteH);
    if (s.twoManuals) L.kbTop = L.kbBottom - int(1.5f * float(L.kbBottom - L.kbTop));  // (two manuals, each 3/4 as deep)
    if (bandH) L.blackH = int(0.63f * (L.kbBottom - L.kbTop));
    if (!bandH) L.blackH = int(0.63f * whiteH);
    if (s.noKeys) L.kbTop = L.kbBottom = !s.kit && boardH ? (L.H - boardH) / 2 : kPageTop;
    if (s.tonewheel) {
      const int mh = hasWords ? 42 : bandH ? 48 : 66, ph = hasWords ? 56 : bandH ? 62 : 92;
      s.pedBottom = L.kbBottom + (hasWords || bandH ? 0 : 30), s.pedTop = s.pedBottom - ph;
      s.manBottom[1] = s.pedTop - 14, s.manTop[1] = s.manBottom[1] - mh, s.manBottom[0] = s.manTop[1] - 7, s.manTop[0] = s.manBottom[0] - mh;
      s.manBlackH = int(0.62f * float(mh));
      s.railTop = 34, s.railBottom = hasWords || bandH ? 112 : 140, s.bandBottom = int(s.railBottom) + 26;
      L.kbTop = s.manTop[0], L.kbBottom = s.pedBottom, L.blackH = s.manBlackH;
      s.swellX0 = L.x1[60] + 0.24f * (L.right - L.x1[60]), s.swellX1 = L.x1[60] + 0.72f * (L.right - L.x1[60]);
    }
    L.line = L.kbTop - 5;
    L.pps = (L.line - s.bandBottom) / s.fall;
  }
  // The band's places: the fingerboard under the keys, the kit under it, the drummer at its bottom edge.
  if (s.bass && standing) {
    BassView& b = *s.bass;
    b.standing = true;
    b.cx = float(L.W) - 12 - 0.5f * standW, b.bodyW = 0.5f * standW - 8;
    b.nutY = 150, b.scaleLen = (float(L.H) - 16 - b.nutY) / 1.38f, b.bridgeY = b.nutY + b.scaleLen;
    b.bodyTop = b.alongY(6.5f), b.bodyBottom = float(L.H) - 16;
    b.boardEndY = b.alongY(float(b.boardFrets)), b.pluckY = b.boardEndY + 0.06f * (b.bridgeY - b.boardEndY);
  } else if (s.bass) {
    BassView& b = *s.bass;
    b.y0 = float(L.kbBottom + 22), b.y1 = b.y0 + float(boardH);
    b.sp = (b.y1 - b.y0 - 2 * 0.25f * (b.y1 - b.y0) / b.strings) / std::max(1, b.strings - 1);
    const float pad = 0.5f * (b.y1 - b.y0 - b.sp * (b.strings - 1));
    for (int q = 0; q < b.strings; ++q) b.sy[q] = b.y1 - pad - q * b.sp;
    b.nutX = 70, b.bridgeX = float(L.W) - 96, b.scaleLen = b.bridgeX - b.nutX;
    b.boardEnd = b.x(float(b.boardFrets)) + (b.fretted ? 0.5f * (b.x(float(b.boardFrets + 1)) - b.x(float(b.boardFrets))) : 0);
    b.pluckX = b.upright ? b.x(float(b.boardFrets) + 2.6f) : b.x(30.2f);
  }
  if (s.kit) {
    KitView& k = *s.kit;
    // (laid out at the scale 1 about 0, then fitted into its place: under the keys, beside a standing bass)
    const float ky0 = float(L.H - (s.noKeys ? 48 : 12) - kitH), ky1 = float(L.H - (s.noKeys ? 48 : 12)), kx0 = 14, kx1 = standing ? L.right + 6 : float(L.W) - 14;
    const float cx = 0, u = 1;
    std::map<int, int> used;
    for (const KDrum& d : drums) ++used[d.key];
    auto any = [&](std::initializer_list<int> keys) { for (int q : keys) if (used.count(q)) return true; return false; };
    const bool twoRack = any({45, 47}) && any({48, 50});
    auto add = [&](int type, float x, float y, float r, float decay) {
      KitView::Piece p;
      p.type = type, p.cx = cx + x * u, p.cy = ky0 + y * u, p.r = r * u, p.decay = decay;
      k.pieces.push_back(p);
      return int(k.pieces.size()) - 1;
    };
    // (from the back: the kick, the toms on it, the snare and the floor tom; the hi-hat, the cymbals over all)
    const int kick = add(KitView::kKick, 0, 168, 0, 1);
    k.pieces[size_t(kick)].w = 78 * u, k.pieces[size_t(kick)].h = 54 * u;
    const int tomHi = twoRack ? add(KitView::kDrum, -54, 100, 35, 1) : add(KitView::kDrum, -8, 98, 39, 1);
    const int tomMid = twoRack ? add(KitView::kDrum, 50, 94, 39, 1) : tomHi;
    const int snare = add(KitView::kSnare, -122, 206, 50, 1);
    k.pieces[size_t(snare)].lugs = 10;
    const int floorTom = add(KitView::kDrum, 136, 212, 58, 1);
    const int hat = k.hatPiece = add(KitView::kHat, -244, 172, 47, 0.2f);
    const int ride = add(KitView::kCymbal, 268, 132, 82, 2.4f);
    const int crash = add(KitView::kCymbal, -230, 52, 64, 2.8f);
    const int crash2 = any({57}) ? add(KitView::kCymbal, 118, 38, 60, 2.6f) : crash;
    int china = ride;
    if (any({52})) china = add(KitView::kCymbal, 388, 48, 54, 1.8f), k.pieces.back().china = true;
    const int splash = any({55}) ? add(KitView::kCymbal, -92, 24, 34, 1.0f) : crash;
    for (const auto& [piece, name] : std::initializer_list<std::pair<int, const char*>>{{splash, "splash-cymbal"}, {china, "china-cymbal"}, {crash2, "crash-cymbal-2"}, {crash, "crash-cymbal"}, {ride, any({51, 53}) ? "ride-cymbal" : "ride-cymbal-2"}})
      if (const auto it = swaying.find(name); it != swaying.end()) k.pieces[size_t(piece)].sway = it->second;
    {
      float bx0 = 1e9f, bx1 = -1e9f, by0 = 1e9f, by1 = -1e9f;
      for (const KitView::Piece& p : k.pieces) {
        const float hx = p.type == KitView::kKick ? p.w : p.r + 6, hy = p.type == KitView::kKick ? p.h : p.r + 6;
        bx0 = std::min(bx0, p.cx - hx), bx1 = std::max(bx1, p.cx + hx), by0 = std::min(by0, p.cy - hy), by1 = std::max(by1, p.cy + hy + 6);
      }
      const float f = k.u = std::min({(ky1 - ky0) / (by1 - by0), (kx1 - kx0) / (bx1 - bx0), s.noKeys ? 1.9f : 1.25f});
      const float ox = 0.5f * (kx0 + kx1) - f * 0.5f * (bx0 + bx1), oy = ky1 - f * by1 - (s.noKeys ? 0.5f * std::max(0.0f, ky1 - ky0 - f * (by1 - by0)) : 0);
      for (KitView::Piece& p : k.pieces) p.cx = ox + f * p.cx, p.cy = oy + f * p.cy, p.r *= f, p.w *= f, p.h *= f;
      k.dx = ox, k.dy = ky1 + 40 * f;
    }
    Rng rng(streamSeed(Stream::kVideoDrums));
    int unknown = 0;
    for (const KDrum& d : drums) {
      int pi = -1;
      float reach = 0.25f, spread = 0.35f;
      switch (d.key) {
        case 35: case 36: pi = kick; break;
        case 37: case 38: case 39: case 40: pi = snare, reach = 0.22f; break;
        case 41: case 43: pi = floorTom, reach = 0.3f; break;
        case 45: case 47: pi = tomMid; break;
        case 48: case 50: pi = tomHi; break;
        case 42: case 44: case 46: pi = hat, reach = 0.62f, spread = 0.25f; break;
        case 49: pi = crash, reach = 0.86f, spread = 0.3f; break;
        case 57: pi = crash2, reach = 0.86f, spread = 0.3f; break;
        case 51: case 59: pi = ride, reach = 0.62f, spread = 0.22f; break;
        case 53: pi = ride, reach = 0.14f, spread = 0.6f; break;
        case 52: pi = china, reach = 0.85f, spread = 0.3f; break;
        case 55: pi = splash, reach = 0.8f, spread = 0.3f; break;
        default: ++unknown; break;
      }
      if (pi < 0) continue;
      KitView::Piece& p = k.pieces[size_t(pi)];
      // (where it lands: towards the drummer, scattered a little; the ride's bow on the drummer's right side)
      const float toward = std::atan2(k.dy - p.cy, k.dx - p.cx) + (pi == ride ? -0.45f : 0.0f);
      const float ang = toward + spread * float(rng.sym()), rr = p.r * std::max(0.0f, reach + 0.08f * float(rng.sym()));
      KitView::Hit h;
      h.t = d.t, h.v = std::pow(d.vel / 127.0f, 0.8f), h.hx = rr * std::cos(ang), h.hy = rr * std::sin(ang), h.key = d.key;
      h.brush = k.brushes && p.type == KitView::kSnare && d.key != 37;
      p.hits.push_back(h);
      if (pi == hat) k.hat.push_back({d.t, d.key});
    }
    for (KitView::Piece& p : k.pieces) std::stable_sort(p.hits.begin(), p.hits.end(), [](const KitView::Hit& a, const KitView::Hit& b) { return a.t < b.t; });
    std::stable_sort(k.hat.begin(), k.hat.end(), [](const KitView::HatState& a, const KitView::HatState& b) { return a.t < b.t; });
    {
      int nk = 0, ns = 0, nh = 0, nr = 0, nc = 0, nt = 0;
      for (const KitView::Piece& p : k.pieces)
        (p.type == KitView::kKick ? nk : p.type == KitView::kSnare ? ns : p.type == KitView::kHat ? nh : p.type == KitView::kCymbal ? (&p == &k.pieces[size_t(ride)] ? nr : nc) : nt) += int(p.hits.size());
      bandHow += ": kick " + std::to_string(nk) + ", snare " + std::to_string(ns) + ", hi-hat " + std::to_string(nh) + ", ride " + std::to_string(nr) + ", other cymbals " +
                 std::to_string(nc) + ", toms " + std::to_string(nt);
    }
    // (the brushes' swirl on the snare: a turn a bar, the bar from the hi-hat's foot on 2 and 4)
    if (k.brushes) {
      std::vector<double> gaps;
      for (size_t q = 1; q < k.hat.size(); ++q)
        if (k.hat[q].key == 44 && k.hat[q - 1].key == 44 && k.hat[q].t - k.hat[q - 1].t > 0.25 && k.hat[q].t - k.hat[q - 1].t < 2.5) gaps.push_back(k.hat[q].t - k.hat[q - 1].t);
      if (!gaps.empty()) {
        std::nth_element(gaps.begin(), gaps.begin() + long(gaps.size() / 2), gaps.end());
        k.swirlBar = 2 * gaps[gaps.size() / 2];
      } else {
        k.swirlBar = 2.0;
      }
      k.snarePiece = snare;
      for (const KDrum& d : drums) k.playing.push_back(d.t);
      std::sort(k.playing.begin(), k.playing.end());
    }
    if (unknown) bandHow += ", " + std::to_string(unknown) + " strokes of percussion not on the kit";
    k.on = true;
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
    // (the knobs on a hexagonal lattice, as on a console's jamb: every second shelf's slots offset by half a pitch, the
    // knobs of a shelf in its neighbouring slots, centred as near as the lattice lets; the phase, which shelves have
    // the full row of slots, chosen for the fewest slots, one for both jambs so that they mirror)
    size_t most = 1;
    int phase = 0;
    for (int ph = 0; ph < 2; ++ph) {
      size_t need = 1;
      for (int j = 0; j < 2; ++j)
        for (int r = 0; r < 5; ++r) need = std::max(need, half[j][size_t(r)].size() + ((r + ph) % 2 ? 1 : 0));
      if (ph == 0 || need < most) most = need, phase = ph;
    }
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
        const bool shifted = (r + phase) % 2 != 0;
        const size_t slots = most - (shifted ? 1 : 0);
        // (centred in its slots; when that falls between two, towards the middle of the console)
        const size_t first = row.size() <= slots ? (slots - row.size() + (j == 0 ? 1 : 0)) / 2 : 0;
        const float start = ax0 + 0.5f * (area - pitch * float(most)) + (shifted ? 1.0f : 0.5f) * pitch + pitch * float(first);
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
    consoleAss = std::string(tmp && *tmp ? tmp : "/tmp") + "/pajupilli_console_XXXXXX.ass";
    bool plain = true;
    for (char c : consoleAss) plain = plain && (std::isalnum(static_cast<unsigned char>(c)) || c == '/' || c == '_' || c == '.' || c == '-');
    const int fd = plain ? mkstemps(&consoleAss[0], 4) : -1;
    std::FILE* f = fd >= 0 ? fdopen(fd, "w") : nullptr;
    if (!f) {
      if (fd >= 0) { close(fd); unlink(consoleAss.c_str()); }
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
  // The woodwinds' tiles: in the score's order (the flutes, the oboes, the clarinets, the saxophones, the bassoons; the
  // smaller first), in rows, a label under each.
  struct Label { std::string text; float x, y, size; };
  std::vector<Label> windLabels;
  if (s.tonewheel) {
    static const char* const kFoot[9] = {"16", "5\xe2\x85\x93", "8", "4", "2\xe2\x85\x94", "2", "1\xe2\x85\x97", "1\xe2\x85\x93", "1"};
    for (int i = 0; i < 20; ++i) windLabels.push_back({kFoot[i < 9 ? i : i < 11 ? 2 * (i - 9) : i - 11], s.barX(i), s.railBottom + 11, 15});
    windLabels.push_back({"Upper manual", s.barX(4), 18, 18}), windLabels.push_back({"Pedals", 0.5f * (s.barX(9) + s.barX(10)), 18, 18}), windLabels.push_back({"Lower manual", s.barX(15), 18, 18});
    const float ph = float(s.pedBottom - s.pedTop), y = float(s.pedTop) + 0.5f * ph;
    windLabels.push_back({"Swell", s.swellX0 - 32, y, 18});
    if (s.tone.front().second[0] > 0.5f) windLabels.push_back({"slow", s.swellX1 - 0.62f * ph - 8, y, 18}), windLabels.push_back({"fast", s.swellX1 + 0.62f * ph + 8, y, 18});
  }
  if (tiles) {
    auto rank = [](const WindShape& w) {
      const std::string& f = w.family;
      const int r = w.transverse ? 0 : f == "recorder" || f == "whistle" || f == "shakuhachi" ? 1 : f == "oboe" ? 2 : f == "clarinet" ? 3 : f == "sax" ? 4 : f == "bassoon" ? 6 : f == "horn" ? 7 : f == "trumpet" ? 8 : f == "trombone" ? 9 : f == "tuba" ? 10 : 5;
      return 100.0f * float(r) + w.end;
    };
    std::stable_sort(winds.begin(), winds.end(), [&](const WindPart& a, const WindPart& b) { return rank(a.shape) < rank(b.shape); });
    // (the strings: the violins, the violas, the cellos, the double basses)
    auto high = [](const StringPart& p) { const std::string& m = p.shape.name; return m == "contrabass" ? 3 : m == "cello" ? 2 : m == "viola" || m == "classical-viola" ? 1 : 0; };
    std::stable_sort(strings.begin(), strings.end(), [&](const StringPart& a, const StringPart& b) { return high(a) < high(b); });
    // Each family a square: the woodwinds, the brass, the percussion, the plucked strings, the bowed ones.
    struct Item { float aspect; std::string label; std::function<void(float, float, float, float)> make; };
    std::vector<Item> family[8];
    const Theme& paper = *s.th;
    for (WindPart& w : winds) {
      const std::string& f = w.shape.family;
      const bool brass = w.shape.valves != 0 || f == "trombone";
      const float shape = !brass ? 0.8f : f == "trumpet" || f == "trombone" ? 1.5f : f == "horn" ? 1.1f : 0.8f;
      family[brass].push_back({shape, windLabel(w.shape.name), [&](float x, float y, float tw, float th) { s.winds.push_back(std::make_shared<const WindTile>(std::move(w), x, y, tw, th, paper)); }});
    }
    for (StruckPart& p : struck)
      family[p.shape.name == "harp" ? 3 : 2].push_back({struckTileAspect(p.shape.name), windLabel(p.shape.name.compare(0, 10, "vibraphone") == 0 ? "vibraphone" : p.shape.name),
                                                        [&](float x, float y, float tw, float th) { s.struck.push_back(makeStruckTile(std::move(p), x, y, tw, th)); }});
    for (PluckPart& p : plucked)
      family[3].push_back({PluckTile::aspect(), windLabel(p.shape.name), [&](float x, float y, float tw, float th) { s.plucked.push_back(std::make_shared<const PluckTile>(std::move(p), x, y, tw, th, paper)); }});
    for (StringPart& p : strings)
      family[4].push_back({StringTile::aspect(p.shape.name), StringTile::label(p.shape.name) + (p.shape.section && p.shape.name == "contrabass" ? "es" : p.shape.section ? "s" : ""), [&](float x, float y, float tw, float th) { s.strings.push_back(std::make_shared<const StringTile>(std::move(p), x, y, tw, th, paper)); }});
    for (HeldPart& p : held) {
      const float shape = heldTileAspect(p);
      const std::string label = windLabel(heldTileLabel(p));
      family[heldTileFamily(p.name)].push_back({shape, label, [&](float x, float y, float tw, float th) { s.held.push_back(makeHeldTile(std::move(p), x, y, tw, th)); }});
    }
    constexpr size_t kMost = 12;
    std::vector<int> shown;
    for (int g = 0; g < 8; ++g) {
      if (family[g].size() > kMost) {
        std::fprintf(stderr, "-out_mp4: %zu parts in one square, the first %zu drawn\n", family[g].size(), kMost);
        family[g].erase(family[g].begin() + long(kMost), family[g].end());
      }
      if (!family[g].empty()) shown.push_back(g);
    }
    const int nSquares = int(shown.size());
    size_t nTiles = 0;
    for (int g : shown) nTiles += family[g].size();
    const bool titled = knob("PJ_NOTES_TITLE", 7) > 0 && (titleWorthShowing(title, score) || !composer.empty());
    // The page. One family: the whole picture, or the panel beside a keyboard, a bass or drums (themselves a square). Several:
    // their squares in rows; alone, the page as large as they need (two side by side; to four 2 x 2; five 3 + 2).
    float x0 = 0, y0 = 0, W = 0, H = 0;
    int across = 1, down = 1;
    if (nSquares <= 1 || (s.windsAlone && !words.empty())) {
      s.panel = s.windsAlone ? 0 : 840;
      x0 = s.windsAlone ? 0 : float(L.W), W = s.windsAlone ? float(L.W) : float(s.panel);
      y0 = s.windsAlone && nTiles > 1 && titled ? 150 : 0;  // (several alone: the title's room kept free over them)
      H = (s.windsAlone && !words.empty() ? float(wordsTop - 24) : float(L.H)) - y0;
      if (nSquares > 1) across = nSquares > 2 ? 2 : nSquares, down = (nSquares + across - 1) / across;
    } else if (s.windsAlone) {
      across = nSquares > 4 ? 3 : 2, down = (nSquares + across - 1) / across;
      L.W = nSquares > 4 || nSquares == 2 ? 2160 : 1440, L.H = nSquares == 2 ? 1080 : 1440;
      L.left = 0, L.right = float(L.W);
      y0 = titled ? 140 : 0, H = float(L.H) - y0;
      const float side = std::min(float(L.W) / float(across), H / float(down));
      W = side * float(across), x0 = 0.5f * (float(L.W) - W), H = side * float(down);
    } else {
      across = nSquares > 2 ? 2 : 1, down = (nSquares + across - 1) / across;
      const float side = float(L.H) / float(down);
      s.panel = int(side) * across, x0 = float(L.W), W = float(s.panel), H = float(L.H);
    }
    for (int q = 0; q < nSquares; ++q) {
      const int r = q / across, inRow = r == down - 1 ? nSquares - r * across : across;  // (a last row not full: centred)
      const float gw = W / float(across), gh = H / float(down), edge = nSquares > 1 ? 0.012f * std::min(gw, gh) : 0;
      const float gx = x0 + (float(q % across) + 0.5f * float(across - inRow)) * gw + edge, gy = y0 + float(r) * gh + edge, w = gw - 2 * edge, h = gh - 2 * edge;
      if (nSquares > 1) s.squares.push_back({gx, gy, gx + w, gy + h});
      const std::vector<Item>& items = family[shown[size_t(q)]];
      // (the rows that leave the tiles nearest to what they are, the mean of all, and few places empty)
      const int n = int(items.size());
      float shape = 0;
      for (const Item& i : items) shape += std::log(i.aspect) / float(n);
      shape = std::exp(shape);
      int cols = 1;
      float best = 1e9f;
      for (int c = 1; c <= n; ++c) {
        const int cells = (n + c - 1) / c * c;
        const float off = std::fabs(std::log(w / float(c) / (h / float(cells / c)) / shape)) + 0.5f * float(cells - n) / float(cells);
        if (off < best) best = off, cols = c;
      }
      const int rows = (n + cols - 1) / cols;
      const float tw = w / float(cols), th = h / float(rows), size = std::clamp(0.052f * std::min(tw, th), nSquares > 1 ? 15.0f : 17.0f, 34.0f), pad = 0.035f * std::min(tw, th);
      for (int i = 0; i < n; ++i) {
        const int row = i / cols, in = row == rows - 1 ? n - row * cols : cols;
        const float tx = gx + (float(i % cols) + 0.5f * float(cols - in)) * tw, ty = gy + float(row) * th;
        windLabels.push_back({items[size_t(i)].label, tx + 0.5f * tw, ty + th - 0.9f * size, size});
        items[size_t(i)].make(tx + pad, ty + pad, tw - 2 * pad, th - 2 * pad - 1.3f * size);
      }
    }
    if (nSquares > 1) std::fprintf(stderr, "-out_mp4: %d squares, a family each\n", nSquares);
  }
  if (s.windsAlone || s.noKeys) L.line = L.H, L.kbTop = L.kbBottom = L.H;  // (no keys: the paper to the bottom)
  const int width = L.W + s.panel;
  // The background: the paper's gradient, light falling off to the corners, a fixed matte grain, a hairline at
  // every C (middle C a little clearer); the panel under the keys.
  {
    Canvas bg(width, L.H);
    Rng rng(streamSeed(Stream::kVideoPaper));
    const Rgb guide = s.th->light ? c8(0, 0, 0) : c8(255, 255, 255);
    for (int y = 0; y < L.H; ++y)
      for (int x = 0; x < width; ++x) {
        const float fy = float(y - s.bandBottom) / std::max(1, (x < L.W ? L.line : L.H) - s.bandBottom);
        Rgb c = mix(s.th->bgTop, s.th->bgBottom, std::clamp(fy, 0.0f, 1.0f));
        const float dx = (x - 0.5f * width) / (0.5f * width), dy = (y - 0.55f * L.line) / (0.7f * L.H);
        c = scale(c, 1.0f - 0.07f * (dx * dx + dy * dy));
        const float g = 1.6f * float(rng.uniform());
        float* p = bg.px(x, y);
        p[0] = c.r + g, p[1] = c.g + g, p[2] = c.b + g;
      }
    for (int k = L.lo; k <= L.hi && !s.windsAlone && !s.noKeys; ++k)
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
    if (s.tonewheel) {  // (the drawbars' rail in its wood)
      bg.rect(0, 0, float(L.W), float(s.bandBottom), scale(s.th->panel, 0.85f), 1.0f);
      bg.bar(L.left - 14, 6, L.right + 14, float(s.bandBottom) - 6, 8, c8(74, 48, 33), 1.0f, 1e9f);
      for (int g = 0; g < 3; ++g) {
        const float u = 0.62f * (s.barX(1) - s.barX(0));
        bg.bar(s.barX(g == 0 ? 0 : g == 1 ? 9 : 11) - u, s.railTop - 4, s.barX(g == 0 ? 8 : g == 1 ? 10 : 19) + u, s.railBottom + 4, 5, c8(30, 23, 20), 1.0f, 1e9f);
      }
      bg.rect(0, float(s.bandBottom) - 1, float(L.W), float(s.bandBottom), c8(176, 140, 84), 0.45f);
      bg.rect(0, float(L.line), float(L.W), float(L.kbBottom), s.th->panel, 1.0f);
    }
    bg.rect(0, float(L.kbBottom), float(L.W), float(L.H), s.th->panel, 1.0f);
    bg.rect(0, float(L.kbBottom) + 2, float(L.W), float(L.kbBottom) + 3, mix(s.th->panel, c8(255, 255, 255), 0.07f), 1.0f);
    if (s.kit) drawKit(*s.kit, bg, true, 0, *s.th);
    if (s.bass) {
      if (s.bass->standing) drawUprightBody(*s.bass, bg);
      else drawBassBoard(*s.bass, bg);
    }
    if (s.panel) bg.rect(float(L.W), 0, float(L.W) + 1, float(L.H), guide, 0.08f);
    for (const Scene::Square& q : s.squares) bg.bar(q.x0, q.y0, q.x1, q.y1, 0.02f * (q.x1 - q.x0), mix(s.th->bgBottom, s.th->light ? c8(255, 255, 255) : c8(120, 134, 150), 0.10f), 0.55f, 1e9f);
    for (const auto& w : s.winds) w->drawStill(bg);
    for (const auto& w : s.strings) w->drawStill(bg);
    for (const auto& w : s.plucked) w->drawStill(bg);
    for (const auto& w : s.struck) w->drawStill(bg);
    for (const auto& w : s.held) w->drawStill(bg);
    s.background = std::move(bg.data());
  }
  // The title card and the watermark (their own .ass beside the words; a plain name in the temporary folder).
  std::string titleAss;
  const double titleSecs = knob("PJ_NOTES_TITLE", 7);
  const bool card = titleSecs > 0 && (titleWorthShowing(title, score) || !composer.empty());
  {
    const char* tmp = std::getenv("TMPDIR");
    titleAss = std::string(tmp && *tmp ? tmp : "/tmp") + "/pajupilli_title_XXXXXX.ass";
    bool plain = true;
    for (char c : titleAss) plain = plain && (std::isalnum(static_cast<unsigned char>(c)) || c == '/' || c == '_' || c == '.' || c == '-');
    const int fd = plain ? mkstemps(&titleAss[0], 4) : -1;
    std::FILE* f = fd >= 0 ? fdopen(fd, "w") : nullptr;
    if (!f) {
      if (fd >= 0) { close(fd); unlink(titleAss.c_str()); }
      titleAss.clear();
    } else {
      const std::string col = assColour(s.th->title), shade = assColour(s.th->light ? c8(255, 255, 255) : c8(0, 0, 0));
      std::fprintf(f, "[Script Info]\nScriptType: v4.00+\nPlayResX: %d\nPlayResY: %d\nWrapStyle: 0\nScaledBorderAndShadow: yes\n\n"
                      "[V4+ Styles]\nFormat: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, "
                      "BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding\n"
                      "Style: Card,EB Garamond,54,&H00FFFFFF,&H00FFFFFF,&H00000000,&H90000000,0,0,0,0,100,100,0,0,1,0,0,8,90,90,0,1\n"
                      "Style: Mark,Open Sans,96,&H00FFFFFF,&H00FFFFFF,&H00000000,&H00000000,0,0,0,0,100,100,0,0,1,0,0,5,0,0,0,1\n\n"
                      "[Events]\nFormat: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text\n", L.W, L.H);
      // (the watermark, the whole video through, in the middle of the notes' fall as the logo's letters: light grey on
      // a light paper, a breath lighter than a dark one; the notes fall under it)
      {
        const double all = wavSeconds(wav) + 1;
        const long cs = std::lround(all * 100);
        const int top = s.bandBottom;
        if (!s.windsAlone && !s.noKeys) std::fprintf(f, "Dialogue: 0,0:00:00.00,%ld:%02ld:%02ld.%02ld,Mark,,0,0,0,,{\\an5\\pos(%d,%d)\\fsp22\\1c%s\\1a%s}PAJUPILLI\n", cs / 360000,
                     cs / 6000 % 60, cs / 100 % 60, cs % 100, int(0.5f * (L.left + L.right)), (top + L.line) / 2, s.th->light ? "&H000000&" : "&HFFFFFF&", s.th->light ? "&HED&" : "&HF2&");
      }
      if (s.bass && !s.bass->standing) {  // (the open strings' names by the nut)
        static const char* kName[12] = {"C", "C\xe2\x99\xaf", "D", "E\xe2\x99\xad", "E", "F", "F\xe2\x99\xaf", "G", "A\xe2\x99\xad", "A", "B\xe2\x99\xad", "B"};
        const double all = wavSeconds(wav) + 1;
        const long cs = std::lround(all * 100);
        for (int q = 0; q < s.bass->strings; ++q)
          std::fprintf(f, "Dialogue: 0,0:00:00.00,%ld:%02ld:%02ld.%02ld,Mark,,0,0,0,,{\\an6\\pos(%d,%d)\\fnOpen Sans\\fs13\\b1\\1c&HC8D6E2&\\1a&H40&}%s\n", cs / 360000,
                       cs / 6000 % 60, cs / 100 % 60, cs % 100, int(s.bass->nutX) - 36, int(s.bass->sy[q]), kName[((s.bass->open[q] % 12) + 12) % 12]);
      }
      const int ms = int(std::lround(titleSecs * 100));
      char end[32];
      std::snprintf(end, sizeof end, "%d:%02d:%02d.%02d", ms / 360000, ms / 6000 % 60, ms / 100 % 60, ms % 100);
      // (one woodwind alone: the card at its left, where the bassoon's lungs leave the paper free)
      const int cardX = s.windsAlone && s.winds.size() + s.strings.size() + 2 * s.plucked.size() + 2 * s.struck.size() + 2 * s.held.size() == 1 ? 300 : int(0.5f * (L.left + L.right));
      const char* const margins = s.windsAlone && s.winds.size() + s.strings.size() + 2 * s.plucked.size() + 2 * s.struck.size() + 2 * s.held.size() == 1 ? "0,540,0" : "0,0,0";
      const std::string fx = "\\fad(900,1600)\\1c" + col + "\\3c" + shade + "\\bord1.2\\blur2\\3a&HB0&";
      int y = s.bandBottom ? s.bandBottom + 40 : 66;
      const std::string t = card && titleWorthShowing(title, score) ? assText(title) : "";
      if (!t.empty()) {
        const int size = t.size() > 44 ? 38 : t.size() > 30 ? 46 : 54;
        std::fprintf(f, "Dialogue: 0,0:00:00.30,%s,Card,,%s,,{\\an8\\pos(%d,%d)\\fs%d%s}%s\n", end, margins, cardX, y, size, fx.c_str(), t.c_str());
        y += int(size * (t.size() > 44 ? 2.4 : 1.35));
      }
      if (card && !composer.empty()) {
        std::string up;  // (the composer in letter-spaced capitals)
        for (char c : assText(composer)) up += char(std::toupper(static_cast<unsigned char>(c)));
        std::fprintf(f, "Dialogue: 0,0:00:00.60,%s,Card,,%s,,{\\an8\\pos(%d,%d)\\fs26\\fsp5%s\\1a&H30&}%s\n", end, margins, cardX, y, fx.c_str(), up.c_str());
        y += 44;
      }
      if (card) std::fprintf(f, "Dialogue: 0,0:00:00.90,%s,Card,,%s,,{\\an8\\pos(%d,%d)\\fs17\\fsp7%s\\1a&H70&}PAJUPILLI\n", end, margins, cardX, y, fx.c_str());
      std::fclose(f);
    }
  }
  // The woodwinds' names, over the whole picture.
  std::string labelAss;
  if (!windLabels.empty()) {
    const char* tmp = std::getenv("TMPDIR");
    labelAss = std::string(tmp && *tmp ? tmp : "/tmp") + "/pajupilli_label_XXXXXX.ass";
    bool plain = true;
    for (char c : labelAss) plain = plain && (std::isalnum(static_cast<unsigned char>(c)) || c == '/' || c == '_' || c == '.' || c == '-');
    const int fd = plain ? mkstemps(&labelAss[0], 4) : -1;
    std::FILE* f = fd >= 0 ? fdopen(fd, "w") : nullptr;
    if (!f) {
      if (fd >= 0) { close(fd); unlink(labelAss.c_str()); }
      labelAss.clear();
    } else {
      std::fprintf(f, "[Script Info]\nScriptType: v4.00+\nPlayResX: %d\nPlayResY: %d\nWrapStyle: 2\nScaledBorderAndShadow: yes\n\n"
                      "[V4+ Styles]\nFormat: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, "
                      "BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding\n"
                      "Style: Name,EB Garamond,30,&H00FFFFFF,&H00FFFFFF,&H00000000,&H00000000,0,0,0,0,100,100,1,0,1,0,0,5,0,0,0,1\n\n"
                      "[Events]\nFormat: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text\n", width, L.H);
      const long cs = std::lround((secs + 1) * 100);
      for (const Label& l : windLabels)
        std::fprintf(f, "Dialogue: 0,0:00:00.00,%ld:%02ld:%02ld.%02ld,Name,,0,0,0,,{\\an5\\pos(%.1f,%.1f)\\fs%.1f\\1c%s\\1a&H58&}%s\n", cs / 360000, cs / 6000 % 60, cs / 100 % 60, cs % 100,
                     l.x, l.y, l.size, assColour(s.th->title).c_str(), assText(l.text).c_str());
      std::fclose(f);
    }
  }
  // ffmpeg: the frames on its input, the sound beside them, the words and the card burnt in.
  std::string vf;
  if (!words.empty()) vf += "ass=" + words + ",";
  if (!consoleAss.empty()) vf += "ass=" + consoleAss + ",";
  if (!titleAss.empty()) vf += "ass=" + titleAss + ",";
  // (the panel's part of the picture beside what the words and the card are burnt into, their own 1080 x 1080)
  if (s.panel) {
    const std::string h = std::to_string(L.H), own = std::to_string(L.W) + ":" + h + ":0:0", beside = std::to_string(s.panel) + ":" + h + ":" + std::to_string(L.W) + ":0";
    vf = "split[a][b];[a]crop=" + own + (vf.empty() ? "" : "," + vf.substr(0, vf.size() - 1)) + "[l];[b]crop=" + beside + "[r];[l][r]hstack,";
  }
  if (!labelAss.empty()) vf += "ass=" + labelAss + ",";
  vf += "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p";
  const std::string size = std::to_string(width) + "x" + std::to_string(L.H), rate = std::to_string(fps);
  // (A fragmented MP4: an empty index first, then a fragment about every 2 s, so the video can be watched while it is
  // still being made, mpv FILE.mp4 playing as far as it is written; a finished file plays and seeks as any other.
  // PJ_MP4_FASTSTART=1: one index moved to the front at the end, as before 2026-12-14, unplayable until done.)
  static const bool kFastStart = knob("PJ_MP4_FASTSTART", 0) > 0;
  const char* movflags = kFastStart ? "+faststart" : "frag_keyframe+empty_moov+default_base_moof";
  const char* fragDur = kFastStart ? "0" : "2000000";
  const char* const asked = std::getenv("PJ_THREADS");
  const std::string coders = asked && std::atoi(asked) > 0 ? std::to_string(std::atoi(asked)) : "0";  // (0: as many as it likes)
  const char* args[] = {"ffmpeg", "-y", "-nostdin", "-hide_banner", "-loglevel", "error",
                        "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", size.c_str(), "-framerate", rate.c_str(), "-i", "pipe:0",
                        "-i", wav.c_str(), "-vf", vf.c_str(),
                        "-threads", coders.c_str(), "-c:v", "libx264", "-preset", "medium", "-crf", "18", "-tune", "animation",
                        "-colorspace", "bt709", "-color_primaries", "bt709", "-color_trc", "bt709",
                        "-c:a", "aac", "-b:a", "320k", "-ar", "48000",
                        "-shortest", "-movflags", movflags, "-frag_duration", fragDur, mp4.c_str(), nullptr};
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
  const char* const few = std::getenv("PJ_THREADS");  // (as the rendering's own pool: src/parallel.h)
  const int threads = std::clamp(few && std::atoi(few) > 0 ? std::atoi(few) : int(std::thread::hardware_concurrency()), 1, 32);
  const size_t bytes = size_t(width) * L.H * 3;
  std::vector<std::vector<uint8_t>> batch(size_t(threads) * 2, std::vector<uint8_t>(bytes));
  std::fprintf(stderr, "-out_mp4: %zu keyboard notes, keys %d..%d, %ld frames at %d fps (%s; %s)\n", s.notes.size(), L.lo, L.hi, frames, fps, s.th->name, how.c_str());
  if (!bandHow.empty()) std::fprintf(stderr, "-out_mp4: %s\n", bandHow.c_str());
  if (!s.struck.empty()) {
    std::string names;
    for (const auto& w : s.struck) names += (names.empty() ? "" : ", ") + w->name();
    std::fprintf(stderr, "-out_mp4: the percussion and the harp: %s\n", names.c_str());
  }
  if (!s.held.empty()) {
    std::string names;
    for (const auto& w : s.held) names += (names.empty() ? "" : ", ") + w->name();
    std::fprintf(stderr, "-out_mp4: held, hung, squeezed or sung: %s\n", names.c_str());
  }
  if (!s.plucked.empty()) {
    std::string names;
    for (const auto& w : s.plucked) names += (names.empty() ? "" : ", ") + w->name();
    std::fprintf(stderr, "-out_mp4: the plucked strings: %s\n", names.c_str());
  }
  if (!s.strings.empty()) {
    std::string names;
    for (const auto& w : s.strings) names += (names.empty() ? "" : ", ") + w->name();
    std::fprintf(stderr, "-out_mp4: the bowed strings: %s\n", names.c_str());
  }
  if (!s.winds.empty()) {
    std::string names;
    for (const auto& w : s.winds) names += (names.empty() ? "" : ", ") + w->name() + (w->still() ? " (still)" : "");
    std::fprintf(stderr, "-out_mp4: the woodwinds: %s\n", names.c_str());
  }
  bool ok = true;
  for (long f0 = 0; f0 < frames && ok; f0 += long(batch.size())) {
    const long nb = std::min(long(batch.size()), frames - f0);
    std::atomic<long> next{0};
    std::vector<std::thread> pool;
    for (int w = 0; w < threads; ++w)
      pool.emplace_back([&] {
        Canvas cv(width, L.H);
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
  if (!labelAss.empty()) unlink(labelAss.c_str());
  if (ok && WIFEXITED(status) && WEXITSTATUS(status) == 0) {
    std::fprintf(stderr, "wrote %s\n", mp4.c_str());
    return true;
  }
  if (WIFEXITED(status) && WEXITSTATUS(status) == 127) std::fprintf(stderr, "-out_mp4: ffmpeg not found; the sound is in %s\n", wav.c_str());
  else std::fprintf(stderr, "-out_mp4: ffmpeg failed; the sound is in %s\n", wav.c_str());
  return false;
}

}  // namespace pajupilli
