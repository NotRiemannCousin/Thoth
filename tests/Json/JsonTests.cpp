#include <gtest/gtest.h>
#include <Thoth/NJson/Json.hpp>
#include <Thoth/NJson/JsonObject.hpp>

#include <algorithm>
#include <ranges>
#include <string>
#include <vector>
#include <chrono>
#include <filesystem>
#include <variant>
 

using namespace Thoth::NJson;
namespace vs = std::views;
namespace rg = std::ranges;
 
#pragma region Helpers

static Json ParseOk(std::string_view input) {
    auto result{ Json::Parse(input) };
    EXPECT_TRUE(result) << "Parse failed for: " << input;
    return result.value_or(Json{});
}

#pragma endregion

 
#pragma region Construction & Type Detection

struct JsonTypeTest : testing::Test {
    Json nullJ{};
    Json boolJ{ true };
    Json intJ{ 42 };
    Json doubleJ{ 3.14 };
    Json strJ{ std::string("hello") };
    Json arrJ{ Array{} };
    Json objJ{ JsonObject{} };
};
 
TEST_F(JsonTypeTest, DefaultConstruct_IsNull) {
    EXPECT_TRUE(nullJ.IsOf<Null>());
}
 
TEST_F(JsonTypeTest, BoolConstruct_IsBool) {
    EXPECT_TRUE(boolJ.IsOf<Bool>());
}
 
TEST_F(JsonTypeTest, IntConstruct_IsNumber) {
    EXPECT_TRUE(intJ.IsOf<Number>());
}
 
TEST_F(JsonTypeTest, DoubleConstruct_IsNumber) {
    EXPECT_TRUE(doubleJ.IsOf<Number>());
}
 
TEST_F(JsonTypeTest, StringConstruct_IsString) {
    EXPECT_TRUE(strJ.IsOf<String>());
}
 
TEST_F(JsonTypeTest, ArrayConstruct_IsArray) {
    EXPECT_TRUE(arrJ.IsOf<Array>());
}
 
TEST_F(JsonTypeTest, ObjectConstruct_IsObject) {
    EXPECT_TRUE(objJ.IsOf<Object>());
}
 
TEST_F(JsonTypeTest, IsOfType_StaticVariant) {
    EXPECT_TRUE(Json::IsOfType<Bool>(boolJ));
    EXPECT_FALSE(Json::IsOfType<Number>(boolJ));
}
 
TEST_F(JsonTypeTest, As_Bool_ReturnsValue) {
    EXPECT_EQ(boolJ.As<Bool>(), true);
}
 
TEST_F(JsonTypeTest, As_Number_ReturnsValue) {
    EXPECT_DOUBLE_EQ((intJ.As<Number>().AsFloat()), 42.0);
}
 
TEST_F(JsonTypeTest, CopyAssign_Number) {
    Json j{};
    j = 99;
    EXPECT_TRUE(j.IsOf<Number>());
    EXPECT_DOUBLE_EQ((j.As<Number>().AsFloat()), 99.0);
}
 
TEST_F(JsonTypeTest, CopyAssign_Bool) {
    Json j{};
    j = false;
    EXPECT_TRUE(j.IsOf<Bool>());
    EXPECT_EQ(j.As<Bool>(), false);
}
 
TEST_F(JsonTypeTest, Equality_SameNull) {
    EXPECT_EQ(Json{}, Json{});
}
 
TEST_F(JsonTypeTest, Equality_SameBool) {
    EXPECT_EQ(Json{ true }, Json{ true });
}
 
TEST_F(JsonTypeTest, Inequality_DifferentTypes) {
    EXPECT_NE(Json{ true }, Json{ 1 });
}

#pragma endregion

 
#pragma region Parsing

struct JsonParseTest : testing::Test {};
 
TEST_F(JsonParseTest, Parse_Null_Succeeds) {
    const auto r{ Json::Parse("null") };
    ASSERT_TRUE(r);
    EXPECT_TRUE(r->IsOf<Null>());
}
 
TEST_F(JsonParseTest, Parse_BoolTrue_Succeeds) {
    const auto r{ Json::Parse("true") };
    ASSERT_TRUE(r);
    EXPECT_EQ(r->As<Bool>(), true);
}
 
TEST_F(JsonParseTest, Parse_BoolFalse_Succeeds) {
    const auto r{ Json::Parse("false") };
    ASSERT_TRUE(r);
    EXPECT_EQ(r->As<Bool>(), false);
}
 
TEST_F(JsonParseTest, Parse_Integer_Succeeds) {
    const auto r{ Json::Parse("42") };
    ASSERT_TRUE(r);
    EXPECT_DOUBLE_EQ((r->As<Number>().AsFloat()), 42.0);
}
 
TEST_F(JsonParseTest, Parse_NegativeNumber_Succeeds) {
    const auto r{ Json::Parse("-7") };
    ASSERT_TRUE(r);
    EXPECT_DOUBLE_EQ((r->As<Number>().AsFloat()), -7.0);
}
 
TEST_F(JsonParseTest, Parse_Float_Succeeds) {
    const auto r{ Json::Parse("3.14") };
    ASSERT_TRUE(r);
    EXPECT_NEAR((r->As<Number>().AsFloat()), 3.14, 1e-9);
}
 
TEST_F(JsonParseTest, Parse_SimpleString_Succeeds) {
    const auto r{ Json::Parse(R"("hello")") };
    ASSERT_TRUE(r);
    EXPECT_TRUE(r->IsOf<String>());
    EXPECT_EQ(r->As<String>().AsCopy().view(), "hello");
}
 
TEST_F(JsonParseTest, Parse_EmptyString_Succeeds) {
    const auto r{ Json::Parse(R"("")") };
    ASSERT_TRUE(r);
    EXPECT_EQ(r->As<String>().AsCopy().view(), "");
}
 
TEST_F(JsonParseTest, Parse_StringWithEscapes_Succeeds) {
    const auto r{ Json::Parse(R"("line1\nline2")") };
    ASSERT_TRUE(r);
    EXPECT_EQ(r->As<String>().AsCopy().view(), "line1\nline2");
}
 
TEST_F(JsonParseTest, Parse_EmptyArray_Succeeds) {
    const auto r{ Json::Parse("[]") };
    ASSERT_TRUE(r);
    EXPECT_TRUE(r->IsOf<Array>());
    EXPECT_TRUE(r->As<Array>().empty());
}
 
TEST_F(JsonParseTest, Parse_Array_CorrectSize) {
    const auto r{ Json::Parse("[1, 2, 3]") };
    ASSERT_TRUE(r);
    ASSERT_TRUE(r->IsOf<Array>());
    EXPECT_EQ(r->As<Array>().size(), 3u);
}
 
TEST_F(JsonParseTest, Parse_Array_CorrectElements) {
    const auto r{ Json::Parse("[true, null, 5]") };
    ASSERT_TRUE(r);
    const auto& arr{ r->As<Array>() };
    EXPECT_TRUE(arr[0].IsOf<Bool>());
    EXPECT_TRUE(arr[1].IsOf<Null>());
    EXPECT_TRUE(arr[2].IsOf<Number>());
}
 
TEST_F(JsonParseTest, Parse_EmptyObject_Succeeds) {
    const auto r{ Json::Parse("{}") };
    ASSERT_TRUE(r);
    EXPECT_TRUE(r->IsOf<Object>());
    EXPECT_TRUE(r->As<Object>()->Empty());
}
 
TEST_F(JsonParseTest, Parse_SimpleObject_CorrectKeys) {
    const auto r{ Json::Parse(R"({"name":"Alice","age":30})") };
    ASSERT_TRUE(r);
    ASSERT_TRUE(r->IsOf<Object>());
    const auto& obj{ *r->As<Object>() };
    EXPECT_TRUE(obj.Exists("name"));
    EXPECT_TRUE(obj.Exists("age"));
}
 
TEST_F(JsonParseTest, Parse_NestedObject_Succeeds) {
    const auto r{ Json::Parse(R"({"user":{"id":1,"active":true}})") };
    ASSERT_TRUE(r);
}
 
