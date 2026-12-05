#include "../src/velline.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace pajupilli;
// args: vel:beat:len ... (len in beats; tpq 480): the reading of each note.
// -judge vel:beat:len:key ...: what the part's velocities carry (judgeVelocities, a 4/4 bar).
int main(int argc, char** argv) {
  const bool judge = argc > 1 && std::strcmp(argv[1], "-judge") == 0;
  std::vector<VelNote> p;
  std::vector<int> keys;
  for (int i = judge ? 2 : 1; i < argc; ++i) {
    double v, b, l;
    int k = 60;
    if (std::sscanf(argv[i], "%lf:%lf:%lf:%d", &v, &b, &l, &k) < 3) return 1;
    p.push_back({long(b * 480), long((b + l) * 480), int(v)});
    keys.push_back(k);
  }
  if (judge) {
    const VelInfo r = judgeVelocities(p, 480, 4 * 480, keys);
    std::printf("%s %.2f %.2f\n", velKindName(r.kind), r.line, r.accent);
    if (std::getenv("VT_LOG")) std::fprintf(stderr, "spread %.2f slow %.2f metric %.2f lag1 %.2f same %.2f pitch %.2f length %.2f ends %.2f\n", r.spreadDb, r.slow, r.metric, r.lag1, r.same, r.pitch, r.length, r.ends);
    return 0;
  }
  for (const VelReading& r : readVelocities(p, 480)) std::printf("%.0f>%.0f%+.0f ", r.line, r.lineEnd, r.accent);
  std::printf("\n");
}
