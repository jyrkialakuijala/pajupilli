// A step of playing a file (src/midifile.cc playMidiFile, src/playsong.h): what the director hears (the notes, the
// wheels, the rides, the instruments), and the reading it gives.
#include "playsong.h"

#include <algorithm>
#include <cctype>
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

#include "cymbal.h"
#include "director.h"
#include "drumkit.h"
#include "ebass.h"
#include "harmonium.h"
#include "harpsichord.h"
#include "instrument.h"
#include "jazzsinger.h"
#include "kicklength.h"
#include "knob.h"
#include "lyrics.h"
#include "lyrics_iberian.h"
#include "sing_hindustani.h"
#include "sing_iberia.h"
#include "sing_japan.h"
#include "sing_russian.h"
#include "sing_tarab.h"
#include "singerstyle_data.h"
#include "snaregate.h"
#include "tails.h"
#include "voicing.h"

namespace pajupilli {
namespace playsong {

void planDirection(PlaySong& play) {
  auto& song = play.song;
  auto& jazzBand = play.jazzBand;
  auto& dir = play.dir;
  auto& dirLevel = play.dirLevel;
  const std::string& path = play.path;
  static const bool kJazzKit = knob("PJ_KIT_JAZZ", 1) > 0;
  const auto kitProg = [&](int program) { return play.kitProg(program); };
  const auto kitOf = [&](int program) { return play.kitOf(program); };
  // The director (director.h, Director.md): one reading of the piece for every part. It works
  // on the raw song, before the leads and the plans: the tempo map is replaced by its own (the
  // ritardando, the fermatas) and every event's time found again from its tick; the notes'
  // releases are moved for the articulation; each note-on is given its cue; the instruments
  // whose loudness is their key velocity (a piano, a pluck) get the level and the emphasis there.
  {
    DirInput di;
    di.div = song.div;
    di.barTicks = song.barTicks;
    di.compoundSig = song.compoundSig;
    di.meters = song.meters;
    std::sort(di.meters.begin(), di.meters.end());
    di.ownTime = song.regridded;
    di.tonic = song.tonic;
    di.minor = song.minor;
    for (const Song::Tempo& x : song.tempo) di.tempo.push_back({x.t, x.beat, x.len});
    struct Span { size_t on, off; const Instrument* inst; int program, bend; bool moved = false; };
    int wheel[16] = {};
    std::vector<Span> spans;
    std::map<int, size_t> open;  // channel * 128 + key -> its span
    std::map<int, int> rideVal;
    int rideMoves[16] = {}, fineUp[16] = {}, fineDown[16] = {};
    std::map<int, int> fineVal;
    int pr[16] = {};
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      if (kind == 0xe0) {
        wheel[ch] = (e.b << 7 | e.a) - 8192;
        for (const auto& [id, k] : open)
          if (id / 128 == ch && song.ev[spans[k].on].tick < e.tick && wheel[ch] != spans[k].bend) spans[k].moved = true;
      }
      if ((kind == 0xb0 && (e.a == 11 || e.a == 1 || e.a == 2)) || kind == 0xd0) di.ridden[ch] = true;
      if (kind == 0xb0 && e.a == 11) di.expr[ch].push_back({long(e.tick), e.b});  // (the conductor's sforzandi: src/sforzando.h)
      // (a level really ridden: moved while the channel's notes sound, again and again)
      if (linesOn() && ((kind == 0xb0 && (e.a == 11 || e.a == 2)) || kind == 0xd0)) {
        const int val = kind == 0xd0 ? e.a : e.b, wh = kind == 0xd0 ? 0 : e.a;
        const bool sounding = std::any_of(open.begin(), open.end(), [&](const auto& o) { return o.first / 128 == ch; });
        const auto was = rideVal.find(ch * 128 + wh);
        if (sounding && was != rideVal.end() && std::abs(was->second - val) >= 2) ++rideMoves[ch];
        rideVal[ch * 128 + wh] = val;
        // (drawn finely, in steps of 1: by its travel, each 2 from where it last counted)
        if (const auto [at, first] = fineVal.try_emplace(ch * 128 + wh, val); !first && std::abs(val - at->second) >= 2) {
          if (sounding) ++(val > at->second ? fineUp : fineDown)[ch];
          at->second = val;
        }
      }
      if (kind == 0x90 && e.b > 0) {
        if (ch == 9) {
          // (the Orchestra kit's own keys, drumFor: its hi-hat and ride 27 .. 30, kettledrums 41 .. 53, the hand cymbals)
          const int k = e.a;
          di.drums.push_back({long(e.tick), !orchestraKit(kitProg(pr[9])) ? k : k == 30 ? 51 : k >= 27 && k <= 29 ? 42 + 2 * (k - 27)
                                            : k >= 41 && k <= 53 ? 0 : k == 59 ? 57 : k});
        }
        else di.program[pr[ch] & 127] = true;
      }
      if (ch == 9 || (kind != 0x90 && kind != 0x80)) continue;
      auto it = open.find(ch * 128 + e.a);
      if (it != open.end()) { spans[it->second].off = i; open.erase(it); }
      if (kind == 0x90 && e.b > 0) {
        open[ch * 128 + e.a] = spans.size();
        spans.push_back({i, i, forProgram(pr[ch]), pr[ch], wheel[ch]});
        // (a wind player's line: a flute, a recorder, a reed, a brass; not a bagpipe's drone-bound chanter)
        if (const Instrument* w = spans.back().inst)
          di.wind[ch] |= (w->kind == Kind::kFlute || w->kind == Kind::kDuct || w->kind == Kind::kEndBlown || w->reed() ||
                          w->lip()) && std::strcmp(w->family, "bagpipe") != 0;
        if (const Instrument* w = spans.back().inst) di.pluck[ch] |= harpsichord(*w), di.sings[ch] |= synthHolds(*w) && std::strcmp(w->family, "lead") == 0;
        if (const Instrument* w = spans.back().inst) di.joins[ch] |= planJoinsFor(*w);
        if (const Instrument* w = spans.back().inst) di.trumpet[ch] |= std::strcmp(w->name, "trumpet") == 0 || std::strcmp(w->name, "muted-trumpet") == 0;
        // (the low brass and the horn breathe by the same plan (Breathing.md 10), on the air their tones take at a
        // key against the trumpet's: Bouhuys 1964's flows, mezzo-forte in the middle of each, about 0.15-0.2 l/s
        // the horn's, 0.3 the trombone's, 0.5 the tuba's, the planner's own fall with the key taken out; PJ_BRASS_BREATHS 0: the trumpets only)
        if (static const bool kBrassBreaths = knob("PJ_BRASS_BREATHS", 1) > 0; kBrassBreaths)
          if (const Instrument* w = spans.back().inst) {
            static const struct { const char* n; float s; } kAir[] = {{"horn", 1.0f}, {"trombone", 1.5f}, {"tuba", 2.1f}};
            for (const auto& a : kAir)
              if (std::strcmp(w->name, a.n) == 0) { di.trumpet[ch] = true; di.airScale[ch] = a.s; }
          }
        // (the singer (voice-lead, src/jazzsinger.h) draws its own line from the marks, src/jazzsinger.cc sung():
        // lined here its keys were flattened to their accents and the line, given as a breath it does not take and a
        // gain its pre-rendered voice does not pass, was lost: a written crescendo, a subito forte not sung at all
        // (the owner, 2026-12-13: "singing could be still more about continuous lines of velocity").
        // PJ_LINE_SINGER=1: lined as before.)
        static const bool kLineSinger = knob("PJ_LINE_SINGER", 0) > 0;
        if (const Instrument* w = spans.back().inst)
          if (linesOn() && holdsTone(*w) && (kLineSinger || knob("PJ_SINGER", 1) <= 0 || std::strcmp(w->name, "voice-lead") != 0)) { di.cont[ch] = true; di.contSlope[ch] = float(lineSlope(*w)); }
        if (const Instrument* w = spans.back().inst)
          di.flute[ch] |= w->kind == Kind::kFlute || w->kind == Kind::kDuct || w->kind == Kind::kEndBlown;
        if (const Instrument* w = spans.back().inst)
          di.tuRu[ch] |= w->kind == Kind::kFlute || w->kind == Kind::kDuct || w->kind == Kind::kEndBlown || std::strcmp(w->name, "oboe") == 0 ||
                         (std::strcmp(w->name, "bassoon") == 0 && knob("PJ_BSN_TURU", 1) > 0);
        if (const Instrument* w = spans.back().inst)
          // (the bassoon's fast runs stay slurred, PJ_BSN_DOUBLE 0: by ear "fast bassoon - slurred better", the oboe's
          // du-gu "better", 2026-12-14; 1: the bassoon double-tongued too)
          di.dblTongue[ch] |= (std::strcmp(w->name, "oboe") == 0 || (std::strcmp(w->name, "bassoon") == 0 && knob("PJ_BSN_DOUBLE", 0) > 0)) &&
                              knob("PJ_REED_DOUBLE", 1) > 0;
        if (const Instrument* w = spans.back().inst) di.cuts[ch] |= std::strcmp(w->family, "whistle") == 0 && knob("PJ_WHISTLE_CUTS", 1) > 0;
        if (const Instrument* w = spans.back().inst)
          for (const char* nm : {"grand-piano", "bright-piano", "electric-grand", "honky-tonk", "upright-piano", "electric-piano-1",
                                 "electric-piano-reed", "electric-piano-2", "celesta", "reed-organ"})
            di.keyLegato[ch] |= std::strcmp(w->name, nm) == 0;
      }
    }
    std::vector<size_t> order;
    for (size_t k = 0; k < spans.size(); ++k)
      if (spans[k].off != spans[k].on && song.ev[spans[k].off].tick > song.ev[spans[k].on].tick) order.push_back(k);
    std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return song.ev[spans[a].on].tick < song.ev[spans[b].on].tick; });
    for (size_t k : order) {
      const Event& on = song.ev[spans[k].on];
      // (the note's own instrument: a trumpet's or a double reed's longer notes let go early in a Baroque tutti or solo)
      const Instrument* w = spans[k].inst;
      const int release = !w ? 0 : std::strcmp(w->name, "trumpet") == 0 ? 1
                        : std::strcmp(w->name, "oboe") == 0 || std::strcmp(w->name, "english-horn") == 0 || std::strcmp(w->name, "bassoon") == 0 ? 2 : 0;
      di.notes.push_back({long(on.tick), long(song.ev[spans[k].off].tick), on.status & 15, on.a, on.b, release});
      di.maqam.notes.push_back({long(on.tick), long(song.ev[spans[k].off].tick), on.status & 15, on.a, spans[k].program, spans[k].bend, spans[k].moved});
    }
    di.jazzBand = jazzBand;
    di.catalogue = baroqueCatalogue(path);
    {
      int nn[16] = {};
      for (const DirNote& x : di.notes) ++nn[x.ch];
      // (a swell drawn in steps of 1 is a ride too, if it goes both up and down: a song's fade-out is not one. PJ_RIDE_FINE=0:
      // only jumps of 2 and more count, as before)
      static const bool kFine = knob("PJ_RIDE_FINE", 1) > 0;
      for (int c = 0; c < 16; ++c) {
        const int most = std::max(4, nn[c] / 10);
        gExprRides[c] = di.rides[c] = rideMoves[c] >= most || (kFine && fineUp[c] + fineDown[c] >= most && std::min(fineUp[c], fineDown[c]) >= 4);
      }
    }
    {  // (what it is called: the file's name, its folder's, its titles and tracks)
      std::string p = path;
      const size_t a = p.rfind('/'), b = a == std::string::npos || a == 0 ? std::string::npos : p.rfind('/', a - 1);
      di.maqam.text = (b == std::string::npos ? p : p.substr(b + 1)) + song.names;
    }
    if (linesOn() && std::getenv("PJ_LINE_LOG"))
      for (int c = 0; c < 16; ++c)
        if (di.cont[c]) std::fprintf(stderr, "  (channel %d holds its tone%s%s)\n", c + 1, di.rides[c] ? ", its level ridden in the file" : "", di.ridden[c] ? " (some controller)" : "");
    dir = direct(di);
    // (The conductor's sforzandi (src/sforzando.h): each one's lift and times on its note for its player, and the
    // expression the file draws it with held at the level it falls to: the fall is the player's now, not a fader's.)
    if (!dir.sfz.empty()) {
      std::vector<std::pair<long, std::pair<long, int>>> hold[16];  // (from, (to, level))
      for (size_t q = 0; q < order.size() && q < dir.sfz.size(); ++q) {
        const Direction::Sforzando& z = dir.sfz[q];
        if (z.liftDb > 0 && z.breath) song.ev[spans[order[q]].on].sfzBite = true;  // (a bow's: its bite; winds ignore it)
        if (z.liftDb <= 0 || z.breath) continue;  // (a wind's: its breath's, the expression drawn again below)
        Event& on = song.ev[spans[order[q]].on];
        on.sfzLift = z.liftDb, on.sfzHold = z.hold, on.sfzTau = z.tau;
        hold[on.status & 15].push_back({z.from, {z.to, z.floor}});
      }
      int held = 0;
      for (Event& e : song.ev) {
        if ((e.status & 0xf0) != 0xb0 || e.a != 11) continue;
        for (const auto& [from, w] : hold[e.status & 15])
          if (long(e.tick) >= from && long(e.tick) < w.first) { e.b = uint8_t(w.second); ++held; break; }
      }
      std::map<std::pair<int, long>, int> drawn;
      for (const Direction::SfzExpr& x : dir.sfzExpr) drawn[{x.ch, x.tick}] = x.value;
      for (Event& e : song.ev)
        if ((e.status & 0xf0) == 0xb0 && e.a == 11)
          if (auto it = drawn.find({e.status & 15, long(e.tick)}); it != drawn.end()) e.b = uint8_t(it->second), ++held;
      if (std::getenv("PJ_SFZ_LOG")) std::fprintf(stderr, "  (the sforzandi's expression: %d events held at the level they fall to or drawn again)\n", held);
    }
    // (each note's voicing, dB: again where the director gives a held part's keys their velocities anew)
    std::vector<double> voiceDb(order.size(), 0.0);
    auto takeKeyVel = [&](Event& on, size_t q) {
      on.b = uint8_t(dir.keyVel[q]);
      if (q < dir.bodyVel.size() && dir.bodyVel[q] > 0) on.body = uint8_t(dir.bodyVel[q]);
      if (const Instrument* in = spans[order[q]].inst; in && voiceDb[q] != 0) {
        on.b = uint8_t(voicedVelocity(in->name, on.b, voiceDb[q]));
        if (on.body) on.body = uint8_t(voicedVelocity(in->name, on.body, voiceDb[q]));
      }
    };
    {  // A chord's voicing: its top note leads, the inner ones lighter (src/voicing.h, Phrasing.md 2.1; PJ_VOICING)
      int nn[16] = {};
      double key[16] = {};
      std::map<const char*, int> names[16];
      for (size_t k : order) {
        const int ch = song.ev[spans[k].on].status & 15;
        ++nn[ch];
        key[ch] += song.ev[spans[k].on].a;
        if (spans[k].inst) ++names[ch][spans[k].inst->name];
      }
      int melody = -1;
      for (int c = 0; c < 16; ++c)
        if (nn[c] >= 0.05 * order.size() && (melody < 0 || key[c] / nn[c] > key[melody] / nn[melody])) melody = c;
      VoicedPart vp[16];
      for (int c = 0; c < 16; ++c) {
        int most = 0;
        for (auto& [nm, k] : names[c]) if (k > most) { most = k; vp[c].name = nm; }
        vp[c].melody = c == melody;
      }
      {  // (each channel's sustain pedal: down at 64 or more)
        double down[16];
        std::fill(down, down + 16, -1.0);
        for (const Event& e : song.ev) {
          if ((e.status & 0xf0) != 0xb0 || e.a != 64) continue;
          const int ch = e.status & 15;
          if (e.b >= 64 && down[ch] < 0) down[ch] = e.t;
          else if (e.b < 64 && down[ch] >= 0) { vp[ch].pedal.push_back({down[ch], e.t}); down[ch] = -1; }
        }
        for (int c = 0; c < 16; ++c)
          if (down[c] >= 0) vp[c].pedal.push_back({down[c], 1e9});
      }
      std::vector<VoiceNote> vn;
      for (size_t k : order) {
        const Event& on = song.ev[spans[k].on];
        vn.push_back({on.t, song.ev[spans[k].off].t, on.status & 15, on.a, on.b});
      }
      VoicingStats vs;
      const std::vector<double> v = planVoicing(vn, vp, &vs);
      int moved = 0;
      for (size_t q = 0; q < order.size(); ++q) {
        const Span& sp = spans[order[q]];
        if (v[q] == 0 || !sp.inst || vp[song.ev[sp.on].status & 15].name != sp.inst->name) continue;
        voiceDb[q] = v[q];
        song.ev[sp.on].b = uint8_t(voicedVelocity(sp.inst->name, song.ev[sp.on].b, v[q]));
        ++moved;
      }
      if (vs.parts)
        std::fprintf(stderr, "  the voicing: %d chords in %d part%s, their tops leading (%d notes)%s\n", vs.chords, vs.parts - vs.played,
                     vs.parts - vs.played == 1 ? "" : "s", moved, vs.played ? (", " + std::to_string(vs.played) + " voiced by the file").c_str() : "");
      if (vs.across || vs.acrossPlayed)
        std::fprintf(stderr, vs.acrossPlayed ? "  the voicing across the parts: balanced by the file\n"
                                             : "  the voicing across the parts: %d notes struck together balanced, the top leading\n", vs.across);
      // The tail and the start: a dying note's line struck against what is left of its last note (src/tails.h,
      // Phrasing.md 2.2; PJ_TAILS)
      TailPart tp[16];
      for (int c = 0; c < 16; ++c) tp[c].name = vp[c].name, tp[c].pedal = vp[c].pedal;
      std::vector<TailNote> tn;
      for (size_t k : order) {
        const Event& on = song.ev[spans[k].on];
        tn.push_back({on.t, song.ev[spans[k].off].t, long(on.tick), on.status & 15, on.a, on.b});
      }
      TailStats ts;
      const std::vector<int> tv = planTails(tn, tp, dir.phrases, !dir.gridded, &ts);  // (played: off the grid; a notation file with its dynamics is not)
      for (size_t q = 0; q < order.size(); ++q) {
        const Span& sp = spans[order[q]];
        if (tv[q] <= 0 || !sp.inst || tp[song.ev[sp.on].status & 15].name != sp.inst->name) continue;
        song.ev[sp.on].b = uint8_t(tv[q]);
      }
      if (ts.eased + ts.lifted)
        std::fprintf(stderr, "  the tails: of %d line notes %d eased (%.1f dB on average) and %d lifted (%+.1f dB) to the last one's tail%s\n",
                     ts.line, ts.eased, ts.eased ? ts.easedDb / ts.eased : 0.0, ts.lifted, ts.lifted ? ts.liftedDb / ts.lifted : 0.0,
                     dir.gridded ? "" : " (half: a played file)");
    }
    static const bool kRides = knob("PJ_LINE_RIDES", 1) > 0;
    for (int c = 0; c < 16; ++c) dir.rideLined[c] = linesOn() && kRides && di.rides[c] && di.cont[c];
    std::fprintf(stderr, "%s\n", dir.summary.c_str());
    jazzPiece() = dir.jazz;
    ampedPiece() = dir.amped;
    pieceEra() = dir.jazz || dir.amped ? 4 : dir.style == Direction::kBaroque ? 1 : dir.style == Direction::kRomantic ? 3 : dir.style == Direction::kClassical ? 2 : 0;
    rotaryRoom() = dir.sparse || dir.ballad;
    balladPiece() = dir.ballad;
    flamencoPiece() = dir.flamenco;
    tangoPiece() = dir.tango;
    folkPiece() = dir.folk;
    std::fprintf(stderr, "  (the director: %s)\n", dir.jazzWhy.c_str());
    // Director concert-pitch tradition option (PJ_PITCH_TRADITION=1|baroque|german, OrchestraReview Together #7):
    // off (0) by default to keep A=440 tests unchanged; when opted in and neither -pitch nor PJ_PITCH overrode
    // concertPitch(), sets Baroque readings to A=415 Hz and conducted German/Austrian orchestral readings to A=443 Hz.
    if (const char* pt = std::getenv("PJ_PITCH_TRADITION"); pt && *pt && std::strcmp(pt, "0") != 0 &&
        concertPitch() == 440.0 && !std::getenv("PJ_PITCH")) {
      const bool wantBaroque = std::strcmp(pt, "1") == 0 || std::strcmp(pt, "baroque") == 0 || std::strcmp(pt, "on") == 0;
      const bool wantGerman = std::strcmp(pt, "1") == 0 || std::strcmp(pt, "german") == 0 || std::strcmp(pt, "on") == 0;
      if (wantBaroque && dir.style == Direction::kBaroque && !dir.jazz && !dir.amped) {
        concertPitch() = 415.0;
        std::fprintf(stderr, "  (tradition pitch: Baroque A = 415 Hz; PJ_PITCH_TRADITION)\n");
      } else if (wantGerman && dir.conducted > 0 && (dir.style == Direction::kClassical || dir.style == Direction::kRomantic)) {
        concertPitch() = 443.0;
        std::fprintf(stderr, "  (tradition pitch: orchestral A = 443 Hz; PJ_PITCH_TRADITION)\n");
      }
    }
    // The maqam and the iqa' (src/maqam.h, src/iqa.h): the whole band's tuning, set before any
    // instrument is built or calibrated; its rhythm, for the players of the percussion.
    keyTuning() = dir.maqam.tuning;
    {  // (a raga, its tuning and its singer's gestures: src/sing_hindustani.h)
      std::vector<std::string> sung;
      for (const auto& l : song.lyrics) sung.push_back(l.text);
      const std::string raga = readRaga(di.maqam, sung, &keyTuning());
      if (!raga.empty()) std::fprintf(stderr, "  (%s)\n", raga.c_str());
    }
    iqaPiece() = dir.iqa;
    // (the file's own steady quarter tones, now the tuning's: the wheel lets go of them)
    if (dir.maqam.tuning.on && dir.maqam.ownTones) {
      int freed = 0, kept = 0;
      for (int ch = 0; ch < 16; ++ch) {
        if (ch == 9) continue;
        std::map<int, int> down;   // keys sounding
        size_t w = SIZE_MAX;       // the wheel event in force
        double wRange = 200;       // (its range: the file's, or General MIDI's)
        BendRanges br;
        bool mine = false, other = false;  // (notes under it: of those tones alone, of others)
        auto settle = [&] {
          if (w == SIZE_MAX) return;
          Event& e = song.ev[w];
          const double c = ((e.b << 7 | e.a) - 8192) * wRange / 8192;
          if (std::fabs(c) >= 35 && std::fabs(c) <= 65) {
            if (mine && !other) { e.a = 0; e.b = 64; ++freed; }
            else if (mine) ++kept;
          }
        };
        auto see = [&](int key) {
          const double c = w == SIZE_MAX ? 0 : ((song.ev[w].b << 7 | song.ev[w].a) - 8192) * wRange / 8192;
          (dir.maqam.absorbed[key % 12] && std::fabs(c - keyTuning().cents[key % 12]) < 15 ? mine : other) = true;
        };
        for (size_t i = 0; i < song.ev.size(); ++i) {
          const Event& e = song.ev[i];
          if ((e.status & 15) != ch) continue;
          br.see(e);
          const int kind = e.status & 0xf0;
          if (kind == 0xe0) {
            settle();
            w = i;
            wRange = br.cents[ch] >= 0 ? br.cents[ch] : 200;
            mine = other = false;
            for (const auto& [k, v] : down) see(k);
          } else if (kind == 0x90 && e.b > 0) {
            down[e.a] = 1;
            see(e.a);
          } else if (kind == 0x80 || kind == 0x90) {
            down.erase(e.a);
          }
        }
        settle();
      }
      std::fprintf(stderr, "  (the file's own quarter tones: %d turns of the wheel now the tuning's%s)\n", freed, kept ? (", " + std::to_string(kept) + " kept (other notes under them)").c_str() : "");
    }
    // (An arranger gives a line's quarter tone a channel of its own, for its wheel. With the tone in the
    // band's table they are one player's again: a wind channel of at most two pitch classes, all of the
    // file's own tones, joins the one of the same program it takes turns with. PJ_MAQAM_JOIN=0: not.)
    if (dir.maqam.tuning.on && dir.maqam.ownTones && knob("PJ_MAQAM_JOIN", 1) > 0) {
      struct Ch { int prog = -1, n = 0; bool one = true, own = true, wheel = false; unsigned pcs = 0; int vol = 100, pan = 64; std::vector<std::pair<double, double>> t; } c[16];
      int pr16[16] = {};
      std::map<int, double> on;
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        Ch& x = c[ch];
        if (kind == 0xc0) pr16[ch] = e.a;
        if (kind == 0xb0 && e.a == 7) x.vol = e.b;
        if (kind == 0xb0 && e.a == 10) x.pan = e.b;
        if (kind == 0xe0) x.wheel |= (e.b << 7 | e.a) != 8192;  // (one the tuning has not taken)
        if (kind == 0x90 && e.b > 0) {
          x.one &= x.prog < 0 || x.prog == pr16[ch];
          x.prog = pr16[ch];
          ++x.n;
          x.pcs |= 1u << e.a % 12;
          x.own &= dir.maqam.absorbed[e.a % 12];
          on[ch * 128 + e.a] = e.t;
        } else if (kind == 0x80 || kind == 0x90) {
          if (auto it = on.find(ch * 128 + e.a); it != on.end()) { x.t.push_back({it->second, e.t}); on.erase(it); }
        }
      }
      auto windProg = [&](int p) {
        const Instrument* w = p < 0 ? nullptr : forProgram(p);
        return w && (w->kind == Kind::kFlute || w->kind == Kind::kDuct || w->kind == Kind::kEndBlown || w->reed() || w->lip()) && std::strcmp(w->family, "bagpipe") != 0;
      };
      for (int a = 0; a < 16; ++a) {
        const Ch& x = c[a];
        if (a == 9 || x.n < 2 || !x.one || !x.own || x.wheel || __builtin_popcount(x.pcs) > 2 || !windProg(x.prog)) continue;
        int best = -1, bestNear = 0;
        for (int b = 0; b < 16; ++b) {
          const Ch& y = c[b];
          if (b == a || b == 9 || !y.one || y.wheel || y.prog != x.prog || y.n < x.n || std::abs(y.vol - x.vol) > 12 || std::abs(y.pan - x.pan) > 12) continue;
          int near = 0, over = 0;  // (its notes within 0.15 s of one of the other's end or start; over another's)
          for (const auto& [p, q] : x.t) {
            bool nr = false, ov = false;
            for (const auto& [u, v] : y.t) {
              nr |= std::fabs(u - q) < 0.15 || std::fabs(v - p) < 0.15;
              ov |= std::min(q, v) - std::max(p, u) > 0.06;
            }
            near += nr;
            over += ov;
          }
          if (over <= 0.05 * x.n && near >= 0.7 * x.n && near > bestNear) best = b, bestNear = near;
        }
        if (best < 0) continue;
        for (Event& e : song.ev) {
          const int kind = e.status & 0xf0;
          if ((e.status & 15) == a && (kind == 0x90 || kind == 0x80)) e.status = uint8_t(kind | best);
        }
        std::fprintf(stderr, "  (channel %d's %d notes, the line's own tones, joined to channel %d's: one player)\n", a + 1, x.n, best + 1);
      }
    }
    if (!dir.maqam.why.empty()) std::fprintf(stderr, "  (the director: %s)\n", dir.maqam.why.c_str());
    if (!dir.iqaWhy.empty()) std::fprintf(stderr, "  (%s)\n", dir.iqaWhy.c_str());
    // The bass drum the drummer brings for this band (src/drumkit.cc chooseKick; PJ_KICK_KIND: one named).
    {
      KickSetup ks;
      ks.jazz = dir.jazz;
      ks.amped = dir.amped;
      ks.ballad = dir.ballad;
      ks.classical = dir.style != Direction::kUnknown;
      std::vector<double> lens;
      for (const Song::Tempo& x : song.tempo) lens.push_back(x.len);
      if (!lens.empty()) {
        std::nth_element(lens.begin(), lens.begin() + lens.size() / 2, lens.end());
        ks.bpm = 60 / std::max(0.05, lens[lens.size() / 2]);
      }
      bool chan[16] = {}, horn[16] = {}, orch[16] = {};
      int pr16[16] = {}, drumProg = 0;
      long first = -1, last = 0;
      int kicks = 0, onBeat = 0;
      std::vector<int> kv;
      std::set<int> orchKinds;
      int clashes = 0;
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pr16[ch] = e.a;
        if (kind != 0x90 || e.b == 0) continue;
        if (ch == 9) {
          if (first < 0) { first = long(e.tick); drumProg = pr16[9]; }
          last = long(e.tick);
          clashes += orchestraKit(kitProg(pr16[9])) && (e.a == 57 || e.a == 59);
          if (e.a == 35 || e.a == 36) {
            ++kicks;
            kv.push_back(e.b);
            const long ph = long(e.tick) % song.div;
            onBeat += ph < song.div / 8 || ph > song.div * 7 / 8;
          }
          continue;
        }
        const int p = pr16[ch] & 127;
        chan[ch] = true;
        horn[ch] |= p >= 56 && p <= 71;
        orch[ch] |= (p >= 40 && p <= 60) || (p >= 68 && p <= 75);
        if ((p >= 40 && p <= 60) || (p >= 68 && p <= 75)) orchKinds.insert(p);
        ks.brassSection |= p == 61;
        // Resolve bass program via forProgram() (PJ_KICK_BASS_SYNC=1, OrchestraReview Guitars p.2082):
        // when jazzBand swaps GM 33/35 to double-bass (gJazzUpright), report upright bass rather than
        // electric bass to chooseKick so jazz ballads select the 16"/18" jazz kick; 0 restores raw GM check.
        static const bool kKickBassSync = knob("PJ_KICK_BASS_SYNC", 1) > 0;
        const Instrument* bi = kKickBassSync && p >= 32 && p <= 39 ? forProgram(p) : nullptr;
        if (bi && std::strcmp(bi->name, "double-bass") == 0) {
          ks.uprightBass = true;
        } else {
          ks.electricBass |= p >= 33 && p <= 39;
          ks.uprightBass |= p == 32;
        }
        ks.organ |= p >= 16 && p <= 18;
      }
      for (int c = 0; c < 16; ++c) { ks.parts += chan[c]; ks.horns += horn[c]; ks.orchestral += orch[c]; }
      ks.brushes = first >= 0 && kitOf(drumProg) == Kit::kBrush;
      ks.kitProgram = first >= 0 ? kitProg(drumProg) : -1;
      ks.jazz |= first >= 0 && kJazzKit && kitFor(drumProg) == Kit::kJazz;  // (the file's Jazz kit: a jazz drummer's kick)
      const double beats = first >= 0 ? std::max(1.0, double(last - first) / song.div) : 1;
      ks.kicksPerBeat = kicks / beats;
      if (!kv.empty()) {
        std::nth_element(kv.begin(), kv.begin() + kv.size() / 2, kv.end());
        ks.kickVel = kv[kv.size() / 2];
      }
      ks.kickOnBeat = kicks ? double(onBeat) / kicks : 0;
      clashSize() = clashSizeFor(int(orchKinds.size()));
      if (clashes > 0)
        std::fprintf(stderr, "  (the concert cymbals: %d cm, the clash's weight x%.1f: %zu orchestral instruments; PJ_CLASH_SIZE %.2f)\n", clashSize() >= 1 ? 51 : 46,
                     std::pow(6.0, std::max(0.0, clashSize() - 1)), orchKinds.size(), clashSize());
      if (first >= 0) {
        std::string why;
        if (!chosenKick()) chosenKick() = chooseKick(ks, &why);
        else why = std::string(chosenKick()) + ": PJ_KICK_KIND";
        if (kicks > 0) std::fprintf(stderr, "  (the bass drum: %s)\n", why.c_str());
        // The kit tuned for the piece (planKit): the pitch classes sounding, in seconds, all the
        // parts' and the bass's (a bass program, or under C3) apart.
        double pcs[12] = {}, bassPc[12] = {};
        std::map<int, double> onAt;
        int prg[16] = {};
        for (const Event& e : song.ev) {
          const int ch = e.status & 15, kind = e.status & 0xf0;
          if (kind == 0xc0) prg[ch] = e.a;
          if (ch == 9 || (kind != 0x90 && kind != 0x80)) continue;
          const int id = ch * 128 + e.a;
          auto it = onAt.find(id);
          if (it != onAt.end()) {
            const double d = std::clamp(e.t - it->second, 0.0, 8.0);
            pcs[e.a % 12] += d;
            if ((prg[ch] >= 32 && prg[ch] <= 39) || e.a < 48) bassPc[e.a % 12] += d;
            onAt.erase(it);
          }
          if (kind == 0x90 && e.b > 0) onAt[id] = e.t;
        }
        std::string plan;
        planKit(chosenKick(), pcs, bassPc, &plan);
        std::fprintf(stderr, "  (the kit tuned: %s)\n", plan.c_str());
        // The snare and the toms gated, by the rules (src/snaregate.h, PJ_SNARE_GATE, PJ_TOM_GATE).
        DrumGateInput sg;
        sg.jazz = ks.jazz;
        sg.amped = ks.amped;
        sg.ballad = ks.ballad;
        sg.electricBass = ks.electricBass;
        sg.classical = ks.classical && !ks.electricBass && !ks.amped && 2 * ks.orchestral >= ks.parts;
        sg.barBeats = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
        sg.power = ks.kitProgram == 16;
        int prs[16] = {};
        std::vector<double> quarter;  // (the tempo map's at each stroke)
        size_t tm = 0;
        for (const Event& e : song.ev) {
          const int ch = e.status & 15, kind = e.status & 0xf0;
          if (kind == 0xc0) prs[ch] = e.a;
          if (kind != 0x90 || e.b == 0) continue;
          const double beat = double(e.tick) / song.div;
          if (ch != 9) { ++sg.notes[prs[ch] & 127]; continue; }
          const bool snare = e.a == 38 || e.a == 40;
          const bool tom = e.a == 41 || e.a == 43 || e.a == 45 || e.a == 47 || e.a == 48 || e.a == 50;
          if (e.a == 37) ++sg.crossSticks;
          if (e.a == (song.gs ? 25 : 29)) ++sg.rolls;
          if (!snare && !tom) continue;
          (snare ? sg.snare : sg.toms).push_back({beat, e.a, e.b});
          sg.brushes |= kitOf(prs[9]) != Kit::kStandard || orchestraKit(kitProg(prs[9]));
          while (tm + 1 < song.tempo.size() && song.tempo[tm + 1].beat <= beat) ++tm;
          if (!song.tempo.empty()) quarter.push_back(song.tempo[tm].len);
        }
        sg.bpm = ks.bpm;
        if (!quarter.empty()) {
          std::nth_element(quarter.begin(), quarter.begin() + quarter.size() / 2, quarter.end());
          sg.bpm = 60 / std::max(0.05, quarter[quarter.size() / 2]);
        }
        std::fputs(planDrumGates(sg).c_str(), stderr);
        // The kick's length tied to the rhythm (src/kicklength.h, PJ_KICK_LEN): what plays 35 and 36.
        {
          KickLengthInput kl;
          int pk = 0;
          for (const Event& e : song.ev) {
            const int ch = e.status & 15, kind = e.status & 0xf0;
            if (ch == 9 && kind == 0xc0) pk = e.a;
            if (ch != 9 || kind != 0x90 || e.b == 0 || (e.a != 35 && e.a != 36)) continue;
            kl.beats.push_back(double(e.tick) / song.div);
            kl.keys.push_back(e.a);
            if (!kl.inst) {
              const int kp = kitProg(pk);
              static const bool k909 = knob("PJ_909_KIT", 1) > 0;
              kl.inst = machineKit(kp) == 26 && k909 ? "PJ909" : machineKit(kp) >= 25 ? "analog-kit" : kp == 24 && e.a == 36 ? "electronic-kit" : chosenKick() ? chosenKick() : "jazz-kick";
            }
          }
          kl.jazz = ks.jazz;
          kl.ballad = ks.ballad;
          kl.classical = sg.classical;
          kl.brushes = ks.brushes;
          kl.bpm = sg.bpm;
          // A played record (the kick as it rings): folk, bluegrass or a string band, punk, a garage band. By the
          // file's name and its tracks' words; else by the band: the folk instruments' tune (the director's
          // folk idiom, or accordion, harmonica, banjo, fiddle, bagpipe, whistles a fifth of the notes with no
          // electric or synth sound); the banjo and fiddle a tenth with the acoustic guitars a quarter; overdriven
          // or distorted guitars a sixth, no synths, fast (150 a minute or more: punk) or a small band's (three
          // sounds at most, or a combo organ's: a garage band).
          {
            std::string text;
            const size_t sl = path.find_last_of('/');
            for (char c : (sl == std::string::npos ? path : path.substr(sl + 1)) + " " + song.names) text += char(std::tolower((unsigned char)c));
            for (const char* w : {"bluegrass", "folk", "punk", "garage"})
              if (!kl.played && text.find(w) != std::string::npos) kl.played = w;
            double all = 0, folkN = 0, picked = 0, acoustic = 0, dirt = 0, synth = 0, electric = 0, organ = 0;
            int sounds = 0;
            for (int pg = 0; pg < 128; ++pg) all += sg.notes[pg];
            for (int pg = 0; pg < 128; ++pg) {
              const double n = sg.notes[pg];
              if (n <= 0) continue;
              sounds += n >= 0.03 * all;
              if ((pg >= 104 && pg <= 111) || (pg >= 75 && pg <= 79 && pg != 76) || (pg >= 21 && pg <= 23)) folkN += n;
              if (pg == 105 || pg == 110) picked += n;
              if (pg == 24 || pg == 25) acoustic += n;
              if (pg == 29 || pg == 30) dirt += n;
              if ((pg >= 80 && pg <= 103) || pg == 38 || pg == 39) synth += n;
              if ((pg >= 26 && pg <= 31) || pg == 4 || pg == 5 || pg == 33 || pg == 34 || pg == 36 || pg == 37) electric += n;
              if (pg == 16 || pg == 17) organ += n;
            }
            if (!kl.played && all > 0) {
              if (dir.folk || (folkN >= 0.2 * all && synth == 0 && electric == 0)) kl.played = "folk";
              else if (picked >= 0.1 * all && picked + acoustic >= 0.25 * all && synth == 0 && dirt == 0) kl.played = "bluegrass or a string band";
              else if (dirt >= 0.16 * all && synth == 0 && sg.bpm >= 150) kl.played = "punk";
              else if (dirt >= 0.16 * all && synth == 0 && (sounds <= 3 || organ > 0)) kl.played = "a garage band";
            }
          }
          std::fputs(planKickLength(kl).c_str(), stderr);
        }
      }
    }
    // The flutes of a Baroque piece played on the Baroque flute (PJ_BAROQUE_FLUTE, 1; 0: never,
    // 2: always where it can): the director read the piece as Baroque, or the file is named by a
    // Baroque catalogue (BWV, HWV, TWV, BuxWV, RV: Bach, Handel, Telemann, Buxtehude, Vivaldi). Only
    // if every flute note is in its compass (D4 .. D6: it has no third octave, and a note folded
    // down is a wrong note), and not when -reinstrument says what the flute is.
    {
      static const double kBf = knob("PJ_BAROQUE_FLUTE", 1.0);
      const bool catalogue = baroqueCatalogue(path);
      bool ruled = false;
      for (const auto& [from, to] : gReinstrument) ruled |= from == "*" || from == "flute";
      const Instrument* bf = findInstrument("baroque-flute");
      if (kBf > 0 && bf && !ruled && (kBf >= 2 || dir.style == Direction::kBaroque || catalogue)) {
        int flutes = 0, lo = 127, hi = 0;
        for (const Span& sp : spans)
          if (sp.inst && std::strcmp(sp.inst->name, "flute") == 0) {
            ++flutes;
            lo = std::min(lo, int(song.ev[sp.on].a));
            hi = std::max(hi, int(song.ev[sp.on].a));
          }
        if (flutes > 0 && lo >= bf->lo && hi <= bf->hi) {
          gBaroqueFlute = bf;
          std::fprintf(stderr, "  the flutes on the Baroque flute (%s; their compass %d .. %d)\n",
                       dir.style == Direction::kBaroque ? "a Baroque reading" : catalogue ? "a Baroque catalogue's number" : "PJ_BAROQUE_FLUTE 2", lo, hi);
        } else if (flutes > 0) {
          std::fprintf(stderr, "  (the flutes stay modern: their notes %d .. %d beyond the Baroque flute's %d .. %d)\n", lo, hi, bf->lo, bf->hi);
        }
      }
    }
    // (the times must be the ticks' through the tempo map: so they are in a file as read)
    auto secAt = [](const std::vector<DirTempo>& tm, int div, uint64_t tick) {
      const double b = double(tick) / div;
      size_t k = 0;
      while (k + 1 < tm.size() && tm[k + 1].beat <= b) ++k;
      return tm.empty() ? b * 0.5 : tm[k].t + (b - tm[k].beat) * tm[k].len;
    };
    bool byTicks = true;
    for (const Event& e : song.ev) byTicks &= std::fabs(secAt(di.tempo, song.div, e.tick) - e.t) < 2e-3;
    if (dir.self && !byTicks) {
      std::fprintf(stderr, "  (the winds' own reading: the events' times are not their ticks': left out)\n");
      dir.self = false;
    }
    if (dir.acts && !byTicks) {
      std::fprintf(stderr, "  (director: the events' times are not their ticks': it stays out)\n");
      dir.acts = false;
    }
    // The vibrato for every note (Direction::vib): a cue of its own holding only the director's
    // vibrato, everything else as written; where the reading below gives a note its whole cue,
    // that replaces it. (Not the organs, with their own plans; not the drums.)
    if (dir.vib) {
      const size_t nq = std::min(order.size(), dir.cues.size());
      int planned = 0;
      for (size_t q = 0; q < nq; ++q) {
        const Span& sp = spans[order[q]];
        Event& on = song.ev[sp.on];
        if ((on.status & 15) == 9 || (sp.inst && (std::strcmp(sp.inst->family, "organ") == 0 || isTonewheel(sp.inst)))) continue;
        Cue v{};
        v.v[kCueLevel] = v.v[kCueLevelEnd] = 0.5f;
        v.v[kCueSwellPeak] = 0.5f;
        v.v[kCueLength] = 1;
        for (int k : {int(kCueVibDepth), int(kCueVibDelay), int(kCueVibRate), int(kCuePhraseEnd), int(kCueTongue), int(kCueJoin), int(kCuePhraseStart), int(kCueClimax), int(kCueMelody), int(kCueVibNear), int(kCueVibWould)})
          v.v[k] = dir.cues[q].v[k];
        v.v[kCueOnly] = 1;
        on.cue = int(dir.cues.size());
        dir.cues.push_back(v);
        ++planned;
      }
      if (planned > 0)  // (none planned, an organ's or a piano's piece: not said)
      std::fprintf(stderr, "  the director's vibrato and phrase ends: planned for every part's notes (%d)%s\n", planned,
                   dir.acts ? "" : dir.self ? ", the winds' read lines their whole reading" : ", only that");
    }
    if (dir.acts) {
      for (size_t q = 0; q < order.size(); ++q) {
        const Span& sp = spans[order[q]];
        const Cue& c = dir.cues[q];
        Event& on = song.ev[sp.on];
        Event& off = song.ev[sp.off];
        if (q < dir.onShift.size()) {  // (a trill played alive, the notes inégales: ticks moved; the organs too)
          on.tick = uint64_t(std::max(0L, long(on.tick) + dir.onShift[q]));
          off.tick = std::max(on.tick + 1, uint64_t(std::max(0L, long(off.tick) + dir.offShift[q])));
        }
        // (the organs articulate and balance by their own plans: they take the shared time only)
        if (sp.inst && (std::strcmp(sp.inst->family, "organ") == 0 || isTonewheel(sp.inst))) continue;
        if (q < dir.inhale.size() && dir.inhale[q].secs > 0) {  // (its breath goes where the note goes: below)
          on.air = uint8_t(std::clamp(int(std::lround(100 * dir.inhale[q].secs)), 1, 127) + (dir.inhale[q].nose ? 128 : 0));
          on.airLitres = uint8_t(std::clamp(int(std::lround(25 * dir.inhale[q].litres)), 1, 127));
        }
        on.cue = int(q);
        if (c.v[kCueLength] != 1) off.tick = on.tick + uint64_t(std::max(1.0, double(off.tick - on.tick) * c.v[kCueLength]));  // (over 1: a harpsichord's over-legato, the director's)
        // Key velocity: the emphasis for all; the level too where velocity is the loudness.
        const bool lined = dir.lined[on.status & 15];  // (its level is its line's: the key keeps a smaller accent)
        if ((lined || dir.rideLined[on.status & 15]) && q < dir.keyVel.size() && dir.keyVel[q] > 0) takeKeyVel(on, q);  // (as believed: Phrasing.md 2.0)
        double g = 1 + (lined ? 0.12 : 0.22) * c.v[kCueAccent];
        // (the reed organ's level is its feet's, the agogo's its stroke's, set each block: not in their keys as well)
        // (the fretless and the slap basses, though a gain follows their keys, have no breath to take it: in the keys too)
        if (sp.inst && (!velocityAsGain(*sp.inst) || std::strcmp(sp.inst->name, "fretless-bass") == 0 || slapBassInstrument(*sp.inst)) && !lined && !harmoniumInstrument(*sp.inst) && std::strcmp(sp.inst->name, "agogo") != 0) g *= 1 + 1.1 * (c.v[kCueLevel] - 0.5);
        on.b = uint8_t(std::clamp(int(std::lround(on.b * g)), 1, 127));
      }
      // The ornaments the player adds (Direction::orns, PJ_ORNAMENTS): each one's notes written in before the note it
      // graces, slurred to it and to each other (each a tick over into the next: the legato a player's fingers make),
      // its note begun where the ornament leaves it; each with a cue of its own from the note's (no vibrato, no phrase
      // end; the first keeps the note's way in and its weight, the others lighter), the note's own slurred into and
      // lighter (the resolution). Not the organs (their own plans) nor the drums.
      // (Nor in a piece sung in Japanese: its ornaments are the singer's own, the kobushi: src/sing_japan.h.)
      if (!dir.orns.empty() && ![&] { std::vector<std::string> t; for (const auto& l : song.lyrics) t.push_back(l.text); return hindustaniPiece().on /* (nor in a raga's piece: its ornaments are the singer's, src/sing_hindustani.h) */ || japanOrnamentsOut(t) || tarabOrnamentsOut(t) /* (nor under Arabic words: the singer's own 'urab in the maqam's steps, src/sing_tarab.h) */ || finnicOrnamentsOut(t) /* (nor in a runo song, a note a syllable: src/sing_finnic.h) */ || russianOrnamentsOut(t) /* (nor in a Church Slavonic chant: src/sing_russian.h) */
          || [&] {  // (nor under the words of the other traditions that have their singer's own ornaments: a trill was written into a jeli's praise line, the era's graces into a fado; PJ_ORNAMENTS_TRADITIONS=1: written in, as before)
               static const bool kIn = [] { const char* e = std::getenv("PJ_ORNAMENTS_TRADITIONS"); return e && std::atoi(e) > 0; }();
               if (kIn || t.empty()) return false;
               switch (guessLyricLanguage(t)) {
                 case LyricLang::kMandarin: case LyricLang::kZulu: case LyricLang::kXhosa: case LyricLang::kSotho: case LyricLang::kSwahili:
                 case LyricLang::kBambara: case LyricLang::kYoruba: case LyricLang::kWolof: return true;
                 default: break;
               }
               std::string about = lyricScoreAbout(), palo;
               for (char& ch : about) ch = char(std::tolower(static_cast<unsigned char>(ch)));
               if (iberiaCanteAbout(about, &palo)) return true;
               for (const char* w : {"fado", "bossa", "samba", "tango", "bolero", "ranchera", "huayno", "yarav", "blues", "gospel", "spiritual"})
                 if (about.find(w) != std::string::npos) return true;
               return false;
             }(); }()) {
        std::vector<Event> added;
        int done = 0;
        // The singer takes the director's ornaments by the licence of its style (SingerDesign.md 6.4, 6.5; 17 step 5):
        // a sung part's ornaments are asked of its ornament layer, not written in over it. As written (0): none;
        // conventions only (1, the classical file): the appoggiatura and the port de voix (a phrase end's, the
        // convention singers of the time took as written) and the cadential trill, no mordent nor turn; expected
        // variation (2, the baroque file): every kind; at 1 and 2 no more than the layer's density a phrase over the
        // part (rounded, at least one), taken one a phrase first, the appoggiaturas before the trills, then in time;
        // improvised (3): all the director's. The style is the singer's own (PJ_SINGER_STYLE, else a score's song with
        // words by the reading's era). PJ_SINGER_ORN_LICENCE=0: as before, every one written in.
        std::vector<char> keepOrn(dir.orns.size(), 1);
        if (static const bool kLic = knob("PJ_SINGER_ORN_LICENCE", 1) > 0; kLic) {
          auto sungAt = [&](size_t q) { return q < order.size() && spans[order[q]].inst && std::strcmp(spans[order[q]].inst->name, "voice-lead") == 0; };
          std::vector<size_t> sung;
          for (size_t k = 0; k < dir.orns.size(); ++k)
            if (sungAt(size_t(dir.orns[k].note))) sung.push_back(k);
          JazzSinger::Style st = JazzSinger::styleNamed(std::getenv("PJ_SINGER_STYLE"));
          if (st == JazzSinger::kAuto && song.score && std::any_of(song.lyrics.begin(), song.lyrics.end(), [](const auto& l) { return !l.text.empty(); }))
            st = dir.style == Direction::kBaroque ? JazzSinger::kBaroque : dir.style == Direction::kClassical ? JazzSinger::kClassical : JazzSinger::kRomantic;
          double dens = 0;
          const int lvl = JazzSinger::licenceOf(st, kLayerOrnament, &dens);
          if (!sung.empty() && lvl < 3) {
            for (size_t k : sung) keepOrn[k] = 0;
            auto phraseAt = [&](long tick) {
              for (size_t f = 0; f < dir.phrases.size(); ++f)
                if (tick >= dir.phrases[f].first && tick < dir.phrases[f].second) return int(f);
              return -1;
            };
            std::set<int> parts;  // (the sung part's phrases)
            for (const Span& sp : spans)
              if (sp.inst && std::strcmp(sp.inst->name, "voice-lead") == 0) parts.insert(phraseAt(long(song.ev[sp.on].tick)));
            const int cap = lvl == 0 ? 0 : std::max(1, int(std::lround(dens * double(parts.size()))));
            auto rank = [](const char* kind) {
              const std::string s = kind ? kind : "";
              return s == "appoggiatura" || s == "port de voix" ? 0 : s == "cadential trill" ? 1 : 2;
            };
            std::vector<size_t> cand;
            for (size_t k : sung)
              if (lvl >= 2 || rank(dir.orns[k].kind) < 2) cand.push_back(k);
            std::stable_sort(cand.begin(), cand.end(), [&](size_t x, size_t y) { return rank(dir.orns[x].kind) < rank(dir.orns[y].kind); });
            int took = 0;
            std::set<int> used;
            for (int pass = 0; pass < 2; ++pass)
              for (size_t k : cand) {
                if (took >= cap || keepOrn[k]) continue;
                const int f = phraseAt(long(song.ev[spans[order[size_t(dir.orns[k].note)]].on].tick));
                if (pass == 0 && used.count(f)) continue;
                keepOrn[k] = 1, used.insert(f), ++took;
              }
            std::fprintf(stderr, "  (the singer's ornament licence, %s: %d of the director's %zu ornaments on the sung part taken, %d at most over its %zu phrases)\n",
                         kSingerStyles[st >= 0 && st < JazzSinger::kAuto ? st : 0].name, took, sung.size(), cap, parts.size());
          }
        }
        for (size_t ko = 0; ko < dir.orns.size(); ++ko) {
          const Direction::Orn& o = dir.orns[ko];
          if (!keepOrn[ko]) continue;
          const size_t q = size_t(o.note);
          if (q >= order.size() || o.seg.empty()) continue;
          const Span& sp = spans[order[q]];
          if ((song.ev[sp.on].status & 15) == 9 || (sp.inst && (std::strcmp(sp.inst->family, "organ") == 0 || isTonewheel(sp.inst) || harmoniumInstrument(*sp.inst)))) continue;
          // (nor a bass line: nobody trills a walking bass; nor jazz parts unless jazz ornaments,
          // PJ_NO_JAZZ_ORN=1, OrchestraReview Guitars #2; nor the plucked instruments of other traditions,
          // whose graces are their own: the sitar's meend, the koto's oshi-de; the review of 2026-12-11)
          static const bool kNoJazzOrn = knob("PJ_NO_JAZZ_ORN", 1) > 0;
          if (dir.jazz && kNoJazzOrn) continue;
          if (sp.inst && (std::strcmp(sp.inst->family, "bass") == 0 || sp.inst->circuit()))
            continue;
          if (sp.inst && [&] {
                for (const char* nm : {"sitar", "shamisen", "koto", "kalimba", "banjo"})
                  if (std::strcmp(sp.inst->name, nm) == 0) return true;
                return false;
              }())
            continue;
          Event& on = song.ev[sp.on];
          Event& off = song.ev[sp.off];
          const long delta = q < dir.onShift.size() ? dir.onShift[q] : 0;
          const Cue base = dir.cues[q];
          for (size_t k = 0; k < o.seg.size(); ++k) {
            const long t0 = o.seg[k].first + delta, t1 = (k + 1 < o.seg.size() ? o.seg[k + 1].first : o.mainAt) + delta;
            Cue c = base;
            c.v[kCueVibDepth] = 0;
            c.v[kCuePhraseEnd] = 0;
            c.v[kCueClimax] = 0;
            c.v[kCueLegato] = 1;
            c.v[kCueLength] = 1;
            if (k > 0) {
              c.v[kCueJoin] = 1;
              c.v[kCuePhraseStart] = 0;
              c.v[kCueAccent] = std::max(-1.0f, base.v[kCueAccent] - 0.1f);
            }
            Event a = on, b = off;
            a.a = b.a = uint8_t(std::clamp(o.seg[k].second, 0, 127));
            a.tick = uint64_t(std::max(0L, t0));
            b.tick = uint64_t(std::max(t0 + 1, t1 + 1));
            if (k > 0) a.b = uint8_t(std::clamp(int(std::lround(on.b * 0.9)), 1, 127));
            a.cue = int(dir.cues.size());
            dir.cues.push_back(c);
            a.order = b.order = on.order;
            added.push_back(a);
            added.push_back(b);
          }
          on.tick = uint64_t(std::max(0L, o.mainAt + delta));
          if (off.tick <= on.tick) off.tick = on.tick + 1;
          Cue& m = dir.cues[q];
          m.v[kCueJoin] = 1;
          m.v[kCuePhraseStart] = 0;
          m.v[kCueAccent] = std::max(-1.0f, m.v[kCueAccent] - 0.1f);
          ++done;
        }
        song.ev.insert(song.ev.end(), added.begin(), added.end());
        if (done) std::fprintf(stderr, "  (the ornaments written in: %d, %zu notes)\n", done, added.size() / 2);
      }
      // The old-time fiddle's drones (PJ_FIDDLE_DRONE, 1; 0: none). The panel, 2026-12-11: "The fiddler drones because
      // the tune lives on it"; a reel had no open-string double stops and no cross-tuning. In a folk tune, a fiddle's
      // (or a violin's) note on a beat, an eighth or longer, takes the open string under the one it is stopped on
      // along with it, where the two sound well together (a third, fourth, fifth, sixth or octave), a little softer
      // and with no vibrato of its own; the open strings tuned by the tune's key as the fiddlers cross-tune (A: AEAE,
      // D: ADAE, G: GDGD; else GDAE). The fiddle's vibrato itself little: x0.3.
      if (dir.oldTime && knob("PJ_FIDDLE_DRONE", 1) > 0) {
        int open[4] = {55, 62, 69, 76};
        const char* tuning = "GDAE";
        if (song.tonic == 9) open[0] = 57, open[1] = 64, tuning = "AEAE";
        else if (song.tonic == 2) open[0] = 57, tuning = "ADAE";
        else if (song.tonic == 7) open[2] = 67, open[3] = 74, tuning = "GDGD";
        std::map<int, std::vector<size_t>> lines;  // (channel -> its fiddle notes, in time)
        for (size_t k = 0; k < spans.size(); ++k)
          if (spans[k].inst && (std::strcmp(spans[k].inst->name, "fiddle") == 0 || std::strcmp(spans[k].inst->name, "violin") == 0))
            lines[song.ev[spans[k].on].status & 15].push_back(k);
        std::vector<Event> added;
        int droned = 0, all = 0;
        const long e8 = std::max(1, song.div / 2), bar = song.barTicks > 0 ? long(song.barTicks) : 4L * song.div;
        for (auto& [ch, ln] : lines) {
          std::sort(ln.begin(), ln.end(), [&](size_t x, size_t y) { return song.ev[spans[x].on].tick < song.ev[spans[y].on].tick; });
          for (size_t j = 0; j < ln.size(); ++j) {
            Event& on = song.ev[spans[ln[j]].on];
            const Event& off = song.ev[spans[ln[j]].off];
            ++all;
            if (on.cue >= 0 && size_t(on.cue) < dir.cues.size()) dir.cues[size_t(on.cue)].v[kCueVibDepth] *= 0.3f, dir.cues[size_t(on.cue)].v[kCueVibWould] *= 0.3f;
            const long len = long(off.tick) - long(on.tick), pos = long(on.tick) % bar;
            if (len < e8 - e8 / 8 || (pos % (2 * e8) > e8 / 8 && len < 2 * e8)) continue;  // (an eighth on a beat, or a quarter anywhere)
            const int m = on.a;
            int s = -1;
            for (int q = 0; q < 4; ++q)
              if (m > open[q] && m - open[q] <= 7) s = q;  // (the string it is stopped on, in first position)
            if (s <= 0) continue;
            const int d = open[s - 1], iv = (m - d) % 12;
            if (!(iv == 0 || iv == 3 || iv == 4 || iv == 5 || iv == 7 || iv == 8 || iv == 9)) continue;
            // (not where the drone's key is a neighbour's melody note: their ends and starts would cross)
            if ((j > 0 && song.ev[spans[ln[j - 1]].on].a == d) || (j + 1 < ln.size() && song.ev[spans[ln[j + 1]].on].a == d)) continue;
            Event a = on, b = off;
            a.a = b.a = uint8_t(d);
            a.b = uint8_t(std::clamp(int(std::lround(on.b * 0.72)), 1, 127));
            b.tick = std::max(a.tick + 1, off.tick > 0 ? off.tick - 1 : off.tick);
            if (on.cue >= 0 && size_t(on.cue) < dir.cues.size()) {
              Cue c = dir.cues[size_t(on.cue)];
              // (one player, one cue: the tune's vibrato and its part stay, an open string has no use for them)
              c.v[kCueAccent] = std::max(-1.0f, c.v[kCueAccent] - 0.3f);
              a.cue = int(dir.cues.size());
              dir.cues.push_back(c);
            }
            added.push_back(a);
            added.push_back(b);
            ++droned;
          }
        }
        song.ev.insert(song.ev.end(), added.begin(), added.end());
        if (all) std::fprintf(stderr, "  (the fiddle's old-time manner: tuned %s, %d of its %d notes with an open string droned along, its vibrato x0.3)\n", tuning, droned, all);
      }
      // The piper's gracing (PJ_BAGPIPE_GRACE, 1; 0: as written). The bag never stops and the chanter has no tongue:
      // a note said again, a phrase's start and a beat's weight are made by gracenotes, ~30 ms each, on the beat (the
      // panel, 2026-12-11: no doublings, throws or grips; the College of Piping's rudiments): a repeated note split
      // by a high-G gracenote (by a high A on high G), a phrase's first note opened by one, and a strong beat's note
      // reached from another note doubled (high G, the note, the gracenote above it: low G..C a D, D an E, E an F#,
      // F# a high G). A file that writes its own (a tenth of its notes 60 ms or shorter) is left as written.
      if (knob("PJ_BAGPIPE_GRACE", 1) > 0) {
        std::map<int, std::vector<size_t>> pipes;
        for (size_t k = 0; k < spans.size(); ++k)
          if (spans[k].inst && std::strcmp(spans[k].inst->family, "bagpipe") == 0 && song.ev[spans[k].on].a >= 67) pipes[song.ev[spans[k].on].status & 15].push_back(k);
        auto lenAtTick = [&song](long tick) {  // (seconds a tick)
          const double b = double(tick) / song.div;
          size_t k = 0;
          while (k + 1 < song.tempo.size() && song.tempo[k + 1].beat <= b) ++k;
          return (song.tempo.empty() ? 0.5 : song.tempo[k].len) / song.div;
        };
        std::vector<Event> added;
        int reps = 0, starts = 0, doublings = 0;
        const long bar = song.barTicks > 0 ? long(song.barTicks) : 4L * song.div;
        for (auto& [ch, ln] : pipes) {
          std::sort(ln.begin(), ln.end(), [&](size_t x, size_t y) { return song.ev[spans[x].on].tick < song.ev[spans[y].on].tick; });
          int own = 0;
          for (size_t k : ln) own += double(song.ev[spans[k].off].tick - song.ev[spans[k].on].tick) * lenAtTick(long(song.ev[spans[k].on].tick)) <= 0.06;
          if (10 * own >= int(ln.size())) continue;
          for (size_t j = 0; j < ln.size(); ++j) {
            Event& on = song.ev[spans[ln[j]].on];
            Event& off = song.ev[spans[ln[j]].off];
            const long t = long(on.tick), len = long(off.tick) - t;
            const double spt = lenAtTick(t);
            const long g = std::max(1L, std::lround(0.030 / spt));  // (a gracenote's ticks)
            const int m = on.a;
            const Event* prev = j > 0 ? &song.ev[spans[ln[j - 1]].off] : nullptr;
            const bool start = !prev || double(t - long(prev->tick)) * spt > 0.12;
            const bool repeat = !start && song.ev[spans[ln[j - 1]].on].a == m;
            const bool strong = (t % bar) == 0 || (bar >= 4 * song.div && (t % bar) == bar / 2);
            std::vector<int> graces;
            if (repeat || start) graces = {m == 79 ? 81 : 79};
            else if (strong && m <= 78 && len * spt >= 0.18) graces = {79, m, m <= 73 ? 74 : m == 74 ? 76 : m == 76 ? 78 : 79};
            if (graces.empty() || len <= long(graces.size() + 2) * g) continue;
            if (graces.size() == 3) ++doublings; else if (repeat) ++reps; else ++starts;
            for (size_t k = 0; k < graces.size(); ++k) {
              Event a = on, b = off;
              a.a = b.a = uint8_t(graces[k]);
              a.tick = uint64_t(t + long(k) * g);
              b.tick = uint64_t(t + long(k + 1) * g);
              a.b = uint8_t(std::max(1, int(on.b)));
              if (on.cue >= 0 && size_t(on.cue) < dir.cues.size()) {
                Cue c = dir.cues[size_t(on.cue)];
                c.v[kCueVibDepth] = 0;
                c.v[kCueLegato] = 1;
                c.v[kCueJoin] = 1;
                c.v[kCuePhraseEnd] = 0;
                a.cue = int(dir.cues.size());
                dir.cues.push_back(c);
              }
              added.push_back(a);
              added.push_back(b);
            }
            on.tick = uint64_t(t + long(graces.size()) * g);
          }
        }
        song.ev.insert(song.ev.end(), added.begin(), added.end());
        if (!added.empty())
          std::fprintf(stderr, "  (the piper's gracing: %d repeated notes split, %d phrase starts, %d doublings; %zu gracenotes)\n", reps, starts, doublings, added.size() / 2);
      }
      // The Irish whistle's ornaments in a folk tune (PJ_WHISTLE_ORN, 1; 0: as written; the panel, 2026-12-11: "no cuts,
      // no taps, no rolls"). The whistle has no tongue to spare in a reel: a note said again is split by a cut, a quick
      // upper note (~22 ms, a finger lifted: the tune's own note a third or so above), and a bar's first note reached
      // from another is opened by one; a long note on a strong beat (a quarter or longer, at least 0.25 s) is rolled:
      // the note, a cut, the note, a tap (a finger striking the hole below: the tune's note a step under), the note,
      // in three even parts. Not on the whistle's lowest note (nothing to tap under it: there it stays plain). A file
      // that writes its own (a tenth of its notes 60 ms or shorter) is left as written.
      if (dir.folk && knob("PJ_WHISTLE_ORN", 1) > 0) {
        std::map<int, std::vector<size_t>> wh;
        for (size_t k = 0; k < spans.size(); ++k)
          if (spans[k].inst && std::strcmp(spans[k].inst->name, "whistle") == 0) wh[song.ev[spans[k].on].status & 15].push_back(k);
        auto lenAtTick = [&song](long tick) {  // (seconds a tick)
          const double b = double(tick) / song.div;
          size_t k = 0;
          while (k + 1 < song.tempo.size() && song.tempo[k + 1].beat <= b) ++k;
          return (song.tempo.empty() ? 0.5 : song.tempo[k].len) / song.div;
        };
        std::vector<Event> added;
        int cuts = 0, rolls = 0;
        const long bar = song.barTicks > 0 ? long(song.barTicks) : 4L * song.div;
        for (auto& [ch, ln] : wh) {
          std::sort(ln.begin(), ln.end(), [&](size_t x, size_t y) { return song.ev[spans[x].on].tick < song.ev[spans[y].on].tick; });
          int own = 0, lowest = 128;
          std::map<int, int> used;  // (the tune's keys and how often)
          for (size_t k : ln) {
            own += double(song.ev[spans[k].off].tick - song.ev[spans[k].on].tick) * lenAtTick(long(song.ev[spans[k].on].tick)) <= 0.06;
            ++used[song.ev[spans[k].on].a];
            lowest = std::min(lowest, int(song.ev[spans[k].on].a));
          }
          if (10 * own >= int(ln.size()) || ln.size() < 8) continue;
          const Instrument* in = spans[ln[0]].inst;
          const int bottom = in->lo + in->transpose;
          auto above = [&](int m) {  // (the cut: the tune's lowest key a third or more above, else a third)
            for (auto& [k, n] : used)
              if (k >= m + 3 && k <= m + 5) return k;
            return m + 4;
          };
          auto below = [&](int m) {  // (the tap: the tune's key a step under)
            for (int k = m - 1; k >= m - 2; --k)
              if (used.count(k)) return k;
            return m - 2;
          };
          for (size_t j = 0; j < ln.size(); ++j) {
            Event& on = song.ev[spans[ln[j]].on];
            Event& off = song.ev[spans[ln[j]].off];
            const long t = long(on.tick), len = long(off.tick) - t;
            const double spt = lenAtTick(t);
            const long g = std::max(1L, std::lround(0.022 / spt));
            const int m = on.a;
            const Event* prev = j > 0 ? &song.ev[spans[ln[j - 1]].off] : nullptr;
            const bool joined = prev && double(t - long(prev->tick)) * spt <= 0.08;
            const bool repeat = joined && song.ev[spans[ln[j - 1]].on].a == m;
            const bool barStart = joined && (t % bar) == 0;
            const bool strong = (t % bar) == 0 || (bar >= 4 * song.div && (t % bar) == bar / 2);
            // (graces: {key, start tick, end tick}; the note's own pieces between them)
            struct G { int key; long a, b; };
            std::vector<G> gr;
            std::vector<std::pair<long, long>> pieces;
            if (strong && len >= song.div - song.div / 8 && len * spt >= 0.25 && m - 1 > bottom && below(m) >= bottom) {
              const long p3 = len / 3;
              if (p3 <= 2 * g) continue;
              gr = {{above(m), t + p3, t + p3 + g}, {below(m), t + 2 * p3, t + 2 * p3 + g}};
              pieces = {{t, t + p3}, {t + p3 + g, t + 2 * p3}, {t + 2 * p3 + g, t + len}};
              ++rolls;
            } else if ((repeat || barStart) && len > 3 * g) {
              gr = {{above(m), t, t + g}};
              ++cuts;
            } else {
              continue;
            }
            auto cueOf = [&](bool grace) {
              if (on.cue < 0 || size_t(on.cue) >= dir.cues.size()) return on.cue;
              Cue c = dir.cues[size_t(on.cue)];
              c.v[kCueLegato] = 1;
              c.v[kCueJoin] = 1;
              if (grace) c.v[kCueVibDepth] = 0, c.v[kCuePhraseEnd] = 0;
              dir.cues.push_back(c);
              return int(dir.cues.size()) - 1;
            };
            for (const G& x : gr) {
              Event a = on, b = off;
              a.a = b.a = uint8_t(std::clamp(x.key, 0, 127));
              a.tick = uint64_t(x.a);
              b.tick = uint64_t(x.b);
              a.cue = cueOf(true);
              added.push_back(a);
              added.push_back(b);
            }
            if (pieces.empty()) {
              on.tick = uint64_t(t + g);
            } else {  // (a roll: the note in three pieces, slurred through its cut and its tap)
              on.tick = uint64_t(pieces[0].first);
              const uint64_t end = off.tick;
              off.tick = uint64_t(pieces[0].second);
              for (size_t q = 1; q < pieces.size(); ++q) {
                Event a = on, b = off;
                a.tick = uint64_t(pieces[q].first);
                b.tick = q + 1 == pieces.size() ? end : uint64_t(pieces[q].second);
                a.cue = cueOf(false);
                added.push_back(a);
                added.push_back(b);
              }
            }
          }
        }
        song.ev.insert(song.ev.end(), added.begin(), added.end());
        if (cuts + rolls)
          std::fprintf(stderr, "  (the whistle's ornaments: %d cuts on repeated notes and bars' first notes, %d rolls on long strong notes)\n", cuts, rolls);
      }
      // Mutes: a muted trumpet is another instrument (General MIDI 60): the trumpets' channels
      // change program where the mutes go on and come off. (The strings take theirs from the cue.)
      {
        std::set<int> trumpets;
        for (const Span& sp : spans)
          if (sp.inst && std::strcmp(sp.inst->name, "trumpet") == 0) trumpets.insert(song.ev[sp.on].status & 15);
        std::vector<Event> pc;
        for (int ch : trumpets)
          for (auto& [tick, on] : dir.mutes) {
            Event e{0, 0, uint8_t(0xc0 | ch), uint8_t(on ? 59 : 56), 0};
            e.tick = uint64_t(tick);
            pc.push_back(e);
          }
        song.ev.insert(song.ev.begin(), pc.begin(), pc.end());
      }
      song.tempo.clear();
      for (const DirTempo& x : dir.tempo) song.tempo.push_back({x.t, x.beat, x.len});
      for (Event& e : song.ev) e.t = secAt(dir.tempo, song.div, e.tick);
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
      for (int ch = 0; ch < 16; ++ch)
        for (auto& [tick, lv] : dir.level[ch]) dirLevel[ch].push_back({secAt(dir.tempo, song.div, uint64_t(tick)), lv});
    }
    if (!dir.acts && dir.lines) {
      // (the volume lines of a file with its own performance: the strings' and the others' keys read as a
      // line and accents too; the winds' below)
      for (size_t q = 0; q < order.size(); ++q) {
        Event& on = song.ev[spans[order[q]].on];
        const int ch = on.status & 15;
        if (dir.lined[ch] && !(dir.self && di.wind[ch]) && q < dir.keyVel.size() && dir.keyVel[q] > 0) takeKeyVel(on, q);
      }
      if (!dir.self)
        for (int ch = 0; ch < 16; ++ch)
          for (auto& [tick, lv] : dir.level[ch]) if (dir.lined[ch]) dirLevel[ch].push_back({secAt(di.tempo, song.div, uint64_t(tick)), lv});
    }
    if (!dir.acts && !dir.keyVel.empty()) {
      // (a part whose level the file rides itself (CC 11, CC 7) and that holds its tone: the ride is its line, its
      // keys only their accents, not each a fader step on top of it: Phrasing.md 2.0, PJ_VELRIDE)
      for (size_t q = 0; q < order.size() && q < dir.keyVel.size(); ++q) {
        Event& on = song.ev[spans[order[q]].on];
        const int ch = on.status & 15;
        if (dir.rideLined[ch] && !dir.lined[ch] && dir.keyVel[q] > 0) takeKeyVel(on, q);
      }
    }
    if (!dir.acts && !dir.heardLen.empty()) {  // (the joins heard from a recording: a detached note's key let go sooner)
      bool moved = false;
      for (size_t q = 0; q < order.size() && q < dir.heardLen.size(); ++q) {
        const float len = dir.heardLen[q];
        if (len <= 0 || len >= 1) continue;
        Event& on = song.ev[spans[order[q]].on];
        Event& off = song.ev[spans[order[q]].off];
        if (off.t <= on.t) continue;
        off.t = on.t + (off.t - on.t) * len;
        off.tick = on.tick + uint64_t(std::max(1.0, double(off.tick - on.tick) * len));
        moved = true;
      }
      if (moved) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
    }
    if (!dir.acts && dir.self) {
      // The winds' own reading: their notes' cues (the emphasis, the vibrato; a quantized file's
      // lengths, its breaths and sighs: a played one keeps its own but for the breaths) and their
      // levels, at the file's own times.
      bool moved = false;
      for (size_t q = 0; q < order.size(); ++q) {
        const Span& sp = spans[order[q]];
        const Event& on0 = song.ev[sp.on];
        const int ch = on0.status & 15;
        if (dir.level[ch].empty() || !di.wind[ch]) continue;  // (not a wind line of its own)
        const Cue& c = dir.cues[q];
        Event& on = song.ev[sp.on];
        Event& off = song.ev[sp.off];
        if (q < dir.inhale.size() && dir.inhale[q].secs > 0) {  // (its breath goes where the note goes: below)
          on.air = uint8_t(std::clamp(int(std::lround(100 * dir.inhale[q].secs)), 1, 127) + (dir.inhale[q].nose ? 128 : 0));
          on.airLitres = uint8_t(std::clamp(int(std::lround(25 * dir.inhale[q].litres)), 1, 127));
        }
        on.cue = int(q);
        if (dir.gridded && q < dir.onShift.size() && (dir.onShift[q] || dir.offShift[q])) {
          on.tick = uint64_t(std::max(0L, long(on.tick) + dir.onShift[q]));
          off.tick = std::max(on.tick + 1, uint64_t(std::max(0L, long(off.tick) + dir.offShift[q])));
          on.t = secAt(di.tempo, song.div, on.tick);
          off.t = secAt(di.tempo, song.div, off.tick);
          moved = true;
        }
        const bool aired = di.trumpet[ch] && !dir.inhale.empty();  // (its breaths are planned: src/breathplan.h)
        const float len = dir.gridded || (aired && c.v[kCueLegato] == 0) ? c.v[kCueLength] : std::min(1.0f, std::max(c.v[kCueLength], c.v[kCueLegato] > 0 ? 1.0f : 0.83f));
        if (len < 1 && off.t > on.t) {
          off.t = on.t + (off.t - on.t) * len;
          off.tick = on.tick + uint64_t(std::max(1.0, double(off.tick - on.tick) * len));
          moved = true;
        }
        if (q < dir.keyVel.size() && dir.keyVel[q] > 0) takeKeyVel(on, q);  // (its line is in the level: src/velline.h)
        on.b = uint8_t(std::clamp(int(std::lround(on.b * (1 + (dir.lined[ch] ? 0.12 : 0.22) * c.v[kCueAccent]))), 1, 127));
      }
      if (moved) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
      for (int ch = 0; ch < 16; ++ch)
        for (auto& [tick, lv] : dir.level[ch]) dirLevel[ch].push_back({secAt(di.tempo, song.div, uint64_t(tick)), lv});
    }
  }
}

}  // namespace playsong
}  // namespace pajupilli
