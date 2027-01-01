// A step of playing a file (src/midifile.cc playMidiFile, src/playsong.h): which notes are heard, the parts and their
// voices, the joins, the room, the guitars' and basses' tunings.
#include "playsong.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "bandroom.h"
#include "basstune.h"
#include "director.h"
#include "drumkit.h"
#include "ebass.h"
#include "freeplan.h"
#include "fretless.h"
#include "guitarinst.h"
#include "heard.h"
#include "instrument.h"
#include "knob.h"
#include "modalinst.h"
#include "organplan.h"
#include "popmode.h"
#include "recorders.h"
#include "sing_hindustani.h"

namespace pajupilli {
namespace playsong {

// The part that plays a channel's key now (-1: nothing built for it), and the key it plays.
int partOf(PlaySong& play, int ch, int key, int* playKey) {
  auto& song = play.song;
  auto& drumNames = play.drumNames;
  auto& prog = play.prog;
  auto& organPart = play.organPart;
  auto& tonewheelPart = play.tonewheelPart;
  const auto kitProg = [&](int program) { return play.kitProg(program); };
  const auto kitOf = [&](int program) { return play.kitOf(program); };
  auto drumIndex = [&](const char* nm) {
    for (size_t i = 0; i < drumNames.size(); ++i)
      if (drumNames[i] == nm) return int(i);
    drumNames.push_back(nm);
    return int(drumNames.size() - 1);
  };
    if (ch != 9) {
      const Instrument* in = forProgram(prog[ch]);
      if (in && std::strcmp(in->name, "organ-plan") == 0) {
        *playKey = key;
        if (organPart < 0) organPart = ch * 128 + prog[ch];
        return organPart;
      }
      if (in && std::strcmp(in->family, "tonewheel") == 0) {
        *playKey = key;
        if (tonewheelPart < 0) tonewheelPart = ch * 128 + prog[ch];
        return tonewheelPart;
      }
    }
    if (ch == 9) {
      const Drum dr = drumFor(key, kitOf(prog[ch]), song.gs, kitProg(prog[ch]));
      if (!dr.inst || !findInstrument(dr.inst)) return -1;
      *playKey = dr.key;
      return 9 * 128 + drumIndex(dr.inst);
    }
    *playKey = key;
    return ch * 128 + prog[ch];
}

bool planParts(PlaySong& play) {
  auto& room = play.room;
  auto& song = play.song;
  auto& parts = play.parts;
  auto& drumNames = play.drumNames;
  auto& jazzBand = play.jazzBand;
  auto& shouts = play.shouts;
  auto& dir = play.dir;
  auto& latinPiece = play.latinPiece;
  auto& riffHits = play.riffHits;
  auto& riffHeard = play.riffHeard;
  auto& prog = play.prog;
  auto& sounding = play.sounding;
  auto& noteOwner = play.noteOwner;
  auto& bassPart = play.bassPart;
  auto& windPart = play.windPart;
  auto& synthPart = play.synthPart;
  auto& busy = play.busy;
  auto& skipped = play.skipped;
  auto& unbuilt = play.unbuilt;
  auto& stringBand = play.stringBand;
  auto& bluegrass = play.bluegrass;
  auto& bandPicked = play.bandPicked;
  auto& freePlan = play.freePlan;
  auto& tuneFrom = play.tuneFrom;
  auto& recordRoom = play.recordRoom;
  auto& jazzRoom = play.jazzRoom;
  auto& guitarTunings = play.guitarTunings;
  auto& bassTunings = play.bassTunings;
  const bool roomGiven = play.roomGiven;
  const auto partOf = [&](int ch, int key, int* playKey) { return playsong::partOf(play, ch, key, playKey); };
  // -only: the notes of the other instruments left out, after the director has read the whole
  // piece (its tempo, phrasing and dynamics as with every part). A note-on decides; its note-off
  // and aftertouch follow it.
  // (The drummer's snare and hi-hat, for the riff guitarist (src/riffplan.h): also when -only leaves them out.)
  // (... and what every channel plays, for its ear for the harmony.)
  {
    std::map<int, size_t> down;
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0, id = ch * 128 + e.a;
      if (ch == 9 || (kind != 0x90 && kind != 0x80)) continue;
      if (auto it = down.find(id); it != down.end()) { riffHeard[it->second].n.off = e.t; down.erase(it); }
      if (kind == 0x90 && e.b > 0) {
        down[id] = riffHeard.size();
        riffHeard.push_back({ch, {e.t, e.t + 0.3, e.a, e.b}});
      }
    }
  }
  for (const Event& e : song.ev)
    if ((e.status & 0xff) == 0x99 && e.b > 0) {
      const bool snare = e.a >= 37 && e.a <= 40;
      if (snare || e.a == 42 || e.a == 44 || e.a == 46) riffHits.push_back({e.t, snare});
    }
  if (!gOnly.empty()) {
    int pg[16] = {}, kept = 0, dropped = 0;
    double first = -1;  // (the first heard note's time)
    bool keep[16 * 128] = {};
    std::set<std::string> heard, left;
    auto wanted = [&](int ch, const Instrument* in) {
      for (const std::string& w : gOnly) {
        if (w == std::to_string(ch + 1) || w == "ch" + std::to_string(ch + 1)) return true;
        if (ch == 9 ? (w == "drums" || w == "drum") : in && (w == in->name || w == in->family)) return true;
      }
      return false;
    };
    std::vector<Event> out;
    out.reserve(song.ev.size());
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pg[ch] = e.a;
      if (kind == 0x90 && e.b > 0) {
        const Instrument* in = ch == 9 ? nullptr : forProgram(pg[ch]);
        const std::string nm = ch == 9 ? "drums" : in ? in->name : "?";
        keep[ch * 128 + e.a] = wanted(ch, in);
        (keep[ch * 128 + e.a] ? heard : left).insert(nm);
        if (!keep[ch * 128 + e.a]) { ++dropped; continue; }
        if (!kept++) first = e.t;
      } else if ((kind == 0x80 || kind == 0x90 || kind == 0xa0) && !e.foot && !keep[ch * 128 + e.a]) {
        continue;
      }
      out.push_back(e);
    }
    song.ev.swap(out);
    auto join = [](const std::set<std::string>& v) {
      std::string r;
      for (const std::string& x : v) r += (r.empty() ? "" : ", ") + x;
      return r.empty() ? std::string("nothing") : r;
    };
    std::fprintf(stderr, "  -only: %s heard (%d notes); %s left out (%d notes)\n", join(heard).c_str(), kept,
                 join(left).c_str(), dropped);
    if (!kept) { std::fprintf(stderr, "-only: no notes left to play\n"); return false; }
    // -onlyskip: the song from PJ_ONLYSKIP_LEAD (0.5 s) before their first note (or -start_time, if later).
    if (gOnlySkip) {
      const double at = std::max(0.0, first - knob("PJ_ONLYSKIP_LEAD", 0.5));
      if (at > gPlayStart) gPlayStart = at;
      std::fprintf(stderr, "  -onlyskip: their first note at %d:%04.1f\n", int(first) / 60, std::fmod(first, 60.0));
    }
  }
  // The tubular bells' short notes: how long the player lets them ring (the owner, 2026-11-28:
  // "sometimes it is good, sometimes it is too much ... if the piece is busy or there is an
  // incompatible harmonic change, then dampen them earlier"). A note shorter than its ring is held
  // on (its key down: the damper off, the next stroke does not clear it) to on + R, where R =
  // PJ_BELLS_RING (3 s; a ballad x1.4) x the quiet of the band around it (onsets a second over
  // [on - 1, on + 2] s, the drums at half: 1 at 2 a second or fewer, 0 at 8 or more). It is cut
  // earlier, at the first harmonic change that clashes with it: a group of onsets (any part, its
  // own included) whose notes against the bell's pitch class score 1 or more (a semitone or a
  // major seventh 1, the tritone 0.6, a tone 0.35; each note weighed by its length, min(1, d/0.5),
  // the bass, under C3, x1.5). Let go, the note dies on the half pedal as before. 0: as written.
  if (const double kRing = knob("PJ_BELLS_RING", 3.0) * (dir.ballad ? 1.4 : 1.0); kRing > 0) {
    struct N { double on, off; int ch, key; size_t offIx; };
    std::vector<N> all;  // (pitched notes, every part)
    std::vector<double> onsets;  // (weighted: drums 0.5)
    std::vector<std::pair<double, double>> drumOn;
    int pg[16] = {};
    std::map<int, size_t> open;  // ch * 128 + key -> index in all
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pg[ch] = e.a;
      if (e.skip) continue;
      if (kind == 0x90 && e.b > 0) {
        if (ch == 9) { drumOn.push_back({e.t, 0.5}); continue; }
        open[ch * 128 + e.a] = all.size();
        all.push_back({e.t, -1, ch, e.a, size_t(-1)});
      } else if (ch != 9 && (kind == 0x80 || kind == 0x90)) {
        auto it = open.find(ch * 128 + e.a);
        if (it == open.end()) continue;
        all[it->second].off = e.t;
        all[it->second].offIx = i;
        open.erase(it);
      }
    }
    std::vector<std::pair<double, double>> dens = drumOn;  // (time, weight)
    for (const N& n : all) dens.push_back({n.on, 1.0});
    std::sort(dens.begin(), dens.end());
    auto busy = [&](double t) {  // onsets a second over [t - 1, t + 2]
      double s = 0;
      for (auto it = std::lower_bound(dens.begin(), dens.end(), std::make_pair(t - 1, -1.0)); it != dens.end() && it->first <= t + 2; ++it)
        s += it->second;
      return s / 3;
    };
    std::vector<size_t> byOn(all.size());
    for (size_t i = 0; i < all.size(); ++i) byOn[i] = i;
    std::sort(byOn.begin(), byOn.end(), [&](size_t a, size_t b) { return all[a].on < all[b].on; });
    std::fill(pg, pg + 16, 0);
    std::set<int> bellCh;
    for (const Event& e : song.ev) {
      if ((e.status & 0xf0) == 0xc0) pg[e.status & 15] = e.a;
      if ((e.status & 0xf0) == 0x90 && (e.status & 15) != 9 && !std::strcmp(forProgram(pg[e.status & 15])->name, "tubular-bells"))
        bellCh.insert(e.status & 15);
    }
    int held = 0, cut = 0;
    double rung = 0;
    bool moved = false;
    for (N& b : all) {
      if (!bellCh.count(b.ch) || b.off < 0 || b.offIx == size_t(-1)) continue;
      const double quiet = std::clamp((8 - busy(b.on)) / 6, 0.0, 1.0);
      double end = b.on + kRing * quiet;
      if (end <= b.off + 0.05) continue;
      // (the same key struck again on its channel: let go just before)
      for (const N& o : all)
        if (o.ch == b.ch && o.key == b.key && o.on > b.on + 1e-6 && o.on < end) end = o.on - 0.002;
      // (the first clashing change after the written end)
      const int pc = b.key % 12;
      bool clash = false;
      for (size_t a = 0; a < byOn.size() && !clash;) {
        const double u = all[byOn[a]].on;
        size_t z = a;
        double s = 0;
        while (z < byOn.size() && all[byOn[z]].on < u + 0.04) {
          const N& o = all[byOn[z]];
          if (&o != &b && u > b.off - 1e-6 && u < end) {
            static const double kDis[12] = {0, 1, 0.35, 0, 0, 0, 0.6, 0, 0, 0, 0.35, 1};
            const double d = o.off > o.on ? o.off - o.on : 0.5;
            s += kDis[(o.key % 12 - pc + 12) % 12] * std::min(1.0, d / 0.5) * (o.key < 48 ? 1.5 : 1.0);
          }
          ++z;
        }
        if (s >= 1) {
          end = std::max(b.off, u - 0.002);
          clash = true;
        }
        a = z;
      }
      // (cut by a clash, the player stops it: the felt fully down, not the half pedal's slow dying
      // out over the clashing chord; PJ_BELLS_CLASHDAMP 0: the half pedal as any release)
      static const bool kStop = knob("PJ_BELLS_CLASHDAMP", 1) > 0;
      if (clash && kStop) song.ev[b.offIx].stop = true;
      if (end <= b.off + 0.05) {
        cut += clash;
        continue;
      }
      song.ev[b.offIx].t = end;
      rung += end - b.on;
      ++held;
      cut += clash;
      moved = true;
    }
    if (moved) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
    if (held || cut)
      std::fprintf(stderr, "  (the bells: %d short notes let ring, %.1f s on average; %d cut by a clashing change)\n", held,
                   held ? rung / held : 0.0, cut);
  }
  // The director listens to the last chord (the owner, 2026-11-28: "the director may choose to
  // listen to the last accord a bit longer than prescribed in the music -- especially if it is a
  // middle/low register chord on grand piano, or tubular bells"). The last chord: the pitched
  // notes begun within 60 ms of one another, the last such group. Its notes on the grand piano
  // and the tubular bells, if they lie in the middle or low register (their median key at G4 or
  // under), are held on: x 1.5 and 1.5 s more at G4, x 2 and 3.5 s more two octaves lower (by
  // their median), to at most 7 s more. The sustain pedal on their channel is let go with them.
  // The other parts end as written (a piano left ringing after the band). PJ_FINAL_LISTEN scales
  // the time added (0: as written).
  if (const double kListen = knob("PJ_FINAL_LISTEN", 1); kListen > 0) {
    int pg[16] = {};
    double lastOn = -1;
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pg[ch] = e.a;
      if (kind == 0x90 && e.b > 0 && ch != 9 && !e.skip) lastOn = e.t;
    }
    double from = lastOn;  // (back through notes 60 ms apart)
    for (bool more = lastOn >= 0; more;) {
      more = false;
      for (const Event& e : song.ev)
        if ((e.status & 0xf0) == 0x90 && e.b > 0 && (e.status & 15) != 9 && !e.skip && e.t < from && e.t >= from - 0.06) {
          from = e.t;
          more = true;
        }
    }
    std::fill(pg, pg + 16, 0);
    std::vector<size_t> ring;  // (its note-ons on the ringing instruments)
    std::vector<int> keys;
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pg[ch] = e.a;
      if (kind != 0x90 || e.b == 0 || ch == 9 || e.skip || e.t < from - 1e-9) continue;
      const char* nm = forProgram(pg[ch])->name;
      if (std::strcmp(nm, "grand-piano") && std::strcmp(nm, "tubular-bells")) continue;
      ring.push_back(i);
      keys.push_back(e.a);
    }
    if (!ring.empty()) {
      std::sort(keys.begin(), keys.end());
      const int med = keys[keys.size() / 2];
      if (med <= 67) {
        const double low = std::clamp((67 - med) / 24.0, 0.0, 1.0);
        const double factor = 1 + (0.5 + 0.5 * low) * kListen, more = (1.5 + 2.0 * low) * kListen;
        double end = 0;
        int held = 0;
        std::set<int> chans;
        for (size_t i : ring) {
          const Event& on = song.ev[i];
          const int ch = on.status & 15;
          for (size_t q = i + 1; q < song.ev.size(); ++q) {
            Event& off = song.ev[q];
            const int k = off.status & 0xf0;
            if ((off.status & 15) != ch || off.a != on.a || !(k == 0x80 || (k == 0x90 && off.b == 0))) continue;
            const double dur = off.t - on.t;
            off.t = on.t + std::min(dur + 7.0, std::max(dur * factor, dur + more));
            end = std::max(end, off.t);
            ++held;
            chans.insert(ch);
            break;
          }
        }
        // (the pedal let go after the chord, not under it)
        for (Event& e : song.ev)
          if ((e.status & 0xf0) == 0xb0 && e.a == 64 && e.b < 64 && e.t > from && chans.count(e.status & 15) && e.t < end)
            e.t = end;
        std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
        static const char* const kPc[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
        std::fprintf(stderr, "  (the director listens to the last chord: %d notes of the piano or bells, around %s%d, held to %.1f s)\n",
                     held, kPc[med % 12], med / 12 - 1, end);
      }
    }
  }
  // The recorders (src/recorders.h): a recorder part on the soprano, alto, tenor or bass, a channel
  // of several by its whole compass, one alone phrase by phrase. Each has a program of its own from
  // here on, one the file does not use (PJ_RECORDERS=0: the alto for everything, folded by octaves).
  if (knob("PJ_RECORDERS", 1) > 0 && findInstrument(kRecorderNames[0])) {
    auto generic = [](const Instrument* in) { return in && std::strcmp(in->name, "recorder") == 0; };
    std::map<int, std::vector<RecorderNote>> lines;  // channel -> its notes
    std::map<int, std::vector<size_t>> at;           // ... and their events
    bool used[128] = {};
    {
      int pr[16] = {};
      std::map<int, size_t> open;  // channel * 128 + key -> its note
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (ch == 9) continue;
        if (kind == 0xc0) pr[ch] = e.a & 127;
        if (kind == 0xc0 || kind == 0x90) used[pr[ch]] = true;
        if (kind != 0x90 && kind != 0x80) continue;
        if (auto it = open.find(ch * 128 + e.a); it != open.end()) { lines[ch][it->second].off = e.t; open.erase(it); }
        if (kind != 0x90 || e.b == 0 || !generic(forProgram(pr[ch]))) continue;
        open[ch * 128 + e.a] = lines[ch].size();
        const bool last = e.cue >= 0 && size_t(e.cue) < dir.cues.size() && dir.cues[e.cue].v[kCuePhraseEnd] > 0.5f;
        lines[ch].push_back({e.t, song.ev.back().t, e.a, last});
        at[ch].push_back(i);
      }
    }
    int slot[kRecorders];
    std::fill(slot, slot + kRecorders, -1);
    std::map<size_t, int> choice;  // a note-on -> its recorder
    for (auto& [ch, ns] : lines) {
      const int phrases = chooseRecorders(&ns, lines.size() > 1, dir.style == Direction::kBaroque);
      int count[kRecorders] = {};
      for (size_t k = 0; k < ns.size(); ++k) {
        choice[at[ch][k]] = ns[k].which;
        ++count[ns[k].which];
      }
      std::string said;
      for (int r = 0; r < kRecorders; ++r) {
        if (!count[r]) continue;
        said += strf("%s%s %d", said.empty() ? "" : ", ", kRecorderNames[r], count[r]);
        // (a program of the pipes first, so that whatever goes by the groups takes it for one)
        static const int kPipes[] = {74, 75, 77, 78, 79, 76, 72, 73};
        for (int q = 0; slot[r] < 0 && q < 8 + 127; ++q) {
          const int pg = q < 8 ? kPipes[q] : 127 - (q - 8);
          if (pg > 0 && !used[pg] && !gRecorderSlot[pg]) slot[r] = pg;
        }
        if (slot[r] >= 0) gRecorderSlot[slot[r]] = findInstrument(kRecorderNames[r]);
      }
      std::fprintf(stderr, "  recorder %2d: %s notes (%s)\n", ch + 1, said.c_str(),
                   lines.size() > 1 && phrases == 1 ? "its channel's whole compass" : strf("%d phrases, each by its compass", phrases).c_str());
    }
    if (!choice.empty()) {
      std::vector<Event> out;
      int now[16], own[16] = {};  // (the program in force; the file's)
      std::fill(now, now + 16, 0);
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) now[ch] = own[ch] = e.a & 127;
        if (kind == 0x90 && e.b > 0 && ch != 9) {
          const auto it = choice.find(i);
          const int want = it != choice.end() && slot[it->second] >= 0 ? slot[it->second] : own[ch];
          if (want != now[ch]) {
            Event pc = e;
            pc.status = uint8_t(0xc0 | ch);
            pc.a = uint8_t(want);
            pc.b = 0;
            pc.cue = -1;
            pc.skip = false;
            out.push_back(pc);
            now[ch] = want;
          }
        }
        out.push_back(e);
      }
      song.ev.swap(out);
    }
  }
  // The flutes' joins (src/joins.h): the key before a slurred or a semi-slurred note held into it, so
  // that its player keeps the air on. Only on one part's line: across two recorders there is no slur.
  {
    struct Held { size_t on, off; int key; bool more; };
    std::map<int, Held> before;  // part -> its last note
    std::map<int, size_t> open;  // channel * 128 + key -> the event that began it
    std::vector<size_t> offOf(song.ev.size(), size_t(-1));
    for (size_t k = 0; k < song.ev.size(); ++k) {
      const Event& e = song.ev[k];
      const int kind = e.status & 0xf0, ck = (e.status & 15) * 128 + e.a;
      if (kind != 0x90 && kind != 0x80) continue;
      if (auto it = open.find(ck); it != open.end()) { offOf[it->second] = k; open.erase(it); }
      if (kind == 0x90 && e.b > 0) open[ck] = k;
    }
    int pr[16] = {}, n = 0;
    std::vector<std::pair<size_t, double>> move;
    for (size_t k = 0; k < song.ev.size(); ++k) {
      const Event& e = song.ev[k];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      if (kind != 0x90 || e.b == 0 || ch == 9 || e.skip) continue;
      const Instrument* w = forProgram(pr[ch]);
      if (!w || (w->kind != Kind::kFlute && w->kind != Kind::kDuct && w->kind != Kind::kEndBlown && !planJoinsFor(*w)) || std::strcmp(w->family, "bagpipe") == 0) continue;
      const int id = ch * 128 + pr[ch];
      auto b = before.find(id);
      const bool pan = w->design && w->design->pipes;
      if (b != before.end() && e.cue >= 0 && e.cue < int(dir.cues.size()) && offOf[b->second.on] != size_t(-1)) {
        const Event& on = song.ev[b->second.on];
        const Event& off = song.ev[offOf[b->second.on]];
        const int join = int(std::lround(dir.cues[e.cue].v[kCueJoin]));
        const double gap = e.t - off.t;
        if ((join == 1 || join == 2) && !(pan && dir.cues[e.cue].v[kCueTongue] > 0.5f) && b->second.key != e.a && e.t > on.t + 0.03 && gap > -0.012 && gap < 0.045) {
          move.push_back({offOf[b->second.on], e.t + 0.012});
          ++n;
        }
      }
      before[id] = {k, 0, e.a, false};
    }
    for (const auto& [k, t] : move) {
      song.ev[k].t = t;
    }
    if (n) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
  }
  // Each note keeps its voice past its key's release while it dies away:
  // the voices a part needs are the notes sounding at once with their tails.
  static const double kTail = std::getenv("PJ_PLAY_TAIL") ? std::atof(std::getenv("PJ_PLAY_TAIL")) : 1.5;  // s
  // (A pad's or a synth effect's release is long, x 2-3 its envelope's, and halo's echo regenerates: at 1.5 s
  // their tails were still -22 .. -48 dB under the held note, cut to nothing by the voice's next note
  // (review/pads.md 4). Their voices are kept PJ_PLAY_PADTAIL s, 4 by default (2026-12-04; 1.5 as before).)
  static const double kPadTail = std::max(kTail, knob("PJ_PLAY_PADTAIL", 4.0));
  auto tailOf = [&](int id) {
    auto pi = parts.find(id);
    if (pi == parts.end() || !pi->second.inst) return kTail;
    const char* fam = pi->second.inst->family;
    return std::strcmp(fam, "pad") == 0 || std::strcmp(fam, "fx") == 0 ? kPadTail : kTail;
  };
  auto synthSeated = [](const Instrument& in) {
    return in.circuit() && (std::strcmp(in.family, "lead") == 0 || std::strcmp(in.family, "brass") == 0 || std::strcmp(in.family, "voice") == 0);
  };
  // (every channel played on the organ by a plan joins one organ part: its
  // lines are the channels' tracks, the plan gives them their manuals)
  // (and every channel on one Tonewheel program joins one Tonewheel: both hands and the pedals on one
  // organ through one Rotary, the channels its lines)
  for (const Event& e : song.ev) {
    const int ch = e.status & 15, kind = e.status & 0xf0;
    if (kind == 0xc0) prog[ch] = e.a;
    if (kind == 0x90 && e.b > 0) {
      int pk;
      const int id = partOf(ch, e.a, &pk);
      if (id < 0) { ++skipped; continue; }
      if (!parts.count(id)) {
        const Instrument* in = ch == 9 ? findInstrument(drumNames[id - 9 * 128]) : forProgram(prog[ch]);
        if (!in) { ++unbuilt; continue; }
        parts[id].inst = in;
      }
      noteOwner[ch * 128 + e.a] = id;
      parts[id].maxHeld = std::max(parts[id].maxHeld, ++sounding[id]);
      busy[id].push_back({e.t, +1});
      const Instrument& pin = *parts[id].inst;
      if (std::strncmp(pin.name, "synth-bass", 10) == 0) bassPart[id].push_back({e.t, 1e9, e.a});
      // (a wind's part: one player's line, or several's?)
      if (ch != 9 && (pin.kind == Kind::kFlute || pin.kind == Kind::kDuct || pin.kind == Kind::kEndBlown || pin.reed() || pin.lip()) &&
          std::strcmp(pin.family, "bagpipe") != 0 && std::strcmp(pin.family, "brass-section") != 0)
        windPart[id].push_back({e.t, 1e9, e.a});
      if (ch != 9 && synthSeated(pin)) synthPart[id].push_back({e.t, 1e9, e.a});
    } else if (kind == 0x80 || (kind == 0x90 && e.b == 0)) {
      auto it = noteOwner.find(ch * 128 + e.a);
      if (it != noteOwner.end()) {
        --sounding[it->second];
        busy[it->second].push_back({e.t + tailOf(it->second), -1});
        if (auto wp = windPart.find(it->second); wp != windPart.end())
          for (auto n = wp->second.rbegin(); n != wp->second.rend(); ++n)
            if (n->key == e.a && n->off > 1e8) { n->off = e.t; break; }
        if (auto sp = synthPart.find(it->second); sp != synthPart.end())
          for (auto n = sp->second.rbegin(); n != sp->second.rend(); ++n)
            if (n->key == e.a && n->off > 1e8) { n->off = e.t; break; }
        if (auto bp = bassPart.find(it->second); bp != bassPart.end())
          for (auto n = bp->second.rbegin(); n != bp->second.rend(); ++n)
            if (n->key == e.a && n->off > 1e8) { n->off = e.t; break; }
        noteOwner.erase(it);
      }
    }
  }
  for (auto& [k, id] : noteOwner) busy[id].push_back({song.ev.back().t + tailOf(id), -1});  // (never released)
  for (auto& [id, notes] : bassPart) {  // (a synth bass: the full voice, or the clean one under a busy line)
    Part& p = parts.at(id);
    const BassLine bl = bassLine(notes);
    std::fprintf(stderr, "  %s %2d: %s\n", p.inst->name, id / 128 + 1, bl.why.c_str());
    if (!bl.clean || std::strstr(p.inst->name, "-clean")) continue;
    if (const Instrument* c = findInstrument((std::string(p.inst->name) + "-clean").c_str())) p.inst = c;
  }
  for (auto& [id, marks] : busy) {
    std::sort(marks.begin(), marks.end(), [](auto& a, auto& b) { return a.first != b.first ? a.first < b.first : a.second < b.second; });
    int now = 0, most = 1;
    for (auto& [t, d] : marks) most = std::max(most, now += d);
    if (parts.count(id)) parts[id].maxPoly = most;
    // (Tines and drums a voice each, with the low keys' second strokes: kTrick below.)
    if (parts.count(id) && id / 128 != 9 && !gReinstrument.empty() && reinstrumented(id % 128, parts[id].inst) &&
        (std::strcmp(parts[id].inst->name, "kalimba") == 0 || std::strcmp(parts[id].inst->name, "steel-drums") == 0)) {
      parts[id].maxPoly = 2 * most;
      parts[id].maxHeld = 2 * parts[id].maxHeld;
    }
  }
  if (!song.title.empty()) std::fprintf(stderr, "%s\n", song.title.c_str());
  std::fprintf(stderr, "%.1f s, %zu parts%s:\n", song.ev.back().t, parts.size(),
               !jazzBand ? "" : shouts ? " (a big band that shouts: the drummer with sticks)" : " (a piano and an upright bass: the snare with brushes)");
  for (auto& [id, p] : parts)
    if (std::strncmp(p.inst->name, "harpsichord", 11) == 0 && !std::getenv("PJ_HPSI_TUNING")) {
      static const char* const kNames[12] = {"C", "C#", "D", "E-flat", "E", "F", "F#", "G", "A-flat", "A", "B-flat", "B"};
      std::fprintf(stderr, "  (the harpsichord tuned just, on %s%s: %s)\n", kNames[song.tonic], song.minor ? " minor" : "",
                   song.keySigned ? "the file's key signature" : "the key its notes fit best");
      break;
    }
  for (auto& [id, p] : parts)
    if (std::strcmp(p.inst->name, "sitar") == 0 && (song.tonic >= 0 || hindustaniPiece().sa >= 0) && knob("PJ_SITAR_SA", 1) > 0) {
      static const char* const kNames[12] = {"C", "C#", "D", "E-flat", "E", "F", "F#", "G", "A-flat", "A", "B-flat", "B"};
      const SitarTuning t = sitarTuning();
      const int sa = (t.shift + 13) % 12;
      const HindustaniPiece& hp = hindustaniPiece();
      if (hp.on && hp.sa >= 0)
        std::fprintf(stderr, "  (the sitar's Sa on %s, the raga's%s)\n", kNames[hp.sa], t.sa == 5 ? ": its open main string" : t.sa ? ": its pancham string and its chikari" : "");
      else
        std::fprintf(stderr, "  (the sitar's Sa on %s, the piece's %s%s %s; its tarafs on the scale)\n", kNames[sa], kNames[song.tonic],
                     song.minor ? " minor" : "", sa == song.tonic ? "the Sa" : "its Pa");
      break;
    }
  // A string band (country, bluegrass): the banjo and the fiddle at least a tenth of the notes, with the acoustic
  // guitars a quarter, and hardly any of an orchestra, brass or distortion guitars. Without drums: bluegrass.
  {
    int pg[16] = {};
    double all = 0, picked = 0, guitars = 0, others = 0, drums = 0;
    std::map<int, double> byProgram;
    for (const Event& e : song.ev) {
      const int ch = e.status & 15;
      if ((e.status & 0xf0) == 0xc0) pg[ch] = e.a;
      if ((e.status & 0xf0) != 0x90 || e.b == 0) continue;
      ++all;
      if (ch == 9) { ++drums; continue; }
      const int p = pg[ch];
      if (p == 105 || p == 110) ++picked;
      if (p == 24 || p == 25) ++guitars;
      ++byProgram[p];
      if (p == 29 || p == 30 || (p >= 40 && p <= 43) || (p >= 48 && p <= 51) || (p >= 56 && p <= 63) ||
          (p >= 68 && p <= 71) || (p >= 80 && p <= 103))
        ++others;
    }
    int band = 0;  // (a banjo alone is no band)
    for (const auto& [p, c] : byProgram) band += c >= 0.03 * all;
    stringBand = band >= 2 && all >= 100 && picked >= 0.1 * all && picked + guitars >= 0.25 * all && others <= 0.1 * all;
    bluegrass = stringBand && drums < 0.02 * all;
    bandPicked = all > 0 ? 100 * picked / all : 0;
  }
  // The director's share of free playing (src/freeplan.h): a half in bluegrass, for its tradition; all of it elsewhere.
  if (song.div > 0) {
    const double share = std::clamp(knob("PJ_DIRECTOR_FREE", bluegrass ? 0.5 : 1.0), 0.0, 1.0);
    const double bar = song.barTicks > 0 ? std::max(1.0, double(song.barTicks) / song.div) : 4.0;
    double from = -1, end = 0;
    int pg[16] = {};
    for (const Event& e : song.ev) {
      const int ch = e.status & 15;
      if ((e.status & 0xf0) == 0xc0) pg[ch] = e.a;
      if ((e.status & 0xf0) != 0x90 || e.b == 0) continue;
      const double b = double(e.tick) / song.div;
      end = std::max(end, b);
      // (the tune begins with the first picker, its pickup before the bar)
      if (from < 0 && ch != 9 && ((pg[ch] >= 24 && pg[ch] <= 31) || pg[ch] == 105)) from = std::ceil(b / bar - 0.01) * bar;
    }
    tuneFrom = from;
    if (from >= 0) freePlan = planFree(share, from, end + 0.01, bar);
    if (!freePlan.on.empty())
      std::fprintf(stderr, "  (the director asks for free playing in %d of %zu fours of bars, the rest picked normally%s)\n", freePlan.count(), freePlan.on.size(),
                   bluegrass ? ", for the tradition" : "");
  }
  // An organ plays in a church, unless -room said otherwise. The timpani belong to a symphony hall
  // (research/timpani.md 12.8b): a piece with timpani plays there, and its organ is then a concert
  // hall's organ, not the timpani brought into a church.
  if (!roomGiven) {
    bool organ = false, timpani = false;
    for (auto& [id, p] : parts) {
      if (std::strcmp(p.inst->family, "organ") == 0) organ = true;
      if (id / 128 != 9 && id % 128 == 47) timpani = true;  // (General MIDI program 48, counted from 0)
      // (or a part the track names made timpani: the Christmas Oratorio's "Timpani" track on a
      // drum channel. Its quick, many-voiced choruses under the church's 4 s were messy, the owner
      // 2026-12-12; the concert hall's 2 s keeps them clear. PJ_ROOM_NAMED_TIMP=0: by program only.)
      if (knob("PJ_ROOM_NAMED_TIMP", 1) > 0 && std::strcmp(p.inst->name, "timpani") == 0) timpani = true;
    }
    // Electronic music, pop and rock: a record, mixed in the studio, a ballad's room larger (src/bandroom.h). Before
    // the timpani and the organ: a pop song's one timpani roll does not take it to the concert hall, nor
    // its organ to church. Arabic pop keeps its small hall, a string band its own.
    if (knob("PJ_BAND_ROOM", 1) > 0 && !(tunedToMaqam() && knob("PJ_MAQAM_ROOM", 1) > 0) && !stringBand && room && std::strcmp(room->name, "hall") == 0) {
      BandRoomInput in;
      int prg[16] = {}, kits[128] = {};
      double t0 = -1, t1 = 0, tEnd = 0, beats = 0;
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) prg[ch] = e.a & 127;
        if (kind != 0x90 || e.b == 0) continue;
        tEnd = std::max(tEnd, e.t);
        if (ch != 9) { ++in.notes[prg[ch]]; continue; }
        ++in.drums[e.a & 127];
        ++kits[prg[9]];
        if (t0 < 0) t0 = e.t;
        t1 = std::max(t1, e.t);
        if (e.a >= 37 && e.a <= 40) in.backs.push_back({e.t, e.b});
      }
      for (size_t i = 0; i < song.tempo.size(); ++i) {
        const double a = song.tempo[i].t, b = i + 1 < song.tempo.size() ? std::min(song.tempo[i + 1].t, tEnd) : tEnd;
        if (b > a) beats += (b - a) / song.tempo[i].len;
      }
      if (beats > 0) in.quarter = tEnd / beats;
      in.kit = int(std::max_element(kits, kits + 128) - kits);
      in.drumSecs = t0 >= 0 ? t1 - t0 : 0;
      in.pop = popPiece() && knob("PJ_POP_ROOM", 1) > 0;
      in.jazz = jazzPiece() || jazzBand;
      recordRoom = bandRoom(in);
    }
    if (recordRoom.studio) {
      jazzRoom = recordRoom.room;
      room = &jazzRoom;
      std::fprintf(stderr, "  (%s)\n", recordRoom.why.c_str());
    } else if (timpani) {
      room = findRoom("concert");
      std::fprintf(stderr, organ ? "  (timpani and an organ: in the concert hall)\n" : "  (timpani: in the concert hall)\n");
    } else if (organ) {
      // (chamber music with an organ under it, a handful of lines: a room, and a positive organ)
      std::vector<OrganNote> on;
      int pg[16] = {};
      for (const Event& e : song.ev) {
        if ((e.status & 0xf0) == 0xc0) pg[e.status & 15] = e.a;
        const Instrument* in = (e.status & 15) == 9 ? nullptr : forProgram(pg[e.status & 15]);
        if ((e.status & 0xf0) == 0x90 && e.b > 0 && in && std::strcmp(in->name, "organ-plan") == 0)
          on.push_back({e.track, long(e.tick), long(e.tick) + song.div, e.a});
      }
      const OrganCompany company = organCompany(song);
      // (A dense piece, or a dense passage anywhere in it: the organ is a concert hall's, not a
      // church's. The owner, 2026-12-12: the Christmas Oratorio's quick, many-voiced choruses
      // were messy under the church's 4 s. The most notes begun in any 4 s, the church's
      // reverberation time, over 4: the oratorio's six parts 41-62 a second, the Passacaglia
      // BWV 582's last variations 52; every other organ piece of the collection 33 or fewer, its
      // trio sonatas 13-18. PJ_ORGAN_DENSE: the threshold in notes a second, 0: always the church.)
      // (An organ alone stays in the church however dense, the owner 2026-12-12: its music is
      // written for the church's room, the Passacaglia's last variations too.)
      const double denseAt = knob("PJ_ORGAN_DENSE", 36.0);
      bool organOnly = true;
      for (auto& [pid, pp] : parts)
        if (std::strcmp(pp.inst->family, "organ") != 0) organOnly = false;
      double densest = 0;
      if (denseAt > 0) {
        std::vector<double> ts;
        for (const Event& e : song.ev)
          if ((e.status & 0xf0) == 0x90 && e.b > 0 && (e.status & 15) != 9) ts.push_back(e.t);
        std::sort(ts.begin(), ts.end());
        for (size_t i = 0, j = 0; i < ts.size(); ++i) {
          while (ts[i] - ts[j] > 4.0) ++j;
          densest = std::max(densest, (i - j + 1) / 4.0);
        }
      }
      if (!on.empty() && organIsContinuo(on, company) && organCompanyIsChamber(company)) {
        room = findRoom("hall");
        std::fprintf(stderr, "  (chamber music over an organ's continuo: in the hall, on a positive organ)\n");
      } else if (!organOnly && dir.style == Direction::kBaroque && knob("PJ_CANTATA_ROOM", 1) > 0) {
        // Baroque cantata/oratorio with organ + orchestra/choir (OrchestraReview Together p.1535):
        // Bach's occupied Thomaskirche sat near 1.8-2.0 s, not a 4.0 s stone cathedral that smears 3/8 runs.
        room = findRoom("concert");
        std::fprintf(stderr, "  (Baroque cantata/oratorio with organ: in the concert/Thomaskirche acoustic)\n");
      } else if (denseAt > 0 && densest >= denseAt && !organOnly) {
        room = findRoom("concert");
        std::fprintf(stderr, "  (an organ, but dense: %.0f notes a second at the most: in the concert hall, on its organ)\n", densest);
      } else {
        room = findRoom("church");
        std::fprintf(stderr, "  (an organ: in the church)\n");
      }
    } else if (tunedToMaqam() && knob("PJ_MAQAM_ROOM", 1) > 0) {
      // (Arabic and Middle Eastern music: a smaller hall, the owner 2026-11-30: a house's, not a concert's.
      // Arabic pop too. PJ_MAQAM_ROOM=0: the hall, or pop's studio, as before.)
      room = findRoom("smallhall");
      std::fprintf(stderr, "  (Arabic or Middle Eastern music: in the small hall)\n");
    } else if (popPiece() && knob("PJ_POP_ROOM", 1) > 0) {
      // (Pop is a studio's sound, its reverberation modest for every instrument (the owner,
      // 2026-11-29); PopDrums.md 0. PJ_POP_ROOM=0: the hall as before.)
      room = findRoom("studio");
      std::fprintf(stderr, "  (pop: in the studio, the reverberation kept modest)\n");
    } else if ((jazzPiece() || jazzBand) && room && std::strcmp(room->name, "hall") == 0 && knob("PJ_JAZZ_ROOM", 1) > 0) {
      // (Jazz by its tempo, the owner 2026-11-30: "fast jazz should use small hall, ballads can still
      // use the hall"; and of a piece at 190 a minute: "better with small hall". The hall's 1.8 s
      // runs fast notes together. A ballad (the director's: under PJ_JAZZ_ROOM_SLOW 80 a minute)
      // keeps the hall; from PJ_JAZZ_ROOM_FAST 160 a minute up the small hall; between them a
      // room between the two, its volume, decay and microphone distance their geometric means
      // by the tempo's logarithm. The tempo: the quarter's length over the piece, as the director
      // takes it. PJ_JAZZ_ROOM=0: the hall as before.)
      double tEnd = 0;
      for (const Event& e : song.ev)
        if ((e.status & 0xf0) == 0x90 && e.b > 0) tEnd = std::max(tEnd, e.t);
      double beats = 0;
      for (size_t i = 0; i < song.tempo.size(); ++i) {
        const double t0 = song.tempo[i].t, t1 = i + 1 < song.tempo.size() ? std::min(song.tempo[i + 1].t, tEnd) : tEnd;
        if (t1 > t0) beats += (t1 - t0) / song.tempo[i].len;
      }
      const double bpm = tEnd > 0 && beats > 0 ? 60 * beats / tEnd : 120;
      const double slow = knob("PJ_JAZZ_ROOM_SLOW", 80), fast = std::max(knob("PJ_JAZZ_ROOM_FAST", 160), slow + 1);
      const double f = std::clamp(std::log(bpm / slow) / std::log(fast / slow), 0.0, 1.0);
      if (f > 0) {
        const RoomSpec& a = *room;
        const RoomSpec& b = *findRoom("smallhall");
        jazzRoom = f >= 1 ? b : a;
        if (f < 1) {
          jazzRoom.volume = a.volume * std::pow(b.volume / a.volume, f);
          jazzRoom.rt60 = a.rt60 * std::pow(b.rt60 / a.rt60, f);
          jazzRoom.listener = a.listener * std::pow(b.listener / a.listener, f);
        }
        room = &jazzRoom;
        std::fprintf(stderr, f >= 1 ? "  (fast jazz, %.0f a minute: in the small hall (%.0f m3, %.2f s))\n"
                                    : "  (jazz at %.0f a minute: in a room between the hall and the small hall (%.0f m3, %.2f s))\n",
                     bpm, jazzRoom.volume, jazzRoom.rt60);
      } else {
        std::fprintf(stderr, "  (a jazz ballad, %.0f a minute: in the hall)\n", bpm);
      }
    } else if (room && std::strcmp(room->name, "hall") == 0 && knob("PJ_STRINGBAND_ROOM", 1) > 0) {
      // (Country and bluegrass, a string band, read above. The owner,
      // 2026-12-01, of Wabash: "should be played in a smaller hall or studio". PJ_STRINGBAND_ROOM=0: the
      // hall as before; 2: the studio.)
      if (stringBand) {
        const bool studio = knob("PJ_STRINGBAND_ROOM", 1) >= 2;
        room = findRoom(studio ? "studio" : "smallhall");
        std::fprintf(stderr, "  (a string band, the banjo and the fiddle %.0f %% of the notes: in the %s)\n", bandPicked,
                     studio ? "studio" : "small hall");
      }
    }
  }
  // The guitars' tunings and capos, once a part for the piece (src/gtrtune.h, research/guitar_tuning_capo.md): the director's
  // choice from the style, the key and its mode, the mood, the complexity (the priors) and the notes (the open strings against
  // the piece's sound, the part on the strings). PJ_GTR_TUNING, PJ_GTR_CAPO, PJ_GTR_RULE. Standard without a capo: nothing changes.
  // The electric basses' tunings, once a part for the piece (src/basstune.h): standard, drop D, or the five-string, from the part's
  // notes under E1 and the style. PJ_EBASS_TUNING. Standard: nothing changes.
  {
    std::vector<TuneNote> all;
    std::map<int, std::vector<TuneNote>> byPart;
    std::map<int, std::pair<size_t, int>> on;  // (channel * 128 + key -> the note, its part)
    int prg[16] = {};
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (e.status >= 0xf0) continue;
      if (kind == 0xc0) prg[ch] = e.a;
      if (ch == 9 || (kind != 0x90 && kind != 0x80) || e.skip) continue;
      const int k = ch * 128 + e.a;
      if (auto it = on.find(k); it != on.end()) {
        all[it->second.first].off = e.t;
        on.erase(it);
      }
      if (kind == 0x90 && e.b > 0) {
        on[k] = {all.size(), ch * 128 + prg[ch]};
        all.push_back({e.t, e.t + 0.25, e.a, e.b});
      }
    }
    std::vector<int> partOf(all.size(), -1);
    {
      // (each note's part, by the program in force at its start)
      int pr[16] = {};
      size_t n = 0;
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (e.status >= 0xf0) continue;
        if (kind == 0xc0) pr[ch] = e.a;
        if (ch == 9 || kind != 0x90 || e.b == 0 || e.skip) continue;
        if (n < all.size()) partOf[n++] = ch * 128 + pr[ch];
      }
    }
    for (size_t i = 0; i < all.size(); ++i) byPart[partOf[i]].push_back(all[i]);
    std::vector<double> qs;
    for (const Song::Tempo& x : song.tempo) qs.push_back(x.len);
    std::sort(qs.begin(), qs.end());
    for (auto& [id, p] : parts) {
      if (id / 128 == 9 || !guitarInstrument(*p.inst) || guitarHarmonics(*p.inst) || byPart[id].empty()) continue;
      TuneInput in;
      in.inst = p.inst->name;
      in.part = byPart[id];
      in.all = all;
      in.tonic = song.tonic;
      in.minor = song.minor;
      in.quarter = qs.empty() ? 0.5 : qs[qs.size() / 2];
      in.jazz = jazzPiece();
      in.amped = ampedPiece();
      in.pop = popPiece();
      in.latin = latinPiece;
      in.stringBand = stringBand;
      in.bluegrass = bluegrass;
      in.ballad = dir.ballad;
      in.frets = guitarSpec(*p.inst).frets;
      const TuneChoice c = chooseGuitarTuning(in);
      std::fprintf(stderr, "  guitar  %2d: %s tuned: %s\n", id / 128 + 1, p.inst->name, c.summary.c_str());
      if (!c.t.standard()) guitarTunings[id] = c.t;
    }
    for (auto& [id, p] : parts) {
      if (id / 128 == 9 || !(electricBassInstrument(*p.inst) || fretlessBassInstrument(*p.inst)) || byPart[id].empty()) continue;
      BassTuneInput in;
      in.inst = p.inst->name;
      in.part = byPart[id];
      in.jazz = jazzPiece();
      in.amped = ampedPiece();
      in.pop = popPiece();
      in.latin = latinPiece;
      in.ballad = dir.ballad;
      const BassTuneChoice c = chooseBassTuning(in);
      std::fprintf(stderr, "  bass    %2d: %s tuned: %s\n", id / 128 + 1, p.inst->name, c.summary.c_str());
      if (!c.t.standard()) bassTunings[id] = c.t;
    }
    if (knob("PJ_GTR_CHOOSEONLY", 0) > 0) std::exit(0);  // (the choice alone, for surveys: tools/gtrtune_survey.py)
  }
  return true;
}

}  // namespace playsong
}  // namespace pajupilli
