#pragma once
#include <utility>

namespace Thoth::NJson {

    template<class VariantType, class... Ts>
        requires (JsonVariantConverterConcept<Ts, VariantType> || ...)
    template<class Head, class... Tail>
    std::optional<std::variant<Ts...>> JsonVariantConverter<std::variant<Ts...>, VariantType>::TryConvert(VariantType&& v) {
        if constexpr (JsonVariantConverterConcept<Head, VariantType>) {
            if (auto res{ static_cast<std::optional<Head>>(JsonVariantConverter<Head, VariantType>{ v }) })
                return std::variant<Ts...>{ std::move(*res) };
        }

        if constexpr (sizeof...(Tail) > 0)
            return TryConvert<Tail...>(std::move(v));
        else
            return std::nullopt;
    }

    template<class VariantType, class... Ts>
        requires (JsonVariantConverterConcept<Ts, VariantType> || ...)
    JsonVariantConverter<std::variant<Ts...>, VariantType>::operator ThothResult<std::variant<Ts...>>() && {
        if (auto res{ TryConvert<Ts...>(std::move(val)) })
            return std::move(*res);
        return ThothUnex{ JsonConvertError{ IndexOf<VariantType>, "No matching alternative in std::variant" } };
    }

    template<class VariantType, class... Ts>
        requires (JsonVariantConverterConcept<Ts, VariantType> || ...)
    JsonVariantConverter<std::variant<Ts...>, VariantType>::operator std::optional<std::variant<Ts...>>() && {
        return TryConvert<Ts...>(std::move(val));
    }
}