TEST_F(JsonParseTest, Parse_NestedArray_Succeeds) {
    const auto r{ Json::Parse("[[1,2],[3,4]]") };
    ASSERT_TRUE(r);
    const auto& outer{ r->As<Array>() };
    ASSERT_EQ(outer.size(), 2u);
    EXPECT_TRUE(outer[0].IsOf<Array>());
}
 
TEST_F(JsonParseTest, Parse_Invalid_ReturnsError) {
    EXPECT_FALSE(Json::Parse("not json"));
}
 
TEST_F(JsonParseTest, Parse_Empty_ReturnsError) {
    EXPECT_FALSE(Json::Parse(""));
}
 
TEST_F(JsonParseTest, Parse_UnclosedObject_ReturnsError) {
    EXPECT_FALSE(Json::Parse(R"({"key": 1)"));
}
 
TEST_F(JsonParseTest, Parse_UnclosedArray_ReturnsError) {
    EXPECT_FALSE(Json::Parse("[1, 2"));
}
 
TEST_F(JsonParseTest, Parse_TrailingGarbage_CheckFinalTrue_ReturnsError) {
    EXPECT_FALSE(Json::ParseText("42 garbage", true, true));
}
 
TEST_F(JsonParseTest, Parse_TrailingGarbage_CheckFinalFalse_Succeeds) {
    EXPECT_TRUE(Json::ParseText("42 garbage", true, false));
}

#pragma endregion

 
#pragma region Ensure / EnsureOrError

struct JsonEnsureTest : testing::Test {
    Json numJ{ 10 };
    Json boolJ{ false };
};
 
TEST_F(JsonEnsureTest, Ensure_CorrectType_HasValue) {
    EXPECT_TRUE(numJ.Ensure<Number>());
}
 
TEST_F(JsonEnsureTest, Ensure_WrongType_ReturnsNullopt) {
    EXPECT_FALSE(numJ.Ensure<Bool>());
}
 
TEST_F(JsonEnsureTest, EnsureOrError_CorrectType_HasValue) {
    EXPECT_TRUE(numJ.EnsureOrError<Number>());
}
 
TEST_F(JsonEnsureTest, EnsureOrError_WrongType_HasError) {
    const auto result{ numJ.EnsureOrError<Bool>() };
    EXPECT_FALSE(result);
    EXPECT_TRUE(std::holds_alternative<Thoth::NJson::JsonWrongTypeError>(result.error()));
}
 
TEST_F(JsonEnsureTest, EnsureRef_CorrectType_HasValue) {
    EXPECT_TRUE(boolJ.EnsureRef<Bool>());
}

#pragma endregion

 
#pragma region Get / GetOrError on Json (Object & Array navigation)

struct JsonGetTest : testing::Test {
    Json obj{ ParseOk(R"({"name":"Bob","score":99,"active":true})") };
    Json arr{ ParseOk("[10, 20, 30]") };
};
 
TEST_F(JsonGetTest, Get_ByStringKey_ReturnsPtr) {
    auto result{ obj.Get(Key{ std::string("name") }) };
    ASSERT_TRUE(result);
    EXPECT_TRUE((*result)->IsOf<String>());
}
 
TEST_F(JsonGetTest, Get_NonExistentKey_ReturnsNullopt) {
    auto result{ obj.Get(Key{ std::string("missing") }) };
    EXPECT_FALSE(result);
}
 
TEST_F(JsonGetTest, Get_ByIndex_ReturnsElement) {
    auto result{ arr.Get(Key{}) };
    ASSERT_TRUE(result);
    EXPECT_DOUBLE_EQ(((*result)->As<Number>().AsFloat()), 10.0);
}
 
TEST_F(JsonGetTest, Get_IndexOutOfRange_ReturnsNullopt) {
    auto result{ arr.Get(Key{ 99 }) };
    EXPECT_FALSE(result);
}
 
TEST_F(JsonGetTest, Get_NegativeIndex_ReturnsFromEnd) {
    // -1 = last element
    auto result{ arr.Get(Key{ -1 }) };
    ASSERT_TRUE(result);
    EXPECT_DOUBLE_EQ(((*result)->As<Number>().AsFloat()), 30.0);
}
 
TEST_F(JsonGetTest, GetOrError_ExistingKey_HasValue) {
    auto result{ obj.GetOrError(Key{ std::string("score") }) };
    EXPECT_TRUE(result);
}
 
TEST_F(JsonGetTest, GetOrError_MissingKey_HasError) {
    auto result{ obj.GetOrError(Key{ std::string("ghost") }) };
    EXPECT_FALSE(result);
    EXPECT_TRUE(std::holds_alternative<Thoth::NJson::JsonGetError>(result.error()));
}
 
TEST_F(JsonGetTest, GetCpy_ReturnsIndependentCopy) {
    auto copy{ obj.GetCpy(Key{ std::string("score") }) };
    ASSERT_TRUE(copy);
    *copy = 0;
    // Original must be untouched
    auto original{ obj.GetOrError(Key{ std::string("score") }) };
    ASSERT_TRUE(original);
    EXPECT_DOUBLE_EQ(((*original)->As<Number>().AsFloat()), 99.0);
}
 
TEST_F(JsonGetTest, GetRvalue_MovesValue) {
    auto moved{ std::move(obj).Get(Key{ std::string("score") }) };
    ASSERT_TRUE(moved);
    EXPECT_DOUBLE_EQ((moved->As<Number>().AsFloat()), 99.0);
}
 
TEST_F(JsonGetTest, GetRvalue_MissingKey_ReturnsNullopt) {
    EXPECT_FALSE(std::move(obj).Get(Key{ std::string("ghost") }));
}
 
TEST_F(JsonGetTest, GetMov_MatchesGetRvalue) {
    Json other{ ParseOk(R"({"score":99})") };
    auto viaAlias{ std::move(other).GetMov(Key{ std::string("score") }) };
    auto direct{ std::move(obj).Get(Key{ std::string("score") }) };
    ASSERT_TRUE(viaAlias);
    ASSERT_TRUE(direct);
    EXPECT_DOUBLE_EQ((viaAlias->As<Number>().AsFloat()), (direct->As<Number>().AsFloat()));
}
 
TEST_F(JsonGetTest, GetOrErrorRvalue_MovesValue) {
    auto moved{ std::move(obj).GetOrError(Key{ std::string("score") }) };
    ASSERT_TRUE(moved);
    EXPECT_DOUBLE_EQ((moved->As<Number>().AsFloat()), 99.0);
}
 
TEST_F(JsonGetTest, GetOrErrorRvalue_MissingKey_HasError) {
    auto result{ std::move(obj).GetOrError(Key{ std::string("ghost") }) };
    EXPECT_FALSE(result);
    EXPECT_TRUE(std::holds_alternative<Thoth::NJson::JsonGetError>(result.error()));
}
 
TEST_F(JsonGetTest, GetMovOrError_MatchesGetOrErrorRvalue) {
    Json other{ ParseOk(R"({"score":99})") };
    auto viaAlias{ std::move(other).GetMovOrError(Key{ std::string("score") }) };
    auto direct{ std::move(obj).GetOrError(Key{ std::string("score") }) };
    ASSERT_TRUE(viaAlias);
    ASSERT_TRUE(direct);
    EXPECT_DOUBLE_EQ((viaAlias->As<Number>().AsFloat()), (direct->As<Number>().AsFloat()));
}
 
#pragma endregion

 
#pragma region Find (deep traversal)

struct JsonFindTest : testing::Test {
    // {"data": {"users": [{"name": "Alice"}, {"name": "Bob"}]}}
    Json root{ ParseOk(R"({"data":{"users":[{"name":"Alice"},{"name":"Bob"}]}})") };
};
 
TEST_F(JsonFindTest, Find_TwoLevels_Succeeds) {
    const std::array keys{ KeyView{ "data" }, KeyView{ "users" } };
    auto result{ root.Find(keys) };
    ASSERT_TRUE(result);
    EXPECT_TRUE((*result)->IsOf<Array>());
}
 
