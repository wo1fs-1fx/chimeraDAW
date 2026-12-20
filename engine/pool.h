// Heads render side by side on the performance cores. The audio thread hands out the heads, takes one itself, and waits
// for the last. The helpers join the audio device's workgroup, so macOS schedules them all against the same deadline.
#pragma once
#include <dispatch/dispatch.h>
#include <mach/mach.h>
#include <mach/mach_time.h>
#include <mach/thread_policy.h>
#include <os/workgroup.h>
#include <pthread.h>
#include <atomic>
#include <thread>
#include <vector>

namespace ch {

struct Pool {
  using Fn = void (*)(void *, int);
  std::vector<std::thread> th; dispatch_semaphore_t go = dispatch_semaphore_create(0); std::atomic<bool> quit{false}; std::atomic<int> next{0}, done{0}; int n = 0; Fn fn = nullptr; void *ctx = nullptr; std::atomic<uint32_t> inside{0}; os_workgroup_t wg = nullptr;
  void start(int helpers, double periodSec, os_workgroup_t group = nullptr, bool calm = false) {           // calm: no deadline to meet (a bounce), so they give way to anything that has one
    wg = group;
    for (int i = 0; i < helpers; i++) th.emplace_back([this, periodSec, calm] {
      pthread_setname_np("chimera.head"); if (calm) { pthread_set_qos_class_self_np(QOS_CLASS_USER_INITIATED, 0); __builtin_arm_wsr64("fpcr", __builtin_arm_rsr64("fpcr") | (1ull << 24)); for (;;) { dispatch_semaphore_wait(go, DISPATCH_TIME_FOREVER); if (quit) return; inside.fetch_add(1); work(); inside.fetch_sub(1); } }
      mach_timebase_info_data_t tb; mach_timebase_info(&tb); double tk = 1e9 * tb.denom / tb.numer; thread_time_constraint_policy_data_t p; p.period = (uint32_t)(periodSec * tk); p.computation = (uint32_t)(periodSec * .5 * tk); p.constraint = (uint32_t)(periodSec * .9 * tk); p.preemptible = 1;
      thread_policy_set(mach_thread_self(), THREAD_TIME_CONSTRAINT_POLICY, (thread_policy_t)&p, THREAD_TIME_CONSTRAINT_POLICY_COUNT); __builtin_arm_wsr64("fpcr", __builtin_arm_rsr64("fpcr") | (1ull << 24)); os_workgroup_join_token_s tok; bool joined = wg && os_workgroup_join(wg, &tok) == 0;
      for (;;) { dispatch_semaphore_wait(go, DISPATCH_TIME_FOREVER); if (quit) break; inside.fetch_add(1); work(); inside.fetch_sub(1); }
      if (joined) os_workgroup_leave(wg, &tok);
    });
  }
  void work() { for (;;) { int i = next.fetch_add(1, std::memory_order_acq_rel); if (i >= n) return; fn(ctx, i); done.fetch_add(1, std::memory_order_release); } }
  void run(Fn f, void *c, int count) {
    if (th.empty() || count < 3) { for (int i = 0; i < count; i++) f(c, i); return; }
    while (inside.load(std::memory_order_acquire)) __builtin_arm_yield();    // a helper still on its way out of the last buffer
    fn = f; ctx = c; n = count; done.store(0); next.store(0, std::memory_order_release); int k = std::min((int)th.size(), count - 1); for (int i = 0; i < k; i++) dispatch_semaphore_signal(go);
    work(); while (done.load(std::memory_order_acquire) < count) __builtin_arm_yield();
    next.store(1 << 20);                     // a late waker finds nothing to do
  }
  ~Pool() { quit = true; for (size_t i = 0; i < th.size(); i++) dispatch_semaphore_signal(go); for (auto &t : th) t.join(); }
};

}  // namespace ch
