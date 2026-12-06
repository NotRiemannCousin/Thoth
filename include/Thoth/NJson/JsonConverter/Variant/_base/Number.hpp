#pragma once
#include <Thoth/NJson/JsonConverter/Variant/_base.hpp>

namespace Thoth::NJson {

    namespace details_ {

        template<std::integral Integer>
            requires (!std::same_as<Integer, bool>)
        struct IntegerNumberConverter {
            static ThothResult<Integer> ToResult(Number number) noexcept;
            static std::optional<Integer> ToOptional(Number number) noexcept;
            static auto IntegerConversion(Number number);
        };

        template<std::floating_point FloatingPoint>
        struct FloatingPointNumberConverter {
            static ThothResult<FloatingPoint> ToResult(Number number) noexcept;
            static std::optional<FloatingPoint> ToOptional(Number number) noexcept;
        };

    }

    template<std::integral Integer>
        requires (!std::same_as<Integer, bool>)
    struct JsonVariantConverter<Integer, Number> {
        Number number;

        operator ThothResult<Integer>() const noexcept {
            return details_::IntegerNumberConverter<Integer>::ToResult(number);
        }

        operator std::optional<Integer>() const noexcept {
            return details_::IntegerNumberConverter<Integer>::ToOptional(number);
        }
    };

    template<std::floating_point FloatingPoint>
    struct JsonVariantConverter<FloatingPoint, Number> {
        Number number;

        operator ThothResult<FloatingPoint>() const noexcept {
            return details_::FloatingPointNumberConverter<FloatingPoint>::ToResult(number);
        }

        operator std::optional<FloatingPoint>() const noexcept {
            return details_::FloatingPointNumberConverter<FloatingPoint>::ToOptional(number);
        }
    };

}

#include <Thoth/NJson/JsonConverter/Variant/_base/Number.tpp>

namespace Thoth::NJson {
    static_assert(JsonVariantConverterConcept<int, Number>);
    static_assert(JsonVariantConverterConcept<double, Number>);
}