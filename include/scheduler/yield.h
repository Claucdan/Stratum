#pragma once

#include "include/scheduler/scheduler.h"

namespace stratum::scheduler {

struct yield_awaitable_t {
  [[nodiscard]] bool await_ready() const noexcept {
    return false;
  }

  void await_suspend(std::coroutine_handle<> handle) const {
    scheduler::g_scheduler.add_task(handle);
  }

  void await_resume() const noexcept {}
};

inline yield_awaitable_t yield() noexcept {
  return {};
}

} // namespace stratum::scheduler
