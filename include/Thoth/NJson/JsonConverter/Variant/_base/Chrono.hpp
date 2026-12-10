#pragma once
#include <chrono>
#include <Thoth/NJson/JsonConverter/Variant/_base.hpp>

namespace Thoth::NJson {

    namespace details_ {

        template<class Duration>
        struct SysTimeStringConverter {
            static ThothResult<std::chrono::sys_time<Duration>> ToResult(const String& str) noexcept;
            static std::optional<std::chrono::sys_time<Duration>> ToOptional(const String& str) noexcept;
        };

        template<class Duration>
        struct SysTimeNumberConverter {
            static ThothResult<std::chrono::sys_time<Duration>> ToResult(Number number) noexcept;
            static std::optional<std::chrono::sys_time<Duration>> ToOptional(Number number) noexcept;
        };

    }

    template<class Duration>
    struct JsonVariantConverter<std::chrono::sys_time<Duration>, String> {
        String str;

        operator ThothResult<std::chrono::sys_time<Duration>>() const noexcept {
            return details_::SysTimeStringConverter<Duration>::ToResult(str);
        }

        operator std::optional<std::chrono::sys_time<Duration>>() const noexcept {
            return details_::SysTimeStringConverter<Duration>::ToOptional(str);
        }
    };

    template<class Duration>
    struct JsonVariantConverter<std::chrono::sys_time<Duration>, Number> {
        Number number;

        operator ThothResult<std::chrono::sys_time<Duration>>() const noexcept {
            return details_::SysTimeNumberConverter<Duration>::ToResult(number);
        }

        operator std::optional<std::chrono::sys_time<Duration>>() const noexcept {
            return details_::SysTimeNumberConverter<Duration>::ToOptional(number);
        }
    };

}

#include <Thoth/NJson/JsonConverter/Variant/_base/Chrono.tpp>

namespace Thoth::NJson {
    static_assert(JsonVariantConverterConcept<std::chrono::sys_seconds, String>);
    static_assert(JsonVariantConverterConcept<std::chrono::sys_days, String>);
}