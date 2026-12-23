// The song's beat, for players who keep time with it (the drummer's brush
// circles): set by the MIDI file player as it renders; not valid live.
#pragma once

#include "learningbare.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace pajupilli {

struct SongClock {
  bool valid = false;
  double beatLen = 0.5;  // seconds a quarter note, now
  double beat = 0;       // quarter notes since the song's start, now
  // A general pause: the whole band silent (no note held in any part but the
  // drums, none begun for two beats, none to come within the next beat), or
  // the song over.
  bool pause = false;
  // The song's key: its tonic as a pitch class (0 = C .. 11 = B; -1: not
  // known), from the file's key signature or, without one, from which notes
  // it uses most. For what is tuned to a key before playing (a harpsichord).
  int tonic = -1;
  bool minor = false;
  // What the band is playing, for players who listen: the song's time now
  // (s), and when each pitch (MIDI key, any part but the drums) was last
  // begun (s; far in the past: never).
  double now = 0;
  double start = 0;      // (-start_time: where in the song the rendering began, s)
  bool playing = false;  // (a file is being rendered: -play; messages carry the song's time, src/heard.h)
  double lastOn[128];
  // The ending: from this moment of the song (s) no brush circles on the snare of its own accord or because
  // the file holds a swirl (two bars before the final note; the file player sets it). Strokes still sound.
  double brushEnd = 1e18;
  // What the brushed snare's tapping hand listens to (the file player's reading of the whole song, in the
  // song's beats, in order, not overlapping): under a singer the taps thinned to a soft 2 and 4; in a bass
  // solo only the lightest of them, half as often; after a soloist's phrase end a short answer in the gap.
  enum TapKind { kTapThin, kTapHush, kTapAnswer };
  struct TapCue { double b0, b1; int kind; };
  std::vector<TapCue> tapCues;
  // The brushes' swirl: from this beat on, the beats a turn takes (1 a quarter note, 2 a half, 0.5 a swung eighth, 4 a bar), by 8 bars;
  // the file player's reading of the tempo, the texture and the bass's feel (src/rideplan.h planSwirl). Empty: by the tempo alone.
  std::vector<std::pair<double, double>> swirlTurns;
  double beatsPerBar = 4;
  // How much happens in the melody (piano, guitar, leads: what begins from middle C up), by the beat, 0 .. 1 (src/drumkit.h melodyActivity): the
  // swirl's decorations are kept for where it is little. Empty: not known.
  std::vector<float> melody;
  // The swirl's lag by the beat (planSwirlLag, src/rideplan.h): how late its pull lands (s), how deep it trails before (0 .. 1). Empty: 0.4 deep.
  std::vector<float> swirlLate, swirlDeep;
  // What drives the swirl's wheel: the strokes that keep the time, in order: when (s), which beat it is, how much it weighs.
  struct Pulse { double t, beat; float w; };
  std::vector<Pulse> pulses;
  // By the beat: whether the drummer's right hand keeps the time on the ride or the hi-hat (none left for the snare), and how late the
  // band's beat is against the file's clock (s).
  std::vector<char> handKept;
  std::vector<char> rideKept;  // (on the ride)
  std::vector<char> rideBrushed;  // (the ride struck with a brush: a Brush kit then, by the beat: the kit may change in the piece)
  bool brushedAt(double b) const {
    if (rideBrushed.empty()) return false;
    return rideBrushed[std::clamp<long>(long(std::floor(b)), 0, long(rideBrushed.size()) - 1)];
  }
  bool rideAt(double b) const {
    const long i = long(std::floor(b));
    return i >= 0 && i < long(rideKept.size()) && rideKept[i];
  }
  std::vector<float> bandLate;
  // Where the ride repeats its figure r---r-r- (src/rideplan.h planRidePatterns), in the file's beats, in order: from b0 to b1, `len` beats long from `phase`,
  // its strokes at 0, half of it, and `skip` (of it). The swirl goes with it.
  struct Figure { double b0, b1, len, phase, skip; };
  std::vector<Figure> figures;
  // A jazz piece (its slow ones: the brushes' backbeat, src/snareinst.cc), and the file's own strokes on the snare, in the band's beats, in order.
  bool jazz = false;
  // Straight eighths or a Latin groove (bossa) all through: the brushes' left hand goes back and forth in lines, not circles.
  bool straight = false;
  std::vector<double> snareStrokes;
  bool snareIn(double b0, double b1) const {
    auto it = std::lower_bound(snareStrokes.begin(), snareStrokes.end(), b0);
    return it != snareStrokes.end() && *it < b1;
  }
  bool handNow() const {
    if (!valid || handKept.empty()) return false;
    return handKept[std::clamp<long>(long(std::floor(beat)), 0, long(handKept.size()) - 1)];
  }
  double lateNow() const {
    if (!valid || bandLate.empty()) return 0;
    const double q = std::clamp(beat, 0.0, double(bandLate.size()) - 1.001);
    const size_t k = std::min(bandLate.size() - 1, size_t(q)), k1 = std::min(k + 1, bandLate.size() - 1);
    return bandLate[k] + (q - k) * (bandLate[k1] - bandLate[k]);
  }
  double melodyNow() const {
    if (!valid || melody.empty()) return 0;
    return melody[std::clamp<long>(long(std::floor(beat)), 0, long(melody.size()) - 1)];
  }
  SongClock() { for (double& t : lastOn) t = -1e9; }
  static SongClock& get() {
    static SongClock c;
    return bareOr(c);
  }
};

}  // namespace pajupilli
