#pragma once

#include "include/scheduler/scheduler-task.h"

#include <chrono>

namespace stratum::timers {

using clock_t = std::chrono::steady_clock;

struct timer_entry_t {
  clock_t::time_point deadline;
  scheduler::scheduler_task_t task;

  bool operator==(const timer_entry_t& other) const noexcept {
    return deadline == other.deadline;
  }

  bool operator>(const timer_entry_t& other) const noexcept {
    return deadline > other.deadline;
  }

  bool operator<(const timer_entry_t& other) const noexcept {
    return deadline < other.deadline;
  }
};

} // namespace stratum::timers
