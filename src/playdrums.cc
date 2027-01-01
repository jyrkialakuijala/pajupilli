// A step of playing a file (src/midifile.cc playMidiFile, src/playsong.h): the drummer and the percussionists from the
// file's strokes, and what the channels hold before the director reads them.
#include "playsong.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "band.h"
#include "cowbellplan.h"
#include "drumkit.h"
#include "drummachine.h"
#include "guitarinst.h"
#include "heard.h"
#include "knob.h"
#include "songclock.h"
#include "vmath.h"

namespace pajupilli {
namespace playsong {

void planDrums(PlaySong& play) {
  auto& song = play.song;
  auto& jazzBand = play.jazzBand;
  auto& shouts = play.shouts;
  auto& hornsShout = play.hornsShout;
  auto& breathAt = play.breathAt;
  auto& drumsGain = play.drumsGain;
  static const bool kJazzKit = knob("PJ_KIT_JAZZ", 1) > 0;
  const auto kitProg = [&](int program) { return play.kitProg(program); };
  const auto kitOf = [&](int program) { return play.kitOf(program); };
  {
    // The piece's kit: its drum channel's at the first stroke (the drums' gains are that kit's: drumkit.h).
    int pr9 = 0;
    for (const Event& e : song.ev) {
      if ((e.status & 15) != 9) continue;
      if ((e.status & 0xf0) == 0xc0) pr9 = e.a;
      if ((e.status & 0xf0) == 0x90 && e.b > 0) break;
    }
    setDrumKitNow(kitOf(pr9));
    // (the owner 2026-12-29, of a shouting band's sticks: "the drums are still quiet in B, could be 1.3 db higher";
    // PJ_SHOUT_DRUMS_DB; over single horns' parts "perhaps 1 db too loud", 2026-12-31: PJ_SHOUT_DRUMS_HORNS_DB)
    if (jazzBand && shouts && kitOf(pr9) == Kit::kStandard) drumsGain = float(fastPow(10.0, (hornsShout ? knob("PJ_SHOUT_DRUMS_HORNS_DB", 0.3) : knob("PJ_SHOUT_DRUMS_DB", 1.3)) / 20));
    if (kJazzKit && !jazzBand && kitFor(pr9) == Kit::kJazz && !brushKitWanted())
      std::fprintf(stderr, "  (drums: the file's Jazz kit: the jazz drummer, the brushed snare)\n");
    if (orchestraKit(kitProg(pr9))) std::fprintf(stderr, "  (drums: the file's Orchestra kit: timpani on 41 .. 53, the concert drums)\n");
    if (const int machine = machineKit(pr9)) std::fprintf(stderr, "  (drums: the file's %s kit: the drum machine's circuits, the rest from the Standard kit)\n", machine == 26 ? "TR-909" : machine == 25 ? "Analog" : "Electronic");
  }
  // With the brushed snare the drummer now and then swirls a brush on a cymbal
  // for a few bars (drumkit.h: planCymbalSwirls): its own held keys on the drum channel.
  {
    std::vector<DrumPlanNote> notes;
    int pr[16] = {};
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      else if (kind == 0x90 && e.b > 0) notes.push_back({e.t, e.a, e.b, ch == 9, kitOf(pr[9])});
    }
    std::vector<DrumTempo> tm;
    for (const Song::Tempo& x : song.tempo) tm.push_back({x.t, x.beat, x.len});
    SongClock::get().melody = melodyActivity(notes, tm);
    std::vector<CymbalSwirl> sw = planCymbalSwirls(notes, tm, song.gs, song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0);
    // The drummer listens (the author, 2026-11-26: "how loud is the dynamic at any given place and the
    // velocity may need to be interpreted within that context -- especially ... swooshing on the cymbal
    // can easily be too loud"): how hard the pitched parts play around a moment (their keys' mean
    // velocity from a second before to a second after; none there: the song's).
    auto bandVel = [&](double t0, double t1) {
      double sum = 0, all = 0;
      int n = 0, na = 0;
      for (const DrumPlanNote& nn : notes) {
        if (nn.drum) continue;
        all += nn.velocity; ++na;
        if (nn.t >= t0 - 1 && nn.t <= t1 + 1) { sum += nn.velocity; ++n; }
      }
      return n >= 3 ? sum / n : na ? all / na : 64.0;
    };
    // (a swirl is a decoration under the band: no louder than PJ_SWIRL_UNDER, 0.7, of what the band plays there)
    {
      static const double kUnder = knob("PJ_SWIRL_UNDER", 0.7);
      for (CymbalSwirl& q : sw) {
        const int cap = std::max(12, int(kUnder * bandVel(q.on, q.off)));
        if (q.velocity > cap) q.velocity = cap;
      }
    }
    // The brushes' tapping hand listens (the author, 2026-11-28: the taps "could thin out under a singer or a
    // bass solo and answer the soloist's phrase ends"; JazzDrumming.md 4). Read from the whole song, in beats:
    //   - the lead: the lead singers' parts; without one, the winds that play one note at a time;
    //   - under a singer's phrase (from half a beat before it to its end) the taps are thinned;
    //   - a phrase end (three notes or more, then two beats or more of the lead's silence): an answer, from
    //     half a beat after the last note (the last consonant is not covered) for at most two beats, over
    //     half a beat before the lead comes back;
    //   - a bass solo: two bars or more with no lead in them, in which the bass begins six notes or more a
    //     bar or plays a fourth or more above its usual place, and the others begin no more notes than it.
    // PJ_SNARE_TAPS_LISTEN=0: the figures as they come, whatever the band plays.
    SongClock::get().tapCues.clear();
    SongClock::get().swirlTurns.clear();
    SongClock::get().swirlLate.clear();
    SongClock::get().swirlDeep.clear();
    SongClock::get().pulses.clear();
    SongClock::get().handKept.clear();
    SongClock::get().rideKept.clear();
    SongClock::get().rideBrushed.clear();
    SongClock::get().figures.clear();
    SongClock::get().snareStrokes.clear();
    SongClock::get().jazz = false;
    SongClock::get().bandLate.clear();
    SongClock::get().beatsPerBar = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
    if (knob("PJ_SNARE_TAPS_LISTEN", 1) > 0 && !song.tempo.empty()) {
      auto beatAt = [&](double t) {
        const Song::Tempo* x = &song.tempo.front();
        for (const Song::Tempo& y : song.tempo) if (y.t <= t) x = &y;
        return x->beat + (t - x->t) / x->len;
      };
      struct Sp { double on, off; int key; };
      std::map<int, std::vector<Sp>> byPart;  // channel * 128 + program
      {
        int pg[16] = {};
        std::map<int, std::pair<int, size_t>> open;  // channel * 128 + key -> (part, its span)
        for (const Event& e : song.ev) {
          const int ch = e.status & 15, kind = e.status & 0xf0;
          if (kind == 0xc0) pg[ch] = e.a;
          if (ch == 9 || (kind != 0x90 && kind != 0x80)) continue;
          auto it = open.find(ch * 128 + e.a);
          if (it != open.end()) { byPart[it->second.first][it->second.second].off = beatAt(e.t); open.erase(it); }
          if (kind == 0x90 && e.b > 0) {
            std::vector<Sp>& v = byPart[ch * 128 + pg[ch]];
            v.push_back({beatAt(e.t), beatAt(e.t) + 1, e.a});
            open[ch * 128 + e.a] = {ch * 128 + pg[ch], v.size() - 1};
          }
        }
      }
      std::vector<Sp> lead, bass, rest;
      bool sung = false;
      for (int pass = 0; pass < 2 && lead.empty(); ++pass)  // (the singers; without one, the single-line winds)
        for (const auto& [id, v] : byPart) {
          const Instrument* in = forProgram(id % 128);
          if (!in || v.size() < 8) continue;
          const bool singer = std::strcmp(in->name, "voice-lead") == 0 && knob("PJ_SINGER", 1) > 0;
          const int fam = bandFamily(in->family, in->name);
          bool wind = fam == kBandFlute || fam == kBandBrass || fam == kBandReed || fam == kBandClarinet;
          if (wind) {
            size_t chord = 0;
            for (size_t i = 1; i < v.size(); ++i) chord += v[i].on - v[i - 1].on < 0.05;
            wind = 10 * chord < v.size();
          }
          if (pass == 0 ? singer : wind) lead.insert(lead.end(), v.begin(), v.end()), sung = pass == 0;
        }
      for (const auto& [id, v] : byPart) {
        const Instrument* in = forProgram(id % 128);
        if (!in) continue;
        const bool isBass = bandFamily(in->family, in->name) == kBandBass && std::strcmp(in->name, "voice-lead") != 0;
        std::vector<Sp>& to = isBass ? bass : rest;
        to.insert(to.end(), v.begin(), v.end());
      }
      auto byOn = [](const Sp& a, const Sp& b) { return a.on < b.on; };
      std::sort(lead.begin(), lead.end(), byOn);
      std::sort(bass.begin(), bass.end(), byOn);
      std::vector<SongClock::TapCue> cues;
      int answers = 0, phrases = 0, soloBars = 0;
      // (the lead's phrases: notes with less than two beats of silence between them)
      for (size_t i = 0; i < lead.size();) {
        size_t j = i;
        double end = lead[i].off;
        while (j + 1 < lead.size() && lead[j + 1].on < end + 2) end = std::max(end, lead[++j].off);
        const double next = j + 1 < lead.size() ? lead[j + 1].on : 1e18;
        if (sung) cues.push_back({lead[i].on - 0.5, end + 0.5, SongClock::kTapThin}), ++phrases;
        const double a0 = end + 0.5, a1 = std::min(a0 + 2, next - 0.5);
        if (j - i + 1 >= 3 && a1 - a0 >= 0.6) cues.push_back({a0, a1, SongClock::kTapAnswer}), ++answers;
        i = j + 1;
      }
      // (the bass solo, by the bar)
      if (bass.size() >= 16) {
        std::vector<int> keys;
        for (const Sp& x : bass) keys.push_back(x.key);
        std::nth_element(keys.begin(), keys.begin() + keys.size() / 2, keys.end());
        const int usual = keys[keys.size() / 2];
        const int bars = int(bass.back().on / 4) + 1;
        std::vector<int> nb(bars, 0), nr(bars, 0), high(bars, 0);
        std::vector<char> led(bars, 0);
        for (const Sp& x : bass) { ++nb[int(x.on / 4)]; high[int(x.on / 4)] += x.key >= usual + 5; }
        for (const Sp& x : rest) if (x.on >= 0 && int(x.on / 4) < bars) ++nr[int(x.on / 4)];
        for (const Sp& x : lead)
          for (int b = std::max(0, int(x.on / 4)); b < bars && 4 * b < x.off; ++b) led[b] = 1;
        for (int b = 0; b < bars;) {
          auto solo = [&](int q) { return !led[q] && nb[q] >= 2 && (nb[q] >= 6 || 2 * high[q] >= nb[q]) && nr[q] <= nb[q]; };
          int e = b;
          while (e < bars && solo(e)) ++e;
          if (e - b >= 2) cues.push_back({4.0 * b, 4.0 * e, SongClock::kTapHush}), soloBars += e - b;
          b = std::max(e, b + 1);
        }
      }
      // (in order, none overlapping: a bass solo over everything, an answer over the thinning)
      auto rank = [](int k) { return k == SongClock::kTapHush ? 0 : k == SongClock::kTapAnswer ? 1 : 2; };
      std::sort(cues.begin(), cues.end(), [&](const SongClock::TapCue& a, const SongClock::TapCue& b) {
        return rank(a.kind) != rank(b.kind) ? rank(a.kind) < rank(b.kind) : a.b0 < b.b0;
      });
      std::vector<SongClock::TapCue>& out = SongClock::get().tapCues;
      for (SongClock::TapCue c : cues) {  // (each cut to what the earlier, stronger ones leave of it)
        std::vector<SongClock::TapCue> parts{c};
        for (const SongClock::TapCue& o : out) {
          std::vector<SongClock::TapCue> nx;
          for (const SongClock::TapCue& q : parts) {
            if (o.b1 <= q.b0 || o.b0 >= q.b1) { nx.push_back(q); continue; }
            if (q.kind == SongClock::kTapAnswer) continue;  // (an answer is whole or not played)
            if (o.b0 > q.b0) nx.push_back({q.b0, o.b0, q.kind});
            if (o.b1 < q.b1) nx.push_back({o.b1, q.b1, q.kind});
          }
          parts.swap(nx);
        }
        out.insert(out.end(), parts.begin(), parts.end());
      }
      std::sort(out.begin(), out.end(), [](const SongClock::TapCue& a, const SongClock::TapCue& b) { return a.b0 < b.b0; });
      if (!out.empty() && (jazzBand || brushKitWanted()))
        std::fprintf(stderr, "  (the brushes' taps listen: %s%d phrase ends answered, %d bars of bass solo with only the lightest taps)\n",
                     sung ? strf("thinned under the singer's %d phrases, ", phrases).c_str() : "", answers, soloBars);
    }
    // The ending (the author, 2026-11-26: "the swoosh has to stop before the final note, it cannot
    // continue over it, perhaps there can be a snare, kick and crash to indicate the end instead").
    // The final note: the last notes of the pitched parts, from the first of those begun within a
    // second of the very last. A swirl is over two bars before it (a swirl left under a second
    // long is not played at all), and with brushes the drummer marks the final note with the snare,
    // the bass drum and a crash, unless the file's own drums already strike there. PJ_SWIRL_END=0: as before.
    SongClock::get().brushEnd = 1e18;
    // A stroke the drummer adds, on the tick its time is on, and at that tick's time: the director moves the piece by its
    // ticks, and stays out of one whose times are not theirs (until 2026-12-30 it left every piece with an added ending).
    bool added = false;
    const auto onTick = [&](double& t) {  // (a time's tick; the time set to it)
      uint64_t tick = 0;
      if (!song.tempo.empty()) {
        size_t k = 0;
        while (k + 1 < song.tempo.size() && song.tempo[k + 1].t <= t) ++k;
        const Song::Tempo& x = song.tempo[k];
        tick = uint64_t(std::max(0L, std::lround((x.beat + (t - x.t) / x.len) * song.div)));
        t = x.t + (double(tick) / song.div - x.beat) * x.len;
      }
      return tick;
    };
    auto stroke = [&](double t, int status, int key, int vel) {
      const uint64_t tick = onTick(t);
      song.ev.push_back({t, 0, uint8_t(status), uint8_t(key), uint8_t(vel)});
      song.ev.back().tick = tick;
      added = true;
    };
    if (knob("PJ_SWIRL_END", 1) > 0) {
      // (the final note: the last chord, three or more pitched notes begun together (each within 60 ms of
      // the one before) in the song's last three seconds, a pickup into it or a late grace note after it
      // not counted; no such chord: the first note begun within a second of the very last)
      double last = -1, final = -1;
      std::vector<double> ons;
      for (const DrumPlanNote& nn : notes)
        if (!nn.drum) ons.push_back(nn.t);
      std::sort(ons.begin(), ons.end());
      if (!ons.empty()) last = ons.back();
      for (size_t e = ons.size(); e > 0 && final < 0 && ons[e - 1] >= last - 3.0;) {
        size_t b = e - 1;
        while (b > 0 && ons[b] - ons[b - 1] <= 0.06) --b;
        if (e - b >= 3) final = ons[b];
        e = b;
      }
      for (const DrumPlanNote& nn : notes)
        if (final < 0 && !nn.drum && nn.t >= last - 1.0) final = nn.t;
      const bool drummer = jazzBand || brushKitWanted() || !sw.empty();
      // The ending sequence (the author, 2026-11-28: "if there is an ending sequence where the playing
      // gets more simple and less rhythmical, we don't want the jazz swoosh to be played in that ending
      // sequence"). In the files it is where the rhythm section stops keeping time: the bass stops
      // walking, the drums fall silent or nearly, the piano plays on alone (often more notes, not
      // fewer). Counted back from the final note a bar at a time: the rhythm section's notes (the
      // file's drums and its bass parts, programs 32-39) and the pitched parts' (chords counted once:
      // begun within 60 ms); a bar is the ending's when its rhythm section plays at most a third of the
      // body's median bar, or both it and the pitched parts at most half. The run of such bars just
      // before the final note (up to 32; the file's drums must play in its body; PJ_SWIRL_CODA=0: none,
      // =2: the counts) is the ending, and no swirl is played in it (on the bushgrafts files: 31 of
      // 169 with drums, mostly the band's last bars with the piano alone).
      double cut = -1;
      if (final > 0) {
        const double bar = 4 * (song.tempo.empty() ? 0.5 : song.tempo.back().len);
        cut = final - 2 * bar;
        if (knob("PJ_SWIRL_CODA", 1) > 0 && !song.tempo.empty()) {
          auto beatAt = [&](double t) {
            const Song::Tempo* x = &song.tempo.front();
            for (const Song::Tempo& y : song.tempo) if (y.t <= t) x = &y;
            return x->beat + (t - x->t) / x->len;
          };
          auto timeAt = [&](double b) {
            const Song::Tempo* x = &song.tempo.front();
            for (const Song::Tempo& y : song.tempo) if (y.beat <= b) x = &y;
            return x->t + (b - x->beat) * x->len;
          };
          const double fb = beatAt(final), bb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4;  // (beats a bar)
          std::vector<int> rhythm, pitched;  // ([k]: the bar [fb - bb (k + 1), fb - bb k))
          int prg[16] = {};
          double lastOn = -1;
          for (const Event& e : song.ev) {
            const int ch = e.status & 15, kind = e.status & 0xf0;
            if (kind == 0xc0) prg[ch] = e.a;
            if (kind != 0x90 || e.b == 0 || e.skip || e.t >= final - 0.03) continue;
            const int k = int((fb - beatAt(e.t)) / bb);
            if (k < 0) continue;
            if (int(rhythm.size()) <= k) rhythm.resize(k + 1, 0), pitched.resize(k + 1, 0);
            if (ch == 9 || (prg[ch] >= 32 && prg[ch] <= 39)) ++rhythm[k];
            if (ch != 9) {
              if (e.t - lastOn > 0.06) ++pitched[k];
              lastOn = e.t;
            }
          }
          bool drums = false;
          for (const Event& e : song.ev)
            if ((e.status & 0xf0) == 0x90 && (e.status & 15) == 9 && e.b > 0 && e.t < timeAt(fb - 8 * bb)) drums = true;
          if (rhythm.size() >= 12 && drums) {
            auto median = [](std::vector<int> v) {
              std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end());
              return v[v.size() / 2];
            };
            const int rm = median(std::vector<int>(rhythm.begin() + 8, rhythm.end()));
            const int pm = median(std::vector<int>(pitched.begin() + 8, pitched.end()));
            if (knob("PJ_SWIRL_CODA", 1) > 1) {
              std::string c;
              for (size_t k = 0; k < std::min<size_t>(rhythm.size(), 24); ++k) c += " " + std::to_string(rhythm[k]) + "/" + std::to_string(pitched[k]);
              std::fprintf(stderr, "  (the ending's bars, back from the final note, rhythm/pitched:%s; the body's median %d/%d)\n", c.c_str(), rm, pm);
            }
            int run = 0;
            while (rm >= 4 && run < 32 && run < int(rhythm.size()) &&
                   (3 * rhythm[run] <= rm || (2 * pitched[run] <= pm && 2 * rhythm[run] <= rm)))
              ++run;
            const double start = timeAt(fb - bb * run);
            if (start < cut) {
              std::fprintf(stderr, "  (the brushes: an ending sequence of %d bars from %.1f s, the rhythm section thinned: no swirls in it)\n", run, start);
              cut = start;
            }
          }
        }
        // (the snare's own circling brush, and a swirl the file holds, stop there too: any band, any kit)
        SongClock::get().brushEnd = cut;
        // (said only where a drum plays: an organ's or a choir's log has no brushes to stop; OrchestraReview, keyboards 13)
        if (std::any_of(notes.begin(), notes.end(), [](const DrumPlanNote& nn) { return nn.drum; }))
          std::fprintf(stderr, "  (the brushes: the final note at %.1f s; no brush swirls from %.1f s)\n", final, cut);
      }
      if (final > 0 && drummer) {
        const double bar = 4 * (song.tempo.empty() ? 0.5 : song.tempo.back().len);
        for (size_t q = 0; q < sw.size();) {
          if (sw[q].off > cut) sw[q].off = cut;
          if (sw[q].off - sw[q].on < 1.0) {
            std::fprintf(stderr, "  (the brushes: no swirl into the ending, from %.1f s)\n", sw[q].on);
            sw.erase(sw.begin() + q);
          } else ++q;
        }
        // A proper ending for the drummer of a jazz band (JazzDrumming.md): the file's time-keeping
        // does not run on over the final note (with brushes every such stroke is a sweep, a swoosh
        // under the last chord). Nothing of the drums after the final note; the beat before it left
        // open (the breath); before that a setup figure, three snare strokes in a triplet growing
        // into it, so that the final hit is no surprise.
        if (jazzBand || brushKitWanted()) {
          const double beat = bar / 4;
          int after = 0, open = 0, kept = 0;
          // (what the drummer plays with the held chord stays: a roll, six strokes or more on one drum each within 0.13 s of
          // the last (not a brushed snare's: sweeps), and the hit that ends the chord with the band)
          std::set<const Event*> keep;
          {
            std::map<int, std::vector<const Event*>> by;
            std::set<int> sounding;
            double end = -1;
            for (const Event& e : song.ev) {
              const int ch = e.status & 15, kind = e.status & 0xf0, id = ch * 128 + e.a;
              if (kind != 0x90 && kind != 0x80) continue;
              if (ch == 9) {
                if (kind == 0x90 && e.b > 0 && e.t > final + 0.03 && !(brushKitWanted() && (e.a == 38 || e.a == 40))) by[e.a].push_back(&e);
              } else if (kind == 0x90 && e.b > 0) {
                if (std::fabs(e.t - final) <= 0.06) sounding.insert(id);
              } else if (e.t > final && sounding.erase(id)) {
                end = std::max(end, e.t);
              }
            }
            for (const auto& [key, v] : by) {
              const bool timeKey = key == 42 || key == 44 || key == 46 || key == 51 || key == 53 || key == 59;
              for (size_t a = 0, b; a < v.size(); a = b) {
                for (b = a + 1; b < v.size() && v[b]->t - v[b - 1]->t < 0.13;) ++b;
                for (size_t k = a; k < b; ++k)
                  if ((b - a >= 6 && v[k]->t < end + 0.05) || (!timeKey && end > final + 1 && std::fabs(v[k]->t - end) < 0.05)) keep.insert(v[k]);
              }
            }
          }
          for (Event& e : song.ev) {
            if ((e.status & 15) != 9 || (e.status & 0xf0) != 0x90 || e.b == 0) continue;
            if (keep.count(&e)) { ++kept; continue; }
            if (e.t > final + 0.03) { e.skip = true; ++after; }
            else if (e.t > final - 0.95 * beat && e.t < final - 0.03) { e.skip = true; ++open; }
          }
          for (int q = 0; q < 3; ++q) {
            const double t = final - 2 * beat + q * beat / 3;
            stroke(t, 0x99, 38, std::clamp(int(bandVel(final - 1, final)) - 14 + 9 * q, 24, 100));
            stroke(t + 0.08, 0x89, 38, 0);
          }
          // The pianist and the bassist breathe with the drummer: what they hold into the final note is let go 0.35 of a beat before
          // it, the pedal too; not where one of them plays on in that last beat, a line into the chord. PJ_END_BREATH 0: as written.
          if (knob("PJ_END_BREATH", 1) > 0) {
            const double let = final - 0.35 * beat;
            int pg[16] = {};
            bool down[16] = {}, line = false;
            std::vector<Event*> offs;
            std::vector<uint8_t> pedals;
            const auto rhythm = [&](int ch) { return ch != 9 && (pg[ch] <= 5 || (pg[ch] >= 32 && pg[ch] <= 39)); };
            std::map<int, double> since;
            for (Event& e : song.ev) {
              const int ch = e.status & 15, kind = e.status & 0xf0, id = ch * 128 + e.a;
              if (kind == 0xc0) pg[ch] = e.a;
              if (e.t > final + 0.06 || !rhythm(ch)) continue;
              if (kind == 0xb0 && e.a == 64 && e.t < let) down[ch] = e.b >= 64;
              if (kind == 0x90 && e.b > 0 && !e.skip) {
                line |= e.t > final - 0.95 * beat && e.t < final - 0.06;
                since[id] = e.t;
              } else if (kind == 0x80 || kind == 0x90) {
                if (auto o = since.find(id); o != since.end()) {
                  if (e.t > let && o->second < let) offs.push_back(&e);
                  since.erase(o);
                }
              }
            }
            if (!line) {
              breathAt = let;
              for (Event* e : offs) e->t = let, e->tick = onTick(e->t);
              for (int ch = 0; ch < 16; ++ch)
                if (down[ch]) pedals.push_back(uint8_t(ch));
              added |= !offs.empty();
              for (uint8_t ch : pedals) stroke(let, 0xb0 | ch, 64, 0), stroke(final + 0.05, 0xb0 | ch, 64, 127);
              if (!offs.empty() || !pedals.empty())
                std::fprintf(stderr, "  (the ending: the piano and the bass breathe with the drummer, %d notes let go before the final one)\n", int(offs.size()));
            }
          }
          std::fprintf(stderr, "  (the ending: a triplet on the snare into the last beat, the beat before the final note left open (%d strokes), its time not run on after it (%d strokes)%s)\n",
                       open, after, kept ? strf("; %d kept: with the held chord", kept).c_str() : "");
        }
        bool struck = false;
        for (const DrumPlanNote& nn : notes)
          if (nn.drum && std::fabs(nn.t - final) < 0.05 && (nn.key == 35 || nn.key == 36 || nn.key == 38 || nn.key == 40 || nn.key == 49 || nn.key == 57)) struck = true;
        if (!struck && (jazzBand || brushKitWanted())) {
          // (as loud as the band's last notes ask: a little over them, the crash under them)
          const int lv = int(bandVel(final - 1, final));
          const int hit[3][2] = {{36, std::clamp(lv + 14, 40, 110)}, {38, std::clamp(lv + 8, 36, 104)}, {49, std::clamp(lv - 6, 28, 92)}};
          // (two hands in all: a ride or a hi-hat struck there becomes the crash, a tom stays and the snare is left out)
          int busy = 0;
          for (Event& e : song.ev) {
            if (e.status != 0x99 || e.b == 0 || e.skip || std::fabs(e.t - final) > 0.03) continue;
            if (e.a == 51 || e.a == 59 || e.a == 53 || e.a == 42 || e.a == 46) e.skip = true;
            else if (e.a > 36 && e.a != 44) ++busy;
          }
          for (const auto& h : hit) {
            if ((h[0] == 38 && busy > 0) || (h[0] == 49 && busy > 1)) continue;
            stroke(final, 0x99, h[0], h[1]);
            stroke(final + 0.25, 0x89, h[0], 0);
          }
          std::fprintf(stderr, "  (the ending: the snare, the bass drum and a crash on the final note, %.1f s)\n", final);
        }
      }
    }
    auto whyOf = [](char c) { return c == 'm' ? "as the melody comes again" : c == 'c' ? "the bar after a rare crash" : c == 'r' ? "as the melody rests" : "by the phrase"; };
    for (const CymbalSwirl& s : sw) {
      std::fprintf(stderr, "  (the brushes: a swirl on the %s, bars %d-%d, %.1f-%.1f s, velocity %d; to it %s, back %s)\n",
                   s.key == kKeySwirlRide ? "ride" : s.key == kKeySwirlCrash2 ? "crash (18\")" : "crash (16\")", s.bar0 + 1, s.bar0 + s.bars, s.on, s.off, s.velocity, whyOf(s.in), whyOf(s.back));
      for (int k : {s.key, kKeyRightHandAway}) stroke(s.on, 0x99, k, s.velocity), stroke(s.off, 0x89, k, 0);
    }
    if (added)
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
  }
  // The cowbell player (cowbellplan.h): each key 56 a stroke it chooses, on the mouth or toward
  // the crown, open or muted by the hand, from the meter and the band; sent as its own keys.
  // (Not a drum machine's own cowbell, the Analog kit's key 56 (src/drummachine.cc): the machine
  // plays it; until 2026-12-11 the planner took it to the acoustic cowbell.)
  {
    std::vector<DrumPlanNote> notes;
    std::vector<size_t> bell;
    int pr[16] = {};
    auto machine = [](int program) { return (program >= 24 && program <= 26) && drumMachineKey(program >= 25, 56); };
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      else if (kind == 0x90 && e.b > 0 && !e.skip) {
        if (ch == 9 && e.a == 56) {
          if (machine(pr[9])) continue;  // (planCowbell counts the keys 56 among the notes: not this one)
          bell.push_back(i);
        }
        notes.push_back({e.t, e.a, e.b, ch == 9, kitOf(pr[9])});
      }
    }
    if (!bell.empty()) {
      std::vector<DrumTempo> tm;
      for (const Song::Tempo& x : song.tempo) tm.push_back({x.t, x.beat, x.len});
      std::string said;
      const std::vector<CowbellStroke> st = planCowbell(notes, tm, &said, song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0, song.compoundSig == 1);
      int sent = 56, prog = 0;
      for (size_t i = 0, j = 0; i < song.ev.size(); ++i) {
        Event& e = song.ev[i];
        if (e.status == 0xc9) prog = e.a;
        if ((e.status & 15) != 9 || e.a != 56 || machine(prog)) continue;
        const int kind = e.status & 0xf0;
        if (j < bell.size() && i == bell[j]) {
          if (st[j].skip) e.skip = true;
          // (the Orchestra kit's key 88 is its tam-tam: the mounted bell's open mouth stroke is key 56's there)
          sent = e.a = uint8_t(prog == 48 && st[j].key == kKeyCowbellMounted0 ? 56 : st[j].key);
          e.b = uint8_t(st[j].velocity);
          ++j;
        } else if (kind == 0x80 || (kind == 0x90 && e.b == 0)) {
          e.a = uint8_t(sent);
        }
      }
      if (!said.empty()) std::fprintf(stderr, "%s\n", said.c_str());
    }
  }
  // The glockenspiel's and the xylophone's narrow compasses (G5 and F4 to C8, sounding): a part written
  // lower is moved up by whole octaves as one, the shift that leaves the fewest notes outside (the
  // smallest of equals), so a line keeps its shape; the keys still outside fold one by one as before.
  // Until 2026-12-03 each key folded alone: a line crossing G5 leapt an octave in the middle.
  // PJ_BARS_PARTSHIFT=0: as before.
  if (knob("PJ_BARS_PARTSHIFT", 1) > 0) {
    struct Narrow { const char* name; int lo, hi; };
    // (The music box's comb too, C4..C8 (src/bars.cc): a part written in C3..C5, as General MIDI files often
    // have it, folded each key below C4 alone, a scale B3-C4 leaping down an octave and 10 dB at every C.
    // PJ_MUSICBOX_PARTSHIFT=0: it folds alone, as before 2026-12-05.)
    static const Narrow kNarrow[] = {{"glockenspiel", 79, 108}, {"xylophone", 65, 108}, {"music-box", 60, 108}};
    static const bool kMusicBox = knob("PJ_MUSICBOX_PARTSHIFT", 1) > 0;
    auto narrow = [](const Instrument* in) -> const Narrow* {
      if (!in) return nullptr;
      for (const auto& k : kNarrow)
        if (!std::strcmp(k.name, in->name) && (kMusicBox || std::strcmp(k.name, "music-box") != 0)) return &k;
      return nullptr;
    };
    // (per channel and program: how many of its notes lie outside under each shift of 0..3 octaves)
    std::map<int, std::array<long, 4>> outside;
    std::map<int, long> count;
    int pr[16] = {};
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      if (ch == 9 || kind != 0x90 || e.b == 0) continue;
      const auto* k = narrow(forProgram(pr[ch]));
      if (!k) continue;
      auto& o = outside[ch * 128 + pr[ch]];
      for (int s = 0; s < 4; ++s) o[s] += e.a + 12 * s < k->lo || e.a + 12 * s > k->hi;
      ++count[ch * 128 + pr[ch]];
    }
    std::map<int, int> shift;
    for (const auto& [id, o] : outside) {
      int best = 0;
      for (int s = 1; s < 4; ++s)
        if (o[s] < o[best]) best = s;
      if (best > 0) {
        shift[id] = 12 * best;
        std::fprintf(stderr, "  %s on channel %d: the part moved up %d octave%s as one (%ld of %ld notes outside its compass, %ld so)\n",
                     forProgram(id % 128)->name, id / 128 + 1, best, best > 1 ? "s" : "", o[0], count[id], o[best]);
      }
    }
    if (!shift.empty()) {
      int pc[16] = {};
      int moved[16][128];  // (each sounding key's shift, for its note-off)
      for (auto& r : moved) std::fill(std::begin(r), std::end(r), 0);
      for (Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pc[ch] = e.a;
        if (ch == 9 || (kind != 0x90 && kind != 0x80 && kind != 0xa0)) continue;
        const int key = e.a;
        if (kind == 0x90 && e.b > 0) {
          const auto it = shift.find(ch * 128 + pc[ch]);
          moved[ch][key] = it == shift.end() ? 0 : it->second;
        }
        e.a = uint8_t(std::min(127, key + moved[ch][key]));
      }
    }
  }
  // The winds' compasses are narrow too (the ocarina's A4..F6, the piccolo's D5..B7, the shakuhachi's D4..A6, a reed's
  // two and a half octaves), and General MIDI files write them where the fonts play them: a piccolo or an ocarina part
  // an octave under the instrument (in 5683 files of ~/midifiles: 141 of 214 piccolo parts and 182 of 233 ocarina parts
  // cross the compass's edge, 32 % and 67 % of their notes outside). Each key outside folded alone, so a line crossing
  // the edge leapt an octave there and back. A part is moved by whole octaves as one (-1 .. +2) where that breaks fewer
  // of its steps (the intervals between successive notes that folding changes), then leaves fewer notes outside, the
  // nearer shift of near equals (within 15 %); only a part a tenth of whose notes or more lie outside (written for
  // another octave, as a player would read it) and 2 % of whose steps break: a few low notes still fold alone and
  // the part keeps its octave. The keys still outside fold one by one as before. Over the survey's parts: broken
  // steps piccolo 9124 -> 1162 (104 of 214 parts moved), shakuhachi 3285 -> 507 (20 of 70), ocarina 36069 -> 16637
  // (152 of 233: its compass narrower than most of its parts), flute 6418 -> 2199 (59 of 717); the reeds 1.5x (the
  // bassoon) .. 3.2x (the alto sax) fewer. The flutes PJ_WIND_PARTSHIFT, the reeds
  // PJ_REED_PARTSHIFT (0: each key folds alone, as before 2026-12-05). Not with -reinstrument (its own layout); not the
  // recorders (their player's), the whistle, the pan flute, the bagpipe (its drones) or the brass.
  {
    static const bool kFlutes = knob("PJ_WIND_PARTSHIFT", 1) > 0, kReeds = knob("PJ_REED_PARTSHIFT", 1) > 0;
    static const char* const kFluteNames[] = {"piccolo", "flute", "flute-c", "baroque-flute", "shakuhachi", "ocarina"};
    static const char* const kReedNames[] = {"oboe", "english-horn", "shehnai", "clarinet", "soprano-sax", "alto-sax",
                                             "tenor-sax", "baritone-sax", "bassoon"};
    static const bool kClavi = knob("PJ_CLAV_PARTSHIFT", 1) > 0;  // (F1 .. E6, a bass riff's keys under it)
    auto narrowWind = [&](const Instrument* in) {
      if (!in || !gReinstrument.empty()) return false;
      if (kClavi && !std::strncmp(in->name, "clavi", 5)) return true;
      for (const char* n : kFluteNames)
        if (kFlutes && !std::strcmp(in->name, n)) return true;
      for (const char* n : kReedNames)
        if (kReeds && !std::strcmp(in->name, n)) return true;
      return false;
    };
    // (per channel and program: its notes, by time and, in a chord, from the lowest up: two lines doubled or a
    // chord's notes in the file's order would read as leaps)
    std::map<int, std::vector<std::pair<long, int>>> notes;
    std::map<int, const Instrument*> instOf;
    int pr[16] = {};
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      if (ch == 9 || kind != 0x90 || e.b == 0 || e.skip) continue;
      const Instrument* in = forProgram(pr[ch]);
      if (!narrowWind(in)) continue;
      notes[ch * 128 + pr[ch]].push_back({long(e.tick), e.a});
      instOf[ch * 128 + pr[ch]] = in;
    }
    std::map<int, int> shift;
    for (auto& [id, ns] : notes) {
      std::stable_sort(ns.begin(), ns.end());
      std::vector<int> ks;
      for (const auto& n : ns) ks.push_back(n.second);
      const Instrument* in = instOf[id];
      const int lo = in->lo + in->transpose, hi = in->hi + in->transpose;
      if (ks.size() < 8 || hi - lo < 12) continue;
      auto fold = [&](int k) {
        while (k < lo) k += 12;
        while (k > hi) k -= 12;
        return k;
      };
      long broken[4] = {}, out[4] = {};  // (shifts -1 .. +2 octaves)
      for (int s = 0; s < 4; ++s) {
        const int d = 12 * (s - 1);
        for (size_t i = 0; i < ks.size(); ++i) {
          out[s] += ks[i] + d < lo || ks[i] + d > hi;
          if (i > 0) broken[s] += fold(ks[i] + d) - fold(ks[i - 1] + d) != ks[i] - ks[i - 1];
        }
      }
      // (the fewest broken, then the fewest outside; but the nearest shift whose broken steps are within 15 % (and
      // one) of the fewest: a part an octave up where two would break a little less, its register kept nearer)
      int least = 1;
      for (int s : {2, 0, 3})
        if (broken[s] < broken[least] || (broken[s] == broken[least] && out[s] < out[least])) least = s;
      int best = least;
      for (int s : {1, 2, 0, 3})
        if (broken[s] <= 1.15 * broken[least] + 1) { best = s; break; }
      if (best == 1 || 50 * broken[1] < long(ks.size() - 1) || 10 * out[1] < long(ks.size())) continue;
      shift[id] = 12 * (best - 1);
      std::fprintf(stderr, "  %s on channel %d: the part moved %s %d octave%s as one (%ld of %zu steps broken by folding, %ld so; "
                   "%ld notes outside its compass, %ld so)\n", in->name, id / 128 + 1, best > 1 ? "up" : "down",
                   std::abs(best - 1), std::abs(best - 1) > 1 ? "s" : "", broken[1], ks.size() - 1, broken[best], out[1], out[best]);
    }
    if (!shift.empty()) {
      int pc[16] = {};
      int moved[16][128];  // (each sounding key's shift, for its note-off)
      for (auto& r : moved) std::fill(std::begin(r), std::end(r), 0);
      for (Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pc[ch] = e.a;
        if (ch == 9 || (kind != 0x90 && kind != 0x80 && kind != 0xa0)) continue;
        const int key = e.a;
        if (kind == 0x90 && e.b > 0) {
          const auto it = shift.find(ch * 128 + pc[ch]);
          moved[ch][key] = it == shift.end() ? 0 : it->second;
        }
        e.a = uint8_t(std::clamp(key + moved[ch][key], 0, 127));
      }
    }
  }
  // A guitar part written mostly above the top fret (a third of its notes or more: WARM_2.MID's jazz guitar all of them,
  // KEEPTALK.MID's steel half) is played down by whole octaves as one, the least shift that leaves at most half as many
  // notes outside the neck (E2 to the top fret); a line keeps its shape where each key folding alone
  // leapt an octave in its middle. Sparser keys above stay at their pitch, as harmonics (PJ_GUITAR_HIGHHARM, guitarinst.cc).
  // Not with -reinstrument (its own layout). PJ_GUITAR_PARTSHIFT=0: as before (2026-12-05).
  if (knob("PJ_GUITAR_PARTSHIFT", 1) > 0 && gReinstrument.empty()) {
    auto topOf = [](const Instrument* in) -> int {
      if (!in) return -1;
      const size_t n = std::strlen(in->name);
      if (n < 7 || std::strcmp(in->name + n - 7, "-guitar") != 0) return -1;  // (guitar-harmonics: its own player and compass)
      return 64 + guitarSpec(*in).frets;
    };
    std::map<int, std::array<long, 3>> outside;
    std::map<int, long> count, over;
    int pr[16] = {};
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      if (ch == 9 || kind != 0x90 || e.b == 0) continue;
      const int top = topOf(forProgram(pr[ch]));
      if (top < 0) continue;
      const int id = ch * 128 + pr[ch];
      auto& o = outside[id];
      for (int s = 0; s < 3; ++s) o[s] += e.a - 12 * s < 40 || e.a - 12 * s > top;
      over[id] += e.a > top;
      ++count[id];
    }
    std::map<int, int> shift;
    for (const auto& [id, o] : outside) {
      if (3 * over[id] < count[id]) continue;
      int best = 0;
      for (int s = 1; s < 3 && !best; ++s)
        if (2 * o[s] <= o[0]) best = s;  // (the least shift that does: a second octave down only where one is not enough)
      if (best > 0) {
        shift[id] = -12 * best;
        std::fprintf(stderr, "  %s on channel %d: the part moved down %d octave%s as one (%ld of %ld notes above the top fret, %ld outside so)\n",
                     forProgram(id % 128)->name, id / 128 + 1, best, best > 1 ? "s" : "", over[id], count[id], o[best]);
      }
    }
    if (!shift.empty()) {
      int pc[16] = {};
      int moved[16][128];  // (each sounding key's shift, for its note-off)
      for (auto& r : moved) std::fill(std::begin(r), std::end(r), 0);
      for (Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pc[ch] = e.a;
        if (ch == 9 || (kind != 0x90 && kind != 0x80 && kind != 0xa0)) continue;
        const int key = e.a;
        if (kind == 0x90 && e.b > 0) {
          const auto it = shift.find(ch * 128 + pc[ch]);
          moved[ch][key] = it == shift.end() ? 0 : it->second;
        }
        e.a = uint8_t(std::max(0, key + moved[ch][key]));
      }
    }
  }
  // A bagpipe tune with no drones written (no key under the chanter's compass): the piper's drones
  // under it all the same, struck in half a beat before the tune and held to its end, as pipes are
  // played: the tenor an octave and the bass two under the chanter's low A (A3, A2). The file's own
  // low keys are its drones as before (PJ_BAGPIPE_DRONES 0: none added).
  if (knob("PJ_BAGPIPE_DRONES", 1) > 0) {
    int pr[16] = {};
    struct Part { long first = -1, last = -1; bool low = false; };
    Part part[16];
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      if (ch == 9 || (kind != 0x90 && kind != 0x80)) continue;
      const Instrument* in = forProgram(pr[ch]);
      if (!in || std::strcmp(in->family, "bagpipe") != 0) continue;
      Part& q = part[ch];
      if (kind == 0x90 && e.b > 0) {
        if (q.first < 0) q.first = long(e.tick);
        if (e.a < in->lo + in->transpose) q.low = true;
      }
      q.last = std::max(q.last, long(e.tick));
    }
    auto secondsAt = [&song](long tick) {
      const double b = double(tick) / song.div;
      size_t k = 0;
      while (k + 1 < song.tempo.size() && song.tempo[k + 1].beat <= b) ++k;
      return song.tempo.empty() ? b * 0.5 : song.tempo[k].t + (b - song.tempo[k].beat) * song.tempo[k].len;
    };
    // (the chanter's level the bag's, not the file's velocities: a piper squeezes the bag to one steady pressure and
    // accents by gracenotes alone; the panel, 2026-12-11: a tune at v40 came out 10 dB under the same at v120.
    // PJ_BAGPIPE_VEL: every chanter note at this velocity (100; 0: as written))
    static const int kBagVel = int(knob("PJ_BAGPIPE_VEL", 100));
    if (kBagVel > 0) {
      int evened = 0;
      for (Event& e : song.ev) {
        const int ch = e.status & 15;
        if ((e.status & 0xf0) == 0x90 && e.b > 0 && ch != 9 && part[ch].first >= 0) e.b = uint8_t(std::clamp(kBagVel, 1, 127)), ++evened;
      }
      if (evened) std::fprintf(stderr, "  (the bagpipe: %d chanter notes at the bag's one pressure, velocity %d)\n", evened, kBagVel);
    }
    bool added = false;
    for (int ch = 0; ch < 16; ++ch) {
      const Part& q = part[ch];
      if (q.first < 0 || q.low) continue;
      const long on = std::max(0L, q.first - song.div / 2), off = q.last + song.div / 4;
      for (int key : {57, 45}) {
        Event e{secondsAt(on), -1, uint8_t(0x90 | ch), uint8_t(key), uint8_t(80)};
        e.tick = uint64_t(on);
        song.ev.push_back(e);
        e = Event{secondsAt(off), 1 << 30, uint8_t(0x80 | ch), uint8_t(key), uint8_t(0)};
        e.tick = uint64_t(off);
        song.ev.push_back(e);
      }
      std::fprintf(stderr, "  (the bagpipe %d: no drones written; its drones on A3 and A2 (%s), %.1f-%.1f s)\n", ch + 1,
                   knob("PJ_BAGPIPE_TENORS", 2) >= 2 ? "two tenors and the bass" : "a tenor and the bass", secondsAt(on), secondsAt(off));
      added = true;
    }
    if (added) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
  }
  // The duduk's dam: a duduk playing alone has a second duduk under it, the dam, holding the mode's final by circular
  // breathing from before the tune to its end, as Armenian duduk music is played. A duduk part with no other pitched
  // part (drums may play) and a free channel: the dam on that channel, the same program, the melody's last note's
  // pitch class at or under its lowest note within the duduk's reach, at 0.7 of its median velocity. A file that
  // writes its own dam (a second duduk part, or any other pitched part) is played as written. PJ_DUDUK_DAM (1; 0: none).
  if (knob("PJ_DUDUK_DAM", 1) > 0) {
    auto secondsAt = [&song](long tick) {
      const double b = double(tick) / song.div;
      size_t k = 0;
      while (k + 1 < song.tempo.size() && song.tempo[k + 1].beat <= b) ++k;
      return song.tempo.empty() ? b * 0.5 : song.tempo[k].t + (b - song.tempo[k].beat) * song.tempo[k].len;
    };
    int pr[16] = {}, prog[16], lo[16], lastKey[16], n[16] = {};
    long first[16], last[16], lastOn[16];
    bool any[16] = {};
    std::vector<int> vel[16];
    for (int c = 0; c < 16; ++c) prog[c] = -1, lo[c] = 128, lastKey[c] = -1, first[c] = -1, last[c] = -1, lastOn[c] = -1;
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      any[ch] = true;
      if (kind == 0xc0) pr[ch] = e.a;
      if (ch == 9 || (kind != 0x90 && kind != 0x80)) continue;
      if (kind == 0x90 && e.b > 0) {
        if (prog[ch] < 0) prog[ch] = pr[ch];
        if (first[ch] < 0) first[ch] = long(e.tick);
        lo[ch] = std::min(lo[ch], int(e.a));
        if (long(e.tick) >= lastOn[ch]) lastOn[ch] = long(e.tick), lastKey[ch] = e.a;
        vel[ch].push_back(e.b);
        ++n[ch];
      }
      last[ch] = std::max(last[ch], long(e.tick));
    }
    int mel = -1, pitched = 0, freeCh = -1;
    for (int c = 0; c < 16; ++c) {
      if (c == 9 || !n[c]) continue;
      ++pitched;
      const Instrument* in = forProgram(prog[c]);
      if (in && std::strcmp(in->name, "duduk") == 0) mel = c;
    }
    for (int c = 0; c < 16 && freeCh < 0; ++c)
      if (c != 9 && !any[c]) freeCh = c;
    const Instrument* in = mel >= 0 ? forProgram(prog[mel]) : nullptr;
    if (in && pitched == 1 && freeCh >= 0 && n[mel] >= 8) {
      const int reach = in->lo + in->transpose;
      int key = -1;
      for (int k = lo[mel]; k >= reach && key < 0; --k)
        if (k % 12 == lastKey[mel] % 12) key = k;
      for (int k = reach; key < 0 && k < reach + 12; ++k)
        if (k % 12 == lastKey[mel] % 12) key = k;
      std::sort(vel[mel].begin(), vel[mel].end());
      const int v = std::clamp(int(std::lround(0.7 * vel[mel][vel[mel].size() / 2])), 1, 127);
      const long on = std::max(0L, first[mel] - song.div / 2), off = last[mel] + song.div / 4;
      Event e{secondsAt(0), -2, uint8_t(0xc0 | freeCh), uint8_t(prog[mel]), 0};
      e.tick = 0;
      song.ev.push_back(e);
      e = Event{secondsAt(on), -1, uint8_t(0x90 | freeCh), uint8_t(key), uint8_t(v)};
      e.tick = uint64_t(on);
      song.ev.push_back(e);
      e = Event{secondsAt(off), 1 << 30, uint8_t(0x80 | freeCh), uint8_t(key), uint8_t(0)};
      e.tick = uint64_t(off);
      song.ev.push_back(e);
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
      static const char* kN[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
      std::fprintf(stderr, "  (the duduk %d alone: its dam on channel %d, %s%d held %.1f-%.1f s at velocity %d)\n", mel + 1, freeCh + 1,
                   kN[key % 12], key / 12 - 1, secondsAt(on), secondsAt(off), v);
    }
  }
}

}  // namespace playsong
}  // namespace pajupilli
