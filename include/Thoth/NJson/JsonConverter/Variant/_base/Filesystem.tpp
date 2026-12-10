#pragma once

namespace Thoth::NJson {

    inline JsonVariantConverter<std::filesystem::path, String>::operator ThothResult<std::filesystem::path>() noexcept {
        return std::filesystem::path{ str.AsOwned().string() };
    }

    inline JsonVariantConverter<std::filesystem::path, String>::operator std::optional<std::filesystem::path>() noexcept {
        return std::filesystem::path{ str.AsOwned().string() };
    }
}
