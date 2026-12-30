#include <gtest/gtest.h>

#include "nio/formats/json.hpp"

using namespace nio::formats::json;

inline namespace pipe_tests
{

struct Point
{
    int x = 1;
    int y = 2;
};

struct User
{
    std::string name;
};

}

TEST(Pipes, ParseCallSyntax)
{
    value v = parse(R"({"x":1,"y":2})");
    EXPECT_TRUE(v.is_object());
}

TEST(Pipes, ParsePipeSyntax)
{
    value v = std::string_view(R"({"x":1,"y":2})") | parse;
    EXPECT_TRUE(v.is_object());
}

TEST(Pipes, FromJsonCallSyntax)
{
    value v = parse("[1,2,3]");
    auto vec = from_json<std::vector<int>>(v.as_const_ref());
    EXPECT_EQ(vec, (std::vector<int> { 1, 2, 3 }));
}

TEST(Pipes, FromJsonPipeSyntax)
{
    value v = parse("[1,2,3]");
    auto vec = v.as_const_ref() | from_json<std::vector<int>>;
    EXPECT_EQ(vec, (std::vector<int> { 1, 2, 3 }));
}

TEST(Pipes, FromJsonPipeSyntaxInt)
{
    value v = parse("42");
    int result = v.as_const_ref() | from_json<int>;
    EXPECT_EQ(result, 42);
}

TEST(Pipes, FromJsonPipeSyntaxString)
{
    value v = parse(R"("hello")");
    std::string result = v.as_const_ref() | from_json<std::string>;
    EXPECT_EQ(result, "hello");
}

TEST(Pipes, FromJsonWithErrorsCallSyntax)
{
    value v = parse(R"("not an int")");
    std::vector<parse_error_info> errors;
    auto result = from_json<int>(v.as_const_ref(), errors);
    EXPECT_FALSE(result.has_value());
    EXPECT_FALSE(errors.empty());
}

TEST(Pipes, FromJsonStrCallSyntax)
{
    auto vec = from_json_str<std::vector<int>>("[4,5,6]");
    EXPECT_EQ(vec, (std::vector<int> { 4, 5, 6 }));
}

TEST(Pipes, FromJsonStrPipeSyntax)
{
    auto vec = std::string_view("[4,5,6]") | from_json_str<std::vector<int>>;
    EXPECT_EQ(vec, (std::vector<int> { 4, 5, 6 }));
}

TEST(Pipes, FromJsonStrPipeSyntaxBool)
{
    bool result = std::string_view("true") | from_json_str<bool>;
    EXPECT_TRUE(result);
}

TEST(Pipes, FromJsonStrWithErrorsCallSyntax)
{
    std::vector<parse_error_info> errors;
    auto result = from_json_str<int>(R"("not an int")", errors);
    EXPECT_FALSE(result.has_value());
    EXPECT_FALSE(errors.empty());
}

TEST(Pipes, ToJsonCallSyntax)
{
    std::vector<int> vec = { 7, 8, 9 };
    value v = to_json(vec);
    EXPECT_EQ(v.serialize(), "[7,8,9]");
}

TEST(Pipes, ToJsonPipeSyntax)
{
    std::vector<int> vec = { 7, 8, 9 };
    value v = vec | to_json;
    EXPECT_EQ(v.serialize(), "[7,8,9]");
}

TEST(Pipes, ToJsonPipeSyntaxInt)
{
    value v = 42 | to_json;
    EXPECT_EQ(v.serialize(), "42");
}

TEST(Pipes, ToJsonPipeSyntaxString)
{
    std::string s = "world";
    value v = s | to_json;
    EXPECT_EQ(v.serialize(), R"("world")");
}

TEST(Pipes, ToJsonStrCallSyntax)
{
    std::vector<int> vec = { 1, 2 };
    std::string s = to_json_str(vec);
    EXPECT_EQ(s, "[1,2]");
}

TEST(Pipes, ToJsonStrPipeSyntax)
{
    std::vector<int> vec = { 1, 2 };
    std::string s = vec | to_json_str;
    EXPECT_EQ(s, "[1,2]");
}

TEST(Pipes, ToJsonStrPipeSyntaxBool)
{
    std::string s = true | to_json_str;
    EXPECT_EQ(s, "true");
}

TEST(Pipes, ChainParseAndToJsonStr)
{
    std::string result = std::string_view("[10,20,30]") | parse | to_json_str;
    EXPECT_EQ(result, "[10,20,30]");
}

TEST(Pipes, ChainToJsonStrAndBack)
{
    std::vector<int> original = { 5, 6, 7 };
    auto roundtrip = original | to_json_str | from_json_str<std::vector<int>>;
    EXPECT_EQ(roundtrip, original);
}

TEST(Pipes, PrettySerializeCallSyntax)
{
    User u {
        .name = "Mark",
    };
    std::string got = to_pretty_json(u);
    std::string exp = R"({
  "name" : "Mark"
})";
    EXPECT_EQ(got, exp);
}

TEST(Pipes, PrettySerializePipeSyntax)
{
    User u {
        .name = "Mark",
    };
    std::string got = u | to_pretty_json;
    std::string exp = R"({
  "name" : "Mark"
})";
    EXPECT_EQ(got, exp);
}

TEST(Pipes, DebugPrettySerializeCallSyntax)
{
    Point u {
        .x = 1,
        .y = 2
    };
    std::string got = to_pretty_json(u);
    std::string exp = R"({
  "x" : 1,
  "y" : 2
})";
    EXPECT_EQ(got, exp);
}

TEST(Pipes, DebugPrettySerializePipeSyntax)
{
    Point u {
        .x = 1,
        .y = 2
    };
    std::string got = u | to_pretty_json;
    std::string exp = R"({
  "x" : 1,
  "y" : 2
})";
    EXPECT_EQ(got, exp);
}
