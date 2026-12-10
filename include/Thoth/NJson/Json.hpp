#pragma once
#include <variant>
#include <memory>
#include <vector>
#include <string>
#include <optional>
#include <expected>
#include <algorithm>
#include <functional>
#include <concepts>
#include <span>

#include <Thoth/NJson/Definitions.hpp>
#include <Thoth/NJson/Range.hpp>
#include <Thoth/NJson/Keys.hpp>
#include <Thoth/NJson/JsonConverter/Variant/_base/_pch.hpp>
#include <Thoth/ThothError.hpp>

namespace Thoth::NJson {
    struct Json {
        using Value = std::variant<Null, String, Number, Bool, Object, Array>;
        using PredicatePointer = bool(*)(const Json&);

#pragma region Basic
        // NOLINTBEGIN(*)
        Json();
        Json(const JsonObject& child);
        Json(JsonObject&& child);

        Json(const Array& child);
        Json(Array&& child);

        Json(Value&& newValue) noexcept;
        Json(const Value& newValue);
        Json(Json&& other) noexcept;
        Json(const Json& other);

        template<std::same_as<bool> T>
        Json(T other);
        template<class T>
            requires std::floating_point<T> || std::integral<T> && (!std::same_as<T, bool>)
        Json(T other);
        template<class T>
            requires std::constructible_from<std::string, T>
        Json(T&& other);

        Json& operator=(const JsonObject& other);
        Json& operator=(JsonObject&& other);

        Json& operator=(const Array& child);
        Json& operator=(Array&& child);

        Json& operator=(Value&& newValue) noexcept;
        Json& operator=(const Value& newValue);
        Json& operator=(Json&& other) noexcept;
        Json& operator=(const Json& other);

        template<std::same_as<bool> T>
        Json& operator=(T other);

        template<class T>
            requires std::floating_point<T> || std::integral<T> && (!std::same_as<T, bool>)
        Json& operator=(T other);
        template<class T>
            requires std::constructible_from<std::string, T>
        Json& operator=(T&& other);

        bool operator==(const Json& other) const;


        operator Value&();
        [[nodiscard]] operator const Value&() const;
        // NOLINTEND(*)

#pragma endregion

        template<class T>
        static bool IsOfType(const Json& val);
        template<class T>
        [[nodiscard]] bool IsOf() const;


#pragma region As Family
        //! @{
        //! @name As Family
        //! @brief Converts the Json into one of the json variant types.


        //! @brief Converts the Json into one of the json variant types.
        template<class T, class Self>
        [[nodiscard]] decltype(auto) As(this Self&& self);

        //! @copydoc As
        template<class T>
        [[nodiscard]] T        AsCpy() const&;
        //! @copydoc As
        template<class T>
        [[nodiscard]] T&       AsMut() &;
        //! @copydoc As
        template<class T>
        [[nodiscard]] T&&      AsMov() &&;
        //! @copydoc As
        template<class T>
        [[nodiscard]] const T& AsRef() const&;

        //! @}
#pragma endregion

#pragma region Ensure Family
        //! @{
        //! @name Ensure Family
        //! @brief Check if this instance is of a given Json variant type.

        //! @brief Check if this instance is of a given Json variant type and returns a mutable reference to it (or
        //! `std::nullopt`).
        template<class T>
        [[nodiscard]] std::optional<T*>       Ensure() &;
        //! @brief Check if this instance is of a given Json variant type and returns the value moved (or
        //! `std::nullopt`).
        template<class T>
        [[nodiscard]] std::optional<T>        Ensure() &&;
        //! @brief Check if this instance is of a given Json variant type and returns a reference to it (or
        //! `std::nullopt`).
        template<class T>
        [[nodiscard]] std::optional<const T*> Ensure() const&;

