#include "include/common/timers/sleep.h"
#include "include/fibers/task.h"
#include "include/scheduler/scheduler.h"

#include <chrono>
#include <coroutine>

#include <gtest/gtest.h>

namespace stratum::timers {

namespace {

using namespace std::chrono_literals;
using fibers::task_t;
using scheduler::g_scheduler;

void start(task_t<void>& task) {
  task.operator co_await().await_suspend(std::noop_coroutine()).resume();
}

task_t<void> sleep_once(sleep_awaitable_t sleep) {
  co_await sleep;
}

task_t<void> sleep_twice() {
  const auto deadline = clock_t::now() + 20ms;
  co_await sleep_until(deadline);
  EXPECT_GE(clock_t::now(), deadline);

  const auto start_time = clock_t::now();
  co_await sleep_for(20ms);
  EXPECT_GE(clock_t::now() - start_time, 20ms);

  g_scheduler.stop();
}

} // namespace

TEST(sleep, sleep_until_completes_immediately_for_a_past_deadline) {
  auto task = sleep_once(sleep_until(clock_t::now() - 1s));

  start(task);

  EXPECT_TRUE(task.is_ready());
}

TEST(sleep, sleep_for_completes_immediately_for_zero_duration) {
  auto task = sleep_once(sleep_for(0ms));

  start(task);

  EXPECT_TRUE(task.is_ready());
}

TEST(sleep, sleep_for_completes_immediately_for_a_negative_duration) {
  auto task = sleep_once(sleep_for(-1ms));

  start(task);

  EXPECT_TRUE(task.is_ready());
}

TEST(sleep, successive_sleeps_resume_at_or_after_their_deadlines) {
  g_scheduler.configure({.workers_count = 1, .io_workers_count = 1});
  auto task = sleep_twice();

  start(task);
  ASSERT_FALSE(task.is_ready());
  g_scheduler.schedule();

  EXPECT_TRUE(task.is_ready());
}

} // namespace stratum::timers
