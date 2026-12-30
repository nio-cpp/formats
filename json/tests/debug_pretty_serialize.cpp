
#include <gtest/gtest.h>

#include "nio/formats/json/value.hpp"

using namespace nio::formats::json;

TEST(DebugPrettySerialize, FlatObjectSortedKeys)
{
    value v { value::object({
        { "b", 2 },
        { "a", 1 },
        { "c", 3 },
    }) };

    std::string got = v.debug_pretty_serialize();
    std::string exp = R"({
  "a" : 1,
  "b" : 2,
  "c" : 3
})";

    EXPECT_EQ(got, exp);
}

TEST(DebugPrettySerialize, NestedObjectsAreRecursivelySorted)
{
    value v { value::object({
        { "x", value::object({
                   { "z", 9 },
                   { "m", 5 },
               }) },
        { "a", 1 },
    }) };

    std::string got = v.debug_pretty_serialize();
    std::string exp = R"({
  "a" : 1,
  "x" : {
    "m" : 5,
    "z" : 9
  }
})";

    EXPECT_EQ(got, exp);
}

TEST(DebugPrettySerialize, ArraysPreserveOrderButSortObjectsInside)
{
    value v = value::array({
        value::object({
            { "b", 2 },
            { "a", 1 },
        }),
        value::object({
            { "d", 4 },
            { "c", 3 },
        }),
    });

    std::string got = v.debug_pretty_serialize();
    std::string exp = R"([
  {
    "a" : 1,
    "b" : 2
  },
  {
    "c" : 3,
    "d" : 4
  }
])";

    EXPECT_EQ(got, exp);
}

TEST(DebugPrettySerialize, AllJsonTypesAreHandledConsistently)
{
    value v { value::object({
        { "null", value {} },
        { "bool", true },
        { "number", 123 },
        { "string", "abc" },
        { "array", value::array({
                       1,
                       2,
                   }) },
        { "object", value::object({
                        { "z", 1 },
                        { "x", 2 },
                    }) },
    }) };

    std::string got = v.debug_pretty_serialize();
    std::string exp = R"({
  "array" : [
    1,
    2
  ],
  "bool" : true,
  "null" : null,
  "number" : 123,
  "object" : {
    "x" : 2,
    "z" : 1
  },
  "string" : "abc"
})";

    EXPECT_EQ(got, exp);
}

TEST(DebugPrettySerialize, SameContentDifferentObjectFieldOrderProducesSameOutput)
{
    value v1 { value::object({
        { "x", 1 },
        { "a", 2 },
    }) };

    value v2 { value::object({
        { "a", 2 },
        { "x", 1 },
    }) };

    std::string got = v1.debug_pretty_serialize();
    std::string exp = v2.debug_pretty_serialize();

    EXPECT_EQ(got, exp);
}
