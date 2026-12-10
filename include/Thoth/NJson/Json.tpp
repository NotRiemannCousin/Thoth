#pragma once
#include <format>
#include <ranges>

#include <Thoth/ThothError.hpp>
#include <Thoth/Utils/LastMatchVariant.hpp>
#include <Hermes/Utils/Overloads.hpp>
#include <Thoth/NJson/JsonObject.hpp>

#include <Thoth/String/Utils.hpp>

// TODO: FUTURE: Encapsulate loops for array and objects in JsonUtil? also a nested find (e.g. (json, "map", "continents", "countries"))?

// NOLINTNEXTLINE(*)
namespace Thoth::NJson {

#pragma region Construction and Assignment

    template<std::same_as<bool> T>
    Json::Json(T other) : m_value{ other } {}

    template<class T>
        requires std::floating_point<T> || std::integral<T> && (!std::same_as<T, bool>)
    Json::Json(T other) {
        if constexpr (std::floating_point<T>)
            m_value = Number{ static_cast<double>(other)   };
        else if constexpr (std::signed_integral<T>)
            m_value = Number{ static_cast<int64_t>(other)  };
        else
            m_value = Number{ static_cast<uint64_t>(other) };
    }

    template<class T>
        requires std::constructible_from<std::string, T>
    Json::Json(T&& other) {
        m_value = String::FromOwned(std::string{ std::forward<T>(other) });
    }

    template<std::same_as<bool> T>
    Json& Json::operator=(T other) {
        m_value = other;
        return *this;
    }

    template<class T>
        requires std::floating_point<T> || std::integral<T> && (!std::same_as<T, bool>)
    Json& Json::operator=(T other) {
        if constexpr (std::floating_point<T>)
            m_value = Number{ static_cast<double>(other)   };
        else if constexpr (std::signed_integral<T>)
            m_value = Number{ static_cast<int64_t>(other)  };
        else
            m_value = Number{ static_cast<uint64_t>(other) };
        return *this;
    }

    template<class T>
        requires std::constructible_from<std::string, T>
    Json& Json::operator=(T&& other) {
        m_value = String::FromOwned(std::forward<T>(other));
        return *this;
    }

#pragma endregion

    template<class T>
    bool Json::IsOfType(const Json& val) {
        return std::holds_alternative<T>(val.m_value);
    }

    template<class T>
    bool Json::IsOf() const {
        return std::holds_alternative<T>(m_value);
    }


#pragma region Macro Definitions

#pragma push_macro("CHECK_TYPE")
#pragma push_macro("RETURN_TYPE")
#pragma push_macro("RET_CPY")
#pragma push_macro("RET_MUT")
#pragma push_macro("RET_MOV")
#pragma push_macro("RET_REF")
#pragma push_macro("ERROR")
#pragma push_macro("MOV_FROM")
#undef CHECK_TYPE
#undef RETURN_TYPE
#undef RET_CPY
#undef RET_MUT
#undef RET_MOV
#undef RET_REF
#undef ERROR
#undef MOV_FROM

#define CHECK_TYPE(happyPath, badPath) if (IsOf<T>()) return happyPath; return badPath;

#define RETURN_TYPE(RET) std::optional<RET>
#define RET_CPY RETURN_TYPE(T)
#define RET_MUT RETURN_TYPE(T*)
#define RET_MOV RETURN_TYPE(T)
#define RET_REF RETURN_TYPE(const T*)

#define MOV_FROM(FROM) std::move(*this).template FROM
    // even with std::optional<T*>, will I still need to use T* because of expected? aff, hard life

#define ERROR                           \
    ThothUnex{ JsonWrongTypeError{      \
        IndexOf<T>, m_value.index() } } \

#pragma endregion

#pragma region As Family

    template<class T, class Self>
    decltype(auto) Json::As(this Self&& self) {
        return std::get<T>(std::forward_like<Self>(self.m_value));
    }

