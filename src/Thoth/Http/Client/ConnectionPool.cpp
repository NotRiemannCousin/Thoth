#include <Thoth/Http/Client/Connection/ConnectionPool.hpp>

#include <condition_variable>
#include <mutex>

namespace Thoth::Http {
    namespace {
        constexpr std::chrono::seconds k_maxIdle   { 60 };
        constexpr std::chrono::seconds k_sweepEvery{ 30 };

        template<class Map>
        void SweepMap(Map& map, const std::chrono::steady_clock::time_point limit,
                       std::vector<std::shared_ptr<void>>& deadItems) {
            std::erase_if(map, [&](auto& entry) {
                std::erase_if(entry.second, [&](auto& item) {
                    const auto& session{ *item.session };
                    if (session.IsBusy() || (session.IsValid() && session.LastUsed() >= limit))
                        return false;

                    deadItems.push_back(std::move(item.session));
                    return true;
                });

                return entry.second.empty();
            });
        }
    }

    ConnectionPool& ConnectionPool::Instance() {
        static ConnectionPool instance;
        return instance;
    }

    ConnectionPool::ConnectionPool()
        : m_janitorThread{ [this](const std::stop_token& stopToken) { JanitorLoop(stopToken); } } {}

    void ConnectionPool::JanitorLoop(const std::stop_token& stopToken) {
        std::mutex sleepMutex;
        std::condition_variable_any sleepCv;
        std::unique_lock sleepLock{ sleepMutex };

        while (!sleepCv.wait_for(sleepLock, stopToken, k_sweepEvery, [&] { return stopToken.stop_requested(); })) {
            std::vector<std::shared_ptr<void>> dead; // items will be deleted after unlocking

            {
                std::lock_guard lock{ m_mutex };
                const auto limit{ std::chrono::steady_clock::now() - k_maxIdle };

                SweepMap(m_syncPool, limit, dead);
                SweepMap(m_asyncPool, limit, dead);
            }
        }
    }


    template<ExecutionModel E>
    TaskFor<E, SessionHandle<E>> ConnectionPool::GetConnection(
            ConnectionKey key, const VersionEnum requested, const VersionPolicyEnum policy, ConnectionFactory<E> factory) {
        {
            std::lock_guard lock{ m_mutex };

            for (auto& [session, version] : PoolFor<E>()[key]) {
                const auto versionMatch{ policy == VersionPolicyEnum::Exact
                        ? version == requested
                        : version <= requested
                };

                if (versionMatch && session->IsValid() && session->TryReserve())
                    co_return SessionHandle<E>{ session };
            }
        }

        auto session{ co_await factory() };
        (void)session->TryReserve();

        {
            std::lock_guard lock{ m_mutex };
            PoolFor<E>()[key].emplace_back(session, session->Version());
        }

        co_return SessionHandle<E>{ std::move(session) };
    }

    template TaskFor<ExecutionModel::Sync, SessionHandle<ExecutionModel::Sync>>
    ConnectionPool::GetConnection<ExecutionModel::Sync>(
        ConnectionKey, VersionEnum, VersionPolicyEnum, ConnectionFactory<ExecutionModel::Sync>);

    template TaskFor<ExecutionModel::Async, SessionHandle<ExecutionModel::Async>>
    ConnectionPool::GetConnection<ExecutionModel::Async>(
        ConnectionKey, VersionEnum, VersionPolicyEnum, ConnectionFactory<ExecutionModel::Async>);
}
