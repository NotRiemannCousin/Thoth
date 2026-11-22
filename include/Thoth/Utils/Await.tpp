#pragma once

#include <utility>

namespace Thoth::Utils {
    template<class T>
    auto Await(T&& value) {
        if constexpr (Awaitable<T>) return std::forward<T>(value);
        else if constexpr (requires { value.value(); value.error(); }) {
            if (!value) throw std::forward<T>(value).error();
            if constexpr (std::is_void_v<decltype(value.value())>)
                return ReadyAwaiter<void>{};
            else return ReadyAwaiter<std::remove_cvref_t<decltype(value.value())>>{ std::forward<T>(value).value() };
        } else return ReadyAwaiter<std::remove_cvref_t<T>>{ std::forward<T>(value) };
    }
}
