#pragma once
#include <Thoth/NJson/JsonConverter/Variant/_base.hpp>

namespace Thoth::NJson {

    template<>
    struct JsonVariantConverter<std::string, String> {
        String str;

        operator ThothResult<std::string>();
        operator std::optional<std::string>();
    };
}

#include <Thoth/NJson/JsonConverter/Variant/_base/String.tpp>

namespace Thoth::NJson {
    static_assert(JsonVariantConverterConcept<std::string, String>);
}
