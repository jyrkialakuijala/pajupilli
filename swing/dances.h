// The dance the band plays: swing, or one of the ballroom's others. Those have no swung eighths, a speed of their own (from the ballroom's rules: tango 32
// bars a minute, samba 50 of two beats, rumba 26, paso doble 60 of two beats, cha-cha-cha 30), and a pattern of two bars for the bass, the
// guitar and the drummer's hand percussion (traps.h); the dancers' steps are the same pattern's other side. All in quarter notes from the pattern's beginning.
//
// The tune and its chords stay what they are: a band of 1940 took the season's songs and played them as a rumba, too.
#pragma once

#include <vector>

#include "song.h"
#include "traps.h"

namespace swing {

struct Stroke { double at, len; int what; double level; };  // (what: the bass's 0 root, 1 fifth, 2 the root above; the guitar's nothing; else a Trap)
struct Pattern { std::vector<Stroke> bass, guitar, hands, steps; };

inline const Pattern& patternOf(Dance d) {
  static const Pattern kAll[kDances] = {
      // swing: its rhythm section is the engine's own; the steps are the lindy hop's: rock, step, tri-ple-step, tri-ple-step, over six beats and then a walk
      {{}, {}, {}, {{0, .3, kShoe, 1}, {1, .3, kHeel, .8}, {2, .2, kShoe, .9}, {2.5, .2, kHeel, .5}, {3, .3, kShoe, .8}, {4, .2, kHeel, .9}, {4.5, .2, kShoe, .5}, {5, .3, kHeel, .8}, {6, .3, kShoe, 1}, {7, .3, kHeel, .8}}},
      // tango: four hard beats, then three-three-two; the snare drags into the next bar. Slow, slow, quick, quick, slow
      {{{0, .45, 0, 1}, {1, .4, 1, .8}, {2, .45, 0, .95}, {3, .4, 1, .8}, {4, 1.2, 0, 1.1}, {5.5, .9, 1, .9}, {7, .6, 0, 1}},
       {{0, .22, 0, 1}, {1, .18, 0, .8}, {2, .22, 0, 1}, {3, .18, 0, .8}, {4, .3, 0, 1.1}, {5.5, .3, 0, 1}, {7, .3, 0, 1.05}},
       {{3.5, .5, kSnare, .7}, {4, .05, kSnare, .7}, {5.5, .05, kSnare, .6}, {7, .05, kSnare, .7}, {7.5, .5, kSnare, .8}, {0, .05, kSnare, .7}, {1.75, .1, kCastanet, .5}, {2, .1, kCastanet, .8}},
       {{0, .5, kShoe, 1}, {2, .5, kHeel, 1}, {4, .3, kShoe, .9}, {5, .3, kHeel, .9}, {6, .5, kShoe, 1.1}}},
      // samba: one-a-two; the big drum answers on two, the maracas run in sixteenths
      {{{0, .65, 0, .9}, {.75, .2, 0, .7}, {1, .65, 1, 1.05}, {1.75, .2, 1, .7}, {2, .65, 0, .9}, {2.75, .2, 0, .7}, {3, .65, 1, 1.05}, {3.75, .2, 1, .7}, {4, .65, 0, .9}, {4.75, .2, 0, .7}, {5, .65, 1, 1.05}, {5.75, .2, 1, .7}, {6, .65, 0, .9}, {6.75, .2, 0, .7}, {7, .65, 1, 1.05}, {7.75, .2, 1, .7}},
       {{0, .2, 0, 1}, {.75, .2, 0, .9}, {1.5, .2, 0, 1}, {2.5, .2, 0, .9}, {3.25, .2, 0, 1}, {4, .2, 0, .9}, {4.75, .2, 0, .9}, {5.5, .2, 0, 1}, {6.25, .2, 0, .9}, {7, .2, 0, 1}},
       [] { std::vector<Stroke> h;
            for (int k = 0; k < 32; ++k) h.push_back({.25 * k, .05, kMaraca, (k & 3) == 0 ? .8 : (k & 3) == 3 ? .7 : .4});
            for (int b = 0; b < 8; ++b) h.push_back({double(b), .1, kCongaLow, b & 1 ? 1 : .45});
            for (double t : {0.0, .75, 1.5, 2.5, 3.0, 3.75, 4.5, 5.25, 6.0, 7.0}) h.push_back({t, .1, kCowbell, .5});
            return h; }(),
       {{0, .3, kShoe, 1}, {.75, .1, kHeel, .5}, {1, .3, kShoe, .9}, {2, .3, kHeel, 1}, {2.75, .1, kShoe, .5}, {3, .3, kHeel, .9}, {4, .3, kShoe, 1}, {4.75, .1, kHeel, .5}, {5, .3, kShoe, .9}, {6, .3, kHeel, 1}, {6.75, .1, kShoe, .5}, {7, .3, kHeel, .9}}},
      // rumba: the claves' three and two, a bongo's running eighths, the bass long on one. Quick, quick, slow, from the second beat
      {{{0, 1.8, 0, 1}, {2, .9, 1, .8}, {3, .9, 2, .85}, {4, 1.8, 0, 1}, {6, .9, 1, .8}, {7, .9, 2, .85}},
       {{.5, .35, 0, .8}, {1, .6, 0, .9}, {2.5, .35, 0, .8}, {3, .6, 0, .9}, {4.5, .35, 0, .8}, {5, .6, 0, .9}, {6.5, .35, 0, .8}, {7, .6, 0, .9}},
       [] { std::vector<Stroke> h;
            for (double t : {0.0, 1.5, 3.0, 5.0, 6.0}) h.push_back({t, .1, kClave, .9});
            for (int k = 0; k < 16; ++k) h.push_back({.5 * k, .05, kMaraca, k & 1 ? .65 : .45}), h.push_back({.5 * k, .1, (k & 7) >= 6 ? kCongaLow : kCongaHigh, (k & 7) >= 6 ? .75 : k & 1 ? .3 : .5});
            return h; }(),
       {{1, .4, kShoe, .8}, {2, .4, kHeel, .8}, {3, .9, kShoe, .9}, {5, .4, kHeel, .8}, {6, .4, kShoe, .8}, {7, .9, kHeel, .9}}},
      // paso doble: a march for a bullfight; castanets run into every beat's stamp
      {{{0, .5, 0, 1.1}, {1, .4, 1, .85}, {2, .5, 0, 1}, {3, .4, 1, .85}, {4, .5, 0, 1.1}, {5, .4, 1, .85}, {6, .5, 0, 1}, {7, .4, 1, .85}},
       {{.5, .18, 0, .9}, {1.5, .18, 0, .9}, {2.5, .18, 0, .9}, {3.5, .18, 0, .9}, {4.5, .18, 0, .9}, {5.5, .18, 0, .9}, {6.5, .18, 0, .9}, {7.5, .18, 0, .9}},
       [] { std::vector<Stroke> h;
            for (int b = 0; b < 8; ++b) h.push_back({double(b), .05, kSnare, b & 1 ? .5 : .85}), h.push_back({b + .5, .05, kSnare, .4}), h.push_back({b + .75, .05, kSnare, .4});
            for (int b = 1; b < 8; b += 2) h.push_back({b + .25, .1, kCastanet, .5}), h.push_back({b + .5, .1, kCastanet, .6}), h.push_back({b + .75, .1, kCastanet, .7}), h.push_back({double((b + 1) & 7), .1, kCastanet, 1});
            return h; }(),
       {{0, .3, kShoe, 1.2}, {1, .3, kHeel, .7}, {2, .3, kShoe, .8}, {3, .3, kHeel, .7}, {4, .3, kShoe, 1.2}, {5, .3, kHeel, .7}, {6, .3, kShoe, .8}, {7, .3, kHeel, .7}}},
      // cha-cha-cha: a cowbell on every beat, the guiro's long-short-short, the drums' two open strokes: two, three, cha-cha-cha
      {{{0, .8, 0, 1}, {1.5, .4, 1, .8}, {2, .8, 1, .9}, {3, .4, 0, .9}, {3.5, .4, 2, .8}, {4, .8, 0, 1}, {5.5, .4, 1, .8}, {6, .8, 1, .9}, {7, .4, 0, .9}, {7.5, .4, 2, .8}},
       {{1, .25, 0, 1}, {2.5, .2, 0, .8}, {3, .25, 0, 1}, {5, .25, 0, 1}, {6.5, .2, 0, .8}, {7, .25, 0, 1}},
       [] { std::vector<Stroke> h;
            for (int b = 0; b < 8; ++b) h.push_back({double(b), .1, kCowbell, b & 1 ? .6 : .9});
            for (int b = 0; b < 8; b += 2) h.push_back({double(b), .7, kGuiro, .9}), h.push_back({b + 1.0, .16, kGuiro, .7}), h.push_back({b + 1.5, .16, kGuiro, .7});
            for (int b = 0; b < 8; b += 4) h.push_back({b + 1.0, .1, kCongaHigh, .8}), h.push_back({b + 3.0, .1, kCongaLow, .9}), h.push_back({b + 3.5, .1, kCongaLow, .95});
            return h; }(),
       {{0, .4, kShoe, 1}, {1, .4, kHeel, .9}, {2, .4, kShoe, .9}, {3, .2, kHeel, .8}, {3.5, .2, kShoe, .7}, {4, .4, kHeel, 1}, {5, .4, kShoe, .9}, {6, .4, kHeel, .9}, {7, .2, kShoe, .8}, {7.5, .2, kHeel, .7}}}};
  return kAll[d];
}

}  // namespace swing
