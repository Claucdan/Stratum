#pragma once

#include "include/common/log.h"
#include "include/common/containers/unbounded-queue.h"
#include "include/scheduler/scheduler-constraints.h"
#include "include/scheduler/scheduler-config.h"
#include "include/scheduler/scheduler-task.h"

#include <atomic>
#include <cassert>
#include <chrono>
#include <exception>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

namespace stratum::scheduler {

class round_robing_scheduler_t {
public:
  round_robing_scheduler_t() = default;
  round_robing_scheduler_t(const round_robing_scheduler_t&) = delete;
  round_robing_scheduler_t(round_robing_scheduler_t&&) = delete;

  round_robing_scheduler_t& operator=(const round_robing_scheduler_t&) = delete;
  round_robing_scheduler_t& operator=(round_robing_scheduler_t&&) = delete;

  ~round_robing_scheduler_t() {
    stop();
    for (auto& worker : workers_) {
      worker.join();
    }
  }

  void configure(scheduler_config_t config) noexcept {
    assert(config_.pin_workers == false);
    config_ = std::move(config);
  }

  void add_task(scheduler_task_t task) {
    queue_.push(task);
  }

  void add_io_task(scheduler_task_t task) {
    io_queue_.push(task);
  }

  void schedule() {
    const auto workers_count = config_.workers_count;
    const auto io_workers_count = config_.io_workers_count;
    const auto based_workers_count = workers_count - 1;
    if (workers_count == 0) {
      throw std::runtime_error("invalid threads count");
    }

    workers_.reserve(based_workers_count);
    work_.store(true, std::memory_order_relaxed);
    for (size_t i = 0; i < based_workers_count; ++i) {
      workers_.emplace_back([this] { worker_loop([this] { return queue_.pop(); }); });
    }

    io_workers_.reserve(io_workers_count);
    for (size_t i = 0; i < io_workers_count; ++i) {
      workers_.emplace_back([this] { worker_loop([this] { return io_queue_.pop(); }); });
    }

    worker_loop([this] { return queue_.pop(); });
  }

  void stop() {
    work_.store(false, std::memory_order_relaxed);
  }

private:
  static constexpr auto DEFAULT_THROTLE_TIME = std::chrono::nanoseconds(100);

  template<typename F>
  void worker_loop(F&& get_task) {
    while (work_.load(std::memory_order_relaxed)) {
      auto task = std::forward<F>(get_task)();
      if (!task) {
        std::this_thread::sleep_for(DEFAULT_THROTLE_TIME);
        continue;
      }
      try {
        task->execute();
      } catch (const std::exception& ex) {
        slog_error("[SCHEDULER] some worker throw exception this msg: [{}]", ex.what());
      }
    }
  }

  scheduler_config_t config_;
  std::atomic_bool work_;

  std::vector<std::thread> workers_;
  common::unbounded_queue_t<scheduler_task_t> queue_;

  std::vector<std::thread> io_workers_;
  common::unbounded_queue_t<scheduler_task_t> io_queue_;
};

static_assert(scheduler_c<round_robing_scheduler_t>);

} // namespace stratum::scheduler