    template<class T> T        Json::AsCpy() const& { return As<T>();           }
    template<class T> T&       Json::AsMut() &      { return As<T>();           }
    template<class T> T&&      Json::AsMov() &&     { return MOV_FROM(As<T>()); }
    template<class T> const T& Json::AsRef() const& { return As<T>();           }

#pragma endregion

#pragma region Ensure Family

    template<class T> RET_MUT Json::Ensure() &      { CHECK_TYPE(&As<T>(), std::nullopt);          }
    template<class T> RET_MOV Json::Ensure() &&     { CHECK_TYPE(MOV_FROM(As<T>()), std::nullopt); }
    template<class T> RET_REF Json::Ensure() const& { CHECK_TYPE(&As<T>(), std::nullopt);          }


    template<class T> RET_CPY Json::EnsureCpy() const& { CHECK_TYPE(As<T>(), std::nullopt); }
    template<class T> RET_MUT Json::EnsureMut() &      { return Ensure<T>();                }
    template<class T> RET_MOV Json::EnsureMov() &&     { return MOV_FROM(Ensure<T>());      }
    template<class T> RET_REF Json::EnsureRef() const& { return Ensure<T>();                }

#pragma endregion

#pragma region EnsureOrError Family

#undef RETURN_TYPE
#define RETURN_TYPE(RET) std::expected<RET, ThothError>

    template<class T> RET_MUT Json::EnsureOrError() &      { CHECK_TYPE(&As<T>(), ERROR);          }
    template<class T> RET_MOV Json::EnsureOrError() &&     { CHECK_TYPE(MOV_FROM(As<T>()), ERROR); }
    template<class T> RET_REF Json::EnsureOrError() const& { CHECK_TYPE(&As<T>(), ERROR);          }


    template<class T> RET_CPY Json::EnsureCpyOrError() const& { CHECK_TYPE(As<T>(), ERROR);          }
    template<class T> RET_MUT Json::EnsureMutOrError() &      { return EnsureOrError<T>();           }
    template<class T> RET_MOV Json::EnsureMovOrError() &&     { return MOV_FROM(EnsureOrError<T>()); }
    template<class T> RET_REF Json::EnsureRefOrError() const& { return EnsureOrError<T>();           }

#pragma endregion

#pragma region EnsureVia Family

    template<class Converted, class T>
        requires JsonVariantConverterConcept<Converted, T>
    std::optional<Converted> Json::EnsureCpyVia() const& {
        CHECK_TYPE((JsonVariantConverter<Converted, T>{ As<T>() }), std::nullopt);
    }

    template<class Converted, class T>
        requires JsonVariantConverterConcept<Converted, T>
    std::optional<Converted> Json::EnsureMovVia() && {
        CHECK_TYPE((JsonVariantConverter<Converted, T>{ MOV_FROM(As<T>()) }), std::nullopt);
    }


    template<class Converted, class T>
        requires JsonVariantConverterConcept<Converted, T>
    std::expected<Converted, ThothError> Json::EnsureCpyOrErrorVia() const& {
        CHECK_TYPE((JsonVariantConverter<Converted, T>{ As<T>() }), ERROR);
    }

    template<class Converted, class T>
        requires JsonVariantConverterConcept<Converted, T>
    std::expected<Converted, ThothError> Json::EnsureMovOrErrorVia() && {
        CHECK_TYPE((JsonVariantConverter<Converted, T>{ MOV_FROM(As<T>()) }), ERROR);
    }

#pragma endregion

#pragma region Macro Cleanup

#pragma pop_macro("CHECK_TYPE")
#pragma pop_macro("RETURN_TYPE")
#pragma pop_macro("RET_CPY")
#pragma pop_macro("RET_MUT")
#pragma pop_macro("RET_MOV")
#pragma pop_macro("RET_REF")
#pragma pop_macro("ERROR")
#pragma pop_macro("MOV_FROM")

#pragma endregion

#pragma region Search Family

    template<class Pred> requires std::predicate<Pred, Json>
    OptRefValWrapper  Json::Search(Pred&& pred) & {
        const auto match{ std::ranges::find_if(*this, std::forward<Pred>(pred)) };

        if (match == end())
            return std::nullopt;

        return &*match;
    }

