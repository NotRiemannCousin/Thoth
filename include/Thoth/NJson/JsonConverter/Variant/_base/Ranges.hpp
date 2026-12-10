//| Under study (waiting reflection to make Json <-> Type)

// #pragma once
// #include <map>
// #include <ranges>
// #include <vector>
// #include <set>
// #include <Thoth/NJson/JsonConverter/Variant/_base.hpp>
//
// namespace Thoth::NJson {
//
//     template<std::ranges::range R>
//         requires std::same_as<std::ranges::range_value_t<R>, Json>
//     struct JsonVariantConverter<R, Array> {
//         Array vals;
//
//         operator ThothResult<R>() &&;
//         operator std::optional<R>() &&;
//     };
// }
//
// #include <Thoth/NJson/JsonConverter/Variant/_base/Ranges.tpp>
//
// namespace Thoth::NJson {
//     static_assert(JsonVariantConverterConcept<std::set<Json>, Array>);
// }
