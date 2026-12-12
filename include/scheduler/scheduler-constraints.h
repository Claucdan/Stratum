#pragma once

#include "include/scheduler/scheduler-config.h"
#include "include/scheduler/scheduler-task.h"

#include <concepts>

namespace stratum::scheduler {

template<typename T>
concept scheduler_c = requires(T scheduler, scheduler_config_t config, scheduler_task_t task) {
  { scheduler.configure(config) } -> std::same_as<void>;
  { scheduler.add_task(task) } -> std::same_as<void>;
  { scheduler.schedule() } -> std::same_as<void>;
};

} // namespace stratum::scheduler
