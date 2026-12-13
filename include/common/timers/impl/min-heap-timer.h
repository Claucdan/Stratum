#pragma once

#include "include/common/timers/timer-entry.h"
#include "include/scheduler/scheduler.h"

#include <functional>
#include <mutex>
#include <queue>
#include <vector>

namespace stratum::timers {

class min_heap_timer_t {
public:
  min_heap_timer_t() = default;

  void push_entry(timer_entry_t timer_entry) {
    std::lock_guard lock(mutex_);
    if (!tick_scheduled_) {
      scheduler::g_scheduler.add_io_task(*this);
      tick_scheduled_ = true;
    }
    queue_.push(timer_entry);
  }

  void operator()() {
    timer_tick();
  }

  void timer_tick() {
    std::lock_guard lock(mutex_);
    tick_scheduled_ = false;
    while (!queue_.empty() && queue_.top().deadline <= clock_t::now()) {
      scheduler::g_scheduler.add_task(queue_.top().task);
      queue_.pop();
    }

    if (!queue_.empty()) {
      scheduler::g_scheduler.add_io_task(*this);
      tick_scheduled_ = true;
    }
  }

private:
  std::mutex mutex_;
  bool tick_scheduled_ = false;
  std::priority_queue<timer_entry_t, std::vector<timer_entry_t>, std::greater<>> queue_;
};

} // namespace stratum::timers