TEST_F(JsonFindTest, Find_ThreeLevels_Succeeds) {
    const std::array<KeyView, 4> keys{ "data", "users", {}, "name" };
    auto result{ root.Find(keys) };
    ASSERT_TRUE(result);
    EXPECT_EQ((*result)->As<String>().AsCopy().view(), "Alice");
}
 
TEST_F(JsonFindTest, Find_InvalidPath_ReturnsNullopt) {
    const std::array<KeyView, 2> keys{ "data", "ghost" };
    auto result{ root.Find(keys) };
    EXPECT_FALSE(result);
}
 
TEST_F(JsonFindTest, FindOrError_ValidPath_HasValue) {
    const std::array<KeyView, 4> keys{ "data", "users", 1, "name" };
    auto result{ root.FindOrError(keys) };
    ASSERT_TRUE(result);
    EXPECT_EQ((*result)->As<String>().AsCopy().view(), "Bob");
}
 
TEST_F(JsonFindTest, FindOrError_InvalidPath_HasError) {
    const std::array<KeyView, 2> keys{ "data", "nope" };
    auto result{ root.FindOrError(keys) };
    EXPECT_FALSE(result);
}
 
TEST_F(JsonFindTest, FindRvalue_MovesValue) {
    const std::array<KeyView, 4> keys{ "data", "users", {}, "name" };
    auto moved{ std::move(root).Find(keys) };
    ASSERT_TRUE(moved);
    EXPECT_EQ(moved->As<String>().AsCopy().view(), "Alice");
}
 
TEST_F(JsonFindTest, FindMov_MatchesFindRvalue) {
    const std::array<KeyView, 4> keys{ "data", "users", {}, "name" };
    Json other{ ParseOk(R"({"data":{"users":[{"name":"Alice"},{"name":"Bob"}]}})") };
    auto viaAlias{ std::move(other).FindMov(keys) };
    auto direct{ std::move(root).Find(keys) };
    ASSERT_TRUE(viaAlias);
    ASSERT_TRUE(direct);
    EXPECT_EQ(viaAlias->As<String>().AsCopy().view(), direct->As<String>().AsCopy().view());
}
 
TEST_F(JsonFindTest, FindOrErrorRvalue_MovesValue) {
    const std::array<KeyView, 4> keys{ "data", "users", 1, "name" };
    auto moved{ std::move(root).FindOrError(keys) };
    ASSERT_TRUE(moved);
    EXPECT_EQ(moved->As<String>().AsCopy().view(), "Bob");
}
 
TEST_F(JsonFindTest, FindMovOrError_MatchesFindOrErrorRvalue) {
    const std::array<KeyView, 4> keys{ "data", "users", 1, "name" };
    Json other{ ParseOk(R"({"data":{"users":[{"name":"Alice"},{"name":"Bob"}]}})") };
    auto viaAlias{ std::move(other).FindMovOrError(keys) };
    auto direct{ std::move(root).FindOrError(keys) };
    ASSERT_TRUE(viaAlias);
    ASSERT_TRUE(direct);
    EXPECT_EQ(viaAlias->As<String>().AsCopy().view(), direct->As<String>().AsCopy().view());
}
 
#pragma endregion

 
#pragma region Search

struct JsonSearchTest : testing::Test {
    // [1, "find-me", true, null]
    Json arr{ ParseOk(R"([1, "find-me", true, null])") };
    // {"a": 1, "b": "target", "c": false}
    Json obj{ ParseOk(R"({"a":1,"b":"target","c":false})") };
};
 
TEST_F(JsonSearchTest, SearchRvalue_MovesValue) {
    auto moved{ std::move(arr).Search([](const Json& j) { return j.IsOf<String>(); }) };
    ASSERT_TRUE(moved);
    EXPECT_EQ(moved->As<String>().AsCopy().view(), "find-me");
}
 
TEST_F(JsonSearchTest, SearchByMov_MatchesSearchRvalue) {
    auto pred{ [](const Json& j) { return j.IsOf<String>(); } };
    Json other{ ParseOk(R"([1, "find-me", true, null])") };
    auto viaAlias{ std::move(other).SearchByMov(pred) };
    auto direct{ std::move(arr).Search(pred) };
    ASSERT_TRUE(viaAlias);
    ASSERT_TRUE(direct);
    EXPECT_EQ(viaAlias->As<String>().AsCopy().view(), direct->As<String>().AsCopy().view());
}
 
TEST_F(JsonSearchTest, SearchOrErrorRvalue_MovesValue) {
    auto moved{ std::move(obj).SearchOrError([](const Json& j) { return j.IsOf<Number>(); }) };
    ASSERT_TRUE(moved);
    EXPECT_DOUBLE_EQ((moved->As<Number>().AsFloat()), 1.0);
}
 
TEST_F(JsonSearchTest, SearchByMovOrError_MatchesSearchOrErrorRvalue) {
    auto pred{ [](const Json& j) { return j.IsOf<Number>(); } };
    Json other{ ParseOk(R"({"a":1,"b":"target","c":false})") };
    auto viaAlias{ std::move(other).SearchByMovOrError(pred) };
    auto direct{ std::move(obj).SearchOrError(pred) };
    ASSERT_TRUE(viaAlias);
    ASSERT_TRUE(direct);
    EXPECT_DOUBLE_EQ((viaAlias->As<Number>().AsFloat()), (direct->As<Number>().AsFloat()));
}
 
TEST_F(JsonSearchTest, Search_Array_MatchFound_ReturnsPtrToElement) {
    auto pred{ [](const Json& j) { return j.IsOf<String>(); } };    auto result{ arr.Search(pred) };
    ASSERT_TRUE(result);
    EXPECT_EQ((*result)->As<String>().AsCopy().view(), "find-me");
}
 
TEST_F(JsonSearchTest, Search_Array_NoMatch_ReturnsNullopt) {
    auto pred{ [](const Json& j) { return j.IsOf<Object>(); } };    auto result{ arr.Search(pred) };
    EXPECT_FALSE(result);
}
 
TEST_F(JsonSearchTest, Search_Object_MatchFound) {
    auto pred{ [](const Json& j) { return j.IsOf<String>(); } };    auto result{ obj.Search(pred) };
    ASSERT_TRUE(result);
    EXPECT_EQ((*result)->As<String>().AsCopy().view(), "target");
}
 
TEST_F(JsonSearchTest, SearchByCpy_ReturnsIndependentCopy) {
    auto pred{ [](const Json& j) { return j.IsOf<Bool>(); } };    auto copy{ arr.SearchByCpy(pred) };
    ASSERT_TRUE(copy);
    EXPECT_EQ(copy->As<Bool>(), true);
}
 
TEST_F(JsonSearchTest, SearchOrError_NoMatch_HasError) {
    auto pred{ [](const Json& j) { return j.IsOf<Array>(); } };    auto result{ arr.SearchOrError(pred) };
    EXPECT_FALSE(result);
    EXPECT_TRUE(std::holds_alternative<Thoth::NJson::JsonSearchError>(result.error()));
}
 
#pragma endregion

 
#pragma region Visit

struct JsonVisitTest : testing::Test {};
 
TEST_F(JsonVisitTest, Visit_Number_CallsNumberLambda) {
    Json j{ 7 };
    std::string visited;
    j.Visit(Hermes::Utils::Overloaded{
        [&](Number)  { visited = "number"; },
        [&](Bool)    { visited = "bool"; },
        [&](String&) { visited = "string"; },
        [&](Object&) { visited = "object"; },
        [&](Array&)  { visited = "array"; },
        [&](Null)    { visited = "null"; }
    });
    EXPECT_EQ(visited, "number");
}
 
TEST_F(JsonVisitTest, Visit_Const_InvokesCorrectHandler) {
    const Json j{ true };
    bool wasBool{ false };
    j.Visit(Hermes::Utils::Overloaded{
        [&](Number)        {},
        [&](Bool b)        { wasBool = b; },
        [&](const String&) {},
        [&](const Object&) {},
        [&](const Array&)  {},
        [&](Null)          {}
    });
    EXPECT_TRUE(wasBool);
}

#pragma endregion

 
#pragma region Formatting

struct JsonFormatTest : testing::Test {};
 
TEST_F(JsonFormatTest, Format_Null) {
    EXPECT_EQ(std::format("{}", Json{}), "null");
}
 
