#pragma once

namespace Thoth::NJson::details_ {

    template<std::integral Integer>
        requires (!std::same_as<Integer, bool>)
    ThothResult<Integer> IntegerNumberConverter<Integer>::ToResult(Number number) noexcept {
        if (auto num{ IntegerConversion(number) }; num && std::in_range<Integer>(*num))
            return static_cast<Integer>(*num);
        return ThothUnex{ JsonConvertError{ IndexOf<Number>, "Integer out of range" } };
    }

    template<std::integral Integer>
        requires (!std::same_as<Integer, bool>)
    std::optional<Integer> IntegerNumberConverter<Integer>::ToOptional(Number number) noexcept {
        if (auto num{ IntegerConversion(number) }; num && std::in_range<Integer>(*num))
            return static_cast<Integer>(*num);
        return std::nullopt;
    }

    template<std::integral Integer>
        requires (!std::same_as<Integer, bool>)
    auto IntegerNumberConverter<Integer>::IntegerConversion(Number number) {
        if constexpr (std::signed_integral<Integer>)
            return number.EnsureI64();
        else
            return number.EnsureUI64();
    }

    template<std::floating_point FloatingPoint>
    ThothResult<FloatingPoint> FloatingPointNumberConverter<FloatingPoint>::ToResult(Number number) noexcept {
        return static_cast<FloatingPoint>(number.AsFloat());
    }

    template<std::floating_point FloatingPoint>
    std::optional<FloatingPoint> FloatingPointNumberConverter<FloatingPoint>::ToOptional(Number number) noexcept {
        return static_cast<FloatingPoint>(number.AsFloat());
    }

}