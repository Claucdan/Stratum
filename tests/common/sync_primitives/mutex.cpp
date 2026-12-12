#include "include/common/sync_primitives/mutex.h"
#include "include/fibers/task.h"
#include "include/scheduler/scheduler.h"

#include <array>
#include <atomic>
#include <barrier>
#include <coroutine>
#include <cstdint>
#include <thread>
#include <vector>

#include <gtest/gtest.h>

namespace stratum::fibers {

using stratum::scheduler::g_scheduler;

namespace {

void start(task_t<void>& task) {
  task.operator co_await().await_suspend(std::noop_coroutine()).resume();
}

void run_ready_tasks() {
  auto stop = [] { g_scheduler.stop(); };
  g_scheduler.add_task(stop);
  g_scheduler.schedule(1);
}

task_t<void> lock_and_release(mutex_t& mutex, uint32_t& acquisitions) {
  co_await mutex.lock();
  ++acquisitions;
  mutex.unlock();
}

task_t<void> lock_and_count_down(mutex_t& mutex, uint32_t& remaining) {
  co_await mutex.lock();
  const bool last = --remaining == 0;
  mutex.unlock();
  if (last) {
    g_scheduler.stop();
  }
}

} // namespace

TEST(mutex, try_lock_rejects_an_existing_owner_and_succeeds_after_unlock) {
  mutex_t mutex;

  ASSERT_TRUE(mutex.try_lock());
  EXPECT_FALSE(mutex.try_lock());
  mutex.unlock();

  ASSERT_TRUE(mutex.try_lock());
  mutex.unlock();
}

TEST(mutex, uncontended_coroutine_lock_completes_immediately) {
  mutex_t mutex;
  uint32_t acquisitions = 0;
  auto task = lock_and_release(mutex, acquisitions);

  start(task);

  EXPECT_TRUE(task.is_ready());
  EXPECT_EQ(acquisitions, 1);
  ASSERT_TRUE(mutex.try_lock());
  mutex.unlock();
}

TEST(mutex, unlock_reserves_the_mutex_for_the_scheduled_waiter) {
  mutex_t mutex;
  uint32_t acquisitions = 0;
  auto waiter = lock_and_release(mutex, acquisitions);

  ASSERT_TRUE(mutex.try_lock());
  start(waiter);
  EXPECT_FALSE(waiter.is_ready());
  EXPECT_EQ(acquisitions, 0);

  mutex.unlock();
  EXPECT_FALSE(waiter.is_ready());
  EXPECT_FALSE(mutex.try_lock());

  run_ready_tasks();
  EXPECT_TRUE(waiter.is_ready());
  EXPECT_EQ(acquisitions, 1);
  ASSERT_TRUE(mutex.try_lock());
  mutex.unlock();
}

TEST(mutex, multiple_waiters_acquire_across_successive_handoffs) {
  mutex_t mutex;
  uint32_t acquisitions = 0;
  auto first = lock_and_release(mutex, acquisitions);
  auto second = lock_and_release(mutex, acquisitions);

  ASSERT_TRUE(mutex.try_lock());
  start(first);
  start(second);
  EXPECT_EQ(acquisitions, 0);
  mutex.unlock();

  run_ready_tasks();
  EXPECT_EQ(acquisitions, 1);
  EXPECT_NE(first.is_ready(), second.is_ready());

  run_ready_tasks();
  EXPECT_EQ(acquisitions, 2);
  EXPECT_TRUE(first.is_ready());
  EXPECT_TRUE(second.is_ready());
  ASSERT_TRUE(mutex.try_lock());
  mutex.unlock();
}

TEST(mutex, try_lock_serializes_concurrent_threads) {
  constexpr auto THREAD_COUNT = 4;
  constexpr auto INCREMENTS_PER_THREAD = 1000;
  mutex_t mutex;
  int counter = 0;
  std::barrier start_line{THREAD_COUNT};
  std::array<std::jthread, THREAD_COUNT> workers;

  for (auto& worker : workers) {
    worker = std::jthread{[&] {
      start_line.arrive_and_wait();
      for (int i = 0; i < INCREMENTS_PER_THREAD; ++i) {
        while (!mutex.try_lock()) {
          std::this_thread::yield();
        }
        ++counter;
        mutex.unlock();
      }
    }};
  }
  for (auto& worker : workers) {
    worker.join();
  }

  EXPECT_EQ(counter, THREAD_COUNT * INCREMENTS_PER_THREAD);
}

TEST(mutex, concurrent_coroutine_waiters_resume_on_the_scheduler_thread) {
  constexpr uint32_t WAITER_COUNT = 4;
  mutex_t mutex;
  uint32_t remaining = WAITER_COUNT;
  std::vector<task_t<void>> waiters;
  waiters.reserve(WAITER_COUNT);
  for (uint32_t i = 0; i < WAITER_COUNT; ++i) {
    waiters.push_back(lock_and_count_down(mutex, remaining));
  }

  ASSERT_TRUE(mutex.try_lock());
  std::barrier start_line{WAITER_COUNT};
  std::atomic<uint32_t> started{0};
  std::array<std::jthread, WAITER_COUNT> producers;
  for (uint32_t i = 0; i < WAITER_COUNT; ++i) {
    producers[i] = std::jthread{[&, i] {
      start_line.arrive_and_wait();
      start(waiters[i]);
      started.fetch_add(1, std::memory_order_relaxed);
    }};
  }

  while (started.load(std::memory_order_relaxed) != WAITER_COUNT) {
    std::this_thread::yield();
  }
  mutex.unlock();

  std::jthread scheduler_worker{[] { g_scheduler.schedule(1); }};
  scheduler_worker.join();
  for (auto& producer : producers) {
    producer.join();
  }

  EXPECT_EQ(remaining, 0);
  for (const auto& waiter : waiters) {
    EXPECT_TRUE(waiter.is_ready());
  }
  ASSERT_TRUE(mutex.try_lock());
  mutex.unlock();
}

} // namespace stratum::fibers
