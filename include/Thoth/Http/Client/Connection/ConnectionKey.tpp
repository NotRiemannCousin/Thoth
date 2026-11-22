#pragma once
#include <functional>

template<>
struct std::hash<Thoth::Http::ConnectionKey> {
    size_t operator()(const Thoth::Http::ConnectionKey& key) const noexcept {
        size_t seed{ 1469598103934665603ULL };

        Hermes::Utils::HashCombine(seed, std::hash<Hermes::IpEndpoint>{}(key.endpoint));
        Hermes::Utils::HashCombine(seed, std::hash<std::string>{}(key.hostname));
        Hermes::Utils::HashCombine(seed, std::hash<std::string>{}(key.scheme));

        return seed;
    }
};