        //! @copydoc Ensure() const&
        template<class T>
        [[nodiscard]] std::optional<T>        EnsureCpy() const&;
        //! @copydoc Ensure() &
        template<class T>
        [[nodiscard]] std::optional<T*>       EnsureMut() &;
        //! @copydoc Ensure() &&
        template<class T>
        [[nodiscard]] std::optional<T>        EnsureMov() &&;
        //! @copydoc Ensure() const&
        template<class T>
        [[nodiscard]] std::optional<const T*> EnsureRef() const&;


        //! @brief Check if this instance is of a given Json variant type and returns a mutable reference to it (or
        //! ThothError).
        template<class T>
        [[nodiscard]] std::expected<T*, ThothError>       EnsureOrError() &;
        //! @brief Check if this instance is of a given Json variant type and returns the value moved (or
        //! ThothError).
        template<class T>
        [[nodiscard]] std::expected<T, ThothError>        EnsureOrError() &&;
        //! @brief Check if this instance is of a given Json variant type and returns a reference to it (or
        //! ThothError).
        template<class T>
        [[nodiscard]] std::expected<const T*, ThothError> EnsureOrError() const&;

        //! @copydoc EnsureOrError() const&
        template<class T>
        [[nodiscard]] std::expected<T, ThothError>        EnsureCpyOrError() const&;
        //! @copydoc EnsureOrError() &
        template<class T>
        [[nodiscard]] std::expected<T*, ThothError>       EnsureMutOrError() &;
        //! @copydoc EnsureOrError() &&
        template<class T>
        [[nodiscard]] std::expected<T, ThothError>        EnsureMovOrError() &&;
        //! @copydoc EnsureOrError() const&
        template<class T>
        [[nodiscard]] std::expected<const T*, ThothError> EnsureRefOrError() const&;

        //! @}
#pragma endregion

#pragma region EnsureVia Family
        //! @{
        //! @name EnsureVia Family
        //! Will ensure that this instance is from a given type and then apply a conversion from the given Json variant
        //! type to some new one.

        //! @brief Ensures that an alternative is @c T and then try to convert it to @c Converted via @c T using a
        //! @ref JsonVariantConverter "JsonVariantConverter<Converted, T>" specialization.
        template<class Converted, class T>
            requires JsonVariantConverterConcept<Converted, T>
        [[nodiscard]] std::optional<Converted> EnsureCpyVia() const&;
        //! @copybrief EnsureCpyVia
        template<class Converted, class T>
            requires JsonVariantConverterConcept<Converted, T>
        [[nodiscard]] std::optional<Converted> EnsureMovVia() &&;


        //! @copybrief EnsureCpyVia
        template<class Converted, class T>
            requires JsonVariantConverterConcept<Converted, T>
        [[nodiscard]] std::expected<Converted, ThothError> EnsureCpyOrErrorVia() const&;
        //! @copybrief EnsureCpyVia
        template<class Converted, class T>
            requires JsonVariantConverterConcept<Converted, T>
        [[nodiscard]] std::expected<Converted, ThothError> EnsureMovOrErrorVia() &&;

        //! @}

#pragma endregion


#pragma region Get Family
        //! @{
        //! @name Get Family
        //! Will get the direct child of this element with a given key/index.

        //! @brief Return a mutable reference to the element with this index/key if this is an Object or Array (or
        //! `std::nullopt` if it isn't an Object/Array or if the key doesn't exist).
        [[nodiscard]] OptRefValWrapper  Get(KeyView key) &;
        //! @brief Return a reference to the element with this index/key if this is an Object or Array (or `std::nullopt`
        //! if it isn't an Object/Array or if the key doesn't exist).
        [[nodiscard]] OptValWrapper     Get(KeyView key) &&;
        //! @brief Return the value of the element with this index/key if this is an Object or Array (or `std::nullopt`
        //! if it isn't an Object/Array or if the key doesn't exist).
        [[nodiscard]] OptCRefValWrapper Get(KeyView key) const&;


