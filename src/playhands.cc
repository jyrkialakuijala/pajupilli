// A step of playing a file (src/midifile.cc playMidiFile, src/playsong.h): the players' hands: piano strikes, riffs,
// jazz guitar, banjo, bass ornaments, bowed chords, picking; the file's sends.
#include "playsong.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "banjoplan.h"
#include "bassplan.h"
#include "basstune.h"
#include "director.h"
#include "ebass.h"
#include "fingering.h"
#include "guitarfit.h"
#include "guitarinst.h"
#include "handplan.h"
#include "instrument.h"
#include "knob.h"
#include "pianoinst.h"
#include "pianostrike.h"
#include "popmode.h"
#include "rng.h"

namespace pajupilli {
namespace playsong {

void planHands(PlaySong& play) {
  auto& room = play.room;
  auto& song = play.song;
  auto& parts = play.parts;
  auto& jazzBand = play.jazzBand;
  auto& dir = play.dir;
  auto& jazzTime = play.jazzTime;
  auto& jazzClock = play.jazzClock;
  auto& jazzLag = play.jazzLag;
  auto& bassChannel = play.bassChannel;
  auto& latinPiece = play.latinPiece;
  auto& bassPocketed = play.bassPocketed;
  auto& bassMannered = play.bassMannered;
  auto& riffHits = play.riffHits;
  auto& riffHeard = play.riffHeard;
  auto& stringBand = play.stringBand;
  auto& bluegrass = play.bluegrass;
  auto& freePlan = play.freePlan;
  auto& guitarTunings = play.guitarTunings;
  auto& bassTunings = play.bassTunings;
  auto& riffPlans = play.riffPlans;
  auto& guitarPlaces = play.guitarPlaces;
  auto& jazzPlans = play.jazzPlans;
  auto& banjoSlurs = play.banjoSlurs;
  auto& bassOrns = play.bassOrns;
  auto& bassLines = play.bassLines;
  auto& bluesRead = play.bluesRead;
  auto& handPlans = play.handPlans;
  auto& drumRoom = play.drumRoom;
  auto& drumsBack = play.drumsBack;
  auto& fileWet = play.fileWet;
  auto& fileChorus = play.fileChorus;
  auto bassTuningOf = [&](int id) { auto it = bassTunings.find(id); return it == bassTunings.end() ? BassTuning() : it->second; };
  auto tuningOf = [&](int id) { auto it = guitarTunings.find(id); return it == guitarTunings.end() ? GuitarTuning() : it->second; };
  // The grand's strike place in its middle register (src/pianostrike.h, GrandPiano.md 10): the director's, once for the piece by
  // its key and mode (PJ_PIANO_STRIKEMODE), or note by note by the roughness (PJ_PIANO_STRIKENOTE); both off: as before.
  {
    static const bool kMode = knob("PJ_PIANO_STRIKEMODE", 0) != 0, kNote = knob("PJ_PIANO_STRIKENOTE", 0) != 0;
    bool grand = false;
    for (auto& [id, p] : parts) grand = grand || (id / 128 != 9 && std::strcmp(p.inst->name, "grand-piano") == 0);
    if (grand && (kMode || kNote)) {
      std::vector<StrikeNote> all;
      std::map<int, size_t> on;
      int pr[16] = {};
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (e.status >= 0xf0) continue;
        if (kind == 0xc0) pr[ch] = e.a;
        if (ch == 9 || (kind != 0x90 && kind != 0x80) || e.skip) continue;
        if (auto it = on.find(ch * 128 + e.a); it != on.end()) {
          all[it->second].off = e.t;
          on.erase(it);
        }
        if (kind == 0x90 && e.b > 0) {
          on[ch * 128 + e.a] = all.size();
          all.push_back({e.t, e.t + 0.25, long(e.tick), e.a, e.b, ch * 128 + pr[ch]});
        }
      }
      double base = strikeMidOwn() > 0 ? strikeMidOwn() : 8;  // (PJ_PIANO_MIDSTRIKE or 1/8, held to the range)
      if (kMode) {
        const PieceStrike ps = choosePieceStrike(all);
        std::fprintf(stderr, "  grand piano's strike place (by the key): %s\n", ps.why.c_str());
        // (1/8 by the key is "the grand's own": with the Steinway D's places, PJ_PIANO_STRIKETABLE, those stay)
        if (ps.n > 0 && !(ps.n == 8 && strikeTableOn() && strikeClamp(8) == 8)) setPianoPieceStrike(base = strikeClamp(ps.n));
      }
      if (kNote) {
        std::vector<double> qs;
        for (const Song::Tempo& x : song.tempo) qs.push_back(x.len);
        std::sort(qs.begin(), qs.end());
        const bool style = !jazzPiece() && !ampedPiece();
        const auto t0 = std::chrono::steady_clock::now();
        for (auto& [id, p] : parts) {
          if (id / 128 == 9 || std::strcmp(p.inst->name, "grand-piano") != 0) continue;
          NoteStrikes ns = planNoteStrikes(all, id, base, style, qs.empty() ? 0.5 : qs[qs.size() / 2]);
          std::fprintf(stderr, "  piano   %2d: the strike place note by note: %s\n", id / 128 + 1, ns.summary.c_str());
          p.strikes = std::move(ns.at);
          p.strikeWhy = std::move(ns.why);
        }
        std::fprintf(stderr, "  (the strike places planned in %.0f ms)\n", 1e3 * std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
      }
    }
    if (knob("PJ_PIANO_STRIKECHOOSEONLY", 0) > 0) std::exit(0);  // (the choice alone, for surveys)
  }
  // An overdriven or distortion guitar's part read for a riff (src/riffplan.h): bare fingers into the
  // cocked wah, or the pick and the stack.
  for (auto& [id, p] : parts) {
    const PlanTuning tunedRiff(tuningOf(id));
    const bool od = std::strcmp(p.inst->name, "overdriven-guitar") == 0, dist = std::strcmp(p.inst->name, "distortion-guitar") == 0;
    if ((!od && !dist) || id / 128 == 9) continue;
    const int ch = id / 128, prog = id % 128;
    auto beatAt = [&](double t) {
      if (song.tempo.empty()) return t / 0.5;
      size_t k = 0;
      while (k + 1 < song.tempo.size() && song.tempo[k + 1].t <= t) ++k;
      return song.tempo[k].beat + (t - song.tempo[k].t) / song.tempo[k].len;
    };
    int pr = 0;
    std::vector<RiffNote> notes;
    std::vector<double> quarters;
    std::map<int, size_t> on;
    for (const Event& e : song.ev) {
      const int kind = e.status & 0xf0;
      if ((e.status & 15) != ch) continue;
      if (kind == 0xc0) pr = e.a;
      if (kind == 0x90 && e.b > 0) {
        if (pr != prog) continue;
        on[e.a] = notes.size();
        const double b = beatAt(e.t);
        notes.push_back({e.t, e.t + 0.2, b, b + 0.4, e.a, e.b});
      } else if (kind == 0x80 || kind == 0x90) {
        auto it = on.find(e.a);
        if (it != on.end()) {
          notes[it->second].off = e.t;
          notes[it->second].offBeat = beatAt(e.t);
          on.erase(it);
        }
      }
    }
    for (const Song::Tempo& x : song.tempo) quarters.push_back(x.len);
    if (notes.empty() || quarters.empty()) continue;
    std::nth_element(quarters.begin(), quarters.begin() + quarters.size() / 2, quarters.end());
    std::vector<RiffBand> band;
    // (A channel doubling the part, most of its notes the part's own at its own time, is not the band.)
    int all[16] = {}, same[16] = {};
    for (const RiffHeard& h : riffHeard) {
      if (h.ch == ch) continue;
      ++all[h.ch];
      auto it = std::lower_bound(notes.begin(), notes.end(), h.n.t - 0.03, [](const RiffNote& n, double v) { return n.t < v; });
      for (; it != notes.end() && it->t < h.n.t + 0.03; ++it)
        if (it->key == h.n.key) { ++same[h.ch]; break; }
    }
    for (const RiffHeard& h : riffHeard)
      if (h.ch != ch && 2 * same[h.ch] < all[h.ch]) band.push_back(h.n);
    RiffPlan plan = planRiff(notes, riffHits, quarters[quarters.size() / 2], jazzPiece(), song.tonic, band);
    if (!plan.summary.empty()) std::fprintf(stderr, "  guitar  %2d: %s\n", ch + 1, plan.summary.c_str());
    if (plan.riff) riffPlans[id] = std::move(plan);
  }
  // A part written for another instrument, laid out on a guitar (src/guitarfit.h): what is left out, what is let go early.
  for (auto& [id, p] : parts) {
    const PlanTuning tunedFit(tuningOf(id));
    static const bool kFit = knob("PJ_FIT", 1) > 0;
    if (!kFit || gReinstrument.empty() || id / 128 == 9 || !guitarInstrument(*p.inst) || guitarHarmonics(*p.inst) || !reinstrumented(id % 128, p.inst)) continue;
    const int ch = id / 128, prog = id % 128;
    int pr = 0;
    std::vector<FitNote> notes;
    std::vector<std::pair<size_t, size_t>> where;
    std::map<int, size_t> on;
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int kind = e.status & 0xf0;
      if ((e.status & 15) != ch) continue;
      if (kind == 0xc0) pr = e.a;
      if (kind == 0x90 && e.b > 0) {
        if (pr != prog || e.skip) continue;
        on[e.a] = notes.size();
        notes.push_back({e.t, e.t + 0.2, e.a, e.b});
        where.push_back({i, size_t(-1)});
      } else if (kind == 0x80 || kind == 0x90) {
        auto it = on.find(e.a);
        if (it != on.end()) {
          notes[it->second].off = e.t;
          where[it->second].second = i;
          on.erase(it);
        }
      }
    }
    if (notes.empty()) continue;
    // (White-key glissandi: gone over to one finger's glide; their other keys left out.)
    struct Added { double t, off; int key, vel; };
    std::vector<Added> added;
    std::vector<std::pair<double, std::pair<int, std::pair<double, double>>>> glides;  // (t, key, to, secs)
    bool moved = false;
    {
      const GuitarSpec spec = retuned(guitarSpec(*p.inst), tuningOf(id));
      const OpenStrings kOpenKey;
      const std::vector<FitGliss> gl = findGlissandi(notes, spec);
      std::vector<char> gone(notes.size(), 0);
      std::vector<FitNote> more;
      for (const FitGliss& g : gl) {
        for (size_t k = 1; k + 1 < g.notes.size(); ++k) gone[size_t(g.notes[k])] = 1;
        const int a = g.notes.front(), b = g.notes.back();
        // (A first key over the top fret rings until the glide begins.)
        if (!g.first) {
          notes[a].off = std::max(notes[a].off, g.parts[0].t);
          if (where[a].second != size_t(-1)) { song.ev[where[a].second].t = notes[a].off; moved = true; }
        }
        const double endOff = notes[b].off;
        const int lastString = g.parts.back().string;
        // (The last key: picked again if it is held, else only arrived at.)
        const bool land = g.last && endOff - notes[b].t <= 0.3;
        if (land) gone[size_t(b)] = 1;
        else if (g.last) notes[b].string = lastString;
        for (size_t k = 0; k < g.parts.size(); ++k) {
          const FitGliss::Part& q = g.parts[k];
          const double off = k + 1 == g.parts.size() && land ? std::max(endOff, q.off + 0.05) : q.off;
          if (k == 0 && g.first) {
            notes[a].off = off;
            notes[a].string = q.string;
            if (where[a].second != size_t(-1)) { song.ev[where[a].second].t = off; moved = true; }
          } else {
            more.push_back({q.t, off, q.from, q.vel, q.string});
            added.push_back({q.t, off, q.from, k ? std::max(1, int(0.8 * q.vel)) : q.vel});
          }
          glides.push_back({q.t, {q.from, {double(q.to - kOpenKey[q.string]), std::max(0.04, q.off - q.t)}}});
        }
      }
      if (!gl.empty()) {
        std::fprintf(stderr, "  %s %2d: %zu white-key glissandi glided down the neck\n", p.inst->name, ch + 1, gl.size());
        std::vector<std::pair<FitNote, std::pair<size_t, size_t>>> all;
        for (size_t j = 0; j < notes.size(); ++j) {
          if (gone[j]) {
            song.ev[where[j].first].skip = true;
            if (where[j].second != size_t(-1)) song.ev[where[j].second].skip = true;
          } else all.push_back({notes[j], where[j]});
        }
        for (const FitNote& n : more) all.push_back({n, {size_t(-1), size_t(-1)}});
        std::stable_sort(all.begin(), all.end(), [](const auto& x, const auto& y) { return x.first.t < y.first.t; });
        notes.clear();
        where.clear();
        for (const auto& x : all) { notes.push_back(x.first); where.push_back(x.second); }
      }
    }
    std::string said;
    std::vector<FitPlace> places = fitGuitar(notes, retuned(guitarSpec(*p.inst), tuningOf(id)), &said);
    for (const auto& g : glides)
      for (FitPlace& q : places)
        if (q.key == g.second.first && std::fabs(q.t - g.first) < 1e-6 && q.string >= 0) { q.glideTo = g.second.second.first; q.glideSecs = g.second.second.second; }
    for (size_t j = 0; j < places.size(); ++j) {
      if (where[j].first == size_t(-1)) continue;  // (a glide's own note)
      if (places[j].string < 0) song.ev[where[j].first].skip = true;
      else if (places[j].cut > 0 && where[j].second != size_t(-1) && places[j].cut < song.ev[where[j].second].t) {
        song.ev[where[j].second].t = std::max(places[j].cut - 0.005, notes[j].t + 0.02);
        moved = true;
      }
    }
    for (const Added& x : added) {
      Event e{x.t, 0, uint8_t(0x90 | ch), uint8_t(x.key), uint8_t(x.vel)};
      song.ev.push_back(e);
      e.t = x.off;
      e.status = uint8_t(0x80 | ch);
      e.b = 0;
      song.ev.push_back(e);
      moved = true;
    }
    if (moved) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
    std::fprintf(stderr, "  %s %2d: %s\n", p.inst->name, ch + 1, said.c_str());
    guitarPlaces[id] = std::move(places);
  }
  // The jazz guitarist's reading of its part (src/jazzplan.h): its moves and added notes into the events,
  // its touch to the player.
  for (auto& [id, p] : parts) {
    // (The other guitarists: the joins and the pick's way alone, lineManner(); not the riff's, which has its own plan.)
    const bool jazzGuitar = std::strcmp(p.inst->name, "jazz-guitar") == 0;
    if ((!jazzGuitar && (!guitarInstrument(*p.inst) || guitarHarmonics(*p.inst) || riffPlans.count(id) || knob("PJ_GUITAR_JOINS", 1) <= 0)) || id / 128 == 9 || song.tempo.empty()) continue;
    const int ch = id / 128, prog = id % 128;
    auto beatAt = [&](double t) {
      size_t k = 0;
      while (k + 1 < song.tempo.size() && song.tempo[k + 1].t <= t) ++k;
      return song.tempo[k].beat + (t - song.tempo[k].t) / song.tempo[k].len;
    };
    int pr = 0;
    std::vector<JazzNote> notes;
    std::vector<std::pair<size_t, size_t>> where;  // (each note's events: on, off)
    std::map<int, size_t> on;
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int kind = e.status & 0xf0;
      if ((e.status & 15) != ch) continue;
      if (kind == 0xc0) pr = e.a;
      if (kind == 0x90 && e.b > 0) {
        if (pr != prog || e.skip) continue;
        on[e.a] = notes.size();
        // (The beat as written: what the swing and the pocket moved is still on the grid.)
        const double b = e.tick > 0 && song.div > 0 ? double(e.tick) / song.div : beatAt(e.t);
        const auto lag = jazzLag.find({ch, e.tick});
        notes.push_back({e.t, e.t + 0.2, b, b + 0.4, e.a, e.b, lag != jazzLag.end() ? lag->second : 0.0});
        where.push_back({i, size_t(-1)});
      } else if (kind == 0x80 || kind == 0x90) {
        auto it = on.find(e.a);
        if (it != on.end()) {
          notes[it->second].off = e.t;
          notes[it->second].offBeat = beatAt(e.t);
          where[it->second].second = i;
          on.erase(it);
        }
      }
    }
    if (notes.empty()) continue;
    std::vector<double> quarters;
    for (const Song::Tempo& x : song.tempo) quarters.push_back(x.len);
    std::nth_element(quarters.begin(), quarters.begin() + quarters.size() / 2, quarters.end());
    std::vector<RiffBand> band;
    for (const RiffHeard& h : riffHeard)
      if (h.ch != ch) band.push_back(h.n);
    const double barBeats = song.barTicks > 0 && song.div > 0 ? std::max(1.0, double(song.barTicks) / song.div) : 4.0;
    JazzTime clock = jazzClock;
    clock.scale = latinPiece ? 0.3 : 1.0;
    {
      int pp[16] = {};
      for (const Event& e : song.ev) {
        const int c = e.status & 15;
        if ((e.status & 0xf0) == 0xc0) pp[c] = e.a;
        if ((e.status & 0xf0) != 0x90 || e.b == 0 || e.skip) continue;
        const double b = beatAt(e.t);
        if (c == 9) clock.drums.push_back({e.t, b, e.a, e.b});
        else if (c != ch && (c == bassChannel || (pp[c] >= 32 && pp[c] <= 39)) && !e.dead && !e.thump) clock.basses.push_back({e.t, b, e.a, e.b});
      }
    }
    JazzManner manner = jazzGuitar ? JazzManner{} : lineManner(p.inst->name);
    if (!jazzGuitar) manner.free = freePlan;
    const PlanTuning tunedJazz(tuningOf(id));
    const JazzPlan plan = planJazzGuitar(notes, band, quarters[quarters.size() / 2], barBeats, song.tonic, !jazzGuitar || jazzPiece() || jazzTime || jazzBand, 20 - tuningOf(id).capo, clock,
                                          manner);
    if (!plan.on) continue;
    std::fprintf(stderr, "  guitar  %2d: %s: %s\n", ch + 1, jazzGuitar ? "the jazz guitarist" : p.inst->name, plan.summary.c_str());
    for (const JazzMove& m : plan.moves)
      for (size_t j = 0; j < notes.size(); ++j)
        if (notes[j].key == m.key && notes[j].t == m.t) {
          // (A key struck again: never before it was let go, never past its own release.)
          const double off = where[j].second == size_t(-1) ? 1e18 : notes[j].off;
          if (off > notes[j].t + 0.005) song.ev[where[j].first].t = std::clamp(m.t + m.dt, 0.0, std::max(notes[j].t, off - 0.02));
          if (m.len > 0 && where[j].second != size_t(-1)) {
            Event& o = song.ev[where[j].second];
            o.t = std::clamp(song.ev[where[j].first].t + m.len, song.ev[where[j].first].t + 0.03, o.t);
          }
          for (size_t k = j; k-- > 0 && notes[j].t - notes[k].t < 4;)
            if (notes[k].key == m.key) {
              if (where[k].second != size_t(-1)) song.ev[where[k].second].t = std::min(song.ev[where[k].second].t, song.ev[where[j].first].t - 0.002);
              break;
            }
        }
    for (const JazzDrop& d : plan.drops)
      for (size_t j = 0; j < notes.size(); ++j)
        if (notes[j].key == d.key && notes[j].t == d.t) song.ev[where[j].first].skip = true;
    for (const JazzAdd& a : plan.adds) {
      Event e{a.t, 0, uint8_t(0x90 | ch), uint8_t(a.key), uint8_t(a.vel)};
      if (a.t < 0) continue;
      song.ev.push_back(e);
      e.t = a.off;
      e.status = uint8_t(0x80 | ch);
      e.b = 0;
      song.ev.push_back(e);
    }
    if (!plan.moves.empty() || !plan.adds.empty())
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
    jazzPlans[id] = plan;
  }
  // The banjo's phrases, freer at their extremes (the owner, 2026-12-01: "the last note of the phrase could be delayed
  // more by 5-10 ms, and the first 10 ms earlier"). A phrase: four strokes or more, up to a silence of half a
  // beat, or, after two bars, a stroke half as long again as its usual ones. The first stroke PJ_BANJO_EARLY ms
  // early, the last PJ_BANJO_LATE .. twice that late (the most before a silence); their neighbours lean 0.3 as far.
  // A part on the grid only: one played in has its own phrasing. PJ_BANJO_PHRASE scales it (0: none).
  const double banjoPhrase = knob("PJ_BANJO_PHRASE", 1);
  for (auto& [id, p] : parts) {
    if (id / 128 == 9 || (popPiece() && !stringBand) || (banjoPhrase <= 0 && knob("PJ_BANJO_TIME", 1) <= 0 && knob("PJ_BANJO_SLUR", 1) <= 0) || song.div <= 0 || std::strcmp(p.inst->name, "banjo") != 0) continue;
    const int ch = id / 128, prog = id % 128;
    struct Stroke { double b, end; std::vector<std::pair<size_t, size_t>> ev; };
    std::vector<Stroke> st;
    std::map<int, std::pair<size_t, size_t>> on;  // (key -> the stroke, its note)
    int pr = 0, grid = 0, notes = 0;
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int kind = e.status & 0xf0;
      if (e.status >= 0xf0 || (e.status & 15) != ch) continue;
      if (kind == 0xc0) pr = e.a;
      if (kind == 0x90 && e.b > 0) {
        if (pr != prog || e.skip) continue;
        const double b = double(e.tick) / song.div;
        ++notes;
        grid += std::fabs(b * 12 - std::round(b * 12)) < 0.13 || std::fabs(b * 16 - std::round(b * 16)) < 0.17;
        if (st.empty() || b - st.back().b > 0.06) st.push_back({b, b, {}});
        st.back().ev.push_back({i, size_t(-1)});
        on[e.a] = {st.size() - 1, st.back().ev.size() - 1};
      } else if (kind == 0x80 || kind == 0x90) {
        auto it = on.find(e.a);
        if (it == on.end()) continue;
        Stroke& x = st[it->second.first];
        x.ev[it->second.second].second = i;
        x.end = std::max(x.end, double(e.tick) / song.div);
        on.erase(it);
      }
    }
    if (st.size() < 4 || grid < 0.8 * notes) continue;
    const double bar = song.barTicks > 0 ? std::max(1.0, double(song.barTicks) / song.div) : 4.0;
    std::vector<BanjoStroke> bs;
    for (const Stroke& x : st) {
      BanjoStroke y{x.b, x.end, 0.5, {}};
      size_t q = 0;
      while (q + 1 < song.tempo.size() && song.tempo[q + 1].beat <= x.b) ++q;
      if (!song.tempo.empty()) y.spb = song.tempo[q].len;
      for (const auto& nv : x.ev) y.keys.push_back(song.ev[nv.first].a);
      std::sort(y.keys.begin(), y.keys.end());
      y.vel = 0;
      for (const auto& nv : x.ev) y.vel = std::max(y.vel, int(song.ev[nv.first].b));
      bs.push_back(y);
    }
    const BanjoPlan bplan = planBanjo(bs, bar, freePlan, ch, stringBand && !jazzPiece(), stringBand);
    const std::vector<double>& dt = bplan.dt;
    const int phrases = bplan.phrases;
    for (size_t k = 0; k < st.size(); ++k) {
      if (dt[k] == 0) continue;
      for (auto& [n, o] : st[k].ev) {
        Event& e = song.ev[n];
        const double was = e.t;
        e.t = std::max(0.0, was + dt[k]);
        if (o == size_t(-1)) continue;
        // (A later last stroke is as long as it was, but a key struck again at once is let go first.)
        if (dt[k] > 0) song.ev[o].t += dt[k];
        song.ev[o].t = std::max(song.ev[o].t, e.t + 0.02);
      }
    }
    // (A key struck again: let go before it.)
    for (size_t k = 0; k < st.size(); ++k)
      for (auto& [n, o] : st[k].ev) {
        if (o == size_t(-1)) continue;
        for (size_t q = k + 1; q < st.size() && st[q].b < st[k].end + 0.2; ++q)
          for (auto& [n2, o2] : st[q].ev)
            if (song.ev[n2].a == song.ev[n].a && song.ev[o].t > song.ev[n2].t - 0.002)
              song.ev[o].t = std::max(song.ev[n].t + 0.005, song.ev[n2].t - 0.002);
      }
    for (size_t k = 0; k < st.size(); ++k) {
      BanjoSlur q = bplan.slurs.empty() ? BanjoSlur{} : bplan.slurs[k];
      if (q.string < 0 || st[k].ev.size() != 1) continue;
      q.t = song.ev[st[k].ev[0].first].t;
      banjoSlurs[id].push_back(q);
    }
    if (phrases > 0 || !banjoSlurs[id].empty() || std::any_of(dt.begin(), dt.end(), [](double x) { return x != 0; })) {
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
      std::fprintf(stderr, "  banjo   %2d: %s\n", ch + 1, bplan.summary.c_str());
    }
  }
  // The clavi's key repeated with no gap: let go 15 ms before its next stroke (30 % of the time between them at most), the
  // tangent off the string as the new one comes, which so sounds on its beat (src/clavi.cc noteOn).
  for (auto& [id, p] : parts) {
    if (id / 128 == 9 || std::strncmp(p.inst->name, "clavi", 5) != 0) continue;
    std::map<int, std::pair<size_t, size_t>> last;  // (a key's last note-on and its end)
    bool moved = false;
    int pg = 0;
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int kind = e.status & 0xf0;
      if (e.status >= 0xf0 || (e.status & 15) != id / 128) continue;
      if (kind == 0xc0) pg = e.a;
      if (pg != id % 128 || (kind != 0x90 && kind != 0x80)) continue;
      auto l = last.find(e.a);
      if (kind == 0x90 && e.b > 0) {
        if (e.skip) continue;
        if (l != last.end() && l->second.second != size_t(-1)) {
          const double from = song.ev[l->second.first].t, latest = e.t - std::min(0.015, 0.3 * (e.t - from));
          if (Event& off = song.ev[l->second.second]; off.t > latest) off.t = latest, moved = true;
        }
        last[e.a] = {i, size_t(-1)};
      } else if (l != last.end()) {
        l->second.second = i;
      }
    }
    if (moved) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
  }
  // The bassist's left hand (src/bassplan.h): jazz or a blues, by the piece.
  if (knob("PJ_BASS_ORN", 1) > 0 && song.div > 0 && !song.tempo.empty())
    for (auto& [id, p] : parts) {
      const bool upright = std::strcmp(p.inst->name, "double-bass") == 0, electric = std::strcmp(p.inst->name, "electric-bass") == 0 || std::strcmp(p.inst->name, "pick-bass") == 0;
      // (a fretless or a slap bass: heard for the blues, its left hand its own)
      const bool readOnly = std::strcmp(p.inst->name, "fretless-bass") == 0 || slapBassInstrument(*p.inst) > 0;
      if (id / 128 == 9 || (!upright && !electric && !readOnly)) continue;
      const int ch = id / 128, prog = id % 128;
      std::vector<BassOrnNote> bn;
      std::vector<std::pair<size_t, size_t>> at;
      std::vector<BassOrnBand> band;
      std::map<int, size_t> on, bandOn;
      int pg[16] = {};
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        const int c = e.status & 15, kind = e.status & 0xf0;
        if (e.status >= 0xf0) continue;
        if (kind == 0xc0) pg[c] = e.a;
        if (c == 9 || (kind != 0x90 && kind != 0x80)) continue;
        if (c == ch && pg[c] == prog) {
          if (kind == 0x90 && e.b > 0 && !e.skip) {
            on[e.a] = bn.size();
            bn.push_back({e.t, e.t + 0.3, double(e.tick) / song.div, e.a, e.b, e.dead || e.thump});
            at.push_back({i, size_t(-1)});
          } else if (auto o = on.find(e.a); o != on.end() && (kind == 0x80 || e.b == 0)) {
            bn[o->second].off = e.t;
            at[o->second].second = i;
            on.erase(o);
          }
        } else if (c != ch) {
          if (kind == 0x90 && e.b > 0 && !e.skip) {
            bandOn[c * 128 + e.a] = band.size();
            band.push_back({e.t, e.t + 0.3, e.a});
          } else if (auto o = bandOn.find(c * 128 + e.a); o != bandOn.end() && (kind == 0x80 || e.b == 0)) {
            band[o->second].off = e.t;
            bandOn.erase(o);
          }
        }
      }
      if (bn.size() < 8) continue;
      std::vector<double> quarters;
      for (const Song::Tempo& x : song.tempo) quarters.push_back(x.len);
      std::nth_element(quarters.begin(), quarters.begin() + quarters.size() / 2, quarters.end());
      const double q = quarters[quarters.size() / 2], bar = song.barTicks > 0 ? std::max(1.0, double(song.barTicks) / song.div) : 4.0;
      std::string why;
      const bool blues = readsBlues(bn, band, bar, &why);
      bluesRead = bluesRead || blues;
      static const bool kLatinOrn = knob("PJ_BASS_ORN_LATIN", 0) > 0;  // (1: the swing school's left hand in Latin jazz too, as before)
      const int style = knob("PJ_BASS_ORN_STYLE", -1) >= 0 ? int(knob("PJ_BASS_ORN_STYLE", -1)) : blues ? 2 : (jazzPiece() || jazzBand) && !(latinPiece && !kLatinOrn) ? 1 : 0;  // (PJ_BASS_ORN_STYLE: tests, 0 .. 2)
      if (style == 0 || readOnly) continue;
      const PlanBassTuning tuned(electric ? bassTuningOf(id) : BassTuning());
      // (a second bass doubling a line already planned: the same draws, the same ornaments)
      int seed = ch;
      for (const auto& [ch2, line] : bassLines) {
        size_t same = 0, k2 = 0;
        for (const BassOrnNote& x : bn) {
          while (k2 < line.size() && line[k2].beat < x.beat - 0.02) ++k2;
          same += k2 < line.size() && std::fabs(line[k2].beat - x.beat) <= 0.02 && (line[k2].key - x.key) % 12 == 0;
        }
        if (same >= 0.9 * std::max(bn.size(), line.size())) { seed = ch2; break; }
      }
      if (seed == ch) bassLines.push_back({ch, bn});
      BassOrnPlan plan = planBassOrn(bn, band, q, bar, style, electric, seed);
      // (its lean and its lengths where the pocket and the manner have not set them already. PJ_BASS_BLUESBACK 1: on top, as before)
      static const bool kOnTop = knob("PJ_BASS_BLUESBACK", 0) > 0;
      if (bassPocketed && !kOnTop) plan.back = 0;
      if (bassMannered && !kOnTop) std::fill(plan.shorten.begin(), plan.shorten.end(), 1.0);
      if (plan.orn.empty() && !plan.blues) continue;
      if (plan.summary.empty()) continue;
      std::fprintf(stderr, "  bass    %2d: %s (%s)\n", ch + 1, plan.summary.c_str(), why.c_str());
      bool moved = false;
      for (size_t k = 0; k < bn.size(); ++k) {
        Event& on2 = song.ev[at[k].first];
        if (plan.back > 0 && !bn[k].dead) { on2.t += plan.back; moved = true; }
        if (at[k].second == size_t(-1)) continue;
        Event& off = song.ev[at[k].second];
        if (plan.shorten[k] < 1) { off.t = bn[k].t + plan.back + plan.shorten[k] * (bn[k].off - bn[k].t); moved = true; }
        else if (plan.back > 0 && !bn[k].dead) off.t += plan.back;
      }
      // (a slur: the note before sounds on until the finger has moved)
      for (const BassOrn& o : plan.orn)
        if (o.kind == BassOrn::kSlur)
          for (size_t k = 1; k < bn.size(); ++k)
            if (bn[k].t == o.t && bn[k].key == o.key && at[k - 1].second != size_t(-1)) {
              Event& off = song.ev[at[k - 1].second];
              if (off.t < o.t + plan.back + 0.004) { off.t = o.t + plan.back + 0.004; moved = true; }
            }
      for (BassOrn o : plan.orn) { o.t += plan.back; bassOrns[id].push_back(o); }
      if (moved) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
    }
  // A solo bowed program's part (violin, viola, cello, contrabass, fiddle): one instrument, a few
  // players or a section, the director's decision from the part (src/director.h bowedVoices;
  // research/solo_or_section.md); one instrument's chords played as its player plays them
  // (planBowedChords: double stops, broken chords, notes moved or left out). A part with no notes
  // together is played as before.
  {
    auto bowedSolo = [](const Instrument* in) {
      const std::string n = in->name;
      return n == "violin" || n == "viola" || n == "cello" || n == "contrabass" || n == "fiddle";
    };
    int bowedParts = 0, otherParts = 0, orchWinds = 0, violinParts = 0;
    bool ensemblePart = false, heavy = false;
    for (auto& [id, p] : parts) {
      if (id / 128 == 9) continue;
      const std::string n = p.inst->name;
      if (bowedSolo(p.inst)) ++bowedParts;
      else ++otherParts;
      violinParts += n == "violin";
      if (n == "strings" || n == "slow-strings" || n == "tremolo-strings" || n == "pizzicato-strings") ensemblePart = true;
      if (p.inst->kind == Kind::kFlute || p.inst->reed() || p.inst->lip() || n == "timpani" || n == "harp") ++orchWinds;
      heavy |= n == "timpani" || n == "trumpet" || n == "muted-trumpet" || n == "trombone" || n == "tuba";
    }
    gOrchestralPiece = orchWinds >= 2 && !jazzPiece() && !jazzBand && !popPiece();
    gOrchestraFile = orchWinds >= 2 && (bowedParts >= 2 || ensemblePart) && !jazzPiece() && !jazzBand && !popPiece();
    // (each bowed part's track name and notes, for its siblings on the same instrument: bowedVoices's soloist)
    std::map<int, std::pair<std::string, int>> bowedNames;
    for (auto& [id, p] : parts) {
      if (id / 128 == 9 || !bowedSolo(p.inst)) continue;
      int pg[16] = {}, n = 0;
      std::map<int, int> tracks;
      for (const Event& e : song.ev) {
        if (e.status >= 0xf0) continue;
        const int c = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pg[c] = e.a;
        if (c == id / 128 && pg[c] == id % 128 && kind == 0x90 && e.b > 0 && !e.skip) ++n, ++tracks[e.track];
      }
      int tr = -1, most = 0;
      for (auto& [t, k] : tracks)
        if (k > most) { most = k; tr = t; }
      bowedNames[id] = {tr >= 0 && tr < int(song.trackName.size()) ? song.trackName[tr] : std::string(), n};
    }
    for (auto& [id, p] : parts) {
      if (id / 128 == 9 || !bowedSolo(p.inst)) continue;
      const int ch = id / 128, prog = id % 128;
      std::vector<BowedNote> notes;
      std::vector<std::pair<size_t, size_t>> at;  // (each note's on and off events)
      std::map<int, size_t> on;
      std::map<int, int> tracks;
      int pg[16] = {};
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        const int c = e.status & 15, kind = e.status & 0xf0;
        if (e.status >= 0xf0) continue;
        if (kind == 0xc0) pg[c] = e.a;
        if (c != ch || pg[c] != prog || (kind != 0x90 && kind != 0x80)) continue;
        if (kind == 0x90 && e.b > 0 && !e.skip) {
          if (auto o = on.find(e.a); o != on.end()) on.erase(o);  // (struck again while sounding: a unison, its own note)
          on[e.a] = notes.size();
          notes.push_back({e.t, 1e9, e.a, e.b});
          at.push_back({i, size_t(-1)});
          ++tracks[e.track];
        } else if (auto o = on.find(e.a); o != on.end() && (kind == 0x80 || e.b == 0)) {
          notes[o->second].off = e.t;
          at[o->second].second = i;
          on.erase(o);
        }
      }
      if (notes.empty()) continue;
      BowedSetup bs;
      bs.inst = p.inst->name;
      int tr = -1, most = 0;
      for (auto& [t, k] : tracks)
        if (k > most) { most = k; tr = t; }
      if (tr >= 0 && tr < int(song.trackName.size())) bs.name = song.trackName[tr];
      bs.jazz = jazzPiece() || jazzBand;
      bs.pop = popPiece();
      bs.folk = stringBand || bluegrass;
      bs.orchestral = orchWinds >= 2 && !bs.jazz && !bs.pop;  // (an orchestra's winds, brass, timpani or harp around it)
      bs.ensemblePart = ensemblePart;
      bs.bowedParts = bowedParts;
      bs.otherParts = otherParts;
      bs.fullBand = heavy || (orchWinds >= 4 && violinParts >= 2);
      bs.era = dir.style == Direction::kBaroque ? 0 : dir.style == Direction::kRomantic ? 2 : 1;
      bs.notes = int(notes.size());
      for (auto& [oid, q] : parts)
        if (oid != id && oid / 128 != 9 && std::strcmp(q.inst->name, p.inst->name) == 0 && bowedNames.count(oid)) bs.siblings.push_back({bowedNames[oid].first, bowedNames[oid].second});
      p.bowed = bowedVoices(notes, bs);
      p.bowedRead = true;
      std::fprintf(stderr, "  %s %2d: %s\n", p.inst->name, ch + 1, p.bowed.why.c_str());
      // The notes the file's wheel bends while they sound (off its middle by more than ~3 c of
      // General MIDI's 2 semitones at the key or before the note ends): the player stops them, an
      // open string's note on the next string down (BowPlayer::bentNext, PJ_BOW_STOPOPEN).
      std::vector<char> bent(notes.size(), 0);
      {
        std::vector<std::pair<double, double>> wheel;  // (time, the wheel -1 .. 1)
        for (const Event& e : song.ev)
          if (e.status < 0xf0 && (e.status & 0xf0) == 0xe0 && (e.status & 15) == ch) wheel.push_back({e.t, ((e.b << 7 | e.a) - 8192) / 8192.0});
        if (!wheel.empty())
          for (size_t k = 0; k < notes.size(); ++k) {
            const double t0 = notes[k].on, t1 = notes[k].off > 1e8 ? t0 + 2 : notes[k].off;
            auto it = std::upper_bound(wheel.begin(), wheel.end(), std::make_pair(t0, 1e9));
            bool b = it != wheel.begin() && std::fabs(std::prev(it)->second) > 0.015;
            for (; it != wheel.end() && it->first < t1 && !b; ++it) b = std::fabs(it->second) > 0.015;
            if (b) {
              bent[k] = 1;
              p.bowBent.insert({notes[k].key, long(song.ev[at[k].first].tick)});
            }
          }
      }
      bool moved = false;
      std::vector<char> gone(notes.size(), 0);
      if (p.bowed.kind == BowedChoice::kOne && p.bowed.chords) {
        const BowedPlan plan = planBowedChords(notes, p.inst->name, streamSeed(Stream::kBowedChordPlan, uint32_t(id)));  // (was a hand-composed (4127 << 32) | id)
        std::fprintf(stderr, "  %s %2d: %s\n", p.inst->name, ch + 1, plan.summary.c_str());
        p.bowMoved = plan.moved;
        p.bowDropped = plan.dropped;
        for (size_t k = 0; k < notes.size(); ++k) {
          const BowedEdit& ed = plan.edit[k];
          Event& eon = song.ev[at[k].first];
          Event* eoff = at[k].second != size_t(-1) ? &song.ev[at[k].second] : nullptr;
          if (ed.key < 0) {
            eon.skip = true;
            if (eoff) eoff->skip = true;
            gone[k] = 1;
            continue;
          }
          if (ed.key != notes[k].key) {
            eon.a = uint8_t(ed.key);
            if (eoff) eoff->a = uint8_t(ed.key);
            if (bent[k]) {
              p.bowBent.erase({notes[k].key, long(eon.tick)});
              p.bowBent.insert({ed.key, long(eon.tick)});
            }
          }
          if (ed.on != notes[k].on) { eon.t = ed.on; moved = true; }
          if (eoff && ed.off != notes[k].off) { eoff->t = ed.off; moved = true; }
          if (ed.string >= 0 || ed.join) p.bowHints[{ed.key, long(eon.tick)}] = {ed.string, ed.join};
          notes[k].key = ed.key, notes[k].on = ed.on, notes[k].off = ed.off;
        }
      }
      // How the players agreed to bow each note (CC 85: a stroke of src/bassinst.cc kBowStrokes + 16 x (8 x its depth - 1); CC 83: the energy, 64 none).
      {
        std::map<long, int> asked[2];
        for (const Event& e : song.ev)
          if (e.status == (0xb0 | ch) && (e.a == 85 || e.a == 83)) asked[e.a == 83][long(e.tick)] = e.b;
        if (!asked[0].empty() || !asked[1].empty())
          for (size_t k = 0; k < notes.size(); ++k) {
            const long tk = long(song.ev[at[k].first].tick);
            auto now = [&](int q, int none) { auto it = asked[q].upper_bound(tk); return it == asked[q].begin() ? none : std::prev(it)->second; };
            p.bowAsked[{notes[k].key, tk}] = {now(0, 0), float(now(1, 64) - 64) / 63.0f};
            // (bariolage, stroke 12: the same bow goes on, the note before held until this one sounds)
            if (k > 0 && (now(0, 0) & 15) == 12 && at[k - 1].second != size_t(-1) && notes[k].on - notes[k - 1].on < 0.3)
              song.ev[at[k - 1].second].t = song.ev[at[k].first].t + 0.005, moved = true;
            // (portato, stroke 10: the same bow goes on, so the note before is not let go)
            if (k > 0 && (now(0, 0) & 15) == 10 && notes[k - 1].key == notes[k].key && at[k - 1].second != size_t(-1)) {
              song.ev[at[k - 1].second].skip = true;
              song.ev[at[k].first].t -= 0.1, moved = true;  // (the arm eases before the beat, and leans in on it)
            }
          }
      }
      // One string for a singing phrase (sul G, sul D ...: src/fingering.h), the director's by the era or the score's
      // (CC 82 on the channel): each such note's string and its slide, for every player of the part (BowPlayer::sulNext).
      {
        // (the score's marks by the score's place, its ticks: the director's timing moves a note and not the mark with it)
        std::vector<std::pair<long, int>> marks;
        for (const Event& e : song.ev)
          if (e.status < 0xf0 && (e.status & 0xf0) == 0xb0 && (e.status & 15) == ch && e.a == 82) marks.push_back({long(e.tick), e.b});
        std::stable_sort(marks.begin(), marks.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
        std::vector<BowedNote> kept;
        std::vector<size_t> back;
        for (size_t k = 0; k < notes.size(); ++k)
          if (!gone[k]) kept.push_back(notes[k]), back.push_back(k);
        std::stable_sort(back.begin(), back.end(), [&](size_t x, size_t y) { return notes[x].on < notes[y].on; });
        std::vector<int> noteMark(back.size(), -1);
        for (size_t i = 0; i < back.size(); ++i) {
          kept[i] = notes[back[i]];
          const long tk = long(song.ev[at[back[i]].first].tick);
          for (const auto& [mt, v] : marks)
            if (mt <= tk) noteMark[i] = v;
        }
        const int era = dir.jazz || dir.amped ? 3 : dir.style == Direction::kBaroque ? 0 : dir.style == Direction::kRomantic ? 2 : 1;
        const OneStringPlan sul = planOneString(kept, p.inst->name, era, noteMark);
        if (!sul.summary.empty()) std::fprintf(stderr, "  %s %2d: %s\n", p.inst->name, ch + 1, sul.summary.c_str());
        for (size_t i = 0; i < kept.size(); ++i) {
          const size_t k = back[i];
          if (sul.string[i] < 0) continue;
          Event& eon = song.ev[at[k].first];
          p.bowSul[{kept[i].key, long(eon.tick)}] = {sul.string[i], sul.slide[i]};
          if (sul.early[i] > 0) { eon.t -= sul.early[i]; moved = true; }
          if (sul.cut[i] > 0 && at[k].second != size_t(-1)) { song.ev[at[k].second].t -= sul.cut[i]; moved = true; }
        }
      }
      if (moved) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
    }
  }
  // The right hand of the other guitarists (src/handplan.h): strumming, the fingers, or a pick.
  // (Bluegrass keeps the plain picking from before the hand: the owner, 2026-12-01, of Wabash, "the more usual
  // picking that we had before can be more authentic". PJ_GUITAR_BLUEGRASS=0: the hand there too.)
  const bool plainPicking = bluegrass && knob("PJ_GUITAR_BLUEGRASS", 1) > 0;
  for (auto& [id, p] : parts) {
    if (plainPicking || id / 128 == 9 || song.tempo.empty() || !guitarInstrument(*p.inst) || guitarHarmonics(*p.inst) || riffPlans.count(id) || std::strcmp(p.inst->name, "jazz-guitar") == 0) continue;
    const int ch = id / 128, prog = id % 128;
    auto beatAt = [&](double t) {
      size_t k = 0;
      while (k + 1 < song.tempo.size() && song.tempo[k + 1].t <= t) ++k;
      return song.tempo[k].beat + (t - song.tempo[k].t) / song.tempo[k].len;
    };
    int pr = 0;
    std::vector<HandNote> notes;
    std::vector<size_t> noteEv;  // (each note's event)
    std::map<int, size_t> on;
    for (const Event& e : song.ev) {
      const int kind = e.status & 0xf0;
      if ((e.status & 15) != ch) continue;
      if (kind == 0xc0) pr = e.a;
      if (kind == 0x90 && e.b > 0) {
        if (pr != prog || e.skip) continue;
        on[e.a] = notes.size();
        noteEv.push_back(size_t(&e - song.ev.data()));
        notes.push_back({e.t, e.t + 0.2, e.tick > 0 && song.div > 0 ? double(e.tick) / song.div : beatAt(e.t), e.a, e.b});
      } else if (kind == 0x80 || kind == 0x90) {
        auto it = on.find(e.a);
        if (it != on.end()) {
          notes[it->second].off = e.t;
          on.erase(it);
        }
      }
    }
    if (notes.empty()) continue;
    std::vector<double> quarters;
    for (const Song::Tempo& x : song.tempo) quarters.push_back(x.len);
    std::nth_element(quarters.begin(), quarters.begin() + quarters.size() / 2, quarters.end());
    std::vector<RiffBand> band;
    for (const RiffHeard& h : riffHeard)
      if (h.ch != ch) band.push_back(h.n);
    const double barBeats = song.barTicks > 0 && song.div > 0 ? std::max(1.0, double(song.barTicks) / song.div) : 4.0;
    HandPlan plan = planHand(notes, band, quarters[quarters.size() / 2], barBeats, p.inst->name);
    if (plan.strokes.empty()) continue;
    // Which string lies on the beat (Strumming.md 11; PJ_GUITAR_STRUMANCHOR, on since 2026-12-06; 0: the first string, as before). A strummed
    // stroke's keys (or a pick's sweep over a chord) come early by strumAhead, so that the hand, which then waits as much
    // as it needs (GuitarPlayer::anchor), can land the stroke's centre on the written time; a key of the channel let go
    // within that time before is let go just before it, as written before it.
    if (strumAnchor() > 0) {
      size_t k = 0, moved = 0;
      double most = 0;
      for (HandStroke& st : plan.strokes) {
        while (k < notes.size() && notes[k].t < st.t - 1e-9) ++k;
        size_t k1 = k;
        while (k1 < notes.size() && notes[k1].t <= st.last + 1e-9) ++k1;
        const int strings = std::min(6, int(k1 - k)) - st.skip;
        if (!(st.strum || st.way != 0) || strings < 2) continue;
        const double ahead = strumAhead(*p.inst, strings, st.bare, st.strum, st.way, st.speed);
        if (ahead <= 0) continue;
        for (size_t j = k; j < k1; ++j) {
          const size_t at = noteEv[j];
          const double was = song.ev[at].t, t = std::max(0.0, was - ahead);
          for (size_t i = at; i-- > 0 && song.ev[i].t >= t - 0.001;) {
            Event& o = song.ev[i];
            if ((o.status & 15) == ch && o.a == notes[j].key && ((o.status & 0xf0) == 0x80 || ((o.status & 0xf0) == 0x90 && o.b == 0)))
              o.t = std::max(0.0, t - 0.001);
          }
          song.ev[at].ahead += float(was - t);
          song.ev[at].t = t;
        }
        st.t -= ahead;
        st.last -= ahead;
        st.ahead = ahead;
        most = std::max(most, ahead);
        ++moved;
      }
      if (moved) {
        std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
        std::fprintf(stderr, "    (the strum's centre on the beat: %zu strokes' keys early by up to %.1f ms)\n", moved, 1e3 * most);
      }
    }
    std::fprintf(stderr, "  guitar  %2d: %s: %s\n", ch + 1, p.inst->name, plan.summary.c_str());
    handPlans[id] = std::move(plan);
  }
  // Tango's arrastre (OrchestraReview, keyboards 5): the bandoneón drags into a bar's first beat, its chord begun half a
  // beat early (0.1 .. 0.2 s) soft and swelled into the beat by the bellows (AccordionPlayer), on every other bar's
  // downbeat chord of three keys or more; a key of the channel let go within that time before is let go just before
  // it. PJ_TANGO_DRAG=0: not.
  tangoDrags().clear();
  if (tangoPiece() && knob("PJ_TANGO_DRAG", 1) > 0 && !song.tempo.empty() && song.div > 0) {
    const double barBeats = song.barTicks > 0 ? std::max(1.0, double(song.barTicks) / song.div) : 4.0;
    int moved = 0;
    for (auto& [id, p] : parts) {
      if (id % 128 != 23 || id / 128 == 9) continue;
      const int ch = id / 128;
      // (the channel's chords: note-ons within 30 ms of each other)
      std::vector<std::vector<size_t>> chords;
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        if ((e.status & 15) != ch || (e.status & 0xf0) != 0x90 || e.b == 0 || e.skip) continue;
        if (!chords.empty() && e.t - song.ev[chords.back()[0]].t < 0.03) chords.back().push_back(i);
        else chords.push_back({i});
      }
      int lastBar = -1000, dragged = -1000;
      for (const std::vector<size_t>& c : chords) {
        const Event& e0 = song.ev[c[0]];
        const double b = double(e0.tick) / song.div, inBar = b - barBeats * std::floor(b / barBeats + 1e-6);
        const int bar = int(std::floor(b / barBeats + 1e-6));
        if (c.size() < 3 || inBar > 0.02 || bar == lastBar) continue;
        lastBar = bar;
        if (bar - dragged < 2) continue;
        size_t k = 0;
        while (k + 1 < song.tempo.size() && song.tempo[k + 1].t <= e0.t) ++k;
        const double d = std::clamp(0.5 * song.tempo[k].len, 0.1, 0.2), was = e0.t, t = was - d;
        if (t < 0.05) continue;
        dragged = bar;
        for (size_t at : c) {
          for (size_t i = at; i-- > 0 && song.ev[i].t >= t - 0.001;) {
            Event& o = song.ev[i];
            if ((o.status & 15) == ch && o.a == song.ev[at].a && ((o.status & 0xf0) == 0x80 || ((o.status & 0xf0) == 0x90 && o.b == 0)))
              o.t = std::max(0.0, t - 0.001);
          }
          song.ev[at].t = t;
        }
        tangoDrags().push_back({t, d});
        ++moved;
      }
    }
    if (moved) {
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
      std::sort(tangoDrags().begin(), tangoDrags().end());
      std::fprintf(stderr, "  (tango: %d arrastres, the chords swelled into the bar's first beat)\n", moved);
    }
  }
  // The drums of a jazz set (a brush or jazz kit, jazz, a piano and an upright bass) with a grand
  // in the room (the owner, 2026-11-29: "the drums are too closely mic'ed in comparison to the
  // piano which is already a bit distanced"): the kit stands PJ_DRUM_BACK m behind the band's line,
  // its share of direct sound down with the distance, its loudness kept, and the grand's room
  // microphones (PJ_ROOM_AMB) hear it. Other kits stay close. PJ_DRUM_BACK=0: as before.
  if (room && room->volume >= 500 && room->gate == 0 && knob("PJ_DRUM_BACK", 1.5) > 0) {  // (500: the small hall too)
    bool grand = false, brushed = false;
    for (auto& [id, p] : parts) {
      grand = grand || (id / 128 != 9 && std::strcmp(p.inst->name, "grand-piano") == 0);
      brushed = brushed || (id / 128 == 9 && std::strcmp(p.inst->name, "brush-snare") == 0);
    }
    if (grand && (jazzPiece() || jazzBand || brushed)) {
      drumRoom = *room;
      drumRoom.back = knob("PJ_DRUM_BACK", 1.5);
      drumRoom.ambience = true;
      drumsBack = true;
    }
  }
  // The file's own wet and dry staging of its synthesizers (CC 91; PJ_CC91, 1; 0: not read): each channel's send, the median over
  // its notes, about General MIDI's 40, half its dB (-4.5 .. +3), on the part's room beside its direct sound. A file whose
  // channels all say one value says nothing.
  if (knob("PJ_CC91", 1) > 0) {
    int send[16];
    std::fill(send, send + 16, -1);
    std::vector<int> at[16];
    for (const Event& e : song.ev) {
      const int c = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xb0 && e.a == 91) send[c] = e.b;
      if (kind == 0x90 && e.b > 0 && c != 9) at[c].push_back(send[c] < 0 ? 40 : send[c]);
    }
    int lo = 128, hi = -1;
    double med[16];
    for (int c = 0; c < 16; ++c) {
      if (at[c].empty()) continue;
      std::nth_element(at[c].begin(), at[c].begin() + at[c].size() / 2, at[c].end());
      const int m = at[c][at[c].size() / 2];
      med[c] = m;
      lo = std::min(lo, m), hi = std::max(hi, m);
    }
    for (int c = 0; c < 16 && hi > lo; ++c)
      if (!at[c].empty()) fileWet[c] = 0.5 * std::clamp(20 * std::log10(std::max(med[c], 1.0) / 40), -9.0, 6.0);
  }
  // ... and its chorus send (CC 93; PJ_CC93, 1; 0: not read): the median over the channel's notes, on the synth circuits but
  // the basses and drums. (102 of 250 of the owner's files with synths send above 0, 2026-12-30.)
  if (knob("PJ_CC93", 1) > 0) {
    int send[16] = {};
    std::vector<int> at[16];
    for (const Event& e : song.ev) {
      const int c = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xb0 && e.a == 93) send[c] = e.b;
      if (kind == 0x90 && e.b > 0 && c != 9) at[c].push_back(send[c]);
    }
    for (int c = 0; c < 16; ++c) {
      if (at[c].empty()) continue;
      std::nth_element(at[c].begin(), at[c].begin() + at[c].size() / 2, at[c].end());
      if (const int m = at[c][at[c].size() / 2]; m > 0) fileChorus[c] = std::min(1.0, knob("PJ_CC93", 1)) * m;
    }
  }
}

}  // namespace playsong
}  // namespace pajupilli
