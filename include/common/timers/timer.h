#pragma once

#include "include/common/timers/impl/min-heap-timer.h"
#include <bits/types/timer_t.h>

namespace stratum::timers {

using timer_t = min_heap_timer_t;

extern timer_t g_timer;

} // namespace stratum::timers
