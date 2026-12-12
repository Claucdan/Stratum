#pragma once

#include <cstddef>
#include <vector>

namespace stratum::scheduler {

inline constexpr size_t DEFAULT_WORKERS_COUNT = 1ULL;
inline constexpr size_t DEFAULT_IO_WORKERS_COUNT = 1ULL;

struct scheduler_config_t {
  size_t workers_count = DEFAULT_WORKERS_COUNT;
  size_t io_workers_count = DEFAULT_IO_WORKERS_COUNT;

  bool pin_workers = false;
  std::vector<size_t> worker_cpu_ids = {};
};

} // namespace stratum::scheduler
