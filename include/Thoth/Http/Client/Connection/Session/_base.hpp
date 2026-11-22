#pragma once
#include <atomic>
#include <chrono>
#include <cstdint>
#include <expected>
#include <functional>
#include <memory>
#include <optional>

#include <Thoth/Utils/Await.hpp>
#include <Thoth/Utils/SyncTask.hpp>
#include <Thoth/Http/_base/VersionEnum.hpp>
#include <Thoth/Http/_base/BodyIo/_base/AnyBody.hpp>
#include <Thoth/Http/_base/Transport/_base.hpp>
#include <Thoth/Http/_base/Transport/Http1.hpp>
#include <Thoth/Http/Request/Request.hpp>
#include <Thoth/Http/Response/ResponseHead.hpp>

namespace Thoth::Http {

    //! @brief Options for every exchange.
    struct ExchangeOptions {
        //! @brief Absolute deadline of the whole exchange (`nullopt` = unbounded).
        std::optional<ExchangeDeadline> deadline{};
        //! @brief Maximum accepted response body size.
        std::uint64_t maxBodyLength{ HttpLimits{}.maxBodyBytes };
    };

    //! @brief Type-erased response body factory.
    using ResponseBodyFactory = std::move_only_function<std::expected<AnyBodyIn, ThothError>(const ResponseHead&)>;


    //! @brief A living connection to the server.
    template<ExecutionModel E>
    struct Session {
        using Ptr       = std::unique_ptr<Session>;
        using SharedPtr = std::shared_ptr<Session>;

        virtual ~Session() = default;

        //! @brief Version spoken by this session.
        [[nodiscard]] virtual VersionEnum Version() const noexcept = 0;

        //! @brief Sends the request and reads the response.
        //! @details Needs to set `IsValid()` to false when it starts and only resets it to true if the connection can
        //! serve another exchange (has clean read window, keep-alive, not throwing, etc).
        //! @note Meant to be called through SessionHandle, once per checkout.
        virtual TaskFor<E, ResponseHead> Exchange(RequestPair& entry, AnyBodyOut body,
                                                  ResponseBodyFactory bodyFactory, ExchangeOptions options) = 0;

        //! @brief Closes the transport, cancelling pending I/O.
        virtual void Close() noexcept = 0;
        //! @brief Aborts the transport without a graceful shutdown.
        virtual void Abort() noexcept = 0;


        //! @brief Marks the session as in use. Returns false if someone already holds it.
        [[nodiscard]] bool TryReserve() noexcept;

        //! @brief Updates the last use time and relases the session token back.
        void Release() noexcept;

        //! @brief "Someone already holds it?".
        [[nodiscard]] bool IsBusy() const noexcept;

        //! @brief Can be used by future exchanges (eg. explicit "connection: close" header on HTTP/1.1).
        [[nodiscard]] bool IsValid() const noexcept;

        //! @brief Last time someone used this session.
        [[nodiscard]] std::chrono::steady_clock::time_point LastUsed() const noexcept;

    protected:
        Session() = default;

        //! @brief Only the implementation decides validity.
        void SetValid(bool valid) noexcept;

    private:

        std::atomic<bool>                         m_busy{};
        std::atomic<bool>                         m_valid{ true };
        std::atomic<std::chrono::steady_clock::rep> m_lastUsed{ std::chrono::steady_clock::now().time_since_epoch().count() };
    };
}


#include <Thoth/Http/Client/Connection/Session/_base.tpp>