TEST_F(JsonFormatTest, Format_BoolTrue) {
    EXPECT_EQ(std::format("{}", Json{ true }), "true");
}
 
TEST_F(JsonFormatTest, Format_BoolFalse) {
    EXPECT_EQ(std::format("{}", Json{ false }), "false");
}
 
TEST_F(JsonFormatTest, Format_Number_Integer) {
    EXPECT_EQ(std::format("{}", Json{ 42 }), "42");
}
 
TEST_F(JsonFormatTest, Format_String) {
    EXPECT_EQ(std::format("{}", Json{ std::string("hi") }), R"("hi")");
}
 
TEST_F(JsonFormatTest, Format_StringWithSpecialChars_Escapes) {
    Json j{ std::string{ "a\"b\\c\nd" } };
    const auto formatted{ std::format("{}", j) };
    // outside of the macro because of a expansion problem
    constexpr std::string_view expected{ R"("a\"b\\c\nd")" };
    EXPECT_EQ(formatted, expected);
}
 
TEST_F(JsonFormatTest, Format_EmptyArray) {
    EXPECT_EQ(std::format("{}", ParseOk("[]")), "[]");
}
 
TEST_F(JsonFormatTest, Format_SimpleArray) {
    const auto j{ ParseOk("[1,2,3]") };
    const auto s{ std::format("{}", j) };
    EXPECT_EQ(s, "[1,2,3]");
}
 
TEST_F(JsonFormatTest, Format_EmptyObject) {
    EXPECT_EQ(std::format("{}", ParseOk("{}")), "{}");
}
 
TEST_F(JsonFormatTest, Format_RoundTrip_Object) {
    const std::string input{ R"({"a":1,"b":true})" };
    const auto j{ ParseOk(input) };
    const auto formatted{ std::format("{}", j) };
    const auto reparsed{ Json::Parse(formatted) };
    ASSERT_TRUE(reparsed);
    EXPECT_EQ(*reparsed, j);
}

TEST_F(JsonFormatTest, Format_ComplexNestedStructure_WithUtf8AndEscaping) {
    constexpr std::string_view rawInput{ R"({
        "glossary": {
            "title": "example terminology",
            "UTF-8-Check": "Ohayou sekai, good morning world! 🌍",
            "escapes": "Tab\t, Newline\n, Quote\"",
            "list": [1, -2.5, null, true, "sub-string"],
            "empty": {
                "arr": [],
                "obj": {}
            }
        },
        "active": false
    })" };

    const auto j{ ParseOk(rawInput) };
    const auto formatted{ std::format("{}", j) };

    const auto reparsed{ Json::Parse(formatted) };
    ASSERT_TRUE(reparsed);
    EXPECT_EQ(*reparsed, j);

    constexpr std::string_view str1{ R"("UTF-8-Check":"Ohayou sekai, good morning world! 🌍")" };
    constexpr std::string_view str2{ R"("escapes":"Tab\t, Newline\n, Quote\"")" };
    constexpr std::string_view str3{ R"([1,-2.5,null,true,"sub-string"])" };
    constexpr std::string_view str4{ R"("active":false)" };

    EXPECT_TRUE(formatted.find(str1) != std::string::npos);
    EXPECT_TRUE(formatted.find(str2) != std::string::npos);
    EXPECT_TRUE(formatted.find(str3) != std::string::npos);
    EXPECT_TRUE(formatted.find(str4) != std::string::npos);

    EXPECT_EQ(std::format("{}", *reparsed), formatted);
}

#pragma endregion

 
#pragma region JsonObject

struct JsonObjectTest : testing::Test {
    JsonObject obj{
        { "key1", Json{ 1 } },
        { "key2", Json{ std::string("value") } },
        { "key3", Json{ true } }
    };
};
 
TEST_F(JsonObjectTest, Exists_Key_True) {
    EXPECT_TRUE(obj.Exists("key1"));
}
 
TEST_F(JsonObjectTest, Exists_Key_False) {
    EXPECT_FALSE(obj.Exists("missing"));
}
 
TEST_F(JsonObjectTest, Size_ReturnsCount) {
    EXPECT_EQ(obj.Size(), 3u);
}
 
TEST_F(JsonObjectTest, Empty_FalseForNonEmpty) {
    EXPECT_FALSE(obj.Empty());
}
 
TEST_F(JsonObjectTest, Empty_TrueAfterClear) {
    JsonObject tmp{ obj };
    tmp.Clear();
    EXPECT_TRUE(tmp.Empty());
}
 
TEST_F(JsonObjectTest, Get_ExistingKey_HasValue) {
    auto result{ obj.Get("key1") };
    ASSERT_TRUE(result);
    EXPECT_TRUE((*result)->IsOf<Number>());
}
 
TEST_F(JsonObjectTest, Get_MissingKey_ReturnsNullopt) {
    EXPECT_FALSE(obj.Get("nope"));
}
 
TEST_F(JsonObjectTest, Set_UpdatesExistingKey) {
    JsonObject tmp{ obj };
    Json newVal{ 999 };
    tmp.Set("key1", newVal);
    const auto result{ tmp.Get("key1") };
    ASSERT_TRUE(result);
    EXPECT_DOUBLE_EQ(((*result)->As<Number>().AsFloat()), 999.0);
}
 
TEST_F(JsonObjectTest, Set_AddsNewKey) {
    JsonObject tmp{ obj };
    Json newVal{ std::string("fresh") };
    tmp.Set("newkey", newVal);
    EXPECT_TRUE(tmp.Exists("newkey"));
    EXPECT_EQ(tmp.Size(), 4u);
}
 
TEST_F(JsonObjectTest, Remove_ExistingKey_ReturnsTrue) {
    JsonObject tmp{ obj };
    EXPECT_TRUE(tmp.Remove("key1"));
    EXPECT_FALSE(tmp.Exists("key1"));
    EXPECT_EQ(tmp.Size(), 2u);
}
 
TEST_F(JsonObjectTest, Remove_MissingKey_ReturnsFalse) {
    JsonObject tmp{ obj };
    EXPECT_FALSE(tmp.Remove("ghost"));
}
 
TEST_F(JsonObjectTest, SetIfAbsent_NewKey_ReturnsTrueAndSets) {
    JsonObject tmp{ obj };
    Json v{ 77 };
    EXPECT_TRUE(tmp.SetIfAbsent("newkey", v));
    EXPECT_TRUE(tmp.Exists("newkey"));
}
 
TEST_F(JsonObjectTest, SetIfAbsent_ExistingKey_ReturnsFalseAndDoesNotChange) {
    JsonObject tmp{ obj };
    const auto original{ tmp.Get("key1") };
    Json v{ 9999 };
    EXPECT_FALSE(tmp.SetIfAbsent("key1", v));
    const auto result{ tmp.Get("key1") };
    ASSERT_TRUE(result);
    EXPECT_EQ(result, original);
}
 
TEST_F(JsonObjectTest, OperatorBracket_CreatesKeyIfMissing) {
    JsonObject tmp{ obj };
    tmp["new"] = Json{ 5 };
    EXPECT_TRUE(tmp.Exists("new"));
}
 
TEST_F(JsonObjectTest, Equality_SameContents_Equal) {
    JsonObject a{
        { "x", Json{ 1 } },
        { "y", Json{ 2 } }
    };
    JsonObject b{
        { "x", Json{ 1 } },
        { "y", Json{ 2 } }
    };
    EXPECT_EQ(a, b);
}
 
TEST_F(JsonObjectTest, Equality_DifferentContents_NotEqual) {
    JsonObject a{ { "x", Json{ 1 } } };
    JsonObject b{ { "x", Json{ 2 } } };
    EXPECT_NE(a, b);
}
 
TEST_F(JsonObjectTest, IterateKeys_AllKeysPresent) {
    std::vector<std::string> keys;
    for (const auto& [k, v] : obj)
        keys.push_back(k);
    EXPECT_EQ(keys.size(), 3u);
}
 
