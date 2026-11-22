#pragma once
#include <string>

#include <Hermes/Endpoint/IpEndpoint/IpEndpoint.hpp>
#include <Hermes/Utils/Hash.hpp>

#include <Thoth/Http/Client/Definitions.hpp>

namespace Thoth::Http {

    //! @brief Identifier used in connection pools.
    struct ConnectionKey {
        Hermes::IpEndpoint endpoint;
        std::string        scheme;
        std::string        hostname;

        bool operator==(const ConnectionKey& other) const = default;
    };
}

#include <Thoth/Http/Client/Connection/ConnectionKey.tpp>

static_assert(Hermes::Utils::Hashable<Thoth::Http::ConnectionKey>);