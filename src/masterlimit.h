// The song's level when it is written to a file (-play -o): as a mastering engineer would set it.
// Before, the whole song was turned down by its one loudest sample, so a single loud chord (ten
// agogo strokes at once: 16.6, a timpani's click, a part that blew up) set the level of everything
// else in the file. Now the song is turned down only by what its loud passages need, and the
// few peaks over that are taken by a limiter that looks ahead: it bends the level smoothly over
// 2 ms before the peak (PJ_LIMIT_LOOK, ms), never past the ceiling, and lets it back up with the
// time constant PJ_LIMIT_RELEASE (ms).
//
// The song's gain: its 10 ms blocks' peaks are sorted, the loudest 0.05 % of them (at least
// three: PJ_LIMIT_SHARE, %) set aside as outliers, and the next one may be limited by at most
// PJ_LIMIT_DB (2); past the loudest PJ_LIMIT_BUSY % (0.1) none is bent at all, so a sustained loud
// passage turns the song down instead of being squeezed; the outliers as deep as they need. The song is never turned up, and never down
// by more than its peak would have taken. PJ_LIMIT=0: the whole song down by its peak, as before.
#pragma once

#include <cstddef>
#include <utility>
#include <vector>

namespace pajupilli {

struct MasterLimitReport {
  double peak = 0;       // the song's largest sample before
  double gainDb = 0;     // the whole song's gain (dB, <= 0)
  double limitedMs = 0;  // how long the limiter bent the level by more than 0.1 dB
  double deepestDb = 0;  // the limiter's deepest bend (dB, <= 0) ...
  double deepestT = 0;   // ... and when (s)
  bool limiter = true;   // false: the whole song scaled by its peak (PJ_LIMIT=0)
};

// `all`: interleaved stereo at `rate`; brought under the ceiling (0.98) in place. `blown`: spans
// (frames, from, to) where a part blew up (-play's guard, PJ_PART_CEIL), with the 250 ms of its
// growth before the guard caught it: they do not count for the song's level, the limiter takes them.
MasterLimitReport masterLimit(std::vector<float>& all, int rate, const std::vector<std::pair<size_t, size_t>>& blown = {});

}  // namespace pajupilli