    template<class Pred> requires std::predicate<Pred, Json>
    OptValWrapper     Json::Search(Pred&& pred) && {
        const auto match{ std::ranges::find_if(*this, std::forward<Pred>(pred)) };

        if (match == end())
            return std::nullopt;

        return std::move(*match);
    }

    template<class Pred> requires std::predicate<Pred, Json>
    OptCRefValWrapper Json::Search(Pred&& pred) const& {
        const auto match{ std::ranges::find_if(*this, std::forward<Pred>(pred)) };

        if (match == end())
            return std::nullopt;

        return &*match;
    }


    template<class Pred> requires std::predicate<Pred, Json>
    OptValWrapper     Json::SearchByCpy(Pred&& pred) const& {
        const auto match{ std::ranges::find_if(*this, std::forward<Pred>(pred)) };

        if (match == end())
            return std::nullopt;

        return *match;
    }

    template<class Pred> requires std::predicate<Pred, Json>
    OptRefValWrapper  Json::SearchByMut(Pred&& pred) & {
        return Search(std::forward<Pred>(pred));
    }

    template<class Pred> requires std::predicate<Pred, Json>
    OptValWrapper     Json::SearchByMov(Pred&& pred) && {
        return std::move(*this).Search(std::forward<Pred>(pred));
    }

    template<class Pred> requires std::predicate<Pred, Json>
    OptCRefValWrapper Json::SearchByRef(Pred&& pred) const& {
        return Search(std::forward<Pred>(pred));
    }


    template<class Pred> requires std::predicate<Pred, Json>
    ExpRefValWrapper  Json::SearchOrError(Pred&& pred) & {
        const auto match{ std::ranges::find_if(*this, std::forward<Pred>(pred)) };

        if (match == end())
            return ThothUnex{{  JsonSearchError{}  }};

        return &*match;
    }

    template<class Pred> requires std::predicate<Pred, Json>
    ExpValWrapper     Json::SearchOrError(Pred&& pred) && {
        const auto match{ std::ranges::find_if(*this, std::forward<Pred>(pred)) };

        if (match == end())
            return ThothUnex{{  JsonSearchError{}  }};

        return std::move(*match);
    }

    template<class Pred> requires std::predicate<Pred, Json>
    ExpCRefValWrapper Json::SearchOrError(Pred&& pred) const& {
        const auto match{ std::ranges::find_if(*this, std::forward<Pred>(pred)) };

        if (match == end())
            return ThothUnex{{  JsonSearchError{}  }};

        return &*match;
    }


    template<class Pred> requires std::predicate<Pred, Json>
    ExpValWrapper     Json::SearchByCpyOrError(Pred&& pred) const& {
        const auto match{ std::ranges::find_if(*this, std::forward<Pred>(pred)) };

        if (match == end())
            return ThothUnex{{  JsonSearchError{}  }};

        return *match;
    }

    template<class Pred> requires std::predicate<Pred, Json>
    ExpRefValWrapper  Json::SearchByMutOrError(Pred&& pred) & {
        return SearchOrError(std::forward<Pred>(pred));
    }

    template<class Pred> requires std::predicate<Pred, Json>
    ExpValWrapper     Json::SearchByMovOrError(Pred&& pred) && {
        return std::move(*this).SearchOrError(std::forward<Pred>(pred));
    }

    template<class Pred> requires std::predicate<Pred, Json>
    ExpCRefValWrapper Json::SearchByRefOrError(Pred&& pred) const& {
        return SearchOrError(std::forward<Pred>(pred));
    }

#pragma endregion

#pragma region HOF

    constexpr auto Json::H_Get(KeyView key) {
        return [key]<class T>(T&& self) -> decltype(auto) {
            return std::forward<T>(self).Get(key);
        };
    }

    constexpr auto Json::H_GetOrError(KeyView key) {
        return [key]<class T>(T&& self) -> decltype(auto) {
            return std::forward<T>(self).GetOrError(key);
        };
    }

    constexpr auto Json::H_Find(KeysView keys) {
        return [keys]<class T>(T&& self) -> decltype(auto) {
            return std::forward<T>(self).Find(keys);
        };
    }

