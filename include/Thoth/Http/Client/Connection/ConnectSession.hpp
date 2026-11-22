#pragma once
#include <algorithm>
#include <chrono>
#include <optional>

#include <Thoth/Http/Client/Connection/ConnectionKey.hpp>
#include <Thoth/Http/Client/Connection/Session/_base.hpp>
#include <Thoth/Http/Client/Definitions.hpp>

namespace Thoth::Http {

    //! @brief Creates a new session for @p key.
    //! @note The async model needs `opts.ioLoop`.
    template<ExecutionModel E>
    TaskFor<E, typename Session<E>::SharedPtr> ConnectSession(ConnectionKey key, ClientOptions opts);

    extern template TaskFor<ExecutionModel::Sync, Session<ExecutionModel::Sync>::SharedPtr>
    ConnectSession<ExecutionModel::Sync>(ConnectionKey, ClientOptions);

    extern template TaskFor<ExecutionModel::Async, Session<ExecutionModel::Async>::SharedPtr>
    ConnectSession<ExecutionModel::Async>(ConnectionKey, ClientOptions);
}
