
#include <gtest/gtest.h>

#include "nio/formats/json.hpp"

using namespace nio::formats::json;
using nio::formats::json::error;

struct ComplexAggregate
{
    std::optional<std::string> nickname;
    std::vector<int> scores;
};

TEST(ComplexAggregate, Conversion)
{
    ComplexAggregate exp { "JD", { 10, 20, 30 } };
    value v = value::from(exp);
    ComplexAggregate got = v.as<ComplexAggregate>();

    EXPECT_EQ(got.nickname, exp.nickname);
    EXPECT_EQ(got.scores, exp.scores);
}

TEST(ComplexAggregate, Serialization)
{
    ComplexAggregate in { "JD", { 10, 20, 30 } };
    value v = value::from(in);
    std::string exp = R"({"nickname":"JD","scores":[10,20,30]})";
    std::string got = v.serialize();
    EXPECT_EQ(exp, got);
}

TEST(ComplexAggregate, Deserialization)
{
    std::string json_str = R"({
        "nickname": "JD",
        "scores": [10, 20, 30]
      })";

    ComplexAggregate exp { "JD", { 10, 20, 30 } };
    value v = parse(json_str);
    ComplexAggregate got = v.as<ComplexAggregate>();

    EXPECT_EQ(got.nickname, exp.nickname);
    EXPECT_EQ(got.scores, exp.scores);
}

TEST(ComplexAggregate, PrettySerialization)
{
    ComplexAggregate in { "JD", { 10, 20, 30 } };
    value v = value::from(in);
    std::string exp = R"({
  "nickname" : "JD",
  "scores" : [
    10,
    20,
    30
  ]
})";
    auto got = v.pretty_serialize();
    EXPECT_EQ(got, exp);
}

TEST(ComplexAggregate, IncorrectFieldType)
{
    std::string invalid_json = R"({ "nickname": "JD", "scores": "not an array" })";
    value v = parse(invalid_json);
    EXPECT_THROW({ v.as<ComplexAggregate>(); }, error);
}

TEST(ComplexAggregate, MissingField)
{
    std::string missing_field_json = R"({ "nickname": "JD" })";
    value v = parse(missing_field_json);
    EXPECT_THROW({ v.as<ComplexAggregate>(); }, error);
}

TEST(ComplexAggregate, NullOptional)
{
    std::string json_str = R"({
        "nickname": null,
        "scores": [5, 15, 25]
      })";

    ComplexAggregate exp { std::nullopt, { 5, 15, 25 } };
    value v = parse(json_str);
    ComplexAggregate got = v.as<ComplexAggregate>();

    EXPECT_FALSE(got.nickname.has_value());
    EXPECT_EQ(got.scores, exp.scores);
}

TEST(ComplexAggregate, MissingOptionalField)
{
    std::string json_str = R"({
        "scores": [5, 15, 25]
      })";

    ComplexAggregate exp { std::nullopt, { 5, 15, 25 } };
    value v = parse(json_str);
    ComplexAggregate got = v.as<ComplexAggregate>();

    EXPECT_FALSE(got.nickname.has_value());
    EXPECT_EQ(got.scores, exp.scores);
}

TEST(ComplexAggregate, DeserializationFromJsonStr)
{
    std::string json_str = R"({
        "nickname": "JD",
        "scores": [10, 20, 30]
      })";

    ComplexAggregate exp { "JD", { 10, 20, 30 } };
    ComplexAggregate got = from_json_str<ComplexAggregate>(json_str);

    EXPECT_EQ(got.nickname, exp.nickname);
    EXPECT_EQ(got.scores, exp.scores);
}