    constexpr auto Json::H_FindOrError(KeysView keys) {
        return [keys]<class T>(T&& self) -> decltype(auto) {
            return std::forward<T>(self).FindOrError(keys);
        };
    }

    template<class Pred>
        requires std::predicate<Pred, Json>
    constexpr auto Json::H_Search(Pred&& pred) {
        return [pred = std::forward<Pred>(pred)]<class T>(T&& self) mutable -> decltype(auto) {
            return std::forward<T>(self).Search(pred);
        };
    }

    template<class Pred>
        requires std::predicate<Pred, Json>
    constexpr auto Json::H_SearchOrError(Pred&& pred) {
        return [pred = std::forward<Pred>(pred)]<class T>(T&& self) mutable -> decltype(auto) {
            return std::forward<T>(self).SearchOrError(pred);
        };
    }

#pragma endregion

#pragma region Visit

    template<class Callable>
    constexpr decltype(auto) Json::Visit(Callable&& callable) {
        return std::visit(std::forward<Callable>(callable), m_value);
    }

    template<class Callable>
    constexpr decltype(auto) Json::Visit(Callable&& callable) const {
        return std::visit(std::forward<Callable>(callable), m_value);
    }

#pragma endregion


    namespace detail {
        using OutIt =  std::format_context::iterator;

        template<class OutIt>
        void FormatJsonVal(const Json& val, bool pretty, const std::string& indent,
            size_t indentDepth, OutIt& it);


        template<class OutIt>
        void EscapeJsonString(const std::string_view& str, OutIt& it) {
            *it++ = '"';

#pragma push_macro("ESCAPE_CHAR")
#pragma push_macro("UPDATE")
#undef ESCAPE_CHAR
#define UPDATE(index) it = std::ranges::copy(str.substr(lastIndex, index - lastIndex), it).out;
#define ESCAPE_CHAR(esc) UPDATE(i); lastIndex = static_cast<int>(i) + 1; *it++ = '\\'; *it++ = esc;

            int lastIndex{};
            for (auto [i, c] : str | std::ranges::views::enumerate) {
                switch (c) {
                    case '\r': ESCAPE_CHAR('r');  break;
                    case '\t': ESCAPE_CHAR('t');  break;
                    case '"':  ESCAPE_CHAR('"');  break;
                    case '\\': ESCAPE_CHAR('\\'); break;
                    case '\b': ESCAPE_CHAR('b');  break;
                    case '\f': ESCAPE_CHAR('f');  break;
                    case '\n': ESCAPE_CHAR('n');  break;
                    default:
                        const auto d{ static_cast<unsigned char>(c) };

                        if (d < 32) {
                            UPDATE(i);
                            static constexpr auto& k_hex{ Thoth::String::CharSequences::k_hexLower };

                            *it++ = '\\';
                            *it++ = 'u';
                            *it++ = '0';
                            *it++ = '0';
                            *it++ = k_hex[d >> 4];
                            *it++ = k_hex[d & 0x0F];
                        }
                    }
                }

            UPDATE(std::string::npos);
            *it++ = '"';

#pragma pop_macro("ESCAPE_CHAR")
#pragma pop_macro("UPDATE")
        }

        template<class OutIt>
        void FormatJsonObj(const JsonObject& json, bool pretty, const std::string& indent,
            size_t indentDepth, OutIt& it) {

            *it++ = '{';

            indentDepth++;
            bool first{ true };
            for (const auto& [key, val] : json) {
                if (!first) *it++ = ',';
                first = false;

                if (pretty) {
                    *it++ = '\n';
                    for (int i{}; i < indentDepth; i++)
                        it = std::ranges::copy(indent, it).out;
                }


                EscapeJsonString(key, it);
                *it++ = ':';


                if (pretty) *it++ = ' ';

                FormatJsonVal(val, pretty, indent, indentDepth + 1, it);
            }
            indentDepth--;

            if (pretty && !json.Empty()) {
                *it++ = '\n';
                for (int i{}; i < indentDepth; i++)
                    it = std::ranges::copy(indent, it).out;
            }

            *it++ = '}';
        }

