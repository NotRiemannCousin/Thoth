#pragma once
#include <concepts>
#include <expected>
#include <optional>
#include <string>

#include <Thoth/NJson/Definitions.hpp>
#include <Thoth/ThothError.hpp>

namespace Thoth::NJson {

    //! @brief CPO involved into `Custom Type <-> Json Variants` conversions.
    //! @details You need to implement a constructor passing T (the Json variant member) and a conversion to
    //! `std::optional<Converted>` *AND* `Thoth::ThothResult<Converted>`.
    template<class Converted, class T>
    struct JsonVariantConverter;

    //! @brief A type that has an @ref JsonVariantConverter specialization converting `T` to `Converted`.
    template<class Converted, class T>
    concept JsonVariantConverterConcept = JsonVariantConcept<std::decay_t<T>> &&
                std::constructible_from<JsonVariantConverter<Converted, T>, T> &&
                std::convertible_to<JsonVariantConverter<Converted, T>, std::optional<Converted>> &&
                std::convertible_to<JsonVariantConverter<Converted, T>, ThothResult<Converted>>;
}