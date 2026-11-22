#pragma once
#include <coroutine>
#include <exception>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>

#include <stdexec/execution.hpp>

#include <Thoth/Utils/Await.hpp>

namespace Thoth::Utils {

    namespace details_ {
        //! @brief Blocks the calling thread until @p sender completes and hands the result back as a ready awaiter.
        template<class Sender>
        auto BlockOn(Sender&& sender);

        //! @brief Base of every SyncTask promise. A SyncTask never suspends, so a foreign sender awaited inside it (an
        //! `stdexec::task` coming from a type-erased body, for example) is simply run to completion in place. Everything
        //! else (other SyncTasks, ready awaiters) goes through untouched.
        struct SyncAwaitTransform {
            template<class Awaited>
            decltype(auto) await_transform(Awaited&& awaited);
        };
    }

    //! @brief A wrapper to sync code in the C++ coroutines pipeline.
    template<class T = void>
    struct SyncTask {
        struct promise_type : details_::SyncAwaitTransform {
            std::variant<std::monostate, T, std::exception_ptr> result;

            SyncTask get_return_object() noexcept;

            static std::suspend_never initial_suspend() noexcept;
            static std::suspend_always final_suspend() noexcept;

            void unhandled_exception() noexcept;

            //! @note Needed by `co_return { a, b };` (a braced list can't deduce the template overload).
            void return_value(T&& value) noexcept(std::is_nothrow_move_constructible_v<T>);

            template<class U>
            void return_value(U&& value) noexcept(std::is_nothrow_constructible_v<T, U&&>);
        };

        using HandleType = std::coroutine_handle<promise_type>;

        explicit SyncTask(HandleType h) noexcept;
        SyncTask(SyncTask&& other) noexcept;
        SyncTask(const SyncTask&) = delete;
        SyncTask& operator=(const SyncTask&) = delete;


        bool await_ready() const noexcept;
        void await_suspend(std::coroutine_handle<>) const noexcept;
        T await_resume();

        ~SyncTask();

        T Get();

    private:
        HandleType m_coro;
    };

    template<>
    struct SyncTask<void>::promise_type : details_::SyncAwaitTransform {
        std::exception_ptr exception{ nullptr };

        SyncTask<void> get_return_object() noexcept;

        static std::suspend_never initial_suspend() noexcept;
        static std::suspend_always final_suspend() noexcept;

        void unhandled_exception() noexcept;
        void return_void() noexcept;
    };

    template<>
    void SyncTask<void>::Get();
}

#include <Thoth/Utils/SyncTask.tpp>