        //! @copydoc Get(KeyView) const&
        [[nodiscard]] OptValWrapper     GetCpy(KeyView key) const&;
        //! @copydoc Get(KeyView) &
        [[nodiscard]] OptRefValWrapper  GetMut(KeyView key) &;
        //! @copydoc Get(KeyView) &&
        [[nodiscard]] OptValWrapper     GetMov(KeyView key) &&;
        //! @copydoc Get(KeyView) const&
        [[nodiscard]] OptCRefValWrapper GetRef(KeyView key) const&;


        //! @brief Return a mutable reference to the element with the given index/key if this is an Object or Array (or
        //! ThothError if it isn't an Object/Array or if the key doesn't exist).
        [[nodiscard]] ExpRefValWrapper  GetOrError(KeyView key) &;
        //! @brief Return the moved value of the element with the given index/key if this is an Object or Array (or
        //! ThothError if it isn't an Object/Array or if the key doesn't exist).
        [[nodiscard]] ExpValWrapper     GetOrError(KeyView key) &&;
        //! @brief Return a const reference to the element with the given index/key if this is an Object or Array (or
        //! ThothError if it isn't an Object/Array or if the key doesn't exist).
        [[nodiscard]] ExpCRefValWrapper GetOrError(KeyView key) const&;

        //! @copydoc GetOrError(KeyView) const&
        [[nodiscard]] ExpValWrapper     GetCpyOrError(KeyView key) const&;
        //! @copydoc GetOrError(KeyView) &
        [[nodiscard]] ExpRefValWrapper  GetMutOrError(KeyView key) &;
        //! @copydoc GetOrError(KeyView) &&
        [[nodiscard]] ExpValWrapper     GetMovOrError(KeyView key) &&;
        //! @copydoc GetOrError(KeyView) const&
        [[nodiscard]] ExpCRefValWrapper GetRefOrError(KeyView key) const&;

        //! @}

#pragma endregion

#pragma region Find Family
        //! @{
        //! @name Find Family
        //! Will find a nested child in the tree. Something like `["data"][-1]["contents"][0]["name"]`.

        //! @brief Same as successive calls to Get, returning a mutable reference to the nested child (or `std::nullopt`
        //! at the first fail).
        [[nodiscard]] OptRefValWrapper  Find(KeysView keys) &;
        //! @brief Same as successive calls to Get, returning the moved value of the nested child (or `std::nullopt` at
        //! the first fail).
        [[nodiscard]] OptValWrapper     Find(KeysView keys) &&;
        //! @brief Same as successive calls to Get, returning a const reference to the nested child (or `std::nullopt` at
        //! the first fail).
        [[nodiscard]] OptCRefValWrapper Find(KeysView keys) const&;


        //! @copydoc Find(KeysView) const&
        [[nodiscard]] OptValWrapper     FindCpy(KeysView keys) const&;
        //! @copydoc Find(KeysView) &
        [[nodiscard]] OptRefValWrapper  FindMut(KeysView keys) &;
        //! @copydoc Find(KeysView) &&
        [[nodiscard]] OptValWrapper     FindMov(KeysView keys) &&;
        //! @copydoc Find(KeysView) const&
        [[nodiscard]] OptCRefValWrapper FindRef(KeysView keys) const&;


        //! @brief Same as successive calls to GetOrError, returning a mutable reference to the nested child (or
        //! ThothError at the first fail).
        [[nodiscard]] ExpRefValWrapper FindOrError(KeysView keys) &;
        //! @brief Same as successive calls to GetOrError, returning the moved value of the nested child (or ThothError
        //! at the first fail).
        [[nodiscard]] ExpValWrapper     FindOrError(KeysView keys) &&;
        //! @brief Same as successive calls to GetOrError, returning a const reference to the nested child (or ThothError
        //! at the first fail).
        [[nodiscard]] ExpCRefValWrapper FindOrError(KeysView keys) const&;


