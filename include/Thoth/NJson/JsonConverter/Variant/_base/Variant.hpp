#pragma once
#include <variant>
#include <Thoth/NJson/JsonConverter/Variant/_base.hpp>

namespace Thoth::NJson {

    template<class VariantType, class... Ts>
        requires (JsonVariantConverterConcept<Ts, VariantType> || ...)
    struct JsonVariantConverter<std::variant<Ts...>, VariantType> {
        VariantType val;

        operator ThothResult<std::variant<Ts...>>() &&;
        operator std::optional<std::variant<Ts...>>() &&;

    private:
        template<class Head, class... Tail>
        static std::optional<std::variant<Ts...>> TryConvert(VariantType&& v);
    };
}

#include <Thoth/NJson/JsonConverter/Variant/_base/Variant.tpp>

namespace Thoth::NJson {
    static_assert(JsonVariantConverterConcept<std::variant<int, double>, Number>);
    static_assert(JsonVariantConverterConcept<std::variant<std::filesystem::path, std::string>, String>);
}
