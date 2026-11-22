#include <Thoth/Http/Client/Connection/ConnectSession.hpp>
#include <Thoth/Http/Client/Connection/Session/_base/Http1Session.hpp>

#include <Thoth/Utils/Time.hpp>

namespace Thoth::Http {

    template<ExecutionModel E>
    TaskFor<E, typename Session<E>::SharedPtr> ConnectSession(ConnectionKey key, ClientOptions opts) {
        const bool tls{ key.scheme == "https" };

        const auto deadline{ Utils::SatAddFromNow(opts.connectionTimeout,
                tls ? opts.handshakeTimeout : std::chrono::milliseconds::zero()) };

        if constexpr (E == ExecutionModel::Sync) {
            Hermes::DefaultConnectPolicy<>::Options connOpts{ .connectionTimeout = opts.connectionTimeout };

            if (!tls)
                return Http1Session<Hermes::RawTcpClient>::Connect(
                    Hermes::DefaultSocketData{ key.endpoint }, connOpts, deadline);

            Hermes::TlsConnectPolicy<>::Options tlsConnOpts{
                connOpts, opts.handshakeTimeout, opts.ignoreCertificateErrors, opts.requestMutualAuth };

            return Http1Session<Hermes::RawTlsClient>::Connect(
                Hermes::TlsSocketData{ key.endpoint, key.hostname }, tlsConnOpts, deadline);
        } else {
            if (!opts.ioLoop)
                throw ThothError{ GenericError{ "No I/O loop provided for an async connection" } };

            if (tls) {
                using Sock = Hermes::RawTlsAsyncClient;

                Sock::ConnOptions connOpts{};
                connOpts.ignoreCertificateErrors = opts.ignoreCertificateErrors;
                connOpts.requestMutualAuth       = opts.requestMutualAuth;

                return Http1Session<Sock>::Connect(
                    Sock::DataType{ key.endpoint, key.hostname, nullptr, opts.ioLoop }, connOpts, deadline);
            }

            using Sock = Hermes::RawTcpAsyncClient;

            Sock::DataType data{ key.endpoint };
            data.executionContext = opts.ioLoop;

            return Http1Session<Sock>::Connect(std::move(data), Sock::ConnOptions{}, deadline);
        }
    }

    template TaskFor<ExecutionModel::Sync,  Session<ExecutionModel::Sync>::SharedPtr>
    ConnectSession<ExecutionModel::Sync>(ConnectionKey, ClientOptions);

    template TaskFor<ExecutionModel::Async, Session<ExecutionModel::Async>::SharedPtr>
    ConnectSession<ExecutionModel::Async>(ConnectionKey, ClientOptions);
}