TEST_F(JsonObjectTest, GetCpy_ReturnsValue) {
    const auto copy{ obj.GetCpy("key2") };
    ASSERT_TRUE(copy);
    EXPECT_EQ(copy->As<String>().AsCopy().view(), "value");
}
 
TEST_F(JsonObjectTest, GetRvalue_MovesValue) {
    auto moved{ std::move(obj).Get("key2") };
    ASSERT_TRUE(moved);
    EXPECT_EQ(moved->As<String>().AsCopy().view(), "value");
}
 
TEST_F(JsonObjectTest, GetMov_MatchesGetRvalue) {
    auto viaAlias{ std::move(obj).GetMov("key2") };
    ASSERT_TRUE(viaAlias);
    EXPECT_EQ(viaAlias->As<String>().AsCopy().view(), "value");
}
 
#pragma endregion


#pragma region Range Interface (Array)

struct JsonArrayRangeTest : testing::Test {
    Json arr{ ParseOk("[10, 20, 30, 40]") };
};

TEST_F(JsonArrayRangeTest, RangeFor_IteratesElementsInOrder) {
    std::vector<double> values;
    for (const auto& child : arr)
        values.push_back(child.As<Number>().AsFloat());
    ASSERT_EQ(values.size(), 4u);
    EXPECT_DOUBLE_EQ(values[0], 10.0);
    EXPECT_DOUBLE_EQ(values[1], 20.0);
    EXPECT_DOUBLE_EQ(values[2], 30.0);
    EXPECT_DOUBLE_EQ(values[3], 40.0);
}

TEST_F(JsonArrayRangeTest, BeginEnd_SameType) {
    static_assert(std::is_same_v<decltype(arr.begin()), decltype(arr.end())>);
}

TEST_F(JsonArrayRangeTest, CBeginCEnd_ConstIteration) {
    const Json& carr = arr;
    std::vector<double> values;
    for (const auto it : carr)
        values.push_back(it.As<Number>().AsFloat());
    ASSERT_EQ(values.size(), 4u);
    EXPECT_DOUBLE_EQ(values[0], 10.0);
}

TEST_F(JsonArrayRangeTest, RangesDistance_MatchesSize) {
    EXPECT_EQ(rg::distance(arr), 4);
}

TEST_F(JsonArrayRangeTest, RangesForEach_TransformsAll) {
    std::vector<int64_t> values;
    rg::for_each(arr, [&](const Json& child) {
        values.push_back(*child.As<Number>().EnsureI64());
    });
    ASSERT_EQ(values.size(), 4u);
    EXPECT_EQ(values[0], 10);
    EXPECT_EQ(values[3], 40);
}

TEST_F(JsonArrayRangeTest, RangesFindIf_FindsMatchingElement) {
    const auto pred{ [](const Json& j) {
        return j.IsOf<Number>() && *j.As<Number>().EnsureI64() == 30;
    } };
    const auto it{ rg::find_if(arr, pred) };
    EXPECT_NE(it, arr.end());
}

TEST_F(JsonArrayRangeTest, RangesFindIf_NoMatch_ReturnsEnd) {
    const auto pred{ [](const Json& j) { return j.IsOf<Bool>(); } };
    const auto it{ rg::find_if(arr, pred) };
    EXPECT_EQ(it, arr.end());
}

TEST_F(JsonArrayRangeTest, RangesAnyOf_TrueWhenMatchExists) {
    const auto pred{ [](const Json& j) { return j.IsOf<Number>(); } };
    EXPECT_TRUE(rg::any_of(arr, pred));
}

TEST_F(JsonArrayRangeTest, RangesAllOf_FalseWhenNotAllMatch) {
    const auto pred{ [](const Json& j) { return j.IsOf<Number>(); } };
    EXPECT_TRUE(rg::all_of(arr, pred));
}

TEST_F(JsonArrayRangeTest, RangesReverse) {
    std::vector<double> values;
    for (const auto& child : arr | vs::reverse)
        values.push_back(child.As<Number>().AsFloat());

    ASSERT_EQ(values.size(), 4u);
    EXPECT_DOUBLE_EQ(values[0], 40.0);
    EXPECT_DOUBLE_EQ(values[1], 30.0);
    EXPECT_DOUBLE_EQ(values[2], 20.0);
    EXPECT_DOUBLE_EQ(values[3], 10.0);
}

#pragma endregion


#pragma region Range Interface (Object)

struct JsonObjectRangeTest : testing::Test {
    Json obj{ ParseOk(R"({"a":1,"b":2,"c":3})") };
};

TEST_F(JsonObjectRangeTest, RangeFor_IteratesValuesInOrder) {
    std::vector<double> values;
    for (const auto& child : obj)
        values.push_back(child.As<Number>().AsFloat());
    ASSERT_EQ(values.size(), 3u);
    EXPECT_DOUBLE_EQ(values[0], 1.0);
    EXPECT_DOUBLE_EQ(values[1], 2.0);
    EXPECT_DOUBLE_EQ(values[2], 3.0);
}

TEST_F(JsonObjectRangeTest, RangesDistance_MatchesSize) {
    EXPECT_EQ(rg::distance(obj), 3);
}

TEST_F(JsonObjectRangeTest, RangesTransform_CollectsValues) {
    std::vector<int64_t> values;
    for (const auto& child : obj)
        values.push_back(*child.As<Number>().EnsureI64());
    EXPECT_EQ(values.size(), 3u);
}

#pragma endregion


#pragma region Items()

struct JsonItemsTest : testing::Test {
    Json arr{ ParseOk("[10, 20, 30]") };
    Json obj{ ParseOk(R"({"alpha":1,"beta":2})") };
};

TEST_F(JsonItemsTest, ItemsArray_YieldsIndexAndValue) {
    std::vector<int> indices;
    std::vector<double> values;
    for (const auto& [key, child] : arr.Items()) {
        ASSERT_TRUE(key.IsInt());
        indices.push_back(std::get<int>(key));
        values.push_back(child.As<Number>().AsFloat());
    }
    ASSERT_EQ(indices.size(), 3u);
    EXPECT_EQ(indices[0], 0);
    EXPECT_EQ(indices[1], 1);
    EXPECT_EQ(indices[2], 2);
    EXPECT_DOUBLE_EQ(values[0], 10.0);
    EXPECT_DOUBLE_EQ(values[1], 20.0);
    EXPECT_DOUBLE_EQ(values[2], 30.0);
}

TEST_F(JsonItemsTest, ItemsObject_YieldsStringKeyAndValue) {
    std::vector<std::string> keys;
    std::vector<double> values;

    for (const auto& [key, child] : obj.Items()) {
        ASSERT_TRUE(key.IsString());
        keys.push_back(std::string{ std::get<std::string_view>(key) });
        values.push_back(child.As<Number>().AsFloat());
    }

    ASSERT_EQ(keys.size(), 2u);
    EXPECT_EQ(keys[0], "beta"); // size 4 x size 5, finally the "beta" wins.
    EXPECT_EQ(keys[1], "alpha");
    EXPECT_DOUBLE_EQ(values[0], 2.0);
    EXPECT_DOUBLE_EQ(values[1], 1.0);
}


TEST_F(JsonItemsTest, ItemsArray_RangesDistance_MatchesSize) {
    EXPECT_EQ(rg::distance(arr.Items()), 3);
}

TEST_F(JsonItemsTest, ItemsObject_RangesDistance_MatchesSize) {
    EXPECT_EQ(rg::distance(obj.Items()), 2);
}

TEST_F(JsonItemsTest, ItemsConstObject_YieldsConstPairs) {
    const auto& cobj = obj;
    std::vector<std::string> keys;
    for (const auto& [key, child] : cobj.Items()) {
        ASSERT_TRUE(key.IsString());
        keys.push_back(std::string{ std::get<std::string_view>(key) });
    }
    EXPECT_EQ(keys.size(), 2u);
}

TEST_F(JsonItemsTest, ItemsScalar_Empty) {
    Json scalar{ 42 };
    EXPECT_EQ(scalar.Items().size(), 0u);
    EXPECT_TRUE(scalar.Items().empty());
}


