#pragma once
#include <memory>
#include <optional>

#include <Hermes/Socket/Sync/ClientSocket.hpp>
#include <Hermes/Socket/Async/AsyncClientSocket.hpp>

#include <Thoth/Http/Client/Connection/Session/_base.hpp>

namespace Thoth::Http {

    template<class T>
    inline constexpr auto preferedVersionFor{ VersionEnum::Http1_1 };

    //! @brief Session for HTTP/1.X connections.
    template<class Sock>
    struct Http1Session final : Session<executionModelFor<Sock>> {
        static constexpr ExecutionModel executionModel{ executionModelFor<Sock> };
        using Base      = Session<executionModel>;
        using SharedPtr = typename Base::SharedPtr;
        using Socket    = Sock;

        static TaskFor<executionModel, SharedPtr> Connect(typename Sock::DataType data, typename Sock::ConnOptions options,
                                                          std::optional<ExchangeDeadline> deadline = std::nullopt);

        [[nodiscard]] VersionEnum Version() const noexcept override { return m_version; }

        TaskFor<executionModel, ResponseHead> Exchange(RequestPair& entry, AnyBodyOut body,
                                                       ResponseBodyFactory bodyFactory, ExchangeOptions options) override;

        void Close() noexcept override;
        void Abort() noexcept override;

    private:
        Http1Session(Sock&& socket, VersionEnum version) noexcept;

        Sock        m_socket;
        VersionEnum m_version;
    };

    extern template struct Http1Session<Hermes::RawTcpClient>;
    extern template struct Http1Session<Hermes::RawTlsClient>;
    extern template struct Http1Session<Hermes::RawTcpAsyncClient>;
    extern template struct Http1Session<Hermes::RawTlsAsyncClient>;
}

#include <Thoth/Http/Client/Connection/Session/_base/Http1Session.tpp>