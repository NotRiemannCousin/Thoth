#pragma once
#include <filesystem>
#include <Thoth/NJson/JsonConverter/Variant/_base.hpp>

namespace Thoth::NJson {

    template<>
    struct JsonVariantConverter<std::filesystem::path, String> {
        String str;

        operator ThothResult<std::filesystem::path>() noexcept;
        operator std::optional<std::filesystem::path>() noexcept;
    };
}

#include <Thoth/NJson/JsonConverter/Variant/_base/Filesystem.tpp>

namespace Thoth::NJson {
    static_assert(JsonVariantConverterConcept<std::filesystem::path, String>);
}
