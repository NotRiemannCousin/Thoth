#pragma once

namespace Thoth::Http {
    template<ExecutionModel E>
    auto& ConnectionPool::PoolFor() noexcept {
        if constexpr (E == ExecutionModel::Sync) return m_syncPool;
        else                                     return m_asyncPool;
    }
}