        //! @copydoc FindOrError(KeysView) const&
        [[nodiscard]] ExpValWrapper     FindCpyOrError(KeysView keys) const&;
        //! @copydoc FindOrError(KeysView) &
        [[nodiscard]] ExpRefValWrapper  FindMutOrError(KeysView keys) &;
        //! @copydoc FindOrError(KeysView) &&
        [[nodiscard]] ExpValWrapper     FindMovOrError(KeysView keys) &&;
        //! @copydoc FindOrError(KeysView) const&
        [[nodiscard]] ExpCRefValWrapper FindRefOrError(KeysView keys) const&;

        //! @}
#pragma endregion

#pragma region Search Family
        //! @{
        //! @name Search Family
        //! Will pick the first element that satisfies the given predicate.

        //! @brief Will search through children and return a mutable reference to the first element that matches the
        //! predicate (or `std::nullopt` if no matches).
        template<class Pred = PredicatePointer> requires std::predicate<Pred, Json>
        [[nodiscard]] OptRefValWrapper  Search(Pred&& pred) &;
        //! @brief Will search through children and return the moved value of the first element that matches the
        //! predicate (or `std::nullopt` if no matches).
        template<class Pred = PredicatePointer> requires std::predicate<Pred, Json>
        [[nodiscard]] OptValWrapper     Search(Pred&& pred) &&;
        //! @brief Will search through children and return a reference to the first element that matches the predicate
        //! (or `std::nullopt` if no matches).
        template<class Pred = PredicatePointer> requires std::predicate<Pred, Json>
        [[nodiscard]] OptCRefValWrapper Search(Pred&& pred) const&;


        //! @copydoc Search(Pred&&) const&
        template<class Pred = PredicatePointer> requires std::predicate<Pred, Json>
        [[nodiscard]] OptValWrapper     SearchByCpy(Pred&& pred) const&;
        //! @copydoc Search(Pred&&) &
        template<class Pred = PredicatePointer> requires std::predicate<Pred, Json>
        [[nodiscard]] OptRefValWrapper  SearchByMut(Pred&& pred) &;
        //! @copydoc Search(Pred&&) &&
        template<class Pred = PredicatePointer> requires std::predicate<Pred, Json>
        [[nodiscard]] OptValWrapper     SearchByMov(Pred&& pred) &&;
        //! @copydoc Search(Pred&&) const&
        template<class Pred = PredicatePointer> requires std::predicate<Pred, Json>
        [[nodiscard]] OptCRefValWrapper SearchByRef(Pred&& pred) const&;


        //! @brief Will search through children and return a mutable reference to the first element that matches the
        //! predicate (or ThothError if no matches).
        template<class Pred = PredicatePointer> requires std::predicate<Pred, Json>
        [[nodiscard]] ExpRefValWrapper  SearchOrError(Pred&& pred) &;
        //! @brief Will search through children and return the moved value of the first element that matches the
        //! predicate (or ThothError if no matches).
        template<class Pred = PredicatePointer> requires std::predicate<Pred, Json>
        [[nodiscard]] ExpValWrapper     SearchOrError(Pred&& pred) &&;
        //! @brief Will search through children and return a reference to the first element that matches the predicate
        //! (or ThothError if no matches).
        template<class Pred = PredicatePointer> requires std::predicate<Pred, Json>
        [[nodiscard]] ExpCRefValWrapper SearchOrError(Pred&& pred) const&;


        //! @copydoc SearchOrError(Pred&&) const&
        template<class Pred = PredicatePointer> requires std::predicate<Pred, Json>
        [[nodiscard]] ExpValWrapper     SearchByCpyOrError(Pred&& pred) const&;
        //! @copydoc SearchOrError(Pred&&) &
        template<class Pred = PredicatePointer> requires std::predicate<Pred, Json>
        [[nodiscard]] ExpRefValWrapper  SearchByMutOrError(Pred&& pred) &;
        //! @copydoc SearchOrError(Pred&&) &&
        template<class Pred = PredicatePointer> requires std::predicate<Pred, Json>
        [[nodiscard]] ExpValWrapper     SearchByMovOrError(Pred&& pred) &&;
        //! @copydoc SearchOrError(Pred&&) const&
        template<class Pred = PredicatePointer> requires std::predicate<Pred, Json>
        [[nodiscard]] ExpCRefValWrapper SearchByRefOrError(Pred&& pred) const&;