TEST_F(JsonItemsTest, ItemsArray_Reverse) {
    std::vector<int> indices;
    std::vector<double> values;
    for (const auto& [key, child] : arr.Items() | vs::reverse) {
        ASSERT_TRUE(key.IsInt());
        indices.push_back(std::get<int>(key));
        values.push_back(child.As<Number>().AsFloat());
    }
    ASSERT_EQ(indices.size(), 3u);
    EXPECT_EQ(indices[0], 2);
    EXPECT_EQ(indices[1], 1);
    EXPECT_EQ(indices[2], 0);
    EXPECT_DOUBLE_EQ(values[0], 30.0);
    EXPECT_DOUBLE_EQ(values[1], 20.0);
    EXPECT_DOUBLE_EQ(values[2], 10.0);
}

#pragma endregion


#pragma region Empty / Size

struct JsonEmptySizeTest : testing::Test {
    Json emptyArr{ ParseOk("[]") };
    Json nonEmptyArr{ ParseOk("[1, 2]") };
    Json emptyObj{ ParseOk("{}") };
    Json nonEmptyObj{ ParseOk(R"({"a":1})") };
    Json scalar{ 42 };
    Json nullJ{};
};

TEST_F(JsonEmptySizeTest, EmptyArray_EmptyTrue) {
    EXPECT_TRUE(emptyArr.Empty());
    EXPECT_TRUE(emptyArr.empty());
}

TEST_F(JsonEmptySizeTest, EmptyArray_SizeZero) {
    EXPECT_EQ(emptyArr.Size(), 0u);
    EXPECT_EQ(emptyArr.size(), 0u);
}

TEST_F(JsonEmptySizeTest, NonEmptyArray_EmptyFalse) {
    EXPECT_FALSE(nonEmptyArr.Empty());
}

TEST_F(JsonEmptySizeTest, NonEmptyArray_SizeCorrect) {
    EXPECT_EQ(nonEmptyArr.Size(), 2u);
    EXPECT_EQ(nonEmptyArr.size(), 2u);
}

TEST_F(JsonEmptySizeTest, EmptyObject_EmptyTrue) {
    EXPECT_TRUE(emptyObj.Empty());
    EXPECT_TRUE(emptyObj.empty());
}

TEST_F(JsonEmptySizeTest, EmptyObject_SizeZero) {
    EXPECT_EQ(emptyObj.Size(), 0u);
    EXPECT_EQ(emptyObj.size(), 0u);
}

TEST_F(JsonEmptySizeTest, NonEmptyObject_SizeCorrect) {
    EXPECT_EQ(nonEmptyObj.Size(), 1u);
}

TEST_F(JsonEmptySizeTest, Scalar_EmptyTrue_SizeZero) {
    EXPECT_TRUE(scalar.Empty());
    EXPECT_EQ(scalar.Size(), 0u);
}

TEST_F(JsonEmptySizeTest, Null_EmptyTrue_SizeZero) {
    EXPECT_TRUE(nullJ.Empty());
    EXPECT_EQ(nullJ.Size(), 0u);
}

TEST_F(JsonEmptySizeTest, EmptyArray_BeginEqualsEnd) {
    EXPECT_EQ(emptyArr.begin(), emptyArr.end());
}

TEST_F(JsonEmptySizeTest, Scalar_BeginEqualsEnd) {
    EXPECT_EQ(scalar.begin(), scalar.end());
}

#pragma endregion


#pragma region Range Interface Concepts

TEST(JsonRangeConcepts, JsonModelsRange) {
    static_assert(rg::range<Json>);
}

TEST(JsonRangeConcepts, JsonModelsForwardRange) {
    static_assert(rg::forward_range<Json>);
}

TEST(JsonRangeConcepts, JsonModelsBidirectionalRange) {
    static_assert(rg::bidirectional_range<Json>);
}

TEST(JsonRangeConcepts, JsonModelsCommonRange) {
    static_assert(rg::common_range<Json>);
}

TEST(JsonRangeConcepts, JsonModelsSizedRange) {
    static_assert(rg::sized_range<Json>);
}

TEST(JsonRangeConcepts, ConstJsonModelsRange) {
    static_assert(rg::range<const Json>);
}

#pragma endregion

#pragma region EnsureVia

TEST(EnsureViaTest, CpyVia_ConvertsStringToString) {
    Json j{ std::string("hello") };

    const auto result{ j.EnsureCpyOrErrorVia<std::string, String>() };

    ASSERT_TRUE(result);
    EXPECT_EQ(*result, "hello");
    EXPECT_TRUE(j.IsOf<String>());
}

TEST(EnsureViaTest, MovVia_ConvertsStringToString) {
    Json j{ std::string("hello") };

    const auto result{ std::move(j).EnsureMovOrErrorVia<std::string, String>() };

    ASSERT_TRUE(result);
    EXPECT_EQ(*result, "hello");
}

TEST(EnsureViaTest, MovVia_FromParse_MaterializesTheBorrowedCow) {
    Json j{ ParseOk("\"large_string_payload\"") };

    const auto result{ std::move(j).EnsureMovOrErrorVia<std::string, String>() };

    ASSERT_TRUE(result);
    EXPECT_EQ(*result, "large_string_payload");
}

TEST(EnsureViaTest, WrongType_ReturnsWrongTypeError) {
    Json j{ 42 };

    const auto result{ j.EnsureCpyOrErrorVia<std::string, String>() };

    ASSERT_FALSE(result);
    EXPECT_TRUE(result.error().Is<JsonWrongTypeError>());
}

TEST(EnsureViaTest, NumberToInt64_Lossless) {
    Json j{ 42 };

    const auto result{ std::move(j).EnsureMovOrErrorVia<int64_t, Number>() };

    ASSERT_TRUE(result);
    EXPECT_EQ(*result, 42);
}

TEST(EnsureViaTest, NumberToInt_NarrowerThan64Bits) {
    Json j{ 42 };

    const auto copied{ j.EnsureCpyOrErrorVia<int, Number>() };
    ASSERT_TRUE(copied);
    EXPECT_EQ(*copied, 42);

    const auto moved{ std::move(j).EnsureMovOrErrorVia<short, Number>() };
    ASSERT_TRUE(moved);
    EXPECT_EQ(*moved, 42);
}

TEST(EnsureViaTest, NumberToInt8_OutOfRange_ReturnsConvertError) {
    Json j{ 300 };

    const auto result{ std::move(j).EnsureMovOrErrorVia<int8_t, Number>() };

    ASSERT_FALSE(result);
    EXPECT_TRUE(result.error().Is<JsonConvertError>());
}

//| Regression: float instantiation (double -> float is narrowing in braces too).
TEST(EnsureViaTest, NumberToFloat_NarrowingInstantiates) {
    Json j{ 3.5 };

    const auto result{ std::move(j).EnsureMovOrErrorVia<float, Number>() };

    ASSERT_TRUE(result);
    EXPECT_FLOAT_EQ(*result, 3.5f);
}

TEST(EnsureViaTest, NumberToInt64_Lossy_ReturnsConvertError) {
    Json j{ 3.5 };

    const auto result{ std::move(j).EnsureMovOrErrorVia<int64_t, Number>() };

    ASSERT_FALSE(result);
    EXPECT_TRUE(result.error().Is<JsonConvertError>());
}

TEST(EnsureViaTest, NumberToDouble_AlwaysSucceeds) {
    Json j{ 42 };

    const auto result{ std::move(j).EnsureMovOrErrorVia<double, Number>() };

    ASSERT_TRUE(result);
    EXPECT_DOUBLE_EQ(*result, 42.0);
}

//| bool leaves the Via family: the Ensure family is the whole contract for it.
TEST(EnsureViaTest, EnsureBool_InsteadOfViaConverter) {
    Json truthy{ true };
    Json numeric{ 42 };

    auto hit { truthy.Ensure<bool>() };
    auto miss{ numeric.Ensure<bool>() };

    ASSERT_TRUE(hit);
    EXPECT_TRUE(**hit);
    EXPECT_FALSE(miss);
}

TEST(EnsureViaTest, Pipeline_WithGetCpyOrError) {
    const auto j{ ParseOk(R"({ "tag": "arcane" })") };

    const auto tag{ j.GetCpyOrError("tag").and_then(&Json::EnsureMovOrErrorVia<std::string, String>) };

    ASSERT_TRUE(tag);
    EXPECT_EQ(*tag, "arcane");
}

