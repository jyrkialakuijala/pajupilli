// The kit's tuning for the piece (-play): the drummer tunes the drums for the band before the
// piece, in the planning phase, with the bass drum chosen (src/drumkit.cc planKit). Read by the
// drums as they are built: the bass drum's note and its towel (src/kick.cc), the toms' notes
// (src/tom.cc), the snare's two heads (src/snare.cc). Unset (live, -seq, -inst): each drum's own.
#pragma once

#include <cstring>

namespace pajupilli {

struct KitTuning {
  bool set = false;
  const char* kick = nullptr;  // the bass drum it is for (the piece's kind)
  double kickHz = 0;       // the bass drum's note (its heads' in-phase pair), Hz
  double kickDamp = 1;     // its damping x this (a towel against the batter)
  // The toms' notes by size: tom-10, tom-12, tom-13, tom-14, tom-16, tom-16-low.
  double tomHz[6] = {};
  // The snare's heads, each its own pitch as the drummer taps it with the other one muted: the
  // head's (0,1) mode, Hz.
  double snareTopHz = 0, snareBottomHz = 0;
};
KitTuning& kitTuning();

inline int tomIndex(const char* name) {
  static const char* const k[6] = {"tom-10", "tom-12", "tom-13", "tom-14", "tom-16", "tom-16-low"};
  for (int i = 0; i < 6; ++i)
    if (std::strcmp(k[i], name) == 0) return i;
  return -1;
}

}  // namespace pajupilli
