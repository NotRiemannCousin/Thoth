#pragma once
#include <span>
#include <spanstream>

namespace Thoth::NJson::details_ {

    template<class Duration>
    ThothResult<std::chrono::sys_time<Duration>> SysTimeStringConverter<Duration>::ToResult(const String& str) noexcept {
        if (auto res{ ToOptional(str) })
            return *res;
        return ThothUnex{ JsonConvertError{ IndexOf<String>, "Invalid ISO-8601 datetime string" } };
    }

    template<class Duration>
    std::optional<std::chrono::sys_time<Duration>> SysTimeStringConverter<Duration>::ToOptional(const String& str) noexcept {
        const std::string_view raw{ str.AsRef().AsStringView() };
        std::ispanstream iss{ std::span{ raw.data(), raw.size() } };
        std::chrono::sys_time<Duration> tp{};

        if constexpr (std::same_as<Duration, std::chrono::days>) {
            if (iss >> std::chrono::parse("%F", tp))
                return tp;
        } else {
            if (iss >> std::chrono::parse("%FT%TZ", tp))
                return tp;
            iss.clear();
            iss.seekg(0);
            if (iss >> std::chrono::parse("%FT%T%Ez", tp))
                return tp;
        }
        return std::nullopt;
    }

    template<class Duration>
    ThothResult<std::chrono::sys_time<Duration>> SysTimeNumberConverter<Duration>::ToResult(Number number) noexcept {
        using Rep = typename Duration::rep;

        auto res{ static_cast<ThothResult<Rep>>(JsonVariantConverter<Rep, Number>{ number }) };
        if (!res)
            return ThothUnex{ res.error() };

        return std::chrono::sys_time<Duration>{ Duration{ *res } };
    }

    template<class Duration>
    std::optional<std::chrono::sys_time<Duration>> SysTimeNumberConverter<Duration>::ToOptional(Number number) noexcept {
        using Rep = typename Duration::rep;

        if (auto res{ static_cast<std::optional<Rep>>(JsonVariantConverter<Rep, Number>{ number }) })
            return std::chrono::sys_time<Duration>{ Duration{ *res } };

        return std::nullopt;
    }

}