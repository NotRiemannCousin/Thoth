#pragma once

namespace Thoth::NJson {
    inline JsonVariantConverter<std::string, String>::operator ThothResult<std::string>() {
        return str.AsOwned().string();
    }

    inline JsonVariantConverter<std::string, String>::operator std::optional<std::string>() {
        return str.AsOwned().string();
    }
}