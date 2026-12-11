#pragma once

#include "include/scheduler/fifo/fifo-scheduler.h"

namespace stratum::scheduler {

using scheduler_t = round_robing_scheduler_t;

extern scheduler_t g_scheduler;

} // namespace stratum::scheduler
