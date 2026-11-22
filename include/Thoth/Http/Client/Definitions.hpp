#pragma once
#include <ratio>

#include <Thoth/Http/Request/Request.hpp>
#include <Hermes/Socket/Async/_base/ExecutionContext/FastIoExecutionContext.hpp>

// TODO: FUTURE: Implement the client agnostically to Hermes default sockets.

namespace Thoth::Http {
    template<MethodConcept Method, BodyConcept ResponseBody>
    struct Response;


    template<class F, class Body>
    concept ResponseBodyFactoryConcept = BodyFactoryConcept<F, Body, ResponseHead>;


    enum class VersionPolicyEnum { Exact, UpTo };


    //! @brief Configuration options for HTTP exchanges performed by @ref Client.
    struct ClientOptions {

        //! @brief Maximum duration allowed for a complete HTTP exchange (send + receive).
        std::chrono::milliseconds requestTimeout{ std::chrono::milliseconds::max() };

        //! @brief Maximum duration allowed for establishing a non-pooled TCP connection.
        std::chrono::milliseconds connectionTimeout{ std::chrono::seconds{ 300 } };

        //! @brief Maximum duration allowed for the TLS handshake (in non-pooled connections).
        std::chrono::milliseconds handshakeTimeout{ std::chrono::seconds{ 300 } };

        //! @brief If `true`, TLS certificate validation errors are suppressed.
        //! @warning Disabling certificate validation exposes the connection to man-in-the-middle attacks. Use only in
        //! controlled environments.
        bool ignoreCertificateErrors{};

        //! @brief If `true`, mutual TLS authentication is requested during the handshake.
        //! @details Requires the peer to present a valid certificate in addition to the server's own.
        bool requestMutualAuth{};

        //! @brief Maximum total body size accepted in the response.
        std::size_t maxBodyLength{ 320ULL << 20 };

        //! @brief Behavior when the server sends a different HTTP version than the client requested.
        VersionPolicyEnum versionBehavior{};

        //! @brief The I/O loop async connections runs on.
        Hermes::FastIoLoop* ioLoop{};
    };

}