        //! @}
#pragma endregion



#pragma region HOF
        //! @{
        //! @name HOF methods
        //! Explicit HOF of the parameterized methods, designed to replace `std::bind_back`/lambdas in monads
        //! (`and_then`/`transform` chains). They are implemented as lambdas so the compiler will deduce the given
        //! overload at the call site.
        //! @note Some values are captured by ref, so the backing storage must outlive the returned HOF.

        //! @hof{Get}
        static constexpr auto H_Get(KeyView key);

        //! @hof{GetOrError}
        static constexpr auto H_GetOrError(KeyView key);

        //! @hof{Find}
        static constexpr auto H_Find(KeysView keys);

        //! @hof{FindOrError}
        static constexpr auto H_FindOrError(KeysView keys);

        //! @hof{Search}
        template<class Pred = PredicatePointer> requires std::predicate<Pred, Json>
        static constexpr auto H_Search(Pred&& pred);

        //! @hof{SearchOrError}
        template<class Pred = PredicatePointer> requires std::predicate<Pred, Json>
        static constexpr auto H_SearchOrError(Pred&& pred);

        //! @}
#pragma endregion

#pragma region Modify Functions
        //! @{
        //! @name Modify Functions
        //! Insertion of children and structural combination of a Json with another one.

        //! @brief Sets @p key to @p val (replacing any previous value) if this is an object and returns a pointer to
        //! this Json. Returns @c ThothError with @ref JsonWrongTypeError otherwise.
        //! @note There is no Add for Objects on purpose: the insert-only spelling is @ref JsonObject::SetIfAbsent.
        ExpRefValWrapper SetOrError(JsonObjKeyRef key, Json val) &;
        //! @brief Appends @p val if this is an Array and returns a pointer to this Json. Returns @c ThothError with
        //! @ref JsonWrongTypeError otherwise.
        ExpRefValWrapper AddOrError(Json val) &;

        //! @brief Applies [RFC 7396 JSON Merge Patch](https://www.rfc-editor.org/info/rfc7396/) in-place.
        //! @details As defined in the RFC, it always succeeds.
        //! If @p patch isn't an Object, it will replace this Json entirely (including @c Null and Arrays).
        //! If @p patch is an Object, it will ensure that this instance is an Object too (resetting it to an empty
        //! Object if it has any other type) and then will merge it with `*this`, iterating through @p patch members:
        //! - `{ "key": null }` removes @c "key" if present;
        //! - `{ "key": Object }` recursively patches the target member (creating an empty @c Object if absent);
        //! - Any other value sets or overwrites @c "key" directly.
        //! @return A reference to `*this`.
        Json& Patch(Json&& patch) &;

        //! @copydoc Patch(Json&& patch) &
        Json& Patch(const Json& patch) &;

        //! @brief Applies [RFC 7396 JSON Merge Patch](https://www.rfc-editor.org/info/rfc7396/) and returns the merged
        //! value.
        //! @copydetails Patch(Json&& patch) &
        //! @returns The merged object.
        Json Patch(Json&& patch) &&;

        //! @copydoc Patch(Json&& patch) &&
        Json Patch(const Json& patch) &&;

        //! @}
#pragma endregion


#pragma region Parse

        //! @brief Tries to parse the Json from a string.
        //! @details Requires only one parameter so it's convenient to monads. Calls ParseText with default parameters.
        //! @param input the text to parse.
        //! @return A Json if the parse success, ThothError otherwise.
        static std::expected<Json, ThothError> Parse(std::string_view input);


