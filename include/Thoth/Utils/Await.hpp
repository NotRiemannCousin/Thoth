#pragma once
#include <coroutine>
#include <concepts>
#include <type_traits>
#include <utility>
#include <stdexec/execution.hpp>

namespace Thoth::Utils {

    //! @brief Concept that defines a valid C++20 awaiter object (using member functions).
    template <class T>
    concept StandardAwaitable = requires(T awaiter, std::coroutine_handle<> handle) {
        { awaiter.await_ready() } -> std::convertible_to<bool>;
        awaiter.await_suspend(handle);
        awaiter.await_resume();
    };

    //! @brief Concept that defines a valid C++20 awaiter object (not all awaitable types).
    //! @note It's impossible to know if a value is awaitable without the promisse of the caller so it will not work
    //! for every type, but this definition is enough to this lib.
    template <class T>
    concept Awaitable = StandardAwaitable<T> || stdexec::sender<T>
        || requires(T awaiter) { { operator co_await(awaiter)  } -> StandardAwaitable; }
        || requires(T awaiter) { { awaiter.operator co_await() } -> StandardAwaitable; };


    //! @brief An awaiter that is always ready (nothing to suspend on).
    template<class T>
    struct ReadyAwaiter {
        T value;

        [[nodiscard]] constexpr bool await_ready() const noexcept { return true; }
        constexpr void await_suspend(std::coroutine_handle<>) const noexcept {}
        constexpr T await_resume() noexcept(std::is_nothrow_move_constructible_v<T>) { return std::move(value); }
    };

    template<>
    struct ReadyAwaiter<void> {
        [[nodiscard]] constexpr bool await_ready() const noexcept { return true; }
        constexpr void await_suspend(std::coroutine_handle<>) const noexcept {}
        constexpr void await_resume() const noexcept {}
    };

    //! @brief Normalizes "value or awaitable" into something a coroutine can co_await (converges sync and async).
    //! Used at the co_await site like `co_await Await(expr)`.
    template<class T>
    auto Await(T&& value);
}

#include <Thoth/Utils/Await.tpp>
