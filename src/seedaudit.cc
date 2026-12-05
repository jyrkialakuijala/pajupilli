// The seed audit (make seedaudit, PJ_SEED_AUDIT): two random streams alive at once on one seed.
// Each stream is known, from its first draw until it is reseeded or gone, by its seed and the
// line that seeded it (src/rng.h). When a stream starts drawing on a seed another live stream
// holds, the pair of lines is a collision. At exit every collision goes to $PJ_SEED_AUDIT_OUT
// (appended, one line each: "seed<TAB>line<TAB>line<TAB>times"), read by tools/seedaudit.py.
#ifdef PJ_SEED_AUDIT
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <mutex>
#include <string>
#include <tuple>
#include <unordered_map>

#include "rng.h"

namespace pajupilli {
namespace {

struct Live { uint64_t scope, seed; std::string site; };
using Key = std::pair<uint64_t, uint64_t>;  // (scope, seed)
struct KeyHash { size_t operator()(const Key& k) const { return std::hash<uint64_t>()(k.second) ^ std::hash<uint64_t>()(k.first) * 3; } };
std::atomic<uint64_t> scopes{0};
thread_local uint64_t scopeNow = 0;

struct Audit {
  std::mutex mu;
  std::unordered_map<const Rng*, Live> live;
  std::unordered_multimap<Key, const Rng*, KeyHash> bySeed;
  std::map<std::tuple<uint64_t, std::string, std::string>, long> hits;
  void write() {
    const char* out = std::getenv("PJ_SEED_AUDIT_OUT");
    if (!out) return;
    std::lock_guard<std::mutex> g(mu);
    if (FILE* f = std::fopen(out, "a")) {
      for (const auto& [k, n] : hits)
        std::fprintf(f, "%llu\t%s\t%s\t%ld\n", (unsigned long long)std::get<0>(k), std::get<1>(k).c_str(), std::get<2>(k).c_str(), n);
      std::fclose(f);
    }
    hits.clear();
  }
};

Audit& audit() {
  static Audit* a = new Audit;  // (never destroyed: streams may still draw after the exit handler)
  return *a;
}

void writeAtExit() { audit().write(); }
const int registered = (std::atexit(writeAtExit), 0);

void dropLocked(Audit& a, const Rng* r) {
  auto it = a.live.find(r);
  if (it == a.live.end()) return;
  auto range = a.bySeed.equal_range(Key{it->second.scope, it->second.seed});
  for (auto j = range.first; j != range.second; ++j)
    if (j->second == r) { a.bySeed.erase(j); break; }
  a.live.erase(it);
}

}  // namespace

SeedAuditScope::SeedAuditScope() : outer(scopeNow) { scopeNow = ++scopes; }
SeedAuditScope::~SeedAuditScope() { scopeNow = outer; }

void seedAuditDraw(const Rng* r, uint64_t seed, const char* file, int line) {
  Audit& a = audit();
  std::string site = std::string(file) + ":" + std::to_string(line);
  std::lock_guard<std::mutex> g(a.mu);
  dropLocked(a, r);
  auto range = a.bySeed.equal_range(Key{scopeNow, seed});
  for (auto j = range.first; j != range.second; ++j) {
    const std::string& other = a.live[j->second].site;
    ++a.hits[{seed, std::min(site, other), std::max(site, other)}];
  }
  a.live[r] = {scopeNow, seed, site};
  a.bySeed.emplace(Key{scopeNow, seed}, r);
}

// A streamSeed field out of its range (src/rng.h): two instances may then share a seed.
void seedAuditRange(Stream p, uint64_t a, uint64_t b, uint64_t c) {
  Audit& au = audit();
  std::lock_guard<std::mutex> g(au.mu);
  ++au.hits[{0, "range: purpose " + std::to_string(int(p)), std::to_string(a) + " " + std::to_string(b) + " " + std::to_string(c)}];
}

void seedAuditDrop(const Rng* r) {
  Audit& a = audit();
  std::lock_guard<std::mutex> g(a.mu);
  dropLocked(a, r);
}

}  // namespace pajupilli
#endif
