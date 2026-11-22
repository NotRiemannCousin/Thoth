#pragma once

namespace Thoth::Http {
    template<ExecutionModel E>
    bool Session<E>::TryReserve() noexcept {
        return !m_busy.exchange(true, std::memory_order_acq_rel);
    }

    template<ExecutionModel E>
    void Session<E>::Release() noexcept {
        m_lastUsed.store(std::chrono::steady_clock::now().time_since_epoch().count(), std::memory_order_relaxed);
        m_busy.store(false, std::memory_order_release);
    }

    template<ExecutionModel E>
    bool Session<E>::IsBusy() const noexcept { return m_busy.load(std::memory_order_acquire); }

    template<ExecutionModel E>
    bool Session<E>::IsValid() const noexcept { return m_valid.load(std::memory_order_acquire); }

    template<ExecutionModel E>
    std::chrono::steady_clock::time_point Session<E>::LastUsed() const noexcept {
        return std::chrono::steady_clock::time_point{
            std::chrono::steady_clock::duration{ m_lastUsed.load(std::memory_order_relaxed) } };
    }

    template<ExecutionModel E>
    void Session<E>::SetValid(const bool valid) noexcept { m_valid.store(valid, std::memory_order_release); }
}