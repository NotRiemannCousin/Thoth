#pragma once
#include <chrono>
#include <functional>
#include <mutex>
#include <stop_token>
#include <thread>
#include <unordered_map>
#include <vector>

#include <Thoth/Http/Client/Connection/ConnectionKey.hpp>
#include <Thoth/Http/Client/Connection/Session/_base.hpp>
#include <Thoth/Http/Client/Connection/SessionHandle.hpp>

namespace Thoth::Http {

    //! @brief Connection pool used by the client requests. Grouped by @ref ConnectionKey, returns @ref SessionHandle.
    struct ConnectionPool {
        static ConnectionPool& Instance();

        //! @brief Pool entry.
        template<ExecutionModel E>
        struct Connection {
            typename Session<E>::SharedPtr session;
            VersionEnum                    version; //!< Cached version (0 virtual calls).
        };

        template<ExecutionModel E>
        using ConnectionFactory = std::move_only_function<TaskFor<E, typename Session<E>::SharedPtr>()>;

        //! @brief Gets a connection from the pool or create a new one using the factory.
        template<ExecutionModel E>
        TaskFor<E, SessionHandle<E>> GetConnection(ConnectionKey key, VersionEnum requested, VersionPolicyEnum policy,
                                                   ConnectionFactory<E> factory);

        void JanitorLoop(const std::stop_token& stopToken);

        ConnectionPool(ConnectionPool&&)            = delete;
        ConnectionPool& operator=(ConnectionPool&&) = delete;
        ConnectionPool(const ConnectionPool&)            = delete;
        ConnectionPool& operator=(const ConnectionPool&) = delete;

    private:
        ConnectionPool();

        //! @brief Pool for ExecutionModel.
        template<ExecutionModel E>
        auto& PoolFor() noexcept;

        mutable std::mutex m_mutex;

        std::unordered_map<ConnectionKey, std::vector<Connection<ExecutionModel::Async>>> m_asyncPool;
        std::unordered_map<ConnectionKey, std::vector<Connection<ExecutionModel::Sync>>>  m_syncPool;

        std::jthread m_janitorThread; //| NEED TO BE THE LAST MEMBER
    };

    extern template TaskFor<ExecutionModel::Sync, SessionHandle<ExecutionModel::Sync>>
    ConnectionPool::GetConnection<ExecutionModel::Sync>(
        ConnectionKey, VersionEnum, VersionPolicyEnum, ConnectionFactory<ExecutionModel::Sync>);

    extern template TaskFor<ExecutionModel::Async, SessionHandle<ExecutionModel::Async>>
    ConnectionPool::GetConnection<ExecutionModel::Async>(
        ConnectionKey, VersionEnum, VersionPolicyEnum, ConnectionFactory<ExecutionModel::Async>);
}


#include <Thoth/Http/Client/Connection/ConnectionPool.tpp>