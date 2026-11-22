#pragma once
#include <Thoth/ThothError.hpp>

namespace Thoth::Http {
    template<ExecutionModel E>
    SessionHandle<E>::SessionHandle(SessionHandle&& other) noexcept
            : m_session{ std::move(other.m_session) }, m_spent{ other.m_spent } {}

    template<ExecutionModel E>
    SessionHandle<E>& SessionHandle<E>::operator=(SessionHandle&& other) noexcept {
        if (this != &other) {
            Reset();
            m_session = std::move(other.m_session);
            m_spent   = other.m_spent;
        }
        return *this;
    }

    template<ExecutionModel E>
    SessionHandle<E>::~SessionHandle() { Reset(); }

    template<ExecutionModel E>
    VersionEnum SessionHandle<E>::Version() const noexcept { return m_session->Version(); }

    template<ExecutionModel E>
    auto SessionHandle<E>::Exchange(RequestPair& entry, AnyBodyOut body, ResponseBodyFactory bodyFactory,
        ExchangeOptions options) -> TaskFor<E, ResponseHead> {
        if (std::exchange(m_spent, true))
            throw ThothError{ GenericError{ "Session handle already used" } };

        co_return co_await m_session->Exchange(entry, std::move(body), std::move(bodyFactory), options);

    }

    template<ExecutionModel E>
    SessionHandle<E>::SessionHandle(typename Session<E>::SharedPtr session) noexcept : m_session{ std::move(session) } {}

    template<ExecutionModel E>
    void SessionHandle<E>::Reset() noexcept {
        if (m_session)
            m_session->Release();
        m_session.reset();
    }
}