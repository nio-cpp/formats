

#include <gtest/gtest.h>

#include "nio/formats/json.hpp"

using namespace nio::formats::json;

struct TestAggregate
{
    std::string name;
    uint64_t age;
    bool active;
};

TEST(SimpleAggregate, Conversion)
{
    TestAggregate in { "John Doe", 30, true };
    value v = value::from(in);
    TestAggregate out = v.as<TestAggregate>();
    EXPECT_EQ(out.name, "John Doe");
    EXPECT_EQ(out.age, 30);
    EXPECT_EQ(out.active, true);
}

TEST(SimpleAggregate, Deserialization)
{
    std::string json_str = R"({
        "name": "John Doe",
        "age": 30,
        "active": true
      })";

    TestAggregate exp { "John Doe", 30, true };
    value v = parse(json_str);
    TestAggregate got = v.as<TestAggregate>();

    EXPECT_EQ(got.name, exp.name);
    EXPECT_EQ(got.age, exp.age);
    EXPECT_EQ(got.active, exp.active);
}

TEST(SimpleAggregate, Serialization)
{
    TestAggregate in { "John Doe", 30, true };
    value v = value::from(in);
    std::string exp = R"({
  "active" : true,
  "age" : 30,
  "name" : "John Doe"
})";
    auto got = v.debug_pretty_serialize("  ");
    EXPECT_EQ(got, exp);
}

TEST(SimpleAggregate, IncorrectFieldType)
{
    std::string invalid_json = R"({ "name": "John Doe", "age": "not a number", "active": true })";
    value v = parse(invalid_json);
    EXPECT_THROW({ v.as<TestAggregate>(); }, error);
}

TEST(SimpleAggregate, MissingField)
{
    std::string missing_field_json = R"({ "name": "John Doe", "active": true })";
    value v = parse(missing_field_json);
    EXPECT_THROW({ v.as<TestAggregate>(); }, error);
}
