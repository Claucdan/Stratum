#pragma once

#include <concepts>
#include <coroutine>
#include <functional>
#include <memory>
#include <type_traits>

namespace stratum::scheduler {

namespace details {

inline void coroutine_resume_task(void* object) noexcept {
  std::coroutine_handle<>::from_address(object).resume();
}

template<typename F>
inline void invoke_resume_task(void* object) {
  std::invoke(*static_cast<F*>(object));
}

} // namespace details

class scheduler_task_t {
public:
  scheduler_task_t(std::coroutine_handle<> handle)
      : object_(handle.address()), func(details::coroutine_resume_task) {}

  template<typename PROMISE>
  scheduler_task_t(std::coroutine_handle<PROMISE> handle)
      : scheduler_task_t(std::coroutine_handle<>{handle}) {}

  template<typename F>
    requires(!std::same_as<std::remove_cvref_t<F>, scheduler_task_t> && std::invocable<F&>)
  scheduler_task_t(F& callable)
      : object_(std::addressof(callable)), func(details::invoke_resume_task<F>) {}

  void execute() {
    func(object_);
  }

private:
  void* object_;
  void (*func)(void*);
};

} // namespace stratum::scheduler
