#pragma once

#include "include/scheduler/scheduler.h"
#include "include/scheduler/scheduler-task.h"

#include <atomic>
#include <cassert>
#include <coroutine>
#include <cstdlib>

namespace stratum::fibers {

class mutex_t {
public:
  struct awaiter_t {
    [[nodiscard]] bool await_ready() const noexcept {
      return false;
    }

    [[nodiscard]] bool await_suspend(std::coroutine_handle<> handle) {
      return !base_->try_lock(handle);
    }

    void await_resume() const noexcept {}

  private:
    awaiter_t(mutex_t& base) noexcept
        : base_(&base) {}

    mutex_t* base_;
    friend mutex_t;
  };

  mutex_t()
      : sentinel_(static_cast<waiter_t*>(malloc(sizeof(uint8_t)))) {}

  mutex_t(const mutex_t&) = delete;
  mutex_t(mutex_t&&) noexcept = delete;
  mutex_t& operator=(const mutex_t&) = delete;
  mutex_t& operator=(mutex_t&&) noexcept = delete;

  ~mutex_t() {
    assert(waited_tasks_.load(std::memory_order_relaxed) == nullptr);
    free(sentinel_);
  }

  awaiter_t lock() noexcept {
    return {*this};
  }

  void unlock() {
    auto* head = waited_tasks_.load(std::memory_order_acquire);
    while (true) {
      assert(head != nullptr);
      if (head == sentinel_) {
        if (waited_tasks_.compare_exchange_weak(head, nullptr, std::memory_order_release, std::memory_order_acquire)) {
          return;
        }
      } else {
        auto* next = head->next;
        if (waited_tasks_.compare_exchange_weak(head, next, std::memory_order_acquire, std::memory_order_acquire)) {
          scheduler::g_scheduler.add_task(head->task);
          delete head;
          return;
        }
      }
    }
  }

  bool try_lock() noexcept {
    auto* head = waited_tasks_.load(std::memory_order_relaxed);
    return head != nullptr ? false
                           : waited_tasks_.compare_exchange_weak(
                                     head, sentinel_, std::memory_order_acquire, std::memory_order_relaxed);
  }

  [[nodiscard]] bool try_lock(scheduler::scheduler_task_t task) {
    auto* head = waited_tasks_.load(std::memory_order_relaxed);
    auto* waiter = new waiter_t{.next = nullptr, .task = task};
    while (true) {
      if (!head) {
        if (waited_tasks_.compare_exchange_weak(
                    head, sentinel_, std::memory_order_acquire, std::memory_order_relaxed)) {
          delete waiter;
          return true;
        }
      } else {
        waiter->next = head;
        if (waited_tasks_.compare_exchange_weak(head, waiter, std::memory_order_release, std::memory_order_relaxed)) {
          return false;
        }
      }
    }
  }

private:
  struct waiter_t {
    waiter_t* next;
    scheduler::scheduler_task_t task;
  };

  waiter_t* sentinel_;
  std::atomic<bool> is_locked{false};
  std::atomic<waiter_t*> waited_tasks_{nullptr};
};

} // namespace stratum::fibers