TEST(EnsureViaTest, Chrono_FromIsoUtc) {
    using namespace std::chrono_literals;
    Json j{ ParseOk("\"2024-01-15T10:30:00Z\"") };

    const auto result{ j.EnsureCpyOrErrorVia<std::chrono::sys_seconds, String>() };

    ASSERT_TRUE(result);
    EXPECT_EQ(*result, std::chrono::sys_days{ std::chrono::January / 15 / 2024 } + 10h + 30min);
}

TEST(EnsureViaTest, Chrono_FromIsoOffset) {
    using namespace std::chrono_literals;
    Json j{ ParseOk("\"2024-01-15T10:30:00+03:00\"") };

    const auto result{ j.EnsureCpyOrErrorVia<std::chrono::sys_seconds, String>() };

    ASSERT_TRUE(result);
    EXPECT_EQ(*result, std::chrono::sys_days{ std::chrono::January / 15 / 2024 } + 7h + 30min);
}

TEST(EnsureViaTest, Chrono_Days_FromIsoDate) {
    Json j{ ParseOk("\"2024-01-15\"") };

    const auto result{ j.EnsureCpyOrErrorVia<std::chrono::sys_days, String>() };

    ASSERT_TRUE(result);
    EXPECT_EQ(*result, std::chrono::sys_days{ std::chrono::January / 15 / 2024 });
}

TEST(EnsureViaTest, Chrono_InvalidDate_ReturnsConvertError) {
    Json j{ ParseOk("\"not-a-date\"") };

    const auto result{ j.EnsureCpyOrErrorVia<std::chrono::sys_seconds, String>() };

    ASSERT_FALSE(result);
    EXPECT_TRUE(result.error().Is<JsonConvertError>());
}

TEST(EnsureViaTest, Chrono_WrongAlternative_ReturnsWrongTypeError) {
    Json j{ 42 };

    const auto result{ j.EnsureCpyOrErrorVia<std::chrono::sys_seconds, String>() };

    ASSERT_FALSE(result);
    EXPECT_TRUE(result.error().Is<JsonWrongTypeError>());
}

TEST(EnsureViaTest, Path_FromString_NeverFails) {
    Json j{ ParseOk("\"a/b/c.json\"") };

    const auto result{ j.EnsureCpyOrErrorVia<std::filesystem::path, String>() };

    ASSERT_TRUE(result);
    EXPECT_EQ(*result, std::filesystem::path{ "a/b/c.json" });
}

TEST(EnsureViaTest, Variant_TriesAlternativesInOrder) {
    Json intJ{ 42 };
    Json dblJ{ 3.5 };

    const auto asInt{ intJ.EnsureCpyOrErrorVia<std::variant<int, double>, Number>() };
    ASSERT_TRUE(asInt);
    EXPECT_TRUE(std::holds_alternative<int>(*asInt));
    EXPECT_EQ(std::get<int>(*asInt), 42);

    //| 3.5 is not losslessly an int64, so the probe falls through to double.
    const auto asDouble{ dblJ.EnsureCpyOrErrorVia<std::variant<int, double>, Number>() };
    ASSERT_TRUE(asDouble);
    EXPECT_TRUE(std::holds_alternative<double>(*asDouble));
    EXPECT_DOUBLE_EQ(std::get<double>(*asDouble), 3.5);
}

TEST(EnsureViaTest, Variant_NoAlternativeMatched_ReturnsConvertError) {
    Json j{ ParseOk("\"garbage\"") };

    const auto result{ j.EnsureCpyOrErrorVia<std::variant<std::chrono::sys_seconds, std::chrono::sys_days>, String>() };

    ASSERT_FALSE(result);
    EXPECT_TRUE(result.error().Is<JsonConvertError>());
}

TEST(EnsureViaTest, Variant_WrongAlternative_ReturnsWrongTypeError) {
    Json j{ ParseOk("\"a string\"") };

    const auto result{ j.EnsureCpyOrErrorVia<std::variant<int, double>, Number>() };

    ASSERT_FALSE(result);
    EXPECT_TRUE(result.error().Is<JsonWrongTypeError>());
}


TEST(EnsureViaTest, Cpo_DualConversions_OptionalAndThothResult) {
    Json j{ 42 };
    JsonVariantConverter<int64_t, Number> conv{ j.As<Number>() };

    const std::optional<int64_t> silent{ static_cast<std::optional<int64_t>>(conv) };
    ASSERT_TRUE(silent);
    EXPECT_EQ(*silent, 42);
    EXPECT_TRUE(j.IsOf<Number>());

    const Thoth::ThothResult<int64_t> typed{ std::move(conv) };
    ASSERT_TRUE(typed);
    EXPECT_EQ(*typed, 42);
}

#pragma endregion

#pragma region Set / Add / Patch (Modify Functions)

TEST(JsonModifyTest, SetOrError_OnObject_ReplacesAndAdds) {
    Json j{ ParseOk(R"({"name":"Bob"})") };
    ASSERT_TRUE(j.SetOrError("name", Json{ std::string("Alice") }));
    ASSERT_TRUE(j.SetOrError("age", Json{ 42 }));

    const auto name{ j.GetOrError(Key{ "name" }) };
    ASSERT_TRUE(name);
    EXPECT_EQ((*name)->As<String>().AsCopy().view(), "Alice");

    const auto age{ j.GetOrError(Key{ "age" }) };
    ASSERT_TRUE(age);

    const auto ageOpt{ (*age)->As<Number>().EnsureI64() };
    ASSERT_TRUE(ageOpt);
    EXPECT_EQ(*ageOpt, 42);
}

TEST(JsonModifyTest, SetOrError_OnArray_ReturnsWrongTypeError) {
    Json j{ ParseOk("[1, 2]") };
    const auto res{ j.SetOrError("key", Json{ 1 }) };
    ASSERT_FALSE(res);

    const auto* wrong{ std::get_if<JsonWrongTypeError>(&res.error()) };
    ASSERT_TRUE(wrong);
    EXPECT_EQ(wrong->idxExpected, IndexOf<Object>);
    EXPECT_EQ(wrong->idxGot, IndexOf<Array>);
}

TEST(JsonModifyTest, AddOrError_OnArray_AppendsMovedValue) {
    Json j{ ParseOk("[1, 2]") };
    ASSERT_TRUE(j.AddOrError(Json{ std::string("tail") }));
    ASSERT_EQ(j.Size(), 3u);

    const auto last{ j.GetOrError(Key{ -1 }) };
    ASSERT_TRUE(last);
    EXPECT_EQ((*last)->As<String>().AsCopy().view(), "tail");
}

TEST(JsonModifyTest, AddOrError_OnObject_ReturnsWrongTypeError) {
    Json j{ ParseOk(R"({"a":1})") };
    const auto res{ j.AddOrError(Json{ 1 }) };
    ASSERT_FALSE(res);

    const auto* wrong{ std::get_if<JsonWrongTypeError>(&res.error()) };
    ASSERT_TRUE(wrong);
    EXPECT_EQ(wrong->idxExpected, IndexOf<Array>);
    EXPECT_EQ(wrong->idxGot, IndexOf<Object>);
}

TEST(JsonModifyTest, Patch_ObjectPatch_DeletesMergesAndReplacesArrays) {
    Json j{ ParseOk(R"({"a":1,"b":2,"arr":[1,2]})") };
    j.Patch(ParseOk(R"({"a":null,"b":{"c":true},"arr":[9]})"));
    EXPECT_EQ(j, ParseOk(R"({"b":{"c":true},"arr":[9]})"));
}

TEST(JsonModifyTest, Patch_NonObjectTarget_BecomesObject) {
    Json j{ 5 };
    j.Patch(ParseOk(R"({"a":1})"));
    EXPECT_EQ(j, ParseOk(R"({"a":1})"));
}

