#pragma once

#include <concepts>
#include <coroutine>
#include <type_traits>
#include <utility>

namespace stratum::fibers {

namespace details {

template<typename T>
inline constexpr bool IS_COROUTINE_HANDLE_V = false;

template<typename Promise>
inline constexpr bool IS_COROUTINE_HANDLE_V<std::coroutine_handle<Promise>> = true;

template<typename T>
concept await_suspend_result_c =
        std::same_as<T, void> || std::same_as<T, bool> || IS_COROUTINE_HANDLE_V<std::remove_cv_t<T>>;

template<typename T>
concept has_member_co_await_c = requires { std::declval<T>().operator co_await(); };

template<typename T>
concept has_adl_co_await_c = requires { operator co_await(std::declval<T>()); };

} // namespace details

template<typename T, typename Promise = void>
concept awaiter_c = requires(T& awaiter) {
  awaiter.await_ready() ? true : false;
  { awaiter.await_suspend(std::coroutine_handle<Promise>{}) } -> details::await_suspend_result_c;
  awaiter.await_resume();
};

template<typename T, typename Promise = void>
concept awaitable_c =
        (!details::has_adl_co_await_c<T> && requires {
          { std::declval<T>().operator co_await() } -> awaiter_c<Promise>;
        }) || (!details::has_member_co_await_c<T> && requires {
          { operator co_await(std::declval<T>()) } -> awaiter_c<Promise>;
        }) || (!details::has_member_co_await_c<T> && !details::has_adl_co_await_c<T> && awaiter_c<T, Promise>);

} // namespace stratum::fibers
