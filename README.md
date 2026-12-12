# Stratum

A small experimental C++20 coroutine framework for Linux, focused on explicit coroutine ownership and lightweight scheduling. Stratum is header-only and is not intended to become a full asynchronous runtime.

## What is available

Task types in `stratum::fibers`:

- `task_t<T>` — a coroutine that returns a value of type `T` or no value (`void`). Supports `co_await` and propagates exceptions to the awaiting coroutine.
- `noexcept_task_t<T>` — a task variant that calls `std::terminate()` on an unhandled exception.

Tasks own their coroutine frames, support move semantics, and release their frames on destruction. Execution starts when a task is awaited.

```cpp
#include "include/fibers/task.h"

stratum::fibers::task_t<int> answer() {
    co_return 42;
}

stratum::fibers::task_t<void> work() {
    const int value = co_await answer();
    // Use value here.
    co_return;
}
```

This defines lazy tasks; calling `work()` alone does not execute its body. There is currently no public `sync_wait()` or scheduler `spawn()` helper. The owning task must remain alive while its coroutine is suspended or referenced elsewhere. Awaiting a task does not transfer ownership of its frame.

Internal promise types in `stratum::fibers::details` handle result storage, exceptions, and symmetric transfer back to the awaiting coroutine at final suspension.

## Current scheduler prototype

[`round_robing_scheduler_t`](include/scheduler/fifo/fifo-scheduler.h) in `stratum::scheduler` uses one mutex-protected FIFO queue and can run worker threads. The type name above matches the current API.

- `add_task(scheduler_task_t)` queues a unit of work.
- `schedule(threads_count, reuse_thread = true)` starts processing. The count must be positive. By default, the calling thread runs a worker loop and the call blocks; with `reuse_thread = false`, all workers run on separate threads.
- `stop()` requests that worker loops stop. The destructor calls `stop()` and joins the worker threads.

An empty queue does not stop the scheduler: workers poll until stopped. Each queued item is executed once; suspended coroutines are not automatically requeued. Stopping does not guarantee that queued work is drained.

`scheduler_task_t` stores a non-owning reference to an lvalue callable or a coroutine handle. Callers must keep the callable or coroutine frame alive until execution finishes. When submitting a coroutine handle, callers must also ensure it is valid to resume and has any required continuation set up. The scheduler does not destroy coroutine frames or retrieve task results.

Exceptions derived from `std::exception` thrown by callables are logged by the worker, which then requests a stop. Coroutine task exceptions follow the promise behavior described above.

## Planned scheduler

A single-threaded cooperative scheduler inspired by Linux O(1) is planned. It will use multiple levels, each with its own queue of runnable tasks:

```text
scheduler
├── level 0: task → task → ...
├── level 1: task → task → ...
└── level N: task → task → ...
```

The scheduler will select a runnable task and resume its coroutine. Suspension points, such as a future `yield()`, will return control to the scheduler.

The goals are cheap task selection, minimal allocations in queue operations, and explicit coroutine lifetime management. Level queues will be maintained directly, without an `active` / `expired` pair or array swaps.

The current FIFO prototype does not implement this multi-level design. Level-selection and task-migration policies remain undefined, and `yield()` is not available yet.

## Building

With Nix and flakes enabled, run `nix develop` from the repository root.
The development shell pins Nixpkgs in `flake.lock` and provides Clang, CMake,
Ninja, ccache, clangd, clang-format, and clang-tidy on x86-64 and AArch64 Linux.

The shell exports variables from an optional `.env` in the repository root. Use
dotenv assignments such as `CMAKE_CXX_COMPILER_LAUNCHER=ccache`. Git ignores this
file.

For automatic activation with direnv, put these lines in your local `.envrc`
and run `direnv allow`. Direnv reloads the environment when `.env` changes.

```bash
watch_file .env
use flake
```

The shell defaults to Ninja and ccache unless you set different values. Use a
fresh build directory when switching toolchains because CMake caches the compiler
and generator on the first configuration.

Requirements: Linux, a C++20 compiler (Clang or GCC), and CMake 3.20 or newer.

The standalone build enables the GoogleTest mutex suite by default. It builds GoogleTest from the existing local checkout at `third_party/googletest` and requires no network access. Configure with `-DBUILD_TESTING=OFF` for a library-only build.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Run `./build/tests/stratum_smoke` to check coroutine results, mutex locking,
scheduler dispatch, and optional logging from a single executable.

To use the Stratum `INTERFACE` target from another CMake project, add:

```cmake
add_subdirectory(path/to/Stratum)
target_link_libraries(your_target PRIVATE stratum::stratum)
```

The target supplies the repository root as an include directory and requires C++20. Applications using the threaded scheduler should also link CMake's `Threads::Threads` target after `find_package(Threads REQUIRED)`.

spdlog support is off by default. To enable it, initialize the bundled submodule
and configure with the CMake flag.

```sh
git submodule update --init third_party/spdlog
cmake -S . -B build -DSTRATUM_ENABLE_SPDLOG=ON
```

You can also set `STRATUM_ENABLE_SPDLOG=ON` in the environment when configuring a
fresh build directory. Use `-DSTRATUM_ENABLE_SPDLOG=OFF` to disable it in an
existing build. The `stratum::stratum` target links spdlog when enabled and
provides a `STRATUM_ENABLE_SPDLOG` compile definition (1 or 0).

With logging enabled, the minimum compiled-in level is `TRACE` for `Debug`,
`INFO` for `Release`, `DEBUG` for `RelWithDebInfo`, and `WARN` for
`MinSizeRel`. The spdlog runtime level still controls which messages are emitted.

Use `slog` with an spdlog severity such as `INFO`, `WARN`, or `ERROR`.
When spdlog support is disabled, the macro expands to a no-op and skips
evaluation of its arguments.

```cpp
#include "include/common/log.h"

int main() {
  slog(INFO, "Scheduler started");
}
```

## Inspiration

Stratum draws inspiration from [cppcoro](https://github.com/lewissbaker/cppcoro), [libcoro](https://github.com/jbaldwin/libcoro), and [libunifex](https://github.com/facebookexperimental/libunifex).
