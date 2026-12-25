// What the tiles of the held instruments share (src/heldtile.h).
#include "heldtile.h"

#include <algorithm>
#include <cmath>

namespace pajupilli {

using namespace video;

namespace {

// (family: keysvideo.cc's squares: 0 woodwinds, 2 percussion, 3 plucked, 5 voices, 6 scenes, 7 the organ's pipes)
struct Kind { const char* name; int family; float aspect; const char* label; std::unique_ptr<HeldTile> (*make)(HeldPart, float, float, float, float); };
const Kind kKinds[] = {
    {"castanets", 2, 1.0f, "", makeHandTile},      {"clash-cymbals", 2, 1.7f, "cymbals", makeHandTile},
    {"tambourine", 2, 1.0f, "", makeHandTile},     {"triangle", 2, 1.0f, "", makeHandTile},
    {"cowbell", 2, 1.0f, "", makeHandTile},        {"agogo", 2, 1.0f, "agog\xc3\xb4", makeHandTile},
    {"shaker", 2, 1.1f, "", makeHandTile},         {"maracas", 2, 1.0f, "", makeHandTile},
    {"caxixi", 2, 1.0f, "", makeHandTile},         {"cabasa", 2, 1.0f, "", makeHandTile},
    {"jingle-bell", 2, 1.0f, "sleigh bells", makeHandTile}, {"claves", 2, 1.2f, "", makeHandTile},
    {"stick-click", 2, 1.2f, "sticks", makeHandTile}, {"slapstick", 2, 1.2f, "", makeHandTile},
    {"guiro", 2, 1.3f, "g\xc3\xbciro", makeHandTile}, {"hand-clap", 2, 1.0f, "hand clap", makeHandTile},
    {"bongo", 2, 1.4f, "bongos", makeHandTile},    {"conga", 2, 1.2f, "congas", makeHandTile},
    {"timbale", 2, 1.5f, "timbales", makeHandTile}, {"darbuka", 2, 0.9f, "", makeHandTile},
    {"surdo", 2, 1.0f, "", makeHandTile},          {"cuica", 2, 0.9f, "cu\xc3\xad" "ca", makeHandTile},
    {"tam-tam", 2, 1.0f, "tam-tam", makeHandTile}, {"suspended-cymbal", 2, 1.1f, "suspended cymbal", makeHandTile},
    {"concert-bass-drum", 2, 1.2f, "bass drum", makeHandTile}, {"concert-snare", 2, 0.9f, "snare drum", makeHandTile},
    {"taiko", 2, 0.8f, "", makeHandTile},          {"wood-blocks", 2, 1.5f, "woodblocks", makeHandTile},
    {"woodblock", 2, 1.6f, "woodblocks", makeHandTile}, {"vibraslap", 2, 1.3f, "", makeHandTile},
    {"bell-tree", 2, 0.7f, "bell tree", makeHandTile}, {"finger-snap", 2, 0.9f, "finger snap", makeHandTile},
    {"pea-whistle", 2, 1.3f, "whistle", makeHandTile}, {"charrasca", 2, 1.3f, "", makeHandTile},
    {"music-box", 2, 1.3f, "music box", makeHandTile},
    {"bagpipe", 0, 0.95f, "", makeBlownTile},      {"panflute", 0, 1.3f, "pan flute", makeBlownTile},
    {"ocarina", 0, 1.3f, "", makeBlownTile},       {"soprano-ocarina", 0, 1.3f, "ocarina", makeBlownTile},
    {"bass-ocarina", 0, 1.3f, "bass ocarina", makeBlownTile}, {"bottle", 0, 1.6f, "bottles", makeBlownTile},
    {"soloist", 5, 0.58f, "", makeSoloTile},
    {"seashore", 6, 1.5f, "", makeSceneTile},      {"fx-rain", 6, 1.5f, "rain", makeSceneTile},
    {"helicopter", 6, 1.5f, "", makeSceneTile},    {"bird-tweet", 6, 1.2f, "bird", makeSceneTile},
    {"telephone", 6, 1.2f, "", makeSceneTile},     {"applause", 6, 1.5f, "", makeSceneTile},
    {"gunshot", 6, 1.4f, "", makeSceneTile},       {"organ-pipes", 7, 0.9f, "", makePipesTile},
    {"church-bells", 2, 1.5f, "church bells", makeBellTile}, {"tinkle-bell", 2, 1.4f, "handbells", makeBellTile},
    {"steel-drums", 2, 1.2f, "steel pan", makeBellTile},
    {"accordion", 0, 1.35f, "", makeBellowsTile},  {"bandoneon", 0, 1.6f, "bandone\xc3\xb3n", makeBellowsTile},
    {"harmonica", 0, 1.6f, "", makeBellowsTile},   {"blues-harmonica", 0, 1.6f, "harmonica", makeBellowsTile},
    {"koto", 3, 2.6f, "", makeZitherTile},         {"dulcimer", 3, 1.7f, "hammered dulcimer", makeZitherTile},
    {"kalimba", 3, 0.9f, "", makeZitherTile},      {"mbira", 3, 0.9f, "", makeZitherTile},
    {"drawbar-organ", 7, 0.8f, "tonewheel organ", makeLeslieTile}, {"percussive-organ", 7, 0.8f, "tonewheel organ", makeLeslieTile},
    {"rock-organ", 7, 0.8f, "tonewheel organ", makeLeslieTile},
    {"choir", 5, 2.0f, "", makeChoirTile},         {"voice-oohs", 5, 2.0f, "choir", makeChoirTile},
};

const Kind* kindOf(const std::string& n) {
  for (const Kind& k : kKinds)
    if (n == k.name) return &k;
  return nullptr;
}

}  // namespace

bool heldTileFits(const std::string& n) { return kindOf(n) != nullptr; }
float heldTileAspect(const HeldPart& p) { return kindOf(p.name)->aspect; }
int heldTileFamily(const std::string& n) { return kindOf(n)->family; }
std::string heldTileLabel(const HeldPart& p) { const Kind* k = kindOf(p.name); return !p.label.empty() ? p.label : *k->label ? k->label : k->name; }
std::unique_ptr<HeldTile> makeHeldTile(HeldPart p, float x, float y, float w, float h) { const Kind* k = kindOf(p.name); return k->make(std::move(p), x, y, w, h); }

size_t HeldTile::frameAt(double t) const {
  const auto& F = part_.frames;
  const size_t i = size_t(std::lower_bound(F.begin(), F.end(), t, [](const HeldFrame& f, double v) { return f.t < v; }) - F.begin());
  return std::min(i, F.empty() ? size_t(0) : F.size() - 1);
}

LapPose HeldTile::poseAt(double t) const {
  if (part_.frames.empty()) return {};
  const size_t i = frameAt(t);
  const HeldFrame &b = part_.frames[i], &a = part_.frames[i > 0 ? i - 1 : 0];
  const double u = b.t > a.t ? std::clamp((t - a.t) / (b.t - a.t), 0.0, 1.0) : 1.0;
  auto at = [u](double p, double q) { return p + u * (q - p); };
  return {at(a.pose.side, b.pose.side), at(a.pose.ahead, b.pose.ahead), at(a.pose.lift, b.pose.lift), at(a.pose.turn, b.pose.turn), at(a.pose.bow, b.pose.bow), at(a.pose.neck, b.pose.neck)};
}

float HeldTile::value(double t, size_t k) const {
  if (part_.frames.empty()) return 0;
  const size_t i = frameAt(t);
  const HeldFrame &b = part_.frames[i], &a = part_.frames[i > 0 ? i - 1 : 0];
  if (k >= b.v.size()) return 0;
  if (k >= a.v.size() || b.t <= a.t) return b.v[k];
  return lerp(a.v[k], b.v[k], std::clamp(float((t - a.t) / (b.t - a.t)), 0.0f, 1.0f));
}

HeldTile::Beat HeldTile::beat(double t) const {
  const auto& N = part_.notes;
  const int i = int(std::upper_bound(N.begin(), N.end(), t, [](double v, const HeldNote& n) { return v < n.t; }) - N.begin());
  Beat b{i - 1, 1e6f, 1e6f, 1e6f};
  if (i > 0) b.since = float(t - N[size_t(i - 1)].t);
  if (size_t(i) < N.size()) b.until = float(N[size_t(i)].t - t);
  if (i > 0 && size_t(i) < N.size()) b.gap = b.since + b.until;
  return b;
}

float HeldTile::lifted(const Beat& b, float up) {
  if (b.since > 2.5f && b.until > 0.5f) return 1;
  return std::min(1.0f, b.gap / (1.6f * up)) * std::min(ease(b.since / up), ease(b.until / up));
}

}  // namespace pajupilli
