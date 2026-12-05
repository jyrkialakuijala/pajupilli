#include "bandroom.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "knob.h"

namespace pajupilli {

namespace {

// The felt tempo: the backbeat falls two felt beats apart, however the file is notated (a ballad
// written at 140 has its snare once a bar). The snare's firm strokes, the median of the times
// between them; 0 if there are too few.
double backbeatTempo(const std::vector<BandRoomInput::Stroke>& s) {
  if (s.size() < 16) return 0;
  std::vector<int> v;
  for (const auto& x : s) v.push_back(x.vel);
  std::nth_element(v.begin(), v.begin() + v.size() * 3 / 4, v.end());
  const double firm = 0.8 * v[v.size() * 3 / 4];
  std::vector<double> d;
  double last = -1;
  for (const auto& x : s) {
    if (x.vel < firm) continue;
    if (last >= 0 && x.t - last > 0.3) d.push_back(x.t - last);  // (a fill's or a roll's strokes are nearer)
    if (last < 0 || x.t - last > 0.3) last = x.t;
  }
  if (d.size() < 12) return 0;
  std::nth_element(d.begin(), d.begin() + d.size() / 2, d.end());
  return 120 / d[d.size() / 2];
}

double ramp(double x, double a, double b) { return std::clamp((x - a) / (b - a), 0.0, 1.0); }

RoomSpec between(const RoomSpec& a, const RoomSpec& b, double f) {  // (geometric means, as jazz's rooms)
  RoomSpec r = f >= 1 ? b : a;
  if (f > 0 && f < 1) {
    r.volume = a.volume * std::pow(b.volume / a.volume, f);
    r.rt60 = a.rt60 * std::pow(b.rt60 / a.rt60, f);
    r.listener = a.listener * std::pow(b.listener / a.listener, f);
  }
  return r;
}

}  // namespace

BandRoom bandRoom(const BandRoomInput& in) {
  BandRoom r;
  long mel = 0, strokes = 0;
  for (int n : in.notes) mel += n;
  for (int n : in.drums) strokes += n;
  if (mel < 50) return r;
  auto share = [&](int a, int b) {
    long s = 0;
    for (int p = a; p <= b; ++p) s += in.notes[p];
    return double(s) / mel;
  };
  const double synth = share(38, 39) + share(50, 51) + share(62, 63) + share(80, 103);
  const double keys = share(7, 7) + share(16, 18);  // (clavinet, the electric organs)
  const double elGuitar = share(27, 30), dist = share(29, 30), elBass = share(33, 39), upright = share(32, 32);
  const double orchestra = share(40, 47) + share(56, 60) + share(68, 79);  // (solo strings, timpani, brass, woodwinds)
  // A drum part with the makings of a beat. The cross-stick is a backbeat only beside amplifiers or
  // synths (a ballad's verse): alone it is as likely a bossa's. No orchestra's percussion; brushes
  // only under electric guitars.
  const long kick = in.drums[35] + in.drums[36];
  const long back = in.drums[38] + in.drums[40] + in.drums[39] + (elGuitar + synth >= 0.05 ? in.drums[37] : 0);
  const bool beat = strokes >= 100 && kick >= 24 && back >= 16 && !(in.kit >= 48 && in.kit <= 55) && !(in.kit >= 40 && in.kit <= 47 && elGuitar < 0.15);
  const bool played = beat && (elBass >= 0.03 || dist >= 0.03 || elGuitar >= 0.08 || synth >= 0.1 || keys >= 0.05);
  const bool guitars = dist >= 0.2 || elGuitar + elBass >= 0.6;  // (a band whose drums are not in the file)
  const bool band = (played || guitars) && upright <= elBass + elGuitar + keys && orchestra < (played ? 0.65 : 0.5);
  const bool electronic = (synth >= 0.3 && strokes >= 100) || synth >= 0.6;
  // Rock and roll swings and may read as jazz: the electric guitars (a jazz guitarist's is another
  // program) or the synths over an electric bass say otherwise. (An organ trio's, a fusion band's few: jazz.)
  const bool jazz = in.jazz && dist < 0.04 && !(beat && elGuitar >= 0.15) && !(beat && synth >= 0.15 && elBass >= 0.05 && upright < elBass);
  if (knob("PJ_BAND_ROOM_DEBUG", 0) > 0)
    std::fprintf(stderr, "  (bandroom: synth %.2f dist %.2f guitar %.2f bass %.2f upright %.2f orchestra %.2f, strokes %ld kick %ld back %ld kit %d, jazz %d pop %d)\n",
                 synth, dist, elGuitar, elBass, upright, orchestra, strokes, kick, back, in.kit, in.jazz, in.pop);
  if (!(in.pop || (!jazz && (band || electronic)))) return r;
  r.studio = true;
  const double felt = beat ? backbeatTempo(in.backs) : 0;
  r.bpm = felt > 0 ? felt : 60 / std::max(in.quarter, 0.05);
  // (the backbeat may be half the written tempo; less, or under 40, is a snare that only marks the bars)
  const double written = 60 / std::max(in.quarter, 0.05);
  if (r.bpm < std::max(40.0, 0.45 * written) || r.bpm > 2.2 * written) r.bpm = written;
  // A ballad: slow, and gentle: no wall of distorted guitars, and no drums busy over a slow
  // backbeat (hip hop, half-time rock, drum and bass).
  static const double kSlow = knob("PJ_BAND_ROOM_SLOW", 84), kSmall = knob("PJ_BAND_ROOM_SMALL", 70), kHall = knob("PJ_BAND_ROOM_HALL", 54);
  static const double kBusy = knob("PJ_BAND_ROOM_BUSY", 6.5), kDist = knob("PJ_BAND_ROOM_DIST", 0.08);
  const double busy = in.drumSecs > 0 ? strokes / in.drumSecs : 0;
  // (by degrees, half way at the knobs' values: no jump from one room to the next)
  r.gentle = (1 - ramp(dist, 0.5 * kDist, 1.5 * kDist)) * (1 - ramp(busy, 0.77 * kBusy, 1.23 * kBusy)) * (beat || strokes < 100 ? 1 : 0);
  r.dist = dist;
  const RoomSpec &st = *findRoom("studio"), &sm = *findRoom("smallhall"), &ha = *findRoom("hall");
  r.room = st;
  double depth = 0;  // 0 the studio, 1 the small hall, 2 the hall
  if (r.bpm < kSlow)
    depth = r.gentle * (r.bpm > kSmall ? std::log(kSlow / r.bpm) / std::log(kSlow / kSmall)
                                       : 1 + std::min(1.0, std::log(kSmall / r.bpm) / std::log(kSmall / kHall)));
  if (depth > 0) r.room = depth > 1 ? between(sm, ha, depth - 1) : between(st, sm, depth);
  char b[300];
  std::snprintf(b, sizeof b, "%s, %.0f a minute%s%s: in %s (%.0f m3, %.2f s)", in.pop ? "pop" : electronic ? "electronic music" : "a rock or pop band",
                r.bpm, felt > 0 && r.bpm == felt ? " by the backbeat" : "",
                r.bpm >= kSlow ? "" : r.gentle > 0.75 ? ", a ballad" : r.gentle > 0.05 ? ", half a ballad" : ", slow but not gentle",
                r.room.volume == st.volume ? "the studio" : r.room.volume == ha.volume ? "the hall" : r.room.volume < sm.volume ? "a room between the studio and the small hall" : r.room.volume == sm.volume ? "the small hall" : "a room between the small hall and the hall",
                r.room.volume, r.room.rt60);
  r.why = b;
  return r;
}

RoomSpec singerRoom(const BandRoom& band, double notesPerSecond, double* times) {
  static const double kTimes = std::clamp(knob("PJ_SINGER_ROOM", 2.0), 1.0, 4.0);
  const double slow = 1 - ramp(std::log(band.bpm), std::log(84), std::log(120));
  const double amount = slow * (1 - ramp(notesPerSecond, 2.5, 5)) * (1 - ramp(band.dist, 0.1, 0.3));
  *times = std::pow(kTimes, amount);
  return widerRoom(band, *times);
}

RoomSpec widerRoom(const BandRoom& band, double times) {
  RoomSpec r = band.room;
  // (from the studio to the small hall the decay goes by the volume's 0.46th power, on to the hall by its 0.45th)
  r.rt60 = std::max(r.rt60, std::min(2.2, r.rt60 * std::pow(times, 0.455)));
  r.volume *= times;
  r.listener *= std::sqrt(times / (r.rt60 / band.room.rt60));  // (the critical distance's)
  return r;
}

}  // namespace pajupilli
