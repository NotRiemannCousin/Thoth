#pragma once

namespace Thoth::Utils {

    namespace details_ {
        template<class Sender>
        auto BlockOn(Sender&& sender) {
            auto result{ stdexec::sync_wait(std::forward<Sender>(sender)) };
            if (!result)
                throw std::runtime_error{ "A sender awaited by a SyncTask was stopped" };

            using Values = std::remove_cvref_t<decltype(*result)>;

            if constexpr (std::tuple_size_v<Values> == 0)
                return ReadyAwaiter<void>{};
            else if constexpr (std::tuple_size_v<Values> == 1)
                return ReadyAwaiter<std::tuple_element_t<0, Values>>{ std::get<0>(std::move(*result)) };
            else
                return ReadyAwaiter<Values>{ std::move(*result) };
        }

        template<class Awaited>
        decltype(auto) SyncAwaitTransform::await_transform(Awaited&& awaited) {
            using Plain = std::remove_cvref_t<Awaited>;

            if constexpr (stdexec::sender<Plain> && !StandardAwaitable<Plain>)
                return BlockOn(std::forward<Awaited>(awaited));
            else
                return std::forward<Awaited>(awaited);
        }
    }

    template<class T>
    SyncTask<T> SyncTask<T>::promise_type::get_return_object() noexcept {
        return SyncTask{ std::coroutine_handle<promise_type>::from_promise(*this) };
    }

    template<class T>
    std::suspend_never SyncTask<T>::promise_type::initial_suspend() noexcept {
        return {};
    }

    template<class T>
    std::suspend_always SyncTask<T>::promise_type::final_suspend() noexcept {
        return {};
    }

    template<class T>
    void SyncTask<T>::promise_type::unhandled_exception() noexcept {
        result.template emplace<2>(std::current_exception());
    }

    template<class T>
    void SyncTask<T>::promise_type::return_value(T&& value) noexcept(std::is_nothrow_move_constructible_v<T>) {
        result.template emplace<1>(std::move(value));
    }

    template<class T>
    template<class U>
    void SyncTask<T>::promise_type::return_value(U&& value) noexcept(std::is_nothrow_constructible_v<T, U&&>) {
        result.template emplace<1>(std::forward<U>(value));
    }

    template<class T>
    SyncTask<T>::SyncTask(HandleType h) noexcept : m_coro{ h } {}

    template<class T>
    SyncTask<T>::SyncTask(SyncTask&& other) noexcept : m_coro{ std::exchange(other.m_coro, nullptr) } {}

    template<class T>
    bool SyncTask<T>::await_ready() const noexcept { return true; }

    template<class T>
    void SyncTask<T>::await_suspend(std::coroutine_handle<>) const noexcept {}

    template<class T>
    T SyncTask<T>::await_resume() { return Get(); }

    template<class T>
    SyncTask<T>::~SyncTask() {
        if (m_coro) m_coro.destroy();
    }

    template<class T>
    T SyncTask<T>::Get() {
        auto& res{ m_coro.promise().result };
        if (res.index() == 2)
            std::rethrow_exception(std::get<2>(res));

        return std::move(std::get<1>(res));
    }

    inline SyncTask<void> SyncTask<void>::promise_type::get_return_object() noexcept {
        return SyncTask<void>{ std::coroutine_handle<promise_type>::from_promise(*this) };
    }

    inline std::suspend_never SyncTask<void>::promise_type::initial_suspend() noexcept {
        return {};
    }

    inline std::suspend_always SyncTask<void>::promise_type::final_suspend() noexcept {
        return {};
    }

    inline void SyncTask<void>::promise_type::unhandled_exception() noexcept {
        exception = std::current_exception();
    }

    inline void SyncTask<void>::promise_type::return_void() noexcept {}

    template<>
    inline void SyncTask<void>::Get() {
        if (m_coro.promise().exception)
            std::rethrow_exception(m_coro.promise().exception);
    }
}