TEST(JsonModifyTest, Patch_NonObjectPatch_ReplacesEntireTarget) {
    Json j{ ParseOk(R"({"a":1,"b":2})") };
    j.Patch(Json{ std::string("flat") });
    EXPECT_EQ(j, Json{ std::string("flat") });

    j.Patch(Json{});
    EXPECT_EQ(j, Json{});
}

TEST(JsonModifyTest, JsonObject_Set_RvalueOverloadMoves) {
    JsonObject obj{{ { "k", Json{ std::string("v1") } } }};
    obj.Set("k", Json{ std::string("v2") });
    obj.Set("new", Json{ 7 });

    const auto k{ obj.Get("k") };
    ASSERT_TRUE(k);
    EXPECT_EQ((*k)->As<String>().AsCopy().view(), "v2");

    const auto n{ obj.Get("new") };
    ASSERT_TRUE(n);

    const auto num{ (*n)->As<Number>().EnsureI64() };
    ASSERT_TRUE(num);
    EXPECT_EQ(*num, 7);
}

#pragma endregion


#pragma region Qualifier aliases Mut/Ref

struct JsonMutRefAliasTest : testing::Test {
    // {"a": "1", "b": "2"}
    Json root{ ParseOk(R"({"a":"1","b":"2"})") };
};

TEST_F(JsonMutRefAliasTest, GetMut_AliasResolvesToTheSameElement) {
    const auto viaAlias{ root.GetMut("a") };
    const auto direct{ root.Get("a") };
    ASSERT_TRUE(viaAlias);
    ASSERT_TRUE(direct);
    EXPECT_EQ(&(**viaAlias), &(**direct));
    EXPECT_FALSE(std::is_const_v<std::remove_reference_t<decltype(**viaAlias)>>);
}

TEST_F(JsonMutRefAliasTest, GetRef_OnConstJson_AliasResolvesToTheSameElement) {
    const Json& croot{ root };
    const auto viaAlias{ croot.GetRef("b") };
    const auto direct{ croot.Get("b") };
    ASSERT_TRUE(viaAlias);
    ASSERT_TRUE(direct);
    EXPECT_EQ(&(**viaAlias), &(**direct));
}

TEST_F(JsonMutRefAliasTest, GetMutOrError_And_GetRefOrError_MatchTheirOverloads) {
    const Json& croot{ root };
    const auto mut{ root.GetMutOrError("a") };
    const auto ref{ croot.GetRefOrError("b") };
    ASSERT_TRUE(mut);
    ASSERT_TRUE(ref);
    EXPECT_EQ(&(**mut), &(**root.GetOrError("a")));
    EXPECT_EQ(&(**ref), &(**croot.GetOrError("b")));
}

TEST_F(JsonMutRefAliasTest, FindMut_FindRef_AndOrError_MatchTheirOverloads) {
    const std::array keys{ KeyView{ "a" } };
    const Json& croot{ root };
    const auto mut{ root.FindMut(keys) };
    const auto ref{ croot.FindRef(keys) };
    ASSERT_TRUE(mut);
    ASSERT_TRUE(ref);
    EXPECT_EQ(&(**mut), &(**root.Find(keys)));
    EXPECT_EQ(&(**ref), &(**croot.Find(keys)));

    const auto mutE{ root.FindMutOrError(keys) };
    const auto refE{ croot.FindRefOrError(keys) };
    ASSERT_TRUE(mutE);
    ASSERT_TRUE(refE);
    EXPECT_EQ(&(**mutE), &(**root.FindOrError(keys)));
    EXPECT_EQ(&(**refE), &(**croot.FindOrError(keys)));
}

TEST_F(JsonMutRefAliasTest, SearchByMut_SearchByRef_AndOrError_MatchTheirOverloads) {
    auto pred{ [](const Json& j) { return j.IsOf<String>(); } };
    const Json& croot{ root };
    const auto mut{ root.SearchByMut(pred) };
    const auto ref{ croot.SearchByRef(pred) };
    ASSERT_TRUE(mut);
    ASSERT_TRUE(ref);
    EXPECT_EQ(&(**mut), &(**root.Search(pred)));
    EXPECT_EQ(&(**ref), &(**croot.Search(pred)));

    const auto mutE{ root.SearchByMutOrError(pred) };
    const auto refE{ croot.SearchByRefOrError(pred) };
    ASSERT_TRUE(mutE);
    ASSERT_TRUE(refE);
    EXPECT_EQ(&(**mutE), &(**root.SearchOrError(pred)));
    EXPECT_EQ(&(**refE), &(**croot.SearchOrError(pred)));
}

TEST_F(JsonMutRefAliasTest, JsonObject_GetMut_GetRef_MatchTheirOverloads) {
    JsonObject obj{{ { "a", Json{ "1" } }, { "b", Json{ "2" } } }};
    const JsonObject& cobj{ obj };
    const auto mut{ obj.GetMut("a") };
    const auto ref{ cobj.GetRef("b") };
    ASSERT_TRUE(mut);
    ASSERT_TRUE(ref);
    EXPECT_EQ(&(**mut), &(**obj.Get("a")));
    EXPECT_EQ(&(**ref), &(**cobj.Get("b")));
}

#pragma endregion


#pragma region HOF methods

TEST(JsonHofTest, H_Get_DispatchesQualifierFromTheChain) {
    const auto h{ Json::H_Get("a") };

    Json lvalue{ ParseOk(R"({"a":"1"})") };
    const auto asLvalue{ h(lvalue) };
    ASSERT_TRUE(asLvalue);
    EXPECT_EQ(&(**asLvalue), &(**lvalue.Get("a")));

    Json rvalue{ ParseOk(R"({"a":"1"})") };
    const auto asRvalue{ h(std::move(rvalue)) };
    ASSERT_TRUE(asRvalue);
    EXPECT_EQ(asRvalue->As<String>().AsCopy().view(), "1");

    const Json cvalue{ ParseOk(R"({"a":"1"})") };
    const auto asConst{ h(cvalue) };
    ASSERT_TRUE(asConst);
    EXPECT_EQ(&(**asConst), &(**cvalue.Get("a")));
}

TEST(JsonHofTest, H_GetOrError_DropsIntoAnExpectedChain) {
    std::expected<Json, Thoth::ThothError> step{ ParseOk(R"({"a":"1"})") };
    const auto result{ std::move(step).and_then(Json::H_GetOrError("a")) };
    ASSERT_TRUE(result);
    EXPECT_EQ(result->As<String>().AsCopy().view(), "1");

    std::expected<Json, Thoth::ThothError> bad{ ParseOk(R"({"a":"1"})") };
    const auto miss{ std::move(bad).and_then(Json::H_GetOrError("ghost")) };
    EXPECT_FALSE(miss);
}

TEST(JsonHofTest, H_Find_DispatchesQualifierFromTheChain) {
    const std::array<KeyView, 2> keys{ "a", "b" };
    const auto h{ Json::H_Find(keys) };

    Json lvalue{ ParseOk(R"({"a":{"b":"deep"}})") };
    const auto asLvalue{ h(lvalue) };
    ASSERT_TRUE(asLvalue);
    EXPECT_EQ(&(**asLvalue), &(**lvalue.Find(keys)));

    Json rvalue{ ParseOk(R"({"a":{"b":"deep"}})") };
    const auto asRvalue{ h(std::move(rvalue)) };
    ASSERT_TRUE(asRvalue);
    EXPECT_EQ(asRvalue->As<String>().AsCopy().view(), "deep");
}

TEST(JsonHofTest, H_FindOrError_DropsIntoAnExpectedChain) {
    const std::array<KeyView, 2> keys{ "a", "b" };
    std::expected<Json, Thoth::ThothError> step{ ParseOk(R"({"a":{"b":"deep"}})") };
    const auto result{ std::move(step).and_then(Json::H_FindOrError(keys)) };
    ASSERT_TRUE(result);
    EXPECT_EQ(result->As<String>().AsCopy().view(), "deep");

    std::expected<Json, Thoth::ThothError> bad{ ParseOk(R"({"a":{"b":"deep"}})") };
    const auto miss{ std::move(bad).and_then(Json::H_FindOrError(std::array<KeyView, 1>{ "ghost" })) };
    EXPECT_FALSE(miss);
}

#pragma endregion