        //! @copybrief Parse
        //! @param input the text to parse.
        //! @param copyData copy the input to an internal buffer if true, keeps a reference otherwise.
        //! @param checkFinal ensure that there is only space chars after the end of the json.
        //! @return A Json if the parse success, ThothError otherwise.
        static std::expected<Json, ThothError> ParseText(std::string_view input, bool copyData = true, bool checkFinal = true);

#pragma endregion


#pragma region Range Interface
        //! @{
        //! @name Range Interface
        //! Every Json models the STL range concepts over its direct children:
        //! - @c Array values iterate their elements;
        //! - @c Object values iterate their values, in storage order (keys are skipped);
        //! - every other type (null, string, number, bool) is an empty sequence.
        //!
        //! @c begin()/@c end() return the same iterator type and the iterators are bidirectional,
        //! so a Json always models @c std::ranges::forward_range, @c std::ranges::bidirectional_range,
        //! @c std::ranges::common_range and @c std::ranges::sized_range — mutable and const alike.
        //! When the keys are needed, @see Items() pairs each child with its @ref KeyView; for a
        //! guaranteed index, compose with @c std::views::enumerate.

        using iterator       = JsonIterator<false, false>;
        using const_iterator = JsonIterator<true , false>;
        using value_type     = Json;

        //! @brief Iterator to the first child. Scalar values yield @c begin() == @c end().
        iterator begin();
        //! @brief Iterator to one-past-the-last child.
        iterator end();
        //! @copydoc begin
        [[nodiscard]] const_iterator begin() const;
        //! @copydoc end
        [[nodiscard]] const_iterator end() const;
        //! @brief Const iterator to the first child, even when this Json is mutable.
        [[nodiscard]] const_iterator cbegin() const;
        //! @brief Const iterator to one-past-the-last child, even when this Json is mutable.
        [[nodiscard]] const_iterator cend() const;

        //! @brief True when this value has no children (scalars are always empty).
        [[nodiscard]] bool Empty() const;
        //! @brief STL spelling of Empty(), kept so @c std::ranges::empty works on a Json.
        [[nodiscard]] bool empty() const;

        //! @brief Number of children: elements of an Array, entries of an Object, 0 for scalars.
        [[nodiscard]] size_t Size() const;
        //! @brief STL spelling of Size(), kept so @c std::ranges::size works on a Json.
        [[nodiscard]] size_t size() const;

        //! @brief A @c std::ranges view of @c std::pair<KeyView, Json&> pairing each child with its
        //!        key: the array index for Array values, the entry key for Object values.
        //! @details Useful when the keys are needed, e.g.
        //!          @c for (const auto& [key, child] : json.Items()), or composing with
        //!          @c std::views::keys / @c std::views::values.
        //! @note The view references this Json, it does not extend its lifetime.
        [[nodiscard]] JsonItemsView<false> Items();
        //! @copydoc Items
        [[nodiscard]] JsonItemsView<true> Items() const;

        //! @}
#pragma endregion


#pragma region Visit

        //! @brief convenient call to std::visit() on m_value.
        template<class Callable>
        constexpr decltype(auto) Visit(Callable&& callable);

        //! @brief convenient call to std::visit() on m_value.
        template<class Callable>
        [[nodiscard]] constexpr decltype(auto) Visit(Callable&& callable) const;

#pragma endregion

    private:
        Value m_value;
    };

    inline static constexpr Null NullV{};
    inline static Json NullJ{};
}


#include <Thoth/NJson/Json.tpp>

static_assert(std::ranges::range<Thoth::NJson::Json               > && "Json is not a range"         );
static_assert(std::ranges::range<Thoth::NJson::JsonObject         > && "JsonObject is not a range"   );
static_assert(std::ranges::range<Thoth::NJson::JsonItemsView<true>> && "JsonItemsView is not a range");