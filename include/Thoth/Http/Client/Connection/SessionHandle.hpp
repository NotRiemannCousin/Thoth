#pragma once

#include <Thoth/Http/Client/Connection/Session/_base.hpp>

namespace Thoth::Http {

    struct ConnectionPool;

    //! @brief Class that offers RAII management for @ref Session "client sessions" returned by
    //! @ref ConnectionPool::GetConnection.
    //! @details Sets the session to busy while it lives. You can call @ref Exchange just 1x before the session token
    //! returns back to the pool.
    template<ExecutionModel E>
    class SessionHandle {
    public:
        SessionHandle(const SessionHandle&)            = delete;
        SessionHandle& operator=(const SessionHandle&) = delete;

        SessionHandle(SessionHandle&& other) noexcept;
        SessionHandle& operator=(SessionHandle&& other) noexcept;

        ~SessionHandle();

        [[nodiscard]] VersionEnum Version() const noexcept;

        auto Exchange(RequestPair& entry, AnyBodyOut body, ResponseBodyFactory bodyFactory,
                    ExchangeOptions options) -> TaskFor<E, ResponseHead>;

    private:
        friend struct ConnectionPool;

        explicit SessionHandle(typename Session<E>::SharedPtr session) noexcept;

        void Reset() noexcept;

        typename Session<E>::SharedPtr m_session;
        bool                           m_spent{};
    };
}

#include <Thoth/Http/Client/Connection/SessionHandle.tpp>