// #pragma once
// #include <utility>
//
// namespace Thoth::NJson {
//
//     template<std::ranges::range R>
//         requires std::same_as<std::ranges::range_value_t<R>, Json>
//     JsonVariantConverter<R, Array>::operator ThothResult<R>() && {
//         return std::move(vals) | std::ranges::to<R>();
//     }
//
//     template<std::ranges::range R>
//         requires std::same_as<std::ranges::range_value_t<R>, Json>
//     JsonVariantConverter<R, Array>::operator std::optional<R>() && {
//         return std::move(vals) | std::ranges::to<R>();
//     }
// }
