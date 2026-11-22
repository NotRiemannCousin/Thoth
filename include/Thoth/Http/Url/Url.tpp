#pragma once
#include <algorithm>
#include <format>
#include <iterator>
#include <string>
#include <string_view>
#include <variant>

namespace Thoth::Http {
    template<class Str>
    bool BasicHost<Str>::IsIp() const noexcept {
        return std::holds_alternative<Hermes::IpAddress>(*this);
    }

    template<class Str>
    bool BasicHost<Str>::IsRegName() const noexcept {
        return !IsIp();
    }

    template<class Str>
    template<class OtherT>
    bool BasicHost<Str>::operator==(const BasicHost<OtherT>& other) const noexcept {
        if (this->index() != other.index())
            return false;

        if (const auto* ip{ std::get_if<Hermes::IpAddress>(this) })
            return *ip == *std::get_if<Hermes::IpAddress>(&other);

        return std::ranges::equal(*std::get_if<Str>(this), *std::get_if<OtherT>(&other), String::CaseInsensitiveCompare);
    }

    template<class Str>
    bool BasicHost<Str>::operator==(std::string_view str) const {
        if (const auto* ip{ std::get_if<Hermes::IpAddress>(this) }) {
            const auto parsed{ Hermes::IpAddress::TryParse(str) };
            return parsed && *ip == *parsed;
        }

        return std::ranges::equal(*std::get_if<Str>(this), str, String::CaseInsensitiveCompare);
    }
}

namespace std {
    template<>
    struct hash<Thoth::Http::Url> {
        size_t operator()(const Thoth::Http::Url& url) const noexcept {
            return hash<std::string>()(url.m_rawUrl);
        }
    };

    //! @details
    //! "{}"   -> Host without brackets (SNI/DNS): `example.com`, `::1`, `127.0.0.1`.
    //! "{:b}" -> Host with authority (RFC 3986 §3.2.2): IPv6 between brackets (`[::1]`).
    template<class Str>
    struct formatter<Thoth::Http::BasicHost<Str>> {
        bool brackets{};

        constexpr auto parse(format_parse_context& ctx) {
            auto it{ ctx.begin() };
            if (it != ctx.end() && (*it == 'b' || *it == 'B'))
                brackets = true, ++it;
            return it;
        }

        auto format(const Thoth::Http::BasicHost<Str>& host, auto& ctx) const {
                return std::visit(Hermes::Utils::Overloaded{
                    [&](const Str& s) { return std::ranges::copy(s, ctx.out()).out; },
                    [&](const Hermes::IpAddress& ip) {
                        return brackets ? std::format_to(ctx.out(), "{:b}", ip)
                                        : std::format_to(ctx.out(), "{}",   ip);
                    }
                }, host);
        }
    };

    template<>
    struct formatter<Thoth::Http::Url>{
        bool origin{};

        constexpr auto parse(auto& ctx) {
            auto it{ ctx.begin() };
            if (it != ctx.end() && (*it == 'o' || *it == 'O'))
                origin = true, ++it;
            return it;
        }

        auto format(const Thoth::Http::Url &url, auto& ctx) const {
            return format_to(ctx.out(), "{}", url.m_rawUrl);
        }
    };


}

template<>
struct Thoth::Utils::Scanner<Thoth::Http::Url> {
    static bool Parse(const std::string_view str) {
        return str.empty();
    }

    static std::optional<Http::Url> Scan(std::string_view input) {
        auto res{ Http::Url::FromUrl(std::string{ input }) };
        if (res) return *res;
        return std::nullopt;
    }
};