        template<class OutIt>
        void FormatJsonArr(const Array& val, bool pretty, const std::string& indent,
                size_t indentDepth, OutIt& it) {
            *it++ = '[';
            bool first{ true };

            indentDepth++;
            for (const auto& elem : val) {
                if (!first) *it++ = ',';
                first = false;

                if (pretty) {
                    *it++ = '\n';
                    for (int i{}; i < indentDepth; i++)
                        it = std::ranges::copy(indent, it).out;
                }

                FormatJsonVal(elem, pretty, indent, indentDepth, it);
            }

            if (pretty && !val.empty()) {
                *it++ = '\n';
                for (int i{}; i < indentDepth; i++)
                    it = std::ranges::copy(indent, it).out;
            }
            indentDepth--;


            if (pretty) {
                *it++ = '\n';
                for (int i{}; i < indentDepth; i++)
                    it = std::ranges::copy(indent, it).out;
            }

            *it++ = ']';
        }

        template<class OutIt>
        void FormatJsonVal(const Json& val, bool pretty, const std::string& indent,
            const size_t indentDepth, OutIt& it) {
            static constexpr std::string_view k_nullStr{ "null" };

            static constexpr std::string_view k_falseStr{ "false" };
            static constexpr std::string_view k_trueStr{ "true" };

            const auto formatNumber{ [&](const Number num) {
                std::array<char, 330> buf;

                const auto [ptr, ec]{ std::visit(
                    Hermes::Utils::Overloaded{
                        [&buf](const double val) {
                            if (!std::isfinite(val))
                                return std::to_chars_result{ buf.data(), std::errc::result_out_of_range };
                            return std::to_chars(buf.data(), buf.data() + buf.size(), val, std::chars_format::fixed);
                        },
                        [&buf](const auto val) {
                            return std::to_chars(buf.data(), buf.data() + buf.size(), val);
                        }
                    }, num) };

                if (ec == std::errc{})
                    it = std::ranges::copy(buf.data(), ptr, it).out;
                else
                    it = std::ranges::copy(k_nullStr, it).out;
            } };

            const auto formatString{ [&](const String& str) {
                str.Visit(Hermes::Utils::Overloaded{
                    // ReSharper disable once CppPassValueParameterByConstReference
                    [&](const String::RefType ref) {
                        *it++ = '"';
                        it = std::ranges::copy(ref.AsStringView(), it).out; // TODO: StringRef must be a range
                        *it++ = '"';
                    },
                    [&](const String::OwnType& own) {
                        EscapeJsonString(own, it);
                    }
                });
            } };


            std::visit(Hermes::Utils::Overloaded{
                formatString,
                formatNumber,
                [&](const Bool    bln){ it = std::ranges::copy(bln ? k_trueStr : k_falseStr, it).out; },
                [&](const Object& obj){ FormatJsonObj(*obj, pretty, indent, indentDepth, it); },
                [&](const Array&  arr){ FormatJsonArr(arr, pretty, indent, indentDepth, it); },
                [&](const Null&      ){ it = std::ranges::copy(k_nullStr, it).out; }
            }, static_cast<const Json::Value&>(val));
        }
    }
}


template<>
struct std::formatter<Thoth::NJson::Json> {
    bool pretty{};
    size_t indentLevel{};

    constexpr auto parse(auto& ctx) {
        auto it{ ctx.begin() };
        if (it != ctx.end() && *it != '}') {
            ++it;
            pretty = true;
            auto [_, err]{ std::from_chars(
                &*ctx.begin(),
                &*ctx.begin() + std::distance(ctx.begin(), ctx.end()),
                indentLevel
            ) };

            if (err != std::errc{})
                throw std::format_error{ "Invalid format specifier for JsonVal" };
        }
        return it;
    }

    auto format(const Thoth::NJson::Json& val, auto& ctx) const {
        auto it{ ctx.out() };

        Thoth::NJson::detail::FormatJsonVal(val, pretty, std::string(indentLevel, ' '), 0, it);
        return it;
    }
};
