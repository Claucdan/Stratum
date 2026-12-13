#pragma once

#include "include/common/timers/timer.h"

#include <chrono>
#include <coroutine>

namespace stratum::timers {

class sleep_awaitable_t {
public:
  explicit sleep_awaitable_t(clock_t::time_point deadline) noexcept
      : deadline_(deadline) {}

  [[nodiscard]] bool await_ready() const noexcept {
    return clock_t::now() >= deadline_;
  }

  void await_suspend(std::coroutine_handle<> handle) {
    g_timer.push_entry(timer_entry_t{.deadline = deadline_, .task = handle});
  }

  void await_resume() const noexcept {}

private:
  clock_t::time_point deadline_;
};

inline sleep_awaitable_t sleep_until(clock_t::time_point deadline) {
  return sleep_awaitable_t{deadline};
}

template<typename Rep, typename Period>
inline sleep_awaitable_t sleep_for(std::chrono::duration<Rep, Period> duration) {
  return sleep_awaitable_t{clock_t::now() + std::chrono::ceil<clock_t::duration>(duration)};
}

} // namespace stratum::timers
