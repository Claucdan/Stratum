#pragma once

#if defined(STRATUM_ENABLE_SPDLOG) && STRATUM_ENABLE_SPDLOG

#include <spdlog/spdlog.h>

[[gnu::constructor]] inline void initalize_logging() noexcept {
  spdlog::set_pattern("[%Y-%m-%dT%H:%M:%S.%eZ][%P][%t][%s:%#:%!][%^%l%$] %v", spdlog::pattern_time_type::utc);
}

#define slog(level, ...) SPDLOG_##level(__VA_ARGS__)
#define slog_info(...)   slog(INFO, __VA_ARGS__)
#define slog_debug(...)  slog(DEBUG, __VA_ARGS__)
#define slog_warn(...)   slog(WARN, __VA_ARGS__)
#define slog_error(...)  slog(ERROR, __VA_ARGS__)

#else

#define slog(level, ...) ((void)0)
#define slog_info(...)   ((void)0)
#define slog_debug(...)  ((void)0)
#define slog_warn(...)   ((void)0)
#define slog_error(...)  ((void)0)

#endif
