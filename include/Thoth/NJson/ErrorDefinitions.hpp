#pragma once
#include <Thoth/NJson/Definitions.hpp>
#include <Thoth/NJson/Keys.hpp>

namespace Thoth::NJson {
    //! @see Thoth::ThothError "ThothError" is the centralized error type of this library.
    struct JsonParseError {
        size_t idx;
        char c;

        constexpr bool operator==(const JsonParseError&) const = default;
    };

    //! @see Thoth::ThothError "ThothError" is the centralized error type of this library.
    struct JsonGetError {
        Key key;

        constexpr bool operator==(const JsonGetError&) const = default;
    };

    //! @see Thoth::ThothError "ThothError" is the centralized error type of this library.
    struct JsonFindError {
        Key key;
        std::vector<Key> currentPath;

        constexpr bool operator==(const JsonFindError&) const = default;
    };

    //! @see Thoth::ThothError "ThothError" is the centralized error type of this library.
    struct JsonSearchError {
        constexpr bool operator==(const JsonSearchError&) const = default;
    };

    template<class T>
    static constexpr size_t IndexOf{};
    // std::variant<Null, String, Number, Bool, Object, Array>;
    template<> constexpr size_t IndexOf<Null  >{ 0 };
    template<> constexpr size_t IndexOf<String>{ 1 };
    template<> constexpr size_t IndexOf<Number>{ 2 };
    template<> constexpr size_t IndexOf<Bool  >{ 3 };
    template<> constexpr size_t IndexOf<Object>{ 4 };
    template<> constexpr size_t IndexOf<Array >{ 5 };



    //! @see Thoth::ThothError "ThothError" is the centralized error type of this library.
    struct JsonWrongTypeError {
        size_t idxExpected{};
        size_t idxGot{};

        constexpr bool operator==(const JsonWrongTypeError&) const = default;
    };

    //! @see Thoth::ThothError "ThothError" is the centralized error type of this library.
    struct JsonConvertError {
        size_t idxSource{};
        std::string reason{};

        constexpr bool operator==(const JsonConvertError&) const = default;
    };
}

#include <Thoth/NJson/ErrorDefinitions.tpp>