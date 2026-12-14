// A kernel's own time, call by call (PJ_KERNEL_TIME=1; EXP93-1: no isolated measure of the hot kernels). On a
// shared, loaded machine a render's CPU time or cycle count swings by tens of per cent from run to run (other
// processes on the sibling thread, in the caches, the scheduler's slices), far more than most speed changes are
// worth. A single call of a kernel is short against a scheduler slice, so the calls' median is nearly what the
// kernel costs undisturbed: each timed scope keeps the time-stamp counter's ticks of every call and at exit
// prints, to stderr, the calls, their 10th percentile, median and mean, and median x calls (the kernel's whole
// cost, robustly). Ticks are the reference clock's (constant rate), not core cycles. Off: one predicted branch
// a call. Meant for one thread (PJ_THREADS=1 PJ_VOICE_THREADS=1); a scope shared by threads is locked for its log.
//   PJ_KERNEL_TIME=1 PJ_THREADS=1 PJ_VOICE_THREADS=1 ./pajupilli -play FILE.mid -o OUT.wav 2>&1 | grep kernel
#pragma once

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <vector>
#if defined(__x86_64__)
#include <x86intrin.h>
#endif

#include "knob.h"

namespace pajupilli {

struct KernelTimer {
  const char* name;
  std::vector<uint32_t> ticks;
  std::atomic_flag busy = ATOMIC_FLAG_INIT;  // (a model's own threads may share a scope)
  explicit KernelTimer(const char* n) : name(n) {
    if (on()) ticks.reserve(1 << 20);
  }
  static bool on() {
    static const bool k = knob("PJ_KERNEL_TIME", 0) > 0;
    return k;
  }
  static uint64_t now() {
#if defined(__x86_64__)
    return __rdtsc();
#else
    return 0;
#endif
  }
  ~KernelTimer() {
    if (ticks.empty()) return;
    std::sort(ticks.begin(), ticks.end());
    const size_t n = ticks.size();
    double sum = 0;
    for (uint32_t t : ticks) sum += t;
    std::fprintf(stderr, "kernel %-28s calls %9zu  p10 %8u  median %8u  mean %10.1f  median x calls %.4g ticks\n", name, n,
                 ticks[n / 10], ticks[n / 2], sum / double(n), double(ticks[n / 2]) * double(n));
  }
  struct Scope {
    KernelTimer* t;
    uint64_t t0;
    explicit Scope(KernelTimer& k) : t(KernelTimer::on() ? &k : nullptr), t0(t ? now() : 0) {}
    ~Scope() {
      if (!t) return;
      const uint32_t d = uint32_t(std::min<uint64_t>(now() - t0, 0xffffffffu));
      while (t->busy.test_and_set(std::memory_order_acquire)) {}
      t->ticks.push_back(d);
      t->busy.clear(std::memory_order_release);
    }
  };
};

}  // namespace pajupilli

// The rest of the enclosing scope, timed under this name.
#define PJ_KERNEL_TIME(name)                         \
  static ::pajupilli::KernelTimer pjKernelTimer_(name); \
  ::pajupilli::KernelTimer::Scope pjKernelScope_(pjKernelTimer_)
